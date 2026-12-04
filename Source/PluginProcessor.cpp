#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace ilprofeta
{
using APVTS = juce::AudioProcessorValueTreeState;

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    APVTS::ParameterLayout l;
    // manopole da 0 a 10 come sul pannello
    auto ten = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v * 10.f, 1); })
                                              .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 10.f; });
    auto semis = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + String (roundToInt (v)) + " st"; });
    const Params d;
    auto F = [&] (const char* id, const char* name, float def) { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.f, 1.f), def, ten)); };
    auto B = [&] (const char* id, const char* name, bool def) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto C = [&] (const char* id, const char* name, StringArray items, int def) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def)); };
    // POLY-MOD
    F ("pmenv", "Poly-Mod inviluppo filtro", d.pmEnv); F ("pmoscb", "Poly-Mod VCO B", d.pmOscB);
    B ("pmfreqa", "Poly-Mod a frequenza A", d.pmFreqA); B ("pmpwa", "Poly-Mod a larghezza A", d.pmPwA); B ("pmfilter", "Poly-Mod al filtro", d.pmFilter);
    // LFO
    F ("lforate", "LFO frequenza", d.lfoRate); F ("lfoinit", "LFO quantita' iniziale", d.lfoInitial);
    B ("lfosaw", "LFO dente di sega", d.lfoSaw); B ("lfotri", "LFO triangolo", d.lfoTri); B ("lfosq", "LFO quadra", d.lfoSquare);
    // WHEEL-MOD
    F ("wmmix", "Wheel-Mod LFO/rumore", d.wmMix);
    B ("wmfreqa", "Wheel-Mod frequenza A", d.wmFreqA); B ("wmfreqb", "Wheel-Mod frequenza B", d.wmFreqB);
    B ("wmpwa", "Wheel-Mod larghezza A", d.wmPwA); B ("wmpwb", "Wheel-Mod larghezza B", d.wmPwB); B ("wmfilter", "Wheel-Mod filtro", d.wmFilter);
    // VCO A
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "freqa", 1 }, "VCO A frequenza", NormalisableRange<float> (-24.f, 24.f, 1.f), 0.f, semis));
    B ("sawa", "VCO A dente di sega", d.sawA); B ("pulsea", "VCO A impulso", d.pulseA); F ("pwa", "VCO A larghezza", d.pwA); B ("sync", "Sync", d.sync);
    // VCO B
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "freqb", 1 }, "VCO B frequenza", NormalisableRange<float> (-24.f, 24.f, 1.f), 0.f, semis));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "fineb", 1 }, "VCO B fine", NormalisableRange<float> (-1.f, 1.f), 0.f,
                                                  AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + String (roundToInt (v * 100)) + " ct"; })));
    B ("sawb", "VCO B dente di sega", d.sawB); B ("trib", "VCO B triangolo", d.triB); B ("pulseb", "VCO B impulso", d.pulseB);
    F ("pwb", "VCO B larghezza", d.pwB); B ("lofreqb", "VCO B bassa frequenza", d.lowFreqB); B ("kbdb", "VCO B tastiera", d.kbdB);
    // MIXER
    F ("mixa", "Mixer A", d.mixA); F ("mixb", "Mixer B", d.mixB); F ("noise", "Mixer rumore", d.mixNoise);
    // FILTRO
    F ("cutoff", "Filtro frequenza", d.cutoff); F ("res", "Filtro risonanza", d.res); F ("envamt", "Filtro inviluppo", d.envAmt);
    C ("kbd", "Filtro tastiera", { "KBD OFF", "KBD 1/2", "KBD FULL" }, d.kbd);
    C ("ftype", "Filtro carattere", { "FILTRO A", "FILTRO B" }, d.filterType);
    // INVILUPPI
    F ("fa", "Filtro attacco", d.fA); F ("fd", "Filtro decadimento", d.fD); F ("fs", "Filtro sostegno", d.fS); F ("fr", "Filtro rilascio", d.fR);
    F ("aa", "Amp attacco", d.aA); F ("ad", "Amp decadimento", d.aD); F ("as", "Amp sostegno", d.aS); F ("ar", "Amp rilascio", d.aR);
    // GENERALE
    F ("glide", "Glide", d.glide); B ("unison", "Unison", d.unison); B ("release", "Release", d.release);
    C ("voices", "Voci", { "5 VOCI", "10 VOCI" }, 0);
    F ("vintage", "Vintage", d.vintage); F ("toll", "Tolleranza componenti", d.tolerance); F ("velf", "Velocity filtro", d.velFilter); F ("vela", "Velocity amp", d.velAmp);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "bend", 1 }, "Bend", NormalisableRange<float> (1.f, 12.f, 1.f), 2.f, semis));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "tune", 1 }, "Accordatura", NormalisableRange<float> (-1.f, 1.f), 0.f,
                                                  AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + String (roundToInt (v * 100)) + " ct"; })));
    F ("spread", "Spazio stereo", d.spread); F ("volume", "Volume", d.volume);
    return l;
}

