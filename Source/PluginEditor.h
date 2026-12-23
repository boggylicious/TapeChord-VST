#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

// Custom Arturia-inspired warm hardware LookAndFeel
class TapeChordLookAndFeel : public juce::LookAndFeel_V4 {
public:
    TapeChordLookAndFeel() {
        setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(0xff1b1a18));
        setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff272522));
        setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff423e38));
        setColour(juce::ComboBox::textColourId, juce::Colour(0xfff1eadf));
        setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2c2925));
        setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xffd9822b));
        setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff1eadf));
        setColour(juce::TextButton::textColourOnId, juce::Colour(0xff141311));
        setColour(juce::Slider::thumbColourId, juce::Colour(0xffd9822b));
        setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffd9822b));
        setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff3c3832));
        setColour(juce::Slider::trackColourId, juce::Colour(0xffd9822b));
        setColour(juce::Slider::backgroundColourId, juce::Colour(0xff35322d));
        setColour(juce::Label::textColourId, juce::Colour(0xffd8cfc1));
        setColour(juce::ToggleButton::textColourId, juce::Colour(0xffd8cfc1));
        setColour(juce::ToggleButton::tickColourId, juce::Colour(0xffd9822b));
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider&) override {
        auto radius = static_cast<float>(juce::jmin(width / 2, height / 2)) - 4.0f;
        auto cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        auto cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Outer track
        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colour(0xff3a3630));
        g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active amber arc
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(juce::Colour(0xffd9822b));
        g.strokePath(valArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Hardware knob cap
        auto capR = radius * 0.68f;
        g.setColour(juce::Colour(0xff2c2925));
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.setColour(juce::Colour(0xff4e483f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // Pointer tick
        juce::Path p;
        p.addRectangle(-1.3f, -capR + 2.0f, 2.6f, capR * 0.55f);
        p.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
        g.setColour(juce::Colour(0xfff5ecdf));
        g.fillPath(p);
    }
};

// Native OS Drag & Drop MIDI Handle Component (works directly in Ableton Live & Studio One!)
class MidiDragHandle : public juce::Component {
public:
    MidiDragHandle(TapeChordAudioProcessor& proc, tapechord::ExportTarget tgt, const juce::String& label, bool highlight = false)
        : processor_(proc), target_(tgt), label_(label), highlight_(highlight) {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    }

    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(highlight_ ? juce::Colour(0xffd9822b) : juce::Colour(0xff2c2925));
        g.fillRoundedRectangle(r, 6.0f);
        g.setColour(highlight_ ? juce::Colour(0xfff0a958) : juce::Colour(0xff524c43));
        g.drawRoundedRectangle(r, 6.0f, 1.1f);
        g.setColour(highlight_ ? juce::Colour(0xff141311) : juce::Colour(0xfff1eadf));
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText(label_, r, juce::Justification::centred);
    }

    void mouseDown(const juce::MouseEvent&) override { dragged_ = false; }

    void mouseDrag(const juce::MouseEvent& e) override {
        if (!dragged_ && e.getDistanceFromDragStart() > 4) {
            dragged_ = true;
            auto midiFile = processor_.exportMidiForDrag(target_);
            if (midiFile.existsAsFile()) {
                juce::DragAndDropContainer::performExternalDragDropOfFiles(
                    { midiFile.getFullPathName() }, false, this);
            }
        }
    }

private:
    TapeChordAudioProcessor& processor_;
    tapechord::ExportTarget target_;
    juce::String label_;
    bool highlight_ = false;
    bool dragged_ = false;
};

// Animated Cassette Reels Header Widget
class CassetteReelWidget : public juce::Component {
public:
    void advance(bool playing, float bpm, float wow) {
        playing_ = playing;
        if (playing) angle_ += (bpm / 80.0f) * 0.08f * (1.0f + std::sin(angle_ * 2.0f) * wow * 0.25f);
        repaint();
    }

    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff141311));
        g.fillRoundedRectangle(r, 6.0f);
        g.setColour(juce::Colour(0xff423e38));
        g.drawRoundedRectangle(r, 6.0f, 1.0f);

        float cy = r.getCentreY();
        for (float cx : { r.getWidth() * 0.28f, r.getWidth() * 0.72f }) {
            g.setColour(playing_ ? juce::Colour(0xffd9822b) : juce::Colour(0xff777066));
            g.drawEllipse(cx - 11.0f, cy - 11.0f, 22.0f, 22.0f, 1.6f);
            g.setColour(juce::Colour(0xfff1eadf));
            for (int k = 0; k < 3; ++k) {
                float a = angle_ + static_cast<float>(k) * 2.094395f;
                g.drawLine(cx + std::cos(a) * 3.0f, cy + std::sin(a) * 3.0f,
                           cx + std::cos(a) * 8.5f, cy + std::sin(a) * 8.5f, 1.4f);
            }
        }
        g.setColour(juce::Colour(0xff524c43));
        g.drawRect(r.getCentreX() - 6.0f, cy - 5.0f, 12.0f, 10.0f, 1.0f);
    }

private:
    float angle_ = 0.0f;
    bool playing_ = false;
};

