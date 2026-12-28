#pragma once

#include "../Theory/MusicData.h"
#include "SampleLibrary.h"
#include "TapeFxChain.h"
#include "BinaryData.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace tapechord {

struct SynthParams {
    float masterVol = 0.88f;
    float keysVol = 0.78f, guitarVol = 0.74f, bassVol = 0.80f, drumsVol = 0.84f, atmosVol = 0.52f;
    bool muteKeys = false, muteGuitar = false, muteBass = false, muteDrums = false, muteAtmos = false;
    int keysPreset = 0, guitarPreset = 0, bassPreset = 0, drumStyle = 0;
    int atmosSlotA = ATMOS_OCEAN, atmosSlotB = ATMOS_VINYL;
    float atmosLevelA = 0.55f, atmosLevelB = 0.48f, atmosTone = 0.78f;
    bool atmosFollowPlay = true;
    float fxWow = 0.18f, fxDrive = 0.08f, fxLp = 0.78f, fxHp = 0.03f;
    float fxCrush = 0.00f, fxChorus = 0.24f, fxTrem = 0.16f;
    float fxSpace = 0.36f, fxDelay = 0.18f, fxDuck = 0.16f;
    double bpm = 84.0;
    bool isTransportPlaying = false;
};

// Shared immutable studio sample bank (loaded once per process -> instant DAW instantiation & zero duplicate RAM!)
struct SharedStudioLibrary {
    // Dense 48kHz multi-velocity Keys banks
    std::vector<DecodedSample> rhodes, wurli, piano, pianet, kalimba, harp;
    // Dense 48kHz multi-velocity + round-robin Guitar banks
    std::vector<DecodedSample> gtrAcoustic, gtrElectric;
    // Dense 48kHz round-robin Bass banks
    std::vector<DecodedSample> bassUpright, bassElectric;
    // 4 Dedicated Studio Drum Kits (0=bossa, 1=lofi, 2=rusty, 3=studio) x 12 lanes x 2 vel x 2 RR
    std::array<std::array<std::array<std::array<DecodedSample, 2>, 2>, kNumDrumLanes>, 4> drumKits;
    bool hdLoaded = false;

