#include "TapeChordFXEditor.h"
#include <cmath>

namespace {
const std::array<const char*, 10> kFxIds = {
    "fxWow", "fxDrive", "fxLp", "fxHp", "fxCrush",
    "fxChorus", "fxTrem", "fxSpace", "fxDelay", "fxDuck"
};
const std::array<const char*, 10> kFxLabels = {
    "Wow & Flutter", "Tape Drive", "Lo-Fi LP Tone", "Radio HP Cut", "SP-404 Bitcrush",
    "BBD Chorus", "Stereo Tremolo", "Plate Reverb", "Tape Echo Delay", "Beat Auto-Duck"
};
const std::array<float, 6> kZooms = { 0.90f, 1.00f, 1.10f, 1.25f, 1.40f, 1.50f };

void drawFxCard(juce::Graphics& g, juce::Rectangle<int> r, float rad = 11.0f, juce::Colour fill = fxui::kCard) {
    auto rf = r.toFloat();
    g.setColour(juce::Colour(0x0c000000));
    g.fillRoundedRectangle(rf.translated(0.0f, 1.5f), rad);
    g.setColour(fill);
    g.fillRoundedRectangle(rf, rad);
    g.setColour(fxui::kBorder);
    g.drawRoundedRectangle(rf.reduced(0.5f), rad, 1.1f);
}
} // namespace

TapeChordFXEditor::TapeChordFXEditor(TapeChordFXProcessor& p)
    : AudioProcessorEditor(&p), processor_(p)
{
    setLookAndFeel(&lnf_);
    content_.onPaint = [this](juce::Graphics& g) { paintCanvas(g); };
    addAndMakeVisible(content_);

    auto initCombo = [&](juce::ComboBox& box, const char* id) {
        if (auto* ch = dynamic_cast<juce::AudioParameterChoice*>(processor_.apvts.getParameter(id)))
            box.addItemList(ch->choices, 1);
        content_.addAndMakeVisible(box);
        comboAtts_.push_back(std::make_unique<ComboAtt>(processor_.apvts, id, box));
    };
    auto initSlider = [&](juce::Slider& s, const char* id) {
        s.setSliderStyle(juce::Slider::LinearHorizontal);
        s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        content_.addAndMakeVisible(s);
        sliderAtts_.push_back(std::make_unique<SliderAtt>(processor_.apvts, id, s));
    };

    initCombo(presetBox_, "preset");
    presetBox_.onChange = [this] {
        int idx = presetBox_.getSelectedItemIndex();
        if (idx >= 0 && idx != processor_.getCurrentProgram())
            processor_.applyPreset(idx, true);
    };

    zoomBox_.addItemList({ "90%", "100%", "110%", "125%", "140%", "150%" }, 1);
    content_.addAndMakeVisible(zoomBox_);

    initSlider(mixSlider_, "mix");
    initSlider(outSlider_, "outVol");
    content_.addAndMakeVisible(resetBtn_);
    resetBtn_.onClick = [this] { processor_.applyPreset(tapechord_fx::kNumFxPresets - 1, true); };

    initCombo(atmosABox_, "atmosA");
    initCombo(atmosBBox_, "atmosB");
    initSlider(atmosVol_, "atmosVol");
    initSlider(atmosALevel_, "atmosLevelA");
    initSlider(atmosBLevel_, "atmosLevelB");
    initSlider(atmosTone_, "atmosTone");
    content_.addAndMakeVisible(atmosFollowBtn_);
    buttonAtts_.push_back(std::make_unique<ButtonAtt>(processor_.apvts, "atmosFollow", atmosFollowBtn_));

    content_.addAndMakeVisible(muteAtmosBtn_);
    muteAtmosBtn_.onClick = [this] {
        if (auto* mp = processor_.apvts.getParameter("muteAtmos")) {
            bool cur = mp->getValue() > 0.5f;
            mp->beginChangeGesture();
            mp->setValueNotifyingHost(cur ? 0.0f : 1.0f);
            mp->endChangeGesture();
        }
    };

    for (int i = 0; i < kNumFx; ++i)
        initSlider(fxSliders_[static_cast<size_t>(i)], kFxIds[static_cast<size_t>(i)]);

    setResizable(true, true);
    if (auto* bc = getConstrainer())
        bc->setFixedAspectRatio(static_cast<double>(kBaseW) / static_cast<double>(kBaseH));
    setResizeLimits(static_cast<int>(kBaseW * 0.8f), static_cast<int>(kBaseH * 0.8f),
                    static_cast<int>(kBaseW * 1.75f), static_cast<int>(kBaseH * 1.75f));

    int defZoom = 1;
    if (const auto* disp = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) {
        if (disp->userArea.getWidth() >= 2200 && disp->userArea.getHeight() >= 1200) defZoom = 3; // 125% on 2K
        else if (disp->userArea.getWidth() >= 1680) defZoom = 2;
    }
    zoomBox_.setSelectedItemIndex(defZoom, juce::dontSendNotification);
    zoomBox_.onChange = [this] {
        int zi = zoomBox_.getSelectedItemIndex();
        if (zi >= 0 && zi < static_cast<int>(kZooms.size()))
            applyZoomFactor(kZooms[static_cast<size_t>(zi)]);
    };

    layoutCanvas();
    applyZoomFactor(kZooms[static_cast<size_t>(defZoom)]);
    updateReadouts();
    startTimerHz(20);
}

