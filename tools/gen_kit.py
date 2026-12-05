#!/usr/bin/env python3
"""สร้างภาพชุดกลอง Resources/kit.svg และไฟล์พิกัดจุดตี Source/KitLayout.h
รัน:  python3 tools/gen_kit.py   (จากโฟลเดอร์โปรเจกต์)
ภาพ SVG ใช้เฉพาะฟีเจอร์ที่ JUCE อ่านได้ (path/ellipse/rect/gradient/opacity)"""
import math, os

W, H = 1200, 620
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
out = []
regions = {}   # name -> (shape, x, y, w, h, headx, heady, headw, headh)

def f(v): return f"{v:.1f}"

# JUCE อ่าน radialGradient แบบ objectBoundingBox ไม่ถูก จึงสร้างแบบพิกัดจริงแยกต่อชิ้น
extra_defs = []
STOPS = {
    "head": [(0, "#fbf8f0"), (0.7, "#e2dccd"), (1, "#b9b09c")],
    "kickHead": [(0, "#4a1119"), (0.6, "#1c070b"), (1, "#050203")],
    "cym": [(0, "#fff6d2"), (0.18, "#f0cf6e"), (0.55, "#c0902d"), (0.9, "#7a5716"), (1, "#4b350c")],
    "rug": [(0, "#3a1418"), (0.7, "#1e0a0d"), (1, "#0b0405\" stop-opacity=\"0")],
}
def radial(kind, cx, cy, r):
    gid = f"{kind}{len(extra_defs)}"
    st = "".join(f'<stop offset="{o}" stop-color="{c}"/>' for o, c in STOPS[kind])
    extra_defs.append(f' <radialGradient id="{gid}" gradientUnits="userSpaceOnUse" cx="{f(cx)}" cy="{f(cy)}" r="{f(r)}" fx="{f(cx)}" fy="{f(cy)}">{st}</radialGradient>')
    return f"url(#{gid})"

DEFS = """
<defs>
 <linearGradient id="shell" x1="0" y1="0" x2="1" y2="0">
  <stop offset="0" stop-color="#0a0304"/><stop offset="0.16" stop-color="#2a0a0e"/>
  <stop offset="0.34" stop-color="#8a2330"/><stop offset="0.42" stop-color="#5a141c"/>
  <stop offset="0.7" stop-color="#2a0a0d"/><stop offset="1" stop-color="#070203"/>
 </linearGradient>
 <linearGradient id="steel" x1="0" y1="0" x2="1" y2="0">
  <stop offset="0" stop-color="#2f3237"/><stop offset="0.3" stop-color="#e4e7eb"/>
  <stop offset="0.45" stop-color="#9aa0a8"/><stop offset="0.75" stop-color="#5b6068"/>
  <stop offset="1" stop-color="#1d1f23"/>
 </linearGradient>
 <linearGradient id="gold" x1="0" y1="0" x2="1" y2="0">
  <stop offset="0" stop-color="#6b4f12"/><stop offset="0.3" stop-color="#ffe9a3"/>
  <stop offset="0.5" stop-color="#d4a63a"/><stop offset="0.8" stop-color="#9a7420"/>
  <stop offset="1" stop-color="#4a360b"/>
 </linearGradient>
 <linearGradient id="goldV" x1="0" y1="0" x2="0" y2="1">
  <stop offset="0" stop-color="#fff1bf"/><stop offset="0.5" stop-color="#d4a63a"/>
  <stop offset="1" stop-color="#6b4f12"/>
 </linearGradient>
 <linearGradient id="chrome" x1="0" y1="0" x2="1" y2="0">
  <stop offset="0" stop-color="#3a3d42"/><stop offset="0.45" stop-color="#f2f4f6"/>
  <stop offset="1" stop-color="#55595f"/>
 </linearGradient>
 <linearGradient id="gloss" x1="0" y1="0" x2="1" y2="0">
  <stop offset="0" stop-color="#ffffff" stop-opacity="0"/>
  <stop offset="0.5" stop-color="#ffffff" stop-opacity="0.35"/>
  <stop offset="1" stop-color="#ffffff" stop-opacity="0"/>
 </linearGradient>
</defs>"""

def line(x1, y1, x2, y2, w=5, fill="url(#chrome)"):
    # เส้นขาตั้งเป็นสี่เหลี่ยมหมุน เพื่อให้ไล่สีโครเมียมได้
    dx, dy = x2 - x1, y2 - y1
    L = math.hypot(dx, dy); nx, ny = -dy / L * w / 2, dx / L * w / 2
    out.append(f'<path d="M{f(x1+nx)},{f(y1+ny)} L{f(x2+nx)},{f(y2+ny)} L{f(x2-nx)},{f(y2-ny)} L{f(x1-nx)},{f(y1-ny)} Z" fill="{fill}"/>')

def tripod(x, ytop, ybot, spread=55):
    line(x, ytop, x, ybot - 40, 6)
    for dx in (-spread, spread * 0.6, spread * 0.15):
        line(x, ybot - 45, x + dx, ybot, 4)

