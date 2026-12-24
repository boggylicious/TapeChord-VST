#pragma once

#include "../Theory/MusicData.h"
#include "BinaryData.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

namespace tapechord {

struct SynthParams {
    float masterVol = 0.84f;
    float keysVol = 0.74f, guitarVol = 0.72f, bassVol = 0.78f, drumsVol = 0.80f, atmosVol = 0.55f;
    bool muteKeys = false, muteGuitar = false, muteBass = false, muteDrums = false, muteAtmos = false;
    int keysPreset = 0, guitarPreset = 0, bassPreset = 0, drumStyle = 0;
    int atmosSlotA = ATMOS_OCEAN, atmosSlotB = ATMOS_VINYL;
    float atmosLevelA = 0.55f, atmosLevelB = 0.48f, atmosTone = 0.65f;
    bool atmosFollowPlay = true;
    float fxWow = 0.18f, fxDrive = 0.08f, fxLp = 0.78f, fxHp = 0.03f;
    float fxCrush = 0.00f, fxChorus = 0.24f, fxTrem = 0.16f;
    float fxSpace = 0.36f, fxDelay = 0.18f, fxDuck = 0.16f;
    double bpm = 84.0;
    bool isTransportPlaying = false;
};

struct DecodedSample {
    std::vector<float> L, R;
    double sampleRate = 44100.0;
    int rootMidi = 60;
    bool valid() const { return !L.empty() && L.size() == R.size(); }
};

class LoFiSynthEngine {
public:
    void prepare(double sampleRate, int maxBlockSize) {
        sr_ = std::max(22050.0, sampleRate);
        invSr_ = 1.0f / static_cast<float>(sr_);

        // Pre-allocate delay lines (zero allocations during processBlock)
        wowBufLen_ = static_cast<int>(sr_ * 0.12) + 8;
        wowBufL_.assign(static_cast<size_t>(wowBufLen_), 0.0f);
        wowBufR_.assign(static_cast<size_t>(wowBufLen_), 0.0f);
        wowWrite_ = 0;

        chorusBufLen_ = static_cast<int>(sr_ * 0.08) + 8;
        chorusBufL_.assign(static_cast<size_t>(chorusBufLen_), 0.0f);
        chorusBufR_.assign(static_cast<size_t>(chorusBufLen_), 0.0f);
        chorusWrite_ = 0;

        delayBufLen_ = static_cast<int>(sr_ * 2.0) + 16;
        delayBufL_.assign(static_cast<size_t>(delayBufLen_), 0.0f);
        delayBufR_.assign(static_cast<size_t>(delayBufLen_), 0.0f);
        delayWrite_ = 0;

        // Clean 12dB/oct TPT State Variable Filters (zero aliasing / zero zipper noise!)
        juce::dsp::ProcessSpec spec{ sr_, static_cast<juce::uint32>(std::max(64, maxBlockSize)), 2 };
        masterLp_.prepare(spec);
        masterLp_.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        masterLp_.setResonance(0.707f);

        masterHp_.prepare(spec);
        masterHp_.setType(juce::dsp::StateVariableTPTFilterType::highpass);
        masterHp_.setResonance(0.707f);

        atmosLp_.prepare(spec);
        atmosLp_.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
        atmosLp_.setResonance(0.707f);

        reverb_.setSampleRate(sr_);
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.68f;
        rp.damping = 0.72f;
        rp.width = 0.92f;
        rp.wetLevel = 1.0f;
        rp.dryLevel = 0.0f;
        reverb_.setParameters(rp);
        reverb_.reset();

        if (!samplesLoaded_) {
            loadAllEmbeddedSamples();
            samplesLoaded_ = true;
        }
        resetVoices();
    }

    void resetVoices() {
        for (auto& v : keysVoices_) v.active = false;
        for (auto& v : guitarVoices_) v.active = false;
        bassVoice_.active = false;
        for (auto& v : drumVoices_) v.active = false;
        duckEnv_ = 1.0f;
        atmosEnv_ = 0.0f;
        atmosPosA_ = 0.0;
        atmosPosB_ = 0.0;
        delayLpL_ = delayLpR_ = 0.0f;
        crushHoldL_ = crushHoldR_ = 0.0f;
        crushCounter_ = 0.0f;
        masterLp_.reset();
        masterHp_.reset();
        atmosLp_.reset();
    }

    void triggerKeys(int midi, float vel, float durSec, int preset) {
        int slot = findVoiceSlot(keysVoices_);
        auto& v = keysVoices_[static_cast<size_t>(slot)];
        v.active = true;
        v.preset = preset;
        v.midi = midi;
        v.freq = midiToFreq(midi);
        v.vel = std::clamp(vel, 0.05f, 1.0f);
        v.age = 0.0f;
        v.dur = std::max(0.12f, durSec);
        v.phase1 = v.phase2 = v.phase3 = 0.0f;
        v.fltL = v.fltR = 0.0f;
        v.samplePos = 0.0;
        v.sample = nullptr;

        // Bind real CC0 multi-samples where applicable!
        if (preset == 0 || preset == 1 || preset == 2 || preset == 4) {
            v.sample = pickNearestSample(rhodesSamples_, midi);
        } else if (preset == 3 || preset == 6) {
            v.sample = pickNearestSample(pianoSamples_, midi);
        } else if (preset == 9 || preset == 10) {
            v.sample = pickNearestSample(harpSamples_, midi);
        } else if (preset == 11 || preset == 12 || preset == 13) {
            int targetMidi = (preset == 13) ? std::min(88, midi + 12) : midi;
            v.sample = pickNearestSample(kalimbaSamples_, targetMidi);
            if (preset == 13) v.midi = targetMidi;
        }

        if (v.sample && v.sample->valid()) {
            double semi = static_cast<double>(v.midi - v.sample->rootMidi);
            if (preset == 4) semi += static_cast<double>(randSigned() * 0.08f);
            v.sampleInc = (v.sample->sampleRate / sr_) * std::pow(2.0, semi / 12.0);
        } else {
            v.sampleInc = 1.0;
        }
    }

