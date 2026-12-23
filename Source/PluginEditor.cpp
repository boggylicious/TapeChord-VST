#include "PluginEditor.h"

namespace {
const std::array<const char*, 10> kFxParamIds = {
    "fxWow", "fxDrive", "fxLp", "fxHp", "fxCrush",
    "fxChorus", "fxTrem", "fxSpace", "fxDelay", "fxDuck"
};
const std::array<const char*, 10> kFxTitles = {
    "Wow/Flut", "Tape Drv", "LoFi LP", "Radio HP", "SP Crush",
    "Chorus", "Tremolo", "Space", "Echo", "AutoDuck"
};
} // namespace

TapeChordAudioProcessorEditor::TapeChordAudioProcessorEditor(TapeChordAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processor_(p),
      dragChords_(p, tapechord::ExportTarget::Chords, "DRAG CHORDS", false),
      dragGuitar_(p, tapechord::ExportTarget::Guitar, "DRAG GUITAR", false),
      dragBass_(p, tapechord::ExportTarget::Bass, "DRAG BASS", false),
      dragDrums_(p, tapechord::ExportTarget::Drums, "DRAG DRUMS", false),
      dragAll_(p, tapechord::ExportTarget::All, "DRAG ALL (4 MIDI TRACKS)", true),
      chordStrip_(p),
      drumGrid_(p)
{
    setLookAndFeel(&lnf_);
    setSize(1080, 700);

    addAndMakeVisible(tapeReels_);

    titleLabel_.setText("TAPECHORD  -  19 LO-FI & BOSSA BEAT KITS", juce::dontSendNotification);
    titleLabel_.setJustificationType(juce::Justification::centredLeft);
    titleLabel_.setFont(juce::FontOptions(17.0f, juce::Font::bold));
    titleLabel_.setColour(juce::Label::textColourId, juce::Colour(0xfff5ecdf));
    addAndMakeVisible(titleLabel_);

    statusLabel_.setText("Drag any MIDI handle straight into Ableton Live or Studio One!", juce::dontSendNotification);
    statusLabel_.setJustificationType(juce::Justification::centredRight);
    statusLabel_.setFont(juce::FontOptions(11.5f));
    statusLabel_.setColour(juce::Label::textColourId, juce::Colour(0xffaba192));
    addAndMakeVisible(statusLabel_);

    auto initCombo = [&](juce::ComboBox& box, const char* paramId) {
        if (auto* ch = dynamic_cast<juce::AudioParameterChoice*>(processor_.apvts.getParameter(paramId))) {
            box.addItemList(ch->choices, 1);
        }
        addAndMakeVisible(box);
        comboAtts_.push_back(std::make_unique<ComboAtt>(processor_.apvts, paramId, box));
    };

    auto initSlider = [&](juce::Slider& s, const char* paramId, juce::Slider::SliderStyle st = juce::Slider::LinearHorizontal) {
        s.setSliderStyle(st);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible(s);
        sliderAtts_.push_back(std::make_unique<SliderAtt>(processor_.apvts, paramId, s));
    };

    auto initToggle = [&](juce::ToggleButton& b, const char* paramId) {
        addAndMakeVisible(b);
        buttonAtts_.push_back(std::make_unique<ButtonAtt>(processor_.apvts, paramId, b));
    };

    // Global bar
    initToggle(playBtn_, "freePlay");
    initToggle(midiOutBtn_, "midiOut");
    addAndMakeVisible(randKitBtn_);
    addAndMakeVisible(genAllBtn_);

    initCombo(kitBox_, "kit");
    initCombo(keyBox_, "key");
    initCombo(scaleBox_, "scale");
    initCombo(barsBox_, "bars");

    initSlider(bpmSlider_, "bpm");
    bpmSlider_.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 20);
    bpmSlider_.setTextValueSuffix(" bpm");
    initSlider(masterSlider_, "masterVol");

    // Drag & Drop Handles
    for (auto* h : { &dragChords_, &dragGuitar_, &dragBass_, &dragDrums_, &dragAll_ })
        addAndMakeVisible(h);

    // 5 Layer Mixer & Sound Presets
    initCombo(keysPresetBox_, "keysPreset");
    initCombo(guitarPresetBox_, "guitarPreset");
    initCombo(bassPresetBox_, "bassPreset");
    initCombo(drumStyleBox_, "drumStyle");
    initCombo(keysRhythmBox_, "keysRhythm");
    initCombo(guitarModeBox_, "guitarMode");
    initCombo(bassStyleBox_, "bassStyle");

    initSlider(keysVol_, "keysVol");
    initSlider(guitarVol_, "guitarVol");
    initSlider(bassVol_, "bassVol");
    initSlider(drumsVol_, "drumsVol");
    initSlider(atmosVol_, "atmosVol");

    muteKeys_.setButtonText("M");   initToggle(muteKeys_, "muteKeys");
    muteGuitar_.setButtonText("M"); initToggle(muteGuitar_, "muteGuitar");
    muteBass_.setButtonText("M");   initToggle(muteBass_, "muteBass");
    muteDrums_.setButtonText("M");  initToggle(muteDrums_, "muteDrums");
    muteAtmos_.setButtonText("M");  initToggle(muteAtmos_, "muteAtmos");

    for (auto* b : { &regenChordsBtn_, &regenGuitarBtn_, &regenBassBtn_, &regenDrumsBtn_ })
        addAndMakeVisible(b);

    // Chords & Drums
    addAndMakeVisible(chordStrip_);
    addAndMakeVisible(drumGrid_);

    initSlider(spiceSlider_, "spice");
    initSlider(strumSlider_, "strumMs");
    initToggle(turnaroundsBtn_, "turnarounds");
    initSlider(swingSlider_, "swing");
    initSlider(pocketSlider_, "snareLateMs");
    initSlider(foleySlider_, "foleyDensity");

    // Atmosphere
    initCombo(atmosABox_, "atmosA");
    initCombo(atmosBBox_, "atmosB");
    initSlider(atmosALevel_, "atmosLevelA");
    initSlider(atmosBLevel_, "atmosLevelB");
    initSlider(atmosTone_, "atmosTone");
    initToggle(atmosFollowBtn_, "atmosFollow");

    // 10 Rotary FX Knobs
    for (int i = 0; i < kNumFx; ++i) {
        initSlider(fxKnobs_[i], kFxParamIds[i], juce::Slider::RotaryHorizontalVerticalDrag);
        fxLabels_[i].setText(kFxTitles[i], juce::dontSendNotification);
        fxLabels_[i].setJustificationType(juce::Justification::centred);
        fxLabels_[i].setFont(juce::FontOptions(11.0f));
        addAndMakeVisible(fxLabels_[i]);
    }

    // Wire UI generator triggers
    kitBox_.onChange = [this] {
        int idx = kitBox_.getSelectedItemIndex();
        if (idx >= 0 && idx != processor_.getCurrentProgram()) processor_.applyBeatKit(idx);
    };
    keyBox_.onChange = [this] { processor_.regenerateChords(false); };
    scaleBox_.onChange = [this] { processor_.regenerateChords(false); };
    barsBox_.onChange = [this] { processor_.regenerateChords(false); };
    keysRhythmBox_.onChange = [this] { processor_.regenerateChords(true); };
    guitarModeBox_.onChange = [this] { processor_.regenerateGuitar(); };
    bassStyleBox_.onChange = [this] { processor_.regenerateBass(); };
    drumStyleBox_.onChange = [this] { processor_.regenerateDrums(); };

    randKitBtn_.onClick = [this] {
        int cur = processor_.getCurrentProgram();
        int next = (cur + 1 + juce::Random::getSystemRandom().nextInt(tapechord::kNumKits - 1)) % tapechord::kNumKits;
        processor_.applyBeatKit(next);
    };
    genAllBtn_.onClick = [this] { processor_.generateAll(true); };
    regenChordsBtn_.onClick = [this] { processor_.regenerateChords(true); };
    regenGuitarBtn_.onClick = [this] { processor_.regenerateGuitar(); };
    regenBassBtn_.onClick = [this] { processor_.regenerateBass(); };
    regenDrumsBtn_.onClick = [this] { processor_.regenerateDrums(); };

    startTimerHz(24);
}

