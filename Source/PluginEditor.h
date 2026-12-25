#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <set>

#include "Look.h"

class ChordGenEditor;

// Piano roll for the current section. In edit mode you can add, move and delete melody notes.
class RollView : public juce::Component
{
public:
    explicit RollView (ChordGenEditor& e) : ed (e) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool editMode = false;
private:
    ChordGenEditor& ed;
    int lo = 48, hi = 84, tot = 64; float top = 26, rh = 6, sx = 8;
    bool frozen = false, creating = false, moved = false;
    int dragIdx = -1, downStep = 0, downN = 0, origT = 0, origN = 0;
    static constexpr float gx = 30; // note-name gutter
    int stepAt (float x) const { return juce::jlimit (0, tot - 1, (int) ((x - gx) / sx)); }
    int noteAt (float y) const { return juce::jlimit (lo, hi, hi - (int) std::floor ((y - top) / rh)); }
};

class ChordCard : public juce::Component, public juce::SettableTooltipClient
{
public:
    ChordCard();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    juce::String name, sub; bool active = false, locked = false, selected = false;
    std::vector<int> notes;
    juce::TextButton lockB { "Lock" }, swapB { "Swap" };
    std::function<void()> onAudition;
};

class DragTile : public juce::Component, public juce::SettableTooltipClient
{
public:
    DragTile (const juce::String& label, const juce::String& k) : text (label), kind (k) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { dragging = false; }
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<juce::File (const juce::String&, bool)> makeFile;  // (kind, forDrag) -> written file
    juce::String text, kind; bool dragging = false, over = false;
    void mouseEnter (const juce::MouseEvent&) override { over = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { over = false; repaint(); }
};

// Two-octave keyboard for the chord detector.
class MiniKeys : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::set<int> picked, held;
    std::function<void()> onChange;
    static constexpr int first = 48; // C3
private:
    int noteAt (juce::Point<float>) const;
    juce::Rectangle<float> keyRect (int note) const;
};

// First-run quick guide
class GuideOverlay : public juce::Component
{
public:
    GuideOverlay();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override { if (onClose) onClose(); }
    juce::TextButton okB { "Got it - let's make a beat" };
    std::function<void()> onClose;
};

class ChordGenEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ChordGenEditor (ChordGenProcessor&);
    ~ChordGenEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    ChordGenProcessor& proc;
    int activeBar = -1, selBar = 0;
    void changed();                 // engine changed: rebuild sound and refresh
    void status (const juce::String& s) { statusL.setText (s, juce::dontSendNotification); }
    int playingStepInSection() const;
    void showTab (int t);
    RollView& getRoll() { return roll; }

private:
    void timerCallback() override;
    void refresh();
    void updateSummary();
    void layoutPages();
    void runDetector();
    void refreshIdeas();
    juce::File writeExport (const juce::String& kind, bool forDrag);
    juce::Label* addLabel (juce::Component& parent, const juce::String& text, bool small = true);

    ocui::Look laf;
    juce::TooltipWindow tips { this, 500 };
    juce::TextButton linkB { "LINK" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> linkA;
    juce::TextButton helpB { "? Quick guide" };
    GuideOverlay guide;
    juce::Image logo;
    RollView roll { *this };

    // left side
    juce::OwnedArray<juce::TextButton> secBs;
    juce::TextButton songB { "Loop section" }, editB { "Edit melody" };
    juce::ComboBox arrBox;
    juce::TextButton playB { "Play" }, chordsB { "New chords" }, melodyB { "New melody" }, undoB { "Undo" };
    juce::Label loopL, sumL, statusL, hostL;
    juce::OwnedArray<ChordCard> cards;
    juce::OwnedArray<DragTile> tiles;
    juce::Slider volS;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volA;

    // right side tabs
    juce::OwnedArray<juce::TextButton> tabBs;
    juce::OwnedArray<juce::Component> pages;
    juce::OwnedArray<juce::Label> labels;
    int tab = 0;

    // style page
    juce::ComboBox packBox, keyBox, barsBox, voicingBox, spreadBox;
    juce::OwnedArray<juce::TextButton> styleBs, colourBs;
    juce::Slider moodS, bpmS;
    juce::ToggleButton borrowT { "Borrowed chords (surprise colour)" };
    // sound page
    juce::ComboBox chordSndBox, arpBox, rateBox, melSndBox, ctrSndBox, grooveBox;
    juce::ToggleButton drumsT { "Drums and bass groove" }, slideT { "808 slides" };
    juce::Slider humanS, strumS;
    juce::ComboBox strumDirBox;
    // melody page
    juce::ToggleButton melT { "Melody on" }, counterT { "Countermelody under the top line" };
    juce::ComboBox entryBox;
    juce::OwnedArray<juce::TextButton> modeBs, denBs;
    // tools page
    MiniKeys keys;
    juce::TextButton clearKeysB { "Clear" }, hearB { "Hear it" }, putB { "Put in selected bar" };
    juce::Label detL;
    juce::OwnedArray<juce::TextButton> nextBs;
    oc::Engine::Detected det;
    // save page
    juce::ComboBox ideasBox;
    juce::TextButton saveIdeaB { "Save idea" }, loadIdeaB { "Load" }, delIdeaB { "Delete" }, exportPresetB { "Export preset" }, importPresetB { "Import preset" };
    juce::Array<juce::File> ideaFiles;
    std::unique_ptr<juce::FileChooser> chooser;

    int lastVersion = -1;
    std::vector<int> lastHeld;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordGenEditor)
};
