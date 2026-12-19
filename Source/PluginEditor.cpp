#include "PluginEditor.h"

namespace ui = mbstudio::ui;
namespace C = mbstudio::ui::colours;
using namespace ilprofeta;

namespace
{
constexpr int W = 1500, H = 586;
constexpr int knobW = 66, knobH = 74, btnW = 60, btnH = 24, gap = 16;
const char* amber = "ffffb020";
const char* blue = "ff3d8bff";
}

IlProfetaEditor::Knob* IlProfetaEditor::knob (const char* id, const char* label)
{
    auto* k = knobs.add (new Knob());
    k->label = label;
    k->s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 54, 15);
    addAndMakeVisible (k->s);
    k->a = std::make_unique<APVTS::SliderAttachment> (proc.params, id, k->s);
    return k;
}

juce::Component* IlProfetaEditor::toggle (const char* id, const char* text, const char* led)
{
    auto* t = toggles.add (new Toggle());
    t->b.setButtonText (text);
    t->b.setClickingTogglesState (true);
    t->b.getProperties().set ("ledColour", led);
    addAndMakeVisible (t->b);
    t->a = std::make_unique<APVTS::ButtonAttachment> (proc.params, id, t->b);
    return &t->b;
}

juce::Component* IlProfetaEditor::choice (const char* id)
{
    auto* c = choices.add (new Choice());
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.params.getParameter (id))) c->c.addItemList (p->choices, 1);
    addAndMakeVisible (c->c);
    c->a = std::make_unique<APVTS::ComboBoxAttachment> (proc.params, id, c->c);
    return &c->c;
}

IlProfetaEditor::IlProfetaEditor (IlProfetaProcessor& p)
    : AudioProcessorEditor (p), proc (p), keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);

    addAndMakeVisible (presetBox);
    presetBox.onChange = [this] { const int id = presetBox.getSelectedId(); if (id > 0 && id - 1 != proc.getCurrentProgram()) { proc.setCurrentProgram (id - 1); repaint(); } };
    for (auto* b : { &prevButton, &nextButton, &loadButton, &saveButton, &panicButton }) addAndMakeVisible (*b);
    prevButton.onClick = [this] { proc.setCurrentProgram (juce::jmax (0, proc.getCurrentProgram() - 1)); refreshPresets(); repaint(); };
    nextButton.onClick = [this] { proc.setCurrentProgram (juce::jmin (proc.getNumPrograms() - 1, proc.getCurrentProgram() + 1)); refreshPresets(); repaint(); };
    panicButton.getProperties().set ("led", true);
    panicButton.getProperties().set ("ledColour", "ffff3b30");
    panicButton.onClick = [this] { proc.requestPanic(); proc.keyboardState.allNotesOff (0); panicFlash = 15; };
    saveButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Salva suono IlProfeta", presetFolder().getChildFile (proc.currentName.toLowerCase() + ".profeta"), "*.profeta");
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc)
        { if (fc.getResult() != juce::File()) proc.savePreset (fc.getResult().withFileExtension ("profeta")); repaint(); });
    };
    loadButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Carica suono IlProfeta", presetFolder(), "*.profeta");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        { if (fc.getResult().existsAsFile()) proc.loadPreset (fc.getResult()); repaint(); });
    };

    // prima fila: modulazioni e oscillatori, nell'ordine del pannello
    sections.push_back ({ "POLY-MOD", 200, 0, { knob ("pmenv", "INV. FILTRO"), knob ("pmoscb", "VCO B") },
                          { toggle ("pmfreqa", "FREQ A", amber), toggle ("pmpwa", "PW A", amber), toggle ("pmfilter", "FILTRO", amber) } });
    sections.push_back ({ "LFO", 200, 0, { knob ("lforate", "FREQUENZA"), knob ("lfoinit", "INIZIALE") },
                          { toggle ("lfosaw", "SAW", blue), toggle ("lfotri", "TRI", blue), toggle ("lfosq", "SQUARE", blue) } });
    sections.push_back ({ "WHEEL-MOD", 200, 0, { knob ("wmmix", "LFO / RUMORE") },
                          { toggle ("wmfreqa", "FREQ A", amber), toggle ("wmfreqb", "FREQ B", amber), toggle ("wmpwa", "PW A", amber),
                            toggle ("wmpwb", "PW B", amber), toggle ("wmfilter", "FILTRO", amber) } });
    sections.push_back ({ "VCO A", 200, 0, { knob ("freqa", "FREQUENZA"), knob ("pwa", "PW") },
                          { toggle ("sawa", "SAW"), toggle ("pulsea", "PULSE"), toggle ("sync", "SYNC", amber) } });
    sections.push_back ({ "VCO B", 222, 0, { knob ("freqb", "FREQUENZA"), knob ("fineb", "FINE"), knob ("pwb", "PW") },
                          { toggle ("sawb", "SAW"), toggle ("trib", "TRI"), toggle ("pulseb", "PULSE"), toggle ("lofreqb", "LO FREQ", amber), toggle ("kbdb", "KBD", amber) } });
    sections.push_back ({ "ESECUZIONE", 282, 0, { knob ("velf", "VEL FILTRO"), knob ("vela", "VEL AMP"), knob ("bend", "BEND"), knob ("tune", "ACCORDATURA") }, {} });
    // seconda fila: suono e uscita
    sections.push_back ({ "MIXER", 212, 1, { knob ("mixa", "VCO A"), knob ("mixb", "VCO B"), knob ("noise", "RUMORE") }, {} });
    sections.push_back ({ "FILTRO", 222, 1, { knob ("cutoff", "FREQUENZA"), knob ("res", "RISONANZA"), knob ("envamt", "INVILUPPO") },
                          { choice ("kbd"), choice ("ftype") }, 2 });
    sections.push_back ({ "INVILUPPO FILTRO", 282, 1, { knob ("fa", "ATTACCO"), knob ("fd", "DECADIM."), knob ("fs", "SOSTEGNO"), knob ("fr", "RILASCIO") }, {} });
    sections.push_back ({ "INVILUPPO AMP", 282, 1, { knob ("aa", "ATTACCO"), knob ("ad", "DECADIM."), knob ("as", "SOSTEGNO"), knob ("ar", "RILASCIO") }, {} });
    sections.push_back ({ "GENERALE", 352, 1, { knob ("glide", "GLIDE"), knob ("vintage", "VINTAGE"), knob ("toll", "TOLLERANZA"), knob ("spread", "SPAZIO"), knob ("volume", "VOLUME") },
                          { toggle ("unison", "UNISON", amber), toggle ("release", "RELEASE"), choice ("voices") } });

    keyboard.setAvailableRange (24, 96);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, C::ledGreen.withAlpha (.6f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, C::ledBlue.withAlpha (.25f));
    addAndMakeVisible (keyboard);

    refreshPresets();
    setSize (W, H);
    startTimerHz (25);
}

