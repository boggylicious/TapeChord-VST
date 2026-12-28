#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace tapechord {

// Jon Dattorro (1997) Lush Studio Plate / Modulated Hall Reverb
// Smooth, warm, dense stereo tail with zero metallic Freeverb ringing!
class DattorroPlateReverb {
public:
    void prepare(double sampleRate) {
        sr_ = std::max(22050.0, sampleRate);
        const double sc = sr_ / 29761.0; // Dattorro reference sample rate

        auto mkLen = [&](int refSamps) { return std::max(16, static_cast<int>(std::round(refSamps * sc)) + 16); };

        preDelay_.assign(static_cast<size_t>(std::max(64, static_cast<int>(sr_ * 0.035))), 0.0f);
        ap1_.init(mkLen(142));
        ap2_.init(mkLen(107));
        ap3_.init(mkLen(379));
        ap4_.init(mkLen(277));

        tAp1L_.init(mkLen(672) + 32);
        tDel1L_.init(mkLen(4453));
        tAp2L_.init(mkLen(1800));
        tDel2L_.init(mkLen(3720));

        tAp1R_.init(mkLen(908) + 32);
        tDel1R_.init(mkLen(4217));
        tAp2R_.init(mkLen(2656));
        tDel2R_.init(mkLen(3163));

        // Exact Dattorro stereo output tap offsets scaled to current sample rate
        tapL_[0] = static_cast<int>(266 * sc);
        tapL_[1] = static_cast<int>(2974 * sc);
        tapL_[2] = static_cast<int>(1913 * sc);
        tapL_[3] = static_cast<int>(1996 * sc);
        tapL_[4] = static_cast<int>(1990 * sc);
        tapL_[5] = static_cast<int>(187 * sc);
        tapL_[6] = static_cast<int>(1066 * sc);

        tapR_[0] = static_cast<int>(353 * sc);
        tapR_[1] = static_cast<int>(3627 * sc);
        tapR_[2] = static_cast<int>(1228 * sc);
        tapR_[3] = static_cast<int>(2673 * sc);
        tapR_[4] = static_cast<int>(2111 * sc);
        tapR_[5] = static_cast<int>(335 * sc);
        tapR_[6] = static_cast<int>(121 * sc);

        baseAp1L_ = static_cast<float>(672 * sc);
        baseAp1R_ = static_cast<float>(908 * sc);
        modExcursion_ = static_cast<float>(12.0 * sc);

        reset();
    }

    void reset() {
        std::fill(preDelay_.begin(), preDelay_.end(), 0.0f);
        preWrite_ = 0;
        ap1_.clear(); ap2_.clear(); ap3_.clear(); ap4_.clear();
        tAp1L_.clear(); tDel1L_.clear(); tAp2L_.clear(); tDel2L_.clear();
        tAp1R_.clear(); tDel1R_.clear(); tAp2R_.clear(); tDel2R_.clear();
        inLp_ = dampL_ = dampR_ = tankL_ = tankR_ = 0.0f;
        lfoPhase_ = 0.0f;
    }

