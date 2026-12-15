#include "PluginEditor.h"

namespace
{
const auto background = juce::Colour::fromRGB(14, 20, 29);
const auto face = juce::Colour::fromRGB(25, 36, 50);
const auto faceInset = juce::Colour::fromRGB(16, 25, 37);
const auto border = juce::Colour::fromRGB(63, 83, 104);
const auto textMain = juce::Colour::fromRGB(232, 238, 243);
const auto textMuted = juce::Colour::fromRGB(144, 161, 177);
const auto blue = juce::Colour::fromRGB(72, 169, 225);
const auto amber = juce::Colour::fromRGB(239, 151, 63);
const auto teal = juce::Colour::fromRGB(83, 203, 169);
const auto red = juce::Colour::fromRGB(255, 82, 73);

class HarmonicLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    HarmonicLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId, textMain);
        setColour(juce::Slider::textBoxBackgroundColourId, faceInset);
        setColour(juce::Slider::textBoxOutlineColourId, border);
        setColour(juce::ToggleButton::textColourId, textMain);
        setColour(juce::ToggleButton::tickColourId, teal);
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float position, float startAngle, float endAngle,
                          juce::Slider& slider) override
    {
        const auto size = static_cast<float>(juce::jmin(width, height) - 14);
        const auto cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const auto cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const auto radius = size * 0.5f;
        const auto angle = startAngle + position * (endAngle - startAngle);
        juce::Path arc;
        arc.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour(border);
        g.strokePath(arc, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path value;
        value.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour(teal);
        g.strokePath(value, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(faceInset);
        g.fillEllipse(cx - radius + 9.0f, cy - radius + 9.0f,
                      (radius - 9.0f) * 2.0f, (radius - 9.0f) * 2.0f);
        g.setColour(border.withAlpha(0.8f));
        g.drawEllipse(cx - radius + 9.0f, cy - radius + 9.0f,
                      (radius - 9.0f) * 2.0f, (radius - 9.0f) * 2.0f, 1.0f);
        juce::Path pointer;
        pointer.addRoundedRectangle(-1.5f, -radius * 0.67f, 3.0f, radius * 0.46f, 1.5f);
        g.setColour(teal);
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
        g.setColour(textMuted);
        g.fillEllipse(cx - 3.0f, cy - 3.0f, 6.0f, 6.0f);
        juce::ignoreUnused(slider);
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          const juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        if (style == juce::Slider::LinearVertical)
        {
            const auto cx = static_cast<float>(x + width / 2);
            const auto top = static_cast<float>(y + 8);
            const auto bottom = static_cast<float>(y + height - 32);
            g.setColour(faceInset);
            g.fillRoundedRectangle(cx - 9.0f, top, 18.0f, bottom - top, 8.0f);
            g.setColour(border);
            g.drawRoundedRectangle(cx - 9.0f, top, 18.0f, bottom - top, 8.0f, 1.0f);
            g.setColour(blue.withAlpha(0.45f));
            g.fillRoundedRectangle(cx - 5.0f, sliderPos, 10.0f, bottom - sliderPos, 5.0f);
            g.setColour(amber.withAlpha(0.6f));
            g.fillRoundedRectangle(cx - 5.0f, top, 10.0f, sliderPos - top, 5.0f);
            g.setColour(textMain);
            g.fillRoundedRectangle(cx - 16.0f, sliderPos - 7.0f, 32.0f, 14.0f, 5.0f);
            g.setColour(amber);
            g.drawRoundedRectangle(cx - 16.0f, sliderPos - 7.0f, 32.0f, 14.0f, 5.0f, 1.0f);
            juce::ignoreUnused(minSliderPos, maxSliderPos, slider);
            return;
        }

        if (style == juce::Slider::LinearHorizontal)
        {
            const auto left = static_cast<float>(x) + 8.0f;
            const auto right = static_cast<float>(x + width) - 8.0f;
            const auto cy = static_cast<float>(y + 15);
            g.setColour(faceInset);
            g.fillRoundedRectangle(left, cy - 3.0f, right - left, 6.0f, 3.0f);
            g.setColour(border);
            g.drawRoundedRectangle(left, cy - 3.0f, right - left, 6.0f, 3.0f, 1.0f);
            g.setColour(blue);
            g.fillRoundedRectangle(left, cy - 2.0f, sliderPos - left, 4.0f, 2.0f);
            g.setColour(textMain);
            g.fillEllipse(sliderPos - 7.0f, cy - 7.0f, 14.0f, 14.0f);
            g.setColour(blue);
            g.drawEllipse(sliderPos - 7.0f, cy - 7.0f, 14.0f, 14.0f, 2.0f);
            juce::ignoreUnused(minSliderPos, maxSliderPos, slider);
            return;
        }

        LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos,
                                         minSliderPos, maxSliderPos, style, slider);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool isHighlighted, bool isDown) override
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        const auto active = button.getToggleState();
        const auto accent = button.getName() == "Bypass" ? amber : blue;
        g.setColour(active ? accent.withAlpha(0.20f) : faceInset);
        g.fillRoundedRectangle(bounds, 5.0f);
        g.setColour(active || isHighlighted || isDown ? accent : border);
        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
        g.setColour(active ? accent : textMuted);
        g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(5),
                         juce::Justification::centred, 1);
    }
};

