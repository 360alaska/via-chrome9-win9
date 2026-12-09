/* VXREG v4.56 (driver .900M): AB rows S234 - S247 gone (T900L decided them: the sixth word is empty). VXREG v4.55 (driver .900L): AB S236 - S244, S246, S247 (R18_900K section 8: one live switch each, bits 0-6, 9, 10, 12, 13). VXREG v4.54 (driver .900L): AB S235 (packet pages locked for the call, bit 8), its lock counts on the AB line. VXREG v4.53 (driver .900L): AB S234 (the keyed copies, bit 7); the rows of S225, S226, S232, S233, S210 - S213, S217, S209, S224 gone (hard-coded, T900J). VXREG v4.52 (driver .900J): AB S210 - S213, S217, S209, S224 (the open list, FINDINGS_SINCE_900B). VXREG v4.51 (driver .900I): the rows of S227 - S231 gone (decided on T900H: S227 deleted, S228 - S231 hard-coded); S225 and S226 stay; AB S232 and S233 (CRITIQUE_R18B: the sixth word's bits 0 and 1, read by the HAL at each context made). VXREG v4.50 (driver .900H): AB S225 - S231 (CRITIQUE_R18A: the DRV's GDI items, its mask 24 bits wide); the rows of S160 - S165, S194, S201, S205 gone (decided on T900G). VXREG v4.49 (driver .900D): the AB rows of S168, S169, S185, S187, S188, S190, S193 gone (decided on T900B); S201, S205 (.900C). VXREG v4.48 (driver .900B): the AB rows of S181-S184, S186, S192, S198 gone (decided on T900A). VXREG v4.47 (driver .900A): VXREG CKEY (R10-410: the colour key's counters and 0x1000 by site, CKEY.LOG). VXREG v4.46 (driver .900A): AB S182 - S188, S190, S192 - S194 (the sixth word's bits 17 - 27, CRITIQUE_R17C). VXREG v4.45 (driver .900A): AB S168, S169, S181 (the sixth word's bits 14 - 16; S159's row gone with it). VXREG v4.44 (driver .900): AB S160 - S162 (the DRV's path mask, VXH_DIBCTL, again) and S163 - S165 (bits 11 - 13). VXREG v4.43 (driver .899): the rows S146, S155, S156, S157 (fixed on: T897) and S158 (deleted: T897) gone, with the DRV switch's code. VXREG v4.42 (driver .898): AB S159 (bit 10). VXREG v4.41 (driver .897): AB S158 (bit 9). VXREG v4.40 (driver .896): the rows S123-S153 gone (T893 decided them: fixed on or deleted). VXREG v4.39 (driver .895): S151's row gone (deleted: T893). VXREG v4.38 (driver .894): AB S146 through the DRV's path-mask escape; AB rows S155-S157 (bits 4, 7, 8 reused: their codes name the bit, not S - 123). VXREG v4.37 (driver .893): T890 verdicts (S130-S132, S138, S140, S141, S143 hard-coded; S139, S142 deleted); S127 split as S151-S153. VXREG v4.36 (driver .892): AB rows S147-S150. VXREG v4.35 (driver .891): AB rows S144, S145. VXREG v4.34 (driver .890): GDITEST checks the 2D proof's byte count (R10-314). VXREG v4.33 (driver .889): AB rows S138-S143 (more of the sixth word). VXREG v4.32 (driver .888): AB rows SPD888 and S123-S131 (the sixth word, BC 4D0nn0x / 4DF000x). VXREG v4.31 (driver .887): AB rows S118-S122 (S108 split in four) and SPDEND (SPD885 again at the end). VXREG v4.30 (driver .886): AB rows S91, S92, S94, S96, S106-S108, S110-S112, S117 added (the .886 speed items; .885's stay: T885 not yet in). VXREG v4.29 (driver .885): AB rows SPD885 and S93-S116 (the fifth word; SPD883's rows gone: S85, S87 hard-coded, S89 dumped); GDITEST IDLE / COPY (R10-198, R10-214), 2DREGS (R10-208), 2DREQ (R10-215a), the VIDEOPARAMETERS line (R10-206). VXREG v4.28 (driver .884): S88 and S90 hard-coded (T883: wins), their rows gone; SPD883 is S85, S87, S89. VXREG v4.27 (driver .883): AB rows SPD883 and S85-S90 (CRITIQUE_R12_880C part 4); the .878-.882 rows gone (T882AB: SPD878 and the winners hard-coded, the losers deleted). VXREG v4.28 (driver .884): AB rows SPD882 and S78-S84 (no S81: CRITIQUE_R12_880B part 4). VXREG v4.25 (driver .881): AB rows SPD881 (every .881 speed item) and S69-S77 (one each; CRITIQUE_R12_880 part 4; S68 was in place already: no row). VXREG v4.24 (driver .880): AB rows SPD880 (every .880 speed item) and S53, S55-S58, S60-S67 (one each; CRITIQUE_R12_878 part 4). VXREG v4.23 (driver .878): AB row SPD878 (the T&L's vertices written once). VXREG v4.22 (driver .877): SPD875 hard-coded, SPD875V deleted (the .876 A/Bs): their rows gone. VXREG v4.21 (driver .875): AB rows SPD875 and SPD875V (REVIEW_874B 87d); SPD873's row gone (hard-coded, 87b). VXREG v4.20 (driver .873): SPD872's row gone (hard-coded, REVIEW_872A 85b), SPD873's added. VXREG v4.19 (driver .872): SPD870's and SPD871's rows gone (hard-coded), SPD872's added. VXREG v4.18 (driver .871): SPD869's row gone (hard-coded, REVIEW_869A 80b). v4.17 (driver .870): the processor line (REVIEW_868B 79e); the class key found through the device key's Driver value (the Nano's install has no MatchingDeviceId); SPD868's row gone (hard-coded). VXREG v4.16 (driver .869): AB SPD869 beside SPD868. VXREG v4.15 (driver .868): AB SPD868. VXREG v4.14 (driver .867): the give-up's lift inputs (BC 452, REVIEW_866B 75c). VXREG v4.13 (driver .866): AB SPD861 gone (hard-coded, T864: REVIEW_865B 71a). VXREG v4.12 (driver .861): AB SPD859 gone (hard-coded, T859); AB SPD861; AB BLEND4 gone (hard-coded, T860). VXREG v4.11 (driver .860): AB BLEND4 (a test switch, 59b). VXREG v4.10 (driver .859): AB SPD859 (SPD858 hard-coded, T858). VXREG v4.09 (driver .858): AB SPD858; LOCKFAST gone (hard-coded, T857). VXREG v4.08 (driver .856): AB LOCKFAST (with its two counters); HWFAST and GLFAST gone (hard-coded, T854). VXREG v4.07 (driver .854): AB HWFAST and GLFAST; CORESPD gone (hard-coded, T853). VXREG v4.06 (driver .853): HALFAST and DX8LOAD gone (hard-coded, T851). VXREG v4.05 (driver .852): AB CORESPD; QLOOP and SAMEPASS gone (hard-coded, T850). VXREG v4.04 (driver .851): AB HALFAST and DX8LOAD (the HAL's live A/Bs, read by each new program). VXREG v4.03 (driver .850): AB <name> [0 | 1], the build's live A/B switches (VXAB.LOG); BC 446 (the stretch's mode) gone. VXREG v4.02 (driver .847): RANGE and BLOCK gone. VXREG v4.01 (driver .846): TNL prints 922 / 923. VXREG v4.00 (driver .845): TNL label, the T&L counters to TNL.LOG; BLOCK off at boot. VXREG v3.99 (driver .844): the build check says .844; BLOCK 0 / 1 (the T&L block rejection A/B); TNCULL and SETUP gone. VXREG v3.98 (driver .843): the build check says .843. VXREG v3.97 (driver .842): the build check says .842; the pixel shader line reads the offer from the VxD (T841: "NOT offered now", this
 * process's HAL). VXREG v3.96 (driver .841): the build check says .841 (.840 was not sent: the next number). */