    void triggerGuitar(int midi, float vel, float durSec, int preset) {
        int slot = findVoiceSlot(guitarVoices_);
        auto& v = guitarVoices_[static_cast<size_t>(slot)];
        v.active = true;
        v.preset = preset;
        v.midi = midi;
        v.vel = std::clamp(vel, 0.05f, 1.0f);
        v.age = 0.0f;
        v.dur = std::max(0.10f, durSec);
        v.tremPhase = 0.0f;
        v.fltL = v.fltR = 0.0f;
        v.samplePos = 0.0;

        // Bossa Nylon uses warm acoustic Harp + Guitar character; others use Real CC0 Guitar!
        v.sample = (preset == 0) ? pickNearestSample(harpSamples_, midi) : pickNearestSample(guitarSamples_, midi);
        if (v.sample && v.sample->valid()) {
            double semi = static_cast<double>(midi - v.sample->rootMidi);
            v.sampleInc = (v.sample->sampleRate / sr_) * std::pow(2.0, semi / 12.0);
        } else {
            v.sampleInc = 1.0;
        }
    }

    void triggerBass(int midi, float vel, float durSec, int preset) {
        float targetF = midiToFreq(midi);
        if (!bassVoice_.active) bassVoice_.curFreq = targetF;
        bassVoice_.active = true;
        bassVoice_.preset = preset;
        bassVoice_.midi = midi;
        bassVoice_.targetFreq = targetF;
        bassVoice_.vel = std::clamp(vel, 0.05f, 1.0f);
        bassVoice_.age = 0.0f;
        bassVoice_.dur = std::max(0.12f, durSec);
        bassVoice_.samplePos = 0.0;
        bassVoice_.sample = (preset == 0 || preset == 1 || preset == 3 || preset == 5)
            ? pickNearestSample(bassSamples_, midi)
            : nullptr;

        if (bassVoice_.sample && bassVoice_.sample->valid()) {
            double semi = static_cast<double>(midi - bassVoice_.sample->rootMidi);
            bassVoice_.sampleInc = (bassVoice_.sample->sampleRate / sr_) * std::pow(2.0, semi / 12.0);
        } else {
            bassVoice_.sampleInc = 1.0;
        }
    }

    void triggerDrum(int lane, float vel, int drumStyle, float fxDuck) {
        if (lane < 0 || lane >= kNumDrumLanes) return;
        if (lane == 0) {
            duckTarget_ = std::max(0.28f, 1.0f - fxDuck * 0.68f);
            duckHoldSamples_ = static_cast<int>(sr_ * 0.016);
        }
        int slot = findVoiceSlot(drumVoices_);
        auto& d = drumVoices_[static_cast<size_t>(slot)];
        d.active = true;
        d.lane = lane;
        d.vel = std::clamp(vel, 0.05f, 1.0f);
        d.age = 0.0f;
        d.samplePos = 0.0;

        bool fatKick = (lane == 0 && (drumStyle == DSTYLE_LOFIHOUSE || drumStyle == DSTYLE_BOOMBAP));
        d.sample = fatKick ? &drumKickHouse_ : &drumSamples_[static_cast<size_t>(lane)];
        float pitchJitter = 1.0f + randSigned() * 0.015f;
        d.sampleInc = (d.sample && d.sample->valid()) ? ((d.sample->sampleRate / sr_) * pitchJitter) : 1.0;

        // Subtle organic stereo placement per drum lane
        static constexpr float kPans[kNumDrumLanes] = {
            0.0f, 0.0f, -0.14f, 0.18f, 0.22f, -0.24f, 0.28f, -0.10f, 0.20f, -0.26f, 0.26f, -0.18f
        };
        d.pan = kPans[lane];
    }