IlProfetaEditor::~IlProfetaEditor() { setLookAndFeel (nullptr); }

void IlProfetaEditor::refreshPresets()
{
    presetBox.clear (juce::dontSendNotification);
    presetBox.addSectionHeading ("MBSTUDIO91");
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (juce::String (i + 1).paddedLeft ('0', 2) + "  " + proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
}

void IlProfetaEditor::timerCallback()
{
    if (presetBox.getSelectedId() != proc.getCurrentProgram() + 1) refreshPresets();
    if (panicFlash > 0) { --panicFlash; panicButton.setToggleState (panicFlash > 0, juce::dontSendNotification); }
    const int m = proc.voiceMask.load();
    if (m != lastMask) { lastMask = m; repaint (ledArea); }
    repaint (sections[1].area.withHeight (22));      // LED dell'LFO
}

void IlProfetaEditor::resized()
{
    auto r = getLocalBounds().reduced (20, 10);
    header = r.removeFromTop (54);
    {
        auto h = header;
        panicButton.setBounds (h.removeFromRight (80).withSizeKeepingCentre (80, 28)); h.removeFromRight (12);
        saveButton.setBounds (h.removeFromRight (76).withSizeKeepingCentre (76, 28)); h.removeFromRight (6);
        loadButton.setBounds (h.removeFromRight (84).withSizeKeepingCentre (84, 28)); h.removeFromRight (12);
        nextButton.setBounds (h.removeFromRight (30).withSizeKeepingCentre (30, 28));
        presetBox.setBounds (h.removeFromRight (300).withSizeKeepingCentre (300, 28));
        prevButton.setBounds (h.removeFromRight (30).withSizeKeepingCentre (30, 28));
        ledArea = h.withTrimmedLeft (440).removeFromLeft (300);
    }
    r.removeFromTop (10);
    r.removeFromBottom (14);
    keyboard.setBounds (r.removeFromBottom (82));
    keyboard.setKeyWidth ((float) keyboard.getWidth() / 43.f);
    r.removeFromBottom (12);
    const int rowH = (r.getHeight() - 12) / 2;
    for (int row = 0; row < 2; ++row)
    {
        auto band = juce::Rectangle<int> (r.getX(), r.getY() + row * (rowH + 12), r.getWidth(), rowH);
        int x = band.getX();
        for (auto& s : sections)
        {
            if (s.row != row) continue;
            s.area = { x, band.getY(), s.width, band.getHeight() };
            x += s.width + gap;
            auto a = s.area.withTrimmedTop (22);
            auto kr = a.removeFromTop (knobH + 14);
            for (auto* k : s.knobs) k->s.setBounds (kr.removeFromLeft (knobW + 4).withTrimmedTop (14).withSizeKeepingCentre (knobW, knobH - 4));
            a.removeFromTop (6);
            const int per = s.buttonsPerRow;
            for (size_t i = 0; i < s.buttons.size(); ++i)
            {
                const int col = (int) i % per, line = (int) i / per;
                auto* c = s.buttons[i];
                const bool isCombo = dynamic_cast<juce::ComboBox*> (c) != nullptr;
                const int w = isCombo ? (per == 2 ? 100 : 76) : btnW + (per == 2 ? 30 : 4);
                c->setBounds (a.getX() + col * (w + 6), a.getY() + line * (btnH + 6), w, btnH);
            }
        }
    }
}

void IlProfetaEditor::paint (juce::Graphics& g)
{
    ui::paintChassis (g, getLocalBounds());
    // livrea: linea in alto che ricorda lo strumento originale (legno di noce del mobile del Prophet-5)
    {
        struct Part { juce::Colour c; float weight; };
        const Part parts[] = { { juce::Colour (0xff6b4429), 1.f } };
        const float w = (float) getWidth(), h = 4.f;
        float total = 0.f, x = 0.f;
        for (const auto& pt : parts) total += pt.weight;
        for (const auto& pt : parts) { const float pw = w * pt.weight / total; g.setColour (pt.c); g.fillRect (x, 0.f, pw + 1.f, h); x += pw; }
        g.setColour (juce::Colour (0xff8a5c3a)); g.fillRect (0.f, 0.f, w, 1.f);   // filo di luce
        g.setColour (juce::Colours::black.withAlpha (.6f)); g.fillRect (0.f, h, w, 1.f);
    }
    ui::paintBrand (g, header.withWidth (380).reduced (0, 8).toFloat(), "IL PROFETA");
    // LED delle voci
    {
        const int nv = proc.params.getRawParameterValue ("voices")->load() > .5f ? 10 : 5;
        auto a = ledArea.toFloat();
        ui::paintPrinted (g, a.removeFromLeft (52), "VOCI", 12.f, juce::Justification::centredLeft, C::printDim);
        for (int i = 0; i < nv; ++i)
            ui::paintLed (g, { a.getX() + 10.f + i * 22.f, a.getCentreY() }, 4.f, C::ledGreen, (lastMask >> i) & 1 ? 1.f : 0.f);
    }
    ui::paintEngravedLine (g, { 20.f, (float) header.getBottom() + 4.f }, { (float) W - 20.f, (float) header.getBottom() + 4.f });
    for (size_t si = 0; si < sections.size(); ++si)
    {
        auto& s = sections[si];
        ui::paintChip (g, { (float) s.area.getX(), (float) s.area.getY(), ui::chipWidth (s.title, 15.f) + 14.f, 15.f }, s.title, 15.f);
        if (si == 1)
        {
            const float lv = proc.lfoShown.load();
            ui::paintLed (g, { (float) s.area.getRight() - 12.f, (float) s.area.getY() + 8.f }, 4.f, C::ledBlue, .5f + .5f * lv);
        }
        for (auto* k : s.knobs)
            ui::paintPrinted (g, k->s.getBounds().toFloat().withY ((float) s.area.getY() + 22.f).withHeight (13.f).expanded (6.f, 0), k->label, 11.f,
                              juce::Justification::centred, C::printDim);
        // separatore inciso a destra della sezione
        if (si + 1 < sections.size() && sections[si + 1].row == s.row)
            ui::paintEngravedLine (g, { (float) s.area.getRight() + gap / 2.f, (float) s.area.getY() + 4.f },
                                      { (float) s.area.getRight() + gap / 2.f, (float) s.area.getBottom() - 4.f });
    }
    ui::paintLogo (g, { (float) W - 200.f, (float) H - 21.f, 180.f, 13.f }, false, ui::Imprint::debossed, juce::Justification::right);
}