TapeChordAudioProcessorEditor::~TapeChordAudioProcessorEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void TapeChordAudioProcessorEditor::timerCallback() {
    float wow = processor_.apvts.getRawParameterValue("fxWow")->load();
    tapeReels_.advance(processor_.isPlayingNow(), static_cast<float>(processor_.getCurrentBpm()), wow);
    chordStrip_.setPlayBar(processor_.getCurrentPlayBar());
    drumGrid_.setPlayStep(processor_.getCurrentPlayStep16());

    auto rev = processor_.getPatternRevision();
    if (rev != lastRev_) {
        lastRev_ = rev;
        chordStrip_.repaint();
        drumGrid_.repaint();
    }
}

void TapeChordAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff161513));

    auto drawPanel = [&](juce::Rectangle<int> area, const juce::String& title = {}) {
        g.setColour(juce::Colour(0xff201e1b));
        g.fillRoundedRectangle(area.toFloat(), 8.0f);
        g.setColour(juce::Colour(0xff38342e));
        g.drawRoundedRectangle(area.toFloat(), 8.0f, 1.0f);
        if (title.isNotEmpty()) {
            g.setColour(juce::Colour(0xffb8ae9e));
            g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
            g.drawText(title, area.getX() + 10, area.getY() + 6, area.getWidth() - 20, 16, juce::Justification::centredLeft);
        }
    };

    drawPanel({ 12, 10, getWidth() - 24, 96 });
    drawPanel({ 12, 114, getWidth() - 24, 42 });
    drawPanel({ 12, 164, getWidth() - 24, 92 }, "5-LAYER SOUND & MIXER (KEYS / GUITAR / BASS / DRUMS+FOLEY / ATMOSPHERE)");
    drawPanel({ 12, 264, 646, 178 }, "CHORD PROGRESSION (Click = Preview, ~ = Swap, L/U = Lock)");
    drawPanel({ 12, 450, 646, 238 }, "DRUMS, LATIN PERC & FOLEY (12 GM TRACKS)");
    drawPanel({ 668, 264, getWidth() - 680, 152 }, "ATMOSPHERE & AMBIENT ENGINE (2 MIXABLE SLOTS)");
    drawPanel({ 668, 424, getWidth() - 680, 264 }, "ARTURIA-STYLE LO-FI / TAPE FX RACK (10 FX)");
}