void drawEngravedPanel(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    g.setColour(face);
    g.fillRoundedRectangle(bounds, 13.0f);
    g.setColour(border.withAlpha(0.85f));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 13.0f, 1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.025f));
    g.drawHorizontalLine(static_cast<int>(bounds.getY() + 2.0f), bounds.getX() + 14.0f, bounds.getRight() - 14.0f);
}
}

HarmonicBassEnhancerAudioProcessorEditor::HarmonicBassEnhancerAudioProcessorEditor(
    HarmonicBassEnhancerAudioProcessor& processorToUse)
    : AudioProcessorEditor(&processorToUse), processor(processorToUse), lookAndFeel()
{
    setLookAndFeel(&lookAndFeel);
    setSize(820, 470);
    setResizable(false, false);

    frequencySlider.setName("Frequency");
    frequencySlider.setSliderStyle(juce::Slider::LinearHorizontal);
    frequencySlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 88, 22);
    frequencySlider.setTextValueSuffix(" Hz");
    frequencySlider.textFromValueFunction = [this](double value) { return formatFrequency(static_cast<float>(value)); };
    frequencySlider.setNumDecimalPlacesToDisplay(0);

    intensitySlider.setName("Intensity");
    intensitySlider.setSliderStyle(juce::Slider::LinearVertical);
    intensitySlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 84, 22);
    intensitySlider.textFromValueFunction = [this](double value) { return formatDecibels(static_cast<float>(value)); };

    gainSlider.setName("Gain");
    gainSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 78, 22);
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

    auto configureLabel = [this](juce::Label& label, const juce::String& content,
                                 juce::Colour colour = textMuted, float fontSize = 10.0f)
    {
        label.setText(content, juce::dontSendNotification);
        label.setColour(juce::Label::textColourId, colour);
        label.setFont(juce::Font(juce::FontOptions(fontSize, juce::Font::bold)));
        label.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(label);
    };
    configureLabel(originalBassLabel, "ORIGINAL BASS");
    configureLabel(intensityLabel, "INTENSITY", amber, 11.0f);
    configureLabel(harmonicsLabel, "HARMONICS");
    configureLabel(gainLabel, "GAIN");
    configureLabel(frequencyLabel, "FREQUENCY", blue);
    configureLabel(statusLabel, "RBASS-STYLE HARMONIC GENERATION  ·  OUTPUT METER / CLIP ONLY", textMuted, 9.0f);

    addAndMakeVisible(originalBassMeter);
    addAndMakeVisible(harmonicsMeter);
    addAndMakeVisible(outputMeter);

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
    g.setColour(juce::Colour::fromRGB(48, 62, 78));
    g.fillRoundedRectangle(22.0f, 16.0f, 776.0f, 438.0f, 18.0f);
    g.setColour(border);
    g.drawRoundedRectangle(22.5f, 16.5f, 775.0f, 437.0f, 18.0f, 1.0f);
    drawEngravedPanel(g, { 30.0f, 24.0f, 760.0f, 420.0f });

    g.setColour(blue);
    g.fillRoundedRectangle(49.0f, 40.0f, 4.0f, 38.0f, 2.0f);
    g.setColour(textMain);
    g.setFont(juce::Font(juce::FontOptions(23.0f, juce::Font::bold)));
    g.drawText("HARMONIC BASS", 64, 35, 280, 29, juce::Justification::centredLeft);
    g.setColour(textMuted);
    g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    g.drawText("ENHANCER  ·  VST3", 66, 64, 235, 16, juce::Justification::centredLeft);

    const auto active = !bypassButton.getToggleState();
    g.setColour(active ? teal : amber);
    g.fillEllipse(674.0f, 49.0f, 8.0f, 8.0f);
    g.setColour(active ? teal : amber);
    g.setFont(juce::Font(juce::FontOptions(9.0f, juce::Font::bold)));
    g.drawText(active ? "ACTIVE" : "BYPASSED", 686, 44, 69, 17, juce::Justification::centredLeft);

    g.setColour(border.withAlpha(0.7f));
    g.drawVerticalLine(220, 98.0f, 316.0f);
    g.drawVerticalLine(534, 98.0f, 316.0f);
    g.drawVerticalLine(673, 98.0f, 316.0f);

    g.setColour(textMuted);
    g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
    g.drawText("+6", 66, 133, 24, 12, juce::Justification::centredRight);
    g.drawText("0", 66, 188, 24, 12, juce::Justification::centredRight);
    g.drawText("-12", 66, 243, 24, 12, juce::Justification::centredRight);
    g.drawText("-24", 66, 298, 24, 12, juce::Justification::centredRight);
    g.drawText("+24", 247, 133, 32, 12, juce::Justification::centredRight);
    g.drawText("0", 247, 213, 32, 12, juce::Justification::centredRight);
    g.drawText("-24", 247, 291, 32, 12, juce::Justification::centredRight);
    g.drawText("0", 547, 140, 22, 12, juce::Justification::centredRight);
    g.drawText("-∞", 547, 286, 22, 12, juce::Justification::centredRight);

    g.setColour(blue.withAlpha(0.55f));
    g.drawHorizontalLine(356, 49.0f, 768.0f);
    g.setColour(textMuted);
    g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
    g.drawText("32 Hz", 51, 386, 55, 12, juce::Justification::centredLeft);
    g.drawText("256 Hz", 697, 386, 55, 12, juce::Justification::centredRight);
}

