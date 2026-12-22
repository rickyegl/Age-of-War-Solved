import struct,sys
b=open('body.bin','rb').read()
n=b[0]>>3; p0=(5+4*n+7)//8+4
BIN={0x0A:'+',0x0B:'-',0x0C:'*',0x0D:'/',0x0E:'==',0x0F:'<',0x10:'&&',0x11:'||',0x13:'eq',0x21:'add',0x29:'lt',0x3F:'%',0x47:'+',0x48:'<',0x49:'==',0x60:'&',0x61:'|',0x62:'^',0x63:'<<',0x64:'>>',0x65:'>>>',0x66:'===',0x67:'>',0x68:'gt',0x54:'instanceof'}
SIMPLE={4:'nextFrame()',5:'prevFrame()',6:'play()',7:'stop()',8:'toggleQuality()',9:'stopSounds()'}
def cstr(d,i):
    j=d.index(b'\0',i); return d[i:j].decode('latin1'),j+1
def q(s): return '"'+s.replace('"','\\"')+'"'
def isid(s): return s.startswith('"') 
def unq(s): return s[1:-1] if s.startswith('"') and s.endswith('"') else '['+s+']'
def mem(o,m): return o+'.'+m[1:-1] if m.startswith('"') and m[1:-1].replace('_','a').isalnum() and not m[1].isdigit() else o+'['+m+']'
def parse(d):
    ops=[];i=0
    while i<len(d):
        a=i;o=d[i];i+=1;pl=b''
        if o>=0x80:
            l,=struct.unpack('<H',d[i:i+2]);i+=2;pl=d[i:i+l];i+=l
        ops.append((a,o,pl,i))
        if o in(0x9B,0x8E):pass
    return ops
