#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"

#include <memory>

//==============================================================================
class VinylBrakeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VinylBrakeLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float minSliderPos, float maxSliderPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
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
    void drawOrangeStripes (juce::Graphics&, juce::Rectangle<float> area);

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
    Knob rangeKnob { "RANGO" };
    Knob cutoffKnob { "FILTRO" };
    Knob resoKnob { "RESO" };
    Knob smoothKnob { "SUAVE" };

    float discAngle = 0.0f;
    double lastTimeMs = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VinylBrakeAudioProcessorEditor)
};
