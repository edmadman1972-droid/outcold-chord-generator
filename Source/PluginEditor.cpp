#include "PluginEditor.h"
#include "BinaryData.h"

using namespace ocui;

static juce::Font font (float h, bool bold = true) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }
static juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

static juce::File homeFolder()  { return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("OutCold Chord Generator"); }
static juce::File ideasFolder() { return homeFolder().getChildFile ("Ideas"); }
static juce::File presetFolder(){ return homeFolder().getChildFile ("Presets"); }
static juce::String safeName (juce::String s) { return s.replaceCharacters (":/\\?*\"<>|", "---------").trim(); }

// ================================================================ roll
void RollView::paint (juce::Graphics& g)
{
    auto& e = ed.proc.engine;
    const auto& sec = e.S();
    auto r = getLocalBounds().toFloat();
    g.setColour (panel); g.fillRoundedRectangle (r, 10);
    g.setColour (editMode ? acc : line); g.drawRoundedRectangle (r.reduced (0.5f), 10, 1.5f);
    if (sec.chords.empty()) return;

    struct N { int t, d, n, k; };
    std::vector<N> ns;
    std::vector<oc::Note> tmp;
    e.chordPart (sec, tmp, 0);  for (auto& n : tmp) ns.push_back ({ n.t, n.d, n.n, 0 });
    tmp.clear(); e.bassPart (sec, tmp, 0); for (auto& n : tmp) ns.push_back ({ n.t, n.d, n.n, 2 });
    if (e.counterOn) for (auto& m : sec.counter) ns.push_back ({ m.t, m.d, m.n, 3 });
    if (e.melOn || editMode) for (auto& m : sec.melody) ns.push_back ({ m.t, m.d, m.n, 1 });

    tot = (int) sec.chords.size() * 16;
    if (! frozen)
    {
        lo = 127; hi = 0;
        for (auto& n : ns) { lo = std::min (lo, n.n); hi = std::max (hi, n.n); }
        if (editMode) hi = std::max (hi, e.st().melHi + 2);
        lo -= 1; hi += 1;
    }
    const float W = r.getWidth(), H = r.getHeight();
    top = 26; rh = (H - top - 6) / (float) (hi - lo + 1); sx = W / (float) tot;
    auto y = [&] (int n) { return top + (float) (hi - n) * rh; };

    for (int n = lo; n <= hi; ++n)
    {
        int pc = n % 12;
        if (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10) { g.setColour (bg.withAlpha (0.45f)); g.fillRect (0.0f, y (n), W, rh); }
    }
    for (int st = 0; st <= tot; st += editMode ? 1 : 4)
    {
        float a = st % 16 == 0 ? 1.0f : st % 4 == 0 ? 0.5f : 0.2f;
        g.setColour (line.withAlpha (a));
        g.fillRect ((float) st * sx, st % 16 ? top : 0.0f, st % 16 ? 1.0f : 1.5f, H);
    }
    g.setFont (font (sx * 16 < 70 ? 11.0f : 13.0f));
    for (size_t b = 0; b < sec.chords.size(); ++b)
    {
        g.setColour ((int) b == ed.activeBar ? acc : cream);
        g.drawText (e.chordName (sec.chords[b]), juce::Rectangle<float> ((float) b * 16 * sx + 6, 4, 16 * sx - 8, 18), juce::Justification::centredLeft);
    }
    for (auto& n : ns)
    {
        juce::Colour c = n.k == 1 ? acc : n.k == 0 ? ice : n.k == 3 ? cream.withAlpha (0.8f) : mut.withAlpha (0.55f);
        g.setColour (c);
        float h = std::max (3.0f, rh - 2);
        g.fillRoundedRectangle ((float) n.t * sx + 1, y (n.n) + 1, std::max (2.0f, (float) n.d * sx - 2), h, std::min (3.0f, h / 2));
    }
    int ph = ed.playingStepInSection();
    if (ph >= 0) { g.setColour (acc); g.fillRect ((float) ph * sx, 0.0f, 2.0f, H); }
    if (editMode)
    {
        g.setColour (acc); g.setFont (font (11));
        g.drawText ("EDITING MELODY: click to add, drag to move or lengthen, click a note to delete", r.reduced (8, 4), juce::Justification::bottomRight);
    }
}

void RollView::mouseDown (const juce::MouseEvent& ev)
{
    if (! editMode) return;
    auto& e = ed.proc.engine;
    e.pushUndo();
    frozen = true; moved = false; creating = false;
    auto& mel = e.S().melody;
    int st = stepAt ((float) ev.x), n = noteAt ((float) ev.y);
    downStep = st; downN = n; dragIdx = -1;
    for (int i = (int) mel.size() - 1; i >= 0; --i)
        if (mel[(size_t) i].n == n && st >= mel[(size_t) i].t && st < mel[(size_t) i].t + mel[(size_t) i].d) { dragIdx = i; break; }
    if (dragIdx < 0)
    {
        mel.push_back ({ st, 2, n, 95 });
        dragIdx = (int) mel.size() - 1; creating = true;
        ed.proc.auditionNotes ({ n }, -1);
    }
    origT = mel[(size_t) dragIdx].t; origN = mel[(size_t) dragIdx].n;
    ed.changed();
}

void RollView::mouseDrag (const juce::MouseEvent& ev)
{
    if (! editMode || dragIdx < 0) return;
    auto& mel = ed.proc.engine.S().melody;
    if (dragIdx >= (int) mel.size()) return;
    auto& m = mel[(size_t) dragIdx];
    int st = stepAt ((float) ev.x), n = noteAt ((float) ev.y);
    if (creating) m.d = juce::jlimit (1, tot - m.t, st - m.t + 1);
    else
    {
        int dt = st - downStep, dn = n - downN;
        if (dt != 0 || dn != 0) moved = true;
        m.t = juce::jlimit (0, tot - m.d, origT + dt);
        m.n = juce::jlimit (lo, hi, origN + dn);
    }
    ed.changed();
}