namespace
{
void set (APVTS& s, const juce::String& id, float plain)
{
    if (auto* p = s.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (plain));
}
void clear (APVTS& s)
{
    for (auto* p : s.processor.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p)) r->setValueNotifyingHost (r->getDefaultValue());
}
}

std::vector<Preset> factoryPresets()
{
    std::vector<Preset> v;
    auto add = [&] (const char* name, std::initializer_list<std::pair<const char*, float>> list)
    {
        std::vector<std::pair<const char*, float>> copy (list);
        v.push_back ({ name, [copy] (APVTS& s) { clear (s); for (auto& [id, val] : copy) set (s, id, val); } });
    };
    // suoni originali MBStudio91
    add ("INIT", {});
    add ("OTTONI PROFETICI", { { "sawa", 1 }, { "sawb", 1 }, { "mixb", .8f }, { "fineb", .08f }, { "cutoff", .38f }, { "res", .15f }, { "envamt", .55f },
                               { "fa", .32f }, { "fd", .5f }, { "fs", .5f }, { "aa", .2f }, { "ar", .35f }, { "kbd", 1 }, { "velf", .3f } });
    add ("ARCHI DEL VESPRO", { { "sawa", 1 }, { "pulseb", 1 }, { "pwb", .3f }, { "mixb", .7f }, { "fineb", .1f }, { "cutoff", .58f }, { "envamt", .1f },
                               { "aa", .52f }, { "ad", .6f }, { "ar", .56f }, { "lfoinit", .25f }, { "wmfreqa", 0 }, { "wmfreqb", 0 }, { "wmpwb", 1 }, { "spread", .6f } });
    add ("SYNC CHE GRIDA",   { { "sync", 1 }, { "sawa", 1 }, { "freqa", 7 }, { "pmenv", .7f }, { "pmfreqa", 1 }, { "cutoff", .65f }, { "envamt", .2f },
                               { "fd", .45f }, { "fs", .2f }, { "glide", .25f }, { "unison", 1 }, { "vintage", .5f } });
    add ("CAMPANA POLY-MOD", { { "sawa", 0 }, { "pulsea", 1 }, { "trib", 1 }, { "freqb", 19 }, { "pmoscb", .55f }, { "pmfreqa", 1 }, { "cutoff", .75f },
                               { "ad", .62f }, { "as", 0 }, { "ar", .6f }, { "spread", .5f } });
    add ("BASSO DI PIETRA",  { { "sawa", 1 }, { "pulseb", 1 }, { "freqb", -12 }, { "mixb", .7f }, { "cutoff", .26f }, { "res", .5f }, { "envamt", .5f },
                               { "fd", .3f }, { "fs", 0 }, { "ftype", 0 }, { "ar", .15f }, { "kbd", 1 } });
    add ("BASSO UNISONO",    { { "unison", 1 }, { "sawa", 1 }, { "sawb", 1 }, { "freqb", -12 }, { "mixb", .8f }, { "vintage", .7f }, { "cutoff", .3f },
                               { "res", .3f }, { "envamt", .45f }, { "fd", .35f }, { "fs", .2f }, { "ar", .2f } });
    add ("PAD DELLA NEBBIA", { { "sawa", 1 }, { "sawb", 1 }, { "mixb", .8f }, { "fineb", .12f }, { "noise", .2f }, { "cutoff", .42f }, { "res", .35f },
                               { "envamt", .3f }, { "fa", .65f }, { "fd", .7f }, { "aa", .62f }, { "ar", .68f }, { "lfoinit", .2f }, { "lforate", .2f },
                               { "wmfreqa", 0 }, { "wmfreqb", 0 }, { "wmfilter", 1 }, { "spread", .8f }, { "vintage", .5f } });
    add ("PIANO ELETTRICO VIOLA", { { "sawa", 0 }, { "pulsea", 1 }, { "pwa", .35f }, { "trib", 1 }, { "freqb", 12 }, { "mixb", .4f }, { "pmenv", .25f },
                               { "pmfreqa", 1 }, { "cutoff", .5f }, { "envamt", .35f }, { "fd", .55f }, { "fs", 0 }, { "ad", .6f }, { "as", .1f }, { "ar", .45f },
                               { "vela", .5f }, { "kbd", 1 } });
    add ("SOLISTA CON VIBRATO", { { "sawa", 1 }, { "pulseb", 1 }, { "pwb", .45f }, { "mixb", .6f }, { "fineb", -.06f }, { "cutoff", .5f }, { "res", .35f },
                               { "envamt", .3f }, { "lforate", .58f }, { "lfoinit", .12f }, { "glide", .2f }, { "unison", 1 }, { "ar", .3f } });
    add ("FILTRO IN CORSA",  { { "sawa", 1 }, { "pulseb", 1 }, { "mixb", .7f }, { "cutoff", .32f }, { "res", .65f }, { "lfoinit", .45f }, { "lforate", .2f },
                               { "wmfreqa", 0 }, { "wmfreqb", 0 }, { "wmfilter", 1 }, { "aa", .4f }, { "ar", .5f }, { "spread", .5f } });
    add ("PULSAR",           { { "sawa", 0 }, { "pulsea", 1 }, { "pwa", .2f }, { "pulseb", 1 }, { "lofreqb", 1 }, { "kbdb", 0 }, { "freqb", 10 }, { "mixb", 0 },
                               { "pmoscb", .45f }, { "pmpwa", 1 }, { "pmfilter", 1 }, { "cutoff", .5f }, { "res", .4f }, { "ar", .4f } });
    add ("METALLO CROSS-MOD", { { "sawa", 1 }, { "sawb", 1 }, { "freqb", 7 }, { "fineb", .21f }, { "mixb", .4f }, { "pmoscb", .7f }, { "pmfreqa", 1 },
                               { "pmenv", .3f }, { "pmfilter", 1 }, { "cutoff", .55f }, { "res", .3f }, { "envamt", .3f }, { "fd", .45f }, { "fs", .1f }, { "ar", .5f } });
    add ("SPAZZOLA DI VENTO", { { "sawa", 0 }, { "mixa", 0 }, { "noise", .9f }, { "cutoff", .45f }, { "res", .7f }, { "kbd", 2 }, { "aa", .5f }, { "ar", .6f },
                               { "lfoinit", .4f }, { "lforate", .15f }, { "wmfreqa", 0 }, { "wmfreqb", 0 }, { "wmfilter", 1 }, { "spread", .7f } });
    add ("FISCHIO DEL FILTRO", { { "sawa", 0 }, { "mixa", 0 }, { "cutoff", .5f }, { "res", 1 }, { "kbd", 2 }, { "glide", .2f }, { "ar", .4f }, { "lfoinit", .1f },
                               { "lforate", .6f }, { "wmfreqa", 0 }, { "wmfreqb", 0 }, { "wmfilter", 1 } });
    add ("ORGANO VELATO",    { { "sawa", 0 }, { "pulsea", 1 }, { "pwa", .5f }, { "pulseb", 1 }, { "freqb", 12 }, { "pwb", .5f }, { "mixb", .6f },
                               { "cutoff", .6f }, { "release", 0 }, { "spread", .4f } });
    add ("ZANZARA",          { { "sync", 1 }, { "sawa", 1 }, { "freqa", 12 }, { "lfoinit", .5f }, { "lforate", .35f }, { "wmfreqb", 0 }, { "cutoff", .6f },
                               { "res", .3f }, { "glide", .3f }, { "unison", 1 } });
    add ("PLUCK DI VETRO",   { { "sawa", 0 }, { "pulsea", 1 }, { "pwa", .3f }, { "sawb", 1 }, { "freqb", 12 }, { "mixb", .5f }, { "cutoff", .3f }, { "res", .45f },
                               { "envamt", .65f }, { "fd", .35f }, { "fs", 0 }, { "ad", .45f }, { "as", 0 }, { "ar", .4f }, { "kbd", 1 }, { "spread", .5f } });
    add ("CORDE DI VENERE",  { { "sawa", 1 }, { "sawb", 1 }, { "fineb", .15f }, { "mixb", .85f }, { "cutoff", .5f }, { "res", .1f }, { "envamt", .2f },
                               { "fa", .5f }, { "aa", .45f }, { "ar", .6f }, { "voices", 1 }, { "spread", .9f }, { "vintage", .6f } });
    add ("SCALINATA",        { { "sawa", 1 }, { "sawb", 1 }, { "lofreqb", 1 }, { "kbdb", 0 }, { "mixb", 0 }, { "pmoscb", .3f }, { "pmfilter", 1 }, { "pmfreqa", 0 },
                               { "cutoff", .4f }, { "res", .55f }, { "ar", .35f } });
    add ("OTTONI DI SEGA",   { { "sawa", 1 }, { "sawb", 1 }, { "mixb", .9f }, { "fineb", -.1f }, { "cutoff", .3f }, { "res", .2f }, { "envamt", .7f },
                               { "fa", .2f }, { "fd", .4f }, { "fs", .35f }, { "ftype", 0 }, { "kbd", 1 }, { "velf", .5f }, { "ar", .3f } });
    add ("TUONO",            { { "sawa", 1 }, { "freqa", -24 }, { "noise", .6f }, { "pmenv", .8f }, { "pmfreqa", 1 }, { "cutoff", .5f }, { "res", .4f },
                               { "envamt", .5f }, { "fd", .7f }, { "fs", 0 }, { "ad", .75f }, { "as", 0 }, { "ar", .7f } });
    add ("CAMPANE LONTANE",  { { "sawa", 0 }, { "pulsea", 1 }, { "pwa", .15f }, { "trib", 1 }, { "freqb", 24 }, { "fineb", .33f },
                               { "pmoscb", .45f }, { "pmfreqa", 1 }, { "pmenv", .2f }, { "cutoff", .6f }, { "ad", .7f }, { "as", 0 }, { "ar", .72f }, { "spread", .8f } });
    return v;
}

