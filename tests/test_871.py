#!/usr/bin/env python3
"""test_871.py (.871): CRITIQUE_R9_868_B's fixes and SPD871's exact forms on the host, from the driver's own C where it can be cut out.
  python3 tests/test_871.py     (exit 1 on a difference)"""
import os,subprocess,sys,tempfile,re,random
here=os.path.dirname(os.path.abspath(__file__));root=os.path.dirname(here);src=os.path.join(root,'src');gl=os.path.join(root,'gl')
fails=0
def check(ok,name):
 global fails
 print(('ok    ' if ok else 'WRONG ')+name)
 if not ok:fails+=1
def rd(*p):return open(os.path.join(root,*p),encoding='latin-1').read()
def cc(code,name,extra=(),inc=(src,)):
 d=tempfile.mkdtemp();c=os.path.join(d,name+'.c');open(c,'w').write(code);exe=os.path.join(d,name)
 r=subprocess.run(['gcc','-std=gnu99','-O1']+['-I'+i for i in inc]+[c]+list(extra)+['-lm','-o',exe],capture_output=True,text=True)
 if r.returncode:print(r.stderr[:1500]);return 99,''
 r=subprocess.run([exe],capture_output=True,text=True);return r.returncode,r.stdout
def cut(text,start,end_marker='\n}'):
 i=text.index(start);j=text.index(end_marker,i)+len(end_marker);return text[i:j]
# R9-26: the override put back into the context that took it
rc,_=cc(r'''#include "vx_d3d_core.c"
int main(void){static vx_d3d_context c,d;uint32_t k,bad=0;
 for(k=0;k<8;k++){c.state.tss[k][11]=k;c.state.tss[k][24]=0x55;c.state.tss[k][1]=4;}d=c;
 tn_tss(&c,1);if(vx_d3d_tn_ov_ctx()!=&c)bad|=1;vx_d3d_tn_restore(&d);if(vx_d3d_tn_ov_ctx()!=&c)bad|=2;
 vx_d3d_tn_restore(&c);if(vx_d3d_tn_ov_ctx())bad|=4;for(k=0;k<8;k++)if(c.state.tss[k][11]!=k||c.state.tss[k][24]!=0x55||c.state.tss[k][1]!=4)bad|=8;
 tn_tss(&c,1);vx_d3d_tn_reset();if(vx_d3d_tn_ov_ctx())bad|=16;return bad!=0;}''','tn',[os.path.join(src,'vx_native3d_hw.c')])
check(rc==0,'R9-26: the T&L override is put back into the context that took it (only that one), and the reset forgets it')
h=rd('src','vx_d3d_hal.c')
check('tn_putback();vx_d3d_tn_reset();' in h and 'tn_putback(); /* .871 (R9-26)' in h and 'if(contexts[j].handle&&&contexts[j].core==o)' in h,'R9-26: call_reset and a context create put it back first, only into a live slot')
# R9-28: the clip vertex's texture outputs cleaned
rc,out=cc(r'''#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <float.h>
#include <string.h>
#include "vx_d3d_vs.inc"
int main(void){vx_vs_out o;vx_vs_cv v;int k,bad=0;memset(&o,0,sizeof(o));for(k=0;k<32;k++)o.t[k>>2][k&3]=(float)k;o.t[0][1]=INFINITY;o.t[3][2]=NAN;o.t[7][3]=-INFINITY;
 vx_vs_cv_from(&o,&v);for(k=0;k<32;k++){const float w=(k==1||k==14||k==31)?0.0f:(float)k;if(memcmp(&v.a[9+k],&w,4))bad++;}printf("%d\n",bad);return bad!=0;}''','vs')
