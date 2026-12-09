#!/usr/bin/env python3
"""ps_gen.py (.864, REVIEW_860E 66a-66c): the pixel shader coverage generator.

Every legal Direct3D 8 pixel shader form of ps.1.0-1.3, in three layers, is run through the driver's compiler (vx_d3d_ps_compile,
src/vx_d3d_ps.inc, built for the host as tests/core.so) and each answer recorded:
  layer 1  every texture-op sequence over t0-t3 (tex, texcoord, texkill, texbem(l), texreg2ar / gb / rgb, texdp3(tex), texm3x2pad + tex /
           depth, texm3x3pad x2 + tex / spec / vspec / texm3x3), every ordering and register assignment, _bx2 on the texm / texdp sources,
           each followed by a tail that reads every register the sequence left readable;
  layer 2  every arithmetic form one at a time over "tex t0; tex t1": each source's register file (r, c, t, v), source modifier and
           replicate swizzle, each write mask, each instruction modifier, a co-issued pair;
  layer 3  pairs of layer-2 base forms sharing a register (r1 written, then read), and the limits (eight arithmetic instructions, four
           texture instructions, c0-c7, def with SetPixelShaderConstant, negative and above-1 constants).
Known content (shaders seen in real programs) is marked and listed first.

The generator keeps to the ps.1.x rules it encodes (texture ops first, texture registers in increasing order, a dependent op's source
loaded earlier by tex, pads and texkill registers not read, r0 written, cnd's first source r0.a, the version's instructions and
modifiers, at most 8 arithmetic and 4 texture instructions, constants c0-c7, two constant and two colour reads an instruction).

Writes tests/ps_cov.txt (the report: a summary, the coverage table, the refused forms in two groups with the probe each needs, then
every shader); compares with tests/ps_cov_expected.txt: a form the expectations say compiles that no longer does fails (exit 1); a
form newly compiled is reported (update the expectations with --update).
  python3 tests/ps_gen.py [--update] [core.so]"""
import sys,os,ctypes as C,struct,collections
here=os.path.dirname(os.path.abspath(__file__))
args=[a for a in sys.argv[1:] if not a.startswith('--')];UPDATE='--update' in sys.argv
lib=C.CDLL(os.path.abspath(args[0]) if args else os.path.join(here,'core.so'))
PSBUF=(C.c_uint32*4096)()
lib.vx_d3d_ps_compile.argtypes=[C.POINTER(C.c_uint32),C.c_uint32,C.c_void_p];lib.vx_d3d_ps_compile.restype=C.c_int
def compile_(tok):
    a=(C.c_uint32*len(tok))(*tok);r=lib.vx_d3d_ps_compile(a,len(tok),C.cast(PSBUF,C.c_void_p))
    return r,PSBUF[2],PSBUF[3]  # ok, why, badop
# ---------------------------------------------------------------- tokens
R,V,CN,T=0,1,2,3
FILE={R:'r',V:'v',CN:'c',T:'t'}
def dst(ty,n,mask=0xF,sat=0,sh=0):return 0x80000000|(ty<<28)|(mask<<16)|(sat<<20)|(sh<<24)|n
def src(ty,n,sw=0xE4,md=0):return 0x80000000|(ty<<28)|(sw<<16)|(md<<24)|n
def f32(x):return struct.unpack('<I',struct.pack('<f',x))[0]
OPS={0:'nop',1:'mov',2:'add',3:'sub',4:'mad',5:'mul',8:'dp3',9:'dp4',18:'lrp',80:'cnd',88:'cmp',
     64:'texcoord',65:'texkill',66:'tex',67:'texbem',68:'texbeml',69:'texreg2ar',70:'texreg2gb',71:'texm3x2pad',72:'texm3x2tex',
     73:'texm3x3pad',74:'texm3x3tex',76:'texm3x3spec',77:'texm3x3vspec',82:'texreg2rgb',83:'texdp3tex',84:'texm3x2depth',85:'texdp3',
     86:'texm3x3',81:'def'}
ARITH_NS={0:0,1:1,2:2,3:2,5:2,8:2,9:2,4:3,18:3,80:3,88:3}
ARITH_MINV={9:2,88:2}
MASKTXT={0xF:'',0x7:'.rgb',0x8:'.a'}
MODS={0:('%s',0),1:('-%s',0),2:('%s_bias',0),3:('-%s_bias',0),4:('%s_bx2',0),5:('-%s_bx2',0),6:('1-%s',0)}
SHTXT={0:'',1:'_x2',2:'_x4',0xF:'_d2'}
SWZ={0xE4:'',0xFF:'.a',0xAA:'.b'}
class Ins:
    def __init__(s,op,d=None,srcs=(),co=0,extra=()):s.op,s.d,s.srcs,s.co,s.extra=op,d,list(srcs),co,list(extra)
    def tokens(s):
        t=[s.op|(0x40000000 if s.co else 0)]
        if s.d is not None:t.append(s.d)
        t+=s.srcs+s.extra;return t
    def text(s):
        def ds(d):
            ty,n,m,sat,sh=(d>>28)&7,d&0x7FF,(d>>16)&0xF,(d>>20)&1,(d>>24)&0xF
            return '%s%s%s %s%d%s'%(OPS[s.op] if s.op in OPS else 'op%d'%s.op,SHTXT.get(sh,'_sh%d'%sh),'_sat' if sat else '',FILE[ty],n,MASKTXT.get(m,'.m%X'%m))
        def ss(x):
            ty,n,sw,md=(x>>28)&7,x&0x7FF,(x>>16)&0xFF,(x>>24)&0xF
            return (MODS[md][0] if md in MODS else '%s_m'+str(md))%('%s%d%s'%(FILE[ty],n,SWZ.get(sw,'.s%02X'%sw)))
        if s.op==81:return 'def c%d, %s'%(s.d&7,', '.join('%g'%struct.unpack('<f',struct.pack('<I',x))[0] for x in s.extra))
        if s.d is None:return ('+' if s.co else '')+OPS.get(s.op,'op%d'%s.op)
        return ('+' if s.co else '')+ds(s.d)+(', ' if s.srcs else '')+', '.join(ss(x) for x in s.srcs)