void HarmonicBassEnhancerAudioProcessorEditor::resized()
{
    originalBassLabel.setBounds(54, 101, 142, 17);
    originalBassMeter.setBounds(107, 132, 38, 176);
    originalBassButton.setBounds(82, 313, 88, 26);

    intensityLabel.setBounds(274, 101, 210, 18);
    intensitySlider.setBounds(306, 124, 88, 208);
    harmonicsLabel.setBounds(430, 129, 91, 17);
    harmonicsMeter.setBounds(456, 151, 38, 157);

    gainLabel.setBounds(548, 101, 116, 18);
    gainSlider.setBounds(559, 139, 96, 172);
    outputMeter.setBounds(690, 126, 72, 191);

    frequencyLabel.setBounds(365, 361, 100, 14);
    frequencySlider.setBounds(95, 365, 625, 53);
    bypassButton.setBounds(689, 39, 78, 25);
    statusLabel.setBounds(44, 423, 600, 15);
}

void HarmonicBassEnhancerAudioProcessorEditor::timerCallback()
{
    const auto snapshot = processor.getMeterSnapshot();
    outputMeter.setSnapshot(snapshot);
    originalBassMeter.setLevel(snapshot.originalBassDb);
    harmonicsMeter.setLevel(snapshot.harmonicsDb);
    originalBassButton.setButtonText(originalBassButton.getToggleState() ? "IN" : "OUT");
    repaint();
}

