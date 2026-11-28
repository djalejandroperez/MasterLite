#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Puntos de partida por genero
struct Preset
{
    const char* name;
    float low, mid, midFreq, high;          // EQ (dB, dB, Hz, dB)
    float thresh, ratio, attack, release, makeup; // Compresor
    float width, drive, ceiling;            // Estereo, empuje, techo
};

static const Preset presets[] =
{
    //  nombre                      low   mid   freq  high  thr    ratio att  rel  mkp  width drive ceil
    { "Neutro (solo limitador)",    0.0f, 0.0f, 1000, 0.0f,  0.0f, 1.0f, 30,  150, 0.0f, 100, 0.0f, -1.0f },
    { "Pop - Brillante y potente",  1.0f,-1.0f,  400, 2.0f,-14.0f, 2.5f, 25,  150, 1.5f, 110, 3.0f, -1.0f },
    { "Hip-Hop / Urbano",           2.5f,-1.5f,  300, 1.5f,-15.0f, 3.0f, 20,  120, 2.0f, 100, 4.0f, -1.0f },
    { "Electronica / EDM",          1.5f,-1.0f,  500, 2.5f,-16.0f, 3.0f, 10,  100, 2.0f, 120, 5.0f, -0.8f },
    { "Rock / Acustico",            0.5f, 1.0f, 2000, 1.5f,-12.0f, 2.0f, 35,  200, 1.0f, 105, 2.5f, -1.0f },
    { "Suave y limpio",             0.0f, 0.0f, 1000, 1.0f,-10.0f, 1.6f, 40,  250, 0.5f, 100, 1.5f, -1.0f }
};

//==============================================================================
MasterLiteAudioProcessor::MasterLiteAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    pLow = apvts.getRawParameterValue ("lowGain");
    pMid = apvts.getRawParameterValue ("midGain");
    pMidFreq = apvts.getRawParameterValue ("midFreq");
    pHigh = apvts.getRawParameterValue ("highGain");
    pThresh = apvts.getRawParameterValue ("thresh");
    pRatio = apvts.getRawParameterValue ("ratio");
    pAttack = apvts.getRawParameterValue ("attack");
    pRelease = apvts.getRawParameterValue ("release");
    pMakeup = apvts.getRawParameterValue ("makeup");
    pWidth = apvts.getRawParameterValue ("width");
    pDrive = apvts.getRawParameterValue ("drive");
    pCeiling = apvts.getRawParameterValue ("ceiling");
    pBypass = apvts.getRawParameterValue ("bypass");
    pMatch = apvts.getRawParameterValue ("match");
}

juce::AudioProcessorValueTreeState::ParameterLayout MasterLiteAudioProcessor::createLayout()
{
    using FloatParam = juce::AudioParameterFloat;
    using Range = juce::NormalisableRange<float>;
    using Attr = juce::AudioParameterFloatAttributes;

    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "lowGain", 1 }, "Graves",
                                              Range (-6.0f, 6.0f, 0.1f), 0.0f, Attr().withLabel ("dB")));
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "midGain", 1 }, "Medios",
                                              Range (-6.0f, 6.0f, 0.1f), 0.0f, Attr().withLabel ("dB")));
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "midFreq", 1 }, "Frecuencia medios",
                                              Range (200.0f, 5000.0f, 1.0f, 0.4f), 1000.0f, Attr().withLabel ("Hz")));
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "highGain", 1 }, "Agudos",
                                              Range (-6.0f, 6.0f, 0.1f), 0.0f, Attr().withLabel ("dB")));

    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "thresh", 1 }, "Umbral",
                                              Range (-30.0f, 0.0f, 0.1f), -12.0f, Attr().withLabel ("dB")));
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "ratio", 1 }, "Ratio",
                                              Range (1.0f, 8.0f, 0.1f), 2.0f));
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "attack", 1 }, "Ataque",
                                              Range (1.0f, 100.0f, 0.1f, 0.5f), 30.0f, Attr().withLabel ("ms")));
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "release", 1 }, "Liberacion",
                                              Range (20.0f, 500.0f, 1.0f, 0.5f), 150.0f, Attr().withLabel ("ms")));
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "makeup", 1 }, "Ganancia comp.",
                                              Range (0.0f, 12.0f, 0.1f), 0.0f, Attr().withLabel ("dB")));

    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "width", 1 }, "Ancho estereo",
                                              Range (0.0f, 200.0f, 1.0f), 100.0f, Attr().withLabel ("%")));
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "drive", 1 }, "Empuje",
                                              Range (0.0f, 12.0f, 0.1f), 3.0f, Attr().withLabel ("dB")));
    layout.add (std::make_unique<FloatParam> (juce::ParameterID { "ceiling", 1 }, "Techo",
                                              Range (-6.0f, 0.0f, 0.1f), -1.0f, Attr().withLabel ("dB")));

    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Original (A/B)", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "match", 1 }, "Igualar volumen", true));

    return layout;
}

