# Removes the flat background (#0d101e) of an 8-bit RGB PNG: flood fill from the borders over pixels near the
# background colour, soft alpha on the anti-aliased edge (colour un-mixed from the background). Pure Python.
import zlib, struct, sys
from collections import deque
def leggi(p):
    d=open(p,'rb').read(); i=8; idat=b''
    while i<len(d):
        n,=struct.unpack('>I',d[i:i+4]); t=d[i+4:i+8]; c=d[i+8:i+8+n]; i+=12+n
        if t==b'IHDR': w,h,bd,ct=struct.unpack('>IIBB',c[:10])
        elif t==b'IDAT': idat+=c
    assert bd==8 and ct==2
    raw=zlib.decompress(idat); bpp=3; st=w*bpp; out=[]; prev=bytearray(st); k=0
    for y in range(h):
        f=raw[k]; k+=1; line=bytearray(raw[k:k+st]); k+=st
        for x in range(st):
            a=line[x-bpp] if x>=bpp else 0; b=prev[x]; c=prev[x-bpp] if x>=bpp else 0
            if f==1: line[x]=(line[x]+a)&255
            elif f==2: line[x]=(line[x]+b)&255
            elif f==3: line[x]=(line[x]+(a+b)//2)&255
            elif f==4:
                pa=abs(b-c); pb=abs(a-c); pc=abs(a+b-2*c)
                line[x]=(line[x]+(a if pa<=pb and pa<=pc else b if pb<=pc else c))&255
        out.append(line); prev=line
    return w,h,out
def scrivi(p,w,h,px):
    raw=b''.join(b'\0'+bytes(r) for r in px)
    ch=lambda t,c: struct.pack('>I',len(c))+t+c+struct.pack('>I',zlib.crc32(t+c)&0xffffffff)
    open(p,'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+ch(b'IDAT',zlib.compress(raw,9))+ch(b'IEND',b''))
w,h,img=leggi(sys.argv[1]); BG=(13,16,30)
# Text zone (argv[3] = 'y>=N' or 'x>=N'): its enclosed holes (the O) are background too; the symbol's dark inner square is not.
zona=sys.argv[3] if len(sys.argv)>3 else ''
dist=lambda r,g,b: max(abs(r-BG[0]),abs(g-BG[1]),abs(b-BG[2]))
fuori=[[0]*w for _ in range(h)]; q=deque()
for x in range(w):
    for y in (0,h-1): q.append((x,y))
for y in range(h):
    for x in (0,w-1): q.append((x,y))
for y in range(h):
    for x in range(w):
        if zona and eval(zona): q.append((x,y))
while q:
    x,y=q.popleft()
    if fuori[y][x]: continue
    r,g,b=img[y][3*x:3*x+3]
    if dist(r,g,b)>10: continue
    fuori[y][x]=1
    for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
        nx,ny=x+dx,y+dy
        if 0<=nx<w and 0<=ny<h and not fuori[ny][nx]: q.append((nx,ny))
out=[]
for y in range(h):
    row=bytearray()
    for x in range(w):
        r,g,b=img[y][3*x:3*x+3]
        if fuori[y][x]: row+=bytes((0,0,0,0)); continue
        viz=any(0<=x+dx<w and 0<=y+dy<h and fuori[y+dy][x+dx] for dx in (-1,0,1) for dy in (-1,0,1))
        a=255
        if viz:  # edge pixel: alpha from how far it is from the background, colour un-mixed
            a=max(0,min(255,int(255*max(abs(r-BG[0])/max(1,255-BG[0]) if r>BG[0] else 0,abs(g-BG[1])/max(1,255-BG[1]) if g>BG[1] else 0,abs(b-BG[2])/max(1,255-BG[2]) if b>BG[2] else 0)*1.0)))
            if a>0:
                f=a/255; r,g,b=[max(0,min(255,int((v-c*(1-f))/f))) for v,c in ((r,BG[0]),(g,BG[1]),(b,BG[2]))]
        row+=bytes((r,g,b,a))
    out.append(row)
scrivi(sys.argv[2],w,h,out); print('ok',w,h)
