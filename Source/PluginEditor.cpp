#include "PluginEditor.h"
#include "BinaryData.h"

using namespace ocui;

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
    g.setGradientFill (juce::ColourGradient (panel, 0, 0, bgTop, 0, r.getHeight(), false));
    g.fillRoundedRectangle (r, 12);
    if (editMode) glow (g, r.reduced (1), acc, 12);
    g.setColour (editMode ? acc : line); g.drawRoundedRectangle (r.reduced (0.5f), 12, 1.5f);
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
    const float W = r.getWidth() - gx - 4, H = r.getHeight();
    top = 28; rh = (H - top - 8) / (float) (hi - lo + 1); sx = W / (float) tot;
    auto y = [&] (int n) { return top + (float) (hi - n) * rh; };
    auto X = [&] (float st) { return gx + st * sx; };

    // lanes and note names
    for (int n = lo; n <= hi; ++n)
    {
        int pc = n % 12;
        if (pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10) { g.setColour (bgTop.withAlpha (0.5f)); g.fillRect (gx, y (n), W, rh); }
        if (pc == 0 && rh * 3 > 10)
        {
            g.setColour (mut.withAlpha (0.8f)); g.setFont (font (9.5f));
            g.drawText ("C" + juce::String (n / 12 - 1), juce::Rectangle<float> (4, y (n) - 4, gx - 6, rh + 8), juce::Justification::centredRight);
            g.setColour (line.withAlpha (0.6f)); g.fillRect (gx, y (n) + rh, W, 1.0f);
        }
    }
    for (int st = 0; st <= tot; st += editMode ? 1 : 4)
    {
        float a = st % 16 == 0 ? 0.9f : st % 4 == 0 ? 0.35f : 0.15f;
        g.setColour (line.withAlpha (a));
        g.fillRect (X ((float) st), st % 16 ? top : 4.0f, st % 16 ? 1.0f : 1.5f, H - (st % 16 ? top + 4 : 8));
    }
    // chord names per bar
    for (size_t b = 0; b < sec.chords.size(); ++b)
    {
        bool on = (int) b == ed.activeBar;
        auto lr = juce::Rectangle<float> (X ((float) b * 16) + 5, 5, 16 * sx - 10, 18);
        if (on) { fillGrad (g, lr, acc, accDeep, 6); g.setColour (juce::Colours::white); }
        else g.setColour (cream);
        g.setFont (font (sx * 16 < 70 ? 11.0f : 12.5f));
        g.drawText (juce::String ((int) b + 1) + "  " + e.chordName (sec.chords[b]), lr.reduced (5, 0), juce::Justification::centredLeft);
    }
    // notes
    for (auto& n : ns)
    {
        float h = std::max (3.0f, rh - 2);
        auto nr = juce::Rectangle<float> (X ((float) n.t) + 1, y (n.n) + 1, std::max (2.0f, (float) n.d * sx - 2), h);
        float rad = std::min (3.5f, h / 2);
        switch (n.k)
        {
            case 0: fillGrad (g, nr, ice, iceDeep, rad); break;
            case 1: g.setColour (acc.withAlpha (0.25f)); g.fillRoundedRectangle (nr.expanded (2), rad + 2); fillGrad (g, nr, acc, accDeep, rad); break;
            case 3: g.setColour (mint.withAlpha (0.85f)); g.fillRoundedRectangle (nr, rad); break;
            default: g.setColour (lilac.withAlpha (0.55f)); g.fillRoundedRectangle (nr, rad); break;
        }
    }
    // legend
    {
        struct L { const char* t; juce::Colour c; bool on; };
        L items[] = { { "Chords", ice, true }, { "Melody", acc, e.melOn || editMode }, { "Counter", mint, e.counterOn }, { "Bass", lilac, true } };
        float lx = r.getRight() - 8; g.setFont (font (10.5f));
        for (int i = 3; i >= 0; --i)
        {
            if (! items[i].on) continue;
            float tw = g.getCurrentFont().getStringWidthFloat (items[i].t);
            lx -= tw; g.setColour (mut); g.drawText (items[i].t, juce::Rectangle<float> (lx, H - 18, tw, 14), juce::Justification::centredLeft);
            lx -= 12; g.setColour (items[i].c); g.fillRoundedRectangle (lx, H - 14, 8, 6, 3); lx -= 12;
        }
    }
    int ph = ed.playingStepInSection();
    if (ph >= 0)
    {
        float px = X ((float) ph);
        g.setColour (acc.withAlpha (0.18f)); g.fillRect (px - 4, 0.0f, 10.0f, H);
        g.setColour (acc); g.fillRect (px, 0.0f, 2.0f, H);
    }
    if (editMode)
    {
        g.setColour (acc); g.setFont (font (11));
        g.drawText ("EDITING: click to add a note, drag to move or lengthen, click a note to delete", juce::Rectangle<float> (gx + 6, H - 18, W * 0.62f, 14), juce::Justification::centredLeft);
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
    auto r = getLocalBounds().toFloat().reduced (2);
    if (active) glow (g, r, acc, 10); else if (selected) glow (g, r, ice, 10);
    g.setGradientFill (juce::ColourGradient (locked ? panelHi : panel, 0, 0, bgTop, 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 10);
    g.setColour (active ? acc : selected ? ice : line); g.drawRoundedRectangle (r, 10, selected || active ? 2.0f : 1.0f);
    g.setColour (cream); g.setFont (font (getHeight() > 150 ? 24.0f : 20.0f));
    g.drawText (name, 11, 4, getWidth() - 40, 26, juce::Justification::centredLeft);
    if (locked)
    {
        // small padlock
        auto lr = juce::Rectangle<float> ((float) getWidth() - 24, 10, 11, 8);
        g.setColour (acc); g.fillRoundedRectangle (lr.translated (0, 4), 2);
        juce::Path arc; arc.addCentredArc (lr.getCentreX(), lr.getY() + 3, 3.5f, 4.0f, 0, -1.57f, 1.57f, true);
        g.strokePath (arc, juce::PathStrokeType (1.6f));
    }
    g.setColour (mut); g.setFont (font (11, false));
    g.drawText (sub, 11, 28, getWidth() - 20, 14, juce::Justification::centredLeft);
    // mini keyboard showing the chord's notes
    if (! notes.empty())
    {
        int start = (notes.front() / 12) * 12, span = 24;
        while (notes.back() >= start + span) span += 12;
        int whites = 0; for (int n = start; n < start + span; ++n) { int p = n % 12; if (! (p == 1 || p == 3 || p == 6 || p == 8 || p == 10)) ++whites; }
        float space = (float) getHeight() - 45 - 40, kh = juce::jmin (52.0f, space > 40 ? space : 16.0f);
        auto kr = juce::Rectangle<float> (10, 45 + (space > 40 ? (space - kh) * 0.5f : 0.0f), (float) getWidth() - 20, kh);
        float ww = kr.getWidth() / (float) whites;
        auto has = [&] (int n) { return std::find (notes.begin(), notes.end(), n) != notes.end(); };
        int wi = 0;
        for (int n = start; n < start + span; ++n)
        {
            int p = n % 12; if (p == 1 || p == 3 || p == 6 || p == 8 || p == 10) continue;
            auto k = juce::Rectangle<float> (kr.getX() + (float) wi * ww, kr.getY(), ww - 1, kr.getHeight());
            g.setColour (has (n) ? ice : cream.withAlpha (0.85f)); g.fillRoundedRectangle (k, 1.5f);
            ++wi;
        }
        wi = 0;
        for (int n = start; n < start + span; ++n)
        {
            int p = n % 12;
            if (! (p == 1 || p == 3 || p == 6 || p == 8 || p == 10)) { ++wi; continue; }
            auto k = juce::Rectangle<float> (kr.getX() + (float) wi * ww - ww * 0.3f, kr.getY(), ww * 0.6f, kr.getHeight() * 0.6f);
            g.setColour (has (n) ? iceDeep : bgTop); g.fillRoundedRectangle (k, 1.0f);
        }
    }
}
void ChordCard::resized()
{
    auto r = getLocalBounds().reduced (7).removeFromBottom (26);
    lockB.setBounds (r.removeFromLeft (r.getWidth() / 2).reduced (2, 0));
    swapB.setBounds (r.reduced (2, 0));
}
void ChordCard::mouseDown (const juce::MouseEvent& ev) { if (ev.y < getHeight() - 34 && onAudition) onAudition(); }

// ================================================================ drag tile
void DragTile::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2);
    bool hot = kind == "full";
    if (hot || over) glow (g, r, hot ? acc : ice, 9);
    if (hot) fillGrad (g, r, acc, accDeep, 9);
    else { g.setColour (over ? panelHi : panel); g.fillRoundedRectangle (r, 9); }
    g.setColour (hot ? juce::Colours::white.withAlpha (0.25f) : over ? ice : line); g.drawRoundedRectangle (r, 9, 1.2f);
    // grip dots = draggable
    g.setColour ((hot ? juce::Colours::white : ice).withAlpha (0.7f));
    for (int i = 0; i < 3; ++i) for (int j = 0; j < 2; ++j) g.fillEllipse (r.getX() + 8 + (float) j * 4, r.getCentreY() - 5 + (float) i * 4, 2, 2);
    g.setColour (hot ? juce::Colours::white : cream); g.setFont (font (13));
    g.drawText (text, r.withTrimmedLeft (14).withTrimmedBottom (12), juce::Justification::centred);
    g.setColour (hot ? juce::Colours::white.withAlpha (0.8f) : mut); g.setFont (font (9.5f, false));
    g.drawText (kind.endsWith ("wav") ? "audio" : "MIDI", r.withTrimmedLeft (14).withTrimmedTop (20), juce::Justification::centred);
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

