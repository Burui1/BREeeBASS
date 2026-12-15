#include "PluginEditor.h"

namespace
{
const auto bgDark      = juce::Colour::fromRGB(11, 16, 24);
const auto bgPanel     = juce::Colour::fromRGB(20, 29, 41);
const auto bgInset     = juce::Colour::fromRGB(13, 20, 30);
const auto borderCol   = juce::Colour::fromRGB(54, 72, 92);
const auto textMain    = juce::Colour::fromRGB(236, 241, 246);
const auto textMuted   = juce::Colour::fromRGB(136, 154, 172);
const auto cyanAccent  = juce::Colour::fromRGB(56, 189, 248);
const auto amberAccent = juce::Colour::fromRGB(245, 158, 66);
const auto tealAccent  = juce::Colour::fromRGB(52, 211, 153);
const auto redAccent   = juce::Colour::fromRGB(248, 113, 113);

class PhantomLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    PhantomLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId, textMain);
        setColour(juce::Slider::textBoxBackgroundColourId, bgInset);
        setColour(juce::Slider::textBoxOutlineColourId, borderCol.withAlpha(0.7f));
        setColour(juce::ToggleButton::textColourId, textMain);
        setColour(juce::ToggleButton::tickColourId, tealAccent);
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

        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour(bgInset);
        g.strokePath(bgArc, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour(tealAccent.withAlpha(0.25f));
        g.strokePath(valArc, juce::PathStrokeType(9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(tealAccent);
        g.strokePath(valArc, juce::PathStrokeType(4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float innerR = radius - 9.0f;
        juce::ColourGradient knobGrad(bgPanel.brighter(0.18f), cx, cy - innerR,
                                      bgInset, cx, cy + innerR, false);
        g.setGradientFill(knobGrad);
        g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

        g.setColour(borderCol);
        g.drawEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.2f);

        juce::Path pointer;
        pointer.addRoundedRectangle(-1.6f, -radius * 0.68f, 3.2f, radius * 0.45f, 1.6f);
        g.setColour(tealAccent);
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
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

            g.setColour(bgInset);
            g.fillRoundedRectangle(cx - 8.0f, top, 16.0f, bottom - top, 8.0f);
            g.setColour(borderCol.withAlpha(0.75f));
            g.drawRoundedRectangle(cx - 8.0f, top, 16.0f, bottom - top, 8.0f, 1.0f);

            g.setColour(amberAccent.withAlpha(0.28f));
            g.fillRoundedRectangle(cx - 6.0f, sliderPos, 12.0f, bottom - sliderPos, 5.0f);
            g.setColour(amberAccent.withAlpha(0.85f));
            g.fillRoundedRectangle(cx - 3.5f, sliderPos, 7.0f, bottom - sliderPos, 3.5f);

            g.setColour(textMain);
            g.fillRoundedRectangle(cx - 17.0f, sliderPos - 7.0f, 34.0f, 14.0f, 5.0f);
            g.setColour(amberAccent);
            g.drawRoundedRectangle(cx - 17.0f, sliderPos - 7.0f, 34.0f, 14.0f, 5.0f, 1.5f);
            juce::ignoreUnused(minSliderPos, maxSliderPos, slider);
            return;
        }

        if (style == juce::Slider::LinearHorizontal)
        {
            const auto left = static_cast<float>(x) + 8.0f;
            const auto right = static_cast<float>(x + width) - 8.0f;
            const auto cy = static_cast<float>(y + 15);

            g.setColour(bgInset);
            g.fillRoundedRectangle(left, cy - 3.5f, right - left, 7.0f, 3.5f);
            g.setColour(borderCol.withAlpha(0.75f));
            g.drawRoundedRectangle(left, cy - 3.5f, right - left, 7.0f, 3.5f, 1.0f);

            g.setColour(cyanAccent.withAlpha(0.30f));
            g.fillRoundedRectangle(left, cy - 4.0f, sliderPos - left, 8.0f, 4.0f);
            g.setColour(cyanAccent);
            g.fillRoundedRectangle(left, cy - 2.0f, sliderPos - left, 4.0f, 2.0f);

            g.setColour(textMain);
            g.fillEllipse(sliderPos - 7.5f, cy - 7.5f, 15.0f, 15.0f);
            g.setColour(cyanAccent);
            g.drawEllipse(sliderPos - 7.5f, cy - 7.5f, 15.0f, 15.0f, 2.0f);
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
        const auto accent = button.getName() == "Bypass" ? amberAccent
                          : (button.getName() == "OS" || button.getName() == "LIM" ? tealAccent : cyanAccent);

        g.setColour(active ? accent.withAlpha(0.22f) : bgInset);
        g.fillRoundedRectangle(bounds, 6.0f);
        g.setColour(active || isHighlighted || isDown ? accent : borderCol);
        g.drawRoundedRectangle(bounds, 6.0f, 1.2f);
        g.setColour(active ? accent : textMuted);
        g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(4),
                         juce::Justification::centred, 1);
    }
};
}

