#pragma once
#include "PluginProcessor.h"
#include "LuxLookAndFeel.h"
#include "DrumKitView.h"
#include "PadStrip.h"

class LuxDrumEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    explicit LuxDrumEditor (LuxDrumProcessor&);
    ~LuxDrumEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

private:
    void timerCallback() override;
    void selectPad (int pad);
    void showStatus (int pad, bool ok, const juce::String& msg);

    LuxDrumProcessor& proc;
    LuxLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };

    DrumKitView kitView;
    juce::OwnedArray<PadStrip> strips;
    juce::Slider master;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> aMaster;

    std::array<uint32_t, NumPads> seenHits {};
    juce::String status;
    int statusTicks = 0;
    bool statusOk = true;
    int selected = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LuxDrumEditor)
};
