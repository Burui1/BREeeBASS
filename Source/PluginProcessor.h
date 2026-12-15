#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>

class HarmonicBassEnhancerAudioProcessor final : public juce::AudioProcessor
{
public:
    HarmonicBassEnhancerAudioProcessor();
    ~HarmonicBassEnhancerAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

    struct MeterSnapshot
    {
        std::array<float, 2> peakDb { -60.0f, -60.0f };
        std::array<float, 2> peakHoldDb { -60.0f, -60.0f };
        float originalBassDb = -60.0f;
        float harmonicsDb = -60.0f;
        bool clipped = false;
    };

    MeterSnapshot getMeterSnapshot() const noexcept;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;

        void setLowPass(float frequency, float sampleRate) noexcept;
        void setHighPass(float frequency, float sampleRate) noexcept;
        float process(float input) noexcept;
        void reset() noexcept { z1 = z2 = 0.0f; }
    };

    struct ChannelFilter
    {
        Biquad lowPassA, lowPassB;
        Biquad highPassA, highPassB;
    };

    struct HarmonicState
    {
        Biquad feedbackHighPass;
        Biquad outputHighPassA, outputHighPassB;
        float delayedLoop = 0.0f;
        float outputEnvelope = 0.0f;
    };

    void updateCrossover(float frequency) noexcept;

    std::array<ChannelFilter, 2> filters;
    std::array<HarmonicState, 2> harmonicStates;
    juce::SmoothedValue<float> frequencySmoother;
    juce::SmoothedValue<float> intensitySmoother;
    juce::SmoothedValue<float> gainSmoother;
    juce::SmoothedValue<float> originalBassSmoother;
    juce::SmoothedValue<float> bypassSmoother;
    double currentSampleRate = 44100.0;

    std::array<std::atomic<float>, 2> meterPeakDb;
    std::array<std::atomic<float>, 2> meterHoldDb;
    std::atomic<float> originalBassMeterDb { -60.0f };
    std::atomic<float> harmonicsMeterDb { -60.0f };
    std::atomic<bool> clipIndicator { false };
    std::array<float, 2> heldPeakLinear { 0.001f, 0.001f };
    std::array<int, 2> holdSamplesRemaining { 0, 0 };
    int clipSamplesRemaining = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicBassEnhancerAudioProcessor)
};

