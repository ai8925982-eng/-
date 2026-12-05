#include "PluginProcessor.h"
#include "PluginEditor.h"

const PadInfo padInfo[NumPads] = {
    { "Kick",      "KICK",  36, 'A' },
    { "Snare",     "SNARE", 38, 'S' },
    { "Hi-Hat Closed", "HH CL", 42, 'D' },
    { "Hi-Hat Open",   "HH OP", 46, 'F' },
    { "Tom 1",     "TOM 1", 48, 'G' },
    { "Tom 2",     "TOM 2", 45, 'H' },
    { "Tom 3",     "TOM 3", 43, 'J' },
    { "Tom 4",     "TOM 4", 41, 'K' },
    { "Crash",     "CRASH", 49, 'L' },
    { "Ride",      "RIDE",  51, ';' },
};

//==============================================================================
LuxDrumProcessor::LuxDrumProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LuxDrum", createLayout())
{
    formatManager.registerBasicFormats();   // WAV, AIFF, FLAC, Ogg, MP3 (Windows: + WMA/MP3 ผ่าน Media Foundation)

    for (int i = 0; i < NumPads; ++i)
    {
        pp[(size_t) i] = { apvts.getRawParameterValue (pid (i, "vol")),
                           apvts.getRawParameterValue (pid (i, "pan")),
                           apvts.getRawParameterValue (pid (i, "tune")),
                           apvts.getRawParameterValue (pid (i, "decay")) };
        samples[(size_t) i] = DefaultKit::make (i);
        lastVelocity[(size_t) i] = 0.0f;
    }
    masterParam = apvts.getRawParameterValue ("master");
    uiMidi.reset (48000.0);
}

juce::AudioProcessorValueTreeState::ParameterLayout LuxDrumProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "master", 1 }, "Master",
                NormalisableRange<float> (-40.0f, 6.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("dB")));

    for (int i = 0; i < NumPads; ++i)
    {
        const String n (padInfo[i].name);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (i, "vol"), 1 }, n + " Volume",
                    NormalisableRange<float> (-40.0f, 6.0f, 0.1f), 0.0f, AudioParameterFloatAttributes().withLabel ("dB")));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (i, "pan"), 1 }, n + " Pan",
                    NormalisableRange<float> (-1.0f, 1.0f, 0.01f), 0.0f));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (i, "tune"), 1 }, n + " Tune",
                    NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f, AudioParameterFloatAttributes().withLabel ("st")));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { pid (i, "decay"), 1 }, n + " Decay",
                    NormalisableRange<float> (0.0f, 1.0f, 0.001f), 1.0f));
    }
    return layout;
}

bool LuxDrumProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void LuxDrumProcessor::prepareToPlay (double sampleRate, int)
{
    currentRate = sampleRate;
    uiMidi.reset (sampleRate);
    masterGain.reset (sampleRate, 0.02);
    masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (masterParam->load()));
    for (auto& v : voices) v.active = false;
}

//==============================================================================
int LuxDrumProcessor::noteToPad (int note)
{
    switch (note)
    {
        case 35: case 36:          return Kick;
        case 37: case 38: case 40: return Snare;
        case 42: case 44:          return HHClosed;
        case 46:                   return HHOpen;
        case 48: case 50:          return Tom1;
        case 45: case 47:          return Tom2;
        case 43:                   return Tom3;
        case 41:                   return Tom4;
        case 49: case 52: case 55: case 57: return Crash;
        case 51: case 53: case 59: return Ride;
        default:                   return -1;
    }
}