TapeChordFXEditor::~TapeChordFXEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void TapeChordFXEditor::applyZoomFactor(float s) {
    float c = std::clamp(s, 0.80f, 1.75f);
    setSize(static_cast<int>(std::round(static_cast<float>(kBaseW) * c)),
            static_cast<int>(std::round(static_cast<float>(kBaseH) * c)));
}

void TapeChordFXEditor::updateReadouts() {
    auto raw = [&](const char* id) { return processor_.apvts.getRawParameterValue(id)->load(); };
    mixText_ = juce::String(static_cast<int>(std::round(raw("mix") * 100.0f))) + "%";
    outText_ = juce::String(static_cast<int>(std::round(raw("outVol") * 100.0f))) + "%";
    atmosVolText_ = juce::String(static_cast<int>(std::round(raw("atmosVol") * 100.0f))) + "%";
    atmosAText_ = juce::String(static_cast<int>(std::round(raw("atmosLevelA") * 100.0f))) + "%";
    atmosBText_ = juce::String(static_cast<int>(std::round(raw("atmosLevelB") * 100.0f))) + "%";
    float atHz = 950.0f * std::pow(16.0f, raw("atmosTone"));
    atmosToneText_ = (atHz >= 1000.0f) ? (juce::String(atHz / 1000.0f, 1) + "kHz") : (juce::String(static_cast<int>(atHz)) + "Hz");

    bool muted = raw("muteAtmos") > 0.5f;
    muteAtmosBtn_.setButtonText(muted ? "MUTE" : "ON");
    muteAtmosBtn_.setColour(juce::TextButton::buttonColourId, muted ? fxui::kSecondary : fxui::kCard);
    muteAtmosBtn_.setColour(juce::TextButton::textColourOffId, muted ? fxui::kMuted : fxui::kText);

    for (int i = 0; i < kNumFx; ++i) {
        float v = raw(kFxIds[static_cast<size_t>(i)]);
        if (i == 2) {
            float hz = 1100.0f * std::pow(15.5f, v);
            fxValTexts_[2] = (hz >= 1000.0f) ? (juce::String(hz / 1000.0f, 1) + "kHz") : (juce::String(static_cast<int>(hz)) + "Hz");
        } else if (i == 3) {
            float hz = 22.0f * std::pow(32.0f, v);
            fxValTexts_[3] = juce::String(static_cast<int>(hz)) + "Hz";
        } else {
            fxValTexts_[static_cast<size_t>(i)] = juce::String(static_cast<int>(std::round(v * 100.0f))) + "%";
        }
    }
}

void TapeChordFXEditor::timerCallback() {
    if (processor_.isTransportPlayingNow())
        reelAngle_ += static_cast<float>(processor_.getCurrentBpm() / 80.0) * 0.08f;
    updateReadouts();
    content_.repaint();
}

void TapeChordFXEditor::paint(juce::Graphics& g) { g.fillAll(fxui::kBg); }