//==============================================================================
bool MasterLiteAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MasterLiteAudioProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    currentSampleRate = sr;

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) samplesPerBlock, 2 };
    lowShelf.prepare (spec);
    midPeak.prepare (spec);
    highShelf.prepare (spec);

    eqDirty = true;
    updateEq (pLow->load(), pMid->load(), pMidFreq->load(), pHigh->load());

    // Limitador: 2 ms de anticipacion
    lookahead = juce::jmax (2, (int) std::round (0.002 * sr));
    setLatencySamples (lookahead - 1);

    reqRing.assign ((size_t) lookahead, 1.0f);
    avgRing.assign ((size_t) lookahead, 1.0f);
    delayL.assign ((size_t) lookahead, 0.0f);
    delayR.assign ((size_t) lookahead, 0.0f);
    dryDelayL.assign ((size_t) lookahead, 0.0f);
    dryDelayR.assign ((size_t) lookahead, 0.0f);
    avgSum = (double) lookahead;
    ringPos = 0;
    relEnv = 1.0f;
    grEnv = 0.0f;

    dryBuffer.setSize (2, samplesPerBlock);

    widthSm.reset (sr, 0.05);
    widthSm.setCurrentAndTargetValue (pWidth->load() / 100.0f);
    driveSm.reset (sr, 0.05);
    driveSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pDrive->load()));
    matchSm.reset (sr, 0.3);
    matchSm.setCurrentAndTargetValue (1.0f);

    inMeter.prepare (sr);
    outMeter.prepare (sr);
}

void MasterLiteAudioProcessor::updateEq (float lowDb, float midDb, float midFreq, float highDb)
{
    if (! eqDirty && lowDb == lastLow && midDb == lastMid
        && midFreq == lastMidFreq && highDb == lastHigh)
        return;

    *lowShelf.state = *Coeffs::makeLowShelf (currentSampleRate, 100.0f, 0.707f,
                                             juce::Decibels::decibelsToGain (lowDb));
    *midPeak.state = *Coeffs::makePeakFilter (currentSampleRate, midFreq, 0.8f,
                                              juce::Decibels::decibelsToGain (midDb));
    *highShelf.state = *Coeffs::makeHighShelf (currentSampleRate, 8000.0f, 0.707f,
                                               juce::Decibels::decibelsToGain (highDb));

    lastLow = lowDb;
    lastMid = midDb;
    lastMidFreq = midFreq;
    lastHigh = highDb;
    eqDirty = false;
}

