#pragma once

#include "../Theory/MusicData.h"
#include "DattorroReverb.h"
#include "SampleLibrary.h"
#include "BinaryData.h"
#include <juce_dsp/juce_dsp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace tapechord {

struct TapeFxParams {
    float masterVol = 0.90f;
    float atmosVol = 0.55f;
    bool muteAtmos = false;
    int atmosSlotA = ATMOS_OCEAN;
    int atmosSlotB = ATMOS_VINYL;
    float atmosLevelA = 0.55f;
    float atmosLevelB = 0.48f;
    float atmosTone = 0.78f;
    bool atmosFollowPlay = true;

    float fxWow = 0.18f;
    float fxDrive = 0.08f;
    float fxLp = 0.78f;
    float fxHp = 0.03f;
    float fxCrush = 0.00f;
    float fxChorus = 0.24f;
    float fxTrem = 0.16f;
    float fxSpace = 0.36f;
    float fxDelay = 0.18f;
    float fxDuck = 0.16f;

    double bpm = 84.0;
    bool isTransportPlaying = false;
    bool beatSyncedDuck = false; // true in TapeChord FX companion plugin (ducks on 1/4 beat pulse!)
    double ppqPosition = -1.0;
};

// Shared Studio Tape / Lo-Fi FX + 2-Slot Real Ambience Chain
// Used by BOTH TapeChord (Instrument) and TapeChord FX (Standalone Audio Effect plugin)!
class TapeFxChain {
public:
    void prepare(double sampleRate, int maxBlockSize) {
        sr_ = std::max(22050.0, sampleRate);
        invSr_ = 1.0f / static_cast<float>(sr_);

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

        reverb_.prepare(sr_);

        if (!atmosLoaded_) {
            loadAtmosSamples();
            atmosLoaded_ = true;
        }
        reset();
    }

    void reset() {
        duckEnv_ = 1.0f;
        duckTarget_ = 1.0f;
        duckHoldSamples_ = 0;
        atmosEnv_ = 0.0f;
        atmosPosA_ = 0.0;
        atmosPosB_ = 0.0;
        delayLpL_ = delayLpR_ = 0.0f;
        crushHoldL_ = crushHoldR_ = 0.0f;
        crushCounter_ = 0.0f;
        beatPhase_ = 0.0;
        masterLp_.reset();
        masterHp_.reset();
        atmosLp_.reset();
        reverb_.reset();
    }

    void triggerKickDuck(float fxDuck) {
        duckTarget_ = std::max(0.26f, 1.0f - std::clamp(fxDuck, 0.0f, 1.0f) * 0.68f);
        duckHoldSamples_ = static_cast<int>(sr_ * 0.018);
    }