    void processBlock(juce::AudioBuffer<float>& buffer, const SynthParams& p) {
        const int numSamples = buffer.getNumSamples();
        const int numCh = buffer.getNumChannels();
        if (numCh < 1 || numSamples <= 0) return;

        auto* outL = buffer.getWritePointer(0);
        auto* outR = (numCh >= 2) ? buffer.getWritePointer(1) : outL;

        // Smooth 12dB/oct SVF cutoff updates
        const float lpCut = std::clamp(1100.0f * std::pow(15.5f, std::clamp(p.fxLp, 0.0f, 1.0f)), 400.0f, static_cast<float>(sr_ * 0.44));
        const float hpCut = std::clamp(22.0f * std::pow(32.0f, std::clamp(p.fxHp, 0.0f, 1.0f)), 20.0f, 900.0f);
        const float atCut = std::clamp(900.0f * std::pow(14.5f, std::clamp(p.atmosTone, 0.0f, 1.0f)), 400.0f, static_cast<float>(sr_ * 0.44));

        masterLp_.setCutoffFrequency(lpCut);
        masterHp_.setCutoffFrequency(hpCut);
        atmosLp_.setCutoffFrequency(atCut);

        // GENTLE warm tape saturation (0% = 100% pure linear! Never harsh!)
        const float driveAmt = std::clamp(p.fxDrive, 0.0f, 1.0f);
        const float driveK = 1.0f + driveAmt * 1.55f;
        const float invTanhK = 1.0f / std::tanh(driveK);

        // SP-404 Vintage Sampler Decimation (only active when fxCrush > 0.02!)
        const float crushPeriod = 1.0f + p.fxCrush * 7.0f; // 1x..8x sample-rate hold

        const float dotted8thSec = static_cast<float>((60.0 / std::clamp(p.bpm, 40.0, 220.0)) * 0.75);
        const int delaySampsL = std::clamp(static_cast<int>(dotted8thSec * sr_), 64, delayBufLen_ - 8);
        const int delaySampsR = std::clamp(static_cast<int>(dotted8thSec * 0.5f * sr_), 64, delayBufLen_ - 8);
        const float delayFb = 0.25f + p.fxDelay * 0.38f;

        const bool atmosWant = !p.muteAtmos && (!p.atmosFollowPlay || p.isTransportPlaying);
        const float atmosTargetEnv = atmosWant ? (p.atmosVol * 0.60f) : 0.0f;

        constexpr int kChunk = 256;
        float revL[kChunk], revR[kChunk];

        int offset = 0;
        while (offset < numSamples) {
            const int n = std::min(kChunk, numSamples - offset);

            for (int i = 0; i < n; ++i) {
                const int idx = offset + i;

                // 1. Melodic Bus (Real multi-sampled Keys + Real Guitar) — clean headroom!
                float melL = 0.0f, melR = 0.0f;
                if (!p.muteKeys && p.keysVol > 0.005f) {
                    float kL = 0.0f, kR = 0.0f;
                    renderKeysSample(kL, kR);
                    melL += kL * p.keysVol * 0.28f;
                    melR += kR * p.keysVol * 0.28f;
                } else {
                    advanceInactiveKeys();
                }

                if (!p.muteGuitar && p.guitarVol > 0.005f) {
                    float gL = 0.0f, gR = 0.0f;
                    renderGuitarSample(gL, gR);
                    melL += gL * p.guitarVol * 0.24f;
                    melR += gR * p.guitarVol * 0.24f;
                }

                // Rhodes Stereo Auto-Pan Tremolo
                tremPhase_ += 4.1f * invSr_;
                if (tremPhase_ >= 1.0f) tremPhase_ -= 1.0f;
                float trMod = std::sin(kTwoPi * tremPhase_) * p.fxTrem * 0.26f;
                melL *= (1.0f + trMod);
                melR *= (1.0f - trMod);

                // BBD Vintage Stereo Chorus
                chorusPhase_ += 0.65f * invSr_;
                if (chorusPhase_ >= 1.0f) chorusPhase_ -= 1.0f;
                float chLfo = std::sin(kTwoPi * chorusPhase_);
                chorusBufL_[static_cast<size_t>(chorusWrite_)] = melL;
                chorusBufR_[static_cast<size_t>(chorusWrite_)] = melR;
                float chDelL = (0.017f + 0.0040f * chLfo) * static_cast<float>(sr_);
                float chDelR = (0.021f - 0.0040f * chLfo) * static_cast<float>(sr_);
                float chWetL = readDelayFrac(chorusBufL_, chorusBufLen_, chorusWrite_, chDelL);
                float chWetR = readDelayFrac(chorusBufR_, chorusBufLen_, chorusWrite_, chDelR);
                chorusWrite_ = (chorusWrite_ + 1) % chorusBufLen_;
                melL += chWetL * p.fxChorus * 0.36f;
                melR += chWetR * p.fxChorus * 0.36f;

                // 2. REAL CC0 2-Slot Stereo Atmosphere (seamless resampled playback!)
                atmosEnv_ += (atmosTargetEnv - atmosEnv_) * (14.0f * invSr_);
                float atL = 0.0f, atR = 0.0f;
                if (atmosEnv_ > 0.0002f) {
                    if (p.atmosSlotA >= 0 && p.atmosSlotA < 9) {
                        const auto& sA = atmosSamples_[static_cast<size_t>(p.atmosSlotA)];
                        if (sA.valid()) {
                            float l = 0, r = 0;
                            readLoopSample(sA, atmosPosA_, l, r);
                            atmosPosA_ += sA.sampleRate / sr_;
                            if (atmosPosA_ >= static_cast<double>(sA.L.size()))
                                atmosPosA_ -= static_cast<double>(sA.L.size());
                            atL += l * p.atmosLevelA;
                            atR += r * p.atmosLevelA;
                        }
                    }
                    if (p.atmosSlotB >= 0 && p.atmosSlotB < 9) {
                        const auto& sB = atmosSamples_[static_cast<size_t>(p.atmosSlotB)];
                        if (sB.valid()) {
                            float l = 0, r = 0;
                            readLoopSample(sB, atmosPosB_, l, r);
                            atmosPosB_ += sB.sampleRate / sr_;
                            if (atmosPosB_ >= static_cast<double>(sB.L.size()))
                                atmosPosB_ -= static_cast<double>(sB.L.size());
                            atL += l * p.atmosLevelB;
                            atR += r * p.atmosLevelB;
                        }
                    }
                    atL = atmosLp_.processSample(0, atL) * atmosEnv_;
                    atR = atmosLp_.processSample(1, atR) * atmosEnv_;
                }

                // 3. Smooth Kick Auto-Duck Envelope
                if (duckHoldSamples_ > 0) {
                    --duckHoldSamples_;
                    duckEnv_ += (duckTarget_ - duckEnv_) * (160.0f * invSr_);
                } else {
                    duckEnv_ += (1.0f - duckEnv_) * (6.2f * invSr_);
                }

                float duckedMelL = melL * duckEnv_;
                float duckedMelR = melR * duckEnv_;
                float duckedAtL = atL * (0.4f + 0.6f * duckEnv_);
                float duckedAtR = atR * (0.4f + 0.6f * duckEnv_);

                // 4. Tape Wow & Flutter (applied cleanly to Melodic bus ONLY — never distorts ambience!)
                wowPhase1_ += 0.52f * invSr_; if (wowPhase1_ >= 1.0f) wowPhase1_ -= 1.0f;
                wowPhase2_ += 5.40f * invSr_; if (wowPhase2_ >= 1.0f) wowPhase2_ -= 1.0f;
                float wowMod = (std::sin(kTwoPi * wowPhase1_) * 0.0022f + std::sin(kTwoPi * wowPhase2_) * 0.00038f) * p.fxWow;
                wowBufL_[static_cast<size_t>(wowWrite_)] = duckedMelL;
                wowBufR_[static_cast<size_t>(wowWrite_)] = duckedMelR;
                float wowDelSamps = (0.014f + wowMod) * static_cast<float>(sr_);
                float wowedL = readDelayFrac(wowBufL_, wowBufLen_, wowWrite_, wowDelSamps);
                float wowedR = readDelayFrac(wowBufR_, wowBufLen_, wowWrite_, wowDelSamps + 2.5f);
                wowWrite_ = (wowWrite_ + 1) % wowBufLen_;

                // 5. Real Bass (clean, warm, punchy — completely clean path!)
                float bassS = (!p.muteBass && p.bassVol > 0.005f) ? (renderBassSample() * p.bassVol * 0.34f) : 0.0f;

                // 6. Real Studio CC0 Drums & Foley
                float drL = 0.0f, drR = 0.0f;
                if (!p.muteDrums && p.drumsVol > 0.005f) {
                    renderDrumsSample(drL, drR);
                    drL *= p.drumsVol * 0.48f;
                    drR *= p.drumsVol * 0.48f;
                }

                // 7. SP-404 Vintage Sampler Crunch (ONLY on musical+drums when > 2%, smooth blend)
                float procL = wowedL + drL;
                float procR = wowedR + drR;
                if (p.fxCrush > 0.02f) {
                    crushCounter_ += 1.0f;
                    if (crushCounter_ >= crushPeriod) {
                        crushCounter_ -= crushPeriod;
                        crushHoldL_ = procL;
                        crushHoldR_ = procR;
                    }
                    float mixAmt = p.fxCrush * 0.65f;
                    procL = procL * (1.0f - mixAmt) + crushHoldL_ * mixAmt;
                    procR = procR * (1.0f - mixAmt) + crushHoldR_ * mixAmt;
                }

                // Gentle Tape Warmth Drive (100% transparent at 0%, warm musical saturation when raised)
                if (driveAmt > 0.01f) {
                    procL = std::tanh(procL * driveK) * invTanhK;
                    procR = std::tanh(procR * driveK) * invTanhK;
                }

                // 8. Tape Echo Ping-Pong Delay (on melodic bus)
                int rL = (delayWrite_ - delaySampsL + delayBufLen_) % delayBufLen_;
                int rR = (delayWrite_ - delaySampsR + delayBufLen_) % delayBufLen_;
                float dOutL = delayBufL_[static_cast<size_t>(rL)];
                float dOutR = delayBufR_[static_cast<size_t>(rR)];
                delayLpL_ += 0.22f * (dOutL - delayLpL_);
                delayLpR_ += 0.22f * (dOutR - delayLpR_);
                delayBufL_[static_cast<size_t>(delayWrite_)] = wowedL + delayLpR_ * delayFb;
                delayBufR_[static_cast<size_t>(delayWrite_)] = wowedR + delayLpL_ * delayFb;
                delayWrite_ = (delayWrite_ + 1) % delayBufLen_;

                // Send to Dusty Space Reverb chunk
                revL[i] = (wowedL + drL * 0.22f) * p.fxSpace * 0.42f;
                revR[i] = (wowedR + drR * 0.22f) * p.fxSpace * 0.42f;

                // Sum all clean buses (Ambiences bypass Drive/Bitcrush so nature sounds stay 100% crystal real!)
                outL[idx] = procL + bassS + duckedAtL + delayLpL_ * p.fxDelay * 0.36f;
                if (numCh >= 2)
                    outR[idx] = procR + bassS + duckedAtR + delayLpR_ * p.fxDelay * 0.36f;
            }

            // 9. Process Dusty Space Reverb + Master 12dB/oct HP & LP Filters + Transparent Peak Guard
            reverb_.processStereo(revL, revR, n);

            for (int i = 0; i < n; ++i) {
                const int idx = offset + i;
                float sL = outL[idx] + revL[i];
                float sR = (numCh >= 2 ? outR[idx] : outL[idx]) + revR[i];

                sL = masterHp_.processSample(0, sL);
                sR = masterHp_.processSample(1, sR);
                sL = masterLp_.processSample(0, sL);
                sR = masterLp_.processSample(1, sR);

                sL *= p.masterVol;
                sR *= p.masterVol;

                // Transparent Soft-Knee Peak Guard (100% linear below 0.78 -> ZERO distortion!)
                sL = transparentPeakGuard(sL);
                sR = transparentPeakGuard(sR);

                outL[idx] = std::isfinite(sL) ? sL : 0.0f;
                if (numCh >= 2) outR[idx] = std::isfinite(sR) ? sR : 0.0f;
            }
            offset += n;
        }
    }

private:
    static constexpr float kTwoPi = 6.28318530717958647692f;