class Shader:
    def __init__(s,ver,ins,layer,group,known=''):s.ver,s.ins,s.layer,s.group,s.known=ver,ins,layer,group,known
    def tokens(s):
        t=[0xFFFF0100|s.ver]
        for i in s.ins:t+=i.tokens()
        return t+[0xFFFF]
    def text(s):return 'ps.1.%d; '%s.ver+'; '.join(i.text() for i in s.ins)
def DEF(n,v):return Ins(81,dst(CN,n),(),extra=[f32(x) for x in v])
def TEX(op,n,*srcs):return Ins(op,dst(T,n),srcs)
def AR(op,d,*srcs,co=0):return Ins(op,d,srcs,co)
# ---------------------------------------------------------------- layer 1: texture-op sequences
# a group: (name, ops for consecutive destinations, needs a source, minimum version, readable results (per destination), bx2 allowed)
GROUPS=[('tex',[66],0,0,[1],0),('texcoord',[64],0,0,[1],0),('texkill',[65],0,0,[0],0),
        ('texbem',[67],1,0,[1],0),('texbeml',[68],1,0,[1],0),('texreg2ar',[69],1,0,[1],0),('texreg2gb',[70],1,0,[1],0),
        ('texreg2rgb',[82],1,2,[1],0),('texdp3',[85],1,2,[1],1),('texdp3tex',[83],1,2,[1],1),
        ('texm3x2tex',[71,72],1,0,[0,1],1),('texm3x2depth',[71,84],1,3,[0,0],1),
        ('texm3x3tex',[73,73,74],1,0,[0,0,1],1),('texm3x3spec',[73,73,76],1,0,[0,0,1],1),('texm3x3vspec',[73,73,77],1,0,[0,0,1],1),
        ('texm3x3',[73,73,86],1,2,[0,0,1],1)]
def layer1(ver):
    out=[]
    def rec(nextr,seq,loaded,readable,names):
        if seq:
            ins=list(seq)
            if any(i.op==76 for i in seq):ins=[DEF(0,(0.0,0.0,1.0,0.0))]+ins
            def tail_of(rd):
                if not rd:return [AR(1,dst(R,0),src(V,0))]
                tl=[AR(1,dst(R,0),src(T,rd[0]))]
                for r in rd[1:]:tl.append(AR(2,dst(R,0),src(R,0),src(T,r)))
                return tl
            rd=sorted(readable)
            out.append(Shader(ver,ins+tail_of(rd),1,'+'.join(names)))
            # .865 (REVIEW_864A 69b): a second tail that reads only what the sequence's dependent ops wrote (not their sources: texbem's
            # du dv map, texm's normal map), so "tex t0; texbem t1, t0; mov r0, t1" is generated too
            used=set((x&0x7FF) for i in seq if i.op not in (66,64,65) for x in i.srcs if ((x>>28)&7)==T)
            own=[r for r in rd if r not in used]
            if own and own!=rd:out.append(Shader(ver,ins+tail_of(own),1,'+'.join(names)+' (own results)'))
        for s in range(nextr,4):
            for name,ops,needs,minv,rdbl,bx in GROUPS:
                if ver<minv or s+len(ops)>4:continue
                srcs=[m for m in sorted(loaded) if m<s] if needs else [None]
                for m in srcs:
                    for md in ([0,4] if bx and m is not None else [0]):
                        g=[]
                        for k,op in enumerate(ops):
                            sr=[] if m is None else [src(T,m,md=md)]
                            g.append(Ins(op,dst(T,s+k),sr,extra=[src(CN,0)] if op==76 else []))
                        nl=set(loaded);nr=set(readable)
                        if ops==[66]:nl.add(s)
                        for k,r in enumerate(rdbl):
                            if r:nr.add(s+k)
                        rec(s+len(ops),seq+g,nl,nr,names+[name+('(t%d%s)'%(m,'_bx2' if md else '') if m is not None else '')])
    rec(0,[],set(),set(),[]);return out
# ---------------------------------------------------------------- layer 2: arithmetic forms
SRCFILES=[(T,0),(T,1),(R,1),(CN,0),(CN,3),(CN,7),(V,0),(V,1)] # .865 (REVIEW_864A 69d): v1, c3 (texbeml's slot 28h), c7 (the top slot)
def arith_ok(ver,op):return ver>=ARITH_MINV.get(op,0)
def base_srcs(op):
    if op==80:return [src(R,0,0xFF),src(T,0),src(T,1)]  # cnd: r0.a first (ps.1.1-1.3)
    return [src(T,0),src(T,1),src(V,0)][:ARITH_NS[op]]