void LuxDrumProcessor::startVoice (int pad, float velocity)
{
    SamplePtr s;
    {
        const juce::SpinLock::ScopedLockType sl (sampleLock);
        s = samples[(size_t) pad];
    }
    if (s == nullptr || s->buffer.getNumSamples() < 2) return;

    // ไฮแฮทเปิดถูกตัดเสียงเมื่อเหยียบ/ตีไฮแฮทปิด
    if (pad == HHClosed)
        for (auto& v : voices)
            if (v.active && v.pad == HHOpen)
                v.fadeMul = std::pow (0.0001f, 1.0f / (float) (0.012 * currentRate));

    // จำกัด 8 เสียงซ้อนต่อกลอง: ค่อยๆ ลดเสียงที่เก่าที่สุด
    int count = 0; Voice* oldestSame = nullptr;
    for (auto& v : voices)
        if (v.active && v.pad == pad && v.fadeMul >= 1.0f)
        {
            ++count;
            if (oldestSame == nullptr || v.age < oldestSame->age) oldestSame = &v;
        }
    if (count >= 8 && oldestSame != nullptr)
        oldestSame->fadeMul = std::pow (0.0001f, 1.0f / (float) (0.006 * currentRate));

    Voice* slot = nullptr;
    for (auto& v : voices) if (! v.active) { slot = &v; break; }
    if (slot == nullptr)
    {
        slot = &voices[0];
        for (auto& v : voices) if (v.age < slot->age) slot = &v;
    }

    const auto& p = pp[(size_t) pad];
    const float gain = juce::Decibels::decibelsToGain (p.vol->load(), -40.0f) * velocity;
    const float pan  = p.pan->load();
    const float angle = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
    const float decay = p.decay->load();

    slot->sample = std::move (s);
    slot->pad = pad;
    slot->pos = 0.0;
    slot->inc = slot->sample->sampleRate / currentRate * std::pow (2.0, p.tune->load() / 12.0);
    slot->gainL = gain * std::cos (angle) * juce::MathConstants<float>::sqrt2;
    slot->gainR = gain * std::sin (angle) * juce::MathConstants<float>::sqrt2;
    slot->env = 1.0f;
    if (decay >= 0.999f) slot->envMul = 1.0f;
    else
    {
        const double t60 = 0.03 * std::pow (4.0 / 0.03, (double) decay);   // 30 ms .. 4 s
        slot->envMul = (float) std::pow (0.001, 1.0 / (t60 * currentRate));
    }
    slot->fade = 1.0f; slot->fadeMul = 1.0f;
    slot->active = true;
    slot->age = ++voiceCounter;

    lastVelocity[(size_t) pad].store (velocity);
    hitCounter[(size_t) pad].fetch_add (1);
}

void LuxDrumProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    uiMidi.removeNextBlockOfMessages (midi, numSamples);   // การตีจากหน้าจอ/คีย์บอร์ด
    masterGain.setTargetValue (juce::Decibels::decibelsToGain (masterParam->load(), -40.0f));

    auto* outL = buffer.getWritePointer (0);
    auto* outR = buffer.getWritePointer (1);

    auto render = [&] (int start, int end)
    {
        for (auto& v : voices)
        {
            if (! v.active) continue;
            const auto& b = v.sample->buffer;
            const int len = b.getNumSamples();
            const float* sL = b.getReadPointer (0);
            const float* sR = b.getReadPointer (1);
            for (int i = start; i < end; ++i)
            {
                const int idx = (int) v.pos;
                if (idx + 1 >= len || v.env < 0.0001f || v.fade < 0.0001f) { v.active = false; break; }
                const float frac = (float) (v.pos - idx);
                const float a = v.env * v.fade;
                outL[i] += (sL[idx] + frac * (sL[idx + 1] - sL[idx])) * a * v.gainL;
                outR[i] += (sR[idx] + frac * (sR[idx + 1] - sR[idx])) * a * v.gainR;
                v.pos += v.inc;
                v.env *= v.envMul;
                v.fade *= v.fadeMul;
            }
        }
    };

    int pos = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int t = juce::jlimit (0, numSamples, meta.samplePosition);
        if (t > pos) { render (pos, t); pos = t; }
        if (msg.isNoteOn())
        {
            const int pad = noteToPad (msg.getNoteNumber());
            if (pad >= 0) startVoice (pad, msg.getFloatVelocity());
        }
    }
    if (pos < numSamples) render (pos, numSamples);

    for (int i = 0; i < numSamples; ++i)
    {
        const float g = masterGain.getNextValue();
        outL[i] *= g; outR[i] *= g;
    }
    midi.clear();
}