    struct KeysVoice {
        bool active = false;
        int preset = 0, midi = 60;
        float freq = 261.63f, vel = 0.7f, age = 0.0f, dur = 1.0f;
        float phase1 = 0.0f, phase2 = 0.0f, phase3 = 0.0f;
        float fltL = 0.0f, fltR = 0.0f;
        const DecodedSample* sample = nullptr;
        double samplePos = 0.0, sampleInc = 1.0;
    };

    struct GuitarVoice {
        bool active = false;
        int preset = 0, midi = 60;
        float vel = 0.7f, age = 0.0f, dur = 0.8f, tremPhase = 0.0f;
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
        bool active = false;
        int lane = 0;
        float vel = 0.8f, age = 0.0f, pan = 0.0f;
        const DecodedSample* sample = nullptr;
        double samplePos = 0.0, sampleInc = 1.0;
    };

    double sr_ = 48000.0;
    float invSr_ = 1.0f / 48000.0f;
    uint32_t rngState_ = 0x91A7B351u;
    bool samplesLoaded_ = false;

    // Embedded Decoded CC0 Sample Libraries
    std::array<DecodedSample, 9> atmosSamples_;
    std::array<DecodedSample, kNumDrumLanes> drumSamples_;
    DecodedSample drumKickHouse_;
    std::vector<DecodedSample> rhodesSamples_, pianoSamples_, guitarSamples_, bassSamples_, kalimbaSamples_, harpSamples_;

