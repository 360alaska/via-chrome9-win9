# VIA Chrome9 pixel shader: what we need from VIA's drivers

## The project

We are writing a Windows 98 display driver for the VIA Chrome9 family: VX800 (Chrome9 HC3), VX855/VX875 (HCM) and VX900 (HD). These are Shader Model 2.0 parts. Our driver keeps the **DirectX 7 interface** for games: the DX7 DDI, texture stage states and FVF vertices. Underneath, it composes the chip's own **pixel program** from the DX7 texture stage state. That composer works today. The goal of this research is to use more of the PS 2.0 hardware the chip has, so more DX7 multitexture setups can be drawn exactly and in one pass.

We are not asking how to implement DX8/DX9 shaders for applications. We want the hardware facts, so our DX7 state composer can go further.

**Where to look, best first:**
1. VIA's Windows XP Chrome9 Direct3D 9 driver: the part that compiles `ps_2_0` tokens into hardware words.
2. VIA's XP OpenGL ICD (`s3gIGPgl.dll`): it compiles ARB fragment programs for the same hardware.
3. VIA's Windows CE driver (`vx_8_VS_9_wince_re`).

The open manuals (OGPM HC3 / HCM / HD Part II) document the register blocks but not the program encoding. All of the encoding below came from captures of the XP driver.

## What we already know (from XP captures, proven on the board)

**Command stream.** Pixel program words are written as selector `0x20030000` (with `0x21030000` for the TAU block). Constants go to bank `0x22030000 + 4*n`, four floats each. Then come the general texture state (`0xFE020000`), unit attributes (`u<<24 | 0x00020000`) and samplers (`(u+0x20)<<24 | 0x020000`).

**Header registers (type 01):**
- 90 = 018000 (018003, 018004 or 018005 in the bump forms);
- 91 = unit mask (1, 3, 7);
- 92 = units<<16 | ALU instruction count;
- 93 = 1, 2, 4 for 1, 2, 3 units (7 draws nothing);
- 94..9A = 0 (95 is non-zero in the bump forms: 2, 4, 8, 0x10);
- 9B = a tag that XP decrements for every new program (FFFFFF, FFFFFE, ...).

**TAU block.** One word per texture unit: `301001B0 + u*01011001`. The bump forms use variants: 201001B0, 211111B1, 321101B2, 321011B2 and 321021B2.

**ALU instruction (4 words, w0..w3):**
- write mask in w2 bits 23:20 (F, or 7 for RGB plus 8 for alpha);
- A source in w2 bits 15:8;
- destination in w3 bits 11:4 (82 = output, C2 = r0 (reg 0C), C6 = r1 (0D));
- saturate in w3 bit 12;
- dot product in w3 bit 17;
- "last read" flags: w2 bit 17 (A), w1 bit 21 (B), w0 bit 25 (C);
- registers: 00-03 texture results, 0C-0F temporaries, C bank constants.

Example programs (all exact against XP):
- `01C00530 301C0053 00F20005 000D0820` = output texture;
- `0140B6D0 30040053 00F20005 00000820` = texture x diffuse;
- DOT3: `00962490 30140924 00F0rr05 00002C20` (expand) and `01C00530 3000C053 00F00D05 00020820` (dp3).

The longest XP program we have is 6 instructions (texture colour key).

**What we have built so far:**
- all DX7 colour and alpha ops;
- 3 stages and 3 units;
- DOT3;
- BUMPENVMAP and BUMPENVMAPLUMINANCE in two shapes;
- cube maps, 3D textures and projected coordinates.

**Vertex feed.** XP's 10-dword vertex: X Y Z W diffuse specular u0 v0 u1 v1.
- Interpolated attribute slots: TextureA (08/09) and TextureB (0C/0D).
- 04/25 = F6CC00. 04/28 (parameter mask) = FFC000 / FFCC00 / FFCCC0.
- With 04/04 = 11100D and 04/00 = A8000C, a third set (TextureC) can be declared. Its words are accepted, but no ordinary unit reads them: only the bump's dependent read takes its coordinates as TextureC.
- FE/01 byte u = `21 | set<<2` picks a unit's source slot: 0 = TextureA, 1 = TextureB. Source 2 gave unstable results (a seam on the diagonal, stripes).
- So today the device offers **two coordinate sets**.

## The questions

1. **More than two interpolated coordinate sets.** PS 2.0 has eight texture coordinate inputs (t0-t7), so the setup engine must interpolate more than slots A and B.
   - How does XP's D3D9 driver declare sets 3-8 in the vertex (04/00, 04/04, 04/25, 04/28 and anything else)?
   - How does a texture unit, or an ALU instruction, select which interpolated set it reads?
   - What does FE/01's source field (bits 4:2) take for sets C and beyond, and is there another register as well?
   - A capture or decode of one `ps_2_0` shader reading `t2` and `t3` would answer this.
2. **More texture units.** PS 2.0 has up to 16 samplers.
   - What is the most units the TAU block, 01/91, 01/93 and FE02/00 (textures in 7:4) can take?
   - What is 01/93's encoding beyond 3 units?
   - Do units 3 and up follow the same register addressing (`u<<24 | 0x020000`, sampler `(u+0x20)<<24`, mip block `0x10030000 + 8u`)?
3. **The full instruction encoding.**
   - The opcode field and its values: MUL, ADD, MAD, LRP, DP3, DP4, CMP, MIN/MAX, RCP and RSQ, if the ALU has them.
   - The B and C source fields, the source modifiers (negate, complement, bias, x2, swizzles and replicate) and the result scale (x2, x4).
   - The TAU word's fields: which bits are the unit, the destination register, the coordinate source and the projected/dependent flags.
4. **Limits.**
   - The maximum ALU instruction count and maximum TAU (texture) instructions.
   - The number of temporaries (0C-0F only, or more?) and the number of constant registers.
   - What 01/90's low bits, 01/95 and 01/9B mean, and whether 9B must change on every program change.
5. **The three-stage bump environment map.** Stage 0 is MODULATE base, stage 1 BUMPENVMAP, stage 2 the environment map, with three coordinate sets or with the environment map on the base's set. 3DMark 2001 uses this. We need XP's program, TAU words and 01/90-95 schedule for it.
6. **Coordinate wrap.** Does the setup engine have a per-set wrap bit for D3DRS_WRAP0-7 (cylindrical interpolation across u = 0/1 or v = 0/1)? If so, which register is it?
7. **Fog in the pixel program.** 70 bit 7 selects fog in the pixel shader instead of the fixed fog unit. What does XP emit for table fog (linear, EXP, EXP2 per pixel) when it uses the shader path?

## What would help most in an answer

- For each item: the function or code address in VIA's driver, the register or field layout as a bit table, and one example of real words (a captured program, plus the vertex/header registers sent with it).
- Mark what is read straight from the code and what is inferred. We test every word on real VX855, VX800 and VX900 boards against reference pictures, and a wrong word can hang the engine.
- The order matters. 1 and 2 (more sets and units) are the most valuable, then 3 (the encoding), then 5.

The vertex shader questions are separate. Only the VX900 (Chrome9 HD) has a vertex program stage, so that disassembly should come from the VX900 drivers.
