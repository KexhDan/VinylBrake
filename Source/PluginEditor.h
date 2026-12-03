#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

#include <memory>

//==============================================================================
class VinylBrakeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VinylBrakeLookAndFeel();

    void setSkin (int newSkin);
    int getSkin() const noexcept { return skin; }

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;

private:
    int skin = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VinylBrakeLookAndFeel)
};

//==============================================================================
/** Small round colour swatch used by the SKINS selector. */
class SkinSwatch : public juce::Button
{
public:
    SkinSwatch (int swatchIndex, juce::Colour swatchColour, const juce::String& tooltip);

    void paintButton (juce::Graphics&, bool isMouseOverButton, bool isButtonDown) override;

    const int index;
    const juce::Colour swatchColour;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SkinSwatch)
};

//==============================================================================
class VinylBrakeAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit VinylBrakeAudioProcessorEditor (VinylBrakeAudioProcessor&);
    ~VinylBrakeAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawVinyl (juce::Graphics&, juce::Rectangle<float> area);
    void applySkin (int newSkin);

    struct Knob
    {
        juce::Label label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        explicit Knob (const juce::String& name, bool big = false);
    };

    VinylBrakeAudioProcessor& processorRef;
    VinylBrakeLookAndFeel lookAndFeel;

    Knob stopKnob  { "STOP", true };
    Knob rangeKnob { "RANGE" };
    Knob cutoffKnob { "FILTER" };
    Knob resoKnob { "RESO" };
    Knob smoothKnob { "SMOOTHNESS" };

    juce::Label skinLabel;
    juce::Label skinValueLabel;
    juce::OwnedArray<SkinSwatch> skinButtons;
    int currentSkin = 0;

    float discAngle = 0.0f;
    double lastTimeMs = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VinylBrakeAudioProcessorEditor)
};
