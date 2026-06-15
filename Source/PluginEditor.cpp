#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace QzColours;

BoutiqueLookAndFeel::BoutiqueLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, bg());
    setColour (juce::TextButton::buttonColourId,          panel());
    setColour (juce::TextButton::buttonOnColourId,        coral());
    setColour (juce::TextButton::textColourOffId,         ink());
    setColour (juce::TextButton::textColourOnId,          shadow());
    setColour (juce::Label::textColourId,                 ink());
}

juce::Font BoutiqueLookAndFeel::mono (float height, bool bold)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(),
                                          height, bold ? juce::Font::bold : juce::Font::plain));
}

juce::Font BoutiqueLookAndFeel::heading (float height)
{
    return juce::Font (juce::FontOptions (height, juce::Font::bold));
}

// ombra secca senza blur, tipo stampa serigrafata
void BoutiqueLookAndFeel::drawBlock (juce::Graphics& g, juce::Rectangle<float> r,
                                     juce::Colour fill, float shadowOffset, juce::Colour border)
{
    if (shadowOffset > 0.0f)
    {
        g.setColour (shadow());
        g.fillRect (r.translated (shadowOffset, shadowOffset));
    }
    g.setColour (fill);
    g.fillRect (r);
    g.setColour (border);
    g.drawRect (r, 2.0f);
}

juce::Label* BoutiqueLookAndFeel::createSliderTextBox (juce::Slider&)
{
    auto* l = new juce::Label();
    l->setJustificationType (juce::Justification::centred);
    l->setColour (juce::Label::textColourId,       inkDim());
    l->setColour (juce::Label::backgroundColourId, panelLo());
    l->setColour (juce::Label::outlineColourId,    inkFaint());
    l->setFont (mono (11.0f, true));
    return l;
}

void BoutiqueLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider& slider)
{
    const auto  bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const float size   = juce::jmin (bounds.getWidth(), bounds.getHeight()) - 8.0f;
    const auto  knob   = bounds.withSizeKeepingCentre (size, size);
    const auto  c      = knob.getCentre();
    const float r      = size * 0.5f;

    const bool hot = slider.isMouseOverOrDragging() && slider.isEnabled();

    // tacche piu spesse a inizio, meta e fine corsa
    g.setColour (hot ? ink() : inkDim());
    for (int i = 0; i <= 10; ++i)
    {
        const float a  = rotaryStartAngle + (float) i / 10.0f * (rotaryEndAngle - rotaryStartAngle);
        const juce::Point<float> p1 (c.x + (r + 2.0f) * std::sin (a), c.y - (r + 2.0f) * std::cos (a));
        const juce::Point<float> p2 (c.x + (r + 5.0f) * std::sin (a), c.y - (r + 5.0f) * std::cos (a));
        g.drawLine ({ p1, p2 }, (i == 0 || i == 10 || i == 5) ? 1.8f : 1.0f);
    }

    auto face = slider.findColour (juce::Slider::thumbColourId);
    if (! slider.isEnabled()) face = face.withAlpha (0.4f);

    g.setColour (shadow());
    g.fillEllipse (knob.translated (2.5f, 2.5f));
    g.setColour (face);
    g.fillEllipse (knob);
    g.setColour (slider.isEnabled() ? ink() : inkDim());
    g.drawEllipse (knob, hot ? 2.6f : 2.0f);

    // lancetta: scura sui knob chiari, chiara su quelli scuri, altrimenti sparisce
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const juce::Point<float> tip  (c.x + (r - 3.0f) * std::sin (angle), c.y - (r - 3.0f) * std::cos (angle));
    const juce::Point<float> base (c.x + r * 0.25f  * std::sin (angle), c.y - r * 0.25f  * std::cos (angle));

    g.setColour (face.getPerceivedBrightness() > 0.5f ? shadow() : ink());
    g.drawLine ({ base, tip }, 2.6f);
}

void BoutiqueLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button,
                                                const juce::Colour& backgroundColour,
                                                bool highlighted, bool down)
{
    auto r = button.getLocalBounds().toFloat().reduced (1.0f);

    auto fill = backgroundColour;
    if (button.getToggleState()) fill = button.findColour (juce::TextButton::buttonOnColourId);
    if (down)
    {
        fill = fill.brighter (0.15f);
        r.translate (2.0f, 2.0f);
    }

    g.setColour (fill);
    g.fillRect (r);
    g.setColour (highlighted && ! down ? coral() : ink());
    g.drawRect (r, 2.0f);
}

void BoutiqueLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool down)
{
    g.setFont (getTextButtonFont (button, button.getHeight()));

    auto colour = button.findColour (button.getToggleState() ? juce::TextButton::textColourOnId
                                                             : juce::TextButton::textColourOffId);
    auto bgFill = button.getToggleState() ? button.findColour (juce::TextButton::buttonOnColourId)
                                          : button.findColour (juce::TextButton::buttonColourId);
    if (bgFill.getPerceivedBrightness() > 0.55f) colour = shadow();

    g.setColour (colour.withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.4f));

    auto area = button.getLocalBounds();
    if (down) area.translate (2, 2);
    g.drawText (button.getButtonText().toUpperCase(), area, juce::Justification::centred, true);
}

