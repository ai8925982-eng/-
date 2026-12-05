#include "PadStrip.h"
#include "LuxLookAndFeel.h"

PadStrip::PadStrip (LuxDrumProcessor& p, int padIndex) : proc (p), pad (padIndex)
{
    auto setup = [this] (juce::Slider& s, const char* id, double defVal, const char* tip,
                         std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>& att)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setPopupDisplayEnabled (true, true, nullptr);
        s.setTooltip (tip);
        addAndMakeVisible (s);
        att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, LuxDrumProcessor::pid (pad, id), s);
        s.setDoubleClickReturnValue (true, defVal);
    };
    setup (vol,   "vol",   0.0, "Volume (double-click = 0 dB)", aVol);
    setup (pan,   "pan",   0.0, "Pan (double-click = center)", aPan);
    setup (tune,  "tune",  0.0, "Tune in semitones", aTune);
    setup (decay, "decay", 1.0, "Decay (max = full sample)", aDecay);

    loadBtn.setTooltip ("Load audio file (.wav .aif .flac .mp3 .ogg)");
    resetBtn.setTooltip ("Back to built-in sound");
    addAndMakeVisible (loadBtn);
    addAndMakeVisible (resetBtn);

    loadBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> (juce::String ("Load sample for ") + padInfo[pad].name,
                                                       juce::File(), "*.wav;*.wave;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (f.existsAsFile()) loadFile (f);
                              });
    };
    resetBtn.onClick = [this]
    {
        proc.resetToDefault (pad);
        refreshSampleName();
        if (onSampleLoaded) onSampleLoaded (pad, true, "built-in sound");
    };

    refreshSampleName();
}

bool PadStrip::loadFile (const juce::File& f)
{
    const bool ok = proc.loadSampleFile (pad, f);
    refreshSampleName();
    if (onSelect) onSelect (pad);
    if (onSampleLoaded) onSampleLoaded (pad, ok, f.getFileName());
    if (ok) proc.triggerFromUI (pad, 0.85f);
    return ok;
}

void PadStrip::refreshSampleName()
{
    if (auto s = proc.getSample (pad))
    {
        sampleName = s->displayName;
        isDefault = s->file == juce::File();
    }
    repaint();
}

void PadStrip::resized()
{
    auto r = getLocalBounds().reduced (6);
    r.removeFromTop (44);                       // ชื่อกลอง + ชื่อไฟล์
    auto btns = r.removeFromBottom (22);
    resetBtn.setBounds (btns.removeFromRight (24));
    btns.removeFromRight (4);
    loadBtn.setBounds (btns);

    knobArea = r.reduced (0, 2);
    const int cw = knobArea.getWidth() / 2, ch = knobArea.getHeight() / 2;
    juce::Slider* ks[] = { &vol, &pan, &tune, &decay };
    for (int i = 0; i < 4; ++i)
    {
        juce::Rectangle<int> cell (knobArea.getX() + (i % 2) * cw, knobArea.getY() + (i / 2) * ch, cw, ch);
        ks[i]->setBounds (cell.withTrimmedBottom (13).reduced (2));
    }
}

void PadStrip::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setGradientFill (juce::ColourGradient (Lux::panel2, 0, 0, Lux::panel, 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 8.0f);

    // แถบไฟด้านบน (กระพริบตอนตี)
    auto led = r.reduced (10.0f, 0).removeFromTop (3.0f);
    g.setColour (Lux::goldDark.withAlpha (0.4f));
    g.fillRoundedRectangle (led, 1.5f);
    if (glow > 0.01f)
    {
        g.setColour (Lux::goldLight.withAlpha (glow));
        g.fillRoundedRectangle (led, 1.5f);
        g.setColour (Lux::gold.withAlpha (0.12f * glow));
        g.fillRoundedRectangle (r, 8.0f);
    }

    g.setColour (dragOver ? Lux::drop : (selected ? Lux::gold : Lux::gold.withAlpha (0.25f)));
    g.drawRoundedRectangle (r, 8.0f, dragOver ? 2.5f : (selected ? 1.6f : 1.0f));

    auto top = getLocalBounds().reduced (8, 6);
    auto nameRow = top.removeFromTop (22);
    g.setColour (Lux::textDim);
    g.setFont (Lux::sans (11.0f, true));
    g.drawText (juce::String::charToString ((juce::juce_wchar) padInfo[pad].key), nameRow.removeFromRight (18), juce::Justification::centredRight);
    g.setColour (selected ? Lux::goldLight : Lux::text);
    g.setFont (Lux::serif (15.0f));
    g.drawText (padInfo[pad].shortName, nameRow, juce::Justification::centredLeft);

    g.setColour (isDefault ? Lux::textDim : Lux::drop.withAlpha (0.9f));
    g.setFont (Lux::sans (11.0f));
    g.drawText (dragOver ? juce::String ("DROP SAMPLE") : sampleName, top.removeFromTop (16), juce::Justification::centredLeft, true);

    const char* labels[] = { "VOL", "PAN", "TUNE", "DECAY" };
    const int cw = knobArea.getWidth() / 2, ch = knobArea.getHeight() / 2;
    g.setColour (Lux::textDim);
    g.setFont (Lux::sans (9.5f, true));
    for (int i = 0; i < 4; ++i)
    {
        juce::Rectangle<int> cell (knobArea.getX() + (i % 2) * cw, knobArea.getY() + (i / 2) * ch, cw, ch);
        g.drawText (labels[i], cell.removeFromBottom (13), juce::Justification::centred);
    }
}

void PadStrip::mouseDown (const juce::MouseEvent&)
{
    proc.triggerFromUI (pad, 0.9f);
    if (onSelect) onSelect (pad);
}

bool PadStrip::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
        if (LuxDrumProcessor::isSupportedAudioFile (juce::File (f))) return true;
    return false;
}

void PadStrip::filesDropped (const juce::StringArray& files, int, int)
{
    dragOver = false;
    for (auto& f : files)
    {
        const juce::File file (f);
        if (LuxDrumProcessor::isSupportedAudioFile (file)) { loadFile (file); break; }
    }
    repaint();
}