// ================================================================ guide
GuideOverlay::GuideOverlay()
{
    okB.getProperties().set ("role", "primary");
    addAndMakeVisible (okB);
    okB.onClick = [this] { if (onClose) onClose(); };
}
void GuideOverlay::paint (juce::Graphics& g)
{
    g.fillAll (bgTop.withAlpha (0.82f));
    auto card = getLocalBounds().toFloat().withSizeKeepingCentre (620, 470);
    glow (g, card, ice, 16);
    g.setGradientFill (juce::ColourGradient (panelHi, card.getX(), card.getY(), bgTop, card.getX(), card.getBottom(), false));
    g.fillRoundedRectangle (card, 16);
    g.setColour (ice.withAlpha (0.6f)); g.drawRoundedRectangle (card, 16, 1.5f);
    g.setColour (cream); g.setFont (font (26));
    g.drawText ("Make a beat idea in 4 steps", card.withHeight (70).reduced (30, 0), juce::Justification::centredLeft);
    struct S { const char* t; const char* d; };
    S steps[] = {
        { "Pick a vibe", "Choose a style (Trap, Drill, Hip hop, R&B, Lo-fi, Gospel) and a key, or load an OutCold Starter Pack preset." },
        { "Build the chords", "Press New chords until you like it. Click a card to hear it, Lock keepers, Swap the rest." },
        { "Add the top line", "The melody comes in after the first loop. Try Hook mode, the countermelody, or Edit melody to draw your own." },
        { "Drag it into Reason", "Drag a tile at the bottom onto a sequencer track, or click it to save the file. WAV gives you the audio." } };
    float yy = card.getY() + 76;
    for (int i = 0; i < 4; ++i)
    {
        auto dot = juce::Rectangle<float> (card.getX() + 30, yy + 2, 34, 34);
        fillGrad (g, dot, ice, iceDeep, 17);
        g.setColour (bgTop); g.setFont (font (17));
        g.drawText (juce::String (i + 1), dot, juce::Justification::centred);
        g.setColour (cream); g.setFont (font (16));
        g.drawText (steps[i].t, juce::Rectangle<float> (dot.getRight() + 16, yy, card.getWidth() - 130, 20), juce::Justification::centredLeft);
        g.setColour (mut); g.setFont (font (13, false));
        g.drawFittedText (steps[i].d, juce::Rectangle<int> ((int) dot.getRight() + 16, (int) yy + 22, (int) card.getWidth() - 130, 36), juce::Justification::topLeft, 2);
        yy += 72;
    }
    g.setColour (mut); g.setFont (font (12, false));
    g.drawText ("Hover over anything for a tip. Press  ? Quick guide  to see this again.", juce::Rectangle<float> (card.getX() + 30, card.getBottom() - 92, card.getWidth() - 60, 18), juce::Justification::centredLeft);
}
void GuideOverlay::resized()
{
    auto card = getLocalBounds().withSizeKeepingCentre (620, 470);
    okB.setBounds (card.getX() + 30, card.getBottom() - 64, 260, 40);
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
    playB.getProperties().set ("role", "hot"); playB.getProperties().set ("icon", "play");
    chordsB.getProperties().set ("role", "primary");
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
                            { "Full loop", "full" }, { "Song", "song" }, { "Full mix", "wav" }, { "Top line", "topwav" } };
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
    pSound.addAndMakeVisible (strumS);
    strumS.setSliderStyle (juce::Slider::LinearHorizontal); strumS.setTextBoxStyle (juce::Slider::TextBoxRight, false, 60, 24);
    strumS.setRange (0, 80, 1); strumS.setTextValueSuffix (" ms");
    strumS.onValueChange = [this] { proc.engine.strum = (int) strumS.getValue(); proc.rebuild(); roll.repaint(); };
    pSound.addAndMakeVisible (strumDirBox);
    strumDirBox.addItem ("Down", 1); strumDirBox.addItem ("Up", 2); strumDirBox.addItem ("Alternate", 3);
    strumDirBox.onChange = [this] { proc.engine.strumDir = strumDirBox.getSelectedId() - 1; changed(); };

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
    addLabel (pSound, "Strum (delay between chord notes) and direction");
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

    // ---- help and tooltips
    linkB.setClickingTogglesState (true);
    addAndMakeVisible (linkB);
    linkA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.params, "link", linkB);
    addAndMakeVisible (helpB);
    helpB.onClick = [this] { guide.setVisible (true); guide.toFront (true); };
    addChildComponent (guide);
    guide.onClose = [this] { guide.setVisible (false); homeFolder().createDirectory(); homeFolder().getChildFile (".guide-seen").replaceWithText ("1"); };
    if (! homeFolder().getChildFile (".guide-seen").existsAsFile()) guide.setVisible (true);

    auto tip = [] (juce::SettableTooltipClient& c, const char* t) { c.setTooltip (t); };
    tip (*secBs[0], "Verse: its own chords and melody. Switch sections to build a whole song.");
    tip (*secBs[1], "Hook: its own chords and melody, usually the catchiest part.");
    tip (*secBs[2], "Bridge: a change-up section with its own chords and melody.");
    tip (songB, "Loop the section you're on, or play the whole arrangement in order.");
    tip (arrBox, "The order sections play in Song mode. V = verse, H = hook, B = bridge.");
    tip (editB, "Draw your own melody in the piano roll: click to add, drag to move or lengthen, click a note to delete.");
    tip (playB, "Preview without starting Reason. When Reason plays, the plugin follows it automatically.");
    tip (chordsB, "A new chord progression for this section. Locked chords stay put.");
    tip (melodyB, "A new top line over the same chords.");
    tip (undoB, "Step back. Works for chords, melody edits, presets and more.");
    tip (volS, "Plugin volume.");
    tip (linkB, "Shares this key and these chords with your 808 Knock and Hi-Hat Machine. Change the key in any of them and the rest follow.");
    tip (helpB, "Show the 4-step quick guide.");
    tip (packBox, "Ready-made OutCold presets. Each one sets the style, sounds and groove, and writes fresh chords.");
    tip (keyBox, "The song's key. The melody moves with it.");
    tip (barsBox, "How long this section is.");
    tip (moodS, "Slide left for darker chords, right for brighter ones. Let go to hear new chords.");
    tip (borrowT, "Sneaks in a chord from the parallel key for extra colour. Marked 'borrowed' on the card.");
    tip (voicingBox, "Smooth keeps the chords close together so they glide. Inversions change which note is on the bottom.");
    tip (spreadBox, "Close = tight cluster. Open and Wide spread the notes out for a bigger sound.");
    tip (bpmS, "Preview tempo and the tempo written into MIDI files. In Reason the plugin uses Reason's tempo.");
    tip (chordSndBox, "The sound of the chords.");
    tip (arpBox, "Play the chords as block chords or as a rolling arpeggio.");
    tip (rateBox, "How fast the arpeggio moves.");
    tip (strumS, "Rolls each chord like a guitar strum: every note comes in a little after the one before. 0 = all together. Also in the exported MIDI.");
    tip (strumDirBox, "Down plays low to high, Up plays high to low, Alternate switches each hit like real strumming.");
    tip (melSndBox, "The sound of the melody.");
    tip (ctrSndBox, "The sound of the countermelody.");
    tip (drumsT, "Turn the drums and bass on or off.");
    tip (grooveBox, "Drum pattern. The bass follows the kick.");
    tip (slideT, "The 808 glides from one note to the next, like drill and trap 808s.");
    tip (humanS, "Loosens the timing and how hard notes hit, so it feels played instead of programmed. Also applies to the exported MIDI.");
    tip (melT, "Turn the top line on or off.");
    tip (entryBox, "Let the chords play once on their own before the melody comes in, or start together.");
    tip (*modeBs[0], "A flowing 4-bar melody that resolves at the end.");
    tip (*modeBs[1], "A short catchy 2-bar idea that repeats, with a new ending every other time.");
    tip (counterT, "A second, lower line that answers the melody when it rests.");
    tip (clearKeysB, "Clear the keys you clicked.");
    tip (hearB, "Play the notes you picked.");
    tip (putB, "Replace the selected bar with this chord (it gets locked).");
    tip (ideasBox, "Ideas you've saved. Every project can open them.");
    tip (saveIdeaB, "Save everything: all three sections, sounds and settings.");
    tip (loadIdeaB, "Load the idea picked above. Undo brings back what you had.");
    tip (delIdeaB, "Moves the idea to the Trash.");
    tip (exportPresetB, "Save an .ocpreset file you can send to other producers.");
    tip (importPresetB, "Open an .ocpreset file someone sent you.");
    const char* tabTips[] = { "Style, key, chord colour, mood and voicing", "Sounds, arpeggio, drums, 808 slides and humanize",
                              "Melody type, density, entry and countermelody", "Chord detector", "Saved ideas and presets" };
    for (int i = 0; i < 5; ++i) tabBs[i]->setTooltip (tabTips[i]);
    for (int i = 0; i < 6; ++i) styleBs[i]->setTooltip (oc::styles()[(size_t) i].tag);
    for (auto* c : cards) c->setTooltip ("Click to hear this chord and select its bar.");
    const char* tileTips[] = { "Chords of this section as MIDI.", "The bass line as MIDI (follows the kick).", "The melody as MIDI.",
                               "The countermelody as MIDI.", "Chords, bass and melody of this section, with the chords-only intro.",
                               "The whole arrangement (all sections in order) as MIDI.", "The sound of the plugin rendered to a WAV file.",
                               "Just the melody (top line) rendered as audio, starting on bar 1 of this section (or the whole song in Song mode)." };
    for (int i = 0; i < tiles.size(); ++i) tiles[i]->setTooltip (juce::String (tileTips[i]) + " Drag it into Reason, or click to save it.");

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
    auto R = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (bgTop, 0, 0, bgBottom, 0, R.getHeight(), false));
    g.fillAll();
    // header band with frost
    g.setGradientFill (juce::ColourGradient (panel.withAlpha (0.9f), 0, 0, bgTop, 0, 84, false));
    g.fillRect (0.0f, 0.0f, R.getWidth(), 84.0f);
    juce::Random snow (7);
    for (int i = 0; i < 70; ++i)
    {
        float x = snow.nextFloat() * R.getWidth(), y = snow.nextFloat() * 80, sz = 1.0f + snow.nextFloat() * 1.6f;
        g.setColour (cream.withAlpha (0.08f + snow.nextFloat() * 0.18f)); g.fillEllipse (x, y, sz, sz);
    }
    g.setGradientFill (juce::ColourGradient (ice.withAlpha (0.0f), 0, 84, ice.withAlpha (0.6f), R.getWidth() * 0.5f, 84, true));
    g.fillRect (0.0f, 83.0f, R.getWidth(), 1.5f);

    if (logo.isValid())
    {
        auto lr = juce::Rectangle<float> (16, 10, 64, 64);
        g.setColour (ice.withAlpha (0.18f)); g.fillEllipse (lr.expanded (6));
        g.setColour (ice.withAlpha (0.6f)); g.drawEllipse (lr.expanded (2), 1.5f);
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path circle; circle.addEllipse (lr);
        g.reduceClipRegion (circle);
        g.drawImageWithin (logo, 16, 10, 64, 64, juce::RectanglePlacement::centred);
    }
    g.setFont (font (25));
    float tw = g.getCurrentFont().getStringWidthFloat ("OUTCOLD ");
    g.setGradientFill (juce::ColourGradient (ice, 94, 0, cream, 94 + tw, 0, false));
    g.drawText ("OUTCOLD", 94, 12, (int) tw + 4, 30, juce::Justification::centredLeft);
    g.setColour (cream);
    g.drawText ("CHORD GENERATOR", 94 + (int) tw, 12, 400, 30, juce::Justification::centredLeft);

    // numbered steps
    const char* steps[] = { "Pick a vibe", "Build chords", "Add the top line", "Drag into Reason" };
    float x = 94;
    g.setFont (font (12));
    for (int i = 0; i < 4; ++i)
    {
        float w = g.getCurrentFont().getStringWidthFloat (steps[i]) + 36;
        auto pill = juce::Rectangle<float> (x, 48, w, 24);
        g.setColour (panel); g.fillRoundedRectangle (pill, 12);
        g.setColour (line); g.drawRoundedRectangle (pill, 12, 1);
        auto dot = juce::Rectangle<float> (x + 3, 51, 18, 18);
        fillGrad (g, dot, ice, iceDeep, 9);
        g.setColour (bgTop); g.drawText (juce::String (i + 1), dot, juce::Justification::centred);
        g.setColour (cream); g.drawText (steps[i], pill.withTrimmedLeft (26), juce::Justification::centredLeft);
        x += w + 6;
        if (i < 3) { g.setColour (ice.withAlpha (0.6f)); juce::Path a; a.addTriangle (x - 3, 57, x - 3, 63, x + 1, 60); g.fillPath (a); x += 8; }
    }
    g.setColour (mut); g.setFont (font (12));
    g.drawText ("Volume", 742, 16, 56, 22, juce::Justification::centredRight);

    // right panel
    auto rp = juce::Rectangle<float> (756.5f, 130.5f, 347, 572);
    g.setGradientFill (juce::ColourGradient (panel.withAlpha (0.7f), 0, rp.getY(), bgTop.withAlpha (0.4f), 0, rp.getBottom(), false));
    g.fillRoundedRectangle (rp, 12);
    g.setColour (line); g.drawRoundedRectangle (rp, 12, 1.2f);
}

