#pragma once
#include "PluginProcessor.h"

// ภาพกลองชุด: คลิกเพื่อตี, ลากไฟล์เสียงมาวางบนกลองใบไหนก็ได้เพื่อเปลี่ยนเสียง
class DrumKitView : public juce::Component,
                    public juce::FileDragAndDropTarget
{
public:
    explicit DrumKitView (LuxDrumProcessor&);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int x, int y) override { fileDragMove ({}, x, y); }
    void fileDragMove (const juce::StringArray&, int x, int y) override;
    void fileDragExit (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

    std::array<float, NumPads> glow {};
    int selectedPad = 0;
    std::function<void (int)> onPadSelected;
    std::function<void (int, bool ok, const juce::String& msg)> onSampleDropped;

private:
    juce::AffineTransform kitToScreen() const;
    int padAt (juce::Point<float> screenPos) const;
    juce::Rectangle<float> headRect (int pad) const;   // พิกัดบนหน้าจอ
    juce::Rectangle<float> hitRect (int pad) const;

    LuxDrumProcessor& proc;
    std::unique_ptr<juce::Drawable> kit;
    int hoverPad = -1, dropPad = -1;
};
