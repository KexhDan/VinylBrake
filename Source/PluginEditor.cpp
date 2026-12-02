#include "PluginEditor.h"

#include <cmath>

//==============================================================================
namespace
{
    juce::Colour bgDark()      { return juce::Colour::fromRGB (14, 16, 22); }
    juce::Colour bgBlue()      { return juce::Colour::fromRGB (20, 28, 44); }
    juce::Colour panelDark()   { return juce::Colour::fromRGB (30, 37, 52); }
    juce::Colour panelLight()  { return juce::Colour::fromRGB (46, 55, 74); }
    juce::Colour steel()       { return juce::Colour::fromRGB (64, 70, 84); }
    juce::Colour orange()      { return juce::Colour::fromRGB (255, 138, 44); }
    juce::Colour orangeHot()   { return juce::Colour::fromRGB (255, 196, 118); }
    juce::Colour dimText()     { return juce::Colour::fromRGB (150, 160, 178); }
}

//==============================================================================
VinylBrakeLookAndFeel::VinylBrakeLookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId, orange());
    setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour::fromRGB (52, 58, 72));
    setColour (juce::Slider::thumbColourId, orangeHot());
    setColour (juce::Slider::trackColourId, orange());
    setColour (juce::Slider::backgroundColourId, juce::Colour::fromRGB (34, 40, 54));
    setColour (juce::Label::textColourId, juce::Colours::white);
}

void VinylBrakeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                              juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (7.0f);
    auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    auto centre = bounds.getCentre();
    auto rx = centre.x - radius;
    auto ry = centre.y - radius;
    auto rw = radius * 2.0f;
    auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Sombra exterior (profundidad)
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (rx + 2.0f, ry + 4.0f, rw, rw);
    g.setColour (juce::Colours::black.withAlpha (0.25f));
    g.fillEllipse (rx + 4.0f, ry + 7.0f, rw, rw);

    // Cuerpo metálico con degradado 3D
    juce::ColourGradient body (panelLight(), centre.x - radius * 0.5f, ry,
                               juce::Colour::fromRGB (16, 19, 27), centre.x + radius * 0.5f, ry + rw, false);
    body.addColour (0.50, steel());
    g.setGradientFill (body);
    g.fillEllipse (rx, ry, rw, rw);

    // Rehundido interior
    juce::ColourGradient recess (juce::Colours::black.withAlpha (0.35f), centre.x, ry + 3.0f,
                                 juce::Colours::transparentBlack, centre.x, centre.y, false);
    g.setGradientFill (recess);
    g.fillEllipse (rx + 4.0f, ry + 4.0f, rw - 8.0f, rw - 8.0f);

    // Bisel superior (luz)
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.drawEllipse (rx + 1.0f, ry + 1.0f, rw - 2.0f, rw - 2.0f, 1.6f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (rx, ry, rw, rw, 2.2f);

    // Arco de valor: halo + trazo brillante
    auto arcRadius = radius - 3.0f;
    juce::Path valueArc;
    valueArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius,
                            0.0f, rotaryStartAngle, angle, true);

    g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId).withAlpha (0.22f));
    g.strokePath (valueArc, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
    g.strokePath (valueArc, juce::PathStrokeType (3.6f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    // Indicador con volumen
    juce::Path pointer;
    auto pointerLength = radius * 0.58f;
    auto pointerThickness = radius * 0.12f;
    pointer.addRoundedRectangle (-pointerThickness * 0.5f, -radius + 8.0f,
                                 pointerThickness, pointerLength,
                                 pointerThickness * 0.5f);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle)
                              .translated (centre.x + 1.5f, centre.y + 2.0f));
    g.setColour (orangeHot());
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));

    // Punto central
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillEllipse (centre.x - 6.0f, centre.y - 6.0f, 12.0f, 12.0f);
    juce::ColourGradient cap (orangeHot(), centre.x - 3.0f, centre.y - 3.0f,
                              orange().withAlpha (0.85f), centre.x + 3.0f, centre.y + 3.0f, false);
    g.setGradientFill (cap);
    g.fillEllipse (centre.x - 4.0f, centre.y - 4.0f, 8.0f, 8.0f);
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

    g.setColour (orangeHot());
    g.fillEllipse (sliderPos - 6.0f, track.getCentreY() - 6.0f, 12.0f, 12.0f);
}

