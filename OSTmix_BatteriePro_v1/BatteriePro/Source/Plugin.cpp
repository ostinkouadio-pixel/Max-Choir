#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "Presets.h"

namespace {
struct Ctl { const char* id; const char* name; float lo, hi, def, centre; const char* unit; };
// meme ordre que la structure bp::Params
const Ctl ctls[] = {
    {"input","Entrée",-18,18,0,0,"dB"}, {"hpf","Coupe-bas",20,200,20,60,"Hz"}, {"gate","Gate",-80,-20,-80,0,"dB"},
    {"low","Grave",-12,12,0,0,"dB"}, {"mid","Médium",-12,12,0,0,"dB"}, {"midf","Fréq. médium",150,3000,500,600,"Hz"},
    {"high","Aigu",-12,12,0,0,"dB"}, {"attack","Attaque",-100,100,0,0,"%"}, {"sustain","Sustain",-100,100,0,0,"%"},
    {"thresh","Seuil",-40,0,0,0,"dB"}, {"ratio","Ratio",1,10,1,3,":1"}, {"release","Relâchement",30,500,120,120,"ms"},
    {"mix","Comp. parallèle",0,100,100,0,"%"}, {"drive","Saturation",0,100,0,0,"%"}, {"width","Largeur",0,200,100,0,"%"},
    {"output","Sortie",-18,18,0,0,"dB"} };
constexpr int numCtls = (int) std::size(ctls);
static_assert(sizeof(bp::Params) == numCtls * sizeof(float));
juce::String utf(const char* s) { return juce::String::fromUTF8(s); }
}

class BatterieProProcessor : public juce::AudioProcessor {
public:
    juce::AudioProcessorValueTreeState state;
    std::atomic<bool> learning { false };
    std::atomic<float> learnPeak { 0.0f };
    int presetIndex = 0;

    BatterieProProcessor()
        : AudioProcessor(BusesProperties().withInput("In", juce::AudioChannelSet::stereo(), true)
                                          .withOutput("Out", juce::AudioChannelSet::stereo(), true)),
          state(*this, nullptr, "BatteriePro", layout()) {
        for (int i = 0; i < numCtls; ++i) raw[i] = state.getRawParameterValue(ctls[i].id);
    }
    static juce::AudioProcessorValueTreeState::ParameterLayout layout() {
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        for (const auto& c : ctls) {
            juce::NormalisableRange<float> range(c.lo, c.hi, 0.1f);
            if (c.centre > 0) range.setSkewForCentre(c.centre);
            l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{c.id, 1}, utf(c.name), range, c.def,
                  juce::AudioParameterFloatAttributes().withLabel(c.unit)));
        }
        return l;
    }
    // Le gain d'entree n'est pas touche par les presets (il depend de la piste)
    void applyPreset(int index) {
        presetIndex = juce::jlimit(0, bp::numPresets - 1, index);
        const float* v = reinterpret_cast<const float*>(&bp::presets[presetIndex].p);
        for (int i = 1; i < numCtls; ++i) {
            auto* prm = state.getParameter(ctls[i].id);
            prm->beginChangeGesture();
            prm->setValueNotifyingHost(prm->convertTo0to1(v[i]));
            prm->endChangeGesture();
        }
    }
    // Reglage intelligent : amene la crete mesuree a -12 dBFS
    bool finishLearning() {
        learning = false;
        const float peak = learnPeak.load();
        if (peak < 0.001f) return false;
        auto* prm = state.getParameter("input");
        prm->beginChangeGesture();
        prm->setValueNotifyingHost(prm->convertTo0to1(juce::jlimit(-18.0f, 18.0f, -12.0f - bp::linToDb(peak))));
        prm->endChangeGesture();
        return true;
    }
    void prepareToPlay(double sr, int) override { engine.setParams(read()); engine.prepare(sr); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto out = b.getMainOutputChannelSet();
        return out == b.getMainInputChannelSet()
            && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override {
        juce::ScopedNoDenormals noDenormals;
        const int n = buf.getNumSamples(), ch = buf.getNumChannels();
        if (ch == 0) return;
        if (learning.load()) learnPeak = juce::jmax(learnPeak.load(), buf.getMagnitude(0, n));
        engine.setParams(read());
        engine.process(buf.getWritePointer(0), ch > 1 ? buf.getWritePointer(1) : nullptr, n);
    }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Batterie Pro"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& data) override {
        auto tree = state.copyState();
        tree.setProperty("preset", presetIndex, nullptr);
        if (auto xml = tree.createXml()) copyXmlToBinary(*xml, data);
    }
    void setStateInformation(const void* data, int size) override {
        if (auto xml = getXmlFromBinary(data, size)) {
            auto tree = juce::ValueTree::fromXml(*xml);
            if (! tree.hasType(state.state.getType())) return;
            presetIndex = juce::jlimit(0, bp::numPresets - 1, (int) tree.getProperty("preset", 0));
            state.replaceState(tree);
        }
    }
