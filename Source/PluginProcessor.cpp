#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float pi = 3.14159265358979323846f;
constexpr float minimumMeterLinear = 0.001f;

float toDecibels(float value) noexcept
{
    return value <= minimumMeterLinear ? -60.0f : juce::Decibels::gainToDecibels(value, -60.0f);
}
}

HarmonicBassEnhancerAudioProcessor::HarmonicBassEnhancerAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "HARMONIC_STATE", createParameterLayout())
{
    for (auto& peak : meterPeakDb)
        peak.store(-60.0f);
    for (auto& peak : meterHoldDb)
        peak.store(-60.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout
HarmonicBassEnhancerAudioProcessor::createParameterLayout()
{
    juce::NormalisableRange<float> frequencyRange(32.0f, 256.0f, 0.1f);
    frequencyRange.setSkewForCentre(80.0f);

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>("frequency", "Frequency", frequencyRange, 80.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("intensity", "Intensity",
                                                           juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), -8.0f));
    layout.add(std::make_unique<juce::AudioParameterBool>("originalBass", "Original Bass", true));
    layout.add(std::make_unique<juce::AudioParameterFloat>("gain", "Output Gain",
                                                           juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f), 0.0f));
    layout.add(std::make_unique<juce::AudioParameterBool>("bypass", "Bypass", false));
    return layout;
}

void HarmonicBassEnhancerAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = juce::jmax(22050.0, sampleRate);
    frequencySmoother.reset(currentSampleRate, 0.03);
    intensitySmoother.reset(currentSampleRate, 0.03);
    gainSmoother.reset(currentSampleRate, 0.03);
    originalBassSmoother.reset(currentSampleRate, 0.02);
    bypassSmoother.reset(currentSampleRate, 0.02);

    frequencySmoother.setCurrentAndTargetValue(parameters.getRawParameterValue("frequency")->load());
    intensitySmoother.setCurrentAndTargetValue(parameters.getRawParameterValue("intensity")->load());
    gainSmoother.setCurrentAndTargetValue(parameters.getRawParameterValue("gain")->load());
    originalBassSmoother.setCurrentAndTargetValue(parameters.getRawParameterValue("originalBass")->load());
    bypassSmoother.setCurrentAndTargetValue(parameters.getRawParameterValue("bypass")->load());

    updateCrossover(frequencySmoother.getCurrentValue());
    for (auto& channel : filters)
    {
        channel.lowPassA.reset(); channel.lowPassB.reset();
        channel.highPassA.reset(); channel.highPassB.reset();
    }
    for (auto& state : harmonicStates)
    {
        state.feedbackHighPass.reset();
        state.outputHighPassA.reset(); state.outputHighPassB.reset();
        state.delayedLoop = 0.0f;
        state.outputEnvelope = 0.0f;
    }

    heldPeakLinear = { minimumMeterLinear, minimumMeterLinear };
    holdSamplesRemaining = { 0, 0 };
    clipSamplesRemaining = 0;
}

void HarmonicBassEnhancerAudioProcessor::releaseResources()
{
    for (auto& channel : filters)
    {
        channel.lowPassA.reset(); channel.lowPassB.reset();
        channel.highPassA.reset(); channel.highPassB.reset();
    }
    for (auto& state : harmonicStates)
    {
        state.feedbackHighPass.reset();
        state.outputHighPassA.reset(); state.outputHighPassB.reset();
        state.delayedLoop = 0.0f;
        state.outputEnvelope = 0.0f;
    }
}

bool HarmonicBassEnhancerAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == layouts.getMainInputChannelSet()
        && (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo());
}

void HarmonicBassEnhancerAudioProcessor::Biquad::setLowPass(float frequency, float sampleRate) noexcept
{
    const auto omega = 2.0f * pi * frequency / sampleRate;
    const auto cosine = std::cos(omega);
    const auto alpha = std::sin(omega) * 0.70710678118f;
    const auto a0 = 1.0f + alpha;
    b0 = ((1.0f - cosine) * 0.5f) / a0;
    b1 = (1.0f - cosine) / a0;
    b2 = b0;
    a1 = (-2.0f * cosine) / a0;
    a2 = (1.0f - alpha) / a0;
}

void HarmonicBassEnhancerAudioProcessor::Biquad::setHighPass(float frequency, float sampleRate) noexcept
{
    const auto omega = 2.0f * pi * frequency / sampleRate;
    const auto cosine = std::cos(omega);
    const auto alpha = std::sin(omega) * 0.70710678118f;
    const auto a0 = 1.0f + alpha;
    b0 = ((1.0f + cosine) * 0.5f) / a0;
    b1 = -(1.0f + cosine) / a0;
    b2 = b0;
    a1 = (-2.0f * cosine) / a0;
    a2 = (1.0f - alpha) / a0;
}

float HarmonicBassEnhancerAudioProcessor::Biquad::process(float input) noexcept
{
    const auto output = b0 * input + z1;
    z1 = b1 * input - a1 * output + z2;
    z2 = b2 * input - a2 * output;
    return output;
}

