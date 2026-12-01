#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cmath>

//==============================================================================
namespace
{
    constexpr float kBaseDelaySeconds = 0.020f;   // 20 ms de latencia base
    constexpr float kMaxDriftSeconds  = 0.250f;   // cuanto puede atrasarse la cabeza
    constexpr float kCrossfadeSeconds = 0.030f;   // crossfade al resincronizar
    constexpr float kFadeStart        = 0.82f;    // donde empieza el fade final
    constexpr float kDcCutoffHz       = 20.0f;

    juce::String percentText (float value, int)
    {
        return juce::String (juce::roundToInt (value * 100.0f)) + " %";
    }

    juce::String semitonesText (float value, int)
    {
        return juce::String (value, 1) + " st";
    }

    juce::String hzText (float value, int)
    {
        if (value >= 1000.0f)
            return juce::String (value / 1000.0f, value >= 10000.0f ? 1 : 2) + " kHz";

        return juce::String (juce::roundToInt (value)) + " Hz";
    }

    juce::String msText (float value, int)
    {
        return juce::String (juce::roundToInt (value)) + " ms";
    }

    juce::String dbText (float value, int)
    {
        return (value > 0.0f ? "+" : "") + juce::String (value, 1) + " dB";
    }
}

//==============================================================================
VinylBrakeAudioProcessor::VinylBrakeAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    params.stop      = apvts.getRawParameterValue ("stop");
    params.range     = apvts.getRawParameterValue ("range");
    params.cutoff    = apvts.getRawParameterValue ("cutoff");
    params.resonance = apvts.getRawParameterValue ("resonance");
    params.smooth    = apvts.getRawParameterValue ("smooth");
    params.mix       = apvts.getRawParameterValue ("mix");
    params.output    = apvts.getRawParameterValue ("output");
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
VinylBrakeAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> list;

    const auto stopAttributes = juce::AudioParameterFloatAttributes()
                                    .withStringFromValueFunction (percentText);
    list.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "stop", 1 }, "STOP",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 0.0f, stopAttributes));

    const auto rangeAttributes = juce::AudioParameterFloatAttributes()
                                     .withStringFromValueFunction (semitonesText);
    list.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "range", 1 }, "RANGO",
        juce::NormalisableRange<float> { 1.0f, 36.0f, 0.1f }, 24.0f, rangeAttributes));

    juce::NormalisableRange<float> cutoffRange { 80.0f, 20000.0f, 1.0f };
    cutoffRange.setSkewForCentre (600.0f);
    const auto cutoffAttributes = juce::AudioParameterFloatAttributes()
                                      .withStringFromValueFunction (hzText);
    list.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "cutoff", 1 }, "FILTRO",
        cutoffRange, 250.0f, cutoffAttributes));

    const auto resonanceAttributes = juce::AudioParameterFloatAttributes()
                                         .withStringFromValueFunction (percentText);
    list.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "resonance", 1 }, "RESO",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.01f }, 0.15f, resonanceAttributes));

    const auto smoothAttributes = juce::AudioParameterFloatAttributes()
                                      .withStringFromValueFunction (msText);
    list.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "smooth", 1 }, "SUAVIZADO",
        juce::NormalisableRange<float> { 1.0f, 500.0f, 1.0f }, 60.0f, smoothAttributes));

    const auto mixAttributes = juce::AudioParameterFloatAttributes()
                                   .withStringFromValueFunction (percentText);
    list.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "mix", 1 }, "MEZCLA",
        juce::NormalisableRange<float> { 0.0f, 1.0f, 0.001f }, 1.0f, mixAttributes));

    const auto outputAttributes = juce::AudioParameterFloatAttributes()
                                      .withStringFromValueFunction (dbText);
    list.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "output", 1 }, "SALIDA",
        juce::NormalisableRange<float> { -24.0f, 24.0f, 0.1f }, 0.0f, outputAttributes));

    return { list.begin(), list.end() };
}