check(rc==0,'R9-28: a texture output that is no number is 0 in the clip vertex; the others as given')
# R9-25: the slot rule (through the real validator in test_core: T147 without 01/90 bit 0 refused); the VXPSQ P verdict
check('VX_SLOT_BAD((w2>>14)&7,(w2>>8)&0x3F,((w2&0xFFUL)<<4)|(w1>>28))||VX_SLOT_BAD((w1>>18)&7,(w1>>12)&0x3F,w1&0xFFFUL)' in rd('src','vx_native3d_hw.c'),'R9-25: validate_x tests the A and B sources of every instruction against 01/90 (C taken: XP\'s T147)')
check("letter=='P'){const int ok=r1==VX3DN_BAD_PACKET;" in rd('src','vx_psq_test.c'),'R9-25: VXPSQ v2.0 passes P only when the VxD refuses it')
# R9-29, R9-30, U8
v=rd('src','vx_native3d_vxd.c')
check(v.count('if(GB_BENCHED_ME()){vx3dn_giveup_guard[4]++;cs_leave();return VX3DN_LOST;}')==2,'R9-29: the bench tested again under the engine lock (submit_impl, batch_impl)')
check('if(cons&&vx3dn_stage<3)*cons=0;' in v and 'if(!rc||cons)(*done)++;' in v,'R9-30: a register-path recovery before the engine started (stage below 3) is not counted done in batch_entry')
check(v.count('fx_owner=fx_inflight&&fx_owner!=fx_powner?0:fx_powner;')==2,'U8: groups of two programs in flight name no owner (both kick paths)')
check('if(qr){if(cons&&qr==VX3DN_RECOVERED)*cons=0;cs_leave();return qr;}' in v,'review of .871 #1: a recovery in the query step leaves the packet not done (as batch_impl)')
check('if(p->shader.count>24||cnt>24)return VX3DN_BAD_HERE;' in rd('src','vx_native3d_hw.c'),'review of .871 #2: R9-25 reads inside the program words (.875: 96)')
# R9-31: the environment number's parser, cut from vxgl_icd.c
fn=cut(rd('gl','vxgl_icd.c'),'static int env_num(const char *s,DWORD *out) {','return 1;}')
rc,out=cc('#include <stdio.h>\ntypedef unsigned int DWORD;\n'+fn+r'''
int main(void){static const char *ok[]={"0","1999","4294967295","0x7CF","0XffffFFFF","2010"};static const DWORD ov[]={0,1999,4294967295u,1999,0xFFFFFFFFu,2010};
 static const char *no[]={"02000x","-1","1999xyz","","0x","4294967296","0x100000000"," 1999","1999 ","+5"};int k,bad=0;DWORD x;
 for(k=0;k<6;k++){if(!env_num(ok[k],&x)||x!=ov[k])bad|=1<<k;}for(k=0;k<10;k++)if(env_num(no[k],&x))bad|=0x100<<k;printf("%x\n",bad);return bad!=0;}''','envnum',inc=())
check(rc==0,'R9-31: GLCOMPAT and the other environment numbers: decimal or 0x hex, the whole string, no overflow (%s)'%out.strip())
check('0x' in fn and '"02000"' not in fn,'R9-31: "02000" reads as decimal 2000 (no octal)')
check('GLCOMPAT %u (in effect: %u)' in rd('gl','vxgl_icd.c'),'R9-31: the log line names the year in effect')
# R9-32: the shader extensions' years
y=rd('gl','vxgl_extyear.h')
check(all('{"%s",2003}'%n in y for n in ('GL_ARB_fragment_shader','GL_ARB_shader_objects','GL_ARB_vertex_shader')),'R9-32: ARB shader objects, vertex and fragment shaders 2003')
check('len>1340' in rd('src','vx_glcompat_test.c') and '>1340' in rd('gl','host','vxgl_host.c'),'R9-32 / REVIEW_870A 81a: the 1999 list held to 1,340 characters (VXGLCMP v1.4, the GL host)')
# R9-33
hw=rd('src','vx_native3d_hw.c')
check('const vx3dn_vertex *a=p->vertices,*e;' in hw and hw.count('e=a+p->vertex_count;a<e;')==2,'R9-33: the plain array\'s end made in the plain branches only')
# S26: the stipple index stepped, cut from vxgl_tris.c, against the divide over counts, resets and factor changes
fn=cut(rd('gl','vxgl_tris.c'),'static GLuint stip_q(vxgl_ctx *c) {','return c->stq_q;}')
rc,out=cc(r'''#include <stdio.h>
#include <stdint.h>
typedef unsigned int GLuint;uint32_t vx_d3d_spd871=1;
typedef struct {GLuint stip_count,stip_factor,stq_c,stq_f,stq_q,stq_r;} vxgl_ctx;
'''+fn+r'''
int main(void){vxgl_ctx c={0};unsigned long long x=871;long bad=0,k;
 for(k=0;k<3000000;k++){x=x*6364136223846793005ULL+1442695040888963407ULL;
  if((x>>60)==0)c.stip_count=(GLuint)(x>>20)&0xFFFF;else if((x>>58)==1)c.stip_factor=1+(GLuint)((x>>30)&255);else if((x>>56)==3)c.stip_count=0xFFFFFFFFu;else c.stip_count++;
  if(!c.stip_factor)c.stip_factor=1;if(stip_q(&c)!=c.stip_count/c.stip_factor)bad++;}
 printf("%ld\n",bad);return bad!=0;}''','stip',inc=())
