import sys
d, out, cols = sys.argv[1], sys.argv[2], int(sys.argv[3]); names = sys.argv[4:]
def load(n):
    b=open(f"{d}/{n}.ppm",'rb').read(); parts=b.split(b'\n',3); w,h=map(int,parts[1].split()); return w,h,parts[3]
w,h,_=load(names[0]); rows=(len(names)+cols-1)//cols; s=2
W,H=w*cols*s+(cols-1)*4,h*rows*s+(rows-1)*4; buf=bytearray(b'\xff'*(W*H*3))
for k,n in enumerate(names):
    _,_,px=load(n); ox=(k%cols)*(w*s+4); oy=(k//cols)*(h*s+4)
    for y in range(h):
        row=bytearray()
        for x in range(w): row+=px[(y*w+x)*3:(y*w+x)*3+3]*s
        for sy in range(s):
            i=((oy+y*s+sy)*W+ox)*3; buf[i:i+len(row)]=row
open(f"{d}/{out}.ppm",'wb').write(b"P6\n%d %d\n255\n"%(W,H)+bytes(buf))