//==============================================================================
void VinylBrakeAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = juce::jmax (8000.0, sampleRate);

    // Buffer circular de 1.5 s (potencia de 2 para usar mascara).
    int needed = (int) std::ceil (currentSampleRate * 1.5);
    int size = 1;
    while (size < needed)
        size <<= 1;

    ringSize = size;
    ringMask = ringSize - 1;
    ring.setSize (maxChannels, ringSize, false, false, true);

    baseDelaySamples = juce::jmax (2, (int) std::lround (kBaseDelaySeconds * currentSampleRate));
    maxDriftSamples  = (double) kMaxDriftSeconds * currentSampleRate;
    dcCoeff = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * kDcCutoffHz / currentSampleRate);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = currentSampleRate;
    spec.maximumBlockSize = (juce::uint32) juce::jmax (1, samplesPerBlock);
    spec.numChannels = (juce::uint32) maxChannels;

    lowpass1.prepare (spec);
    lowpass2.prepare (spec);
    lowpass1.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    lowpass2.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    lowpass1.setResonance (0.707f);
    lowpass2.setResonance (0.707f);

    setLatencySamples (baseDelaySamples);

    // Arrancar los valores suavizados en la posicion actual de los parametros.
    smoothedStop    = juce::jlimit (0.0f, 1.0f, params.stop->load());
    smoothedMix     = juce::jlimit (0.0f, 1.0f, params.mix->load());
    smoothedOutGain = juce::Decibels::decibelsToGain (juce::jlimit (-48.0f, 24.0f, params.output->load()));

    resetDelay();
}

void VinylBrakeAudioProcessor::releaseResources()
{
    ring.setSize (0, 0);
    ringSize = 0;
    ringMask = 0;
}

void VinylBrakeAudioProcessor::resetDelay()
{
    if (ringSize <= 0)
        return;

    ring.clear();
    writeIndex = 0;
    readPosA = (double) (ringSize - baseDelaySamples);
    readPosB = readPosA;
    crossfade = 1.0;
    crossfadeStep = 0.0;
    isCrossfading = false;

    for (int ch = 0; ch < maxChannels; ++ch)
    {
        dcX[ch] = 0.0f;
        dcY[ch] = 0.0f;
    }

    lowpass1.reset();
    lowpass2.reset();

    visualSpeed.store (std::exp2 (-juce::jlimit (0.0f, 1.0f, smoothedStop)
                                  * juce::jlimit (1.0f, 36.0f, params.range->load()) / 12.0f));
}

//==============================================================================
float VinylBrakeAudioProcessor::readRing (int channel, double position) const noexcept
{
    const float* data = ring.getReadPointer (channel);

    int i1 = (int) std::floor (position);
    const float frac = (float) (position - (double) i1);
    i1 &= ringMask;

    const int i0 = (i1 - 1) & ringMask;
    const int i2 = (i1 + 1) & ringMask;
    const int i3 = (i1 + 2) & ringMask;

    const float xm1 = data[i0];
    const float x0  = data[i1];
    const float x1  = data[i2];
    const float x2  = data[i3];

    // Catmull-Rom
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);

    return ((c3 * frac + c2) * frac + c1) * frac + x0;
}

void VinylBrakeAudioProcessor::writeRing (int channel, int index, float value) noexcept
{
    ring.getWritePointer (channel)[index] = value;
}

void VinylBrakeAudioProcessor::startCrossfade (double currentDelay)
{
    readPosB = readPosA + (currentDelay - (double) baseDelaySamples);

    while (readPosB >= (double) ringSize)
        readPosB -= (double) ringSize;
    while (readPosB < 0.0)
        readPosB += (double) ringSize;

    isCrossfading = true;
    crossfade = 0.0;
    crossfadeStep = 1.0 / (kCrossfadeSeconds * currentSampleRate);
}

