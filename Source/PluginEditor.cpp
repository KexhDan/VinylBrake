#include "PluginEditor.h"

#include <cmath>

//==============================================================================
namespace
{
    struct Palette
    {
        juce::Colour bgDark, panelDark, panelLight, steel;
        juce::Colour accent, hot, deep, dim;
    };

    Palette paletteFor (int skin)
    {
        const bool light = (skin == 6); // White -> lighter grey interface
        Palette p;
        p.bgDark    = light ? juce::Colour::fromRGB (72, 72, 72)  : juce::Colour::fromRGB (36, 36, 36);
        p.panelDark = light ? juce::Colour::fromRGB (84, 84, 84)  : juce::Colour::fromRGB (42, 42, 42);
        p.panelLight= light ? juce::Colour::fromRGB (108, 108, 108): juce::Colour::fromRGB (56, 56, 56);
        p.steel     = light ? juce::Colour::fromRGB (136, 136, 136): juce::Colour::fromRGB (78, 78, 78);
        p.dim       = light ? juce::Colour::fromRGB (205, 205, 205): juce::Colour::fromRGB (152, 152, 152);

        switch (skin)
        {
            case 1: // Red
                p.accent = juce::Colour::fromRGB (235, 66, 66);
                p.hot    = juce::Colour::fromRGB (255, 170, 170);
                p.deep   = juce::Colour::fromRGB (120, 18, 18);
                break;
            case 2: // Green
                p.accent = juce::Colour::fromRGB (74, 196, 98);
                p.hot    = juce::Colour::fromRGB (170, 255, 190);
                p.deep   = juce::Colour::fromRGB (18, 96, 40);
                break;
            case 3: // Blue
                p.accent = juce::Colour::fromRGB (72, 148, 255);
                p.hot    = juce::Colour::fromRGB (170, 214, 255);
                p.deep   = juce::Colour::fromRGB (20, 58, 140);
                break;
            case 4: // Aquamarine
                p.accent = juce::Colour::fromRGB (64, 214, 196);
                p.hot    = juce::Colour::fromRGB (170, 255, 244);
                p.deep   = juce::Colour::fromRGB (12, 104, 94);
                break;
            case 5: // Purple
                p.accent = juce::Colour::fromRGB (168, 102, 255);
                p.hot    = juce::Colour::fromRGB (216, 184, 255);
                p.deep   = juce::Colour::fromRGB (74, 34, 140);
                break;
            case 6: // White (metallic silver)
                p.accent = juce::Colour::fromRGB (224, 224, 224);
                p.hot    = juce::Colour::fromRGB (255, 255, 255);
                p.deep   = juce::Colour::fromRGB (118, 118, 118);
                break;
            case 0: // Orange
            default:
                p.accent = juce::Colour::fromRGB (255, 138, 44);
                p.hot    = juce::Colour::fromRGB (255, 202, 132);
                p.deep   = juce::Colour::fromRGB (150, 62, 10);
                break;
        }
        return p;
    }

    const char* skinNameFor (int skin)
    {
        static const char* const names[] = { "Orange", "Red", "Green", "Blue",
                                             "Aquamarine", "Purple", "White" };
        return names[juce::jlimit (0, 6, skin)];
    }
}

//==============================================================================
SkinSwatch::SkinSwatch (int swatchIndex, juce::Colour swatchColour, const juce::String& tooltip)
    : juce::Button (tooltip), index (swatchIndex), swatchColour (swatchColour)
{
    setTooltip (tooltip);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void SkinSwatch::paintButton (juce::Graphics& g, bool isMouseOverButton, bool isButtonDown)
{
    auto b = getLocalBounds().toFloat().reduced (3.0f);
    auto d = juce::jmin (b.getWidth(), b.getHeight());
    auto circle = juce::Rectangle<float> (d, d).withCentre (b.getCentre());

    if (getToggleState())
    {
        g.setColour (juce::Colours::white.withAlpha (0.95f));
        g.drawEllipse (circle.expanded (2.5f), 2.0f);
    }

    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (circle.translated (0.0f, 1.5f));

    auto c = swatchColour;
    if (isButtonDown)
        c = c.darker (0.25f);
    else if (isMouseOverButton)
        c = c.brighter (0.18f);

    g.setColour (c);
    g.fillEllipse (circle);

    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawEllipse (circle.reduced (0.5f), 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.drawEllipse (circle, 1.0f);
}

//==============================================================================
VinylBrakeLookAndFeel::VinylBrakeLookAndFeel()
{
    setSkin (0);
}

void VinylBrakeLookAndFeel::setSkin (int newSkin)
{
    skin = juce::jlimit (0, 6, newSkin);
    const auto p = paletteFor (skin);
    setColour (juce::Slider::rotarySliderFillColourId, p.accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour::fromRGB (58, 58, 58));
    setColour (juce::Slider::thumbColourId, p.hot);
    setColour (juce::Slider::trackColourId, p.accent);
    setColour (juce::Slider::backgroundColourId, p.panelDark);
    setColour (juce::Label::textColourId, juce::Colours::white);
}

void VinylBrakeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                              float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                              juce::Slider& slider)
{
    const auto palette = paletteFor (skin);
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
    juce::ColourGradient body (palette.panelLight, centre.x - radius * 0.5f, ry,
                               juce::Colour::fromRGB (20, 20, 20), centre.x + radius * 0.5f, ry + rw, false);
    body.addColour (0.50, palette.steel);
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

    // Naranja metálico: luz arriba, sombra abajo
    juce::ColourGradient metal (palette.hot, centre.x, centre.y - radius,
                                palette.deep, centre.x, centre.y + radius, false);
    metal.addColour (0.42, palette.accent);
    g.setGradientFill (metal);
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
    g.setGradientFill (metal);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));

    // Punto central
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillEllipse (centre.x - 6.0f, centre.y - 6.0f, 12.0f, 12.0f);
    juce::ColourGradient cap (palette.hot, centre.x - 3.0f, centre.y - 3.0f,
                              palette.deep, centre.x + 3.0f, centre.y + 3.0f, false);
    cap.addColour (0.5, palette.accent);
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

    const auto p = paletteFor (skin);
    juce::ColourGradient thumb (p.hot, sliderPos - 6.0f, track.getCentreY() - 6.0f,
                                p.deep, sliderPos + 6.0f, track.getCentreY() + 6.0f, false);
    thumb.addColour (0.5, p.accent);
    g.setGradientFill (thumb);
    g.fillEllipse (sliderPos - 6.0f, track.getCentreY() - 6.0f, 12.0f, 12.0f);
}