def drum(name, cx, y, w, h, shell="url(#shell)", lugs=6):
    rx = w / 2; ry = w * 0.17
    x0, x1 = cx - rx, cx + rx
    # ขอบล่าง
    out.append(f'<path d="M{f(x0)},{f(y+h-6)} A{f(rx)},{f(ry)} 0 0 0 {f(x1)},{f(y+h-6)}" fill="none" stroke="url(#gold)" stroke-width="7"/>')
    # ตัวถัง
    out.append(f'<path d="M{f(x0)},{f(y)} L{f(x0)},{f(y+h-6)} A{f(rx)},{f(ry)} 0 0 0 {f(x1)},{f(y+h-6)} L{f(x1)},{f(y)} Z" fill="{shell}"/>')
    # แสงสะท้อน
    out.append(f'<rect x="{f(cx-rx*0.62)}" y="{f(y)}" width="{f(rx*0.32)}" height="{f(h-4)}" fill="url(#gloss)"/>')
    # ลักส์ + ก้านเร่งเสียง
    for i in range(lugs):
        th = math.radians(18 + i * (144 / (lugs - 1)))
        lx = cx + rx * math.cos(th); oy = ry * math.sin(th); s = max(0.35, math.sin(th))
        lw = 9 * s
        out.append(f'<rect x="{f(lx-lw/2)}" y="{f(y+h*0.32+oy)}" width="{f(lw)}" height="{f(h*0.3)}" rx="{f(lw/2)}" fill="url(#goldV)"/>')
        out.append(f'<rect x="{f(lx-1.3)}" y="{f(y+oy)}" width="2.6" height="{f(h*0.33)}" fill="#e9c86a"/>')
        out.append(f'<rect x="{f(lx-1.3)}" y="{f(y+h*0.62+oy)}" width="2.6" height="{f(h*0.38-8)}" fill="#e9c86a"/>')
    # ขอบบน + หนังกลอง
    out.append(f'<ellipse cx="{f(cx)}" cy="{f(y)}" rx="{f(rx+3)}" ry="{f(ry+3)}" fill="url(#gold)"/>')
    out.append(f'<ellipse cx="{f(cx)}" cy="{f(y)}" rx="{f(rx-3)}" ry="{f(ry-2.5)}" fill="{radial('head', cx - rx*0.2, y - ry*0.3, rx*1.1)}"/>')
    out.append(f'<ellipse cx="{f(cx)}" cy="{f(y)}" rx="{f(rx*0.28)}" ry="{f(ry*0.28)}" fill="#ffffff" opacity="0.25"/>')
    regions[name] = ("rect", x0 - 4, y - ry - 4, w + 8, h + ry + 8, cx - rx, y - ry, w, ry * 2)

def cymbal(name, cx, cy, rx, ry, rot=0, region=True):
    # ใช้ matrix() แทน rotate(a cx cy) เพื่อให้ JUCE อ่านได้แน่นอน
    a = math.radians(rot); ca, sa = math.cos(a), math.sin(a)
    g = f' transform="matrix({ca:.5f} {sa:.5f} {-sa:.5f} {ca:.5f} {cx - ca*cx + sa*cy:.3f} {cy - sa*cx - ca*cy:.3f})"'
    out.append(f'<g{g}>')
    out.append(f'<ellipse cx="{f(cx)}" cy="{f(cy+3)}" rx="{f(rx)}" ry="{f(ry)}" fill="#1a1205" opacity="0.6"/>')
    out.append(f'<ellipse cx="{f(cx)}" cy="{f(cy)}" rx="{f(rx)}" ry="{f(ry)}" fill="{radial('cym', cx, cy, rx)}"/>')
    for k in (0.85, 0.7, 0.55, 0.4):
        out.append(f'<ellipse cx="{f(cx)}" cy="{f(cy)}" rx="{f(rx*k)}" ry="{f(ry*k)}" fill="none" stroke="#5c400e" stroke-width="0.8" opacity="0.35"/>')
    out.append(f'<ellipse cx="{f(cx)}" cy="{f(cy-ry*0.25)}" rx="{f(rx*0.2)}" ry="{f(ry*0.55)}" fill="{radial('cym', cx, cy-ry*0.4, rx*0.25)}" stroke="#7a5716" stroke-width="0.8"/>')
    out.append(f'<ellipse cx="{f(cx)}" cy="{f(cy-ry*0.55)}" rx="4" ry="5" fill="url(#chrome)"/>')
    out.append('</g>')
    if region:
        regions[name] = ("ellipse", cx - rx - 6, cy - ry * 2.2, rx * 2 + 12, ry * 4.4,
                         cx - rx, cy - ry, rx * 2, ry * 2)