    static const SharedStudioLibrary& get() {
        static SharedStudioLibrary instance;
        return instance;
    }

private:
    SharedStudioLibrary() {
        auto libDir = SampleLibraryHelper::findLibraryDir();
        if (libDir.isDirectory()) {
            rhodes      = SampleLibraryHelper::loadKeyBank(libDir.getChildFile("Keys/rhodes"));
            wurli       = SampleLibraryHelper::loadKeyBank(libDir.getChildFile("Keys/wurli"));
            piano       = SampleLibraryHelper::loadKeyBank(libDir.getChildFile("Keys/piano"));
            pianet      = SampleLibraryHelper::loadKeyBank(libDir.getChildFile("Keys/pianet"));
            kalimba     = SampleLibraryHelper::loadKeyBank(libDir.getChildFile("Keys/kalimba"));
            harp        = SampleLibraryHelper::loadKeyBank(libDir.getChildFile("Keys/harp"));
            gtrAcoustic = SampleLibraryHelper::loadKeyBank(libDir.getChildFile("Guitars/acoustic"));
            gtrElectric = SampleLibraryHelper::loadKeyBank(libDir.getChildFile("Guitars/electric"));
            bassUpright = SampleLibraryHelper::loadKeyBank(libDir.getChildFile("Bass/upright"));
            bassElectric= SampleLibraryHelper::loadKeyBank(libDir.getChildFile("Bass/electric"));

            const char* kitNames[4] = { "bossa", "lofi", "rusty", "studio" };
            for (int k = 0; k < 4; ++k) {
                auto kDir = libDir.getChildFile("Drums").getChildFile(kitNames[k]);
                for (int l = 0; l < kNumDrumLanes; ++l) {
                    for (int v = 0; v < 2; ++v) {
                        for (int r = 0; r < 2; ++r) {
                            auto fn = juce::String::formatted("l%02d_v%d_r%d.ogg", l, v, r);
                            auto ds = SampleLibraryHelper::decodeAudioFile(kDir.getChildFile(fn));
                            if (ds.valid())
                                drumKits[static_cast<size_t>(k)][static_cast<size_t>(l)][static_cast<size_t>(v)][static_cast<size_t>(r)] = std::move(ds);
                        }
                    }
                }
            }
            hdLoaded = !rhodes.empty() && !gtrAcoustic.empty();
        }

        // Graceful fallback to embedded BinaryData if external Library wasn't found
        auto addEmb = [](std::vector<DecodedSample>& dst, const void* d, int sz, int midi) {
            auto s = SampleLibraryHelper::decodeOggMemory(d, sz, midi);
            if (s.valid()) dst.push_back(std::move(s));
        };
        if (rhodes.empty()) {
            addEmb(rhodes, TapeChordAudio::rhodes_45_ogg, TapeChordAudio::rhodes_45_oggSize, 45);
            addEmb(rhodes, TapeChordAudio::rhodes_55_ogg, TapeChordAudio::rhodes_55_oggSize, 55);
            addEmb(rhodes, TapeChordAudio::rhodes_62_ogg, TapeChordAudio::rhodes_62_oggSize, 62);
            addEmb(rhodes, TapeChordAudio::rhodes_71_ogg, TapeChordAudio::rhodes_71_oggSize, 71);
        }
        if (wurli.empty()) wurli = rhodes;
        if (pianet.empty()) pianet = rhodes;
        if (piano.empty()) {
            addEmb(piano, TapeChordAudio::piano_48_ogg, TapeChordAudio::piano_48_oggSize, 48);
            addEmb(piano, TapeChordAudio::piano_57_ogg, TapeChordAudio::piano_57_oggSize, 57);
            addEmb(piano, TapeChordAudio::piano_60_ogg, TapeChordAudio::piano_60_oggSize, 60);
            addEmb(piano, TapeChordAudio::piano_69_ogg, TapeChordAudio::piano_69_oggSize, 69);
        }
        if (kalimba.empty()) {
            addEmb(kalimba, TapeChordAudio::kalimba_47_ogg, TapeChordAudio::kalimba_47_oggSize, 47);
            addEmb(kalimba, TapeChordAudio::kalimba_54_ogg, TapeChordAudio::kalimba_54_oggSize, 54);
            addEmb(kalimba, TapeChordAudio::kalimba_61_ogg, TapeChordAudio::kalimba_61_oggSize, 61);
            addEmb(kalimba, TapeChordAudio::kalimba_69_ogg, TapeChordAudio::kalimba_69_oggSize, 69);
        }
        if (harp.empty()) {
            addEmb(harp, TapeChordAudio::harp_48_ogg, TapeChordAudio::harp_48_oggSize, 48);
            addEmb(harp, TapeChordAudio::harp_58_ogg, TapeChordAudio::harp_58_oggSize, 58);
            addEmb(harp, TapeChordAudio::harp_60_ogg, TapeChordAudio::harp_60_oggSize, 60);
            addEmb(harp, TapeChordAudio::harp_70_ogg, TapeChordAudio::harp_70_oggSize, 70);
        }
        if (gtrElectric.empty()) {
            addEmb(gtrElectric, TapeChordAudio::gtr_52_ogg, TapeChordAudio::gtr_52_oggSize, 52);
            addEmb(gtrElectric, TapeChordAudio::gtr_57_ogg, TapeChordAudio::gtr_57_oggSize, 57);
            addEmb(gtrElectric, TapeChordAudio::gtr_62_ogg, TapeChordAudio::gtr_62_oggSize, 62);
            addEmb(gtrElectric, TapeChordAudio::gtr_67_ogg, TapeChordAudio::gtr_67_oggSize, 67);
        }
        if (gtrAcoustic.empty()) gtrAcoustic = gtrElectric;
        if (bassUpright.empty()) {
            addEmb(bassUpright, TapeChordAudio::bass_39_ogg, TapeChordAudio::bass_39_oggSize, 39);
            addEmb(bassUpright, TapeChordAudio::bass_43_ogg, TapeChordAudio::bass_43_oggSize, 43);
            addEmb(bassUpright, TapeChordAudio::bass_46_ogg, TapeChordAudio::bass_46_oggSize, 46);
            addEmb(bassUpright, TapeChordAudio::bass_50_ogg, TapeChordAudio::bass_50_oggSize, 50);
        }
        if (bassElectric.empty()) bassElectric = bassUpright;

        // Fill any missing drum kit slot with embedded drum fallback
        const std::array<std::pair<const void*, int>, kNumDrumLanes> embDrums = {{
            { TapeChordAudio::drum_kick_ogg,   TapeChordAudio::drum_kick_oggSize },
            { TapeChordAudio::drum_snare_ogg,  TapeChordAudio::drum_snare_oggSize },
            { TapeChordAudio::drum_rim_ogg,    TapeChordAudio::drum_rim_oggSize },
            { TapeChordAudio::drum_chh_ogg,    TapeChordAudio::drum_chh_oggSize },
            { TapeChordAudio::drum_ohh_ogg,    TapeChordAudio::drum_ohh_oggSize },
            { TapeChordAudio::drum_shaker_ogg, TapeChordAudio::drum_shaker_oggSize },
            { TapeChordAudio::drum_bongo_ogg,  TapeChordAudio::drum_bongo_oggSize },
            { TapeChordAudio::drum_brush_ogg,  TapeChordAudio::drum_brush_oggSize },
            { TapeChordAudio::drum_snap_ogg,   TapeChordAudio::drum_snap_oggSize },
            { TapeChordAudio::drum_wood_ogg,   TapeChordAudio::drum_wood_oggSize },
            { TapeChordAudio::drum_paper_ogg,  TapeChordAudio::drum_paper_oggSize },
            { TapeChordAudio::drum_click_ogg,  TapeChordAudio::drum_click_oggSize }
        }};
        for (int k = 0; k < 4; ++k) {
            for (int l = 0; l < kNumDrumLanes; ++l) {
                for (int v = 0; v < 2; ++v) {
                    for (int r = 0; r < 2; ++r) {
                        auto& slot = drumKits[static_cast<size_t>(k)][static_cast<size_t>(l)][static_cast<size_t>(v)][static_cast<size_t>(r)];
                        if (!slot.valid())
                            slot = SampleLibraryHelper::decodeOggMemory(embDrums[static_cast<size_t>(l)].first,
                                                                        embDrums[static_cast<size_t>(l)].second);
                    }
                }
            }
        }
    }
};