    // Processes an external audio buffer IN-PLACE (used by TapeChord FX companion plugin!)
    void processExternalAudio(juce::AudioBuffer<float>& buffer, const TapeFxParams& p) {
        const int numSamples = buffer.getNumSamples();
        const int numCh = buffer.getNumChannels();
        if (numCh < 1 || numSamples <= 0) return;

        auto* outL = buffer.getWritePointer(0);
        auto* outR = (numCh >= 2) ? buffer.getWritePointer(1) : outL;

        updateFilters(p);

        const float driveAmt = std::clamp(p.fxDrive, 0.0f, 1.0f);
        const float driveK = 1.0f + driveAmt * 1.85f;
        const float invTanhK = 1.0f / std::tanh(driveK);
        const float crushPeriod = 1.0f + p.fxCrush * 7.0f;

        const float dotted8thSec = static_cast<float>((60.0 / std::clamp(p.bpm, 40.0, 220.0)) * 0.75);
        const int delaySampsL = std::clamp(static_cast<int>(dotted8thSec * sr_), 64, delayBufLen_ - 8);
        const int delaySampsR = std::clamp(static_cast<int>(dotted8thSec * 0.5f * sr_), 64, delayBufLen_ - 8);
        const float delayFb = 0.26f + p.fxDelay * 0.40f;

        const bool atmosWant = !p.muteAtmos && (!p.atmosFollowPlay || p.isTransportPlaying);
        const float atmosTargetEnv = atmosWant ? (p.atmosVol * 0.65f) : 0.0f;
        const double beatsPerSample = (std::clamp(p.bpm, 40.0, 220.0) / 60.0) / sr_;

        constexpr int kChunk = 256;
        float revL[kChunk], revR[kChunk];

        int offset = 0;
        while (offset < numSamples) {
            const int n = std::min(kChunk, numSamples - offset);
            for (int i = 0; i < n; ++i) {
                const int idx = offset + i;
                float inL = outL[idx];
                float inR = (numCh >= 2) ? outR[idx] : inL;

                // Tremolo
                tremPhase_ += 4.1f * invSr_; if (tremPhase_ >= 1.0f) tremPhase_ -= 1.0f;
                float trMod = std::sin(kTwoPi * tremPhase_) * p.fxTrem * 0.28f;
                inL *= (1.0f + trMod);
                inR *= (1.0f - trMod);

                // BBD Chorus
                chorusPhase_ += 0.65f * invSr_; if (chorusPhase_ >= 1.0f) chorusPhase_ -= 1.0f;
                float chLfo = std::sin(kTwoPi * chorusPhase_);
                chorusBufL_[static_cast<size_t>(chorusWrite_)] = inL;
                chorusBufR_[static_cast<size_t>(chorusWrite_)] = inR;
                float chWetL = readDelayFrac(chorusBufL_, chorusBufLen_, chorusWrite_, (0.017f + 0.0040f * chLfo) * static_cast<float>(sr_));
                float chWetR = readDelayFrac(chorusBufR_, chorusBufLen_, chorusWrite_, (0.021f - 0.0040f * chLfo) * static_cast<float>(sr_));
                chorusWrite_ = (chorusWrite_ + 1) % chorusBufLen_;
                inL += chWetL * p.fxChorus * 0.38f;
                inR += chWetR * p.fxChorus * 0.38f;

                // Beat-synced smooth sidechain pump when fxDuck > 1%
                float duckGain = 1.0f;
                if (p.fxDuck > 0.01f) {
                    double bPhase = (p.ppqPosition >= 0.0 && p.isTransportPlaying)
                        ? std::fmod(p.ppqPosition + static_cast<double>(idx) * beatsPerSample, 1.0)
                        : beatPhase_;
                    if (bPhase < 0.0) bPhase += 1.0;
                    beatPhase_ = std::fmod(beatPhase_ + beatsPerSample, 1.0);
                    float env = 1.0f - std::exp(-static_cast<float>(bPhase) * 7.5f);
                    duckGain = 1.0f - p.fxDuck * 0.68f * (1.0f - env);
                }

                // Tape Wow & Flutter
                wowPhase1_ += 0.52f * invSr_; if (wowPhase1_ >= 1.0f) wowPhase1_ -= 1.0f;
                wowPhase2_ += 5.40f * invSr_; if (wowPhase2_ >= 1.0f) wowPhase2_ -= 1.0f;
                float wowMod = (std::sin(kTwoPi * wowPhase1_) * 0.0024f + std::sin(kTwoPi * wowPhase2_) * 0.00042f) * p.fxWow;
                wowBufL_[static_cast<size_t>(wowWrite_)] = inL * duckGain;
                wowBufR_[static_cast<size_t>(wowWrite_)] = inR * duckGain;
                float wL = readDelayFrac(wowBufL_, wowBufLen_, wowWrite_, (0.014f + wowMod) * static_cast<float>(sr_));
                float wR = readDelayFrac(wowBufR_, wowBufLen_, wowWrite_, (0.014f + wowMod) * static_cast<float>(sr_) + 2.5f);
                wowWrite_ = (wowWrite_ + 1) % wowBufLen_;

                // SP-404 Crush
                if (p.fxCrush > 0.02f) {
                    crushCounter_ += 1.0f;
                    if (crushCounter_ >= crushPeriod) {
                        crushCounter_ -= crushPeriod;
                        crushHoldL_ = wL;
                        crushHoldR_ = wR;
                    }
                    float m = p.fxCrush * 0.65f;
                    wL = wL * (1.0f - m) + crushHoldL_ * m;
                    wR = wR * (1.0f - m) + crushHoldR_ * m;
                }

                // Warm Tape Drive
                if (driveAmt > 0.01f) {
                    wL = std::tanh(wL * driveK) * invTanhK;
                    wR = std::tanh(wR * driveK) * invTanhK;
                }

                // Tape Echo Ping-Pong Delay
                int rL = (delayWrite_ - delaySampsL + delayBufLen_) % delayBufLen_;
                int rR = (delayWrite_ - delaySampsR + delayBufLen_) % delayBufLen_;
                delayLpL_ += 0.22f * (delayBufL_[static_cast<size_t>(rL)] - delayLpL_);
                delayLpR_ += 0.22f * (delayBufR_[static_cast<size_t>(rR)] - delayLpR_);
                delayBufL_[static_cast<size_t>(delayWrite_)] = wL + delayLpR_ * delayFb;
                delayBufR_[static_cast<size_t>(delayWrite_)] = wR + delayLpL_ * delayFb;
                delayWrite_ = (delayWrite_ + 1) % delayBufLen_;

                // Real 2-Slot Stereo Ambience (bypasses Drive/Crush/Wow!)
                float atL = 0.0f, atR = 0.0f;
                renderAtmosSample(p, atmosTargetEnv, atL, atR);
                atL *= (0.45f + 0.55f * duckGain);
                atR *= (0.45f + 0.55f * duckGain);

                // Send to Dattorro Plate Reverb
                revL[i] = wL * p.fxSpace * 0.58f;
                revR[i] = wR * p.fxSpace * 0.58f;

                outL[idx] = wL + atL + delayLpL_ * p.fxDelay * 0.38f;
                if (numCh >= 2) outR[idx] = wR + atR + delayLpR_ * p.fxDelay * 0.38f;
            }

            reverb_.processStereo(revL, revR, n, 0.52f + p.fxSpace * 0.35f, 0.52f);

            for (int i = 0; i < n; ++i) {
                const int idx = offset + i;
                float sL = outL[idx] + revL[i];
                float sR = (numCh >= 2 ? outR[idx] : outL[idx]) + revR[i];
                sL = masterLp_.processSample(0, masterHp_.processSample(0, sL)) * p.masterVol;
                sR = masterLp_.processSample(1, masterHp_.processSample(1, sR)) * p.masterVol;
                sL = transparentPeakGuard(sL);
                sR = transparentPeakGuard(sR);
                outL[idx] = std::isfinite(sL) ? sL : 0.0f;
                if (numCh >= 2) outR[idx] = std::isfinite(sR) ? sR : 0.0f;
            }
            offset += n;
        }
    }