HarmonicBassEnhancerAudioProcessorEditor::HarmonicBassEnhancerAudioProcessorEditor(
    HarmonicBassEnhancerAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    lookAndFeel = std::make_unique<PhantomLookAndFeel>();
    setLookAndFeel(lookAndFeel.get());

    auto setupLabel = [this](juce::Label& lbl, const juce::String& text, juce::Colour col, float size = 10.5f)
    {
        lbl.setText(text, juce::dontSendNotification);
        lbl.setJustificationType(juce::Justification::centred);
        lbl.setColour(juce::Label::textColourId, col);
        lbl.setFont(juce::Font(juce::FontOptions(size, juce::Font::bold)));
        addAndMakeVisible(lbl);
    };

    setupLabel(originalBassLabel, "ORIGINAL BASS", textMuted);
    setupLabel(intensityLabel, "INTENSITY", amberAccent, 11.5f);
    setupLabel(harmonicsLabel, "HARMONICS", textMuted);
    setupLabel(gainLabel, "GAIN", textMuted);
    setupLabel(frequencyLabel, "FREQUENCY", cyanAccent);

    statusLabel.setText(juce::CharPointer_UTF8("BREee AUDIO  \xc2\xb7  PSYCHOACOUSTIC HARMONIC ENHANCEMENT"), juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centredLeft);
    statusLabel.setColour(juce::Label::textColourId, textMuted.withAlpha(0.8f));
    statusLabel.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    addAndMakeVisible(statusLabel);

    intensitySlider.setSliderStyle(juce::Slider::LinearVertical);
    intensitySlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 66, 22);
    intensitySlider.setTextValueSuffix(" dB");
    addAndMakeVisible(intensitySlider);

    gainSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    gainSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 22);
    gainSlider.setTextValueSuffix(" dB");
    addAndMakeVisible(gainSlider);

    frequencySlider.setSliderStyle(juce::Slider::LinearHorizontal);
    frequencySlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 78, 22);
    frequencySlider.setTextValueSuffix(" Hz");
    addAndMakeVisible(frequencySlider);

    originalBassButton.setButtonText("IN");
    addAndMakeVisible(originalBassButton);

    oversampleButton.setName("OS");
    oversampleButton.setButtonText("OS: 2X");
    addAndMakeVisible(oversampleButton);

    limiterButton.setName("LIM");
    limiterButton.setButtonText("LIM: ON");
    addAndMakeVisible(limiterButton);

    bypassButton.setName("Bypass");
    bypassButton.setButtonText("BYPASS");
    addAndMakeVisible(bypassButton);

    outputMeter.onResetClicked = [this]()
    {
        processor.resetOutputMeters();
    };
    outputMeter.setTooltip("Click to reset Peak Hold & Clip");

    addAndMakeVisible(originalBassMeter);
    addAndMakeVisible(harmonicsMeter);
    addAndMakeVisible(outputMeter);

    frequencyAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "frequency", frequencySlider);
    intensityAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "intensity", intensitySlider);
    gainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, "gain", gainSlider);
    originalBassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.parameters, "originalBass", originalBassButton);
    oversampleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.parameters, "oversample4x", oversampleButton);
    limiterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.parameters, "limiterOn", limiterButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.parameters, "bypass", bypassButton);

    setSize(800, 460);
    startTimerHz(30);
}

