#include "PluginEditor.h"
#include "BinaryData.h"

using namespace ocui;

static juce::Font font (float h, bool bold = true) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }

static juce::File exportFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("OutCold Chord Generator");
}

// ---------------------------------------------------------------- roll
void RollView::paint (juce::Graphics& g)
{
    auto& e = ed.proc.engine;
    auto r = getLocalBounds().toFloat();
    g.setColour (panel); g.fillRoundedRectangle (r, 10);
    g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 10, 1.5f);
    if (e.chords.empty()) return;

    struct N { int t, d, n, k; };
    std::vector<N> ns;
    const auto& s = e.st();
    auto ks = e.kicks();
    for (size_t b = 0; b < e.chords.size(); ++b)
    {
        auto v = e.voice (e.chords[b]);
        for (auto& [o, l] : s.rh) for (int n : v) ns.push_back ({ (int) b * 16 + o, l, n, 0 });
        if (e.drums) for (size_t i = 0; i < ks.size(); ++i) ns.push_back ({ (int) b * 16 + ks[i], (i + 1 < ks.size() ? ks[i + 1] : 16) - ks[i], e.bassNote (e.chords[b]), 2 });
        else ns.push_back ({ (int) b * 16, 16, e.bassNote (e.chords[b]), 2 });
    }
    if (e.melOn) for (auto& m : e.melody) ns.push_back ({ m.t, m.d, m.n, 1 });

    int lo = 127, hi = 0;
    for (auto& n : ns) { lo = std::min (lo, n.n); hi = std::max (hi, n.n); }
    lo -= 1; hi += 1;
    const float top = 26, W = r.getWidth(), H = r.getHeight();
    const int tot = (int) e.chords.size() * 16;
    const float rh = (H - top - 6) / (float) (hi - lo + 1), sx = W / (float) tot;
    auto y = [&] (int n) { return top + (float) (hi - n) * rh; };

    for (int n = lo; n <= hi; ++n)
    {
        int pc = n % 12;
        if (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10) { g.setColour (bg.withAlpha (0.45f)); g.fillRect (0.0f, y (n), W, rh); }
    }
    for (int st = 0; st <= tot; st += 4)
    {
        g.setColour (line.withAlpha (st % 16 ? 0.5f : 1.0f));
        g.fillRect ((float) st * sx, st % 16 ? top : 0.0f, st % 16 ? 1.0f : 1.5f, H);
    }
    g.setFont (font (sx * 16 < 60 ? 11.0f : 13.0f));
    for (size_t b = 0; b < e.chords.size(); ++b)
    {
        g.setColour ((int) b == ed.activeBar ? acc : cream);
        g.drawText (e.chordName (e.chords[b]), juce::Rectangle<float> ((float) b * 16 * sx + 6, 4, 16 * sx - 8, 18), juce::Justification::centredLeft);
    }
    for (auto& n : ns)
    {
        g.setColour (n.k == 1 ? acc : n.k == 0 ? ice : mut.withAlpha (0.55f));
        float h = std::max (3.0f, rh - 2);
        g.fillRoundedRectangle ((float) n.t * sx + 1, y (n.n) + 1, std::max (2.0f, n.d * sx - 2), h, std::min (3.0f, h / 2));
    }
    double ph = ed.proc.playStep.load();
    if (ph >= 0) { g.setColour (acc); g.fillRect ((float) std::fmod (ph, (double) tot) * sx, 0.0f, 2.0f, H); }
}

