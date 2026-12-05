// ไฟล์นี้สร้างอัตโนมัติโดย tools/gen_kit.py — อย่าแก้ด้วยมือ
#pragma once
namespace KitLayout
{
    constexpr float width = 1200.0f, height = 620.0f;
    struct Region { bool ellipse; float x, y, w, h; float hx, hy, hw, hh; };
    // ลำดับตรงกับ PadId ใน PluginProcessor.h (HH Open ใช้พื้นที่เดียวกับ HH Closed)
    constexpr Region regions[] = {
        { true, 445.0f, 263.0f, 310.0f, 310.0f, 445.0f, 263.0f, 310.0f, 310.0f },  // Kick
        { false, 270.0f, 342.2f, 160.0f, 103.8f, 274.0f, 346.2f, 152.0f, 51.7f },  // Snare
        { true, 69.0f, 256.0f, 212.0f, 68.0f, 77.0f, 275.0f, 196.0f, 30.0f },  // HH Closed
        { true, 69.0f, 256.0f, 212.0f, 68.0f, 77.0f, 275.0f, 196.0f, 30.0f },  // HH Open
        { false, 437.0f, 174.2f, 136.0f, 117.8f, 441.0f, 178.2f, 128.0f, 43.5f },  // Tom 1
        { false, 620.0f, 166.9f, 150.0f, 132.1f, 624.0f, 170.9f, 142.0f, 48.3f },  // Tom 2
        { false, 793.5f, 302.9f, 173.0f, 196.1f, 797.5f, 306.9f, 165.0f, 56.1f },  // Tom 3
        { false, 968.5f, 314.6f, 193.0f, 217.4f, 972.5f, 318.6f, 185.0f, 62.9f },  // Tom 4
        { true, 199.0f, 96.6f, 262.0f, 96.8f, 205.0f, 123.0f, 250.0f, 44.0f },  // Crash
        { true, 864.0f, 162.2f, 292.0f, 105.6f, 870.0f, 191.0f, 280.0f, 48.0f },  // Ride
    };
}
