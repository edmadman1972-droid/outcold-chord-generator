#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace ocui
{
const juce::Colour bg { 0xff141b27 }, panel { 0xff1c2635 }, line { 0xff2b3747 }, cream { 0xffefe3c8 },
                   ice { 0xff8fc1dc }, acc { 0xffff5a3c }, mut { 0xff9aa8b6 };
}

class ChordGenEditor;

class RollView : public juce::Component
{
public:
    explicit RollView (ChordGenEditor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
private:
    ChordGenEditor& ed;
};

class ChordCard : public juce::Component
{
public:
    ChordCard();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::String name, sub; bool active = false, locked = false;
    juce::TextButton lockB { "Lock" }, swapB { "Swap" };
    std::function<void()> onAudition;
};

class DragTile : public juce::Component
{
public:
    DragTile (const juce::String& label, const juce::String& k) : text (label), kind (k) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { dragging = false; }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<juce::File (const juce::String&)> makeFile;   // writes a temp .mid and returns it
    std::function<void (const juce::String&)> onClick;            // saves to Music folder
    juce::String text, kind; bool dragging = false;
};

class ChordGenEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ChordGenEditor (ChordGenProcessor&);
    ~ChordGenEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    ChordGenProcessor& proc;
    int activeBar = -1;

private:
    void timerCallback() override;
    void refresh();
    void changed (bool regenMelody);
    void updateSummary();
    void status (const juce::String& s) { statusL.setText (s, juce::dontSendNotification); }

    juce::LookAndFeel_V4 laf;
    juce::Image logo;
    RollView roll { *this };

    juce::TextButton playB { "Play" }, chordsB { "New chords" }, melodyB { "New melody" }, undoB { "Undo" };
    juce::Label loopL, sumL, statusL, hostL;

    juce::OwnedArray<juce::TextButton> styleBs, colourBs, denBs;
    juce::ComboBox keyBox, barsBox, entryBox;
    juce::ToggleButton melT { "Melody on" }, drumsT { "Drums and bass groove" };
    juce::Slider bpmS, volS;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volA;
    juce::OwnedArray<ChordCard> cards;
    juce::OwnedArray<DragTile> tiles;
    int lastVersion = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordGenEditor)
};
