#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace rx
{
    const juce::Colour yellow { 0xffffd000 }, light { 0xffffee70 }, orange { 0xffff6a00 }, black { 0xff100d08 };

    inline juce::Font font (float h) { return juce::Font (juce::FontOptions (h, juce::Font::bold)); }

    inline void panel (juce::Graphics& g, juce::Rectangle<float> r, float radius, juce::Colour fill, juce::Colour edge, float t = 3.0f)
    {
        g.setColour (fill);  g.fillRoundedRectangle (r, radius);
        g.setColour (edge);  g.drawRoundedRectangle (r, radius, t);
    }
}

class RandonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    RandonLookAndFeel()
    {
        setColour (juce::ComboBox::textColourId, rx::yellow);
        setColour (juce::PopupMenu::backgroundColourId, rx::black);
        setColour (juce::PopupMenu::textColourId, rx::yellow);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, rx::orange);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override
    {
        auto r = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (4);
        auto c = r.getCentre();
        auto rad = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
        const auto a = a0 + pos * (a1 - a0);
        g.setColour (rx::black);  g.fillEllipse (r);
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, rad - 13, rad - 13, 0, a0, a, true);
        g.setGradientFill ({ rx::light, c.x, r.getY(), rx::orange, c.x, r.getBottom(), false });
        g.strokePath (arc, juce::PathStrokeType (13.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        auto cap = r.reduced (32);
        g.setGradientFill ({ juce::Colour (0xff8a847a), cap.getTopLeft(), juce::Colour (0xff050505), cap.getBottomRight(), false });
        g.fillEllipse (cap);
        g.setColour (juce::Colours::white.withAlpha (0.25f));  g.drawEllipse (cap, 2.0f);
        g.setColour (rx::yellow);
        g.drawLine ({ c.getPointOnCircumference (rad * 0.25f, a), c.getPointOnCircumference (rad * 0.58f, a) }, 6.0f);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (4);
        const bool slot = b.getComponentID() == "slot";
        if (slot)
            for (float i = 12; i > 0; i -= 4)
                rx::panel (g, r.expanded (i * 0.3f), 32, juce::Colours::transparentBlack, rx::orange.withAlpha (0.2f), i);
        rx::panel (g, r, 28, down ? juce::Colour (0xff3a2a00) : rx::black,
                   (slot || over || b.getToggleState()) ? rx::yellow : juce::Colour (0xff6b5a20), slot ? 6.0f : 4.0f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setColour (rx::yellow);
        g.setFont (rx::font (b.getButtonText() == "+" ? 64.0f : 34.0f));
        g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (5);
        const bool right = b.getToggleState();
        rx::panel (g, r, r.getHeight() / 2, rx::black, juce::Colour (0xff6b5a20));
        auto half = r.withWidth (r.getWidth() / 2);
        if (right) half.translate (half.getWidth(), 0);
        g.setColour (rx::yellow);  g.fillRoundedRectangle (half.reduced (5), half.getHeight() / 2);
        g.setFont (rx::font (34.0f));
        for (int i = 0; i < 2; ++i)
        {
            g.setColour ((i == 1) == right ? rx::black : rx::yellow);
            g.drawText (i == 0 ? "REVERSE" : "STUTTERS", r.withWidth (r.getWidth() / 2).translated (i * r.getWidth() / 2, 0), juce::Justification::centred);
        }
        juce::Rectangle<float> knob (64, 64);
        knob.setCentre (r.getCentre());
        rx::panel (g, knob, 32, rx::yellow, rx::black, 8.0f);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) override
    {
        rx::panel (g, juce::Rectangle<int> (w, h).toFloat().reduced (2), 14, rx::black, juce::Colour (0xff6b5a20));
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return rx::font (30.0f); }
};
