# Appends HOME's own status icons (face "status" in home.fnt, glyphs 'a'..'p') to player_fonts.bin as
# one more face (F_ICONS), scaled up so they match the v6 sizes.
#   a-e signal 0..4 bars, f no signal, g-k battery 0..4, l no battery, m Bluetooth, n Bluetooth off,
#   o Wi-Fi, p Wi-Fi off.   usage: python3 mkicons.py home.fnt player_fonts.bin [scale]
import struct, sys
fnt, out = sys.argv[1], sys.argv[2]; S = float(sys.argv[3]) if len(sys.argv) > 3 else 1.35
d = open(fnt, 'rb').read(); n = struct.unpack('<I', d[8:12])[0]
face = None
for i in range(n):
    r = d[16+i*32:48+i*32]
    if r[:16].split(b'\0')[0] == b'status': face = struct.unpack('<HHIII', r[16:32])
cnt, tab = face[2], face[3]
def scale(b, w, h):
    W2, H2 = int(round(w*S)), int(round(h*S)); o = bytearray(W2*H2)
    for Y in range(H2):
        for X in range(W2):
            fx, fy = (X+0.5)/S-0.5, (Y+0.5)/S-0.5; x0, y0 = int(fx // 1), int(fy // 1); tx, ty = fx-x0, fy-y0
            def at(x, y): return b[y*w+x] if 0 <= x < w and 0 <= y < h else 0
            v = (at(x0, y0)*(1-tx)+at(x0+1, y0)*tx)*(1-ty)+(at(x0, y0+1)*(1-tx)+at(x0+1, y0+1)*tx)*ty
            o[Y*W2+X] = min(255, int(v+0.5))
    return o, W2, H2
icons = []
for k in range(cnt):
    c, adv, h, x0, y0, w, _, off = struct.unpack('<HBBbbBBI', d[tab+k*12:tab+k*12+12])
    b, W2, H2 = scale(d[off:off+w*h], w, h); icons.append((c, W2, H2, bytes(b)))
# --- read player_fonts.bin (HGF1) ---
p = open(out, 'rb').read()
assert p[:4] == b'HGF1'
nf = struct.unpack('<H', p[4:6])[0]; tstart, bstart = struct.unpack('<II', p[6:14])
fh = [struct.unpack('<HHHI', p[14+i*10:24+i*10]) for i in range(nf)]
table = bytearray(p[tstart:bstart]); blob = bytearray(p[bstart:])
# --- append the icon face ---
H2 = max(ic[2] for ic in icons)
fh.append((len(icons), H2, H2, len(table)))
for c, w, h, b in icons:
    table += struct.pack('<HHhhHHI', c, w*16, 0, h, w, h, len(blob)); blob += b
hdr = bytearray(b'HGF1' + struct.pack('<H', nf+1))
ts = 14 + 10*(nf+1); bs = ts + len(table)
hdr += struct.pack('<II', ts, bs)
for f in fh: hdr += struct.pack('<HHHI', *f)
open(out, 'wb').write(bytes(hdr + table + blob))
print('fonts', nf+1, 'icons', len(icons), 'height', H2, 'bytes', len(hdr)+len(table)+len(blob))