    // Per-sample helpers used by LoFiSynthEngine for separate melodic / bass / drums / atmos routing!
    void updateFilters(const TapeFxParams& p) {
        const float lpCut = std::clamp(1100.0f * std::pow(15.5f, std::clamp(p.fxLp, 0.0f, 1.0f)), 400.0f, static_cast<float>(sr_ * 0.44));
        const float hpCut = std::clamp(22.0f * std::pow(32.0f, std::clamp(p.fxHp, 0.0f, 1.0f)), 20.0f, 900.0f);
        const float atCut = std::clamp(950.0f * std::pow(16.0f, std::clamp(p.atmosTone, 0.0f, 1.0f)), 450.0f, static_cast<float>(sr_ * 0.44));
        masterLp_.setCutoffFrequency(lpCut);
        masterHp_.setCutoffFrequency(hpCut);
        atmosLp_.setCutoffFrequency(atCut);
    }

    inline void processMelodicPre(float& melL, float& melR, const TapeFxParams& p) {
        tremPhase_ += 4.1f * invSr_; if (tremPhase_ >= 1.0f) tremPhase_ -= 1.0f;
        float trMod = std::sin(kTwoPi * tremPhase_) * p.fxTrem * 0.26f;
        melL *= (1.0f + trMod);
        melR *= (1.0f - trMod);

        chorusPhase_ += 0.65f * invSr_; if (chorusPhase_ >= 1.0f) chorusPhase_ -= 1.0f;
        float chLfo = std::sin(kTwoPi * chorusPhase_);
        chorusBufL_[static_cast<size_t>(chorusWrite_)] = melL;
        chorusBufR_[static_cast<size_t>(chorusWrite_)] = melR;
        float chWetL = readDelayFrac(chorusBufL_, chorusBufLen_, chorusWrite_, (0.017f + 0.0040f * chLfo) * static_cast<float>(sr_));
        float chWetR = readDelayFrac(chorusBufR_, chorusBufLen_, chorusWrite_, (0.021f - 0.0040f * chLfo) * static_cast<float>(sr_));
        chorusWrite_ = (chorusWrite_ + 1) % chorusBufLen_;
        melL += chWetL * p.fxChorus * 0.36f;
        melR += chWetR * p.fxChorus * 0.36f;
    }