void RollView::mouseUp (const juce::MouseEvent&)
{
    if (! editMode) return;
    auto& mel = ed.proc.engine.S().melody;
    if (dragIdx >= 0 && dragIdx < (int) mel.size() && ! creating && ! moved) mel.erase (mel.begin() + dragIdx);
    std::sort (mel.begin(), mel.end(), [] (const oc::Note& a, const oc::Note& b) { return a.t < b.t; });
    dragIdx = -1; frozen = false;
    ed.changed();
}

// ================================================================ chord card
ChordCard::ChordCard()
{
    for (auto* b : { &lockB, &swapB }) addAndMakeVisible (*b);
}
void ChordCard::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1);
    g.setColour (locked ? panel : bg); g.fillRoundedRectangle (r, 9);
    g.setColour (active ? acc : selected ? ice : line); g.drawRoundedRectangle (r, 9, selected || active ? 2.0f : 1.5f);
    g.setColour (cream); g.setFont (font (21));
    g.drawText (name, 10, 4, getWidth() - 20, 28, juce::Justification::centredLeft);
    g.setColour (mut); g.setFont (font (11.5f, false));
    g.drawText (sub, 10, 31, getWidth() - 20, 16, juce::Justification::centredLeft);
}
void ChordCard::resized()
{
    auto r = getLocalBounds().reduced (5).removeFromBottom (30);
    lockB.setBounds (r.removeFromLeft (r.getWidth() / 2).reduced (2, 0));
    swapB.setBounds (r.reduced (2, 0));
}
void ChordCard::mouseDown (const juce::MouseEvent& ev) { if (ev.y < getHeight() - 36 && onAudition) onAudition(); }

// ================================================================ drag tile
void DragTile::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1);
    bool hot = kind == "full";
    g.setColour (hot ? acc : panel); g.fillRoundedRectangle (r, 8);
    g.setColour (hot ? acc : line); g.drawRoundedRectangle (r, 8, 1.5f);
    g.setColour (hot ? juce::Colours::white : cream); g.setFont (font (13));
    g.drawText (text, getLocalBounds(), juce::Justification::centred);
}
void DragTile::mouseDrag (const juce::MouseEvent& ev)
{
    if (dragging || ev.getDistanceFromDragStart() < 6 || ! makeFile) return;
    dragging = true;
    auto f = makeFile (kind, true);
    if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}
void DragTile::mouseUp (const juce::MouseEvent&) { if (! dragging && makeFile) makeFile (kind, false); dragging = false; }

// ================================================================ mini keyboard
static bool isBlack (int n) { int p = n % 12; return p == 1 || p == 3 || p == 6 || p == 8 || p == 10; }
juce::Rectangle<float> MiniKeys::keyRect (int note) const
{
    const float ww = (float) getWidth() / 14.0f, H = (float) getHeight();
    int whiteIndex = 0;
    for (int n = first; n < note; ++n) if (! isBlack (n)) ++whiteIndex;
    if (! isBlack (note)) return { whiteIndex * ww, 0, ww, H };
    return { whiteIndex * ww - ww * 0.32f, 0, ww * 0.64f, H * 0.6f };
}
int MiniKeys::noteAt (juce::Point<float> p) const
{
    for (int n = first; n < first + 24; ++n) if (isBlack (n) && keyRect (n).contains (p)) return n;
    for (int n = first; n < first + 24; ++n) if (! isBlack (n) && keyRect (n).contains (p)) return n;
    return -1;
}
void MiniKeys::paint (juce::Graphics& g)
{
    for (int pass = 0; pass < 2; ++pass)
        for (int n = first; n < first + 24; ++n)
        {
            if (isBlack (n) != (pass == 1)) continue;
            auto r = keyRect (n).reduced (pass ? 0.0f : 0.5f, 0);
            bool on = picked.count (n) > 0, h = held.count (n) > 0;
            g.setColour (on ? acc : h ? ice : (pass ? bg : cream));
            g.fillRoundedRectangle (r, 3);
            g.setColour (line); g.drawRoundedRectangle (r, 3, 1);
        }
}
void MiniKeys::mouseDown (const juce::MouseEvent& ev)
{
    int n = noteAt (ev.position);
    if (n < 0) return;
    if (picked.count (n)) picked.erase (n); else picked.insert (n);
    repaint();
    if (onChange) onChange();
}

