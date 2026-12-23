#pragma once

#include "../Theory/PatternGenerator.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

namespace tapechord {

enum class ExportTarget { Chords, Guitar, Bass, Drums, All };

class MidiExporter {
public:
    static constexpr short kPpq = 960;
    static constexpr double kTicksPer16th = kPpq / 4.0;

    static juce::File writeTempMidiFile(
        const FullPattern& pat,
        const PatternConfig& cfg,
        double bpm,
        const juce::String& kitId,
        ExportTarget target)
    {
        juce::MidiFile midiFile;
        midiFile.setTicksPerQuarterNote(kPpq);

        const double totalTicks = static_cast<double>(pat.bars) * 16.0 * kTicksPer16th;
        const auto addMeta = [&](juce::MidiMessageSequence& seq, const juce::String& trackName, bool withTempo) {
            seq.addEvent(juce::MidiMessage::textMetaEvent(0x03, trackName), 0.0);
            if (withTempo) {
                int mpqn = static_cast<int>(std::round(60000000.0 / std::clamp(bpm, 40.0, 220.0)));
                seq.addEvent(juce::MidiMessage::tempoMetaEvent(mpqn), 0.0);
                seq.addEvent(juce::MidiMessage::timeSignatureMetaEvent(4, 4), 0.0);
            }
        };

        const auto swingTicks = [&](int step16) -> double {
            return (step16 % 2 == 1) ? kTicksPer16th * ((cfg.swing - 50.0) / 50.0) * 0.65 : 0.0;
        };
        const auto msToTicks = [&](double ms) -> double {
            return (ms / 1000.0) * (bpm / 60.0) * static_cast<double>(kPpq);
        };

        auto buildSeqFromEvents = [&](const std::vector<NoteEvent>& events, int channel, const juce::String& name, bool withTempo) {
            juce::MidiMessageSequence seq;
            addMeta(seq, name, withTempo);
            for (const auto& ev : events) {
                double tOn = (static_cast<double>(ev.bar) * 16.0 + static_cast<double>(ev.step)) * kTicksPer16th
                             + swingTicks(ev.step) + msToTicks(ev.offsetMs);
                tOn = std::clamp(tOn, 0.0, totalTicks - 20.0);
                double tOff = std::clamp(tOn + static_cast<double>(ev.durSteps) * kTicksPer16th, tOn + 20.0, totalTicks - 2.0);
                int pitch = std::clamp(ev.midi, 0, 127);
                uint8_t vel = static_cast<uint8_t>(std::clamp(static_cast<int>(std::round(ev.velocity * 127.0f)), 1, 127));
                seq.addEvent(juce::MidiMessage::noteOn(channel, pitch, vel), tOn);
                seq.addEvent(juce::MidiMessage::noteOff(channel, pitch), tOff);
            }
            seq.addEvent(juce::MidiMessage::endOfTrack(), totalTicks);
            seq.sort();
            seq.updateMatchedPairs();
            return seq;
        };

        auto buildDrumSeq = [&](bool withTempo) {
            juce::MidiMessageSequence seq;
            addMeta(seq, "Drums & Foley", withTempo);
            for (int bar = 0; bar < pat.bars; ++bar) {
                bool isTurn = ((bar + 1) % 4 == 0);
                for (int s = 0; s < 16; ++s) {
                    for (int lane = 0; lane < kNumDrumLanes; ++lane) {
                        float v = pat.drumGrid[lane][s];
                        if (isTurn && lane == 1 && s == 15 && v <= 0.01f && cfg.drumStyle != DSTYLE_HALFTIME) v = 0.34f;
                        if (isTurn && lane == 6 && s == 14 && v <= 0.01f && (cfg.drumStyle == DSTYLE_BOSSA || cfg.drumStyle == DSTYLE_MEDIEVAL)) v = 0.56f;
                        if (v > 0.01f) {
                            double pocket = (lane == 1 || lane == 2) ? msToTicks(cfg.snareLateMs) : 0.0;
                            double tOn = std::clamp((static_cast<double>(bar) * 16.0 + static_cast<double>(s)) * kTicksPer16th
                                                    + swingTicks(s) + pocket, 0.0, totalTicks - 20.0);
                            double tOff = std::min(totalTicks - 2.0, tOn + kTicksPer16th * 0.75);
                            uint8_t vel = static_cast<uint8_t>(std::clamp(static_cast<int>(std::round(v * 127.0f)), 1, 127));
                            int gmNote = kDrumLanes[lane].gmMidiNote;
                            seq.addEvent(juce::MidiMessage::noteOn(10, gmNote, vel), tOn);
                            seq.addEvent(juce::MidiMessage::noteOff(10, gmNote), tOff);
                        }
                    }
                }
            }
            seq.addEvent(juce::MidiMessage::endOfTrack(), totalTicks);
            seq.sort();
            seq.updateMatchedPairs();
            return seq;
        };

        juce::String suffix = "all";
        int smfFormat = 0;
        switch (target) {
            case ExportTarget::Chords:
                midiFile.addTrack(buildSeqFromEvents(pat.keysEvents, 1, "Chords", true));
                suffix = "chords";
                break;
            case ExportTarget::Guitar:
                midiFile.addTrack(buildSeqFromEvents(pat.guitarEvents, 2, "LoFi Guitar", true));
                suffix = "guitar";
                break;
            case ExportTarget::Bass:
                midiFile.addTrack(buildSeqFromEvents(pat.bassEvents, 3, "LoFi Bass", true));
                suffix = "bass";
                break;
            case ExportTarget::Drums:
                midiFile.addTrack(buildDrumSeq(true));
                suffix = "drums";
                break;
            case ExportTarget::All:
            default:
                smfFormat = 1;
                midiFile.addTrack(buildSeqFromEvents(pat.keysEvents, 1, "Chords", true));
                midiFile.addTrack(buildSeqFromEvents(pat.guitarEvents, 2, "LoFi Guitar", false));
                midiFile.addTrack(buildSeqFromEvents(pat.bassEvents, 3, "LoFi Bass", false));
                midiFile.addTrack(buildDrumSeq(false));
                suffix = "all_4tracks";
                break;
        }

        auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("TapeChord_MIDI");
        tempDir.createDirectory();
        juce::String keyStr = juce::String(kNoteNames[cfg.key % 12]).replace("#", "s");
        juce::String fileName = "TapeChord_" + kitId + "_" + keyStr + "_"
                                + juce::String(pat.bars) + "bars_"
                                + juce::String(static_cast<int>(std::round(bpm))) + "bpm_"
                                + suffix + ".mid";
        auto outFile = tempDir.getChildFile(fileName);
        if (outFile.existsAsFile()) outFile.deleteFile();
        if (auto stream = outFile.createOutputStream()) {
            midiFile.writeTo(*stream, smfFormat);
            stream->flush();
        }
        return outFile;
    }
};

} // namespace tapechord