/* VXREG v3.95 (driver .840): the build check says .840; VXREG TNCULL ON / OFF and its line (TNCH gone). VXREG v3.94 (driver .839): the build check says .839; VXREG TNCH ON / OFF and its line. VXREG v3.93 (driver .838): the engine back-face cull switch (on at boot from .838). VXREG v3.92 (driver .837): the build check says .837; DirectX 8 calls answered through a give-up (QueryPhases 783-784); the cursor section (the advisor's v3.91C) kept. VXREG v3.91C (driver .836): VXCUR.LOG also gets the display FIFO registers and the reset's display-side restore counts. VXREG v3.91B: a plain run writes the cursor section to VXCUR.LOG too. VXREG v3.91: VXREG CURSOR also writes both cursor units' registers by name, the VxD's cursor words and the cursor image (the band on the VX855). VXREG v3.90 (driver .836): the build check says .836. VXREG v3.89 (driver .835): the build check says .835. VXREG v3.88 (driver .834): the build check says .834. VXREG v3.87 (driver .833): the build check says .833. VXREG v3.86 (driver .832): the build check says .832. VXREG v3.85 (driver .831B): the give-up guard line. VXREG v3.84 (driver .831): the build check says .831. VXREG v3.83 (driver .830): the build check says .830 (.829's vertex shader line read nothing: QueryPhases returned 749 words). VXREG v3.82 (driver .829): VXREG VS ON / OFF and the vertex shader line. VXREG v3.81 (driver .828): the build check says .828. VXREG v3.80 (driver .827): the build check says .827. VXREG v3.79 (driver .826): each pixel shader the engine cannot draw written out whole (VX_D3D_QueryShaders). VXREG v3.78 (driver .825): the build check says .825. VXREG v3.77 (driver .824): the pixel shader line says "not drawable" (kept, draws left out). VXREG v3.76 (driver .823): the pixel shader line (refused shaders by reason and instruction). VXREG v3.75 (driver .822): the build check. VXREG v3.74 (driver .821): the HAL's SSE word 3 = not set yet (read before any DirectDraw program: v3.73 printed OFF).
 * VXREG v3.73 (driver .820): the build check; the floating-point checks (the HAL's SSE word: 2 = some process found emulated). VXREG v3.72 (driver .819): the build check; the floating-point checks. VXREG v3.71 (driver .818): the build check. VXREG v3.70 (driver .817): the build check. VXREG v3.69 (driver .816): the build check. VXREG v3.68 (driver .815): the build check. VXREG v3.67 (driver .814): the build check. VXREG v3.66 (driver .813): the build check. VXREG v3.65 (driver .812): the build check. VXREG v3.64 (driver .811): the build check. VXREG v3.63 (driver .810): the build check. VXREG v3.62 (driver .809): the build check. VXREG v3.61 (driver .808): the build check. VXREG v3.60 (driver .807): the build check. VXREG v3.59 (driver .806): the build check. VXREG v3.58 (driver .805): the build check; VXREG PS ON / OFF. VXREG v3.57 (driver .804): the build check. VXREG v3.56 (driver .803): the build check. VXREG v3.55 (driver .802): the build check. VXREG v3.54 (driver .801B): the build check. VXREG v3.53 (driver .801): the build check. VXREG v3.52 (driver .793): the build check. VXREG v3.51 (driver .792): the build check. VXREG v3.50 (driver .791): the build check. VXREG v3.49 (driver .790): the build check. VXREG v3.48 (driver .789; .788 was not sent): the build check. VXREG v3.47 (driver .787): the build check. VXREG v3.46 (driver .786): the build check. VXREG v3.45 (driver .785): the build check. VXREG v3.44 (driver .784): the build check. VXREG v3.43 (driver .783): the build check. VXREG v3.42 (driver .782): the build check. VXREG v3.41 (driver .781): the build check. VXREG v3.40 (driver .780): CULLF removed (E778's kernel was slower on the C7). VXREG v3.39 (driver .779): the build check. VXREG v3.38 (driver .778): CULLF 1 / 0. VXREG v3.37 (driver .777): the build check. VXREG v3.36 (driver .776): VBUF and VBOX removed (the HAL's own vertex buffers and the cached boxes are deleted). VXREG v3.35 (driver .775): the build check. VXREG v3.34 (driver .774): GBAND 1 / 0 gone with the guard band offered to the runtime (GBAND ON / OFF, the VxD's band, stays). VXREG v3.33 (driver .773): the build check. VXREG v3.32 (driver .772): the build check. VXREG v3.31 (driver .771): the build check. VXREG v3.30 (driver .770): the build check. VXREG v3.29 (driver .769): the build check. VXREG v3.28 (driver .768): RANGE 0-3 (the reworked T&L's range path and tnq_lit); DX8 ON / OFF (the DirectX 8 DDI); GBAND 1 / 0 reaches its code (v3.27's never ran: GBAND ON / OFF's block took it); SETUP keeps GBAND's bit. VXREG v3.27 (driver .767): GBAND 1 / 0. VXREG v3.26 (driver .766): SETUP 1 / 0 the T&L's second kept set-up. VXREG v3.25 (driver .765): the build check. VXREG v3.24 (driver .764): the build check. VXREG v3.23 (driver .763B): the 640x480 sync line. VXREG v3.22 (driver .763): SETUP 0 / 1 (the raster tier); the build check. VXREG v3.21 (driver .762): SETUP 0-7; the build check. VXREG v3.20 (driver .761): the build check. VXREG v3.19 (driver .760): the build check. VXREG v3.18 (driver .759): the build check. VXREG v3.17 (driver .758): the build check; which code generation the T&L core was built with; MTIER gone. VXREG v3.16 (driver .757): the build check. VXREG v3.15 (driver .756): the build check; MTIER; VBUF puts back the registry's mode. VXREG v3.14 (driver .755): the build check. VXREG v3.13 (driver .754): the build check; VBUF puts back the mode that was showing. VXREG v3.12 (driver .753): the build check. VXREG v3.11 (driver .752): the build check; VBUF and VBOX (the HAL's vertex buffers and the T&L's cached boxes set live). VXREG v3.10 (driver .751): the build check. VXREG v3.09 (driver .750): the build check. VXREG v3.08 (driver .749): the build check (TNAB gone). VXREG v3.07 (driver .748): the build check; TNAB. VXREG v3.06 (driver .747): the build check. VXREG v3.05 (driver .746): the build check. VXREG v3.04 (driver .744): the build check. VXREG v3.03 (driver .743): the build check. VXREG v3.02 (driver .742): the build check. VXREG v3.01 (driver .741): the build check. VXREG v3.00 (driver .740): the build check; the 3D give-ups given back (AD, TEXDBG BC 450). VXREG v2.99 (driver .739): the build check; ACCEL_STRETCH3D, ACCEL_D3D_GUARDBAND and ACCEL_D3D_SEAM no longer read. VXREG v2.98 (driver .738): the build check. VXREG v2.97 (driver .737): the build check; ACCEL_D3D_SAMPLE removed (review of .736). VXREG v2.96 (driver .736): the build check; ACCEL_D3D_LCULL removed (T735). VXREG v2.95 (driver .735): the build check; ACCEL_D3D_TFOG and ACCEL_D3D_TRIM removed (T733), ACCEL_D3D_LCULL (under test). VXREG v2.94 (driver .734): the build check. VXREG v2.93 (driver .733): the build check; ACCEL_D3D_TFOG, ACCEL_D3D_TRIM, ACCEL_D3D_LCULL (under test); ACCEL_D3D_IXFUSE removed (T732). VXREG v2.92 (driver .732): the build check; ACCEL_D3D_IXFUSE (under test). VXREG v2.91 (driver .731): the build check; ACCEL_D3D_SETC removed (unit 2 reads slot C always, T730). VXREG v2.90 (driver .730): the build check; ACCEL_D3D_SETC (unit 2 on slot C, a probe under work). VXREG v2.89 (driver .729): the build check; ACCEL_D3D_TNTRI gone (VXREG CLEAN deletes it). VXREG v2.88 (driver .728): the build check. VXREG v2.87 (driver .727): the build check; ACCEL_D3D_TNTRI for ACCEL_D3D_TNFASTIX. VXREG v2.86 (driver .726): the build check. VXREG v2.85 (driver .725): the build check. VXREG v2.84 (driver .724): the build check. VXREG v2.83 (driver .723): the build check. VXREG v2.82 (driver .722): the build check. VXREG v2.81 (driver .721): the build check. VXREG v2.80 (driver .720): the build check. VXREG v2.79 (driver .719): the build check. VXREG v2.78 (driver .718): the build check; PROJW gone (.717's rhw multiply, rejected by VXTLP 6M). VXREG v2.77 (driver .717): the build check; PROJW ON / OFF. VXREG v2.76 (driver .716): the build check; GBAND ON / OFF. VXREG v2.75 (driver .715): the build check. VXREG v2.74 (driver .714): the build check. VXREG v2.73 (driver .713): the build check. VXREG v2.72 (driver .712): the build check. VXREG v2.71 (driver .711): the build check. VXREG v2.70 (driver .710): the build check. VXREG v2.69 (driver .709): the build check. VXREG v2.68 (driver .708): the build check. VXREG v2.67 (driver .707): the build check. VXREG v2.66 (driver .706): the build check. VXREG v2.65 (driver .705): the build check. VXREG v2.64 (driver .704): the build check. VXREG v2.63 (driver .703): the build check. VXREG v2.62 (driver .702): the build check. VXREG v2.61 (driver .701): the build check. VXREG v2.60 (driver .700): the build check. VXREG v2.59 (driver .699): the build check. VXREG v2.58 (driver .698): the build check, ACCEL_D3D_GUARDBAND. VXREG v2.57 (driver .697): the build check. VXREG v2.56 (driver .696): the build check, ACCEL_FLIP_TEAR. VXREG v2.55 (driver .695): the build check. VXREG v2.54 (driver .694): the build check. VXREG v2.53 (driver .693): the build check. VXREG v2.52 (driver .692): the build check. VXREG v2.51 (driver .691): the build check. VXREG v2.50 (driver .690): the build check. VXREG v2.49 (driver .689): the build check. VXREG v2.48 (driver .688): the build check. VXREG v2.47 (driver .687): the build check. VXREG v2.46 (driver .686: ACCEL_3D_RINGFLIP 0-3). VXREG v2.45 (driver .685): ACCEL_3D_RINGFLIP (the flip in the ring, off by default while under work). VXREG v2.44 (driver .683: VXREG GDITEST [OFF], the 2D engine's proof). VXREG v2.43 (driver .682): the build number; only ACCEL_D3D_TNFASTIX left of the T&L switches (PRECULL, IXSKIP, PCLGATE, SPECSE, HWCULL, TNPF removed: VXREG CLEAN deletes them). VXREG v2.42 (driver .681): the build number; ACCEL_D3D_TNFASTIX and ACCEL_D3D_TNPF listed (the T&L's block path and the gather's prefetch, under work). VXREG v2.41 (driver .680): the build number; ACCEL_D3D_HWCULL read (the engine's back-face cull, under work). VXREG v2.40 (driver .679): the build number. VXREG v2.39 (driver .678): the build number. VXREG v2.38 (driver .677): the build number; ACCEL_D3D_PCLGATE and ACCEL_D3D_SPECSE read too (the other two .676 changes, switchable). VXREG v2.37 (driver .676): the build number; ACCEL_D3D_PRECULL and ACCEL_D3D_IXSKIP read (features under work), ACCEL_D3D_PRECLIP no longer read. VXREG v2.36 (driver .675): the build number; ACCEL_D3D_PRECLIP read (a feature under work). VXREG v2.35 (driver .674): the build number; ACCEL_OPENGL_LOCKDRAW no longer read. VXREG v2.34 (driver .673): the build number. VXREG v2.33 (driver .672): the build number; ACCEL_OPENGL_LOCKDRAW read (a feature under work). VXREG v2.32 (driver .671): the build number; ACCEL_STRETCH3D_BIAS no longer read. VXREG v2.31 (driver .670): the build number. VXREG v2.30 (driver .669): the build number. VXREG v2.29 (driver .668): the build number. VXREG v2.28 (driver .667): the build number. VXREG v2.27 (driver .666): the build number. VXREG v2.26 (driver .665): the build number. VXREG v2.25 (driver .664): the build number. VXREG v2.24 (driver .663): the build number. VXREG v2.23 (driver .662): the build number. VXREG v2.22 (driver .661): the build number. VXREG v2.21 (driver .660): the build number. VXREG v2.20 (driver .659): the build number. VXREG v2.19 (driver .658): VXREG CURSOR reads request 6. VXREG v2.18 (driver .657): VXREG CURSOR. VXREG v2.17 (driver .656). VXREG v2.16 (driver .655). VXREG v2.15 (driver .654). VXREG v2.14 (driver .653). VXREG v2.13 (driver .652). VXREG v2.12 (driver .651). VXREG v2.11 (driver .650). VXREG v2.10 (driver .649). VXREG v2.09 (driver .648). VXREG v2.08 (driver .647). VXREG v2.07 (driver .646). VXREG v2.06 (driver .645). VXREG v2.05 (driver .644). VXREG v2.04 (driver .643). VXREG v2.03 (driver .642). VXREG v2.02 (driver .641). VXREG v2.01 (driver .640). VXREG v2.00 (driver .639). VXREG v1.99 (driver .638). VXREG v1.98 (driver .637). VXREG v1.97 (driver .636). VXREG v1.96 (driver .635: the ring 256 KB on the VX800). VXREG v1.95 (driver .634: the ring 512 KB on the VX800 and VX855). VXREG v1.94 (driver .633: the ring 1024 KB on the VX900 only). VXREG v1.93 (driver .632: ACCEL_VX900_WAITS gone, ACCEL_STRETCH3D 1 by default). VXREG v1.92 (driver .631). VXREG v1.91 (driver .630). VXREG v1.90 (driver .629: the two lines of builds joined: DirectX 5 render states and the driver's T&L on by default, from the other line's .600 and .601). VXREG v1.89 (driver .628: the seam cover, the 3D-engine stretch and the supersampling area printed; the ring 1024 KB by default). VXREG v1.88 (driver .627: the VX900's packets drawn by index). VXREG v1.87 (driver .626: the ring's size printed for every chip; sizes 2048 and 4096). VXREG v1.86 (driver .625: the ring's size printed; the counters' line says since when they count: VXD3DMON reads and clears them). VXREG v1.85 (driver .623: ACCEL_VX900_WAITS, under test, printed; ACCEL_D3D_TEXRUNS no longer read). VXREG v1.84 (driver .621: ACCEL_D3D_TEXRUNS, a test switch, is read again). VXREG v1.83 (driver .620: the counts of the blank wait in the ring). VXREG v1.82 (driver .619: VXREG RESET, the engine reset as after a hang with every sequencer, CRT and display register read before and after, and two questions about the pointer). VXREG v1.81 (driver .618: the device line no longer calls the VX900's 3D engine 'under test'). VXREG v1.80 (driver .617: the VX900's test switch ACCEL_VX900_3D is gone; a value left in the registry is listed for VXREG CLEAN). VXREG v1.79 (driver .616: the count of wraps that waited for the fetcher's lap, in place of .615's). VXREG v1.78 (driver .615: the count of pause addresses written again after a jump). VXREG v1.77 (driver .614: CE's wait words on the VX900, on or off and their count). VXREG v1.76 (driver .613: the register list is 200h-2FCh as it says (v1.75 went on to 5FCh) and is read through a mapping made for it: v1.75's list on a clean start was not the registers). VXREG v1.75 (driver .612: the display registers 200h-2FCh and 120Ch are listed). VXREG v1.74 (driver .611: the build number). VXREG v1.73 (driver .610: the build number). VXREG v1.72 (driver .609: the build number). VXREG v1.71 (driver .608: the build number). VXREG v1.70 (driver .607, the driver unchanged: the device line names the VX900's transport from the switch's value instead of a fixed text, and the ring's counters since the VxD loaded are shown: packets fetched and sent by the registers, XP's ring's starts, kicks and wraps, and whether a ring was given up as hung). VXREG v1.69 (driver .607: the build number; ACCEL_VX900_3D's value is shown: 1 register writes only, 3 the command fetcher and ring too, and the VxD's fetch switch read back). VXREG v1.68 (driver .606: the build number). VXREG v1.67 (driver .605: the build number; ACCEL_VX900_3D, the VX900's 3D engine and Direct3D under test, is a value the driver reads: its setting is reported, and on the VX900 the 3D engine must be used exactly when it is 1). VXREG v1.66 (driver .604: the build number). VXREG v1.65 (driver .603: the build number; ACCEL_VX900_OVERLAY is no longer a value the driver reads). VXREG v1.64 (driver .602: ACCEL_VX900_2D is gone (the VX900's 2D engine confirmed on the board), ACCEL_VX900_OVERLAY, a feature under test, is a value the driver reads; the overlay offered or not is reported). VXREG v1.63 (driver .601: the 2D engine and the 3D engine reported apart (TEXDBG 75 word 4: bit 0 the 3D engine, bit 1 the 2D engine: the VX900 has its 2D engine in use now); ACCEL_VX900_2D, a feature under test, is a value the driver reads). VXREG v1.62 (driver .600: the build number). VXREG v1.61 (driver .599: the build number). VXREG v1.60 (driver .598: the build number it expects from the VxD, left at 597 in v1.59). VXREG v1.59 (driver .598: Direct3D must not be offered on a device whose engines are not used (the VX900 for now): WRONG if it is). VXREG v1.44 (driver .583: the build number). VXREG v1.43 (driver .582: the build number). VXREG v1.42 (driver .581: the DirectX version, whether DirectDraw has the HAL, and where DriverInit ended). VXREG v1.41 (driver .580: the build number; the files are CHROME9.DRV / CHROME9.VXD / CHROME9.INF now). VXREG v1.40 (driver .579: the build number; the VX800 / VX820 (1106:1122) and VX900 (1106:7122) devices beside the VX855's; it prints the device, its BARs and whether the engines are used). VXREG v1.39 (driver .578: the build number). VXREG v1.38 (driver .577: the build number). VXREG v1.37 (driver .576: the build number, and the Flip callback's counts: run it after a game to see whether the game's flips carry DONOTWAIT and how many were refused). VXREG v1.36 (driver .575: the build number; the horizontal store of the driver's lines is permanent, bit 2 of the GDI options is gone). VXREG v1.35 (driver .574: the build number; the OpenGL driver's primitives by index are permanent, VXGL_Indexed is gone). VXREG v1.34 (driver .573: the build number; the OpenGL driver's primitives by index are a feature under test with no registry value (VXGLIX turns them off and on through VXGL_Indexed). VXREG v1.33 (driver .572: the culled pass-through is permanent, bit 29 of VX_D3D_QueryPhases does nothing again; .570-.571's presents in the ring and their TEXDBG BC F3 / F4 / F6 are gone: F6 must not answer; v1.31-v1.32 were .570-.571's). VXREG v1.30 (driver .569: the build number only). VXREG v1.29 (driver .568: the build number only). VXREG v1.28 (driver .567: the build number; bit 29 of VX_D3D_QueryPhases is a test switch again, vx_d3d_cullpass: named, not failed). VXREG v1.27 (driver .566: the build number only). VXREG v1.26 (driver .565: the build number only). VXREG v1.25 (driver .564: the template table and its switch are gone: bit 29 does nothing; the installed names are reported, not counted wrong, since copying the files does not change them). VXREG v1.24 (driver .563: the build number only). VXREG v1.23 (driver .562: the build number; the table's switch is left as it was found, off by default). VXREG v1.22 (driver .561: the build number; a count of 1 with the switch bits set must write one word). VXREG v1.21 (driver .560: the build number only). VXREG v1.20 (driver .559: the build number; the test switch is back for the template table (QueryPhases bit 29 sets it from bit 24, word 343 reads it): it must follow and is left on). VXREG v1.19 (driver .558: the test switch of QueryPhases (bit 29) does nothing; the installed driver's manufacturer is VIA and its provider 360ALASKA). VXREG v1.18 (driver .557: the build number only). VXREG v1.17 (driver .556: the build number only). VXREG v1.16 (driver .555: ACCEL_D3D_IX16 is no longer read: XP's index form always). VXREG v1.15 (driver .554: ACCEL_D3D_IX16, the index bursts in XP's form, a feature under test, default 0). VXREG v1.14 (driver .553: the build number only). VXREG v1.13 (driver .552: the build number only). VXREG v1.12 (driver .543: the build number only). VXREG v1.11 (driver .542: the build number only). VXREG v1.10 (driver .541: the build number only). VXREG v1.9 (driver .540: the build number only). VXREG v1.8 (driver .539: the build number only). VXREG v1.7 (driver .538: the build number only). VXREG v1.6 (driver .537: the build number only). VXREG v1.5 (driver .536: ACCEL_D3D_TNL, the driver's T&L, replaces .534's ACCEL_D3D_TLPROBE). VXREG v1.4 (driver .535: the build number only). VXREG v1.3 (driver .534: ACCEL_D3D_TNL read, the T&L probe, a feature under test). VXREG v1.2 (driver .533: VX_D3D_Switch gone from VXDDRAW.DLL). VXREG v1.1 (driver .531: ACCEL_D3D_IX384 no longer read, VX_D3D_Switch answers no id). v1.0 (driver .530): what .530 changes, on the board.
 * 1. The registry: .530 reads only NOEDIDHIGHRES, VIDMEM_MB, EDID_MODES, CUSTOM_TIMING, TIMING_1152_CVT, ACCEL_D3D_LOG,
 *    ACCEL_DEBUG_LOG, ACCEL_PROFILE (VxD), VXGL_LOG, VXGL_FRAMELOG, VXGL_SAMPLE and ACCEL_OPENGL_TSCPROF (VXGL) from
 *    HKLM\Software\VX85598. Every other value there is listed as ignored; VXREG CLEAN deletes them (the driver's own values stay).
 * 2. The switches: VX_D3D_Switch answers no id (.531). The VxD's build is .531 (TEXDBG 75).
 * 3. The removed TEXDBG switch words change nothing: the burst switch (73) and the posted-write switch (79) are sent and the VxD's
 *    answer to them is the default reply (all zero).
 * Results to the screen and VXREG.LOG beside the program. */
