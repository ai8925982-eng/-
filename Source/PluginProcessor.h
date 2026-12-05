#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>

enum PadId { Kick, Snare, HHClosed, HHOpen, Tom1, Tom2, Tom3, Tom4, Crash, Ride, NumPads };

struct PadInfo { const char* name; const char* shortName; int note; char key; };
extern const PadInfo padInfo[NumPads];

//==============================================================================
// ข้อมูลเสียงของแต่ละกลอง (โหลดจากไฟล์ หรือเสียงเริ่มต้นที่สังเคราะห์ไว้)
struct Sample
{
    juce::AudioBuffer<float> buffer;   // stereo เสมอ
    double sampleRate = 48000.0;
    juce::String displayName;
    juce::File file;                    // ว่าง = เสียงเริ่มต้น
};
using SamplePtr = std::shared_ptr<const Sample>;

//==============================================================================
class LuxDrumProcessor : public juce::AudioProcessor
{
public:
    LuxDrumProcessor();
    ~LuxDrumProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "LuxDrum"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==========================================================================
    // เรียกจากหน้าจอ (message thread)
    bool loadSampleFile (int pad, const juce::File& file);   // true = สำเร็จ
    void resetToDefault (int pad);
    void triggerFromUI (int pad, float velocity);
    SamplePtr getSample (int pad) const;
    static bool isSupportedAudioFile (const juce::File& f);

    // ตัวนับการตี (ใช้ทำไฟกระพริบบนหน้าจอ ทั้งจาก MIDI และการคลิก)
    std::array<std::atomic<uint32_t>, NumPads> hitCounter {};
    std::array<std::atomic<float>, NumPads> lastVelocity {};

    juce::AudioProcessorValueTreeState apvts;
    juce::AudioFormatManager formatManager;

    static juce::String pid (int pad, const char* what) { return "p" + juce::String (pad) + "_" + what; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void setSample (int pad, SamplePtr s);
    void startVoice (int pad, float velocity);
    static int noteToPad (int note);

    struct Voice
    {
        SamplePtr sample;
        int pad = -1;
        double pos = 0.0, inc = 1.0;
        float gainL = 0.0f, gainR = 0.0f;
        float env = 1.0f, envMul = 1.0f;
        float fade = 1.0f, fadeMul = 1.0f;   // ใช้ตอนตัดเสียง (choke / voice steal)
        bool active = false;
        uint64_t age = 0;
    };
    static constexpr int maxVoices = 48;
    std::array<Voice, maxVoices> voices;
    uint64_t voiceCounter = 0;

    std::array<SamplePtr, NumPads> samples;
    juce::SpinLock sampleLock;
    std::vector<SamplePtr> retired;   // เก็บไว้ลบบน message thread

    juce::MidiMessageCollector uiMidi;
    double currentRate = 48000.0;

    struct PadParams { std::atomic<float>* vol; std::atomic<float>* pan; std::atomic<float>* tune; std::atomic<float>* decay; };
    std::array<PadParams, NumPads> pp {};
    std::atomic<float>* masterParam = nullptr;
    juce::SmoothedValue<float> masterGain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LuxDrumProcessor)
};

// เสียงกลองเริ่มต้นที่สังเคราะห์ขึ้น (ให้เล่นได้ทันทีแม้ยังไม่ใส่ไฟล์)
namespace DefaultKit { SamplePtr make (int pad); }
