#include "PluginEditor.h"

namespace
{
const auto background = juce::Colour::fromRGB(19, 23, 29);
const auto panel = juce::Colour::fromRGB(27, 33, 41);
const auto panelRaised = juce::Colour::fromRGB(33, 40, 49);
const auto border = juce::Colour::fromRGB(53, 63, 74);
const auto textMain = juce::Colour::fromRGB(235, 239, 242);
const auto textMuted = juce::Colour::fromRGB(137, 150, 162);
const auto blue = juce::Colour::fromRGB(66, 169, 222);
const auto amber = juce::Colour::fromRGB(240, 157, 72);
const auto teal = juce::Colour::fromRGB(73, 205, 167);
const auto red = juce::Colour::fromRGB(255, 92, 86);

class HarmonicLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    HarmonicLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId, textMain);
        setColour(juce::Slider::textBoxBackgroundColourId, panelRaised);
        setColour(juce::Slider::textBoxOutlineColourId, border);
        setColour(juce::ToggleButton::textColourId, textMain);
        setColour(juce::ToggleButton::tickColourId, teal);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float position, float startAngle, float endAngle,
                          juce::Slider& slider) override
    {
        const auto diameter = static_cast<float>(juce::jmin(width, height) - 12);
        const auto centreX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const auto centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const auto radius = diameter * 0.5f;
        const auto angle = startAngle + position * (endAngle - startAngle);
        const auto accent = slider.getName() == "Intensity" ? amber : teal;

        juce::Path track;
        track.addCentredArc(centreX, centreY, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour(border);
        g.strokePath(track, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path value;
        value.addCentredArc(centreX, centreY, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour(accent);
        g.strokePath(value, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(panelRaised);
        g.fillEllipse(centreX - radius + 10.0f, centreY - radius + 10.0f,
                      (radius - 10.0f) * 2.0f, (radius - 10.0f) * 2.0f);
        const auto pointerLength = radius * 0.62f;
        juce::Path pointer;
        pointer.addRoundedRectangle(-1.5f, -pointerLength, 3.0f, pointerLength * 0.55f, 1.5f);
        g.setColour(accent);
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centreX, centreY));
        g.setColour(textMuted.withAlpha(0.45f));
        g.drawEllipse(centreX - radius + 10.0f, centreY - radius + 10.0f,
                      (radius - 10.0f) * 2.0f, (radius - 10.0f) * 2.0f, 1.0f);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        const auto active = button.getToggleState();
        const auto accent = button.getName() == "Bypass" ? amber : blue;
        g.setColour((shouldDrawButtonAsDown ? accent.darker(0.15f)
                   : active ? accent.withAlpha(0.22f)
                            : panelRaised).withAlpha(shouldDrawButtonAsHighlighted ? 1.0f : 0.92f));
        g.fillRoundedRectangle(bounds, 8.0f);
        g.setColour(active ? accent.withAlpha(0.8f) : border);
        g.drawRoundedRectangle(bounds, 8.0f, 1.0f);
        g.setColour(active ? accent : textMuted);
        g.fillEllipse(bounds.getRight() - 25.0f, bounds.getCentreY() - 4.0f, 8.0f, 8.0f);
        g.setColour(active ? textMain : textMuted);
        g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
        g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(12, 0).withTrimmedRight(20),
                         juce::Justification::centredLeft, 1);
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          const juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        if (style != juce::Slider::LinearHorizontal)
        {
            LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos,
                                             minSliderPos, maxSliderPos, style, slider);
            return;
        }

        const auto left = static_cast<float>(x) + 8.0f;
        const auto right = static_cast<float>(x + width) - 8.0f;
        const auto centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        g.setColour(border);
        g.fillRoundedRectangle(left, centreY - 2.0f, right - left, 4.0f, 2.0f);
        g.setColour(blue.withAlpha(0.38f));
        g.fillRoundedRectangle(left, centreY - 2.0f, sliderPos - left, 4.0f, 2.0f);
        g.setColour(blue);
        g.fillEllipse(sliderPos - 7.0f, centreY - 7.0f, 14.0f, 14.0f);
        g.setColour(textMain);
        g.drawEllipse(sliderPos - 7.0f, centreY - 7.0f, 14.0f, 14.0f, 1.0f);
    }
};

void drawPanel(juce::Graphics& g, juce::Rectangle<int> bounds)
{
    g.setColour(panel);
    g.fillRoundedRectangle(bounds.toFloat(), 12.0f);
    g.setColour(border.withAlpha(0.7f));
    g.drawRoundedRectangle(bounds.toFloat().reduced(0.5f), 12.0f, 1.0f);
}
}

