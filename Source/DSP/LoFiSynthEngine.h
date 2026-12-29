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
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace tapechord {

struct SynthParams {
    float masterVol = 0.88f;
    float keysVol = 0.78f, guitarVol = 0.72f, bassVol = 0.82f, drumsVol = 0.84f, atmosVol = 0.50f;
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

using SampleBank = std::vector<DecodedSample>;
using SampleBankPtr = std::shared_ptr<const SampleBank>;

static constexpr int kNumUltraDrumKits = 4; // bossa, lofi, panda, studio

struct DrumKitBank {
    // Up to 4 velocity layers x 4 round-robins per lane (192 samples/kit!)
    std::array<std::array<std::array<DecodedSample, 4>, 4>, kNumDrumLanes> lanes;
    std::array<int, kNumDrumLanes> maxVel{};
    std::array<int, kNumDrumLanes> maxRR{};
    bool valid = false;
};
using DrumKitPtr = std::shared_ptr<const DrumKitBank>;

// Lazy-loaded, process-wide shared Ultra Studio 48kHz FLAC Library!
// Supports UserLibrary/ overrides so users can drop in custom WAV/FLAC drum kits or instruments.
class SharedStudioLibrary {
public:
    static SharedStudioLibrary& get() {
        static SharedStudioLibrary instance;
        return instance;
    }

    bool hasExternalLibrary() const { return libDir_.isDirectory(); }

    SampleBankPtr getKeysBank(const std::string& name) {
        std::lock_guard<std::mutex> lk(mtx_);
        auto it = keysCache_.find(name);
        if (it != keysCache_.end()) return it->second;

        auto bank = std::make_shared<SampleBank>();
        // 1. UserLibrary override first
        if (userDir_.isDirectory())
            *bank = SampleLibraryHelper::loadKeyBank(userDir_.getChildFile("Keys").getChildFile(name));
        // 2. Main Ultra Studio Library
        if (bank->empty() && libDir_.isDirectory())
            *bank = SampleLibraryHelper::loadKeyBank(libDir_.getChildFile("Keys").getChildFile(name));
        // 3. Alias fallbacks (e.g. legacy v3 folder names)
        if (bank->empty() && libDir_.isDirectory()) {
            if (name == "felt_piano" || name == "grand_piano")
                *bank = SampleLibraryHelper::loadKeyBank(libDir_.getChildFile("Keys/piano"));
            else if (name == "mello_tape")
                *bank = SampleLibraryHelper::loadKeyBank(libDir_.getChildFile("Keys/strings"));
        }
        // 4. Compact embedded fallback if external library missing
        if (bank->empty()) {
            if (name == "felt_piano" || name == "grand_piano" || name == "cp80") {
                addEmb(*bank, TapeChordAudio::piano_48_ogg, TapeChordAudio::piano_48_oggSize, 48);
                addEmb(*bank, TapeChordAudio::piano_57_ogg, TapeChordAudio::piano_57_oggSize, 57);
                addEmb(*bank, TapeChordAudio::piano_60_ogg, TapeChordAudio::piano_60_oggSize, 60);
                addEmb(*bank, TapeChordAudio::piano_69_ogg, TapeChordAudio::piano_69_oggSize, 69);
            } else if (name == "kalimba" || name == "marimba") {
                addEmb(*bank, TapeChordAudio::kalimba_47_ogg, TapeChordAudio::kalimba_47_oggSize, 47);
                addEmb(*bank, TapeChordAudio::kalimba_54_ogg, TapeChordAudio::kalimba_54_oggSize, 54);
                addEmb(*bank, TapeChordAudio::kalimba_61_ogg, TapeChordAudio::kalimba_61_oggSize, 61);
                addEmb(*bank, TapeChordAudio::kalimba_69_ogg, TapeChordAudio::kalimba_69_oggSize, 69);
            } else if (name == "harp") {
                addEmb(*bank, TapeChordAudio::harp_48_ogg, TapeChordAudio::harp_48_oggSize, 48);
                addEmb(*bank, TapeChordAudio::harp_58_ogg, TapeChordAudio::harp_58_oggSize, 58);
                addEmb(*bank, TapeChordAudio::harp_60_ogg, TapeChordAudio::harp_60_oggSize, 60);
                addEmb(*bank, TapeChordAudio::harp_70_ogg, TapeChordAudio::harp_70_oggSize, 70);
            } else if (name == "rhodes" || name == "wurli" || name == "pianet") {
                addEmb(*bank, TapeChordAudio::rhodes_45_ogg, TapeChordAudio::rhodes_45_oggSize, 45);
                addEmb(*bank, TapeChordAudio::rhodes_55_ogg, TapeChordAudio::rhodes_55_oggSize, 55);
                addEmb(*bank, TapeChordAudio::rhodes_62_ogg, TapeChordAudio::rhodes_62_oggSize, 62);
                addEmb(*bank, TapeChordAudio::rhodes_71_ogg, TapeChordAudio::rhodes_71_oggSize, 71);
            }
        }
        keysCache_[name] = bank;
        return bank;
    }

    SampleBankPtr getGuitarBank(const std::string& name) {
        std::lock_guard<std::mutex> lk(mtx_);
        auto it = guitarCache_.find(name);
        if (it != guitarCache_.end()) return it->second;

        auto bank = std::make_shared<SampleBank>();
        if (userDir_.isDirectory())
            *bank = SampleLibraryHelper::loadKeyBank(userDir_.getChildFile("Guitars").getChildFile(name));
        if (bank->empty() && libDir_.isDirectory())
            *bank = SampleLibraryHelper::loadKeyBank(libDir_.getChildFile("Guitars").getChildFile(name));
        if (bank->empty() && libDir_.isDirectory()) {
            if (name == "nylon_bossa")
                *bank = SampleLibraryHelper::loadKeyBank(libDir_.getChildFile("Guitars/acoustic"));
            else
                *bank = SampleLibraryHelper::loadKeyBank(libDir_.getChildFile("Guitars/electric"));
        }
        if (bank->empty()) {
            addEmb(*bank, TapeChordAudio::gtr_52_ogg, TapeChordAudio::gtr_52_oggSize, 52);
            addEmb(*bank, TapeChordAudio::gtr_57_ogg, TapeChordAudio::gtr_57_oggSize, 57);
            addEmb(*bank, TapeChordAudio::gtr_62_ogg, TapeChordAudio::gtr_62_oggSize, 62);
            addEmb(*bank, TapeChordAudio::gtr_67_ogg, TapeChordAudio::gtr_67_oggSize, 67);
        }
        guitarCache_[name] = bank;
        return bank;
    }

    SampleBankPtr getBassBank(const std::string& name) {
        std::lock_guard<std::mutex> lk(mtx_);
        auto it = bassCache_.find(name);
        if (it != bassCache_.end()) return it->second;

        auto bank = std::make_shared<SampleBank>();
        if (userDir_.isDirectory())
            *bank = SampleLibraryHelper::loadKeyBank(userDir_.getChildFile("Bass").getChildFile(name));
        if (bank->empty() && libDir_.isDirectory())
            *bank = SampleLibraryHelper::loadKeyBank(libDir_.getChildFile("Bass").getChildFile(name));
        if (bank->empty() && libDir_.isDirectory()) {
            if (name == "pbass_warm" || name == "vintage_elec")
                *bank = SampleLibraryHelper::loadKeyBank(libDir_.getChildFile("Bass/electric"));
            else
                *bank = SampleLibraryHelper::loadKeyBank(libDir_.getChildFile("Bass/upright"));
        }
        if (bank->empty()) {
            addEmb(*bank, TapeChordAudio::bass_39_ogg, TapeChordAudio::bass_39_oggSize, 39);
            addEmb(*bank, TapeChordAudio::bass_43_ogg, TapeChordAudio::bass_43_oggSize, 43);
            addEmb(*bank, TapeChordAudio::bass_46_ogg, TapeChordAudio::bass_46_oggSize, 46);
            addEmb(*bank, TapeChordAudio::bass_50_ogg, TapeChordAudio::bass_50_oggSize, 50);
        }
        bassCache_[name] = bank;
        return bank;
    }

    DrumKitPtr getDrumKit(int kitIndex) {
        int k = std::clamp(kitIndex, 0, kNumUltraDrumKits - 1);
        std::lock_guard<std::mutex> lk(mtx_);
        if (drumCache_[static_cast<size_t>(k)]) return drumCache_[static_cast<size_t>(k)];

        static const char* kKitDirs[kNumUltraDrumKits] = { "bossa", "lofi", "panda", "studio" };
        auto kit = std::make_shared<DrumKitBank>();
        int loadedCount = 0;

        auto tryLoadDir = [&](const juce::File& kDir) {
            if (!kDir.isDirectory()) return;
            for (int l = 0; l < kNumDrumLanes; ++l) {
                for (int v = 0; v < 4; ++v) {
                    for (int r = 0; r < 4; ++r) {
                        if (kit->lanes[static_cast<size_t>(l)][static_cast<size_t>(v)][static_cast<size_t>(r)].valid())
                            continue;
                        auto stem = juce::String::formatted("l%02d_v%d_r%d", l, v, r);
                        auto f = SampleLibraryHelper::findAudioStem(kDir, stem);
                        if (f.existsAsFile()) {
                            auto ds = SampleLibraryHelper::decodeAudioFile(f, 60, v, r);
                            if (ds.valid()) {
                                kit->lanes[static_cast<size_t>(l)][static_cast<size_t>(v)][static_cast<size_t>(r)] = std::move(ds);
                                if (v > kit->maxVel[static_cast<size_t>(l)]) kit->maxVel[static_cast<size_t>(l)] = v;
                                if (r > kit->maxRR[static_cast<size_t>(l)]) kit->maxRR[static_cast<size_t>(l)] = r;
                                ++loadedCount;
                            }
                        }
                    }
                }
            }
        };

        // 1. User custom drum kit override first!
        if (userDir_.isDirectory())
            tryLoadDir(userDir_.getChildFile("Drums").getChildFile(kKitDirs[k]));
        // 2. Main Ultra Studio Drum Kit
        if (libDir_.isDirectory()) {
            tryLoadDir(libDir_.getChildFile("Drums").getChildFile(kKitDirs[k]));
            // Legacy fallback if panda/ doesn't exist yet (fall back to rusty/ or lofi/)
            if (loadedCount == 0 && k == 2)
                tryLoadDir(libDir_.getChildFile("Drums/rusty"));
        }

        kit->valid = (loadedCount >= 24);
        drumCache_[static_cast<size_t>(k)] = kit;
        return kit;
    }

    const DecodedSample& getFallbackDrum(int lane) const {
        return fallbackDrums_[static_cast<size_t>(std::clamp(lane, 0, kNumDrumLanes - 1))];
    }

    static std::string keysBankNameForPreset(int preset) {
        switch (preset) {
            case 0:  return "rhodes";
            case 1:  return "cp80";
            case 2:  return "wurli";
            case 3:  return "felt_piano";
            case 4:  return "grand_piano";
            case 5:  return "pianet";
            case 6:  return "mello_tape";
            case 7:  return "organ";
            case 8:  return "mello_tape"; // Warm Juno Lo-Fi Pad blends real Mello Tape + silky analog warmth
            case 9:  return "harp";
            case 10: return "marimba";
            case 11: return "kalimba";
            case 12: return "kalimba";
            case 13: return "marimba";    // Music Box (+1 oct crystal overtone)
            default: return "rhodes";
        }
    }

    static std::string guitarBankNameForPreset(int preset) {
        switch (preset) {
            case 0:
            case 3:  return "nylon_bossa";
            case 1:
            case 5:
            case 6:  return "jazz_archtop";
            case 2:
            case 4:
            default: return "clean_lofi";
        }
    }

    static std::string bassBankNameForPreset(int preset) {
        switch (preset) {
            case 0:
            case 3:  return "upright";
            case 1:  return "pbass_warm";
            case 5:  return "vintage_elec";
            default: return ""; // Pure analog-modeled sub / Moog tape bass
        }
    }

    static int drumKitIndexForStyle(int drumStyle) {
        switch (drumStyle) {
            case DSTYLE_BOSSA:
            case DSTYLE_MEDIEVAL:  return 0; // bossa (Rio Bossa Brushes)
            case DSTYLE_DILLA:
            case DSTYLE_BOOMBAP:
            case DSTYLE_LOFIHOUSE: return 1; // lofi (Dusty MPC / J Dilla)
            case DSTYLE_SLEEPY:
            case DSTYLE_FOLEY:
            case DSTYLE_HALFTIME:  return 2; // panda (Sleepy Vinyl Lo-Fi)
            case DSTYLE_CITYPOP:
            case DSTYLE_DUB:
            default:               return 3; // studio (Warm Vintage Studio)
        }
    }

private:
    SharedStudioLibrary() {
        libDir_ = SampleLibraryHelper::findLibraryDir();
        userDir_ = SampleLibraryHelper::findUserLibraryDir();
        // Fast tiny embedded fallback drum kit
        fallbackDrums_[0]  = SampleLibraryHelper::decodeOggMemory(TapeChordAudio::drum_kick_ogg,   TapeChordAudio::drum_kick_oggSize);
        fallbackDrums_[1]  = SampleLibraryHelper::decodeOggMemory(TapeChordAudio::drum_snare_ogg,  TapeChordAudio::drum_snare_oggSize);
        fallbackDrums_[2]  = SampleLibraryHelper::decodeOggMemory(TapeChordAudio::drum_rim_ogg,    TapeChordAudio::drum_rim_oggSize);
        fallbackDrums_[3]  = SampleLibraryHelper::decodeOggMemory(TapeChordAudio::drum_chh_ogg,    TapeChordAudio::drum_chh_oggSize);
        fallbackDrums_[4]  = SampleLibraryHelper::decodeOggMemory(TapeChordAudio::drum_ohh_ogg,    TapeChordAudio::drum_ohh_oggSize);
        fallbackDrums_[5]  = SampleLibraryHelper::decodeOggMemory(TapeChordAudio::drum_shaker_ogg, TapeChordAudio::drum_shaker_oggSize);
        fallbackDrums_[6]  = SampleLibraryHelper::decodeOggMemory(TapeChordAudio::drum_bongo_ogg,  TapeChordAudio::drum_bongo_oggSize);
        fallbackDrums_[7]  = SampleLibraryHelper::decodeOggMemory(TapeChordAudio::drum_brush_ogg,  TapeChordAudio::drum_brush_oggSize);
        fallbackDrums_[8]  = SampleLibraryHelper::decodeOggMemory(TapeChordAudio::drum_snap_ogg,   TapeChordAudio::drum_snap_oggSize);
        fallbackDrums_[9]  = SampleLibraryHelper::decodeOggMemory(TapeChordAudio::drum_wood_ogg,   TapeChordAudio::drum_wood_oggSize);
        fallbackDrums_[10] = SampleLibraryHelper::decodeOggMemory(TapeChordAudio::drum_paper_ogg,  TapeChordAudio::drum_paper_oggSize);
        fallbackDrums_[11] = SampleLibraryHelper::decodeOggMemory(TapeChordAudio::drum_click_ogg,  TapeChordAudio::drum_click_oggSize);
    }

    static void addEmb(SampleBank& bank, const void* data, int size, int midi) {
        auto s = SampleLibraryHelper::decodeOggMemory(data, size, midi);
        if (s.valid()) bank.push_back(std::move(s));
    }

    juce::File libDir_;
    juce::File userDir_;
    std::mutex mtx_;
    std::unordered_map<std::string, SampleBankPtr> keysCache_;
    std::unordered_map<std::string, SampleBankPtr> guitarCache_;
    std::unordered_map<std::string, SampleBankPtr> bassCache_;
    std::array<DrumKitPtr, kNumUltraDrumKits> drumCache_;
    std::array<DecodedSample, kNumDrumLanes> fallbackDrums_;
};

// ==============================================================================
// Ultra Studio Lo-Fi & Bossa Nova Synthesizer & Sample Engine (Arturia / Lo-Fi Panda Grade!)
// ==============================================================================
class LoFiSynthEngine {
public:
    void prepare(double sampleRate, int maxBlockSize) {
        sr_ = std::max(22050.0, sampleRate);
        invSr_ = 1.0f / static_cast<float>(sr_);

        fxChain_.prepare(sr_, maxBlockSize);

        juce::dsp::ProcessSpec spec{ sr_, static_cast<juce::uint32>(std::max(64, maxBlockSize)), 2 };

        // 1. Keys Channel Strip: 85Hz HPF (clears bass mud) + warm musical presence shelf
        keysHpf_.prepare(spec);
        *keysHpf_.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass(sr_, 85.0f, 0.707f);
        keysWarmShelf_.prepare(spec);
        *keysWarmShelf_.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf(sr_, 240.0f, 0.7f, 1.18f);

        // 2. Guitar Channel Strip: Fender Twin / Jazz Archtop Cabinet + 380Hz EQ Pocket!
        gtrHpf_.prepare(spec);
        *gtrHpf_.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass(sr_, 115.0f, 0.707f);
        gtrBodyEq_.prepare(spec);
        *gtrBodyEq_.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr_, 190.0f, 1.1f, 1.24f);
        gtrPocketEq_.prepare(spec);
        *gtrPocketEq_.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr_, 380.0f, 1.2f, 0.74f); // carves room for Keys!
        gtrCabLpf_.prepare(spec);
        *gtrCabLpf_.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass(sr_, 5400.0f, 0.78f);

        // 3. Bass Channel Strip: Pultec 62Hz Warmth + Clean 1.5kHz LPF
        bassWarmEq_.prepare(spec);
        *bassWarmEq_.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr_, 64.0f, 0.9f, 1.32f);
        bassLpf_.prepare(spec);
        *bassLpf_.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass(sr_, 1550.0f, 0.72f);

        // 4. Drum Bus Studio Room Early Reflections (short stereo warm studio room!)
        drumRoomLenL_ = std::max(64, static_cast<int>(sr_ * 0.019));
        drumRoomLenR_ = std::max(64, static_cast<int>(sr_ * 0.029));
        drumRoomL_.assign(static_cast<size_t>(drumRoomLenL_), 0.0f);
        drumRoomR_.assign(static_cast<size_t>(drumRoomLenR_), 0.0f);
        drumRoomIdxL_ = drumRoomIdxR_ = 0;

        // Guitar stereo micro-spring / doubler delay (~17ms)
        gtrSpreadLen_ = std::max(64, static_cast<int>(sr_ * 0.017));
        gtrSpreadBuf_.assign(static_cast<size_t>(gtrSpreadLen_), 0.0f);
        gtrSpreadIdx_ = 0;

        // Preload default Lo-Fi & Bossa banks on prepare
        preloadBanks(0, 0, 0, DSTYLE_BOSSA);
        reset();
    }

    void preloadBanks(int keysPreset, int guitarPreset, int bassPreset, int drumStyle) {
        auto& lib = SharedStudioLibrary::get();
        auto kb = SharedStudioLibrary::keysBankNameForPreset(keysPreset);
        if (!kb.empty()) lib.getKeysBank(kb);
        auto gb = SharedStudioLibrary::guitarBankNameForPreset(guitarPreset);
        if (!gb.empty()) lib.getGuitarBank(gb);
        auto bb = SharedStudioLibrary::bassBankNameForPreset(bassPreset);
        if (!bb.empty()) lib.getBassBank(bb);
        lib.getDrumKit(SharedStudioLibrary::drumKitIndexForStyle(drumStyle));
    }

    void reset() {
        for (auto& v : keysVoices_) v.active = false;
        for (auto& v : guitarVoices_) v.active = false;
        for (auto& v : drumVoices_) v.active = false;
        bassVoice_.active = false;
        keysHpf_.reset();
        keysWarmShelf_.reset();
        gtrHpf_.reset();
        gtrBodyEq_.reset();
        gtrPocketEq_.reset();
        gtrCabLpf_.reset();
        bassWarmEq_.reset();
        bassLpf_.reset();
        std::fill(drumRoomL_.begin(), drumRoomL_.end(), 0.0f);
        std::fill(drumRoomR_.begin(), drumRoomR_.end(), 0.0f);
        std::fill(gtrSpreadBuf_.begin(), gtrSpreadBuf_.end(), 0.0f);
        drumCompEnv_ = 0.0f;
        bassDuckEnv_ = 1.0f;
        keysAutopanPhase_ = 0.0f;
        drumRoomLpL_ = drumRoomLpR_ = 0.0f;
        fxChain_.reset();
    }

    void resetVoices() { reset(); }

    void triggerKeys(int midi, float vel, float durSec, int preset, float delayMs = 0.0f) {
        auto& v = allocKeysVoice();
        v = {};
        v.active = true;
        v.delaySamples = std::max(0, static_cast<int>(std::round(delayMs * 0.001 * sr_)));
        v.midi = midi;
        v.freq = midiToFreq(midi);
        v.vel = std::clamp(vel, 0.08f, 1.0f);
        v.dur = std::max(0.16f, durSec);
        v.preset = preset;
        // Musical piano/Rhodes stereo spread (lower notes gently left, upper notes gently right)
        v.pan = std::clamp((static_cast<float>(midi) - 62.0f) * 0.015f, -0.32f, 0.32f);

        auto& lib = SharedStudioLibrary::get();
        auto bankName = SharedStudioLibrary::keysBankNameForPreset(preset);
        if (!bankName.empty()) {
            v.bankHold = lib.getKeysBank(bankName);
            int targetMidi = (preset == 13) ? std::min(92, midi + 12) : midi;
            v.sample = SampleLibraryHelper::pickVelocityAndRR(*v.bankHold, targetMidi, v.vel, ++rrCounter_);
            if (v.sample && v.sample->valid()) {
                double pitchRatio = std::pow(2.0, (targetMidi - v.sample->rootMidi) / 12.0);
                v.sampleInc = pitchRatio * (v.sample->sampleRate / sr_);
                v.samplePos = 0.0;
            }
        }
    }

    void triggerGuitar(int midi, float vel, float durSec, int preset, float delayMs = 0.0f) {
        auto& v = allocGuitarVoice();
        v = {};
        v.active = true;
        v.delaySamples = std::max(0, static_cast<int>(std::round(delayMs * 0.001 * sr_)));
        v.midi = midi;
        v.freq = midiToFreq(midi);
        v.vel = std::clamp(vel, 0.08f, 1.0f);
        v.dur = std::max(0.12f, durSec);
        v.preset = preset;
        // Guitar gently sits right-of-center to balance stereo image against Keys!
        v.pan = 0.14f + std::clamp((static_cast<float>(midi) - 60.0f) * 0.010f, -0.14f, 0.18f);

        auto& lib = SharedStudioLibrary::get();
        auto bankName = SharedStudioLibrary::guitarBankNameForPreset(preset);
        v.bankHold = lib.getGuitarBank(bankName);
        v.sample = SampleLibraryHelper::pickVelocityAndRR(*v.bankHold, midi, v.vel, ++rrCounter_);
        if (v.sample && v.sample->valid()) {
            double pitchRatio = std::pow(2.0, (midi - v.sample->rootMidi) / 12.0);
            v.sampleInc = pitchRatio * (v.sample->sampleRate / sr_);
            v.samplePos = 0.0;
        }
    }

    void triggerBass(int midi, float vel, float durSec, int preset, float delayMs = 0.0f) {
        bassVoice_ = {};
        bassVoice_.active = true;
        bassVoice_.delaySamples = std::max(0, static_cast<int>(std::round(delayMs * 0.001 * sr_)));
        bassVoice_.midi = midi;
        bassVoice_.freq = midiToFreq(midi);
        bassVoice_.vel = std::clamp(vel, 0.12f, 1.0f);
        bassVoice_.dur = std::max(0.16f, durSec);
        bassVoice_.preset = preset;

        auto& lib = SharedStudioLibrary::get();
        auto bankName = SharedStudioLibrary::bassBankNameForPreset(preset);
        if (!bankName.empty()) {
            bassVoice_.bankHold = lib.getBassBank(bankName);
            bassVoice_.sample = SampleLibraryHelper::pickVelocityAndRR(*bassVoice_.bankHold, midi, bassVoice_.vel, ++rrCounter_);
            if (bassVoice_.sample && bassVoice_.sample->valid()) {
                double pitchRatio = std::pow(2.0, (midi - bassVoice_.sample->rootMidi) / 12.0);
                bassVoice_.sampleInc = pitchRatio * (bassVoice_.sample->sampleRate / sr_);
                bassVoice_.samplePos = 0.0;
            }
        }
    }

    void triggerDrum(int lane, float vel, int drumStyle, float fxDuck, float delayMs = 0.0f) {
        int l = std::clamp(lane, 0, kNumDrumLanes - 1);
        float vClamped = std::clamp(vel, 0.05f, 1.0f);

        // Choke Open Hi-Hat when Closed Hi-Hat strikes (authentic drummer physics!)
        if (l == 3) {
            for (auto& dv : drumVoices_)
                if (dv.active && dv.lane == 4) dv.choking = true;
        }
        if (l == 0) {
            fxChain_.triggerKickDuck(fxDuck);
            bassDuckEnv_ = 0.68f; // crisp musical kick-bass pocket!
        }

        auto& dv = allocDrumVoice();
        dv = {};
        dv.active = true;
        dv.delaySamples = std::max(0, static_cast<int>(std::round(delayMs * 0.001 * sr_)));
        dv.lane = l;
        dv.vel = vClamped;
        dv.chokeGain = 1.0f;

        // Natural stereo drum kit panorama (drummer/audience cozy perspective)
        static const float kLanePan[kNumDrumLanes] = {
            0.00f,  // 00 Kick (dead center)
            -0.05f, // 01 Snare
            -0.14f, // 02 Rim
            -0.24f, // 03 Closed Hat
            -0.22f, // 04 Open Hat
            0.28f,  // 05 Shaker
            0.18f,  // 06 Bongo / Tom
            0.22f,  // 07 Brush / Ride
            0.12f,  // 08 Snap
            -0.20f, // 09 Wood
            0.26f,  // 10 Cabasa / Paper
            -0.16f  // 11 Crash / Bell
        };
        dv.pan = kLanePan[l];

        auto& lib = SharedStudioLibrary::get();
        int kitIdx = SharedStudioLibrary::drumKitIndexForStyle(drumStyle);
        dv.kitHold = lib.getDrumKit(kitIdx);

        const DecodedSample* chosen = nullptr;
        if (dv.kitHold && dv.kitHold->valid) {
            int maxV = std::max(0, dv.kitHold->maxVel[static_cast<size_t>(l)]);
            int maxR = std::max(0, dv.kitHold->maxRR[static_cast<size_t>(l)]);
            int vl = (maxV > 0)
                ? std::clamp(static_cast<int>(std::floor(vClamped * static_cast<float>(maxV + 1) * 0.999f)), 0, maxV)
                : 0;
            int rr = (maxR > 0) ? ((++drumRR_[static_cast<size_t>(l)]) % (maxR + 1)) : 0;

            const auto& cand = dv.kitHold->lanes[static_cast<size_t>(l)][static_cast<size_t>(vl)][static_cast<size_t>(rr)];
            if (cand.valid()) chosen = &cand;
            else {
                // Graceful fallback to nearest valid slot in same lane
                for (int tv = vl; tv >= 0 && !chosen; --tv)
                    for (int tr = 0; tr <= maxR && !chosen; ++tr)
                        if (dv.kitHold->lanes[static_cast<size_t>(l)][static_cast<size_t>(tv)][static_cast<size_t>(tr)].valid())
                            chosen = &dv.kitHold->lanes[static_cast<size_t>(l)][static_cast<size_t>(tv)][static_cast<size_t>(tr)];
            }
        }
        if (!chosen) chosen = &lib.getFallbackDrum(l);

        dv.sample = chosen;
        if (chosen && chosen->valid()) {
            // Subtle ±0.4% organic pitch variation between round-robins (human acoustic feel)
            float microPitch = 1.0f + (((drumRR_[static_cast<size_t>(l)] % 3) - 1) * 0.003f);
            dv.sampleInc = (chosen->sampleRate / sr_) * microPitch;
            dv.samplePos = 0.0;
        }
    }

    void processBlock(juce::AudioBuffer<float>& out, const SynthParams& sp) {
        const int numSamples = out.getNumSamples();
        if (numSamples <= 0) return;

        auto* outL = out.getWritePointer(0);
        auto* outR = (out.getNumChannels() > 1) ? out.getWritePointer(1) : outL;

        constexpr int kChunk = 256;
        juce::AudioBuffer<float> kBuf(2, kChunk);
        juce::AudioBuffer<float> gBuf(2, kChunk);
        juce::AudioBuffer<float> bBuf(2, kChunk);
        juce::AudioBuffer<float> dBuf(2, kChunk);

        TapeFxParams fxP;
        fxP.masterVol = sp.masterVol;
        fxP.atmosVol = sp.atmosVol;
        fxP.muteAtmos = sp.muteAtmos;
        fxP.atmosSlotA = sp.atmosSlotA;
        fxP.atmosSlotB = sp.atmosSlotB;
        fxP.atmosLevelA = sp.atmosLevelA;
        fxP.atmosLevelB = sp.atmosLevelB;
        fxP.atmosTone = sp.atmosTone;
        fxP.atmosFollowPlay = sp.atmosFollowPlay;
        fxP.fxWow = sp.fxWow;
        fxP.fxDrive = sp.fxDrive;
        fxP.fxLp = sp.fxLp;
        fxP.fxHp = sp.fxHp;
        fxP.fxCrush = sp.fxCrush;
        fxP.fxChorus = sp.fxChorus;
        fxP.fxTrem = sp.fxTrem;
        fxP.fxSpace = sp.fxSpace;
        fxP.fxDelay = sp.fxDelay;
        fxP.fxDuck = sp.fxDuck;
        fxP.bpm = sp.bpm;
        fxP.isTransportPlaying = sp.isTransportPlaying;

        fxChain_.updateFilters(fxP);

        const bool atmosWant = !sp.muteAtmos && (!sp.atmosFollowPlay || sp.isTransportPlaying);
        const float atmosTargetEnv = atmosWant ? (sp.atmosVol * 0.65f) : 0.0f;

        // Smooth Rhodes stereo suitcase autopan rate (~3.4Hz gentle sway on Rhodes/Wurli/Pianet)
        const bool isRhodesPan = (sp.keysPreset == 0 || sp.keysPreset == 2 || sp.keysPreset == 5);
        const float autopanInc = 3.4f * invSr_;

        // Drum bus glue compressor constants (22ms attack, 85ms release)
        const float compAtk = 1.0f - std::exp(-1.0f / (0.022f * static_cast<float>(sr_)));
        const float compRel = 1.0f - std::exp(-1.0f / (0.085f * static_cast<float>(sr_)));
        const float bassDuckRel = 1.0f - std::exp(-1.0f / (0.115f * static_cast<float>(sr_)));

        float revL[kChunk], revR[kChunk];

        for (int offset = 0; offset < numSamples; offset += kChunk) {
            const int n = std::min(kChunk, numSamples - offset);

            kBuf.setSize(2, n, false, false, true); kBuf.clear();
            gBuf.setSize(2, n, false, false, true); gBuf.clear();
            bBuf.setSize(2, n, false, false, true); bBuf.clear();
            dBuf.setSize(2, n, false, false, true); dBuf.clear();

            auto* kL = kBuf.getWritePointer(0); auto* kR = kBuf.getWritePointer(1);
            auto* gL = gBuf.getWritePointer(0); auto* gR = gBuf.getWritePointer(1);
            auto* bL = bBuf.getWritePointer(0); auto* bR = bBuf.getWritePointer(1);
            auto* dL = dBuf.getWritePointer(0); auto* dR = dBuf.getWritePointer(1);

            for (int i = 0; i < n; ++i) {
                // 1. KEYS
                if (!sp.muteKeys) {
                    float sL = 0.0f, sR = 0.0f;
                    renderKeysSample(sL, sR);
                    sL = softTubeWarmth(sL * 0.44f);
                    sR = softTubeWarmth(sR * 0.44f);
                    if (isRhodesPan) {
                        keysAutopanPhase_ += autopanInc;
                        if (keysAutopanPhase_ >= 1.0f) keysAutopanPhase_ -= 1.0f;
                        float sway = std::sin(kTwoPi * keysAutopanPhase_) * 0.14f;
                        sL *= (1.0f - sway);
                        sR *= (1.0f + sway);
                    }
                    kL[i] = sL; kR[i] = sR;
                } else {
                    advanceInactiveKeys();
                }

                // 2. GUITAR
                if (!sp.muteGuitar) {
                    float sL = 0.0f, sR = 0.0f;
                    renderGuitarSample(sL, sR);
                    float monoG = 0.5f * (sL + sR);
                    float delG = gtrSpreadBuf_[static_cast<size_t>(gtrSpreadIdx_)];
                    gtrSpreadBuf_[static_cast<size_t>(gtrSpreadIdx_)] = monoG;
                    if (++gtrSpreadIdx_ >= gtrSpreadLen_) gtrSpreadIdx_ = 0;

                    gL[i] = softTubeWarmth((sL * 0.88f + delG * 0.16f) * 0.42f);
                    gR[i] = softTubeWarmth((sR * 0.88f - delG * 0.14f) * 0.42f);
                }

                // 3. BASS (Mono-locked sub + soft analog tube warmth + kick sidechain)
                bassDuckEnv_ += (1.0f - bassDuckEnv_) * bassDuckRel;
                if (!sp.muteBass) {
                    float sL = 0.0f, sR = 0.0f;
                    renderBassSample(sL, sR);
                    float monoB = 0.5f * (sL + sR) * 0.62f * bassDuckEnv_;
                    monoB = softTubeWarmth(monoB * 1.15f) * 0.90f;
                    bL[i] = monoB; bR[i] = monoB;
                }

                // 4. DRUMS + SP-404/MPC Glue Bus Compressor + Studio Room Diffusion!
                if (!sp.muteDrums) {
                    float drL = 0.0f, drR = 0.0f;
                    renderDrumSample(drL, drR);

                    float roomInL = drL * 0.55f + drR * 0.45f;
                    float roomInR = drR * 0.55f + drL * 0.45f;
                    float rOutL = drumRoomL_[static_cast<size_t>(drumRoomIdxL_)];
                    float rOutR = drumRoomR_[static_cast<size_t>(drumRoomIdxR_)];
                    drumRoomLpL_ += 0.24f * (rOutL - drumRoomLpL_);
                    drumRoomLpR_ += 0.24f * (rOutR - drumRoomLpR_);
                    drumRoomL_[static_cast<size_t>(drumRoomIdxL_)] = roomInL + drumRoomLpR_ * 0.34f;
                    drumRoomR_[static_cast<size_t>(drumRoomIdxR_)] = roomInR + drumRoomLpL_ * 0.34f;
                    if (++drumRoomIdxL_ >= drumRoomLenL_) drumRoomIdxL_ = 0;
                    if (++drumRoomIdxR_ >= drumRoomLenR_) drumRoomIdxR_ = 0;

                    drL = drL * 0.92f + drumRoomLpL_ * 0.14f;
                    drR = drR * 0.92f + drumRoomLpR_ * 0.14f;

                    float det = std::max(std::abs(drL), std::abs(drR));
                    drumCompEnv_ += (det > drumCompEnv_ ? compAtk : compRel) * (det - drumCompEnv_);
                    float over = std::max(0.0f, drumCompEnv_ - 0.34f);
                    float gr = 1.0f / (1.0f + over * 2.4f);

                    dL[i] = std::tanh(drL * gr * 1.18f) * 0.88f;
                    dR[i] = std::tanh(drR * gr * 1.18f) * 0.88f;
                }
            }

            // Apply Dedicated Per-Instrument Biquad Channel Strip EQ (Clean Mix Separation!)
            if (!sp.muteKeys) {
                juce::dsp::AudioBlock<float> kb(kBuf);
                juce::dsp::ProcessContextReplacing<float> kc(kb);
                keysHpf_.process(kc);
                keysWarmShelf_.process(kc);
            }
            if (!sp.muteGuitar) {
                juce::dsp::AudioBlock<float> gb(gBuf);
                juce::dsp::ProcessContextReplacing<float> gc(gb);
                gtrHpf_.process(gc);
                gtrBodyEq_.process(gc);
                gtrPocketEq_.process(gc);
                gtrCabLpf_.process(gc);
            }
            if (!sp.muteBass) {
                juce::dsp::AudioBlock<float> bb(bBuf);
                juce::dsp::ProcessContextReplacing<float> bc(bb);
                bassWarmEq_.process(bc);
                bassLpf_.process(bc);
            }

            // Stem-Separated Tape FX Routing (Chorus/Tremolo & Kick-Duck keep Drums rock-solid!)
            const float kG = sp.keysVol * 0.88f;
            const float gG = sp.guitarVol * 0.78f;
            const float bG = sp.bassVol * 0.82f;
            const float dG = sp.drumsVol * 0.88f;

            for (int i = 0; i < n; ++i) {
                float melL = kL[i] * kG + gL[i] * gG;
                float melR = kR[i] * kG + gR[i] * gG;
                fxChain_.processMelodicPre(melL, melR, fxP);

                float duck = fxChain_.stepKickDuck();
                melL *= duck;
                melR *= duck;

                float basL = bL[i] * bG * (0.45f + 0.55f * duck);
                float basR = bR[i] * bG * (0.45f + 0.55f * duck);

                float drmL = dL[i] * dG;
                float drmR = dR[i] * dG;

                // Tape Wow & Flutter on melodic + bass (keeps drums crisp!)
                float wowL = melL + basL, wowR = melR + basR;
                fxChain_.processWow(wowL, wowR, sp.fxWow, wowL, wowR);

                // Tape Echo Send (melodic only!)
                float echoL = 0.0f, echoR = 0.0f;
                fxChain_.processTapeEcho(melL, melR, sp.bpm, sp.fxDelay, echoL, echoR);

                // Feed Jon Dattorro Plate Reverb (lush melodic send + subtle drum room send)
                revL[i] = (melL * 0.65f + drmL * 0.12f) * sp.fxSpace;
                revR[i] = (melR * 0.65f + drmR * 0.12f) * sp.fxSpace;

                float sumL = wowL + echoL + drmL;
                float sumR = wowR + echoR + drmR;
                fxChain_.processCrushAndDrive(sumL, sumR, sp.fxCrush, sp.fxDrive);

                float atL = 0.0f, atR = 0.0f;
                fxChain_.renderAtmosSample(fxP, atmosTargetEnv, atL, atR);

                outL[offset + i] = sumL + atL;
                outR[offset + i] = sumR + atR;
            }

            // Process Dattorro Studio Plate Reverb chunk & finalize master with LP/HP Tone + Safety Limiter
            fxChain_.processReverbChunk(revL, revR, n, sp.fxSpace);
            for (int i = 0; i < n; ++i) {
                float sL = outL[offset + i] + revL[i];
                float sR = outR[offset + i] + revR[i];
                fxChain_.finalizeMasterSample(sL, sR, sp.masterVol);
                outL[offset + i] = sL;
                outR[offset + i] = sR;
            }
        }
    }

