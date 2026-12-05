#include "DrumKitView.h"
#include "KitLayout.h"
#include "LuxLookAndFeel.h"
#include "BinaryData.h"

DrumKitView::DrumKitView (LuxDrumProcessor& p) : proc (p)
{
    kit = juce::Drawable::createFromImageData (BinaryData::kit_svg, BinaryData::kit_svgSize);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

juce::AffineTransform DrumKitView::kitToScreen() const
{
    return juce::RectanglePlacement (juce::RectanglePlacement::centred)
        .getTransformToFit ({ 0.0f, 0.0f, KitLayout::width, KitLayout::height },
                            getLocalBounds().toFloat().reduced (6.0f));
}

juce::Rectangle<float> DrumKitView::headRect (int pad) const
{
    const auto& r = KitLayout::regions[pad];
    return juce::Rectangle<float> (r.hx, r.hy, r.hw, r.hh).transformedBy (kitToScreen());
}

juce::Rectangle<float> DrumKitView::hitRect (int pad) const
{
    const auto& r = KitLayout::regions[pad];
    return juce::Rectangle<float> (r.x, r.y, r.w, r.h).transformedBy (kitToScreen());
}

int DrumKitView::padAt (juce::Point<float> screenPos) const
{
    const auto p = screenPos.transformedBy (kitToScreen().inverted());
    // ลำดับจากด้านหน้าไปด้านหลัง
    static const int order[] = { Snare, HHClosed, Tom1, Tom2, Tom3, Tom4, Crash, Ride, Kick };
    for (int pad : order)
    {
        const auto& r = KitLayout::regions[pad];
        bool inside;
        if (r.ellipse)
        {
            const float nx = (p.x - (r.x + r.w * 0.5f)) / (r.w * 0.5f);
            const float ny = (p.y - (r.y + r.h * 0.5f)) / (r.h * 0.5f);
            inside = nx * nx + ny * ny <= 1.0f;
        }
        else
            inside = juce::Rectangle<float> (r.x, r.y, r.w, r.h).contains (p);

        if (inside)
        {
            if (pad == HHClosed)   // ไฮแฮท: ครึ่งซ้าย = ปิด, ครึ่งขวา = เปิด
                return p.x < r.x + r.w * 0.5f ? HHClosed : HHOpen;
            return pad;
        }
    }
    return -1;
}

//==============================================================================
void DrumKitView::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1012), 0, 0, Lux::bg, 0, b.getBottom(), false));
    g.fillAll();
    g.setGradientFill (juce::ColourGradient (juce::Colour (0x553a2226), b.getCentreX(), b.getY() - 40,
                                             juce::Colours::transparentBlack, b.getCentreX(), b.getBottom() * 0.95f, true));
    g.fillRect (b);

    const auto t = kitToScreen();
    if (kit != nullptr) kit->draw (g, 1.0f, t);

    // โลโก้บนหนังกลองเบส
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.addTransform (t);
        g.setColour (Lux::gold);
        g.setFont (Lux::serif (34.0f));
        g.drawFittedText ("LUXDRUM", juce::Rectangle<int> (480, 392, 240, 40), juce::Justification::centred, 1);
        g.setColour (Lux::gold.withAlpha (0.75f));
        g.setFont (Lux::sans (10.0f, true));
        g.drawFittedText ("C U S T O M   S E R I E S", juce::Rectangle<int> (480, 430, 240, 16), juce::Justification::centred, 1);
        g.drawLine (530.0f, 390.0f, 670.0f, 390.0f, 0.8f);
    }

    // เรืองแสงตอนตี
    for (int i = 0; i < NumPads; ++i)
    {
        if (glow[(size_t) i] < 0.01f) continue;
        auto h = headRect (i).expanded (headRect (i).getWidth() * 0.08f);
        if (i == HHClosed) h = h.withTrimmedRight (h.getWidth() * 0.15f);
        if (i == HHOpen)   h = h.withTrimmedLeft (h.getWidth() * 0.15f);
        juce::ColourGradient cg (Lux::goldLight.withAlpha (0.75f * glow[(size_t) i]), h.getCentreX(), h.getCentreY(),
                                 Lux::gold.withAlpha (0.0f), h.getRight(), h.getCentreY(), true);
        g.setGradientFill (cg);
        g.fillEllipse (h);
    }

    // กลองที่เลือกอยู่
    if (selectedPad >= 0)
    {
        g.setColour (Lux::goldLight.withAlpha (0.55f));
        g.drawEllipse (headRect (selectedPad).expanded (4.0f), 1.4f);
    }

    auto tag = [&] (int pad, juce::Colour c, const juce::String& txt)
    {
        const auto h = headRect (pad);
        juce::Rectangle<float> r (0, 0, 120.0f, 24.0f);
        r.setCentre (h.getCentreX(), h.getY() - 18.0f);
        r = r.constrainedWithin (b.reduced (2.0f));
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.fillRoundedRectangle (r, 12.0f);
        g.setColour (c);
        g.drawRoundedRectangle (r, 12.0f, 1.2f);
        g.setFont (Lux::sans (12.0f, true));
        g.drawText (txt, r, juce::Justification::centred);
    };

    if (dropPad >= 0)
    {
        g.setColour (Lux::drop);
        auto hr = hitRect (dropPad);
        if (KitLayout::regions[dropPad].ellipse) g.drawEllipse (hr, 2.5f);
        else g.drawRoundedRectangle (hr, 8.0f, 2.5f);
        tag (dropPad, Lux::drop, juce::String ("DROP > ") + padInfo[dropPad].shortName);
    }
    else if (hoverPad >= 0)
    {
        tag (hoverPad, Lux::gold, juce::String (padInfo[hoverPad].shortName) + "   [" + juce::String::charToString ((juce::juce_wchar) padInfo[hoverPad].key) + "]");
    }
}

