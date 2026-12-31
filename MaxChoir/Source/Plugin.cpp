#include <juce_audio_utils/juce_audio_utils.h>
#include "ChoirEngine.h"

namespace
{
juce::String fr (const char* text) { return juce::String::fromUTF8 (text); }

struct Knob { const char* id; const char* name; float min, max, step, def; const char* unit; };
constexpr int kNumKnobs = 9;
const Knob knobs[kNumKnobs] = {
    { "voices",     "Voix",           2,   32, 1,     12,  "" },
    { "detune",     "Désaccord",      0,   50, 0.1f,  14,  " cents" },
    { "timing",     "Décalage",       0,   80, 0.1f,  30,  " ms" },
    { "width",      "Largeur",        0,  100, 1,     80,  " %" },
    { "octaveLow",  "Octave grave",   0,  100, 1,     20,  " %" },
    { "octaveHigh", "Octave aiguë",   0,  100, 1,     10,  " %" },
    { "space",      "Espace",         0,  100, 1,     30,  " %" },
    { "mix",        "Mélange",        0,  100, 1,     70,  " %" },
    { "output",     "Sortie",       -24,   12, 0.1f,   0,  " dB" } };

struct Preset { const char* name; float v[kNumKnobs]; };
const Preset presets[] = {
    //                        voix  désac. décal. larg. grave aiguë espace mél. sortie
    { "Choeur massif",     { 12, 14, 30,  80, 20, 10, 30,  70,  0 } },
    { "Doublage naturel",  {  2,  7, 18,  60,  0,  0,  5,  45,  0 } },
    { "Petite chorale",    {  8, 11, 28,  70,  0,  0, 25,  65,  0 } },
    { "Cathédrale",        { 24, 16, 45, 100, 30, 20, 75,  80, -2 } },
    { "Stade",             { 32, 24, 65, 100, 45, 15, 45,  85, -3 } } };
constexpr int kNumPresets = (int) (sizeof (presets) / sizeof (presets[0]));

juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (const auto& k : knobs)
    {
        const juce::String unit = fr (k.unit);
        const int decimals = k.step < 1.0f ? 1 : 0;
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { k.id, 1 }, fr (k.name),
            juce::NormalisableRange<float> (k.min, k.max, k.step), k.def,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([unit, decimals] (float v, int)
                {
                    return (decimals > 0 ? juce::String (v, decimals) : juce::String (juce::roundToInt (v))) + unit;
                })));
    }
    return layout;
}
}

class ChoirProcessor : public juce::AudioProcessor
{
public:
    ChoirProcessor()
        : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                           .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "PARAMS", makeLayout())
    {
        for (int i = 0; i < kNumKnobs; ++i)
            raw[i] = state.getRawParameterValue (knobs[i].id);
    }

    bool isBusesLayoutSupported (const BusesLayout& l) const override
    {
        const auto in = l.getMainInputChannelSet();
        return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
    }

    void prepareToPlay (double sampleRate, int) override { engine.prepare (sampleRate); }
    void releaseResources() override {}
    void reset() override { engine.reset(); }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        juce::ScopedNoDenormals noDenormals;
        if (getMainBusNumInputChannels() == 1)
            buffer.copyFrom (1, 0, buffer, 0, 0, buffer.getNumSamples());

        auto value = [this] (int i) { return raw[i]->load(); };
        choir::Params p;
        p.voices     = juce::roundToInt (value (0));
        p.detune     = value (1);
        p.timing     = value (2);
        p.width      = value (3) * 0.01f;
        p.octaveLow  = value (4) * 0.01f;
        p.octaveHigh = value (5) * 0.01f;
        p.space      = value (6) * 0.01f;
        p.mix        = value (7) * 0.01f;
        p.outputDb   = value (8);
        engine.process (buffer.getWritePointer (0), buffer.getWritePointer (1), buffer.getNumSamples(), p);
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Max Choir"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return kNumPresets; }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram (int index) override
    {
        if (! juce::isPositiveAndBelow (index, kNumPresets)) return;
        program = index;
        for (int i = 0; i < kNumKnobs; ++i)
            if (auto* param = state.getParameter (knobs[i].id))
            {
                param->beginChangeGesture();
                param->setValueNotifyingHost (param->convertTo0to1 (presets[index].v[i]));
                param->endChangeGesture();
            }
    }
    const juce::String getProgramName (int i) override
    {
        return juce::isPositiveAndBelow (i, kNumPresets) ? fr (presets[i].name) : juce::String();
    }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& data) override
    {
        auto tree = state.copyState();
        tree.setProperty ("program", program, nullptr);
        if (auto xml = tree.createXml()) copyXmlToBinary (*xml, data);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (state.state.getType()))
            {
                auto tree = juce::ValueTree::fromXml (*xml);
                program = juce::jlimit (0, kNumPresets - 1, (int) tree.getProperty ("program", 0));
                state.replaceState (tree);
            }
    }

    juce::AudioProcessorValueTreeState state;