class LoFiSynthEngine {
public:
    void prepare(double sampleRate, int maxBlockSize) {
        sr_ = std::max(22050.0, sampleRate);
        invSr_ = 1.0f / static_cast<float>(sr_);
        lib_ = &SharedStudioLibrary::get();
        fx_.prepare(sr_, maxBlockSize);

        // Warm Jazz Guitar Amp/Cabinet Filters (turns clean electric into rich Fender Twin / JC-120 warmth!)
        juce::dsp::ProcessSpec spec{ sr_, static_cast<juce::uint32>(std::max(64, maxBlockSize)), 2 };
        gtrCabLp_.prepare(spec);
        gtrCabLp_.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        gtrCabLp_.setCutoffFrequency(3900.0f);
        gtrCabLp_.setResonance(0.78f);

        gtrCabHp_.prepare(spec);
        gtrCabHp_.setType(juce::dsp::StateVariableTPTFilterType::highpass);
        gtrCabHp_.setCutoffFrequency(110.0f);
        gtrCabHp_.setResonance(0.707f);

        resetVoices();
    }

    void resetVoices() {
        for (auto& v : keysVoices_) v.active = false;
        for (auto& v : guitarVoices_) v.active = false;
        bassVoice_.active = false;
        for (auto& v : drumVoices_) v.active = false;
        drumCompEnv_ = 0.0f;
        gtrCabLp_.reset();
        gtrCabHp_.reset();
        fx_.reset();
    }

    bool isHdLibraryLoaded() const { return lib_ && lib_->hdLoaded; }

    void triggerKeys(int midi, float vel, float durSec, int preset) {
        if (!lib_) return;
        int slot = findVoiceSlot(keysVoices_);
        auto& v = keysVoices_[static_cast<size_t>(slot)];
        v.active = true;
        v.preset = preset;
        v.midi = midi;
        v.freq = midiToFreq(midi);
        v.vel = std::clamp(vel, 0.08f, 1.0f);
        v.age = 0.0f;
        v.dur = std::max(0.14f, durSec);
        v.phase1 = v.phase2 = 0.0f;
        v.fltL = v.fltR = 0.0f;
        v.samplePos = 0.0;
        v.sample = nullptr;
        v.pan = std::clamp((static_cast<float>(midi) - 62.0f) * 0.018f, -0.35f, 0.35f); // natural piano stereo spread!

        ++rrCounter_;
        if (preset == 0 || preset == 1) {
            v.sample = SampleLibraryHelper::pickVelocityAndRR(lib_->rhodes, midi, v.vel, rrCounter_);
        } else if (preset == 2) {
            v.sample = SampleLibraryHelper::pickVelocityAndRR(lib_->wurli, midi, v.vel, rrCounter_);
        } else if (preset == 3 || preset == 6) {
            v.sample = SampleLibraryHelper::pickVelocityAndRR(lib_->piano, midi, v.vel, rrCounter_);
        } else if (preset == 4) {
            v.sample = SampleLibraryHelper::pickVelocityAndRR(lib_->pianet, midi, v.vel, rrCounter_);
        } else if (preset == 9 || preset == 10) {
            v.sample = SampleLibraryHelper::pickVelocityAndRR(lib_->harp, midi, v.vel, rrCounter_);
        } else if (preset == 11 || preset == 12 || preset == 13) {
            int targetMidi = (preset == 13) ? std::min(88, midi + 12) : midi;
            v.sample = SampleLibraryHelper::pickVelocityAndRR(lib_->kalimba, targetMidi, v.vel, rrCounter_);
            if (preset == 13) v.midi = targetMidi;
        }

        if (v.sample && v.sample->valid()) {
            double semi = static_cast<double>(v.midi - v.sample->rootMidi);
            if (preset == 4) semi += static_cast<double>(randSigned() * 0.06f);
            v.sampleInc = (v.sample->sampleRate / sr_) * std::pow(2.0, semi / 12.0);
        } else {
            v.sampleInc = 1.0;
        }
    }

    void triggerGuitar(int midi, float vel, float durSec, int preset) {
        if (!lib_) return;
        int slot = findVoiceSlot(guitarVoices_);
        auto& v = guitarVoices_[static_cast<size_t>(slot)];
        v.active = true;
        v.preset = preset;
        v.midi = midi;
        v.vel = std::clamp(vel, 0.08f, 1.0f);
        v.age = 0.0f;
        v.dur = std::max(0.12f, durSec);
        v.tremPhase = 0.0f;
        v.fltL = v.fltR = 0.0f;
        v.samplePos = 0.0;
        v.pan = 0.16f + randSigned() * 0.10f; // organic right-of-center guitar placement

        ++rrCounter_;
        // Acoustic presets (0 = Bossa Warm Acoustic, 3 = Intimate Bedroom Acoustic) use REAL Studio Acoustic Guitar!
        bool useAcoustic = (preset == 0 || preset == 3);
        const auto& bank = useAcoustic ? lib_->gtrAcoustic : lib_->gtrElectric;
        v.sample = SampleLibraryHelper::pickVelocityAndRR(bank, midi, v.vel, rrCounter_);
        if (v.sample && v.sample->valid()) {
            double semi = static_cast<double>(midi - v.sample->rootMidi);
            v.sampleInc = (v.sample->sampleRate / sr_) * std::pow(2.0, semi / 12.0);
        } else {
            v.sampleInc = 1.0;
        }
    }

