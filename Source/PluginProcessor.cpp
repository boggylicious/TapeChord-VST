#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
juce::StringArray makeChoices(const auto& arr) {
    juce::StringArray sa;
    for (const auto* s : arr) sa.add(s);
    return sa;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout TapeChordAudioProcessor::createParameterLayout() {
    using namespace tapechord;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    juce::StringArray kitNames;
    for (const auto& k : kBeatKits) kitNames.add(k.name);
    params.push_back(std::make_unique<juce::AudioParameterChoice>("kit", "Beat Kit", kitNames, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("key", "Key", makeChoices(kNoteNames), 5));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("scale", "Scale", makeChoices(kScaleNames), SCALE_BOSSA_MAJ));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("bars", "Bars", juce::StringArray{ "4 Bars", "8 Bars", "16 Bars" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>("bpm", "Internal BPM", juce::NormalisableRange<float>(56.f, 126.f, 1.f), 84.f));
    params.push_back(std::make_unique<juce::AudioParameterBool>("freePlay", "Audition Play", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>("midiOut", "Live MIDI Out", true));

    params.push_back(std::make_unique<juce::AudioParameterFloat>("masterVol", "Master Vol", 0.f, 1.f, 0.84f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("keysVol", "Keys Vol", 0.f, 1.f, 0.74f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("guitarVol", "Guitar Vol", 0.f, 1.f, 0.72f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("bassVol", "Bass Vol", 0.f, 1.f, 0.78f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("drumsVol", "Drums Vol", 0.f, 1.f, 0.80f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("atmosVol", "Atmos Vol", 0.f, 1.f, 0.55f));

    params.push_back(std::make_unique<juce::AudioParameterBool>("muteKeys", "Mute Keys", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>("muteGuitar", "Mute Guitar", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>("muteBass", "Mute Bass", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>("muteDrums", "Mute Drums", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>("muteAtmos", "Mute Atmos", false));

    params.push_back(std::make_unique<juce::AudioParameterChoice>("keysPreset", "Keys Preset", makeChoices(kKeysPresetNames), 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("guitarPreset", "Guitar Preset", makeChoices(kGuitarPresetNames), 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("bassPreset", "Bass Preset", makeChoices(kBassPresetNames), 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("keysRhythm", "Keys Rhythm", makeChoices(kKeysRhythmNames), 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("guitarMode", "Guitar Mode", makeChoices(kGuitarModeNames), 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("bassStyle", "Bass Style", makeChoices(kBassStyleNames), 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("drumStyle", "Drum Style", makeChoices(kDrumStyleNames), 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>("spice", "Jazziness", 0.f, 100.f, 72.f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("strumMs", "Strum ms", 0.f, 45.f, 20.f));
    params.push_back(std::make_unique<juce::AudioParameterBool>("turnarounds", "Turnarounds", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("swing", "Swing %", 50.f, 67.f, 53.f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("snareLateMs", "Snare Late ms", 0.f, 24.f, 8.f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("foleyDensity", "Foley Density", 0.f, 100.f, 55.f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>("atmosA", "Atmos Slot A", makeChoices(kAtmosNames), ATMOS_OCEAN));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("atmosB", "Atmos Slot B", makeChoices(kAtmosNames), ATMOS_VINYL));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("atmosLevelA", "Atmos A Level", 0.f, 1.f, 0.55f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("atmosLevelB", "Atmos B Level", 0.f, 1.f, 0.48f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("atmosTone", "Atmos Tone", 0.f, 1.f, 0.78f));
    params.push_back(std::make_unique<juce::AudioParameterBool>("atmosFollow", "Atmos Follow Play", true));

    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxWow", "Wow & Flutter", 0.f, 1.f, 0.18f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxDrive", "Tape Drive", 0.f, 1.f, 0.08f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxLp", "Lo-Fi LP", 0.f, 1.f, 0.78f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxHp", "Radio HP", 0.f, 1.f, 0.03f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxCrush", "SP-404 Crush", 0.f, 1.f, 0.00f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxChorus", "BBD Chorus", 0.f, 1.f, 0.24f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxTrem", "Rhodes Tremolo", 0.f, 1.f, 0.16f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxSpace", "Dusty Space", 0.f, 1.f, 0.36f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxDelay", "Tape Echo", 0.f, 1.f, 0.18f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxDuck", "Kick Auto-Duck", 0.f, 1.f, 0.16f));

    return { params.begin(), params.end() };
}

TapeChordAudioProcessor::TapeChordAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TAPECHORD_PARAMS", createParameterLayout())
{
    activeMidiOutNotes_.reserve(64);
    generateAll(false);
}

void TapeChordAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    sampleRate_ = std::max(22050.0, sampleRate);
    synth_.prepare(sampleRate_, samplesPerBlock);
    internalStepPos_ = 0.0;
    lastScheduledStep_ = -1;
    wasPlaying_ = false;
    activeMidiOutNotes_.clear();
}

void TapeChordAudioProcessor::releaseResources() {
    synth_.resetVoices();
    activeMidiOutNotes_.clear();
}

bool TapeChordAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    if (!layouts.getMainInputChannelSet().isDisabled())
        return false;
    return true;
}

void TapeChordAudioProcessor::setCurrentProgram(int index) {
    if (index >= 0 && index < tapechord::kNumKits) applyBeatKit(index, false);
}

const juce::String TapeChordAudioProcessor::getProgramName(int index) {
    if (index >= 0 && index < tapechord::kNumKits) return tapechord::kBeatKits[index].name;
    return {};
}

tapechord::PatternConfig TapeChordAudioProcessor::readPatternConfig() const {
    tapechord::PatternConfig c;
    int barsChoice = static_cast<int>(apvts.getRawParameterValue("bars")->load());
    c.bars = (barsChoice == 0) ? 4 : ((barsChoice == 2) ? 16 : 8);
    c.key = static_cast<int>(apvts.getRawParameterValue("key")->load());
    c.scale = static_cast<int>(apvts.getRawParameterValue("scale")->load());
    c.spice = apvts.getRawParameterValue("spice")->load();
    c.strumMs = apvts.getRawParameterValue("strumMs")->load();
    c.turnarounds = apvts.getRawParameterValue("turnarounds")->load() > 0.5f;
    c.keysRhythm = static_cast<int>(apvts.getRawParameterValue("keysRhythm")->load());
    c.guitarMode = static_cast<int>(apvts.getRawParameterValue("guitarMode")->load());
    c.bassStyle = static_cast<int>(apvts.getRawParameterValue("bassStyle")->load());
    c.drumStyle = static_cast<int>(apvts.getRawParameterValue("drumStyle")->load());
    c.swing = apvts.getRawParameterValue("swing")->load();
    c.snareLateMs = apvts.getRawParameterValue("snareLateMs")->load();
    c.foleyDensity = apvts.getRawParameterValue("foleyDensity")->load();
    return c;
}

tapechord::SynthParams TapeChordAudioProcessor::readSynthParams(double bpm, bool playing) const {
    tapechord::SynthParams sp;
    sp.masterVol = apvts.getRawParameterValue("masterVol")->load();
    sp.keysVol = apvts.getRawParameterValue("keysVol")->load();
    sp.guitarVol = apvts.getRawParameterValue("guitarVol")->load();
    sp.bassVol = apvts.getRawParameterValue("bassVol")->load();
    sp.drumsVol = apvts.getRawParameterValue("drumsVol")->load();
    sp.atmosVol = apvts.getRawParameterValue("atmosVol")->load();

    sp.muteKeys = apvts.getRawParameterValue("muteKeys")->load() > 0.5f;
    sp.muteGuitar = apvts.getRawParameterValue("muteGuitar")->load() > 0.5f;
    sp.muteBass = apvts.getRawParameterValue("muteBass")->load() > 0.5f;
    sp.muteDrums = apvts.getRawParameterValue("muteDrums")->load() > 0.5f;
    sp.muteAtmos = apvts.getRawParameterValue("muteAtmos")->load() > 0.5f;

    sp.keysPreset = static_cast<int>(apvts.getRawParameterValue("keysPreset")->load());
    sp.guitarPreset = static_cast<int>(apvts.getRawParameterValue("guitarPreset")->load());
    sp.bassPreset = static_cast<int>(apvts.getRawParameterValue("bassPreset")->load());
    sp.drumStyle = static_cast<int>(apvts.getRawParameterValue("drumStyle")->load());

    sp.atmosSlotA = static_cast<int>(apvts.getRawParameterValue("atmosA")->load());
    sp.atmosSlotB = static_cast<int>(apvts.getRawParameterValue("atmosB")->load());
    sp.atmosLevelA = apvts.getRawParameterValue("atmosLevelA")->load();
    sp.atmosLevelB = apvts.getRawParameterValue("atmosLevelB")->load();
    sp.atmosTone = apvts.getRawParameterValue("atmosTone")->load();
    sp.atmosFollowPlay = apvts.getRawParameterValue("atmosFollow")->load() > 0.5f;

    sp.fxWow = apvts.getRawParameterValue("fxWow")->load();
    sp.fxDrive = apvts.getRawParameterValue("fxDrive")->load();
    sp.fxLp = apvts.getRawParameterValue("fxLp")->load();
    sp.fxHp = apvts.getRawParameterValue("fxHp")->load();
    sp.fxCrush = apvts.getRawParameterValue("fxCrush")->load();
    sp.fxChorus = apvts.getRawParameterValue("fxChorus")->load();
    sp.fxTrem = apvts.getRawParameterValue("fxTrem")->load();
    sp.fxSpace = apvts.getRawParameterValue("fxSpace")->load();
    sp.fxDelay = apvts.getRawParameterValue("fxDelay")->load();
    sp.fxDuck = apvts.getRawParameterValue("fxDuck")->load();

    sp.bpm = bpm;
    sp.isTransportPlaying = playing;
    return sp;
}

void TapeChordAudioProcessor::commitPattern(tapechord::FullPattern pat) {
    auto shared = std::make_shared<const tapechord::FullPattern>(pat);
    {
        const juce::SpinLock::ScopedLockType sl(patternLock_);
        editablePattern_ = std::move(pat);
        activePattern_ = std::move(shared);
    }
    patternRevision_.fetch_add(1);
}

std::shared_ptr<const tapechord::FullPattern> TapeChordAudioProcessor::getPatternSnapshot() const {
    const juce::SpinLock::ScopedLockType sl(patternLock_);
    return activePattern_;
}

void TapeChordAudioProcessor::applyBeatKit(int kitIndex, bool notifyHost) {
    int idx = std::clamp(kitIndex, 0, tapechord::kNumKits - 1);
    currentKitIndex_.store(idx);
    const auto& k = tapechord::kBeatKits[idx];

    auto setParam = [&](const char* id, float val) {
        if (auto* p = apvts.getParameter(id)) {
            float norm = p->convertTo0to1(val);
            if (notifyHost) {
                p->beginChangeGesture();
                p->setValueNotifyingHost(norm);
                p->endChangeGesture();
            } else {
                p->setValue(norm);
                p->sendValueChangedMessageToListeners(norm);
            }
        }
    };

    setParam("kit", static_cast<float>(idx));
    setParam("key", static_cast<float>(k.key));
    setParam("scale", static_cast<float>(k.scale));
    setParam("bpm", k.bpm);
    setParam("swing", k.swing);
    setParam("foleyDensity", k.foley);
    setParam("keysRhythm", static_cast<float>(k.keysRhythm));
    setParam("keysPreset", static_cast<float>(k.keysPreset));
    setParam("guitarPreset", static_cast<float>(k.guitarPreset));
    setParam("guitarMode", static_cast<float>(k.guitarMode));
    setParam("bassPreset", static_cast<float>(k.bassPreset));
    setParam("bassStyle", static_cast<float>(k.bassStyle));
    setParam("drumStyle", static_cast<float>(k.drumStyle));
    setParam("atmosA", static_cast<float>(k.atmosA));
    setParam("atmosB", static_cast<float>(k.atmosB));
    setParam("fxWow", k.wow);
    setParam("fxDrive", k.drive);
    setParam("fxLp", k.lpFilter);
    setParam("fxHp", k.hpFilter);
    setParam("fxCrush", k.crush);
    setParam("fxChorus", k.chorus);
    setParam("fxTrem", k.trem);
    setParam("fxSpace", k.space);
    setParam("fxDelay", k.delay);
    setParam("fxDuck", k.duck);

    currentBpm_.store(static_cast<double>(k.bpm));
    synth_.preloadBanks(k.keysPreset, k.guitarPreset, k.bassPreset, k.drumStyle);
    generateAll(false);
}

void TapeChordAudioProcessor::generateAll(bool respectLocks) {
    auto cfg = readPatternConfig();
    tapechord::FullPattern currentCopy;
    {
        const juce::SpinLock::ScopedLockType sl(patternLock_);
        currentCopy = editablePattern_;
    }
    auto next = generator_.generateAll(cfg, &currentCopy, respectLocks);
    commitPattern(std::move(next));
}

void TapeChordAudioProcessor::regenerateChords(bool respectLocks) {
    auto cfg = readPatternConfig();
    tapechord::FullPattern copy;
    {
        const juce::SpinLock::ScopedLockType sl(patternLock_);
        copy = editablePattern_;
    }
    generator_.regenerateChordsOnly(cfg, copy, respectLocks);
    commitPattern(std::move(copy));
}

void TapeChordAudioProcessor::regenerateGuitar() {
    auto cfg = readPatternConfig();
    tapechord::FullPattern copy;
    {
        const juce::SpinLock::ScopedLockType sl(patternLock_);
        copy = editablePattern_;
    }
    generator_.regenerateGuitar(cfg, copy);
    commitPattern(std::move(copy));
}

void TapeChordAudioProcessor::regenerateBass() {
    auto cfg = readPatternConfig();
    tapechord::FullPattern copy;
    {
        const juce::SpinLock::ScopedLockType sl(patternLock_);
        copy = editablePattern_;
    }
    generator_.regenerateBass(cfg, copy);
    commitPattern(std::move(copy));
}

void TapeChordAudioProcessor::regenerateDrums() {
    auto cfg = readPatternConfig();
    tapechord::FullPattern copy;
    {
        const juce::SpinLock::ScopedLockType sl(patternLock_);
        copy = editablePattern_;
    }
    generator_.regenerateDrums(cfg, copy);
    commitPattern(std::move(copy));
}

void TapeChordAudioProcessor::swapSingleChord(int barIndex) {
    auto cfg = readPatternConfig();
    tapechord::FullPattern copy;
    {
        const juce::SpinLock::ScopedLockType sl(patternLock_);
        copy = editablePattern_;
    }
    generator_.swapSingleChord(cfg, copy, barIndex);
    commitPattern(std::move(copy));
}

void TapeChordAudioProcessor::toggleChordLock(int barIndex) {
    tapechord::FullPattern copy;
    {
        const juce::SpinLock::ScopedLockType sl(patternLock_);
        copy = editablePattern_;
    }
    if (barIndex >= 0 && barIndex < static_cast<int>(copy.chords.size())) {
        copy.chords[barIndex].locked = !copy.chords[barIndex].locked;
        commitPattern(std::move(copy));
    }
}

void TapeChordAudioProcessor::toggleDrumCell(int lane, int step) {
    if (lane < 0 || lane >= tapechord::kNumDrumLanes || step < 0 || step >= 16) return;
    auto cfg = readPatternConfig();
    tapechord::FullPattern copy;
    {
        const juce::SpinLock::ScopedLockType sl(patternLock_);
        copy = editablePattern_;
    }
    float cur = copy.drumGrid[lane][step];
    copy.drumGrid[lane][step] = (cur > 0.5f) ? 0.30f : ((cur > 0.01f) ? 0.0f : 0.85f);
    if (lane == 0) generator_.regenerateBass(cfg, copy);
    commitPattern(std::move(copy));
}

void TapeChordAudioProcessor::auditionChord(int barIndex) {
    const juce::SpinLock::ScopedLockType sl(auditionLock_);
    pendingAuditions_.push_back({ true, barIndex });
}

void TapeChordAudioProcessor::auditionDrum(int lane) {
    const juce::SpinLock::ScopedLockType sl(auditionLock_);
    pendingAuditions_.push_back({ false, lane });
}

juce::File TapeChordAudioProcessor::exportMidiForDrag(tapechord::ExportTarget target) {
    auto snap = getPatternSnapshot();
    auto cfg = readPatternConfig();
    int kIdx = std::clamp(currentKitIndex_.load(), 0, tapechord::kNumKits - 1);
    return tapechord::MidiExporter::writeTempMidiFile(
        *snap, cfg, currentBpm_.load(), tapechord::kBeatKits[static_cast<size_t>(kIdx)].id, target);
}

juce::File TapeChordAudioProcessor::exportAudioForDrag(tapechord::AudioExportTarget target) {
    auto snap = getPatternSnapshot();
    auto cfg = readPatternConfig();
    double bpm = currentBpm_.load();
    auto sp = readSynthParams(bpm, true);
    int kIdx = std::clamp(currentKitIndex_.load(), 0, tapechord::kNumKits - 1);
    return tapechord::AudioExporter::renderTempWavLoop(
        *snap, cfg, sp, sampleRate_, tapechord::kBeatKits[static_cast<size_t>(kIdx)].id, target);
}

void TapeChordAudioProcessor::scheduleStepEvents(
    const tapechord::FullPattern& pat,
    const tapechord::PatternConfig& cfg,
    const tapechord::SynthParams& sp,
    int globalStep,
    int sampleOffsetInBlock,
    double bpm,
    juce::MidiBuffer& outMidi,
    bool sendMidiOut)
{
    if (pat.bars <= 0) return;
    const int bar = (globalStep / 16) % pat.bars;
    const int step16 = globalStep % 16;
    const float dur16Sec = static_cast<float>((60.0 / bpm) / 4.0);

    currentBar_.store(bar);
    currentStep16_.store(step16);

    auto emitNoteOut = [&](int ch, int midi, float vel, float durSec) {
        if (!sendMidiOut) return;
        int m = std::clamp(midi, 0, 127);
        uint8_t v = static_cast<uint8_t>(std::clamp(static_cast<int>(vel * 127.0f), 1, 127));
        outMidi.addEvent(juce::MidiMessage::noteOn(ch, m, v), sampleOffsetInBlock);
        activeMidiOutNotes_.push_back({ ch, m, durSec * sampleRate_ });
    };

    // 1. Keys (with real micro-strum chord rolling!)
    for (const auto& ev : pat.keysEvents) {
        if (ev.bar == bar && ev.step == step16) {
            float d = ev.durSteps * dur16Sec;
            synth_.triggerKeys(ev.midi, ev.velocity, d, sp.keysPreset, std::max(0.0f, ev.offsetMs));
            if (!sp.muteKeys) emitNoteOut(1, ev.midi, ev.velocity, d);
        }
    }
    // 2. Guitar (with real string strumming!)
    for (const auto& ev : pat.guitarEvents) {
        if (ev.bar == bar && ev.step == step16) {
            float d = ev.durSteps * dur16Sec;
            synth_.triggerGuitar(ev.midi, ev.velocity, d, sp.guitarPreset, std::max(0.0f, ev.offsetMs));
            if (!sp.muteGuitar) emitNoteOut(2, ev.midi, ev.velocity, d);
        }
    }
    // 3. Bass
    for (const auto& ev : pat.bassEvents) {
        if (ev.bar == bar && ev.step == step16) {
            float d = ev.durSteps * dur16Sec;
            synth_.triggerBass(ev.midi, ev.velocity, d, sp.bassPreset, std::max(0.0f, ev.offsetMs));
            if (!sp.muteBass) emitNoteOut(3, ev.midi, ev.velocity, d);
        }
    }
    // 4. Drums & Foley (with authentic J Dilla laid-back snare/rim pocket!)
    bool isTurn = ((bar + 1) % 4 == 0);
    for (int lane = 0; lane < tapechord::kNumDrumLanes; ++lane) {
        float v = pat.drumGrid[static_cast<size_t>(lane)][static_cast<size_t>(step16)];
        if (isTurn && lane == 1 && step16 == 15 && v <= 0.01f && cfg.drumStyle != tapechord::DSTYLE_HALFTIME) v = 0.34f;
        if (isTurn && lane == 6 && step16 == 14 && v <= 0.01f && (cfg.drumStyle == tapechord::DSTYLE_BOSSA || cfg.drumStyle == tapechord::DSTYLE_MEDIEVAL)) v = 0.56f;
        if (v > 0.01f) {
            float pocketMs = (lane == 1 || lane == 2) ? std::max(0.0f, cfg.snareLateMs) : 0.0f;
            synth_.triggerDrum(lane, v, sp.drumStyle, sp.fxDuck, pocketMs);
            if (!sp.muteDrums) emitNoteOut(10, tapechord::kDrumLanes[static_cast<size_t>(lane)].gmMidiNote, v, dur16Sec * 0.7f);
        }
    }
}

void TapeChordAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const int numSamples = buffer.getNumSamples();
    const bool freePlay = apvts.getRawParameterValue("freePlay")->load() > 0.5f;
    const bool sendMidiOut = apvts.getRawParameterValue("midiOut")->load() > 0.5f;

    // Determine BPM & Transport (DAW PlayHead takes priority if playing!)
    double bpm = static_cast<double>(apvts.getRawParameterValue("bpm")->load());
    bool hostPlaying = false;
    double hostPpq = -1.0;

    if (auto* ph = getPlayHead()) {
        if (auto pos = ph->getPosition()) {
            if (auto hostBpm = pos->getBpm()) bpm = std::clamp(*hostBpm, 40.0, 220.0);
            hostPlaying = pos->getIsPlaying();
            if (auto ppq = pos->getPpqPosition()) hostPpq = *ppq;
        }
    }

    currentBpm_.store(bpm);
    const bool playing = hostPlaying || freePlay;
    isPlayingNow_.store(playing);

    const auto cfg = readPatternConfig();
    const auto sp = readSynthParams(bpm, playing);

    // Handle live incoming MIDI keyboard notes (lets user play Keys synth directly!)
    for (const auto metadata : midiMessages) {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn()) {
            synth_.triggerKeys(msg.getNoteNumber(), msg.getFloatVelocity(), 1.2f, sp.keysPreset);
        }
    }

    juce::MidiBuffer outMidi;
    if (!sendMidiOut) midiMessages.clear();

    // Flush active MIDI-out note-offs
    for (auto it = activeMidiOutNotes_.begin(); it != activeMidiOutNotes_.end();) {
        it->remainingSamples -= static_cast<double>(numSamples);
        if (it->remainingSamples <= 0.0) {
            outMidi.addEvent(juce::MidiMessage::noteOff(it->channel, it->note), 0);
            it = activeMidiOutNotes_.erase(it);
        } else {
            ++it;
        }
    }

    // Grab pattern snapshot safely (non-blocking try-lock)
    std::shared_ptr<const tapechord::FullPattern> pat;
    {
        const juce::SpinLock::ScopedTryLockType tl(patternLock_);
        if (tl.isLocked()) pat = activePattern_;
    }

    // Process UI click auditions
    if (pat) {
        const juce::SpinLock::ScopedTryLockType al(auditionLock_);
        if (al.isLocked() && !pendingAuditions_.empty()) {
            for (const auto& a : pendingAuditions_) {
                if (a.isChord && a.index >= 0 && a.index < static_cast<int>(pat->chords.size())) {
                    const auto& ch = pat->chords[static_cast<size_t>(a.index)];
                    for (size_t ni = 0; ni < ch.notes.size(); ++ni)
                        synth_.triggerKeys(ch.notes[ni], (ni + 1 == ch.notes.size() ? 0.80f : 0.68f), 1.4f, sp.keysPreset, static_cast<float>(ni) * 14.0f);
                    synth_.triggerBass(ch.bassNote, 0.78f, 1.2f, sp.bassPreset, 0.0f);
                } else if (!a.isChord) {
                    synth_.triggerDrum(a.index, 0.84f, sp.drumStyle, sp.fxDuck);
                }
            }
            pendingAuditions_.clear();
        }
    }

    // Sequencer Step Clock
    if (playing && pat && pat->bars > 0) {
        const int totalSteps = pat->bars * 16;
        const double stepsPerSample = (bpm / 60.0) * 4.0 / sampleRate_;

        if (!wasPlaying_) {
            lastScheduledStep_ = -1;
            if (!hostPlaying) internalStepPos_ = 0.0;
        }

        if (hostPlaying && hostPpq >= 0.0) {
            double startStep = hostPpq * 4.0;
            double endStep = startStep + static_cast<double>(numSamples) * stepsPerSample;
            int firstStep = static_cast<int>(std::floor(startStep));
            int lastStep = static_cast<int>(std::floor(endStep));
            for (int st = firstStep; st <= lastStep; ++st) {
                int wrapped = ((st % totalSteps) + totalSteps) % totalSteps;
                if (wrapped != lastScheduledStep_) {
                    int sampleOff = std::clamp(static_cast<int>((static_cast<double>(st) - startStep) / stepsPerSample), 0, numSamples - 1);
                    scheduleStepEvents(*pat, cfg, sp, wrapped, sampleOff, bpm, outMidi, sendMidiOut);
                    lastScheduledStep_ = wrapped;
                }
            }
        } else {
            // Internal Audition clock (works in Standalone & when Ableton/Studio One transport is stopped)
            double startStep = internalStepPos_;
            double endStep = startStep + static_cast<double>(numSamples) * stepsPerSample;
            int firstStep = static_cast<int>(std::floor(startStep));
            int lastStep = static_cast<int>(std::floor(endStep));
            for (int st = firstStep; st <= lastStep; ++st) {
                int wrapped = ((st % totalSteps) + totalSteps) % totalSteps;
                if (wrapped != lastScheduledStep_) {
                    int sampleOff = std::clamp(static_cast<int>((static_cast<double>(st) - startStep) / stepsPerSample), 0, numSamples - 1);
                    scheduleStepEvents(*pat, cfg, sp, wrapped, sampleOff, bpm, outMidi, sendMidiOut);
                    lastScheduledStep_ = wrapped;
                }
            }
            internalStepPos_ = std::fmod(endStep, static_cast<double>(totalSteps));
        }
    } else if (wasPlaying_) {
        // Send note-offs on transport stop
        for (const auto& n : activeMidiOutNotes_)
            outMidi.addEvent(juce::MidiMessage::noteOff(n.channel, n.note), 0);
        activeMidiOutNotes_.clear();
        currentBar_.store(-1);
        currentStep16_.store(-1);
        lastScheduledStep_ = -1;
    }

    wasPlaying_ = playing;

    if (sendMidiOut) midiMessages.swapWith(outMidi);

    // Render all 5 audio layers + 10 Tape/Lo-Fi FX
    synth_.processBlock(buffer, sp);
}

void TapeChordAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void TapeChordAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType())) {
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
        generateAll(false);
    }
}

juce::AudioProcessorEditor* TapeChordAudioProcessor::createEditor() {
    return new TapeChordAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new TapeChordAudioProcessor();
}
