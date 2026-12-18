# tiny linker: one ARM ELF .o (ABS32 relocs only) -> WinCE ARM PE exe, imports from COREDLL by name
import struct, sys
from elftools.elf.elffile import ELFFile
obj, out, entry_sym = sys.argv[1], sys.argv[2], sys.argv[3]
IMPORTS = sys.argv[4].split(',')
e = ELFFile(open(obj, 'rb'))
BASE, SECT = 0x10000, 0x1000
blob = bytearray(); place = {}
def put(data, align=8):
    while len(blob) % align: blob.append(0)
    off = len(blob); blob.extend(data); return off
secs = [s for s in e.iter_sections() if s['sh_flags'] & 2 and s['sh_size'] and not s.name.startswith('.ARM')]
for i, s in enumerate(e.iter_sections()):
    if s in secs: place[i] = put(s.data() if s['sh_type'] != 'SHT_NOBITS' else bytes(s['sh_size']))
# imports
names = b'COREDLL.dll\0'
hn = []
for n in IMPORTS:
    hn.append(put(b'\0\0' + n.encode() + b'\0', 2))
dllname = put(names, 2)
k = len(IMPORTS) + 1
ilt = put(bytes(4 * k), 4); iat = put(bytes(4 * k), 4); desc = put(bytes(40), 4)
rva = lambda off: SECT + off
for j, h in enumerate(hn):
    struct.pack_into('<I', blob, ilt + 4 * j, rva(h)); struct.pack_into('<I', blob, iat + 4 * j, rva(h))
struct.pack_into('<5I', blob, desc, rva(ilt), 0, 0, rva(dllname), rva(iat))
# symbols + relocs
idx = {s.name: i for i, s in enumerate(e.iter_sections())}
symtab = e.get_section_by_name('.symtab')
def symaddr(sym):
    if sym.name == 'IMP': return BASE + rva(iat)
    sh = sym['st_shndx']
    return BASE + rva(place[sh]) + sym['st_value']
for i, s in enumerate(e.iter_sections()):
    if s['sh_type'] != 'SHT_REL': continue
    tgt = s['sh_info']
    if tgt not in place: continue
    for r in s.iter_relocations():
        t = r['r_info_type']; sym = symtab.get_symbol(r['r_info_sym'])
        o = place[tgt] + r['r_offset']
        a = struct.unpack_from('<I', blob, o)[0]
        if t == 2: struct.pack_into('<I', blob, o, (a + symaddr(sym)) & 0xffffffff)
        elif t in (28, 29):
            imm = a & 0xffffff
            if imm & 0x800000: imm -= 0x1000000
            P = BASE + rva(o); v = (symaddr(sym) + (imm << 2) - P) >> 2
            struct.pack_into('<I', blob, o, (a & 0xff000000) | (v & 0xffffff))
        elif t == 40: pass
        else: sys.exit('unhandled reloc %d %s' % (t, sym.name))
ent = [s for s in symtab.iter_symbols() if s.name == entry_sym][0]
entry = rva(place[ent['st_shndx']] + ent['st_value'])
while len(blob) % 0x200: blob.append(0)
vsize = len(blob)
# headers
dos = bytearray(0x80); dos[0:2] = b'MZ'; struct.pack_into('<I', dos, 0x3c, 0x80)
fh = struct.pack('<HHIIIHH', 0x1c0, 1, 0, 0, 0, 224, 0x010f)
dd = [(0, 0)] * 16; dd[1] = (rva(desc), 40); dd[12] = (rva(iat), 4 * k)
opt = struct.pack('<HBBIIIIIIIIIHHHHHHIIIIHHIIIIII', 0x10b, 2, 0, vsize, 0, 0, entry, SECT, SECT, BASE, SECT, 0x200,
                  4, 0, 0, 0, 3, 0, 0, SECT + ((vsize + 0xfff) & ~0xfff), 0x200, 0, 9, 0, 0x10000, 0x1000, 0x100000, 0x1000, 0, 16)
opt += b''.join(struct.pack('<II', *x) for x in dd)
sh = struct.pack('<8sIIIIIIHHI', b'.text', vsize, SECT, vsize, 0x200, 0, 0, 0, 0, 0xE0000060)
hdr = bytes(dos) + b'PE\0\0' + fh + opt + sh
hdr += bytes(0x200 - len(hdr))
open(out, 'wb').write(hdr + bytes(blob))
print('wrote', out, len(hdr) + len(blob), 'entry rva', hex(entry))
