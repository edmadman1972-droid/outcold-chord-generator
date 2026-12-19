#pragma once
// OutCold "ice" look: midnight background, frosted panels, glacier-blue and coral accents.
#include <JuceHeader.h>

namespace ocui
{
const juce::Colour bgTop    { 0xff0a1120 }, bgBottom { 0xff111b2d };
const juce::Colour panel    { 0xff172238 }, panelHi  { 0xff1e2c47 }, line { 0xff2a3a57 };
const juce::Colour cream    { 0xfff3ead6 }, mut      { 0xff93a3bd };
const juce::Colour ice      { 0xff7fd3ff }, iceDeep  { 0xff4a8ff0 };
const juce::Colour acc      { 0xffff6b4a }, accDeep  { 0xffe8435f };
const juce::Colour mint     { 0xff9cf0d2 }, lilac    { 0xff9c9cf0 };
const juce::Colour bg = bgTop;

inline juce::Font font (float h, bool bold = true) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }

inline void fillGrad (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour a, juce::Colour b, float radius)
{
    g.setGradientFill (juce::ColourGradient (a, r.getX(), r.getY(), b, r.getRight(), r.getBottom(), false));
    g.fillRoundedRectangle (r, radius);
}

// Soft glow around a rounded rectangle
inline void glow (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float radius)
{
    for (int i = 3; i >= 1; --i)
    {
        g.setColour (c.withAlpha (0.07f * (float) (4 - i)));
        g.drawRoundedRectangle (r.expanded ((float) i * 1.5f), radius + (float) i * 1.5f, 2.0f);
    }
}

