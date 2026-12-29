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
const std::array<float, 6> kZoomLevels = { 0.90f, 1.00f, 1.10f, 1.25f, 1.40f, 1.50f };

void drawCard(juce::Graphics& g, juce::Rectangle<int> r, float radius = 11.0f, juce::Colour fill = ui::kCard) {
    auto rf = r.toFloat();
    g.setColour(juce::Colour(0x0c000000));
    g.fillRoundedRectangle(rf.translated(0.0f, 1.5f), radius);
    g.setColour(fill);
    g.fillRoundedRectangle(rf, radius);
    g.setColour(ui::kBorder);
    g.drawRoundedRectangle(rf.reduced(0.5f), radius, 1.1f);
}
} // namespace

TapeChordAudioProcessorEditor::TapeChordAudioProcessorEditor(TapeChordAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processor_(p),
      quickKitBar_(p),
      dragChords_(p, tapechord::ExportTarget::Chords, "Chords", false),
      dragGuitar_(p, tapechord::ExportTarget::Guitar, "Guitar", false),
      dragBass_(p, tapechord::ExportTarget::Bass, "Bass", false),
      dragDrums_(p, tapechord::ExportTarget::Drums, "Drums", false),
      dragAll_(p, tapechord::ExportTarget::All, "ALL MIDI", true),
      dragWavKeys_(p, tapechord::AudioExportTarget::Keys, "Keys", false),
      dragWavGuitar_(p, tapechord::AudioExportTarget::Guitar, "Guitar", false),
      dragWavBass_(p, tapechord::AudioExportTarget::Bass, "Bass", false),
      dragWavDrums_(p, tapechord::AudioExportTarget::Drums, "Drums", false),
      dragWavMix_(p, tapechord::AudioExportTarget::FullMix, "FULL MIX .wav", true),
      chordStrip_(p),
      drumGrid_(p)
{
    setLookAndFeel(&lnf_);

    // Mount scalable logical canvas inside resizable editor
    content_.onPaint = [this](juce::Graphics& g) { paintCanvas(g); };
    addAndMakeVisible(content_);

    content_.addAndMakeVisible(tapeReels_);
    content_.addAndMakeVisible(quickKitBar_);

    auto initCombo = [&](juce::ComboBox& box, const char* paramId) {
        if (auto* ch = dynamic_cast<juce::AudioParameterChoice*>(processor_.apvts.getParameter(paramId)))
            box.addItemList(ch->choices, 1);
        content_.addAndMakeVisible(box);
        comboAtts_.push_back(std::make_unique<ComboAtt>(processor_.apvts, paramId, box));
    };

    auto initSlider = [&](juce::Slider& s, const char* paramId) {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        content_.addAndMakeVisible(s);
        sliderAtts_.push_back(std::make_unique<SliderAtt>(processor_.apvts, paramId, s));
    };

    auto initToggle = [&](juce::ToggleButton& b, const char* paramId) {
        content_.addAndMakeVisible(b);
        buttonAtts_.push_back(std::make_unique<ButtonAtt>(processor_.apvts, paramId, b));
    };

    // Primary Blue PLAY toggle button
    playBtn_.getProperties().set("boldBtn", true);
    playBtn_.setColour(juce::TextButton::buttonColourId, ui::kPrimary);
    playBtn_.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    content_.addAndMakeVisible(playBtn_);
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
    genAllBtn_.getProperties().set("boldBtn", true);
    content_.addAndMakeVisible(randKitBtn_);
    content_.addAndMakeVisible(genAllBtn_);
    initToggle(midiOutBtn_, "midiOut");

    // 2K / HiDPI UI Zoom selector (90% - 150%)
    zoomBox_.addItemList({ "90%", "100%", "110%", "125%", "140%", "150%" }, 1);
    zoomBox_.setTooltip("UI Zoom (crisp vector scaling for 2K & Retina displays)");
    content_.addAndMakeVisible(zoomBox_);

    initCombo(kitBox_, "kit");
    initCombo(keyBox_, "key");
    initCombo(scaleBox_, "scale");
    initCombo(barsBox_, "bars");
    initSlider(bpmSlider_, "bpm");
    initSlider(masterSlider_, "masterVol");

    for (auto* h : { &dragChords_, &dragGuitar_, &dragBass_, &dragDrums_, &dragAll_ })
        content_.addAndMakeVisible(h);
    for (auto* w : { &dragWavKeys_, &dragWavGuitar_, &dragWavBass_, &dragWavDrums_, &dragWavMix_ })
        content_.addAndMakeVisible(w);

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
        btn.getProperties().set("boldBtn", true);
        content_.addAndMakeVisible(btn);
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
        content_.addAndMakeVisible(b);
    }

    // Chord strip inside Viewport
    chordViewport_.setViewedComponent(&chordStrip_, false);
    chordViewport_.setScrollBarsShown(true, false);
    content_.addAndMakeVisible(chordViewport_);
    content_.addAndMakeVisible(drumGrid_);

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
    content_.addAndMakeVisible(resetFxBtn_);
    resetFxBtn_.onClick = [this] {
        // Clean, warm v2.0 zero-distortion studio defaults
        const std::array<float, 10> defs = { 0.18f, 0.08f, 0.78f, 0.03f, 0.0f, 0.24f, 0.16f, 0.36f, 0.18f, 0.16f };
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
    barsBox_.onChange = [this] { processor_.regenerateChords(false); layoutCanvas(); };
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

    // Resizable window with locked aspect ratio + automatic 2K screen-aware default zoom
    setResizable(true, true);
    if (auto* boundsConstrainer = getConstrainer()) {
        boundsConstrainer->setFixedAspectRatio(static_cast<double>(kBaseW) / static_cast<double>(kBaseH));
    }
    setResizeLimits(static_cast<int>(kBaseW * 0.75f), static_cast<int>(kBaseH * 0.75f),
                    static_cast<int>(kBaseW * 1.75f), static_cast<int>(kBaseH * 1.75f));

    int defaultZoomIdx = 1; // 100% (1280x860)
    if (const auto* disp = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) {
        auto area = disp->userArea;
        if (area.getWidth() >= 2200 && area.getHeight() >= 1200)
            defaultZoomIdx = 3; // 125% (1600x1075) -> super crisp on 2K (2560x1440) monitors!
        else if (area.getWidth() >= 1680 && area.getHeight() >= 1000)
            defaultZoomIdx = 2; // 110% (1408x946)
    }

    zoomBox_.setSelectedItemIndex(defaultZoomIdx, juce::dontSendNotification);
    zoomBox_.onChange = [this] {
        int zi = zoomBox_.getSelectedItemIndex();
        if (zi >= 0 && zi < static_cast<int>(kZoomLevels.size()))
            applyZoomFactor(kZoomLevels[static_cast<size_t>(zi)]);
    };

    layoutCanvas();
    applyZoomFactor(kZoomLevels[static_cast<size_t>(defaultZoomIdx)]);

    updateLiveReadouts();
    startTimerHz(20);
}

TapeChordAudioProcessorEditor::~TapeChordAudioProcessorEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void TapeChordAudioProcessorEditor::applyZoomFactor(float scale) {
    float s = std::clamp(scale, 0.75f, 1.75f);
    setSize(static_cast<int>(std::round(static_cast<float>(kBaseW) * s)),
            static_cast<int>(std::round(static_cast<float>(kBaseH) * s)));
}

void TapeChordAudioProcessorEditor::updateLiveReadouts() {
    auto getRaw = [&](const char* id) { return processor_.apvts.getRawParameterValue(id)->load(); };

    bool freePlay = getRaw("freePlay") > 0.5f;
    playBtn_.setButtonText(freePlay ? "STOP" : "PLAY");
    playBtn_.setColour(juce::TextButton::buttonColourId, freePlay ? juce::Colour(0xffc93832) : ui::kPrimary);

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
    float atHz = 1000.0f * std::pow(16.0f, getRaw("atmosTone"));
    atmosToneText_ = (atHz >= 1000.0f) ? (juce::String(atHz / 1000.0f, 1) + "kHz") : (juce::String(static_cast<int>(atHz)) + "Hz");

    int aIdx = std::clamp(static_cast<int>(getRaw("atmosA")), 0, tapechord::kNumAtmosTypes - 1);
    int bIdx = std::clamp(static_cast<int>(getRaw("atmosB")), 0, tapechord::kNumAtmosTypes - 1);
    auto shortAt = [](int idx) -> juce::String {
        static const char* s[10] = { "Ocean", "Rain", "Vinyl", "River", "Cafe", "Fire", "Night", "Wind", "Forest", "Off" };
        return s[idx];
    };
    atmosSumText_ = shortAt(aIdx) + " + " + shortAt(bIdx);

    for (int i = 0; i < kNumFx; ++i) {
        float val = getRaw(kFxParamIds[static_cast<size_t>(i)]);
        if (i == 2) { // Lo-Fi LP Tone
            float hz = 1200.0f * std::pow(15.0f, val);
            fxValTexts_[2] = (hz >= 1000.0f) ? (juce::String(hz / 1000.0f, 1) + "kHz") : (juce::String(static_cast<int>(hz)) + "Hz");
        } else if (i == 3) { // Radio HP Cut
            float hz = 25.0f * std::pow(32.0f, val);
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
    content_.repaint();
}

void TapeChordAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(ui::kBg);
}

void TapeChordAudioProcessorEditor::paintCanvas(juce::Graphics& g) {
    g.fillAll(ui::kBg);

    constexpr int W = kBaseW;

    // 1. TOP HEADER CARD
    drawCard(g, { 12, 10, W - 24, 188 });

    // Title, badges & subtitle
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(20.5f, juce::Font::bold));
    g.drawText("TAPECHORD", 120, 15, 146, 25, juce::Justification::centredLeft);

    // Subtle Ultra Studio Pill
    g.setColour(ui::kPrimaryTint);
    g.fillRoundedRectangle(268.0f, 17.0f, 96.0f, 22.0f, 11.0f);
    g.setColour(ui::kPrimary);
    g.setFont(juce::FontOptions(12.2f, juce::Font::bold));
    g.drawText("Ultra Studio", 268, 17, 96, 22, juce::Justification::centred);

    // Pill: BAR X / Y
    g.setColour(ui::kSubCard);
    g.fillRoundedRectangle(372.0f, 17.0f, 94.0f, 22.0f, 6.0f);
    g.setColour(ui::kBorderDark);
    g.drawRoundedRectangle(372.0f, 17.0f, 94.0f, 22.0f, 6.0f, 1.0f);
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(12.2f, juce::Font::bold));
    g.drawText(barBadgeText_, 372, 17, 94, 22, juce::Justification::centred);

    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(12.4f));
    g.drawText("19 Lo-Fi & Bossa Kits  |  4/8/16 Bars  |  Lossless 48kHz Multi-Velocity Engine  |  MIDI + 24-bit FX WAV",
               120, 42, 700, 18, juce::Justification::centredLeft);

    // Divider line 1
    g.setColour(ui::kBorder);
    g.drawHorizontalLine(65, 24.0f, static_cast<float>(W - 24));

    // Row 2 Labels
    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(12.4f, juce::Font::bold));
    g.drawText("Beat Kit (19 Kits)", 24, 69, 250, 16, juce::Justification::centredLeft);
    g.drawText("Key", 374, 69, 76, 16, juce::Justification::centredLeft);
    g.drawText("Scale / Style", 468, 69, 200, 16, juce::Justification::centredLeft);
    g.drawText("Phrase Length", 702, 69, 146, 16, juce::Justification::centredLeft);
    g.drawText("BPM", 866, 69, 60, 16, juce::Justification::centredLeft);
    g.drawText("Master Vol", 1066, 69, 96, 16, juce::Justification::centredLeft);

    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText(bpmText_, 994, 69, 58, 16, juce::Justification::centredRight);
    g.drawText(volText_, W - 82, 69, 58, 16, juce::Justification::centredRight);

    // Divider line 2 (above Drag & Drop bar)
    g.setColour(ui::kBorder);
    g.drawHorizontalLine(154, 24.0f, static_cast<float>(W - 24));

    g.setColour(ui::kPrimary);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText("DRAG MIDI:", 24, 162, 86, 26, juce::Justification::centredLeft);

    g.setColour(ui::kBorderDark);
    g.drawVerticalLine(568, 162.0f, 188.0f);

    g.setColour(juce::Colour(0xff0f766e));
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText("DRAG AUDIO (FX WAV):", 580, 162, 166, 26, juce::Justification::centredLeft);

    // 2. FIVE LAYER MIXER CARDS
    const int mw = 244;
    const int mgap = 9;
    const std::array<const char*, 5> layerTitles = { "Keys (14)", "Guitar (7)", "Bass (6)", "Drums (10)", "Atmos (9)" };
    for (int i = 0; i < 5; ++i) {
        int x = 12 + i * (mw + mgap);
        drawCard(g, { x, 206, mw, 92 });
        g.setColour(ui::kText);
        g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        g.drawText(layerTitles[static_cast<size_t>(i)], x + 12, 213, 120, 20, juce::Justification::centredLeft);
        if (i == 4) {
            g.setColour(ui::kPrimary);
            g.setFont(juce::FontOptions(13.2f, juce::Font::bold));
            g.drawText(atmosSumText_, x + 12, 242, mw - 24, 22, juce::Justification::centredLeft);
        }
    }

    // 3. LEFT COLUMN: CHORD PROGRESSION CARD
    drawCard(g, { 12, 306, 746, 268 });
    auto snap = processor_.getPatternSnapshot();
    int nb = snap ? snap->bars : 8;
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText("Chord Progression (" + juce::String(nb) + " Bars)",
               24, 313, 240, 22, juce::Justification::centredLeft);

    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(12.4f, juce::Font::bold));
    g.drawText("Jazz", 360, 315, 40, 18, juce::Justification::centredRight);
    g.drawText("Strum", 494, 315, 48, 18, juce::Justification::centredRight);

    // Bottom 3 rhythm/mode sub-cards inside Chord card
    g.setColour(ui::kBorder);
    g.drawHorizontalLine(510, 24.0f, 746.0f);
    const std::array<const char*, 3> subLabels = { "Keys Rhythm", "Guitar Comp Mode", "Bass Pattern" };
    int sw = (722 - 16) / 3;
    for (int i = 0; i < 3; ++i) {
        int sx = 24 + i * (sw + 8);
        drawCard(g, { sx, 517, sw, 49 }, 8.0f, ui::kSubCard);
        g.setColour(ui::kMuted);
        g.setFont(juce::FontOptions(12.2f, juce::Font::bold));
        g.drawText(subLabels[static_cast<size_t>(i)], sx + 10, 520, sw - 20, 16, juce::Justification::centredLeft);
    }

    // 4. LEFT BOTTOM: DRUMS, LATIN/WORLD PERC & FOLEY CARD
    drawCard(g, { 12, 582, 746, 268 });
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText("Drums, Perc & Foley (12 GM)", 24, 589, 248, 22, juce::Justification::centredLeft);

    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(12.4f, juce::Font::bold));
    g.drawText("Swing", 286, 591, 48, 18, juce::Justification::centredRight);
    g.drawText("Pocket", 450, 591, 50, 18, juce::Justification::centredRight);
    g.drawText("Foley", 616, 591, 44, 18, juce::Justification::centredRight);

    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(12.6f, juce::Font::bold));
    g.drawText(swingText_, 408, 591, 40, 18, juce::Justification::centredLeft);
    g.drawText(pocketText_, 570, 591, 44, 18, juce::Justification::centredLeft);

    // 5. RIGHT TOP: ATMOSPHERE & AMBIENCE CARD
    constexpr int rx = 768;
    constexpr int rw = W - rx - 12; // 500
    drawCard(g, { rx, 306, rw, 204 });
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText("Atmosphere & Ambience", rx + 12, 313, 250, 22, juce::Justification::centredLeft);

    // Slot A & Slot B sub-cards
    drawCard(g, { rx + 12, 342, rw - 24, 64 }, 8.0f, ui::kSubCard);
    drawCard(g, { rx + 12, 412, rw - 24, 64 }, 8.0f, ui::kSubCard);

    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(12.4f, juce::Font::bold));
    g.drawText("SLOT A", rx + 22, 350, 58, 22, juce::Justification::centredLeft);
    g.drawText("SLOT B", rx + 22, 420, 58, 22, juce::Justification::centredLeft);

    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(12.8f, juce::Font::bold));
    g.drawText(atmosAText_, rx + rw - 66, 350, 46, 22, juce::Justification::centredRight);
    g.drawText(atmosBText_, rx + rw - 66, 420, 46, 22, juce::Justification::centredRight);

    g.setColour(ui::kMuted);
    g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
    g.drawText("Atmos Tone (LP)", rx + 14, 483, 120, 20, juce::Justification::centredLeft);
    g.setColour(ui::kPrimary);
    g.setFont(juce::FontOptions(12.8f, juce::Font::bold));
    g.drawText(atmosToneText_, rx + rw - 72, 483, 58, 20, juce::Justification::centredRight);

    // 6. RIGHT BOTTOM: LO-FI / TAPE FX RACK (10 CARDS)
    drawCard(g, { rx, 518, rw, 332 });
    g.setColour(ui::kText);
    g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
    g.drawText("Lo-Fi / Tape FX Rack (10 FX)", rx + 12, 525, 290, 22, juce::Justification::centredLeft);

    int fxW = (rw - 24 - 10) / 2;
    int fxH = 52;
    for (int i = 0; i < kNumFx; ++i) {
        int col = i % 2, row = i / 2;
        int fxX = rx + 12 + col * (fxW + 10);
        int fxY = 556 + row * (fxH + 6);
        drawCard(g, { fxX, fxY, fxW, fxH }, 8.0f, ui::kSubCard);

        g.setColour(ui::kText);
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText(kFxTitles[static_cast<size_t>(i)], fxX + 10, fxY + 6, fxW - 68, 18, juce::Justification::centredLeft);

        g.setColour(ui::kPrimary);
        g.setFont(juce::FontOptions(12.6f, juce::Font::bold));
        g.drawText(fxValTexts_[static_cast<size_t>(i)], fxX + fxW - 60, fxY + 6, 50, 18, juce::Justification::centredRight);
    }
}

