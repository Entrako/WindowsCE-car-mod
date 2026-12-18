# player_ui.bin v2 (2026-12-11): mkov.py glass look, plus
#  - "Media" label and both old Bluetooth marks removed
#  - stronger black gradient (left + bottom, light top) that only darkens the video
#  - status artwork (Wi-Fi, Bluetooth, battery outline) lifted from HOME's own screen, 1.35x
# usage: python3 mkov2.py HOME_SCREENSHOT.bmp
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
    gb = 0.88*cl((y-230)/250)**1.25          # bottom
    gt = 0.35*cl(1-y/130)                    # top (clock/status over the bright sky)
    for x in range(W):
        gl = 0.86*cl(1-x/720)**1.15          # left (song text)
        k = (1-gl)*(1-gb)*(1-gt)
        i = y*W+x
        a[i] = 32 - int(round((32-a[i])*k))
# --- HOME status artwork ---
bm = open(sys.argv[1], 'rb').read()
off = struct.unpack('<I', bm[10:14])[0]; bw, bh = struct.unpack('<ii', bm[18:26]); bpp = struct.unpack('<H', bm[28:30])[0]
rs = ((bw*bpp//8)+3) & ~3; B = bpp//8
def hpx(x, y):
    yy = (bh-1-y) if bh > 0 else y; j = off+yy*rs+x*B; return min(bm[j], bm[j+1], bm[j+2])
def grab(x0, y0, x1, y1, hole=None):
    vals = [hpx(x, y) for y in range(y0, y1) for x in range(x0, x1)]
    bg = sorted(vals)[len(vals)//3]
    m = [[0.0]*(x1-x0) for _ in range(y1-y0)]
    for y in range(y0, y1):
        for x in range(x0, x1):
            if hole and hole[0] <= x < hole[2] and hole[1] <= y < hole[3]: continue
            m[y-y0][x-x0] = cl((hpx(x, y)-bg-6)/(235-bg-6))
    return m
def scale(m, s):
    h, w = len(m), len(m[0]); H2, W2 = int(round(h*s)), int(round(w*s)); out = [[0.0]*W2 for _ in range(H2)]
    for Y in range(H2):
        for X in range(W2):
            fx, fy = (X+0.5)/s-0.5, (Y+0.5)/s-0.5; x0, y0 = int(fx // 1), int(fy // 1); tx, ty = fx-x0, fy-y0
            def at(x, y): return m[y][x] if 0 <= x < w and 0 <= y < h else 0.0
            out[Y][X] = (at(x0, y0)*(1-tx)+at(x0+1, y0)*tx)*(1-ty)+(at(x0, y0+1)*(1-tx)+at(x0+1, y0+1)*tx)*ty
    return out
def stamp(m, X, Y):   # white, coverage m, also fully covers video under it
    for y, row in enumerate(m):
        for x, cov in enumerate(row):
            if cov <= 0.02: continue
            i = (Y+y)*W+X+x; v = int(cov*255)
            old = struct.unpack_from('<H', c, i*2)[0]
            R = min(31, (old >> 11)+(v*31 >> 8)); G = min(63, ((old >> 5) & 63)+(v*63 >> 8)); Bb = min(31, (old & 31)+(v*31 >> 8))
            struct.pack_into('<H', c, i*2, (R << 11) | (G << 5) | Bb)
            a[i] = max(a[i], int(cov*32))
S = 1.35
wifi = scale(grab(763, 12, 788, 31), S)                       # Wi-Fi
bt = scale(grab(744, 12, 758, 30), S)                         # Bluetooth
bat = scale(grab(708, 14, 730, 28, hole=(712, 17, 723, 25)), S)  # battery outline, fill drawn live
print('sizes wifi', len(wifi[0]), len(wifi), 'bt', len(bt[0]), len(bt), 'bat', len(bat[0]), len(bat))
stamp(wifi, 776-len(wifi[0]), 52-len(wifi)//2)
stamp(bt, 740-len(bt[0]), 52-len(bt)//2)
stamp(bat, 718-len(bat[0]), 52-len(bat)//2)
print('bat box', 718-len(bat[0]), 52-len(bat)//2, len(bat[0]), len(bat))
open('player_ui.bin', 'wb').write(c+a)
