#!/usr/bin/env python3
"""vs_cases.py (.829): the vertex shader interpreter (src/vx_d3d_vs.inc, via tests/vs_host.so) against a reference written here from
Direct3D 8's vs.1.1 rules alone (the instruction set reference: what each instruction writes, the scalar instructions' w, relative
addressing, a0's floor, out-of-range constants reading 0), over hand-picked cases and random programs; and the declaration's element
loads (FLOAT1-4, D3DCOLOR, UBYTE4, SHORT2, SHORT4). Values compared at single precision with relative tolerance and an absolute floor."""
import argparse,ctypes,math,random,struct,sys
from pathlib import Path
import numpy as np
ROOT=Path(__file__).resolve().parents[1]
L=None

def load_host():
    global L
    L=ctypes.CDLL(str(ROOT/'tests'/'vs_host.so'))
    L.vs_compile.argtypes=[ctypes.POINTER(ctypes.c_uint32),ctypes.c_uint32]
    L.vs_run.argtypes=[ctypes.POINTER(ctypes.c_float)]*3
    L.vs_run4.argtypes=[ctypes.POINTER(ctypes.c_float),ctypes.c_uint32,ctypes.POINTER(ctypes.c_float),ctypes.POINTER(ctypes.c_float)]
    L.vs_run.restype=None
    L.vs_load.restype=None
    L.vs_load.argtypes=[ctypes.c_uint32,ctypes.POINTER(ctypes.c_uint8),ctypes.POINTER(ctypes.c_float)]
F=np.float32
FLT_MAX=float(np.finfo(np.float32).max)
OPS={'mov':(1,1),'add':(2,2),'sub':(3,2),'mad':(4,3),'mul':(5,2),'rcp':(6,1),'rsq':(7,1),'dp3':(8,2),'dp4':(9,2),'min':(10,2),'max':(11,2),
     'slt':(12,2),'sge':(13,2),'exp':(14,1),'log':(15,1),'lit':(16,1),'dst':(17,2),'frc':(19,1),'m4x4':(20,2),'m4x3':(21,2),
     'm3x4':(22,2),'m3x3':(23,2),'m3x2':(24,2),'expp':(78,1),'logp':(79,1)}
def dst(ty,n,mask=0xF):return 0x80000000|(ty<<28)|(mask<<16)|n
def src(ty,n,sw=0xE4,neg=0,rel=0):return 0x80000000|(ty<<28)|(sw<<16)|(neg<<24)|(rel<<13)|n
def pw(a,b):
    try:return a**b
    except OverflowError:return math.inf
def u2f(u):return struct.unpack('<f',struct.pack('<I',u))[0]
def f2u(f):return struct.unpack('<I',struct.pack('<f',f))[0]
# D3D8 binding is a state transition, not an instruction executed per vertex.
# c passed to ref_run / drv_run is the effective constant bank at draw time.
def bind_constants(tok,c,declaration=()):
    c=[list(row) for row in c]
    for n,value in declaration:
        c[n]=list(value)
    k=1
    counts={op:ns for op,ns in OPS.values()}
    while k<len(tok):
        t=tok[k];op=t&0xffff
        if op==0xffff:break
        if op==81:
            c[tok[k+1]&0x7ff]=[u2f(x) for x in tok[k+2:k+6]];k+=6
        elif op==0xfffe:k+=1+((t>>16)&0x7fff)
        elif op==0:k+=1
        else:k+=2+counts[op]
    return c

