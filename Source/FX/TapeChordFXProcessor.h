#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "../Theory/MusicData.h"
#include "../DSP/TapeFxChain.h"
#include <array>
#include <atomic>

namespace tapechord_fx {

struct FxPreset {
    const char* name;
    float mix, outVol;
    int atmosA, atmosB;
    float atmosVol, atmosAVal, atmosBVal, atmosTone;
    float wow, drive, lp, hp, crush, chorus, trem, space, delay, duck;
};

inline constexpr int kNumFxPresets = 10;
inline const std::array<FxPreset, kNumFxPresets> kFxPresets = {{
    { "Warm Rhodes Tape",      1.00f, 0.92f, tapechord::ATMOS_VINYL,  tapechord::ATMOS_OFF,   0.32f, 0.55f, 0.00f, 0.78f, 0.22f, 0.14f, 0.78f, 0.03f, 0.00f, 0.30f, 0.20f, 0.36f, 0.18f, 0.00f },
    { "Bossa Sunset",          1.00f, 0.92f, tapechord::ATMOS_OCEAN,  tapechord::ATMOS_VINYL, 0.42f, 0.55f, 0.40f, 0.80f, 0.18f, 0.08f, 0.82f, 0.03f, 0.00f, 0.24f, 0.16f, 0.40f, 0.20f, 0.12f },
    { "Dusty 90s Cassette",    1.00f, 0.90f, tapechord::ATMOS_VINYL,  tapechord::ATMOS_RAIN,  0.46f, 0.65f, 0.35f, 0.65f, 0.44f, 0.24f, 0.56f, 0.08f, 0.14f, 0.26f, 0.08f, 0.34f, 0.22f, 0.18f },
    { "SP-404 Crunchy Sampler",1.00f, 0.90f, tapechord::ATMOS_VINYL,  tapechord::ATMOS_OFF,   0.38f, 0.70f, 0.00f, 0.68f, 0.26f, 0.32f, 0.54f, 0.06f, 0.36f, 0.10f, 0.00f, 0.26f, 0.14f, 0.38f },
    { "Rainy Tokyo Cafe",      1.00f, 0.92f, tapechord::ATMOS_RAIN,   tapechord::ATMOS_CAFE,  0.52f, 0.62f, 0.45f, 0.74f, 0.20f, 0.10f, 0.70f, 0.04f, 0.00f, 0.22f, 0.10f, 0.46f, 0.24f, 0.10f },
    { "Dreamy Plate Cloud",    1.00f, 0.92f, tapechord::ATMOS_FOREST, tapechord::ATMOS_RIVER, 0.44f, 0.52f, 0.48f, 0.82f, 0.28f, 0.06f, 0.74f, 0.03f, 0.00f, 0.46f, 0.22f, 0.76f, 0.42f, 0.00f },
    { "Vintage Radio Cut",     1.00f, 0.94f, tapechord::ATMOS_VINYL,  tapechord::ATMOS_FIRE,  0.40f, 0.60f, 0.32f, 0.58f, 0.30f, 0.28f, 0.42f, 0.38f, 0.16f, 0.12f, 0.00f, 0.24f, 0.18f, 0.00f },
    { "J Dilla Sidechain Pump",1.00f, 0.92f, tapechord::ATMOS_VINYL,  tapechord::ATMOS_OFF,   0.35f, 0.55f, 0.00f, 0.72f, 0.28f, 0.18f, 0.66f, 0.05f, 0.08f, 0.20f, 0.12f, 0.32f, 0.20f, 0.64f },
    { "Clean Analog Tape Glue",1.00f, 0.94f, tapechord::ATMOS_OFF,    tapechord::ATMOS_OFF,   0.00f, 0.00f, 0.00f, 0.82f, 0.10f, 0.12f, 0.92f, 0.02f, 0.00f, 0.12f, 0.00f, 0.18f, 0.00f, 0.00f },
    { "Init / Clean",          1.00f, 1.00f, tapechord::ATMOS_OFF,    tapechord::ATMOS_OFF,   0.00f, 0.50f, 0.40f, 0.80f, 0.00f, 0.00f, 1.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }
}};

} // namespace tapechord_fx

class TapeChordFXProcessor : public juce::AudioProcessor {
public:
    TapeChordFXProcessor();
    ~TapeChordFXProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return tapechord_fx::kNumFxPresets; }
    int getCurrentProgram() override { return currentPreset_.load(); }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void applyPreset(int index, bool notifyHost = true);
    bool isTransportPlayingNow() const { return isPlayingNow_.load(); }
    double getCurrentBpm() const { return currentBpm_.load(); }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    tapechord::TapeFxChain fx_;
    juce::AudioBuffer<float> dryCopy_;
    std::atomic<int> currentPreset_{ 0 };
    std::atomic<bool> isPlayingNow_{ false };
    std::atomic<double> currentBpm_{ 84.0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeChordFXProcessor)
};
