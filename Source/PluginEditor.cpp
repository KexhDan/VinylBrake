#include "PluginEditor.h"

#include <cmath>

//==============================================================================
static juce::Colour bgDark()     { return juce::Colour::fromRGB (18, 18, 20); }
static juce::Colour panelDark()  { return juce::Colour::fromRGB (28, 28, 32); }
static juce::Colour amber()      { return juce::Colour::fromRGB (255, 164, 60); }
static juce::Colour amberHot()   { return juce::Colour::fromRGB (255, 214, 140); }
static juce::Colour dimText()    { return juce::Colour::fromRGB (140, 140, 150); }

//==============================================================================
VinylBrakeLookAndFeel::VinylBrakeLookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId, amber());
    setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour::fromRGB (55, 55, 60));
    setColour (juce::Slider::thumbColourId, amberHot());
    setColour (juce::Slider::trackColourId, amber());
    setColour (juce::Slider::backgroundColourId, juce::Colour::fromRGB (45, 45, 52));
    setColour (juce::Label::textColourId, juce::Colours::white);
}

void VinylBrakeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                              juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centre = bounds.getCentre();
    auto rx = centre.x - radius;
    auto ry = centre.y - radius;
    auto rw = radius * 2.0f;
    auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour (juce::Colour::fromRGB (38, 38, 44));
    g.fillEllipse (rx, ry, rw, rw);

    g.setColour (juce::Colour::fromRGB (70, 70, 78));
    g.drawEllipse (rx, ry, rw, rw, 2.0f);

    juce::Path valueArc;
    valueArc.addCentredArc (centre.x, centre.y, radius - 3.0f, radius - 3.0f,
                            0.0f, rotaryStartAngle, angle, true);
    g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
    g.strokePath (valueArc, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    juce::Path pointer;
    auto pointerLength = radius * 0.62f;
    auto pointerThickness = 3.0f;
    pointer.addRectangle (-pointerThickness * 0.5f, -radius + 6.0f, pointerThickness, pointerLength);
    g.setColour (amberHot());
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));

    g.setColour (juce::Colour::fromRGB (22, 22, 26));
    g.fillEllipse (centre.x - 5.0f, centre.y - 5.0f, 10.0f, 10.0f);
}

void VinylBrakeLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float, float,
                                              juce::Slider::SliderStyle, juce::Slider& slider)
{
    auto track = juce::Rectangle<float> ((float) x + 6.0f, (float) y + (float) height * 0.5f - 3.0f,
                                         (float) width - 12.0f, 6.0f);
    g.setColour (slider.findColour (juce::Slider::backgroundColourId));
    g.fillRoundedRectangle (track, 3.0f);

    auto filled = track.withWidth (juce::jmax (0.0f, sliderPos - track.getX()));
    g.setColour (slider.findColour (juce::Slider::trackColourId));
    g.fillRoundedRectangle (filled, 3.0f);

    g.setColour (amberHot());
    g.fillEllipse (sliderPos - 6.0f, track.getCentreY() - 6.0f, 12.0f, 12.0f);
}

//==============================================================================
VinylBrakeAudioProcessorEditor::Knob::Knob (const juce::String& name, bool big)
    : label ({}, name)
{
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, dimText());
    label.setFont (juce::FontOptions (big ? 14.0f : 12.0f, juce::Font::bold));

    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, big ? 72 : 58, 18);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour::fromRGB (24, 24, 28));
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                juce::MathConstants<float>::pi * 2.8f, true);
}

//==============================================================================
VinylBrakeAudioProcessorEditor::VinylBrakeAudioProcessorEditor (VinylBrakeAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&lookAndFeel);
    setSize (760, 420);

    auto setup = [this] (Knob& k, const juce::String& paramId)
    {
        addAndMakeVisible (k.label);
        addAndMakeVisible (k.slider);
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processorRef.apvts, paramId, k.slider);
    };

    setup (stopKnob,   "stop");
    setup (rangeKnob,  "range");
    setup (cutoffKnob, "cutoff");
    setup (resoKnob,   "resonance");
    setup (smoothKnob, "smooth");
    setup (mixKnob,    "mix");
    setup (outKnob,    "output");

    stopKnob.slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour::fromRGB (255, 90, 60));

    lastTimeMs = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (30);
}

VinylBrakeAudioProcessorEditor::~VinylBrakeAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VinylBrakeAudioProcessorEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const double dt = juce::jlimit (0.0, 0.1, (now - lastTimeMs) / 1000.0);
    lastTimeMs = now;

    const float speed = processorRef.getCurrentSpeed();
    discAngle += (float) (dt * speed * juce::MathConstants<double>::twoPi * 0.55); // ~33 RPM a speed=1
    if (discAngle > juce::MathConstants<float>::twoPi)
        discAngle -= juce::MathConstants<float>::twoPi;

    repaint();
}