void ChordGenEditor::resized()
{
    volS.setBounds (802, 16, 150, 22);
    helpB.setBounds (968, 12, 136, 30);
    linkB.setBounds (742, 48, 64, 26);
    hostL.setBounds (812, 52, 292, 20);
    guide.setBounds (getLocalBounds());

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
        cards[i]->setBounds (16 + (i % 4) * (cw + 10), 472 + (i / 4) * 108, cw, nb > 4 ? 100 : 208);
    }
    int tw = (720 - 7 * 6) / 8;
    for (int i = 0; i < tiles.size(); ++i) tiles[i]->setBounds (16 + i * (tw + 6), 694, tw, 42);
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
    lab (120); strumS.setBounds (-4, 138, 214, 28); strumDirBox.setBounds (214, 137, W - 214, 30);
    lab (180); melSndBox.setBounds (0, 198, W, 30);
    lab (240); ctrSndBox.setBounds (0, 258, W, 30);
    drumsT.setBounds (0, 300, W, 26);
    lab (336); grooveBox.setBounds (0, 354, W, 30);
    slideT.setBounds (0, 394, W, 26);
    lab (432); humanS.setBounds (-4, 450, W + 8, 28);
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
    strumS.setValue (e.strum, juce::dontSendNotification);
    strumDirBox.setSelectedId (e.strumDir + 1, juce::dontSendNotification);
    strumS.setEnabled (e.arp == 0); strumDirBox.setEnabled (e.arp == 0);

    melT.setToggleState (e.melOn, juce::dontSendNotification);
    entryBox.setSelectedId (e.entry ? 1 : 2, juce::dontSendNotification);
    counterT.setToggleState (e.counterOn, juce::dontSendNotification);

    undoB.setEnabled (e.canUndo());
    playB.setButtonText (proc.preview.load() ? "Stop" : "Play");
    playB.getProperties().set ("icon", proc.preview.load() ? "stop" : "play");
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
            c->locked = ch.lock; c->selected = i == selBar; c->notes = e.voice (ch);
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
    if (kind == "wav" || kind == "topwav")
    {
        auto P = e.build();
        int passes = e.songMode ? 1 : (e.melOn && e.entry ? 2 : 1);
        juce::String name = e.fileName (e.songMode ? "song" : "loop", ".wav");
        if (kind == "topwav")
        {
            // Just the top line: no chords, bass, drums or countermelody
            P->chordsOn = false; P->drums = false; P->counterOn = false; P->melOn = true; P->human = 0;
            if (! e.songMode) { P->entry = false; passes = 1; }   // starts on bar 1 of the section
            name = e.songMode ? e.fileName ("song", ".wav").replace ("-song.wav", "-song-topline.wav") : e.fileName ("topline", ".wav");
        }
        auto audio = oc::renderPattern (*P, passes, 44100.0, proc.params.getRawParameterValue ("volume")->load());
        if (kind == "topwav")
        {
            float peak = audio.getMagnitude (0, audio.getNumSamples());
            if (peak > 0.0001f) audio.applyGain (0.89f / peak);   // bring the solo melody up to about -1 dB
        }
        f = folder.getChildFile (name);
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