//==============================================================================
VinylBrakeAudioProcessorEditor::Knob::Knob (const juce::String& name, bool big)
    : label ({}, name)
{
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, dimText());
    label.setFont (juce::FontOptions (big ? 15.0f : 12.0f, juce::Font::bold));

    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, big ? 72 : 58, 18);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour::fromRGB (22, 26, 36));
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                juce::MathConstants<float>::pi * 2.8f, true);
}

//==============================================================================
VinylBrakeAudioProcessorEditor::VinylBrakeAudioProcessorEditor (VinylBrakeAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&lookAndFeel);
    setSize (780, 440);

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

    stopKnob.slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour::fromRGB (255, 96, 60));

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
void VinylBrakeAudioProcessorEditor::drawOrangeStripes (juce::Graphics& g, juce::Rectangle<float> area)
{
    juce::Graphics::ScopedSaveState state (g);
    juce::Path clip;
    clip.addRectangle (area);
    g.reduceClipRegion (clip);

    const float stripeW = 14.0f;
    const float gap = 26.0f;
    g.setColour (orange().withAlpha (0.85f));

    for (float x = area.getX() - area.getHeight(); x < area.getRight(); x += gap)
    {
        juce::Path stripe;
        stripe.startNewSubPath (x, area.getBottom());
        stripe.lineTo (x + stripeW, area.getBottom());
        stripe.lineTo (x + stripeW + area.getHeight(), area.getY());
        stripe.lineTo (x + area.getHeight(), area.getY());
        stripe.closeSubPath();
        g.fillPath (stripe);
    }
}

