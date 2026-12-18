/* Player page renderer, shared by the car program (PLAYER.EXE) and the Mac preview tool,
   so the preview is pixel-for-pixel what the car draws. No library calls, no divisions. */
typedef unsigned int u32; typedef int s32; typedef unsigned short u16; typedef unsigned char u8; typedef short s16;
#define W 800
#define HH 480
#define NPX (W * HH)

struct song {
  s32 state, pos, len;        /* state 1 = playing; pos/len in ms (len <= 0: unknown) */
  s32 phone, signal, battery; /* phone connected; signal/battery 0..5 (-1 unknown) */
  s32 temp, temp_ok;          /* degrees C */
  u32 hour, min;              /* local time */
  u16 title[100], artist[100], line3[100], phone_name[40];
};

enum { F_TITLE, F_TITLE2, F_ARTIST, F_LINE3, F_CLOCK, F_SMALL, F_STATUS, F_TIME, F_ICONS, F_NFONT };
static const u8 *g_fb;          /* font blob */
static u32 ufw_tab, ufw_blob;

static u32 rd16(const u8 *p) { return (u32)p[0] | ((u32)p[1] << 8); }
static s32 rs16(const u8 *p) { return (s32)(s16)rd16(p); }
static u32 rd32(const u8 *p) { return rd16(p) | (rd16(p + 2) << 16); }

static u32 udiv(u32 n, u32 d, u32 *rem) {
  u32 q = 0, bit = 1;
  if (!d) { if (rem) *rem = 0; return 0; }
  while (d < n && !(d & 0x80000000u)) { d <<= 1; bit <<= 1; }
  while (bit) { if (n >= d) { n -= d; q |= bit; } d >>= 1; bit >>= 1; }
  if (rem) *rem = n; return q;
}

static const u8 *glyph(int font, u32 cp) {
  const u8 *fh = g_fb + 14 + font * 10;
  u32 n = rd16(fh); const u8 *t = g_fb + ufw_tab + rd32(fh + 6);
  for (u32 i = 0; i < n; i++) if (rd16(t + i * 16) == cp) return t + i * 16;
  for (u32 i = 0; i < n; i++) if (rd16(t + i * 16) == '?') return t + i * 16;
  return 0;
}
static s32 font_cap(int font) { return (s32)rd16(g_fb + 14 + font * 10 + 4); }
static s32 text_w16(int font, const u16 *s) {
  s32 w = 0; for (; *s; s++) { const u8 *g = glyph(font, *s); if (g) w += rs16(g + 2); }
  return w;
}
static u16 blend565(u16 v, u32 rgb, u32 a /*0..255*/) {
  u32 r = (v >> 11) << 3, g = ((v >> 5) & 63) << 2, b = (v & 31) << 3;
  u32 cr = rgb & 255, cg = (rgb >> 8) & 255, cb = (rgb >> 16) & 255;
  r = (r * (255 - a) + cr * a) >> 8; g = (g * (255 - a) + cg * a) >> 8; b = (b * (255 - a) + cb * a) >> 8;
  return (u16)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}
