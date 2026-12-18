/* PLAYER - full-screen music page for Madi's HG head unit (HOME 0.9i companion).
   Background: \DiskA3\home\player_bgN.hgv (N = 1..9, compressed, see hgv_enc.c; a tap on the video switches to the
               next one, remembered in player_bg.cur; bit 16 of the period word = 400x240 shown doubled). Fallback: player_bg1.raw (u32 frames, period_ms, 0, 0, 256 RGBQUAD palette,
               800x480 8-bit frames, top-down).
   UI layer:   \DiskA3\home\player_ui.bin   (800x480 RGB565 add colour, then 800x480 alpha 0..32)
   Song data is read from HOME.EXE 0.9i's memory (state 0x1e060, pos 0x1e064, tick 0x1e068, len 0x1e06c,
   title 0x1e070, artist 0x1e130). Buttons talk to btNeoP's CEngMode window like the steering wheel does. */
#include "ui.h"
#include "hgv.h"
typedef void *H;
#define C565(r, g, b) (u16)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3))
extern void *IMP[];
enum { iCreateFileW, iReadFile, iSetFilePointer, iCloseHandle, iGetDC, iReleaseDC, iCreateCompatibleDC,
       iCreateDIBSection, iSelectObject, iBitBlt, iGetTickCount, iRegisterClassW, iCreateWindowExW,
       iDefWindowProcW, iGetMessageW, iTranslateMessage, iDispatchMessageW, iSetTimer, iPostQuitMessage,
       iDestroyWindow, iSetWindowPos, iFindWindowW, iGetWindowThreadProcessId, iOpenProcess,
       iReadProcessMemory, iPostMessageW,
       iGetLocalTime, iMultiByteToWideChar, iLocalAlloc, iCreateMutexW,
       iGetLastError, iBeginPaint, iEndPaint, iSetForegroundWindow, iSleep, iWriteFile, iLocalFree, iNIMP };
#define F(t, i) ((t)IMP[i])

static const u16 s_bg[] = u"\\DiskA3\\home\\player_bg1.raw";
static u16 s_hgv[] = u"\\DiskA3\\home\\player_bg1.hgv";   /* digit at index 22 */
static const u16 s_cur[] = u"\\DiskA3\\home\\player_bg.cur";
static const u16 s_ui[] = u"\\DiskA3\\home\\player_ui.bin";
static const u16 s_cls[] = u"MadiPlayer";
static const u16 s_mutex[] = u"MadiPlayerOne";
static const u16 s_home[] = u"MadiHome";
static const u16 s_eng[] = u"CEngMode";
static const u16 s_fonts[] = u"\\DiskA3\\home\\player_fonts.bin";

static H g_wnd, g_mem, g_bgf;
static u16 *g_bits; static u8 *g_frame, *g_rbuf; /* g_rbuf: 512-aligned read buffer, g_frame = g_rbuf + 16 */ static u16 *g_ovc; static u8 *g_ova;
static u16 g_lut[256];
static u32 g_hdr[4], g_got, g_nframe, g_cur, g_lastread;
static s32 g_tick;
static int g_buffered;   /* 1 = video opened with normal (cached) reads */
static u8 g_dbg[4] = {'-', '-', 13, 10};   /* player_bg.dbg: load pass (0 = unbuffered), Y/N */
static u8 *g_vmem, *g_small; static int g_half;   /* current video's allocation; 400x240 buffer + flag */
static const u8 *g_vdat, *g_vend; static const u32 *g_voff; static int g_hgv, g_vstarted;  /* .hgv in RAM */
static u32 g_bmi[13];
static u32 g_wc[10];
static u32 g_msg[8];
static u32 g_ps[16];
static u16 g_st[8];

