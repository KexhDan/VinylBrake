#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include <atomic>

//==============================================================================
/**
    Vinyl Brake: un solo control (STOP) frena la reproduccion como un plato de
    vinilo. Al mismo tiempo baja el pitch (varispeed) y cierra un filtro
    lowpass de 24 dB/oct, con un pequeno fade final para que el disco quede
    completamente detenido.
*/
class VinylBrakeAudioProcessor : public juce::AudioProcessor
{
public:
    //==========================================================================
    VinylBrakeAudioProcessor();
    ~VinylBrakeAudioProcessor() override = default;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                        { return true; }

    const juce::String getName() const override            { return "Vinyl Brake"; }
    bool acceptsMidi() const override                      { return false; }
    bool producesMidi() const override                     { return false; }
    double getTailLengthSeconds() const override           { return 0.5; }

    int getNumPrograms() override                          { return 1; }
    int getCurrentProgram() override                       { return 0; }
    void setCurrentProgram (int) override                  {}
    const juce::String getProgramName (int) override       { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    //==========================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        const auto& mainIn  = layouts.getMainInputChannelSet();
        const auto& mainOut = layouts.getMainOutputChannelSet();

        const bool monoOrStereo = mainOut == juce::AudioChannelSet::mono()
                               || mainOut == juce::AudioChannelSet::stereo();

        return monoOrStereo && mainIn == mainOut;
    }

    //==========================================================================
    juce::AudioProcessorValueTreeState apvts;

    /** 0 = disco girando normal, 1 = disco detenido (para la animacion). */
    float getStopAmount() const noexcept;

    /** Velocidad de reproduccion actual (1 = normal, 0.25 = muy lento). */
    float getCurrentSpeed() const noexcept;

private:
    //==========================================================================
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    struct ParamPointers
    {
        std::atomic<float>* stop      = nullptr;
        std::atomic<float>* range     = nullptr;
        std::atomic<float>* cutoff    = nullptr;
        std::atomic<float>* resonance = nullptr;
        std::atomic<float>* smooth    = nullptr;
        std::atomic<float>* mix       = nullptr;
        std::atomic<float>* output    = nullptr;
    };

    static constexpr int maxChannels = 2;

    void resetDelay();
    void startCrossfade (double currentDelay);

    float readRing (int channel, double position) const noexcept;
    void  writeRing (int channel, int index, float value) noexcept;

    ParamPointers params;

    juce::AudioBuffer<float> ring;

    int    ringSize         = 0;      // potencia de 2
    int    ringMask         = 0;
    int    writeIndex       = 0;
    int    baseDelaySamples = 0;
    double maxDriftSamples  = 0.0;

    double readPosA  = 0.0;
    double readPosB  = 0.0;
    double crossfade = 1.0;           // 0..1, 1 = no hay crossfade activo
    double crossfadeStep = 0.0;
    bool   isCrossfading = false;

    float smoothedStop    = 0.0f;
    float smoothedMix     = 1.0f;
    float smoothedOutGain = 1.0f;

    juce::dsp::StateVariableTPTFilter<float> lowpass1, lowpass2;

    float dcX[maxChannels] { 0.0f, 0.0f };
    float dcY[maxChannels] { 0.0f, 0.0f };
    float dcCoeff = 0.995f;

    double currentSampleRate = 44100.0;

    std::atomic<float> visualSpeed { 1.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VinylBrakeAudioProcessor)
};