// ---------------------------------------------------------------- chord card
ChordCard::ChordCard()
{
    for (auto* b : { &lockB, &swapB })
    {
        addAndMakeVisible (*b);
        b->setColour (juce::TextButton::buttonColourId, panel);
        b->setColour (juce::TextButton::textColourOffId, cream);
    }
}
void ChordCard::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1);
    g.setColour (locked ? panel : bg); g.fillRoundedRectangle (r, 9);
    g.setColour (active ? acc : line); g.drawRoundedRectangle (r, 9, 1.5f);
    g.setColour (cream); g.setFont (font (22));
    g.drawText (name, 10, 6, getWidth() - 20, 28, juce::Justification::centredLeft);
    g.setColour (mut); g.setFont (font (12, false));
    g.drawText (sub, 10, 34, getWidth() - 20, 16, juce::Justification::centredLeft);
}
void ChordCard::resized()
{
    auto r = getLocalBounds().reduced (4).removeFromBottom (30);
    lockB.setBounds (r.removeFromLeft (r.getWidth() / 2).reduced (2, 0));
    swapB.setBounds (r.reduced (2, 0));
}
void ChordCard::mouseDown (const juce::MouseEvent& ev) { if (ev.y < getHeight() - 34 && onAudition) onAudition(); }

// ---------------------------------------------------------------- drag tile
void DragTile::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1);
    bool full = kind == "full";
    g.setColour (full ? acc : panel); g.fillRoundedRectangle (r, 8);
    g.setColour (full ? acc : line); g.drawRoundedRectangle (r, 8, 1.5f);
    g.setColour (full ? juce::Colours::white : cream); g.setFont (font (14));
    g.drawText (text, getLocalBounds(), juce::Justification::centred);
}
void DragTile::mouseDrag (const juce::MouseEvent& ev)
{
    if (dragging || ev.getDistanceFromDragStart() < 6 || ! makeFile) return;
    dragging = true;
    auto f = makeFile (kind);
    if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}
void DragTile::mouseUp (const juce::MouseEvent&) { if (! dragging && onClick) onClick (kind); dragging = false; }