private:
    bp::Params read() const {
        bp::Params p;
        float* v = reinterpret_cast<float*>(&p);
        for (int i = 0; i < numCtls; ++i) v[i] = raw[i]->load();
        return p;
    }
    std::atomic<float>* raw[numCtls] {};
    bp::Engine engine;
};

class BatterieProEditor : public juce::AudioProcessorEditor {
public:
    explicit BatterieProEditor(BatterieProProcessor& o) : AudioProcessorEditor(o), proc(o) {
        look.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffffa62b));
        look.setColour(juce::Slider::thumbColourId, juce::Colours::white);
        setLookAndFeel(&look);
        for (int i = 0; i < bp::numPresets; ++i) presets.addItem(utf(bp::presets[i].name), i + 1);
        presets.setSelectedId(proc.presetIndex + 1, juce::dontSendNotification);
        presets.onChange = [this] { proc.applyPreset(presets.getSelectedId() - 1); };
        addAndMakeVisible(presets);
        learn.setButtonText(utf("Réglage auto"));
        learn.onClick = [this] {
            if (! proc.learning.load()) {
                proc.learnPeak = 0.0f; proc.learning = true;
                learn.setButtonText(utf("Jouez la batterie, puis cliquez"));
            } else {
                learn.setButtonText(utf(proc.finishLearning() ? "Réglage auto" : "Aucun son : réessayer"));
            }
        };
        addAndMakeVisible(learn);
        for (int i = 0; i < numCtls; ++i) {
            auto& s = sliders[i];
            s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 18);
            s.setTextValueSuffix(juce::String(" ") + ctls[i].unit);
            addAndMakeVisible(s);
            labels[i].setText(utf(ctls[i].name), juce::dontSendNotification);
            labels[i].setJustificationType(juce::Justification::centred);
            addAndMakeVisible(labels[i]);
            attach[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.state, ctls[i].id, s);
        }
        setSize(800, 340);
    }
    ~BatterieProEditor() override { proc.learning = false; setLookAndFeel(nullptr); }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff17191d));
        g.setColour(juce::Colour(0xffffa62b));
        g.setFont(juce::Font(juce::FontOptions(20.0f, juce::Font::bold)));
        g.drawText("OST.mix  BATTERIE PRO", 16, 10, 230, 32, juce::Justification::centredLeft);
    }
    void resized() override {
        presets.setBounds(250, 12, 260, 28);
        learn.setBounds(530, 12, 254, 28);
        for (int i = 0; i < numCtls; ++i) {
            const int x = (i % 8) * 100, y = 56 + (i / 8) * 138;
            labels[i].setBounds(x, y, 100, 20);
            sliders[i].setBounds(x + 8, y + 20, 84, 108);
        }
    }
private:
    BatterieProProcessor& proc;
    juce::LookAndFeel_V4 look;
    juce::ComboBox presets;
    juce::TextButton learn;
    juce::Slider sliders[numCtls];
    juce::Label labels[numCtls];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach[numCtls];
};

juce::AudioProcessorEditor* BatterieProProcessor::createEditor() { return new BatterieProEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BatterieProProcessor(); }