    inline float stepKickDuck() {
        if (duckHoldSamples_ > 0) {
            --duckHoldSamples_;
            duckEnv_ += (duckTarget_ - duckEnv_) * (160.0f * invSr_);
        } else {
            duckEnv_ += (1.0f - duckEnv_) * (6.5f * invSr_);
        }
        return duckEnv_;
    }

    inline void processWow(float inL, float inR, float fxWow, float& outL, float& outR) {
        wowPhase1_ += 0.52f * invSr_; if (wowPhase1_ >= 1.0f) wowPhase1_ -= 1.0f;
        wowPhase2_ += 5.40f * invSr_; if (wowPhase2_ >= 1.0f) wowPhase2_ -= 1.0f;
        float wowMod = (std::sin(kTwoPi * wowPhase1_) * 0.0022f + std::sin(kTwoPi * wowPhase2_) * 0.00038f) * fxWow;
        wowBufL_[static_cast<size_t>(wowWrite_)] = inL;
        wowBufR_[static_cast<size_t>(wowWrite_)] = inR;
        float del = (0.014f + wowMod) * static_cast<float>(sr_);
        outL = readDelayFrac(wowBufL_, wowBufLen_, wowWrite_, del);
        outR = readDelayFrac(wowBufR_, wowBufLen_, wowWrite_, del + 2.5f);
        wowWrite_ = (wowWrite_ + 1) % wowBufLen_;
    }

    inline void processCrushAndDrive(float& l, float& r, float fxCrush, float fxDrive) {
        if (fxCrush > 0.02f) {
            float period = 1.0f + fxCrush * 7.0f;
            crushCounter_ += 1.0f;
            if (crushCounter_ >= period) {
                crushCounter_ -= period;
                crushHoldL_ = l;
                crushHoldR_ = r;
            }
            float m = fxCrush * 0.62f;
            l = l * (1.0f - m) + crushHoldL_ * m;
            r = r * (1.0f - m) + crushHoldR_ * m;
        }
        float d = std::clamp(fxDrive, 0.0f, 1.0f);
        if (d > 0.01f) {
            float k = 1.0f + d * 1.65f;
            float inv = 1.0f / std::tanh(k);
            l = std::tanh(l * k) * inv;
            r = std::tanh(r * k) * inv;
        }
    }