# ---- the reference ----------------------------------------------------------------------------------------------------------------
def ref_run(tok,v,c):
    r=[[0.0]*4 for _ in range(12)];a0=0
    out={'pos':[0.0]*4,'d0':[1.0]*4,'d1':[0.0]*4,'t':[[0.0]*4 for _ in range(8)],'fog':1.0,'pts':0.0}
    c=[list(x) for x in c]
    i=1
    def rd(s):
        ty=(s>>28)&7;n=s&0x7FF;sw=(s>>16)&0xFF;neg=(s>>24)&0xF;rel=(s>>13)&1
        if ty==0:p=r[n]
        elif ty==1:p=v[n]
        elif ty==2:
            idx=n+(a0 if rel else 0)
            p=c[idx] if 0<=idx<96 else [0.0]*4
        else:p=[float(a0)]*4
        o=[float(F(p[(sw>>(2*j))&3])) for j in range(4)]
        return [-x for x in o] if neg else o
    def f32(x):
        with np.errstate(all='ignore'):return float(F(x))
    while True:
        t=tok[i];op=t&0xFFFF
        if op==0xFFFF:break
        if op==0xFFFE:i+=1+((t>>16)&0x7FFF);continue
        if op==81:i+=6;continue
        if op==0:i+=1;continue
        name=[k for k,(o,_) in OPS.items() if o==op][0];ns=OPS[name][1]
        d=tok[i+1];ss=tok[i+2:i+2+ns];i+=2+ns
        A=rd(ss[0]);B=rd(ss[1]) if ns>1 else None;C=rd(ss[2]) if ns>2 else None
        if name=='mov':R=A
        elif name=='add':R=[f32(A[j]+B[j]) for j in range(4)]
        elif name=='sub':R=[f32(A[j]-B[j]) for j in range(4)]
        elif name=='mul':R=[f32(A[j]*B[j]) for j in range(4)]
        elif name=='mad':R=[f32(f32(A[j]*B[j])+C[j]) for j in range(4)]
        elif name=='dp3':s=f32(f32(f32(A[0]*B[0])+f32(A[1]*B[1]))+f32(A[2]*B[2]));R=[s]*4
        elif name=='dp4':s=f32(f32(f32(f32(A[0]*B[0])+f32(A[1]*B[1]))+f32(A[2]*B[2]))+f32(A[3]*B[3]));R=[s]*4
        elif name=='min':R=[A[j] if A[j]<B[j] else B[j] for j in range(4)]
        elif name=='max':R=[A[j] if A[j]>=B[j] else B[j] for j in range(4)]
        elif name=='slt':R=[1.0 if A[j]<B[j] else 0.0 for j in range(4)]
        elif name=='sge':R=[1.0 if A[j]>=B[j] else 0.0 for j in range(4)]
        elif name=='rcp':x=A[3];y=1.0 if x==1.0 else math.inf if x==0.0 else f32(1.0/x);R=[y]*4
        elif name=='rsq':x=abs(A[3]);y=1.0 if x==1.0 else math.inf if x==0.0 else f32(1.0/math.sqrt(x));R=[y]*4
        elif name=='exp':y=f32(pw(2.0,A[3]));R=[y]*4
        elif name=='log':x=abs(A[3]);y=-FLT_MAX if x==0 else f32(math.log2(x));R=[y]*4
        elif name=='lit':
            x,y,w=A[0],A[1],max(-128.0,min(128.0,A[3]))
            R=[1.0,x if x>0 else 0.0,f32(pw(y,w)) if (x>0 and y>0) else 0.0,1.0]
        elif name=='dst':R=[1.0,f32(A[1]*B[1]),A[2],B[3]]
        elif name=='frc':R=[f32(A[j]-math.floor(A[j])) for j in range(4)]
        elif name in('m4x4','m4x3','m3x4','m3x3','m3x2'):
            ln=4 if name in('m4x4','m4x3') else 3;rows={'m4x4':4,'m4x3':3,'m3x4':4,'m3x3':3,'m3x2':2}[name];R=[0.0]*4
            for rr in range(rows):
                s1=ss[1]+rr;Bv=rd(s1)
                acc=f32(A[0]*Bv[0])
                for j in range(1,ln):acc=f32(acc+f32(A[j]*Bv[j]))
                R[rr]=acc
        elif name=='expp':x=A[3];fl=math.floor(x);R=[f32(pw(2.0,fl)),f32(x-fl),f32(pw(2.0,x)),1.0]
        elif name=='logp':
            x=abs(A[3])
            if x==0:R=[-FLT_MAX,1.0,-FLT_MAX,1.0]
            else:m,e=math.frexp(x);R=[float(e-1),f32(m*2),f32(math.log2(x)),1.0]
        ty=(d>>28)&7;n=d&0x7FF;mask=(d>>16)&0xF or 0xF
        def put(p):
            for j in range(4):
                if mask&(1<<j):p[j]=R[j]
        if ty==0:put(r[n])
        elif ty==3:
            if mask&1:a0=math.floor(R[0])
        elif ty==4:
            if n==0:put(out['pos'])
            elif n==1:
                if mask&1:out['fog']=R[0]
            else:
                if mask&1:out['pts']=R[0]
        elif ty==5:put(out['d1' if n else 'd0'])
        elif ty==6:put(out['t'][n])
    return out['pos']+out['d0']+out['d1']+[x for t in out['t'] for x in t]+[out['fog'],out['pts']]
