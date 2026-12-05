// เสียงกลองเริ่มต้นแบบสังเคราะห์ — เพื่อให้ปลั๊กอินมีเสียงทันทีตั้งแต่เปิดครั้งแรก
// ลากไฟล์ .wav ของคุณมาวางบนกลองหรือแท็กเพื่อแทนที่เสียงเหล่านี้
#include "PluginProcessor.h"

namespace
{
    constexpr double SR = 48000.0;
    constexpr float twoPi = juce::MathConstants<float>::twoPi;

    struct Noise
    {
        juce::uint32 seed = 0x12345678u;
        float next() { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) / 8388608.0f - 1.0f; }
    };

    // ตัวกรองสองขั้วแบบง่าย (SVF) ใช้ตัด/เน้นย่านความถี่ของ noise
    struct SVF
    {
        float g, k, ic1 = 0, ic2 = 0;
        SVF (float freq, float q) : g (std::tan (juce::MathConstants<float>::pi * freq / (float) SR)), k (1.0f / q) {}
        void tick (float x, float& lp, float& bp, float& hp)
        {
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float v3 = x - ic2;
            const float v1 = a1 * ic1 + g * a1 * v3;
            const float v2 = ic2 + g * v1;
            ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
            lp = v2; bp = v1; hp = x - k * v1 - v2;
        }
    };

    SamplePtr finish (std::vector<float>& d, const char* name)
    {
        float peak = 0.0001f;
        for (auto x : d) peak = std::max (peak, std::abs (x));
        auto s = std::make_shared<Sample>();
        s->buffer.setSize (2, (int) d.size());
        for (int i = 0; i < (int) d.size(); ++i)
        {
            const float v = std::tanh (d[(size_t) i] / peak * 1.1f) * 0.85f;
            s->buffer.setSample (0, i, v);
            s->buffer.setSample (1, i, v);
        }
        s->sampleRate = SR;
        s->displayName = juce::String ("Lux ") + name;
        return s;
    }

    SamplePtr kick()
    {
        std::vector<float> d ((size_t) (SR * 0.9));
        float ph = 0; Noise n; SVF f (3000, 0.7f);
        for (size_t i = 0; i < d.size(); ++i)
        {
            const float t = (float) i / (float) SR;
            const float freq = 48.0f + 130.0f * std::exp (-t * 28.0f);
            ph += twoPi * freq / (float) SR;
            float lp, bp, hp; f.tick (n.next(), lp, bp, hp);
            d[i] = std::sin (ph) * std::exp (-t * 5.5f) + bp * 0.6f * std::exp (-t * 120.0f);
        }
        return finish (d, "Kick");
    }

    SamplePtr snare()
    {
        std::vector<float> d ((size_t) (SR * 0.6));
        float ph1 = 0, ph2 = 0; Noise n; SVF f (5200, 0.6f);
        for (size_t i = 0; i < d.size(); ++i)
        {
            const float t = (float) i / (float) SR;
            ph1 += twoPi * (185.0f + 40.0f * std::exp (-t * 40.0f)) / (float) SR;
            ph2 += twoPi * 330.0f / (float) SR;
            float lp, bp, hp; f.tick (n.next(), lp, bp, hp);
            d[i] = (std::sin (ph1) * 0.7f + std::sin (ph2) * 0.3f) * std::exp (-t * 22.0f)
                 + (bp * 1.4f + hp * 0.4f) * std::exp (-t * 11.0f);
        }
        return finish (d, "Snare");
    }

    SamplePtr metal (double len, float decay, float hpFreq, const char* name, float bell = 0.0f)
    {
        // เสียงฉาบ: คลื่นสี่เหลี่ยม 6 ความถี่ (แบบ 808) + noise ผ่าน high-pass
        static const float ratios[] = { 1.0f, 1.4471f, 1.617f, 1.9265f, 2.5028f, 2.6637f };
        std::vector<float> d ((size_t) (SR * len));
        float ph[6] = {}; Noise n; SVF f (hpFreq, 0.8f), f2 (hpFreq * 1.3f, 0.7f);
        float bph = 0;
        for (size_t i = 0; i < d.size(); ++i)
        {
            const float t = (float) i / (float) SR;
            float sq = 0;
            for (int k = 0; k < 6; ++k)
            {
                ph[k] += 317.0f * ratios[k] / (float) SR;
                if (ph[k] >= 1.0f) ph[k] -= 1.0f;
                sq += ph[k] < 0.5f ? 1.0f : -1.0f;
            }
            float lp, bp, hp, lp2, bp2, hp2;
            f.tick (sq * 0.15f + n.next() * 0.6f, lp, bp, hp);
            f2.tick (hp, lp2, bp2, hp2);
            const float atk = std::min (1.0f, t * 2000.0f);
            bph += twoPi * 620.0f / (float) SR;
            d[i] = atk * (hp2 * std::exp (-t * decay)
                 + bell * (std::sin (bph) + 0.5f * std::sin (bph * 2.76f)) * std::exp (-t * decay * 0.6f));
        }
        return finish (d, name);
    }

    SamplePtr tom (float f0, const char* name)
    {
        std::vector<float> d ((size_t) (SR * 1.2));
        float ph = 0, ph2 = 0; Noise n; SVF f (2000, 0.8f);
        for (size_t i = 0; i < d.size(); ++i)
        {
            const float t = (float) i / (float) SR;
            const float fr = f0 * (1.0f + 0.6f * std::exp (-t * 18.0f));
            ph += twoPi * fr / (float) SR;
            ph2 += twoPi * fr * 1.5f / (float) SR;
            float lp, bp, hp; f.tick (n.next(), lp, bp, hp);
            d[i] = (std::sin (ph) + 0.25f * std::sin (ph2)) * std::exp (-t * 4.5f)
                 + bp * 0.35f * std::exp (-t * 60.0f);
        }
        return finish (d, name);
    }
}

SamplePtr DefaultKit::make (int pad)
{
    switch (pad)
    {
        case Kick:     return kick();
        case Snare:    return snare();
        case HHClosed: return metal (0.25, 38.0f, 7500.0f, "HH Closed");
        case HHOpen:   return metal (1.2, 3.2f, 7000.0f, "HH Open");
        case Tom1:     return tom (210.0f, "Tom 1");
        case Tom2:     return tom (165.0f, "Tom 2");
        case Tom3:     return tom (118.0f, "Tom 3");
        case Tom4:     return tom (88.0f,  "Tom 4");
        case Crash:    return metal (2.8, 1.5f, 4500.0f, "Crash");
        case Ride:     return metal (3.0, 1.1f, 5200.0f, "Ride", 0.12f);
        default:       return nullptr;
    }
}