def form(ver,body,layer,group,known=''):
    """the prologue "tex t0; tex t1", then r0 / r1 given a value first where the body reads one before writing all of it, or never
    writes all of r0 (Direct3D 8 refuses a read of a register not written; r0 is the result)"""
    pro=[TEX(66,0),TEX(66,1)];wr={0:0,1:0};need={0:False,1:False};k=0
    while k<len(body):
        grp=[body[k]]+([body[k+1]] if k+1<len(body) and body[k+1].co else [])
        for i in grp:
            for x in i.srcs:
                if ((x>>28)&7)==R and wr[x&1]!=0xF:need[x&1]=True
        for i in grp:
            if i.d is not None and ((i.d>>28)&7)==R:wr[i.d&1]|=((i.d>>16)&0xF) or 0xF
        k+=len(grp)
    if wr[0]!=0xF:need[0]=True
    if need[1]:pro.append(AR(1,dst(R,1),src(T,1)))
    if need[0]:pro.append(AR(1,dst(R,0),src(T,0)))
    return Shader(ver,pro+body,layer,group,known)
def layer2(ver):
    out=[]
    for op in [1,2,3,5,4,18,8,9,80,88,0]:
        if not arith_ok(ver,op):continue
        nm=OPS[op]
        if op==0:out.append(form(ver,[Ins(0)],2,'nop'));continue
        base=base_srcs(op)
        out.append(form(ver,[AR(op,dst(R,0),*base)],2,nm+' base'))
        for k in range(len(base)):
            if op==80 and k==0:continue
            for ty,n in SRCFILES:
                if (ty,n)==(T,k&1) and k<2:continue
                s=list(base);s[k]=src(ty,n);out.append(form(ver,[AR(op,dst(R,0),*s)],2,'%s src%d %s'%(nm,k,FILE[ty])))
            for md in range(1,7):
                s=list(base);s[k]=src((base[k]>>28)&7,base[k]&0x7FF,(base[k]>>16)&0xFF,md);out.append(form(ver,[AR(op,dst(R,0),*s)],2,'%s src%d mod%d'%(nm,k,md)))
            for sw in ([0xFF]+([0xAA] if ver>=2 else [])):
                s=list(base);s[k]=src((base[k]>>28)&7,base[k]&0x7FF,sw);out.append(form(ver,[AR(op,dst(R,0),*s)],2,'%s src%d %s'%(nm,k,SWZ[sw])))
        for m in (0x7,0x8):out.append(form(ver,[AR(op,dst(R,0,m),*base)],2,'%s mask%s'%(nm,MASKTXT[m])))
        for sh,sat in ((1,0),(2,0),(0xF,0),(0,1),(1,1)):out.append(form(ver,[AR(op,dst(R,0,0xF,sat,sh),*base)],2,'%s%s%s'%(nm,SHTXT[sh],'_sat' if sat else '')))
        if op!=80:out.append(form(ver,[AR(op,dst(R,0,0x7),*base),AR(1,dst(R,0,0x8),src(T,1),co=1)],2,'%s.rgb + mov.a'%nm))
        out.append(form(ver,[AR(1,dst(R,0,0x7),src(T,0)),AR(op,dst(R,0,0x8),*base,co=1)] if op!=80 else [AR(1,dst(R,0,0x7),src(T,0)),AR(op,dst(R,0,0x8),src(R,0,0xFF),src(T,0),src(T,1),co=1)],2,'mov.rgb + %s.a'%nm))
    return out
# ---------------------------------------------------------------- layer 3: pairs and limits
def layer3(ver):
    out=[];ops=[o for o in [1,2,3,5,4,18,8,9,80,88] if arith_ok(ver,o)]
    for a in ops:
        if a==80:continue  # cnd writes r1 from r0.a: covered by the cnd forms
        for b in ops:
            sa=base_srcs(a);sb=base_srcs(b)
            if b==80:sb=[src(R,0,0xFF),src(R,1),src(T,1)]
            else:sb=[src(R,1)]+sb[1:]
            out.append(form(ver,[AR(a,dst(R,1),*sa),AR(b,dst(R,0),*sb)],3,'%s -> %s'%(OPS[a],OPS[b])))
    body=[AR(1,dst(R,0),src(T,0))]+[AR(2,dst(R,0),src(R,0),src(T,1)) for _ in range(7)]
    out.append(Shader(ver,[TEX(66,0),TEX(66,1)]+body,3,'limit: 8 arithmetic'))
    out.append(Shader(ver,[TEX(66,k) for k in range(4)]+[AR(1,dst(R,0),src(T,0))]+[AR(2,dst(R,0),src(R,0),src(T,k)) for k in (1,2,3)],3,'limit: 4 textures'))
    out.append(Shader(ver,[TEX(66,0),AR(5,dst(R,0),src(T,0),src(CN,7))],3,'limit: c7'))
    out.append(Shader(ver,[DEF(0,(0.25,0.5,0.75,1.0)),TEX(66,0),AR(4,dst(R,0),src(T,0),src(CN,0),src(CN,1))],3,'def c0 with a set c1'))
    out.append(Shader(ver,[DEF(2,(-0.5,-0.25,0.0,1.0)),TEX(66,0),AR(5,dst(R,0),src(T,0),src(CN,2))],3,'negative def'))
    out.append(Shader(ver,[DEF(3,(1.5,2.0,0.5,1.0)),TEX(66,0),AR(5,dst(R,0),src(T,0),src(CN,3))],3,'def above 1'))
    out.append(Shader(ver,[DEF(k,(0.1*k,0.2,0.3,1.0)) for k in range(8)]+[TEX(66,0)]+[AR(5,dst(R,0),src(T,0),src(CN,0))]+[AR(4,dst(R,0),src(R,0),src(CN,k),src(CN,k-1)) for k in range(1,8)],3,'eight constants'))
    return out
