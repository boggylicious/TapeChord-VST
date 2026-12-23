#include "PluginEditor.h"
#include <cmath>

namespace {
const std::array<const char*, 10> kFxParamIds = {
    "fxWow", "fxDrive", "fxLp", "fxHp", "fxCrush",
    "fxChorus", "fxTrem", "fxSpace", "fxDelay", "fxDuck"
};
const std::array<const char*, 10> kFxTitles = {
    "Wow & Flutter", "Tape Drive", "Lo-Fi LP Tone", "Radio HP Cut", "SP-404 Bitcrush",
    "BBD Chorus", "Rhodes Tremolo", "Dusty Space Rev", "Tape Echo Delay", "Kick Auto-Duck"
};

void drawCard(juce::Graphics& g, juce::Rectangle<int> r, float radius = 11.0f, juce::Colour fill = ui::kCard) {
    auto rf = r.toFloat();
    g.setColour(juce::Colour(0x0a000000));
    g.fillRoundedRectangle(rf.translated(0.0f, 1.5f), radius);
    g.setColour(fill);
    g.fillRoundedRectangle(rf, radius);
    g.setColour(ui::kBorder);
    g.drawRoundedRectangle(rf.reduced(0.5f), radius, 1.0f);
}
} // namespace

TapeChordAudioProcessorEditor::TapeChordAudioProcessorEditor(TapeChordAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processor_(p),
      quickKitBar_(p),
      dragChords_(p, tapechord::ExportTarget::Chords, "DRAG Chords", false),
      dragGuitar_(p, tapechord::ExportTarget::Guitar, "DRAG Guitar", false),
      dragBass_(p, tapechord::ExportTarget::Bass, "DRAG Bass", false),
      dragDrums_(p, tapechord::ExportTarget::Drums, "DRAG Drums+Foley", false),
      dragAll_(p, tapechord::ExportTarget::All, "DRAG ALL (4 MIDI Tracks)", true),
      chordStrip_(p),
      drumGrid_(p)
{
    setLookAndFeel(&lnf_);
    setSize(1160, 824);

    addAndMakeVisible(tapeReels_);
    addAndMakeVisible(quickKitBar_);

    auto initCombo = [&](juce::ComboBox& box, const char* paramId) {
        if (auto* ch = dynamic_cast<juce::AudioParameterChoice*>(processor_.apvts.getParameter(paramId)))
            box.addItemList(ch->choices, 1);
        addAndMakeVisible(box);
        comboAtts_.push_back(std::make_unique<ComboAtt>(processor_.apvts, paramId, box));
    };

    auto initSlider = [&](juce::Slider& s, const char* paramId) {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible(s);
        sliderAtts_.push_back(std::make_unique<SliderAtt>(processor_.apvts, paramId, s));
    };

    auto initToggle = [&](juce::ToggleButton& b, const char* paramId) {
        addAndMakeVisible(b);
        buttonAtts_.push_back(std::make_unique<ButtonAtt>(processor_.apvts, paramId, b));
    };

    // Primary Blue PLAY toggle button (wired to APVTS "freePlay")
    playBtn_.setColour(juce::TextButton::buttonColourId, ui::kPrimary);
    playBtn_.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    addAndMakeVisible(playBtn_);
    playBtn_.onClick = [this] {
        if (auto* fp = processor_.apvts.getParameter("freePlay")) {
            bool cur = fp->getValue() > 0.5f;
            fp->beginChangeGesture();
            fp->setValueNotifyingHost(cur ? 0.0f : 1.0f);
            fp->endChangeGesture();
        }
    };

    randKitBtn_.setColour(juce::TextButton::buttonColourId, ui::kCard);
    genAllBtn_.setColour(juce::TextButton::buttonColourId, ui::kSecondary);
    addAndMakeVisible(randKitBtn_);
    addAndMakeVisible(genAllBtn_);
    initToggle(midiOutBtn_, "midiOut");

    initCombo(kitBox_, "kit");
    initCombo(keyBox_, "key");
    initCombo(scaleBox_, "scale");
    initCombo(barsBox_, "bars");
    initSlider(bpmSlider_, "bpm");
    initSlider(masterSlider_, "masterVol");

    for (auto* h : { &dragChords_, &dragGuitar_, &dragBass_, &dragDrums_, &dragAll_ })
        addAndMakeVisible(h);

    // 5-Layer Mixer controls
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

    auto wireMuteBtn = [&](juce::TextButton& btn, const char* paramId) {
        addAndMakeVisible(btn);
        btn.onClick = [this, paramId] {
            if (auto* mp = processor_.apvts.getParameter(paramId)) {
                bool cur = mp->getValue() > 0.5f;
                mp->beginChangeGesture();
                mp->setValueNotifyingHost(cur ? 0.0f : 1.0f);
                mp->endChangeGesture();
            }
        };
    };
    wireMuteBtn(muteKeysBtn_, "muteKeys");
    wireMuteBtn(muteGuitarBtn_, "muteGuitar");
    wireMuteBtn(muteBassBtn_, "muteBass");
    wireMuteBtn(muteDrumsBtn_, "muteDrums");
    wireMuteBtn(muteAtmosBtn_, "muteAtmos");

    for (auto* b : { &regenChordsBtn_, &regenGuitarBtn_, &regenBassBtn_, &regenDrumsBtn_ }) {
        b->setColour(juce::TextButton::buttonColourId, ui::kSecondary);
        addAndMakeVisible(b);
    }

    // Chord strip inside Viewport (scrolls nicely when 16 Bars is selected!)
    chordViewport_.setViewedComponent(&chordStrip_, false);
    chordViewport_.setScrollBarsShown(true, false);
    addAndMakeVisible(chordViewport_);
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

    // 10 Horizontal FX Sliders
    for (int i = 0; i < kNumFx; ++i)
        initSlider(fxSliders_[static_cast<size_t>(i)], kFxParamIds[static_cast<size_t>(i)]);
    addAndMakeVisible(resetFxBtn_);
    resetFxBtn_.onClick = [this] {
        const std::array<float, 10> defs = { 0.25f, 0.20f, 0.72f, 0.04f, 0.0f, 0.25f, 0.15f, 0.35f, 0.20f, 0.25f };
        for (int i = 0; i < kNumFx; ++i) {
            if (auto* fp = processor_.apvts.getParameter(kFxParamIds[static_cast<size_t>(i)])) {
                fp->beginChangeGesture();
                fp->setValueNotifyingHost(defs[static_cast<size_t>(i)]);
                fp->endChangeGesture();
            }
        }
    };

    // Generator callbacks
    kitBox_.onChange = [this] {
        int idx = kitBox_.getSelectedItemIndex();
        if (idx >= 0 && idx != processor_.getCurrentProgram()) {
            processor_.applyBeatKit(idx, true);
            quickKitBar_.setActiveKit(idx);
        }
    };
    keyBox_.onChange = [this] { processor_.regenerateChords(false); };
    scaleBox_.onChange = [this] { processor_.regenerateChords(false); };
    barsBox_.onChange = [this] { processor_.regenerateChords(false); resized(); };
    keysRhythmBox_.onChange = [this] { processor_.regenerateChords(true); };
    guitarModeBox_.onChange = [this] { processor_.regenerateGuitar(); };
    bassStyleBox_.onChange = [this] { processor_.regenerateBass(); };
    drumStyleBox_.onChange = [this] { processor_.regenerateDrums(); };

    randKitBtn_.onClick = [this] {
        int cur = processor_.getCurrentProgram();
        int next = (cur + 1 + juce::Random::getSystemRandom().nextInt(tapechord::kNumKits - 1)) % tapechord::kNumKits;
        processor_.applyBeatKit(next, true);
        quickKitBar_.setActiveKit(next);
    };
    genAllBtn_.onClick = [this] { processor_.generateAll(true); };
    regenChordsBtn_.onClick = [this] { processor_.regenerateChords(true); };
    regenGuitarBtn_.onClick = [this] { processor_.regenerateGuitar(); };
    regenBassBtn_.onClick = [this] { processor_.regenerateBass(); };
    regenDrumsBtn_.onClick = [this] { processor_.regenerateDrums(); };

    updateLiveReadouts();
    startTimerHz(20);
}

TapeChordAudioProcessorEditor::~TapeChordAudioProcessorEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void TapeChordAudioProcessorEditor::updateLiveReadouts() {
    auto getRaw = [&](const char* id) { return processor_.apvts.getRawParameterValue(id)->load(); };

    bool freePlay = getRaw("freePlay") > 0.5f;
    playBtn_.setButtonText(freePlay ? "STOP" : "PLAY");
    playBtn_.setColour(juce::TextButton::buttonColourId, freePlay ? juce::Colour(0xffc94038) : ui::kPrimary);

    auto syncMute = [&](juce::TextButton& b, const char* id) {
        bool m = getRaw(id) > 0.5f;
        b.setButtonText(m ? "MUTE" : "ON");
        b.setColour(juce::TextButton::buttonColourId, m ? ui::kSecondary : ui::kCard);
        b.setColour(juce::TextButton::textColourOffId, m ? ui::kMuted : ui::kText);
    };
    syncMute(muteKeysBtn_, "muteKeys");
    syncMute(muteGuitarBtn_, "muteGuitar");
    syncMute(muteBassBtn_, "muteBass");
    syncMute(muteDrumsBtn_, "muteDrums");
    syncMute(muteAtmosBtn_, "muteAtmos");

    quickKitBar_.setActiveKit(processor_.getCurrentProgram());

    auto snap = processor_.getPatternSnapshot();
    int totalBars = snap ? snap->bars : 8;
    int playBar = processor_.getCurrentPlayBar();
    barBadgeText_ = "BAR " + juce::String(playBar >= 0 ? playBar + 1 : 1) + " / " + juce::String(totalBars);

    bpmText_ = juce::String(static_cast<int>(std::round(processor_.getCurrentBpm())));
    volText_ = juce::String(static_cast<int>(std::round(getRaw("masterVol") * 100.0f))) + "%";
    swingText_ = juce::String(static_cast<int>(std::round(getRaw("swing")))) + "%";
    pocketText_ = juce::String(static_cast<int>(std::round(getRaw("snareLateMs")))) + "ms";

    atmosAText_ = juce::String(static_cast<int>(std::round(getRaw("atmosLevelA") * 100.0f))) + "%";
    atmosBText_ = juce::String(static_cast<int>(std::round(getRaw("atmosLevelB") * 100.0f))) + "%";
    float atHz = 800.0f * std::pow(15.0f, getRaw("atmosTone"));
    atmosToneText_ = (atHz >= 1000.0f) ? (juce::String(atHz / 1000.0f, 1) + "kHz") : (juce::String(static_cast<int>(atHz)) + "Hz");

    int aIdx = std::clamp(static_cast<int>(getRaw("atmosA")), 0, tapechord::kNumAtmosTypes - 1);
    int bIdx = std::clamp(static_cast<int>(getRaw("atmosB")), 0, tapechord::kNumAtmosTypes - 1);
    auto shortAt = [](int idx) -> juce::String {
        static const char* s[10] = { "Ocean", "Rain", "Vinyl", "Hiss", "Cafe", "Fire", "Night", "City", "Birds", "Off" };
        return s[idx];
    };
    atmosSumText_ = shortAt(aIdx) + " + " + shortAt(bIdx);

    for (int i = 0; i < kNumFx; ++i) {
        float val = getRaw(kFxParamIds[static_cast<size_t>(i)]);
        if (i == 2) { // Lo-Fi LP Tone
            float hz = 1100.0f * std::pow(14.5f, val);
            fxValTexts_[2] = (hz >= 1000.0f) ? (juce::String(hz / 1000.0f, 1) + "kHz") : (juce::String(static_cast<int>(hz)) + "Hz");
        } else if (i == 3) { // Radio HP Cut
            float hz = 25.0f * std::pow(36.0f, val);
            fxValTexts_[3] = juce::String(static_cast<int>(hz)) + "Hz";
        } else {
            fxValTexts_[static_cast<size_t>(i)] = juce::String(static_cast<int>(std::round(val * 100.0f))) + "%";
        }
    }
}

void TapeChordAudioProcessorEditor::timerCallback() {
    float wow = processor_.apvts.getRawParameterValue("fxWow")->load();
    tapeReels_.advance(processor_.isPlayingNow(), static_cast<float>(processor_.getCurrentBpm()), wow);
    chordStrip_.setPlayBar(processor_.getCurrentPlayBar());
    drumGrid_.setPlayStep(processor_.getCurrentPlayStep16());

    auto rev = processor_.getPatternRevision();
    if (rev != lastRev_) {
        lastRev_ = rev;
        chordStrip_.setBounds(0, 0, chordViewport_.getWidth() - 10, chordStrip_.getDesiredHeight(chordViewport_.getWidth()));
        chordStrip_.repaint();
        drumGrid_.repaint();
    }
    updateLiveReadouts();
    repaint();
}

void TapeChordAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(ui::kBg);

    const int W = getWidth();

    // 1. TOP HEADER CARD
    drawCard(g, { 12, 10, W - 24, 180 });

    // Title, badges & subtitle
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(17.5f, juce::Font::bold));
    g.drawText("TAPECHORD v3", 118, 17, 140, 22, juce::Justification::centredLeft);

    // Pill: 19 Lo-Fi Beat Kits
    g.setColour(ui::kSecondary);
    g.fillRoundedRectangle(254.0f, 19.0f, 106.0f, 19.0f, 9.5f);
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(10.8f, juce::Font::bold));
    g.drawText("19 Lo-Fi Beat Kits", 254, 19, 106, 19, juce::Justification::centred);

    // Pill: BAR X / Y
    g.setColour(ui::kSubCard);
    g.fillRoundedRectangle(368.0f, 19.0f, 76.0f, 19.0f, 5.0f);
    g.setColour(ui::kBorder);
    g.drawRoundedRectangle(368.0f, 19.0f, 76.0f, 19.0f, 5.0f, 1.0f);
    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(10.8f));
    g.drawText(barBadgeText_, 368, 19, 76, 19, juce::Justification::centred);

    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("4 / 8 / 16 Bars  -  14 Keys  -  7 Guitars  -  6 Basses  -  10 Grooves  -  12 Drums+Foley  -  9 Atmos  -  10 Tape FX",
               118, 40, 620, 15, juce::Justification::centredLeft);

    // Divider line 1
    g.setColour(ui::kBorder);
    g.drawHorizontalLine(63, 24.0f, static_cast<float>(W - 24));

    // Row 2 small labels
    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(10.8f));
    g.drawText("Lo-Fi Beat Kit (19 Kits)", 24, 67, 250, 14, juce::Justification::centredLeft);
    g.drawText("Key", 346, 67, 70, 14, juce::Justification::centredLeft);
    g.drawText("Scale / Style", 436, 67, 170, 14, juce::Justification::centredLeft);
    g.drawText("Phrase Length", 650, 67, 130, 14, juce::Justification::centredLeft);
    g.drawText("BPM", 820, 67, 50, 14, juce::Justification::centredLeft);
    g.drawText("Vol", 984, 67, 50, 14, juce::Justification::centredLeft);

    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(11.2f, juce::Font::bold));
    g.drawText(bpmText_, 920, 67, 50, 14, juce::Justification::centredRight);
    g.drawText(volText_, W - 74, 67, 50, 14, juce::Justification::centredRight);

    // Divider line 2 (above Drag & Drop bar)
    g.setColour(ui::kBorder);
    g.drawHorizontalLine(148, 24.0f, static_cast<float>(W - 24));

    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    g.drawText("Native MIDI Drag & Drop (960 PPQ):", 24, 157, 215, 22, juce::Justification::centredLeft);
    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("trage direct pe track-urile din Ableton Live / Studio One!", 236, 157, 300, 22, juce::Justification::centredLeft);

    // 2. FIVE LAYER MIXER CARDS
    const int mw = (W - 24 - 32) / 5;
    const std::array<const char*, 5> layerTitles = { "Keys (14)", "Guitar (7)", "Bass (6)", "Drums (10)", "Atmos (9)" };
    for (int i = 0; i < 5; ++i) {
        int x = 12 + i * (mw + 8);
        drawCard(g, { x, 198, mw, 86 });
        g.setColour(ui::kText);
        g.setFont(juce::FontOptions(12.2f, juce::Font::bold));
        g.drawText(layerTitles[static_cast<size_t>(i)], x + 10, 206, 100, 18, juce::Justification::centredLeft);
        if (i == 4) {
            g.setColour(ui::kMuted);
            g.setFont(juce::FontOptions(11.5f));
            g.drawText(atmosSumText_, x + 10, 232, mw - 20, 20, juce::Justification::centredLeft);
        }
    }

    // 3. LEFT COLUMN: CHORD PROGRESSION CARD
    drawCard(g, { 12, 292, 686, 258 });
    auto snap = processor_.getPatternSnapshot();
    int nb = snap ? snap->bars : 8;
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(13.5f, juce::Font::bold));
    g.drawText("Chord Progression (" + juce::String(nb) + " Bars - Click chord, L lock, R swap)",
               24, 300, 360, 20, juce::Justification::centredLeft);

    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("Jazziness", 386, 303, 56, 16, juce::Justification::centredRight);
    g.drawText("Strum", 516, 303, 40, 16, juce::Justification::centredRight);

    // Bottom 3 rhythm/mode sub-cards inside Chord card
    g.setColour(ui::kBorder);
    g.drawHorizontalLine(488, 24.0f, 686.0f);
    const std::array<const char*, 3> subLabels = { "Keys Rhythm", "Guitar Comp Mode", "Bass Pattern" };
    int sw = (662 - 16) / 3;
    for (int i = 0; i < 3; ++i) {
        int sx = 24 + i * (sw + 8);
        drawCard(g, { sx, 495, sw, 46 }, 8.0f, ui::kSubCard);
        g.setColour(ui::kMuted);
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText(subLabels[static_cast<size_t>(i)], sx + 8, 498, sw - 16, 14, juce::Justification::centredLeft);
    }

    // 4. LEFT BOTTOM: DRUMS, LATIN/WORLD PERC & FOLEY CARD
    drawCard(g, { 12, 558, 686, 256 });
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(13.5f, juce::Font::bold));
    g.drawText("Drums, Latin/World Perc & Foley (12 GM Tracks)", 24, 566, 330, 20, juce::Justification::centredLeft);

    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("Swing", 360, 568, 38, 16, juce::Justification::centredRight);
    g.drawText("Pocket", 478, 568, 42, 16, juce::Justification::centredRight);
    g.drawText("Foley", 596, 568, 34, 16, juce::Justification::centredRight);
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText(swingText_, 446, 568, 32, 16, juce::Justification::centredLeft);
    g.drawText(pocketText_, 566, 568, 34, 16, juce::Justification::centredLeft);

    // 5. RIGHT TOP: ATMOSPHERE & AMBIENT CARD
    const int rx = 708, rw = W - rx - 12;
    drawCard(g, { rx, 292, rw, 198 });
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(13.5f, juce::Font::bold));
    g.drawText("Atmosphere & Ambient (9 Textures)", rx + 12, 300, 260, 20, juce::Justification::centredLeft);

    // Slot A & Slot B sub-cards
    drawCard(g, { rx + 12, 328, rw - 24, 60 }, 8.0f, ui::kSubCard);
    drawCard(g, { rx + 12, 396, rw - 24, 60 }, 8.0f, ui::kSubCard);

    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(10.8f, juce::Font::bold));
    g.drawText("SLOT A", rx + 22, 336, 48, 22, juce::Justification::centredLeft);
    g.drawText("SLOT B", rx + 22, 404, 48, 22, juce::Justification::centredLeft);

    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(11.2f));
    g.drawText(atmosAText_, rx + rw - 54, 336, 36, 22, juce::Justification::centredRight);
    g.drawText(atmosBText_, rx + rw - 54, 404, 36, 22, juce::Justification::centredRight);

    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("Atmos Tone (LP)", rx + 14, 463, 98, 18, juce::Justification::centredLeft);
    g.setColour(ui::kText);
    g.drawText(atmosToneText_, rx + rw - 60, 463, 46, 18, juce::Justification::centredRight);

    // 6. RIGHT BOTTOM: ARTURIA-STYLE LO-FI / TAPE FX RACK (10 HORIZONTAL CARDS)
    drawCard(g, { rx, 498, rw, 316 });
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(13.5f, juce::Font::bold));
    g.drawText("Arturia-Style Lo-Fi / Tape FX Rack (10 FX)", rx + 12, 506, 290, 20, juce::Justification::centredLeft);

    int fxW = (rw - 32) / 2;
    int fxH = 48;
    for (int i = 0; i < kNumFx; ++i) {
        int col = i % 2, row = i / 2;
        int fxX = rx + 12 + col * (fxW + 8);
        int fxY = 534 + row * (fxH + 6);
        drawCard(g, { fxX, fxY, fxW, fxH }, 8.0f, ui::kSubCard);

        g.setColour(ui::kText);
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText(kFxTitles[static_cast<size_t>(i)], fxX + 9, fxY + 5, fxW - 56, 16, juce::Justification::centredLeft);

        g.setColour(ui::kMuted);
        g.setFont(juce::FontOptions(11.0f));
        g.drawText(fxValTexts_[static_cast<size_t>(i)], fxX + fxW - 52, fxY + 5, 44, 16, juce::Justification::centredRight);
    }
}