void HarmonicBassEnhancerAudioProcessor::updateCrossover(float frequency) noexcept
{
    const auto cutoff = juce::jlimit(32.0f, juce::jmin(256.0f, static_cast<float>(currentSampleRate * 0.20)), frequency);
    for (auto& channel : filters)
    {
        channel.lowPassA.setLowPass(cutoff, static_cast<float>(currentSampleRate));
        channel.lowPassB.setLowPass(cutoff, static_cast<float>(currentSampleRate));
        channel.highPassA.setHighPass(cutoff, static_cast<float>(currentSampleRate));
        channel.highPassB.setHighPass(cutoff, static_cast<float>(currentSampleRate));
    }

    // The MaxxBass patent describes a recursive harmonic loop with a low
    // feedback high-pass and a separate output high-pass. RBass exposes only
    // the upper split point, so the loop's lower guard is kept fixed here.
    const auto feedbackFloor = juce::jmin(24.0f, static_cast<float>(currentSampleRate * 0.01));
    for (auto& state : harmonicStates)
    {
        state.feedbackHighPass.setHighPass(feedbackFloor, static_cast<float>(currentSampleRate));
        state.outputHighPassA.setHighPass(cutoff, static_cast<float>(currentSampleRate));
        state.outputHighPassB.setHighPass(cutoff, static_cast<float>(currentSampleRate));
    }
}

void HarmonicBassEnhancerAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto inputChannels = getTotalNumInputChannels();
    const auto outputChannels = getTotalNumOutputChannels();
    for (auto channel = inputChannels; channel < outputChannels; ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());

    const auto sampleCount = buffer.getNumSamples();
    const auto* frequencyParameter = parameters.getRawParameterValue("frequency");
    const auto* intensityParameter = parameters.getRawParameterValue("intensity");
    const auto* gainParameter = parameters.getRawParameterValue("gain");
    const auto* originalBassParameter = parameters.getRawParameterValue("originalBass");
    const auto* bypassParameter = parameters.getRawParameterValue("bypass");

    frequencySmoother.setTargetValue(frequencyParameter->load());
    intensitySmoother.setTargetValue(intensityParameter->load());
    gainSmoother.setTargetValue(gainParameter->load());
    originalBassSmoother.setTargetValue(originalBassParameter->load());
    bypassSmoother.setTargetValue(bypassParameter->load());

    std::array<float, 2> blockPeak { 0.0f, 0.0f };
    std::array<double, 2> originalBassEnergy { 0.0, 0.0 };
    std::array<double, 2> harmonicsEnergy { 0.0, 0.0 };
    const auto channels = juce::jmin(inputChannels, 2);

    for (int sample = 0; sample < sampleCount; ++sample)
    {
        const auto frequency = frequencySmoother.getNextValue();
        updateCrossover(frequency);

        const auto intensityDb = intensitySmoother.getNextValue();
        const auto harmonicAmount = juce::Decibels::decibelsToGain(intensityDb);
        const auto bassMix = originalBassSmoother.getNextValue();
        const auto bypassMix = bypassSmoother.getNextValue();
        const auto gainDb = gainSmoother.getNextValue();
        const auto outputGain = gainDb <= -59.9f ? 0.0f : juce::Decibels::decibelsToGain(gainDb);

        for (int channelIndex = 0; channelIndex < channels; ++channelIndex)
        {
            auto* channelData = buffer.getWritePointer(channelIndex);
            const auto input = channelData[sample];
            const auto finiteInput = std::isfinite(input) ? input : 0.0f;
            const auto processedInput = juce::jlimit(-16.0f, 16.0f, finiteInput);
            auto& state = filters[static_cast<size_t>(channelIndex)];
            auto& harmonicState = harmonicStates[static_cast<size_t>(channelIndex)];

            const auto low = state.lowPassB.process(state.lowPassA.process(processedInput));
            const auto high = state.highPassB.process(state.highPassA.process(processedInput));

            // Recursive multiplication builds a frequency-related harmonic
            // series: low[n] * delayedLoop produces the next harmonic orders,
            // while the feedback high-pass removes DC and low intermodulation.
            const auto product = low * harmonicState.delayedLoop;
            const auto feedback = harmonicState.feedbackHighPass.process(product);
            const auto loopEnvelope = juce::jmax(harmonicState.outputEnvelope, 1.0e-5f);
            const auto upwardControl = juce::jlimit(0.55f, 1.35f,
                                                    std::pow(loopEnvelope / 0.10f, -0.20f));
            constexpr float feedbackGain = 0.70f;
            const auto loop = juce::jlimit(-4.0f, 4.0f, low + feedbackGain * upwardControl * feedback);
            harmonicState.delayedLoop = loop;

            const auto harmonic = harmonicState.outputHighPassB.process(
                harmonicState.outputHighPassA.process(loop));
            const auto envelopeCoefficient = std::exp(-1.0f / (static_cast<float>(currentSampleRate) *
                                                   (std::abs(harmonic) > harmonicState.outputEnvelope ? 0.003f : 0.060f)));
            harmonicState.outputEnvelope = envelopeCoefficient * harmonicState.outputEnvelope
                                         + (1.0f - envelopeCoefficient) * std::abs(harmonic);

            const auto enhancedHarmonics = harmonicAmount * harmonic;
            const auto enhanced = (high + bassMix * low + enhancedHarmonics) * outputGain;
            const auto output = enhanced * (1.0f - bypassMix) + finiteInput * bypassMix;
            channelData[sample] = output;
            blockPeak[static_cast<size_t>(channelIndex)] = juce::jmax(blockPeak[static_cast<size_t>(channelIndex)], std::abs(output));
            originalBassEnergy[static_cast<size_t>(channelIndex)] += static_cast<double>(low) * low;
            harmonicsEnergy[static_cast<size_t>(channelIndex)] += static_cast<double>(enhancedHarmonics) * enhancedHarmonics;
        }
    }

    const auto meterDivisor = static_cast<double>(juce::jmax(1, sampleCount * channels));
    double bassEnergyTotal = 0.0;
    double harmonicEnergyTotal = 0.0;
    for (int channel = 0; channel < channels; ++channel)
    {
        bassEnergyTotal += originalBassEnergy[static_cast<size_t>(channel)];
        harmonicEnergyTotal += harmonicsEnergy[static_cast<size_t>(channel)];
    }
    originalBassMeterDb.store(toDecibels(static_cast<float>(std::sqrt(bassEnergyTotal / meterDivisor))),
                              std::memory_order_relaxed);
    harmonicsMeterDb.store(toDecibels(static_cast<float>(std::sqrt(harmonicEnergyTotal / meterDivisor))),
                           std::memory_order_relaxed);

    const auto blockDurationSamples = sampleCount;
    const auto clipHoldSamples = static_cast<int>(currentSampleRate * 1.0);
    for (int channel = 0; channel < 2; ++channel)
    {
        const auto rawPeak = channel < channels ? blockPeak[static_cast<size_t>(channel)] : 0.0f;
        const auto peak = std::isfinite(rawPeak) ? juce::jmin(rawPeak, 4.0f) : 4.0f;
        const auto peakDb = toDecibels(peak);
        meterPeakDb[static_cast<size_t>(channel)].store(peakDb, std::memory_order_relaxed);

        if (peak >= heldPeakLinear[static_cast<size_t>(channel)])
        {
            heldPeakLinear[static_cast<size_t>(channel)] = peak;
            holdSamplesRemaining[static_cast<size_t>(channel)] = static_cast<int>(currentSampleRate * 0.75);
        }
        else if (holdSamplesRemaining[static_cast<size_t>(channel)] > 0)
        {
            holdSamplesRemaining[static_cast<size_t>(channel)] = juce::jmax(0, holdSamplesRemaining[static_cast<size_t>(channel)] - blockDurationSamples);
        }
        else
        {
            const auto release = std::pow(10.0f, -18.0f * static_cast<float>(blockDurationSamples) / (20.0f * static_cast<float>(currentSampleRate)));
            heldPeakLinear[static_cast<size_t>(channel)] = juce::jmax(minimumMeterLinear, heldPeakLinear[static_cast<size_t>(channel)] * release);
        }
        meterHoldDb[static_cast<size_t>(channel)].store(toDecibels(heldPeakLinear[static_cast<size_t>(channel)]), std::memory_order_relaxed);
    }

    if (blockPeak[0] >= 0.999f || blockPeak[1] >= 0.999f)
        clipSamplesRemaining = clipHoldSamples;
    else
        clipSamplesRemaining = juce::jmax(0, clipSamplesRemaining - blockDurationSamples);
    clipIndicator.store(clipSamplesRemaining > 0, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* HarmonicBassEnhancerAudioProcessor::createEditor()
{
    return new HarmonicBassEnhancerAudioProcessorEditor(*this);
}

void HarmonicBassEnhancerAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    const auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void HarmonicBassEnhancerAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

HarmonicBassEnhancerAudioProcessor::MeterSnapshot
HarmonicBassEnhancerAudioProcessor::getMeterSnapshot() const noexcept
{
    MeterSnapshot snapshot;
    for (size_t channel = 0; channel < 2; ++channel)
    {
        snapshot.peakDb[channel] = meterPeakDb[channel].load(std::memory_order_relaxed);
        snapshot.peakHoldDb[channel] = meterHoldDb[channel].load(std::memory_order_relaxed);
    }
    snapshot.originalBassDb = originalBassMeterDb.load(std::memory_order_relaxed);
    snapshot.harmonicsDb = harmonicsMeterDb.load(std::memory_order_relaxed);
    snapshot.clipped = clipIndicator.load(std::memory_order_relaxed);
    return snapshot;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HarmonicBassEnhancerAudioProcessor();
}

