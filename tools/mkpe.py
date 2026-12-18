# Build a WinCE ARM PE (machine 0x1C0, subsystem 9, base 0x10000, no relocs) from C.
# usage: mkpe.py out.exe src.c IMPORT1 IMPORT2 ...   (all from COREDLL.dll, by name)
import sys, struct, subprocess, os
out, src, imps = sys.argv[1], sys.argv[2], sys.argv[3:]
BASE=0x10000; TEXT=0x1000
CF=['clang','--target=armv5te-none-eabi','-marm','-mfloat-abi=soft','-O2','-ffreestanding','-fno-builtin',
    '-fshort-wchar','-fno-exceptions','-fno-unwind-tables','-fno-asynchronous-unwind-tables','-c',src,'-o','t.o']
subprocess.check_call(CF)
IMPSZ=0x400
def link(iat):
    open('t.ld','w').write(f"""ENTRY(entry)
SECTIONS {{ . = {BASE+TEXT+IMPSZ:#x}; .text : {{ *(.text.entry) *(.text*) *(.rodata*) *(.data*) }} .bss : {{ __bss_start = .; *(.bss*) *(COMMON) __bss_end = .; }}
/DISCARD/ : {{ *(.ARM.exidx*) *(.ARM.attributes) *(.comment) }} }}""")
    subprocess.check_call(['ld.lld','-T','t.ld','--defsym=IAT=%#x'%iat,'t.o','-o','t.elf','-static','-nostdlib'])
    subprocess.check_call(['llvm-objcopy','-O','binary','-j','.text','t.elf','t.bin'])
    out=subprocess.check_output(['llvm-readelf','-S','t.elf']).decode()
    bss=[l for l in out.splitlines() if ' .bss ' in l]
    global BSSEND; BSSEND=0
    if bss:
        f=bss[0].split(); i=f.index('.bss'); BSSEND=int(f[i+2],16)+int(f[i+4],16)-BASE
    return open('t.bin','rb').read()
idata_rva=TEXT
code=link(BASE+idata_rva)
# import section: IAT first (at idata_rva), then ILT, desc, names
n=len(imps); iat_rva=idata_rva; ilt_rva=iat_rva+4*(n+1); desc_rva=ilt_rva+4*(n+1)
names_rva=desc_rva+40; hint=b''; offs=[]
for s in imps:
    offs.append(names_rva+len(hint)); e=b'\0\0'+s.encode()+b'\0'
    if len(e)&1: e+=b'\0'
    hint+=e
dll_rva=names_rva+len(hint); hint+=b'COREDLL.dll\0'
thunks=b''.join(struct.pack('<I',o) for o in offs)+b'\0'*4
idata=thunks+thunks+struct.pack('<IIIII',ilt_rva,0,0,dll_rva,iat_rva)+b'\0'*20+hint
assert len(idata)<=IMPSZ
body=idata+bytes(((i*29+7)&255)|1 for i in range(IMPSZ-len(idata)))+code
raw=(len(body)+0x1FF)&~0x1FF; vsz=(max(len(body),BSSEND-TEXT)+0xFFF)&~0xFFF
# NOTE: this junk padding overlaps the start of .bss, so statics are NOT zero at start.
# Programs must clear .bss themselves: extern char __bss_start[],__bss_end[]; memset(...) first thing in entry.
# (VNCV 0.2 crashed on the car on 14 Dec 2026 because of this.)
body+=bytes(((i*53+3)&255)|1 for i in range(raw-len(body)))
entry=TEXT+IMPSZ
hdr=bytearray(((i*37+11)&255)|1 for i in range(0x200))
hdr[0:2]=b'MZ'; hdr[2:0x3c]=bytes(range(65,65+58)); struct.pack_into('<I',hdr,0x3c,0x80)
coff=struct.pack('<4sHHIIIHH',b'PE\0\0',0x1C0,1,0,0,0,0xE0,0x010F)
opt=struct.pack('<HBBIIIIIIIIIHHHHHHIIIIHHIIIIII',0x10B,2,0,raw,0,0,entry,TEXT,TEXT,BASE,0x1000,0x200,4,0,0,0,3,0,0,TEXT+vsz,0x200,0,9,0,0x10000,0x1000,0x100000,0x1000,0,16)
dirs=[(0,0)]*16; dirs[1]=(desc_rva,40); dirs[12]=(iat_rva,4*(n+1))
opt+=b''.join(struct.pack('<II',*d) for d in dirs)
sec=struct.pack('<8sIIIIIIHHI',b'.text',vsz,TEXT,raw,0x200,0,0,0,0,0xE00000E0)
h=coff+opt+sec; hdr[0x80:0x80+len(h)]=h
open(out,'wb').write(bytes(hdr)+body)
print(out,len(hdr)+len(body),'bytes; imports',imps)