# ---------------------------------------------------------------- known content
def known():
    return [Shader(1,[TEX(66,0),TEX(67,1,src(T,0)),TEX(66,2),TEX(66,3),AR(5,dst(R,0,7),src(T,1),src(CN,0)),AR(5,dst(R,0,8),src(T,2),src(T,3),co=1)],0,'known','3DMark 2001 water (REVIEW_860D 65a)'),
            Shader(1,[TEX(66,0),TEX(65,1),AR(1,dst(R,0),src(T,0))],0,'known','3DMark 2001 shader 3 (texkill)'),
            Shader(1,[TEX(65,0),AR(1,dst(R,0),src(V,0))],0,'known','VXPSP form M (texkill)'),
            Shader(1,[TEX(66,0),TEX(73,1,src(T,0,md=4)),TEX(73,2,src(T,0,md=4)),TEX(74,3,src(T,0,md=4)),AR(1,dst(R,0),src(T,3))],0,'known','3DMark 2001 water, texm3x3tex form'),
            Shader(1,[DEF(0,(0,0,1,0)),TEX(66,0),TEX(73,1,src(T,0,md=4)),TEX(73,2,src(T,0,md=4)),Ins(76,dst(T,3),[src(T,0,md=4)],extra=[src(CN,0)]),AR(1,dst(R,0),src(T,3))],0,'known','3DMark 2001 water, texm3x3spec form'),
            Shader(1,[TEX(66,0),TEX(73,1,src(T,0,md=4)),TEX(73,2,src(T,0,md=4)),TEX(77,3,src(T,0,md=4)),AR(1,dst(R,0),src(T,3))],0,'known','3DMark 2001 water, texm3x3vspec form')]
# ---------------------------------------------------------------- the refused forms' groups
WHY={1:'version',2:'an instruction not taken',3:'a register or modifier not taken',4:'too many textures or temporaries',5:'too many instructions',
     6:'too many constants',7:'a co-issued pair reading its partner',8:'no result',9:'the tokens end early'}
PROBE={67:'VXPSQ texbem with more units (REVIEW_860D 65a)',68:'VXPSQ texbem with more units (REVIEW_860D 65a)',69:'VXPSQ texreg2ar / gb',70:'VXPSQ texreg2ar / gb',
       82:'VXPSQ texreg2rgb',85:'VXPSQ texdp3',83:'VXPSQ texdp3tex',71:'VXPSQ texm3x2',72:'VXPSQ texm3x2',84:'VXPSQ texm3x2depth',86:'VXPSQ texm3x3 (vector result)',
       65:'VXPSQ texkill forms',64:'VXPSQ texcoord forms',73:'VXPSQ texm3x3 forms',74:'VXPSQ texm3x3 forms',76:'VXPSQ texm3x3 forms',77:'VXPSQ texm3x3 forms'}
P_UNIT4='a fourth texture unit: the packet ABI widened, then a probe (with 65a: the water needs t0-t3)'
P_BEMU='VXPSQ texbem with more units (REVIEW_860D 65a)'
P_BEM0='VXPSQ texbem with t0 read (the du dv texel also a colour)'
P_M3X2='VXPSQ texm3x2'
P_REG2='VXPSQ texreg2ar / gb'
# .865 (REVIEW_864A 69c): the (b) list in the order DirectX 8 games use the forms, not by the generator's counts
RANK=[P_UNIT4,P_BEMU,P_M3X2,P_BEM0,P_REG2]
def classify(sh,why,badop):
    """('a', reason) the compiler has no code for it yet; ('b', probe) the engine's ability unknown: a probe first"""
    ops=[i.op for i in sh.ins]
    if why==2 and badop in (9,88):return 'a','dp4 / cmp (ps.1.2): compiled since .877, refused until ps.1.2 is offered (vx_d3d_ps_max)'
    if why==2 and badop==0:return 'a','nop'
    bems=[i for i in sh.ins if i.op in (67,68)]
    if bems:  # .865 (69c): texbem's refusals by what each one asks
        if len(bems)>1:return 'b','VXPSQ texbem twice in one shader'
        d,sr=bems[0].d&0x7FF,bems[0].srcs[0]&0x7FF
        if d!=1 or sr!=0:return 'a','compiler: texbem on other stages (into t2 / t3, or from t1 / t2; the driver takes t1 from t0)'
        if any(i.op<64 and any(((x>>28)&7)==T and (x&0x7FF)==sr for x in i.srcs) for i in sh.ins):return 'b',P_BEM0
        if any(i.op in PROBE and i.op not in (67,68) for i in sh.ins) or sum(1 for i in sh.ins if i.op==66)>1:return 'b',P_BEMU
    if why==4:return 'b',P_UNIT4
    if badop in (71,72):return 'b',P_M3X2
    if badop in (69,70):return 'b',P_REG2
    if badop in PROBE:return 'b',PROBE[badop]
    tops=[o for o in ops if o in PROBE and o not in (66,)]
    if why in (2,3) and tops:
        o=tops[0];return 'b',P_M3X2 if o in (71,72) else P_REG2 if o in (69,70) else P_BEMU if o in (67,68) else PROBE[o]
    return 'a',WHY.get(why,'why %d'%why)