    void triggerBass(int midi, float vel, float durSec, int preset) {
        if (!lib_) return;
        float targetF = midiToFreq(midi);
        if (!bassVoice_.active) bassVoice_.curFreq = targetF;
        bassVoice_.active = true;
        bassVoice_.preset = preset;
        bassVoice_.midi = midi;
        bassVoice_.targetFreq = targetF;
        bassVoice_.vel = std::clamp(vel, 0.08f, 1.0f);
        bassVoice_.age = 0.0f;
        bassVoice_.dur = std::max(0.14f, durSec);
        bassVoice_.samplePos = 0.0;
        ++rrCounter_;

        if (preset == 0 || preset == 3)
            bassVoice_.sample = SampleLibraryHelper::pickVelocityAndRR(lib_->bassUpright, midi, bassVoice_.vel, rrCounter_);
        else if (preset == 1 || preset == 5)
            bassVoice_.sample = SampleLibraryHelper::pickVelocityAndRR(lib_->bassElectric, midi, bassVoice_.vel, rrCounter_);
        else
            bassVoice_.sample = nullptr;

        if (bassVoice_.sample && bassVoice_.sample->valid()) {
            double semi = static_cast<double>(midi - bassVoice_.sample->rootMidi);
            bassVoice_.sampleInc = (bassVoice_.sample->sampleRate / sr_) * std::pow(2.0, semi / 12.0);
        } else {
            bassVoice_.sampleInc = 1.0;
        }
    }

    void triggerDrum(int lane, float vel, int drumStyle, float fxDuck) {
        if (!lib_ || lane < 0 || lane >= kNumDrumLanes) return;
        if (lane == 0) fx_.triggerKickDuck(fxDuck);

        // Choke open hi-hat when closed hi-hat hits (realistic drummer!)
        if (lane == 3) {
            for (auto& d : drumVoices_)
                if (d.active && d.lane == 4) d.choking = true;
        }

        int slot = findVoiceSlot(drumVoices_);
        auto& d = drumVoices_[static_cast<size_t>(slot)];
        d.active = true;
        d.choking = false;
        d.chokeGain = 1.0f;
        d.lane = lane;
        d.vel = std::clamp(vel, 0.08f, 1.0f);
        d.age = 0.0f;
        d.samplePos = 0.0;

        int kitIdx = selectDrumKitForStyle(drumStyle);
        int velIdx = (d.vel >= 0.62f) ? 1 : 0;
        int rrIdx = (++drumRR_[static_cast<size_t>(lane)]) & 1;

        d.sample = &lib_->drumKits[static_cast<size_t>(kitIdx)][static_cast<size_t>(lane)][static_cast<size_t>(velIdx)][static_cast<size_t>(rrIdx)];
        float pitchJitter = 1.0f + randSigned() * 0.010f;
        d.sampleInc = (d.sample && d.sample->valid()) ? ((d.sample->sampleRate / sr_) * pitchJitter) : 1.0;

        static constexpr float kPans[kNumDrumLanes] = {
            0.0f, 0.0f, -0.14f, 0.20f, 0.24f, -0.26f, 0.28f, -0.12f, 0.22f, -0.28f, 0.26f, -0.18f
        };
        d.pan = kPans[lane];
    }