juce::Font BoutiqueLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return heading (juce::jmin (12.0f, (float) buttonHeight * 0.55f));
}

//==============================================================================
QuantizerbitcrusherAudioProcessorEditor::QuantizerbitcrusherAudioProcessorEditor (QuantizerbitcrusherAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&boutiqueLookAndFeel);
    setSize (800, 300);

    struct KnobConfig {
        juce::Slider* slider;
        juce::Label*  label;
        juce::String  labelText;
        juce::String  paramID;
        std::unique_ptr<SliderAttachment>& attachment;
        juce::Colour  accent;
    };

    std::vector<KnobConfig> configs = {
        { &driveSlider,      &driveLabel,      "DRIVE",      "drive",      driveAttachment,      coral() },
        { &bitsSlider,       &bitsLabel,       "BIT DEPTH",  "bits",       bitsAttachment,       amber() },
        { &downsampleSlider, &downsampleLabel, "DOWNSAMPLE", "downsample", downsampleAttachment, amber() },
        { &cutoffSlider,     &cutoffLabel,     "LP FILTER",  "cutoff",     cutoffAttachment,     ink()   },
        { &mixSlider,        &mixLabel,        "MIX",        "mix",        mixAttachment,        teal()  },
        { &outputSlider,     &outputLabel,     "OUTPUT",     "output",     outputAttachment,     coral() }
    };

    for (auto& conf : configs)
    {
        conf.slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        conf.slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
        conf.slider->setMouseDragSensitivity (160);
        conf.slider->setLookAndFeel (&boutiqueLookAndFeel);
        conf.slider->setColour (juce::Slider::thumbColourId, conf.accent);
        addAndMakeVisible (conf.slider);

        conf.label->setText (conf.labelText, juce::dontSendNotification);
        conf.label->setJustificationType (juce::Justification::centred);
        conf.label->setFont (BoutiqueLookAndFeel::heading (10.0f));
        conf.label->setColour (juce::Label::textColourId, ink());
        conf.label->setInterceptsMouseClicks (false, false);
        addAndMakeVisible (conf.label);

        conf.attachment = std::make_unique<SliderAttachment> (audioProcessor.getAPVTS(), conf.paramID, *conf.slider);

        if (auto* param = audioProcessor.getAPVTS().getParameter (conf.paramID))
            conf.slider->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    }

    bypassButton.setClickingTogglesState (true);
    bypassButton.setColour (juce::TextButton::buttonOnColourId, red());
    bypassButton.setLookAndFeel (&boutiqueLookAndFeel);
    addAndMakeVisible (bypassButton);

    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.getAPVTS(), "bypass", bypassButton);

    startTimerHz (30);
}

QuantizerbitcrusherAudioProcessorEditor::~QuantizerbitcrusherAudioProcessorEditor()
{
    // togliere il lnf da tutto prima che muoia, se no JUCE si lamenta in console
    driveSlider.setLookAndFeel      (nullptr);
    bitsSlider.setLookAndFeel       (nullptr);
    downsampleSlider.setLookAndFeel (nullptr);
    cutoffSlider.setLookAndFeel     (nullptr);
    mixSlider.setLookAndFeel        (nullptr);
    outputSlider.setLookAndFeel     (nullptr);
    bypassButton.setLookAndFeel     (nullptr);
    setLookAndFeel                  (nullptr);
}

void QuantizerbitcrusherAudioProcessorEditor::timerCallback() { repaint(); }