HarmonicBassEnhancerAudioProcessorEditor::HarmonicBassEnhancerAudioProcessorEditor(
    HarmonicBassEnhancerAudioProcessor& processorToUse)
    : AudioProcessorEditor(&processorToUse), processor(processorToUse), lookAndFeel()
{
    setLookAndFeel(&lookAndFeel);
    setSize(720, 460);
    setResizable(false, false);

    frequencySlider.setName("Frequency");
    frequencySlider.setSliderStyle(juce::Slider::LinearHorizontal);
    frequencySlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 92, 24);
    frequencySlider.setTextValueSuffix(" Hz");
    frequencySlider.textFromValueFunction = [this](double value) { return formatFrequency(static_cast<float>(value)); };
    frequencySlider.setNumDecimalPlacesToDisplay(0);

    intensitySlider.setName("Intensity");
    intensitySlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    intensitySlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 90, 24);
    intensitySlider.textFromValueFunction = [this](double value) { return formatDecibels(static_cast<float>(value)); };

    gainSlider.setName("Output Gain");
    gainSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 90, 24);
    gainSlider.textFromValueFunction = [this](double value) { return formatDecibels(static_cast<float>(value)); };

    for (auto* slider : { &frequencySlider, &intensitySlider, &gainSlider })
    {
        slider->setLookAndFeel(&lookAndFeel);
        addAndMakeVisible(*slider);
    }

    originalBassButton.setName("Original Bass");
    originalBassButton.setButtonText("IN");
    originalBassButton.setClickingTogglesState(true);
    originalBassButton.setLookAndFeel(&lookAndFeel);
    originalBassButton.onClick = [this]
    {
        originalBassButton.setButtonText(originalBassButton.getToggleState() ? "IN" : "OUT");
    };
    addAndMakeVisible(originalBassButton);

    bypassButton.setName("Bypass");
    bypassButton.setButtonText("BYPASS");
    bypassButton.setClickingTogglesState(true);
    bypassButton.setLookAndFeel(&lookAndFeel);
    addAndMakeVisible(bypassButton);

    auto configureLabel = [this](juce::Label& label, const juce::String& content)
    {
        label.setText(content, juce::dontSendNotification);
        label.setColour(juce::Label::textColourId, textMuted);
        label.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        label.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(label);
    };
    configureLabel(frequencyLabel, "FREQUENCY");
    configureLabel(intensityLabel, "INTENSITY");
    configureLabel(gainLabel, "OUTPUT GAIN");
    configureLabel(originalBassLabel, "ORIGINAL BASS");
    configureLabel(statusLabel, "PEAK MONITOR ONLY  ·  NO LIMITER");

    frequencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters, "frequency", frequencySlider);
    intensityAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters, "intensity", intensitySlider);
    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters, "gain", gainSlider);
    originalBassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters, "originalBass", originalBassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters, "bypass", bypassButton);

    startTimerHz(30);
}

HarmonicBassEnhancerAudioProcessorEditor::~HarmonicBassEnhancerAudioProcessorEditor()
{
    frequencySlider.setLookAndFeel(nullptr);
    intensitySlider.setLookAndFeel(nullptr);
    gainSlider.setLookAndFeel(nullptr);
    originalBassButton.setLookAndFeel(nullptr);
    bypassButton.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

juce::String HarmonicBassEnhancerAudioProcessorEditor::formatFrequency(float value) const
{
    return juce::String(static_cast<int>(std::round(value))) + " Hz";
}

juce::String HarmonicBassEnhancerAudioProcessorEditor::formatDecibels(float value) const
{
    if (value <= -59.9f)
        return "-∞ dB";
    return juce::String(value, 1) + " dB";
}

void HarmonicBassEnhancerAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(background);

    g.setColour(blue);
    g.fillRoundedRectangle(28.0f, 27.0f, 4.0f, 41.0f, 2.0f);
    g.setColour(textMain);
    g.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    g.drawText("HARMONIC", 43, 20, 245, 32, juce::Justification::centredLeft);
    g.setColour(textMuted);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("BASS ENHANCER  ·  VST3", 44, 49, 260, 18, juce::Justification::centredLeft);

    const auto active = !bypassButton.getToggleState();
    g.setColour(active ? teal.withAlpha(0.13f) : amber.withAlpha(0.13f));
    g.fillRoundedRectangle(490.0f, 28.0f, 112.0f, 29.0f, 8.0f);
    g.setColour(active ? teal : amber);
    g.fillEllipse(503.0f, 39.0f, 7.0f, 7.0f);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText(active ? "ACTIVE" : "BYPASSED", 516, 33, 78, 19, juce::Justification::centredLeft);

    drawPanel(g, { 28, 91, 350, 158 });
    drawPanel(g, { 394, 91, 182, 158 });
    drawPanel(g, { 592, 91, 100, 331 });
    drawPanel(g, { 28, 265, 268, 157 });
    drawPanel(g, { 312, 265, 264, 157 });

    g.setColour(textMuted);
    g.setFont(juce::Font(juce::FontOptions(9.0f, juce::Font::bold)));
    g.drawText("32 Hz", 43, 209, 60, 16, juce::Justification::centredLeft);
    g.drawText("256 Hz", 302, 209, 60, 16, juce::Justification::centredRight);
    g.drawText("LOW-FREQUENCY SPLIT", 43, 226, 220, 14, juce::Justification::centredLeft);

    g.setColour(textMuted);
    g.setFont(juce::Font(juce::FontOptions(9.0f, juce::Font::bold)));
    g.drawText("PEAK dBFS", 602, 112, 80, 14, juce::Justification::centred);
    g.setColour(outputMeter.isClipped() ? red : textMuted);
    g.drawText(outputMeter.isClipped() ? "CLIP" : "L       R", 602, 386, 80, 16, juce::Justification::centred);
}