// ================================================================ editor
juce::Label* ChordGenEditor::addLabel (juce::Component& parent, const juce::String& text, bool small)
{
    auto* l = labels.add (new juce::Label ({}, text));
    l->setFont (small ? font (12) : font (16));
    l->setColour (juce::Label::textColourId, small ? mut : cream);
    l->setBorderSize ({ 0, 0, 0, 0 });
    parent.addAndMakeVisible (l);
    return l;
}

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
    auto& e = proc.engine;

    logo = juce::ImageCache::getFromMemory (BinaryData::logo_png, BinaryData::logo_pngSize);
    addAndMakeVisible (roll);
    roll.setMouseCursor (juce::MouseCursor::NormalCursor);

    // ---- sections and song
    for (int i = 0; i < 3; ++i)
    {
        auto* b = secBs.add (new juce::TextButton (oc::sectionNames()[i]));
        b->onClick = [this, i] { proc.engine.cur = i; selBar = 0; changed(); };
        addAndMakeVisible (b);
    }
    addAndMakeVisible (songB);
    songB.onClick = [this] { proc.engine.songMode = ! proc.engine.songMode; changed(); };
    addAndMakeVisible (arrBox);
    for (int i = 0; i < (int) oc::arrangements().size(); ++i) arrBox.addItem ("Song: " + oc::arrangementName (i), i + 1);
    arrBox.onChange = [this] { proc.engine.arr = arrBox.getSelectedId() - 1; changed(); };
    addAndMakeVisible (editB);
    editB.onClick = [this]
    {
        roll.editMode = ! roll.editMode;
        if (roll.editMode) proc.engine.melOn = true;
        roll.setMouseCursor (roll.editMode ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::NormalCursor);
        changed();
    };

    // ---- transport
    for (auto* b : { &playB, &chordsB, &melodyB, &undoB }) addAndMakeVisible (*b);
    playB.setColour (juce::TextButton::buttonColourId, acc);
    playB.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    playB.onClick = [this] { proc.preview.store (! proc.preview.load()); refresh(); };
    chordsB.onClick = [this] { proc.engine.pushUndo(); proc.engine.genChords(); proc.engine.genMelody(); changed(); };
    melodyB.onClick = [this] { proc.engine.pushUndo(); proc.engine.genMelody(); changed(); };
    undoB.onClick = [this] { if (proc.engine.popUndo()) changed(); };

    for (auto* l : { &loopL, &sumL, &statusL, &hostL }) addAndMakeVisible (*l);
    loopL.setColour (juce::Label::textColourId, mut); loopL.setFont (font (13)); loopL.setJustificationType (juce::Justification::centredRight);
    sumL.setFont (font (14));
    statusL.setColour (juce::Label::textColourId, mut); statusL.setFont (font (12, false)); statusL.setJustificationType (juce::Justification::centredRight);
    hostL.setColour (juce::Label::textColourId, mut); hostL.setFont (font (12, false)); hostL.setJustificationType (juce::Justification::centredRight);

    addAndMakeVisible (volS);
    volS.setSliderStyle (juce::Slider::LinearHorizontal);
    volS.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    volA = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.params, "volume", volS);

    // ---- chord cards
    for (int i = 0; i < 8; ++i)
    {
        auto* c = cards.add (new ChordCard());
        c->onAudition = [this, i] { selBar = i; proc.audition (i); refresh(); };
        c->lockB.onClick = [this, i] { auto& ch = proc.engine.chords(); if (i < (int) ch.size()) { ch[(size_t) i].lock = ! ch[(size_t) i].lock; refresh(); } };
        c->swapB.onClick = [this, i] { proc.engine.pushUndo(); proc.engine.reroll (i); proc.engine.genMelody(); selBar = i; changed(); proc.audition (i); };
        addChildComponent (c);
    }

    // ---- export tiles
    const char* tl[][2] = { { "Chords", "chords" }, { "Bass", "bass" }, { "Melody", "melody" }, { "Counter", "counter" },
                            { "Full loop", "full" }, { "Song", "song" }, { "WAV audio", "wav" } };
    for (auto& t : tl)
    {
        auto* d = tiles.add (new DragTile (t[0], t[1]));
        d->makeFile = [this] (const juce::String& kind, bool forDrag) { return writeExport (kind, forDrag); };
        addAndMakeVisible (d);
    }

    // ---- tabs
    const char* tabNames[] = { "Style", "Sound", "Melody", "Tools", "Save" };
    for (int i = 0; i < 5; ++i)
    {
        auto* b = tabBs.add (new juce::TextButton (tabNames[i]));
        b->onClick = [this, i] { showTab (i); };
        addAndMakeVisible (b);
        addChildComponent (pages.add (new juce::Component()));
    }
    auto& pStyle = *pages[0]; auto& pSound = *pages[1]; auto& pMel = *pages[2]; auto& pTools = *pages[3]; auto& pSave = *pages[4];

    // style page
    pStyle.addAndMakeVisible (packBox);
    packBox.setTextWhenNothingSelected ("OutCold Starter Pack...");
    for (int i = 0; i < (int) oc::starterPack().size(); ++i) packBox.addItem (oc::starterPack()[(size_t) i].name, i + 1);
    packBox.onChange = [this]
    {
        int i = packBox.getSelectedId() - 1;
        if (i < 0) return;
        proc.engine.pushUndo(); proc.engine.applyFactory (i); selBar = 0;
        status ("Loaded " + juce::String (oc::starterPack()[(size_t) i].name));
        changed();
    };
    for (int i = 0; i < (int) oc::styles().size(); ++i)
    {
        auto* b = styleBs.add (new juce::TextButton (oc::styles()[(size_t) i].name));
        b->onClick = [this, i] { proc.engine.pushUndo(); proc.engine.setStyle (i); packBox.setSelectedId (0, juce::dontSendNotification); changed(); };
        pStyle.addAndMakeVisible (b);
    }
    pStyle.addAndMakeVisible (keyBox);
    keyBox.onChange = [this] { int k = keyBox.getSelectedId() - 1; if (k >= 0 && k != proc.engine.key) { proc.engine.setKey (k); changed(); } };
    pStyle.addAndMakeVisible (barsBox);
    barsBox.addItem ("4 bars", 4); barsBox.addItem ("8 bars", 8);
    barsBox.onChange = [this] { int b = barsBox.getSelectedId(); if (b != proc.engine.S().bars) { proc.engine.pushUndo(); proc.engine.setBars (b); changed(); } };
    const char* cxNames[] = { "Triads", "7ths", "Lush 9/11/13" };
    for (int i = 0; i < 3; ++i)
    {
        auto* b = colourBs.add (new juce::TextButton (cxNames[i]));
        b->onClick = [this, i] { proc.engine.pushUndo(); proc.engine.setColour (i + 1); changed(); };
        pStyle.addAndMakeVisible (b);
    }
    pStyle.addAndMakeVisible (moodS);
    moodS.setSliderStyle (juce::Slider::LinearHorizontal); moodS.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    moodS.setRange (-1.0, 1.0, 0.01);
    moodS.onValueChange = [this] { proc.engine.mood = (float) moodS.getValue(); };
    moodS.onDragEnd = [this] { proc.engine.pushUndo(); proc.engine.genChords(); proc.engine.genMelody(); changed(); };
    pStyle.addAndMakeVisible (borrowT);
    borrowT.onClick = [this] { proc.engine.pushUndo(); proc.engine.borrow = borrowT.getToggleState(); proc.engine.genChords(); proc.engine.genMelody(); changed(); };
    pStyle.addAndMakeVisible (voicingBox);
    voicingBox.addItem ("Smooth voice leading", 1); voicingBox.addItem ("Root position", 2); voicingBox.addItem ("1st inversion", 3); voicingBox.addItem ("2nd inversion", 4);
    voicingBox.onChange = [this] { proc.engine.voicing = voicingBox.getSelectedId() - 1; changed(); };
    pStyle.addAndMakeVisible (spreadBox);
    spreadBox.addItem ("Close", 1); spreadBox.addItem ("Open", 2); spreadBox.addItem ("Wide", 3);
    spreadBox.onChange = [this] { proc.engine.spread = spreadBox.getSelectedId() - 1; changed(); };
    pStyle.addAndMakeVisible (bpmS);
    bpmS.setSliderStyle (juce::Slider::LinearHorizontal); bpmS.setTextBoxStyle (juce::Slider::TextBoxRight, false, 70, 24);
    bpmS.setRange (60, 170, 1); bpmS.setTextValueSuffix (" BPM");
    bpmS.onValueChange = [this] { proc.engine.bpm = (int) bpmS.getValue(); proc.rebuild(); updateSummary(); };

    // sound page
    pSound.addAndMakeVisible (chordSndBox);
    for (int i = 0; i < oc::chordSoundNames().size(); ++i) chordSndBox.addItem (oc::chordSoundNames()[i], i + 1);
    chordSndBox.onChange = [this] { proc.engine.chordSnd = chordSndBox.getSelectedId() - 1; changed(); };
    pSound.addAndMakeVisible (arpBox);
    for (auto* s : { "Block chords", "Arp up", "Arp down", "Arp up-down", "Arp random" }) arpBox.addItem (s, arpBox.getNumItems() + 1);
    arpBox.onChange = [this] { proc.engine.arp = arpBox.getSelectedId() - 1; changed(); };
    pSound.addAndMakeVisible (rateBox);
    rateBox.addItem ("8th notes", 1); rateBox.addItem ("16th notes", 2);
    rateBox.onChange = [this] { proc.engine.arpRate = rateBox.getSelectedId() - 1; changed(); };
    for (auto* b : { &melSndBox, &ctrSndBox })
    {
        pSound.addAndMakeVisible (*b);
        for (int i = 0; i < oc::leadSoundNames().size(); ++i) b->addItem (oc::leadSoundNames()[i], i + 1);
    }
    melSndBox.onChange = [this] { proc.engine.melSnd = melSndBox.getSelectedId() - 1; changed(); };
    ctrSndBox.onChange = [this] { proc.engine.ctrSnd = ctrSndBox.getSelectedId() - 1; changed(); };
    pSound.addAndMakeVisible (drumsT); drumsT.onClick = [this] { proc.engine.drums = drumsT.getToggleState(); changed(); };
    pSound.addAndMakeVisible (grooveBox);
    grooveBox.onChange = [this] { int g = grooveBox.getSelectedId() - 1; if (g >= 0) { proc.engine.groove = g; changed(); } };
    pSound.addAndMakeVisible (slideT); slideT.onClick = [this] { proc.engine.slide = slideT.getToggleState(); changed(); };
    pSound.addAndMakeVisible (humanS);
    humanS.setSliderStyle (juce::Slider::LinearHorizontal); humanS.setTextBoxStyle (juce::Slider::TextBoxRight, false, 60, 24);
    humanS.setRange (0, 100, 1); humanS.setTextValueSuffix ("%");
    humanS.onValueChange = [this] { proc.engine.human = (float) humanS.getValue() / 100.0f; proc.rebuild(); };

    // melody page
    pMel.addAndMakeVisible (melT); melT.onClick = [this] { proc.engine.melOn = melT.getToggleState(); changed(); };
    pMel.addAndMakeVisible (entryBox);
    entryBox.addItem ("After the first loop of chords", 1); entryBox.addItem ("Straight away", 2);
    entryBox.onChange = [this] { proc.engine.entry = entryBox.getSelectedId() == 1; changed(); };
    const char* modeNames[] = { "Phrase", "Hook (repeats)" };
    for (int i = 0; i < 2; ++i)
    {
        auto* b = modeBs.add (new juce::TextButton (modeNames[i]));
        b->onClick = [this, i] { proc.engine.pushUndo(); proc.engine.melMode = i; proc.engine.genMelody(); changed(); };
        pMel.addAndMakeVisible (b);
    }
    const char* dNames[] = { "Sparse", "Normal", "Busy" };
    for (int i = 0; i < 3; ++i)
    {
        auto* b = denBs.add (new juce::TextButton (dNames[i]));
        b->onClick = [this, i] { proc.engine.pushUndo(); proc.engine.den = i + 1; proc.engine.genMelody(); changed(); };
        pMel.addAndMakeVisible (b);
    }
    pMel.addAndMakeVisible (counterT); counterT.onClick = [this] { proc.engine.counterOn = counterT.getToggleState(); changed(); };

    // tools page
    pTools.addAndMakeVisible (keys);
    keys.onChange = [this] { runDetector(); };
    pTools.addAndMakeVisible (clearKeysB); clearKeysB.onClick = [this] { keys.picked.clear(); keys.repaint(); runDetector(); };
    pTools.addAndMakeVisible (hearB);
    hearB.onClick = [this]
    {
        std::vector<int> ns (keys.picked.begin(), keys.picked.end());
        for (int n : keys.held) ns.push_back (n);
        if (! ns.empty()) proc.auditionNotes (ns, -1);
    };
    pTools.addAndMakeVisible (detL); detL.setFont (font (30)); detL.setColour (juce::Label::textColourId, cream);
    pTools.addAndMakeVisible (putB);
    putB.onClick = [this]
    {
        if (! det.ok) return;
        proc.engine.pushUndo(); proc.engine.setChord (selBar, det.chord); proc.engine.genMelody();
        status ("Put " + det.name + " in bar " + juce::String (selBar + 1) + " (locked)");
        changed(); proc.audition (selBar);
    };
    for (int i = 0; i < 3; ++i)
    {
        auto* b = nextBs.add (new juce::TextButton());
        b->onClick = [this, i]
        {
            if (! det.ok || i >= (int) det.next.size()) return;
            int nb = (int) proc.engine.chords().size();
            int target = (selBar + 1) % nb;
            proc.engine.pushUndo(); proc.engine.setChord (target, det.next[(size_t) i]); proc.engine.genMelody();
            selBar = target; changed(); proc.audition (target);
        };
        pTools.addChildComponent (b);
    }

    // save page
    pSave.addAndMakeVisible (ideasBox); ideasBox.setTextWhenNothingSelected ("No saved ideas yet");
    for (auto* b : { &saveIdeaB, &loadIdeaB, &delIdeaB, &exportPresetB, &importPresetB }) pSave.addAndMakeVisible (*b);
    saveIdeaB.onClick = [this]
    {
        auto& en = proc.engine;
        auto name = safeName (juce::String (en.st().name) + " " + en.keyLabel() + " " + juce::Time::getCurrentTime().formatted ("%b %d %H-%M-%S"));
        auto f = ideasFolder().getChildFile (name + ".ocidea");
        ideasFolder().createDirectory();
        if (f.replaceWithText (en.toJSON())) status ("Saved idea: " + name); else status ("Couldn't save the idea.");
        refreshIdeas();
    };
    loadIdeaB.onClick = [this]
    {
        int i = ideasBox.getSelectedId() - 1;
        if (i < 0 || i >= ideaFiles.size()) return;
        proc.engine.pushUndo();
        if (proc.engine.fromJSON (ideaFiles[i].loadFileAsString())) { status ("Loaded " + ideaFiles[i].getFileNameWithoutExtension()); selBar = 0; changed(); }
        else status ("That file couldn't be read.");
    };
    delIdeaB.onClick = [this]
    {
        int i = ideasBox.getSelectedId() - 1;
        if (i < 0 || i >= ideaFiles.size()) return;
        auto n = ideaFiles[i].getFileNameWithoutExtension();
        if (ideaFiles[i].moveToTrash()) status ("Moved " + n + " to the Trash");
        refreshIdeas();
    };
    exportPresetB.onClick = [this]
    {
        auto& en = proc.engine;
        auto name = safeName ("OutCold " + juce::String (en.st().name) + " " + en.keyLabel() + " " + juce::Time::getCurrentTime().formatted ("%b %d %H-%M"));
        presetFolder().createDirectory();
        auto f = presetFolder().getChildFile (name + ".ocpreset");
        if (f.replaceWithText (en.toJSON (name))) { status ("Exported " + f.getFileName()); f.revealToUser(); }
        else status ("Couldn't write the preset.");
    };
    importPresetB.onClick = [this]
    {
        presetFolder().createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Import an OutCold preset", presetFolder(), "*.ocpreset;*.ocidea;*.json");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (! f.existsAsFile()) return;
            proc.engine.pushUndo();
            if (proc.engine.fromJSON (f.loadFileAsString())) { status ("Imported " + f.getFileNameWithoutExtension()); selBar = 0; changed(); }
            else status ("That file isn't an OutCold preset.");
        });
    };

    // labels on pages
    addLabel (pStyle, "Style");
    addLabel (pStyle, "Chord colour");
    addLabel (pStyle, "Mood (dark to bright) - changes the next chords");
    addLabel (pStyle, "Voicing and spread");
    addLabel (pStyle, "Tempo (preview and MIDI files)");
    addLabel (pSound, "Chord sound");
    addLabel (pSound, "Chord pattern");
    addLabel (pSound, "Melody sound");
    addLabel (pSound, "Countermelody sound");
    addLabel (pSound, "Groove");
    addLabel (pSound, "Humanize (timing and velocity feel)");
    addLabel (pMel, "Melody comes in");
    addLabel (pMel, "Melody type");
    addLabel (pMel, "Density");
    auto* help = addLabel (pMel, "Edit the melody yourself: turn on Edit melody above the piano roll. Click an empty spot to add a note "
                                 "(drag right to make it longer), drag a note to move it, click a note to delete it. Undo works too.");
    help->setJustificationType (juce::Justification::topLeft); help->setFont (font (12.5f, false));
    auto* dhelp = addLabel (pTools, "Chord detector: click keys or play your MIDI keyboard. Click a chord card to choose the bar to fill.");
    dhelp->setJustificationType (juce::Justification::topLeft); dhelp->setFont (font (12.5f, false));
    addLabel (pTools, "What could come next (tap to put it in the next bar)");
    addLabel (pSave, "Your ideas (shared by every project)");
    addLabel (pSave, "OutCold presets: share .ocpreset files with other producers");
    auto* shelp = addLabel (pSave, "Song: Verse, Hook and Bridge each keep their own chords and melody. Pick an arrangement above the piano roll "
                                   "and press Play song to hear them in order. The Song tile exports the whole arrangement as MIDI.");
    shelp->setJustificationType (juce::Justification::topLeft); shelp->setFont (font (12.5f, false));

    status ("Drag a tile into Reason's sequencer, or click it to save the file.");
    refreshIdeas();
    setSize (1120, 760);
    showTab (0);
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
    g.drawText ("Pick a style, build the chords, let the top line come in, drag the MIDI into Reason.", 92, 44, 600, 20, juce::Justification::centredLeft);
    g.setColour (line); g.fillRect (0, 80, getWidth(), 1);
    g.setColour (mut); g.setFont (font (12));
    g.drawText ("Volume", 880, 16, 60, 20, juce::Justification::centredRight);
    g.setColour (line); g.drawRoundedRectangle (756.5f, 130.5f, 347, 572, 10, 1.5f);
}