# ---------------------------------------------------------------- run
shaders=known()
for v in range(4):shaders+=layer1(v)
for v in range(4):shaders+=layer2(v)
for v in range(4):shaders+=layer3(v)
# .866 (REVIEW_865B 71b, T864: 244 PSGEN shaders refused by Direct3D 8's runtime, CreatePixelShader 8876086C, the same on both chips): the
# runtime's own rules the generator broke, applied here; a shader they refuse is "invalid D3D8", counted apart (never compiled or drawn)
def d3d8_valid(s):
    for i in s.ins:
        if i.op not in ARITH_NS or i.op==0:continue  # the arithmetic instructions (cnd 80, cmp 88 too)
        if s.ver==0 and len(set(x&0x7FF for x in i.srcs if ((x>>28)&7)==T))>1:return False  # ps.1.0: one t register an instruction
        if s.ver==0 and len(set(x&0x7FF for x in i.srcs if ((x>>28)&7)==V))>1:return False  # ps.1.0: one v register an instruction (.867, REVIEW_866B 75e: T866's 8 refusals)
        if i.op==18 and ((i.srcs[0]>>24)&0xF) in (1,2,3,4,5):return False  # lrp's first source: no negate, _bias or _bx2 (1-x and .a pass)
        if i.op==8 and i.d is not None and ((i.d>>16)&0xF)==0x8:return False  # dp3 never writes .a alone
    return True
invalid=[s for s in shaders if not d3d8_valid(s)]
shaders=[s for s in shaders if d3d8_valid(s)]
seen=set();uniq=[]
for s in shaders:
    k=s.text()
    if k in seen:continue
    seen.add(k);uniq.append(s)
shaders=uniq
res=[];as11={}
for s in shaders:
    tok=s.tokens();ok,why,badop=compile_(tok);res.append((s,ok,why,badop))
    if s.ver>=2:tok[0]=0xFFFF0101;as11[id(s)]=compile_(tok)  # ps.1.2 / 1.3: what the version alone blocks (the device offers ps.1.1)
# .865 (REVIEW_864A 69e a): r0.a checked too: each form VXDX8 PSGEN can draw, with room for one more arithmetic instruction, again with
# "mov r0, r0.a" at the end (its alpha in every channel)
def drawable(s):
    if s.ver>1 or any(i.op not in GENOPS or i.op in (9,88) for i in s.ins):return False
    return not (any(i.op==64 for i in s.ins) and any(i.op==65 for i in s.ins))
GENOPS=set(ARITH_NS)|{66,81,64,65}
for s,ok,why,badop in list(res):
    if not ok or not drawable(s) or sum(1 for i in s.ins if i.op<64 and i.op!=0)>=8:continue
    a=Shader(s.ver,s.ins+[AR(1,dst(R,0),src(R,0,0xFF))],s.layer,s.group+' (alpha)',s.known)
    if a.text() in seen or not d3d8_valid(a):continue
    seen.add(a.text());shaders.append(a);o,w,b=compile_(a.tokens());res.append((a,o,w,b))
# coverage: each instruction / modifier against compiled / refused, per version
cov=collections.OrderedDict()
def mark(key,ver,ok):
    c=cov.setdefault(key,[[0,0] for _ in range(4)]);c[ver][0 if ok else 1]+=1
for s,ok,why,badop in res:
    for i in s.ins:
        if i.op in OPS:mark(OPS[i.op],s.ver,ok)
        if i.d is not None and i.op<64:
            sh,sat=(i.d>>24)&0xF,(i.d>>20)&1
            if sh:mark('modifier '+SHTXT.get(sh,'?'),s.ver,ok)
            if sat:mark('modifier _sat',s.ver,ok)
            if i.co:mark('co-issue',s.ver,ok)
            m=(i.d>>16)&0xF
            if m!=0xF:mark('mask '+MASKTXT.get(m,'?'),s.ver,ok)
        for x in i.srcs:
            md,sw=(x>>24)&0xF,(x>>16)&0xFF
            if md:mark('source '+(MODS[md][0]%'x' if md in MODS else 'mod%d'%md),s.ver,ok)
            if sw!=0xE4:mark('swizzle '+SWZ.get(sw,'?'),s.ver,ok)
            if i.op<64:mark('source file '+FILE[(x>>28)&7],s.ver,ok)
