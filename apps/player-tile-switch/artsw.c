typedef unsigned short wchar; typedef void* H; typedef unsigned int U;
extern void *IAT[];
enum{iCreateFileW,iReadFile,iCloseHandle,iGetFileSize,iSetFilePointer,iFindWindowW,iIsWindowVisible,iWindowFromPoint,
 iCreateWindowExW,iRegisterClassW,iDefWindowProcW,iShowWindow,iSetWindowPos,iGetDC,iReleaseDC,iBeginPaint,iEndPaint,
 iCreateCompatibleDC,iCreateDIBSection,iSelectObject,iBitBlt,iPeekMessageW,iDispatchMessageW,iSleep,iCreateMutexW,iGetLastError,iGetParent,iWriteFile};
#define F(i,T) ((T)IAT[i])
typedef struct{int x,y;}PT; typedef struct{H hwnd;U msg;U wp;int lp;U time;PT pt;}MSG;
typedef struct{U style;void*proc;int ce,we;H inst,icon,cur,bg;const wchar*menu,*cls;}WNDCLASS;
typedef struct{H hdc;int erase;int l,t,r,b;int restore,incupd;char rgb[32];}PS;
typedef struct{U size;int w,h;unsigned short planes,bpp;U comp,isz;int xp,yp;U used,imp;U masks[3];}BMI;
void *memset(void*d,int c,U n){char*p=d;while(n--)*p++=c;return d;}
void *memcpy(void*d,const void*s,U n){char*p=d;const char*q=s;while(n--)*p++=*q++;return d;}
#define X0 30
#define Y0 358
#define W 83
static H g_wnd, g_home, g_mem; static int g_mode, g_shown; static U g_last;
static unsigned char buf[4096]; static unsigned char img[8+512+W*W+16];
static const wchar LOG[]=u"\\DiskA3\\home\\home.log", PIC[]=u"\\DiskA3\\home\\art2.p8", CLS[]=u"MadiArtSwap", HCLS[]=u"MadiHome";
static int WndProc(H h,U m,U wp,int lp){
  if(m==15){PS ps; H dc=F(iBeginPaint,H(*)(H,PS*))(h,&ps); F(iBitBlt,int(*)(H,int,int,int,int,H,int,int,U))(dc,0,0,W,W,g_mem,0,0,0x00CC0020); F(iEndPaint,int(*)(H,PS*))(h,&ps); return 0;}
  if(m==0x201){g_mode=0; return 0;}
  return F(iDefWindowProcW,int(*)(H,U,U,int))(h,m,wp,lp);
}
static U fsize(void){ H f=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(LOG,0x80000000,3,0,3,0,0); if(f==(H)-1)return 0;
  U s=F(iGetFileSize,U(*)(H,U*))(f,0); F(iCloseHandle,int(*)(H))(f); return s; }
static int logtap(void){ /* new lines in home.log contain: tap: "art" */
  H f=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(LOG,0x80000000,3,0,3,0,0); if(f==(H)-1)return 0;
  U s=F(iGetFileSize,U(*)(H,U*))(f,0); int hit=0;
  if(s<g_last) g_last=s;
  if(s>g_last){ U from=g_last; if(s-from>4000)from=s-4000; F(iSetFilePointer,U(*)(H,int,int*,U))(f,from,0,0);
    U n=0; F(iReadFile,int(*)(H,void*,U,U*,void*))(f,buf,s-from,&n,0); g_last=from+n;
    static const char k[]="tap: music_art "; for(U i=0;i+15<=n;i++){U j=0; while(j<15&&buf[i+j]==k[j])j++; if(j==15)hit=1;} }
  F(iCloseHandle,int(*)(H))(f); return hit; }
static int homeOnTop(void){
  g_home=F(iFindWindowW,H(*)(const wchar*,const wchar*))(HCLS,0); if(!g_home) return 0;
  if(!F(iIsWindowVisible,int(*)(H))(g_home)) return 0;
  H w=F(iWindowFromPoint,H(*)(int,int))(200,300);   /* a spot on the home screen away from the tile */
  for(int i=0;w&&i<8;i++){ if(w==g_home) return 1; w=F(iGetParent,H(*)(H))(w);} return 0; }
__attribute__((section(".text.entry"))) int entry(H inst,H prev,const wchar*cmd,int show){
  F(iCreateMutexW,H(*)(void*,int,const wchar*))(0,0,CLS); if(F(iGetLastError,U(*)(void))()==183) return 9;
  H f=F(iCreateFileW,H(*)(const wchar*,U,U,void*,U,U,H))(PIC,0x80000000,1,0,3,0,0); if(f==(H)-1) return 2;
  U n=0; F(iReadFile,int(*)(H,void*,U,U*,void*))(f,img,sizeof img,&n,0); F(iCloseHandle,int(*)(H))(f);
  if(n<8+512+W*W) return 3;
  BMI bi; memset(&bi,0,sizeof bi); bi.size=40; bi.w=W; bi.h=-W; bi.planes=1; bi.bpp=16; bi.comp=3; bi.masks[0]=0xF800; bi.masks[1]=0x07E0; bi.masks[2]=0x001F;
  H sdc=F(iGetDC,H(*)(H))(0); unsigned short*bits=0;
  H bmp=F(iCreateDIBSection,H(*)(H,BMI*,U,void**,H,U))(sdc,&bi,0,(void**)&bits,0,0);
  g_mem=F(iCreateCompatibleDC,H(*)(H))(sdc); F(iReleaseDC,int(*)(H,H))(0,sdc); if(!bmp||!bits) return 4;
  F(iSelectObject,H(*)(H,H))(g_mem,bmp);
  unsigned short*pal=(unsigned short*)(img+8); unsigned char*ix=img+8+512; int stride=(W*2+3)/4*2;
  for(int y=0;y<W;y++)for(int x=0;x<W;x++) bits[y*stride+x]=pal[ix[y*W+x]];
  WNDCLASS wc; memset(&wc,0,sizeof wc); wc.proc=(void*)WndProc; wc.inst=inst; wc.cls=CLS;
  F(iRegisterClassW,int(*)(WNDCLASS*))(&wc);
  g_wnd=F(iCreateWindowExW,H(*)(U,const wchar*,const wchar*,U,int,int,int,int,H,H,H,void*))(0x08000008,CLS,CLS,0x80000000,X0,Y0,W,W,0,0,inst,0);
  if(!g_wnd) return 5;
  g_last=fsize();
  MSG msg;
  for(;;){
    while(F(iPeekMessageW,int(*)(MSG*,H,U,U,U))(&msg,0,0,0,1)) F(iDispatchMessageW,int(*)(MSG*))(&msg);
    if(logtap()) g_mode=1;
    int want = g_mode && homeOnTop();
    if(want){ /* keep above the home screen */
      if(!g_shown || F(iWindowFromPoint,H(*)(int,int))(X0+41,Y0+41)!=g_wnd)
      F(iSetWindowPos,int(*)(H,H,int,int,int,int,U))(g_wnd,(H)-1,X0,Y0,W,W,0x0010|0x0040); g_shown=1;
    } else if(g_shown){ F(iShowWindow,int(*)(H,int))(g_wnd,0); g_shown=0; }
    F(iSleep,void(*)(U))(100);
  }
}