//==============================================================================
VinylBrakeAudioProcessorEditor::Knob::Knob (const juce::String& name, bool big)
    : label ({}, name)
{
    label.setJustificationType (juce::Justification::centred);
    label.setColour (juce::Label::textColourId, juce::Colour::fromRGB (152, 152, 152));
    label.setFont (juce::FontOptions (big ? 15.0f : 12.0f, juce::Font::bold));

    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, big ? 72 : 58, 18);
    slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour::fromRGB (42, 42, 42));
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                                juce::MathConstants<float>::pi * 2.8f, true);
}

//==============================================================================
VinylBrakeAudioProcessorEditor::VinylBrakeAudioProcessorEditor (VinylBrakeAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&lookAndFeel);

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

    skinLabel.setText ("SKINS", juce::dontSendNotification);
    skinLabel.setJustificationType (juce::Justification::centredLeft);
    skinLabel.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    addAndMakeVisible (skinLabel);

    skinValueLabel.setJustificationType (juce::Justification::centredLeft);
    skinValueLabel.setFont (juce::FontOptions (11.0f));
    addAndMakeVisible (skinValueLabel);

    for (int i = 0; i < 7; ++i)
    {
        auto* swatch = skinButtons.add (new SkinSwatch (i, paletteFor (i).accent, skinNameFor (i)));
        swatch->onClick = [this, i]
        {
            if (auto* param = processorRef.apvts.getParameter ("skin"))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (param->convertTo0to1 ((float) i));
                param->endChangeGesture();
            }

            applySkin (i);
        };
        addAndMakeVisible (swatch);
    }

    int initialSkin = 0;
    if (auto* value = processorRef.apvts.getRawParameterValue ("skin"))
        initialSkin = juce::roundToInt (value->load());

    applySkin (initialSkin);

    setSize (780, 440);
    resized();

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
    if (auto* value = processorRef.apvts.getRawParameterValue ("skin"))
    {
        const int s = juce::roundToInt (value->load());
        if (s != currentSkin)
            applySkin (s);
    }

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
void VinylBrakeAudioProcessorEditor::applySkin (int newSkin)
{
    currentSkin = juce::jlimit (0, 6, newSkin);
    lookAndFeel.setSkin (currentSkin);

    const auto p = paletteFor (currentSkin);

    Knob* knobs[] = { &stopKnob, &rangeKnob, &cutoffKnob, &resoKnob, &smoothKnob };
    for (auto* k : knobs)
    {
        k->label.setColour (juce::Label::textColourId, p.dim);
        k->slider.setColour (juce::Slider::textBoxBackgroundColourId, p.panelDark);
        k->slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    }

    stopKnob.slider.setColour (juce::Slider::rotarySliderFillColourId, p.hot);
    skinLabel.setColour (juce::Label::textColourId, p.dim);
    skinValueLabel.setColour (juce::Label::textColourId, p.dim);
    skinValueLabel.setText (skinNameFor (currentSkin), juce::dontSendNotification);

    for (auto* swatch : skinButtons)
        swatch->setToggleState (swatch->index == currentSkin, juce::dontSendNotification);

    repaint();
}