# ---- the driver's -----------------------------------------------------------------------------------------------------------------
def drv_run(tok,v,c):
    T=(ctypes.c_uint32*len(tok))(*tok)
    rc=L.vs_compile(T,len(tok))
    if rc:return rc
    V=(ctypes.c_float*64)(*[x for row in v for x in row]);Cc=(ctypes.c_float*384)(*[x for row in c for x in row]);O=(ctypes.c_float*46)()
    L.vs_run(V,Cc,O);return list(O)
def close(a,b):
    if math.isnan(a) and math.isnan(b):return True
    if not math.isfinite(a) or not math.isfinite(b):return a==b
    return abs(a-b)<=max(1e-7,1e-5*max(abs(a),abs(b)))
REF_ERRORS=[0]
def check(name,tok,v,c,random_lanes=False):
    try:want=ref_run(tok,v,c)
    except (ArithmeticError,ValueError) as exc:
        REF_ERRORS[0]+=1;print("REFERENCE ERROR: %s: %s"%(name,exc));return 1
    got=drv_run(tok,v,c)
    if isinstance(got,int):print('WRONG: %s refused (why %d)'%(name,got));return 1
    bad=[k for k in range(46) if not close(want[k],got[k])]
    if bad:print('WRONG: %s: output words %s: want %s got %s'%(name,bad[:6],[want[k] for k in bad[:4]],[got[k] for k in bad[:4]]));return 1
    # Compare every lane with the independent reference and the scalar interpreter.
    lanes=[v,rv(),rv(),rv()] if random_lanes else [v]*4;n=random.choice([1,2,3,4,4,4])
    V4=(ctypes.c_float*256)(*[x for ln in lanes for row in ln for x in row]);Cc=(ctypes.c_float*384)(*[x for row in c for x in row]);O4=(ctypes.c_float*184)()
    q=L.vs_run4(V4,n,Cc,O4);QUAD[0 if q else 1]+=1
    for l in range(n):
        one=drv_run(tok,lanes[l],c);g4=list(O4[l*46:l*46+46])
        try:expected=ref_run(tok,lanes[l],c)
        except (ArithmeticError,ValueError) as exc:
            REF_ERRORS[0]+=1;print("REFERENCE ERROR: %s lane %d: %s"%(name,l,exc));return 1
        if isinstance(one,int):print('WRONG: %s lane %d refused (%d)'%(name,l,one));return 1
        bad=[k for k in range(46) if not close(one[k],g4[k]) or not close(expected[k],g4[k]) or not close(expected[k],one[k])]
        if bad:print('WRONG: %s: the SSE kernel, lane %d of %d, words %s: interpreter %s kernel %s'%(name,l,n,bad[:6],[one[k] for k in bad[:4]],[g4[k] for k in bad[:4]]));print('reference:',[expected[k] for k in bad[:4]]);return 1
    return 0
QUAD=[0,0]
def rv():return [[float(F(random.uniform(-3,3))) for _ in range(4)] for _ in range(16)]
def rc():return [[float(F(random.uniform(-3,3))) for _ in range(4)] for _ in range(96)]
V0=0xFFFE0101
MATRIX={'m4x4':4,'m4x3':3,'m3x4':4,'m3x3':3,'m3x2':2}
SCALAR={'rcp','rsq','exp','log','expp','logp'}
# Conservative slot charges for DX8 assembler macro forms, even when the
# tokenized host representation has a dedicated opcode.
SLOTS=dict(MATRIX,exp=10,log=10,frc=3)