void HarmonicBassEnhancerAudioProcessorEditor::resized()
{
    frequencyLabel.setBounds(43, 105, 180, 18);
    frequencySlider.setBounds(43, 126, 320, 76);

    intensityLabel.setBounds(409, 105, 150, 18);
    intensitySlider.setBounds(413, 123, 144, 111);

    originalBassLabel.setBounds(45, 281, 180, 18);
    originalBassButton.setBounds(45, 312, 232, 52);

    gainLabel.setBounds(329, 281, 190, 18);
    gainSlider.setBounds(369, 295, 150, 112);

    outputMeter.setBounds(602, 133, 80, 244);
    bypassButton.setBounds(610, 31, 82, 28);
    statusLabel.setBounds(29, 431, 440, 18);
}

void HarmonicBassEnhancerAudioProcessorEditor::timerCallback()
{
    const auto snapshot = processor.getMeterSnapshot();
    outputMeter.setSnapshot(snapshot);
    originalBassButton.setButtonText(originalBassButton.getToggleState() ? "IN" : "OUT");
    repaint();
}

void HarmonicBassEnhancerAudioProcessorEditor::OutputMeter::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const auto meterTop = bounds.getY() + 3.0f;
    const auto meterBottom = bounds.getBottom() - 12.0f;
    const auto meterHeight = meterBottom - meterTop;
    const auto meterWidth = 21.0f;
    const auto leftX = bounds.getX() + 13.0f;
    const auto rightX = leftX + 31.0f;

    for (int channel = 0; channel < 2; ++channel)
    {
        const auto x = channel == 0 ? leftX : rightX;
        const auto db = juce::jlimit(-48.0f, 0.0f, snapshot.peakDb[static_cast<size_t>(channel)]);
        const auto heldDb = juce::jlimit(-48.0f, 0.0f, snapshot.peakHoldDb[static_cast<size_t>(channel)]);
        const auto ratio = (db + 48.0f) / 48.0f;
        const auto heldRatio = (heldDb + 48.0f) / 48.0f;

        g.setColour(panelRaised);
        g.fillRoundedRectangle(x, meterTop, meterWidth, meterHeight, 4.0f);
        if (ratio > 0.0f)
        {
            const auto fillHeight = meterHeight * ratio;
            auto fill = juce::Rectangle<float>(x + 2.0f, meterBottom - fillHeight, meterWidth - 4.0f, fillHeight);
            g.setColour(snapshot.clipped ? red : teal);
            g.fillRoundedRectangle(fill, 3.0f);
        }

        const auto holdY = meterBottom - meterHeight * heldRatio;
        g.setColour(snapshot.clipped ? red : textMain.withAlpha(0.85f));
        g.fillRoundedRectangle(x - 1.0f, holdY - 1.0f, meterWidth + 2.0f, 2.0f, 1.0f);

        g.setColour(textMuted);
        g.setFont(juce::Font(juce::FontOptions(9.0f, juce::Font::bold)));
        g.drawText(channel == 0 ? "L" : "R", static_cast<int>(x) - 2, static_cast<int>(meterBottom + 2.0f),
                   static_cast<int>(meterWidth + 4.0f), 12, juce::Justification::centred);
    }

    g.setColour(border);
    g.drawHorizontalLine(static_cast<int>(meterBottom - meterHeight * (36.0f / 48.0f)), 8.0f, getWidth() - 8.0f);
    g.drawHorizontalLine(static_cast<int>(meterBottom - meterHeight * (12.0f / 48.0f)), 8.0f, getWidth() - 8.0f);
}