    void processBlock(juce::AudioBuffer<float>& buffer, const SynthParams& p) {
        const int numSamples = buffer.getNumSamples();
        const int numCh = buffer.getNumChannels();
        if (numCh < 1 || numSamples <= 0) return;

        auto* outL = buffer.getWritePointer(0);
        auto* outR = (numCh >= 2) ? buffer.getWritePointer(1) : outL;

        TapeFxParams fp;
        fp.masterVol = p.masterVol;
        fp.atmosVol = p.atmosVol;
        fp.muteAtmos = p.muteAtmos;
        fp.atmosSlotA = p.atmosSlotA;
        fp.atmosSlotB = p.atmosSlotB;
        fp.atmosLevelA = p.atmosLevelA;
        fp.atmosLevelB = p.atmosLevelB;
        fp.atmosTone = p.atmosTone;
        fp.atmosFollowPlay = p.atmosFollowPlay;
        fp.fxWow = p.fxWow;
        fp.fxDrive = p.fxDrive;
        fp.fxLp = p.fxLp;
        fp.fxHp = p.fxHp;
        fp.fxCrush = p.fxCrush;
        fp.fxChorus = p.fxChorus;
        fp.fxTrem = p.fxTrem;
        fp.fxSpace = p.fxSpace;
        fp.fxDelay = p.fxDelay;
        fp.fxDuck = p.fxDuck;
        fp.bpm = p.bpm;
        fp.isTransportPlaying = p.isTransportPlaying;

        fx_.updateFilters(fp);

        // Adapt guitar amp cutoff cleanly per guitar preset
        float gtrCut = (p.guitarPreset == 1) ? 2800.0f : ((p.guitarPreset == 0 || p.guitarPreset == 3) ? 6200.0f : 4200.0f);
        gtrCabLp_.setCutoffFrequency(gtrCut);

        const bool atmosWant = !p.muteAtmos && (!p.atmosFollowPlay || p.isTransportPlaying);
        const float atmosTargetEnv = atmosWant ? (p.atmosVol * 0.65f) : 0.0f;

        constexpr int kChunk = 256;
        float revL[kChunk], revR[kChunk];

        int offset = 0;
        while (offset < numSamples) {
            const int n = std::min(kChunk, numSamples - offset);

            for (int i = 0; i < n; ++i) {
                const int idx = offset + i;

                // 1. Melodic Bus (HD Multi-Velocity Keys + Amp-Shaped Real Guitar)
                float melL = 0.0f, melR = 0.0f;
                if (!p.muteKeys && p.keysVol > 0.005f) {
                    float kL = 0.0f, kR = 0.0f;
                    renderKeysSample(kL, kR);
                    melL += kL * p.keysVol * 0.42f;
                    melR += kR * p.keysVol * 0.42f;
                } else {
                    advanceInactiveKeys();
                }

                if (!p.muteGuitar && p.guitarVol > 0.005f) {
                    float gL = 0.0f, gR = 0.0f;
                    renderGuitarSample(gL, gR);
                    // Warm Studio Amp/Cabinet Shaping (removes harsh DI fizz!)
                    gL = gtrCabLp_.processSample(0, gtrCabHp_.processSample(0, gL));
                    gR = gtrCabLp_.processSample(1, gtrCabHp_.processSample(1, gR));
                    // Subtle warm tube even-harmonic body on electric guitar presets
                    if (p.guitarPreset != 0 && p.guitarPreset != 3) {
                        gL = std::tanh(gL * 1.25f) * 0.90f;
                        gR = std::tanh(gR * 1.25f) * 0.90f;
                    }
                    melL += gL * p.guitarVol * 0.36f;
                    melR += gR * p.guitarVol * 0.36f;
                }

                // Tremolo + BBD Stereo Chorus on melodic bus
                fx_.processMelodicPre(melL, melR, fp);

                // 2. Real 48kHz 2-Slot Stereo Ambience
                float atL = 0.0f, atR = 0.0f;
                fx_.renderAtmosSample(fp, atmosTargetEnv, atL, atR);

                // 3. Smooth Kick Auto-Duck
                float duckEnv = fx_.stepKickDuck();
                float duckedMelL = melL * duckEnv;
                float duckedMelR = melR * duckEnv;
                float duckedAtL = atL * (0.45f + 0.55f * duckEnv);
                float duckedAtR = atR * (0.45f + 0.55f * duckEnv);

                // 4. Tape Wow & Flutter (Melodic bus only — keeps drums punchy & ambiences pure!)
                float wowedL = 0.0f, wowedR = 0.0f;
                fx_.processWow(duckedMelL, duckedMelR, p.fxWow, wowedL, wowedR);

                // 5. Real Studio Upright / Electric P-Bass (tight mono sub foundation!)
                float bassS = (!p.muteBass && p.bassVol > 0.005f) ? (renderBassSample() * p.bassVol * 0.44f) : 0.0f;

                // 6. 4-Kit Studio Drums + Drum Bus Glue Compressor!
                float drL = 0.0f, drR = 0.0f;
                if (!p.muteDrums && p.drumsVol > 0.005f) {
                    renderDrumsSample(drL, drR);
                    // Soft-knee Drum Bus Glue Compressor (12ms attack lets transients snap, 80ms release glues kit!)
                    float det = std::max(std::abs(drL), std::abs(drR));
                    float coeff = (det > drumCompEnv_) ? (85.0f * invSr_) : (12.5f * invSr_);
                    drumCompEnv_ += (det - drumCompEnv_) * coeff;
                    float compGain = 1.0f;
                    if (drumCompEnv_ > 0.35f) {
                        float over = drumCompEnv_ - 0.35f;
                        compGain = (0.35f + over * 0.42f) / drumCompEnv_;
                    }
                    float dg = p.drumsVol * 0.62f * compGain * 1.12f; // subtle makeup gain for punch!
                    drL *= dg;
                    drR *= dg;
                }

                // 7. SP-404 Crush & Gentle Analog Tape Drive
                float procL = wowedL + drL;
                float procR = wowedR + drR;
                fx_.processCrushAndDrive(procL, procR, p.fxCrush, p.fxDrive);

                // 8. Ping-Pong Tape Echo Delay
                float delWetL = 0.0f, delWetR = 0.0f;
                fx_.processTapeEcho(wowedL, wowedR, p.bpm, p.fxDelay, delWetL, delWetR);

                // Send to Dattorro Studio Plate Reverb
                revL[i] = (wowedL + drL * 0.16f) * p.fxSpace * 0.56f;
                revR[i] = (wowedR + drR * 0.16f) * p.fxSpace * 0.56f;

                outL[idx] = procL + bassS + duckedAtL + delWetL;
                if (numCh >= 2) outR[idx] = procR + bassS + duckedAtR + delWetR;
            }

            // 9. Lush Dattorro Plate Reverb + Master SVF + Transparent Studio Peak Guard
            fx_.processReverbChunk(revL, revR, n, p.fxSpace);

            for (int i = 0; i < n; ++i) {
                const int idx = offset + i;
                float sL = outL[idx] + revL[i];
                float sR = (numCh >= 2 ? outR[idx] : outL[idx]) + revR[i];
                fx_.finalizeMasterSample(sL, sR, p.masterVol);
                outL[idx] = sL;
                if (numCh >= 2) outR[idx] = sR;
            }
            offset += n;
        }
    }

private:
    static constexpr float kTwoPi = 6.28318530717958647692f;

