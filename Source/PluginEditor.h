#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace ui {
inline const juce::Colour kBg          (0xfff4f6fa);
inline const juce::Colour kCard        (0xffffffff);
inline const juce::Colour kSubCard     (0xfff7f9fc);
inline const juce::Colour kBorder      (0xffd7dde8);
inline const juce::Colour kBorderDark  (0xffb8c2d4);
inline const juce::Colour kPrimary     (0xff2366bd);
inline const juce::Colour kPrimarySoft (0xff7eabdf);
inline const juce::Colour kPrimaryTint (0xffe8f1fc);
inline const juce::Colour kFoley       (0xff3c8a7c);
inline const juce::Colour kSecondary   (0xffeaedf4);
inline const juce::Colour kText        (0xff0f172a);
inline const juce::Colour kMuted       (0xff475569);
inline const juce::Colour kTrack       (0xffdce2ec);
} // namespace ui

// Clean High-Contrast Light LookAndFeel optimized for crisp 2K & Retina displays
class TapeChordLightLookAndFeel : public juce::LookAndFeel_V4 {
public:
    float uiScale = 1.0f;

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

    juce::Font getComboBoxFont(juce::ComboBox&) override {
        return juce::Font(juce::FontOptions(13.5f));
    }

    juce::Font getTextButtonFont(juce::TextButton& b, int) override {
        bool bold = b.getProperties().contains("boldBtn");
        float sz = b.getProperties().contains("pill") ? 12.8f : 13.5f;
        return juce::Font(juce::FontOptions(sz, bold ? juce::Font::bold : juce::Font::plain));
    }

    juce::Font getPopupMenuFont() override {
        return juce::Font(juce::FontOptions(std::clamp(13.5f * uiScale, 13.0f, 20.0f)));
    }

    juce::Font getLabelFont(juce::Label&) override {
        return juce::Font(juce::FontOptions(13.5f));
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool,
                      int, int, int, int, juce::ComboBox& box) override {
        auto r = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);
        g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle(r, 7.0f);
        g.setColour(ui::kBorder);
        g.drawRoundedRectangle(r, 7.0f, 1.1f);