void ChordGenEditor::resized()
{
    volS.setBounds (946, 14, 158, 24);
    hostL.setBounds (700, 44, 404, 20);

    // left column
    int x = 16;
    for (auto* b : secBs) { b->setBounds (x, 92, 84, 32); x += 90; }
    songB.setBounds (x + 6, 92, 116, 32);
    arrBox.setBounds (x + 128, 92, 150, 32);
    editB.setBounds (626, 92, 110, 32);
    roll.setBounds (16, 132, 720, 262);
    x = 16;
    for (auto [b, w] : { std::pair { &playB, 90 }, { &chordsB, 118 }, { &melodyB, 118 }, { &undoB, 76 } }) { b->setBounds (x, 402, w, 36); x += w + 8; }
    loopL.setBounds (x, 402, 736 - x, 36);
    sumL.setBounds (16, 444, 720, 22);

    int nb = (int) proc.engine.chords().size();
    int cw = (720 - 3 * 10) / 4;
    for (int i = 0; i < 8; ++i)
    {
        cards[i]->setVisible (i < nb);
        cards[i]->setBounds (16 + (i % 4) * (cw + 10), 472 + (i / 4) * 108, cw, 100);
    }
    int tw = (720 - 6 * 8) / 7;
    for (int i = 0; i < tiles.size(); ++i) tiles[i]->setBounds (16 + i * (tw + 8), 694, tw, 42);
    statusL.setBounds (756, 712, 348, 24);

    // right column
    for (int i = 0; i < tabBs.size(); ++i) tabBs[i]->setBounds (756 + i * 70, 92, 66, 32);
    for (auto* p : pages) p->setBounds (768, 142, 324, 552);
    layoutPages();
}

