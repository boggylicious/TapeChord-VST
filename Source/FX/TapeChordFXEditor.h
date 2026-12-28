#pragma once

#include <juce_gui_extra/juce_gui_extra.h>
#include "TapeChordFXProcessor.h"
#include <array>
#include <functional>
#include <memory>
#include <vector>

namespace fxui {
inline const juce::Colour kBg          (0xfff4f6fa);
inline const juce::Colour kCard        (0xffffffff);
inline const juce::Colour kSubCard     (0xfff7f9fc);
inline const juce::Colour kBorder      (0xffd7dde8);
inline const juce::Colour kBorderDark  (0xffb8c2d4);
inline const juce::Colour kPrimary     (0xff2366bd);
inline const juce::Colour kPrimaryTint (0xffe8f1fc);
inline const juce::Colour kSecondary   (0xffeaedf4);
inline const juce::Colour kText        (0xff0f172a);
inline const juce::Colour kMuted       (0xff475569);
inline const juce::Colour kTrack       (0xffdce2ec);
} // namespace fxui

class TapeChordFXLookAndFeel : public juce::LookAndFeel_V4 {
public:
    float uiScale = 1.0f;

    TapeChordFXLookAndFeel() {
        setColour(juce::ResizableWindow::backgroundColourId, fxui::kBg);
        setColour(juce::ComboBox::backgroundColourId, fxui::kCard);
        setColour(juce::ComboBox::outlineColourId, fxui::kBorder);
        setColour(juce::ComboBox::textColourId, fxui::kText);
        setColour(juce::ComboBox::arrowColourId, fxui::kMuted);
        setColour(juce::PopupMenu::backgroundColourId, fxui::kCard);
        setColour(juce::PopupMenu::textColourId, fxui::kText);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, fxui::kPrimary);
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour(juce::TextButton::buttonColourId, fxui::kCard);
        setColour(juce::TextButton::buttonOnColourId, fxui::kPrimary);
        setColour(juce::TextButton::textColourOffId, fxui::kText);
        setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        setColour(juce::Slider::thumbColourId, fxui::kPrimary);
        setColour(juce::Slider::trackColourId, fxui::kTrack);
        setColour(juce::ToggleButton::textColourId, fxui::kText);
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override { return juce::Font(juce::FontOptions(13.5f)); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return juce::Font(juce::FontOptions(13.2f, juce::Font::bold)); }
    juce::Font getPopupMenuFont() override { return juce::Font(juce::FontOptions(std::clamp(13.5f * uiScale, 13.0f, 20.0f))); }

