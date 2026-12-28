#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Theory/MusicData.h"
#include "Theory/PatternGenerator.h"
#include "Midi/MidiExporter.h"
#include "Midi/AudioExporter.h"
#include "DSP/LoFiSynthEngine.h"
#include <atomic>
#include <memory>

class TapeChordAudioProcessor : public juce::AudioProcessor {
public:
    TapeChordAudioProcessor();
    ~TapeChordAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }

    int getNumPrograms() override { return tapechord::kNumKits; }
    int getCurrentProgram() override { return currentKitIndex_.load(); }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // UI Actions (called from Message Thread)
    void applyBeatKit(int kitIndex, bool notifyHost = true);
    void generateAll(bool respectLocks = true);
    void regenerateChords(bool respectLocks = true);
    void regenerateGuitar();
    void regenerateBass();
    void regenerateDrums();
    void swapSingleChord(int barIndex);
    void toggleChordLock(int barIndex);
    void toggleDrumCell(int lane, int step);
    void auditionChord(int barIndex);
    void auditionDrum(int lane);

    juce::File exportMidiForDrag(tapechord::ExportTarget target);
    juce::File exportAudioForDrag(tapechord::AudioExportTarget target);

    std::shared_ptr<const tapechord::FullPattern> getPatternSnapshot() const;
    int getCurrentPlayBar() const { return currentBar_.load(); }
    int getCurrentPlayStep16() const { return currentStep16_.load(); }
    bool isPlayingNow() const { return isPlayingNow_.load(); }
    double getCurrentBpm() const { return currentBpm_.load(); }
    uint64_t getPatternRevision() const { return patternRevision_.load(); }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    tapechord::PatternConfig readPatternConfig() const;
    tapechord::SynthParams readSynthParams(double bpm, bool playing) const;
    void commitPattern(tapechord::FullPattern pat);
    void scheduleStepEvents(
        const tapechord::FullPattern& pat,
        const tapechord::PatternConfig& cfg,
        const tapechord::SynthParams& sp,
        int globalStep,
        int sampleOffsetInBlock,
        double bpm,
        juce::MidiBuffer& outMidi,
        bool sendMidiOut);

    struct PendingAudition {
        bool isChord = false;
        int index = 0;
    };

    mutable juce::SpinLock patternLock_;
    std::shared_ptr<const tapechord::FullPattern> activePattern_;
    tapechord::FullPattern editablePattern_;
    tapechord::PatternGenerator generator_;
    tapechord::LoFiSynthEngine synth_;

    juce::SpinLock auditionLock_;
    std::vector<PendingAudition> pendingAuditions_;

    std::atomic<int> currentKitIndex_{ 0 };
    std::atomic<int> currentBar_{ -1 };
    std::atomic<int> currentStep16_{ -1 };
    std::atomic<bool> isPlayingNow_{ false };
    std::atomic<double> currentBpm_{ 84.0 };
    std::atomic<uint64_t> patternRevision_{ 1 };

    double sampleRate_ = 48000.0;
    double internalStepPos_ = 0.0;
    int lastScheduledStep_ = -1;
    bool wasPlaying_ = false;

    struct ActiveMidiNote {
        int channel;
        int note;
        double remainingSamples;
    };
    std::vector<ActiveMidiNote> activeMidiOutNotes_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeChordAudioProcessor)
};
