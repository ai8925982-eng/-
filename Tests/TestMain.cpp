// ชุดทดสอบอัตโนมัติ: เสียงทุกกลอง, ไฟล์ที่ลากมาวาง, choke, save/load, และหน้าจอ
// build:  cmake -B build -DLUXDRUM_BUILD_TESTS=ON && cmake --build build --target LuxDrumTests
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

static int failures = 0;
#define CHECK(cond, msg) do { if (cond) std::cout << "  PASS  " << msg << "\n"; \
                              else { std::cout << "  FAIL  " << msg << "\n"; ++failures; } } while (0)

static float renderPeak (LuxDrumProcessor& p, int note, float seconds, double sr = 48000.0, bool* finite = nullptr)
{
    const int block = 512;
    juce::AudioBuffer<float> buf (2, block);
    float peak = 0.0f; bool ok = true;
    for (int done = 0; done < (int) (seconds * sr); done += block)
    {
        juce::MidiBuffer midi;
        if (done == 0 && note > 0) midi.addEvent (juce::MidiMessage::noteOn (10, note, (juce::uint8) 120), 17);
        p.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < block; ++i)
            {
                const float v = buf.getSample (c, i);
                if (! std::isfinite (v)) ok = false;
                peak = std::max (peak, std::abs (v));
            }
    }
    if (finite) *finite = ok;
    return peak;
}

static juce::File writeTestWav (const juce::File& f, int channels, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (f);
    auto w = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (sr)
                                                                           .withNumChannels (channels)
                                                                           .withBitsPerSample (24));
    juce::AudioBuffer<float> b (channels, (int) sr / 2);
    for (int i = 0; i < b.getNumSamples(); ++i)
        for (int c = 0; c < channels; ++c)
            b.setSample (c, i, 0.5f * std::sin (6.2831853f * 440.0f * (float) i / (float) sr) * std::exp (-(float) i / (float) sr * 6.0f));
    w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    return f;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir = argc > 1 ? juce::File (argv[1]) : juce::File::getCurrentWorkingDirectory();

    std::cout << "== Audio engine ==\n";
    for (double sr : { 44100.0, 48000.0, 96000.0 })
    {
        LuxDrumProcessor p;
        p.setPlayConfigDetails (0, 2, sr, 512);
        p.prepareToPlay (sr, 512);
        const int notes[] = { 36, 38, 42, 46, 48, 45, 43, 41, 49, 51, 44, 35, 57, 59 };
        for (int n : notes)
        {
            bool finite = true;
            const float pk = renderPeak (p, n, 0.4f, sr, &finite);
            CHECK (pk > 0.05f && pk < 2.0f && finite,
                   "sr " << sr << " note " << n << " plays (peak " << pk << ")");
            renderPeak (p, 0, 4.0f, sr);   // ปล่อยให้เสียงหมด
        }
        CHECK (renderPeak (p, 0, 0.5f, sr) < 1.0e-4f, "sr " << sr << " silence after notes ring out");
        CHECK (renderPeak (p, 60, 0.3f, sr) < 1.0e-4f, "sr " << sr << " unmapped note is silent");
    }

    std::cout << "== Hi-hat choke ==\n";
    {
        LuxDrumProcessor p;
        p.setPlayConfigDetails (0, 2, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        renderPeak (p, 46, 0.05f);                   // เปิด
        juce::MidiBuffer m; juce::AudioBuffer<float> b (2, 512);
        m.addEvent (juce::MidiMessage::noteOn (10, 42, (juce::uint8) 1), 0);  // ปิด (เบามาก)
        p.processBlock (b, m);
        const float after = renderPeak (p, 0, 0.3f);
        CHECK (after < 0.05f, "closed hat chokes open hat (tail " << after << ")");
    }

    std::cout << "== Dropped / loaded files ==\n";
    const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("luxdrum_test");
    tmp.createDirectory();
    {
        LuxDrumProcessor p;
        p.setPlayConfigDetails (0, 2, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        auto mono = writeTestWav (tmp.getChildFile ("mono_44k.wav"), 1, 44100.0);
        auto st   = writeTestWav (tmp.getChildFile ("stereo_96k.wav"), 2, 96000.0);
        CHECK (p.loadSampleFile (Snare, mono), "load mono 44.1k wav to Snare");
        CHECK (p.loadSampleFile (Tom4, st), "load stereo 96k wav to Tom 4");
        CHECK (p.getSample (Snare)->displayName == "mono_44k", "sample name shown");
        CHECK (! p.loadSampleFile (Kick, tmp.getChildFile ("missing.wav")), "missing file rejected safely");
        auto bogus = tmp.getChildFile ("bogus.wav"); bogus.replaceWithText ("not audio");
        CHECK (! p.loadSampleFile (Kick, bogus), "corrupt file rejected safely");
        CHECK (p.getSample (Kick)->file == juce::File(), "kick still has built-in sound");
        CHECK (renderPeak (p, 38, 0.3f) > 0.1f, "loaded snare plays");
        CHECK (renderPeak (p, 41, 0.3f) > 0.1f, "loaded tom 4 plays");
        CHECK (LuxDrumProcessor::isSupportedAudioFile (juce::File ("/x/a.WAV")), ".WAV (uppercase) accepted");

        std::cout << "== Save / restore ==\n";
        p.apvts.getParameter (LuxDrumProcessor::pid (Tom2, "tune"))->setValueNotifyingHost (0.75f);
        juce::MemoryBlock state;
        p.getStateInformation (state);
        LuxDrumProcessor q;
        q.setStateInformation (state.getData(), (int) state.getSize());
        CHECK (q.getSample (Snare)->file == mono, "snare file restored");
        CHECK (q.getSample (Tom4)->file == st, "tom 4 file restored");
        CHECK (q.getSample (Kick)->file == juce::File(), "kick stays built-in");
        CHECK (std::abs (q.apvts.getRawParameterValue (LuxDrumProcessor::pid (Tom2, "tune"))->load() - 6.0f) < 0.05f, "tom 2 tune restored");
        q.setStateInformation ("garbage", 7);
        CHECK (true, "garbage state ignored without crash");
    }

    std::cout << "== Editor ==\n";
    {
        LuxDrumProcessor p;
        p.setPlayConfigDetails (0, 2, 48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        CHECK (ed != nullptr && ed->getWidth() == 1200 && ed->getHeight() == 860, "editor opens at 1200x860");
        p.triggerFromUI (Tom3, 1.0f);
        juce::Thread::sleep (20);
        renderPeak (p, 0, 0.05f);
        CHECK (p.hitCounter[Tom3].load() == 1, "click on drum triggers audio");
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat png;
        auto shot = outDir.getChildFile ("editor_snapshot.png");
        shot.deleteFile();
        juce::FileOutputStream os (shot);
        CHECK (png.writeImageToStream (img, os), "editor snapshot written: " << shot.getFullPathName());
        ed->setSize (1600, 1100);
        CHECK (ed->getWidth() == 1600, "editor resizes");
    }
    tmp.deleteRecursively();

    std::cout << (failures == 0 ? "\nALL TESTS PASSED\n" : "\nTESTS FAILED: ") << (failures ? juce::String (failures) : juce::String()) << "\n";
    return failures == 0 ? 0 : 1;
}
