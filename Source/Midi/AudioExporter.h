#pragma once

#include "../Theory/PatternGenerator.h"
#include "../DSP/LoFiSynthEngine.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <algorithm>
#include <cmath>
#include <memory>

namespace tapechord {

enum class AudioExportTarget { FullMix, Keys, Guitar, Bass, Drums, Atmos };

// Offline 24-bit Stereo WAV Loop Renderer (synced to DAW BPM & Sample Rate, with ALL 10 Tape FX + Dattorro Reverb baked in!)
class AudioExporter {
public:
    static juce::File renderTempWavLoop(
        const FullPattern& pat,
        const PatternConfig& cfg,
        SynthParams sp,
        double sampleRate,
        const juce::String& kitId,
        AudioExportTarget target)
    {
        if (pat.bars <= 0) return {};

        const double sr = std::clamp(sampleRate, 44100.0, 96000.0);
        const double bpm = std::clamp(sp.bpm, 40.0, 220.0);
        const double stepDurSec = (60.0 / bpm) / 4.0;
        const int stepsPerBar = 16;
        const int totalSteps = pat.bars * stepsPerBar;
        const int loopSamples = static_cast<int>(std::round(static_cast<double>(totalSteps) * stepDurSec * sr));

        // 1-bar seamless preroll so reverb, tape echo, and ambiences wrap smoothly at bar 1!
        const int prerollSteps = stepsPerBar;
        const int prerollSamples = static_cast<int>(std::round(static_cast<double>(prerollSteps) * stepDurSec * sr));

        // Isolate stem if requested (preserving ALL 10 Tape FX!)
        if (target != AudioExportTarget::FullMix) {
            sp.muteKeys   = (target != AudioExportTarget::Keys);
            sp.muteGuitar = (target != AudioExportTarget::Guitar);
            sp.muteBass   = (target != AudioExportTarget::Bass);
            sp.muteDrums  = (target != AudioExportTarget::Drums);
            sp.muteAtmos  = (target != AudioExportTarget::Atmos);
        }
        sp.isTransportPlaying = true;

        LoFiSynthEngine offlineSynth;
        constexpr int kBlock = 512;
        offlineSynth.prepare(sr, kBlock);

        juce::AudioBuffer<float> output(2, loopSamples);
        output.clear();
        juce::AudioBuffer<float> blockBuf(2, kBlock);

        const double stepsPerSample = (bpm / 60.0) * 4.0 / sr;
        const int totalRenderSamples = prerollSamples + loopSamples;
        int lastStep = -1;

        auto triggerStep = [&](int wrappedStep) {
            int bar = (wrappedStep / 16) % pat.bars;
            int s16 = wrappedStep % 16;
            float dur16 = static_cast<float>(stepDurSec);

            for (const auto& ev : pat.keysEvents)
                if (ev.bar == bar && ev.step == s16)
                    offlineSynth.triggerKeys(ev.midi, ev.velocity, ev.durSteps * dur16, sp.keysPreset, std::max(0.0f, ev.offsetMs));

            for (const auto& ev : pat.guitarEvents)
                if (ev.bar == bar && ev.step == s16)
                    offlineSynth.triggerGuitar(ev.midi, ev.velocity, ev.durSteps * dur16, sp.guitarPreset, std::max(0.0f, ev.offsetMs));

            for (const auto& ev : pat.bassEvents)
                if (ev.bar == bar && ev.step == s16)
                    offlineSynth.triggerBass(ev.midi, ev.velocity, ev.durSteps * dur16, sp.bassPreset, std::max(0.0f, ev.offsetMs));

            bool isTurn = ((bar + 1) % 4 == 0);
            for (int lane = 0; lane < kNumDrumLanes; ++lane) {
                float v = pat.drumGrid[static_cast<size_t>(lane)][static_cast<size_t>(s16)];
                if (isTurn && lane == 1 && s16 == 15 && v <= 0.01f && cfg.drumStyle != DSTYLE_HALFTIME) v = 0.34f;
                if (isTurn && lane == 6 && s16 == 14 && v <= 0.01f && (cfg.drumStyle == DSTYLE_BOSSA || cfg.drumStyle == DSTYLE_MEDIEVAL)) v = 0.56f;
                if (v > 0.01f) {
                    float pocketMs = (lane == 1 || lane == 2) ? std::max(0.0f, cfg.snareLateMs) : 0.0f;
                    offlineSynth.triggerDrum(lane, v, sp.drumStyle, sp.fxDuck, pocketMs);
                }
            }
        };

        int sampleCursor = 0;
        while (sampleCursor < totalRenderSamples) {
            int n = std::min(kBlock, totalRenderSamples - sampleCursor);
            double startStep = static_cast<double>(sampleCursor) * stepsPerSample;
            double endStep = static_cast<double>(sampleCursor + n) * stepsPerSample;
            int firstS = static_cast<int>(std::floor(startStep));
            int lastS = static_cast<int>(std::floor(endStep));
            for (int st = firstS; st <= lastS; ++st) {
                if (st != lastStep) {
                    // During preroll play the last bar of the pattern so turnaround tail enters bar 0 naturally!
                    int logicalStep = (st < prerollSteps)
                        ? (totalSteps - prerollSteps + st)
                        : ((st - prerollSteps) % totalSteps);
                    triggerStep(((logicalStep % totalSteps) + totalSteps) % totalSteps);
                    lastStep = st;
                }
            }

            blockBuf.setSize(2, n, false, false, true);
            blockBuf.clear();
            offlineSynth.processBlock(blockBuf, sp);

            if (sampleCursor + n > prerollSamples) {
                int srcStart = std::max(0, prerollSamples - sampleCursor);
                int dstStart = std::max(0, sampleCursor - prerollSamples);
                int count = std::min(n - srcStart, loopSamples - dstStart);
                if (count > 0) {
                    output.copyFrom(0, dstStart, blockBuf, 0, srcStart, count);
                    output.copyFrom(1, dstStart, blockBuf, 1, srcStart, count);
                }
            }
            sampleCursor += n;
        }

        // Micro 3ms edge fade so loop NEVER clicks when looped in Ableton!
        int fadeSamps = std::min(static_cast<int>(sr * 0.003), loopSamples / 4);
        for (int i = 0; i < fadeSamps; ++i) {
            float g = static_cast<float>(i) / static_cast<float>(fadeSamps);
            for (int ch = 0; ch < 2; ++ch) {
                output.setSample(ch, i, output.getSample(ch, i) * g);
                output.setSample(ch, loopSamples - 1 - i, output.getSample(ch, loopSamples - 1 - i) * g);
            }
        }

        const char* suffix = "FULL_FX";
        switch (target) {
            case AudioExportTarget::Keys:   suffix = "Keys_FX"; break;
            case AudioExportTarget::Guitar: suffix = "Guitar_FX"; break;
            case AudioExportTarget::Bass:   suffix = "Bass_FX"; break;
            case AudioExportTarget::Drums:  suffix = "Drums_FX"; break;
            case AudioExportTarget::Atmos:  suffix = "Atmos"; break;
            default: break;
        }

        juce::String keyStr = juce::String(kNoteNames[static_cast<size_t>(cfg.key % 12)]).replace("#", "s");
        juce::String fname = "TapeChord_" + kitId + "_" + keyStr + "_"
            + juce::String(static_cast<int>(std::round(bpm))) + "bpm_"
            + juce::String(pat.bars) + "bars_" + suffix + ".wav";

        auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("TapeChord_Audio");
        dir.createDirectory();
        auto outFile = dir.getChildFile(fname);
        outFile.deleteFile();

        juce::WavAudioFormat wav;
        if (auto stream = std::unique_ptr<juce::FileOutputStream>(outFile.createOutputStream())) {
            std::unique_ptr<juce::AudioFormatWriter> writer(
                wav.createWriterFor(stream.get(), sr, 2, 24, {}, 0));
            if (writer) {
                stream.release(); // writer owns stream now
                writer->writeFromAudioSampleBuffer(output, 0, loopSamples);
            }
        }
        return outFile;
    }
};

} // namespace tapechord