#ifndef DRV_VER_BUILD
#error VXREG needs DRV_VER_BUILD (build.py passes it)
#endif
#include <windows.h>
#include <stdio.h>
static const char *const vx_sub_letter[27]={"","A","B","C","D","E","F","G","H","I","J","K","L","M","N","O","P","Q","R","S","T","U","V","W","X","Y","Z"}; /* .900CA: the second letter of the build */
#include <stdarg.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <ddraw.h>
#include <stdint.h>
#include "vx85598.h"
#include "vx855_2d.h" /* v4.29 (.885): 2DREQ's request */
#include "vx_hatch_diag.h" /* v4.44 (.900): S160 - S162, the DRV's path mask (VXH_DIBCTL) */
static FILE *logf;static int fails;static DWORD chip_engines=1; /* v1.59: TEXDBG 75 word 4, whether the device's 3D engine is used (v1.63: bit 0) */
static void say(const char *f,...) {static char b[1024];va_list a;va_start(a,f);_vsnprintf(b,sizeof(b)-1,f,a);b[sizeof(b)-1]=0;va_end(a);fputs(b,stdout);if(logf){fputs(b,logf);fflush(logf);}}
static const char *const kept[]={"NOEDIDHIGHRES","ACCEL_D3D_LOG","ACCEL_D3D_RINGKB" /* v3.92 (.837, the advisor's MASTER_836D B1): still read at boot (the ring size, worked on: B2's A/B), so not "ignored" and not deleted by CLEAN */,
 "ACCEL_DEBUG_LOG","VXGL_LOG","VXGL_FRAMELOG","VXGL_FTRACE","GLCOMPAT","VSYNCOFF",0}; /* .888: the user settings GLCOMPAT (.867; CLEAN deleted it) and VSYNCOFF (R10-295) kept */ /* v3.70 (.817): VXGL_SAMPLE gone (the sampler removed) */ /* v3.69 (.816, the owner): logging and NOEDIDHIGHRES only; VIDMEM_MB, EDID_MODES, CUSTOM_TIMING, TIMING_1152_CVT, ACCEL_PROFILE, ACCEL_OPENGL_TSCPROF, ACCEL_OPENGL_FUSE, ACCEL_D3D_TNL, ACCEL_3D_RINGFLIP, ACCEL_FLIP_TEAR no longer read (VXREG CLEAN deletes them) */ /* v2.99 (.739): ACCEL_STRETCH3D, ACCEL_D3D_GUARDBAND and ACCEL_D3D_SEAM no longer read */ /* .696: ACCEL_FLIP_TEAR */ /* .675: ACCEL_D3D_PRECLIP, under work (.676: removed); .676: ACCEL_D3D_PRECULL, ACCEL_D3D_IXSKIP, under work */ /* .672: ACCEL_OPENGL_LOCKDRAW, under work; .674: removed (always on) */ /* .669: ACCEL_STRETCH3D_BIAS, under work; .671: removed (offset 0 exact on the board, .670) */ /* v1.89: .628's two, under test (.629: ACCEL_D3D_SSAA gone with supersampling) */ /* v1.86: ACCEL_D3D_RINGKB (.625, a tuning value under test) */  /* v1.85: ACCEL_VX900_WAITS (.623, under test); ACCEL_D3D_TEXRUNS (.621-.622) gone again */ /* v1.80: ACCEL_VX900_3D (.605-.616) is gone: confirmed on the board with .616 */ /* v1.65: .602's ACCEL_VX900_OVERLAY and .601's ACCEL_VX900_2D are gone: both confirmed on the board */ /* v1.16: ACCEL_D3D_IX16 (.554) gone in .555 */ /* v1.3: ACCEL_D3D_TNL (.534) */
static int is_kept(const char *n) {int k;for(k=0;kept[k];k++)if(!lstrcmpiA(n,kept[k]))return 1;return 0;}
static int is_driver_own(const char *n) {return !strncmp(n,"Driver",6)||!strcmp(n,"DevLoader")||!strcmp(n,"MinorVersion");}
static int has_dev(const char *t) {char u[256];int k;for(k=0;t[k]&&k<255;k++)u[k]=(char)toupper((unsigned char)t[k]);u[k]=0;return strstr(u,"VEN_1106&DEV_5122")!=0||strstr(u,"VEN_1106&DEV_1122")!=0||strstr(u,"VEN_1106&DEV_7122")!=0;} /* v1.40: the three devices of .579 */
/* v4.17 (.870, REVIEW_868B 79e): the processor (two VX855 units, a C7 and a Nano, were told apart only by a BAR address): CPUID's vendor,
 * family / model / stepping, the brand string, and the clock measured against GetTickCount */
static void cpu0(DWORD *v);
#pragma aux cpu0 = 0x33 0xC0 0x0F 0xA2 0x89 0x1E 0x89 0x56 0x04 0x89 0x4E 0x08 parm [esi] modify exact [eax ebx ecx edx];
static DWORD cpu1(void);
#pragma aux cpu1 = 0xB8 0x01 0x00 0x00 0x00 0x0F 0xA2 value [eax] modify exact [eax ebx ecx edx];
static void cpux(DWORD leaf,DWORD *v);
#pragma aux cpux = 0x0F 0xA2 0x89 0x07 0x89 0x5F 0x04 0x89 0x4F 0x08 0x89 0x57 0x0C parm [eax] [edi] modify exact [eax ebx ecx edx];
static void rdtsc2(DWORD *v);
#pragma aux rdtsc2 = 0x0F 0x31 0x89 0x07 0x89 0x57 0x04 parm [edi] modify exact [eax edx];
static void cpu_line(void) {DWORD v[4],a,mx,t0,t1,c0[2],c1[2];char ven[13],brand[49];int k;double mhz;
 cpu0(v);memcpy(ven,&v[0],4);memcpy(ven+4,&v[1],4);memcpy(ven+8,&v[2],4);ven[12]=0;a=cpu1();
 cpux(0x80000000UL,v);mx=v[0];brand[0]=0;
 if(mx>=0x80000004UL){for(k=0;k<3;k++){cpux(0x80000002UL+(DWORD)k,v);memcpy(brand+16*k,v,16);}brand[48]=0;}
 {char *b=brand;while(*b==' ')b++;if(b!=brand)memmove(brand,b,strlen(b)+1);}
 t0=GetTickCount();while((t1=GetTickCount())==t0);rdtsc2(c0);while(GetTickCount()-t1<250);t0=GetTickCount();rdtsc2(c1);
 mhz=(((double)c1[1]-(double)c0[1])*4294967296.0+((double)c1[0]-(double)c0[0]))/((double)(t0-t1)*1000.0);
 say("the processor: %s, family %lu model %lu stepping %lu (CPUID 1 eax %08lX), \"%s\", about %.0f MHz measured\n",ven,(a>>8)&15,((a>>4)&15)|(((a>>16)&15)<<4),a&15,a,brand[0]?brand:"(no brand string)",mhz);}
static void inf_names(void) { /* v1.19 (.558): what Device Manager shows: the class key's ProviderName, the device key's Mfg */
 HKEY k,k2;DWORD i;char n[128],v[256],id[256];DWORD sz,ty;int seenp=0,seenm=0;
 if(RegOpenKeyExA(HKEY_LOCAL_MACHINE,"System\\CurrentControlSet\\Services\\Class\\Display",0,KEY_READ,&k)==ERROR_SUCCESS){
  for(i=0;RegEnumKeyA(k,i,n,sizeof(n))==ERROR_SUCCESS;i++){if(RegOpenKeyExA(k,n,0,KEY_READ,&k2)!=ERROR_SUCCESS)continue;
   sz=sizeof(id);id[0]=0;if(RegQueryValueExA(k2,"MatchingDeviceId",0,&ty,(BYTE*)id,&sz)==ERROR_SUCCESS&&has_dev(id)){
    sz=sizeof(v);v[0]=0;RegQueryValueExA(k2,"ProviderName",0,&ty,(BYTE*)v,&sz);seenp++;
    say("Display\\%s: provider \"%s\"%s\n",n,v,strcmp(v,"360ALASKA")?"  (not this build's name, 360ALASKA: the files were copied over an older install; one install of this INF through Device Manager sets it)":"");}
   RegCloseKey(k2);}
  RegCloseKey(k);}
 if(RegOpenKeyExA(HKEY_LOCAL_MACHINE,"Enum\\PCI",0,KEY_READ,&k)==ERROR_SUCCESS){
  for(i=0;RegEnumKeyA(k,i,n,sizeof(n))==ERROR_SUCCESS;i++){DWORD j;char m[128];if(!has_dev(n)||RegOpenKeyExA(k,n,0,KEY_READ,&k2)!=ERROR_SUCCESS)continue;
   for(j=0;RegEnumKeyA(k2,j,m,sizeof(m))==ERROR_SUCCESS;j++){HKEY k3;if(RegOpenKeyExA(k2,m,0,KEY_READ,&k3)!=ERROR_SUCCESS)continue;
    sz=sizeof(v);v[0]=0;RegQueryValueExA(k3,"Mfg",0,&ty,(BYTE*)v,&sz);seenm++;
    say("Enum\\PCI\\%s\\%s: manufacturer \"%s\"%s\n",n,m,v,strcmp(v,"VIA")?"  (not this build's name, VIA: as above)":"");
    if(!seenp){char drv[128],path[200];HKEY k4; /* v4.17 (.870): the class key the device key names (its Driver value), when no class key carries a MatchingDeviceId of the device (the Nano unit's install) */
     sz=sizeof(drv);drv[0]=0;if(RegQueryValueExA(k3,"Driver",0,&ty,(BYTE*)drv,&sz)==ERROR_SUCCESS&&drv[0]){
      _snprintf(path,sizeof(path)-1,"System\\CurrentControlSet\\Services\\Class\\%s",drv);path[sizeof(path)-1]=0;
      if(RegOpenKeyExA(HKEY_LOCAL_MACHINE,path,0,KEY_READ,&k4)==ERROR_SUCCESS){sz=sizeof(v);v[0]=0;RegQueryValueExA(k4,"ProviderName",0,&ty,(BYTE*)v,&sz);seenp++;
       say("%s (the device key's Driver value; no MatchingDeviceId): provider \"%s\"%s\n",drv,v,strcmp(v,"360ALASKA")?"  (not this build's name, 360ALASKA: the files were copied over an older install; one install of this INF through Device Manager sets it)":"");RegCloseKey(k4);}}}
    RegCloseKey(k3);}
   RegCloseKey(k2);}
  RegCloseKey(k);}
 if(!seenp){say("the display class key of the Chrome9 device: WRONG: not found\n");fails++;}
 if(!seenm){say("the device key of the Chrome9 device: WRONG: not found\n");fails++;}
}
/* v1.42 (.581; VX800 board: DirectDraw ran without the HAL, and only the tools that need DirectDraw 7 would have said why) */
static void dd_state(void) {
 HKEY k;char v[64]="not recorded";DWORD n=sizeof(v)-1,t=0;HMODULE dd,h;LPDIRECTDRAW d=0;HRESULT hr;
 HRESULT (WINAPI *create)(GUID*,LPDIRECTDRAW*,IUnknown*);
 if(RegOpenKeyExA(HKEY_LOCAL_MACHINE,"Software\\Microsoft\\DirectX",0,KEY_READ,&k)==ERROR_SUCCESS){if(RegQueryValueExA(k,"Version",0,&t,(BYTE*)v,&n)!=ERROR_SUCCESS||t!=REG_SZ)strcpy(v,"not recorded");RegCloseKey(k);}
 dd=LoadLibraryA("DDRAW.DLL");
 say("DirectX: version %s (4.06 = DirectX 6, 4.07 = 7, 4.08 = 8, 4.09 = 9); DirectDrawCreateEx (DirectDraw 7) %s\n",v,dd&&GetProcAddress(dd,"DirectDrawCreateEx")?"there":"NOT THERE: DirectDraw, Direct3D and OpenGL acceleration need DirectX 7 or later (the desktop is accelerated on any; OpenGL programs run on Microsoft's software renderer); VXDX7, VXFLIPF, VXGL, VXSTEN, VXTEX need it too");
 if(!dd||!(create=(HRESULT (WINAPI*)(GUID*,LPDIRECTDRAW*,IUnknown*))GetProcAddress(dd,"DirectDrawCreate"))){say("DirectDraw: WRONG: DDRAW.DLL not usable\n");fails++;return;}
 hr=create(0,&d,0);
 if(hr!=DD_OK||!d){say("DirectDrawCreate: WRONG: %08lX\n",(unsigned long)hr);fails++;}
 else{DDCAPS c;memset(&c,0,sizeof(c));c.dwSize=sizeof(c);hr=IDirectDraw_GetCaps(d,&c,0);
  if(hr!=DD_OK){c.dwSize=sizeof(DDCAPS_DX5);hr=IDirectDraw_GetCaps(d,&c,0);}
  if(hr!=DD_OK){say("DirectDraw GetCaps: WRONG: %08lX\n",(unsigned long)hr);fails++;}
  else{int nohw=(c.dwCaps&0x02000000UL)!=0;say("DirectDraw: the HAL is %s; caps %08lX, surface caps %08lX, video memory %lu KB in all, %lu KB free\n",nohw?"NOT USED (WRONG: emulation only)":"used",c.dwCaps,c.ddsCaps.dwCaps,c.dwVidMemTotal>>10,c.dwVidMemFree>>10);if(nohw)fails++;say("   the video overlay: %s\n",(c.dwCaps&0x800UL)?"offered":"not offered");}} /* v1.64 */
 h=GetModuleHandleA("VXDDRAW.DLL");
 if(h){DWORD (WINAPI *qp)(DWORD*,DWORD)=(DWORD (WINAPI*)(DWORD*,DWORD))GetProcAddress(h,"VX_D3D_QueryPhases");
  DWORD (WINAPI *qt)(DWORD*,DWORD)=(DWORD (WINAPI*)(DWORD*,DWORD))GetProcAddress(h,"VX_D3D_QueryTrace");static DWORD f[366],tr[64];
  if(qp&&qp(f,366)==366){static const char *const why[8]={"","no context from the display driver","the shared block is not this build's (size) or has no frame buffer record","the VxD did not answer","the VxD's bring-up is not complete (stage, failure or VGA mode)","the VxD's 2D record is not this build's","the depth is not 8, 16 or 32","the frame buffer's address differs between the display driver and the VxD"};
   say("DriverInit (the HAL's start, called by DirectDraw): %lu call(s); the last %s%s; the VxD then: stage %lu, failure %lu, VGA mode %lu, %lu bits\n",f[363],f[364]==0x100?"was accepted":f[363]?"was REFUSED: ":"-",f[364]>=1&&f[364]<=7?why[f[364]]:"",f[365]&255,(f[365]>>8)&255,(f[365]>>16)&255,f[365]>>24);
   if(!f[363]||f[364]!=0x100){say("   WRONG: DirectDraw has not started the HAL\n");fails++;}}
  else{say("QueryPhases words 363-365 (DriverInit): WRONG: not answered\n");fails++;}
  {static DWORD cg[526];if(qp&&qp(cg,526)==526)say("the T&L core in VXDDRAW.DLL: compiled %s; the HAL's vertex buffers %s\n",cg[525]==8?"-4s -fp3 -oh -ol+ -oe=100 (.760's)":cg[525]==6?"for the Pentium Pro (-6s -fp6: a test DLL of .758)":"-4s -fp3 -oe=40 (the standard build)",cg[481]?"on":"off");}
  if(qt&&qt(tr,64)>=8){say("the display driver's DirectDraw record: built %lu time(s); DirectDraw's answer to the last %s; Direct3D %s; caps given %08lX, surface caps %08lX; the Direct3D HAL started %lu time(s)\n",tr[4],tr[4]?((tr[5]&1)?"accepted":"REFUSED"):"-",(tr[5]&0x100)?"offered":"not offered",tr[6],tr[7],tr[1]);
  if(!chip_engines&&(tr[5]&0x100)){say("   WRONG: Direct3D is offered although the device's 3D engine is not used\n");fails++;}}} /* v1.59 */
 if(d)IDirectDraw_Release(d);
}
/* v1.82 (.619): VXREG RESET. The engine is reset as the driver does after a hang (TEXDBG BC C00), with the sequencer registers, the CRT
 * registers, MMIO 200-2FC, 120C and 400 read before and after (BC A00.., B00..). Every register that differs is listed, then the
 * person at the screen says whether the pointer is right, at once and again after its shape has changed. Log: VXRESET.LOG. */
