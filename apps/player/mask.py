import sys
W,H,s=int(sys.argv[1]),int(sys.argv[2]),int(sys.argv[3])  # s = 800/W
sm=lambda t: t*t*(3-2*t)
cl=lambda t: max(0.0,min(1.0,t))
K=bytearray()
for yy in range(H):
    y=yy*s+(s-1)/2
    ky=(1-0.6*sm(cl((y-250)/230)))*(0.7+0.3*sm(cl(y/90)))
    for xx in range(W):
        x=xx*s+(s-1)/2
        kx=0.2+0.8*sm(cl((x-20)/520))
        K.append(min(255,int(max(0.12,kx*ky)*256)))
open(sys.argv[4],'wb').write(b'P5 %d %d 255\n'%(W,H)+K)
