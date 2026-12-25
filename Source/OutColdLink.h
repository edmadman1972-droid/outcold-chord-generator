#pragma once
// OutCold Link - lets the OutCold plugins in a song share the key, the chords and the kick.
// The same file is used in 808 Knock, Chord Generator and Hi-Hat Machine: keep the copies identical.
//
// It is a small file in memory that every plugin can see (Application Support/OutCold/link-v1).
//   * Change the key in any plugin and the others follow.
//   * When a song loads, the Chord Generator's key wins, then 808 Knock's, then the Hi-Hat Machine's.
//   * A plugin you have just added takes the key that is already in use.
#include <juce_core/juce_core.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace outcoldlink
{
enum Kind { Chords = 1, Knock808 = 2, HiHats = 3 };        // lower number leads
enum Quality { MajorChord = 0, MinorChord = 1, DimChord = 2 };
struct ChordRoot { int semitone = 0, quality = MajorChord; };  // semitone above the song's key

class Link
{
public:
    explicit Link (Kind k, juce::File file = {}) : kind (k)
    {
        static_assert (std::atomic<juce::uint32>::is_always_lock_free, "the shared memory needs lock-free atomics");
        if (file == juce::File())
        {
            auto dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
           #if JUCE_MAC
            dir = dir.getChildFile ("Application Support");
           #endif
            file = dir.getChildFile ("OutCold").getChildFile ("link-v1");
        }
        file.getParentDirectory().createDirectory();
        if (file.getSize() < size) { juce::FileOutputStream o (file); if (o.openedOk()) { o.setPosition (0); const std::vector<char> z ((size_t) size, 0); o.write (z.data(), z.size()); } }
        map = std::make_unique<juce::MemoryMappedFile> (file, juce::MemoryMappedFile::readWrite);
        if (map->getData() != nullptr && map->getSize() >= sizeof (Shared)) mem = static_cast<Shared*> (map->getData());
        id = (juce::uint32) juce::Random::getSystemRandom().nextInt() | 1u;
    }
    ~Link() { leave(); }

    // Call after the song's saved settings were loaded into the plugin (any thread).
    void songLoaded() { restored.store (true); }

    struct News { int key = -1, minor = -1; };   // -1 = nothing to change

    // Call about 10 times a second on the message thread with the plugin's own key (0 = C, -1 = none)
    // and minor (1/0, or -1 when it doesn't know). Returns what the plugin should change to.
    News tick (bool on, int key, int minor)
    {
        News n;
        if (mem == nullptr) return n;
        if (! on) { leave(); joined = false; wait = 0; return n; }
        beat();

        if (restored.exchange (false)) { joined = false; fromSong = true; wait = 3; }
        if (! joined)
        {
            if (wait > 0) { --wait; return n; }
            joined = true;
            int leader = 99;
            for (auto& m : mem->members) if (alive (m) && m.id.load() != id) leader = juce::jmin (leader, (int) m.kind.load());
            const bool follow = leader < 99 && mem->hasKey.load() != 0 && (! fromSong || leader < (int) kind);
            fromSong = false;
            if (follow) { adopt (n, key, minor); return n; }
            publish (key, minor);
            return n;
        }
        if (mem->seq.load() != seen) { adopt (n, key, minor); return n; }
        if (key != lastKey || minor != lastMinor) publish (key, minor);
        return n;
    }

    // ---- chords: written by the Chord Generator, read by 808 Knock ----
    void setChords (const std::vector<ChordRoot>& c)
    {
        if (mem == nullptr) return;
        const int n = juce::jmin ((int) c.size(), 16);
        bool same = (int) mem->chordCount.load() == n;
        for (int i = 0; i < n; ++i) same = same && mem->chords[(size_t) i].load() == pack (c[(size_t) i]);
        if (same) return;
        mem->chordSeq.fetch_add (1);  // odd while it is being written
        for (int i = 0; i < n; ++i) mem->chords[(size_t) i].store (pack (c[(size_t) i]));
        mem->chordCount.store ((juce::uint32) n);
        mem->chordSeq.fetch_add (1);
    }
    std::vector<ChordRoot> chords() const   // empty when no Chord Generator is linked
    {
        std::vector<ChordRoot> out;
        if (mem == nullptr || ! others (Chords)) return out;
        const auto s = mem->chordSeq.load();
        const int n = juce::jmin (16, (int) mem->chordCount.load());
        for (int i = 0; i < n; ++i) { const auto v = mem->chords[(size_t) i].load(); out.push_back ({ (int) (v & 0xff) % 12, (int) ((v >> 8) & 3) }); }
        if ((s & 1) != 0 || mem->chordSeq.load() != s) out.clear();
        return out;
    }

    // ---- kick: safe on the audio thread ----
    void kickPlayed() noexcept { if (mem != nullptr) mem->kicks.fetch_add (1, std::memory_order_relaxed); }
    juce::uint32 kickCount() const noexcept { return mem != nullptr ? mem->kicks.load (std::memory_order_relaxed) : 0; }

    bool others (Kind k) const
    {
        if (mem != nullptr) for (auto& m : mem->members) if (alive (m) && m.id.load() != id && (int) m.kind.load() == (int) k) return true;
        return false;
    }

private:
    using A = std::atomic<juce::uint32>;
    struct Member { A id, kind, beat; };
    struct Shared { A seq, hasKey, key, minor; A chordSeq, chordCount; std::array<A, 16> chords; A kicks; std::array<Member, 32> members; };
    static constexpr int size = 4096;
    static_assert (sizeof (Shared) <= (size_t) size, "");

    static juce::uint32 pack (ChordRoot c) { return (juce::uint32) (((c.semitone % 12) + 12) % 12) | ((juce::uint32) c.quality << 8); }
    static juce::uint32 now() { return (juce::uint32) (juce::Time::currentTimeMillis() / 100); } // tenths of a second
    static bool alive (const Member& m) { return m.id.load() != 0 && now() - m.beat.load() < 20; }

    void beat()
    {
        if (slot >= 0 && mem->members[(size_t) slot].id.load() == id) { mem->members[(size_t) slot].beat.store (now()); return; }
        for (int i = 0; i < (int) mem->members.size(); ++i)
        {
            auto& m = mem->members[(size_t) i];
            auto old = m.id.load();
            if (alive (m) || ! m.id.compare_exchange_strong (old, id)) continue;
            m.kind.store ((juce::uint32) kind); m.beat.store (now()); slot = i; return;
        }
    }
    void leave() { if (mem != nullptr && slot >= 0) { auto me = id; mem->members[(size_t) slot].id.compare_exchange_strong (me, 0u); slot = -1; } }

    void adopt (News& n, int key, int minor)
    {
        seen = mem->seq.load();
        const int k = (int) (mem->key.load() % 12), m = (int) mem->minor.load() - 1;
        if (k != key) n.key = k;
        if (minor >= 0 && m >= 0 && m != minor) n.minor = m;
        lastKey = k; lastMinor = n.minor >= 0 ? n.minor : minor;
        // The Chord Generator's style decides major or minor, so it answers back with its own
        if (kind == Chords && n.minor >= 0) { n.minor = -1; publish (k, minor); }
    }
    void publish (int key, int minor)
    {
        lastKey = key; lastMinor = minor; seen = mem->seq.load();
        if (key < 0) return;
        mem->key.store ((juce::uint32) key);
        if (minor >= 0) mem->minor.store ((juce::uint32) minor + 1);
        mem->hasKey.store (1);
        seen = mem->seq.fetch_add (1) + 1;
    }

    const Kind kind; juce::uint32 id = 0, seen = 0;
    std::unique_ptr<juce::MemoryMappedFile> map; Shared* mem = nullptr;
    std::atomic<bool> restored { false };
    bool joined = false, fromSong = false; int wait = 3, slot = -1, lastKey = -2, lastMinor = -2;

    JUCE_DECLARE_NON_COPYABLE (Link)
};
} // namespace outcoldlink