void HarmonicBassEnhancerAudioProcessorEditor::LevelMeter::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto rail = bounds.reduced(7.0f, 1.0f);
    g.setColour(faceInset);
    g.fillRoundedRectangle(rail, 4.0f);
    g.setColour(border.withAlpha(0.75f));
    g.drawRoundedRectangle(rail, 4.0f, 1.0f);

    constexpr float minDb = -48.0f;
    const auto ratio = juce::jlimit(0.0f, 1.0f, (levelDb - minDb) / (6.0f - minDb));
    const auto fillHeight = (rail.getHeight() - 4.0f) * ratio;
    if (fillHeight > 0.5f)
    {
        const auto fill = juce::Rectangle<float>(rail.getX() + 2.0f,
                                                  rail.getBottom() - 2.0f - fillHeight,
                                                  rail.getWidth() - 4.0f, fillHeight);
        g.setColour(colour.withAlpha(0.9f));
        g.fillRoundedRectangle(fill, 2.0f);
    }

    for (const auto db : { -36.0f, -24.0f, -12.0f, 0.0f })
    {
        const auto y = rail.getBottom() - 2.0f - (rail.getHeight() - 4.0f) * ((db - minDb) / (6.0f - minDb));
        g.setColour(textMuted.withAlpha(0.55f));
        g.drawHorizontalLine(static_cast<int>(y), rail.getX() - 2.0f, rail.getRight() + 2.0f);
    }
}

void HarmonicBassEnhancerAudioProcessorEditor::OutputMeter::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto top = bounds.getY() + 5.0f;
    const auto bottom = bounds.getBottom() - 16.0f;
    const auto height = bottom - top;
    const auto width = 21.0f;
    const auto leftX = bounds.getX() + 9.0f;
    const auto rightX = leftX + 30.0f;

    for (int channel = 0; channel < 2; ++channel)
    {
        const auto x = channel == 0 ? leftX : rightX;
        const auto db = juce::jlimit(-48.0f, 0.0f, snapshot.peakDb[static_cast<size_t>(channel)]);
        const auto heldDb = juce::jlimit(-48.0f, 0.0f, snapshot.peakHoldDb[static_cast<size_t>(channel)]);
        const auto ratio = (db + 48.0f) / 48.0f;
        const auto heldRatio = (heldDb + 48.0f) / 48.0f;
        g.setColour(faceInset);
        g.fillRoundedRectangle(x, top, width, height, 4.0f);
        const auto fillHeight = height * ratio;
        if (fillHeight > 0.5f)
        {
            const auto fill = juce::Rectangle<float>(x + 2.0f, bottom - fillHeight, width - 4.0f, fillHeight);
            g.setColour(snapshot.clipped ? red : amber);
            g.fillRoundedRectangle(fill, 3.0f);
        }
        const auto holdY = bottom - height * heldRatio;
        g.setColour(snapshot.clipped ? red : textMain);
        g.fillRoundedRectangle(x - 1.0f, holdY - 1.0f, width + 2.0f, 2.0f, 1.0f);
        g.setColour(textMuted);
        g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
        g.drawText(channel == 0 ? "L" : "R", static_cast<int>(x) - 2, static_cast<int>(bottom + 2.0f),
                   static_cast<int>(width + 4.0f), 12, juce::Justification::centred);
    }

    for (const auto db : { -36.0f, -24.0f, -12.0f })
    {
        const auto y = bottom - height * ((db + 48.0f) / 48.0f);
        g.setColour(border.withAlpha(0.8f));
        g.drawHorizontalLine(static_cast<int>(y), bounds.getX() + 4.0f, bounds.getRight() - 4.0f);
    }
    g.setColour(snapshot.clipped ? red : textMuted);
    g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
    g.drawText(snapshot.clipped ? "CLIP" : "OUT", getLocalBounds().withY(0).withHeight(12), juce::Justification::centred);
}

