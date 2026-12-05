#include "PluginEditor.h"

namespace { constexpr int headerH = 64, stripsH = 228; }

LuxDrumEditor::LuxDrumEditor (LuxDrumProcessor& p)
    : AudioProcessorEditor (&p), proc (p), kitView (p)
{
    setLookAndFeel (&lnf);
    setWantsKeyboardFocus (true);

    addAndMakeVisible (kitView);
    kitView.onPadSelected = [this] (int pad) { selectPad (pad); };
    kitView.onSampleDropped = [this] (int pad, bool ok, const juce::String& m) { showStatus (pad, ok, m); };

    for (int i = 0; i < NumPads; ++i)
    {
        auto* s = strips.add (new PadStrip (proc, i));
        s->onSelect = [this] (int pad) { selectPad (pad); };
        s->onSampleLoaded = [this] (int pad, bool ok, const juce::String& m) { showStatus (pad, ok, m); };
        addAndMakeVisible (s);
        seenHits[(size_t) i] = proc.hitCounter[(size_t) i].load();
    }

    master.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    master.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    master.setPopupDisplayEnabled (true, true, nullptr);
    master.setTooltip ("Master volume");
    addAndMakeVisible (master);
    aMaster = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "master", master);
    master.setDoubleClickReturnValue (true, 0.0);

    selectPad (0);
    setResizable (true, true);
    setResizeLimits (980, 720, 1920, 1300);
    setSize (1200, 860);
    startTimerHz (30);
}

LuxDrumEditor::~LuxDrumEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void LuxDrumEditor::selectPad (int pad)
{
    selected = pad;
    kitView.selectedPad = pad;
    for (int i = 0; i < strips.size(); ++i)
    {
        strips[i]->selected = (i == pad);
        strips[i]->repaint();
    }
    kitView.repaint();
}

void LuxDrumEditor::showStatus (int pad, bool ok, const juce::String& msg)
{
    status = ok ? juce::String (padInfo[pad].name) + "  <  " + msg
                : "Cannot read file: " + msg;
    statusOk = ok;
    statusTicks = 120;
    for (auto* s : strips) s->refreshSampleName();
    repaint (0, 0, getWidth(), headerH);
}

//==============================================================================
void LuxDrumEditor::paint (juce::Graphics& g)
{
    g.fillAll (Lux::bg);

    auto h = getLocalBounds().removeFromTop (headerH);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1e1517), 0, 0, juce::Colour (0xff0e0a0b), 0, (float) headerH, false));
    g.fillRect (h);
    g.setColour (Lux::gold.withAlpha (0.5f));
    g.fillRect (0, headerH - 1, getWidth(), 1);

    auto left = h.reduced (20, 0);
    g.setColour (Lux::gold);
    g.setFont (Lux::serif (30.0f));
    g.drawText ("LUXDRUM", left.removeFromLeft (170), juce::Justification::centredLeft);
    g.setColour (Lux::textDim);
    g.setFont (Lux::sans (11.0f, true));
    g.drawText ("LUXURY DRUM SAMPLER  |  4-TOM KIT", left.removeFromLeft (260).translated (0, 3), juce::Justification::centredLeft);

    auto right = h.reduced (16, 0).removeFromRight (120);
    g.setColour (Lux::textDim);
    g.drawText ("MASTER", right.removeFromLeft (60), juce::Justification::centredRight);

    auto mid = h.withTrimmedLeft (440).withTrimmedRight (150);
    g.setFont (Lux::sans (12.0f));
    if (statusTicks > 0)
    {
        g.setColour (statusOk ? Lux::drop : juce::Colour (0xffff6b6b));
        g.drawText (status, mid, juce::Justification::centred, true);
    }
    else
    {
        g.setColour (Lux::textDim);
        g.drawText ("Drag & drop audio files onto a drum or a tab  |  Click to play  |  Keys A S D F G H J K L ;",
                    mid, juce::Justification::centred, true);
    }
}

void LuxDrumEditor::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (headerH);
    master.setBounds (header.reduced (16, 8).removeFromRight (52));

    auto bottom = r.removeFromBottom (stripsH).reduced (8, 6);
    const int gap = 5;
    const int w = (bottom.getWidth() - gap * (NumPads - 1)) / NumPads;
    for (int i = 0; i < NumPads; ++i)
    {
        strips[i]->setBounds (bottom.getX() + i * (w + gap), bottom.getY(), w, bottom.getHeight());
    }
    kitView.setBounds (r);
}

bool LuxDrumEditor::keyPressed (const juce::KeyPress& key)
{
    const auto c = juce::CharacterFunctions::toUpperCase (key.getTextCharacter());
    for (int i = 0; i < NumPads; ++i)
        if (c == (juce::juce_wchar) padInfo[i].key)
        {
            proc.triggerFromUI (i, key.getModifiers().isShiftDown() ? 0.55f : 0.95f);
            selectPad (i);
            return true;
        }
    return false;
}

void LuxDrumEditor::timerCallback()
{
    bool any = false;
    for (int i = 0; i < NumPads; ++i)
    {
        auto& kg = kitView.glow[(size_t) i];
        const uint32_t c = proc.hitCounter[(size_t) i].load();
        if (c != seenHits[(size_t) i])
        {
            seenHits[(size_t) i] = c;
            kg = 0.35f + 0.65f * proc.lastVelocity[(size_t) i].load();
        }
        else if (kg > 0.0f)
        {
            kg = kg < 0.02f ? 0.0f : kg * 0.86f;
        }
        if (std::abs (strips[i]->glow - kg) > 0.001f)
        {
            strips[i]->glow = kg;
            strips[i]->repaint();
            any = true;
        }
    }
    if (any) kitView.repaint();

    if (statusTicks > 0 && --statusTicks == 0)
        repaint (0, 0, getWidth(), headerH);

    if (isShowing() && ! hasKeyboardFocus (true) && juce::Process::isForegroundProcess()
        && getCurrentlyFocusedComponent() == nullptr)
        grabKeyboardFocus();
}