        juce::Path arrow;
        float cx = static_cast<float>(width) - 13.0f;
        float cy = static_cast<float>(height) * 0.5f;
        arrow.startNewSubPath(cx - 3.8f, cy - 2.0f);
        arrow.lineTo(cx, cy + 2.2f);
        arrow.lineTo(cx + 3.8f, cy - 2.0f);
        g.setColour(ui::kMuted);
        g.strokePath(arrow, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override {
        label.setBounds(8, 1, box.getWidth() - 26, box.getHeight() - 2);
        label.setFont(getComboBoxFont(box));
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
            g.drawRoundedRectangle(r, corner, 1.1f);
        }
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override {
        auto bounds = button.getLocalBounds().toFloat();
        float boxSize = 16.0f;
        float boxY = bounds.getCentreY() - boxSize * 0.5f;
        drawTickBox(g, button, 2.0f, boxY, boxSize, boxSize,
                    button.getToggleState(), button.isEnabled(),
                    shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
        g.setColour(button.findColour(juce::ToggleButton::textColourId));
        g.setFont(juce::FontOptions(13.0f, juce::Font::plain));
        g.drawFittedText(button.getButtonText(),
                         static_cast<int>(boxSize + 8.0f), 0,
                         button.getWidth() - static_cast<int>(boxSize + 10.0f), button.getHeight(),
                         juce::Justification::centredLeft, 1);
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float, float, juce::Slider::SliderStyle,
                          juce::Slider&) override {
        float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        float trackH = 5.0f;
        float x0 = static_cast<float>(x) + 7.0f;
        float w = std::max(8.0f, static_cast<float>(width) - 14.0f);

        g.setColour(ui::kTrack);
        g.fillRoundedRectangle(x0, cy - trackH * 0.5f, w, trackH, trackH * 0.5f);

        float pos = std::clamp(sliderPos, x0, x0 + w);
        g.setColour(ui::kPrimary.withAlpha(0.32f));
        g.fillRoundedRectangle(x0, cy - trackH * 0.5f, pos - x0, trackH, trackH * 0.5f);

        float thumbR = 7.0f;
        g.setColour(juce::Colours::white);
        g.fillEllipse(pos - thumbR - 1.2f, cy - thumbR - 1.2f, (thumbR + 1.2f) * 2.0f, (thumbR + 1.2f) * 2.0f);
        g.setColour(ui::kPrimary);
        g.fillEllipse(pos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
    }

    void drawTickBox(juce::Graphics& g, juce::Component&, float x, float y, float w, float h,
                     bool ticked, bool, bool, bool) override {
        auto r = juce::Rectangle<float>(x, y, w, h).reduced(0.8f);
        g.setColour(ticked ? ui::kPrimary : ui::kCard);
        g.fillRoundedRectangle(r, 4.0f);
        g.setColour(ticked ? ui::kPrimary : ui::kBorderDark);
        g.drawRoundedRectangle(r, 4.0f, 1.2f);
        if (ticked) {
            juce::Path tick;
            tick.startNewSubPath(r.getX() + w * 0.22f, r.getCentreY());
            tick.lineTo(r.getX() + w * 0.42f, r.getBottom() - h * 0.25f);
            tick.lineTo(r.getRight() - w * 0.20f, r.getY() + h * 0.24f);
            g.setColour(juce::Colours::white);
            g.strokePath(tick, juce::PathStrokeType(1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
};

// Native OS Drag & Drop MIDI Handle
class MidiDragHandle : public juce::Component {
public:
    MidiDragHandle(TapeChordAudioProcessor& proc, tapechord::ExportTarget tgt, const juce::String& label, bool primary = false)
        : processor_(proc), target_(tgt), label_(label), primary_(primary) {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    }

    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat().reduced(0.5f);
        auto bg = primary_ ? (hover_ ? ui::kPrimary.darker(0.08f) : ui::kPrimary)
                           : (hover_ ? ui::kSecondary : ui::kCard);
        g.setColour(bg);
        g.fillRoundedRectangle(r, 7.0f);
        if (!primary_) {
            g.setColour(ui::kBorderDark);
            g.drawRoundedRectangle(r, 7.0f, 1.1f);
        }
        g.setColour(primary_ ? juce::Colours::white : ui::kText);
        g.setFont(juce::FontOptions(13.0f, primary_ ? juce::Font::bold : juce::Font::plain));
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

// Native OS Drag & Drop 24-bit WAV Audio Loop Handle (with all 10 Tape FX baked in!)
class AudioDragHandle : public juce::Component {
public:
    AudioDragHandle(TapeChordAudioProcessor& proc, tapechord::AudioExportTarget tgt, const juce::String& label, bool primary = false)
        : processor_(proc), target_(tgt), label_(label), primary_(primary) {
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
    }

    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat().reduced(0.5f);
        const juce::Colour accent(0xff0f766e);
        auto bg = primary_ ? (hover_ ? accent.darker(0.10f) : accent)
                           : (hover_ ? juce::Colour(0xffe6f4f1) : ui::kCard);
        g.setColour(bg);
        g.fillRoundedRectangle(r, 7.0f);
        if (!primary_) {
            g.setColour(accent.withAlpha(0.55f));
            g.drawRoundedRectangle(r, 7.0f, 1.1f);
        }
        g.setColour(primary_ ? juce::Colours::white : accent.darker(0.15f));
        g.setFont(juce::FontOptions(12.6f, primary_ ? juce::Font::bold : juce::Font::plain));
        g.drawText(label_, r, juce::Justification::centred);
    }

    void mouseEnter(const juce::MouseEvent&) override { hover_ = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { hover_ = false; repaint(); }
    void mouseDown(const juce::MouseEvent&) override { dragged_ = false; }

    void mouseDrag(const juce::MouseEvent& e) override {
        if (!dragged_ && e.getDistanceFromDragStart() > 4) {
            dragged_ = true;
            auto wavFile = processor_.exportAudioForDrag(target_);
            if (wavFile.existsAsFile()) {
                juce::DragAndDropContainer::performExternalDragDropOfFiles(
                    { wavFile.getFullPathName() }, false, this);
            }
        }
    }

private:
    TapeChordAudioProcessor& processor_;
    tapechord::AudioExportTarget target_;
    juce::String label_;
    bool primary_ = false;
    bool hover_ = false;
    bool dragged_ = false;
};

// Clean Light Cassette Reels Widget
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
        g.fillRoundedRectangle(r, 8.0f);
        g.setColour(ui::kBorder);
        g.drawRoundedRectangle(r, 8.0f, 1.1f);

        float cy = r.getCentreY();
        for (float cx : { r.getWidth() * 0.28f, r.getWidth() * 0.72f }) {
            g.setColour(playing_ ? ui::kPrimary : ui::kMuted);
            g.drawEllipse(cx - 11.0f, cy - 11.0f, 22.0f, 22.0f, 1.6f);
            g.setColour(ui::kText);
            for (int k = 0; k < 3; ++k) {
                float a = angle_ + static_cast<float>(k) * 2.094395f;
                g.drawLine(cx + std::cos(a) * 2.8f, cy + std::sin(a) * 2.8f,
                           cx + std::cos(a) * 8.5f, cy + std::sin(a) * 8.5f, 1.4f);
            }
        }
        g.setColour(ui::kBorderDark);
        g.drawRect(r.getCentreX() - 5.5f, cy - 4.5f, 11.0f, 9.0f, 1.1f);
    }

private:
    float angle_ = 0.0f;
    bool playing_ = false;
};

// 2-Zone Expansion Pack & Signature Kit Switcher (7 Genre Packs x 5 Signature Kits = 35 Kits!)
class QuickKitBar : public juce::Component {
public:
    explicit QuickKitBar(TapeChordAudioProcessor& p) : processor_(p) {
        static const std::array<const char*, tapechord::kNumExpansionPacks> kPackShort = {
            "Lo-Fi", "House", "Neo-Soul", "UKG/DnB", "80s/Funk", "Cinematic", "Trap"
        };
        for (int pk = 0; pk < tapechord::kNumExpansionPacks; ++pk) {
            auto btn = std::make_unique<juce::TextButton>(kPackShort[static_cast<size_t>(pk)]);
            btn->getProperties().set("pill", true);
            btn->getProperties().set("boldBtn", true);
            btn->setClickingTogglesState(false);
            btn->onClick = [this, pk] {
                int firstKit = pk * 5;
                processor_.applyBeatKit(firstKit, true);
                setActiveKit(firstKit);
            };
            addAndMakeVisible(*btn);
            packBtns_.push_back(std::move(btn));
        }

        for (int slot = 0; slot < 5; ++slot) {
            auto btn = std::make_unique<juce::TextButton>("");
            btn->getProperties().set("pill", true);
            btn->setClickingTogglesState(false);
            btn->onClick = [this, slot] {
                int kitIdx = activePack_ * 5 + slot;
                if (kitIdx >= 0 && kitIdx < tapechord::kNumKits) {
                    processor_.applyBeatKit(kitIdx, true);
                    setActiveKit(kitIdx);
                }
            };
            addAndMakeVisible(*btn);
            kitBtns_.push_back(std::move(btn));
        }
        setActiveKit(0);
    }

    void setActiveKit(int idx) {
        int clamped = std::clamp(idx, 0, tapechord::kNumKits - 1);
        int pk = tapechord::kBeatKits[static_cast<size_t>(clamped)].pack;
        if (clamped == activeIdx_ && pk == activePack_) return;
        activeIdx_ = clamped;
        activePack_ = pk;

        for (int i = 0; i < tapechord::kNumExpansionPacks; ++i) {
            bool on = (i == activePack_);
            packBtns_[static_cast<size_t>(i)]->setColour(juce::TextButton::buttonColourId, on ? ui::kText : ui::kSecondary);
            packBtns_[static_cast<size_t>(i)]->setColour(juce::TextButton::textColourOffId, on ? juce::Colours::white : ui::kText);
            packBtns_[static_cast<size_t>(i)]->repaint();
        }
        for (int slot = 0; slot < 5; ++slot) {
            int kIdx = activePack_ * 5 + slot;
            bool on = (kIdx == activeIdx_);
            kitBtns_[static_cast<size_t>(slot)]->setButtonText(tapechord::kBeatKits[static_cast<size_t>(kIdx)].shortName);
            kitBtns_[static_cast<size_t>(slot)]->setColour(juce::TextButton::buttonColourId, on ? ui::kPrimary : ui::kCard);
            kitBtns_[static_cast<size_t>(slot)]->setColour(juce::TextButton::textColourOffId, on ? juce::Colours::white : ui::kText);
            kitBtns_[static_cast<size_t>(slot)]->repaint();
        }
    }

    void paint(juce::Graphics& g) override {
        g.setColour(ui::kBorderDark);
        g.drawVerticalLine(divX_, 3.0f, static_cast<float>(getHeight() - 3));
    }

    void resized() override {
        const int h = 26;
        int x = 0;
        for (size_t i = 0; i < packBtns_.size(); ++i) {
            int w = (i == 5) ? 84 : ((i == 2 || i == 3 || i == 4) ? 80 : 66);
            packBtns_[i]->setBounds(x, 2, w, h);
            x += w + 5;
        }
        divX_ = x + 4;
        x += 12;
        int rem = std::max(300, getWidth() - x);
        int kw = (rem - 20) / 5;
        for (size_t s = 0; s < kitBtns_.size(); ++s) {
            kitBtns_[s]->setBounds(x + static_cast<int>(s) * (kw + 5), 2, kw, h);
        }
    }

private:
    TapeChordAudioProcessor& processor_;
    std::vector<std::unique_ptr<juce::TextButton>> packBtns_;
    std::vector<std::unique_ptr<juce::TextButton>> kitBtns_;
    int activePack_ = -1;
    int activeIdx_ = -1;
    int divX_ = 550;
};

// High-Contrast Chord Progression Cards (4 cols x N rows, scrollable for 16 bars)
class ChordStripComponent : public juce::Component {
public:
    explicit ChordStripComponent(TapeChordAudioProcessor& p) : processor_(p) {}

    void setPlayBar(int b) { if (playBar_ != b) { playBar_ = b; repaint(); } }

    int getDesiredHeight(int width) const {
        (void)width;
        auto pat = processor_.getPatternSnapshot();
        int n = pat ? static_cast<int>(pat->chords.size()) : 8;
        int rows = std::max(1, (n + 3) / 4);
        return rows * 82;
    }

    void paint(juce::Graphics& g) override {
        auto pat = processor_.getPatternSnapshot();
        if (!pat || pat->chords.empty()) return;

        int n = static_cast<int>(pat->chords.size());
        constexpr int cols = 4;
        float cw = static_cast<float>(getWidth()) / static_cast<float>(cols);
        float ch = 82.0f;

        for (int i = 0; i < n; ++i) {
            int r = i / cols, c = i % cols;
            juce::Rectangle<float> box(c * cw + 3.0f, r * ch + 3.0f, cw - 6.0f, ch - 6.0f);
            bool active = (i == playBar_);

            g.setColour(active ? ui::kPrimaryTint : ui::kSubCard);
            g.fillRoundedRectangle(box, 8.0f);
            g.setColour(active ? ui::kPrimary : ui::kBorder);
            g.drawRoundedRectangle(box, 8.0f, active ? 2.0f : 1.1f);

            const auto& cb = pat->chords[static_cast<size_t>(i)];
            const char* sec = (i < 4) ? "A" : ((i < 8) ? "B" : ((i < 12) ? "A'" : "C"));

            g.setColour(ui::kMuted);
            g.setFont(juce::FontOptions(12.2f, juce::Font::bold));
            g.drawText(juce::String(i + 1) + "  " + sec,
                       static_cast<int>(box.getX() + 10), static_cast<int>(box.getY() + 6), 54, 16, juce::Justification::centredLeft);

            auto lockRect = juce::Rectangle<float>(box.getRight() - 27.0f, box.getY() + 5.0f, 21.0f, 20.0f);
            auto swapRect = juce::Rectangle<float>(box.getRight() - 52.0f, box.getY() + 5.0f, 21.0f, 20.0f);

            g.setColour(ui::kCard);
            g.fillRoundedRectangle(swapRect, 4.5f);
            g.setColour(ui::kBorderDark);
            g.drawRoundedRectangle(swapRect, 4.5f, 1.0f);
            g.setColour(ui::kText);
            g.setFont(juce::FontOptions(12.2f, juce::Font::bold));
            g.drawText("R", swapRect, juce::Justification::centred);

            g.setColour(cb.locked ? ui::kPrimary : ui::kCard);
            g.fillRoundedRectangle(lockRect, 4.5f);
            g.setColour(cb.locked ? ui::kPrimary : ui::kBorderDark);
            g.drawRoundedRectangle(lockRect, 4.5f, 1.0f);
            g.setColour(cb.locked ? juce::Colours::white : ui::kMuted);
            g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
            g.drawText(cb.locked ? "L" : "U", lockRect, juce::Justification::centred);

            // Crisp Bold Chord Name
            g.setColour(ui::kText);
            g.setFont(juce::FontOptions(17.5f, juce::Font::bold));
            g.drawText(cb.label,
                       static_cast<int>(box.getX() + 10), static_cast<int>(box.getY() + 27),
                       static_cast<int>(box.getWidth() - 20), 24, juce::Justification::centredLeft);

            // Actual Note Names
            juce::String notesStr;
            for (size_t ni = 0; ni < cb.notes.size(); ++ni) {
                int m = cb.notes[ni];
                if (ni > 0) notesStr += " . ";
                notesStr += juce::String(tapechord::kNoteNames[static_cast<size_t>(m % 12)]) + juce::String((m / 12) - 1);
            }
            g.setColour(ui::kMuted);
            g.setFont(juce::FontOptions(12.0f));
            g.drawText(notesStr,
                       static_cast<int>(box.getX() + 10), static_cast<int>(box.getBottom() - 21),
                       static_cast<int>(box.getWidth() - 20), 16, juce::Justification::centredLeft, true);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override {
        auto pat = processor_.getPatternSnapshot();
        if (!pat || pat->chords.empty()) return;
        int n = static_cast<int>(pat->chords.size());
        constexpr int cols = 4;
        float cw = static_cast<float>(getWidth()) / static_cast<float>(cols);
        float ch = 82.0f;

        int c = std::clamp(static_cast<int>(e.position.x / cw), 0, cols - 1);
        int r = std::max(0, static_cast<int>(e.position.y / ch));
        int idx = r * cols + c;
        if (idx >= n) return;

        juce::Rectangle<float> box(c * cw + 3.0f, r * ch + 3.0f, cw - 6.0f, ch - 6.0f);
        auto lockRect = juce::Rectangle<float>(box.getRight() - 27.0f, box.getY() + 5.0f, 21.0f, 20.0f);
        auto swapRect = juce::Rectangle<float>(box.getRight() - 52.0f, box.getY() + 5.0f, 21.0f, 20.0f);

        if (lockRect.contains(e.position)) processor_.toggleChordLock(idx);
        else if (swapRect.contains(e.position)) processor_.swapSingleChord(idx);
        else processor_.auditionChord(idx);
        repaint();
    }

private:
    TapeChordAudioProcessor& processor_;
    int playBar_ = -1;
};

// High-Contrast 12x16 Drum & Foley Grid
class DrumGridComponent : public juce::Component {
public:
    explicit DrumGridComponent(TapeChordAudioProcessor& p) : processor_(p) {}

    void setPlayStep(int s) { if (playStep_ != s) { playStep_ = s; repaint(); } }

    void paint(juce::Graphics& g) override {
        auto pat = processor_.getPatternSnapshot();
        if (!pat) return;
        const int labelW = 82;
        const float rowH = static_cast<float>(getHeight()) / static_cast<float>(tapechord::kNumDrumLanes);
        const float colW = static_cast<float>(getWidth() - labelW) / 16.0f;

        for (int lane = 0; lane < tapechord::kNumDrumLanes; ++lane) {
            float y = static_cast<float>(lane) * rowH;
            const auto& info = tapechord::kDrumLanes[static_cast<size_t>(lane)];
            g.setColour(info.isFoley ? ui::kFoley : ui::kText);
            g.setFont(juce::FontOptions(12.6f, info.isFoley ? juce::Font::italic : juce::Font::bold));
            g.drawText(info.isFoley ? (juce::String("+ ") + info.name) : juce::String(info.name),
                       0, static_cast<int>(y), labelW - 6, static_cast<int>(rowH), juce::Justification::centredLeft);

            for (int s = 0; s < 16; ++s) {
                float x = static_cast<float>(labelW) + static_cast<float>(s) * colW;
                juce::Rectangle<float> cell(x + 1.8f, y + 1.6f, colW - 3.6f, rowH - 3.2f);
                float v = pat->drumGrid[static_cast<size_t>(lane)][static_cast<size_t>(s)];

                if (v > 0.01f) {
                    if (info.isFoley) {
                        g.setColour(v < 0.45f ? ui::kFoley.withAlpha(0.48f) : ui::kFoley);
                    } else {
                        g.setColour(v < 0.45f ? ui::kPrimarySoft : ui::kPrimary);
                    }
                    g.fillRoundedRectangle(cell, 4.5f);
                } else {
                    g.setColour(ui::kSubCard);
                    g.fillRoundedRectangle(cell, 4.5f);
                    g.setColour((s % 4 == 0) ? ui::kBorderDark : ui::kBorder);
                    g.drawRoundedRectangle(cell, 4.5f, 1.0f);
                }

                if (s == playStep_) {
                    g.setColour(ui::kText);
                    g.drawRoundedRectangle(cell, 4.5f, 1.7f);
                }
            }
        }
    }

    void mouseDown(const juce::MouseEvent& e) override {
        const int labelW = 82;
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

// Scalable logical canvas so all vector graphics & text render razor-sharp at 100%-150% on 2K/4K/Retina
class ScaledCanvasComponent : public juce::Component {
public:
    std::function<void(juce::Graphics&)> onPaint;
    void paint(juce::Graphics& g) override {
        if (onPaint) onPaint(g);
    }
};

class TapeChordAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    static constexpr int kBaseW = 1280;
    static constexpr int kBaseH = 860;

    explicit TapeChordAudioProcessorEditor(TapeChordAudioProcessor&);
    ~TapeChordAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void paintCanvas(juce::Graphics&);
    void layoutCanvas();
    void applyZoomFactor(float scale);
    void timerCallback() override;
    void updateLiveReadouts();

    TapeChordAudioProcessor& processor_;
    TapeChordLightLookAndFeel lnf_;
    ScaledCanvasComponent content_;

    // Header
    CassetteReelWidget tapeReels_;
    QuickKitBar quickKitBar_;
    juce::TextButton playBtn_{ "PLAY" }, randKitBtn_{ "Random Kit" }, genAllBtn_{ "Generate" };
    juce::ToggleButton midiOutBtn_{ "MIDI Out" };
    juce::ComboBox zoomBox_;
    juce::ComboBox kitBox_, keyBox_, scaleBox_, barsBox_;
    juce::Slider bpmSlider_, masterSlider_;

    // 5 Native Drag & Drop MIDI Handles + 5 Native Drag & Drop 24-bit WAV (FX baked) Handles
    MidiDragHandle dragChords_, dragGuitar_, dragBass_, dragDrums_, dragAll_;
    AudioDragHandle dragWavKeys_, dragWavGuitar_, dragWavBass_, dragWavDrums_, dragWavMix_;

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

    // Right: 10 Horizontal Arturia-style FX Cards
    static constexpr int kNumFx = 10;
    std::array<juce::Slider, kNumFx> fxSliders_;
    juce::TextButton resetFxBtn_{ "Reset FX" };

    // Live value strings drawn cleanly in paintCanvas()
    juce::String barBadgeText_{ "BAR 1 / 8" };
    juce::String bpmText_{ "84" }, volText_{ "84%" }, swingText_{ "53%" }, pocketText_{ "8ms" };
    juce::String atmosAText_{ "55%" }, atmosBText_{ "48%" }, atmosToneText_{ "7.2kHz" }, atmosSumText_{ "Ocean + Vinyl" };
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
