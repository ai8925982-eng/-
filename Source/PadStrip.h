#pragma once
#include "PluginProcessor.h"

// แท็กของกลองแต่ละใบ: ชื่อเสียง, ปุ่มปรับ VOL/PAN/TUNE/DECAY, ปุ่มโหลด และรับไฟล์ที่ลากมาวาง
class PadStrip : public juce::Component,
                 public juce::FileDragAndDropTarget
{
public:
    PadStrip (LuxDrumProcessor&, int padIndex);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override;

    void refreshSampleName();
    bool loadFile (const juce::File&);

    float glow = 0.0f;
    bool selected = false;
    std::function<void (int)> onSelect;
    std::function<void (int, bool ok, const juce::String& msg)> onSampleLoaded;

private:
    LuxDrumProcessor& proc;
    const int pad;
    juce::String sampleName;
    bool isDefault = true, dragOver = false;

    juce::Slider vol, pan, tune, decay;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> aVol, aPan, aTune, aDecay;
    juce::TextButton loadBtn { "LOAD" }, resetBtn { "X" };
    std::unique_ptr<juce::FileChooser> chooser;

    juce::Rectangle<int> knobArea;
};
