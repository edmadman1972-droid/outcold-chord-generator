#pragma once
// OutCold Chord Generator - music engine (styles, chords, voicing, melody, MIDI export).
// Runs on the message thread. The audio thread only sees a built Pattern.
#include <JuceHeader.h>
#include <map>
#include <array>

namespace oc
{
using Rh = std::vector<std::pair<int, int>>; // (start step, length) in 16ths

struct Style
{
    const char* id; const char* name; const char* tag;
    bool minor; int bpm, cx, lo, melLo, melHi;
    bool bell, b808, lush; float swing;
    std::vector<std::string> pools; std::vector<int> scale; Rh rh;
    std::string k, s, h; std::vector<Rh> mot;
};

inline const std::vector<Style>& styles()
{
    static const std::vector<Style> S = {
        { "trap", "Trap", "Dark minor, 808s", true, 140, 1, 51, 70, 86, true, true, false, 0.0f,
          { "m:0 M:8 M:3 M:10", "m:0 m:5 M:8 d:7", "m:0 M:1 m:0 d:7", "m:0 M:8 m:5 d:7", "m:0 M:3 M:10 M:8", "m:0 m:0 M:8 M:1" },
          { 0, 2, 3, 5, 7, 8, 11 }, { { 0, 16 } },
          "x.........x.....", "........x.......", "x.x.x.x.x.x.xxxx",
          { { { 0, 3 }, { 3, 3 }, { 6, 2 }, { 10, 6 } }, { { 0, 2 }, { 2, 2 }, { 4, 4 }, { 8, 2 }, { 12, 4 } },
            { { 2, 2 }, { 4, 2 }, { 6, 4 }, { 12, 4 } }, { { 0, 3 }, { 3, 3 }, { 6, 3 }, { 9, 3 }, { 12, 4 } } } },
        { "drill", "Drill", "Sliding, ominous", true, 142, 1, 51, 70, 86, true, true, false, 0.0f,
          { "m:0 M:8 M:1 d:7", "m:0 M:3 M:8 d:7", "m:0 o:2 M:8 d:7", "m:0 m:5 M:1 d:7", "m:0 M:8 M:3 o:2" },
          { 0, 2, 3, 5, 7, 8, 11 }, { { 0, 16 } },
          "x......x..x.....", "........x.....x.", "x..x..x.x..x.x..",
          { { { 0, 2 }, { 3, 1 }, { 4, 2 }, { 6, 2 }, { 10, 2 }, { 12, 4 } }, { { 0, 3 }, { 3, 3 }, { 6, 2 }, { 8, 8 } },
            { { 0, 2 }, { 2, 1 }, { 3, 3 }, { 8, 2 }, { 10, 2 }, { 12, 4 } } } },
        { "hiphop", "Hip hop", "Boom bap, jazzy", true, 90, 2, 55, 67, 84, false, false, false, 0.16f,
          { "m:0 m:5 M:10 M:3", "m:0 M:8 m:5 d:7", "m:0 d:5 m:0 d:5", "M:8 M:10 m:0 m:0", "m:5 d:10 M:3 M:8" },
          { 0, 3, 5, 7, 10 }, { { 0, 6 }, { 6, 10 } },
          "x......x..x.....", "....x.......x...", "x.x.x.x.x.x.x.x.",
          { { { 0, 4 }, { 6, 2 }, { 8, 4 }, { 14, 2 } }, { { 2, 2 }, { 4, 4 }, { 10, 2 }, { 12, 4 } },
            { { 0, 2 }, { 2, 2 }, { 4, 2 }, { 8, 6 } } } },
        { "rnb", "R&B", "Smooth extended chords", false, 76, 3, 57, 67, 84, false, false, true, 0.08f,
          { "M:5 m:4 m:2 M:0", "m:2 d:7 M:0 m:9", "M:0 m:9 m:2 d:7", "M:5 d:7 m:4 m:9", "m:2 m:4 M:5 d:7" },
          { 0, 2, 4, 7, 9 }, { { 0, 16 } },
          "x.........x..x..", "....x.......x...", "x.x.x.x.x.x.x.x.",
          { { { 0, 6 }, { 6, 2 }, { 8, 6 }, { 14, 2 } }, { { 2, 2 }, { 4, 2 }, { 6, 6 }, { 12, 4 } },
            { { 0, 3 }, { 3, 3 }, { 6, 4 }, { 12, 2 }, { 14, 2 } } } },
        { "lofi", "Lo-fi", "Dusty, mellow", false, 80, 3, 57, 67, 82, false, false, true, 0.25f,
          { "m:2 d:7 M:0 M:0", "M:0 m:4 M:5 d:7", "m:9 m:2 d:7 M:0", "M:5 d:4 m:9 M:0", "M:5 m:4 m:9 m:2" },
          { 0, 2, 4, 5, 7, 9, 11 }, { { 0, 10 }, { 10, 6 } },
          "x......x.x......", "....x.......x...", "x.xxx.x.x.xxx.x.",
          { { { 0, 4 }, { 4, 2 }, { 8, 6 }, { 14, 2 } }, { { 4, 4 }, { 8, 2 }, { 10, 6 } },
            { { 0, 2 }, { 2, 2 }, { 4, 4 }, { 10, 6 } } } },
        { "gospel", "Gospel", "Church chords, passing dims", false, 72, 3, 55, 67, 84, false, false, true, 0.12f,
          { "M:5 o7:6 M:0 d:9", "m:2 d:7 M:0 d:9", "M:5 m:4 d:9 m:2", "M:0 d:4 M:5 o7:6", "M:5 d:7 m:4 d:9" },
          { 0, 2, 3, 4, 7, 9 }, { { 0, 16 } },
          "x.......x.x.....", "....x.......x...", "x.x.x.x.x.x.x.x.",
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

inline const std::array<const char*, 12>& sharpNames() { static const std::array<const char*, 12> a { "C", "C\xe2\x99\xaf", "D", "D\xe2\x99\xaf", "E", "F", "F\xe2\x99\xaf", "G", "G\xe2\x99\xaf", "A", "A\xe2\x99\xaf", "B" }; return a; }
inline const std::array<const char*, 12>& flatNames()  { static const std::array<const char*, 12> a { "C", "D\xe2\x99\xad", "D", "E\xe2\x99\xad", "E", "F", "G\xe2\x99\xad", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B" }; return a; }
inline const std::array<const char*, 12>& keyNames()   { static const std::array<const char*, 12> a { "C", "D\xe2\x99\xad", "D", "E\xe2\x99\xad", "E", "F", "F\xe2\x99\xaf", "G", "A\xe2\x99\xad", "A", "B\xe2\x99\xad", "B" }; return a; }
inline const std::array<const char*, 12>& keyAscii()   { static const std::array<const char*, 12> a { "C", "Db", "D", "Eb", "E", "F", "Fsharp", "G", "Ab", "A", "Bb", "B" }; return a; }

struct Chord { int r = 0; std::string f = "M", q = "M"; bool lock = false; };
struct Note  { int t = 0, d = 1, n = 60, v = 100; };

// What the audio thread plays. Parts: 0 chord, 1 bass, 2 melody, 3 kick, 4 snare, 5 hat
struct Ev { int len, note; float vel; int part; };
struct Pattern
{
    std::vector<std::vector<Ev>> byStep;
    int total = 64; float swing = 0; double bpm = 120;
    bool b808 = false, bell = false, melOn = true, entry = true, drums = true;
};

inline int mod12 (int a) { return ((a % 12) + 12) % 12; }

class Engine
{
public:
    int style = 0, key = 0, bars = 4, cx = 1, bpm = 140, den = 2;
    bool melOn = true, entry = true, drums = true;
    std::vector<Chord> chords;
    std::vector<Note> melody;

    Engine() { genChords(); genMelody(); }

    const Style& st() const { return styles()[(size_t) juce::jlimit (0, (int) styles().size() - 1, style)]; }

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
        bool lower = c.f == "m" || c.f[0] == 'o';
        if (lower) s = s.toLowerCase();
        if (c.f[0] == 'o') s += juce::String::fromUTF8 ("\xc2\xb0");
        return s;
    }

    // ---------- harmony ----------
    std::vector<int> pcs (const Chord& c) const
    {
        std::vector<int> out;
        for (int i : Q().at (c.q)) { int p = mod12 (root (c) + i); if (std::find (out.begin(), out.end(), p) == out.end()) out.push_back (p); }
        return out;
    }
    std::vector<int> voice (const Chord& c) const
    {
        int lo = st().lo, r = root (c);
        auto p = pcs (c);
        if (p.size() >= 5) p.erase (std::remove (p.begin(), p.end(), r), p.end());
        std::vector<int> ns;
        for (int x : p) ns.push_back (lo + mod12 (x - lo));
        std::sort (ns.begin(), ns.end());
        if (ns.size() >= 5) { ns[1] += 12; std::sort (ns.begin(), ns.end()); }
        return ns;
    }
    int bassNote (const Chord& c) const { int b = st().b808 ? 33 : 36; return b + mod12 (root (c) - b); }
    std::vector<int> kicks() const
    {
        std::vector<int> a;
        for (int i = 0; i < 16; ++i) if (st().k[(size_t) i] == 'x') a.push_back (i);
        if (a.empty() || a[0] != 0) a.insert (a.begin(), 0);
        return a;
    }

    // ---------- generation ----------
    std::vector<Chord> parse (const std::string& p) const
    {
        std::vector<Chord> out;
        auto toks = juce::StringArray::fromTokens (juce::String (p), " ", "");
        for (auto& t : toks)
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
        int c = juce::jlimit (1, 3, level);
        std::string q = FAM.at (f)[(size_t) c - 1];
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
    void genChords()
    {
        const auto& s = st();
        auto seq = parse (s.pools[(size_t) rng.nextInt ((int) s.pools.size())]);
        if (bars == 8)
        {
            auto s2 = parse (s.pools[(size_t) rng.nextInt ((int) s.pools.size())]);
            bool same = true;
            for (size_t i = 0; i < 4; ++i) same = same && s2[i].r == seq[i].r && s2[i].f == seq[i].f;
            if (same)
            {
                auto all = allChords();
                std::vector<Chord> opts;
                for (auto& c : all) if (c.r != seq[3].r) opts.push_back (c);
                if (! opts.empty()) s2[3] = opts[(size_t) rng.nextInt ((int) opts.size())];
            }
            seq.insert (seq.end(), s2.begin(), s2.end());
        }
        std::vector<Chord> out;
        for (size_t i = 0; i < seq.size(); ++i)
        {
            if (i < chords.size() && chords[i].lock) out.push_back (chords[i]);
            else { auto c = seq[i]; c.q = qual (c.f, cx); c.lock = false; out.push_back (c); }
        }
        chords = out;
    }
    void reroll (int i)
    {
        if (i < 0 || i >= (int) chords.size()) return;
        auto cur = chords[(size_t) i];
        std::vector<Chord> opts;
        for (auto& c : allChords()) if (c.r != cur.r || c.f != cur.f) opts.push_back (c);
        if (opts.empty()) return;
        auto c = opts[(size_t) rng.nextInt ((int) opts.size())];
        c.q = qual (c.f, cx); c.lock = cur.lock;
        chords[(size_t) i] = c;
    }
    void setColour (int level)
    {
        cx = level;
        for (auto& c : chords) if (! c.lock) c.q = qual (c.f, cx);
    }
    void setStyle (int s)
    {
        style = s; bpm = st().bpm; cx = st().cx;
        for (auto& c : chords) c.lock = false;
        genChords(); genMelody();
    }
    void setKey (int k)
    {
        int d = mod12 (k - key); if (d > 6) d -= 12;
        for (auto& m : melody) m.n += d;
        key = k;
    }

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
    void genMelody()
    {
        const auto& s = st();
        std::vector<int> sc;
        for (int i : s.scale) sc.push_back (mod12 (key + i));
        int ai = rng.nextInt ((int) s.mot.size()), bi = rng.nextInt ((int) s.mot.size());
        if (s.mot.size() > 1) while (bi == ai) bi = rng.nextInt ((int) s.mot.size());
        const Rh& A = s.mot[(size_t) ai]; const Rh& B = s.mot[(size_t) bi];
        int prev = (s.melLo + s.melHi) / 2, tonic = mod12 (key);
        std::vector<int> contour;
        std::vector<Note> res;
        for (size_t b = 0; b < chords.size(); ++b)
        {
            auto cp = pcs (chords[b]);
            int pos = (int) b % 4;
            Rh rr = dens (pos == 1 ? B : pos == 3 ? endR (A) : A);
            std::vector<int> pass;
            for (int p : sc)
            {
                bool inChord = std::find (cp.begin(), cp.end(), p) != cp.end();
                bool clash = std::find (cp.begin(), cp.end(), mod12 (p - 1)) != cp.end();
                if (inChord || ! clash) pass.push_back (p);
            }
            if (s.lush) for (int p : cp) if (std::find (pass.begin(), pass.end(), p) == pass.end()) pass.push_back (p);
            std::vector<int> dirs;
            for (size_t i = 0; i < rr.size(); ++i)
            {
                auto [o, l] = rr[i];
                bool strong = o % 4 == 0, fin = pos == 3 && i == rr.size() - 1;
                std::vector<int> al;
                if (fin)
                {
                    if (std::find (cp.begin(), cp.end(), tonic) != cp.end()) al = { tonic };
                    else al = { cp[0], cp.size() > 1 ? cp[1] : cp[0] };
                }
                else al = strong ? cp : pass;
                int dir = pos == 2 && i < contour.size() ? contour[i] : 0;
                int n = choose (prev, al, s.melLo, s.melHi, dir);
                dirs.push_back ((n > prev) - (n < prev));
                res.push_back ({ (int) b * 16 + o, l, n, strong ? 100 : 82 });
                prev = n;
            }
            if (pos == 0) contour = dirs;
        }
        melody = res;
    }

    // ---------- pattern for the audio thread ----------
    std::shared_ptr<Pattern> build() const
    {
        auto P = std::make_shared<Pattern>();
        const auto& s = st();
        P->total = (int) chords.size() * 16;
        P->byStep.assign ((size_t) P->total, {});
        P->swing = s.swing; P->bpm = bpm; P->b808 = s.b808; P->bell = s.bell;
        P->melOn = melOn; P->entry = entry; P->drums = drums;
        auto ks = kicks();
        for (size_t b = 0; b < chords.size(); ++b)
        {
            int base = (int) b * 16;
            auto v = voice (chords[b]);
            float vol = 0.2f / std::sqrt ((float) v.size());
            for (auto& [o, l] : s.rh) for (int n : v) P->byStep[(size_t) (base + o)].push_back ({ l, n, vol, 0 });
            for (size_t i = 0; i < ks.size(); ++i)
            {
                int nx = i + 1 < ks.size() ? ks[i + 1] : 16;
                P->byStep[(size_t) (base + ks[i])].push_back ({ nx - ks[i], bassNote (chords[b]), 1.0f, 1 });
            }
            for (int i = 0; i < 16; ++i)
            {
                if (s.k[(size_t) i] == 'x' && ! s.b808) P->byStep[(size_t) (base + i)].push_back ({ 1, 0, 1.0f, 3 });
                if (s.s[(size_t) i] == 'x') P->byStep[(size_t) (base + i)].push_back ({ 1, 0, 1.0f, 4 });
                if (s.h[(size_t) i] == 'x') P->byStep[(size_t) (base + i)].push_back ({ 1, 0, 1.0f, 5 });
            }
        }
        for (auto& m : melody)
            if (m.t >= 0 && m.t < P->total) P->byStep[(size_t) m.t].push_back ({ m.d, m.n, m.v / 100.0f, 2 });
        return P;
    }

    // ---------- MIDI export ----------
    std::vector<Note> chordNotes (int loops) const
    {
        std::vector<Note> o; int tot = (int) chords.size() * 16;
        for (int L = 0; L < loops; ++L)
            for (size_t b = 0; b < chords.size(); ++b)
                for (auto& [s, d] : st().rh)
                    for (int n : voice (chords[b])) o.push_back ({ L * tot + (int) b * 16 + s, d, n, 90 });
        return o;
    }
    std::vector<Note> bassNotes (int loops) const
    {
        std::vector<Note> o; int tot = (int) chords.size() * 16; auto ks = kicks();
        for (int L = 0; L < loops; ++L)
            for (size_t b = 0; b < chords.size(); ++b)
                for (size_t i = 0; i < ks.size(); ++i)
                    o.push_back ({ L * tot + (int) b * 16 + ks[i], (i + 1 < ks.size() ? ks[i + 1] : 16) - ks[i], bassNote (chords[b]), 100 });
        return o;
    }
    juce::MidiFile midi (const juce::String& kind) const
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
                s.addEvent (juce::MidiMessage::noteOn (ch, n.n, (juce::uint8) n.v), n.t * 120.0);
                s.addEvent (juce::MidiMessage::noteOff (ch, n.n), (n.t + n.d) * 120.0 - 1);
            }
            s.sort(); s.updateMatchedPairs();
            f.addTrack (s);
        };
        int L = melOn && entry ? 2 : 1, tot = (int) chords.size() * 16;
        if (kind == "chords") add (chordNotes (1), 1, "Chords");
        else if (kind == "bass") add (bassNotes (1), 2, "Bass");
        else if (kind == "melody") add (melody, 3, "Melody");
        else
        {
            add (chordNotes (L), 1, "Chords");
            add (bassNotes (L), 2, "Bass");
            if (melOn)
            {
                auto m = melody;
                for (auto& n : m) n.t += entry ? tot : 0;
                add (m, 3, "Melody");
            }
        }
        return f;
    }
    juce::String fileName (const juce::String& kind) const
    {
        return juce::String (st().id) + "-" + keyAscii()[(size_t) key] + (st().minor ? "min" : "maj") + "-" + juce::String (bpm) + "bpm-" + kind + ".mid";
    }
    bool writeMidi (const juce::String& kind, const juce::File& file) const
    {
        file.getParentDirectory().createDirectory();
        file.deleteFile();
        juce::FileOutputStream out (file);
        if (! out.openedOk()) return false;
        return midi (kind).writeTo (out, 1);
    }

    // ---------- save / load ----------
    juce::String toJSON() const
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("style", style); o->setProperty ("key", key); o->setProperty ("bars", bars);
        o->setProperty ("cx", cx); o->setProperty ("bpm", bpm); o->setProperty ("den", den);
        o->setProperty ("melOn", melOn); o->setProperty ("entry", entry); o->setProperty ("drums", drums);
        juce::Array<juce::var> ch, me;
        for (auto& c : chords)
        {
            auto* x = new juce::DynamicObject();
            x->setProperty ("r", c.r); x->setProperty ("f", juce::String (c.f)); x->setProperty ("q", juce::String (c.q)); x->setProperty ("lock", c.lock);
            ch.add (juce::var (x));
        }
        for (auto& m : melody) me.add (juce::Array<juce::var> { m.t, m.d, m.n, m.v });
        o->setProperty ("chords", ch); o->setProperty ("melody", me);
        return juce::JSON::toString (juce::var (o), true);
    }
    bool fromJSON (const juce::String& s)
    {
        auto v = juce::JSON::parse (s);
        if (! v.isObject()) return false;
        auto* ch = v["chords"].getArray();
        if (ch == nullptr || ch->isEmpty()) return false;
        style = juce::jlimit (0, (int) styles().size() - 1, (int) v["style"]);
        key = juce::jlimit (0, 11, (int) v["key"]);
        bars = (int) v["bars"] == 8 ? 8 : 4;
        cx = juce::jlimit (1, 3, (int) v["cx"]);
        bpm = juce::jlimit (50, 200, (int) v["bpm"]);
        den = juce::jlimit (1, 3, (int) v["den"]);
        melOn = (bool) v["melOn"]; entry = (bool) v["entry"]; drums = (bool) v["drums"];
        std::vector<Chord> cs;
        for (auto& c : *ch)
        {
            Chord x; x.r = mod12 ((int) c["r"]); x.f = c["f"].toString().toStdString(); x.q = c["q"].toString().toStdString(); x.lock = (bool) c["lock"];
            if (Q().count (x.q) == 0) x.q = "M";
            if (x.f.empty()) x.f = "M";
            cs.push_back (x);
        }
        chords = cs;
        melody.clear();
        if (auto* me = v["melody"].getArray())
            for (auto& m : *me)
                if (m.isArray() && m.size() == 4)
                    melody.push_back ({ (int) m[0], (int) m[1], juce::jlimit (0, 127, (int) m[2]), juce::jlimit (1, 127, (int) m[3]) });
        return true;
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
