#pragma once
// OutCold Chord Generator - music engine.
// Styles, grooves, chords (voicing, arp, mood, borrowed chords), melody (phrase or hook),
// countermelody, song sections, chord detection, presets and MIDI export.
// Runs on the message thread. The audio thread only sees a built Pattern.
#include <JuceHeader.h>
#include <map>
#include <array>

namespace oc
{
using Rh = std::vector<std::pair<int, int>>; // (start step, length) in 16ths

// Drum lanes, one char per 16th. k: x kick. s: x snare, g ghost. h: x hat, r roll (2 hits), t triplet roll (3 hits)
struct Groove { const char* name; std::string k, s, h; };

enum ChordSound { csKeys, csPad, csPluck, csBell, csOrgan };
enum LeadSound  { lsBell, lsKeys, lsPluck, lsFlute, lsSaw };
inline const juce::StringArray& chordSoundNames() { static const juce::StringArray a { "Keys", "Warm pad", "Pluck", "Bell", "Organ" }; return a; }
inline const juce::StringArray& leadSoundNames()  { static const juce::StringArray a { "Bell", "Keys", "Pluck", "Flute", "Saw lead" }; return a; }

struct Style
{
    const char* id; const char* name; const char* tag;
    bool minor; int bpm, cx, lo, melLo, melHi;
    bool b808, lush; float swing; int chordSnd, melSnd;
    std::vector<std::string> pools; std::vector<int> scale; Rh rh;
    std::vector<Groove> grooves; std::vector<Rh> mot;
};

inline const std::vector<Style>& styles()
{
    static const std::vector<Style> S = {
        { "trap", "Trap", "Dark minor, 808s", true, 140, 1, 51, 70, 86, true, false, 0.0f, csPad, lsBell,
          { "m:0 M:8 M:3 M:10", "m:0 m:5 M:8 d:7", "m:0 M:1 m:0 d:7", "m:0 M:8 m:5 d:7", "m:0 M:3 M:10 M:8", "m:0 m:0 M:8 M:1" },
          { 0, 2, 3, 5, 7, 8, 11 }, { { 0, 16 } },
          { { "Bounce", "x.........x.....", "........x.......", "x.x.x.x.x.x.xxxx" },
            { "Rolls", "x.....x...x.....", "........x.......", "x.x.r.x.x.t.x.rr" },
            { "Half-time bump", "x..x......x.x...", "........x.....g.", "xxxxxxxxtxxxxxxr" } },
          { { { 0, 3 }, { 3, 3 }, { 6, 2 }, { 10, 6 } }, { { 0, 2 }, { 2, 2 }, { 4, 4 }, { 8, 2 }, { 12, 4 } },
            { { 2, 2 }, { 4, 2 }, { 6, 4 }, { 12, 4 } }, { { 0, 3 }, { 3, 3 }, { 6, 3 }, { 9, 3 }, { 12, 4 } } } },
        { "drill", "Drill", "Sliding, ominous", true, 142, 1, 51, 70, 86, true, false, 0.0f, csPad, lsBell,
          { "m:0 M:8 M:1 d:7", "m:0 M:3 M:8 d:7", "m:0 o:2 M:8 d:7", "m:0 m:5 M:1 d:7", "m:0 M:8 M:3 o:2" },
          { 0, 2, 3, 5, 7, 8, 11 }, { { 0, 16 } },
          { { "Classic", "x......x..x.....", "........x.....x.", "x..x..x.x..x.x.." },
            { "Slide", "x.......x.x.....", "........x...x...", "x..x..t.x..x.t.." },
            { "Skippy", "x..x......x.....", "........x.....x.", "x.x..xx.x.x..xr." } },
          { { { 0, 2 }, { 3, 1 }, { 4, 2 }, { 6, 2 }, { 10, 2 }, { 12, 4 } }, { { 0, 3 }, { 3, 3 }, { 6, 2 }, { 8, 8 } },
            { { 0, 2 }, { 2, 1 }, { 3, 3 }, { 8, 2 }, { 10, 2 }, { 12, 4 } } } },
        { "hiphop", "Hip hop", "Boom bap, jazzy", true, 90, 2, 55, 67, 84, false, false, 0.16f, csKeys, lsKeys,
          { "m:0 m:5 M:10 M:3", "m:0 M:8 m:5 d:7", "m:0 d:5 m:0 d:5", "M:8 M:10 m:0 m:0", "m:5 d:10 M:3 M:8" },
          { 0, 3, 5, 7, 10 }, { { 0, 6 }, { 6, 10 } },
          { { "Boom bap", "x......x..x.....", "....x.......x...", "x.x.x.x.x.x.x.x." },
            { "Dusty", "x.........x.x...", "....x.......x..g", "x.xxx.x.x.xxx.x." },
            { "Laid back", "x.......x.......", "....x.......x...", "x...x...x...x..." } },
          { { { 0, 4 }, { 6, 2 }, { 8, 4 }, { 14, 2 } }, { { 2, 2 }, { 4, 4 }, { 10, 2 }, { 12, 4 } },
            { { 0, 2 }, { 2, 2 }, { 4, 2 }, { 8, 6 } } } },
        { "rnb", "R&B", "Smooth extended chords", false, 76, 3, 57, 67, 84, false, true, 0.08f, csKeys, lsKeys,
          { "M:5 m:4 m:2 M:0", "m:2 d:7 M:0 m:9", "M:0 m:9 m:2 d:7", "M:5 d:7 m:4 m:9", "m:2 m:4 M:5 d:7" },
          { 0, 2, 4, 7, 9 }, { { 0, 16 } },
          { { "Smooth", "x.........x..x..", "....x.......x...", "x.x.x.x.x.x.x.x." },
            { "Slow jam", "x.......x.x.....", "........x.......", "x.x.x.x.x.x.x.xr" },
            { "Bounce", "x..x......x..x..", "....x..g....x...", "xxxxxxxxxxxxxxxx" } },
          { { { 0, 6 }, { 6, 2 }, { 8, 6 }, { 14, 2 } }, { { 2, 2 }, { 4, 2 }, { 6, 6 }, { 12, 4 } },
            { { 0, 3 }, { 3, 3 }, { 6, 4 }, { 12, 2 }, { 14, 2 } } } },
        { "lofi", "Lo-fi", "Dusty, mellow", false, 80, 3, 57, 67, 82, false, true, 0.25f, csKeys, lsKeys,
          { "m:2 d:7 M:0 M:0", "M:0 m:4 M:5 d:7", "m:9 m:2 d:7 M:0", "M:5 d:4 m:9 M:0", "M:5 m:4 m:9 m:2" },
          { 0, 2, 4, 5, 7, 9, 11 }, { { 0, 10 }, { 10, 6 } },
          { { "Dusty", "x......x.x......", "....x.......x...", "x.xxx.x.x.xxx.x." },
            { "Sleepy", "x.........x.....", "....x.......x...", "x...x...x...x..." },
            { "Shuffle", "x..x....x..x....", "....x.......x...", "x.x.x.x.x.x.x.x." } },
          { { { 0, 4 }, { 4, 2 }, { 8, 6 }, { 14, 2 } }, { { 4, 4 }, { 8, 2 }, { 10, 6 } },
            { { 0, 2 }, { 2, 2 }, { 4, 4 }, { 10, 6 } } } },
        { "gospel", "Gospel", "Church chords, passing dims", false, 72, 3, 55, 67, 84, false, true, 0.12f, csOrgan, lsKeys,
          { "M:5 o7:6 M:0 d:9", "m:2 d:7 M:0 d:9", "M:5 m:4 d:9 m:2", "M:0 d:4 M:5 o7:6", "M:5 d:7 m:4 d:9" },
          { 0, 2, 3, 4, 7, 9 }, { { 0, 16 } },
          { { "Sunday", "x.......x.x.....", "....x.......x...", "x.x.x.x.x.x.x.x." },
            { "Shout", "x.x.x.x.x.x.x.x.", "....x.......x...", "xxxxxxxxxxxxxxxx" },
            { "Ballad", "x.........x.....", "........x.......", "x...x...x...x..." } },
          { { { 0, 4 }, { 4, 4 }, { 8, 8 } }, { { 0, 2 }, { 2, 2 }, { 4, 4 }, { 10, 2 }, { 12, 4 } },
            { { 2, 2 }, { 4, 6 }, { 12, 4 } } } },
    };
    return S;
}

inline const std::map<std::string, std::vector<int>>& Q()
{
    static const std::map<std::string, std::vector<int>> q = {
        { "M", { 0, 4, 7 } }, { "m", { 0, 3, 7 } }, { "dim", { 0, 3, 6 } }, { "dim7", { 0, 3, 6, 9 } },
        { "sus2", { 0, 2, 7 } }, { "M7", { 0, 4, 7, 11 } }, { "m7", { 0, 3, 7, 10 } }, { "7", { 0, 4, 7, 10 } },
        { "m7b5", { 0, 3, 6, 10 } }, { "M9", { 0, 4, 7, 11, 14 } }, { "m9", { 0, 3, 7, 10, 14 } },
        { "9", { 0, 4, 7, 10, 14 } }, { "m11", { 0, 3, 7, 10, 14, 17 } }, { "13", { 0, 4, 10, 14, 21 } },
        { "7#9", { 0, 4, 10, 15 } }, { "69", { 0, 4, 9, 14 } } };
    return q;
}

inline juce::String suffix (const std::string& q)
{
    static const std::map<std::string, const char*> s = {
        { "M", "" }, { "m", "m" }, { "dim", "dim" }, { "dim7", "dim7" }, { "sus2", "sus2" }, { "M7", "maj7" },
        { "m7", "m7" }, { "7", "7" }, { "m7b5", "m7\xe2\x99\xad" "5" }, { "M9", "maj9" }, { "m9", "m9" }, { "9", "9" },
        { "m11", "m11" }, { "13", "13" }, { "7#9", "7\xe2\x99\xaf" "9" }, { "69", "6/9" } };
    auto it = s.find (q);
    return it == s.end() ? juce::String() : juce::String::fromUTF8 (it->second);
}

inline std::string famOf (const std::string& q)
{
    if (q == "m" || q == "m7" || q == "m9" || q == "m11") return "m";
    if (q == "7" || q == "9" || q == "13" || q == "7#9") return "d";
    if (q == "dim" || q == "m7b5") return "o";
    if (q == "dim7") return "o7";
    return "M";
}

inline const std::array<const char*, 12>& sharpNames() { static const std::array<const char*, 12> a { "C", "C\xe2\x99\xaf", "D", "D\xe2\x99\xaf", "E", "F", "F\xe2\x99\xaf", "G", "G\xe2\x99\xaf", "A", "A\xe2\x99\xaf", "B" }; return a; }
inline const std::array<const char*, 12>& flatNames()  { static const std::array<const char*, 12> a { "C", "D\xe2\x99\xad", "D", "E\xe2\x99\xad", "E", "F", "G\xe2\x99\xad", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B" }; return a; }
inline const std::array<const char*, 12>& keyNames()   { static const std::array<const char*, 12> a { "C", "D\xe2\x99\xad", "D", "E\xe2\x99\xad", "E", "F", "F\xe2\x99\xaf", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B" }; return a; }
inline const std::array<const char*, 12>& keyAscii()   { static const std::array<const char*, 12> a { "C", "Db", "D", "Eb", "E", "F", "Fsharp", "G", "Ab", "A", "Bb", "B" }; return a; }

inline const juce::StringArray& sectionNames() { static const juce::StringArray a { "Verse", "Hook", "Bridge" }; return a; }
// Arrangements: section indexes in play order (0 verse, 1 hook, 2 bridge)
inline const std::vector<std::vector<int>>& arrangements()
{
    static const std::vector<std::vector<int>> a = { { 0, 1, 0, 1 }, { 0, 1, 0, 1, 2, 1 }, { 1, 0, 1, 0, 2, 1 }, { 0, 0, 1, 1, 2, 1, 1 }, { 0, 1, 2, 1 } };
    return a;
}
inline juce::String arrangementName (int i)
{
    juce::StringArray s;
    for (int x : arrangements()[(size_t) i]) s.add (sectionNames()[x].substring (0, 1));
    return s.joinIntoString ("-");
}

struct Chord { int r = 0; std::string f = "M", q = "M"; bool lock = false, borrowed = false; };
struct Note  { int t = 0, d = 1, n = 60, v = 100; float off = 0; }; // off: strum delay in 16th steps
struct Section { int bars = 4; std::vector<Chord> chords; std::vector<Note> melody, counter; };

// What the audio thread plays. Parts: 0 chord, 1 bass, 2 melody, 3 kick, 4 snare, 5 hat, 6 counter
struct Ev { int len, note; float vel; int part, block = 0, from = -1; float sub = 0; };
struct Pattern
{
    std::vector<std::vector<Ev>> byStep;
    int total = 64; float swing = 0, human = 0; double bpm = 120;
    bool b808 = false, melOn = true, entry = true, drums = true, counterOn = false, slide = false, chordsOn = true;
    int chordSnd = 0, melSnd = 0, ctrSnd = 0;
};

struct Factory { const char* name; int style, key, bpm, cx; float mood; int chordSnd, melSnd, groove, arp, melMode; bool counter, borrow, slide; };
inline const std::vector<Factory>& starterPack()
{
    static const std::vector<Factory> f = {
        { "Frostbite (trap)",      0, 5, 140, 1, -0.6f, csPad,   lsBell,  1, 0, 1, false, false, true },
        { "Cold Case (drill)",     1, 7, 142, 1, -0.8f, csPad,   lsPluck, 0, 0, 1, false, false, true },
        { "Ice Cypher (hip hop)",  2, 9, 88,  2, -0.2f, csKeys,  lsKeys,  1, 0, 1, false, false, false },
        { "Black Ice (R&B)",       3, 3, 74,  3, 0.2f,  csKeys,  lsKeys,  1, 0, 0, true,  true,  false },
        { "Snowfall (lo-fi)",      4, 2, 78,  3, 0.3f,  csKeys,  lsFlute, 0, 1, 0, false, false, false },
        { "Winter Choir (gospel)", 5, 8, 70,  3, 0.5f,  csOrgan, lsKeys,  2, 0, 0, true,  true,  false } };
    return f;
}

inline int mod12 (int a) { return ((a % 12) + 12) % 12; }

class Engine
{
public:
    // song-wide settings
    int style = 0, key = 0, cx = 1, bpm = 140, den = 2;
    bool melOn = true, entry = true, drums = true, counterOn = false, slide = true, borrow = false, songMode = false;
    int groove = 0, chordSnd = csPad, melSnd = lsBell, ctrSnd = lsKeys;
    int voicing = 0;   // 0 smooth, 1 root, 2 1st inversion, 3 2nd inversion
    int spread = 0;    // 0 close, 1 open, 2 wide
    int arp = 0;       // 0 block, 1 up, 2 down, 3 up-down, 4 random
    int arpRate = 0;   // 0 8ths, 1 16ths
    int melMode = 0;   // 0 phrase, 1 hook
    int strum = 0;     // ms between chord notes (0 = off)
    int strumDir = 0;  // 0 down (low to high), 1 up, 2 alternate
    int arr = 1, cur = 0;
    float mood = 0, human = 0.2f;
    std::array<Section, 3> secs;

    Engine()
    {
        for (int i = 0; i < 3; ++i) { cur = i; genChords(); genMelody(); }
        cur = 0;
    }

    const Style& st() const { return styles()[(size_t) juce::jlimit (0, (int) styles().size() - 1, style)]; }
    Section& S() { return secs[(size_t) cur]; }
    const Section& S() const { return secs[(size_t) cur]; }
    std::vector<Chord>& chords() { return S().chords; }
    const Groove& gr() const { return st().grooves[(size_t) juce::jlimit (0, (int) st().grooves.size() - 1, groove)]; }

    // ---------- naming ----------
    const std::array<const char*, 12>& names() const
    {
        static const int flatMaj[] = { 1, 3, 5, 6, 8, 10 };
        int rel = st().minor ? mod12 (key + 3) : key;
        for (int f : flatMaj) if (f == rel) return flatNames();
        return sharpNames();
    }
    int root (const Chord& c) const { return mod12 (key + c.r); }
    juce::String chordName (const Chord& c) const { return juce::String::fromUTF8 (names()[(size_t) root (c)]) + suffix (c.q); }
    juce::String noteName (int n) const { return juce::String::fromUTF8 (names()[(size_t) mod12 (n)]); }
    juce::String keyLabel() const { return juce::String::fromUTF8 (keyNames()[(size_t) key]) + (st().minor ? " minor" : " major"); }
    juce::String roman (const Chord& c) const
    {
        static const char* MAJ[] = { "I", "\xe2\x99\xadII", "II", "\xe2\x99\xadIII", "III", "IV", "\xe2\x99\xafIV", "V", "\xe2\x99\xadVI", "VI", "\xe2\x99\xadVII", "VII" };
        static const char* MIN[] = { "I", "\xe2\x99\xadII", "II", "III", "\xe2\x99\xafIII", "IV", "\xe2\x99\xafIV", "V", "VI", "\xe2\x99\xafVI", "VII", "\xe2\x99\xafVII" };
        juce::String s = juce::String::fromUTF8 ((st().minor ? MIN : MAJ)[mod12 (c.r)]);
        if (c.f == "m" || c.f[0] == 'o') s = s.toLowerCase();
        if (c.f[0] == 'o') s += juce::String::fromUTF8 ("\xc2\xb0");
        return s;
    }

    // ---------- harmony ----------
    std::vector<int> pcs (const Chord& c) const
    {
        std::vector<int> out;
        auto it = Q().find (c.q);
        if (it == Q().end()) return { root (c) };
        for (int i : it->second) { int p = mod12 (root (c) + i); if (std::find (out.begin(), out.end(), p) == out.end()) out.push_back (p); }
        return out;
    }
    std::vector<int> voice (const Chord& c) const
    {
        int lo = st().lo, r = root (c);
        auto p = pcs (c);
        if (p.size() >= 5) p.erase (std::remove (p.begin(), p.end(), r), p.end());
        std::vector<int> ns;
        if (voicing == 0)
        {
            for (int x : p) ns.push_back (lo + mod12 (x - lo));
            std::sort (ns.begin(), ns.end());
            if (spread == 0 && ns.size() >= 5) ns[1] += 12;
        }
        else
        {
            ns.push_back (lo + mod12 (p[0] - lo));
            for (size_t i = 1; i < p.size(); ++i) { int d = mod12 (p[i] - ns.back()); ns.push_back (ns.back() + (d == 0 ? 12 : d)); }
            for (int k = 0; k < voicing - 1 && k < (int) ns.size() - 1; ++k) { std::sort (ns.begin(), ns.end()); ns[0] += 12; }
            std::sort (ns.begin(), ns.end());
            while (ns.front() > lo + 7) for (auto& n : ns) n -= 12;
        }
        std::sort (ns.begin(), ns.end());
        if (spread == 1)
        {
            if (ns.size() >= 4) ns[ns.size() - 2] -= 12;
            else if (ns.size() == 3) ns[1] += 12;
        }
        else if (spread == 2) for (size_t i = 1; i < ns.size(); i += 2) ns[i] += 12;
        std::sort (ns.begin(), ns.end());
        return ns;
    }
    int bassNote (const Chord& c) const { int b = st().b808 ? 33 : 36; return b + mod12 (root (c) - b); }
    std::vector<int> kicks() const
    {
        std::vector<int> a;
        for (int i = 0; i < 16; ++i) if (gr().k[(size_t) i] == 'x') a.push_back (i);
        if (a.empty() || a[0] != 0) a.insert (a.begin(), 0);
        return a;
    }

    // ---------- chord generation ----------
    std::vector<Chord> parse (const std::string& p) const
    {
        std::vector<Chord> out;
        for (auto& t : juce::StringArray::fromTokens (juce::String (p), " ", ""))
        {
            Chord c; c.f = t.upToFirstOccurrenceOf (":", false, false).toStdString();
            c.r = t.fromFirstOccurrenceOf (":", false, false).getIntValue();
            out.push_back (c);
        }
        return out;
    }
    std::string qual (const std::string& f, int level)
    {
        static const std::map<std::string, std::array<const char*, 3>> FAM = {
            { "M", { "M", "M7", "M9" } }, { "m", { "m", "m7", "m9" } }, { "d", { "M", "7", "9" } },
            { "o", { "dim", "m7b5", "m7b5" } }, { "o7", { "dim", "dim7", "dim7" } } };
        auto it = FAM.find (f);
        if (it == FAM.end()) return "M";
        int c = juce::jlimit (1, 3, level);
        std::string q = it->second[(size_t) c - 1];
        const auto& s = st();
        if (c == 3 && s.lush)
        {
            if (f == "d") q = rng.nextFloat() < 0.6f ? "13" : "9";
            else if (f == "m" && rng.nextFloat() < 0.3f) q = "m11";
            else if (f == "M" && rng.nextFloat() < 0.25f) q = "69";
        }
        if (c == 3 && ! s.lush && f == "d" && rng.nextFloat() < 0.35f) q = "7#9";
        return q;
    }
    std::vector<Chord> allChords() const
    {
        std::vector<Chord> all;
        for (auto& p : st().pools) for (auto& c : parse (p)) all.push_back (c);
        return all;
    }
    static float brightness (const std::vector<Chord>& cs)
    {
        float b = 0;
        for (auto& c : cs) b += (c.f == "M" || c.f == "d") ? 1.0f : 0.0f;
        return cs.empty() ? 0.5f : b / (float) cs.size();
    }
    // Mood: -1 dark .. +1 bright. Brighter moods favour progressions with more major chords.
    std::vector<Chord> pickProgression()
    {
        const auto& s = st();
        std::vector<double> w; double sum = 0;
        for (auto& p : s.pools) { double x = std::exp (3.0 * mood * (brightness (parse (p)) - 0.5)); w.push_back (x); sum += x; }
        double r = rng.nextDouble() * sum;
        for (size_t i = 0; i < w.size(); ++i) { r -= w[i]; if (r <= 0) return parse (s.pools[i]); }
        return parse (s.pools.back());
    }
    std::vector<Chord> borrowOptions() const
    {
        // Chords from the parallel key: minor-key colour in major styles, major/dorian colour in minor styles
        if (st().minor) return { { 5, "d" }, { 0, "M" }, { 2, "m" }, { 7, "d" } };
        return { { 8, "M" }, { 10, "M" }, { 5, "m" }, { 3, "M" }, { 1, "M" } };
    }
    void genChords()
    {
        auto& sec = S();
        auto seq = pickProgression();
        if (sec.bars == 8)
        {
            auto s2 = pickProgression();
            bool same = true;
            for (size_t i = 0; i < 4; ++i) same = same && s2[i].r == seq[i].r && s2[i].f == seq[i].f;
            if (same)
            {
                std::vector<Chord> opts;
                for (auto& c : allChords()) if (c.r != seq[3].r) opts.push_back (c);
                if (! opts.empty()) s2[3] = opts[(size_t) rng.nextInt ((int) opts.size())];
            }
            seq.insert (seq.end(), s2.begin(), s2.end());
        }
        if (borrow)
        {
            auto opts = borrowOptions();
            for (size_t g = 0; g < seq.size(); g += 4)
                if (rng.nextFloat() < 0.7f)
                {
                    size_t i = g + 1 + (size_t) rng.nextInt (3);
                    auto b = opts[(size_t) rng.nextInt ((int) opts.size())];
                    if (b.r != seq[i].r) { seq[i] = b; seq[i].borrowed = true; }
                }
        }
        std::vector<Chord> out;
        for (size_t i = 0; i < seq.size(); ++i)
        {
            if (i < sec.chords.size() && sec.chords[i].lock) out.push_back (sec.chords[i]);
            else { auto c = seq[i]; c.q = qual (c.f, cx); c.lock = false; out.push_back (c); }
        }
        sec.chords = out;
    }
    void reroll (int i)
    {
        auto& cs = chords();
        if (i < 0 || i >= (int) cs.size()) return;
        auto cur0 = cs[(size_t) i];
        std::vector<Chord> opts;
        for (auto& c : allChords()) if (c.r != cur0.r || c.f != cur0.f) opts.push_back (c);
        if (borrow) for (auto c : borrowOptions()) { c.borrowed = true; opts.push_back (c); }
        if (opts.empty()) return;
        auto c = opts[(size_t) rng.nextInt ((int) opts.size())];
        c.q = qual (c.f, cx); c.lock = cur0.lock;
        cs[(size_t) i] = c;
    }
    void setChord (int i, Chord c)
    {
        auto& cs = chords();
        if (i < 0 || i >= (int) cs.size()) return;
        c.lock = true; cs[(size_t) i] = c;
    }
    void setColour (int level)
    {
        cx = level;
        for (auto& sec : secs) for (auto& c : sec.chords) if (! c.lock) c.q = qual (c.f, cx);
    }
    void setStyle (int s)
    {
        style = s; bpm = st().bpm; cx = st().cx; groove = 0;
        chordSnd = st().chordSnd; melSnd = st().melSnd;
        regenAll();
    }
    void regenAll()
    {
        int keep = cur;
        for (int i = 0; i < 3; ++i) { cur = i; for (auto& c : S().chords) c.lock = false; genChords(); genMelody(); }
        cur = keep;
    }
    void setKey (int k)
    {
        int d = mod12 (k - key); if (d > 6) d -= 12;
        for (auto& sec : secs) { for (auto& m : sec.melody) m.n += d; for (auto& m : sec.counter) m.n += d; }
        key = k;
    }
    void setBars (int b) { S().bars = b == 8 ? 8 : 4; genChords(); genMelody(); }

    // ---------- melody ----------
    Rh endR (const Rh& A) const
    {
        Rh r;
        for (auto& x : A) if (x.first < 8) r.push_back ({ x.first, std::min (x.second, 8 - x.first) });
        r.push_back ({ 8, 8 });
        return r;
    }
    Rh dens (const Rh& r) const
    {
        if (den == 1)
        {
            Rh o;
            for (size_t i = 0; i < r.size(); ++i) if (i % 2 == 0 || r[i].second >= 6) o.push_back (r[i]);
            for (size_t i = 0; i < o.size(); ++i)
            {
                int nx = i + 1 < o.size() ? o[i + 1].first : 16;
                o[i].second = std::min (nx - o[i].first, std::max (o[i].second, 4));
            }
            return o;
        }
        if (den == 3)
        {
            Rh o;
            for (auto& x : r)
            {
                if (x.second >= 4) { int h = x.second / 2; o.push_back ({ x.first, h }); o.push_back ({ x.first + h, x.second - h }); }
                else o.push_back (x);
            }
            return o;
        }
        return r;
    }
    int choose (int prev, const std::vector<int>& al, int lo, int hi, int dir)
    {
        int best = -1; double bc = 1e9, mid = (lo + hi) / 2.0;
        for (int n = lo; n <= hi; ++n)
        {
            if (std::find (al.begin(), al.end(), n % 12) == al.end()) continue;
            int d = std::abs (n - prev);
            double c = d == 0 ? 2.5 : d <= 2 ? 0 : d <= 4 ? 0.8 : d <= 7 ? 2.5 : 6 + d;
            int sg = (n > prev) - (n < prev);
            if (dir != 0 && sg != dir) c += 3;
            if (std::abs (n - mid) > 8) c += 1.5;
            c += rng.nextDouble() * 2.2;
            if (c < bc) { bc = c; best = n; }
        }
        return best < 0 ? prev : best;
    }
    int snap (int n, const std::vector<int>& al, int lo, int hi) const
    {
        for (int d = 0; d < 12; ++d)
            for (int s : { -d, d })
            {
                int x = n + s;
                if (x >= lo && x <= hi && std::find (al.begin(), al.end(), x % 12) != al.end()) return x;
            }
        return juce::jlimit (lo, hi, n);
    }
    std::vector<int> passFor (const std::vector<int>& cp) const
    {
        std::vector<int> pass;
        for (int i : st().scale)
        {
            int p = mod12 (key + i);
            bool inChord = std::find (cp.begin(), cp.end(), p) != cp.end();
            bool clash = std::find (cp.begin(), cp.end(), mod12 (p - 1)) != cp.end();
            if (inChord || ! clash) pass.push_back (p);
        }
        if (st().lush) for (int p : cp) if (std::find (pass.begin(), pass.end(), p) == pass.end()) pass.push_back (p);
        return pass;
    }
    std::vector<int> resolveSet (const std::vector<int>& cp) const
    {
        int tonic = mod12 (key);
        if (std::find (cp.begin(), cp.end(), tonic) != cp.end()) return { tonic };
        return { cp[0], cp.size() > 1 ? cp[1] : cp[0] };
    }
    void genPhrase()
    {
        auto& sec = S();
        const auto& s = st();
        int ai = rng.nextInt ((int) s.mot.size()), bi = rng.nextInt ((int) s.mot.size());
        if (s.mot.size() > 1) while (bi == ai) bi = rng.nextInt ((int) s.mot.size());
        const Rh& A = s.mot[(size_t) ai]; const Rh& B = s.mot[(size_t) bi];
        int prev = (s.melLo + s.melHi) / 2;
        std::vector<int> contour;
        std::vector<Note> res;
        for (size_t b = 0; b < sec.chords.size(); ++b)
        {
            auto cp = pcs (sec.chords[b]);
            int pos = (int) b % 4;
            Rh rr = dens (pos == 1 ? B : pos == 3 ? endR (A) : A);
            auto pass = passFor (cp);
            std::vector<int> dirs;
            for (size_t i = 0; i < rr.size(); ++i)
            {
                auto [o, l] = rr[i];
                bool strong = o % 4 == 0, fin = pos == 3 && i == rr.size() - 1;
                auto al = fin ? resolveSet (cp) : strong ? cp : pass;
                int dir = pos == 2 && i < contour.size() ? contour[i] : 0;
                int n = choose (prev, al, s.melLo, s.melHi, dir);
                dirs.push_back ((n > prev) - (n < prev));
                res.push_back ({ (int) b * 16 + o, l, n, strong ? 100 : 82 });
                prev = n;
            }
            if (pos == 0) contour = dirs;
        }
        sec.melody = res;
    }
    // Hook: a 2-bar motif that repeats over the changing chords, with a new ending every other time.
    void genHook()
    {
        genPhrase();
        auto& sec = S();
        const auto& s = st();
        std::vector<Note> motif;
        for (auto& m : sec.melody) if (m.t < 32) motif.push_back (m);
        std::vector<Note> res = motif;
        int groups = (int) sec.chords.size() / 2;
        for (int g = 1; g < groups; ++g)
        {
            bool vary = g % 2 == 1;
            int cut = (2 * g + 1) * 16 + 8;
            int prev = res.empty() ? (s.melLo + s.melHi) / 2 : res.back().n;
            for (auto m : motif)
            {
                m.t += 32 * g;
                if (vary && m.t >= cut) continue;
                if (vary && m.t + m.d > cut) m.d = cut - m.t;
                int bar = m.t / 16;
                auto cp = pcs (sec.chords[(size_t) bar]);
                bool strong = (m.t % 16) % 4 == 0;
                m.n = snap (m.n, strong ? cp : passFor (cp), s.melLo, s.melHi);
                res.push_back (m); prev = m.n;
            }
            if (vary)
            {
                auto cp = pcs (sec.chords[(size_t) (2 * g + 1)]);
                int n = choose (prev, resolveSet (cp), s.melLo, s.melHi, 0);
                res.push_back ({ cut, 8, n, 100 });
            }
        }
        std::sort (res.begin(), res.end(), [] (const Note& a, const Note& b) { return a.t < b.t; });
        sec.melody = res;
    }
    // Countermelody: guide tones (3rds and 7ths) under the top line, moving when the melody rests.
    void genCounter()
    {
        auto& sec = S();
        int lo = st().lo + 5, hi = st().lo + 19, prev = (lo + hi) / 2;
        std::vector<Note> res;
        for (size_t b = 0; b < sec.chords.size(); ++b)
        {
            auto cp = pcs (sec.chords[b]);
            std::vector<int> guide { cp.size() > 1 ? cp[1] : cp[0], cp.size() > 3 ? cp[3] : cp.size() > 2 ? cp[2] : cp[0] };
            for (int h : { 0, 8 })
            {
                int t0 = (int) b * 16 + h, count = 0;
                for (auto& m : sec.melody) if (m.t >= t0 && m.t < t0 + 8) ++count;
                if (count >= 2) { int n = choose (prev, guide, lo, hi, 0); res.push_back ({ t0, 8, n, 72 }); prev = n; }
                else
                {
                    int n1 = choose (prev, guide, lo, hi, 0), n2 = choose (n1, cp, lo, hi, 0);
                    res.push_back ({ t0, 4, n1, 72 }); res.push_back ({ t0 + 4, 4, n2, 64 }); prev = n2;
                }
            }
        }
        sec.counter = res;
    }
    void genMelody()
    {
        if (melMode == 1 && S().chords.size() >= 4) genHook(); else genPhrase();
        genCounter();
    }

    // ---------- chord detector ----------
    struct Detected { bool ok = false; Chord chord; juce::String name; std::vector<Chord> next; };
    Detected detect (const std::vector<int>& notes)
    {
        Detected d;
        if (notes.size() < 2) return d;
        std::vector<int> set; int lowest = 999;
        for (int n : notes) { int p = mod12 (n); if (std::find (set.begin(), set.end(), p) == set.end()) set.push_back (p); lowest = std::min (lowest, n); }
        double best = -1e9; int bestR = 0; std::string bestQ = "M"; int bestHit = 0;
        for (int r = 0; r < 12; ++r)
            for (auto& [q, iv] : Q())
            {
                std::vector<int> tpl;
                for (int i : iv) { int p = mod12 (r + i); if (std::find (tpl.begin(), tpl.end(), p) == tpl.end()) tpl.push_back (p); }
                int hit = 0;
                for (int p : tpl) if (std::find (set.begin(), set.end(), p) != set.end()) ++hit;
                int miss = (int) tpl.size() - hit, extra = (int) set.size() - hit;
                double sc = hit - 1.3 * miss - 1.0 * extra + (r == mod12 (lowest) ? 0.6 : 0) - 0.05 * (double) tpl.size();
                if (sc > best) { best = sc; bestR = r; bestQ = q; bestHit = hit; }
            }
        if (bestHit < 2) return d;
        d.ok = true;
        d.chord.r = mod12 (bestR - key); d.chord.q = bestQ; d.chord.f = famOf (bestQ);
        d.name = juce::String::fromUTF8 (names()[(size_t) bestR]) + suffix (bestQ);
        for (auto& p : st().pools)
        {
            auto pc = parse (p);
            for (size_t i = 0; i < pc.size(); ++i)
                if (pc[i].r == d.chord.r && pc[i].f == d.chord.f)
                {
                    auto nx = pc[(i + 1) % pc.size()];
                    bool dup = nx.r == d.chord.r && nx.f == d.chord.f;
                    for (auto& x : d.next) dup = dup || (x.r == nx.r && x.f == nx.f);
                    if (! dup && d.next.size() < 3) d.next.push_back (nx);
                }
        }
        if (d.next.empty()) d.next = { { mod12 (d.chord.r + 5), d.chord.f }, { mod12 (d.chord.r + 7), "d" }, { mod12 (d.chord.r + 9), "m" } };
        for (auto& c : d.next) c.q = qual (c.f, cx);
        return d;
    }

    // ---------- parts (shared by playback and export) ----------
    static int hash (int x) { x = ((x >> 16) ^ x) * 0x45d9f3b; x = ((x >> 16) ^ x) * 0x45d9f3b; return (x >> 16) ^ x; }
    void chordPart (const Section& sec, std::vector<Note>& out, int off) const
    {
        for (size_t b = 0; b < sec.chords.size(); ++b)
        {
            auto v = voice (sec.chords[b]);
            int base = off + (int) b * 16;
            if (arp == 0)
            {
                // Strum: each note lands a little after the one before, like a guitar or a rolled piano chord
                const float per = (float) strum / 1000.0f * (float) bpm / 60.0f * 4.0f;
                int hit = 0;
                for (auto& [o, l] : st().rh)
                {
                    bool up = strumDir == 1 || (strumDir == 2 && ((int) b * (int) st().rh.size() + hit) % 2 == 1);
                    for (size_t i = 0; i < v.size(); ++i)
                    {
                        size_t order = up ? v.size() - 1 - i : i;
                        out.push_back ({ base + o, l, v[i], 90, per * (float) order });
                    }
                    ++hit;
                }
                continue;
            }
            std::vector<int> seq = v;
            if (arp == 2) std::reverse (seq.begin(), seq.end());
            if (arp == 3) for (int i = (int) v.size() - 2; i >= 1; --i) seq.push_back (v[(size_t) i]);
            int step = arpRate == 0 ? 2 : 1;
            for (int t = 0, i = 0; t < 16; t += step, ++i)
            {
                int n = arp == 4 ? v[(size_t) (std::abs (hash ((int) b * 131 + i * 7 + key)) % (int) v.size())] : seq[(size_t) i % seq.size()];
                out.push_back ({ base + t, step, n, (t % 4 == 0) ? 96 : 80 });
            }
        }
    }
    void bassPart (const Section& sec, std::vector<Note>& out, int off) const
    {
        auto ks = kicks();
        for (size_t b = 0; b < sec.chords.size(); ++b)
            for (size_t i = 0; i < ks.size(); ++i)
                out.push_back ({ off + (int) b * 16 + ks[i], (i + 1 < ks.size() ? ks[i + 1] : 16) - ks[i], bassNote (sec.chords[b]), 100 });
    }
    static void shifted (const std::vector<Note>& in, std::vector<Note>& out, int off) { for (auto n : in) { n.t += off; out.push_back (n); } }

    struct Block { int sec, offset; };
    std::vector<Block> timeline (bool song) const
    {
        std::vector<Block> b; int off = 0;
        if (song) for (int s : arrangements()[(size_t) juce::jlimit (0, (int) arrangements().size() - 1, arr)]) { b.push_back ({ s, off }); off += secs[(size_t) s].bars * 16; }
        else b.push_back ({ cur, 0 });
        return b;
    }
    int timelineLength (const std::vector<Block>& tl) const { return tl.empty() ? 0 : tl.back().offset + secs[(size_t) tl.back().sec].bars * 16; }

    // ---------- pattern for the audio thread ----------
    std::shared_ptr<Pattern> build() const
    {
        auto P = std::make_shared<Pattern>();
        const auto& s = st();
        auto tl = timeline (songMode);
        P->total = timelineLength (tl);
        P->byStep.assign ((size_t) P->total, {});
        P->swing = s.swing; P->human = human; P->bpm = bpm; P->b808 = s.b808;
        P->melOn = melOn; P->entry = entry; P->drums = drums; P->counterOn = counterOn; P->slide = slide && s.b808;
        P->chordSnd = chordSnd; P->melSnd = melSnd; P->ctrSnd = ctrSnd;
        auto add = [&] (int t, Ev e) { if (t >= 0 && t < P->total) P->byStep[(size_t) t].push_back (e); };
        int prevBass = -1;
        for (int bi = 0; bi < (int) tl.size(); ++bi)
        {
            const auto& sec = secs[(size_t) tl[(size_t) bi].sec];
            int off = tl[(size_t) bi].offset;
            std::vector<Note> ch; chordPart (sec, ch, off);
            std::map<int, int> perStep; for (auto& n : ch) perStep[n.t]++;
            for (auto& n : ch)
            {
                float vol = arp ? 0.15f * (float) n.v / 90.0f : 0.2f / std::sqrt ((float) perStep[n.t]);
                Ev ev { n.d, n.n, vol, 0, bi }; ev.sub = n.off; add (n.t, ev);
            }
            std::vector<Note> bs; bassPart (sec, bs, off);
            for (auto& n : bs) { Ev e { n.d, n.n, 1.0f, 1, bi }; e.from = prevBass != n.n ? prevBass : -1; add (n.t, e); prevBass = n.n; }
            for (auto& m : sec.melody) add (off + m.t, { m.d, m.n, (float) m.v / 100.0f, 2, bi });
            for (auto& m : sec.counter) add (off + m.t, { m.d, m.n, (float) m.v / 100.0f, 6, bi });
            const auto& g = gr();
            for (size_t b = 0; b < sec.chords.size(); ++b)
                for (int i = 0; i < 16; ++i)
                {
                    int t = off + (int) b * 16 + i;
                    if (g.k[(size_t) i] == 'x' && ! s.b808) add (t, { 1, 0, 1.0f, 3, bi });
                    char sn = g.s[(size_t) i];
                    if (sn == 'x' || sn == 'g') add (t, { 1, 0, sn == 'g' ? 0.4f : 1.0f, 4, bi });
                    char h = g.h[(size_t) i];
                    if (h == 'x') add (t, { 1, 0, 1.0f, 5, bi });
                    if (h == 'r') for (float sub : { 0.0f, 0.5f }) { Ev e { 1, 0, sub > 0 ? 0.7f : 1.0f, 5, bi }; e.sub = sub; add (t, e); }
                    if (h == 't') for (float sub : { 0.0f, 1.0f / 3, 2.0f / 3 }) { Ev e { 1, 0, sub > 0 ? 0.65f : 1.0f, 5, bi }; e.sub = sub; add (t, e); }
                }
        }
        return P;
    }

    // ---------- MIDI export ----------
    juce::MidiFile midi (const juce::String& kind)
    {
        juce::MidiFile f; f.setTicksPerQuarterNote (480);
        bool first = true;
        auto add = [&] (const std::vector<Note>& ns, int ch, const juce::String& name)
        {
            juce::MidiMessageSequence s;
            s.addEvent (juce::MidiMessage::textMetaEvent (3, name), 0);
            if (first)
            {
                s.addEvent (juce::MidiMessage::tempoMetaEvent ((int) std::round (6.0e7 / bpm)), 0);
                s.addEvent (juce::MidiMessage::timeSignatureMetaEvent (4, 4), 0);
                first = false;
            }
            for (auto& n : ns)
            {
                double jitter = human * 18.0 * (rng.nextDouble() * 2 - 1);
                double on = std::max (0.0, ((double) n.t + n.off) * 120.0 + jitter);
                int vel = juce::jlimit (1, 127, (int) std::round (n.v * (1.0 + human * 0.2 * (rng.nextDouble() * 2 - 1))));
                s.addEvent (juce::MidiMessage::noteOn (ch, n.n, (juce::uint8) vel), on);
                s.addEvent (juce::MidiMessage::noteOff (ch, n.n), std::max (on + 10, (n.t + n.d) * 120.0 - 1));
            }
            s.sort(); s.updateMatchedPairs();
            f.addTrack (s);
        };
        const auto& sec = S();
        std::vector<Note> c, b, m, k;
        if (kind == "chords") { chordPart (sec, c, 0); add (c, 1, "Chords"); }
        else if (kind == "bass") { bassPart (sec, b, 0); add (b, 2, "Bass"); }
        else if (kind == "melody") add (sec.melody, 3, "Melody");
        else if (kind == "counter") add (sec.counter, 4, "Countermelody");
        else
        {
            // "full": this section, with a chords-only first pass if the melody comes in late. "song": the arrangement.
            std::vector<Block> tl;
            if (kind == "song") tl = timeline (true);
            else { tl.push_back ({ cur, 0 }); if (melOn && entry) tl.push_back ({ cur, sec.bars * 16 }); }
            for (int i = 0; i < (int) tl.size(); ++i)
            {
                const auto& s = secs[(size_t) tl[(size_t) i].sec];
                int off = tl[(size_t) i].offset;
                chordPart (s, c, off); bassPart (s, b, off);
                bool intro = entry && i == 0 && (kind == "song" || tl.size() > 1);
                if (! intro) { shifted (s.melody, m, off); shifted (s.counter, k, off); }
            }
            add (c, 1, "Chords"); add (b, 2, "Bass");
            if (melOn) add (m, 3, "Melody");
            if (counterOn) add (k, 4, "Countermelody");
        }
        return f;
    }
    juce::String fileName (const juce::String& kind, const juce::String& ext = ".mid") const
    {
        return juce::String (st().id) + "-" + keyAscii()[(size_t) key] + (st().minor ? "min" : "maj") + "-" + juce::String (bpm) + "bpm-"
               + (kind == "song" ? juce::String ("song") : sectionNames()[cur].toLowerCase() + "-" + kind) + ext;
    }
    bool writeMidi (const juce::String& kind, const juce::File& file)
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();
        juce::FileOutputStream out (file);
        if (! out.openedOk()) return false;
        return midi (kind).writeTo (out, 1);
    }

    // ---------- save / load ----------
    static juce::var notesVar (const std::vector<Note>& ns)
    {
        juce::Array<juce::var> a;
        for (auto& m : ns) a.add (juce::Array<juce::var> { m.t, m.d, m.n, m.v });
        return a;
    }
    static std::vector<Note> notesFrom (const juce::var& v)
    {
        std::vector<Note> out;
        if (auto* a = v.getArray())
            for (auto& m : *a)
                if (m.isArray() && m.size() == 4)
                    out.push_back ({ juce::jmax (0, (int) m[0]), juce::jmax (1, (int) m[1]), juce::jlimit (0, 127, (int) m[2]), juce::jlimit (1, 127, (int) m[3]) });
        return out;
    }
    juce::String toJSON (const juce::String& presetName = {}) const
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("format", "OutCold Chord Generator"); o->setProperty ("version", 2);
        if (presetName.isNotEmpty()) { o->setProperty ("pack", "OutCold Records"); o->setProperty ("name", presetName); }
        o->setProperty ("style", style); o->setProperty ("key", key); o->setProperty ("cx", cx); o->setProperty ("bpm", bpm);
        o->setProperty ("den", den); o->setProperty ("melOn", melOn); o->setProperty ("entry", entry); o->setProperty ("drums", drums);
        o->setProperty ("counterOn", counterOn); o->setProperty ("slide", slide); o->setProperty ("borrow", borrow); o->setProperty ("songMode", songMode);
        o->setProperty ("groove", groove); o->setProperty ("chordSnd", chordSnd); o->setProperty ("melSnd", melSnd); o->setProperty ("ctrSnd", ctrSnd);
        o->setProperty ("voicing", voicing); o->setProperty ("spread", spread); o->setProperty ("arp", arp); o->setProperty ("arpRate", arpRate);
        o->setProperty ("melMode", melMode); o->setProperty ("arr", arr); o->setProperty ("cur", cur);
        o->setProperty ("mood", mood); o->setProperty ("human", human);
        o->setProperty ("strum", strum); o->setProperty ("strumDir", strumDir);
        juce::Array<juce::var> ss;
        for (auto& sec : secs)
        {
            auto* so = new juce::DynamicObject();
            so->setProperty ("bars", sec.bars);
            juce::Array<juce::var> ch;
            for (auto& c : sec.chords)
            {
                auto* x = new juce::DynamicObject();
                x->setProperty ("r", c.r); x->setProperty ("f", juce::String (c.f)); x->setProperty ("q", juce::String (c.q));
                x->setProperty ("lock", c.lock); x->setProperty ("borrowed", c.borrowed);
                ch.add (juce::var (x));
            }
            so->setProperty ("chords", ch); so->setProperty ("melody", notesVar (sec.melody)); so->setProperty ("counter", notesVar (sec.counter));
            ss.add (juce::var (so));
        }
        o->setProperty ("sections", ss);
        return juce::JSON::toString (juce::var (o), true);
    }
    static std::vector<Chord> chordsFrom (const juce::var& v)
    {
        std::vector<Chord> cs;
        if (auto* ch = v.getArray())
            for (auto& c : *ch)
            {
                Chord x; x.r = mod12 ((int) c["r"]); x.f = c["f"].toString().toStdString(); x.q = c["q"].toString().toStdString();
                x.lock = (bool) c["lock"]; x.borrowed = (bool) c["borrowed"];
                if (Q().count (x.q) == 0) x.q = "M";
                if (x.f != "M" && x.f != "m" && x.f != "d" && x.f != "o" && x.f != "o7") x.f = famOf (x.q);
                cs.push_back (x);
            }
        return cs;
    }
    bool fromJSON (const juce::String& s)
    {
        auto v = juce::JSON::parse (s);
        if (! v.isObject()) return false;
        auto geti = [&] (const char* k, int def, int lo, int hi) { return v.hasProperty (k) ? juce::jlimit (lo, hi, (int) v[k]) : def; };
        auto getb = [&] (const char* k, bool def) { return v.hasProperty (k) ? (bool) v[k] : def; };
        std::array<Section, 3> ns;
        if (auto* ss = v["sections"].getArray())
        {
            for (int i = 0; i < std::min (3, ss->size()); ++i)
            {
                auto x = (*ss)[i];
                ns[(size_t) i].bars = (int) x["bars"] == 8 ? 8 : 4;
                ns[(size_t) i].chords = chordsFrom (x["chords"]);
                ns[(size_t) i].melody = notesFrom (x["melody"]);
                ns[(size_t) i].counter = notesFrom (x["counter"]);
            }
        }
        else if (v["chords"].isArray()) // version 1 save: one section
        {
            ns[0].bars = (int) v["bars"] == 8 ? 8 : 4;
            ns[0].chords = chordsFrom (v["chords"]);
            ns[0].melody = notesFrom (v["melody"]);
        }
        else return false;
        if (ns[0].chords.empty()) return false;

        style = geti ("style", 0, 0, (int) styles().size() - 1);
        key = geti ("key", 0, 0, 11); cx = geti ("cx", 1, 1, 3); bpm = geti ("bpm", st().bpm, 50, 200); den = geti ("den", 2, 1, 3);
        melOn = getb ("melOn", true); entry = getb ("entry", true); drums = getb ("drums", true);
        counterOn = getb ("counterOn", false); slide = getb ("slide", true); borrow = getb ("borrow", false); songMode = getb ("songMode", false);
        groove = geti ("groove", 0, 0, 2); chordSnd = geti ("chordSnd", st().chordSnd, 0, 4); melSnd = geti ("melSnd", st().melSnd, 0, 4); ctrSnd = geti ("ctrSnd", lsKeys, 0, 4);
        voicing = geti ("voicing", 0, 0, 3); spread = geti ("spread", 0, 0, 2); arp = geti ("arp", 0, 0, 4); arpRate = geti ("arpRate", 0, 0, 1);
        melMode = geti ("melMode", 0, 0, 1); arr = geti ("arr", 1, 0, (int) arrangements().size() - 1); cur = geti ("cur", 0, 0, 2);
        mood = v.hasProperty ("mood") ? juce::jlimit (-1.0f, 1.0f, (float) (double) v["mood"]) : 0.0f;
        strum = geti ("strum", 0, 0, 80); strumDir = geti ("strumDir", 0, 0, 2);
        human = v.hasProperty ("human") ? juce::jlimit (0.0f, 1.0f, (float) (double) v["human"]) : 0.2f;
        secs = ns;
        int keep = cur;
        for (int i = 0; i < 3; ++i)
        {
            cur = i;
            auto& sec = S();
            if (sec.chords.empty()) { genChords(); genMelody(); }
            else { sec.bars = (int) sec.chords.size() > 4 ? 8 : 4; sec.chords.resize ((size_t) sec.bars, sec.chords.back()); if (sec.counter.empty()) genCounter(); }
        }
        cur = keep;
        return true;
    }
    void applyFactory (int i)
    {
        const auto& f = starterPack()[(size_t) juce::jlimit (0, (int) starterPack().size() - 1, i)];
        style = f.style; key = f.key; bpm = f.bpm; cx = f.cx; mood = f.mood; chordSnd = f.chordSnd; melSnd = f.melSnd;
        groove = f.groove; arp = f.arp; arpRate = 0; melMode = f.melMode; counterOn = f.counter; borrow = f.borrow; slide = f.slide;
        regenAll();
    }

    // ---------- undo ----------
    void pushUndo() { undo.add (toJSON()); if (undo.size() > 40) undo.remove (0); }
    bool popUndo() { if (undo.isEmpty()) return false; auto s = undo[undo.size() - 1]; undo.remove (undo.size() - 1); return fromJSON (s); }
    bool canUndo() const { return ! undo.isEmpty(); }

private:
    juce::Random rng;
    juce::StringArray undo;
};
} // namespace oc