L=[]
nok=sum(1 for r in res if r[1]);L.append('ps_gen (REVIEW_860E 66a-66c): %d shaders, %d compiled, %d refused; %d more generated that Direct3D 8 refuses (invalid D3D8: REVIEW_865B 71b, left out)'%(len(res),nok,len(res)-nok,len(set(s.text() for s in invalid))))
for layer,name in ((0,'known content'),(1,'layer 1 (texture sequences)'),(2,'layer 2 (arithmetic forms)'),(3,'layer 3 (pairs and limits)')):
    row=[r for r in res if r[0].layer==layer]
    L.append('  %-28s %5d shaders: '%(name,len(row))+', '.join('ps.1.%d %d/%d'%(v,sum(1 for r in row if r[0].ver==v and r[1]),sum(1 for r in row if r[0].ver==v)) for v in range(4))
             +'; ps.1.2 / 1.3 with the version token 1.1: %d/%d'%(sum(1 for r in row if r[0].ver>=2 and as11[id(r[0])][0]),sum(1 for r in row if r[0].ver>=2)))
L.append('');L.append('KNOWN CONTENT')
for s,ok,why,badop in res:
    if s.layer==0:
        g=classify(s,why,badop) if not ok else ('','')
        L.append('  %-8s %s: %s%s'%('compiled' if ok else 'REFUSED',s.known,s.text(),'' if ok else '  [why %d %s, op %s; group %s: %s]'%(why,WHY.get(why,''),OPS.get(badop,badop),g[0],g[1])))
L.append('');L.append('COVERAGE (compiled / refused, by version)')
L.append('  %-22s %-12s %-12s %-12s %-12s'%('','ps.1.0','ps.1.1','ps.1.2','ps.1.3'))
for k,c in cov.items():L.append('  %-22s '%k+' '.join('%-12s'%('%d/%d'%(a,b)) for a,b in c))
groups=collections.OrderedDict()
for s,ok,why,badop in res:
    if ok or s.layer==0:continue
    if why==1 and s.ver>=2:
        o2,w2,b2=as11[id(s)]
        g=('a','ps.1.%d not offered (the device offers ps.1.1); its instructions compile as ps.1.1'%s.ver) if o2 else classify(s,w2,b2)
    else:g=classify(s,why,badop)
    groups.setdefault(g,[]).append(s)
L.append('');L.append('REFUSED, (a) the compiler has no code for it yet')
for (gk,gn),l in sorted(groups.items(),key=lambda x:-len(x[1])):
    if gk=='a':L.append('  %5d  %s   e.g. %s'%(len(l),gn,l[0].text()))
L.append('');L.append('REFUSED, (b) the engine\'s ability unknown: a probe first (in the order games use the forms: REVIEW_864A 69c; the counts are the generator\'s)')
for (gk,gn),l in sorted(groups.items(),key=lambda x:(RANK.index(x[0][1]) if x[0][1] in RANK else len(RANK),-len(x[1]))):
    if gk=='b':L.append('  %5d  %s   e.g. %s'%(len(l),gn,l[0].text()))
L.append('');L.append('EVERY SHADER (layer, result, text)')
for s,ok,why,badop in res:L.append('  %d %s %s'%(s.layer,('ok' if ok else 'why%d%s'%(why,' op%d'%badop if badop else '')).ljust(10),s.text()))
open(os.path.join(here,'ps_cov.txt'),'w').write('\n'.join(L)+'\n')
for l in L[:6]:print(l)
# ---------------------------------------------------------------- 66d: the reference and VXDX8 PSGEN's cases
# The colours VXDX8 PSGEN draws with (t_ps's): three one-colour textures, diffuse, specular, c0-c7 set before the shader (a def wins)
TCOL=(0xC0CC6633,0x404080FF,0xFF80C040,0x60E02090);  # .865: a fourth (stage 3) for the forms that read t3
DIF=0x8099CC66;SPC=0x001A334D
KC=((0.5,0.25,0.75,1.0),(0.2,0.1,0.3,0.5),(0.3,0.6,0.9,0.4),(0.75,0.5,0.25,1.0),(0.1,0.9,0.5,0.2),(0.6,0.3,0.15,0.8),(0.45,0.55,0.65,0.35),(0.2,0.7,0.4,0.6))
def f4(argb):return [((argb>>16)&255)/255.0,((argb>>8)&255)/255.0,(argb&255)/255.0,(argb>>24)/255.0]
def fl(u):return struct.unpack('<f',struct.pack('<I',u))[0]
def ps_reference(tok,clamp):
    """Direct3D 8's ps.1.x on one pixel: tok[0] the version; textures, colours and constants as above. clamp: each result held to
    -1..1 (MaxPixelShaderValue 1, as Direct3D's reference does); without it, as vx_ps_cases.h's ps_ref. Returns r0's r g b, 0..1."""
    t=[f4(c) for c in TCOL];v=[f4(DIF),f4(SPC)];c=[list(k) for k in KC];r=[[0.0]*4,[0.0]*4]
    def mod(x,md):return -x if md==1 else x-0.5 if md==2 else -(x-0.5) if md==3 else 2*x-1 if md==4 else -(2*x-1) if md==5 else 1-x if md==6 else x
    def rd(s):
        ty,n,sw,md=(s>>28)&7,s&0x7FF,(s>>16)&0xFF,(s>>24)&0xF;p=r[n&1] if ty==0 else v[n&1] if ty==1 else c[n&7] if ty==2 else t[n&3]
        return [mod(p[(sw>>(2*k))&3],md) for k in range(4)]
    i=1;pend=None
    def flush():
        nonlocal pend
        if pend:
            d,m,res=pend
            for k in range(4):
                if m&(1<<k):d[k]=res[k]
            pend=None
    while True:
        tk=tok[i];i+=1;op=tk&0xFFFF
        if op==0xFFFF:break
        if op==81:
            d=tok[i];c[d&7]=[max(-1.0,min(1.0,0.0 if fl(x)!=fl(x) else fl(x))) for x in tok[i+1:i+5]];i+=5;continue
        if op==66 or op==65:i+=1;continue  # texkill: a pixel drawn has nothing changed
        if op==64:t[tok[i]&3]=[0.5,0.5,0.0,1.0];i+=1;continue  # texcoord: PSGEN draws these with u = v = 0.5 everywhere (69e b)
        if op==0:continue
        ns=ARITH_NS[op];co=(tk>>30)&1;d=tok[i];i+=1;n=d&0x7FF;mask=(d>>16)&0xF or 0xF;sh=(d>>24)&0xF;sat=(d>>20)&1
        dst=r[n&1]
        if not co:flush()
        s=[rd(tok[i+k]) for k in range(ns)];i+=ns
        if op==1:res=s[0]
        elif op==2:res=[s[0][k]+s[1][k] for k in range(4)]
        elif op==3:res=[s[0][k]-s[1][k] for k in range(4)]
        elif op==5:res=[s[0][k]*s[1][k] for k in range(4)]
        elif op==4:res=[s[0][k]*s[1][k]+s[2][k] for k in range(4)]
        elif op==18:res=[s[0][k]*s[1][k]+(1-s[0][k])*s[2][k] for k in range(4)]
        elif op==80:res=[s[1][k] if s[0][k]>0.5 else s[2][k] for k in range(4)]
        elif op==8:res=[s[0][0]*s[1][0]+s[0][1]*s[1][1]+s[0][2]*s[1][2]]*4
        else:raise ValueError(op)
        res=[x*(2 if sh==1 else 4 if sh==2 else 0.5 if sh==0xF else 1) for x in res]
        if sat:res=[min(1.0,max(0.0,x)) for x in res]
        if clamp:res=[min(16.0,max(-16.0,x)) for x in res]  # .868 (77c): MaxPixelShaderValue 4; .870 (79c): 16
        if pend:  # the second of a co-issued pair: both written now
            flush()
            for k in range(4):
                if mask&(1<<k):dst[k]=res[k]
        else:pend=(dst,mask,res)
    flush()
    return [min(1.0,max(0.0,x)) for x in r[0][:3]]
