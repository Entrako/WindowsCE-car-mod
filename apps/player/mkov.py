import struct
W,H=800,480
d=bytearray(open('ov.rgb','rb').read()); ph=open('dp.rgb','rb').read()
def setpx(x,y,c): d[(y*W+x)*3:(y*W+x)*3+3]=bytes(c)
def get(x,y): return tuple(d[(y*W+x)*3:(y*W+x)*3+3])
prof={y:get(600,y) for y in range(310,342)}
for y in range(310,342):
    for x in range(60,460): setpx(x,y,prof[y])
for (x0,x1) in ((60,100),(660,740)):
    for y in range(333,349):
        for x in range(x0,x1): setpx(x,y,(0,0,0))
for y in range(370,393):
    l=get(388,y); r=get(411,y)
    for x in range(389,411):
        t=(x-389)/22; setpx(x,y,tuple(int(l[i]*(1-t)+r[i]*t) for i in range(3)))
c=bytearray(W*H*2); a=bytearray(W*H)
for i in range(W*H):
    r,g,b=d[i*3:i*3+3]; mx=max(r,g,b); mn=min(r,g,b)
    if mx<=3 or (mx-mn<8 and mx<14): continue
    y=i//W
    glass = y<82 or y>=428
    if mx-mn<8: al=(min(9,mx*9//28) if glass else min(24,mx*24//28))
    else: al=min(8,mx*8//120)
    a[i]=al
    struct.pack_into('<H',c,i*2,((r>>3)<<11)|((g>>2)<<5)|(b>>3))
# Bluetooth icons from the designer's photo version (white on the dark bar): add as white with coverage
def icon(x0,x1,y0,y1,lo=95):
    for y in range(y0,y1):
        for x in range(x0,x1):
            j=(y*W+x)*3; v=min(ph[j:j+3])
            cov=max(0,min(255,(v-lo)*255//(235-lo)))
            if cov:
                i=y*W+x; old=struct.unpack_from('<H',c,i*2)[0]
                R=min(31,(old>>11)+(cov*31>>8)); G=min(63,((old>>5)&63)+(cov*63>>8)); B=min(31,(old&31)+(cov*31>>8))
                struct.pack_into('<H',c,i*2,(R<<11)|(G<<5)|B)
icon(762,776,44,60)   # big BT symbol right
icon(361,372,57,70)   # small BT disc before "Bluetooth Audio"
open('player_ui.bin','wb').write(c+a)