/* draw text with its baseline at y; align 0 left, 1 centre, 2 right; returns end x. maxw16 > 0 clips with "..." */
static s32 draw_text(u16 *bits, int font, u32 rgb, s32 x, s32 y, const u16 *s, int align) {
  s32 pen = x << 4;
  if (align == 1) pen -= text_w16(font, s) >> 1; else if (align == 2) pen -= text_w16(font, s);
  for (; *s; s++) {
    const u8 *g = glyph(font, *s); if (!g) continue;
    s32 gx = ((pen + 8) >> 4) + rs16(g + 4), gy = y - rs16(g + 6);
    u32 w = rd16(g + 8), h = rd16(g + 10); const u8 *a = g_fb + ufw_blob + rd32(g + 12);
    for (u32 j = 0; j < h; j++) {
      s32 yy = gy + (s32)j; if (yy < 0 || yy >= HH) continue;
      for (u32 i = 0; i < w; i++) {
        s32 xx = gx + (s32)i; u32 al = a[j * w + i];
        if (al && xx >= 0 && xx < W) { u16 *p = bits + yy * W + xx; *p = blend565(*p, rgb, al); }
      }
    }
    pen += rs16(g + 2);
  }
  return (pen + 8) >> 4;
}
static void rect(u16 *bits, s32 x0, s32 y0, s32 x1, s32 y1, u32 rgb, u32 a) {
  for (s32 y = y0; y < y1; y++) for (s32 x = x0; x < x1; x++) { u16 *p = bits + y * W + x; *p = blend565(*p, rgb, a); }
}
static void disc(u16 *bits, s32 cx, s32 cy, s32 r, u32 rgb) {
  s32 r2 = r * r, ro = (r + 1) * (r + 1);
  for (s32 y = -r - 1; y <= r + 1; y++) for (s32 x = -r - 1; x <= r + 1; x++) {
    s32 d = x * x + y * y; u16 *p = bits + (cy + y) * W + cx + x;
    if (d <= r2) *p = blend565(*p, rgb, 255); else if (d < ro) *p = blend565(*p, rgb, 110);
  }
}
static u16 *num(u16 *d, u32 v, int pad2) {
  u16 t[12]; int n = 0; u32 r;
  do { v = udiv(v, 10, &r); t[n++] = (u16)('0' + r); } while (v);
  if (pad2 && n < 2) t[n++] = '0';
  while (n) *d++ = t[--n];
  *d = 0; return d;
}
static u16 *mmss(u16 *d, u32 ms) {
  u32 r, s = udiv(ms, 1000, &r), sec, m = udiv(s, 60, &sec);
  d = num(d, m, 1); *d++ = ':'; return num(d, sec, 1);
}
static u16 *wput(u16 *d, const u16 *s) { while (*s) *d++ = *s++; *d = 0; return d; }
static void upper(u16 *d, const u16 *s) { int i = 0; while (s[i] && i < 99) { u16 c = s[i]; if ((c >= 'a' && c <= 'z') || (c >= 0xe0 && c <= 0xfe && c != 0xf7)) c -= 32; d[i++] = c; } d[i] = 0; }
/* shorten s with an ellipsis so it fits maxw pixels */
static void fit(int font, u16 *s, s32 maxw) {
  u32 n = 0; while (s[n]) n++;
  if (text_w16(font, s) <= maxw << 4) return;
  while (n > 1) { n--; s[n - 1] = 0x2026; s[n] = 0; if (text_w16(font, s) <= maxw << 4) return; }
}

static const u16 pct[6][5] = { u"5%", u"20%", u"40%", u"60%", u"80%", u"100%" };

