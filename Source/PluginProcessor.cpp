#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "volume", 1 }, "Volume",
                                                        juce::NormalisableRange<float> (0.0f, 1.5f), 0.9f));
    return l;
}

ChordGenProcessor::ChordGenProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      params (*this, nullptr, "PARAMS", makeLayout())
{
    audQ.reserve (32);
    rebuild();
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
    if (i < 0 || i >= (int) engine.chords.size()) return;
    const auto& c = engine.chords[(size_t) i];
    auto v = engine.voice (c);
    int b = engine.bassNote (c);
    const juce::SpinLock::ScopedLockType sl (lock);
    for (int n : v) audQ.push_back ({ n, false });
    audQ.push_back ({ b, true });
}

void ChordGenProcessor::schedule (const oc::Pattern& P, double start, double end, double sps)
{
    const int tot = P.total;
    if (tot <= 0) return;
    for (long k = (long) std::floor (start) - 1; k <= (long) std::ceil (end); ++k)
    {
        if (k < 0) continue;
        int ls = (int) (k % tot), ib = ls % 16;
        double t = (double) k + ((ib & 1) ? P.swing : 0.0);
        if (t < start || t >= end) continue;
        int off = (int) ((t - start) / sps);
        int loop = (int) (k / tot);
        playLoop.store (loop);
        for (auto& e : P.byStep[(size_t) ls])
        {
            long dur = (long) (e.len / sps);
            switch (e.part)
            {
                case 0: synth.trigger (P.b808 ? oc::VT::Pad808 : oc::VT::Pad, e.note, e.vel, off, (long) (dur * 0.97)); break;
                case 1: if (P.drums) synth.trigger (P.b808 ? oc::VT::B808 : oc::VT::BTri, e.note, 1.0f, off, dur); break;
                case 2:
                    if (P.melOn && ! (P.entry && loop == 0))
                        synth.trigger (P.bell ? oc::VT::Bell : oc::VT::Keys, e.note, e.vel, off, (long) (dur * 0.95));
                    break;
                case 3: if (P.drums) synth.trigger (oc::VT::Kick, 0, 1, off, 1); break;
                case 4: if (P.drums) synth.trigger (oc::VT::Snare, 0, 1, off, 1); break;
                case 5: if (P.drums) synth.trigger (oc::VT::Hat, 0, 1, off, 1); break;
                default: break;
            }
        }
    }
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
                float vol = 0.2f / std::sqrt ((float) std::max<size_t> (1, audQ.size() - 1));
                for (auto& a : audQ)
                    synth.trigger (a.bass ? (cur->b808 ? oc::VT::B808 : oc::VT::BTri) : (cur->b808 ? oc::VT::Pad808 : oc::VT::Pad),
                                   a.note, a.bass ? 1.0f : vol, 0, d);
                audQ.clear();
            }
        }
    }

    // Incoming MIDI notes play the chord sound, so you can jam on a keyboard too.
    for (const auto meta : midi)
    {
        auto m = meta.getMessage();
        if (m.isNoteOn() && cur)
            synth.trigger (cur->b808 ? oc::VT::Pad808 : oc::VT::Pad, m.getNoteNumber(), 0.12f * m.getFloatVelocity(), meta.samplePosition, (long) (sr * 0.8));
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

    if (run && cur) { schedule (*cur, start, start + n * sps, sps); playStep.store (start); }
    else playStep.store (-1.0);
    if (wasRunning && ! run) synth.allOff();
    wasRunning = run;

    synth.render (buffer, n, params.getRawParameterValue ("volume")->load());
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
    rebuild();
    ++stateVersion;
}

juce::AudioProcessorEditor* ChordGenProcessor::createEditor() { return new ChordGenEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChordGenProcessor(); }
