#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <vector>

namespace tapechord {

struct DecodedSample {
    std::vector<float> L, R;
    double sampleRate = 48000.0;
    int rootMidi = 60;
    int velLayer = 0; // 0 = soft, 1 = loud
    int rrIndex = 0;  // 0 or 1
    bool valid() const { return !L.empty() && L.size() == R.size(); }
};

struct SampleLibraryHelper {
    static juce::File findLibraryDir() {
        if (auto env = juce::SystemStats::getEnvironmentVariable("TAPECHORD_LIBRARY_DIR", {}); env.isNotEmpty()) {
            juce::File f(env);
            if (f.isDirectory()) return f;
        }

        // 1. Inside plugin bundle Resources/Library
        auto exe = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
        for (int up = 1; up <= 4; ++up) {
            auto dir = exe;
            for (int k = 0; k < up; ++k) dir = dir.getParentDirectory();
            auto resLib = dir.getChildFile("Resources").getChildFile("Library");
            if (resLib.isDirectory()) return resLib;
            auto directLib = dir.getChildFile("Library");
            if (directLib.isDirectory() && directLib.getChildFile("Keys").isDirectory()) return directLib;
        }

        // 2. User Application Data (macOS ~/Library/Application Support & Windows %APPDATA%)
        auto userAppData = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
        auto userLib = userAppData.getChildFile("Application Support")
                                  .getChildFile("Antigravity Audio")
                                  .getChildFile("TapeChord")
                                  .getChildFile("Library");
        if (userLib.isDirectory()) return userLib;
        auto userLibAlt = userAppData.getChildFile("Antigravity Audio")
                                     .getChildFile("TapeChord")
                                     .getChildFile("Library");
        if (userLibAlt.isDirectory()) return userLibAlt;

        // 3. System / Common Application Data (Windows C:\ProgramData & macOS /Library)
        auto commonAppData = juce::File::getSpecialLocation(juce::File::commonApplicationDataDirectory);
        auto commonLib = commonAppData.getChildFile("Antigravity Audio")
                                      .getChildFile("TapeChord")
                                      .getChildFile("Library");
        if (commonLib.isDirectory()) return commonLib;

        // 4. macOS System Application Support (/Library/Application Support/Antigravity Audio/TapeChord/Library)
        juce::File sysLib("/Library/Application Support/Antigravity Audio/TapeChord/Library");
        if (sysLib.isDirectory()) return sysLib;

        // 5. Windows Common Files fallback (C:\Program Files\Common Files\Antigravity Audio\TapeChord\Library)
        auto commonFiles = juce::File::getSpecialLocation(juce::File::globalApplicationsDirectory)
                               .getChildFile("Common Files")
                               .getChildFile("Antigravity Audio")
                               .getChildFile("TapeChord")
                               .getChildFile("Library");
        if (commonFiles.isDirectory()) return commonFiles;

        // 6. Linux / Dev fallback
        juce::File devLib("/home/antigravity/LoFi-VST-Generator/TapeChord-VST/Library");
        if (devLib.isDirectory()) return devLib;

        return {};
    }

    static DecodedSample decodeOggMemory(const void* data, int size, int rootMidi = 60) {
        DecodedSample out;
        out.rootMidi = rootMidi;
        if (!data || size <= 0) return out;
        juce::OggVorbisAudioFormat ogg;
        auto stream = std::make_unique<juce::MemoryInputStream>(data, static_cast<size_t>(size), false);
        std::unique_ptr<juce::AudioFormatReader> reader(ogg.createReaderFor(stream.release(), true));
        return readFromReader(reader.get(), rootMidi);
    }

    static DecodedSample decodeAudioFile(const juce::File& file, int rootMidi = 60, int velLayer = 0, int rrIndex = 0) {
        DecodedSample out;
        out.rootMidi = rootMidi;
        out.velLayer = velLayer;
        out.rrIndex = rrIndex;
        if (!file.existsAsFile()) return out;

        juce::OggVorbisAudioFormat ogg;
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatReader> reader;
        if (file.hasFileExtension(".ogg"))
            reader.reset(ogg.createReaderFor(new juce::FileInputStream(file), true));
        else if (file.hasFileExtension(".wav"))
            reader.reset(wav.createReaderFor(new juce::FileInputStream(file), true));
        else
            return out;

        out = readFromReader(reader.get(), rootMidi);
        out.velLayer = velLayer;
        out.rrIndex = rrIndex;
        return out;
    }

    static std::vector<DecodedSample> loadKeyBank(const juce::File& bankDir) {
        std::vector<DecodedSample> bank;
        if (!bankDir.isDirectory()) return bank;
        auto files = bankDir.findChildFiles(juce::File::findFiles, false, "*.ogg");
        files.sort();
        for (const auto& f : files) {
            auto name = f.getFileNameWithoutExtension(); // e.g., n60_v0 or n60_v1_r0 or n40_r1
            if (!name.startsWithChar('n')) continue;
            auto tokens = juce::StringArray::fromTokens(name, "_", "");
            if (tokens.isEmpty()) continue;
            int midi = tokens[0].substring(1).getIntValue();
            int vl = 0, rr = 0;
            for (int i = 1; i < tokens.size(); ++i) {
                if (tokens[i].startsWithChar('v')) vl = tokens[i].substring(1).getIntValue();
                else if (tokens[i].startsWithChar('r')) rr = tokens[i].substring(1).getIntValue();
            }
            auto ds = decodeAudioFile(f, midi, vl, rr);
            if (ds.valid()) bank.push_back(std::move(ds));
        }
        return bank;
    }

    static const DecodedSample* pickVelocityAndRR(
        const std::vector<DecodedSample>& bank, int midi, float vel, int rrToggle)
    {
        if (bank.empty()) return nullptr;
        int wantVel = (vel >= 0.62f) ? 1 : 0;
        int wantRR = rrToggle & 1;

        const DecodedSample* best = nullptr;
        int bestScore = 999999;
        for (const auto& s : bank) {
            if (!s.valid()) continue;
            int pitchDist = std::abs(midi - s.rootMidi);
            int score = pitchDist * 100
                      + (s.velLayer == wantVel ? 0 : 25)
                      + (s.rrIndex == wantRR ? 0 : 8);
            if (score < bestScore) {
                bestScore = score;
                best = &s;
            }
        }
        return best;
    }

private:
    static DecodedSample readFromReader(juce::AudioFormatReader* reader, int rootMidi) {
        DecodedSample out;
        out.rootMidi = rootMidi;
        if (!reader || reader->lengthInSamples <= 0) return out;

        const int numSamples = static_cast<int>(std::min<juce::int64>(reader->lengthInSamples, 48000 * 24));
        const int numCh = std::max(1, static_cast<int>(reader->numChannels));
        juce::AudioBuffer<float> tmp(numCh, numSamples);
        reader->read(&tmp, 0, numSamples, 0, true, true);

        out.sampleRate = reader->sampleRate;
        out.L.resize(static_cast<size_t>(numSamples));
        out.R.resize(static_cast<size_t>(numSamples));
        const float* srcL = tmp.getReadPointer(0);
        const float* srcR = (numCh >= 2) ? tmp.getReadPointer(1) : srcL;
        std::copy(srcL, srcL + numSamples, out.L.begin());
        std::copy(srcR, srcR + numSamples, out.R.begin());
        return out;
    }
};

} // namespace tapechord