void TapeChordAudioProcessorEditor::resized() {
    // 1. Top Header Bar
    tapeReels_.setBounds(22, 18, 86, 42);
    titleLabel_.setBounds(118, 18, 440, 24);
    statusLabel_.setBounds(560, 18, getWidth() - 582, 22);

    playBtn_.setBounds(118, 44, 130, 22);
    midiOutBtn_.setBounds(252, 44, 120, 22);
    randKitBtn_.setBounds(getWidth() - 238, 42, 102, 24);
    genAllBtn_.setBounds(getWidth() - 128, 42, 106, 24);

    // Row 2 inside header: Kit, Key, Scale, Bars, BPM, Master
    int y2 = 72;
    kitBox_.setBounds(22, y2, 250, 24);
    keyBox_.setBounds(280, y2, 68, 24);
    scaleBox_.setBounds(356, y2, 194, 24);
    barsBox_.setBounds(558, y2, 92, 24);
    bpmSlider_.setBounds(660, y2, 210, 24);
    masterSlider_.setBounds(880, y2, getWidth() - 902, 24);

    // 2. Native Drag & Drop MIDI Handle Bar
    int dy = 121, dh = 28;
    int bw = (getWidth() - 56) / 5;
    dragChords_.setBounds(20, dy, bw - 6, dh);
    dragGuitar_.setBounds(20 + bw, dy, bw - 6, dh);
    dragBass_.setBounds(20 + bw * 2, dy, bw - 6, dh);
    dragDrums_.setBounds(20 + bw * 3, dy, bw - 6, dh);
    dragAll_.setBounds(20 + bw * 4, dy, bw + 10, dh);

    // 3. 5-Layer Mixer Strip
    int mw = (getWidth() - 44) / 5;
    auto placeLayer = [&](int idx, juce::ComboBox* preset, juce::ComboBox* mode, juce::Slider& vol, juce::ToggleButton& mute, juce::TextButton* regen) {
        int x = 22 + idx * mw;
        int w = mw - 10;
        if (preset) preset->setBounds(x, 188, w - (regen ? 40 : 0), 22);
        if (regen) regen->setBounds(x + w - 36, 188, 36, 22);
        if (mode) mode->setBounds(x, 214, w, 20);
        mute.setBounds(x, 236, 36, 18);
        vol.setBounds(x + 38, 236, w - 38, 18);
    };
    placeLayer(0, &keysPresetBox_, &keysRhythmBox_, keysVol_, muteKeys_, &regenChordsBtn_);
    placeLayer(1, &guitarPresetBox_, &guitarModeBox_, guitarVol_, muteGuitar_, &regenGuitarBtn_);
    placeLayer(2, &bassPresetBox_, &bassStyleBox_, bassVol_, muteBass_, &regenBassBtn_);
    placeLayer(3, &drumStyleBox_, nullptr, drumsVol_, muteDrums_, &regenDrumsBtn_);
    placeLayer(4, nullptr, nullptr, atmosVol_, muteAtmos_, nullptr);

    // 4. Left: Chord Strip & Controls
    spiceSlider_.setBounds(370, 270, 90, 18);
    strumSlider_.setBounds(468, 270, 84, 18);
    turnaroundsBtn_.setBounds(556, 268, 96, 20);
    chordStrip_.setBounds(22, 292, 626, 142);

    // 5. Left Bottom: 12x16 Drum + Foley Grid
    swingSlider_.setBounds(350, 456, 94, 18);
    pocketSlider_.setBounds(452, 456, 94, 18);
    foleySlider_.setBounds(554, 456, 94, 18);
    drumGrid_.setBounds(22, 480, 626, 200);

    // 6. Right Top: Atmosphere 2-Slot
    int rx = 680, rw = getWidth() - 704;
    atmosFollowBtn_.setBounds(rx + rw - 95, 268, 95, 20);
    atmosABox_.setBounds(rx, 294, rw - 110, 24);
    atmosALevel_.setBounds(rx + rw - 102, 294, 102, 24);
    atmosBBox_.setBounds(rx, 326, rw - 110, 24);
    atmosBLevel_.setBounds(rx + rw - 102, 326, 102, 24);
    atmosTone_.setBounds(rx, 362, rw, 22);

    // 7. Right Bottom: 10 Arturia-style Rotary FX Knobs (2 rows x 5)
    int kw = rw / 5;
    for (int i = 0; i < kNumFx; ++i) {
        int col = i % 5, row = i / 5;
        int kx = rx + col * kw;
        int ky = 456 + row * 110;
        fxKnobs_[i].setBounds(kx + 4, ky, kw - 8, 76);
        fxLabels_[i].setBounds(kx, ky + 76, kw, 18);
    }
}