def dec(d,ind=0,pool=None,base=0,end=None):
    """emit statements w/ structured ifs where possible"""
    out=[];ops=parse(d);idx={o[0]:k for k,o in enumerate(ops)};idx[len(d)]=len(ops)
    st=[];pool=pool or [];regs={}
    def pop(): return st.pop() if st else '<empty>'
    def E(ind,s): out.append('  '*ind+s)
    def run(k,kend,ind,loops):
        nonlocal pool
        while k<kend:
            a,o,pl,nx=ops[k];k+=1
            if o==0: continue
            if o in SIMPLE:E(ind,SIMPLE[o])
            elif o==0x88:
                c,=struct.unpack('<H',pl[:2]);i=2;pool=[]
                for _ in range(c): s,i=cstr(pl,i);pool.append(s)
            elif o==0x96:
                i=0
                while i<len(pl):
                    t=pl[i];i+=1
                    if t==0:s,i=cstr(pl,i);st.append(q(s))
                    elif t==1:st.append(repr(struct.unpack('<f',pl[i:i+4])[0]));i+=4
                    elif t==2:st.append('null')
                    elif t==3:st.append('undefined')
                    elif t==4:st.append('r%d'%pl[i]);i+=1
                    elif t==5:st.append('true' if pl[i] else 'false');i+=1
                    elif t==6:
                        x=pl[i+4:i+8]+pl[i:i+4];v=struct.unpack('<d',x)[0];st.append(repr(int(v) if v==v and abs(v)<1e15 and v==int(v) else v));i+=8
                    elif t==7:st.append(str(struct.unpack('<i',pl[i:i+4])[0]));i+=4
                    elif t==8:st.append(q(pool[pl[i]]));i+=1
                    elif t==9:st.append(q(pool[struct.unpack('<H',pl[i:i+2])[0]]));i+=2
            elif o in BIN:
                y=pop();x=pop();st.append('(%s %s %s)'%(x,BIN[o],y))
            elif o==0x12:st.append('!'+pop())
            elif o==0x17:
                x=pop()
                if '(' in x:E(ind,x+';')
            elif o==0x18:st.append('int(%s)'%pop())
            elif o==0x1C:st.append(unq(pop()))
            elif o==0x1D:v=pop();E(ind,unq(pop())+' = '+v)
            elif o==0x22:i=pop();t=pop();st.append('getProperty(%s,%s)'%(t,i))
            elif o==0x23:v=pop();i=pop();t=pop();E(ind,'setProperty(%s,%s,%s)'%(t,i,v))
            elif o==0x24:z=pop();t=pop();s=pop();E(ind,'duplicateMovieClip(%s,%s,%s)'%(s,t,z))
            elif o==0x25:E(ind,'removeMovieClip(%s)'%pop())
            elif o==0x26:E(ind,'trace(%s)'%pop())
            elif o==0x30:st.append('random(%s)'%pop())
            elif o==0x34:st.append('getTimer()')
            elif o==0x3A:m=pop();st.append('delete '+mem(pop(),m))
            elif o==0x3B:st.append('delete '+pop())
            elif o==0x3C:v=pop();E(ind,'var '+unq(pop())+' = '+v)
            elif o==0x41:E(ind,'var '+unq(pop()))
            elif o==0x3D:
                f=pop();c=int(pop());ar=[pop() for _ in range(c)];st.append('%s(%s)'%(unq(f),', '.join(ar)))
            elif o==0x3E:E(ind,'return '+pop())
            elif o==0x40:
                f=pop();c=int(pop());ar=[pop() for _ in range(c)];st.append('new %s(%s)'%(unq(f),', '.join(ar)))
            elif o==0x42:c=int(pop());st.append('['+', '.join(pop() for _ in range(c))+']')
            elif o==0x43:
                c=int(pop());l=[]
                for _ in range(c):v=pop();l.append(pop()+':'+v)
                st.append('{'+', '.join(l)+'}')
            elif o==0x44:st.append('typeof '+pop())
            elif o==0x4A:st.append('Number(%s)'%pop())
            elif o==0x4B:st.append('String(%s)'%pop())
            elif o==0x4C:st.append(st[-1] if st else '<empty>')
            elif o==0x4D:y=pop();x=pop();st.extend([y,x])
            elif o==0x4E:m=pop();st.append(mem(pop(),m))
            elif o==0x4F:v=pop();m=pop();E(ind,mem(pop(),m)+' = '+v)
            elif o==0x50:st.append('(%s + 1)'%pop())
            elif o==0x51:st.append('(%s - 1)'%pop())
            elif o in(0x52,0x53):
                m=pop();ob=pop();c=int(pop());ar=[pop() for _ in range(c)]
                st.append(('new ' if o==0x53 else '')+mem(ob,m)+'(%s)'%', '.join(ar))
            elif o==0x87:E(ind,'r%d = %s'%(pl[0],st[-1]));st[-1]='r%d'%pl[0]
            elif o==0x81:E(ind,'gotoFrame(%d)'%(struct.unpack('<H',pl)[0]+1))
            elif o==0x8C:E(ind,'gotoLabel(%s)'%q(cstr(pl,0)[0]))
            elif o==0x9F:E(ind,'gotoAnd%s(%s)'%('Play' if pl[0]&1 else 'Stop',pop()))
            elif o==0x8B:E(ind,'setTarget(%s)'%q(cstr(pl,0)[0]))
            elif o==0x20:E(ind,'setTarget(%s)'%pop())
            elif o==0x83:E(ind,'getURL(%r)'%pl)
            elif o==0x9A:t=pop();E(ind,'getURL2(%s,%s,%d)'%(pop(),t,pl[0]))
            elif o==0x9E:E(ind,'call(%s)'%pop())
            elif o==0x27:E(ind,'startDrag(%s)'%pop());[pop() for _ in range(2)]
            elif o==0x28:E(ind,'stopDrag()')
            elif o==0x46 or o==0x55:E(ind,'enumerate '+pop());st.append('null')
            elif o==0x94:
                l,=struct.unpack('<H',pl[:2]);ob=pop();e=idx[nx+l]
                E(ind,'with(%s){'%ob);run(k,e,ind+1,loops);E(ind,'}');k=e
            elif o in(0x9B,0x8E):
                nm,i=cstr(pl,0);c,=struct.unpack('<H',pl[i:i+2]);i+=2;ar=[]
                if o==0x8E:
                    i+=3
                    for _ in range(c):r=pl[i];s,i=cstr(pl,i+1);ar.append(s+(':r%d'%r if r else ''))
                else:
                    for _ in range(c):s,i=cstr(pl,i);ar.append(s)
                l,=struct.unpack('<H',pl[i:i+2]);e=idx[nx+l]
                sub=dec(d[nx:nx+l],ind+1,pool)
                txt='function %s(%s){\n%s\n%s}'%(nm,', '.join(ar),sub,'  '*ind)
                if nm:E(ind,txt)
                else:st.append(txt)
                k=e
            elif o==0x9D:
                j,=struct.unpack('<h',pl);t=idx.get(nx+j);c=pop()
                neg=c[1:] if c.startswith('!') else '!'+c
                if t is None or t<k: E(ind,'if(%s) goto L%d'%(c,nx+j));continue
                # short-circuit && : dup, not?, if, pop
                if k<len(ops) and ops[k][1]==0x17 and st and t<=kend:
                    lhs=st.pop() ; k+=1
                    n0=len(st);run(k,t,ind,loops)
                    rhs=pop();st.append('(%s %s %s)'%(lhs,'&&' if c.startswith('!') and not lhs.startswith('!') or c=='!'+lhs else '||',rhs));k=t;continue
                if t>kend: E(ind,'if(%s) goto L%d'%(c,nx+j));continue
                last=ops[t-1] if t>k else None
                if last and last[1]==0x99:
                    jj,=struct.unpack('<h',last[2]);tt=idx.get(last[3]+jj)
                    if tt is not None and tt<=k-1:
                        E(ind,'while(%s){'%neg);run(k,t-1,ind+1,loops);E(ind,'}');k=t;continue
                    if tt is not None and t<=tt<=kend:
                        s0=len(st);E(ind,'if(%s){'%neg);run(k,t-1,ind+1,loops)
                        if len(st)>s0:
                            x=pop();E(ind,'}else{');run(t,tt,ind+1,loops);y=pop();E(ind,'}');st.append('(%s ? %s : %s)'%(neg,x,y))
                        else:
                            E(ind,'}else{');run(t,tt,ind+1,loops);E(ind,'}')
                        k=tt;continue
                E(ind,'if(%s){'%neg);run(k,t,ind+1,loops);E(ind,'}');k=t
            elif o==0x99:
                j,=struct.unpack('<h',pl);E(ind,'goto L%d (from %d)'%(nx+j,a))
            else:E(ind,'OP%02x %r ; stack=%r'%(o,pl[:20],st[-3:]))
    run(0,len(ops),ind,[])
    return '\n'.join(out)
