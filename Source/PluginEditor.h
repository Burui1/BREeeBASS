#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class HarmonicBassEnhancerAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                        private juce::Timer
{
public:
    explicit HarmonicBassEnhancerAudioProcessorEditor(HarmonicBassEnhancerAudioProcessor&);
    ~HarmonicBassEnhancerAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class LevelMeter final : public juce::Component
    {
    public:
        explicit LevelMeter(juce::Colour colourToUse) : colour(colourToUse) {}
        void setLevel(float value) { levelDb = juce::jlimit(-48.0f, 6.0f, value); repaint(); }
        void paint(juce::Graphics&) override;

    private:
        juce::Colour colour;
        float levelDb = -60.0f;
    };

    class OutputMeter final : public juce::Component
    {
    public:
        void setSnapshot(const HarmonicBassEnhancerAudioProcessor::MeterSnapshot& value)
        {
            snapshot = value;
            repaint();
        }
        bool isClipped() const noexcept { return snapshot.clipped; }
        void paint(juce::Graphics&) override;

    private:
        HarmonicBassEnhancerAudioProcessor::MeterSnapshot snapshot;
    };

    void timerCallback() override;
    juce::String formatFrequency(float value) const;
    juce::String formatDecibels(float value) const;

    HarmonicBassEnhancerAudioProcessor& processor;
    juce::LookAndFeel_V4 lookAndFeel;

    juce::Slider frequencySlider;
    juce::Slider intensitySlider;
    juce::Slider gainSlider;
    juce::ToggleButton originalBassButton;
    juce::ToggleButton bypassButton;
    LevelMeter originalBassMeter { juce::Colour::fromRGB(72, 169, 225) };
    LevelMeter harmonicsMeter { juce::Colour::fromRGB(239, 151, 63) };
    OutputMeter outputMeter;

    juce::Label frequencyLabel;
    juce::Label intensityLabel;
    juce::Label gainLabel;
    juce::Label originalBassLabel;
    juce::Label harmonicsLabel;
    juce::Label statusLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> frequencyAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> intensityAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> originalBassAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicBassEnhancerAudioProcessorEditor)
};