void TapeChordAudioProcessorEditor::resized() {
    const int W = getWidth();

    // 1. Header
    tapeReels_.setBounds(24, 17, 84, 38);
    playBtn_.setBounds(W - 384, 19, 80, 32);
    randKitBtn_.setBounds(W - 296, 19, 92, 32);
    genAllBtn_.setBounds(W - 196, 19, 108, 32);
    midiOutBtn_.setBounds(W - 84, 24, 68, 22);

    // Row 2 controls
    kitBox_.setBounds(24, 83, 312, 26);
    keyBox_.setBounds(346, 83, 80, 26);
    scaleBox_.setBounds(436, 83, 204, 26);
    barsBox_.setBounds(650, 83, 158, 26);
    bpmSlider_.setBounds(818, 86, 154, 20);
    masterSlider_.setBounds(982, 86, W - 1004, 20);

    // Row 3 Quick Kit Pills
    quickKitBar_.setBounds(24, 114, W - 48, 30);

    // Row 4 Native Drag & Drop MIDI Handles (right aligned)
    int dy = 155, dh = 26;
    dragAll_.setBounds(W - 186, dy, 162, dh);
    dragDrums_.setBounds(W - 308, dy, 116, dh);
    dragBass_.setBounds(W - 394, dy, 80, dh);
    dragGuitar_.setBounds(W - 484, dy, 84, dh);
    dragChords_.setBounds(W - 576, dy, 86, dh);

    // 2. Five Layer Mixer Cards
    const int mw = (W - 24 - 32) / 5;
    auto layoutMixer = [&](int idx, juce::ComboBox* preset, juce::Slider& vol, juce::TextButton& muteBtn, juce::TextButton* regenBtn) {
        int x = 12 + idx * (mw + 8);
        muteBtn.setBounds(x + mw - 46, 204, 38, 20);
        if (regenBtn) regenBtn->setBounds(x + mw - 86, 204, 36, 20);
        if (preset) preset->setBounds(x + 10, 230, mw - 20, 24);
        vol.setBounds(x + 8, 260, mw - 16, 18);
    };
    layoutMixer(0, &keysPresetBox_, keysVol_, muteKeysBtn_, &regenChordsBtn_);
    layoutMixer(1, &guitarPresetBox_, guitarVol_, muteGuitarBtn_, &regenGuitarBtn_);
    layoutMixer(2, &bassPresetBox_, bassVol_, muteBassBtn_, &regenBassBtn_);
    layoutMixer(3, &drumStyleBox_, drumsVol_, muteDrumsBtn_, &regenDrumsBtn_);
    layoutMixer(4, nullptr, atmosVol_, muteAtmosBtn_, nullptr);

    // 3. Left Top: Chord Progression
    spiceSlider_.setBounds(444, 302, 70, 18);
    strumSlider_.setBounds(558, 302, 62, 18);
    turnaroundsBtn_.setBounds(624, 300, 72, 20);

    chordViewport_.setBounds(21, 326, 668, 156);
    chordStrip_.setBounds(0, 0, chordViewport_.getWidth() - 10, chordStrip_.getDesiredHeight(chordViewport_.getWidth()));

    int sw = (662 - 16) / 3;
    keysRhythmBox_.setBounds(24 + 6, 514, sw - 12, 22);
    guitarModeBox_.setBounds(24 + (sw + 8) + 6, 514, sw - 12, 22);
    bassStyleBox_.setBounds(24 + 2 * (sw + 8) + 6, 514, sw - 12, 22);

    // 4. Left Bottom: Drums & Foley 12x16 Grid
    swingSlider_.setBounds(400, 567, 46, 18);
    pocketSlider_.setBounds(522, 567, 44, 18);
    foleySlider_.setBounds(632, 567, 56, 18);
    drumGrid_.setBounds(22, 592, 666, 214);

    // 5. Right Top: Atmosphere
    const int rx = 708, rw = W - rx - 12;
    atmosFollowBtn_.setBounds(rx + rw - 92, 300, 82, 20);
    atmosABox_.setBounds(rx + 74, 334, rw - 134, 24);
    atmosALevel_.setBounds(rx + 20, 364, rw - 40, 18);
    atmosBBox_.setBounds(rx + 74, 402, rw - 134, 24);
    atmosBLevel_.setBounds(rx + 20, 432, rw - 40, 18);
    atmosTone_.setBounds(rx + 114, 463, rw - 178, 18);

    // 6. Right Bottom: 10 FX Sliders
    resetFxBtn_.setBounds(rx + rw - 76, 504, 64, 22);
    int fxW = (rw - 32) / 2;
    int fxH = 48;
    for (int i = 0; i < kNumFx; ++i) {
        int col = i % 2, row = i / 2;
        int fxX = rx + 12 + col * (fxW + 8);
        int fxY = 534 + row * (fxH + 6);
        fxSliders_[static_cast<size_t>(i)].setBounds(fxX + 8, fxY + 24, fxW - 16, 18);
    }
}