void TapeChordFXEditor::paintCanvas(juce::Graphics& g) {
    g.fillAll(fxui::kBg);
    constexpr int W = kBaseW;

    // 1. Header Card
    drawFxCard(g, { 12, 12, W - 24, 96 });

    // Mini Cassette Reels
    juce::Rectangle<float> rr(24.0f, 24.0f, 76.0f, 38.0f);
    g.setColour(fxui::kSubCard); g.fillRoundedRectangle(rr, 7.0f);
    g.setColour(fxui::kBorder);  g.drawRoundedRectangle(rr, 7.0f, 1.1f);
    for (float cx : { rr.getX() + 21.0f, rr.getRight() - 21.0f }) {
        float cy = rr.getCentreY();
        g.setColour(processor_.isTransportPlayingNow() ? fxui::kPrimary : fxui::kMuted);
        g.drawEllipse(cx - 10.0f, cy - 10.0f, 20.0f, 20.0f, 1.5f);
        g.setColour(fxui::kText);
        for (int k = 0; k < 3; ++k) {
            float a = reelAngle_ + static_cast<float>(k) * 2.094395f;
            g.drawLine(cx + std::cos(a) * 2.5f, cy + std::sin(a) * 2.5f,
                       cx + std::cos(a) * 7.5f, cy + std::sin(a) * 7.5f, 1.3f);
        }
    }

    g.setColour(fxui::kText);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("TAPECHORD FX", 112, 20, 185, 25, juce::Justification::centredLeft);

    g.setColour(fxui::kPrimaryTint);
    g.fillRoundedRectangle(300.0f, 22.0f, 118.0f, 22.0f, 11.0f);
    g.setColour(fxui::kPrimary);
    g.setFont(juce::FontOptions(12.2f, juce::Font::bold));
    g.drawText("Lo-Fi Multi-FX", 300, 22, 118, 22, juce::Justification::centred);

    g.setColour(fxui::kMuted);
    g.setFont(juce::FontOptions(12.4f));
    g.drawText("10 Analog Tape FX  |  Dattorro Plate Reverb  |  2-Slot Stereo Ambience",
               112, 46, 460, 18, juce::Justification::centredLeft);

    g.setColour(fxui::kMuted);
    g.setFont(juce::FontOptions(12.4f, juce::Font::bold));
    g.drawText("Preset", 24, 76, 54, 22, juce::Justification::centredLeft);
    g.drawText("Dry/Wet", 360, 76, 62, 22, juce::Justification::centredLeft);
    g.drawText("Output", 604, 76, 54, 22, juce::Justification::centredLeft);
    g.setColour(fxui::kPrimary);
    g.drawText(mixText_, 546, 76, 46, 22, juce::Justification::centredRight);
    g.drawText(outText_, W - 70, 76, 46, 22, juce::Justification::centredRight);

    // 2. Left Card: 10 Lo-Fi / Tape FX Rack
    drawFxCard(g, { 12, 118, 504, 450 });
    g.setColour(fxui::kText);
    g.setFont(juce::FontOptions(15.2f, juce::Font::bold));
    g.drawText("Lo-Fi / Tape FX Rack", 26, 128, 240, 22, juce::Justification::centredLeft);

    int fxW = (504 - 28 - 10) / 2;
    int fxH = 72;
    for (int i = 0; i < kNumFx; ++i) {
        int col = i % 2, row = i / 2;
        int fxX = 26 + col * (fxW + 10);
        int fxY = 160 + row * (fxH + 8);
        drawFxCard(g, { fxX, fxY, fxW, fxH }, 9.0f, fxui::kSubCard);
        g.setColour(fxui::kText);
        g.setFont(juce::FontOptions(13.4f, juce::Font::bold));
        g.drawText(kFxLabels[static_cast<size_t>(i)], fxX + 12, fxY + 10, fxW - 72, 20, juce::Justification::centredLeft);
        g.setColour(fxui::kPrimary);
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText(fxValTexts_[static_cast<size_t>(i)], fxX + fxW - 64, fxY + 10, 52, 20, juce::Justification::centredRight);
    }

    // 3. Right Card: 2-Slot Stereo Ambience
    constexpr int rx = 526, rw = W - rx - 12; // 322
    drawFxCard(g, { rx, 118, rw, 450 });
    g.setColour(fxui::kText);
    g.setFont(juce::FontOptions(15.2f, juce::Font::bold));
    g.drawText("Ambience Layer", rx + 14, 128, 170, 22, juce::Justification::centredLeft);

    // Master Atmos Vol
    drawFxCard(g, { rx + 14, 160, rw - 28, 66 }, 9.0f, fxui::kSubCard);
    g.setColour(fxui::kText);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText("Ambience Mix", rx + 26, 168, 140, 20, juce::Justification::centredLeft);
    g.setColour(fxui::kPrimary);
    g.drawText(atmosVolText_, rx + rw - 72, 168, 46, 20, juce::Justification::centredRight);

    // Slot A & Slot B
    drawFxCard(g, { rx + 14, 236, rw - 28, 108 }, 9.0f, fxui::kSubCard);
    drawFxCard(g, { rx + 14, 354, rw - 28, 108 }, 9.0f, fxui::kSubCard);
    g.setColour(fxui::kMuted);
    g.setFont(juce::FontOptions(12.6f, juce::Font::bold));
    g.drawText("SLOT A", rx + 26, 244, 70, 20, juce::Justification::centredLeft);
    g.drawText("SLOT B", rx + 26, 362, 70, 20, juce::Justification::centredLeft);
    g.setColour(fxui::kPrimary);
    g.drawText(atmosAText_, rx + rw - 72, 244, 46, 20, juce::Justification::centredRight);
    g.drawText(atmosBText_, rx + rw - 72, 362, 46, 20, juce::Justification::centredRight);

    // Atmos Tone
    drawFxCard(g, { rx + 14, 472, rw - 28, 82 }, 9.0f, fxui::kSubCard);
    g.setColour(fxui::kText);
    g.setFont(juce::FontOptions(12.8f, juce::Font::bold));
    g.drawText("Ambience Tone (LP)", rx + 26, 480, 150, 20, juce::Justification::centredLeft);
    g.setColour(fxui::kPrimary);
    g.drawText(atmosToneText_, rx + rw - 82, 480, 56, 20, juce::Justification::centredRight);
}

