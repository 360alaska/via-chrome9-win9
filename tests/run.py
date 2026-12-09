#!/usr/bin/env python3
"""Compile/check portable and linked driver code. Never performs hardware IO."""
import argparse,hashlib,json,os,subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def main():
 p=argparse.ArgumentParser();p.add_argument('--asan',action='store_true');p.add_argument('--ref',help='.552: the .551 source tree: its core is built as tests/ref_core.so and the new checks compare against it');a=p.parse_args()
 records=[]
 def run(name,cmd,extra=None):
  env=os.environ.copy();env.update(extra or {})
  r=subprocess.run(list(map(str,cmd)),cwd=ROOT,env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
  records.append({'name':name,'returncode':r.returncode,'output':r.stdout})
  print(name+': '+('PASS' if not r.returncode else 'FAIL'),flush=True)
  if r.stdout:print(r.stdout[-2200:],flush=True)
  if r.returncode:raise RuntimeError(name+' failed')
 try:
  run('host C library',['gcc','-std=c99','-shared','-fPIC','-O2','src/vx_d3d_core.c','src/vx_native3d_hw.c','-o','tests/core.so'])
  run('the DrawPrimitives2 replay tool (.517)',['gcc','-std=c99','-O2','-Isrc','tests/vx_replay.c','src/vx_d3d_core.c','src/vx_native3d_hw.c','-o','tests/vx_replay'])
  run('DP2/emitter/immediate contracts',[sys.executable,'tests/test_core.py'])
  run('.809 (O1): a call cut into segments that keep the template sends the packets of one call',[sys.executable,'tests/test_o1.py'])
  run('.810: the review of .809, the core (no depth surface, the bump matrix, colour-only alpha ops)',[sys.executable,'tests/test_810.py'])
  run('.734: a third T&L output set for a third stage (slot C)',[sys.executable,'tests/tnl_set3_cases.py'])
  run('.737: 3DMark\'s environment-bump layout through the T&L (stages 0 and 1 share a set, stage 2 its matrix)',[sys.executable,'tests/tnl_bump_env_cases.py'])
  run('.733: depth vertex fog on the engine\'s fog unit from W (ACCEL_D3D_TFOG): registers, no T&L fog, words otherwise the same, the cases left alone',[sys.executable,'tests/tnl_tfog_cases.py'])
  run('.730: every composed pixel program read with VIA\'s shader layout (docs/PIXEL_SHADER_ANSWERS.md), 3,000 random stage states',[sys.executable,'tests/ps_layout.py','tests/core.so','3000'])
  run('indexed packets: the HAL against its lists, the emitter by index and expanded, the validation (v10.470)',[sys.executable,'tests/test_fetch.py'])
  ref={}
  if a.ref: # .552
   # .559: the packet grew (512 vertices by index, .529-.558: 384): the reference is built from a copy of its sources with that one constant
   # set to this tree's, so its packets have this tree's layout
   import shutil,re
   rs=ROOT/'tests/ref_src';shutil.rmtree(rs,ignore_errors=True);shutil.copytree(Path(a.ref)/'src',rs,ignore=shutil.ignore_patterns('*.obj','*.o','gl','ddk','res'))
   ixv=re.search(r'^#define VX3DN_IX_VERTICES (\d+)',(ROOT/'src/vx_native3d.h').read_text(),re.M).group(1)
   h=rs/'vx_native3d.h';t=h.read_text();t2=re.sub(r'^#define VX3DN_IX_VERTICES \d+','#define VX3DN_IX_VERTICES '+ixv,t,flags=re.M);assert t2!=t or ixv=='384';h.write_text(t2)
   run('the reference core (.551) for the comparisons',['gcc','-std=c99','-shared','-fPIC','-O2',rs/'vx_d3d_core.c',rs/'vx_native3d_hw.c','-o','tests/ref_core.so']);ref={'VX_REF_CORE':str(ROOT/'tests/ref_core.so')}
  run('the answers kept for a state follow the state: one call against a call a command, 3,000 random streams'+(', and against .551' if a.ref else '')+' (.552)',[sys.executable,'tests/test_ep.py','3000'],ref)
  # the captured recordings (g.rec, tests/tnl_544.bin) are not in the public repository: their checks run only when the files are there
  if a.ref and (ROOT/'g.rec').exists():
   run('the recording\'s validated packets for the index check',[ROOT/'tests/vx_replay','g.rec','-q','-z','5'],{'VX_DUMP':str(ROOT/'tests/ixcheck_packets.bin')})
   run('the VxD\'s index check two a word: the arithmetic, and 20,000 changed packets against .551\'s loop (.552)',[sys.executable,'tests/test_ixcheck.py',ROOT/'tests/core.so',ROOT/'tests/ref_core.so',ROOT/'tests/ixcheck_packets.bin','20000'])
  else:run('the VxD\'s index check two a word: the arithmetic against the loop (.552; --ref adds the built function against .551)',[sys.executable,'tests/test_ixcheck.py'])
  # .553 (.552 changes): the scalar fog's bits, the span constants after a template reset and an FVF change; the packet copy by spans
  run('fog bits and span constants build (.553)',['gcc','-std=c99','-O2','-Isrc','tests/test_opt552.c','src/vx_native3d_hw.c','-o','tests/test_opt552','-lm'])
  run('scalar fog: 200,000 inputs bit for bit; span constants follow the template and the FVF (.553)',[ROOT/'tests/test_opt552'])
  if a.ref:run('packet copies by constant spans: 3,000 random packets, every byte as .551 copies them (.553)',[sys.executable,'tools/compare_cores.py',ROOT/'tests/ref_core.so',ROOT/'tests/core.so'])
  run('.819: the kernel test\'s C is the driver\'s C',[sys.executable,'tests/check_kernels_c.py'])
  run('the T&L group kernels: the assembled SSE2 bytes against the C kernels, 800 random frames (.544)',['clang','-m32','--target=i686-linux-gnu','-O2','-msse2','-nostdlib','-static','-ffreestanding','-fno-stack-protector','-fno-pic','-no-pie','-Wno-gnu-folding-constant','-Wa,--noexecstack','tests/test_tnl_asm.c','tests/tnl_kernels.s','-o','tests/test_tnl_asm'])
  run('the T&L group kernels, bytes == C',[ROOT/'tests/test_tnl_asm'])
  run('R1 (the T&L reworked): the tnq_ kernels, the assembled bytes against the C and against what the driver relies on',['clang','-m32','--target=i686-linux-gnu','-O2','-msse2','-nostdlib','-static','-ffreestanding','-fno-stack-protector','-fno-pic','-no-pie','-Wno-gnu-folding-constant','-Wa,--noexecstack','tests/test_tnq_asm.c','tests/tnl_kernels.s','-o','tests/test_tnq_asm'])
  run('R1: the tnq_ kernels, bytes == C',[ROOT/'tests/test_tnq_asm'])
  run('.768: VXKBENCH v2.0\'s rows on the host (the tool\'s frames, the board\'s kernel bytes and .767\'s two position kernels)',['clang','-m32','--target=i686-linux-gnu','-O2','-msse2','-nostdlib','-static','-ffreestanding','-fno-stack-protector','-fno-pic','-Wno-gnu-folding-constant','-Wno-unused-function','-Wa,--noexecstack','-Isrc','tests/test_kbench_frame.c','tests/tnl_kernels.s','tests/kbench_old.s','-o','tests/test_kbench_frame'])
  run('.768: VXKBENCH\'s rows do the same job and none faults',[ROOT/'tests/test_kbench_frame'])
  run('the T&L group kernels with tnk_light_h (.746)',['clang','-m32','--target=i686-linux-gnu','-O2','-msse2','-nostdlib','-static','-ffreestanding','-fno-stack-protector','-fno-pic','-no-pie','-Wno-gnu-folding-constant','-Wa,--noexecstack','-DLIGHT_SYM="_tnk_light_h"','tests/test_tnl_asm.c','tests/tnl_kernels.s','-o','tests/test_tnl_asm_s'])
  run('the T&L group kernels with tnk_light_h, bytes == C',[ROOT/'tests/test_tnl_asm_s'])
  run('.707: the T&L\'s four-places-a-word helpers against byte-by-byte answers',[sys.executable,'tests/tnl_bytewords.py'])
  if os.environ.get('VX_OLD_CORE'):run('.707: the T&L group path word for word against an earlier build\'s core (VX_OLD_CORE)',[sys.executable,'tests/tnl_xbuild_cases.py',os.environ['VX_OLD_CORE'],'tests/core.so','300'])
  if (ROOT/'tests/tnl_544.bin').exists():run('the T&L group path against .543, GRID-like scene (.544)',[sys.executable,'tests/bench_tnl.py','tests/core.so','3','tests/tnl_544.bin'])
  run('the T&L cases of .544\'s review (ZBIAS, base 65535, linear fog, the side-plane fallback) through the VxD\'s checks',[sys.executable,'tests/tnl_544_cases.py'])
  run('v4 review: clip overflow and rejected ZRANGE',[sys.executable,'tests/tnl_v4_review_cases.py'])
  run('.640: untransformed points and lines through the driver\'s T&L, draws larger than the scratch buffer, the _IMM commands, XYZB vertices',[sys.executable,'tests/tnl_pl_cases.py'])
  run('.656: a projected set with two texture units (unit 1 on its own set, unit 0 with a second unit)',[sys.executable,'tests/proj2_cases.py'])
  run('.658: each VXPROBE request answered by one branch',[sys.executable,'tests/probe_subs.py'])
  run('.663 (review of .661): a busy retry puts back the T&L state the commands after its offset changed',[sys.executable,'tests/tnl_retry_cases.py','tests/core.so'])
  run('.663 (review of .661): the review\'s findings fixed (texture sets, flat shading, fog, edge flags, wide points, state blocks, legacy wrap)',[sys.executable,'tests/audit663_cases.py','tests/core.so'])
  run('.668 (review of .667): state blocks keep their final T&L state (past 1,024 bytes, past eight blocks), light definitions parked, not lost',[sys.executable,'tests/review667_cases.py','tests/core.so'])
  run('.642: the T&L\'s draws taken as a vertex range in order against the gather by index (the same vertex bytes); a transformed z of infinity held to the range',[sys.executable,'tests/tnl_dense_cases.py'])
  run('.756: the T&L\'s material-only set-up against a full set-up after every material change (the same triangles)',[sys.executable,'tests/tnl_mtier_cases.py'])
  run('.762: the T&L\'s kept set-up with a stage\'s operation kept as on or off against its value (the same triangles, fewer full set-ups)',[sys.executable,'tests/tnl_opkey_cases.py'])
  run('.765: non-indexed T&L draws in pieces past index 65535 (a list, a strip and a fan) against the same triangles drawn as smaller commands',[sys.executable,'tests/tnl_split_cases.py'])
  run('.766: the T&L\'s second kept set-up against one (the same triangles, fewer full set-ups)',[sys.executable,'tests/tnl_alt_cases.py'])
  run('.900A (S168): the core\'s binding token against one call a buffer (the same primitives; refused without the layer)',[sys.executable,'tests/core_vbase.py'])
  run('R1 (the T&L reworked): the range path against the gather and the clipper, 400 random scenes (the same triangles); giving the places back changes no word',[sys.executable,'tests/tnl_range_cases.py'])
  run('E782: the VxD\'s GTF timings in whole numbers against the float formula\'s for twenty modes; the refresh rate held to 60-240',[sys.executable,'tests/gtf_cases.py',str(ROOT)])
  run('.816 (cracks): VXCRACK\'s meshes through the core, build (ASan/UBSan)',['gcc','-std=c99','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','-Isrc','tests/crack_host.c','src/vx_d3d_core.c','src/vx_native3d_hw.c','-lm','-o','tests/crack_host'])
  run('.816 (cracks): no vertex inside the guard band moved or cut, and a depth-EQUAL pass in another colour state sends every triangle in the same words, order and form (floor, big floor, a screen mesh past the edges; three DP2 forms, two vertex formats, 40 frames)',[ROOT/'tests/crack_host'],{'ASAN_OPTIONS':'detect_leaks=0'})
  _s=(ROOT/'src/vx_d3d_tnl_soa.inc').read_text();(ROOT/'tests/vsq_kernel.inc').write_text(''.join(_s[_s.index('/* TNK KERNELS BEGIN %d'%n):_s.index('/* TNK KERNELS END %d */'%n)] for n in (1,2,3))) # .832
  run('.768 (DX8 DDI): the DirectX 8 layer on the host, build (.843: with the sanitizers)',['gcc','-O1','-msse2','-fsanitize=address,undefined','-fno-omit-frame-pointer','-Isrc','tests/dx8_host.c','-lm','-o','tests/dx8_host'])
  run('.833: a pixel shader on three coordinate sets passes the VxD\'s packet test and sends set C (VXDX8 VS 19p)',[sys.executable,'tests/test_ps3set.py'])
  run('.839: the T&L range passes by chunks give the whole-range passes\' packets word for word',[sys.executable,'tests/test_839.py'])
  run('.845: the kept T&L set-ups belong to their switches and their program (REVIEW_844F step 1)',[sys.executable,'tests/test_845.py'])
  run('.852: the state block pool (849I 36j), CORESPD\'s mask walk, the fog defaults (35c)',[sys.executable,'tests/test_852.py'])
  run('.855: VXPSQ\'s probe packets (a cube lookup from ALU-written coordinates, texm3x3\'s DP3s, texkill) through the VxD\'s checks and packer, VX855 and VX900',[sys.executable,'tests/test_855.py'])
  run('.856: the wide vertex form (four coordinate sets of up to four: texm3x3), VXPSQ form E, through the VxD\'s checks and packer, VX855 and VX900',[sys.executable,'tests/test_856.py'])
  run('.858: texm3x3pad / tex / spec / vspec through the core and the VxD: the wide form, unit 1 a cube, the clip, four-float sets per chip',[sys.executable,'tests/test_858.py'])
  run('.860 / .883: four fixed-function stages in one pass (R10-188), a fifth drawn with four, ValidateDevice TOOMANYOPERATIONS',[sys.executable,'tests/test_860.py'])
  run('.864: REVIEW_860E 66a-66d: the pixel shader generator (ps.1.0-1.3 forms through the compiler, the coverage report, no compiled form lost, the PSGEN cases and their reference)',[sys.executable,'tests/ps_gen.py'])
  run('.862: REVIEW_860F 67s, 67t: non-finite oT as 0, subnormal w refused, the colour table, SUBMITN without DIV, the wide burst table, vv_limit without the divide',[sys.executable,'tests/test_862.py'])
  run('.872: CRITIQUE_R10_869\'s fixes and SPD870 hard-coded',[sys.executable,'tests/test_872.py'])
  run('.882 (CRITIQUE_R12_880B R10-162): the built VXGL.DLL\'s fused kernel against its C, 3000 random frames (tests/gl_fuse_emu.py; its bytes had gone stale)',[sys.executable,'tests/gl_fuse_emu.py','build/VXGL.DLL','build/VXGL.map','3000','7'])
  for _b in ('873','875','876','877','878','879','880','881','882','883','884','885','886','887','888','889','890','891','892','893','894','895','896','897','898','899','900','900a'):run('.%s: that build\'s confirmed items and speed items (tests/test_%s.py; .881: run here, not by hand)'%(_b,_b),[sys.executable,'tests/test_%s.py'%_b])
  run('.888 (R10-306b): the parked lights through a recording\'s T&L record, build (ASan/UBSan)',['gcc','-std=c99','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','-Isrc','tests/test_park888.c','src/vx_native3d_hw.c','-o','tests/test_park888','-lm'])
  run('.888 (R10-306b): the parked lights round trip',['tests/test_park888'])
  run('.871: CRITIQUE_R9_868_B\'s fixes, SPD871\'s exact forms, the A/B report',[sys.executable,'tests/test_871.py'])
  run('.870: SPD870\'s exact forms (constant alpha, the surface bounds, the T&L index room, the DirectX 8 flush)',[sys.executable,'tests/test_870.py'])
  run('.900A (S194): the two-lane constant-alpha blend, build',['gcc','-std=c99','-O2','tests/alpha2_check.c','-o','tests/alpha2_check'])
  run('.900A (S194): vx_alpha_pixel2 == vx_alpha_pixel, every a and channel pair',[ROOT/'tests/alpha2_check'])
  run('.869: the layout slots under their table lock (U2 2-4, fourth review of .868), the harness failing the old forms; SPD868\'s macros',[sys.executable,'tests/test_869.py'])
  run('.861: REVIEW_860A 62a, 62b, 62s, 62c, 62f, 62v: a wide line left out, no WRAP or guard band on a wide packet, a wide packet copied at its stride, texcoord / texkill / texbem refused after texm3x3, spec / vspec with a cube only',[sys.executable,'tests/test_861.py'])
  run('.844: the Vice City items (REVIEW_841L4 S1-S3): block rejection, near / far clip counts, SETRENDERTARGET to the bound target, packets word for word',[sys.executable,'tests/test_844.py'])
  run('.837: the advisor\'s MASTER_836D fixes the core shows on the host (A2: a DirectX 8 context drops a refused packet, never lost; ...)',[sys.executable,'tests/test_837.py'])
  run('.805: the pixel shader compiler on the host, build',['gcc','-std=c99','-O1','-Isrc','tests/ps_host.c','src/vx_d3d_core.c','src/vx_native3d_hw.c','-lm','-o','tests/ps_host'])
  run('.805: Direct3D 8 pixel shaders (ps.1.1, stage 1) compiled to the engine\'s pixel program: every case of vx_ps_cases.h and 20,000 random programs run by a model of the program against a reference that works from the tokens; the proven words for the simplest programs; last-read marks',[ROOT/'tests/ps_host'])
  run('.768 (DX8 DDI): 3,000 random DirectX 8 command buffers through vx_d3d_dx8.inc against a reference reading them directly (every primitive\'s vertices); declarations over streams; the filter values',[ROOT/'tests/dx8_host'])
  _s=(ROOT/'src/vx_d3d_tnl_soa.inc').read_text();(ROOT/'tests/vsq_kernel.inc').write_text(''.join(_s[_s.index('/* TNK KERNELS BEGIN %d'%n):_s.index('/* TNK KERNELS END %d */'%n)] for n in (1,2,3))) # .832: the kernel's C for vs_host
  run('.829: vertex shaders (vs.1.1), stage 1, on the host: the interpreter built (.832: with the four-vertex SSE kernel)',['gcc','-std=c99','-O1','-msse2','-shared','-fPIC','tests/vs_host.c','-o','tests/vs_host.so','-lm'])
  run('.829: vertex shaders: 11 hand-picked programs, 4,000 random ones and 8 element types against an independent Python reference (vs_cases.py); the layer\'s shaded draws (dx8_host phase 7: clipping and projection against its own reference)',[sys.executable,'tests/vs_cases.py'])
  for sd in ('4','11'):run('.810: the DirectX 8 layer again with sequence '+sd+' (4: a clipped fan after a stream change, 11: a busy answer that cuts a command short)',[ROOT/'tests/dx8_host','3000','-1',sd])
  for sd in ('1','4','11','23'):
   for m in ('SAMESTRIDE',):run('.900A (S168): the DirectX 8 layer with stream changes that keep the stride between draws, sequence '+sd+(' (S168 off)' if 'OFF' in m else ''),[ROOT/'tests/dx8_host','3000','-1',sd,m])
  run('.646 (review of .644): the T&L\'s lighting against Direct3D\'s formulas (spot cones, specular, light indices past 15)',[sys.executable,'tests/tnl_light_cases.py','tests/core.so','100','645'])
  run('.646 (review of .644): the T&L\'s output coordinate set for each stage (a third stage reading set 0)',[sys.executable,'tests/tnl_stage_sets.py','tests/core.so'])
  run('.649: a context whose target or depth surface was destroyed while bound: unbound, not lost',[sys.executable,'tests/rt_unbound_cases.py','tests/core.so'])
  run('.646 (review of .644): the T&L\'s fast paths against its one-vertex path, 300 random scenes',[sys.executable,'tests/fuzz_tnl_diff.py','tests/core.so','300','644'])
  run('.698: the T&L with the guard band against without, rasterised, 200 random scenes',[sys.executable,'tests/tnl_guard_cases.py','tests/core.so','200','698'])
  run('.718: a core with a small scratch (TN_MAX 300) for the deferred side planes',['gcc','-std=c99','-shared','-fPIC','-O2','-DTN_MAX=300','src/vx_d3d_core.c','src/vx_native3d_hw.c','-o','tests/core_small.so']);run('.718: the deferred side planes (near and far clipped, the sides left to the per-primitive path) against the guard band, 300 scenes',[sys.executable,'tests/tnl_defer_cases.py','tests/core_small.so','300','698'])
  run('the pass-through span kernels: the assembled SSE2 bytes against the C reference (.545)',['clang','-m32','--target=i686-linux-gnu','-O2','-msse2','-nostdlib','-static','-ffreestanding','-fno-stack-protector','-fno-pic','-Wa,--noexecstack','tests/test_hal_asm.c','tests/hal_kernels.s','-o','tests/test_hal_asm'])
  run('the pass-through span kernels and the index maximum, bytes == C, 60,000 random cases',[ROOT/'tests/test_hal_asm'])
  run('.816: vxs_cull (the culled filter kernel) against the board\'s x87 code it replaces and Watcom\'s vxs_cull_c, every precision control, build',['clang','-m32','--target=i686-linux-gnu','-O2','-msse2','-mstackrealign','-nostdlib','-static','-ffreestanding','-fno-stack-protector','-fno-pic','-Wa,--noexecstack','-w','-Itests','tests/test_cull_asm.c','tests/hal_kernels.s','-o','tests/test_cull_asm'])
  run('.816: vxs_cull, 300,000 random runs',[ROOT/'tests/test_cull_asm'])
  run('the SSE kernels\' arrays on their 64-byte lines in both DLLs (.752)',['python3',ROOT/'tools/align_check.py'])
  if a.asan:
   run('ASan/UBSan build',['gcc','-std=c99','-O1','-g','-fsanitize=address,undefined,float-cast-overflow','-fno-omit-frame-pointer','-Isrc','tests/fuzz_dp2.c','src/vx_d3d_core.c','src/vx_native3d_hw.c','-o','tests/fuzz_dp2'])
   run('100000 deterministic sanitizer inputs',[ROOT/'tests/fuzz_dp2'],{'ASAN_OPTIONS':'detect_leaks=0'})
   run('the driver\'s T&L, ASan/UBSan build (.543)',['gcc','-std=c99','-shared','-fPIC','-O1','-g','-fsanitize=address,undefined','-fno-sanitize-recover=undefined','-fno-omit-frame-pointer','src/vx_d3d_core.c','src/vx_native3d_hw.c','-o','tests/core_asan.so'])
   asan=subprocess.run(['gcc','-print-file-name=libasan.so'],text=True,stdout=subprocess.PIPE).stdout.strip()
   run('the driver\'s T&L: 1000 fuzzed DrawPrimitives2 calls under the sanitizers, every packet through the VxD\'s checks (.543)',[sys.executable,'tests/fuzz_tnl.py',ROOT/'tests/core_asan.so','1000','1'],{'LD_PRELOAD':asan,'ASAN_OPTIONS':'detect_leaks=0'})
   run('cursor converters ASan/UBSan build',['gcc','-std=c99','-O1','-g','-fsanitize=address,undefined','-fno-omit-frame-pointer','-Wno-unused-function','-Isrc','tests/test_cursor.c','-o','tests/test_cursor']) # v10.279
   run('cursor converters against exactly sized payloads',[ROOT/'tests/test_cursor'],{'ASAN_OPTIONS':'detect_leaks=0'})
   run('D24S8 blocks build',['gcc','-std=c99','-O1','-g','-fsanitize=address,undefined','-Isrc','tests/test_splane.c','-o','tests/test_splane']) # v10.288
   run('D24S8 blocks keep the next surface 256-aligned',[ROOT/'tests/test_splane'],{'ASAN_OPTIONS':'detect_leaks=0'})
   run('latency distributions build',['gcc','-std=c99','-O1','-g','-fsanitize=address,undefined','-Isrc','tests/test_lat.c','-o','tests/test_lat']) # v10.321
   run('latency buckets and percentiles against a sorted reading',[ROOT/'tests/test_lat'],{'ASAN_OPTIONS':'detect_leaks=0'})
   run('the VxD reads registry values by their type and length',[sys.executable,'tests/test_regread.py']) # v10.319 (audit V2)
   run('the DRV copies cursor rows with the VxD\'s rule',[sys.executable,'-c',"import sys;s=open('src/dibcall.c',encoding='latin-1').read();sys.exit(0 if '(bp == 15 ? cx * 2 : (bp * cx + 7) / 8) * cy' in s else 1)"])
  probe=subprocess.run([sys.executable,'-c','import unicorn'],capture_output=True)
  if not probe.returncode:
   for name,script in [('existing driver/2D and image checks','verify.py'),('linked D3D callbacks','d3d_callbacks.py'),('a kept binding after a DP2 target change (.816)','kept_cases.py'),('linked native VxD','native3d.py'),('HAL advertisement','profile.py')]:
    run(name,[sys.executable,'verification/'+script])
   run('D3D follow-up regression probes',[sys.executable,'tests/check_followup.py'])
   run('the display driver\'s own lines and the cursor handshake, in the built VX85598.DRV (v10.507)',[sys.executable,'tests/gdi_cpu_lines.py'])
   run('.900H (S225, S226, S230; .900I: S230 hard-coded, against a model of each kind): the DRV\'s new fill, enlargement and DIB kernels, in the built VX85598.DRV',[sys.executable,'tests/gdi_kernels_900h.py'])
   run('the display driver\'s CPU DIB path in the built VX85598.DRV: every accepted class against the measured rules, under read and write bounds (.804, .806B)',[sys.executable,'tests/gdi_dib/test_dib.py'])
   run('the rewritten GDI layer: fills, copies, text, spans, the path mask, the capture records (.804)',[sys.executable,'tests/gdi_dib/test_new.py'])
   run('the GDI layer under hostile input: every 16-bit value, damaged headers and RLE streams, failed DPMI calls, no device (.804B)',[sys.executable,'tests/gdi_dib/test_heavy.py'])
   run('SSE transform and clip kernels of the built ICD against Mesa\'s order and its C code',[sys.executable,'tests/sse_emu.py']) # v10.359
  else:
   records.append({'name':'linked x86 checks','skipped':True,'reason':'Unicorn not installed.'})
   print('Linked x86 checks SKIPPED: install unicorn.',flush=True)
  run('stack frames under one page (HAL DLL built without probes)',[sys.executable,'tests/check_stack_frames.py']) # v10.237
  run('the built VXGL.DLL with a lost queue and a back buffer that cannot be filled or locked (.573, peer review), and unknown WGL attributes (.575)',[sys.executable,'tests/gl_icd_failures.py'])
  run('the device profile: the three Chrome9 devices, their BARs and what is refused (.579)',[sys.executable,'tests/chip_profile.py'])
  run('the VX900 2D probe against the M1 model, the engine in use and not (.599)',[sys.executable,'tests/vx900_probe.py'])
  run('the tool-driven triangle test of the 3D lab (.604)',[sys.executable,'tests/vx900_tri.py'])
  run('the VX900 vertex input in the 3D layer (.605)',[sys.executable,'tests/vx900_d3d.py'])
  run('the built VXDDRAW.DLL with packets held and the callback lock not to be had: Lock, Blt and Flip answer still drawing (.575, peer review)',[sys.executable,'tests/hold_timeout.py'])
  if a.asan:run('OpenGL ICD on the host: Mesa, back end and core against swrast',[sys.executable,'tests/gl_host.py']) # v10.239
  if a.asan:run('.672: lock-wide draws (ACCEL_OPENGL_LOCKDRAW) give the same packets as narrow ones, with state changes between draws',[sys.executable,'tests/lockdraw_cases.py'])
 finally:
  gen={'.o','.obj','.err','.map','.lib','.dll','.exe','.lst','.res','.pyc'} # v10.319 (audit T4): gl/ too, build products left out
  hashes={p.relative_to(ROOT).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(list((ROOT/'src').rglob('*'))+list((ROOT/'gl').rglob('*'))) if p.is_file() and p.suffix.lower() not in gen}
  result={'scope':'Host parser/emitter and synthetic-service compiled x86 checks; no real Win98/runtime/GPU test.','records':records,'source_hashes':hashes}
  (ROOT/'verification/M2_TEST_RUN.json').write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()
