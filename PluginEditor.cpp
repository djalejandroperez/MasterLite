#include "PluginEditor.h"

static const juce::Colour accent (0xffff7a3d);

MasterLiteAudioProcessorEditor::MasterLiteAudioProcessorEditor (MasterLiteAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setupKnob (lowKnob, "lowGain", "Graves", " dB", 1);
    setupKnob (midKnob, "midGain", "Medios", " dB", 1);
    setupKnob (midFreqKnob, "midFreq", "Frec. medios", " Hz", 0);
    setupKnob (highKnob, "highGain", "Agudos", " dB", 1);

    setupKnob (threshKnob, "thresh", "Umbral", " dB", 1);
    setupKnob (ratioKnob, "ratio", "Ratio", "", 1);
    setupKnob (attackKnob, "attack", "Ataque", " ms", 1);
    setupKnob (releaseKnob, "release", "Liberacion", " ms", 0);
    setupKnob (makeupKnob, "makeup", "Ganancia", " dB", 1);

    setupKnob (widthKnob, "width", "Ancho estereo", " %", 0);
    setupKnob (driveKnob, "drive", "Empuje", " dB", 1);
    setupKnob (ceilingKnob, "ceiling", "Techo", " dB", 1);

    // Selector de puntos de partida
    for (int i = 0; i < audioProcessor.getNumPrograms(); ++i)
        presetBox.addItem (audioProcessor.getProgramName (i), i + 1);

    presetBox.setSelectedId (audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        audioProcessor.setCurrentProgram (presetBox.getSelectedId() - 1);
    };
    addAndMakeVisible (presetBox);

    // Botones
    bypassButton.setColour (juce::ToggleButton::textColourId, juce::Colours::white);
    bypassButton.setColour (juce::ToggleButton::tickColourId, accent);
    matchButton.setColour (juce::ToggleButton::textColourId, juce::Colours::white);
    matchButton.setColour (juce::ToggleButton::tickColourId, accent);
    addAndMakeVisible (bypassButton);
    addAndMakeVisible (matchButton);
    bypassAttachment = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "bypass", bypassButton);
    matchAttachment = std::make_unique<ButtonAttachment> (audioProcessor.apvts, "match", matchButton);

    // Medidores de volumen
    for (auto* lab : { &inLabel, &outLabel })
    {
        lab->setFont (juce::FontOptions (22.0f));
        lab->setColour (juce::Label::textColourId, juce::Colours::white);
        lab->setJustificationType (juce::Justification::centredLeft);
        addAndMakeVisible (lab);
    }
    inLabel.setText ("Entrada: -- LUFS", juce::dontSendNotification);
    outLabel.setText ("Salida: -- LUFS", juce::dontSendNotification);

    setSize (700, 456);
    startTimerHz (10);
}

MasterLiteAudioProcessorEditor::~MasterLiteAudioProcessorEditor()
{
    stopTimer();
}

void MasterLiteAudioProcessorEditor::setupKnob (Knob& k, const juce::String& paramId, const juce::String& text,
                                                const juce::String& suffix, int decimals)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
    k.slider.setTextValueSuffix (suffix);
    k.slider.setNumDecimalPlacesToDisplay (decimals);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    k.slider.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3a42));
    k.slider.setColour (juce::Slider::thumbColourId, juce::Colours::white);
    k.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);

    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, juce::Colour (0xffc8c8d0));

    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, paramId, k.slider);
}

void MasterLiteAudioProcessorEditor::layoutRow (juce::Rectangle<int> panel, std::initializer_list<Knob*> knobs)
{
    auto inner = panel.withTrimmedTop (22).reduced (8, 2);
    int x = inner.getX();

    for (auto* k : knobs)
    {
        juce::Rectangle<int> cell (x, inner.getY(), 100, inner.getHeight());
        k->label.setBounds (cell.removeFromTop (16));
        k->slider.setBounds (cell);
        x += 106;
    }
}

void MasterLiteAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff17171b));

    g.setColour (juce::Colours::white);
    g.setFont (26.0f);
    g.drawText ("MasterLite", 16, 8, 170, 40, juce::Justification::centredLeft);

    auto drawPanel = [&] (juce::Rectangle<int> r, const juce::String& title)
    {
        g.setColour (juce::Colour (0xff25252b));
        g.fillRoundedRectangle (r.toFloat(), 10.0f);
        g.setColour (accent);
        g.setFont (14.0f);
        g.drawText (title, r.getX() + 12, r.getY() + 4, 300, 18, juce::Justification::centredLeft);
    };

    drawPanel (panelEq, "ECUALIZADOR");
    drawPanel (panelComp, "COMPRESOR");
    drawPanel (panelOut, "ESTEREO, EMPUJE Y LIMITADOR  /  VOLUMEN");
}

void MasterLiteAudioProcessorEditor::resized()
{
    // Encabezado
    presetBox.setBounds (190, 12, 200, 30);
    bypassButton.setBounds (400, 12, 140, 30);
    matchButton.setBounds (545, 12, 145, 30);

    // Paneles
    panelEq = { 12, 60, 676, 124 };
    panelComp = { 12, 190, 676, 124 };
    panelOut = { 12, 320, 676, 124 };

    layoutRow (panelEq, { &lowKnob, &midKnob, &midFreqKnob, &highKnob });
    layoutRow (panelComp, { &threshKnob, &ratioKnob, &attackKnob, &releaseKnob, &makeupKnob });
    layoutRow (panelOut, { &widthKnob, &driveKnob, &ceilingKnob });

    inLabel.setBounds (panelOut.getX() + 360, panelOut.getY() + 36, 300, 32);
    outLabel.setBounds (panelOut.getX() + 360, panelOut.getY() + 76, 300, 32);
}

void MasterLiteAudioProcessorEditor::timerCallback()
{
    const float in = audioProcessor.getInputLufs();
    const float out = audioProcessor.getOutputLufs();

    inLabel.setText ("Entrada: " + (in <= -69.0f ? juce::String ("--") : juce::String (in, 1)) + " LUFS",
                     juce::dontSendNotification);
    outLabel.setText ("Salida: " + (out <= -69.0f ? juce::String ("--") : juce::String (out, 1)) + " LUFS",
                      juce::dontSendNotification);

    const int wanted = audioProcessor.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != wanted)
        presetBox.setSelectedId (wanted, juce::dontSendNotification);
}