//==============================================================================
void QuantizerbitcrusherAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg());

    {
        auto r = headerR.reduced (12, 6);

        g.setColour (ink());
        g.setFont (BoutiqueLookAndFeel::heading (22.0f));
        g.drawText ("QUANTIZER", r, juce::Justification::centredLeft);

        g.setFont (BoutiqueLookAndFeel::mono (11.0f, true));
        g.setColour (coral());
        g.drawText ("BITCRUSHER", r.translated (132, 4), juce::Justification::centredLeft);


        g.setColour (inkFaint());
        g.fillRect (headerR.withTop (headerR.getBottom() - 2).reduced (12, 0));

        g.setColour (inkDim().withAlpha (0.35f));
        g.setFont (BoutiqueLookAndFeel::mono (10.0f));
        g.drawText ("vlerdf", r, juce::Justification::centredRight);
    }

    auto section = [&g] (juce::Rectangle<int> rect, const char* title, juce::Colour accent)
    {
        BoutiqueLookAndFeel::drawBlock (g, rect.toFloat(), panel(), 4.0f);
        g.setColour (accent);
        g.fillRect (rect.getX() + 2, rect.getY() + 2, 4, rect.getHeight() - 4);
        g.setColour (ink());
        g.setFont (BoutiqueLookAndFeel::heading (11.0f));
        g.drawText (title, rect.getX() + 13, rect.getY() + 3, rect.getWidth() - 20, 12,
                    juce::Justification::centredLeft);
    };

    section (driveR,  "PRE-DRIVE", coral());
    section (crushR,  "BIT CRUSH", amber());
    section (filterR, "LP FILTER", ink());
    section (masterR, "MASTER",    coral());

    // led del bit depth, 8 segmenti sul range 2..24
    g.setColour (panelLo());
    g.fillRect (ledR.toFloat());
    g.setColour (inkFaint());
    g.drawRect (ledR.toFloat(), 1.0f);

    auto bitsVal = audioProcessor.getAPVTS().getRawParameterValue ("bits")->load();
    constexpr float bitsMin = 2.0f, bitsMax = 24.0f;
    int activeLeds = juce::jlimit (0, 8,
                                   (int) std::round ((bitsVal - bitsMin) / (bitsMax - bitsMin) * 8.0f));

    auto ledBody  = ledR.reduced (4, 3);
    const int numStrip = 9;
    auto segRow   = ledBody.withTrimmedBottom (numStrip);
    auto numRow   = ledBody.removeFromBottom  (numStrip);

    const float gapL = 3.0f;
    const float segW = ((float) segRow.getWidth() - gapL * 7.0f) / 8.0f;

    g.setFont (BoutiqueLookAndFeel::mono (8.0f));
    for (int i = 0; i < 8; ++i)
    {
        auto seg = juce::Rectangle<float> ((float) segRow.getX() + (float) i * (segW + gapL),
                                           (float) segRow.getY(), segW, (float) segRow.getHeight());
        bool isLit = (i < activeLeds);
        g.setColour (isLit ? amber() : ink().withAlpha (0.10f));
        g.fillRect (seg);
        g.setColour (isLit ? ink() : inkFaint());
        g.drawRect (seg, 1.0f);

        g.setColour (inkDim());
        g.drawText (juce::String (i + 1), (int) seg.getX(), numRow.getY(),
                    (int) seg.getWidth(), numRow.getHeight(), juce::Justification::centred);
    }

    // VU
    auto vu = vuR.toFloat();

    g.setColour (ink());
    g.setFont (BoutiqueLookAndFeel::heading (9.0f));
    g.drawText ("LEVEL", vu.removeFromTop (12.0f), juce::Justification::centred);
    vu.removeFromTop (2.0f);

    g.setColour (panelLo());
    g.fillRect (vu);
    g.setColour (inkFaint());
    g.drawRect (vu, 1.0f);

    float level = audioProcessor.getOutputLevel();
    int activeSegments = juce::jlimit (0, 10, (int) std::round (std::sqrt (level) * 10.0f)); // sqrt al posto di un vero dB, si legge meglio in basso

    constexpr int segs = 10;
    const float segGap  = 2.0f;
    const float colInner = 2.0f;
    const float segH = (vu.getHeight() - colInner * 2.0f - segGap * (segs - 1)) / (float) segs;

    for (int s = 0; s < segs; ++s)
    {
        const float segY = vu.getBottom() - colInner - segH - (float) s * (segH + segGap);
        auto seg = juce::Rectangle<float> (vu.getX() + colInner, segY,
                                           vu.getWidth() - colInner * 2.0f, segH);

        juce::Colour segColour = (s < 6) ? teal() : (s < 8) ? amber() : red();
        bool isLit = (s < activeSegments);
        g.setColour (isLit ? segColour : segColour.withAlpha (0.12f));
        g.fillRect (seg);
    }
}

//==============================================================================
void QuantizerbitcrusherAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    headerR = area.removeFromTop (44);
    area.reduce (12, 0);
    area.removeFromBottom (12);

    const int gap = 8;
    driveR  = area.removeFromLeft (150);  area.removeFromLeft (gap);
    crushR  = area.removeFromLeft (250);  area.removeFromLeft (gap);
    filterR = area.removeFromLeft (118);  area.removeFromLeft (gap);
    masterR = area;

    auto bodyOf = [] (juce::Rectangle<int> panel)
    {
        return panel.reduced (10).withTrimmedTop (12);
    };

    auto placeKnob = [] (juce::Rectangle<int> cell, juce::Label& label, juce::Slider& slider)
    {
        label.setBounds  (cell.removeFromTop (16));
        slider.setBounds (cell);
    };

    {
        auto b = bodyOf (driveR);
        auto bypassRow = b.removeFromBottom (24);
        b.removeFromBottom (8);
        placeKnob (b, driveLabel, driveSlider);
        bypassButton.setBounds (bypassRow.withSizeKeepingCentre (juce::jmin (104, bypassRow.getWidth()), 22));
    }
    {
        auto b = bodyOf (crushR);
        ledR = b.removeFromBottom (34);
        b.removeFromBottom (6);
        auto left = b.removeFromLeft (b.getWidth() / 2);
        placeKnob (left, bitsLabel,       bitsSlider);
        placeKnob (b,    downsampleLabel, downsampleSlider);
    }
    {
        auto b = bodyOf (filterR);
        placeKnob (b, cutoffLabel, cutoffSlider);
    }
    {
        auto b = bodyOf (masterR);
        vuR = b.removeFromRight (40);
        b.removeFromRight (8);
        auto left = b.removeFromLeft (b.getWidth() / 2);
        placeKnob (left, mixLabel,    mixSlider);
        placeKnob (b,    outputLabel, outputSlider);
    }
}