    void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override {
        auto r = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(w) - 1.0f, static_cast<float>(h) - 1.0f);
        g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle(r, 7.0f);
        g.setColour(fxui::kBorder);
        g.drawRoundedRectangle(r, 7.0f, 1.1f);
        juce::Path arrow;
        float cx = static_cast<float>(w) - 13.0f, cy = static_cast<float>(h) * 0.5f;
        arrow.startNewSubPath(cx - 3.8f, cy - 2.0f);
        arrow.lineTo(cx, cy + 2.2f);
        arrow.lineTo(cx + 3.8f, cy - 2.0f);
        g.setColour(fxui::kMuted);
        g.strokePath(arrow, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override {
        label.setBounds(8, 1, box.getWidth() - 26, box.getHeight() - 2);
        label.setFont(getComboBoxFont(box));
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour& bg, bool over, bool down) override {
        auto r = b.getLocalBounds().toFloat().reduced(0.5f);
        auto c = down ? bg.darker(0.08f) : (over ? bg.contrasting(0.04f) : bg);
        g.setColour(c);
        g.fillRoundedRectangle(r, 7.0f);
        g.setColour(fxui::kBorder);
        g.drawRoundedRectangle(r, 7.0f, 1.1f);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool hi, bool down) override {
        float boxS = 16.0f, boxY = static_cast<float>(b.getHeight()) * 0.5f - boxS * 0.5f;
        drawTickBox(g, b, 2.0f, boxY, boxS, boxS, b.getToggleState(), b.isEnabled(), hi, down);
        g.setColour(fxui::kText);
        g.setFont(juce::FontOptions(13.0f));
        g.drawFittedText(b.getButtonText(), static_cast<int>(boxS + 8.0f), 0,
                         b.getWidth() - static_cast<int>(boxS + 10.0f), b.getHeight(),
                         juce::Justification::centredLeft, 1);
    }

    void drawTickBox(juce::Graphics& g, juce::Component&, float x, float y, float w, float h,
                     bool ticked, bool, bool, bool) override {
        auto r = juce::Rectangle<float>(x, y, w, h).reduced(0.8f);
        g.setColour(ticked ? fxui::kPrimary : fxui::kCard);
        g.fillRoundedRectangle(r, 4.0f);
        g.setColour(ticked ? fxui::kPrimary : fxui::kBorderDark);
        g.drawRoundedRectangle(r, 4.0f, 1.2f);
        if (ticked) {
            juce::Path t;
            t.startNewSubPath(r.getX() + w * 0.22f, r.getCentreY());
            t.lineTo(r.getX() + w * 0.42f, r.getBottom() - h * 0.25f);
            t.lineTo(r.getRight() - w * 0.20f, r.getY() + h * 0.24f);
            g.setColour(juce::Colours::white);
            g.strokePath(t, juce::PathStrokeType(1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h,
                          float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override {
        float cy = static_cast<float>(y) + static_cast<float>(h) * 0.5f;
        float x0 = static_cast<float>(x) + 7.0f;
        float tw = std::max(8.0f, static_cast<float>(w) - 14.0f);
        g.setColour(fxui::kTrack);
        g.fillRoundedRectangle(x0, cy - 2.5f, tw, 5.0f, 2.5f);
        float p = std::clamp(pos, x0, x0 + tw);
        g.setColour(fxui::kPrimary.withAlpha(0.32f));
        g.fillRoundedRectangle(x0, cy - 2.5f, p - x0, 5.0f, 2.5f);
        g.setColour(juce::Colours::white);
        g.fillEllipse(p - 8.2f, cy - 8.2f, 16.4f, 16.4f);
        g.setColour(fxui::kPrimary);
        g.fillEllipse(p - 7.0f, cy - 7.0f, 14.0f, 14.0f);
    }
};

class FXScaledCanvas : public juce::Component {
public:
    std::function<void(juce::Graphics&)> onPaint;
    void paint(juce::Graphics& g) override { if (onPaint) onPaint(g); }
};

class TapeChordFXEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    static constexpr int kBaseW = 860;
    static constexpr int kBaseH = 580;

    explicit TapeChordFXEditor(TapeChordFXProcessor&);
    ~TapeChordFXEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void paintCanvas(juce::Graphics&);
    void layoutCanvas();
    void applyZoomFactor(float s);
    void timerCallback() override;
    void updateReadouts();

    TapeChordFXProcessor& processor_;
    TapeChordFXLookAndFeel lnf_;
    FXScaledCanvas content_;

    juce::ComboBox presetBox_, zoomBox_;
    juce::Slider mixSlider_, outSlider_;
    juce::TextButton resetBtn_{ "Init" };

    // 2-Slot Real Ambience
    juce::ComboBox atmosABox_, atmosBBox_;
    juce::Slider atmosVol_, atmosALevel_, atmosBLevel_, atmosTone_;
    juce::ToggleButton atmosFollowBtn_{ "Follow DAW Play" };
    juce::TextButton muteAtmosBtn_{ "ON" };

    // 10 FX Sliders
    static constexpr int kNumFx = 10;
    std::array<juce::Slider, kNumFx> fxSliders_;

    // Live value strings
    juce::String mixText_{ "100%" }, outText_{ "92%" };
    juce::String atmosVolText_{ "32%" }, atmosAText_{ "55%" }, atmosBText_{ "0%" }, atmosToneText_{ "7.8kHz" };
    std::array<juce::String, kNumFx> fxValTexts_;
    float reelAngle_ = 0.0f;

    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<ComboAtt>> comboAtts_;
    std::vector<std::unique_ptr<SliderAtt>> sliderAtts_;
    std::vector<std::unique_ptr<ButtonAtt>> buttonAtts_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TapeChordFXEditor)
};