// ---------------------------------------------------------------- editor
ChordGenEditor::ChordGenEditor (ChordGenProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    laf.setColour (juce::TextButton::buttonColourId, panel);
    laf.setColour (juce::TextButton::buttonOnColourId, cream);
    laf.setColour (juce::TextButton::textColourOffId, cream);
    laf.setColour (juce::TextButton::textColourOnId, bg);
    laf.setColour (juce::ComboBox::backgroundColourId, panel);
    laf.setColour (juce::ComboBox::textColourId, cream);
    laf.setColour (juce::ComboBox::outlineColourId, line);
    laf.setColour (juce::ComboBox::arrowColourId, cream);
    laf.setColour (juce::PopupMenu::backgroundColourId, panel);
    laf.setColour (juce::PopupMenu::textColourId, cream);
    laf.setColour (juce::PopupMenu::highlightedBackgroundColourId, ice);
    laf.setColour (juce::PopupMenu::highlightedTextColourId, bg);
    laf.setColour (juce::ToggleButton::textColourId, cream);
    laf.setColour (juce::ToggleButton::tickColourId, acc);
    laf.setColour (juce::ToggleButton::tickDisabledColourId, mut);
    laf.setColour (juce::Slider::thumbColourId, acc);
    laf.setColour (juce::Slider::trackColourId, ice);
    laf.setColour (juce::Slider::backgroundColourId, line);
    laf.setColour (juce::Slider::textBoxTextColourId, cream);
    laf.setColour (juce::Slider::textBoxOutlineColourId, line);
    laf.setColour (juce::Label::textColourId, cream);
    setLookAndFeel (&laf);

    logo = juce::ImageCache::getFromMemory (BinaryData::logo_png, BinaryData::logo_pngSize);
    addAndMakeVisible (roll);

    for (auto* b : { &playB, &chordsB, &melodyB, &undoB }) addAndMakeVisible (*b);
    playB.setColour (juce::TextButton::buttonColourId, acc);
    playB.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    playB.onClick = [this] { proc.preview.store (! proc.preview.load()); refresh(); };
    chordsB.onClick = [this] { proc.engine.pushUndo(); proc.engine.genChords(); changed (true); };
    melodyB.onClick = [this] { proc.engine.pushUndo(); proc.engine.genMelody(); changed (false); };
    undoB.onClick = [this] { if (proc.engine.popUndo()) changed (false); };

    for (auto* l : { &loopL, &sumL, &statusL, &hostL }) addAndMakeVisible (*l);
    loopL.setColour (juce::Label::textColourId, mut); loopL.setFont (font (13)); loopL.setJustificationType (juce::Justification::centredRight);
    sumL.setFont (font (14)); statusL.setColour (juce::Label::textColourId, mut); statusL.setFont (font (12, false));
    hostL.setColour (juce::Label::textColourId, mut); hostL.setFont (font (12, false));

    for (int i = 0; i < (int) oc::styles().size(); ++i)
    {
        auto* b = styleBs.add (new juce::TextButton (oc::styles()[(size_t) i].name));
        b->setClickingTogglesState (false);
        b->onClick = [this, i] { proc.engine.pushUndo(); proc.engine.setStyle (i); changed (false); };
        addAndMakeVisible (b);
    }
    const char* cxNames[] = { "Triads", "7ths", "Lush 9/11/13" };
    for (int i = 0; i < 3; ++i)
    {
        auto* b = colourBs.add (new juce::TextButton (cxNames[i]));
        b->onClick = [this, i] { proc.engine.pushUndo(); proc.engine.setColour (i + 1); changed (false); };
        addAndMakeVisible (b);
    }
    const char* dNames[] = { "Sparse", "Normal", "Busy" };
    for (int i = 0; i < 3; ++i)
    {
        auto* b = denBs.add (new juce::TextButton (dNames[i]));
        b->onClick = [this, i] { proc.engine.pushUndo(); proc.engine.den = i + 1; proc.engine.genMelody(); changed (false); };
        addAndMakeVisible (b);
    }

    addAndMakeVisible (keyBox);
    keyBox.onChange = [this] { int k = keyBox.getSelectedId() - 1; if (k >= 0 && k != proc.engine.key) { proc.engine.setKey (k); changed (false); } };
    addAndMakeVisible (barsBox);
    barsBox.addItem ("4 bars", 4); barsBox.addItem ("8 bars", 8);
    barsBox.onChange = [this] { int b = barsBox.getSelectedId(); if (b != proc.engine.bars) { proc.engine.pushUndo(); proc.engine.bars = b; proc.engine.genChords(); changed (true); } };
    addAndMakeVisible (entryBox);
    entryBox.addItem ("Comes in after the first loop", 1); entryBox.addItem ("Comes in straight away", 2);
    entryBox.onChange = [this] { proc.engine.entry = entryBox.getSelectedId() == 1; changed (false); };

    addAndMakeVisible (melT); melT.onClick = [this] { proc.engine.melOn = melT.getToggleState(); changed (false); };
    addAndMakeVisible (drumsT); drumsT.onClick = [this] { proc.engine.drums = drumsT.getToggleState(); changed (false); };

    addAndMakeVisible (bpmS);
    bpmS.setSliderStyle (juce::Slider::LinearHorizontal);
    bpmS.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 24);
    bpmS.setRange (60, 170, 1); bpmS.setTextValueSuffix (" BPM");
    bpmS.onValueChange = [this] { proc.engine.bpm = (int) bpmS.getValue(); proc.rebuild(); updateSummary(); };

    addAndMakeVisible (volS);
    volS.setSliderStyle (juce::Slider::LinearHorizontal);
    volS.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    volA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, "volume", volS);

    for (int i = 0; i < 8; ++i)
    {
        auto* c = cards.add (new ChordCard());
        c->onAudition = [this, i] { proc.audition (i); };
        c->lockB.onClick = [this, i] { auto& ch = proc.engine.chords; if (i < (int) ch.size()) { ch[(size_t) i].lock = ! ch[(size_t) i].lock; refresh(); } };
        c->swapB.onClick = [this, i] { proc.engine.pushUndo(); proc.engine.reroll (i); proc.engine.genMelody(); changed (false); proc.audition (i); };
        addChildComponent (c);
    }

    const char* tl[][2] = { { "Chords", "chords" }, { "Bass", "bass" }, { "Melody", "melody" }, { "Full loop", "full" } };
    for (auto& t : tl)
    {
        auto* d = tiles.add (new DragTile (t[0], t[1]));
        d->makeFile = [this] (const juce::String& kind)
        {
            auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("OutCold Chords").getChildFile (proc.engine.fileName (kind));
            proc.engine.writeMidi (kind, f);
            return f;
        };
        d->onClick = [this] (const juce::String& kind)
        {
            auto f = exportFolder().getChildFile (proc.engine.fileName (kind));
            if (proc.engine.writeMidi (kind, f)) { status ("Saved to Music/OutCold Chord Generator: " + f.getFileName()); f.revealToUser(); }
            else status ("Couldn't save the MIDI file.");
        };
        addAndMakeVisible (d);
    }
    status ("Drag a tile into Reason's sequencer, or click it to save the .mid file.");

    setSize (980, 680);
    refresh();
    startTimerHz (30);
}

