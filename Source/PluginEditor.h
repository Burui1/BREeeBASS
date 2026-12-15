#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <functional>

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
        LevelMeter(juce::Colour colourToUse, float minDbRange, float maxDbRange,
                   std::initializer_list<float> ticks)
            : colour(colourToUse), minDb(minDbRange), maxDb(maxDbRange), tickMarks(ticks)
        {
        }

        void setLevel(float value)
        {
            levelDb = juce::jlimit(minDb, maxDb, value);
            repaint();
        }

        void paint(juce::Graphics&) override;

    private:
        juce::Colour colour;
        float minDb;
        float maxDb;
        std::vector<float> tickMarks;
        float levelDb = -60.0f;
    };

    class OutputMeter final : public juce::Component
    {
    public:
        std::function<void()> onResetClicked;

        void setSnapshot(const HarmonicBassEnhancerAudioProcessor::MeterSnapshot& value)
        {
            snapshot = value;
            repaint();
        }

        void mouseDown(const juce::MouseEvent&) override
        {
            if (onResetClicked)
                onResetClicked();
        }

        void paint(juce::Graphics&) override;

    private:
        HarmonicBassEnhancerAudioProcessor::MeterSnapshot snapshot;
    };

    void timerCallback() override;

    HarmonicBassEnhancerAudioProcessor& processor;
    std::unique_ptr<juce::LookAndFeel_V4> lookAndFeel;

    juce::Slider frequencySlider;
    juce::Slider intensitySlider;
    juce::Slider gainSlider;
    juce::ToggleButton originalBassButton;
    juce::ToggleButton oversampleButton;
    juce::ToggleButton limiterButton;
    juce::ToggleButton bypassButton;

    LevelMeter originalBassMeter { juce::Colour::fromRGB(72, 169, 225), -24.0f, 6.0f, { -12.0f, 0.0f } };
    LevelMeter harmonicsMeter { juce::Colour::fromRGB(245, 158, 66), -24.0f, 24.0f, { -12.0f, 0.0f, 12.0f } };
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
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> oversampleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> limiterAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicBassEnhancerAudioProcessorEditor)
};

