#pragma once

#include "../Theory/MusicData.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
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
    float fxWow = 0.34f, fxDrive = 0.26f, fxLp = 0.65f, fxHp = 0.05f;
    float fxCrush = 0.10f, fxChorus = 0.35f, fxTrem = 0.22f;
    float fxSpace = 0.44f, fxDelay = 0.24f, fxDuck = 0.22f;
    double bpm = 84.0;
    bool isTransportPlaying = false;
};

class LoFiSynthEngine {
public:
    void prepare(double sampleRate, int maxBlockSize) {
        sr_ = std::max(22050.0, sampleRate);
        invSr_ = 1.0f / static_cast<float>(sr_);
        (void)maxBlockSize;

        // Pre-allocate delay lines (zero allocations during processBlock)
        wowBufLen_ = static_cast<int>(sr_ * 0.12) + 8;
        wowBufL_.assign(wowBufLen_, 0.0f);
        wowBufR_.assign(wowBufLen_, 0.0f);
        wowWrite_ = 0;

        chorusBufLen_ = static_cast<int>(sr_ * 0.08) + 8;
        chorusBufL_.assign(chorusBufLen_, 0.0f);
        chorusBufR_.assign(chorusBufLen_, 0.0f);
        chorusWrite_ = 0;

        delayBufLen_ = static_cast<int>(sr_ * 2.0) + 16;
        delayBufL_.assign(delayBufLen_, 0.0f);
        delayBufR_.assign(delayBufLen_, 0.0f);
        delayWrite_ = 0;

        reverb_.setSampleRate(sr_);
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.72f;
        rp.damping = 0.76f;
        rp.width = 0.90f;
        rp.wetLevel = 1.0f;
        rp.dryLevel = 0.0f;
        reverb_.setParameters(rp);
        reverb_.reset();

        // Pre-render 4-second seamless stereo loops for all 9 atmosphere textures
        buildAtmosphereBuffers();
        resetVoices();
    }

    void resetVoices() {
        for (auto& v : keysVoices_) v.active = false;
        for (auto& v : guitarVoices_) v.active = false;
        bassVoice_.active = false;
        for (auto& v : drumVoices_) v.active = false;
        duckEnv_ = 1.0f;
        atmosEnv_ = 0.0f;
        lpStateL_ = lpStateR_ = hpStateL_ = hpStateR_ = 0.0f;
        atmosLpL_ = atmosLpR_ = delayLpL_ = delayLpR_ = 0.0f;
    }

    void triggerKeys(int midi, float vel, float durSec, int preset) {
        int slot = findVoiceSlot(keysVoices_);
        auto& v = keysVoices_[slot];
        v.active = true;
        v.preset = preset;
        v.freq = midiToFreq(midi);
        v.vel = std::clamp(vel, 0.05f, 1.0f);
        v.phase1 = 0.0f;
        v.phase2 = 0.0f;
        v.phase3 = 0.0f;
        v.age = 0.0f;
        v.dur = std::max(0.08f, durSec);
        v.filterState = 0.0f;
        v.detuneCents = (preset == 4) ? randSigned() * 8.0f : 0.0f;
    }

    void triggerGuitar(int midi, float vel, float durSec, int preset) {
        int slot = findVoiceSlot(guitarVoices_);
        auto& v = guitarVoices_[slot];
        v.active = true;
        v.preset = preset;
        v.freq = midiToFreq(midi);
        v.vel = std::clamp(vel, 0.05f, 1.0f);
        v.phase1 = 0.0f;
        v.phase2 = 0.0f;
        v.age = 0.0f;
        v.dur = std::max(0.08f, durSec);
        v.filterState = 0.0f;
        v.bodyState = 0.0f;
    }

    void triggerBass(int midi, float vel, float durSec, int preset) {
        float targetF = midiToFreq(midi);
        if (!bassVoice_.active) bassVoice_.curFreq = targetF;
        bassVoice_.active = true;
        bassVoice_.preset = preset;
        bassVoice_.targetFreq = targetF;
        bassVoice_.vel = std::clamp(vel, 0.05f, 1.0f);
        bassVoice_.age = 0.0f;
        bassVoice_.dur = std::max(0.10f, durSec);
    }

    void triggerDrum(int lane, float vel, int drumStyle, float fxDuck) {
        if (lane < 0 || lane >= kNumDrumLanes) return;
        if (lane == 0) {
            // Kick triggers smooth auto-ducking
            duckTarget_ = std::max(0.20f, 1.0f - fxDuck * 0.75f);
            duckHoldSamples_ = static_cast<int>(sr_ * 0.015);
        }
        int slot = findDrumSlot();
        auto& d = drumVoices_[slot];
        d.active = true;
        d.lane = lane;
        d.vel = std::clamp(vel, 0.05f, 1.0f);
        d.drumStyle = drumStyle;
        d.phase = 0.0f;
        d.age = 0.0f;
        d.bp1 = d.bp2 = d.lp = 0.0f;
        d.pitchRand = 1.0f + randSigned() * 0.04f;
    }