    inline void processTapeEcho(float inL, float inR, double bpm, float fxDelay, float& wetL, float& wetR) {
        float d8 = static_cast<float>((60.0 / std::clamp(bpm, 40.0, 220.0)) * 0.75);
        int sL = std::clamp(static_cast<int>(d8 * sr_), 64, delayBufLen_ - 8);
        int sR = std::clamp(static_cast<int>(d8 * 0.5f * sr_), 64, delayBufLen_ - 8);
        float fb = 0.25f + fxDelay * 0.38f;
        int rL = (delayWrite_ - sL + delayBufLen_) % delayBufLen_;
        int rR = (delayWrite_ - sR + delayBufLen_) % delayBufLen_;
        delayLpL_ += 0.22f * (delayBufL_[static_cast<size_t>(rL)] - delayLpL_);
        delayLpR_ += 0.22f * (delayBufR_[static_cast<size_t>(rR)] - delayLpR_);
        delayBufL_[static_cast<size_t>(delayWrite_)] = inL + delayLpR_ * fb;
        delayBufR_[static_cast<size_t>(delayWrite_)] = inR + delayLpL_ * fb;
        delayWrite_ = (delayWrite_ + 1) % delayBufLen_;
        wetL = delayLpL_ * fxDelay * 0.36f;
        wetR = delayLpR_ * fxDelay * 0.36f;
    }

    inline void renderAtmosSample(const TapeFxParams& p, float targetEnv, float& atL, float& atR) {
        atmosEnv_ += (targetEnv - atmosEnv_) * (14.0f * invSr_);
        if (atmosEnv_ <= 0.0002f) { atL = atR = 0.0f; return; }
        float sumL = 0.0f, sumR = 0.0f;
        if (p.atmosSlotA >= 0 && p.atmosSlotA < 9) {
            const auto& sA = atmosSamples_[static_cast<size_t>(p.atmosSlotA)];
            if (sA.valid()) {
                float l = 0, r = 0;
                readLoopSample(sA, atmosPosA_, l, r);
                atmosPosA_ += sA.sampleRate / sr_;
                if (atmosPosA_ >= static_cast<double>(sA.L.size())) atmosPosA_ -= static_cast<double>(sA.L.size());
                sumL += l * p.atmosLevelA;
                sumR += r * p.atmosLevelA;
            }
        }
        if (p.atmosSlotB >= 0 && p.atmosSlotB < 9) {
            const auto& sB = atmosSamples_[static_cast<size_t>(p.atmosSlotB)];
            if (sB.valid()) {
                float l = 0, r = 0;
                readLoopSample(sB, atmosPosB_, l, r);
                atmosPosB_ += sB.sampleRate / sr_;
                if (atmosPosB_ >= static_cast<double>(sB.L.size())) atmosPosB_ -= static_cast<double>(sB.L.size());
                sumL += l * p.atmosLevelB;
                sumR += r * p.atmosLevelB;
            }
        }
        atL = atmosLp_.processSample(0, sumL) * atmosEnv_;
        atR = atmosLp_.processSample(1, sumR) * atmosEnv_;
    }

    void processReverbChunk(float* revL, float* revR, int n, float fxSpace) {
        reverb_.processStereo(revL, revR, n, 0.48f + fxSpace * 0.36f, 0.54f);
    }

    inline void finalizeMasterSample(float& sL, float& sR, float masterVol) {
        sL = masterLp_.processSample(0, masterHp_.processSample(0, sL)) * masterVol;
        sR = masterLp_.processSample(1, masterHp_.processSample(1, sR)) * masterVol;
        sL = transparentPeakGuard(sL);
        sR = transparentPeakGuard(sR);
        if (!std::isfinite(sL)) sL = 0.0f;
        if (!std::isfinite(sR)) sR = 0.0f;
    }

    static inline float transparentPeakGuard(float x) {
        float ax = std::abs(x);
        if (ax <= 0.80f) return x;
        float excess = ax - 0.80f;
        float limited = 0.80f + 0.16f * std::tanh(excess / 0.16f);
        return (x >= 0.0f) ? limited : -limited;
    }

private:
    static constexpr float kTwoPi = 6.28318530717958647692f;
    double sr_ = 48000.0;
    float invSr_ = 1.0f / 48000.0f;
    bool atmosLoaded_ = false;
    std::array<DecodedSample, 9> atmosSamples_;