juce::File presetFolder()
{
    auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("MBStudio91").getChildFile ("IlProfeta");
    f.createDirectory();
    return f;
}
}

using namespace ilprofeta;

IlProfetaProcessor::IlProfetaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "IlProfeta", createLayout())
{
    for (auto* par : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (par)) raw[rp->paramID] = params.getRawParameterValue (rp->paramID);
    presets = factoryPresets();
}

bool IlProfetaProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void IlProfetaProcessor::prepareToPlay (double sampleRate, int) { synth.prepare (sampleRate); }

Params IlProfetaProcessor::readParams()
{
    Params s;
    s.pmEnv = f ("pmenv"); s.pmOscB = f ("pmoscb"); s.pmFreqA = b ("pmfreqa"); s.pmPwA = b ("pmpwa"); s.pmFilter = b ("pmfilter");
    s.lfoRate = f ("lforate"); s.lfoInitial = f ("lfoinit"); s.lfoSaw = b ("lfosaw"); s.lfoTri = b ("lfotri"); s.lfoSquare = b ("lfosq");
    s.wmMix = f ("wmmix"); s.wmFreqA = b ("wmfreqa"); s.wmFreqB = b ("wmfreqb"); s.wmPwA = b ("wmpwa"); s.wmPwB = b ("wmpwb"); s.wmFilter = b ("wmfilter");
    s.freqA = f ("freqa"); s.sawA = b ("sawa"); s.pulseA = b ("pulsea"); s.pwA = f ("pwa"); s.sync = b ("sync");
    s.freqB = f ("freqb"); s.fineB = f ("fineb"); s.sawB = b ("sawb"); s.triB = b ("trib"); s.pulseB = b ("pulseb"); s.pwB = f ("pwb");
    s.lowFreqB = b ("lofreqb"); s.kbdB = b ("kbdb");
    s.mixA = f ("mixa"); s.mixB = f ("mixb"); s.mixNoise = f ("noise");
    s.cutoff = f ("cutoff"); s.res = f ("res"); s.envAmt = f ("envamt"); s.kbd = i ("kbd"); s.filterType = i ("ftype");
    s.fA = f ("fa"); s.fD = f ("fd"); s.fS = f ("fs"); s.fR = f ("fr"); s.aA = f ("aa"); s.aD = f ("ad"); s.aS = f ("as"); s.aR = f ("ar");
    s.glide = f ("glide"); s.unison = b ("unison"); s.release = b ("release"); s.voices = i ("voices") == 1 ? 10 : 5;
    s.vintage = f ("vintage"); s.tolerance = f ("toll"); s.velFilter = f ("velf"); s.velAmp = f ("vela"); s.bendRange = f ("bend"); s.tune = f ("tune");
    s.spread = f ("spread"); s.volume = f ("volume");
    return s;
}

void IlProfetaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);
    synth.setParams (readParams());
    if (panicRequested.exchange (false)) synth.panic();

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    int done = 0;
    for (const auto meta : midi)
    {
        const int pos = juce::jlimit (0, n, meta.samplePosition);
        if (pos > done) { synth.render (L + done, R + done, pos - done); done = pos; }
        const auto m = meta.getMessage();
        if (m.isNoteOn()) synth.noteOn (m.getNoteNumber(), m.getVelocity());
        else if (m.isNoteOff()) synth.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel()) synth.pitchBend ((m.getPitchWheelValue() - 8192) / 8192.f);
        else if (m.isSustainPedalOn()) synth.sustain (true);
        else if (m.isSustainPedalOff()) synth.sustain (false);
        else if (m.isController() && m.getControllerNumber() == 1) synth.modWheel (m.getControllerValue() / 127.f);
        else if (m.isAllSoundOff() || m.isAllNotesOff()) synth.panic();
    }
    if (done < n) synth.render (L + done, R + done, n - done);
    lfoShown = synth.lfoValue();
    int mask = 0;
    const auto on = synth.voiceOn();
    for (int k = 0; k < Synth::maxVoices; ++k) if (on[(size_t) k]) mask |= 1 << k;
    voiceMask = mask;
}

void IlProfetaProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= (int) presets.size()) return;
    current = index;
    presets[(size_t) index].apply (params);
    currentName = presets[(size_t) index].name;
}

const juce::String IlProfetaProcessor::getProgramName (int index)
{
    return index >= 0 && index < (int) presets.size() ? presets[(size_t) index].name : juce::String();
}

void IlProfetaProcessor::replaceAll (const juce::ValueTree& t)
{
    params.replaceState (t.createCopy());
    // replaceState salta i parametri gia' uguali dopo l'arrotondamento: li riallinea uno per uno
    for (auto* par : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (par))
            if (auto* v = params.getRawParameterValue (rp->paramID))
                rp->setValueNotifyingHost (rp->convertTo0to1 (v->load()));
}

bool IlProfetaProcessor::savePreset (const juce::File& file)
{
    auto xml = params.copyState().createXml();
    if (xml == nullptr) return false;
    currentName = file.getFileNameWithoutExtension().toUpperCase();
    return xml->writeTo (file);
}

bool IlProfetaProcessor::loadPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! xml->hasTagName (params.state.getType())) return false;
    replaceAll (juce::ValueTree::fromXml (*xml));
    currentName = file.getFileNameWithoutExtension().toUpperCase();
    return true;
}

void IlProfetaProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    juce::XmlElement xml ("ILPROFETA");
    xml.addChildElement (params.copyState().createXml().release());
    xml.setAttribute ("program", current);
    xml.setAttribute ("name", currentName);
    copyXmlToBinary (xml, dest);
}

void IlProfetaProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName ("ILPROFETA")) return;
    current = juce::jlimit (0, (int) presets.size() - 1, xml->getIntAttribute ("program", 0));
    currentName = xml->getStringAttribute ("name", "INIT");
    if (auto* c = xml->getChildByName (params.state.getType())) replaceAll (juce::ValueTree::fromXml (*c));
}

juce::AudioProcessorEditor* IlProfetaProcessor::createEditor() { return new IlProfetaEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new IlProfetaProcessor(); }
