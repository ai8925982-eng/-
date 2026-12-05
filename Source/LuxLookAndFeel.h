#pragma once
#include <JuceHeader.h>

namespace Lux
{
    const juce::Colour gold      { 0xffd4a63a };
    const juce::Colour goldLight { 0xfff6dc8c };
    const juce::Colour goldDark  { 0xff7a5a16 };
    const juce::Colour bg        { 0xff0c0809 };
    const juce::Colour panel     { 0xff171113 };
    const juce::Colour panel2    { 0xff221a1c };
    const juce::Colour text      { 0xffece4d4 };
    const juce::Colour textDim   { 0xff9a8f80 };
    const juce::Colour accent    { 0xff8a2330 };   // black cherry
    const juce::Colour drop      { 0xff58d6c9 };   // สีไฮไลต์ตอนลากไฟล์

    inline juce::Font serif (float h, bool bold = true)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultSerifFontName(), h, bold ? juce::Font::bold : juce::Font::plain));
    }
    inline juce::Font sans (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
    }
}

class LuxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    LuxLookAndFeel()
    {
        setColour (juce::TextButton::textColourOffId, Lux::text);
        setColour (juce::TextButton::textColourOnId, Lux::goldLight);
        setColour (juce::BubbleComponent::backgroundColourId, Lux::panel2);
        setColour (juce::BubbleComponent::outlineColourId, Lux::gold);
        setColour (juce::TooltipWindow::textColourId, Lux::text);
        setColour (juce::ResizableWindow::backgroundColourId, Lux::bg);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
        const float size = juce::jmin (r.getWidth(), r.getHeight());
        r = r.withSizeKeepingCentre (size, size);
        const auto c = r.getCentre();
        const float rad = size * 0.5f;

        // ราง + ค่า
        juce::Path track;
        track.addCentredArc (c.x, c.y, rad - 2, rad - 2, 0, startAngle, endAngle, true);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0 && std::abs (s.getMinimum() + s.getMaximum()) < 1e-3;
        const float zeroAngle = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
        const float valAngle = startAngle + pos * (endAngle - startAngle);
        juce::Path val;
        val.addCentredArc (c.x, c.y, rad - 2, rad - 2, 0, juce::jmin (zeroAngle, valAngle), juce::jmax (zeroAngle, valAngle), true);
        g.setColour (Lux::gold);
        g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // ปุ่มทอง
        auto knob = r.reduced (size * 0.2f);
        g.setGradientFill (juce::ColourGradient (Lux::goldLight, knob.getX(), knob.getY(),
                                                 Lux::goldDark, knob.getRight(), knob.getBottom(), false));
        g.fillEllipse (knob);
        auto inner = knob.reduced (knob.getWidth() * 0.12f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b2124), inner.getX(), inner.getY(),
                                                 juce::Colour (0xff0b0708), inner.getRight(), inner.getBottom(), false));
        g.fillEllipse (inner);

        juce::Path ptr;
        const float pr = inner.getWidth() * 0.5f;
        ptr.addRoundedRectangle (-1.5f, -pr + 2.0f, 3.0f, pr * 0.55f, 1.5f);
        g.setColour (Lux::goldLight);
        g.fillPath (ptr, juce::AffineTransform::rotation (valAngle).translated (c.x, c.y));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                               bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (down ? Lux::goldDark : (over ? Lux::panel2.brighter (0.15f) : Lux::panel2));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (over ? Lux::goldLight : Lux::gold.withAlpha (0.7f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int h) override
    {
        return Lux::sans (juce::jmin (13.0f, h * 0.55f), true);
    }
};