//==============================================================================
void VinylBrakeAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bgDark());

    auto bounds = getLocalBounds().toFloat();

    // Cabecera
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("VINYL BRAKE", bounds.removeFromTop (52.0f).reduced (24.0f, 8.0f),
                juce::Justification::centredLeft, false);

    g.setColour (dimText());
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("Gira la perilla STOP para frenar el disco, bajar el pitch y cerrar el filtro.",
                getLocalBounds().removeFromTop (52.0f).reduced (220.0f, 14.0f).withLeft (220),
                juce::Justification::centredLeft, false);

    // Panel vinilo
    auto vinylArea = bounds.removeFromLeft (300.0f).reduced (18.0f, 8.0f);
    g.setColour (panelDark());
    g.fillRoundedRectangle (vinylArea, 12.0f);
    drawVinyl (g, vinylArea.reduced (14.0f));

    // Panel controles
    auto controls = bounds.reduced (10.0f, 8.0f);
    g.setColour (panelDark());
    g.fillRoundedRectangle (controls, 12.0f);
}

void VinylBrakeAudioProcessorEditor::drawVinyl (juce::Graphics& g, juce::Rectangle<float> area)
{
    auto diameter = juce::jmin (area.getWidth(), area.getHeight()) * 0.92f;
    auto disc = juce::Rectangle<float> (diameter, diameter).withCentre (area.getCentre());

    // Sombra
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillEllipse (disc.translated (4.0f, 6.0f));

    // Disco
    g.setColour (juce::Colour::fromRGB (14, 14, 16));
    g.fillEllipse (disc);

    // Surcos
    g.setColour (juce::Colour::fromRGB (40, 40, 46));
    for (float r = diameter * 0.44f; r > diameter * 0.14f; r -= 7.0f)
        g.drawEllipse (disc.getCentreX() - r, disc.getCentreY() - r, r * 2.0f, r * 2.0f, 1.0f);

    // Brillo
    juce::ColourGradient shine (juce::Colours::white.withAlpha (0.08f), disc.getX(), disc.getY(),
                                juce::Colours::transparentBlack, disc.getRight(), disc.getBottom(), true);
    g.setGradientFill (shine);
    g.fillEllipse (disc);

    // Etiqueta central
    auto labelR = diameter * 0.22f;
    auto labelArea = juce::Rectangle<float> (labelR * 2.0f, labelR * 2.0f).withCentre (disc.getCentre());
    g.setColour (amber().withAlpha (0.9f));
    g.fillEllipse (labelArea);
    g.setColour (bgDark());
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawFittedText ("VINYL\nBRAKE", labelArea.toNearestInt(), juce::Justification::centred, 2);

    // Agujero
    g.setColour (bgDark());
    g.fillEllipse (disc.getCentreX() - 4.0f, disc.getCentreY() - 4.0f, 8.0f, 8.0f);

    // Marca de rotacion (linea en el disco)
    juce::Path marker;
    marker.addRectangle (-1.5f, -diameter * 0.44f, 3.0f, diameter * 0.12f);
    g.setColour (amberHot().withAlpha (0.85f));
    g.fillPath (marker, juce::AffineTransform::rotation (discAngle)
                            .translated (disc.getCentreX(), disc.getCentreY()));

    // Indicador de velocidad
    const float speed = processorRef.getCurrentSpeed();
    const float stopAmt = processorRef.getStopAmount();
    g.setColour (dimText());
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("Velocidad: " + juce::String (speed * 100.0f, 1) + "%   STOP: "
                    + juce::String (juce::roundToInt (stopAmt * 100.0f)) + "%",
                area.removeFromBottom (24.0f).toNearestInt(), juce::Justification::centred, false);
}

//==============================================================================
void VinylBrakeAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    bounds.removeFromTop (52); // cabecera
    bounds.removeFromLeft (300); // vinilo
    auto controls = bounds.reduced (18, 16);

    // Fila superior: STOP grande + 3 knobs
    auto top = controls.removeFromTop (190);
    auto stopArea = top.removeFromLeft (180);
    stopKnob.label.setBounds (stopArea.removeFromTop (20));
    stopKnob.slider.setBounds (stopArea.reduced (8));

    auto placeSmall = [] (juce::Rectangle<int> area, Knob& k)
    {
        k.label.setBounds (area.removeFromTop (18));
        k.slider.setBounds (area.reduced (4));
    };

    auto smallW = top.getWidth() / 3;
    placeSmall (top.removeFromLeft (smallW), rangeKnob);
    placeSmall (top.removeFromLeft (smallW), cutoffKnob);
    placeSmall (top, resoKnob);

    // Fila inferior
    controls.removeFromTop (8);
    auto bottom = controls.removeFromTop (150);
    auto bw = bottom.getWidth() / 3;
    placeSmall (bottom.removeFromLeft (bw), smoothKnob);
    placeSmall (bottom.removeFromLeft (bw), mixKnob);
    placeSmall (bottom, outKnob);
}