private:
    choir::Engine engine;
    std::atomic<float>* raw[kNumKnobs] {};
    int program = 0;
};

class ChoirEditor : public juce::AudioProcessorEditor
{
public:
    explicit ChoirEditor (ChoirProcessor& p) : AudioProcessorEditor (p), processor (p)
    {
        const juce::Colour gold (0xffe8b84b), text (0xffece8f4);
        look.setColour (juce::Slider::rotarySliderFillColourId, gold);
        look.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff3a3350));
        look.setColour (juce::Slider::thumbColourId, text);
        look.setColour (juce::Slider::textBoxTextColourId, text);
        look.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        look.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff2a2440));
        look.setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff2a2440));
        setLookAndFeel (&look);

        for (int i = 0; i < kNumPresets; ++i)
            presetBox.addItem (processor.getProgramName (i), i + 1);
        presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
        presetBox.onChange = [this] { processor.setCurrentProgram (presetBox.getSelectedId() - 1); };
        addAndMakeVisible (presetBox);

        for (int i = 0; i < kNumKnobs; ++i)
        {
            auto& s = sliders[i];
            s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 20);
            addAndMakeVisible (s);
            attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
                processor.state, knobs[i].id, s);
            s.setDoubleClickReturnValue (true, knobs[i].def);

            auto& label = labels[i];
            label.setText (fr (knobs[i].name), juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setColour (juce::Label::textColourId, text);
            addAndMakeVisible (label);
        }

        setResizable (true, true);
        setResizeLimits (600, 390, 1200, 780);
        getConstrainer()->setFixedAspectRatio (600.0 / 390.0);
        setSize (750, 488);
    }

    ~ChoirEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff241d38), 0.0f, 0.0f,
                                                 juce::Colour (0xff100d1a), 0.0f, (float) getHeight(), false));
        g.fillAll();
        g.setColour (juce::Colour (0xffe8b84b));
        g.setFont (juce::Font (juce::FontOptions ((float) getHeight() * 0.075f, juce::Font::bold)));
        g.drawText (fr ("MAX CHOIR"), getLocalBounds().removeFromTop (getHeight() / 6).reduced (24, 0),
                    juce::Justification::centredLeft);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        auto header = area.removeFromTop (getHeight() / 6);
        presetBox.setBounds (header.removeFromRight (getWidth() / 3).reduced (16, header.getHeight() / 4));
        area.reduce (12, 8);

        // Rangée 1 : 5 réglages (le chœur). Rangée 2 : 4 réglages (le rendu).
        auto top = area.removeFromTop (area.getHeight() / 2);
        place (top, 0, 5);
        place (area, 5, 4);
    }

private:
    void place (juce::Rectangle<int> row, int first, int count)
    {
        const int w = row.getWidth() / count;
        for (int i = first; i < first + count; ++i)
        {
            auto cell = row.removeFromLeft (w).reduced (4);
            labels[i].setBounds (cell.removeFromTop (22));
            sliders[i].setBounds (cell);
        }
    }

    ChoirProcessor& processor;
    juce::LookAndFeel_V4 look;
    juce::ComboBox presetBox;
    juce::Slider sliders[kNumKnobs];
    juce::Label labels[kNumKnobs];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachments[kNumKnobs];
};

juce::AudioProcessorEditor* ChoirProcessor::createEditor() { return new ChoirEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChoirProcessor(); }