check(rc==0,'S26: the stepped stipple index equals count / factor over 3,000,000 random steps, resets, wraps and factor changes')
# S17, S20, S18, S22, S25, S27, S28, S29 by their forms
check(' if(same&&xpw_ne(words,xp_last,n))same=0;' in hw and 'xpw_cp(xp_last,words,n)' in hw,'S17: the program cache by REPE CMPSD / REP MOVSD (host: memcmp / memcpy)')
check(v.count('copy_words(fx_fly,fx_sum,fx_nsum*24)')==2,'S20: the in-flight record copied in one block on both kick paths (32 x 6 words, the same layout)')
check('uint32_t e0=0,i7=0;if(pf){e0=' in v,'S18: the profile loads only with the profile on')
check('const uint32_t jn=!tn_proj[k]?(cnt>1?2U:1U):4U;' in rd('src','vx_d3d_tnl.inc'),'S22: without PROJECTED only the read outputs made')
t=rd('gl','vxgl_tris.c')
check(t.count('c->vcap=verts_cap_x(c);')==2 and 'if(!same){memcpy(vp' in t,'S25 / S27: the capacity with each layout; the viewport copy only when not proved equal')
s=rd('gl','vxgl_ssepass.c')
check('st->kf_ok=0;st->kvs_ok=0;' in s and 'vxgl_eqw(&st->kf_e,&st->fogend,4)' in s,'S28: the fog splats and the stride only when they changed (bit for bit), forgotten with the constants')
check('inc[i] = (GLubyte)' in rd('gl','mesa','src','mesa','main','extensions.c'),'S29: one selection for the length and the copy')
# SPD871's wiring
m=rd('src','vxd_main.c')
check('spd871' not in m+v+hw+h+t,'.872: SPD871 hard-coded (T871: on faster on four tests, never slower)')
check('"SPD869",' not in rd('src','vx_reg_test.c') and '"SPD871",' not in rd('src','vx_reg_test.c'),'VXREG: SPD869\'s and SPD871\'s rows gone')
check('vx_hal_spd869' not in m+v+hw and 'vx_d3d_spd869' not in rd('src','vx_d3d_core.c')+h+t,'SPD869 hard-coded: its switch gone everywhere')
# REVIEW_869A 80d: the report, cut from VXREG and run on a made-up A/B
fn=cut(rd('src','vx_reg_test.c'),'static int dcmp(','return n?0:1;}')
d=tempfile.mkdtemp();ab=os.path.join(d,'AB')
for k,(r,on) in enumerate([('10',0),('21',1),('31',1),('40',0)]):
 os.makedirs(os.path.join(ab,r));base=[20.0,20.1,20.0,19.9][k]
 open(os.path.join(ab,r,'VXA_HW.CSV'),'w').write('frame,ms\n'+''.join('%d,%f\n'%(i+1,base*(0.95 if on else 1.0)+0.01*i) for i in range(15)))
 open(os.path.join(ab,r,'VXB_HW.CSV'),'w').write('frame,ms\n'+''.join('%d,%f\n'%(i+1,[50.0,50.6,50.1,50.4][k]) for i in range(5)))
 open(os.path.join(ab,r,'HB_VAL.TXT'),'w').write('D3D8 640x480 harbor-dawn repeat 1\n200/200 frames | 7.39 FPS | mean 135.32 ms | median %.2f ms | p95 1 ms\n'%([118.7,118.8,118.6,118.75][k]))