void TapeChordFXEditor::layoutCanvas() {
    constexpr int W = kBaseW;
    resetBtn_.setBounds(W - 178, 22, 72, 32);
    zoomBox_.setBounds(W - 98, 22, 74, 32);

    presetBox_.setBounds(82, 74, 266, 26);
    mixSlider_.setBounds(424, 77, 120, 20);
    outSlider_.setBounds(660, 77, 126, 20);

    int fxW = (504 - 28 - 10) / 2;
    int fxH = 72;
    for (int i = 0; i < kNumFx; ++i) {
        int col = i % 2, row = i / 2;
        int fxX = 26 + col * (fxW + 10);
        int fxY = 160 + row * (fxH + 8);
        fxSliders_[static_cast<size_t>(i)].setBounds(fxX + 10, fxY + 38, fxW - 20, 22);
    }

    constexpr int rx = 526, rw = W - rx - 12;
    muteAtmosBtn_.setBounds(rx + rw - 72, 125, 58, 26);
    atmosVol_.setBounds(rx + 24, 194, rw - 48, 22);

    atmosABox_.setBounds(rx + 26, 270, rw - 52, 28);
    atmosALevel_.setBounds(rx + 24, 308, rw - 48, 22);

    atmosBBox_.setBounds(rx + 26, 388, rw - 52, 28);
    atmosBLevel_.setBounds(rx + 24, 426, rw - 48, 22);

    atmosTone_.setBounds(rx + 24, 502, rw - 48, 20);
    atmosFollowBtn_.setBounds(rx + 26, 526, rw - 52, 22);
}

void TapeChordFXEditor::resized() {
    float scale = std::min(static_cast<float>(getWidth()) / static_cast<float>(kBaseW),
                           static_cast<float>(getHeight()) / static_cast<float>(kBaseH));
    lnf_.uiScale = scale;
    content_.setBounds(0, 0, kBaseW, kBaseH);
    content_.setTransform(juce::AffineTransform::scale(scale));
}
