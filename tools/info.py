import sys,zlib,struct,collections
d=open(sys.argv[1],'rb').read();print(d[:8])
if d[:3]==b'CWS': b=zlib.decompress(d[8:])
else: b=d[8:]
open('body.bin','wb').write(b)
n=b[0]>>3; p=(5+4*n+7)//8
print('fps',b[p+1]+b[p]/256,'frames',struct.unpack('<H',b[p+2:p+4]));p+=4
c=collections.Counter()
while p<len(b):
    h,=struct.unpack('<H',b[p:p+2]);p+=2;t=h>>6;l=h&63
    if l==63:l,=struct.unpack('<I',b[p:p+4]);p+=4
    c[t]+=1;p+=l
    if t==0:break
print(c)