def tags(d,p,end):
    while p<end:
        h,=struct.unpack('<H',d[p:p+2]);p+=2;t=h>>6;l=h&63
        if l==63:l,=struct.unpack('<I',d[p:p+4]);p+=4
        yield t,d[p:p+l];p+=l
        if t==0:break
EV=['load','enterFrame','unload','mouseMove','mouseDown','mouseUp','keyDown','keyUp','data','initialize','press','release','releaseOutside','rollOver','rollOut','dragOver','dragOut','keyPress','construct']
def bits(d,p):
    # p = byte offset; returns reader
    class R:
        def __init__(s):s.b=p*8
        def u(s,n):
            v=0
            for _ in range(n):v=v*2+((d[s.b>>3]>>(7-(s.b&7)))&1);s.b+=1
            return v
        def s_(s,n):
            v=s.u(n);return v-(1<<n) if n and v>>(n-1) else v
        def al(s):s.b=(s.b+7)&~7;return s.b>>3
    return R()
def matrix(d,p):
    r=bits(d,p);sx=sy=1;
    if r.u(1):n=r.u(5);sx=r.s_(n)/65536;sy=r.s_(n)/65536
    if r.u(1):n=r.u(5);r.s_(n);r.s_(n)
    n=r.u(5);x=r.s_(n)/20;y=r.s_(n)/20
    return (round(sx,3),round(sy,3),x,y),r.al()
def cx(d,p):
    r=bits(d,p);a=r.u(1);m=r.u(1);n=r.u(4)
    for _ in range(4*(a+m)):r.u(n)
    return r.al()
names={}
def place(d):
    f=d[0];dep,=struct.unpack('<H',d[1:3]);i=3;s='depth %d'%dep
    if f&1:s+=' MOVE'
    if f&2:c,=struct.unpack('<H',d[i:i+2]);i+=2;s+=' char %d%s'%(c,names.get(c,''))
    if f&4:m,i=matrix(d,i);s+=' m=%s'%(m,)
    if f&8:i=cx(d,i)
    if f&16:i+=2
    if f&32:nm,i=cstr(d,i);s+=' name=%s'%nm
    if f&64:i+=2
    ev=[]
    if f&128:
        i+=2;i+=4
        while True:
            fl,=struct.unpack('<I',d[i:i+4]);i+=4
            if not fl:break
            l,=struct.unpack('<I',d[i:i+4]);i+=4;a=d[i:i+l];i+=l
            if fl&(1<<17):a=a[1:]
            ev.append(('/'.join(EV[k] for k in range(19) if fl>>k&1),a))
    return s,ev
def walk(d,p,end,label,out):
    fr=1
    for t,x in tags(d,p,end):
        if t==1:fr+=1
        elif t==43:out.append('## %s frame %d LABEL %s'%(label,fr,cstr(x,0)[0]))
        elif t==12:out.append('## %s frame %d ACTION\n%s'%(label,fr,dec(x)))
        elif t==26:
            s,ev=place(x)
            if ev or 'name=' in s or label=='root':out.append('## %s frame %d PLACE %s'%(label,fr,s))
            for e,a in ev:out.append('  onClipEvent(%s){\n%s\n  }'%(e,dec(a,2)))
        elif t==39:
            i,f=struct.unpack('<HH',x[:4]);walk(x,4,len(x),'sprite %d (%d fr)%s'%(i,f,names.get(i,'')),out)
        elif t==34:
            i,=struct.unpack('<H',x[:2]);off,=struct.unpack('<H',x[3:5])
            if off:
                q_=3+off
                while True:
                    sz,co=struct.unpack('<HH',x[q_:q_+4]);a=x[q_+4:(q_+sz if sz else len(x))]
                    out.append('## BUTTON %d cond %x\n%s'%(i,co,dec(a)))
                    if not sz:break
                    q_+=sz
        elif t==37:
            i,=struct.unpack('<H',x[:2]);out.append('## EDITTEXT %d %r'%(i,x[-40:]))
        elif t==56 and label=='root':
            pass
if __name__=='__main__':
    for t,x in tags(b,p0,len(b)):
        if t==56:
            c,=struct.unpack('<H',x[:2]);i=2
            for _ in range(c):
                k,=struct.unpack('<H',x[i:i+2]);s,i=cstr(x,i+2);names[k]='<%s>'%s
    out=[];walk(b,p0,len(b),'root',out);open('src.txt','w').write('\n'.join(out))