def rgb(o):return (int(o[0]*255+0.5)<<16)|(int(o[1]*255+0.5)<<8)|int(o[2]*255+0.5)
gen=[]
for s,ok,why,badop in res:
    if not ok or not drawable(s):continue
    tok=s.tokens();gen.append((s,tok,rgb(ps_reference(tok,1)),rgb(ps_reference(tok,0))))
H=['/* vx_psgen_cases.h: made by tests/ps_gen.py (REVIEW_860E 66d), do not edit. Every shader of the generator the compiler takes that',
   ' * VXDX8 PSGEN can draw with one-colour textures (tex, texcoord, texkill, def and arithmetic; t0-t3), its tokens and the colour Direct3D 8 gives:',
   ' * want with each result held to -16..16 (MaxPixelShaderValue 16, .870), want_u without (vx_ps_cases.h ps_ref). The textures, colours and',
   ' * constants are VXDX8 t_ps\'s, a fourth texture 60E02090 on stage 3, c2-c7 below. */','#ifndef VX_PSGEN_CASES_H','#define VX_PSGEN_CASES_H',
   'static const float psg_kc[8][4]={'+','.join('{%s}'%','.join('%.6ff'%x for x in k) for k in KC)+'};',
   'static const unsigned long psg_tok[]={']
at=0;rows=[]
for s,tok,w,wu in gen:
    H.append(' '+','.join('0x%XUL'%x for x in tok)+',')
    ntex=1+max([i.d&0x7FF for i in s.ins if i.op==66]+[-1])
    kind=1 if any(i.op==64 for i in s.ins) else 2 if any(i.op==65 for i in s.ins) else 0
    tcm=sum(1<<(i.d&3) for i in s.ins if i.op==64)
    rows.append(' {%d,%d,%d,%d,%d,0x%06XUL,0x%06XUL,"%s"},'%(at,len(tok),ntex,kind,tcm,w,wu,s.text().replace('"','')));at+=len(tok)
H.append(' 0};');H.append('typedef struct {unsigned short at,ntok,ntex,kind,tcmask;unsigned long want,want_u;const char *text;} psg_case; /* kind 1: texcoord (u = v = 0.5 everywhere), 2: texkill (the left half of the cell killed); tcmask the texcoord registers */')
H.append('static const psg_case psg[]={');H+=rows;H.append('};');H.append('#define PSG_N (sizeof(psg)/sizeof(psg[0]))');H.append('#endif')
hp=os.path.join(here,'..','src','vx_psgen_cases.h');new='\n'.join(H)+'\n'
if UPDATE or not os.path.exists(hp):open(hp,'w').write(new)
elif open(hp).read()!=new:print('WRONG src/vx_psgen_cases.h is not what the generator makes now (ps_gen.py --update)');sys.exit(1)
print('PSGEN: %d cases (%d where holding results to -1..1 changes the colour)'%(len(gen),sum(1 for g in gen if g[2]!=g[3])))
# .865 (REVIEW_864A 69e b): "compiled" and "drawn" apart in the report
nd=collections.Counter()
for s,ok,why,badop in res:
    if ok and not drawable(s):nd[', '.join(sorted(set(OPS[i.op] for i in s.ins if i.op>=64 and i.op!=81 and i.op!=66))) or 'other']+=1