    struct KeysVoice {
        bool active = false;
        int preset = 0, midi = 60;
        float freq = 261.63f, vel = 0.7f, age = 0.0f, dur = 1.0f, pan = 0.0f;
        float phase1 = 0.0f, phase2 = 0.0f;
        float fltL = 0.0f, fltR = 0.0f;
        const DecodedSample* sample = nullptr;
        double samplePos = 0.0, sampleInc = 1.0;
    };

    struct GuitarVoice {
        bool active = false;
        int preset = 0, midi = 60;
        float vel = 0.7f, age = 0.0f, dur = 0.8f, tremPhase = 0.0f, pan = 0.15f;
        float fltL = 0.0f, fltR = 0.0f;
        const DecodedSample* sample = nullptr;
        double samplePos = 0.0, sampleInc = 1.0;
    };

    struct BassVoice {
        bool active = false;
        int preset = 0, midi = 41;
        float curFreq = 82.4f, targetFreq = 82.4f, vel = 0.8f, phase = 0.0f;
        float age = 0.0f, dur = 1.0f, flt = 0.0f;
        const DecodedSample* sample = nullptr;
        double samplePos = 0.0, sampleInc = 1.0;
    };

    struct DrumVoice {
        bool active = false, choking = false;
        int lane = 0;
        float vel = 0.8f, age = 0.0f, pan = 0.0f, chokeGain = 1.0f;
        const DecodedSample* sample = nullptr;
        double samplePos = 0.0, sampleInc = 1.0;
    };

    double sr_ = 48000.0;
    float invSr_ = 1.0f / 48000.0f;
    uint32_t rngState_ = 0x91A7B351u;
    int rrCounter_ = 0;
    std::array<int, kNumDrumLanes> drumRR_{};
    float drumCompEnv_ = 0.0f;

    const SharedStudioLibrary* lib_ = nullptr;
    TapeFxChain fx_;
    juce::dsp::StateVariableTPTFilter<float> gtrCabLp_, gtrCabHp_;

    std::array<KeysVoice, 24> keysVoices_{};
    std::array<GuitarVoice, 12> guitarVoices_{};
    BassVoice bassVoice_{};
    std::array<DrumVoice, 24> drumVoices_{};

    static int selectDrumKitForStyle(int drumStyle) {
        switch (drumStyle) {
            case DSTYLE_BOSSA:
            case DSTYLE_MEDIEVAL:
            case DSTYLE_SLEEPY:    return 0; // bossa (Swirly cajon, brushes, bongos, crossstick)
            case DSTYLE_DILLA:
            case DSTYLE_FOLEY:
            case DSTYLE_HALFTIME:  return 1; // lofi (Virtuosity real Lo-Fi Mic studio kit)
            case DSTYLE_BOOMBAP:
            case DSTYLE_DUB:       return 2; // rusty (Big Rusty vintage dusty boom-bap kit)
            case DSTYLE_CITYPOP:
            case DSTYLE_LOFIHOUSE:
            default:               return 3; // studio (Virtuosity crisp close/OH punchy kit)
        }
    }

    static inline float polyBlep(float t, float dt) {
        if (t < dt) { float u = t / dt; return u + u - u * u - 1.0f; }
        if (t > 1.0f - dt) { float u = (t - 1.0f) / dt; return u * u + u + u + 1.0f; }
        return 0.0f;
    }

    static float midiToFreq(int midi) {
        return 440.0f * std::pow(2.0f, (static_cast<float>(midi) - 69.0f) / 12.0f);
    }

    inline float randSigned() {
        rngState_ = rngState_ * 1664525u + 1013904223u;
        return (static_cast<float>(rngState_ >> 8) * (1.0f / 8388608.0f)) - 1.0f;
    }

    static inline void readLinearSample(const DecodedSample& s, double pos, float& l, float& r) {
        size_t len = s.L.size();
        size_t i0 = static_cast<size_t>(pos);
        if (i0 + 1 >= len) { l = r = 0.0f; return; }
        float frac = static_cast<float>(pos - std::floor(pos));
        l = s.L[i0] * (1.0f - frac) + s.L[i0 + 1] * frac;
        r = s.R[i0] * (1.0f - frac) + s.R[i0 + 1] * frac;
    }