    // Wet-only stereo plate render (caller blends dry + wet)
    void processStereo(float* bufL, float* bufR, int numSamples, float decayParam = 0.62f, float dampingParam = 0.58f) {
        const float decay = std::clamp(0.32f + decayParam * 0.52f, 0.25f, 0.86f);
        const float damp = std::clamp(dampingParam, 0.10f, 0.88f);
        const float inBw = 0.72f;
        const float lfoInc = static_cast<float>(0.68 / sr_);
        const int preLen = static_cast<int>(preDelay_.size());
        const int preOff = std::max(1, static_cast<int>(sr_ * 0.016)); // warm 16ms studio pre-delay

        for (int i = 0; i < numSamples; ++i) {
            float monoIn = 0.5f * (bufL[i] + bufR[i]);

            // Subtle 16ms pre-delay + warm input low-pass
            preDelay_[static_cast<size_t>(preWrite_)] = monoIn;
            int preRead = (preWrite_ - preOff + preLen) % preLen;
            float preOut = preDelay_[static_cast<size_t>(preRead)];
            preWrite_ = (preWrite_ + 1) % preLen;

            inLp_ += inBw * (preOut - inLp_);

            // 4 cascaded input diffusers
            float d = ap1_.process(inLp_, 0.75f);
            d = ap2_.process(d, 0.75f);
            d = ap3_.process(d, 0.625f);
            d = ap4_.process(d, 0.625f);

            // Smooth sinusoidal tank modulation (prevents metallic ringing!)
            lfoPhase_ += lfoInc;
            if (lfoPhase_ >= 1.0f) lfoPhase_ -= 1.0f;
            float modL = std::sin(6.2831853f * lfoPhase_) * modExcursion_;
            float modR = std::cos(6.2831853f * lfoPhase_) * modExcursion_;

            // Left tank half (fed by right tank cross-feedback)
            float xL = d + tankR_ * decay;
            xL = tAp1L_.processMod(xL, -0.70f, baseAp1L_ + modL);
            tDel1L_.write(xL);
            float d1L = tDel1L_.readEnd();
            dampL_ += (1.0f - damp) * (d1L - dampL_);
            float xL2 = tAp2L_.process(dampL_ * decay, 0.50f);
            tDel2L_.write(xL2);
            tankL_ = tDel2L_.readEnd();

            // Right tank half (fed by left tank cross-feedback)
            float xR = d + tankL_ * decay;
            xR = tAp1R_.processMod(xR, -0.70f, baseAp1R_ + modR);
            tDel1R_.write(xR);
            float d1R = tDel1R_.readEnd();
            dampR_ += (1.0f - damp) * (d1R - dampR_);
            float xR2 = tAp2R_.process(dampR_ * decay, 0.50f);
            tDel2R_.write(xR2);
            tankR_ = tDel2R_.readEnd();

            // Lush decorrelated stereo taps
            float outL = 0.6f * (
                tDel1R_.tap(tapL_[0]) + tDel1R_.tap(tapL_[1]) - tAp2R_.tap(tapL_[2])
                + tDel2R_.tap(tapL_[3]) - tDel1L_.tap(tapL_[4]) - tAp2L_.tap(tapL_[5])
                - tDel2L_.tap(tapL_[6])
            );
            float outR = 0.6f * (
                tDel1L_.tap(tapR_[0]) + tDel1L_.tap(tapR_[1]) - tAp2L_.tap(tapR_[2])
                + tDel2L_.tap(tapR_[3]) - tDel1R_.tap(tapR_[4]) - tAp2R_.tap(tapR_[5])
                - tDel2R_.tap(tapR_[6])
            );

            bufL[i] = std::isfinite(outL) ? outL : 0.0f;
            bufR[i] = std::isfinite(outR) ? outR : 0.0f;
        }
    }

private:
    struct DelayLine {
        std::vector<float> buf;
        int len = 1, w = 0;

        void init(int n) { len = std::max(8, n); buf.assign(static_cast<size_t>(len), 0.0f); w = 0; }
        void clear() { std::fill(buf.begin(), buf.end(), 0.0f); w = 0; }
        inline void write(float x) { buf[static_cast<size_t>(w)] = x; w = (w + 1) % len; }
        inline float readEnd() const { return buf[static_cast<size_t>(w)]; }
        inline float tap(int delaySamps) const {
            int d = std::clamp(delaySamps, 1, len - 1);
            int idx = (w - d + len) % len;
            return buf[static_cast<size_t>(idx)];
        }
        inline float readFrac(float delaySamps) const {
            float d = std::clamp(delaySamps, 1.0f, static_cast<float>(len - 2));
            float pos = static_cast<float>(w) - d;
            while (pos < 0.0f) pos += static_cast<float>(len);
            int i0 = static_cast<int>(pos) % len;
            int i1 = (i0 + 1) % len;
            float f = pos - std::floor(pos);
            return buf[static_cast<size_t>(i0)] * (1.0f - f) + buf[static_cast<size_t>(i1)] * f;
        }
        inline float process(float x, float g) {
            float delayed = buf[static_cast<size_t>(w)];
            float vn = x - g * delayed;
            buf[static_cast<size_t>(w)] = vn;
            w = (w + 1) % len;
            return delayed + g * vn;
        }
        inline float processMod(float x, float g, float modDelay) {
            float delayed = readFrac(modDelay);
            float vn = x - g * delayed;
            buf[static_cast<size_t>(w)] = vn;
            w = (w + 1) % len;
            return delayed + g * vn;
        }
    };

    double sr_ = 48000.0;
    std::vector<float> preDelay_;
    int preWrite_ = 0;
    DelayLine ap1_, ap2_, ap3_, ap4_;
    DelayLine tAp1L_, tDel1L_, tAp2L_, tDel2L_;
    DelayLine tAp1R_, tDel1R_, tAp2R_, tDel2R_;
    int tapL_[7]{}, tapR_[7]{};
    float baseAp1L_ = 672.0f, baseAp1R_ = 908.0f, modExcursion_ = 12.0f;
    float inLp_ = 0.0f, dampL_ = 0.0f, dampR_ = 0.0f, tankL_ = 0.0f, tankR_ = 0.0f;
    float lfoPhase_ = 0.0f;
};

} // namespace tapechord
