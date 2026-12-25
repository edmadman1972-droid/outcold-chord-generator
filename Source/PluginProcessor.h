#pragma once
#include <JuceHeader.h>
#include "Core.h"
#include "Synth.h"
#include "OutColdLink.h"

class ChordGenProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    ChordGenProcessor();
    ~ChordGenProcessor() override { stopTimer(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Message thread only
    oc::Engine engine;
    void rebuild();
    void audition (int chordIndex);
    juce::AudioProcessorValueTreeState params;

    // Shared with the editor for the playhead
    std::atomic<double> playStep { -1.0 };
    std::atomic<int> playLoop { 0 };
    std::atomic<bool> preview { false };
    std::atomic<bool> hostPlaying { false };
    std::atomic<int> stateVersion { 0 };
    std::atomic<juce::uint64> held[2] { { 0 }, { 0 } }; // MIDI notes held on a keyboard (for the chord detector)
    std::vector<int> heldNotes() const;
    void auditionNotes (const std::vector<int>& notes, int bass);

    // LINK: shares the key and chords with 808 Knock and the Hi-Hat Machine
    outcoldlink::Link link { outcoldlink::Chords };

private:
    void timerCallback() override;
    juce::SpinLock lock;
    std::shared_ptr<oc::Pattern> pending, cur;
    struct Aud { int note; bool bass; };
    std::vector<Aud> audQ;

    oc::Synth synth;
    double sr = 44100, previewPos = 0;
    bool wasPreview = false, wasRunning = false;

    oc::Player player;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordGenProcessor)
};