static void *mset(void *d, int c, u32 n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memset(void *d, int c, u32 n) { return mset(d, c, n); }
void *memcpy(void *d, const void *s, u32 n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void __aeabi_memcpy4(void *d, const void *s, u32 n) { memcpy(d, s, n); }
void __aeabi_memcpy(void *d, const void *s, u32 n) { memcpy(d, s, n); }
void __aeabi_memclr4(void *d, u32 n) { mset(d, 0, n); }
void __aeabi_memclr(void *d, u32 n) { mset(d, 0, n); }
static struct song g_s;
static u8 g_m1[0x340], g_m2[0x24];
static void read_song(void) {
  H hw = F(H (*)(const u16 *, const u16 *), iFindWindowW)(s_home, 0);
  if (!hw) { g_s.state = -1; return; }
  u32 pid = 0;
  F(u32 (*)(H, u32 *), iGetWindowThreadProcessId)(hw, &pid);
  H hp = F(H (*)(u32, int, u32), iOpenProcess)(0x410, 0, pid);
  if (!hp) hp = F(H (*)(u32, int, u32), iOpenProcess)(0, 0, pid);
  if (!hp) return;
  u32 n = 0, n2 = 0;
  int (*rpm)(H, u32, void *, u32, u32 *) = F(int (*)(H, u32, void *, u32, u32 *), iReadProcessMemory);
  if (rpm(hp, 0x1e000, g_m1, sizeof g_m1, &n) && n == sizeof g_m1) {
    s32 *v = (s32 *)g_m1;
    g_s.phone = v[0x10 / 4]; g_s.signal = v[0x14 / 4]; g_s.battery = v[0x18 / 4];
    g_s.state = v[0x60 / 4]; g_s.pos = v[0x64 / 4]; g_tick = v[0x68 / 4]; g_s.len = v[0x6c / 4];
    /* HOME 0.9i keeps title/artist as UTF-16 (seen on the car 2026-12-11: "Can't Relate" came out as "C").
       Wide if the 2nd byte is 0 and the 1st is not; otherwise fall back to UTF-8 / ANSI. */
    if (g_m1[0x70] && !g_m1[0x71]) {
      const u8 *p = g_m1 + 0x70; int i = 0;
      while (i < 95 && (p[2 * i] | p[2 * i + 1])) { g_s.title[i] = (u16)(p[2 * i] | p[2 * i + 1] << 8); i++; }
      g_s.title[i] = 0;
      p = g_m1 + 0x130; i = 0;
      while (i < 47 && (p[2 * i] | p[2 * i + 1])) { g_s.artist[i] = (u16)(p[2 * i] | p[2 * i + 1] << 8); i++; }
      g_s.artist[i] = 0;
    } else {
      g_m1[0x70 + 0xbf] = 0; g_m1[0x130 + 0x5f] = 0;
      int (*mb)(u32, u32, const u8 *, int, u16 *, int) = F(int (*)(u32, u32, const u8 *, int, u16 *, int), iMultiByteToWideChar);
      if (!mb(65001, 0, g_m1 + 0x70, -1, g_s.title, 99)) mb(0, 0, g_m1 + 0x70, -1, g_s.title, 99);
      if (!mb(65001, 0, g_m1 + 0x130, -1, g_s.artist, 99)) mb(0, 0, g_m1 + 0x130, -1, g_s.artist, 99);
    }
    g_s.title[99] = g_s.artist[99] = 0;
    s32 temp_from_car = v[0x334 / 4];
    g_s.temp_ok = 0;
    if (rpm(hp, 0x24f20, g_m2, sizeof g_m2, &n2) && n2 == sizeof g_m2) {
      s32 *t = (s32 *)g_m2; u32 now = F(u32 (*)(void), iGetTickCount)();
      if (temp_from_car && t[0x20 / 4]) {
        s32 x = t[0x1c / 4] + 5; s32 neg = x < 0; u32 r;
        if (neg) x = 9 - x;
        s32 q = (s32)udiv((u32)x, 10, &r); g_s.temp = neg ? -q : q; g_s.temp_ok = 1;
      } else if (t[0x10 / 4] && now - (u32)t[0x0c / 4] < 10800000u) { g_s.temp = t[0x04 / 4]; g_s.temp_ok = 1; }
    }
  }
  F(int (*)(H), iCloseHandle)(hp);
}

static void send_bt(u32 id) {
  H hw = F(H (*)(const u16 *, const u16 *), iFindWindowW)(s_eng, 0);
  if (hw) F(int (*)(H, u32, u32, u32), iPostMessageW)(hw, 0x111, id, 0);
}

/* ---- real song position (v11, 2026-12-11). HOME only counts from 0 at each song change. The Bluetooth module
   answers AT*DGPS (AVRCP GetPlayStatus) with "*DGPS:P<n>,<state>,<pos ms>"; hg_bt2 sends it when its CEngMode
   window gets WM_COMMAND 0x3f4 with lParam (2 << 24) | (1 << 8) | phone (the same ask HOME makes), and keeps the
   last 8 "*DG.." module lines with their tick in a ring at 0xa4aa0 ("HGB2", count, ..., slots at +0x4c, 0x80 each).
   The player asks every 2 s while it is open and shows that position. ---- */
static u8 g_ring[0x4c + 8 * 0x80];
static u32 g_lastask, g_dgtick, g_dgseen, g_titlechg; static s32 g_dgpos = -1, g_dgstate; static int g_dgdbg; static u16 g_lasttitle[8];
static s32 patoi(const u8 **pp) { const u8 *p = *pp; s32 v = 0; int any = 0; while (*p >= '0' && *p <= '9') { v = v * 10 + (*p++ - '0'); any = 1; } *pp = p; return any ? v : -1; }
static void read_dgps(u32 now) {
  H hw = F(H (*)(const u16 *, const u16 *), iFindWindowW)(s_eng, 0);
  if (!hw) return;
  s32 phone = *(s32 *)(g_m1 + 0x0c);
  /* HOME asks by itself every song_sync_s (home.ini, 2 s); the player only asks when no fresh answer is coming */
  if (phone > 0 && phone < 10 && now - g_lastask >= 2000 && (!g_dgseen || now - g_dgseen > 3500)) {
    g_lastask = now;
    F(int (*)(H, u32, u32, u32), iPostMessageW)(hw, 0x111, 0x3f4, (2u << 24) | (1u << 8) | (u32)phone);
  }
  u32 pid = 0; F(u32 (*)(H, u32 *), iGetWindowThreadProcessId)(hw, &pid);
  H hp = F(H (*)(u32, int, u32), iOpenProcess)(0x410, 0, pid);
  if (!hp) hp = F(H (*)(u32, int, u32), iOpenProcess)(0, 0, pid);
  if (!hp) return;
  u32 n = 0;
  if (F(int (*)(H, u32, void *, u32, u32 *), iReadProcessMemory)(hp, 0xa4aa0, g_ring, sizeof g_ring, &n) && n == sizeof g_ring
      && g_ring[0] == 'H' && g_ring[1] == 'G' && g_ring[2] == 'B' && g_ring[3] == '2') {
    for (int k = 0; k < 8; k++) {
      const u8 *sl = g_ring + 0x4c + k * 0x80; u32 t = *(const u32 *)sl; const u8 *l = sl + 4;
      if (!t || l[0] != '*' || l[1] != 'D' || l[2] != 'G' || l[3] != 'P' || l[4] != 'S' || l[5] != ':' || l[6] != 'P') continue;
      if (g_dgseen && (s32)(t - g_dgseen) <= 0) continue;          /* not newer than what we have */
      const u8 *q = l + 7; patoi(&q); if (*q++ != ',') continue;
      s32 st = patoi(&q); if (*q++ != ',') continue;
      s32 ps = patoi(&q); if (st < 0 || ps < 0) continue;
      g_dgseen = t; g_dgtick = t; g_dgstate = st; g_dgpos = ps;
      if (g_dgdbg < 30) {                                         /* first 30 lines per open -> player_pos.dbg */
        static const u16 s_pd[] = u"\\DiskA3\\home\\player_pos.dbg";
        static u8 b[200]; u32 m = 0, w = 0, nt = now, lt = t;
        for (int i = 0; i < 8; i++) { u32 dd = (i < 7 ? (nt >> (28 - 4 * i)) : nt) & 15; b[m++] = (u8)(dd < 10 ? '0' + dd : 'a' + dd - 10); }
        b[m++] = ' ';
        for (int i = 0; i < 8; i++) { u32 dd = (lt >> (28 - 4 * i)) & 15; b[m++] = (u8)(dd < 10 ? '0' + dd : 'a' + dd - 10); }
        b[m++] = ' '; for (int i = 0; l[i] && i < 90; i++) b[m++] = l[i];
        { s32 hp_ = *(s32 *)(g_m1 + 0x64), ht_ = *(s32 *)(g_m1 + 0x68), hs_ = *(s32 *)(g_m1 + 0x60);
          s32 vv[3] = { hs_, hp_ + (hs_ == 1 ? (s32)(now - (u32)ht_) : 0), (s32)(now - g_lastask) };
          for (int j = 0; j < 3; j++) { s32 x = vv[j]; b[m++] = ' '; if (x < 0) { b[m++] = '-'; x = -x; }
            u8 tmp[12]; int k = 0; do { u32 r; x = (s32)udiv((u32)x, 10, &r); tmp[k++] = (u8)('0' + r); } while (x && k < 11);
            while (k) b[m++] = tmp[--k]; } }
        b[m++] = 13; b[m++] = 10;
        H f = F(H (*)(const u16 *, u32, u32, void *, u32, u32, H), iCreateFileW)(s_pd, 0x40000000u, 0, 0, g_dgdbg ? 4 : 2, 0x80, 0);
        if (f != (H)-1) { F(u32 (*)(H, s32, s32 *, u32), iSetFilePointer)(f, 0, 0, 2); F(int (*)(H, const void *, u32, u32 *, void *), iWriteFile)(f, b, m, &w, 0); F(int (*)(H), iCloseHandle)(f); }
        g_dgdbg++;
      }
    }
  }
  F(int (*)(H), iCloseHandle)(hp);
}

static void upscale2(void);
static int load_hgv(int advance);
static void render(void) {
  u32 now = F(u32 (*)(void), iGetTickCount)();
  /* next video frame */
  if (g_hgv) {                 /* compressed video: whole file in RAM, apply the next delta in place */
    if (g_vstarted) {
      u32 nx = g_cur + 1 >= g_nframe ? 0 : g_cur + 1;
      if (g_half) { if (hgv_apply(g_small, 400u * 240u, g_vdat + g_voff[1 + nx], g_vend)) { g_cur = nx; upscale2(); } else g_hgv = 0; }
      else if (hgv_apply(g_frame, NPX, g_vdat + g_voff[1 + nx], g_vend)) g_cur = nx; else g_hgv = 0;   /* bad data: freeze */
    }
    g_vstarted = 1;
  } else if (g_bgf) {
    /* Unbuffered read (no file cache: the cache kept every frame in RAM and starved the unit, 2026-12-11).
       Frame k starts at 1040 + k*NPX = 1024 + k*NPX + 16, so read NPX+512 from the 512-aligned 1024 + k*NPX. */
    if (g_cur >= g_nframe) g_cur = 0;
    F(u32 (*)(H, s32, s32 *, u32), iSetFilePointer)(g_bgf, 1024 + g_cur * NPX, 0, 0);
    g_got = 0;
    F(int (*)(H, void *, u32, u32 *, void *), iReadFile)(g_bgf, g_rbuf, NPX + 512, &g_got, 0);
    if (g_got < NPX + 16 && !g_buffered) {   /* unbuffered read refused (sector size?): fall back to normal reads */
      F(int (*)(H), iCloseHandle)(g_bgf); g_buffered = 1;
      g_bgf = F(H (*)(const u16 *, u32, u32, void *, u32, u32, H), iCreateFileW)(s_bg, 0x80000000u, 1, 0, 3, 0x80, 0);
      if (g_bgf == (H)-1) g_bgf = 0;
      if (g_bgf) {
        F(u32 (*)(H, s32, s32 *, u32), iSetFilePointer)(g_bgf, 1024 + g_cur * NPX, 0, 0);
        F(int (*)(H, void *, u32, u32 *, void *), iReadFile)(g_bgf, g_rbuf, NPX + 512, &g_got, 0);
      }
    }
    g_cur++;
  }
  if (now - g_lastread > 500) {
    g_lastread = now; read_song();
    if (g_s.state >= 0) {
      int same = 1; for (int i = 0; i < 8; i++) if (g_lasttitle[i] != g_s.title[i]) same = 0;
      if (!same) { for (int i = 0; i < 8; i++) g_lasttitle[i] = g_s.title[i]; g_titlechg = now; }
      read_dgps(now);
    }
  }
  struct song v = g_s;
  /* the module's own position, if it is fresh (< 6 s) and came after the last song change HOME saw */
  if (g_dgpos >= 0 && now - g_dgtick < 6000 && (s32)(g_dgtick - g_titlechg) >= 0) {
    v.pos = g_dgpos; if (g_dgstate == 1) v.pos += (s32)(now - g_dgtick);
  } else if (v.state == 1) v.pos += (s32)(now - (u32)g_tick);
  if (v.len > 0 && v.pos > v.len) v.pos = v.len;
  if (v.pos < 0) v.pos = 0;
  if (v.state < 0 || !v.phone) { v.signal = v.battery = -1; }
  F(void (*)(u16 *), iGetLocalTime)(g_st);
  u32 mins = (u32)g_st[4] * 60 + g_st[5] + 120, md, mm; udiv(mins, 1440, &md);
  v.hour = udiv(md, 60, &mm); v.min = mm;
  ui_render(g_bits, g_frame, g_lut, g_ovc, g_ova, &v);
}

/* ---- compressed backgrounds player_bg1..9.hgv. advance = 0: the one used last time (player_bg.cur),
   advance = 1: the next one (tap on the video). The whole file is read into RAM unbuffered, 64 KB at a time,
   and the previous one is freed, so nothing piles up in the file cache. Returns 1 if a video is loaded. ---- */
static void upscale2(void) {          /* 400x240 -> 800x480 */
  for (u32 y = 0; y < 240; y++) {
    const u8 *s = g_small + y * 400; u8 *d0 = g_frame + y * 2 * 800, *d1 = d0 + 800;
    for (u32 x = 0; x < 400; x++) { u8 v = s[x]; d0[2 * x] = d0[2 * x + 1] = d1[2 * x] = d1[2 * x + 1] = v; }
  }
}
static int load_hgv(int advance) {
  H (*cf)(const u16 *, u32, u32, void *, u32, u32, H) = F(H (*)(const u16 *, u32, u32, void *, u32, u32, H), iCreateFileW);
  int (*rf)(H, void *, u32, u32 *, void *) = F(int (*)(H, void *, u32, u32 *, void *), iReadFile);
  void *(*la)(u32, u32) = F(void *(*)(u32, u32), iLocalAlloc);
  u8 have[10]; int n = 0, cur = 0, pick = 0;
  for (int k = 1; k <= 9; k++) {
    s_hgv[22] = (u16)('0' + k);
    H t = cf(s_hgv, 0x80000000u, 1, 0, 3, 0x80, 0);
    if (t != (H)-1) { F(int (*)(H), iCloseHandle)(t); have[n++] = (u8)k; }
  }
  if (!n) return 0;
  u8 cb[4] = {0}; H t = cf(s_cur, 0x80000000u, 1, 0, 3, 0x80, 0);
  if (t != (H)-1) { rf(t, cb, 1, &g_got, 0); F(int (*)(H), iCloseHandle)(t); cur = cb[0] - '0'; }
  pick = have[0];
  if (advance) { for (int j = 0; j < n; j++) if (have[j] > cur) { pick = have[j]; break; } }
  else { for (int j = 0; j < n; j++) if (have[j] == cur) { pick = cur; break; } }
  if (advance && pick == cur && g_hgv) return 1;                 /* only one video: nothing to switch to */
  /* free the old one first, so two never sit in RAM together */
  if (g_vmem) { F(void *(*)(void *), iLocalFree)(g_vmem); g_vmem = 0; }
  g_hgv = 0; g_vstarted = 0;
  /* try the picked one; if it can't load (not enough RAM, e.g. navigation running), try the next ones in turn,
     so a tap never leaves the player without a video (2026-12-11, v11) */
  int j0 = 0; for (int j = 0; j < n; j++) if (have[j] == pick) j0 = j;
  for (int tries = 0; tries < n && !g_hgv; tries++) {
    int jj = j0 + tries; if (jj >= n) jj -= n; pick = have[jj];
    s_hgv[22] = (u16)('0' + pick);
    for (int pass = 0; pass < 2 && !g_hgv; pass++) {     /* pass 0 unbuffered (no file cache), pass 1 normal */
      H v = cf(s_hgv, 0x80000000u, 1, 0, 3, pass ? 0x80 : 0x80 | 0x20000000u, 0);
      if (v == (H)-1) continue;
      g_got = 0; rf(v, g_rbuf, 512, &g_got, 0);
      u32 *h = (u32 *)g_rbuf;
      if (g_got == 512 && h[0] == 0x32564748u && h[1] > 0 && h[1] < 2000) {   /* "HGV2" */
        u32 nf = h[1], per = h[2], dsz = h[3];
        u32 dstart = (1040 + 4 * (nf + 1) + 511) & ~511u, total = dstart + dsz;
        u8 *m = la(0, total + 512);
        if (m) {
          u8 *a = (u8 *)(((u32)m + 511) & ~511u);
          F(u32 (*)(H, s32, s32 *, u32), iSetFilePointer)(v, 0, 0, 0);
          u32 got = 0;                                          /* 64 KB chunks: big unbuffered reads get refused */
          while (got < total) {
            u32 c = total - got > 65536 ? 65536 : total - got; g_got = 0;
            if (!rf(v, a + got, c, &g_got, 0) || !g_got) break;
            got += g_got;
          }
          g_dbg[0] = (u8)('0' + pass); g_dbg[1] = got == total ? 'Y' : 'N';
          if (got == total) {
            for (int i = 0; i < 256; i++) g_lut[i] = C565(a[16 + i * 4 + 2], a[16 + i * 4 + 1], a[16 + i * 4]);
            g_voff = (const u32 *)(a + 1040); g_vdat = a + dstart; g_vend = a + total;
            g_nframe = nf; g_hdr[1] = per & 0xFFFF; g_half = (per >> 16) & 1; g_cur = 0;
            u8 *fb = g_half ? g_small : g_frame; u32 np = g_half ? 400u * 240u : NPX;
            if (fb) {
              for (u32 i = 0; i < np; i++) fb[i] = 0;
              if (hgv_apply(fb, np, g_vdat + g_voff[0], g_vend)) { g_hgv = 1; g_vmem = m; if (g_half) upscale2(); }
            }
          }
          if (!g_hgv) F(void *(*)(void *), iLocalFree)(m);
        }
      }
      F(int (*)(H), iCloseHandle)(v);
    }
  }
  if (g_hgv && pick != cur) {
    cb[0] = (u8)('0' + pick);
    t = cf(s_cur, 0x40000000u, 0, 0, 2, 0x80, 0);
    if (t != (H)-1) { F(int (*)(H, const void *, u32, u32 *, void *), iWriteFile)(t, cb, 1, &g_got, 0); F(int (*)(H), iCloseHandle)(t); }
  }
  return g_hgv;
}

static void present(H dc) { F(int (*)(H, int, int, int, int, H, int, int, u32), iBitBlt)(dc, 0, 0, W, HH, g_mem, 0, 0, 0x00CC0020u); }

static void tap_home(s32 x, s32 y) {
  H hw = F(H (*)(const u16 *, const u16 *), iFindWindowW)(s_home, 0);
  if (!hw) return;
  u32 lp = (u32)x | ((u32)y << 16);
  F(int (*)(H, u32, u32, u32), iPostMessageW)(hw, 0x201, 1, lp);
  F(int (*)(H, u32, u32, u32), iPostMessageW)(hw, 0x202, 0, lp);
}

static int in(s32 x, s32 y, s32 x0, s32 y0, s32 x1, s32 y1) { return x >= x0 && x < x1 && y >= y0 && y < y1; }
static int near(s32 x, s32 y, s32 cx, s32 cy, s32 r) { return (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r * r; }

static s32 wndproc(H hw, u32 m, u32 wp, u32 lp) {
  if (m == 0x113) { H dc = F(H (*)(H), iGetDC)(hw); render(); present(dc); F(int (*)(H, H), iReleaseDC)(hw, dc); return 0; }
  if (m == 0x0F) { H dc = F(H (*)(H, void *), iBeginPaint)(hw, g_ps); present(dc); F(int (*)(H, void *), iEndPaint)(hw, g_ps); return 0; }
  if (m == 0x14) return 1;
  if (m == 0x202) {
    s32 x = (s32)(lp & 0xffff), y = (s32)(lp >> 16);
    s32 nav = 0;
    if (in(x, y, 14, 28, 120, 76)) nav = -1;                      /* HOME pill: back */
    else if (near(x, y, 331, 381, 26)) tap_home(316, 395);        /* previous: press HOME's own button (proven) */
    else if (near(x, y, 399, 381, 32)) { tap_home(380, 395); g_s.state = g_s.state == 1 ? 2 : 1; } /* play/pause via HOME */
    else if (near(x, y, 469, 381, 26)) tap_home(440, 395);        /* next via HOME */
    else if (in(x, y, 216, 428, 322, 470)) nav = 1;               /* Navigation */
    else if (in(x, y, 322, 428, 404, 470)) nav = 2;               /* Phone */
    else if (in(x, y, 486, 428, 586, 470)) nav = 3;               /* All Apps */
    else if ((y >= 90 && y < 305) || (y >= 350 && y < 420 && (x < 290 || x > 510))) {   /* the video itself */
      if (load_hgv(1)) F(u32 (*)(H, u32, u32, void *), iSetTimer)(hw, 1, g_hdr[1] ? g_hdr[1] : 100, 0);
    }
    if (nav) {
      F(int (*)(H), iDestroyWindow)(hw);
      if (nav == 1) tap_home(584, 395); else if (nav == 2) tap_home(670, 395); else if (nav == 3) tap_home(755, 395);
    }
    return 0;
  }
  if (m == 2) { F(void (*)(int), iPostQuitMessage)(0); return 0; }
  return F(s32 (*)(H, u32, u32, u32), iDefWindowProcW)(hw, m, wp, lp);
}

int start(H inst, H prev, H cmd, int show) {
  F(H (*)(void *, int, const u16 *), iCreateMutexW)(0, 0, s_mutex);
  if (F(u32 (*)(void), iGetLastError)() == 183) {
    H hw = F(H (*)(const u16 *, const u16 *), iFindWindowW)(s_cls, 0);
    if (hw) F(int (*)(H), iSetForegroundWindow)(hw);
    return 0;
  }
  void *(*la)(u32, u32) = F(void *(*)(u32, u32), iLocalAlloc);
  u8 *raw = la(0x40, NPX + 1024); if (!raw) return 1;
  g_rbuf = (u8 *)(((u32)raw + 511) & ~511u); g_frame = g_rbuf + 16;
  g_ovc = la(0x40, NPX * 2); g_ova = la(0x40, NPX);
  if (!g_frame || !g_ovc || !g_ova) return 1;
  H (*cf)(const u16 *, u32, u32, void *, u32, u32, H) = F(H (*)(const u16 *, u32, u32, void *, u32, u32, H), iCreateFileW);
  int (*rf)(H, void *, u32, u32 *, void *) = F(int (*)(H, void *, u32, u32 *, void *), iReadFile);
  H u = cf(s_ui, 0x80000000u, 1, 0, 3, 0x80, 0);
  if (u != (H)-1) { rf(u, g_ovc, NPX * 2, &g_got, 0); rf(u, g_ova, NPX, &g_got, 0); F(int (*)(H), iCloseHandle)(u); }
  g_small = la(0x40, 400 * 240);
  load_hgv(0);
  { static const u16 s_dbg[] = u"\\DiskA3\\home\\player_bg.dbg";
    H t = cf(s_dbg, 0x40000000u, 0, 0, 2, 0x80, 0);
    if (t != (H)-1) { F(int (*)(H, const void *, u32, u32 *, void *), iWriteFile)(t, g_dbg, 4, &g_got, 0); F(int (*)(H), iCloseHandle)(t); } }
  if (!g_hgv) g_bgf = cf(s_bg, 0x80000000u, 1, 0, 3, 0x80 | 0x20000000u /* FILE_FLAG_NO_BUFFERING */, 0);
  else g_bgf = (H)-1;
  if (g_bgf == (H)-1 && !g_hgv) g_bgf = cf(s_bg, 0x80000000u, 1, 0, 3, 0x80, 0);
  if (g_bgf == (H)-1) g_bgf = 0;
  if (g_bgf) {
    g_got = 0; rf(g_bgf, g_rbuf, 1536, &g_got, 0);            /* header 16 + palette 1024, whole sectors */
    if (g_got < 1040) {                                          /* unbuffered refused: reopen normally */
      F(int (*)(H), iCloseHandle)(g_bgf); g_buffered = 1;
      g_bgf = cf(s_bg, 0x80000000u, 1, 0, 3, 0x80, 0);
      if (g_bgf == (H)-1) g_bgf = 0;
      g_got = 0; if (g_bgf) rf(g_bgf, g_rbuf, 1536, &g_got, 0);
    }
    if (g_got >= 1040) {
      u32 *h = (u32 *)g_rbuf; g_hdr[0] = h[0]; g_hdr[1] = h[1]; g_hdr[2] = h[2]; g_hdr[3] = h[3];
      const u8 *pal = g_rbuf + 16;
      for (int i = 0; i < 256; i++) g_lut[i] = C565(pal[i * 4 + 2], pal[i * 4 + 1], pal[i * 4]);
      g_nframe = g_hdr[0];
    } else if (g_bgf) { F(int (*)(H), iCloseHandle)(g_bgf); g_bgf = 0; }
  }
  u32 period = (g_bgf || g_hgv) && g_hdr[1] ? g_hdr[1] : 100;
  /* back buffer: 800x480 RGB565 top-down DIB */
  g_bmi[0] = 40; g_bmi[1] = W; g_bmi[2] = (u32)(-HH); g_bmi[3] = 1 | (16 << 16); g_bmi[4] = 3;
  g_bmi[10] = 0xF800; g_bmi[11] = 0x07E0; g_bmi[12] = 0x001F;
  H scr = F(H (*)(H), iGetDC)(0);
  g_mem = F(H (*)(H), iCreateCompatibleDC)(scr);
  H bmp = F(H (*)(H, void *, u32, void **, H, u32), iCreateDIBSection)(scr, g_bmi, 0, (void **)&g_bits, 0, 0);
  F(int (*)(H, H), iReleaseDC)(0, scr);
  if (!bmp || !g_bits) return 2;
  F(H (*)(H, H), iSelectObject)(g_mem, bmp);
  { H ff = cf(s_fonts, 0x80000000u, 1, 0, 3, 0x80, 0); if (ff == (H)-1) return 4;
    u8 *fb = la(0x40, 600000); rf(ff, fb, 600000, &g_got, 0); F(int (*)(H), iCloseHandle)(ff);
    g_fb = fb; ufw_tab = rd32(fb + 6); ufw_blob = rd32(fb + 10); }
  { const u16 *pn = u"Madi's iPhone"; int i = 0; while (pn[i]) { g_s.phone_name[i] = pn[i]; i++; } g_s.phone_name[i] = 0; }
  { const u16 *l3 = u"Bluetooth Audio"; int i = 0; while (l3[i]) { g_s.line3[i] = l3[i]; i++; } g_s.line3[i] = 0; }
  g_wc[1] = (u32)wndproc; g_wc[4] = (u32)inst; g_wc[9] = (u32)s_cls;
  F(u16 (*)(void *), iRegisterClassW)(g_wc);
  read_song();
  render();
  g_wnd = F(H (*)(u32, const u16 *, const u16 *, u32, int, int, int, int, H, H, H, void *), iCreateWindowExW)(
      8, s_cls, s_cls, 0x90000000u, 0, 0, W, HH, 0, 0, inst, 0);
  if (!g_wnd) return 3;
  F(int (*)(H, H, int, int, int, int, u32), iSetWindowPos)(g_wnd, (H)-1, 0, 0, W, HH, 0x40);
  F(int (*)(H), iSetForegroundWindow)(g_wnd);
  F(u32 (*)(H, u32, u32, void *), iSetTimer)(g_wnd, 1, period, 0);
  while (F(int (*)(void *, H, u32, u32), iGetMessageW)(g_msg, 0, 0, 0) > 0) {
    F(int (*)(void *), iTranslateMessage)(g_msg);
    F(s32 (*)(void *), iDispatchMessageW)(g_msg);
  }
  if (g_bgf) F(int (*)(H), iCloseHandle)(g_bgf);
  return 0;
}