static int reset_run(void) {
 HANDLE h=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);DWORD in[2],o[8],got,snap[2][198];int w,n,k,diff=0,a1,a2;char path[MAX_PATH],*s;
 GetModuleFileName(0,path,sizeof(path));s=strrchr(path,'\\');if(s)strcpy(s+1,"VXRESET.LOG");logf=fopen(path,"w");
 say("VXREG v1.82 RESET (driver .619): the engine reset as after a hang, the registers before and after\n");
 if(h==INVALID_HANDLE_VALUE){say("the VxD does not open\n");if(logf)fclose(logf);return 2;}
 in[0]=0x75;memset(o,0,sizeof(o));got=0;DeviceIoControl(h,0x85500022UL,in,4,o,32,&got,0);{DWORD lt[8],g2=0,i74=0x74;memset(lt,0,sizeof(lt));DeviceIoControl(h,0x85500022UL,&i74,4,lt,32,&g2,0); /* v4.44: the release candidate's letter (TEXDBG 74) */
  if((lt[0]&0xFF)==0x74&&lt[2]>=1&&lt[2]<=26)say("the VxD's build: .%lu%c%s, the device 1106:%04lX\n",o[1],(int)('A'-1+lt[2]),(lt[3]>=1&&lt[3]<=26)?vx_sub_letter[lt[3]]:"",o[2]);else say("the VxD's build: .%lu, the device 1106:%04lX\n",o[1],o[2]);}
 if(o[1]<619){say("needs driver .619 or later\n");CloseHandle(h);if(logf)fclose(logf);return 2;}
 if(MessageBoxA(0,"The 3D engine will be reset once, as the driver does after a hang.\nClose every game first.\n\nIs the mouse pointer right NOW (it follows the mouse left-right and up-down)?","VXREG RESET",MB_YESNO|MB_TOPMOST)!=IDYES)say("before the reset the pointer was already WRONG (restart Windows and run this first)\n");
 else say("before the reset: the pointer is right\n");
 in[0]=0xBC;in[1]=0xC00;memset(o,0,sizeof(o));got=0;DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0);
 say("the reset: %s\n",o[2]==1?"done, the engine idle again":o[2]==2?"not done (the engine busy or its registers not mapped)":o[2]==3?"FAILED (the device is lost; restart Windows)":"no answer");
 if(o[2]!=1){CloseHandle(h);if(logf)fclose(logf);return 2;}
 for(w=0;w<2;w++)for(n=0;n<33;n++){in[0]=0xBC;in[1]=0xA00+w*0x100+n;memset(o,0,sizeof(o));got=0;DeviceIoControl(h,0x85500022UL,in,8,o,32,&got,0);for(k=0;k<6;k++)snap[w][n*6+k]=o[2+k];}
 CloseHandle(h);
 for(w=0;w<2;w++){static const char *nm[2]={"SR","CR"};
  for(k=0;k<256;k++){unsigned b0=(snap[0][w*64+(k>>2)]>>((k&3)*8))&0xFF,b1=(snap[1][w*64+(k>>2)]>>((k&3)*8))&0xFF;if(b0!=b1){say("   differs: %s%02X %02X -> %02X\n",nm[w],k,b0,b1);diff++;}}}
 for(k=0;k<64;k++)if(snap[0][128+k]!=snap[1][128+k]){say("   differs: MMIO %03X %08lX -> %08lX%s\n",0x200+k*4,snap[0][128+k],snap[1][128+k],k==2?" (a counter: expected)":"");diff++;}
 if(snap[0][192]!=snap[1][192]){say("   differs: MMIO 120C %08lX -> %08lX\n",snap[0][192],snap[1][192]);diff++;}
 say("status 400: %08lX before, %08lX after; %d register(s) differ\n",snap[0][193],snap[1][193],diff);
 for(w=0;w<2;w++){say("%s the reset:\n",w?"after":"before");
  for(n=0;n<2;n++){say("   %s 00-FF:\n",n?"CR":"SR");for(k=0;k<256;k+=16){int j;char line[80];char *q=line;for(j=0;j<16;j++)q+=sprintf(q," %02X",(unsigned)((snap[w][n*64+((k+j)>>2)]>>(((k+j)&3)*8))&0xFF));say("      %02X:%s\n",k,line);}}
  say("   MMIO 200-2FC:\n");for(k=0;k<64;k+=8)say("      %03X: %08lX %08lX %08lX %08lX %08lX %08lX %08lX %08lX\n",0x200+k*4,snap[w][128+k],snap[w][129+k],snap[w][130+k],snap[w][131+k],snap[w][132+k],snap[w][133+k],snap[w][134+k],snap[w][135+k]);}
 a1=MessageBoxA(0,"The engine has been reset.\n\nMove the mouse left-right and up-down.\nIs the pointer right (in place, following both ways)?","VXREG RESET",MB_YESNO|MB_TOPMOST)==IDYES;
 say("after the reset: the pointer is %s\n",a1?"right":"WRONG");
 a2=MessageBoxA(0,"Now move the pointer over a window's edge so it changes to the resize arrows and back.\n\nIs the pointer right NOW?","VXREG RESET",MB_YESNO|MB_TOPMOST)==IDYES;
 say("after its shape changed: the pointer is %s\n",a2?"right":"WRONG");
 if(!a1||!a2)say("the pointer stays wrong until Windows restarts or the display mode changes; send VXRESET.LOG\n");
 if(logf)fclose(logf);return 0;
}
/* v2.18 (.657): VXREG CURSOR [label]: the cursor's state (VXPROBE sub 6; .658: 4 was taken, the mode-set history) as one line appended to VXCUR.LOG beside the program: ALL.BAT writes
 * it after every step, so the step after which the pointer froze shows (an access count or a primary-Lock bracket left open) */

/* v3.91 (.836, the cursor band on the VX855): VXREG CURSOR also writes both cursor units' registers by name, the VxD's own cursor words
 * (FFFFFE1D state, FFFFFE16 counts, FFFFFE1E reset epoch, FFFFFE48 the second display's unit in use), and the cursor image itself: the
 * 64x64 ARGB block at the address register 2F4 holds (0224 too when the second unit is in use), read through a DirectDraw lock of the
 * primary (its video memory offset from VXDDRAW's VX_DD_Surface). The driver writes 0 for transparent and FF000000 | colour for opaque, and
 * only the shape's top-left 32x32; anything else in the block is not the driver's. Read only: nothing is written to the chip. */
static const GUID cur_iid_dd7={0x15e65ec0,0x3b9c,0x11d2,{0xb9,0x2f,0x00,0x60,0x97,0x97,0xea,0x5b}}; /* IID_IDirectDraw7 */
static DWORD cur_q(HANDLE h,DWORD v,DWORD *o) {DWORD got=0;memset(o,0,16);return h!=INVALID_HANDLE_VALUE&&DeviceIoControl(h,0x85500012UL,&v,4,o,16,&got,0);}
static DWORD cur_reg(HANDLE h,DWORD r) {DWORD in3[2],o3[8],got=0;if(r==0x120CUL){in3[0]=0xBC;in3[1]=0x440;}else{in3[0]=0xBC;in3[1]=0x400+((r-0x200UL)>>4);}
 memset(o3,0,sizeof(o3));if(h==INVALID_HANDLE_VALUE||!DeviceIoControl(h,0x85500022UL,in3,8,o3,32,&got,0))return 0xDEADDEADUL;return r==0x120CUL?o3[2]:o3[2+((r>>2)&3)];}