//==============================================================================
void VinylBrakeAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Fondo con profundidad (azul oscuro -> gris oscuro)
    juce::ColourGradient back (bgBlue(), 0.0f, 0.0f,
                               bgDark(), 0.0f, (float) getHeight(), false);
    g.setGradientFill (back);
    g.fillRect (getLocalBounds());

    // Franja naranja superior
    drawOrangeStripes (g, getLocalBounds().toFloat().removeFromTop (9.0f));

    // Cabecera
    auto header = getLocalBounds().toFloat().removeFromTop (64.0f).reduced (24.0f, 10.0f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("VINYL BRAKE", header.removeFromLeft (230.0f),
                juce::Justification::centredLeft, false);

    g.setColour (dimText());
    g.setFont (juce::FontOptions (12.5f));
    g.drawText ("Frena el disco: baja el pitch y cierra el filtro.",
                header.withTrimmedLeft (8.0f),
                juce::Justification::centredLeft, false);

    g.setColour (orange().withAlpha (0.9f));
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText ("Devin Daniels  |  Fl3x Code",
                getLocalBounds().toFloat().removeFromTop (64.0f).reduced (24.0f, 10.0f),
                juce::Justification::centredRight, false);

    auto body = getLocalBounds().toFloat().withTrimmedTop (64.0f);

    // Panel vinilo con bisel
    auto vinylArea = body.removeFromLeft (300.0f).reduced (18.0f, 8.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (vinylArea.translated (0.0f, 4.0f), 14.0f);
    juce::ColourGradient panelGrad (panelLight(), vinylArea.getTopLeft(),
                                    panelDark(), vinylArea.getBottomRight(), false);
    g.setGradientFill (panelGrad);
    g.fillRoundedRectangle (vinylArea, 14.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (vinylArea, 14.0f, 1.0f);
    drawVinyl (g, vinylArea.reduced (16.0f));

    // Panel controles con bisel
    auto controls = body.reduced (10.0f, 8.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (controls.translated (0.0f, 4.0f), 14.0f);
    juce::ColourGradient ctrlGrad (panelLight(), controls.getTopLeft(),
                                   juce::Colour::fromRGB (22, 27, 39), controls.getBottomRight(), false);
    g.setGradientFill (ctrlGrad);
    g.fillRoundedRectangle (controls, 14.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (controls, 14.0f, 1.0f);

    // Franja naranja inferior
    drawOrangeStripes (g, getLocalBounds().toFloat().removeFromBottom (6.0f));
}

void VinylBrakeAudioProcessorEditor::drawVinyl (juce::Graphics& g, juce::Rectangle<float> area)
{
    auto diameter = juce::jmin (area.getWidth(), area.getHeight()) * 0.90f;
    auto disc = juce::Rectangle<float> (diameter, diameter).withCentre (area.getCentre());

    // Sombra
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (disc.translated (3.0f, 7.0f));
    g.setColour (juce::Colours::black.withAlpha (0.3f));
    g.fillEllipse (disc.translated (6.0f, 11.0f));

    // Disco con degradado 3D
    juce::ColourGradient discGrad (juce::Colour::fromRGB (36, 40, 52), disc.getX(), disc.getY(),
                                   juce::Colour::fromRGB (8, 9, 13), disc.getRight(), disc.getBottom(), false);
    discGrad.addColour (0.45, juce::Colour::fromRGB (18, 20, 27));
    g.setGradientFill (discGrad);
    g.fillEllipse (disc);

    // Surcos
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    for (float r = diameter * 0.44f; r > diameter * 0.14f; r -= 7.0f)
        g.drawEllipse (disc.getCentreX() - r, disc.getCentreY() - r, r * 2.0f, r * 2.0f, 1.0f);

    // Brillo diagonal
    juce::ColourGradient shine (juce::Colours::white.withAlpha (0.12f), disc.getX(), disc.getY(),
                                juce::Colours::transparentBlack,
                                disc.getX() + disc.getWidth() * 0.7f,
                                disc.getY() + disc.getHeight() * 0.8f, true);
    g.setGradientFill (shine);
    g.fillEllipse (disc);

    // Borde metálico
    g.setColour (steel().withAlpha (0.8f));
    g.drawEllipse (disc, 1.6f);

    // Etiqueta central naranja con volumen
    auto labelR = diameter * 0.22f;
    auto labelArea = juce::Rectangle<float> (labelR * 2.0f, labelR * 2.0f).withCentre (disc.getCentre());
    juce::ColourGradient labelGrad (orangeHot(), labelArea.getTopLeft(),
                                    juce::Colour::fromRGB (214, 96, 24), labelArea.getBottomRight(), false);
    g.setGradientFill (labelGrad);
    g.fillEllipse (labelArea);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawEllipse (labelArea, 1.2f);

    g.setColour (juce::Colour::fromRGB (26, 20, 14));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawFittedText ("VINYL\nBRAKE", labelArea.toNearestInt(), juce::Justification::centred, 2);

    // Agujero
    g.setColour (bgDark());
    g.fillEllipse (disc.getCentreX() - 4.0f, disc.getCentreY() - 4.0f, 8.0f, 8.0f);

    // Marca de rotacion
    juce::Path marker;
    marker.addRectangle (-1.5f, -diameter * 0.44f, 3.0f, diameter * 0.12f);
    g.setColour (orangeHot().withAlpha (0.9f));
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
    bounds.removeFromTop (64); // cabecera
    bounds.removeFromLeft (300); // vinilo
    auto controls = bounds.reduced (18, 16);

    auto placeSmall = [] (juce::Rectangle<int> area, Knob& k)
    {
        k.label.setBounds (area.removeFromTop (18));
        k.slider.setBounds (area.reduced (2));
    };

    // STOP grande a la izquierda
    auto stopArea = controls.removeFromLeft (200);
    stopKnob.label.setBounds (stopArea.removeFromTop (22));
    stopKnob.slider.setBounds (stopArea.reduced (6));

    // Rejilla 2x2 con las cuatro perillas restantes
    const int colW = controls.getWidth() / 2;
    const int rowH = controls.getHeight() / 2;

    auto topRow = controls.removeFromTop (rowH);
    placeSmall (topRow.removeFromLeft (colW), rangeKnob);
    placeSmall (topRow, cutoffKnob);

    placeSmall (controls.removeFromLeft (colW), resoKnob);
    placeSmall (controls, smoothKnob);
}