//==============================================================================
void VinylBrakeAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto p = paletteFor (currentSkin);

    // Fondo neutro #242424
    g.fillAll (p.bgDark);

    // Cabecera
    auto header = getLocalBounds().toFloat().removeFromTop (64.0f).reduced (24.0f, 10.0f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("VINYL BRAKE", header.removeFromLeft (230.0f),
                juce::Justification::centredLeft, false);

    g.setColour (p.accent.withAlpha (0.9f));
    g.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    g.drawText ("Devin Daniels  |  Fl3x Code",
                getLocalBounds().toFloat().removeFromTop (64.0f).reduced (24.0f, 10.0f),
                juce::Justification::centredRight, false);

    auto body = getLocalBounds().toFloat().withTrimmedTop (64.0f);

    // Panel vinilo con bisel
    auto vinylArea = body.removeFromLeft (300.0f).reduced (18.0f, 8.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (vinylArea.translated (0.0f, 4.0f), 14.0f);
    juce::ColourGradient panelGrad (p.panelLight, vinylArea.getTopLeft(),
                                    p.panelDark, vinylArea.getBottomRight(), false);
    g.setGradientFill (panelGrad);
    g.fillRoundedRectangle (vinylArea, 14.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (vinylArea, 14.0f, 1.0f);
    drawVinyl (g, vinylArea.reduced (16.0f));

    // Panel controles con bisel
    auto controls = body.reduced (10.0f, 8.0f);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRoundedRectangle (controls.translated (0.0f, 4.0f), 14.0f);
    juce::ColourGradient ctrlGrad (p.panelLight, controls.getTopLeft(),
                                   p.panelDark.darker (0.35f), controls.getBottomRight(), false);
    g.setGradientFill (ctrlGrad);
    g.fillRoundedRectangle (controls, 14.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawRoundedRectangle (controls, 14.0f, 1.0f);
}

void VinylBrakeAudioProcessorEditor::drawVinyl (juce::Graphics& g, juce::Rectangle<float> area)
{
    const auto p = paletteFor (currentSkin);

    auto diameter = juce::jmin (area.getWidth(), area.getHeight()) * 0.90f;
    auto disc = juce::Rectangle<float> (diameter, diameter).withCentre (area.getCentre());

    // Sombra
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillEllipse (disc.translated (3.0f, 7.0f));
    g.setColour (juce::Colours::black.withAlpha (0.3f));
    g.fillEllipse (disc.translated (6.0f, 11.0f));

    // Disco con degradado 3D
    juce::ColourGradient discGrad (juce::Colour::fromRGB (48, 48, 48), disc.getX(), disc.getY(),
                                   juce::Colour::fromRGB (10, 10, 10), disc.getRight(), disc.getBottom(), false);
    discGrad.addColour (0.45, juce::Colour::fromRGB (24, 24, 24));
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
    g.setColour (p.steel.withAlpha (0.8f));
    g.drawEllipse (disc, 1.6f);

    // Etiqueta central metálica con volumen
    auto labelR = diameter * 0.22f;
    auto labelArea = juce::Rectangle<float> (labelR * 2.0f, labelR * 2.0f).withCentre (disc.getCentre());
    juce::ColourGradient labelGrad (p.hot, labelArea.getX(), labelArea.getY(),
                                    p.deep, labelArea.getRight(), labelArea.getBottom(), false);
    labelGrad.addColour (0.45, p.accent);
    labelGrad.addColour (0.78, p.accent.darker (0.18f));
    g.setGradientFill (labelGrad);
    g.fillEllipse (labelArea);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawEllipse (labelArea, 1.2f);

    // Reflejo metálico superior
    juce::Path sheen;
    sheen.addCentredArc (labelArea.getCentreX(), labelArea.getCentreY(),
                         labelR - 3.0f, labelR - 3.0f, 0.0f,
                         juce::MathConstants<float>::pi * 1.08f,
                         juce::MathConstants<float>::pi * 1.52f, true);
    g.setColour (juce::Colours::white.withAlpha (0.38f));
    g.strokePath (sheen, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // Agujero
    g.setColour (p.bgDark);
    g.fillEllipse (disc.getCentreX() - 4.0f, disc.getCentreY() - 4.0f, 8.0f, 8.0f);

    // Marca de rotacion
    juce::Path marker;
    marker.addRectangle (-1.5f, -diameter * 0.44f, 3.0f, diameter * 0.12f);
    g.setColour (p.hot.withAlpha (0.9f));
    g.fillPath (marker, juce::AffineTransform::rotation (discAngle)
                            .translated (disc.getCentreX(), disc.getCentreY()));

    // Indicador de velocidad
    const float speed = processorRef.getCurrentSpeed();
    const float stopAmt = processorRef.getStopAmount();
    g.setColour (p.dim);
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("Speed: " + juce::String (speed * 100.0f, 1) + "%   STOP: "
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

    // Fila inferior de SKINS
    auto skinRow = controls.removeFromBottom (38);
    controls.removeFromBottom (4);
    skinLabel.setBounds (skinRow.removeFromLeft (52));

    const int swatchW = juce::jmin (44, skinRow.getWidth() / juce::jmax (1, skinButtons.size()));
    for (auto* swatch : skinButtons)
        swatch->setBounds (skinRow.removeFromLeft (swatchW).reduced (3));

    skinValueLabel.setBounds (skinRow.reduced (6, 0));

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