    // Voices
    std::array<KeysVoice, 24> keysVoices_{};
    std::array<GuitarVoice, 12> guitarVoices_{};
    BassVoice bassVoice_{};
    std::array<DrumVoice, 24> drumVoices_{};

    // FX state
    std::vector<float> wowBufL_, wowBufR_, chorusBufL_, chorusBufR_, delayBufL_, delayBufR_;
    int wowBufLen_ = 1, wowWrite_ = 0, chorusBufLen_ = 1, chorusWrite_ = 0, delayBufLen_ = 1, delayWrite_ = 0;
    float wowPhase1_ = 0.0f, wowPhase2_ = 0.0f, chorusPhase_ = 0.0f, tremPhase_ = 0.0f;
    float duckEnv_ = 1.0f, duckTarget_ = 1.0f;
    int duckHoldSamples_ = 0;
    float delayLpL_ = 0.0f, delayLpR_ = 0.0f;
    float crushHoldL_ = 0.0f, crushHoldR_ = 0.0f, crushCounter_ = 0.0f;
    float atmosEnv_ = 0.0f;
    double atmosPosA_ = 0.0, atmosPosB_ = 0.0;

    juce::dsp::StateVariableTPTFilter<float> masterLp_, masterHp_, atmosLp_;
    juce::Reverb reverb_;