class Look : public juce::LookAndFeel_V4
{
public:
    Look()
    {
        setColour (juce::TextButton::textColourOffId, cream);
        setColour (juce::TextButton::textColourOnId, bgTop);
        setColour (juce::ComboBox::textColourId, cream);
        setColour (juce::ComboBox::backgroundColourId, panel);
        setColour (juce::ComboBox::outlineColourId, line);
        setColour (juce::ComboBox::arrowColourId, ice);
        setColour (juce::PopupMenu::backgroundColourId, panelHi);
        setColour (juce::PopupMenu::textColourId, cream);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, ice);
        setColour (juce::PopupMenu::highlightedTextColourId, bgTop);
        setColour (juce::ToggleButton::textColourId, cream);
        setColour (juce::Slider::textBoxTextColourId, cream);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, panel);
        setColour (juce::Label::textColourId, cream);
        setColour (juce::TooltipWindow::backgroundColourId, cream);
        setColour (juce::TooltipWindow::textColourId, bgTop);
        setColour (juce::TooltipWindow::outlineColourId, ice);
    }

    // Button roles via properties: "role" = "primary" (ice), "hot" (coral), otherwise ghost
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const float rad = juce::jmin (10.0f, r.getHeight() * 0.35f);
        auto role = b.getProperties()["role"].toString();
        bool on = b.getToggleState();
        if (! b.isEnabled()) { g.setColour (panel.withAlpha (0.5f)); g.fillRoundedRectangle (r, rad); g.setColour (line.withAlpha (0.5f)); g.drawRoundedRectangle (r, rad, 1.0f); return; }
        if (role == "hot" || (role == "primary") || on)
        {
            juce::Colour a = role == "hot" ? acc : ice, z = role == "hot" ? accDeep : iceDeep;
            if (down) { a = a.darker (0.15f); z = z.darker (0.15f); }
            else if (over) { a = a.brighter (0.12f); z = z.brighter (0.12f); }
            glow (g, r, a, rad);
            fillGrad (g, r, a, z, rad);
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.drawRoundedRectangle (r.reduced (0.5f), rad, 1.0f);
            return;
        }
        g.setColour (down ? panelHi.brighter (0.05f) : over ? panelHi : panel);
        g.fillRoundedRectangle (r, rad);
        g.setColour (over ? ice.withAlpha (0.7f) : line);
        g.drawRoundedRectangle (r, rad, over ? 1.5f : 1.0f);
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        auto role = b.getProperties()["role"].toString();
        bool filled = role == "hot" || role == "primary" || b.getToggleState();
        g.setColour (! b.isEnabled() ? mut.withAlpha (0.5f) : role == "hot" ? juce::Colours::white : filled ? bgTop : cream);
        g.setFont (font (juce::jlimit (12.5f, 15.0f, (float) b.getHeight() * 0.45f)));
        auto r = b.getLocalBounds().reduced (6, 0);
        if (b.getProperties()["icon"].toString() == "play" || b.getProperties()["icon"].toString() == "stop")
        {
            auto ir = r.removeFromLeft (r.getHeight()).toFloat().withSizeKeepingCentre (12, 12).translated (8, 0);
            juce::Path p;
            if (b.getProperties()["icon"].toString() == "play") p.addTriangle (ir.getX(), ir.getY(), ir.getX(), ir.getBottom(), ir.getRight(), ir.getCentreY());
            else p.addRoundedRectangle (ir, 2.0f);
            g.fillPath (p);
        }
        g.drawFittedText (b.getButtonText(), r, juce::Justification::centred, 1);
    }

    // Toggles as switches
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        auto r = b.getLocalBounds().toFloat();
        auto sw = juce::Rectangle<float> (r.getX() + 2, r.getCentreY() - 10, 38, 20);
        bool on = b.getToggleState();
        if (on) fillGrad (g, sw, ice, iceDeep, 10); else { g.setColour (panel); g.fillRoundedRectangle (sw, 10); }
        g.setColour (on ? juce::Colours::white.withAlpha (0.3f) : (over ? ice.withAlpha (0.6f) : line));
        g.drawRoundedRectangle (sw, 10, 1.2f);
        auto knob = juce::Rectangle<float> (on ? sw.getRight() - 18 : sw.getX() + 2, sw.getY() + 2, 16, 16);
        g.setColour (on ? juce::Colours::white : mut);
        g.fillEllipse (knob);
        g.setColour (b.isEnabled() ? cream : mut.withAlpha (0.6f));
        g.setFont (font (14, false));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().withTrimmedLeft (50), juce::Justification::centredLeft, 1);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
        bool over = box.isMouseOver (true);
        g.setColour (over ? panelHi : panel); g.fillRoundedRectangle (r, 8);
        g.setColour (box.hasKeyboardFocus (true) || over ? ice.withAlpha (0.7f) : line); g.drawRoundedRectangle (r, 8, 1.2f);
        juce::Path chev;
        float cx = (float) w - 16, cy = (float) h * 0.5f;
        chev.startNewSubPath (cx - 4, cy - 2); chev.lineTo (cx, cy + 2); chev.lineTo (cx + 4, cy - 2);
        g.setColour (box.isEnabled() ? ice : mut.withAlpha (0.5f));
        g.strokePath (chev, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (14, false); }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& l) override
    {
        l.setBounds (10, 1, box.getWidth() - 34, box.getHeight() - 2);
        l.setFont (getComboBoxFont (box));
    }
    juce::Font getPopupMenuFont() override { return font (14, false); }
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.fillAll (panelHi);
        g.setColour (line); g.drawRect (0, 0, w, h);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s) override
    {
        auto track = juce::Rectangle<float> ((float) x, (float) y + (float) h * 0.5f - 3, (float) w, 6);
        g.setColour (panel); g.fillRoundedRectangle (track, 3);
        g.setColour (line); g.drawRoundedRectangle (track, 3, 1);
        bool centred = s.getMinimum() < 0;
        float zero = centred ? (float) x + (float) w * 0.5f : (float) x;
        auto fill = juce::Rectangle<float> (juce::jmin (zero, pos), track.getY(), std::abs (pos - zero), 6);
        if (fill.getWidth() > 0) fillGrad (g, fill, centred && pos < zero ? lilac : iceDeep, centred && pos < zero ? iceDeep : ice, 3);
        auto knob = juce::Rectangle<float> (pos - 9, track.getCentreY() - 9, 18, 18);
        g.setColour (ice.withAlpha (0.25f)); g.fillEllipse (knob.expanded (4));
        g.setColour (juce::Colours::white); g.fillEllipse (knob);
        g.setColour (iceDeep); g.drawEllipse (knob.reduced (1), 2);
    }
    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = juce::LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (font (13));
        l->setJustificationType (juce::Justification::centred);
        return l;
    }
    void fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&) override { g.setColour (panel); g.fillRoundedRectangle (0, 0, (float) w, (float) h, 6); }

    juce::Rectangle<int> getTooltipBounds (const juce::String& tip, juce::Point<int> pos, juce::Rectangle<int> parent) override
    {
        juce::AttributedString s; s.append (tip, font (13, false));
        juce::TextLayout tl; tl.createLayoutWithBalancedLineLengths (s, 260.0f);
        int w = (int) tl.getWidth() + 20, h = (int) tl.getHeight() + 14;
        return juce::Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 14, pos.y > parent.getCentreY() ? pos.y - (h + 8) : pos.y + 18, w, h)
                   .constrainedWithin (parent);
    }
    void drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h);
        g.setColour (cream); g.fillRoundedRectangle (r, 8);
        g.setColour (ice); g.drawRoundedRectangle (r.reduced (0.5f), 8, 1.2f);
        juce::AttributedString s; s.append (text, font (13, false), bgTop);
        juce::TextLayout tl; tl.createLayoutWithBalancedLineLengths (s, 260.0f);
        tl.draw (g, r.reduced (10, 7));
    }
};
} // namespace ocui