//==============================================================================
void MasterLiteAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || n == 0)
        return;

    // Copia de la senal original (para el boton A/B y para medir)
    dryBuffer.setSize (2, n, false, false, true);
    dryBuffer.copyFrom (0, 0, buffer, 0, 0, n);
    dryBuffer.copyFrom (1, 0, buffer, 1, 0, n);

    // Parametros
    const float threshDb = pThresh->load();
    const float ratio = pRatio->load();
    const float attackMs = pAttack->load();
    const float releaseMs = pRelease->load();
    const float makeupDb = pMakeup->load();
    const float ceilingLin = juce::Decibels::decibelsToGain (pCeiling->load());
    const bool bypass = pBypass->load() > 0.5f;
    const bool match = pMatch->load() > 0.5f;

    widthSm.setTargetValue (pWidth->load() / 100.0f);
    driveSm.setTargetValue (juce::Decibels::decibelsToGain (pDrive->load()));

    // 1) EQ
    updateEq (pLow->load(), pMid->load(), pMidFreq->load(), pHigh->load());
    {
        juce::dsp::AudioBlock<float> block (buffer);
        auto stereo = block.getSubsetChannelBlock (0, 2);
        juce::dsp::ProcessContextReplacing<float> ctx (stereo);
        lowShelf.process (ctx);
        midPeak.process (ctx);
        highShelf.process (ctx);
    }

    // Ajuste de volumen para comparar justo con el original
    float matchTarget = 1.0f;
    if (bypass && match)
    {
        const float a = inMeter.getLufs();
        const float b = outMeter.getLufs();
        if (a > -60.0f && b > -60.0f)
            matchTarget = juce::Decibels::decibelsToGain (juce::jlimit (-12.0f, 12.0f, b - a));
    }
    matchSm.setTargetValue (matchTarget);

    // Coeficientes de tiempo
    const float fs = (float) currentSampleRate;
    const float attackCoef = std::exp (-1.0f / (0.001f * attackMs * fs));
    const float releaseCoef = std::exp (-1.0f / (0.001f * releaseMs * fs));
    const float limRelCoef = std::exp (-1.0f / (0.080f * fs)); // liberacion del limitador: 80 ms
    const float knee = 6.0f;

    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);
    const float* dryL = dryBuffer.getReadPointer (0);
    const float* dryR = dryBuffer.getReadPointer (1);

    float* req = reqRing.data();
    float* avg = avgRing.data();
    float* dlL = delayL.data();
    float* dlR = delayR.data();
    float* ddL = dryDelayL.data();
    float* ddR = dryDelayR.data();

    for (int i = 0; i < n; ++i)
    {
        inMeter.processSample (dryL[i], dryR[i]);

        float xl = l[i];
        float xr = r[i];

        // 2) Compresor (enlazado L/R, rodilla suave)
        const float peak = juce::jmax (std::abs (xl), std::abs (xr));
        const float levelDb = juce::Decibels::gainToDecibels (peak, -100.0f);
        const float over = levelDb - threshDb;

        float targetGr; // reduccion de ganancia en dB (<= 0)
        if (2.0f * over < -knee)
            targetGr = 0.0f;
        else if (2.0f * std::abs (over) <= knee)
        {
            const float t = over + knee * 0.5f;
            targetGr = (1.0f / ratio - 1.0f) * t * t / (2.0f * knee);
        }
        else
            targetGr = over / ratio - over;

        const float coef = (targetGr < grEnv) ? attackCoef : releaseCoef;
        grEnv = coef * grEnv + (1.0f - coef) * targetGr;

        const float compGain = juce::Decibels::decibelsToGain (grEnv + makeupDb);
        xl *= compGain;
        xr *= compGain;

        // 3) Ancho estereo (Mid/Side)
        const float w = widthSm.getNextValue();
        const float mid = 0.5f * (xl + xr);
        const float side = 0.5f * (xl - xr) * w;
        xl = mid + side;
        xr = mid - side;

        // 4) Empuje hacia el limitador
        const float d = driveSm.getNextValue();
        xl *= d;
        xr *= d;

        // 5) Limitador con anticipacion
        const float pk = juce::jmax (std::abs (xl), std::abs (xr));
        req[ringPos] = pk > ceilingLin ? ceilingLin / pk : 1.0f;

        float m = 1.0f;
        for (int k = 0; k < lookahead; ++k)
            m = juce::jmin (m, req[k]);

        relEnv = (m < relEnv) ? m : limRelCoef * relEnv + (1.0f - limRelCoef) * m;

        avgSum += (double) relEnv - (double) avg[ringPos];
        avg[ringPos] = relEnv;
        const float limGain = (float) (avgSum / (double) lookahead);

        dlL[ringPos] = xl;
        dlR[ringPos] = xr;
        ddL[ringPos] = dryL[i];
        ddR[ringPos] = dryR[i];

        const int readPos = (ringPos + 1) % lookahead;
        const float wetL = dlL[readPos] * limGain;
        const float wetR = dlR[readPos] * limGain;

        outMeter.processSample (wetL, wetR);

        const float mg = matchSm.getNextValue();
        l[i] = bypass ? ddL[readPos] * mg : wetL;
        r[i] = bypass ? ddR[readPos] * mg : wetR;

        ringPos = readPos;
    }

    inLufs.store (inMeter.getLufs());
    outLufs.store (outMeter.getLufs());
}

//==============================================================================
int MasterLiteAudioProcessor::getNumPrograms()
{
    return (int) juce::numElementsInArray (presets);
}

const juce::String MasterLiteAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return {};
    return presets[index].name;
}

void MasterLiteAudioProcessor::setParam (const juce::String& id, float value)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

void MasterLiteAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms())
        return;

    currentProgram = index;
    const auto& p = presets[index];

    setParam ("lowGain", p.low);
    setParam ("midGain", p.mid);
    setParam ("midFreq", p.midFreq);
    setParam ("highGain", p.high);
    setParam ("thresh", p.thresh);
    setParam ("ratio", p.ratio);
    setParam ("attack", p.attack);
    setParam ("release", p.release);
    setParam ("makeup", p.makeup);
    setParam ("width", p.width);
    setParam ("drive", p.drive);
    setParam ("ceiling", p.ceiling);
}

//==============================================================================
juce::AudioProcessorEditor* MasterLiteAudioProcessor::createEditor()
{
    return new MasterLiteAudioProcessorEditor (*this);
}

void MasterLiteAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void MasterLiteAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MasterLiteAudioProcessor();
}