    static inline float transparentPeakGuard(float x) {
        float ax = std::abs(x);
        if (ax <= 0.78f) return x;
        float excess = ax - 0.78f;
        float limited = 0.78f + 0.18f * std::tanh(excess / 0.18f);
        return (x >= 0.0f) ? limited : -limited;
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

    static inline float readDelayFrac(const std::vector<float>& buf, int len, int writePos, float delaySamps) {
        float rPos = static_cast<float>(writePos) - std::clamp(delaySamps, 1.0f, static_cast<float>(len - 2));
        while (rPos < 0.0f) rPos += static_cast<float>(len);
        int i0 = static_cast<int>(rPos) % len;
        int i1 = (i0 + 1) % len;
        float frac = rPos - std::floor(rPos);
        return buf[static_cast<size_t>(i0)] * (1.0f - frac) + buf[static_cast<size_t>(i1)] * frac;
    }

    static inline void readLinearSample(const DecodedSample& s, double pos, float& l, float& r) {
        size_t len = s.L.size();
        size_t i0 = static_cast<size_t>(pos);
        if (i0 + 1 >= len) { l = r = 0.0f; return; }
        float frac = static_cast<float>(pos - std::floor(pos));
        l = s.L[i0] * (1.0f - frac) + s.L[i0 + 1] * frac;
        r = s.R[i0] * (1.0f - frac) + s.R[i0 + 1] * frac;
    }

    static inline void readLoopSample(const DecodedSample& s, double pos, float& l, float& r) {
        size_t len = s.L.size();
        size_t i0 = static_cast<size_t>(pos) % len;
        size_t i1 = (i0 + 1) % len;
        float frac = static_cast<float>(pos - std::floor(pos));
        l = s.L[i0] * (1.0f - frac) + s.L[i1] * frac;
        r = s.R[i0] * (1.0f - frac) + s.R[i1] * frac;
    }

    static const DecodedSample* pickNearestSample(const std::vector<DecodedSample>& bank, int midi) {
        const DecodedSample* best = nullptr;
        int bestDist = 999;
        for (const auto& s : bank) {
            if (!s.valid()) continue;
            int d = std::abs(midi - s.rootMidi);
            if (d < bestDist) { bestDist = d; best = &s; }
        }
        return best;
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
            float relDur = (p == 6 || p == 7 || p == 8) ? 0.65f : 0.35f;
            if (v.age > v.dur + relDur) { v.active = false; continue; }

            float sL = 0.0f, sR = 0.0f;
            float env = 1.0f;

            if (v.sample && v.sample->valid()) {
                if (v.samplePos + 2.0 >= static_cast<double>(v.sample->L.size())) { v.active = false; continue; }
                readLinearSample(*v.sample, v.samplePos, sL, sR);
                v.samplePos += v.sampleInc;

                // Subtle preset-specific tone shaping (clean, zero clipping!)
                if (p == 1) { // DX7 City Pop: add clean FM bell shimmer
                    v.phase1 += v.freq * 3.0f * invSr_; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;
                    float bell = std::sin(kTwoPi * v.phase1) * 0.14f * std::exp(-v.age * 7.0f);
                    sL += bell; sR += bell;
                } else if (p == 3 || p == 12) { // Felt Piano / Cozy Felt Kalimba: velvet LP warmth
                    v.fltL += 0.18f * (sL - v.fltL);
                    v.fltR += 0.18f * (sR - v.fltR);
                    sL = v.fltL * 1.15f; sR = v.fltR * 1.15f;
                } else if (p == 6) { // Mello Tape Pad: slow attack velvet pad
                    v.fltL += 0.14f * (sL - v.fltL);
                    v.fltR += 0.14f * (sR - v.fltR);
                    sL = v.fltL * 1.1f; sR = v.fltR * 1.1f;
                } else if (p == 13) { // Music Box: delicate crystalline overtone
                    v.phase1 += v.freq * 4.0f * invSr_; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;
                    float chime = std::sin(kTwoPi * v.phase1) * 0.10f * std::exp(-v.age * 8.0f);
                    sL = sL * 0.85f + chime; sR = sR * 0.85f + chime;
                }

                float atk = (p == 6) ? 0.26f : 0.006f;
                float rel = (v.age < v.dur) ? 1.0f : std::exp(-(v.age - v.dur) * (p == 6 ? 4.0f : 9.0f));
                env = std::min(1.0f, v.age / atk) * rel;
            } else if (p == 5) { // Dusty House / Dub Organ (clean pure additive sine harmonics)
                v.phase1 += v.freq * invSr_; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;
                float o = std::sin(kTwoPi * v.phase1) * 0.55f
                        + std::sin(kTwoPi * v.phase1 * 2.0f) * 0.24f
                        + std::sin(kTwoPi * v.phase1 * 3.0f) * 0.08f;
                sL = sR = o;
                env = (v.age < v.dur) ? std::min(1.0f, v.age / 0.012f) : std::exp(-(v.age - v.dur) * 14.0f);
            } else { // Cloud Strings (7) & Warm Juno Polysynth (8) — clean PolyBLEP anti-aliased!
                float dt1 = v.freq * invSr_;
                float dt2 = v.freq * (p == 7 ? 1.0045f : 1.003f) * invSr_;
                v.phase1 += dt1; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;
                v.phase2 += dt2; if (v.phase2 >= 1.0f) v.phase2 -= 1.0f;
                float saw1 = (2.0f * v.phase1 - 1.0f) - polyBlep(v.phase1, dt1);
                float saw2 = (2.0f * v.phase2 - 1.0f) - polyBlep(v.phase2, dt2);
                float rawL = (saw1 * 0.6f + saw2 * 0.4f) * 0.45f;
                float rawR = (saw1 * 0.4f + saw2 * 0.6f) * 0.45f;
                float cut = (p == 8) ? (0.06f + 0.12f * std::exp(-v.age * 2.5f)) : 0.08f;
                v.fltL += cut * (rawL - v.fltL);
                v.fltR += cut * (rawR - v.fltR);
                sL = v.fltL * 1.3f; sR = v.fltR * 1.3f;
                float atk = (p == 7) ? 0.40f : 0.035f;
                float rel = (v.age < v.dur) ? 1.0f : std::exp(-(v.age - v.dur) * 4.0f);
                env = std::min(1.0f, v.age / atk) * rel;
            }

            sumL += sL * env * v.vel;
            sumR += sR * env * v.vel;
        }
    }

