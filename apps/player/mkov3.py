# player_ui.bin v3 (2026-12-11): as v2, but gradient half of v2's (Madi: between v1 and v2) and no baked status
# icons (PLAYER v9 draws HOME's own glyphs). Was: player_ui.bin v2: mkov.py glass look, plus
#  - "Media" label and both old Bluetooth marks removed
#  - stronger black gradient (left + bottom, light top) that only darkens the video
#  - status artwork (Wi-Fi, Bluetooth, battery outline) lifted from HOME's own screen, 1.35x
# usage: python3 mkov3.py
import struct, sys
W, H = 800, 480
d = bytearray(open('ov.rgb', 'rb').read())
def setpx(x, y, c): d[(y*W+x)*3:(y*W+x)*3+3] = bytes(c)
def get(x, y): return tuple(d[(y*W+x)*3:(y*W+x)*3+3])
# --- same fix-ups as mkov.py ---
prof = {y: get(600, y) for y in range(310, 342)}
for y in range(310, 342):
    for x in range(60, 460): setpx(x, y, prof[y])
for (x0, x1) in ((60, 100), (660, 740)):
    for y in range(333, 349):
        for x in range(x0, x1): setpx(x, y, (0, 0, 0))
for y in range(370, 393):
    l = get(388, y); r = get(411, y)
    for x in range(389, 411):
        t = (x-389)/22; setpx(x, y, tuple(int(l[i]*(1-t)+r[i]*t) for i in range(3)))
# --- erase "Media" (x 122..200, y 38..68): copy the plain bar column x=250 ---
for y in range(38, 69):
    for x in range(122, 201): setpx(x, y, get(250, y))
c = bytearray(W*H*2); a = bytearray(W*H)
for i in range(W*H):
    r, g, b = d[i*3:i*3+3]; mx = max(r, g, b); mn = min(r, g, b)
    if mx <= 3 or (mx-mn < 8 and mx < 14): continue
    y = i//W
    glass = y < 82 or y >= 428
    if mx-mn < 8: al = (min(9, mx*9//28) if glass else min(24, mx*24//28))
    else: al = min(8, mx*8//120)
    a[i] = al
    struct.pack_into('<H', c, i*2, ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3))
# --- gradient: video *= (1-g); alpha' = 32 - (32-a)(1-g) ---
def cl(v): return 0.0 if v < 0 else 1.0 if v > 1 else v
for y in range(H):
    gb = 0.5*0.88*cl((y-230)/250)**1.25          # bottom
    gt = 0.5*0.35*cl(1-y/130)                    # top (clock/status over the bright sky)
    for x in range(W):
        gl = 0.5*0.86*cl(1-x/720)**1.15          # left (song text)
        k = (1-gl)*(1-gb)*(1-gt)
        i = y*W+x
        a[i] = 32 - int(round((32-a[i])*k))
open('player_ui.bin', 'wb').write(c+a)