void TapeChordAudioProcessorEditor::layoutCanvas() {
    constexpr int W = kBaseW;

    // 1. Header
    tapeReels_.setBounds(24, 17, 86, 40);
    playBtn_.setBounds(784, 19, 82, 34);
    randKitBtn_.setBounds(874, 19, 102, 34);
    genAllBtn_.setBounds(984, 19, 98, 34);
    midiOutBtn_.setBounds(1090, 23, 86, 26);
    zoomBox_.setBounds(1182, 19, 74, 34);

    // Row 2 controls
    kitBox_.setBounds(24, 87, 340, 28);
    keyBox_.setBounds(374, 87, 84, 28);
    scaleBox_.setBounds(468, 87, 224, 28);
    barsBox_.setBounds(702, 87, 152, 28);
    bpmSlider_.setBounds(864, 90, 188, 22);
    masterSlider_.setBounds(1064, 90, W - 1088, 22);

    // Row 3 Quick Kit Pills
    quickKitBar_.setBounds(24, 120, W - 48, 30);

    // Row 4 Side-by-Side Native MIDI + 24-bit FX WAV Drag & Drop Handles
    int dy = 161, dh = 28;
    dragChords_.setBounds(114, dy, 80, dh);
    dragGuitar_.setBounds(200, dy, 74, dh);
    dragBass_.setBounds(280, dy, 66, dh);
    dragDrums_.setBounds(352, dy, 76, dh);
    dragAll_.setBounds(434, dy, 120, dh);

    dragWavKeys_.setBounds(750, dy, 68, dh);
    dragWavGuitar_.setBounds(824, dy, 72, dh);
    dragWavBass_.setBounds(902, dy, 64, dh);
    dragWavDrums_.setBounds(972, dy, 74, dh);
    dragWavMix_.setBounds(1052, dy, 204, dh);

    // 2. Five Layer Mixer Cards
    const int mw = 244;
    const int mgap = 9;
    auto layoutMixer = [&](int idx, juce::ComboBox* preset, juce::Slider& vol, juce::TextButton& muteBtn, juce::TextButton* regenBtn) {
        int x = 12 + idx * (mw + mgap);
        muteBtn.setBounds(x + mw - 56, 211, 46, 23);
        if (regenBtn) regenBtn->setBounds(x + mw - 104, 211, 44, 23);
        if (preset) preset->setBounds(x + 10, 240, mw - 20, 26);
        vol.setBounds(x + 8, 271, mw - 16, 20);
    };
    layoutMixer(0, &keysPresetBox_, keysVol_, muteKeysBtn_, &regenChordsBtn_);
    layoutMixer(1, &guitarPresetBox_, guitarVol_, muteGuitarBtn_, &regenGuitarBtn_);
    layoutMixer(2, &bassPresetBox_, bassVol_, muteBassBtn_, &regenBassBtn_);
    layoutMixer(3, &drumStyleBox_, drumsVol_, muteDrumsBtn_, &regenDrumsBtn_);
    layoutMixer(4, nullptr, atmosVol_, muteAtmosBtn_, nullptr);

    // 3. Left Top: Chord Progression
    spiceSlider_.setBounds(404, 314, 86, 20);
    strumSlider_.setBounds(544, 314, 82, 20);
    turnaroundsBtn_.setBounds(632, 312, 118, 24);

    chordViewport_.setBounds(22, 342, 726, 164);
    chordStrip_.setBounds(0, 0, chordViewport_.getWidth() - 10, chordStrip_.getDesiredHeight(chordViewport_.getWidth()));

    int sw = (722 - 16) / 3;
    keysRhythmBox_.setBounds(24 + 8, 537, sw - 16, 24);
    guitarModeBox_.setBounds(24 + (sw + 8) + 8, 537, sw - 16, 24);
    bassStyleBox_.setBounds(24 + 2 * (sw + 8) + 8, 537, sw - 16, 24);

    // 4. Left Bottom: Drums & Foley 12x16 Grid
    swingSlider_.setBounds(338, 590, 68, 20);
    pocketSlider_.setBounds(502, 590, 66, 20);
    foleySlider_.setBounds(662, 590, 86, 20);
    drumGrid_.setBounds(22, 618, 726, 224);

    // 5. Right Top: Atmosphere
    constexpr int rx = 768;
    constexpr int rw = W - rx - 12; // 500
    atmosFollowBtn_.setBounds(rx + rw - 118, 312, 106, 24);
    atmosABox_.setBounds(rx + 84, 348, rw - 156, 26);
    atmosALevel_.setBounds(rx + 20, 380, rw - 40, 20);
    atmosBBox_.setBounds(rx + 84, 418, rw - 156, 26);
    atmosBLevel_.setBounds(rx + 20, 450, rw - 40, 20);
    atmosTone_.setBounds(rx + 136, 483, rw - 212, 20);

    // 6. Right Bottom: 10 FX Sliders
    resetFxBtn_.setBounds(rx + rw - 98, 523, 86, 26);
    int fxW = (rw - 24 - 10) / 2;
    int fxH = 52;
    for (int i = 0; i < kNumFx; ++i) {
        int col = i % 2, row = i / 2;
        int fxX = rx + 12 + col * (fxW + 10);
        int fxY = 556 + row * (fxH + 6);
        fxSliders_[static_cast<size_t>(i)].setBounds(fxX + 8, fxY + 27, fxW - 16, 20);
    }
}

void TapeChordAudioProcessorEditor::resized() {
    float scaleX = static_cast<float>(getWidth()) / static_cast<float>(kBaseW);
    float scaleY = static_cast<float>(getHeight()) / static_cast<float>(kBaseH);
    float scale = std::min(scaleX, scaleY);
    lnf_.uiScale = scale;

    content_.setBounds(0, 0, kBaseW, kBaseH);
    content_.setTransform(juce::AffineTransform::scale(scale));
}