def generate(it):
    # Independent seed: exported corpus is identical to host-tested tokens.
    rng=random.Random(829+it)
    tok=[V0];slots=0;initialized=set();used_a0=False
    def emit(nm,d,*ss):
        nonlocal slots
        tok.extend([OPS[nm][0],d,*ss]);slots+=SLOTS.get(nm,1)
    if rng.random()<0.3:
        emit('mov',dst(3,0,1),src(1,rng.randrange(16),rng.randrange(4)*0x55));used_a0=True
    # All temp sources are fully initialized. Partial writes keep prior values.
    # Seed several registers to exercise distinct temporaries and aliasing.
    for n in rng.sample(range(12),3):
        emit('mov',dst(0,n),src(1,rng.randrange(16)));initialized.add(n)
    names=[nm for nm in OPS if it%2 or nm not in {'exp','log','lit','expp','logp'}]
    last=None
    for _ in range(rng.randint(1,32)):
        nm=rng.choice(names);ns=OPS[nm][1];rows=MATRIX.get(nm,0)
        if slots+SLOTS.get(nm,1)+12>128:break
        dn=rng.randrange(12)
        if rows:mask=(1<<rows)-1
        elif nm=='frc':mask=rng.choice([2,3])
        elif nm in SCALAR or nm=='lit':mask=15
        else:mask=rng.randrange(1,16)
        if mask!=15 and dn not in initialized:
            emit('mov',dst(0,dn),src(1,rng.randrange(16)));initialized.add(dn)
        if rows:
            # Matrix second operand is a contiguous constant bank, without modifiers.
            # First operand cannot alias its destination, and uses another port.
            ty=rng.choice([0,1]);pool=sorted(initialized-{dn})
            if not pool:ty=1
            a=src(ty,rng.choice(pool) if ty==0 else rng.randrange(16))
            rel=int(used_a0 and rng.random()<0.3)
            ss=[a,src(2,rng.randrange(4,91),rel=rel)]
        else:
            # A single absolute or relative constant selector and a single input
            # selector per instruction, even if repeated with different swizzles.
            vi=rng.randrange(16);ci=rng.randrange(4,92)
            rel=int(used_a0 and rng.random()<0.3)
            ss=[]
            for j in range(ns):
                # Keep transcendental inputs finite and bounded in random tests;
                # exceptional values are exercised separately in directed cases.
                ty=rng.choice([1,2] if nm in SCALAR or nm=='lit' else [0,1,2,2])
                n=rng.choice(sorted(initialized)) if ty==0 else vi if ty==1 else ci
                sw=rng.randrange(4)*0x55 if nm in SCALAR else rng.randrange(256)
                if nm=='lit':sw=0xe4
                ss.append(src(ty,n,sw,rng.randrange(2),rel if ty==2 else 0))
        emit(nm,dst(0,dn,mask),*ss);initialized.add(dn);last=dn
    # Expose the latest result as position plus as many live registers as possible.
    # Always fully write oPos, and emit texture sets in contiguous order.
    if last is None:last=min(initialized)
    emit('mov',dst(4,0),src(0,last))
    for j,n in enumerate(sorted(initialized-{last})[:10]):
        emit('mov',dst(5,j) if j<2 else dst(6,j-2),src(0,n))
    assert slots<=128
    return tok+[0xffff]

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('--export',type=Path,help='export random token corpus for DX8 runtime validation; no host library needed')
    ap.add_argument('--count',type=int,default=4000)
    args=ap.parse_args();random.seed(829);fails=0
    if args.export:
        with args.export.open('wb') as f:
            f.write(struct.pack('<I',args.count))
            for it in range(args.count):
                tok=generate(it);f.write(struct.pack('<I',len(tok)));f.write(struct.pack('<%dI'%len(tok),*tok))
        print('Exported %d shaders to %s'%(args.count,args.export));return
    load_host()
    v=rv();c=rc();pos=[1,dst(4,0),src(1,0)]
    def program(*body):return [V0,*body,*pos,0xffff]
    cases={
      'm4x4':[V0,20,dst(4,0),src(1,0),src(2,0),0xffff],
      'outputs':program(1,dst(5,0),src(1,5),1,dst(6,0),src(1,7)),
      'rcp':[V0,6,dst(0,0),src(2,95,0xff),1,dst(4,0),src(0,0),0xffff],
      'lit':program(16,dst(0,0),src(1,1),1,dst(6,0),src(0,0)),
      'logp / expp':program(79,dst(0,0),src(1,2,0),78,dst(0,1),src(1,3,0x55),1,dst(6,0),src(0,0),1,dst(6,1),src(0,1)),
      'a0 relative':[V0,1,dst(3,0,1),src(1,4,0),1,dst(4,0),src(2,4,rel=1),0xffff],
      'fog and pts':program(1,dst(4,1,1),src(1,1,0xaa),1,dst(4,2,1),src(1,2,0xff)),
    }
    directed=[(nm,tok,v,c) for nm,tok in cases.items()]
    for x in (0.,1.,-2.):
        cc=[row[:] for row in c];cc[95]=[x]*4;directed.append(('rcp %s'%x,cases['rcp'],v,cc))
    for x in (1.75,-1.25,200.,-7.5):
        vv=[row[:] for row in v];vv[4]=[x,0,0,1];directed.append(('a0 %s'%x,cases['a0 relative'],vv,c))
    # The LIT disputed values deliberately remain probes, not asserted DX8 results.
    # Test existing arithmetic against the reference until VXCRACK establishes them.
    for value in ((1,0,0,0),(1,-0.5,0,0),(0,0,0,0),(1,0.5,0,0),(1,0.5,0,-128)):
        vv=[row[:] for row in v];vv[1]=list(value);directed.append(('lit pending DX8 %s'%(value,),cases['lit'],vv,c))
    df=[V0,81,dst(2,10),*[f2u(x) for x in (1,2,3,4)],1,dst(4,0),src(2,10),0xffff]
    bound=bind_constants(df,c)
    assert ref_run(df,v,bound)[:4]==[1,2,3,4]
    directed.append(('def after bind',df,v,bound))
    override=[row[:] for row in bound];override[10]=[5,6,7,8]
    assert ref_run(df,v,override)[:4]==[5,6,7,8]
    directed.append(('def then API override',df,v,override))
    directed.append(('def override next draw',df,v,override))
    directed.append(('def after rebind',df,v,bind_constants(df,override)))
    for nm,tok,vv,cc in directed:fails+=check(nm,tok,vv,cc)
    nr=0
    for it in range(args.count):
        v=rv();c=rc();tok=generate(it)
        fails+=check('random %d'%it,tok,v,c,random_lanes=True);nr+=1
    # the declaration's element loads
    for ty,raw in [(0,struct.pack('<f',1.25)),(1,struct.pack('<2f',1,-2)),(2,struct.pack('<3f',1,2,3)),(3,struct.pack('<4f',1,2,3,4)),
                   (4,bytes([10,20,30,40])),(5,bytes([1,2,3,250])),(6,struct.pack('<2h',-5,7)),(7,struct.pack('<4h',-1,2,-300,32767))]:
        B=(ctypes.c_uint8*16)(*raw);O=(ctypes.c_float*4)();L.vs_load(ty,B,O);got=list(O)
        want={0:[1.25,0,0,1],1:[1,-2,0,1],2:[1,2,3,1],3:[1,2,3,4],4:[30/255,20/255,10/255,40/255],5:[1,2,3,250],6:[-5,7,0,1],7:[-1,2,-300,32767]}[ty]
        if any(not close(float(F(a)),b) for a,b in zip(want,got)):print('WRONG: element type %d: want %s got %s'%(ty,want,got));fails+=1
    print('vs_cases: %d hand-picked, %d random programs (%d reference errors, counted as failures), 8 element types; the SSE kernel on %d of them (%d scalar fallback): %d failure(s)'%(len(directed),nr,REF_ERRORS[0],QUAD[0],QUAD[1],fails))
    sys.exit(1 if fails else 0)
if __name__=='__main__':main()