rc,out=cc(r'''#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <glob.h>
#define MAX_PATH 260
#define _snprintf snprintf
typedef void* HANDLE;
#define INVALID_HANDLE_VALUE ((HANDLE)0)
typedef struct {char cFileName[MAX_PATH];} WIN32_FIND_DATAA;
static glob_t G;static size_t gi;static void bs(char *p){for(;*p;p++)if(*p=='\\')*p='/';}
static HANDLE FindFirstFileA(const char *pat,WIN32_FIND_DATAA *fd){char p[MAX_PATH];strcpy(p,pat);bs(p);if(glob(p,0,0,&G)||!G.gl_pathc)return 0;gi=0;strcpy(fd->cFileName,strrchr(G.gl_pathv[0],'/')+1);return (HANDLE)1;}
static int FindNextFileA(HANDLE h,WIN32_FIND_DATAA *fd){if(++gi>=G.gl_pathc)return 0;strcpy(fd->cFileName,strrchr(G.gl_pathv[gi],'/')+1);return 1;}
static void FindClose(HANDLE h){globfree(&G);}
static FILE *wfopen(const char *p,const char *m){char q[MAX_PATH];strcpy(q,p);bs(q);return fopen(q,m);}
#define fopen wfopen
'''+fn+'\nint main(int c,char **v){return ab_report("'+ab+'");}','abr',inc=())
log=open('VXAB.LOG').read() if os.path.exists('VXAB.LOG') else ''
if os.path.exists('VXAB.LOG'):os.remove('VXAB.LOG')
check(rc==0 and re.search(r'VXA_HW .* on faster',log) and re.search(r'VXB_HW .* noise',log) and re.search(r'D3D8 harbor-dawn .* noise',log),'REVIEW_869A 80d: VXREG ABREPORT: a 5% change past the spread "on faster", one inside it "noise", HarborBench\'s medians too')
q=rd('tools','pkg','make_quick.py')
check("a('VXREG.EXE ABREPORT %s\\\\AB_%s'%(T,nm))" in q,'80d / 81c: QUICK\'s A/B ends with the report')
check('else if(k==63)break;' in rd('src','vx_tlp_test.c') and 'for(i=g_secs||k<=3?0:3;i<k;i++)' in rd('src','vx_tlp_test.c'),'81c: VXTLP v1.63: 63 timed frames, the first 3 left out of the CSV')
pq=rd('src','vx_psq_test.c');gc=rd('src','vx_glcompat_test.c')
check("if(letter=='P'){const int ok=r1==VX3DN_BAD_PACKET;" in pq and 'P: refused by the VxD (R9-25)' in pq,'review of .871 B #2, #3: VXPSQ P passes only on the VxD\'s refusal; its summary line says so')
check('static const int junkv[12]={0,0,0,0,0,0,0,0,0,0,1,1}' in gc,'review of .871 B #1: VXGLCMP checks 02000 as 2000 (only -1 and 1999xyz ignored)')
check('l,k-k0,k>k0?t/(k-k0):0.0' in rd('src','vx_tlp_test.c'),'review of .871 B #4: VXTLP\'s log line from the frames its CSV keeps')
check('missing in round %s' in rd('src','vx_reg_test.c'),'review of .871 B #5: ABREPORT matches HarborBench scenes by name')
print('test_871: %d failure(s)'%fails);sys.exit(1 if fails else 0)