private:
    static constexpr float kTwoPi = 6.28318530717958647692f;
    static constexpr int kMaxKeysVoices = 32;
    static constexpr int kMaxGuitarVoices = 16;
    static constexpr int kMaxDrumVoices = 24;

    struct KeysVoice {
        bool active = false;
        int delaySamples = 0;
        int midi = 60, preset = 0;
        float freq = 261.63f, vel = 0.7f, dur = 1.0f, age = 0.0f, pan = 0.0f;
        float phase1 = 0.0f, phase2 = 0.0f, fltL = 0.0f, fltR = 0.0f;
        SampleBankPtr bankHold;
        const DecodedSample* sample = nullptr;
        double samplePos = 0.0, sampleInc = 1.0;
    };

    struct GuitarVoice {
        bool active = false;
        int delaySamples = 0;
        int midi = 60, preset = 0;
        float freq = 261.63f, vel = 0.7f, dur = 0.8f, age = 0.0f, pan = 0.0f;
        float fltL = 0.0f, fltR = 0.0f, tremPhase = 0.0f;
        SampleBankPtr bankHold;
        const DecodedSample* sample = nullptr;
        double samplePos = 0.0, sampleInc = 1.0;
    };

    struct BassVoice {
        bool active = false;
        int delaySamples = 0;
        int midi = 36, preset = 0;
        float freq = 65.41f, vel = 0.8f, dur = 1.0f, age = 0.0f;
        float phase = 0.0f, flt1 = 0.0f, flt2 = 0.0f;
        SampleBankPtr bankHold;
        const DecodedSample* sample = nullptr;
        double samplePos = 0.0, sampleInc = 1.0;
    };

    struct DrumVoice {
        bool active = false;
        int delaySamples = 0;
        int lane = 0;
        float vel = 0.8f, pan = 0.0f;
        bool choking = false;
        float chokeGain = 1.0f;
        DrumKitPtr kitHold;
        const DecodedSample* sample = nullptr;
        double samplePos = 0.0, sampleInc = 1.0;
    };

    static float midiToFreq(int m) {
        return 440.0f * std::pow(2.0f, (static_cast<float>(m) - 69.0f) / 12.0f);
    }

    // Subtle warm analog tube/tape saturation (adds musical 2nd-order warmth without harsh fuzz!)
    static inline float softTubeWarmth(float x) {
        float warm = x + 0.06f * x * x;
        return std::tanh(warm * 1.12f) * 0.92f;
    }

    static inline float softSafetyLimit(float x) {
        constexpr float thr = 0.88f;
        float ax = std::abs(x);
        if (ax <= thr) return x;
        float sgn = (x >= 0.0f) ? 1.0f : -1.0f;
        return sgn * (thr + (1.0f - thr) * std::tanh((ax - thr) / (1.0f - thr)));
    }

    static inline float polyBlep(float t, float dt) {
        if (t < dt) { float u = t / dt; return u + u - u * u - 1.0f; }
        if (t > 1.0f - dt) { float u = (t - 1.0f) / dt; return u * u + u + u + 1.0f; }
        return 0.0f;
    }

    // 4-point Cubic Hermite interpolation — silky studio resampling with ZERO metallic aliasing!
    static inline float hermite4(float xm1, float x0, float x1, float x2, float frac) {
        float c0 = x0;
        float c1 = 0.5f * (x1 - xm1);
        float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

    static inline void readCubicSample(const DecodedSample& s, double pos, float& l, float& r) {
        const size_t sz = s.L.size();
        const size_t i0 = static_cast<size_t>(pos);
        if (i0 + 1 >= sz) { l = r = 0.0f; return; }
        const float f = static_cast<float>(pos - static_cast<double>(i0));
        const size_t im1 = (i0 > 0) ? (i0 - 1) : 0;
        const size_t i1  = i0 + 1;
        const size_t i2  = (i0 + 2 < sz) ? (i0 + 2) : (sz - 1);
        l = hermite4(s.L[im1], s.L[i0], s.L[i1], s.L[i2], f);
        r = hermite4(s.R[im1], s.R[i0], s.R[i1], s.R[i2], f);
    }

    KeysVoice& allocKeysVoice() {
        for (auto& v : keysVoices_) if (!v.active) return v;
        auto it = std::max_element(keysVoices_.begin(), keysVoices_.end(),
            [](const KeysVoice& a, const KeysVoice& b) { return a.age < b.age; });
        return *it;
    }

    GuitarVoice& allocGuitarVoice() {
        for (auto& v : guitarVoices_) if (!v.active) return v;
        auto it = std::max_element(guitarVoices_.begin(), guitarVoices_.end(),
            [](const GuitarVoice& a, const GuitarVoice& b) { return a.age < b.age; });
        return *it;
    }

    DrumVoice& allocDrumVoice() {
        for (auto& v : drumVoices_) if (!v.active) return v;
        return drumVoices_[static_cast<size_t>((++drumAllocIdx_) % kMaxDrumVoices)];
    }

    void advanceInactiveKeys() {
        for (auto& v : keysVoices_) {
            if (!v.active) continue;
            if (v.delaySamples > 0) { --v.delaySamples; continue; }
            v.age += invSr_;
            if (v.age > v.dur + 0.8f) v.active = false;
        }
    }

    void renderKeysSample(float& sumL, float& sumR) {
        for (auto& v : keysVoices_) {
            if (!v.active) continue;
            if (v.delaySamples > 0) { --v.delaySamples; continue; }

            v.age += invSr_;
            const int p = v.preset;
            const bool isPad = (p == 6 || p == 7 || p == 8);
            const float relDur = isPad ? 1.10f : 0.65f;
            if (v.age > v.dur + relDur) { v.active = false; continue; }

            float sL = 0.0f, sR = 0.0f;
            float env = 1.0f;

            if (v.sample && v.sample->valid()) {
                if (v.samplePos + 2.0 >= static_cast<double>(v.sample->L.size())) {
                    if (!isPad) { v.active = false; continue; }
                } else {
                    readCubicSample(*v.sample, v.samplePos, sL, sR);
                    v.samplePos += v.sampleInc;
                }

                // Preserve FULL natural brilliance of our 5-velocity studio FLAC recordings!
                // Only apply gentle character shaping where musically appropriate:
                if (p == 3 || p == 12) { // Una Corda Felt Piano / Felt Kalimba — velvety felt intimacy
                    float a = 0.28f + v.vel * 0.34f;
                    v.fltL += a * (sL - v.fltL);
                    v.fltR += a * (sR - v.fltR);
                    sL = v.fltL * 1.12f; sR = v.fltR * 1.12f;
                } else if (p == 6) { // Mello Tape Strings & Pad — warm analog tape bloom
                    v.fltL += 0.22f * (sL - v.fltL);
                    v.fltR += 0.22f * (sR - v.fltR);
                    sL = v.fltL * 1.18f; sR = v.fltR * 1.18f;
                } else if (p == 8) { // Warm Juno Lo-Fi Pad — real tape strings blended with silky Juno detune
                    float dt1 = v.freq * invSr_;
                    float dt2 = v.freq * 1.0038f * invSr_;
                    v.phase1 += dt1; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;
                    v.phase2 += dt2; if (v.phase2 >= 1.0f) v.phase2 -= 1.0f;
                    float j1 = (2.0f * v.phase1 - 1.0f) - polyBlep(v.phase1, dt1);
                    float j2 = (2.0f * v.phase2 - 1.0f) - polyBlep(v.phase2, dt2);
                    v.fltL += 0.065f * ((j1 * 0.60f + j2 * 0.40f) * 0.45f - v.fltL);
                    v.fltR += 0.065f * ((j1 * 0.40f + j2 * 0.60f) * 0.45f - v.fltR);
                    sL = sL * 0.58f + v.fltL * 0.92f;
                    sR = sR * 0.58f + v.fltR * 0.92f;
                } else if (p == 13) { // Nostalgic Music Box — gentle crystal overtone shimmer
                    v.phase1 += v.freq * 4.0f * invSr_; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;
                    float chime = std::sin(kTwoPi * v.phase1) * 0.08f * std::exp(-v.age * 7.5f);
                    sL = sL * 0.88f + chime; sR = sR * 0.88f + chime;
                }

                float atk = (p == 6 || p == 8) ? 0.22f : ((p == 7) ? 0.025f : 0.002f);
                float rel = (v.age < v.dur) ? 1.0f : std::exp(-(v.age - v.dur) * (isPad ? 2.6f : 5.8f));
                env = std::min(1.0f, v.age / atk) * rel;
            } else {
                // Lush warm fallback if bank missing
                float dt1 = v.freq * invSr_;
                float dt2 = v.freq * 1.0035f * invSr_;
                v.phase1 += dt1; if (v.phase1 >= 1.0f) v.phase1 -= 1.0f;
                v.phase2 += dt2; if (v.phase2 >= 1.0f) v.phase2 -= 1.0f;
                float rawL = ((2.0f * v.phase1 - 1.0f) - polyBlep(v.phase1, dt1)) * 0.35f;
                float rawR = ((2.0f * v.phase2 - 1.0f) - polyBlep(v.phase2, dt2)) * 0.35f;
                v.fltL += 0.07f * (rawL - v.fltL);
                v.fltR += 0.07f * (rawR - v.fltR);
                sL = v.fltL * 1.3f; sR = v.fltR * 1.3f;
                env = std::min(1.0f, v.age / 0.08f) * ((v.age < v.dur) ? 1.0f : std::exp(-(v.age - v.dur) * 3.5f));
            }

            // Note: multi-velocity FLAC samples ALREADY carry natural dynamic velocity!
            // Apply a gentle musical velocity curve (0.45 + 0.55*vel) so soft notes stay rich & present!
            float dynGain = (v.sample && v.sample->valid()) ? (0.48f + 0.52f * v.vel) : v.vel;
            float pL = 1.0f - std::max(0.0f, v.pan);
            float pR = 1.0f + std::min(0.0f, v.pan);
            sumL += sL * env * dynGain * pL;
            sumR += sR * env * dynGain * pR;
        }
    }

    void renderGuitarSample(float& sumL, float& sumR) {
        for (auto& v : guitarVoices_) {
            if (!v.active || !v.sample || !v.sample->valid()) continue;
            if (v.delaySamples > 0) { --v.delaySamples; continue; }

            v.age += invSr_;
            float maxD = (v.preset == 6) ? std::min(v.dur, 0.28f) : (v.dur + 0.42f);
            if (v.age > maxD + 0.25f || v.samplePos + 2.0 >= static_cast<double>(v.sample->L.size())) {
                v.active = false;
                continue;
            }

            float sL = 0.0f, sR = 0.0f;
            readCubicSample(*v.sample, v.samplePos, sL, sR);
            v.samplePos += v.sampleInc;

            // Gentle preset tone color (real cabinet & EQ pocket are handled cleanly on the Guitar Strip!)
            if (v.preset == 3 || v.preset == 1) { // Intimate Bedroom / Warm Hollowbody
                float a = (v.preset == 1) ? 0.42f : 0.34f;
                v.fltL += a * (sL - v.fltL);
                v.fltR += a * (sR - v.fltR);
                sL = v.fltL * 1.08f; sR = v.fltR * 1.08f;
            } else if (v.preset == 5) { // Vintage Fender Twin Optical Tremolo
                v.tremPhase += 4.8f * invSr_; if (v.tremPhase >= 1.0f) v.tremPhase -= 1.0f;
                float tr = 0.72f + 0.28f * std::sin(kTwoPi * v.tremPhase);
                sL *= tr; sR *= tr;
            }

            float rel = (v.age < maxD) ? 1.0f : std::exp(-(v.age - maxD) * 12.0f);
            float env = std::min(1.0f, v.age / 0.002f) * rel;
            float dynGain = 0.50f + 0.50f * v.vel;
            float pL = 1.0f - std::max(0.0f, v.pan);
            float pR = 1.0f + std::min(0.0f, v.pan);
            sumL += sL * env * dynGain * pL;
            sumR += sR * env * dynGain * pR;
        }
    }

    void renderBassSample(float& outL, float& outR) {
        auto& b = bassVoice_;
        if (!b.active) return;
        if (b.delaySamples > 0) { --b.delaySamples; return; }

        b.age += invSr_;
        if (b.age > b.dur + 0.35f) { b.active = false; return; }

        float sL = 0.0f, sR = 0.0f;
        if (b.sample && b.sample->valid()) {
            if (b.samplePos + 2.0 >= static_cast<double>(b.sample->L.size())) {
                b.active = false;
                return;
            }
            readCubicSample(*b.sample, b.samplePos, sL, sR);
            b.samplePos += b.sampleInc;
            // Sneaky Upright is extra cozy & dark
            if (b.preset == 3) {
                b.flt1 += 0.22f * (0.5f * (sL + sR) - b.flt1);
                sL = sR = b.flt1 * 1.15f;
            }
            float dynGain = 0.52f + 0.48f * b.vel;
            sL *= dynGain; sR *= dynGain;
        } else if (b.preset == 2) { // Warm Sub Sine / Dub
            b.phase += b.freq * invSr_; if (b.phase >= 1.0f) b.phase -= 1.0f;
            float sub = std::sin(kTwoPi * b.phase) * 0.80f + std::sin(kTwoPi * b.phase * 2.0f) * 0.14f;
            sL = sR = sub * b.vel;
        } else { // Analog Moog Tape Bass (smooth 2-stage low-passed PolyBLEP saw + sub sine)
            float dt = b.freq * invSr_;
            b.phase += dt; if (b.phase >= 1.0f) b.phase -= 1.0f;
            float saw = (2.0f * b.phase - 1.0f) - polyBlep(b.phase, dt);
            float sub = std::sin(kTwoPi * b.phase);
            float cut = 0.045f + 0.14f * std::exp(-b.age * 5.2f);
            b.flt1 += cut * ((saw * 0.55f + sub * 0.45f) - b.flt1);
            b.flt2 += cut * (b.flt1 - b.flt2);
            sL = sR = b.flt2 * 1.45f * b.vel;
        }

        float rel = (b.age < b.dur) ? 1.0f : std::exp(-(b.age - b.dur) * 14.0f);
        float env = std::min(1.0f, b.age / 0.004f) * rel;
        outL += sL * env;
        outR += sR * env;
    }

    void renderDrumSample(float& outL, float& outR) {
        for (auto& d : drumVoices_) {
            if (!d.active || !d.sample || !d.sample->valid()) continue;
            if (d.delaySamples > 0) { --d.delaySamples; continue; }

            if (d.samplePos + 2.0 >= static_cast<double>(d.sample->L.size())) {
                d.active = false;
                continue;
            }
            float sL = 0.0f, sR = 0.0f;
            readCubicSample(*d.sample, d.samplePos, sL, sR);
            d.samplePos += d.sampleInc;

            if (d.choking) {
                d.chokeGain *= 0.990f;
                if (d.chokeGain < 0.003f) { d.active = false; continue; }
            }

            // Ultra Studio 4-velocity drum hits ALREADY carry natural loudness progression (v0..v3)!
            // Blend gently with velocity so ghost notes & accents feel musical and never disappear.
            float g = (0.55f + 0.45f * d.vel) * d.chokeGain * 0.92f;
            outL += sL * g * (1.0f - std::max(0.0f, d.pan));
            outR += sR * g * (1.0f + std::min(0.0f, d.pan));
        }
    }

    double sr_ = 48000.0;
    float invSr_ = 1.0f / 48000.0f;
    int rrCounter_ = 0;
    int drumAllocIdx_ = 0;
    std::array<int, kNumDrumLanes> drumRR_{};

    std::array<KeysVoice, kMaxKeysVoices> keysVoices_;
    std::array<GuitarVoice, kMaxGuitarVoices> guitarVoices_;
    std::array<DrumVoice, kMaxDrumVoices> drumVoices_;
    BassVoice bassVoice_;

    // Per-Instrument Studio Channel Strips
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> keysHpf_;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> keysWarmShelf_;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> gtrHpf_;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> gtrBodyEq_;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> gtrPocketEq_;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> gtrCabLpf_;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> bassWarmEq_;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> bassLpf_;

    // Studio Room Diffusion for Drums + Micro-Spring Width for Guitar
    std::vector<float> drumRoomL_, drumRoomR_, gtrSpreadBuf_;
    int drumRoomLenL_ = 912, drumRoomLenR_ = 1392, gtrSpreadLen_ = 816;
    int drumRoomIdxL_ = 0, drumRoomIdxR_ = 0, gtrSpreadIdx_ = 0;
    float drumRoomLpL_ = 0.0f, drumRoomLpR_ = 0.0f;
    float drumCompEnv_ = 0.0f;
    float bassDuckEnv_ = 1.0f;
    float keysAutopanPhase_ = 0.0f;

    TapeFxChain fxChain_;
};

} // namespace tapechord