void ChordGenEditor::layoutPages()
{
    const int W = 324;
    int li = 0;
    auto lab = [&] (int yy, int h = 16) { if (li < labels.size()) labels[li++]->setBounds (0, yy, W, h); };
    auto third = [&] (juce::OwnedArray<juce::TextButton>& bs, int yy, int h)
    {
        int n = bs.size(), w = (W - (n - 1) * 6) / n;
        for (int i = 0; i < n; ++i) bs[i]->setBounds (i * (w + 6), yy, w, h);
    };
    // style
    packBox.setBounds (0, 0, W, 30);
    lab (42);
    for (int i = 0; i < styleBs.size(); ++i) styleBs[i]->setBounds ((i % 3) * 110, 60 + (i / 3) * 44, 104, 38);
    keyBox.setBounds (0, 152, 160, 30); barsBox.setBounds (166, 152, W - 166, 30);
    lab (194); third (colourBs, 212, 32);
    lab (256); moodS.setBounds (-4, 272, W + 8, 26);
    borrowT.setBounds (0, 302, W, 26);
    lab (340); voicingBox.setBounds (0, 358, 200, 30); spreadBox.setBounds (206, 358, W - 206, 30);
    lab (402); bpmS.setBounds (-4, 420, W + 8, 28);
    // sound
    lab (0); chordSndBox.setBounds (0, 18, W, 30);
    lab (60); arpBox.setBounds (0, 78, 190, 30); rateBox.setBounds (196, 78, W - 196, 30);
    lab (120); melSndBox.setBounds (0, 138, W, 30);
    lab (180); ctrSndBox.setBounds (0, 198, W, 30);
    drumsT.setBounds (0, 240, W, 26);
    lab (276); grooveBox.setBounds (0, 294, W, 30);
    slideT.setBounds (0, 334, W, 26);
    lab (372); humanS.setBounds (-4, 390, W + 8, 28);
    // melody
    melT.setBounds (0, 0, W, 26);
    lab (36); entryBox.setBounds (0, 54, W, 30);
    lab (96); third (modeBs, 114, 32);
    lab (158); third (denBs, 176, 32);
    counterT.setBounds (0, 222, W, 26);
    lab (264, 90);
    // tools
    lab (0, 36);
    keys.setBounds (0, 42, W, 96);
    clearKeysB.setBounds (0, 146, 100, 30); hearB.setBounds (106, 146, 100, 30);
    detL.setBounds (0, 184, W, 40);
    putB.setBounds (0, 230, W, 32);
    lab (276);
    for (int i = 0; i < 3; ++i) nextBs[i]->setBounds (i * 110, 296, 104, 36);
    // save
    lab (0, 30); ideasBox.setBounds (0, 32, W, 30);
    saveIdeaB.setBounds (0, 70, 120, 32); loadIdeaB.setBounds (126, 70, 96, 32); delIdeaB.setBounds (228, 70, W - 228, 32);
    lab (118); exportPresetB.setBounds (0, 138, 158, 32); importPresetB.setBounds (166, 138, W - 166, 32);
    lab (190, 90);
}

