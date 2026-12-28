#include "TapeChordFXProcessor.h"
#include "TapeChordFXEditor.h"

namespace {
juce::StringArray makeChoices(const auto& arr) {
    juce::StringArray sa;
    for (const auto* s : arr) sa.add(s);
    return sa;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout TapeChordFXProcessor::createParameterLayout() {
    using namespace tapechord;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    juce::StringArray pNames;
    for (const auto& p : tapechord_fx::kFxPresets) pNames.add(p.name);
    params.push_back(std::make_unique<juce::AudioParameterChoice>("preset", "FX Preset", pNames, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>("mix", "Dry/Wet Mix", 0.f, 1.f, 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("outVol", "Output Level", 0.f, 1.f, 0.92f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>("atmosA", "Atmos Slot A", makeChoices(kAtmosNames), ATMOS_VINYL));
    params.push_back(std::make_unique<juce::AudioParameterChoice>("atmosB", "Atmos Slot B", makeChoices(kAtmosNames), ATMOS_OFF));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("atmosVol", "Atmos Level", 0.f, 1.f, 0.32f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("atmosLevelA", "Atmos A Level", 0.f, 1.f, 0.55f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("atmosLevelB", "Atmos B Level", 0.f, 1.f, 0.00f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("atmosTone", "Atmos Tone", 0.f, 1.f, 0.78f));
    params.push_back(std::make_unique<juce::AudioParameterBool>("muteAtmos", "Mute Atmos", false));
    params.push_back(std::make_unique<juce::AudioParameterBool>("atmosFollow", "Follow DAW Play", true));

    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxWow", "Wow & Flutter", 0.f, 1.f, 0.22f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxDrive", "Tape Drive", 0.f, 1.f, 0.14f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxLp", "Lo-Fi LP", 0.f, 1.f, 0.78f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxHp", "Radio HP", 0.f, 1.f, 0.03f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxCrush", "SP-404 Crush", 0.f, 1.f, 0.00f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxChorus", "BBD Chorus", 0.f, 1.f, 0.30f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxTrem", "Stereo Tremolo", 0.f, 1.f, 0.20f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxSpace", "Plate Reverb", 0.f, 1.f, 0.36f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxDelay", "Tape Echo", 0.f, 1.f, 0.18f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("fxDuck", "Beat Auto-Duck", 0.f, 1.f, 0.00f));

    return { params.begin(), params.end() };
}

TapeChordFXProcessor::TapeChordFXProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "TAPECHORD_FX_PARAMS", createParameterLayout())
{
}

void TapeChordFXProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    fx_.prepare(std::max(22050.0, sampleRate), std::max(64, samplesPerBlock));
    dryCopy_.setSize(2, std::max(64, samplesPerBlock));
}

void TapeChordFXProcessor::releaseResources() {
    fx_.reset();
}

bool TapeChordFXProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto out = layouts.getMainOutputChannelSet();
    const auto in = layouts.getMainInputChannelSet();
    if (out != juce::AudioChannelSet::stereo() && out != juce::AudioChannelSet::mono())
        return false;
    return (in == out) || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());
}

void TapeChordFXProcessor::setCurrentProgram(int index) {
    if (index >= 0 && index < tapechord_fx::kNumFxPresets) applyPreset(index, false);
}

const juce::String TapeChordFXProcessor::getProgramName(int index) {
    if (index >= 0 && index < tapechord_fx::kNumFxPresets)
        return tapechord_fx::kFxPresets[static_cast<size_t>(index)].name;
    return {};
}

void TapeChordFXProcessor::applyPreset(int index, bool notifyHost) {
    int idx = std::clamp(index, 0, tapechord_fx::kNumFxPresets - 1);
    currentPreset_.store(idx);
    const auto& pr = tapechord_fx::kFxPresets[static_cast<size_t>(idx)];

    auto setP = [&](const char* id, float val) {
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

    setP("preset", static_cast<float>(idx));
    setP("mix", pr.mix);
    setP("outVol", pr.outVol);
    setP("atmosA", static_cast<float>(pr.atmosA));
    setP("atmosB", static_cast<float>(pr.atmosB));
    setP("atmosVol", pr.atmosVol);
    setP("atmosLevelA", pr.atmosAVal);
    setP("atmosLevelB", pr.atmosBVal);
    setP("atmosTone", pr.atmosTone);
    setP("fxWow", pr.wow);
    setP("fxDrive", pr.drive);
    setP("fxLp", pr.lp);
    setP("fxHp", pr.hp);
    setP("fxCrush", pr.crush);
    setP("fxChorus", pr.chorus);
    setP("fxTrem", pr.trem);
    setP("fxSpace", pr.space);
    setP("fxDelay", pr.delay);
    setP("fxDuck", pr.duck);
}

void TapeChordFXProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (numCh <= 0 || numSamples <= 0) return;

    // Mono-in to stereo-out duplication if host sends mono
    if (getTotalNumInputChannels() == 1 && numCh >= 2)
        buffer.copyFrom(1, 0, buffer, 0, 0, numSamples);

    double bpm = 84.0;
    bool hostPlaying = false;
    double hostPpq = -1.0;
    if (auto* ph = getPlayHead()) {
        if (auto pos = ph->getPosition()) {
            if (auto hb = pos->getBpm()) bpm = std::clamp(*hb, 40.0, 220.0);
            hostPlaying = pos->getIsPlaying();
            if (auto ppq = pos->getPpqPosition()) hostPpq = *ppq;
        }
    }
    currentBpm_.store(bpm);
    isPlayingNow_.store(hostPlaying);

    const float mix = apvts.getRawParameterValue("mix")->load();
    if (dryCopy_.getNumSamples() < numSamples)
        dryCopy_.setSize(2, numSamples, false, false, true);

    if (mix < 0.999f) {
        dryCopy_.copyFrom(0, 0, buffer, 0, 0, numSamples);
        if (numCh >= 2) dryCopy_.copyFrom(1, 0, buffer, 1, 0, numSamples);
    }

    tapechord::TapeFxParams p;
    p.masterVol       = apvts.getRawParameterValue("outVol")->load();
    p.atmosVol        = apvts.getRawParameterValue("atmosVol")->load();
    p.muteAtmos       = apvts.getRawParameterValue("muteAtmos")->load() > 0.5f;
    p.atmosSlotA      = static_cast<int>(apvts.getRawParameterValue("atmosA")->load());
    p.atmosSlotB      = static_cast<int>(apvts.getRawParameterValue("atmosB")->load());
    p.atmosLevelA     = apvts.getRawParameterValue("atmosLevelA")->load();
    p.atmosLevelB     = apvts.getRawParameterValue("atmosLevelB")->load();
    p.atmosTone       = apvts.getRawParameterValue("atmosTone")->load();
    p.atmosFollowPlay = apvts.getRawParameterValue("atmosFollow")->load() > 0.5f;

    p.fxWow    = apvts.getRawParameterValue("fxWow")->load();
    p.fxDrive  = apvts.getRawParameterValue("fxDrive")->load();
    p.fxLp     = apvts.getRawParameterValue("fxLp")->load();
    p.fxHp     = apvts.getRawParameterValue("fxHp")->load();
    p.fxCrush  = apvts.getRawParameterValue("fxCrush")->load();
    p.fxChorus = apvts.getRawParameterValue("fxChorus")->load();
    p.fxTrem   = apvts.getRawParameterValue("fxTrem")->load();
    p.fxSpace  = apvts.getRawParameterValue("fxSpace")->load();
    p.fxDelay  = apvts.getRawParameterValue("fxDelay")->load();
    p.fxDuck   = apvts.getRawParameterValue("fxDuck")->load();

    p.bpm = bpm;
    p.isTransportPlaying = hostPlaying;
    p.beatSyncedDuck = true;
    p.ppqPosition = hostPpq;

    fx_.processExternalAudio(buffer, p);

    if (mix < 0.999f) {
        const float dryG = 1.0f - mix;
        for (int ch = 0; ch < std::min(2, numCh); ++ch) {
            auto* dst = buffer.getWritePointer(ch);
            const auto* dry = dryCopy_.getReadPointer(ch);
            for (int i = 0; i < numSamples; ++i)
                dst[i] = dry[i] * dryG + dst[i] * mix;
        }
    }
}

void TapeChordFXProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void TapeChordFXProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* TapeChordFXProcessor::createEditor() {
    return new TapeChordFXEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new TapeChordFXProcessor();
}