out.append(f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">')
out.append(DEFS)
out.append(f'<ellipse cx="600" cy="565" rx="590" ry="60" fill="{radial('rug', 600, 565, 590)}"/>')

# ---------- ขาตั้งด้านหลัง ----------
tripod(330, 150, 600, 60)      # crash
tripod(1010, 215, 600, 50)     # ride
line(1010, 215, 1010, 560, 6)

# ---------- กลองเบส (มองจากด้านหน้า) ----------
KX, KY, KR = 600, 418, 155
line(KX - 120, 520, KX - 175, 598, 5); line(KX + 120, 520, KX + 175, 598, 5)   # spurs
out.append(f'<circle cx="{KX}" cy="{KY}" r="{KR}" fill="url(#gold)"/>')
out.append(f'<circle cx="{KX}" cy="{KY}" r="{KR-9}" fill="#0b0405"/>')
out.append(f'<circle cx="{KX}" cy="{KY}" r="{KR-13}" fill="{radial('kickHead', KX-15, KY-25, KR)}"/>')
for i in range(10):
    a = math.radians(i * 36 + 18)
    out.append(f'<circle cx="{f(KX+(KR-4)*math.cos(a))}" cy="{f(KY+(KR-4)*math.sin(a))}" r="5" fill="url(#goldV)"/>')
out.append(f'<circle cx="{KX}" cy="{KY}" r="{KR-38}" fill="none" stroke="#d4a63a" stroke-width="1.6" opacity="0.9"/>')
out.append(f'<circle cx="{KX}" cy="{KY}" r="{KR-44}" fill="none" stroke="#d4a63a" stroke-width="0.7" opacity="0.6"/>')
out.append(f'<circle cx="{KX+62}" cy="{KY+62}" r="16" fill="#030102" stroke="url(#gold)" stroke-width="3"/>')
regions["Kick"] = ("ellipse", KX - KR, KY - KR, KR * 2, KR * 2, KX - KR, KY - KR, KR * 2, KR * 2)

# ---------- ขาแขวนทอม ----------
line(600, 280, 600, 225, 9)
line(600, 232, 530, 214, 6); line(600, 232, 680, 210, 6)

# ---------- ทอม 4 ใบ ----------
drum("Tom 1", 505, 200, 128, 88)
drum("Tom 2", 695, 195, 142, 100)
for lx in (-70, 70):
    line(880 + lx, 400, 880 + lx * 1.15, 588, 5)
drum("Tom 3", 880, 335, 165, 160, lugs=7)
for lx in (-80, 80):
    line(1065 + lx, 420, 1065 + lx * 1.12, 594, 5)
drum("Tom 4", 1065, 350, 185, 178, lugs=7)

# ---------- ไรด์ / แคร์ช (หน้าทอม) ----------
cymbal("Ride", 1010, 215, 140, 24, 6)
cymbal("Crash", 330, 145, 125, 22, -8)

# ---------- สแนร์ ----------
tripod(350, 440, 598, 55)
drum("Snare", 350, 372, 152, 70, shell="url(#steel)", lugs=7)
out.append('<rect x="333" y="410" width="34" height="12" rx="3" fill="url(#chrome)"/>')

# ---------- ไฮแฮท ----------
tripod(175, 300, 600, 60)
out.append('<rect x="160" y="570" width="34" height="14" rx="4" fill="#202226"/>')  # pedal
cymbal("HH", 175, 304, 98, 15, 0, region=False)
cymbal("HH", 175, 290, 98, 15, 0, region=False)
regions["HH Closed"] = ("ellipse", 175 - 106, 290 - 34, 212, 68, 175 - 98, 290 - 15, 196, 30)

out.append('</svg>')
svg = "\n".join(out).replace("</defs>", "\n".join(extra_defs) + "\n</defs>", 1)
with open(os.path.join(ROOT, "Resources", "kit.svg"), "w") as fh:
    fh.write(svg)

# ---------- เขียนพิกัดจุดตีสำหรับ C++ ----------
order = ["Kick", "Snare", "HH Closed", None, "Tom 1", "Tom 2", "Tom 3", "Tom 4", "Crash", "Ride"]
lines = ["// ไฟล์นี้สร้างอัตโนมัติโดย tools/gen_kit.py — อย่าแก้ด้วยมือ", "#pragma once",
         "namespace KitLayout", "{", f"    constexpr float width = {W}.0f, height = {H}.0f;",
         "    struct Region { bool ellipse; float x, y, w, h; float hx, hy, hw, hh; };",
         "    // ลำดับตรงกับ PadId ใน PluginProcessor.h (HH Open ใช้พื้นที่เดียวกับ HH Closed)",
         "    constexpr Region regions[] = {"]
for n in order:
    r = regions[n if n else "HH Closed"]
    lines.append("        { %s, %s },  // %s" % ("true" if r[0] == "ellipse" else "false",
                 ", ".join(f"{v:.1f}f" for v in r[1:]), n or "HH Open"))
lines += ["    };", "}"]
with open(os.path.join(ROOT, "Source", "KitLayout.h"), "w") as fh:
    fh.write("\n".join(lines) + "\n")
print("ok")