void ChordGenEditor::showTab (int t)
{
    tab = t;
    for (int i = 0; i < pages.size(); ++i) { pages[i]->setVisible (i == t); tabBs[i]->setToggleState (i == t, juce::dontSendNotification); }
    if (t == 4) refreshIdeas();
}

void ChordGenEditor::changed()
{
    proc.rebuild();
    refresh();
}

int ChordGenEditor::playingStepInSection() const
{
    double ph = proc.playStep.load();
    if (ph < 0) return -1;
    auto& e = proc.engine;
    auto tl = e.timeline (e.songMode);
    int tot = e.timelineLength (tl);
    if (tot <= 0) return -1;
    int st = (int) std::fmod (ph, (double) tot);
    for (auto& b : tl)
    {
        int len = e.secs[(size_t) b.sec].bars * 16;
        if (st >= b.offset && st < b.offset + len) return b.sec == e.cur ? st - b.offset : -1;
    }
    return -1;
}

void ChordGenEditor::updateSummary()
{
    auto& e = proc.engine;
    juce::StringArray nm;
    for (auto& c : e.chords()) nm.add (e.chordName (c));
    sumL.setText (oc::sectionNames()[e.cur] + ":  " + nm.joinIntoString (u8 (" \xe2\x80\x93 ")) + "    " + e.keyLabel() + u8 (" \xc2\xb7 ") + juce::String (e.bpm) + " BPM",
                  juce::dontSendNotification);
}

