import struct,sys
b=bytearray(open('body.bin','rb').read());n=b[0]>>3;p=(5+4*n+7)//8
mode,fps,out=sys.argv[1],float(sys.argv[2]),sys.argv[3]
b[p]=int((fps%1)*256);b[p+1]=int(fps)
def push(*a):
    s=b''
    for x in a:
        if isinstance(x,str):s+=b'\0'+x.encode()+b'\0'
        elif x is None:s+=b'\2'
        else:s+=b'\7'+struct.pack('<i',x)
    return b'\x96'+struct.pack('<H',len(s))+s
def func(name,params,body):
    h=name.encode()+b'\0'+struct.pack('<H',len(params))+b''.join(q.encode()+b'\0' for q in params)+struct.pack('<H',len(body))
    return b'\x9b'+struct.pack('<H',len(h))+h+body
def reg(name,fn):
    return (push(None)[:0]+fn+ b'')  # placeholder
def addcb(name,params,body):
    # args pushed in reverse: method, instance, name, count, object, "addCallback"
    return func('',params,body)+push(None,name,3)+push('flash')+b'\x1c'+push('external')+b'\x4e'+push('ExternalInterface')+b'\x4e'+push('addCallback')+b'\x52'+b'\x17'
gv=push('p')+b'\x1c'+b'\x1c'+b'\x3e'
code=addcb('gv',['p'],gv)
if mode=='test':
    code+=addcb('sv',['p','v'],push('p')+b'\x1c'+push('v')+b'\x1c'+b'\x1d')
    # ce(id,side): _root.create_ennemy ; ct(spot,id,side)
    def call(f,ps):
        c=b''
        for q in reversed(ps):c+=push(q)+b'\x1c'
        return c+push(len(ps),'_root')+b'\x1c'+push(f)+b'\x52\x17'
    code+=addcb('ce',['a','b'],call('create_ennemy',['a','b']))+addcb('ct',['a','b','c'],call('create_turret',['a','b','c']))
code+=b'\0'
tag=struct.pack('<HI',(12<<6)|63,len(code))+code
# insert before first ShowFrame (frame 1)
q=p+4
while True:
    h,=struct.unpack('<H',b[q:q+2]);l=h&63;hd=2
    if l==63:l,=struct.unpack('<I',b[q+2:q+6]);hd=6
    if h>>6==1:break
    q+=hd+l
nb=bytes(b[:q])+tag+bytes(b[q:])
open(out,'wb').write(b'FWS\x09'+struct.pack('<I',len(nb)+8)+nb)