//==============================================================================
void VinylBrakeAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    if (totalChannels <= 0 || numSamples <= 0 || ringSize <= 0)
        return;

    const int numChannels = juce::jmin (totalChannels, maxChannels);

    for (int ch = numChannels; ch < totalChannels; ++ch)
        buffer.clear (ch, 0, numSamples);

    const float targetStop  = juce::jlimit (0.0f, 1.0f, params.stop->load());
    const float rangeSt     = juce::jlimit (0.1f, 48.0f, params.range->load());
    const float targetMix   = juce::jlimit (0.0f, 1.0f, params.mix->load());
    const float outGain     = juce::Decibels::decibelsToGain (juce::jlimit (-48.0f, 24.0f, params.output->load()));
    const float smoothMs    = juce::jlimit (1.0f, 500.0f, params.smooth->load());
    const float resonance   = juce::jlimit (0.0f, 1.0f, params.resonance->load());

    const float sr = (float) currentSampleRate;
    const float stopCoeff = 1.0f - std::exp (-1.0f / (juce::jmax (1.0f, smoothMs) * 0.001f * sr));
    const float mixCoeff  = 1.0f - std::exp (-1.0f / (0.020f * sr));
    const float gainCoeff = 1.0f - std::exp (-1.0f / (0.020f * sr));

    const float maxCut = juce::jmin (20000.0f, sr * 0.45f);
    const float minCut = juce::jlimit (20.0f, maxCut, params.cutoff->load());
    const float logMax = std::log (maxCut);
    const float logMin = std::log (minCut);

    lowpass1.setResonance (0.707f + 2.0f * resonance * resonance);
    lowpass2.setResonance (0.707f);

    float* channels[maxChannels] {};
    for (int ch = 0; ch < numChannels; ++ch)
        channels[ch] = buffer.getWritePointer (ch);

    const float stopGainRange = 1.0f - kFadeStart;

    for (int n = 0; n < numSamples; ++n)
    {
        // --- suavizado de parametros -----------------------------------------
        smoothedStop += stopCoeff * (targetStop - smoothedStop);
        if (std::abs (targetStop - smoothedStop) < 1.0e-5f)
            smoothedStop = targetStop;

        smoothedMix += mixCoeff * (targetMix - smoothedMix);
        if (std::abs (targetMix - smoothedMix) < 1.0e-5f)
            smoothedMix = targetMix;

        smoothedOutGain += gainCoeff * (outGain - smoothedOutGain);
        if (std::abs (outGain - smoothedOutGain) < 1.0e-5f)
            smoothedOutGain = outGain;

        const float s = smoothedStop;

        // --- pitch / velocidad de lectura ------------------------------------
        const float semitones = -rangeSt * s;
        float rate = std::exp2 (semitones / 12.0f);
        rate = juce::jmax (rate, 0.02f);

        // --- filtro lowpass ---------------------------------------------------
        float cutoff = std::exp (logMax + (logMin - logMax) * s);
        cutoff = juce::jlimit (20.0f, maxCut, cutoff);
        lowpass1.setCutoffFrequency (cutoff);
        lowpass2.setCutoffFrequency (cutoff);

        // --- fade final (el disco queda totalmente detenido) ------------------
        float stopGain = 1.0f;
        if (s > kFadeStart)
        {
            const float u = juce::jlimit (0.0f, 1.0f, (s - kFadeStart) / stopGainRange);
            stopGain = 1.0f - (u * u * (3.0f - 2.0f * u));
        }

        // --- escribir entrada y leer la senal seca (delay base) ---------------
        for (int ch = 0; ch < numChannels; ++ch)
            writeRing (ch, writeIndex, channels[ch][n]);

        const int dryIndex = (writeIndex - baseDelaySamples) & ringMask;

        // Si la cabeza de lectura quedo demasiado atras, saltamos con crossfade.
        if (! isCrossfading)
        {
            double delay = (double) writeIndex - readPosA;
            if (delay < 0.0)
                delay += (double) ringSize;

            const double threshold = (double) baseDelaySamples + maxDriftSamples * (double) s;
            if (delay > threshold)
                startCrossfade (delay);
        }

        const float filterEngage = juce::jlimit (0.0f, 1.0f, s / 0.02f);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float dry = ring.getReadPointer (ch)[dryIndex];

            float wet = readRing (ch, readPosA);
            if (isCrossfading)
            {
                const float other = readRing (ch, readPosB);
                wet += (other - wet) * (float) crossfade;
            }

            const float filtered = lowpass2.processSample (ch, lowpass1.processSample (ch, wet));
            wet = wet + (filtered - wet) * filterEngage;

            // DC blocker (por si el disco queda casi congelado)
            const float hp = wet - dcX[ch] + dcCoeff * dcY[ch];
            dcX[ch] = wet;
            dcY[ch] = hp;
            wet = hp * stopGain;

            const float mixed = dry + smoothedMix * (wet - dry);
            channels[ch][n] = mixed * smoothedOutGain;
        }

        // --- avanzar cabezas --------------------------------------------------
        writeIndex = (writeIndex + 1) & ringMask;

        readPosA += (double) rate;
        if (readPosA >= (double) ringSize)
            readPosA -= (double) ringSize;

        if (isCrossfading)
        {
            readPosB += (double) rate;
            if (readPosB >= (double) ringSize)
                readPosB -= (double) ringSize;

            crossfade += crossfadeStep;
            if (crossfade >= 1.0)
            {
                crossfade = 1.0;
                readPosA = readPosB;
                isCrossfading = false;
            }
        }
    }

    visualSpeed.store (std::exp2 (-juce::jlimit (0.0f, 1.0f, smoothedStop) * rangeSt / 12.0f));
}

//==============================================================================
float VinylBrakeAudioProcessor::getStopAmount() const noexcept
{
    return params.stop != nullptr ? params.stop->load() : 0.0f;
}

float VinylBrakeAudioProcessor::getCurrentSpeed() const noexcept
{
    return visualSpeed.load();
}

//==============================================================================
juce::AudioProcessorEditor* VinylBrakeAudioProcessor::createEditor()
{
    return new VinylBrakeAudioProcessorEditor (*this);
}

//==============================================================================
void VinylBrakeAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void VinylBrakeAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VinylBrakeAudioProcessor();
}
