# LuxDrum — ปลั๊กอินกลองชุดหรู (VST3 + Standalone)

![preview](docs/preview.png)

กลองชุดแบบ 4 ทอม: Kick, Snare, Hi-Hat ปิด/เปิด, Tom 1–4, Crash และ Ride
มีเสียงในตัวให้เล่นได้ทันที และ**ลากไฟล์เสียงของคุณมาวางบนกลองแต่ละใบ หรือแท็กด้านล่างได้เลย**

## วิธีใช้
| ทำอะไร | วิธี |
|---|---|
| ตีกลอง | คลิกบนภาพกลอง (ตีตรงกลางดังกว่าตีขอบ) หรือคลิกที่แท็ก |
| ไฮแฮท | คลิกครึ่งซ้าย = ปิด, ครึ่งขวา = เปิด (หรือกด Shift / คลิกขวา = เปิด) |
| คีย์บอร์ดคอม | `A` Kick · `S` Snare · `D` HH ปิด · `F` HH เปิด · `G H J K` Tom 1–4 · `L` Crash · `;` Ride (กด Shift = ตีเบา) |
| เปลี่ยนเสียง | **ลากไฟล์ .wav / .aif / .flac / .mp3 / .ogg** มาวางบนกลองในภาพ หรือบนแท็ก, หรือกดปุ่ม `LOAD` |
| กลับเป็นเสียงเดิม | ปุ่ม `X` ในแท็ก |
| ปรับเสียง | VOL (dB) · PAN · TUNE (±12 คีย์) · DECAY (สุด = เล่นไฟล์เต็ม) — ดับเบิลคลิกปุ่มเพื่อรีเซ็ต |

- ตีไฮแฮทปิดจะตัดเสียงไฮแฮทเปิดอัตโนมัติ (choke) เหมือนกลองจริง
- โปรเจกต์ใน DAW จะจำไฟล์เสียงและค่าที่ปรับไว้ (เก็บเป็นที่อยู่ไฟล์ — ถ้าย้ายไฟล์ จะกลับเป็นเสียงในตัว)
- ไฟล์เสียงยาวสุด 30 วินาทีต่อกลอง, รองรับทุก sample rate (ปรับให้อัตโนมัติ)

## โน้ต MIDI (มาตรฐาน General MIDI)
Kick 36 (35) · Snare 38 (37, 40) · HH ปิด 42 (44 เหยียบ) · HH เปิด 46 · Tom1 48 (50) · Tom2 45 (47) · Tom3 43 · Tom4 41 · Crash 49 (52, 55, 57) · Ride 51 (53, 59)
ใช้กับ MIDI drum map ของ Cubase/Nuendo, EZdrummer groove หรือ e-drum ส่วนใหญ่ได้ทันที

## การ Build

### วิธีง่ายสุด: ให้ GitHub build ให้
> ถ้าเคยสร้างไฟล์ workflow อื่นไว้ (เช่น `.github/workflows/build-windows.yml`) ให้ลบทิ้ง เหลือแค่ `build.yml` ของโปรเจกต์นี้
1. สร้าง repo ใหม่บน GitHub แล้วอัปโหลดทั้งโฟลเดอร์นี้ (รวม `.github/`)
2. ไปที่แท็บ **Actions** → รอ “Build LuxDrum” เสร็จ (~10–15 นาที)
3. ดาวน์โหลด **LuxDrum-Windows** (มี `LuxDrum.vst3` + `LuxDrum.exe`) หรือ **LuxDrum-macOS**

### Build เองบน Windows
ต้องมี Visual Studio รุ่นใดก็ได้ (2022 / 2026) ติดตั้ง “Desktop development with C++”, CMake 3.22+, Git
```bat
cmake -B build -A x64
cmake --build build --config Release
```
(ไม่ระบุ `-G` เพื่อให้ CMake เลือก Visual Studio ที่มีในเครื่องเอง)
ผลลัพธ์:
- `build\LuxDrum_artefacts\Release\VST3\LuxDrum.vst3` → คัดลอกไปที่ `C:\Program Files\Common Files\VST3\`
- `build\LuxDrum_artefacts\Release\Standalone\LuxDrum.exe` → เปิดใช้ได้เลย (ตั้งค่าการ์ดเสียง/MIDI ที่ปุ่ม Options มุมบนซ้าย)

### macOS
```bash
cmake -B build -G Xcode && cmake --build build --config Release
```

## ทดสอบอัตโนมัติ
GitHub จะรันชุดทดสอบให้ทุกครั้ง (งาน `tests`): เสียงทุกกลองที่ 44.1/48/96 kHz, การโหลดไฟล์ mono/stereo,
ไฟล์เสีย/ไม่มีไฟล์, hi-hat choke, save/load โปรเจกต์ และเปิดหน้าจอ — พร้อมแนบภาพหน้าจอจริงให้ดาวน์โหลด
```bash
cmake -B build -DLUXDRUM_BUILD_TESTS=ON && cmake --build build --target LuxDrumTests
```

## ปรับแต่งภาพกลอง
ภาพกลองสร้างจาก `tools/gen_kit.py` → ได้ `Resources/kit.svg` และพิกัดจุดคลิก `Source/KitLayout.h`
แก้สี/ขนาด/ตำแหน่งในสคริปต์ แล้วรัน `python3 tools/gen_kit.py` ก่อน build ใหม่

## โครงสร้าง
```
Source/PluginProcessor.*  เอนจินเสียง (sampler 48 voices, choke, MIDI, save/load)
Source/DefaultKit.cpp     เสียงกลองในตัว (สังเคราะห์)
Source/DrumKitView.*      ภาพกลอง + คลิกตี + ลากไฟล์วาง
Source/PadStrip.*         แท็กของกลองแต่ละใบ
Source/PluginEditor.*     หน้าต่างหลัก
Source/LuxLookAndFeel.h   ธีมดำ-ทอง
Tests/TestMain.cpp        ชุดทดสอบอัตโนมัติ
```