HarmonicBassEnhancerAudioProcessorEditor::~HarmonicBassEnhancerAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void HarmonicBassEnhancerAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bgDark);

    const auto chassis = getLocalBounds().toFloat().reduced(14.0f);
    juce::ColourGradient chassisGrad(bgPanel.brighter(0.05f), chassis.getCentreX(), chassis.getY(),
                                     bgDark.brighter(0.04f), chassis.getCentreX(), chassis.getBottom(), false);
    g.setGradientFill(chassisGrad);
    g.fillRoundedRectangle(chassis, 14.0f);
    g.setColour(borderCol.withAlpha(0.7f));
    g.drawRoundedRectangle(chassis, 14.0f, 1.2f);

    juce::ColourGradient glow(amberAccent.withAlpha(0.08f), 390.0f, 220.0f,
                              juce::Colours::transparentBlack, 390.0f, 380.0f, true);
    g.setGradientFill(glow);
    g.fillRoundedRectangle(chassis, 14.0f);

    g.setColour(cyanAccent);
    g.fillRoundedRectangle(34.0f, 34.0f, 4.0f, 42.0f, 2.0f);

    g.setColour(textMain);
    g.setFont(juce::Font(juce::FontOptions(22.0f, juce::Font::bold)));
    g.drawText("BREee  PHANTOMBASS", 48, 32, 340, 26, juce::Justification::centredLeft);

    g.setColour(textMuted);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText(juce::CharPointer_UTF8("HARMONIC BASS ENHANCER  \xc2\xb7  VST3"), 48, 58, 320, 16, juce::Justification::centredLeft);

    const auto active = !bypassButton.getToggleState();
    g.setColour(active ? tealAccent : amberAccent);
    g.fillEllipse(432.0f, 47.0f, 8.0f, 8.0f);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText(active ? "ACTIVE" : "BYPASSED", 445, 42, 70, 18, juce::Justification::centredLeft);

    g.setColour(borderCol.withAlpha(0.55f));
    g.drawVerticalLine(220, 98.0f, 324.0f);
    g.drawVerticalLine(534, 98.0f, 324.0f);
    g.drawVerticalLine(673, 98.0f, 324.0f);

    g.setColour(textMuted);
    g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
    g.drawText("+6", 66, 132, 24, 12, juce::Justification::centredRight);
    g.drawText("0", 66, 166, 24, 12, juce::Justification::centredRight);
    g.drawText("-12", 66, 234, 24, 12, juce::Justification::centredRight);
    g.drawText("-24", 66, 298, 24, 12, juce::Justification::centredRight);

    g.drawText("+24", 247, 133, 32, 12, juce::Justification::centredRight);
    g.drawText("0", 247, 213, 32, 12, juce::Justification::centredRight);
    g.drawText("-24", 247, 291, 32, 12, juce::Justification::centredRight);

    g.drawText("+24", 418, 149, 28, 12, juce::Justification::centredRight);
    g.drawText("0", 418, 224, 28, 12, juce::Justification::centredRight);
    g.drawText("-24", 418, 298, 28, 12, juce::Justification::centredRight);

    g.drawText("0", 545, 140, 24, 12, juce::Justification::centredRight);
    g.drawText("-inf", 540, 286, 29, 12, juce::Justification::centredRight);

    g.setColour(cyanAccent.withAlpha(0.45f));
    g.drawHorizontalLine(356, 48.0f, 752.0f);
    g.setColour(textMuted);
    g.drawText("32 Hz", 50, 386, 55, 12, juce::Justification::centredLeft);
    g.drawText("256 Hz", 695, 386, 55, 12, juce::Justification::centredRight);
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
    outputMeter.setBounds(686, 118, 80, 214);

    frequencyLabel.setBounds(350, 360, 100, 14);
    frequencySlider.setBounds(95, 366, 610, 52);

    limiterButton.setBounds(524, 38, 74, 26);
    oversampleButton.setBounds(606, 38, 70, 26);
    bypassButton.setBounds(686, 38, 78, 26);
    statusLabel.setBounds(48, 424, 620, 15);
}

void HarmonicBassEnhancerAudioProcessorEditor::timerCallback()
{
    const auto snapshot = processor.getMeterSnapshot();
    outputMeter.setSnapshot(snapshot);
    originalBassMeter.setLevel(snapshot.originalBassDb);
    harmonicsMeter.setLevel(snapshot.harmonicsDb);
    originalBassButton.setButtonText(originalBassButton.getToggleState() ? "IN" : "OUT");
    oversampleButton.setButtonText(oversampleButton.getToggleState() ? "OS: 4X" : "OS: 2X");
    limiterButton.setButtonText(limiterButton.getToggleState() ? "LIM: ON" : "LIM: OFF");
    repaint();
}