    template <typename Arr>
    static int findVoiceSlot(const Arr& arr) {
        int oldest = 0;
        float maxAge = -1.0f;
        for (size_t i = 0; i < arr.size(); ++i) {
            if (!arr[i].active) return static_cast<int>(i);
            if (arr[i].age > maxAge) { maxAge = arr[i].age; oldest = static_cast<int>(i); }
        }
        return oldest;
    }

    void advanceInactiveKeys() {
        for (auto& v : keysVoices_) {
            if (!v.active) continue;
            v.age += invSr_;
            if (v.age > v.dur + 0.6f) v.active = false;
        }
    }

    void renderKeysSample(float& sumL, float& sumR) {
        for (auto& v : keysVoices_) {
            if (!v.active) continue;
            v.age += invSr_;
            int p = v.preset;
            float relDur = (p == 6 || p == 7 || p == 8) ? 0.75f : 0.42f;
            if (v.age > v.dur + relDur) { v.active = false; continue; }

            float sL = 0.0f, sR = 0.0f;
            float env = 1.0f;

            if (v.sample && v.sample->valid()) {
                if (v.samplePos + 2.0 >= static_cast<double>(v.sample->L.size())) { v.active = false; continue; }
                readLinearSample(*v.sample, v.samplePos, sL, sR);
                v.samplePos += v.sampleInc;

                // Velocity-sensitive tone shaping (soft notes = velvet warm, hard notes = clear bell/bark!)
                float velBright = 0.22f + v.vel * 0.52f;
                if (p == 1) { // DX7 City Pop FM shimmer
                    v.phase1 += v.freq * 3.0f * invSr_; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;
                    float bell = std::sin(kTwoPi * v.phase1) * 0.12f * std::exp(-v.age * 7.5f);
                    sL += bell; sR += bell;
                } else if (p == 3 || p == 12) { // Una Corda Felt Piano / Felt Kalimba
                    float a = 0.16f + v.vel * 0.24f;
                    v.fltL += a * (sL - v.fltL);
                    v.fltR += a * (sR - v.fltR);
                    sL = v.fltL * 1.15f; sR = v.fltR * 1.15f;
                } else if (p == 6) { // Mello Tape Pad (slow velvet swell)
                    v.fltL += 0.12f * (sL - v.fltL);
                    v.fltR += 0.12f * (sR - v.fltR);
                    sL = v.fltL * 1.15f; sR = v.fltR * 1.15f;
                } else if (p == 0 || p == 2 || p == 4) { // Rhodes / Wurli / Pianet velocity warmth
                    v.fltL += velBright * (sL - v.fltL);
                    v.fltR += velBright * (sR - v.fltR);
                    sL = v.fltL; sR = v.fltR;
                } else if (p == 13) { // Music Box shimmer
                    v.phase1 += v.freq * 4.0f * invSr_; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;
                    float chime = std::sin(kTwoPi * v.phase1) * 0.09f * std::exp(-v.age * 8.0f);
                    sL = sL * 0.85f + chime; sR = sR * 0.85f + chime;
                }

                float atk = (p == 6) ? 0.28f : 0.004f;
                float rel = (v.age < v.dur) ? 1.0f : std::exp(-(v.age - v.dur) * (p == 6 ? 3.5f : 8.0f));
                env = std::min(1.0f, v.age / atk) * rel;
            } else if (p == 5) { // Dusty House / Dub Organ
                v.phase1 += v.freq * invSr_; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;
                float o = std::sin(kTwoPi * v.phase1) * 0.56f
                        + std::sin(kTwoPi * v.phase1 * 2.0f) * 0.24f
                        + std::sin(kTwoPi * v.phase1 * 3.0f) * 0.08f;
                sL = sR = o;
                env = (v.age < v.dur) ? std::min(1.0f, v.age / 0.012f) : std::exp(-(v.age - v.dur) * 14.0f);
            } else { // Cloud Strings (7) & Warm Juno Polysynth (8) — PolyBLEP anti-aliased!
                float dt1 = v.freq * invSr_;
                float dt2 = v.freq * (p == 7 ? 1.0042f : 1.0028f) * invSr_;
                v.phase1 += dt1; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;
                v.phase2 += dt2; if (v.phase2 >= 1.0f) v.phase2 -= 1.0f;
                float saw1 = (2.0f * v.phase1 - 1.0f) - polyBlep(v.phase1, dt1);
                float saw2 = (2.0f * v.phase2 - 1.0f) - polyBlep(v.phase2, dt2);
                float rawL = (saw1 * 0.62f + saw2 * 0.38f) * 0.45f;
                float rawR = (saw1 * 0.38f + saw2 * 0.62f) * 0.45f;
                float cut = (p == 8) ? (0.06f + 0.14f * std::exp(-v.age * 2.5f)) : 0.07f;
                v.fltL += cut * (rawL - v.fltL);
                v.fltR += cut * (rawR - v.fltR);
                sL = v.fltL * 1.35f; sR = v.fltR * 1.35f;
                float atk = (p == 7) ? 0.38f : 0.032f;
                float rel = (v.age < v.dur) ? 1.0f : std::exp(-(v.age - v.dur) * 3.8f);
                env = std::min(1.0f, v.age / atk) * rel;
            }

            float pL = 1.0f - std::max(0.0f, v.pan);
            float pR = 1.0f + std::min(0.0f, v.pan);
            sumL += sL * env * v.vel * pL;
            sumR += sR * env * v.vel * pR;
        }
    }

