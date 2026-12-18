/* hgv_enc - player_bgN.raw (HG raw 8-bit) -> .hgv (delta + run-length), for the car's PLAYER.
   usage: hgv_enc IN.raw OUT.hgv THRESH [half]  (THRESH = max RGB distance^2 treated as "unchanged"; 0 = lossless;
          half: IN.raw frames are 400x240, the car shows them doubled; flag = bit 16 of the period word)
   File (little endian), padded to 512 bytes:
     0   "HGV2"
     4   u32 frames, u32 period_ms, u32 data_size (bytes after the header block)
     16  256 x RGBQUAD palette (1024)
     1040 u32 offset[frames + 1] (relative to data start; offset[0] = keyframe, offset[1+k] = delta into frame k)
     data starts at the next 512 boundary after the table.
   Streams: keyframe = frame 0 decoded onto an all-zero canvas; delta k turns the previous frame into frame k
   (delta 0 turns the last frame back into frame 0, losslessly, so the loop never drifts).
   Ops: c<0x80: (c+1) literal bytes follow | 0x80..0xBF: fill (c-0x7F) with next byte |
        0xC0..0xFE: skip (c-0xBF) | 0xFF: skip u16 (next 2 bytes, LE) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int NPX = 800 * 480;
static unsigned char pal[1024];
static int dist(int a, int b) {
  int dr = pal[a*4+2] - pal[b*4+2], dg = pal[a*4+1] - pal[b*4+1], db = pal[a*4] - pal[b*4];
  return dr*dr*3 + dg*dg*4 + db*db*2;  /* rough perceptual weights */
}
static unsigned char *out; static long on;
static void put(int c) { out[on++] = (unsigned char)c; }
/* encode target into recon (recon updated to what the car will show) */
static void enc(unsigned char *recon, const unsigned char *tg, int th) {
  static unsigned char keep[800 * 480];
  for (int i = 0; i < NPX; i++) keep[i] = recon[i] == tg[i] || (th && dist(recon[i], tg[i]) <= th);
  int i = 0;
  while (i < NPX) {
    if (keep[i]) {
      int n = 0; while (i + n < NPX && keep[i + n]) n++;
      int left = n;
      while (left > 0) {
        if (left <= 63) { put(0xBF + left); left = 0; }
        else { int k = left > 65535 ? 65535 : left; put(0xFF); put(k & 255); put(k >> 8); left -= k; }
      }
      i += n; continue;
    }
    /* changed pixel: fill run of identical target values? */
    int f = 1; while (i + f < NPX && f < 64 && !keep[i + f] && tg[i + f] == tg[i]) f++;
    if (f >= 3) { put(0x7F + f); put(tg[i]); memset(recon + i, tg[i], f); i += f; continue; }
    /* literal run: until a keep or a fill of >=3 starts, max 128 */
    int s = i, n = 0;
    while (i < NPX && n < 128 && !keep[i]) {
      if (i + 2 < NPX && !keep[i+1] && !keep[i+2] && tg[i] == tg[i+1] && tg[i] == tg[i+2]) break;
      n++; i++;
    }
    put(n - 1); memcpy(out + on, tg + s, n); on += n; memcpy(recon + s, tg + s, n);
  }
}
int main(int argc, char **argv) {
  if (argc < 4) { fprintf(stderr, "usage: hgv_enc IN.raw OUT.hgv THRESH\n"); return 1; }
  FILE *f = fopen(argv[1], "rb"); if (!f) return 1;
  unsigned hdr[4]; fread(hdr, 4, 4, f); fread(pal, 1, 1024, f);
  int nf = hdr[0], th = atoi(argv[3]), half = argc > 4 && argv[4][0] == 'h';
  if (half) NPX = 400 * 240;
  unsigned char *fr = malloc((long)nf * NPX); fread(fr, NPX, nf, f); fclose(f);
  out = malloc((long)nf * NPX * 2 + NPX * 2); on = 0;
  unsigned *offs = calloc(nf + 1, 4);
  unsigned char *recon = calloc(NPX, 1);
  offs[0] = on; enc(recon, fr, 0);                              /* keyframe, exact */
  for (int k = 1; k < nf; k++) { offs[1 + k] = on; enc(recon, fr + (long)k * NPX, th); }
  offs[1] = on; enc(recon, fr, 0);                              /* last -> frame 0, exact */
  if (memcmp(recon, fr, NPX)) { fprintf(stderr, "loop not exact\n"); return 2; }
  long tbl = 1040 + 4L * (nf + 1), dstart = (tbl + 511) & ~511L;
  long dsz = (on + 511) & ~511L;
  unsigned char *h = calloc(dstart, 1);
  memcpy(h, "HGV2", 4); unsigned v[3] = { (unsigned)nf, (hdr[1] & 0xFFFF) | (half ? 0x10000u : 0), (unsigned)dsz }; memcpy(h + 4, v, 12);
  memcpy(h + 16, pal, 1024); memcpy(h + 1040, offs, 4 * (nf + 1));
  FILE *o = fopen(argv[2], "wb"); fwrite(h, 1, dstart, o); fwrite(out, 1, on, o);
  for (long p = on; p < dsz; p++) fputc(0, o); fclose(o);
  printf("%s: %d frames, thresh %d -> %.2f MB (%.1fx smaller)\n", argv[2], nf, th, (dstart + dsz) / 1e6,
         (16.0 + 1024 + (double)nf * NPX) / (dstart + dsz));
  return 0;
}