void HarmonicBassEnhancerAudioProcessorEditor::LevelMeter::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto rail = bounds.reduced(7.0f, 1.0f);
    g.setColour(bgInset);
    g.fillRoundedRectangle(rail, 5.0f);
    g.setColour(borderCol.withAlpha(0.75f));
    g.drawRoundedRectangle(rail, 5.0f, 1.0f);

    const float span = juce::jmax(1.0f, maxDb - minDb);
    const auto ratio = juce::jlimit(0.0f, 1.0f, (levelDb - minDb) / span);
    const auto fillHeight = (rail.getHeight() - 4.0f) * ratio;
    if (fillHeight > 0.5f)
    {
        const auto fill = juce::Rectangle<float>(rail.getX() + 2.0f,
                                                  rail.getBottom() - 2.0f - fillHeight,
                                                  rail.getWidth() - 4.0f, fillHeight);
        g.setColour(colour.withAlpha(0.92f));
        g.fillRoundedRectangle(fill, 3.0f);
    }

    for (const auto db : tickMarks)
    {
        const auto y = rail.getBottom() - 2.0f - (rail.getHeight() - 4.0f) * ((db - minDb) / span);
        g.setColour(textMuted.withAlpha(0.45f));
        g.drawHorizontalLine(static_cast<int>(y), rail.getX() - 2.0f, rail.getRight() + 2.0f);
    }
}

void HarmonicBassEnhancerAudioProcessorEditor::OutputMeter::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto top = bounds.getY() + 16.0f;
    const auto bottom = bounds.getBottom() - 32.0f;
    const auto height = bottom - top;
    const auto width = 20.0f;
    const auto leftX = bounds.getX() + 13.0f;
    const auto rightX = leftX + 29.0f;

    for (int channel = 0; channel < 2; ++channel)
    {
        const auto x = channel == 0 ? leftX : rightX;
        const auto db = juce::jlimit(-48.0f, 0.0f, snapshot.peakDb[static_cast<size_t>(channel)]);
        const auto heldDb = juce::jlimit(-48.0f, 0.0f, snapshot.peakHoldDb[static_cast<size_t>(channel)]);
        const auto ratio = (db + 48.0f) / 48.0f;
        const auto heldRatio = (heldDb + 48.0f) / 48.0f;

        g.setColour(bgInset);
        g.fillRoundedRectangle(x, top, width, height, 4.0f);

        const auto fillHeight = height * ratio;
        if (fillHeight > 0.5f)
        {
            const auto fill = juce::Rectangle<float>(x + 2.0f, bottom - fillHeight, width - 4.0f, fillHeight);
            g.setColour(snapshot.clipped ? redAccent : (snapshot.peakWarning ? amberAccent.brighter(0.25f) : amberAccent));
            g.fillRoundedRectangle(fill, 3.0f);
        }

        const auto holdY = bottom - height * heldRatio;
        g.setColour(snapshot.clipped ? redAccent : textMain);
        g.fillRoundedRectangle(x - 1.0f, holdY - 1.0f, width + 2.0f, 2.0f, 1.0f);

        g.setColour(textMuted);
        g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
        g.drawText(channel == 0 ? "L" : "R", static_cast<int>(x) - 2, static_cast<int>(bottom + 2.0f),
                   static_cast<int>(width + 4.0f), 12, juce::Justification::centred);
    }

    for (const auto db : { -36.0f, -24.0f, -12.0f })
    {
        const auto y = bottom - height * ((db + 48.0f) / 48.0f);
        g.setColour(borderCol.withAlpha(0.7f));
        g.drawHorizontalLine(static_cast<int>(y), bounds.getX() + 4.0f, bounds.getRight() - 4.0f);
    }

    g.setColour(snapshot.clipped ? redAccent : (snapshot.peakWarning ? amberAccent : textMuted));
    g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
    g.drawText(snapshot.clipped ? "CLIP" : (snapshot.peakWarning ? "WARN" : "OUT"),
               getLocalBounds().withY(0).withHeight(14), juce::Justification::centred);

    // Gain Reduction readout below L/R labels
    const float gr = snapshot.limiterGrDb;
    g.setColour(gr < -0.1f ? redAccent : textMuted);
    g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
    g.drawText(gr < -0.1f ? ("GR " + juce::String(gr, 1) + "dB") : "GR 0.0dB",
               getLocalBounds().withY(static_cast<int>(bottom + 15.0f)).withHeight(14),
               juce::Justification::centred);
}

