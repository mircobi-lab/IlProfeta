#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "MBStudioLookAndFeel.h"

class IlProfetaEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit IlProfetaEditor (IlProfetaProcessor&);
    ~IlProfetaEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using APVTS = juce::AudioProcessorValueTreeState;
    struct Knob
    {
        juce::Slider s { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::String label;
        std::unique_ptr<APVTS::SliderAttachment> a;
    };
    struct Toggle
    {
        juce::TextButton b;
        std::unique_ptr<APVTS::ButtonAttachment> a;
    };
    struct Choice
    {
        juce::ComboBox c;
        std::unique_ptr<APVTS::ComboBoxAttachment> a;
    };
    struct Section
    {
        juce::String title; int width = 200; int row = 0;
        std::vector<Knob*> knobs; std::vector<juce::Component*> buttons; int buttonsPerRow = 3;
        juce::Rectangle<int> area;
    };

    void timerCallback() override;
    Knob* knob (const char* id, const char* label);
    juce::Component* toggle (const char* id, const char* text, const char* led = "ff3ee05c");
    juce::Component* choice (const char* id);
    void refreshPresets();

    IlProfetaProcessor& proc;
    mbstudio::ui::HardwareLookAndFeel lnf;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<Toggle> toggles;
    juce::OwnedArray<Choice> choices;
    std::vector<Section> sections;

    juce::ComboBox presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, loadButton { "CARICA" }, saveButton { "SALVA" }, panicButton { "PANIC" };
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Rectangle<int> header, ledArea;
    int panicFlash = 0, lastMask = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (IlProfetaEditor)
};