ChordGenEditor::~ChordGenEditor() { setLookAndFeel (nullptr); }

void ChordGenEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    if (logo.isValid())
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path circle; circle.addEllipse (16, 8, 64, 64);
        g.reduceClipRegion (circle);
        g.drawImageWithin (logo, 16, 8, 64, 64, juce::RectanglePlacement::centred);
    }
    g.setColour (cream); g.setFont (font (26));
    g.drawText ("OUTCOLD CHORD GENERATOR", 92, 14, 520, 30, juce::Justification::centredLeft);
    g.setColour (mut); g.setFont (font (13, false));
    g.drawText ("Pick a style, build the chords, let the top line come in, drag the MIDI into Reason.", 92, 44, 560, 20, juce::Justification::centredLeft);
    g.setColour (line); g.fillRect (0, 80, getWidth(), 1);

    g.setColour (cream); g.setFont (font (16));
    g.drawText ("STYLE", 640, 92, 200, 20, juce::Justification::centredLeft);
    g.drawText ("TOP LINE", 640, 384, 200, 20, juce::Justification::centredLeft);
    g.drawText ("DRAG INTO REASON", 640, 528, 300, 20, juce::Justification::centredLeft);
    g.setColour (mut); g.setFont (font (12));
    g.drawText ("Chord colour", 640, 250, 200, 16, juce::Justification::centredLeft);
    g.drawText ("Melody density", 640, 468, 200, 16, juce::Justification::centredLeft);
    g.drawText ("Volume", 780, 20, 60, 16, juce::Justification::centredRight);
}

void ChordGenEditor::resized()
{
    volS.setBounds (846, 16, 118, 24);
    hostL.setBounds (640, 44, 324, 20);
    roll.setBounds (16, 92, 604, 270);
    int x = 16;
    for (auto [b, w] : { std::pair { &playB, 90 }, { &chordsB, 118 }, { &melodyB, 118 }, { &undoB, 76 } }) { b->setBounds (x, 372, w, 38); x += w + 8; }
    loopL.setBounds (x, 372, 620 - x, 38);
    sumL.setBounds (16, 416, 604, 22);
    statusL.setBounds (640, 652, 324, 20);

    for (int i = 0; i < (int) styleBs.size(); ++i) styleBs[i]->setBounds (640 + (i % 3) * 110, 118 + (i / 3) * 46, 104, 40);
    keyBox.setBounds (640, 214, 160, 30);
    barsBox.setBounds (808, 214, 156, 30);
    for (int i = 0; i < 3; ++i) colourBs[i]->setBounds (640 + i * 110, 270, 104, 34);
    bpmS.setBounds (636, 312, 330, 30);
    drumsT.setBounds (640, 346, 324, 28);
    melT.setBounds (640, 408, 160, 28);
    entryBox.setBounds (640, 436, 324, 28);
    for (int i = 0; i < 3; ++i) denBs[i]->setBounds (640 + i * 110, 488, 104, 32);
    for (int i = 0; i < 4; ++i) tiles[i]->setBounds (640 + (i % 2) * 166, 554 + (i / 2) * 48, 158, 42);

    int nb = (int) proc.engine.chords.size();
    int perRow = 4, cw = (604 - 3 * 10) / 4, chH = 108;
    for (int i = 0; i < 8; ++i)
    {
        cards[i]->setVisible (i < nb);
        cards[i]->setBounds (16 + (i % perRow) * (cw + 10), 446 + (i / perRow) * (chH + 8), cw, chH);
    }
}

