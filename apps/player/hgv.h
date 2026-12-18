/* hgv.h - decoder for .hgv background video (see hgv_enc.c). Shared by PLAYER (car) and the Mac tests. */
#ifndef HGV_H
#define HGV_H
/* Apply one op stream to the frame buffer (npx bytes, holds the previous frame). Returns 0 if malformed. */
static int hgv_apply(unsigned char *fr, unsigned npx, const unsigned char *p, const unsigned char *end) {
  unsigned i = 0, n;
  while (i < npx && p < end) {
    unsigned c = *p++;
    if (c < 0x80) {
      n = c + 1; if (i + n > npx || p + n > end) return 0;
      while (n--) fr[i++] = *p++;
    } else if (c < 0xC0) {
      n = c - 0x7F; if (i + n > npx || p >= end) return 0;
      unsigned char v = *p++; while (n--) fr[i++] = v;
    } else if (c < 0xFF) {
      i += c - 0xBF;
    } else {
      if (p + 2 > end) return 0;
      i += p[0] | (p[1] << 8); p += 2;
    }
  }
  return i == npx;
}
#endif