//==============================================================================
bool LuxDrumProcessor::isSupportedAudioFile (const juce::File& f)
{
    return f.hasFileExtension ("wav;wave;aif;aiff;flac;ogg;mp3");
}

bool LuxDrumProcessor::loadSampleFile (int pad, const juce::File& file)
{
    if (pad < 0 || pad >= NumPads || ! file.existsAsFile()) return false;
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples < 2) return false;

    const int maxLen = (int) juce::jmin<juce::int64> (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 30.0));
    auto s = std::make_shared<Sample>();
    s->buffer.setSize (2, maxLen);
    reader->read (&s->buffer, 0, maxLen, 0, true, true);
    if (reader->numChannels == 1)
        s->buffer.copyFrom (1, 0, s->buffer, 0, 0, maxLen);
    s->sampleRate = reader->sampleRate;
    s->displayName = file.getFileNameWithoutExtension();
    s->file = file;
    setSample (pad, s);
    return true;
}

void LuxDrumProcessor::resetToDefault (int pad)
{
    if (pad >= 0 && pad < NumPads) setSample (pad, DefaultKit::make (pad));
}

void LuxDrumProcessor::setSample (int pad, SamplePtr s)
{
    SamplePtr old;
    {
        const juce::SpinLock::ScopedLockType sl (sampleLock);
        old = samples[(size_t) pad];
        samples[(size_t) pad] = std::move (s);
    }
    // ไม่ปล่อยหน่วยความจำบน audio thread: เก็บของเก่าไว้จนไม่มีเสียงใดใช้
    retired.erase (std::remove_if (retired.begin(), retired.end(),
                                   [] (const SamplePtr& p) { return p.use_count() <= 1; }), retired.end());
    if (old != nullptr) retired.push_back (std::move (old));
}

SamplePtr LuxDrumProcessor::getSample (int pad) const
{
    const juce::SpinLock::ScopedLockType sl (sampleLock);
    return samples[(size_t) pad];
}

void LuxDrumProcessor::triggerFromUI (int pad, float velocity)
{
    auto m = juce::MidiMessage::noteOn (10, padInfo[pad].note, juce::jlimit (0.05f, 1.0f, velocity));
    m.setTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001);
    uiMidi.addMessageToQueue (m);
}

//==============================================================================
void LuxDrumProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    auto xml = state.createXml();
    auto* smp = xml->createNewChildElement ("Samples");
    for (int i = 0; i < NumPads; ++i)
        if (auto s = getSample (i); s != nullptr && s->file != juce::File())
            smp->setAttribute ("pad" + juce::String (i), s->file.getFullPathName());
    copyXmlToBinary (*xml, dest);
}

void LuxDrumProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr) return;

    juce::StringArray paths;
    for (int i = 0; i < NumPads; ++i) paths.add ({});
    if (auto* smp = xml->getChildByName ("Samples"))
    {
        for (int i = 0; i < NumPads; ++i) paths.set (i, smp->getStringAttribute ("pad" + juce::String (i)));
        xml->removeChildElement (smp, true);
    }
    if (xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));

    for (int i = 0; i < NumPads; ++i)
    {
        const juce::File f (paths[i].isNotEmpty() && juce::File::isAbsolutePath (paths[i]) ? juce::File (paths[i]) : juce::File());
        if (f == juce::File() || ! loadSampleFile (i, f))
            resetToDefault (i);
    }
}

juce::AudioProcessorEditor* LuxDrumProcessor::createEditor() { return new LuxDrumEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LuxDrumProcessor(); }