void DrumKitView::mouseDown (const juce::MouseEvent& e)
{
    int pad = padAt (e.position);
    if (pad < 0) return;
    if ((pad == HHClosed) && (e.mods.isShiftDown() || e.mods.isPopupMenu())) pad = HHOpen;

    // ตีตรงกลางดังกว่าขอบ
    const auto h = headRect (pad);
    const float dx = (e.position.x - h.getCentreX()) / juce::jmax (1.0f, h.getWidth() * 0.5f);
    const float dy = (e.position.y - h.getCentreY()) / juce::jmax (1.0f, h.getHeight() * 1.5f);
    const float vel = juce::jlimit (0.45f, 1.0f, 1.0f - 0.45f * std::sqrt (dx * dx + dy * dy));

    proc.triggerFromUI (pad, vel);
    selectedPad = pad;
    if (onPadSelected) onPadSelected (pad);
    repaint();
}

void DrumKitView::mouseMove (const juce::MouseEvent& e)
{
    const int p = padAt (e.position);
    if (p != hoverPad) { hoverPad = p; repaint(); }
}

void DrumKitView::mouseExit (const juce::MouseEvent&)
{
    hoverPad = -1; repaint();
}

//==============================================================================
bool DrumKitView::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (LuxDrumProcessor::isSupportedAudioFile (juce::File (f))) return true;
    return false;
}

void DrumKitView::fileDragMove (const juce::StringArray&, int x, int y)
{
    const int p = padAt ({ (float) x, (float) y });
    if (p != dropPad) { dropPad = p; repaint(); }
}

void DrumKitView::fileDragExit (const juce::StringArray&)
{
    dropPad = -1; repaint();
}

void DrumKitView::filesDropped (const juce::StringArray& files, int x, int y)
{
    const int pad = padAt ({ (float) x, (float) y });
    dropPad = -1;
    repaint();
    if (pad < 0) return;

    for (auto& f : files)
    {
        const juce::File file (f);
        if (! LuxDrumProcessor::isSupportedAudioFile (file)) continue;
        const bool ok = proc.loadSampleFile (pad, file);
        selectedPad = pad;
        if (onPadSelected) onPadSelected (pad);
        if (onSampleDropped) onSampleDropped (pad, ok, file.getFileName());
        if (ok) proc.triggerFromUI (pad, 0.85f);   // ฟังตัวอย่างทันที
        return;
    }
}