    std::vector<float> wowBufL_, wowBufR_, chorusBufL_, chorusBufR_, delayBufL_, delayBufR_;
    int wowBufLen_ = 1, wowWrite_ = 0, chorusBufLen_ = 1, chorusWrite_ = 0, delayBufLen_ = 1, delayWrite_ = 0;
    float wowPhase1_ = 0.0f, wowPhase2_ = 0.0f, chorusPhase_ = 0.0f, tremPhase_ = 0.0f;
    float duckEnv_ = 1.0f, duckTarget_ = 1.0f;
    int duckHoldSamples_ = 0;
    float delayLpL_ = 0.0f, delayLpR_ = 0.0f;
    float crushHoldL_ = 0.0f, crushHoldR_ = 0.0f, crushCounter_ = 0.0f;
    float atmosEnv_ = 0.0f;
    double atmosPosA_ = 0.0, atmosPosB_ = 0.0;
    double beatPhase_ = 0.0;

    juce::dsp::StateVariableTPTFilter<float> masterLp_, masterHp_, atmosLp_;
    DattorroPlateReverb reverb_;

    static inline float readDelayFrac(const std::vector<float>& buf, int len, int writePos, float delaySamps) {
        float rPos = static_cast<float>(writePos) - std::clamp(delaySamps, 1.0f, static_cast<float>(len - 2));
        while (rPos < 0.0f) rPos += static_cast<float>(len);
        int i0 = static_cast<int>(rPos) % len;
        int i1 = (i0 + 1) % len;
        float frac = rPos - std::floor(rPos);
        return buf[static_cast<size_t>(i0)] * (1.0f - frac) + buf[static_cast<size_t>(i1)] * frac;
    }

    static inline void readLoopSample(const DecodedSample& s, double pos, float& l, float& r) {
        size_t len = s.L.size();
        size_t i0 = static_cast<size_t>(pos) % len;
        size_t i1 = (i0 + 1) % len;
        float frac = static_cast<float>(pos - std::floor(pos));
        l = s.L[i0] * (1.0f - frac) + s.L[i1] * frac;
        r = s.R[i0] * (1.0f - frac) + s.R[i1] * frac;
    }

    void loadAtmosSamples() {
        auto lib = SampleLibraryHelper::findLibraryDir().getChildFile("Atmos");
        const std::array<std::pair<const void*, int>, 9> fallback = {{
            { TapeChordAudio::atmos_ocean_ogg,  TapeChordAudio::atmos_ocean_oggSize },
            { TapeChordAudio::atmos_rain_ogg,   TapeChordAudio::atmos_rain_oggSize },
            { TapeChordAudio::atmos_vinyl_ogg,  TapeChordAudio::atmos_vinyl_oggSize },
            { TapeChordAudio::atmos_river_ogg,  TapeChordAudio::atmos_river_oggSize },
            { TapeChordAudio::atmos_cafe_ogg,   TapeChordAudio::atmos_cafe_oggSize },
            { TapeChordAudio::atmos_fire_ogg,   TapeChordAudio::atmos_fire_oggSize },
            { TapeChordAudio::atmos_night_ogg,  TapeChordAudio::atmos_night_oggSize },
            { TapeChordAudio::atmos_wind_ogg,   TapeChordAudio::atmos_wind_oggSize },
            { TapeChordAudio::atmos_forest_ogg, TapeChordAudio::atmos_forest_oggSize }
        }};

        for (int i = 0; i < 9; ++i) {
            auto f = lib.getChildFile("a" + juce::String(i) + ".ogg");
            if (f.existsAsFile()) {
                atmosSamples_[static_cast<size_t>(i)] = SampleLibraryHelper::decodeAudioFile(f);
            }
            if (!atmosSamples_[static_cast<size_t>(i)].valid()) {
                atmosSamples_[static_cast<size_t>(i)] = SampleLibraryHelper::decodeOggMemory(
                    fallback[static_cast<size_t>(i)].first, fallback[static_cast<size_t>(i)].second);
            }
        }
    }
};

} // namespace tapechord