/* frame: 8-bit video picture, lut: its palette as RGB565, ovc/ova: UI layer (add colour + darkening 0..32) */
static void ui_render(u16 *o, const u8 *f, const u16 *lut, const u16 *oc, const u8 *oa, const struct song *s) {
  for (u32 i = 0; i < NPX; i++) {
    u16 v = lut[f[i]]; u32 a = oa[i]; u16 c = oc[i];
    if (a | c) {
      u32 r = ((v >> 11) * (32 - a) >> 5) + (c >> 11); if (r > 31) r = 31;
      u32 g = (((v >> 5) & 63) * (32 - a) >> 5) + ((c >> 5) & 63); if (g > 63) g = 63;
      u32 b = ((v & 31) * (32 - a) >> 5) + (c & 31); if (b > 31) b = 31;
      v = (u16)((r << 11) | (g << 5) | b);
    }
    o[i] = v;
  }
  u16 buf[120], *p;
  /* ---- song text (design: title baseline 189, artist 220, line 3 242, left 68) ---- */
  static u16 t[100];
  upper(t, s->title[0] ? s->title : u"Not playing");
  int tf = F_TITLE; if (text_w16(F_TITLE, t) > 660 << 4) tf = F_TITLE2;
  fit(tf, t, 660);
  draw_text(o, tf, 0xFFFFFF, 68, 189, t, 0);   /* sizes up 2026-12-11: title 46, artist 24, line3 16 */
  if (s->artist[0]) { upper(t, s->artist); fit(F_ARTIST, t, 660); draw_text(o, F_ARTIST, 0xECD47E, 68, 226, t, 0); }
  if (s->line3[0]) draw_text(o, F_LINE3, 0xC8C3C3, 68, 254, s->line3, 0);
  /* ---- progress: track 67..733, y 324..327 ---- */
  s32 x0 = 67, x1 = 733, xk = x0;
  if (s->len > 0) { u32 d = (u32)s->len >> 4; if (!d) d = 1; xk = x0 + (s32)((udiv((u32)s->pos * 64u, d, 0) * (u32)(x1 - x0)) >> 10); }
  if (xk > x1) xk = x1;
  if (xk > x0) { rect(o, x0, 321, xk, 324, 0xEED67F, 60); rect(o, x0, 324, xk, 328, 0xEED67F, 255); rect(o, x0, 328, xk, 331, 0xEED67F, 60); }
  if (s->len > 0) disc(o, xk, 325, 7, 0xFCF8C8);
  /* times (baseline 344) */
  if (s->len > 0) {
    mmss(buf, (u32)s->pos); draw_text(o, F_TIME, 0xB4B0B0, 67, 349, buf, 0);
    p = buf; *p++ = '-'; p = mmss(p, (u32)(s->len - s->pos)); p = wput(p, u" / "); mmss(p, (u32)s->len);
    draw_text(o, F_TIME, 0xB4B0B0, 733, 349, buf, 2);
  } else { draw_text(o, F_TIME, 0xB4B0B0, 67, 349, u"--:--", 0); draw_text(o, F_TIME, 0xB4B0B0, 733, 349, u"--:--", 2); }
  /* play / pause glyph in the ring (centre 399,381) */
  if (s->state == 1) { rect(o, 392, 372, 397, 391, 0xFFFFFF, 255); rect(o, 402, 372, 407, 391, 0xFFFFFF, 255); }
  else for (s32 y = 0; y <= 20; y++) { s32 w = y <= 10 ? y : 20 - y; rect(o, 395, 371 + y, 396 + w + (w >> 1), 372 + y, 0xFFFFFF, 255); }
  /* ---- top bar: clock + temperature centred on 400 (baseline 53) ---- */
  { u32 r12; udiv(s->hour, 12, &r12); if (!r12) r12 = 12;
    p = num(buf, r12, 0); *p++ = ':'; p = num(p, s->min, 1); wput(p, s->hour >= 12 ? u" PM" : u" AM"); }
  u16 tb[16]; tb[0] = 0;
  if (s->temp_ok) { p = tb; s32 tv = s->temp; if (tv < 0) { *p++ = '-'; tv = -tv; } p = num(p, (u32)tv, 0); *p++ = 0xB0; *p++ = 'C'; *p = 0; }
  s32 wc = text_w16(F_CLOCK, buf) >> 4, wt = tb[0] ? (text_w16(F_CLOCK, tb) >> 4) + 18 : 0;
  s32 cx = 400 - ((wc + wt) >> 1);
  draw_text(o, F_CLOCK, 0xFFFFFF, cx, 61, buf, 0);
  if (tb[0]) draw_text(o, F_CLOCK, 0xB4AFAF, cx + wc + 18, 61, tb, 0);
  /* ---- status, right side, HOME's order: signal, %, battery, Bluetooth, Wi-Fi. The icons are HOME's own glyphs
     (face "status" in home.fnt, 'a'..'p', scaled 1.35x into the F_ICONS face of player_fonts.bin). Baseline 67. ---- */
  /* Like HOME: with no phone data the signal, % and battery are hidden and Bluetooth is crossed out in grey. */
  { u16 g[2] = {0, 0}; s32 x = 776;
    int live = s->phone && (s->signal >= 0 || s->battery >= 0);
    g[0] = 'o'; x -= text_w16(F_ICONS, g) >> 4; draw_text(o, F_ICONS, 0xFFFFFF, x, 67, g, 0);           /* Wi-Fi */
    g[0] = live ? 'm' : 'n'; x -= (text_w16(F_ICONS, g) >> 4) + 10;
    draw_text(o, F_ICONS, live ? 0xFFFFFF : 0x787878, x, 67, g, 0);                                       /* Bluetooth */
    if (s->battery >= 0) {
      s32 bl = s->battery > 4 ? 4 : s->battery, pl = s->battery > 5 ? 5 : s->battery;
      g[0] = (u16)('g' + bl); x -= (text_w16(F_ICONS, g) >> 4) + 10;
      draw_text(o, F_ICONS, s->battery <= 1 ? 0x3C3CFF : 0xFFFFFF, x, 67, g, 0);                         /* battery */
      x -= 8; draw_text(o, F_STATUS, 0xFFFFFF, x, 58, pct[pl], 2);
      x -= text_w16(F_STATUS, pct[pl]) >> 4;
    }
    if (s->signal >= 0) {
      g[0] = (u16)('a' + (s->signal > 4 ? 4 : s->signal)); x -= (text_w16(F_ICONS, g) >> 4) + 10;
      draw_text(o, F_ICONS, 0xFFFFFF, x, 67, g, 0);                                                       /* signal */
    }
  }
  (void)font_cap;
}