    void renderGuitarSample(float& sumL, float& sumR) {
        for (auto& v : guitarVoices_) {
            if (!v.active || !v.sample || !v.sample->valid()) continue;
            v.age += invSr_;
            float maxD = (v.preset == 2 || v.preset == 6) ? std::min(v.dur, 0.42f) : (v.dur + 0.25f);
            if (v.age > maxD + 0.18f || v.samplePos + 2.0 >= static_cast<double>(v.sample->L.size())) {
                v.active = false;
                continue;
            }

            float sL = 0.0f, sR = 0.0f;
            readLinearSample(*v.sample, v.samplePos, sL, sR);
            v.samplePos += v.sampleInc;

            // Warm tone shaping per Guitar Preset (neck pickup jazz, nylon, muted strat, tremolo)
            float lpAlpha = (v.preset == 1) ? 0.16f : ((v.preset == 0) ? 0.24f : ((v.preset == 2) ? 0.38f : 0.30f));
            v.fltL += lpAlpha * (sL - v.fltL);
            v.fltR += lpAlpha * (sR - v.fltR);
            sL = v.fltL * 1.15f;
            sR = v.fltR * 1.15f;

            if (v.preset == 5) { // Vintage Tremolo Guitar
                v.tremPhase += 5.2f * invSr_; if (v.tremPhase >= 1.0f) v.tremPhase -= 1.0f;
                float tr = 0.78f + 0.22f * std::sin(kTwoPi * v.tremPhase);
                sL *= tr; sR *= tr;
            }

            float rel = (v.age < maxD) ? 1.0f : std::exp(-(v.age - maxD) * 14.0f);
            float env = std::min(1.0f, v.age / 0.004f) * rel;
            sumL += sL * env * v.vel * 0.94f;
            sumR += sR * env * v.vel * 1.06f;
        }
    }

    float renderBassSample() {
        auto& b = bassVoice_;
        if (!b.active) return 0.0f;
        b.age += invSr_;
        if (b.age > b.dur + 0.16f) { b.active = false; return 0.0f; }

        b.curFreq += (b.targetFreq - b.curFreq) * (42.0f * invSr_);
        float dt = b.curFreq * invSr_;
        b.phase += dt; if (b.phase >= 1.0f) b.phase -= 1.0f;

        float s = 0.0f;
        if (b.sample && b.sample->valid() && b.samplePos + 2.0 < static_cast<double>(b.sample->L.size())) {
            float sL = 0.0f, sR = 0.0f;
            readLinearSample(*b.sample, b.samplePos, sL, sR);
            b.samplePos += b.sampleInc;
            float mono = 0.5f * (sL + sR);
            float sub = std::sin(kTwoPi * b.phase);
            if (b.preset == 1) { // Flatwound P-Bass: real attack + clean sub warmth
                b.flt += 0.12f * (mono - b.flt);
                s = b.flt * 0.75f + sub * 0.35f;
            } else if (b.preset == 5) { // Muted Pick / City Pop Bass
                s = mono * 0.85f + sub * 0.20f;
            } else { // Bossa Acoustic (0) & Upright Contrabass (3)
                b.flt += 0.20f * (mono - b.flt);
                s = b.flt * 1.05f;
            }
        } else if (b.preset == 2) { // Warm Sub Sine / Dub
            s = std::sin(kTwoPi * b.phase) * 0.85f + std::sin(kTwoPi * b.phase * 2.0f) * 0.10f;
        } else { // Analog Moog/Juno Bass (clean PolyBLEP!)
            float saw = (2.0f * b.phase - 1.0f) - polyBlep(b.phase, dt);
            float cut = 0.04f + 0.10f * std::exp(-b.age * 7.0f);
            b.flt += cut * (saw - b.flt);
            s = b.flt * 1.35f;
        }

        float rel = (b.age < b.dur) ? 1.0f : std::exp(-(b.age - b.dur) * 16.0f);
        float env = std::min(1.0f, b.age / 0.008f) * rel;
        return s * env * b.vel;
    }

    void renderDrumsSample(float& outL, float& outR) {
        for (auto& d : drumVoices_) {
            if (!d.active || !d.sample || !d.sample->valid()) { d.active = false; continue; }
            if (d.samplePos + 2.0 >= static_cast<double>(d.sample->L.size())) { d.active = false; continue; }
            float sL = 0.0f, sR = 0.0f;
            readLinearSample(*d.sample, d.samplePos, sL, sR);
            d.samplePos += d.sampleInc;
            d.age += invSr_;
            outL += sL * d.vel * (1.0f - std::max(0.0f, d.pan));
            outR += sR * d.vel * (1.0f + std::min(0.0f, d.pan));
        }
    }

    static DecodedSample decodeOgg(const void* data, int size, int rootMidi = 60) {
        DecodedSample out;
        out.rootMidi = rootMidi;
        juce::OggVorbisAudioFormat ogg;
        auto stream = std::make_unique<juce::MemoryInputStream>(data, static_cast<size_t>(size), false);
        std::unique_ptr<juce::AudioFormatReader> reader(ogg.createReaderFor(stream.release(), true));
        if (!reader || reader->lengthInSamples <= 0) return out;

        int numSamples = static_cast<int>(reader->lengthInSamples);
        juce::AudioBuffer<float> tmp(static_cast<int>(reader->numChannels), numSamples);
        reader->read(&tmp, 0, numSamples, 0, true, true);

        out.sampleRate = reader->sampleRate;
        out.L.resize(static_cast<size_t>(numSamples));
        out.R.resize(static_cast<size_t>(numSamples));
        const float* ch0 = tmp.getReadPointer(0);
        const float* ch1 = (tmp.getNumChannels() > 1) ? tmp.getReadPointer(1) : ch0;
        std::copy(ch0, ch0 + numSamples, out.L.begin());
        std::copy(ch1, ch1 + numSamples, out.R.begin());
        return out;
    }

