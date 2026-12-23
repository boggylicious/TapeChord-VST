#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>
#include <vector>

namespace ui {
inline const juce::Colour kBg          (0xfff6f8fb);
inline const juce::Colour kCard        (0xffffffff);
inline const juce::Colour kSubCard     (0xfff8f9fb);
inline const juce::Colour kBorder      (0xffe1e5ec);
inline const juce::Colour kBorderDark  (0xffcbd2de);
inline const juce::Colour kPrimary     (0xff2b72c9);
inline const juce::Colour kPrimarySoft (0xff8fb7e8);
inline const juce::Colour kFoley       (0xff4a9688);
inline const juce::Colour kSecondary   (0xffedf0f5);
inline const juce::Colour kText        (0xff171a1f);
inline const juce::Colour kMuted       (0xff6b7280);
inline const juce::Colour kTrack       (0xffe2e6ee);
} // namespace ui

// Clean Light Modern LookAndFeel matching the TapeChord v3 Prototype
class TapeChordLightLookAndFeel : public juce::LookAndFeel_V4 {
public:
    TapeChordLightLookAndFeel() {
        setColour(juce::ResizableWindow::backgroundColourId, ui::kBg);
        setColour(juce::ComboBox::backgroundColourId, ui::kCard);
        setColour(juce::ComboBox::outlineColourId, ui::kBorder);
        setColour(juce::ComboBox::textColourId, ui::kText);
        setColour(juce::ComboBox::arrowColourId, ui::kMuted);
        setColour(juce::PopupMenu::backgroundColourId, ui::kCard);
        setColour(juce::PopupMenu::textColourId, ui::kText);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, ui::kPrimary);
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour(juce::TextButton::buttonColourId, ui::kCard);
        setColour(juce::TextButton::buttonOnColourId, ui::kPrimary);
        setColour(juce::TextButton::textColourOffId, ui::kText);
        setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        setColour(juce::Slider::thumbColourId, ui::kPrimary);
        setColour(juce::Slider::trackColourId, ui::kTrack);
        setColour(juce::Slider::backgroundColourId, ui::kTrack);
        setColour(juce::Label::textColourId, ui::kText);
        setColour(juce::ToggleButton::textColourId, ui::kText);
        setColour(juce::ToggleButton::tickColourId, juce::Colours::white);
        setColour(juce::ToggleButton::tickDisabledColourId, ui::kMuted);
        setColour(juce::ScrollBar::thumbColourId, ui::kBorderDark);
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool,
                      int, int, int, int, juce::ComboBox& box) override {
        auto r = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
        g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle(r, 7.0f);
        g.setColour(ui::kBorder);
        g.drawRoundedRectangle(r, 7.0f, 1.0f);

        juce::Path arrow;
        float cx = static_cast<float>(width) - 12.0f;
        float cy = static_cast<float>(height) * 0.5f;
        arrow.startNewSubPath(cx - 3.5f, cy - 1.8f);
        arrow.lineTo(cx, cy + 2.0f);
        arrow.lineTo(cx + 3.5f, cy - 1.8f);
        g.setColour(ui::kMuted);
        g.strokePath(arrow, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& bgColour, bool isOver, bool isDown) override {
        auto r = button.getLocalBounds().toFloat().reduced(0.5f);
        auto c = bgColour;
        if (isDown) c = c.darker(0.08f);
        else if (isOver) c = c.contrasting(0.04f);

        float corner = button.getProperties().contains("pill") ? r.getHeight() * 0.5f : 7.0f;
        g.setColour(c);
        g.fillRoundedRectangle(r, corner);

        if (!button.getToggleState() && bgColour != ui::kPrimary) {
            g.setColour(ui::kBorder);
            g.drawRoundedRectangle(r, corner, 1.0f);
        }
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float, float, juce::Slider::SliderStyle,
                          juce::Slider&) override {
        float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        float trackH = 4.5f;
        float x0 = static_cast<float>(x) + 6.0f;
        float w = std::max(8.0f, static_cast<float>(width) - 12.0f);

        // Background track
        g.setColour(ui::kTrack);
        g.fillRoundedRectangle(x0, cy - trackH * 0.5f, w, trackH, trackH * 0.5f);

        // Active fill up to thumb
        float pos = std::clamp(sliderPos, x0, x0 + w);
        g.setColour(ui::kPrimary.withAlpha(0.28f));
        g.fillRoundedRectangle(x0, cy - trackH * 0.5f, pos - x0, trackH, trackH * 0.5f);

        // Crisp circular blue thumb with white ring
        float thumbR = 6.5f;
        g.setColour(juce::Colours::white);
        g.fillEllipse(pos - thumbR - 1.0f, cy - thumbR - 1.0f, (thumbR + 1.0f) * 2.0f, (thumbR + 1.0f) * 2.0f);
        g.setColour(ui::kPrimary);
        g.fillEllipse(pos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
    }

    void drawTickBox(juce::Graphics& g, juce::Component&, float x, float y, float w, float h,
                     bool ticked, bool, bool, bool) override {
        auto r = juce::Rectangle<float>(x, y, w, h).reduced(1.0f);
        g.setColour(ticked ? ui::kPrimary : ui::kCard);
        g.fillRoundedRectangle(r, 4.0f);
        g.setColour(ticked ? ui::kPrimary : ui::kBorderDark);
        g.drawRoundedRectangle(r, 4.0f, 1.1f);
        if (ticked) {
            juce::Path tick;
            tick.startNewSubPath(r.getX() + w * 0.22f, r.getCentreY());
            tick.lineTo(r.getX() + w * 0.42f, r.getBottom() - h * 0.25f);
            tick.lineTo(r.getRight() - w * 0.20f, r.getY() + h * 0.25f);
            g.setColour(juce::Colours::white);
            g.strokePath(tick, juce::PathStrokeType(1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
};

// Native OS Drag & Drop MIDI Handle styled like the v3 prototype export pills
class MidiDragHandle : public juce::Component {
public:
    MidiDragHandle(TapeChordAudioProcessor& proc, tapechord::ExportTarget tgt, const juce::String& label, bool primary = false)
        : processor_(proc), target_(tgt), label_(label), primary_(primary) {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    }

    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat().reduced(0.5f);
        auto bg = primary_ ? ui::kPrimary : (hover_ ? ui::kSecondary : ui::kCard);
        g.setColour(bg);
        g.fillRoundedRectangle(r, 7.0f);
        if (!primary_) {
            g.setColour(ui::kBorder);
            g.drawRoundedRectangle(r, 7.0f, 1.0f);
        }
        g.setColour(primary_ ? juce::Colours::white : ui::kText);
        g.setFont(juce::FontOptions(11.8f, primary_ ? juce::Font::bold : juce::Font::plain));
        g.drawText(label_, r, juce::Justification::centred);
    }

    void mouseEnter(const juce::MouseEvent&) override { hover_ = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { hover_ = false; repaint(); }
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
    bool primary_ = false;
    bool hover_ = false;
    bool dragged_ = false;
};

// Clean Light Cassette Reels Widget (matching top-left of screenshot)
class CassetteReelWidget : public juce::Component {
public:
    void advance(bool playing, float bpm, float wow) {
        playing_ = playing;
        if (playing) angle_ += (bpm / 80.0f) * 0.08f * (1.0f + std::sin(angle_ * 2.0f) * wow * 0.25f);
        repaint();
    }

    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat().reduced(0.5f);
        g.setColour(ui::kSubCard);
        g.fillRoundedRectangle(r, 7.0f);
        g.setColour(ui::kBorder);
        g.drawRoundedRectangle(r, 7.0f, 1.0f);

        float cy = r.getCentreY();
        for (float cx : { r.getWidth() * 0.28f, r.getWidth() * 0.72f }) {
            g.setColour(playing_ ? ui::kPrimary : ui::kMuted);
            g.drawEllipse(cx - 10.5f, cy - 10.5f, 21.0f, 21.0f, 1.5f);
            g.setColour(ui::kText);
            for (int k = 0; k < 3; ++k) {
                float a = angle_ + static_cast<float>(k) * 2.094395f;
                g.drawLine(cx + std::cos(a) * 2.5f, cy + std::sin(a) * 2.5f,
                           cx + std::cos(a) * 8.0f, cy + std::sin(a) * 8.0f, 1.3f);
            }
        }
        g.setColour(ui::kBorderDark);
        g.drawRect(r.getCentreX() - 5.0f, cy - 4.5f, 10.0f, 9.0f, 1.0f);
    }

private:
    float angle_ = 0.0f;
    bool playing_ = false;
};

// Scrollable Quick Kit Pills Strip (all 19 Beat Kits selectable with 1 click!)
class QuickKitBar : public juce::Component {
public:
    explicit QuickKitBar(TapeChordAudioProcessor& p) : processor_(p) {
        static const std::array<const char*, tapechord::kNumKits> kShortNames = {
            "Bossa", "Kyoto Koto", "City Pop", "Lo-Fi House", "Dub Chill",
            "Medieval", "Lo-Fi R&B", "Indie Pop", "Sad Guitar", "Chillwave",
            "Deep Sleep", "Tokyo Cafe", "Midnight NYC", "3AM Study", "Neo-Soul",
            "Foley Room", "90s VHS", "Ambient", "SP-404"
        };
        for (int i = 0; i < tapechord::kNumKits; ++i) {
            auto btn = std::make_unique<juce::TextButton>(kShortNames[i]);
            btn->getProperties().set("pill", true);
            btn->setClickingTogglesState(false);
            btn->onClick = [this, i] {
                processor_.applyBeatKit(i, true);
                setActiveKit(i);
            };
            container_.addAndMakeVisible(*btn);
            buttons_.push_back(std::move(btn));
        }
        viewport_.setViewedComponent(&container_, false);
        viewport_.setScrollBarsShown(false, true);
        addAndMakeVisible(viewport_);
        setActiveKit(0);
    }

    void setActiveKit(int idx) {
        if (idx == activeIdx_) return;
        activeIdx_ = idx;
        for (int i = 0; i < static_cast<int>(buttons_.size()); ++i) {
            bool on = (i == activeIdx_);
            buttons_[i]->setColour(juce::TextButton::buttonColourId, on ? ui::kPrimary : ui::kCard);
            buttons_[i]->setColour(juce::TextButton::textColourOffId, on ? juce::Colours::white : ui::kText);
            buttons_[i]->repaint();
        }
    }

    void resized() override {
        viewport_.setBounds(getLocalBounds());
        int x = 0;
        const int h = 24;
        for (auto& b : buttons_) {
            int w = std::max(66, static_cast<int>(b->getButtonText().length()) * 7 + 20);
            b->setBounds(x, 1, w, h);
            x += w + 6;
        }
        container_.setBounds(0, 0, x, h + 2);
    }

private:
    TapeChordAudioProcessor& processor_;
    juce::Viewport viewport_;
    juce::Component container_;
    std::vector<std::unique_ptr<juce::TextButton>> buttons_;
    int activeIdx_ = -1;
};

// Clean Light Chord Progression Cards (4 cols x N rows, scrollable for 16 bars, showing actual note names!)
class ChordStripComponent : public juce::Component {
public:
    explicit ChordStripComponent(TapeChordAudioProcessor& p) : processor_(p) {}

    void setPlayBar(int b) { if (playBar_ != b) { playBar_ = b; repaint(); } }

    int getDesiredHeight(int width) const {
        (void)width;
        auto pat = processor_.getPatternSnapshot();
        int n = pat ? static_cast<int>(pat->chords.size()) : 8;
        int rows = std::max(1, (n + 3) / 4);
        return rows * 76;
    }

    void paint(juce::Graphics& g) override {
        auto pat = processor_.getPatternSnapshot();
        if (!pat || pat->chords.empty()) return;

        int n = static_cast<int>(pat->chords.size());
        constexpr int cols = 4;
        float cw = static_cast<float>(getWidth()) / static_cast<float>(cols);
        float ch = 76.0f;

        for (int i = 0; i < n; ++i) {
            int r = i / cols, c = i % cols;
            juce::Rectangle<float> box(c * cw + 3.0f, r * ch + 3.0f, cw - 6.0f, ch - 6.0f);
            bool active = (i == playBar_);

            g.setColour(active ? juce::Colour(0xffedf4fd) : ui::kSubCard);
            g.fillRoundedRectangle(box, 8.0f);
            g.setColour(active ? ui::kPrimary : ui::kBorder);
            g.drawRoundedRectangle(box, 8.0f, active ? 1.8f : 1.0f);

            const auto& cb = pat->chords[static_cast<size_t>(i)];
            const char* sec = (i < 4) ? "A" : ((i < 8) ? "B" : ((i < 12) ? "A'" : "C"));

            // Top-left bar number + section tag
            g.setColour(ui::kMuted);
            g.setFont(juce::FontOptions(11.0f));
            g.drawText(juce::String(i + 1) + "  " + sec,
                       static_cast<int>(box.getX() + 9), static_cast<int>(box.getY() + 6), 48, 14, juce::Justification::centredLeft);

            // Top-right Swap & Lock mini buttons
            auto lockRect = juce::Rectangle<float>(box.getRight() - 25.0f, box.getY() + 5.0f, 19.0f, 18.0f);
            auto swapRect = juce::Rectangle<float>(box.getRight() - 48.0f, box.getY() + 5.0f, 19.0f, 18.0f);

            g.setColour(ui::kCard);
            g.fillRoundedRectangle(swapRect, 4.0f);
            g.setColour(ui::kBorder);
            g.drawRoundedRectangle(swapRect, 4.0f, 1.0f);
            g.setColour(ui::kText);
            g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
            g.drawText("R", swapRect, juce::Justification::centred);

            g.setColour(cb.locked ? ui::kPrimary : ui::kCard);
            g.fillRoundedRectangle(lockRect, 4.0f);
            g.setColour(cb.locked ? ui::kPrimary : ui::kBorder);
            g.drawRoundedRectangle(lockRect, 4.0f, 1.0f);
            g.setColour(cb.locked ? juce::Colours::white : ui::kMuted);
            g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
            g.drawText(cb.locked ? "L" : "U", lockRect, juce::Justification::centred);

            // Chord Name (Bold, left-aligned like prototype screenshot!)
            g.setColour(ui::kText);
            g.setFont(juce::FontOptions(15.5f, juce::Font::bold));
            g.drawText(cb.label,
                       static_cast<int>(box.getX() + 9), static_cast<int>(box.getY() + 26),
                       static_cast<int>(box.getWidth() - 18), 22, juce::Justification::centredLeft);

            // Actual Note Names (A3 · C4 · E4 · F4 · G4)
            juce::String notesStr;
            for (size_t ni = 0; ni < cb.notes.size(); ++ni) {
                int m = cb.notes[ni];
                if (ni > 0) notesStr += " . ";
                notesStr += juce::String(tapechord::kNoteNames[static_cast<size_t>(m % 12)]) + juce::String((m / 12) - 1);
            }
            g.setColour(ui::kMuted);
            g.setFont(juce::FontOptions(10.2f));
            g.drawText(notesStr,
                       static_cast<int>(box.getX() + 9), static_cast<int>(box.getBottom() - 19),
                       static_cast<int>(box.getWidth() - 18), 14, juce::Justification::centredLeft, true);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override {
        auto pat = processor_.getPatternSnapshot();
        if (!pat || pat->chords.empty()) return;
        int n = static_cast<int>(pat->chords.size());
        constexpr int cols = 4;
        float cw = static_cast<float>(getWidth()) / static_cast<float>(cols);
        float ch = 76.0f;

        int c = std::clamp(static_cast<int>(e.position.x / cw), 0, cols - 1);
        int r = std::max(0, static_cast<int>(e.position.y / ch));
        int idx = r * cols + c;
        if (idx >= n) return;

        juce::Rectangle<float> box(c * cw + 3.0f, r * ch + 3.0f, cw - 6.0f, ch - 6.0f);
        auto lockRect = juce::Rectangle<float>(box.getRight() - 25.0f, box.getY() + 5.0f, 19.0f, 18.0f);
        auto swapRect = juce::Rectangle<float>(box.getRight() - 48.0f, box.getY() + 5.0f, 19.0f, 18.0f);

        if (lockRect.contains(e.position)) processor_.toggleChordLock(idx);
        else if (swapRect.contains(e.position)) processor_.swapSingleChord(idx);
        else processor_.auditionChord(idx);
        repaint();
    }

private:
    TapeChordAudioProcessor& processor_;
    int playBar_ = -1;
};

// Clean Light Rounded-Cell 12x16 Drum & Foley Grid (matching screenshot!)
class DrumGridComponent : public juce::Component {
public:
    explicit DrumGridComponent(TapeChordAudioProcessor& p) : processor_(p) {}

    void setPlayStep(int s) { if (playStep_ != s) { playStep_ = s; repaint(); } }

    void paint(juce::Graphics& g) override {
        auto pat = processor_.getPatternSnapshot();
        if (!pat) return;
        const int labelW = 66;
        const float rowH = static_cast<float>(getHeight()) / static_cast<float>(tapechord::kNumDrumLanes);
        const float colW = static_cast<float>(getWidth() - labelW) / 16.0f;

        for (int lane = 0; lane < tapechord::kNumDrumLanes; ++lane) {
            float y = static_cast<float>(lane) * rowH;
            const auto& info = tapechord::kDrumLanes[static_cast<size_t>(lane)];
            g.setColour(info.isFoley ? ui::kMuted : ui::kText);
            g.setFont(juce::FontOptions(11.0f, info.isFoley ? juce::Font::italic : juce::Font::plain));
            g.drawText(info.isFoley ? (juce::String("+ ") + info.name) : juce::String(info.name),
                       0, static_cast<int>(y), labelW - 6, static_cast<int>(rowH), juce::Justification::centredLeft);

            for (int s = 0; s < 16; ++s) {
                float x = static_cast<float>(labelW) + static_cast<float>(s) * colW;
                juce::Rectangle<float> cell(x + 1.8f, y + 1.5f, colW - 3.6f, rowH - 3.0f);
                float v = pat->drumGrid[static_cast<size_t>(lane)][static_cast<size_t>(s)];

                if (v > 0.01f) {
                    if (info.isFoley) {
                        g.setColour(v < 0.45f ? ui::kFoley.withAlpha(0.45f) : ui::kFoley);
                    } else {
                        g.setColour(v < 0.45f ? ui::kPrimarySoft : ui::kPrimary);
                    }
                    g.fillRoundedRectangle(cell, 4.0f);
                } else {
                    g.setColour(ui::kSubCard);
                    g.fillRoundedRectangle(cell, 4.0f);
                    g.setColour((s % 4 == 0) ? ui::kBorderDark : ui::kBorder);
                    g.drawRoundedRectangle(cell, 4.0f, 0.9f);
                }

                if (s == playStep_) {
                    g.setColour(ui::kText);
                    g.drawRoundedRectangle(cell, 4.0f, 1.5f);
                }
            }
        }
    }

    void mouseDown(const juce::MouseEvent& e) override {
        const int labelW = 66;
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

class TapeChordAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit TapeChordAudioProcessorEditor(TapeChordAudioProcessor&);
    ~TapeChordAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateLiveReadouts();

    TapeChordAudioProcessor& processor_;
    TapeChordLightLookAndFeel lnf_;

    // Header
    CassetteReelWidget tapeReels_;
    QuickKitBar quickKitBar_;
    juce::TextButton playBtn_{ "PLAY" }, randKitBtn_{ "Random Kit" }, genAllBtn_{ "Generate Notes" };
    juce::ToggleButton midiOutBtn_{ "MIDI Out" };
    juce::ComboBox kitBox_, keyBox_, scaleBox_, barsBox_;
    juce::Slider bpmSlider_, masterSlider_;

    // 5 Native Drag & Drop MIDI Handles
    MidiDragHandle dragChords_, dragGuitar_, dragBass_, dragDrums_, dragAll_;

    // 5 Layer Mixer Cards
    juce::ComboBox keysPresetBox_, guitarPresetBox_, bassPresetBox_, drumStyleBox_;
    juce::ComboBox keysRhythmBox_, guitarModeBox_, bassStyleBox_;
    juce::Slider keysVol_, guitarVol_, bassVol_, drumsVol_, atmosVol_;
    juce::TextButton muteKeysBtn_{ "ON" }, muteGuitarBtn_{ "ON" }, muteBassBtn_{ "ON" }, muteDrumsBtn_{ "ON" }, muteAtmosBtn_{ "ON" };
    juce::TextButton regenChordsBtn_{ "New" }, regenGuitarBtn_{ "New" }, regenBassBtn_{ "New" }, regenDrumsBtn_{ "New" };

    // Left: Chord Progression (inside Viewport for 16 bars) & Drum Grid
    juce::Viewport chordViewport_;
    ChordStripComponent chordStrip_;
    DrumGridComponent drumGrid_;
    juce::Slider spiceSlider_, strumSlider_, swingSlider_, pocketSlider_, foleySlider_;
    juce::ToggleButton turnaroundsBtn_{ "Turnarounds" };

    // Right: Atmosphere 2-Slot
    juce::ComboBox atmosABox_, atmosBBox_;
    juce::Slider atmosALevel_, atmosBLevel_, atmosTone_;
    juce::ToggleButton atmosFollowBtn_{ "Follow Play" };

    // Right: 10 Horizontal Arturia-style FX Cards (matching screenshot!)
    static constexpr int kNumFx = 10;
    std::array<juce::Slider, kNumFx> fxSliders_;
    juce::TextButton resetFxBtn_{ "Reset FX" };

    // Live value strings drawn cleanly in paint()
    juce::String barBadgeText_{ "BAR 1 / 8" };
    juce::String bpmText_{ "84" }, volText_{ "84%" }, swingText_{ "53%" }, pocketText_{ "8ms" };
    juce::String atmosAText_{ "55%" }, atmosBText_{ "48%" }, atmosToneText_{ "4.5kHz" }, atmosSumText_{ "Ocean + Vinyl" };
    std::array<juce::String, kNumFx> fxValTexts_;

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