void ChordGenEditor::refresh()
{
    auto& e = proc.engine;
    for (int i = 0; i < 3; ++i) secBs[i]->setToggleState (i == e.cur, juce::dontSendNotification);
    songB.setButtonText (e.songMode ? "Playing song" : "Loop section");
    songB.setToggleState (e.songMode, juce::dontSendNotification);
    arrBox.setSelectedId (e.arr + 1, juce::dontSendNotification);
    editB.setToggleState (roll.editMode, juce::dontSendNotification);
    selBar = juce::jlimit (0, (int) e.chords().size() - 1, selBar);

    for (int i = 0; i < styleBs.size(); ++i) styleBs[i]->setToggleState (i == e.style, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) colourBs[i]->setToggleState (i + 1 == e.cx, juce::dontSendNotification);
    for (int i = 0; i < 3; ++i) denBs[i]->setToggleState (i + 1 == e.den, juce::dontSendNotification);
    for (int i = 0; i < 2; ++i) modeBs[i]->setToggleState (i == e.melMode, juce::dontSendNotification);
    keyBox.clear (juce::dontSendNotification);
    for (int i = 0; i < 12; ++i) keyBox.addItem (u8 (oc::keyNames()[(size_t) i]) + (e.st().minor ? " minor" : " major"), i + 1);
    keyBox.setSelectedId (e.key + 1, juce::dontSendNotification);
    barsBox.setSelectedId (e.S().bars, juce::dontSendNotification);
    moodS.setValue (e.mood, juce::dontSendNotification);
    borrowT.setToggleState (e.borrow, juce::dontSendNotification);
    voicingBox.setSelectedId (e.voicing + 1, juce::dontSendNotification);
    spreadBox.setSelectedId (e.spread + 1, juce::dontSendNotification);
    bpmS.setValue (e.bpm, juce::dontSendNotification);

    chordSndBox.setSelectedId (e.chordSnd + 1, juce::dontSendNotification);
    arpBox.setSelectedId (e.arp + 1, juce::dontSendNotification);
    rateBox.setSelectedId (e.arpRate + 1, juce::dontSendNotification);
    rateBox.setEnabled (e.arp != 0);
    melSndBox.setSelectedId (e.melSnd + 1, juce::dontSendNotification);
    ctrSndBox.setSelectedId (e.ctrSnd + 1, juce::dontSendNotification);
    drumsT.setToggleState (e.drums, juce::dontSendNotification);
    grooveBox.clear (juce::dontSendNotification);
    for (int i = 0; i < (int) e.st().grooves.size(); ++i) grooveBox.addItem (e.st().grooves[(size_t) i].name, i + 1);
    grooveBox.setSelectedId (e.groove + 1, juce::dontSendNotification);
    slideT.setToggleState (e.slide, juce::dontSendNotification);
    slideT.setEnabled (e.st().b808);
    slideT.setButtonText (e.st().b808 ? "808 slides between notes" : "808 slides (trap and drill only)");
    humanS.setValue (e.human * 100.0, juce::dontSendNotification);

    melT.setToggleState (e.melOn, juce::dontSendNotification);
    entryBox.setSelectedId (e.entry ? 1 : 2, juce::dontSendNotification);
    counterT.setToggleState (e.counterOn, juce::dontSendNotification);

    undoB.setEnabled (e.canUndo());
    playB.setButtonText (proc.preview.load() ? "Stop" : "Play");
    putB.setButtonText ("Put in selected bar (" + juce::String (selBar + 1) + ")");

    auto nm = e.names();
    for (int i = 0; i < 8; ++i)
    {
        auto* c = cards[i];
        if (i < (int) e.chords().size())
        {
            const auto& ch = e.chords()[(size_t) i];
            c->name = e.chordName (ch);
            juce::StringArray notes;
            for (int n : e.voice (ch)) notes.add (u8 (nm[(size_t) (n % 12)]));
            c->sub = e.roman (ch) + (ch.borrowed ? juce::String (" borrowed") : juce::String()) + u8 (" \xc2\xb7 ") + notes.joinIntoString (" ");
            c->locked = ch.lock; c->selected = i == selBar;
            c->lockB.setButtonText (ch.lock ? "Locked" : "Lock");
            c->lockB.setColour (juce::TextButton::textColourOffId, ch.lock ? acc : cream);
        }
        c->repaint();
    }
    updateSummary();
    runDetector();
    resized();
    roll.repaint();
    repaint();
}