static void cur_image(FILE *f,DWORD at,const char *which) {
 HMODULE dd=LoadLibraryA("DDRAW.DLL"),hal;HRESULT (WINAPI *create)(GUID*,LPVOID*,REFIID,IUnknown*);DWORD (WINAPI *surf)(void*,DWORD*,DWORD*);
 LPDIRECTDRAW7 d=0;LPDIRECTDRAWSURFACE7 p=0;DDSURFACEDESC2 sd;DWORD off=0,pitch=0,x,y,n0=0,nop=0,nbad=0,nout=0,x0=64,y0=64,x1=0,y1=0;static DWORD img[4096];int ok=0;
 hal=GetModuleHandleA("VXDDRAW.DLL");if(!hal)hal=LoadLibraryA("VXDDRAW.DLL");
 create=dd?(HRESULT (WINAPI*)(GUID*,LPVOID*,REFIID,IUnknown*))GetProcAddress(dd,"DirectDrawCreateEx"):0;
 surf=hal?(DWORD (WINAPI*)(void*,DWORD*,DWORD*))GetProcAddress(hal,"VX_DD_Surface"):0;
 if(!create||!surf){fprintf(f,"   %s image: DirectDraw or VX_DD_Surface not found\n",which);return;}
 if(create(NULL,(LPVOID*)&d,&cur_iid_dd7,NULL)!=DD_OK||!d){fprintf(f,"   %s image: DirectDrawCreateEx failed\n",which);return;}
 IDirectDraw7_SetCooperativeLevel(d,NULL,DDSCL_NORMAL);
 memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);sd.dwFlags=DDSD_CAPS;sd.ddsCaps.dwCaps=DDSCAPS_PRIMARYSURFACE;
 if(IDirectDraw7_CreateSurface(d,&sd,&p,0)!=DD_OK||!p){fprintf(f,"   %s image: the primary surface not made\n",which);IDirectDraw7_Release(d);return;}
 if(!surf(p,&off,&pitch)){fprintf(f,"   %s image: VX_DD_Surface has no offset for the primary\n",which);}
 else{memset(&sd,0,sizeof(sd));sd.dwSize=sizeof(sd);
  if(IDirectDrawSurface7_Lock(p,NULL,&sd,DDLOCK_WAIT|DDLOCK_READONLY,0)==DD_OK){
   const BYTE *base=(const BYTE*)sd.lpSurface-off;const DWORD *src=(const DWORD*)(base+at);
   if(!(at&0x3FFUL)&&!IsBadReadPtr(src,16384)){memcpy(img,src,16384);ok=1;}
   IDirectDrawSurface7_Unlock(p,NULL);}
  else fprintf(f,"   %s image: the primary could not be locked\n",which);}
 IDirectDrawSurface7_Release(p);IDirectDraw7_Release(d);
 if(!ok){fprintf(f,"   %s image at %08lX: not readable (primary offset %08lX)\n",which,at,off);return;}
 for(y=0;y<64;y++)for(x=0;x<64;x++){DWORD v=img[y*64+x];if(!v){n0++;continue;}
  if((v>>24)==0xFF)nop++;else nbad++;if(x>=32||y>=32)nout++;if(x<x0)x0=x;if(y<y0)y0=y;if(x>x1)x1=x;if(y>y1)y1=y;}
 fprintf(f,"   %s image at %08lX (primary offset %08lX): %lu transparent, %lu opaque (FF alpha), %lu other values (not the driver's), %lu non-zero outside the 32x32 shape area%s\n",
  which,at,off,n0,nop,nbad,nout,(nbad||nout)?"  <-- NOT WHAT THE DRIVER WROTE":"");
 if(nop+nbad)fprintf(f,"   non-zero pixels from %lu,%lu to %lu,%lu; map (. 0, # opaque, ? other), two rows a line:\n",x0,y0,x1,y1);
 if(nop+nbad)for(y=0;y<64;y+=2){char line[70];for(x=0;x<64;x++){DWORD a=img[y*64+x],b=img[(y+1)*64+x];DWORD v=a?a:b;
   line[x]=!a&&!b?'.':(((a&&(a>>24)!=0xFF)||(b&&(b>>24)!=0xFF))?'?':'#');(void)v;}line[64]=0;fprintf(f,"   |%s|\n",line);}
 if(nbad){DWORD k=0;fprintf(f,"   the first other values:");for(y=0;y<4096&&k<8;y++)if(img[y]&&(img[y]>>24)!=0xFF){fprintf(f," [%lu,%lu]=%08lX",y&63,y>>6,img[y]);k++;}fprintf(f,"\n");}
}
static void cursor_more(FILE *f) {
 HANDLE h=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);DWORD o[4],two=0,r2f4,r224;
 static const DWORD r1[]={0x2E4,0x2E8,0x2EC,0x2F0,0x2F4,0x2F8,0x2FC,0x120C},r2[]={0x260,0x224,0x208,0x20C,0x268,0x270,0x274,0x278};
 static const char *n1[]={"2E4 colour","2E8 setup","2EC","2F0 control","2F4 image","2F8 position","2FC origin","120C inverse"},
  *n2[]={"260 control","224 image","208 position","20C origin","268","270","274","278"};int k;
 if(h==INVALID_HANDLE_VALUE){fprintf(f,"   (v3.91) the VxD could not be opened\n");return;}
 fprintf(f,"   (v3.91) the first display's cursor unit:");for(k=0;k<8;k++)fprintf(f," %s %08lX",n1[k],cur_reg(h,r1[k]));fprintf(f,"\n");
 fprintf(f,"   (v3.91) the second display's cursor unit:");for(k=0;k<8;k++)fprintf(f," %s %08lX",n2[k],cur_reg(h,r2[k]));fprintf(f,"\n");
 if(cur_q(h,0xFFFFFE1DUL,o))fprintf(f,"   VxD cursor state: ready %lu, on %lu, unit set %lu (1 first, 2 second), native fault %lu\n",(o[0]>>1)&1,(o[0]>>2)&1,(o[0]>>8)&3,(o[0]>>7)&1);
 if(cur_q(h,0xFFFFFE16UL,o))fprintf(f,"   VxD cursor counts: moves %lu, shapes set %lu, hides %lu, on now %lu\n",o[0],o[1],o[2],o[3]);
 if(cur_q(h,0xFFFFFE1EUL,o))fprintf(f,"   engine resets seen by the cursor (epoch) %lu, shapes set %lu\n",o[0],o[1]);
 if(cur_q(h,0xFFFFFE48UL,o)){two=(o[2]>>8)&1;fprintf(f,"   the second display: words %08lX %08lX %08lX %08lX; its cursor unit driven too: %lu\n",o[0],o[1],o[2],o[3],two);}
 if(cur_q(h,0xFFFFFE1BUL,o))fprintf(f,"   screen saves under the cursor (SaveScreenBitmap): saves %lu, restores %lu, refused %lu, save block %08lX\n",o[0],o[1],o[2],o[3]);
 if(cur_q(h,0xFFFFFE36UL,o)&&o[2]==0x4F464946UL)fprintf(f,"   (v3.91C) the display FIFO now: SR16 %02lX SR17 %02lX SR18 %02lX SR22 %02lX SR21 %02lX CR68 %02lX CR94 %02lX CR95 %02lX\n",
  o[0]&255,(o[0]>>8)&255,(o[0]>>16)&255,o[0]>>24,o[1]>>24,o[1]&255,(o[1]>>8)&255,(o[1]>>16)&255);
 {DWORD in3[2],o3[8],got=0;in3[0]=0xBC;in3[1]=0x85;memset(o3,0,sizeof(o3));if(DeviceIoControl(h,0x85500022UL,in3,8,o3,32,&got,0))
  fprintf(f,"   (v3.91C) engine resets' display-side restores %lu, display registers the reset had changed %lu\n",o3[2],o3[3]);}
 r2f4=cur_reg(h,0x2F4);r224=cur_reg(h,0x224);CloseHandle(h);
 cur_image(f,r2f4&0x0FFFFFFFUL,"the first unit's");
 if(two&&r224!=r2f4)cur_image(f,r224&0x0FFFFFFFUL,"the second unit's");
}
static int cursor_run(const char *label) {
 char path[MAX_PATH],*s;FILE *f;HANDLE h;DWORD in[2]={6,0},o[64],got=0;
 GetModuleFileName(0,path,sizeof(path));s=strrchr(path,'\\');if(s)strcpy(s+1,"VXCUR.LOG");f=fopen(path,"a");
 memset(o,0,sizeof(o));h=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);
 if(h!=INVALID_HANDLE_VALUE){DeviceIoControl(h,0x85500026UL,in,8,o,sizeof(o),&got,0);CloseHandle(h);}
 if(f){
  if(got!=sizeof(o)||o[0]!=0x38395856UL||o[1]!=6)fprintf(f,"%s: the VxD did not answer (a driver before .657?)\n",label);
  else fprintf(f,"%s: access count %lu, primary-Lock brackets open %lu (begins %lu, skipped %lu, ends %lu, ends with none open %lu); hardware cursor %lu (ok %lu, shape %lu of %lu, epoch %lu of %lu), software drawn %lu, visible %lu, 2D lost %lu, native fault %lu, show put off %lu, software shows %lu, moves with an access open %lu, at %ld,%ld, ACCEL_HWCURSOR %lu%s\n",
   label,o[2],o[3],o[4],o[5],o[6],o[7],o[8],o[10],o[11],o[12],o[13],o[14],o[9],o[15],o[16],o[17],o[18],o[19],o[20],(long)o[21],(long)o[22],o[23],
   (o[2]||o[3])?"  <-- LEFT OPEN":"");
  cursor_more(f);fclose(f);}
 return 0;
}
/* v2.44 (.682): VXREG GDITEST [OFF]: the 2D engine's proof (made after every engine reset by the 3D side, before GDI uses the engine
 * again; a failure turns the engine off so GDI draws in software) made now (TEXDBG BC 44C), or with OFF the next proof failed on
 * purpose (BC 44D: after it the desktop must stay right, drawn in software and slower, until the next mode change or restart). A line
 * appended to VXGDI.LOG beside the program. */
static int gdi_run(int off) { /* .885 (v4.29): off 2 = IDLE (BC 44E), 3 = COPY (BC 44F): the proof's first wait / its copy's wait made to run out once (R10-198, R10-214) */
 char path[MAX_PATH],*s;FILE *f;HANDLE h;DWORD in[2],o[10],got=0;int ok=0;
 GetModuleFileName(0,path,sizeof(path));s=strrchr(path,'\\');if(s)strcpy(s+1,"VXGDI.LOG");f=fopen(path,"a");
 memset(o,0,sizeof(o));in[0]=0xBC;in[1]=0x44CUL+(DWORD)off;h=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);
 if(h!=INVALID_HANDLE_VALUE){ok=DeviceIoControl(h,0x85500022UL,in,8,o,40,&got,0)&&(o[0]&0xFF)==0xBC&&o[1]==in[1];CloseHandle(h);}
 if(f&&ok&&off>=2){static DWORD r0;const int st=(int)((o[2]>>8)&255);
  fprintf(f,"VXREG v4.29 GDITEST %s (.885, R10-%s): the proof %s; 2D state %d (want 2 off, or 3 lost when the reset failed); engine resets %lu; the reset %s: %s\n",off==2?"IDLE":"COPY",off==2?"198":"214",
   (o[2]&255)==1?"passed (the one-shot was not reached: engine off, lost or busy before?)":(o[2]&255)==0?"failed as asked":"not made",st,o[8],o[9]==1?"worked":o[9]==2?"failed":"was not asked for",
   (o[2]&255)==0&&((o[9]==1&&st==2)||(o[9]==2&&st==3))?"RIGHT (drag windows: the desktop must stay right, in software, until a mode change)":(o[2]&255)==2?"NOT RUN":"WRONG");(void)r0;fclose(f);return 0;}
 if(f&&ok&&!off)fprintf(f,"VXREG v4.34 GDITEST (.890, R10-314): %lu bytes returned for the proof's 40: %s\n",got,got==40?"RIGHT":"WRONG");
 if(f){
  if(!ok)fprintf(f,"VXREG v2.44 GDITEST%s: the VxD did not answer (a driver before .683?)\n",off?" OFF":"");
  else if(off)fprintf(f,"VXREG v2.44 GDITEST OFF: the next proof will fail on purpose; GDI's next engine request turns the 2D engine off. Drag windows: the desktop must stay right (software, slower) until a mode change or restart. 2D state %lu; proofs %lu, passed %lu, failed %lu (last reason %lu), asked by 3D resets %lu\n",(o[2]>>8)&255,o[3],o[4],o[5],o[6],o[7]);
  else fprintf(f,"VXREG v2.44 GDITEST: the proof %s; 2D state %lu (0 not set up, 1 working, 2 off: GDI in software, 3 lost); proofs %lu, passed %lu, failed %lu (last reason %lu: 1 not idle, 2 copy hung, 3 fill hung, 4 copy wrong, 5 fill wrong, 6 failed on purpose), asked by 3D resets %lu\n",
   (o[2]&255)==1?"PASSED":(o[2]&255)==0?"FAILED: the 2D engine is now off, GDI draws in software":"not made (engine off, lost or busy)",(o[2]>>8)&255,o[3],o[4],o[5],o[6],o[7]);
  fclose(f);}
 return ok?0:1;
}
/* v4.18 (.871, REVIEW_869A 80d): VXREG ABREPORT <folder>: the live A/B's verdict, from its four rounds' files (<folder>\10, 21, 31, 40: off,
 * on, on, off): each VXTLP case (VX?_??.CSV, its frame times) and each HarborBench scene (HB_VAL.TXT's median), the median of every round;
 * off = the mean of A1 and A2, on = of B1 and B2; the A1-A2 spread (the noise between two runs of the same code); a difference smaller than
 * the spread, or than the B1-B2 spread, is printed "noise", else "on faster" / "on slower". Appends to VXAB.LOG. */
static int dcmp(const void *a,const void *b) {const double x=*(const double*)a,y=*(const double*)b;return x<y?-1:x>y?1:0;}
static double csv_mean_v;
static double csv_median(const char *path) {static double v[4096];int n=0;char line[128];FILE *f=fopen(path,"r");if(!f)return -1.0;
 while(fgets(line,sizeof(line),f)&&n<4096){int fr;double ms;if(sscanf(line,"%d,%lf",&fr,&ms)==2&&ms>0)v[n++]=ms;}fclose(f);
 if(!n)return -1.0;{double t=0;int i;for(i=0;i<n;i++)t+=v[i];csv_mean_v=t/n;}qsort(v,(size_t)n,sizeof(double),dcmp);return n&1?v[n/2]:(v[n/2-1]+v[n/2])/2.0;} /* (81c: the mean kept beside it) */
static int hb_medians(const char *path,char names[8][40],double *med) {char line[256],cur[40];int n=0;FILE *f=fopen(path,"r");cur[0]=0;if(!f)return 0;
 while(fgets(line,sizeof(line),f)&&n<8){char a[16],b[40];const char *m;
  if(sscanf(line,"%15s 640x480 %39s repeat",a,b)==2&&(!strcmp(a,"D3D8")||!strcmp(a,"OpenGL"))){_snprintf(cur,sizeof(cur)-1,"%s %s",a,b);cur[sizeof(cur)-1]=0;}
  else if(cur[0]&&strstr(line,"frames |")&&(m=strstr(line,"median "))!=0){strcpy(names[n],cur);med[n]=atof(m+7);n++;cur[0]=0;}}
 fclose(f);return n;}
static void ab_line(FILE *o,const char *name,const double r[4],const double *mn) {const double off=(r[0]+r[3])/2,on=(r[1]+r[2])/2,d=off>0?100.0*(off-on)/off:0,
 sa=off>0?100.0*(r[0]>r[3]?r[0]-r[3]:r[3]-r[0])/off:0,sb=on>0?100.0*(r[1]>r[2]?r[1]-r[2]:r[2]-r[1])/on:0,sp=sa>sb?sa:sb;
 fprintf(o,"  %-22s median off %9.3f %9.3f  on %9.3f %9.3f ms  on %+6.2f%%  spread %5.2f%%  %-9s",name,r[0],r[3],r[1],r[2],d,sp,(d<0?-d:d)<=sp?"noise":d>0?"on faster":"on slower");
 if(mn){const double mo=(mn[0]+mn[3])/2,mo2=(mn[1]+mn[2])/2;fprintf(o,"  (means off %.3f on %.3f: %+.2f%%)",mo,mo2,mo>0?100.0*(mo-mo2)/mo:0);}fprintf(o,"\n");} /* v4.18 (REVIEW_870A 81c): judged by the median, the mean shown */
static int ab_report(const char *dir) {static const char *const rd[4]={"10","21","31","40"};char p[MAX_PATH];WIN32_FIND_DATAA fd;HANDLE h;FILE *o=fopen("VXAB.LOG","a");int k,n=0;
 if(!o)return 1;fprintf(o,"VXREG v4.38 ABREPORT %s: medians of each round (A1 A2 off, B1 B2 on); 'noise' = within the larger A1-A2 / B1-B2 spread\n",dir);
 _snprintf(p,sizeof(p)-1,"%s\\10\\VX?_??.CSV",dir);p[sizeof(p)-1]=0;h=FindFirstFileA(p,&fd);
 if(h!=INVALID_HANDLE_VALUE){do{double r[4],mn[4];int ok=1;for(k=0;k<4;k++){char q[MAX_PATH];_snprintf(q,sizeof(q)-1,"%s\\%s\\%s",dir,rd[k],fd.cFileName);q[sizeof(q)-1]=0;r[k]=csv_median(q);mn[k]=csv_mean_v;if(r[k]<=0)ok=0;}
  if(ok){char nm[40];_snprintf(nm,sizeof(nm)-1,"%s",fd.cFileName);nm[sizeof(nm)-1]=0;{char *d=strrchr(nm,'.');if(d)*d=0;}ab_line(o,nm,r,mn);n++;}}while(FindNextFileA(h,&fd));FindClose(h);}
 {char names[4][8][40];double med[4][8];int c[4],j;for(k=0;k<4;k++){_snprintf(p,sizeof(p)-1,"%s\\%s\\HB_VAL.TXT",dir,rd[k]);p[sizeof(p)-1]=0;c[k]=hb_medians(p,names[k],med[k]);}
  for(j=0;j<c[0];j++){double r[4];int ok=1;r[0]=med[0][j];for(k=1;k<4&&ok;k++){int m,hit=-1;for(m=0;m<c[k];m++)if(!strcmp(names[k][m],names[0][j])){hit=m;break;}
   if(hit<0){fprintf(o,"  %-22s missing in round %s\n",names[0][j],rd[k]);ok=0;}else r[k]=med[k][hit];} /* v4.18 (review of .871 #5): by the scene's name in each round */
   if(ok){ab_line(o,names[0][j],r,0);n++;}}}
 if(!n)fprintf(o,"  no round files found under %s\n",dir);fclose(o);return n?0:1;}
