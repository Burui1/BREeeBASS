#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <algorithm>
#include <cmath>

namespace
{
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
                                                           juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));
    layout.add(std::make_unique<juce::AudioParameterBool>("originalBass", "Original Bass", true));
    layout.add(std::make_unique<juce::AudioParameterFloat>("gain", "Output Gain",
                                                           juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f), 0.0f));
    layout.add(std::make_unique<juce::AudioParameterBool>("bypass", "Bypass", false));
    layout.add(std::make_unique<juce::AudioParameterBool>("oversample4x", "4x Oversampling", false));
    layout.add(std::make_unique<juce::AudioParameterBool>("limiterOn", "Output Limiter", true));
    return layout;
}

void HarmonicBassEnhancerAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = juce::jmax(22050.0, sampleRate);
    dsp.prepare(currentSampleRate);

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

    const int osFactor = parameters.getRawParameterValue("oversample4x")->load() > 0.5f ? 4 : 2;
    dsp.updateCoefficients(frequencySmoother.getCurrentValue(), osFactor, true);

    resetOutputMeters();
}

void HarmonicBassEnhancerAudioProcessor::releaseResources()
{
    dsp.reset();
}

bool HarmonicBassEnhancerAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == layouts.getMainInputChannelSet()
        && (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo());
}

void HarmonicBassEnhancerAudioProcessor::resetOutputMeters() noexcept
{
    meterResetRequested.store(true, std::memory_order_relaxed);
    warningIndicator.store(false, std::memory_order_relaxed);
    clipIndicator.store(false, std::memory_order_relaxed);
    limiterGrMeterDb.store(0.0f, std::memory_order_relaxed);
    for (auto& hold : meterHoldDb)
        hold.store(-60.0f, std::memory_order_relaxed);
}

void HarmonicBassEnhancerAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto inputChannels = getTotalNumInputChannels();
    const auto outputChannels = getTotalNumOutputChannels();
    for (auto channel = inputChannels; channel < outputChannels; ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());

    if (meterResetRequested.exchange(false, std::memory_order_relaxed))
    {
        heldPeakLinear = { minimumMeterLinear, minimumMeterLinear };
        holdSamplesRemaining = { 0, 0 };
        warningSamplesRemaining = 0;
        clipSamplesRemaining = 0;
    }

    const auto sampleCount = buffer.getNumSamples();
    frequencySmoother.setTargetValue(parameters.getRawParameterValue("frequency")->load());
    intensitySmoother.setTargetValue(parameters.getRawParameterValue("intensity")->load());
    gainSmoother.setTargetValue(parameters.getRawParameterValue("gain")->load());
    originalBassSmoother.setTargetValue(parameters.getRawParameterValue("originalBass")->load());
    bypassSmoother.setTargetValue(parameters.getRawParameterValue("bypass")->load());

    const int osFactor = parameters.getRawParameterValue("oversample4x")->load() > 0.5f ? 4 : 2;
    const bool limiterEnabled = parameters.getRawParameterValue("limiterOn")->load() > 0.5f;

    breee::PhantomBassDSP::FrameMetrics metrics;
    breee::PhantomBassDSP::ProcessParams p;
    p.oversampleFactor = osFactor;
    p.safetyLimiterOn = limiterEnabled;

    const auto channels = juce::jmin(inputChannels, 2);
    float* leftPtr = buffer.getWritePointer(0);
    float* rightPtr = (channels > 1) ? buffer.getWritePointer(1) : nullptr;

    for (int sample = 0; sample < sampleCount; ++sample)
    {
        p.frequencyHz = frequencySmoother.getNextValue();
        dsp.updateCoefficients(p.frequencyHz, osFactor);

        const auto intensityDb = intensitySmoother.getNextValue();
        p.intensityGain = juce::Decibels::decibelsToGain(intensityDb + 10.0f);
        p.originalBassMix = originalBassSmoother.getNextValue();
        p.bypassMix = bypassSmoother.getNextValue();
        const auto gainDb = gainSmoother.getNextValue();
        p.outputGain = gainDb <= -59.9f ? 0.0f : juce::Decibels::decibelsToGain(gainDb);

        float inL = leftPtr[sample];
        float inR = rightPtr ? rightPtr[sample] : inL;
        float outL = 0.0f, outR = 0.0f;
        dsp.processStereoSample(channels, inL, inR, p, metrics, outL, outR);
        leftPtr[sample] = outL;
        if (rightPtr)
            rightPtr[sample] = outR;
    }

    const auto meterDivisor = static_cast<double>(juce::jmax(1, sampleCount * channels));
    originalBassMeterDb.store(
        toDecibels(static_cast<float>(std::sqrt(metrics.originalBassEnergy / meterDivisor))),
        std::memory_order_relaxed);
    harmonicsMeterDb.store(
        toDecibels(static_cast<float>(std::sqrt(metrics.createdHarmonicsEnergy / meterDivisor))),
        std::memory_order_relaxed);

    const float grDb = (metrics.minLimiterGain < 0.9999f)
                           ? juce::Decibels::gainToDecibels(metrics.minLimiterGain, -48.0f)
                           : 0.0f;
    limiterGrMeterDb.store(grDb, std::memory_order_relaxed);

    const auto blockDurationSamples = sampleCount;
    const auto warnHoldSamples = static_cast<int>(currentSampleRate * 1.0);
    const auto clipHoldSamples = static_cast<int>(currentSampleRate * 2.0);

    for (int channel = 0; channel < 2; ++channel)
    {
        const auto rawPeak = channel < channels ? metrics.postLimiterPeak[static_cast<size_t>(channel)] : 0.0f;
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

    const float prePeak = juce::jmax(metrics.preLimiterPeak[0], metrics.preLimiterPeak[1]);
    if (prePeak >= 0.89125f)
        warningSamplesRemaining = warnHoldSamples;
    else
        warningSamplesRemaining = juce::jmax(0, warningSamplesRemaining - blockDurationSamples);
    warningIndicator.store(warningSamplesRemaining > 0, std::memory_order_relaxed);

    if (prePeak >= 0.999f)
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
    snapshot.limiterGrDb = limiterGrMeterDb.load(std::memory_order_relaxed);
    snapshot.peakWarning = warningIndicator.load(std::memory_order_relaxed);
    snapshot.clipped = clipIndicator.load(std::memory_order_relaxed);
    return snapshot;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HarmonicBassEnhancerAudioProcessor();
}