// Interactive Drum & Foley 12x16 Grid Component
class DrumGridComponent : public juce::Component {
public:
    explicit DrumGridComponent(TapeChordAudioProcessor& p) : processor_(p) {}

    void setPlayStep(int s) { if (playStep_ != s) { playStep_ = s; repaint(); } }

    void paint(juce::Graphics& g) override {
        auto pat = processor_.getPatternSnapshot();
        if (!pat) return;
        const int labelW = 64;
        const float rowH = static_cast<float>(getHeight()) / static_cast<float>(tapechord::kNumDrumLanes);
        const float colW = static_cast<float>(getWidth() - labelW) / 16.0f;

        for (int lane = 0; lane < tapechord::kNumDrumLanes; ++lane) {
            float y = static_cast<float>(lane) * rowH;
            const auto& info = tapechord::kDrumLanes[lane];
            g.setColour(info.isFoley ? juce::Colour(0xffb7aa94) : juce::Colour(0xfff1eadf));
            g.setFont(juce::FontOptions(11.0f, info.isFoley ? juce::Font::italic : juce::Font::plain));
            g.drawText(info.isFoley ? (juce::String("* ") + info.name) : juce::String(info.name),
                       0, static_cast<int>(y), labelW - 4, static_cast<int>(rowH), juce::Justification::centredLeft);

            for (int s = 0; s < 16; ++s) {
                float x = static_cast<float>(labelW) + static_cast<float>(s) * colW;
                juce::Rectangle<float> cell(x + 1.5f, y + 1.5f, colW - 3.0f, rowH - 3.0f);
                float v = pat->drumGrid[lane][s];
                if (v > 0.01f) {
                    auto col = info.isFoley ? juce::Colour(0xff6b8c63) : juce::Colour(0xffd9822b);
                    g.setColour(col.withAlpha(v < 0.45f ? 0.50f : 0.95f));
                } else {
                    g.setColour((s % 4 == 0) ? juce::Colour(0xff2c2924) : juce::Colour(0xff211f1c));
                }
                g.fillRoundedRectangle(cell, 3.0f);
                if (s == playStep_) {
                    g.setColour(juce::Colour(0xfff5ecdf));
                    g.drawRoundedRectangle(cell, 3.0f, 1.4f);
                }
            }
        }
    }

    void mouseDown(const juce::MouseEvent& e) override {
        const int labelW = 64;
        const float rowH = static_cast<float>(getHeight()) / static_cast<float>(tapechord::kNumDrumLanes);
        int lane = std::clamp(static_cast<int>(e.position.y / rowH), 0, tapechord::kNumDrumLanes - 1);
        if (e.position.x < labelW) {
            processor_.auditionDrum(lane);
        } else {
            const float colW = static_cast<float>(getWidth() - labelW) / 16.0f;
            int step = std::clamp(static_cast<int>((e.position.x - labelW) / colW), 0, 15);
            processor_.toggleDrumCell(lane, step);
            repaint();
        }
    }

private:
    TapeChordAudioProcessor& processor_;
    int playStep_ = -1;
};

// Interactive Chord Strip (supports 4, 8, or 16 bars with click-audition, Lock & Swap!)
class ChordStripComponent : public juce::Component {
public:
    explicit ChordStripComponent(TapeChordAudioProcessor& p) : processor_(p) {}

    void setPlayBar(int b) { if (playBar_ != b) { playBar_ = b; repaint(); } }