    void processBlock(juce::AudioBuffer<float>& buffer, const SynthParams& p) {
        const int numSamples = buffer.getNumSamples();
        const int numCh = buffer.getNumChannels();
        if (numCh < 1 || numSamples <= 0) return;

        auto* outL = buffer.getWritePointer(0);
        auto* outR = (numCh >= 2) ? buffer.getWritePointer(1) : outL;

        // Precompute filter & FX coefficients for this block
        const float lpCut = 1100.0f * std::pow(14.5f, std::clamp(p.fxLp, 0.0f, 1.0f));
        const float lpAlpha = std::clamp(1.0f - std::exp(-kTwoPi * lpCut * invSr_), 0.001f, 0.999f);

        const float hpCut = 25.0f * std::pow(36.0f, std::clamp(p.fxHp, 0.0f, 1.0f));
        const float hpAlpha = std::clamp(1.0f - std::exp(-kTwoPi * hpCut * invSr_), 0.0005f, 0.99f);

        const float atCut = 800.0f * std::pow(15.0f, std::clamp(p.atmosTone, 0.0f, 1.0f));
        const float atAlpha = std::clamp(1.0f - std::exp(-kTwoPi * atCut * invSr_), 0.001f, 0.999f);

        const float driveK = 1.0f + p.fxDrive * 10.0f;
        const float invTanhK = 1.0f / std::tanh(driveK);
        const float crushSteps = std::max(6.0f, 64.0f * std::pow(1.0f - p.fxCrush, 1.8f) + 6.0f);

        const float dotted8thSec = static_cast<float>((60.0 / std::clamp(p.bpm, 40.0, 220.0)) * 0.75);
        const int delaySampsL = std::clamp(static_cast<int>(dotted8thSec * sr_), 64, delayBufLen_ - 8);
        const int delaySampsR = std::clamp(static_cast<int>(dotted8thSec * 0.5f * sr_), 64, delayBufLen_ - 8);
        const float delayFb = 0.28f + p.fxDelay * 0.36f;

        const bool atmosWant = !p.muteAtmos && (!p.atmosFollowPlay || p.isTransportPlaying);
        const float atmosTargetEnv = atmosWant ? (p.atmosVol * 0.42f) : 0.0f;

        // Temporary stereo buffers for reverb send (stack-safe small chunk loop)
        constexpr int kChunk = 256;
        float revL[kChunk], revR[kChunk];

        int offset = 0;
        while (offset < numSamples) {
            const int n = std::min(kChunk, numSamples - offset);

            for (int i = 0; i < n; ++i) {
                const int idx = offset + i;

                // 1. Render Keys + Guitar (stereo melodic bus)
                float melL = 0.0f, melR = 0.0f;
                if (!p.muteKeys && p.keysVol > 0.005f) {
                    float ks = renderKeysSample() * p.keysVol * 0.16f;
                    melL += ks;
                    melR += ks;
                } else {
                    advanceInactiveKeys();
                }

                if (!p.muteGuitar && p.guitarVol > 0.005f) {
                    float gs = renderGuitarSample() * p.guitarVol * 0.20f;
                    melL += gs * 0.92f;
                    melR += gs * 1.08f; // subtle stereo offset
                }

                // Rhodes Stereo Tremolo
                tremPhase_ += 4.2f * invSr_;
                if (tremPhase_ >= 1.0f) tremPhase_ -= 1.0f;
                float trMod = std::sin(kTwoPi * tremPhase_) * p.fxTrem * 0.32f;
                melL *= (1.0f + trMod);
                melR *= (1.0f - trMod);

                // BBD Vintage Stereo Chorus
                chorusPhase_ += 0.68f * invSr_;
                if (chorusPhase_ >= 1.0f) chorusPhase_ -= 1.0f;
                float chLfo = std::sin(kTwoPi * chorusPhase_);
                chorusBufL_[chorusWrite_] = melL;
                chorusBufR_[chorusWrite_] = melR;
                float chDelL = (0.018f + 0.0045f * chLfo) * static_cast<float>(sr_);
                float chDelR = (0.022f - 0.0045f * chLfo) * static_cast<float>(sr_);
                float chWetL = readDelayFrac(chorusBufL_, chorusBufLen_, chorusWrite_, chDelL);
                float chWetR = readDelayFrac(chorusBufR_, chorusBufLen_, chorusWrite_, chDelR);
                chorusWrite_ = (chorusWrite_ + 1) % chorusBufLen_;
                melL += chWetL * p.fxChorus * 0.50f;
                melR += chWetR * p.fxChorus * 0.50f;

                // 2. Render 2-Slot Atmosphere
                atmosEnv_ += (atmosTargetEnv - atmosEnv_) * (18.0f * invSr_);
                float atL = 0.0f, atR = 0.0f;
                if (atmosEnv_ > 0.0002f && atmosLen_ > 0) {
                    if (p.atmosSlotA >= 0 && p.atmosSlotA < 9) {
                        atL += atmosBufL_[p.atmosSlotA][atmosRead_] * p.atmosLevelA;
                        atR += atmosBufR_[p.atmosSlotA][atmosRead_] * p.atmosLevelA;
                    }
                    if (p.atmosSlotB >= 0 && p.atmosSlotB < 9) {
                        atL += atmosBufL_[p.atmosSlotB][atmosRead_] * p.atmosLevelB;
                        atR += atmosBufR_[p.atmosSlotB][atmosRead_] * p.atmosLevelB;
                    }
                    atmosRead_ = (atmosRead_ + 1) % atmosLen_;
                    atmosLpL_ += atAlpha * (atL - atmosLpL_);
                    atmosLpR_ += atAlpha * (atR - atmosLpR_);
                    atL = atmosLpL_ * atmosEnv_;
                    atR = atmosLpR_ * atmosEnv_;
                }

                // 3. Kick Auto-Duck Envelope
                if (duckHoldSamples_ > 0) {
                    --duckHoldSamples_;
                    duckEnv_ += (duckTarget_ - duckEnv_) * (180.0f * invSr_);
                } else {
                    duckEnv_ += (1.0f - duckEnv_) * (6.5f * invSr_);
                }

                float duckedL = (melL + atL) * duckEnv_;
                float duckedR = (melR + atR) * duckEnv_;

                // 4. Tape Wow & Flutter (modulated stereo fractional delay on melodic + atmos)
                wowPhase1_ += 0.54f * invSr_; if (wowPhase1_ >= 1.0f) wowPhase1_ -= 1.0f;
                wowPhase2_ += 5.90f * invSr_; if (wowPhase2_ >= 1.0f) wowPhase2_ -= 1.0f;
                float wowMod = (std::sin(kTwoPi * wowPhase1_) * 0.0028f + std::sin(kTwoPi * wowPhase2_) * 0.00055f) * p.fxWow;
                wowBufL_[wowWrite_] = duckedL;
                wowBufR_[wowWrite_] = duckedR;
                float wowDelSamps = (0.015f + wowMod) * static_cast<float>(sr_);
                float wowedL = readDelayFrac(wowBufL_, wowBufLen_, wowWrite_, wowDelSamps);
                float wowedR = readDelayFrac(wowBufR_, wowBufLen_, wowWrite_, wowDelSamps + 3.0f);
                wowWrite_ = (wowWrite_ + 1) % wowBufLen_;

                // 5. Render Bass (kept tight, bypassing wow & bitcrush)
                float bassS = (!p.muteBass && p.bassVol > 0.005f) ? (renderBassSample() * p.bassVol * 0.36f) : 0.0f;

                // 6. Render Drums & Foley
                float drL = 0.0f, drR = 0.0f;
                if (!p.muteDrums && p.drumsVol > 0.005f) {
                    renderDrumsSample(drL, drR);
                    drL *= p.drumsVol;
                    drR *= p.drumsVol;
                }

                // 7. SP-404 Bitcrush on Keys/Guitar/Drums
                float mixL = wowedL + drL;
                float mixR = wowedR + drR;
                if (p.fxCrush > 0.02f) {
                    float qL = std::round(mixL * crushSteps) / crushSteps;
                    float qR = std::round(mixR * crushSteps) / crushSteps;
                    float amt = p.fxCrush * 0.72f;
                    mixL = mixL * (1.0f - amt) + qL * amt;
                    mixR = mixR * (1.0f - amt) + qR * amt;
                }

                // 8. Tape Echo Ping-Pong Delay
                int rL = (delayWrite_ - delaySampsL + delayBufLen_) % delayBufLen_;
                int rR = (delayWrite_ - delaySampsR + delayBufLen_) % delayBufLen_;
                float dOutL = delayBufL_[rL];
                float dOutR = delayBufR_[rR];
                delayLpL_ += 0.25f * (dOutL - delayLpL_);
                delayLpR_ += 0.25f * (dOutR - delayLpR_);
                delayBufL_[delayWrite_] = wowedL + delayLpR_ * delayFb;
                delayBufR_[delayWrite_] = wowedR + delayLpL_ * delayFb;
                delayWrite_ = (delayWrite_ + 1) % delayBufLen_;

                // Send to Dusty Space Reverb chunk
                revL[i] = (wowedL + drL * 0.25f) * p.fxSpace * 0.48f;
                revR[i] = (wowedR + drR * 0.25f) * p.fxSpace * 0.48f;

                // Combine + Bass + Tape Echo
                float sumL = mixL + bassS + delayLpL_ * p.fxDelay * 0.44f;
                float sumR = mixR + bassS + delayLpR_ * p.fxDelay * 0.44f;

                // 9. Tape Saturation Drive
                sumL = std::tanh(sumL * driveK) * invTanhK;
                sumR = std::tanh(sumR * driveK) * invTanhK;

                outL[idx] = sumL;
                if (numCh >= 2) outR[idx] = sumR;
            }

            // 10. Process Dusty Space Reverb for chunk & apply Master HP + LP + Limiter
            reverb_.processStereo(revL, revR, n);

            for (int i = 0; i < n; ++i) {
                const int idx = offset + i;
                float sL = outL[idx] + revL[i];
                float sR = (numCh >= 2 ? outR[idx] : outL[idx]) + revR[i];

                // Radio HP Filter
                hpStateL_ += hpAlpha * (sL - hpStateL_);
                hpStateR_ += hpAlpha * (sR - hpStateR_);
                sL -= hpStateL_;
                sR -= hpStateR_;

                // Lo-Fi LP Tone Filter
                lpStateL_ += lpAlpha * (sL - lpStateL_);
                lpStateR_ += lpAlpha * (sR - lpStateR_);
                sL = lpStateL_;
                sR = lpStateR_;

                // Soft safety limiter + Master Vol
                sL = std::tanh(sL * p.masterVol * 1.15f);
                sR = std::tanh(sR * p.masterVol * 1.15f);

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
        int preset = 0;
        float freq = 261.63f, vel = 0.7f, phase1 = 0.0f, phase2 = 0.0f, phase3 = 0.0f;
        float age = 0.0f, dur = 1.0f, filterState = 0.0f, detuneCents = 0.0f;
    };

    struct GuitarVoice {
        bool active = false;
        int preset = 0;
        float freq = 220.0f, vel = 0.7f, phase1 = 0.0f, phase2 = 0.0f;
        float age = 0.0f, dur = 0.8f, filterState = 0.0f, bodyState = 0.0f;
    };

    struct BassVoice {
        bool active = false;
        int preset = 0;
        float curFreq = 82.4f, targetFreq = 82.4f, vel = 0.8f, phase = 0.0f;
        float age = 0.0f, dur = 1.0f, filterState = 0.0f;
    };

    struct DrumVoice {
        bool active = false;
        int lane = 0, drumStyle = 0;
        float vel = 0.8f, phase = 0.0f, age = 0.0f, bp1 = 0.0f, bp2 = 0.0f, lp = 0.0f, pitchRand = 1.0f;
    };

    double sr_ = 48000.0;
    float invSr_ = 1.0f / 48000.0f;
    uint32_t rngState_ = 0x12345678u;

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
    float lpStateL_ = 0.0f, lpStateR_ = 0.0f, hpStateL_ = 0.0f, hpStateR_ = 0.0f;
    float atmosLpL_ = 0.0f, atmosLpR_ = 0.0f, delayLpL_ = 0.0f, delayLpR_ = 0.0f;
    float atmosEnv_ = 0.0f;
    juce::Reverb reverb_;

    // Pre-rendered Atmosphere Stereo Buffers (9 textures)
    std::array<std::vector<float>, 9> atmosBufL_, atmosBufR_;
    int atmosLen_ = 0, atmosRead_ = 0;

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
        return buf[i0] * (1.0f - frac) + buf[i1] * frac;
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

    int findDrumSlot() const {
        return findVoiceSlot(drumVoices_);
    }

    void advanceInactiveKeys() {
        for (auto& v : keysVoices_) {
            if (!v.active) continue;
            v.age += invSr_;
            if (v.age > v.dur + 0.6f) v.active = false;
        }
    }

    float renderKeysSample() {
        float sum = 0.0f;
        for (auto& v : keysVoices_) {
            if (!v.active) continue;
            v.age += invSr_;
            float maxLife = v.dur + ((v.preset == 6 || v.preset == 7 || v.preset == 8) ? 0.65f : 0.38f);
            if (v.age > maxLife) { v.active = false; continue; }

            float f = v.freq * std::pow(2.0f, v.detuneCents / 1200.0f);
            v.phase1 += f * invSr_; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;

            float s = 0.0f;
            float env = 1.0f;
            int p = v.preset;

            if (p == 0 || p == 1 || p == 4) { // Rhodes, DX7, Cassette
                float fmRatio = (p == 1) ? 7.0f : 4.0f;
                v.phase2 += f * fmRatio * invSr_; if (v.phase2 >= 1.0f) v.phase2 -= 1.0f;
                float fmIdx = ((p == 1) ? 1.8f : (p == 4 ? 0.6f : 0.9f)) * v.vel * std::exp(-v.age * (p == 1 ? 5.5f : 9.0f));
                s = std::sin(kTwoPi * v.phase1 + fmIdx * std::sin(kTwoPi * v.phase2));
                env = std::min(1.0f, v.age / 0.012f) * std::exp(-v.age * (1.2f / std::max(0.25f, v.dur)));
            } else if (p == 2) { // Wurli
                float tri = 4.0f * std::abs(v.phase1 - 0.5f) - 1.0f;
                s = std::tanh(tri * 1.6f) * 0.85f;
                env = std::min(1.0f, v.age / 0.010f) * std::exp(-v.age * 1.8f);
            } else if (p == 3) { // Felt Piano
                float tri = 4.0f * std::abs(v.phase1 - 0.5f) - 1.0f;
                float raw = tri * 0.78f + std::sin(kTwoPi * v.phase1 * 2.0f) * 0.20f * std::exp(-v.age * 4.0f);
                v.filterState += 0.14f * (raw - v.filterState);
                s = v.filterState * 1.25f;
                env = std::min(1.0f, v.age / 0.022f) * std::exp(-v.age * 1.45f);
            } else if (p == 5) { // Dusty House / Dub Organ
                s = std::sin(kTwoPi * v.phase1) * 0.65f + std::sin(kTwoPi * v.phase1 * 2.0f) * 0.28f + std::sin(kTwoPi * v.phase1 * 3.0f) * 0.12f;
                env = (v.age < v.dur) ? std::min(1.0f, v.age / 0.012f) : std::exp(-(v.age - v.dur) * 14.0f);
            } else if (p == 6 || p == 7 || p == 8) { // Mello Pad, Cloud Strings, Juno
                float det = (p == 7) ? 1.006f : 1.0035f;
                v.phase2 += f * det * invSr_; if (v.phase2 >= 1.0f) v.phase2 -= 1.0f;
                float saw1 = 2.0f * v.phase1 - 1.0f;
                float saw2 = 2.0f * v.phase2 - 1.0f;
                float raw = (saw1 + saw2) * 0.35f;
                float cut = (p == 8) ? 0.18f : 0.09f;
                v.filterState += cut * (raw - v.filterState);
                s = v.filterState * 1.5f;
                float atk = (p == 7) ? 0.45f : ((p == 6) ? 0.28f : 0.05f);
                float rel = (v.age < v.dur) ? 1.0f : std::exp(-(v.age - v.dur) * 3.2f);
                env = std::min(1.0f, v.age / atk) * rel;
            } else if (p == 9 || p == 10) { // Kyoto Koto / Medieval Lute
                float pitchBend = 1.0f + ((p == 9) ? 0.018f : 0.007f) * std::exp(-v.age * 28.0f);
                v.phase2 += f * pitchBend * invSr_; if (v.phase2 >= 1.0f) v.phase2 -= 1.0f;
                float raw = (2.0f * v.phase2 - 1.0f) * 0.7f;
                float cut = std::clamp(0.08f + 0.35f * std::exp(-v.age * 7.0f), 0.05f, 0.5f);
                v.filterState += cut * (raw - v.filterState);
                s = v.filterState * 1.6f;
                env = std::min(1.0f, v.age / 0.004f) * std::exp(-v.age * (p == 9 ? 3.8f : 4.6f));
            } else { // Kalimba (11), Felt Pluck (12), Music Box (13)
                float mult = (p == 13) ? 2.0f : 1.0f;
                float over = (p == 11) ? 2.95f : ((p == 13) ? 5.4f : 2.0f);
                v.phase2 += f * mult * invSr_; if (v.phase2 >= 1.0f) v.phase2 -= 1.0f;
                v.phase3 += f * mult * over * invSr_; if (v.phase3 >= 1.0f) v.phase3 -= 1.0f;
                s = std::sin(kTwoPi * v.phase2) * 0.85f + std::sin(kTwoPi * v.phase3) * 0.25f * std::exp(-v.age * 18.0f);
                float decRate = (p == 13) ? 3.2f : ((p == 11) ? 5.5f : 7.5f);
                env = std::min(1.0f, v.age / 0.004f) * std::exp(-v.age * decRate);
            }

            sum += s * env * v.vel;
        }
        return sum;
    }

    float renderGuitarSample() {
        float sum = 0.0f;
        for (auto& v : guitarVoices_) {
            if (!v.active) continue;
            v.age += invSr_;
            float maxD = (v.preset == 2 || v.preset == 6) ? std::min(v.dur, 0.42f) : (v.dur + 0.28f);
            if (v.age > maxD + 0.15f) { v.active = false; continue; }

            float bend = 1.0f + 0.005f * std::exp(-v.age * 35.0f);
            v.phase1 += v.freq * bend * invSr_; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;

            float raw = (v.preset == 0 || v.preset == 3)
                ? (4.0f * std::abs(v.phase1 - 0.5f) - 1.0f)
                : (2.0f * v.phase1 - 1.0f) * 0.65f;

            float bright = (v.preset == 1) ? 0.14f : ((v.preset == 2) ? 0.26f : 0.20f);
            float cut = std::clamp(0.05f + bright * std::exp(-v.age * 5.0f), 0.04f, 0.45f);
            v.filterState += cut * (raw - v.filterState);
            float s = v.filterState * 1.45f;

            if (v.preset == 5) { // Vintage Tremolo Guitar
                v.phase2 += 5.4f * invSr_; if (v.phase2 >= 1.0f) v.phase2 -= 1.0f;
                s *= (0.78f + 0.22f * std::sin(kTwoPi * v.phase2));
            }

            float decRate = (v.preset == 2 || v.preset == 6) ? 6.5f : (2.2f / std::max(0.3f, v.dur));
            float env = std::min(1.0f, v.age / 0.005f) * std::exp(-v.age * decRate);
            sum += s * env * v.vel;
        }
        return sum;
    }

    float renderBassSample() {
        auto& b = bassVoice_;
        if (!b.active) return 0.0f;
        b.age += invSr_;
        if (b.age > b.dur + 0.14f) { b.active = false; return 0.0f; }

        b.curFreq += (b.targetFreq - b.curFreq) * (45.0f * invSr_);
        b.phase += b.curFreq * invSr_; if (b.phase >= 1.0f) b.phase -= 1.0f;

        float raw = 0.0f;
        if (b.preset == 2) { // Warm Sub Sine
            raw = std::sin(kTwoPi * b.phase);
        } else if (b.preset == 4 || b.preset == 5) { // Analog / Muted Pick
            raw = (2.0f * b.phase - 1.0f) * 0.85f;
        } else { // Bossa Acoustic, P-Bass, Upright
            raw = (4.0f * std::abs(b.phase - 0.5f) - 1.0f) * 0.95f;
        }

        float cut = (b.preset == 2) ? 0.06f : (0.045f + 0.14f * std::exp(-b.age * 7.5f));
        b.filterState += cut * (raw - b.filterState);

        float rel = (b.age < b.dur) ? std::exp(-b.age * (b.preset == 3 ? 2.8f : 0.75f)) : std::exp(-(b.age - b.dur) * 18.0f);
        float env = std::min(1.0f, b.age / 0.010f) * rel;
        return b.filterState * 1.45f * env * b.vel;
    }

    void renderDrumsSample(float& outL, float& outR) {
        for (auto& d : drumVoices_) {
            if (!d.active) continue;
            d.age += invSr_;
            float s = 0.0f;
            float pan = 0.0f;

            switch (d.lane) {
                case 0: { // Kick
                    if (d.age > 0.32f) { d.active = false; continue; }
                    float fStart = (d.drumStyle == DSTYLE_LOFIHOUSE) ? 148.0f : ((d.drumStyle == DSTYLE_BOSSA || d.drumStyle == DSTYLE_MEDIEVAL) ? 110.0f : 134.0f);
                    float f = 45.0f + (fStart - 45.0f) * std::exp(-d.age * 24.0f);
                    d.phase += f * invSr_; if (d.phase >= 1.0f) d.phase -= 1.0f;
                    s = std::sin(kTwoPi * d.phase) * std::exp(-d.age * 12.0f) * 0.72f;
                    break;
                }
                case 1: { // Snare
                    if (d.age > 0.22f) { d.active = false; continue; }
                    float f = 115.0f + 75.0f * std::exp(-d.age * 30.0f);
                    d.phase += f * invSr_; if (d.phase >= 1.0f) d.phase -= 1.0f;
                    float body = std::sin(kTwoPi * d.phase) * std::exp(-d.age * 22.0f) * 0.34f;
                    float n = randSigned();
                    d.lp += 0.26f * (n - d.lp);
                    float wire = (n - d.lp * 0.6f) * std::exp(-d.age * 16.0f) * 0.30f;
                    s = body + wire;
                    break;
                }
                case 2: { // Rim / Clave
                    if (d.age > 0.06f) { d.active = false; continue; }
                    float f = (480.0f + 600.0f * std::exp(-d.age * 80.0f)) * d.pitchRand;
                    d.phase += f * invSr_; if (d.phase >= 1.0f) d.phase -= 1.0f;
                    s = (4.0f * std::abs(d.phase - 0.5f) - 1.0f) * std::exp(-d.age * 65.0f) * 0.38f;
                    pan = -0.15f;
                    break;
                }
                case 3: case 4: { // CHH / OHH
                    float maxD = (d.lane == 4) ? 0.26f : 0.065f;
                    if (d.age > maxD) { d.active = false; continue; }
                    float n = randSigned();
                    d.lp += 0.55f * (n - d.lp);
                    float hp = n - d.lp;
                    d.bp1 += 0.65f * (hp - d.bp1);
                    s = d.bp1 * std::exp(-d.age * (d.lane == 4 ? 12.0f : 55.0f)) * 0.24f;
                    pan = 0.22f;
                    break;
                }
                case 5: { // Shaker
                    if (d.age > 0.09f) { d.active = false; continue; }
                    float n = randSigned();
                    d.lp += 0.45f * (n - d.lp);
                    s = (n - d.lp) * std::min(1.0f, d.age / 0.014f) * std::exp(-d.age * 35.0f) * 0.18f;
                    pan = -0.28f;
                    break;
                }
                case 6: { // Bongo / Conga
                    if (d.age > 0.18f) { d.active = false; continue; }
                    float baseF = (d.pitchRand > 1.0f ? 290.0f : 220.0f);
                    float f = baseF * (1.0f + 0.25f * std::exp(-d.age * 40.0f));
                    d.phase += f * invSr_; if (d.phase >= 1.0f) d.phase -= 1.0f;
                    s = std::sin(kTwoPi * d.phase) * std::exp(-d.age * 18.0f) * 0.36f;
                    pan = 0.30f;
                    break;
                }
                case 7: { // Brush
                    if (d.age > 0.24f) { d.active = false; continue; }
                    float n = randSigned();
                    d.lp += 0.30f * (n - d.lp);
                    s = (d.lp) * std::min(1.0f, d.age / 0.025f) * std::exp(-d.age * 14.0f) * 0.32f;
                    pan = -0.10f;
                    break;
                }
                case 8: { // Snap Foley
                    if (d.age > 0.08f) { d.active = false; continue; }
                    float n = randSigned();
                    d.lp += 0.25f * (n - d.lp);
                    float env = std::exp(-d.age * 55.0f) + (d.age > 0.014f ? std::exp(-(d.age - 0.014f) * 48.0f) * 1.4f : 0.0f);
                    s = (n - d.lp) * env * 0.22f;
                    pan = 0.25f;
                    break;
                }
                case 9: { // Wood Tap Foley
                    if (d.age > 0.055f) { d.active = false; continue; }
                    d.phase += 640.0f * d.pitchRand * invSr_; if (d.phase >= 1.0f) d.phase -= 1.0f;
                    s = (std::sin(kTwoPi * d.phase) + 0.45f * std::sin(kTwoPi * d.phase * 2.05f)) * std::exp(-d.age * 78.0f) * 0.26f;
                    pan = -0.32f;
                    break;
                }
                case 10: { // Paper Rustle Foley
                    if (d.age > 0.16f) { d.active = false; continue; }
                    float n = randSigned();
                    d.lp += 0.32f * (n - d.lp);
                    s = (n - d.lp * 0.7f) * std::min(1.0f, d.age / 0.025f) * std::exp(-d.age * 20.0f) * 0.20f;
                    pan = 0.35f;
                    break;
                }
                case 11: default: { // Cassette Click Foley
                    if (d.age > 0.032f) { d.active = false; continue; }
                    float n = randSigned();
                    s = n * std::exp(-d.age * 120.0f) * 0.28f;
                    pan = -0.20f;
                    break;
                }
            }
            s *= d.vel;
            outL += s * (1.0f - std::max(0.0f, pan));
            outR += s * (1.0f + std::min(0.0f, pan));
        }
    }

    void buildAtmosphereBuffers() {
        atmosLen_ = static_cast<int>(sr_ * 4.0);
        atmosRead_ = 0;
        const int fade = static_cast<int>(sr_ * 0.15);

        auto genTex = [&](int idx, auto fillFn) {
            atmosBufL_[idx].assign(atmosLen_, 0.0f);
            atmosBufR_[idx].assign(atmosLen_, 0.0f);
            for (int ch = 0; ch < 2; ++ch) {
                auto& d = (ch == 0) ? atmosBufL_[idx] : atmosBufR_[idx];
                fillFn(d, ch);
                for (int i = 0; i < fade && i < atmosLen_ / 2; ++i) {
                    float t = static_cast<float>(i) / static_cast<float>(fade);
                    d[i] = d[i] * t + d[atmosLen_ - fade + i] * (1.0f - t);
                }
            }
        };

        // 0: Rio Ocean Waves
        genTex(ATMOS_OCEAN, [&](std::vector<float>& d, int ch) {
            float lp = 0.0f;
            for (int i = 0; i < atmosLen_; ++i) {
                float w = randSigned();
                float wave = 0.28f + 0.72f * std::pow(0.5f + 0.5f * std::sin(kTwoPi * static_cast<float>(i) / static_cast<float>(atmosLen_) + ch * 0.4f), 1.8f);
                lp = lp * (0.94f - wave * 0.14f) + w * (0.06f + wave * 0.14f);
                d[i] = std::clamp(lp * wave * 1.45f, -0.8f, 0.8f);
            }
        });
        // 1: Rain on Window
        genTex(ATMOS_RAIN, [&](std::vector<float>& d, int) {
            float b0 = 0, b1 = 0, b2 = 0, lp = 0;
            for (int i = 0; i < atmosLen_; ++i) {
                float w = randSigned();
                b0 = 0.997f * b0 + w * 0.029f; b1 = 0.985f * b1 + w * 0.032f; b2 = 0.95f * b2 + w * 0.048f;
                float s = (b0 + b1 + b2 + w * 0.015f) * 1.35f;
                if (std::abs(randSigned()) > 0.9992f) s += randSigned() * 0.22f;
                lp = lp * 0.84f + s * 0.16f;
                d[i] = std::clamp(lp, -0.8f, 0.8f);
            }
        });
        // 2: Vinyl Crackle & Dust
        genTex(ATMOS_VINYL, [&](std::vector<float>& d, int) {
            float hiss = 0, rumble = 0;
            for (int i = 0; i < atmosLen_; ++i) {
                float w = randSigned();
                hiss = hiss * 0.7f + w * 0.025f; rumble = rumble * 0.996f + w * 0.004f;
                float r = std::abs(randSigned());
                float pop = (r > 0.99975f) ? randSigned() * 0.55f : ((r > 0.9988f) ? randSigned() * 0.14f : 0.0f);
                d[i] = std::clamp(hiss + rumble + pop, -0.85f, 0.85f);
            }
        });
        // 3: Cassette Tape Hiss
        genTex(ATMOS_HISS, [&](std::vector<float>& d, int) {
            float lp = 0, prev = 0;
            for (int i = 0; i < atmosLen_; ++i) {
                float w = randSigned() * 0.11f; lp = lp * 0.45f + w * 0.55f;
                d[i] = (lp - prev * 0.5f) + std::sin(kTwoPi * 50.0f * static_cast<float>(i) * invSr_) * 0.008f;
                prev = lp;
            }
        });
        // 4: Cozy Cafe
        genTex(ATMOS_CAFE, [&](std::vector<float>& d, int) {
            float b0 = 0, b1 = 0;
            for (int i = 0; i < atmosLen_; ++i) {
                float w = randSigned();
                float mod = 0.65f + 0.35f * std::sin(static_cast<float>(i) / static_cast<float>(sr_ * 0.35));
                b0 = 0.993f * b0 + w * 0.04f; b1 = 0.96f * b1 + b0 * 0.18f;
                d[i] = std::clamp(b1 * mod * 2.0f, -0.8f, 0.8f);
            }
        });
        // 5: Fireplace Crackle
        genTex(ATMOS_FIRE, [&](std::vector<float>& d, int) {
            float low = 0;
            for (int i = 0; i < atmosLen_; ++i) {
                float w = randSigned(); low = low * 0.992f + w * 0.05f;
                float crack = (std::abs(randSigned()) > 0.9995f) ? randSigned() * 0.65f : 0.0f;
                d[i] = std::clamp(low * 2.0f + crack, -0.85f, 0.85f);
            }
        });
        // 6: Night Wind & Crickets
        genTex(ATMOS_NIGHT, [&](std::vector<float>& d, int) {
            float lp = 0;
            for (int i = 0; i < atmosLen_; ++i) {
                float w = randSigned();
                float gust = 0.45f + 0.55f * (0.5f + 0.5f * std::sin(kTwoPi * static_cast<float>(i) / static_cast<float>(atmosLen_)));
                lp = lp * 0.988f + w * 0.04f * gust;
                float gate = std::sin(kTwoPi * 1.5f * static_cast<float>(i) * invSr_) > 0.75f ? 1.0f : 0.0f;
                float crik = gate * std::sin(kTwoPi * 4100.0f * static_cast<float>(i) * invSr_) * std::sin(kTwoPi * 24.0f * static_cast<float>(i) * invSr_) * 0.012f;
                d[i] = std::clamp(lp * 2.2f + crik, -0.8f, 0.8f);
            }
        });
        // 7: Distant City / Subway
        genTex(ATMOS_CITY, [&](std::vector<float>& d, int) {
            float lp = 0;
            for (int i = 0; i < atmosLen_; ++i) {
                lp = lp * 0.994f + randSigned() * 0.035f;
                d[i] = std::clamp(lp * 2.4f + std::sin(kTwoPi * 72.0f * static_cast<float>(i) * invSr_) * 0.018f, -0.8f, 0.8f);
            }
        });
        // 8: Morning Forest Breeze
        genTex(ATMOS_BIRDS, [&](std::vector<float>& d, int) {
            float lp = 0;
            for (int i = 0; i < atmosLen_; ++i) {
                lp = lp * 0.96f + randSigned() * 0.025f;
                d[i] = std::clamp(lp * 1.4f, -0.8f, 0.8f);
            }
        });
    }
};

} // namespace tapechord