int main(int argc,char **argv) {
 HKEY k;DWORD i,n,t;char name[256];char path[MAX_PATH],*s;int clean=argc>1&&!lstrcmpiA(argv[1],"CLEAN"),ignored=0,del=0;HANDLE vxd;
 if(argc>2&&!lstrcmpiA(argv[1],"ABREPORT"))return ab_report(argv[2]); /* v4.18 (REVIEW_869A 80d) */
 if(argc>1&&!lstrcmpiA(argv[1],"AB")){ /* v4.03 (.850): VXREG AB <name> [0 | 1 | D]: the build's live A/B switches (D its default) (the owner, 2026-11-30: every
  * speed change A/B'd live, A-B-B-A, no restart); each a TEXDBG BC code whose low bits 0-1 set it and 3 reads it. Appends to VXAB.LOG. A
  * switch lives one build: the winner is hard-coded, the loser deleted, and its row goes */
  static const struct {const char *name;DWORD code,def;const char *what;} ab[]={
   {"SPD888",0x4DF0000UL,1,"every speed item of the sixth word together (.891: VXREG AB S123 .. S145 one at a time)"},
   {"SPDEND",0x4DF0000UL,1,"the same switch as SPD888, run again at the end of the night (did the machine drift?)"}, /* .888: the sixth word (the fifth, BC 4C, is gone) */
   {0,0,0,0}};
  int k;DWORD in3[2],o3[8],g3=0;HANDLE h3;FILE *f3=fopen("VXAB.LOG","a");
  for(k=0;ab[k].name;k++)if(argc>2&&!lstrcmpiA(argv[2],ab[k].name))break;
  if(!ab[k].name){if(f3){fprintf(f3,"VXREG v4.38 AB: no switch named %s; this build has:",argc>2?argv[2]:"(none)");for(k=0;ab[k].name;k++)fprintf(f3," %s",ab[k].name);fprintf(f3,"\n");fclose(f3);}return 1;}
  if((ab[k].code&0xFF000000UL)==0xDB000000UL){ /* v4.38 (.894, S146; v4.44 .900: S160 - S162): the DRV's path mask through VXH_ESCAPE / VXH_DIBCTL, read, the bit set or cleared, written */
   const DWORD bit=ab[k].code&0xFFFFFFUL; /* v4.50: the DRV's mask is 24 bits (S230, S231 above bit 15) */DWORD want=argc>3?((argv[3][0]=='D'||argv[3][0]=='d')&&!argv[3][1]?ab[k].def:!lstrcmpiA(argv[3],"0")?0UL:!lstrcmpiA(argv[3],"1")?1UL:4UL):3UL;
   HDC dc=GetDC(0);vxh_command c;vxh_dibctl_reply r;int ok;memset(&r,0,sizeof(r));c.cb=sizeof(c);c.magic=VXH_MAGIC;c.command=VXH_DIBCTL;c.reserved=0;
   ok=dc&&want!=4UL&&ExtEscape(dc,VXH_ESCAPE,sizeof(c),(LPCSTR)&c,sizeof(r),(LPSTR)&r)==(int)sizeof(r)&&r.magic==VXH_MAGIC&&(r.all&bit);
   if(ok&&want!=3UL){c.reserved=VXH_DIBCTL_SET|(want?(r.mask|bit):(r.mask&~bit));memset(&r,0,sizeof(r));ok=ExtEscape(dc,VXH_ESCAPE,sizeof(c),(LPCSTR)&c,sizeof(r),(LPSTR)&r)==(int)sizeof(r)&&r.magic==VXH_MAGIC;}
   if(dc)ReleaseDC(0,dc);
   if(f3){if(!ok)fprintf(f3,"VXREG v4.46 AB %s: the display driver did not answer (older than .900, or the value not 0, 1 or D)\n",ab[k].name);
    else fprintf(f3,"VXREG v4.46 AB %s = %lu (%s)\n",ab[k].name,(unsigned long)((r.mask&bit)?1:0),ab[k].what);fclose(f3);}
   return ok&&(want==3UL||((r.mask&bit)?1UL:0UL)==want)?0:1;}
  h3=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);memset(o3,0,sizeof(o3));
  {DWORD want=argc>3?((argv[3][0]=='D'||argv[3][0]=='d')&&!argv[3][1]?ab[k].def:!lstrcmpiA(argv[3],"0")?0UL:!lstrcmpiA(argv[3],"1")?1UL:4UL):3UL; /* (the .850 review: only 0, 1 or D) */
  if(want==4UL){if(f3){fprintf(f3,"VXREG v4.38 AB %s: the value must be 0, 1 or D\n",ab[k].name);fclose(f3);}return 1;}in3[0]=0xBC;in3[1]=ab[k].code|want;
  if(h3!=INVALID_HANDLE_VALUE){DeviceIoControl(h3,0x85500022UL,in3,8,o3,32,&g3,0);CloseHandle(h3);}
  if(f3){if((o3[0]&0xFF)!=0xBC)fprintf(f3,"VXREG v4.38 AB %s: the VxD did not answer (older than .850?)\n",ab[k].name);
   else{fprintf(f3,"VXREG v4.38 AB %s = %lu (%s)",ab[k].name,(unsigned long)o3[2],ab[k].what);
    fprintf(f3,"\n");}fclose(f3);}
  return (o3[0]&0xFF)==0xBC&&(want==3UL||o3[2]==want)?0:1;}}
 if(argc>1&&!lstrcmpiA(argv[1],"RESET"))return reset_run(); /* v1.82 */
 if(argc>1&&!lstrcmpiA(argv[1],"CURSOR"))return cursor_run(argc>2?argv[2]:"now"); /* v2.18 */
 if(argc>1&&!lstrcmpiA(argv[1],"2DREQ")){ /* v4.29 (.885, CRITIQUE_884 R10-215a): RT and ASYNC without DDRAW refused by validate (VF 45, 46) */
  HANDLE h=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);static vx2d_request q;vx2d_stats st;DWORD rc,got,k,why[2]={0,0},bad=0;HDC dc=GetDC(0);int bpp=dc?GetDeviceCaps(dc,BITSPIXEL):0;
  char path[MAX_PATH],*s;FILE *f;GetModuleFileName(0,path,sizeof(path));s=strrchr(path,'\\');if(s)strcpy(s+1,"VX2DREQ.LOG");f=fopen(path,"a");if(dc)ReleaseDC(0,dc);
  for(k=0;k<2&&h!=INVALID_HANDLE_VALUE;k++){memset(&q,0,sizeof(q));q.cb=sizeof(q);q.abi=VX2D_ABI;q.op=k?VX2D_FILL:VX2D_COPY;q.flags=k?VX2D_ASYNC:VX2D_RT;q.bpp=(uint32_t)bpp;
   q.dst.pitch=(uint32_t)GetSystemMetrics(SM_CXSCREEN)*((uint32_t)bpp>>3);q.dst.width=(uint32_t)GetSystemMetrics(SM_CXSCREEN);q.dst.height=(uint32_t)GetSystemMetrics(SM_CYSCREEN);q.src=q.dst;q.width=8;q.height=8;q.rop=k?0xF0:0xCC;
   {int t;for(t=0;t<3&&why[k]!=(k?0x346UL:0x345UL);t++){ /* (review of .885: a GDI request between the submit and the read overwrites last_result: three tries) */
   rc=99;got=0;DeviceIoControl(h,VX_IOCTL_2D_SUBMIT,&q,sizeof(q),&rc,4,&got,NULL);memset(&st,0,sizeof(st));got=0;
   if(DeviceIoControl(h,VX_IOCTL_2D_STATS,0,0,&st,sizeof(st),&got,NULL))why[k]=(st.last_result>>8)&0xFFFUL;}}
   if(f)fprintf(f,"   %s without DDRAW: answer %lu, refused by %03lX (want %03lX)\n",k?"ASYNC":"RT",rc,why[k],k?0x346UL:0x345UL);if(why[k]!=(k?0x346UL:0x345UL))bad++;}
  if(f){fprintf(f,"VXREG v4.29 2DREQ (.885 R10-215a): %s\n",h==INVALID_HANDLE_VALUE?"the VxD not open":!bad?"ok":"WRONG");fclose(f);}
  if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);return bad||h==INVALID_HANDLE_VALUE;}
 if(argc>1&&!lstrcmpiA(argv[1],"2DREGS")){ /* v4.29 (.885, CRITIQUE_884 R10-208): the 19 saved 2D registers through their own control range (0xFFFFFD00 + k) */
  static const DWORD want[19]={4,8,12,16,20,24,28,32,36,40,44,48,64,68,72,76,80,88,92};HANDLE h=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);DWORD o[4],k,bad=0,n=0;
  char path[MAX_PATH],*s;FILE *f;GetModuleFileName(0,path,sizeof(path));s=strrchr(path,'\\');if(s)strcpy(s+1,"VX2DREGS.LOG");f=fopen(path,"a");
  for(k=0;k<19;k++){if(!cur_q(h,0xFFFFFD00UL+k,o))continue;n++;if(o[1]!=want[k])bad++;if(f)fprintf(f,"   saved register %2lu: offset %03lX (want %03lX) live %08lX kept %08lX%s\n",k,o[1],want[k],o[0],o[2],o[1]!=want[k]?"  WRONG":"");}
  if(f){fprintf(f,"VXREG v4.29 2DREGS: %lu of 19 answered, %lu at the wrong offset: %s\n",n,bad,n==19&&!bad?"ok":"WRONG");fclose(f);}
  if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);return n==19&&!bad?0:1;}
 if(argc>1&&!lstrcmpiA(argv[1],"GDITEST"))return gdi_run(argc>2&&!lstrcmpiA(argv[2],"OFF")?1:argc>2&&!lstrcmpiA(argv[2],"IDLE")?2:argc>2&&!lstrcmpiA(argv[2],"COPY")?3:0); /* v2.44; .885: IDLE, COPY */
 /* .816: VXREG GBAND ON / OFF deleted with the VxD's live switch (every triangle draw carries the band now: OFF refused them all) */
 if(argc>1&&!lstrcmpiA(argv[1],"CKEY")){ /* v4.47 (.900A, R10-410 2): VXREG CKEY label: the colour key's counters (QueryPhases 948-950, 1188) and the
  * primitives left out with 0x1000 by site (1189-1195), as the last program left them, appended to CKEY.LOG under the label */
  static DWORD w[1196];char dll[MAX_PATH];UINT n=GetSystemDirectoryA(dll,MAX_PATH-16);HMODULE h=0;FILE *f2=fopen("CKEY.LOG","a");DWORD got=0;
  if(n&&n<MAX_PATH-16){strcpy(dll+n,dll[n-1]=='\\'?"VXDDRAW.DLL":"\\VXDDRAW.DLL");h=LoadLibraryA(dll);}
  if(h){DWORD (WINAPI *qp)(DWORD*,DWORD)=(DWORD (WINAPI*)(DWORD*,DWORD))GetProcAddress(h,"VX_D3D_QueryPhases");if(qp)got=qp(w,1196);}
  if(f2){fprintf(f2,"VXREG v4.53 CKEY %s:",argc>2?argv[2]:"(no label)");
   if(got!=1196)fprintf(f2," the HAL's counters not read (%lu words: older than .900A?)\n",got);
   else fprintf(f2," keyed draws drawn without specular %lu; keyed draws left out: DXT %lu, a form the key cannot take %lu, other %lu; 0x1000 primitives by site: cube %lu, volume %lu, units %lu, colour key %lu, MAXMIPLEVEL %lu, WRAPn layout %lu, WRAPn wide %lu\n",
    w[1188],w[948],w[949],w[950],w[1189],w[1190],w[1191],w[1192],w[1193],w[1194],w[1195]);
   fclose(f2);}
  if(h)FreeLibrary(h);
  return got==1196?0:1;}
 if(argc>1&&!lstrcmpiA(argv[1],"TNL")){ /* v4.00 (.845, REVIEW_844F step 2): VXREG TNL label: the T&L counters of the HAL's shared data (as the
  * last program left them: DDHELP keeps VXDDRAW.DLL loaded) appended to TNL.LOG under the label: full set-ups and why, the range path,
  * its chunks (790: ranges given their attributes with the positions, tn_ra at work), the blocks, the refused kept set-ups */
  static DWORD w[924];char dll[MAX_PATH];UINT n=GetSystemDirectoryA(dll,MAX_PATH-16);HMODULE h=0;FILE *f2=fopen("TNL.LOG","a");DWORD got=0,k;
  if(n&&n<MAX_PATH-16){strcpy(dll+n,dll[n-1]=='\\'?"VXDDRAW.DLL":"\\VXDDRAW.DLL");h=LoadLibraryA(dll);}
  if(h){DWORD (WINAPI *qp)(DWORD*,DWORD)=(DWORD (WINAPI*)(DWORD*,DWORD))GetProcAddress(h,"VX_D3D_QueryPhases");if(qp)got=qp(w,924);}
  if(f2){fprintf(f2,"%s:",argc>2?argv[2]:"(no label)");
   if(got!=924)fprintf(f2," the HAL's counters not read (%lu words)\n",got);
   else{fprintf(f2," set-ups full %lu, matrices only %lu, kept %lu; full-build causes",w[390],w[391],w[392]);for(k=0;k<16;k++)fprintf(f2," %lu",w[501+k]);
    fprintf(f2,"; range path (601-611): tried %lu, inside %lu, guard band %lu, beyond a side %lu, to the gather %lu, culled %lu, whole %lu, their vertices %lu, places back %lu, on %lu, tnq_lit %lu",
     w[601],w[602],w[603],w[604],w[605],w[606],w[607],w[608],w[609],w[610],w[611]);
    fprintf(f2,"; chunks (789-792): ranges %lu, with attributes %lu, ended early %lu, chunks %lu; kept set-ups refused (921) %lu; ranges ended early (922) %lu; beyond a plane outside the mask (923) %lu\n",w[789],w[790],w[791],w[792],w[921],w[922],w[923]);}
   fclose(f2);}
  if(h)FreeLibrary(h);
  return 0;}
 /* v3.99 (.844): VXREG TNCULL and SETUP gone (both always on: T843 4t / 4r no difference) */
 /* v4.02 (.847): VXREG BLOCK and RANGE gone (BLOCK deleted, the range path always on: T846 9b, 9c) */
 if(argc>1&&(!lstrcmpiA(argv[1],"DX8")||!lstrcmpiA(argv[1],"PS")||!lstrcmpiA(argv[1],"VS"))){const int isvs=!lstrcmpiA(argv[1],"VS"),isps=!lstrcmpiA(argv[1],"PS"); /* v3.82 (.829): VXREG VS ON / OFF: vertex shaders (vs.1.1; TEXDBG BC 45C000x, the HAL's word 749) */ /* v3.58 (.805): VXREG PS ON / OFF: Direct3D 8 pixel shaders offered (TEXDBG BC 459000x; the HAL's word 559), switched as DX8 is */ /* v3.36 (.776): VBUF and VBOX gone with the HAL's own vertex buffers and the cached boxes */ /* v3.28 (.768, DX8 DDI): VXREG DX8 ON / OFF: the DirectX 8 DDI
  * (TEXDBG BC 458000x; the HAL's word: VX_D3D_QueryPhases 560), built into the HAL as VBUF is (the mode changed and put back when the HAL holds the other value); VXVB.LOG */ /* v3.11 (.752): VXREG VBUF ON / OFF: the HAL's vertex buffers (it allocates the applications'
  * vertex buffers and so sees their locks; TEXDBG BC 451000x). The HAL takes the value when it is built, so when its state is not the
  * one asked for the display mode is changed and put back (a mode change builds it again); if it still differs, no program has
  * DirectDraw open and the next one to start builds it. VXREG VBOX 0 / 1 / 2: the T&L's cached boxes (0 off, 1 on, 2 counted and checked
  * only; TEXDBG BC 452000x), taken at each program's start. With no value: read. VXVB.LOG says what the VxD and the HAL hold. */
  const int hw=isvs?749:isps?559:560;const char *nm=isvs?"VS":isps?"PS":"DX8";DWORD in2[2],o2[8],g2=0,want=3,halv=0xFFFFFFFFUL;static DWORD ph[758];HANDLE h2=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);FILE *f2=fopen("VXVB.LOG","a");
  HMODULE hd=0;DWORD (WINAPI *qp)(DWORD*,DWORD)=0;char dll[MAX_PATH];UINT m=GetSystemDirectoryA(dll,MAX_PATH);
  if(argc>2)want=!lstrcmpiA(argv[2],"ON")?1:!lstrcmpiA(argv[2],"OFF")?0:3;
  memset(o2,0,sizeof(o2));in2[0]=0xBC;in2[1]=(isvs?0x45C0000UL:isps?0x45B0000UL:0x4580000UL)|want; /* .806B: PS on 45B000x (.805 used RANGE's 459000x) */
  if(h2!=INVALID_HANDLE_VALUE)DeviceIoControl(h2,0x85500022UL,in2,8,o2,32,&g2,0);
  if(m&&m<MAX_PATH-16){strcpy(dll+m,dll[m-1]=='\\'?"VXDDRAW.DLL":"\\VXDDRAW.DLL");hd=LoadLibraryA(dll);} /* its start takes the box mode from the VxD */
  if(hd)qp=(DWORD (WINAPI*)(DWORD*,DWORD))GetProcAddress(hd,"VX_D3D_QueryPhases");
  if(qp&&qp(ph,(DWORD)(hw+1))==(DWORD)(hw+1))halv=ph[hw];
  if(want<2&&(o2[0]&0xFF)==0xBC&&halv!=0xFFFFFFFFUL&&halv!=want){DEVMODEA cur,alt;LONG r1=-9,r2=-9; /* the HAL holds the other value: a mode change builds it again */
   memset(&cur,0,sizeof(cur));cur.dmSize=sizeof(cur);
   if(EnumDisplaySettingsA(NULL,(DWORD)-1 /* ENUM_CURRENT_SETTINGS */,&cur)){alt=cur;alt.dmBitsPerPel=cur.dmBitsPerPel==16?32:16;alt.dmFields=DM_PELSWIDTH|DM_PELSHEIGHT|DM_BITSPERPEL;
    r1=ChangeDisplaySettingsA(&alt,CDS_FULLSCREEN);Sleep(500);r2=ChangeDisplaySettingsA(NULL,0); /* v3.15 (.756): the registry's mode again, with its refresh rate (v3.13 put back width, height and depth only: on the board the picture came back shifted on an analog monitor) */Sleep(500);} /* v3.13 (.754, outside review): back to the mode that was showing, not the registry's */
   if(qp&&qp(ph,(DWORD)(hw+1))==(DWORD)(hw+1))halv=ph[hw];
   if(f2)fprintf(f2,"VXREG v3.28 %s: the display mode changed to %lu bits and back (results %ld, %ld) so the HAL is built again\n",nm,(unsigned long)(cur.dmBitsPerPel==16?32:16),(long)r1,(long)r2);}
  if(f2){if((o2[0]&0xFF)!=0xBC)fprintf(f2,"VXREG v3.28 %s: the VxD did not answer (a driver before .768?)\n",nm);
   else fprintf(f2,"VXREG v3.28 %s %s: the VxD holds %s; the HAL as built now: %s%s\n",nm,want==1?"ON":want==0?"OFF":"(read)",o2[2]?"on":"off",halv==0xFFFFFFFFUL?"not answered":halv?"on":"off",halv!=0xFFFFFFFFUL&&halv!=o2[2]?" (no program has DirectDraw open: the next one to start builds it with the VxD's value)":"");
   fclose(f2);}
  if(h2!=INVALID_HANDLE_VALUE)CloseHandle(h2);
  return 0;}
 GetModuleFileName(0,path,sizeof(path));s=strrchr(path,'\\');if(s)strcpy(s+1,"VXREG.LOG");logf=fopen(path,"w");
 say("VXREG v4.29 (driver .885): the registry values the driver still reads%s\n",clean?"; CLEAN: the ignored values deleted":"");
 if(RegOpenKeyExA(HKEY_LOCAL_MACHINE,"Software\\VX85598",0,KEY_READ|(clean?KEY_SET_VALUE:0),&k)==ERROR_SUCCESS) {
  char gone[64][64];int ng=0;
  for(i=0;;i++){n=sizeof(name);if(RegEnumValueA(k,i,name,&n,0,&t,0,0)!=ERROR_SUCCESS)break;
   if(is_kept(name))say("   read:    %s\n",name);
   else if(!is_driver_own(name)){say("   ignored: %s\n",name);ignored++;if(clean&&ng<64){lstrcpynA(gone[ng],name,64);ng++;}}}
  for(i=0;i<(DWORD)ng;i++)if(RegDeleteValueA(k,gone[i])==ERROR_SUCCESS)del++;
  RegCloseKey(k);
  say("%d value(s) the driver no longer reads%s\n",ignored,clean?"":" (VXREG CLEAN deletes them)");if(clean)say("%d deleted\n",del);
 } else say("HKLM\\Software\\VX85598: not there (nothing set)\n");
 {char dll[MAX_PATH];UINT m=GetSystemDirectoryA(dll,MAX_PATH-16);HMODULE h=0; /* v1.2 (.533): VX_D3D_Switch removed from the HAL */
  if(m&&m<MAX_PATH-16){strcpy(dll+m,dll[m-1]=='\\'?"VXDDRAW.DLL":"\\VXDDRAW.DLL");h=LoadLibraryA(dll);}
  if(!h){say("VXDDRAW.DLL not found\n");fails++;}
  else{int gone=GetProcAddress(h,"VX_D3D_Switch")==0;say("VX_D3D_Switch: %s\n",gone?"gone (no switch is left)":"WRONG: still exported");if(!gone)fails++;
   {DWORD (WINAPI *qp)(DWORD*,DWORD)=(DWORD (WINAPI*)(DWORD*,DWORD))GetProcAddress(h,"VX_D3D_QueryPhases");static DWORD w[356];DWORD a=9,b=9; /* v1.19 (.558) */
    if(!qp){say("VX_D3D_QueryPhases: WRONG: not exported\n");fails++;}
    else{{static DWORD g[8];DWORD k2,over=0;for(k2=0;k2<8;k2++)g[k2]=0xA5A5A5A5UL;qp(g,1UL|0x0F000000UL);for(k2=1;k2<8;k2++)if(g[k2]!=0xA5A5A5A5UL)over++;
      say("a count of 1 with the old switch bits set: %s\n",over?"WRONG: more than one word written":"one word written");if(over)fails++;}
     qp(w,1UL|0x20000000UL);if(qp(w,350)==350)a=w[343];qp(w,1UL|0x30000000UL);if(qp(w,350)==350)b=w[343]; /* v1.33: it switches nothing in either position, so nothing is left changed */
     say("QueryPhases bit 29 (the test switch of .555-.557, .559-.563 and .567-.569): %s\n",!a&&!b?"does nothing (word 343 reads 0 either way)":"WRONG: it still switches");if(a||b)fails++;
     {static DWORD f[363];if(qp(f,363)==363)say("the Flip callback since the driver loaded (.576): %lu calls, %lu with DONOTWAIT, %lu with NOVSYNC, last flags %08lX, last answer %08lX; %lu refused for a flip still pending (DONOTWAIT only)\n",f[356],f[357],f[358],f[360],f[361],f[362]);
      else{say("QueryPhases words 356-362 (the Flip callback's counts): WRONG: not answered\n");fails++;}}
     {static DWORD f[717];if(qp(f,717)==717){static const char *const fw[5]={"","CR0.EM set","the x87 a hundred times too slow","","STMXCSR faulted"};const DWORD lw=f[714]&0xFF; /* v3.72 (.819): .818's floating-point checks */
       say("floating point (.818's check at each new 3D context): Direct3D %lu checked, %lu EMULATED; OpenGL %lu checked, %lu EMULATED; last timing %lu clocks; the HAL's SSE paths %s\n",f[710],f[711],f[712],f[713],f[715],f[716]==1?"on":f[716]==2?"on (off in each process found emulated)":f[716]==3?"not set yet (no program has started DirectDraw since the boot)":"OFF");
       if(f[711]||f[713]){say("   WRONG: a program's floating point was emulated (last: %s, %s): its SSE paths were turned off\n",lw<5?fw[lw]:"?",(f[714]&0x100)?"OpenGL":"Direct3D");fails++;}
       {static DWORD g2[1018];if(qp(g2,1018)==1018)say("   the x87 control word the last check was called with %04lX, at the last slow verdict %04lX; CR0 at the last slow verdict %08lX (.857: EM bit 2 set = a real emulator, clear = a stall; FFFFFFFF none yet)\n",g2[964],g2[965],g2[1017]);}}
      else{say("QueryPhases words 710-716 (the floating-point checks): WRONG: not answered\n");fails++;}}
     {static DWORD f[758];static const char *const vw[8]={"","its version","an instruction not taken","a register or modifier","too many instructions","its tokens cut short","its size","its declaration"}; /* v3.82 (.829): vertex shaders (stage 1) */
      if(qp(f,758)==758){say("vertex shaders (.829: vs.1.1 run by the driver; VXREG VS ON / OFF, off at boot): %s; kept %lu, refused %lu",f[749]?"offered":"not offered",f[750],f[751]);
       if(f[751])say(" (last: %s)",f[752]<8?vw[f[752]]:"?");
       say("; the table full %lu; draws %lu, vertices shaded %lu, primitives clipped %lu, wholly outside %lu\n",f[753],f[754],f[755],f[756],f[757]);
       if(f[753]){say("   WRONG: a vertex shader not kept for the table full\n");fails++;}}
      else{say("QueryPhases words 749-757 (vertex shaders): WRONG: not answered\n");fails++;}}
     {static DWORD f[749];static const char *const why[10]={"its version","an instruction not taken","a register or modifier","too many textures or temporaries","too many instructions","too many constants","a co-issued pair","no result","its tokens cut short","?"};
      if(qp(f,749)==749){DWORD k,n=0;for(k=0;k<10;k++)n+=f[723+k]; /* v3.75 (.823): pixel shaders on at boot; what was refused and for which instruction */
       {DWORD vp=2,vd=2; /* v3.97 (.842): the offer as the VxD holds it (BC 45B0003 the pixel shader switch, 4580003 the DirectX 8 interface); word 559 is
        * this process's HAL, which made no device (T841: "NOT offered now" on all three boards while the driver offered them) */
       {HANDLE h3=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);if(h3!=INVALID_HANDLE_VALUE){DWORD i3[2],o3[8],g3=0;
        i3[0]=0xBC;i3[1]=0x45B0003UL;memset(o3,0,sizeof(o3));if(DeviceIoControl(h3,0x85500022UL,i3,8,o3,32,&g3,0)&&(o3[0]&0xFF)==0xBC&&o3[1]==i3[1])vp=o3[2];
        i3[1]=0x4580003UL;memset(o3,0,sizeof(o3));if(DeviceIoControl(h3,0x85500022UL,i3,8,o3,32,&g3,0)&&(o3[0]&0xFF)==0xBC&&o3[1]==i3[1])vd=o3[2]; /* (the VxD's answer: BC and the request echoed) */CloseHandle(h3);}}
       say("pixel shaders (.823: offered at boot; .826: ps.1.0 - 1.3): %s; shaders the engine cannot draw yet since the driver loaded %lu (kept, their draws left out: .824)",
        vp>1||vd>1?"(the VxD did not answer)":vp&&vd?"offered":!vd?"not offered (the DirectX 8 interface is off)":"not offered (VXREG PS OFF)",n);}
       for(k=0;k<9;k++)if(f[723+k])say("; %s %lu",why[k],f[723+k]);
       say("\n");
       for(k=0;k<8;k++)if(f[734+2*k]){DWORD o=f[733+2*k];static const char *const tn[]={"texcoord","texkill","tex","texbem","texbeml","texreg2ar","texreg2gb","texm3x2pad","texm3x2tex","texm3x3pad","texm3x3tex","(reserved)","texm3x3spec","texm3x3vspec","expp","logp","cnd","def","texreg2rgb","texdp3tex","texm3x2depth","texdp3","texm3x3","texdepth","cmp","bem","dp2add"};
        if((o&0xFFFF0000UL)==0xFFFF0000UL)say("   not drawable for its version: ps.%lu.%lu, %lu shader(s)\n",(o>>8)&255,o&255,f[734+2*k]);
        else say("   not drawable at instruction %lu (%s), %lu shader(s)\n",o,o>=64&&o<=90?tn[o-64]:o==6?"rcp":o==7?"rsq":o==9?"dp4":o==10?"min":o==11?"max":o==19?"frc":o==0xFFFE?"comment":"other",f[734+2*k]);}
       {DWORD (WINAPI *qs)(DWORD*,DWORD)=(DWORD (WINAPI*)(DWORD*,DWORD))GetProcAddress(h,"VX_D3D_QueryShaders"); /* v3.79 (.826): each undrawable shader whole */
        static DWORD sh[1+8*101];
        static const char *const tn2[]={"texcoord","texkill","tex","texbem","texbeml","texreg2ar","texreg2gb","texm3x2pad","texm3x2tex","texm3x3pad","texm3x3tex","(reserved)","texm3x3spec","texm3x3vspec","expp","logp","cnd","def","texreg2rgb","texdp3tex","texm3x2depth","texdp3","texm3x3","texdepth","cmp","bem","dp2add"};
        if(!qs||qs(sh,1+8*101)<1)say("   the shaders themselves: WRONG: VX_D3D_QueryShaders not answered\n"),fails++;
        else{DWORD m=sh[0],a2;for(a2=0;a2<m&&a2<8;a2++){const DWORD *e=sh+1+a2*101,nt=e[1],*t=e+5,shown=nt<96?nt:96;DWORD i2,col=0;
          say("   shader %lu: ps.%lu.%lu, %lu token(s), created %lu time(s); not drawable: %s",a2+1,(t[0]>>8)&255,t[0]&255,nt,e[4],e[2]>=1&&e[2]<=9?why[e[2]-1]:"?");
          if(e[2]==2)say(" (%lu)",e[3]);say(nt>96?" (the first 96 tokens)\n":"\n");
          for(i2=1;i2<shown;i2++){const DWORD o=t[i2];
           if(!(o&0x80000000UL)){const DWORD op=o&0xFFFF;if(op==0xFFFF){say("\n      end");break;}
            say("%s      %s%s",col?"\n":"",op>=64&&op<=90?tn2[op-64]:op==1?"mov":op==2?"add":op==3?"sub":op==4?"mad":op==5?"mul":op==6?"rcp":op==7?"rsq":op==8?"dp3":op==9?"dp4":op==10?"min":op==11?"max":op==18?"lrp":op==19?"frc":op==0?"nop":op==0xFFFE?"comment":"op?",(o>>30)&1?" (co-issued)":"");
            if(op==0xFFFE){i2+=(o>>16)&0x7FFF;}col=1;}
           else say(" %08lX",o);}
          say("\n");}}}}
      else{say("QueryPhases words 723-748 (the pixel shaders refused): WRONG: not answered\n");fails++;}}}}}}
 inf_names();
 {HDC d=GetDC(0);int q=3077,r1=0,r2=0;unsigned char vp[256];memset(vp,0,sizeof(vp)); /* v4.29 (.885, CRITIQUE_884 R10-206): VIDEOPARAMETERS (3077) unsupported */
  if(d){r1=ExtEscape(d,8/*QUERYESCSUPPORT*/,sizeof(q),(LPCSTR)&q,0,0);r2=ExtEscape(d,3077,sizeof(vp),(LPCSTR)vp,sizeof(vp),(LPSTR)vp);ReleaseDC(0,d);}
  say("VIDEOPARAMETERS (no TV encoder): QUERYESCSUPPORT %d, the escape %d: %s\n",r1,r2,!r1&&r2<=0?"ok (unsupported)":"WRONG (advertised with nothing behind it)");if(r1||r2>0)fails++;}
 vxd=CreateFileA("\\\\.\\VX85598",0,0,0,OPEN_EXISTING,0,0);
 if(vxd==INVALID_HANDLE_VALUE){say("the VxD: not open\n");fails++;}
 else{DWORD in,o[8],got=0;
  in=0x75;memset(o,0,sizeof(o));DeviceIoControl(vxd,0x85500022UL,&in,4,o,32,&got,0);{DWORD lt[8],g2=0,i74=0x74;memset(lt,0,sizeof(lt));DeviceIoControl(vxd,0x85500022UL,&i74,4,lt,32,&g2,0);
   if((lt[0]&0xFF)==0x74&&lt[2]>=1&&lt[2]<=26)say("the VxD's build: .%lu%c%s\n",o[1],(int)('A'-1+lt[2]),(lt[3]>=1&&lt[3]<=26)?vx_sub_letter[lt[3]]:"");else say("the VxD's build: .%lu\n",o[1]);}cpu_line();
  {DWORD ic[2],oc[8],gc=0;ic[0]=0xBC;ic[1]=0x44B;memset(oc,0,sizeof(oc));if(DeviceIoControl(vxd,0x85500022UL,ic,8,oc,32,&gc,0)&&oc[1]==0x44B) /* v3.93 */
   say("   the engine's back-face cull (.838: on at boot; VXDX8 CULLHW ON / OFF): %s\n",(oc[2]&3)==1?"on":(oc[2]&3)==2?"on, the other winding (VXDX8's check: NOT for use)":"off");
   (void)oc;}if(o[1]!=DRV_VER_BUILD){say("   WRONG: not .%u (the driver files of this package are not the ones installed)\n",(unsigned)DRV_VER_BUILD);fails++;} /* .843: the build it was made with (REVIEW_841K 3: v3.96 still checked .840) */
  say("the device: 1106:%04lX (%s); the frame buffer's BAR at configuration %02lXh = %08lX, the registers' at %02lXh = %08lX; the 2D engine %s, the 3D engine %s; bring-up stage %lu, failure %lu\n",o[2],o[2]==0x1122?"VX800 / VX820, Chrome9 HC3":o[2]==0x5122?"VX855 / VX875, Chrome9 HCM":o[2]==0x7122?"VX900, Chrome9 HD":"WRONG: not one of the three",o[3]&255,o[5],(o[3]>>8)&255,o[6],(o[4]&2)?"used":"not used",(o[4]&1)?(o[2]==0x7122?"used (VX900: always from .617)":"used"):"not used (VX900: ACCEL_VX900_3D is not 1: no Direct3D, OpenGL in software)",o[7]&255,o[7]>>8);
  if(o[2]!=0x1122&&o[2]!=0x5122&&o[2]!=0x7122)fails++;
  {DWORD i2[2],o2[8],g2=0;i2[0]=0xBC;i2[1]=0x456;memset(o2,0,sizeof(o2));if(DeviceIoControl(vxd,0x85500022UL,i2,8,o2,32,&g2,0)&&(o2[0]&0xFF)==0xBC) /* v3.23 (.763B) */
   say("640x480 sync (.763B): mode sets given negative / negative sync since the boot %lu; misc output now %02lX (hsync %c, vsync %c)%s\n",o2[2],o2[3]&0xFF,(o2[3]&0x40)?'-':'+',(o2[3]&0x80)?'-':'+',GetSystemMetrics(SM_CXSCREEN)==640&&GetSystemMetrics(SM_CYSCREEN)==480&&(o2[3]&0xC0)!=0xC0?" WRONG at 640x480 (want CF)":"");}
  chip_engines=o[4]&1;
  {DWORD ir[2],orr[8],gr=0;HANDLE hr2=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);memset(orr,0,sizeof(orr));ir[0]=0xBC;ir[1]=0x442;if(hr2!=INVALID_HANDLE_VALUE){DeviceIoControl(hr2,0x85500022UL,ir,8,orr,32,&gr,0);CloseHandle(hr2);}
   say("   the command ring's size (ACCEL_D3D_RINGKB, a tuning value: 256 (the default on the VX800), 512 (the default on the VX855), 1024 (the default on the VX900), 2048 or 4096; halved when the pages cannot be had): %lu KB\n",orr[2]);}
  {DWORD i5[2],o5[8],g5=0;HANDLE h5=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);memset(o5,0,sizeof(o5));i5[0]=0xBC;i5[1]=0x450;if(h5!=INVALID_HANDLE_VALUE){ /* .850 (29a): BC 446 (ACCEL_STRETCH3D) gone: the engine's nearest-pixel stretch hard-coded */
    DeviceIoControl(h5,0x85500022UL,i5,8,o5,32,&g5,0);
    say("   3D give-ups (.740, AD): owners gone %lu, 3D given back %lu, resets that failed %lu; given up now %lu\n",o5[2],o5[3],o5[4],o5[6]);
    memset(o5,0,sizeof(o5));i5[1]=0x451;DeviceIoControl(h5,0x85500022UL,i5,8,o5,32,&g5,0); /* v3.85 (.831B): the guard */
    say("   the give-up guard (.831B): programs benched now %lu, give-ups in the last 60 s %lu, lift delay for all %lu ms, for no known owner %lu ms; refused for a bench %lu, lifts held by a delay %lu\n",o5[2],o5[4],o5[3]?o5[3]:2000UL,o5[5]?o5[5]:2000UL,o5[6],o5[7]);
    memset(o5,0,sizeof(o5));i5[1]=0x452;DeviceIoControl(h5,0x85500022UL,i5,8,o5,32,&g5,0); /* v4.14 (.867, REVIEW_866B 75c) */
    say("   the give-up's lift inputs (.867, BC 452): owner handle %lX, owner gone %lu, a submit running %lu, registers mapped %lu, ms since the give-up %lu, this handle %lX\n",o5[2],o5[3],o5[4],o5[5],o5[6],o5[7]);
    {static DWORD q5[785];HMODULE hq=GetModuleHandleA("VXDDRAW.DLL");DWORD (WINAPI *qq)(DWORD*,DWORD)=hq?(DWORD (WINAPI*)(DWORD*,DWORD))GetProcAddress(hq,"VX_D3D_QueryPhases"):0;if(qq&&qq(q5,785)==785)say("   DirectX 8 calls answered DD_OK while 3D was held (.837, A2: Direct3D 8 is never told SURFACELOST): %lu, their draw packets dropped %lu\n",q5[783],q5[784]);}
    CloseHandle(h5);}}
  if(o[2]==0x7122&&!(o[4]&2)){say("   WRONG: the VX900's 2D engine is not used\n");fails++;}
  if(o[2]==0x7122){
   {DWORD i9=0xA3,o9[8];DWORD g9=0;HANDLE h9=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);memset(o9,0,sizeof(o9));if(h9!=INVALID_HANDLE_VALUE){DeviceIoControl(h9,0x85500022UL,&i9,4,o9,32,&g9,0);CloseHandle(h9);}
    say("   the VX900's 3D engine and Direct3D: always used from .617 (no switch); the VxD's command fetch is %s\n",o9[0]==0xA1?"on":o9[0]==0xA2?"off":"not answered");
    if(o9[0]==0xA2){say("   WRONG: the command fetch is off\n");fails++;}
    {DWORD iw[2],ow[8],gw=0;HANDLE hw=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);memset(ow,0,sizeof(ow));iw[0]=0xBC;iw[1]=0x441;if(hw!=INVALID_HANDLE_VALUE){DeviceIoControl(hw,0x85500022UL,iw,8,ow,32,&gw,0);CloseHandle(hw);}
     say("   CE's wait words after a burst of a fetched packet (.614): %lu sent (.632: the last block only, always; no switch)\n",ow[3]);
     {DWORD ii[2],oi[8],gi=0;HANDLE hi=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);memset(oi,0,sizeof(oi));ii[0]=0xBC;ii[1]=0x443;if(hi!=INVALID_HANDLE_VALUE){DeviceIoControl(hi,0x85500022UL,ii,8,oi,32,&gi,0);CloseHandle(hi);}
      say("   packets drawn by index from the vertex area (.627): %lu, with %lu vertices (0 after a game with indexed draws = every one was expanded into the command)\n",oi[2],oi[3]);}
     say("   wraps that first waited for the fetcher to reach the writer's lap (.616): %lu; flips in the ring: not used on the VX900\n",ow[4]);
     say("   the wait for the blank after a CPU flip (.620): %lu block(s) kicked in the ring, %lu packet(s) that did not wait in the CPU; %lu time(s) not queued (the CPU waited)\n",ow[6],ow[5],ow[7]);}
    {DWORD ib[2],r1[8],r2[8];HANDLE hb=CreateFileA("\\\\.\\VX85598",0,0,NULL,OPEN_EXISTING,0,NULL);memset(r1,0,sizeof(r1));memset(r2,0,sizeof(r2));
     if(hb!=INVALID_HANDLE_VALUE){ib[0]=0xBA;ib[1]=0;g9=0;DeviceIoControl(hb,0x85500022UL,ib,4,r1,32,&g9,0);ib[0]=0xBC;ib[1]=0x80;g9=0;DeviceIoControl(hb,0x85500022UL,ib,8,r2,32,&g9,0);CloseHandle(hb);}
     say("   since VXD3DMON last read and cleared them (or since the VxD loaded): %lu packets fetched, %lu sent by the registers instead, %lu fetches that did not finish; XP's ring %s: %lu starts, %lu kicks, %lu wraps; rings given up as hung: %lu; a ring hang on record: %s\n",o9[1],o9[3],o9[4],r1[0]==0xBA?(r1[1]?"on":"off"):"not answered",r1[2],r1[3],r1[4],r2[5],(r2[0]>>8)?"YES":"no");} /* v1.70 */}
   if(!(o[4]&1)){say("   WRONG: the VX900's 3D engine is not used\n");fails++;}} /* v1.80 */
  {static const DWORD w[2]={0x73,0x79};int j,k2;for(j=0;j<2;j++){in=w[j];memset(o,0xEE,sizeof(o));DeviceIoControl(vxd,0x85500022UL,&in,4,o,32,&got,0);
   for(k2=0;k2<8&&!o[k2];k2++);say("TEXDBG %02lX (a removed switch word): %s\n",w[j],k2==8?"the default reply, nothing switched":"WRONG: it still answers");if(k2!=8)fails++;}}
  /* v1.75 (.612): the display registers 200h-2FCh and 120Ch (the hardware cursor's and the video streams'): one run on a clean
   * start and one after a game has left the pointer wrong show which register changed */
  {DWORD in3[2],o3[8],k4,j4;say("display registers 200h-2FCh (four a line) and 120Ch:\n");
   for(k4=0;k4<16;k4++){in3[0]=0xBC;in3[1]=0x400+k4;memset(o3,0,sizeof(o3));got=0;DeviceIoControl(vxd,0x85500022UL,in3,8,o3,32,&got,0);
    if(!(k4&1))say("   %03lX:",0x200+k4*16);for(j4=0;j4<4;j4++)say(" %08lX",o3[2+j4]);if(k4&1)say("\n");}
   in3[0]=0xBC;in3[1]=0x440;memset(o3,0,sizeof(o3));got=0;DeviceIoControl(vxd,0x85500022UL,in3,8,o3,32,&got,0);say("   120C: %08lX\n",o3[2]);}
  cursor_run("VXREG (plain run)"); /* v3.91: the cursor section in VXCUR.LOG on every plain run too (no typing with the band up) */
  {DWORD in2[2],o2[8],k3;in2[0]=0xBC;in2[1]=0xF6;memset(o2,0,sizeof(o2));DeviceIoControl(vxd,0x85500022UL,in2,8,o2,32,&got,0);for(k3=2;k3<8&&!o2[k3];k3++);
   say("TEXDBG BC F6 (.570-.571: presents in the ring, removed): %s\n",k3==8?"no answer, nothing switched":"WRONG: it still answers");if(k3!=8)fails++;}
  CloseHandle(vxd);}
 dd_state();
 say("%s: %d wrong\n",fails?"FAILED":"PASSED",fails);
 if(logf)fclose(logf);
 return fails?2:0;
}