void ChordGenEditor::runDetector()
{
    std::vector<int> ns (keys.picked.begin(), keys.picked.end());
    for (int n : keys.held) if (! keys.picked.count (n)) ns.push_back (n);
    det = proc.engine.detect (ns);
    detL.setText (det.ok ? det.name : (ns.empty() ? juce::String ("Play or click a chord") : juce::String ("...")), juce::dontSendNotification);
    putB.setEnabled (det.ok);
    for (int i = 0; i < 3; ++i)
    {
        bool show = det.ok && i < (int) det.next.size();
        nextBs[i]->setVisible (show);
        if (show) nextBs[i]->setButtonText (proc.engine.chordName (det.next[(size_t) i]));
    }
}

void ChordGenEditor::refreshIdeas()
{
    ideaFiles = ideasFolder().findChildFiles (juce::File::findFiles, false, "*.ocidea");
    std::sort (ideaFiles.begin(), ideaFiles.end(), [] (const juce::File& a, const juce::File& b) { return a.getLastModificationTime() > b.getLastModificationTime(); });
    ideasBox.clear (juce::dontSendNotification);
    for (int i = 0; i < ideaFiles.size(); ++i) ideasBox.addItem (ideaFiles[i].getFileNameWithoutExtension(), i + 1);
    if (! ideaFiles.isEmpty()) ideasBox.setSelectedId (1, juce::dontSendNotification);
    loadIdeaB.setEnabled (! ideaFiles.isEmpty()); delIdeaB.setEnabled (! ideaFiles.isEmpty());
}

juce::File ChordGenEditor::writeExport (const juce::String& kind, bool forDrag)
{
    auto& e = proc.engine;
    auto folder = forDrag ? juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("OutCold Chords") : homeFolder();
    folder.createDirectory();
    juce::File f;
    if (kind == "wav")
    {
        auto P = e.build();
        int passes = e.songMode ? 1 : (e.melOn && e.entry ? 2 : 1);
        auto audio = oc::renderPattern (*P, passes, 44100.0, proc.params.getRawParameterValue ("volume")->load());
        f = folder.getChildFile (e.fileName (e.songMode ? "song" : "loop", ".wav"));
        f.deleteFile();
        juce::WavAudioFormat wav;
        if (auto* w = wav.createWriterFor (new juce::FileOutputStream (f), 44100.0, 2, 24, {}, 0))
        {
            std::unique_ptr<juce::AudioFormatWriter> writer (w);
            writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
        }
    }
    else
    {
        f = folder.getChildFile (e.fileName (kind));
        if (! e.writeMidi (kind, f)) { status ("Couldn't save the file."); return {}; }
    }
    if (! forDrag)
    {
        if (f.existsAsFile()) { status ("Saved to Music/OutCold Chord Generator: " + f.getFileName()); f.revealToUser(); }
        else status ("Couldn't save the file.");
    }
    return f;
}

void ChordGenEditor::timerCallback()
{
    auto& e = proc.engine;
    if (proc.stateVersion.load() != lastVersion) { lastVersion = proc.stateVersion.load(); refresh(); }

    // MIDI keyboard notes feed the chord detector
    auto held = proc.heldNotes();
    if (held != lastHeld)
    {
        lastHeld = held;
        keys.held = std::set<int> (held.begin(), held.end());
        keys.repaint();
        runDetector();
    }

    bool host = proc.hostPlaying.load();
    hostL.setText (host ? "Following Reason's tempo and transport" : "Press play in Reason, or Play here to preview", juce::dontSendNotification);

    double ph = proc.playStep.load();
    // In song mode, follow the section that's playing
    if (ph >= 0 && e.songMode && ! roll.editMode)
    {
        auto tl = e.timeline (true);
        int tot = e.timelineLength (tl);
        int st = tot > 0 ? (int) std::fmod (ph, (double) tot) : 0;
        for (auto& b : tl)
            if (st >= b.offset && st < b.offset + e.secs[(size_t) b.sec].bars * 16 && b.sec != e.cur) { e.cur = b.sec; refresh(); break; }
    }
    int inSec = playingStepInSection();
    int bar = inSec < 0 ? -1 : inSec / 16;
    if (bar != activeBar)
    {
        activeBar = bar;
        for (int i = 0; i < 8; ++i) { cards[i]->active = i == bar; cards[i]->repaint(); }
    }
    if (ph >= 0)
    {
        int loop = proc.playLoop.load();
        juce::String s = e.songMode ? "Song pass " + juce::String (loop + 1) : "Loop " + juce::String (loop + 1);
        if (e.melOn && e.entry && loop == 0) s += " - chords first";
        loopL.setText (s, juce::dontSendNotification);
        roll.repaint();
    }
    else if (loopL.getText().isNotEmpty()) { loopL.setText ({}, juce::dontSendNotification); roll.repaint(); }
}