with open(os.path.join(here,'ps_cov.txt'),'a') as f:
    f.write('\nDRAWN ON THE BOARD (VXDX8 PSGEN): %d of the %d compiled forms (r0.a too: an alpha variant of each with room); compiled but not drawn by PSGEN:\n'%(len(gen),sum(1 for r in res if r[1])))
    for k,n in nd.most_common():f.write('  %5d  %s%s\n'%(n,k,' (VXDX8 PS t_ps_m3 draws its four shapes)' if 'texm3x3' in k else ' (VXDX8 PS: the bump cases, t_ps_bumpfmt)' if 'texbem' in k else ''))
# the reference checked against vx_ps_cases.h's ps_ref (VXDX8's own, without the -1..1 hold) on every case: within one step a channel
HC=r'''#include <stdio.h>
#include <string.h>
#include "vx_ps_cases.h"
#include "vx_psgen_cases.h"
static void f4(unsigned long a,float o[4]){o[0]=(float)((a>>16)&255)/255.0f;o[1]=(float)((a>>8)&255)/255.0f;o[2]=(float)(a&255)/255.0f;o[3]=(float)(a>>24)/255.0f;}
static unsigned long b(float f){if(f<0)f=0;if(f>1)f=1;return (unsigned long)(f*255.0f+0.5f);}
int main(void){float t[4][4],v[2][4],c[8][4],o[4];unsigned i;int bad=0;memset(t,0,sizeof(t));
 f4(0xC0CC6633UL,t[0]);f4(0x404080FFUL,t[1]);f4(0xFF80C040UL,t[2]);f4(0x60E02090UL,t[3]);f4(0x8099CC66UL,v[0]);f4(0x001A334DUL,v[1]);memcpy(c,psg_kc,sizeof(c));
 for(i=0;i<PSG_N;i++){unsigned long w,k;float t2[4][4];int q;memcpy(t2,t,sizeof(t2));for(q=0;q<4;q++)if(psg[i].tcmask&(1u<<q)){t2[q][0]=t2[q][1]=0.5f;t2[q][2]=0.0f;t2[q][3]=1.0f;}ps_ref(psg_tok+psg[i].at,t2,v,c,o);w=(b(o[0])<<16)|(b(o[1])<<8)|b(o[2]);
  for(k=0;k<24;k+=8){long d=(long)((w>>k)&255)-(long)((psg[i].want_u>>k)&255);if(d<-1||d>1){printf("WRONG ref %s: ps_ref %06lX, ps_gen %06lX\n",psg[i].text,w,psg[i].want_u);bad++;break;}}}
 printf("%d\n",bad);return bad?1:0;}'''
import subprocess,tempfile
with tempfile.TemporaryDirectory() as td:
    cf=os.path.join(td,'psg_ref.c');open(cf,'w').write(HC);ex=os.path.join(td,'psg_ref')
    rc=subprocess.run(['gcc','-std=c99','-O1','-I'+os.path.join(here,'..','src'),cf,'-o',ex],capture_output=True,text=True)
    if rc.returncode:print('WRONG the reference check did not build: '+rc.stderr[:400]);sys.exit(1)
    o=subprocess.run([ex],capture_output=True,text=True)
    if o.returncode:print(o.stdout[-2000:]);print('WRONG ps_gen\'s reference and ps_ref differ');sys.exit(1)
print('PSGEN reference: agrees with vx_ps_cases.h ps_ref on all %d cases (unheld results)'%len(gen))
# expectations
ef=os.path.join(here,'ps_cov_expected.txt')
cur={s.text():('ok' if ok else 'why%d'%why) for s,ok,why,badop in res}
if UPDATE or not os.path.exists(ef):
    open(ef,'w').write(''.join('%s\t%s\n'%(v,k) for k,v in cur.items()));print('expectations written: %d forms'%len(cur));sys.exit(0)
exp={}
for line in open(ef):
    v,k=line.rstrip('\n').split('\t',1);exp[k]=v
lost=[k for k,v in exp.items() if v=='ok' and cur.get(k)!='ok']
gained=[k for k,v in cur.items() if v=='ok' and exp.get(k)!='ok']
other=[k for k in cur if k in exp and cur[k]!=exp[k] and cur[k]!='ok' and exp[k]!='ok']
for k in lost:print('WRONG no longer compiled: %s (%s)'%(k,cur.get(k,'not generated')))
for k in gained[:20]:print('new   compiled now: %s'%k)
if len(gained)>20:print('new   ... %d more compiled now (ps_gen.py --update keeps them)'%(len(gained)-20))
if other:print('note  %d refused forms refused for another reason now'%len(other))
print('ps_gen: %d failure(s) (%d forms no longer compiled, %d newly compiled)'%(len(lost),len(lost),len(gained)))
sys.exit(1 if lost else 0)
