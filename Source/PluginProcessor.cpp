#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, "Volume",
                                                        juce::NormalisableRange<float> (0.0f, 1.5f), 0.9f));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "link", 1 }, "Link OutCold Plugins", true));
    return l;
}

ChordGenProcessor::ChordGenProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "PARAMS", makeLayout())
{
    audQ.reserve (32);
    rebuild();
    startTimerHz (10);
}

void ChordGenProcessor::timerCallback()
{
    const bool on = params.getRawParameterValue ("link")->load() > 0.5f;
    const auto news = link.tick (on, engine.key, engine.st().minor ? 1 : 0);
    if (news.key >= 0) { engine.setKey (news.key); rebuild(); ++stateVersion; } // major or minor comes from the style, so it stays
    if (! on) return;
    std::vector<outcoldlink::ChordRoot> c;
    for (auto& ch : engine.S().chords)
        c.push_back ({ oc::mod12 (ch.r), ch.f == "m" ? outcoldlink::MinorChord : ch.f[0] == 'o' ? outcoldlink::DimChord : outcoldlink::MajorChord });
    link.setChords (c);
}

bool ChordGenProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void ChordGenProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    synth.prepare (sampleRate);
}

void ChordGenProcessor::rebuild()
{
    auto p = engine.build();
    const juce::SpinLock::ScopedLockType sl (lock);
    pending = std::move (p);
}

void ChordGenProcessor::audition (int i)
{
    auto& cs = engine.chords();
    if (i < 0 || i >= (int) cs.size()) return;
    auditionNotes (engine.voice (cs[(size_t) i]), engine.bassNote (cs[(size_t) i]));
}

void ChordGenProcessor::auditionNotes (const std::vector<int>& notes, int bass)
{
    const juce::SpinLock::ScopedLockType sl (lock);
    for (int n : notes) audQ.push_back ({ n, false });
    if (bass >= 0) audQ.push_back ({ bass, true });
}

std::vector<int> ChordGenProcessor::heldNotes() const
{
    std::vector<int> out;
    for (int w = 0; w < 2; ++w)
    {
        auto bits = held[w].load();
        for (int b = 0; b < 64; ++b) if (bits & (juce::uint64 (1) << b)) out.push_back (w * 64 + b);
    }
    return out;
}

void ChordGenProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();

    {
        const juce::SpinLock::ScopedTryLockType tl (lock);
        if (tl.isLocked())
        {
            if (pending) { cur = std::move (pending); pending.reset(); }
            if (! audQ.empty() && cur)
            {
                long d = (long) (sr * 1.3);
                size_t chordNotes = 0;
                for (auto& a : audQ) if (! a.bass) ++chordNotes;
                float vol = 0.2f / std::sqrt ((float) std::max<size_t> (1, chordNotes));
                for (auto& a : audQ)
                {
                    if (a.bass) synth.trigger (cur->b808 ? oc::VT::B808 : oc::VT::BTri, a.note, 1.0f, 0, d);
                    else synth.trigger (oc::chordVT (cur->chordSnd), a.note, vol, 0, d);
                }
                audQ.clear();
            }
        }
    }

    // Incoming MIDI: notes play the chord sound and feed the chord detector.
    for (const auto meta : midi)
    {
        auto m = meta.getMessage();
        int nn = m.getNoteNumber();
        auto bit = juce::uint64 (1) << (nn % 64);
        if (m.isNoteOn())
        {
            held[nn / 64].fetch_or (bit);
            if (cur) synth.trigger (oc::chordVT (cur->chordSnd), nn, 0.12f * m.getFloatVelocity(), meta.samplePosition, (long) (sr * 0.8));
        }
        else if (m.isNoteOff()) held[nn / 64].fetch_and (~bit);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) { held[0] = 0; held[1] = 0; }
    }
    midi.clear();

    double bpm = cur ? cur->bpm : 120.0, ppq = 0;
    bool host = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            host = pos->getIsPlaying();
            if (auto p = pos->getPpqPosition()) ppq = *p;
        }
    hostPlaying.store (host);

    const double sps = bpm / 60.0 * 4.0 / sr; // 16th steps per sample
    bool run = false; double start = 0;
    if (host) { start = ppq * 4.0; run = true; }
    else if (preview.load())
    {
        if (! wasPreview) previewPos = 0;
        start = previewPos; previewPos += n * sps; run = true;
    }
    wasPreview = preview.load() && ! host;

    if (run && cur)
    {
        player.schedule (synth, *cur, start, start + n * sps, sps, sr);
        playLoop.store (player.lastLoop);
        playStep.store (start);
    }
    else playStep.store (-1.0);
    if (wasRunning && ! run) synth.allOff();
    wasRunning = run;

    synth.render (buffer, 0, n, params.getRawParameterValue ("volume")->load());
}

void ChordGenProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = params.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    xml->setAttribute ("engine", engine.toJSON());
    copyXmlToBinary (*xml, destData);
}

void ChordGenProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr) return;
    if (xml->hasTagName (params.state.getType())) params.replaceState (juce::ValueTree::fromXml (*xml));
    engine.fromJSON (xml->getStringAttribute ("engine"));
    link.songLoaded();
    rebuild();
    ++stateVersion;
}

juce::AudioProcessorEditor* ChordGenProcessor::createEditor() { return new ChordGenEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChordGenProcessor(); }
