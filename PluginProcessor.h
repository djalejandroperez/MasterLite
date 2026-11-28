#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include <cmath>
#include <vector>

//==============================================================================
// Medidor de volumen aproximado en LUFS (filtro K-weighting + promedio ~3 s)
class KWeightedMeter
{
public:
    void prepare (double sr)
    {
        auto shelf = juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            sr, 1681.97f, 0.7071f, juce::Decibels::decibelsToGain (4.0f));
        auto hp = juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, 38.13f, 0.5f);

        for (int c = 0; c < 2; ++c)
        {
            stage1[c].coefficients = shelf;
            stage2[c].coefficients = hp;
        }

        coeff = std::exp (-1.0 / (3.0 * sr));
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            stage1[c].reset();
            stage2[c].reset();
            meanSquare[c] = 0.0;
        }
    }

    void processSample (float l, float r)
    {
        const float yl = stage2[0].processSample (stage1[0].processSample (l));
        const float yr = stage2[1].processSample (stage1[1].processSample (r));
        meanSquare[0] = coeff * meanSquare[0] + (1.0 - coeff) * (double) (yl * yl);
        meanSquare[1] = coeff * meanSquare[1] + (1.0 - coeff) * (double) (yr * yr);
    }

    float getLufs() const
    {
        const double sum = meanSquare[0] + meanSquare[1];
        if (sum < 1.0e-10)
            return -70.0f;
        return (float) (-0.691 + 10.0 * std::log10 (sum));
    }

private:
    juce::dsp::IIR::Filter<float> stage1[2], stage2[2];
    double meanSquare[2] { 0.0, 0.0 };
    double coeff = 0.999;
};

//==============================================================================
class MasterLiteAudioProcessor : public juce::AudioProcessor
{
public:
    MasterLiteAudioProcessor();
    ~MasterLiteAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MasterLite"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // Los "programas" son los puntos de partida por genero
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    float getInputLufs() const { return inLufs.load(); }
    float getOutputLufs() const { return outLufs.load(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setParam (const juce::String& id, float value);
    void updateEq (float lowDb, float midDb, float midFreq, float highDb);

    // Punteros a los parametros (lectura rapida en el hilo de audio)
    std::atomic<float>* pLow = nullptr;
    std::atomic<float>* pMid = nullptr;
    std::atomic<float>* pMidFreq = nullptr;
    std::atomic<float>* pHigh = nullptr;
    std::atomic<float>* pThresh = nullptr;
    std::atomic<float>* pRatio = nullptr;
    std::atomic<float>* pAttack = nullptr;
    std::atomic<float>* pRelease = nullptr;
    std::atomic<float>* pMakeup = nullptr;
    std::atomic<float>* pWidth = nullptr;
    std::atomic<float>* pDrive = nullptr;
    std::atomic<float>* pCeiling = nullptr;
    std::atomic<float>* pBypass = nullptr;
    std::atomic<float>* pMatch = nullptr;

    // EQ
    using Filter = juce::dsp::IIR::Filter<float>;
    using Coeffs = juce::dsp::IIR::Coefficients<float>;
    juce::dsp::ProcessorDuplicator<Filter, Coeffs> lowShelf, midPeak, highShelf;
    bool eqDirty = true;
    float lastLow = 0.0f, lastMid = 0.0f, lastMidFreq = 0.0f, lastHigh = 0.0f;

    double currentSampleRate = 44100.0;

    // Compresor
    float grEnv = 0.0f;

    // Limitador con anticipacion (lookahead)
    int lookahead = 2;
    int ringPos = 0;
    std::vector<float> reqRing, avgRing, delayL, delayR, dryDelayL, dryDelayR;
    double avgSum = 0.0;
    float relEnv = 1.0f;

    juce::AudioBuffer<float> dryBuffer;
    juce::SmoothedValue<float> widthSm, driveSm, matchSm;

    KWeightedMeter inMeter, outMeter;
    std::atomic<float> inLufs { -70.0f }, outLufs { -70.0f };

    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MasterLiteAudioProcessor)
};