void ChordGenEditor::changed (bool)
{
    proc.rebuild();
    refresh();
}

void ChordGenEditor::updateSummary()
{
    auto& e = proc.engine;
    juce::StringArray nm;
    for (auto& c : e.chords) nm.add (e.chordName (c));
    sumL.setText (nm.joinIntoString (juce::String::fromUTF8 (" \xe2\x80\x93 ")) + "    " + e.keyLabel() + juce::String::fromUTF8 (" \xc2\xb7 ") + juce::String (e.bpm) + " BPM", juce::dontSendNotification);
}

void ChordGenEditor::refresh()
{
    auto& e = proc.engine;
    for (int i = 0; i < (int) styleBs.size(); ++i) styleBs[i]->setToggleState (i == e.style, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) colourBs[i]->setToggleState (i + 1 == e.cx, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) denBs[i]->setToggleState (i + 1 == e.den, juce::dontSendNotification);
    keyBox.clear (juce::dontSendNotification);
    for (int i = 0; i < 12; ++i) keyBox.addItem (juce::String::fromUTF8 (oc::keyNames()[(size_t) i]) + (e.st().minor ? " minor" : " major"), i + 1);
    keyBox.setSelectedId (e.key + 1, juce::dontSendNotification);
    barsBox.setSelectedId (e.bars, juce::dontSendNotification);
    entryBox.setSelectedId (e.entry ? 1 : 2, juce::dontSendNotification);
    melT.setToggleState (e.melOn, juce::dontSendNotification);
    drumsT.setToggleState (e.drums, juce::dontSendNotification);
    bpmS.setValue (e.bpm, juce::dontSendNotification);
    undoB.setEnabled (e.canUndo());
    playB.setButtonText (proc.preview.load() ? "Stop" : "Play");

    auto nm = e.names();
    for (int i = 0; i < 8; ++i)
    {
        auto* c = cards[i];
        if (i < (int) e.chords.size())
        {
            const auto& ch = e.chords[(size_t) i];
            c->name = e.chordName (ch);
            juce::StringArray notes;
            for (int n : e.voice (ch)) notes.add (juce::String::fromUTF8 (nm[(size_t) (n % 12)]));
            c->sub = e.roman (ch) + juce::String::fromUTF8 (" \xc2\xb7 ") + notes.joinIntoString (" ");
            c->locked = ch.lock;
            c->lockB.setButtonText (ch.lock ? "Locked" : "Lock");
            c->lockB.setColour (juce::TextButton::textColourOffId, ch.lock ? acc : cream);
        }
        c->repaint();
    }
    updateSummary();
    resized();
    roll.repaint();
    repaint();
}

void ChordGenEditor::timerCallback()
{
    if (proc.stateVersion.load() != lastVersion) { lastVersion = proc.stateVersion.load(); refresh(); }

    bool host = proc.hostPlaying.load();
    hostL.setText (host ? "Following Reason's tempo and transport" : "Press play in Reason, or use Play here to preview", juce::dontSendNotification);

    double ph = proc.playStep.load();
    int bar = ph < 0 ? -1 : (int) (std::fmod (ph, (double) proc.engine.chords.size() * 16) / 16);
    if (bar != activeBar)
    {
        activeBar = bar;
        for (int i = 0; i < 8; ++i) { cards[i]->active = i == bar; cards[i]->repaint(); }
    }
    if (ph >= 0)
    {
        int loop = proc.playLoop.load();
        auto& e = proc.engine;
        loopL.setText (e.melOn && e.entry ? (loop == 0 ? juce::String ("Loop 1 - chords only") : "Loop " + juce::String (loop + 1) + " - melody in")
                                          : "Loop " + juce::String (loop + 1), juce::dontSendNotification);
        roll.repaint();
    }
    else if (loopL.getText().isNotEmpty()) { loopL.setText ({}, juce::dontSendNotification); roll.repaint(); }
}