    void loadAllEmbeddedSamples() {
        using namespace TapeChordAudio;

        // 9 REAL CC0 Ambience Loops
        atmosSamples_[ATMOS_OCEAN]  = decodeOgg(atmos_ocean_ogg,  atmos_ocean_oggSize);
        atmosSamples_[ATMOS_RAIN]   = decodeOgg(atmos_rain_ogg,   atmos_rain_oggSize);
        atmosSamples_[ATMOS_VINYL]  = decodeOgg(atmos_vinyl_ogg,  atmos_vinyl_oggSize);
        atmosSamples_[ATMOS_RIVER]  = decodeOgg(atmos_river_ogg,  atmos_river_oggSize);
        atmosSamples_[ATMOS_CAFE]   = decodeOgg(atmos_cafe_ogg,   atmos_cafe_oggSize);
        atmosSamples_[ATMOS_FIRE]   = decodeOgg(atmos_fire_ogg,   atmos_fire_oggSize);
        atmosSamples_[ATMOS_NIGHT]  = decodeOgg(atmos_night_ogg,  atmos_night_oggSize);
        atmosSamples_[ATMOS_WIND]   = decodeOgg(atmos_wind_ogg,   atmos_wind_oggSize);
        atmosSamples_[ATMOS_FOREST] = decodeOgg(atmos_forest_ogg, atmos_forest_oggSize);

        // 13 REAL CC0 Drum, Latin & Foley One-Shots
        drumSamples_[0]  = decodeOgg(drum_kick_ogg,       drum_kick_oggSize);
        drumKickHouse_   = decodeOgg(drum_kick_house_ogg, drum_kick_house_oggSize);
        drumSamples_[1]  = decodeOgg(drum_snare_ogg,      drum_snare_oggSize);
        drumSamples_[2]  = decodeOgg(drum_rim_ogg,        drum_rim_oggSize);
        drumSamples_[3]  = decodeOgg(drum_chh_ogg,        drum_chh_oggSize);
        drumSamples_[4]  = decodeOgg(drum_ohh_ogg,        drum_ohh_oggSize);
        drumSamples_[5]  = decodeOgg(drum_shaker_ogg,     drum_shaker_oggSize);
        drumSamples_[6]  = decodeOgg(drum_bongo_ogg,      drum_bongo_oggSize);
        drumSamples_[7]  = decodeOgg(drum_brush_ogg,      drum_brush_oggSize);
        drumSamples_[8]  = decodeOgg(drum_snap_ogg,       drum_snap_oggSize);
        drumSamples_[9]  = decodeOgg(drum_wood_ogg,       drum_wood_oggSize);
        drumSamples_[10] = decodeOgg(drum_paper_ogg,      drum_paper_oggSize);
        drumSamples_[11] = decodeOgg(drum_click_ogg,      drum_click_oggSize);

        // 24 REAL CC0 Multi-Sampled Studio Instruments
        rhodesSamples_ = {
            decodeOgg(rhodes_45_ogg, rhodes_45_oggSize, 45),
            decodeOgg(rhodes_55_ogg, rhodes_55_oggSize, 55),
            decodeOgg(rhodes_62_ogg, rhodes_62_oggSize, 62),
            decodeOgg(rhodes_71_ogg, rhodes_71_oggSize, 71)
        };
        pianoSamples_ = {
            decodeOgg(piano_48_ogg, piano_48_oggSize, 48),
            decodeOgg(piano_57_ogg, piano_57_oggSize, 57),
            decodeOgg(piano_60_ogg, piano_60_oggSize, 60),
            decodeOgg(piano_69_ogg, piano_69_oggSize, 69)
        };
        guitarSamples_ = {
            decodeOgg(gtr_52_ogg, gtr_52_oggSize, 52),
            decodeOgg(gtr_57_ogg, gtr_57_oggSize, 57),
            decodeOgg(gtr_62_ogg, gtr_62_oggSize, 62),
            decodeOgg(gtr_67_ogg, gtr_67_oggSize, 67)
        };
        bassSamples_ = {
            decodeOgg(bass_39_ogg, bass_39_oggSize, 39),
            decodeOgg(bass_43_ogg, bass_43_oggSize, 43),
            decodeOgg(bass_46_ogg, bass_46_oggSize, 46),
            decodeOgg(bass_50_ogg, bass_50_oggSize, 50)
        };
        kalimbaSamples_ = {
            decodeOgg(kalimba_47_ogg, kalimba_47_oggSize, 47),
            decodeOgg(kalimba_54_ogg, kalimba_54_oggSize, 54),
            decodeOgg(kalimba_61_ogg, kalimba_61_oggSize, 61),
            decodeOgg(kalimba_69_ogg, kalimba_69_oggSize, 69)
        };
        harpSamples_ = {
            decodeOgg(harp_48_ogg, harp_48_oggSize, 48),
            decodeOgg(harp_58_ogg, harp_58_oggSize, 58),
            decodeOgg(harp_60_ogg, harp_60_oggSize, 60),
            decodeOgg(harp_70_ogg, harp_70_oggSize, 70)
        };
    }
};

} // namespace tapechord