    void renderGuitarSample(float& sumL, float& sumR) {
        for (auto& v : guitarVoices_) {
            if (!v.active || !v.sample || !v.sample->valid()) continue;
            v.age += invSr_;
            float maxD = (v.preset == 2 || v.preset == 6) ? std::min(v.dur, 0.38f) : (v.dur + 0.28f);
            if (v.age > maxD + 0.18f || v.samplePos + 2.0 >= static_cast<double>(v.sample->L.size())) {
                v.active = false;
                continue;
            }

            float sL = 0.0f, sR = 0.0f;
            readLinearSample(*v.sample, v.samplePos, sL, sR);
            v.samplePos += v.sampleInc;

            float lpAlpha = (v.preset == 1) ? 0.22f : ((v.preset == 0) ? 0.36f : 0.44f);
            v.fltL += lpAlpha * (sL - v.fltL);
            v.fltR += lpAlpha * (sR - v.fltR);
            sL = v.fltL * 1.10f;
            sR = v.fltR * 1.10f;

            if (v.preset == 5) { // Vintage Tremolo Guitar
                v.tremPhase += 5.2f * invSr_; if (v.tremPhase >= 1.0f) v.tremPhase -= 1.0f;
                float tr = 0.76f + 0.24f * std::sin(kTwoPi * v.tremPhase);
                sL *= tr; sR *= tr;
            }

            float rel = (v.age < maxD) ? 1.0f : std::exp(-(v.age - maxD) * 14.0f);
            float env = std::min(1.0f, v.age / 0.003f) * rel;
            float pL = 1.0f - std::max(0.0f, v.pan);
            float pR = 1.0f + std::min(0.0f, v.pan);
            sumL += sL * env * v.vel * pL;
            sumR += sR * env * v.vel * pR;
        }
    }

    float renderBassSample() {
        auto& b = bassVoice_;
        if (!b.active) return 0.0f;
        b.age += invSr_;
        if (b.age > b.dur + 0.18f) { b.active = false; return 0.0f; }

        b.curFreq += (b.targetFreq - b.curFreq) * (44.0f * invSr_);
        float dt = b.curFreq * invSr_;
        b.phase += dt; if (b.phase >= 1.0f) b.phase -= 1.0f;

        float s = 0.0f;
        if (b.sample && b.sample->valid() && b.samplePos + 2.0 < static_cast<double>(b.sample->L.size())) {
            float sL = 0.0f, sR = 0.0f;
            readLinearSample(*b.sample, b.samplePos, sL, sR);
            b.samplePos += b.sampleInc;
            float mono = 0.5f * (sL + sR);
            float sub = std::sin(kTwoPi * b.phase);
            if (b.preset == 1) { // Flatwound P-Bass
                b.flt += 0.16f * (mono - b.flt);
                s = b.flt * 0.80f + sub * 0.28f;
            } else if (b.preset == 5) { // City Pop Electric Bass
                s = mono * 0.88f + sub * 0.18f;
            } else { // Acoustic Upright / Sneaky Late-Night Upright
                b.flt += 0.26f * (mono - b.flt);
                s = b.flt * 0.96f + sub * 0.16f;
            }
        } else if (b.preset == 2) { // Warm Sub Sine / Dub
            s = std::sin(kTwoPi * b.phase) * 0.88f + std::sin(kTwoPi * b.phase * 2.0f) * 0.09f;
        } else { // Analog Moog/Juno Bass
            float saw = (2.0f * b.phase - 1.0f) - polyBlep(b.phase, dt);
            float cut = 0.04f + 0.12f * std::exp(-b.age * 7.0f);
            b.flt += cut * (saw - b.flt);
            s = b.flt * 1.35f;
        }

        float rel = (b.age < b.dur) ? 1.0f : std::exp(-(b.age - b.dur) * 16.0f);
        float env = std::min(1.0f, b.age / 0.006f) * rel;
        return s * env * b.vel;
    }

    void renderDrumsSample(float& outL, float& outR) {
        for (auto& d : drumVoices_) {
            if (!d.active || !d.sample || !d.sample->valid()) { d.active = false; continue; }
            if (d.samplePos + 2.0 >= static_cast<double>(d.sample->L.size())) { d.active = false; continue; }
            if (d.choking) {
                d.chokeGain *= 0.992f;
                if (d.chokeGain < 0.005f) { d.active = false; continue; }
            }
            float sL = 0.0f, sR = 0.0f;
            readLinearSample(*d.sample, d.samplePos, sL, sR);
            d.samplePos += d.sampleInc;
            d.age += invSr_;
            float g = d.vel * d.chokeGain;
            outL += sL * g * (1.0f - std::max(0.0f, d.pan));
            outR += sR * g * (1.0f + std::min(0.0f, d.pan));
        }
    }
};

} // namespace tapechord
