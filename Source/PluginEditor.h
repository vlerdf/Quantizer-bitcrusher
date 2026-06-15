#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace QzColours
{
    inline juce::Colour bg()       { return juce::Colour (0xff121310); }
    inline juce::Colour panel()    { return juce::Colour (0xff1d1f1a); }
    inline juce::Colour panelLo()  { return juce::Colour (0xff171915); }
    inline juce::Colour ink()      { return juce::Colour (0xffe9e6dc); }
    inline juce::Colour inkDim()   { return juce::Colour (0x88e9e6dc); }
    inline juce::Colour inkFaint() { return juce::Colour (0x2ae9e6dc); }
    inline juce::Colour shadow()   { return juce::Colour (0xff050505); }
    inline juce::Colour coral()    { return juce::Colour (0xffff6b35); }
    inline juce::Colour teal()     { return juce::Colour (0xff2ad4b5); }
    inline juce::Colour amber()    { return juce::Colour (0xffffc53d); }
    inline juce::Colour red()      { return juce::Colour (0xffe5484d); }
}

class BoutiqueLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BoutiqueLookAndFeel();

    static juce::Font mono    (float height, bool bold = false);
    static juce::Font heading (float height);
    static void drawBlock (juce::Graphics& g, juce::Rectangle<float> r,
                           juce::Colour fill, float shadowOffset = 4.0f,
                           juce::Colour border = QzColours::ink());

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override;
    juce::Label* createSliderTextBox (juce::Slider& slider) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&,
                         bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;
};

class QuantizerbitcrusherAudioProcessorEditor : public juce::AudioProcessorEditor,
                                                public juce::Timer
{
public:
    QuantizerbitcrusherAudioProcessorEditor (QuantizerbitcrusherAudioProcessor&);
    ~QuantizerbitcrusherAudioProcessorEditor() override;

    void paint   (juce::Graphics&) override;
    void resized ()                override;
    void timerCallback ()          override;

private:
    QuantizerbitcrusherAudioProcessor& audioProcessor;

    juce::Slider driveSlider, bitsSlider, downsampleSlider, cutoffSlider, mixSlider, outputSlider;
    juce::Label  driveLabel,  bitsLabel,  downsampleLabel,  cutoffLabel,  mixLabel,  outputLabel;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> driveAttachment, bitsAttachment, downsampleAttachment,
                                     cutoffAttachment, mixAttachment,  outputAttachment;

    juce::TextButton bypassButton { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    // riempiti in resized(), letti in paint()
    juce::Rectangle<int> headerR, driveR, crushR, filterR, masterR, ledR, vuR;

    BoutiqueLookAndFeel boutiqueLookAndFeel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (QuantizerbitcrusherAudioProcessorEditor)
};
