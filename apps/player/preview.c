#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ui.h"
static void *slurp(const char *f, long *n) { FILE *h = fopen(f, "rb"); fseek(h, 0, 2); *n = ftell(h); fseek(h, 0, 0); void *p = malloc(*n); fread(p, 1, *n, h); fclose(h); return p; }
static void w16(u16 *d, const char *s) { while (*s) *d++ = (u8)*s++; *d = 0; }
int main(int argc, char **argv) {
  long n; g_fb = slurp("player_fonts.bin", &n); ufw_tab = rd32(g_fb + 6); ufw_blob = rd32(g_fb + 10);
  u8 *bg = slurp("player_bg1.raw", &n); u8 *ui = slurp("player_ui.bin", &n);
  int fr = argc > 1 ? atoi(argv[1]) : 20;
  u16 lut[256]; for (int i = 0; i < 256; i++) { u8 *p = bg + 16 + i * 4; lut[i] = (u16)(((p[2] >> 3) << 11) | ((p[1] >> 2) << 5) | (p[0] >> 3)); }
  static struct song s; s.state = 1; s.pos = 134000; s.len = 225000; s.phone = 1; s.signal = 4; s.battery = 2; s.temp = 19; s.temp_ok = 1; s.hour = 22; s.min = 42;
  w16(s.title, "Midnight Horizon"); w16(s.artist, "The Midnight"); w16(s.phone_name, "Madi's iPhone");
  w16(s.line3, "Kids (Deluxe Edition)  "); { u16 *p = s.line3 + strlen("Kids (Deluxe Edition)  "); *p++ = 0x2022; w16(p, "  Lossless Audio"); }
  if (argc > 2) { w16(s.title, argv[2]); }
  static u16 out[NPX];
  ui_render(out, bg + 16 + 1024 + (long)fr * NPX, lut, (u16 *)ui, ui + NPX * 2, &s);
  FILE *h = fopen("preview.ppm", "wb"); fprintf(h, "P6 800 480 255\n");
  for (int i = 0; i < NPX; i++) { u16 v = out[i]; u8 c[3] = { (u8)((v >> 11) * 255 / 31), (u8)(((v >> 5) & 63) * 255 / 63), (u8)((v & 31) * 255 / 31) }; fwrite(c, 1, 3, h); }
  fclose(h); return 0;
}