    void paint(juce::Graphics& g) override {
        auto pat = processor_.getPatternSnapshot();
        if (!pat || pat->chords.empty()) return;

        int n = static_cast<int>(pat->chords.size());
        int cols = (n <= 4) ? 4 : 8;
        int rows = (n + cols - 1) / cols;
        float cw = static_cast<float>(getWidth()) / static_cast<float>(cols);
        float ch = static_cast<float>(getHeight()) / static_cast<float>(rows);

        for (int i = 0; i < n; ++i) {
            int r = i / cols, c = i % cols;
            juce::Rectangle<float> box(c * cw + 3.0f, r * ch + 3.0f, cw - 6.0f, ch - 6.0f);
            bool active = (i == playBar_);

            g.setColour(active ? juce::Colour(0xff382c1f) : juce::Colour(0xff23211d));
            g.fillRoundedRectangle(box, 6.0f);
            g.setColour(active ? juce::Colour(0xffd9822b) : juce::Colour(0xff423e38));
            g.drawRoundedRectangle(box, 6.0f, active ? 1.8f : 1.0f);

            const auto& cb = pat->chords[i];
            g.setColour(juce::Colour(0xff9c9384));
            g.setFont(juce::FontOptions(10.5f));
            g.drawText(juce::String(i + 1), box.reduced(6, 3), juce::Justification::topLeft);

            // Lock badge (top right) & Swap badge
            auto lockRect = juce::Rectangle<float>(box.getRight() - 22.0f, box.getY() + 3.0f, 18.0f, 15.0f);
            g.setColour(cb.locked ? juce::Colour(0xffd9822b) : juce::Colour(0xff35322d));
            g.fillRoundedRectangle(lockRect, 3.0f);
            g.setColour(cb.locked ? juce::Colour(0xff141311) : juce::Colour(0xffd8cfc1));
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
            g.drawText(cb.locked ? "L" : "U", lockRect, juce::Justification::centred);

            auto swapRect = juce::Rectangle<float>(box.getRight() - 42.0f, box.getY() + 3.0f, 18.0f, 15.0f);
            g.setColour(juce::Colour(0xff35322d));
            g.fillRoundedRectangle(swapRect, 3.0f);
            g.setColour(juce::Colour(0xffd8cfc1));
            g.drawText("~", swapRect, juce::Justification::centred);

            g.setColour(juce::Colour(0xfff5ecdf));
            g.setFont(juce::FontOptions(n > 8 ? 13.5f : 16.0f, juce::Font::bold));
            g.drawText(cb.label, box.withTrimmedTop(16.0f), juce::Justification::centred);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override {
        auto pat = processor_.getPatternSnapshot();
        if (!pat || pat->chords.empty()) return;
        int n = static_cast<int>(pat->chords.size());
        int cols = (n <= 4) ? 4 : 8;
        int rows = (n + cols - 1) / cols;
        float cw = static_cast<float>(getWidth()) / static_cast<float>(cols);
        float ch = static_cast<float>(getHeight()) / static_cast<float>(rows);

        int c = std::clamp(static_cast<int>(e.position.x / cw), 0, cols - 1);
        int r = std::clamp(static_cast<int>(e.position.y / ch), 0, rows - 1);
        int idx = r * cols + c;
        if (idx >= n) return;

        juce::Rectangle<float> box(c * cw + 3.0f, r * ch + 3.0f, cw - 6.0f, ch - 6.0f);
        auto lockRect = juce::Rectangle<float>(box.getRight() - 22.0f, box.getY() + 3.0f, 18.0f, 15.0f);
        auto swapRect = juce::Rectangle<float>(box.getRight() - 42.0f, box.getY() + 3.0f, 18.0f, 15.0f);

        if (lockRect.contains(e.position)) {
            processor_.toggleChordLock(idx);
        } else if (swapRect.contains(e.position)) {
            processor_.swapSingleChord(idx);
        } else {
            processor_.auditionChord(idx);
        }
        repaint();
    }

private:
    TapeChordAudioProcessor& processor_;
    int playBar_ = -1;
};

class TapeChordAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit TapeChordAudioProcessorEditor(TapeChordAudioProcessor&);
    ~TapeChordAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    TapeChordAudioProcessor& processor_;
    TapeChordLookAndFeel lnf_;

    CassetteReelWidget tapeReels_;
    juce::Label titleLabel_, statusLabel_;

    // Transport & Global
    juce::ToggleButton playBtn_{ "AUDITION PLAY" }, midiOutBtn_{ "LIVE MIDI OUT" };
    juce::TextButton randKitBtn_{ "Random Kit" }, genAllBtn_{ "Generate All" };
    juce::ComboBox kitBox_, keyBox_, scaleBox_, barsBox_;
    juce::Slider bpmSlider_, masterSlider_;

    // 5 Native Drag & Drop MIDI Handles
    MidiDragHandle dragChords_, dragGuitar_, dragBass_, dragDrums_, dragAll_;

    // 5 Layer Controls
    juce::ComboBox keysPresetBox_, guitarPresetBox_, bassPresetBox_, drumStyleBox_;
    juce::ComboBox keysRhythmBox_, guitarModeBox_, bassStyleBox_;
    juce::Slider keysVol_, guitarVol_, bassVol_, drumsVol_, atmosVol_;
    juce::ToggleButton muteKeys_, muteGuitar_, muteBass_, muteDrums_, muteAtmos_;
    juce::TextButton regenChordsBtn_{ "New" }, regenGuitarBtn_{ "New" }, regenBassBtn_{ "New" }, regenDrumsBtn_{ "New" };

    // Chord & Drum Interactive Displays
    ChordStripComponent chordStrip_;
    DrumGridComponent drumGrid_;
    juce::Slider spiceSlider_, strumSlider_, swingSlider_, pocketSlider_, foleySlider_;
    juce::ToggleButton turnaroundsBtn_{ "Turnarounds" };

    // Atmosphere 2-Slot
    juce::ComboBox atmosABox_, atmosBBox_;
    juce::Slider atmosALevel_, atmosBLevel_, atmosTone_;
    juce::ToggleButton atmosFollowBtn_{ "Follow Play" };

    // 10 Arturia-style Tape/Lo-Fi FX Rotary Knobs
    static constexpr int kNumFx = 10;
    std::array<juce::Slider, kNumFx> fxKnobs_;
    std::array<juce::Label, kNumFx> fxLabels_;

    // APVTS Attachments
    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::vector<std::unique_ptr<ComboAtt>> comboAtts_;
    std::vector<std::unique_ptr<SliderAtt>> sliderAtts_;
    std::vector<std::unique_ptr<ButtonAtt>> buttonAtts_;

    uint64_t lastRev_ = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeChordAudioProcessorEditor)
};
