# VIA Chrome9 Pixel Shader Hardware Reference (Unified Master Build Guide)

**Culminated & Reconciled From Five Independent VIA Driver Sources:**
1. **CE5 Retail D3DM Driver + Original VIA PDB & MAP:** `vt3410_vt3409_vt3353_wince5_7-05-32-411.zip` → `d3dm_via.dll` / `d3dm_via.pdb` (GUID `3965e993-42bd-41b1-b4e7-4e6924ad9fe2`, age 2) + offline x86 emulation of VIA's compiler.
2. **VX855 XP D3D7/8/9 CIL Driver (`DEV_5122`):** `VIA_Chrome_sources.zip` → `s3ginv.asm` (`s3ginv.dll`) and `S3gIGP.asm`.
3. **VX855 XP OpenGL ICD:** `s3gIGPgl.asm` (`s3gIGPgl.dll`).
4. **VX900 XP D3D7/8/9 CIL Driver & OpenGL ICD (`DEV_7122`, v20-16-01f):** `VX900_WinXP_20-16-01f_VIAwSetup.exe` → `s3ginvA.dll` (`s3ginvA.asm`) and `s3gIGPglA.dll`.
5. **WinCE Shared H6/H5S2 Binary Blobs:** `vx_8_VS_9_wince_re.md` (`0x1000875C`, `0x100088B4`, `0x100088E4` — verified on real VX800, VX855, and VX900 hardware).

**Provenance tags:**
- **[PDB]** — Official field name, bit offset, and width from VIA's matching `d3dm_via.pdb`.
- **[Code]** — Directly read from disassembly in `s3ginv.asm`, `s3ginvA.asm`, `s3gIGPgl.asm`, `s3gIGPglA.dll`, or `d3dm_via.dll`.
- **[Emulated / Proven-Blob]** — Confirmed by running VIA's original compiler code or round-trip decoding real VIA binary shader blobs with `res = 0x0`.
- **[Inference]** — Hardware behavior deduced from driver code/captures; verify on real boards.

---

## 1. More Than Two Interpolated Coordinate Sets (`t0`–`t7`)

### Why Source 2 (`TextureC`) Failed in Your Captures
**[PDB + Code + Inference]** Extending only `04/00`, `04/04`, and `04/28` is incomplete. Three register groups must agree:
1. **`04/25`–`04/26`** (vertex input component mask): `04/25 = 0xF6CC00` only enables sets A and B; set C requires `0xF6CCC0`, set D `0xF6CCCC`, and sets E–H require `04/26`.
2. **`04/28`–`04/29`** (setup interpolator mask for active slots).
3. **`FE/01`–`FE/03`** (slot routing) **AND `FE/08`–`FE/0A`** (`NumTexinVB` + per-set dimensionality minus 1 for A–H, confirmed in both `d3dm_via.pdb` and XP `s3ginv.asm:0xc7d17` / `s3ginvA.asm:0xcbeb1`).

### 1.1 Type-04 Vertex & Setup Registers (`selector 0x00040000`) **[Code + Emulated]**
Emitted in `s3ginv.asm:0xc0870` (`0xc1157`–`0xc1370`), `s3ginvA.asm:0xc534e`–`0xc5471`, and `d3dm_via.dll:STM_FVFSetting_INV` (`10019501`). Format: `(reg << 24) | value24`.

- **Attribute IDs packed 3 per register in `04/01`–`04/10`** (`reg = 1 + dword_idx/3`, lane = `(dword_idx%3)*8`):
  - `00..03` = X, Y, Z, W • `04` = PSize • `05` = Diffuse • `06` = Specular • `07` = Fog
  - **`08 + set*4 + comp`** = Texture set `0..7` (A–H), component `0..3` (S, T, R, Q):
    - A (`t0`): `08..0B` • B (`t1`): `0C..0F` • C (`t2`): `10..13` • D (`t3`): `14..17`
    - E (`t4`): `18..1B` • F (`t5`): `1C..1F` • G (`t6`): `20..23` • H (`t7`): `24..27`
- **4-bit component dim mask** (used in `04/25`–`04/26` and `04/28`–`04/29`): `1D = 0x8`, `2D = 0xC`, `3D = 0xE`, `4D = 0xF`.

**Exact Type-04 words for `X Y Z RHW diffuse specular` + `N` 2D texture sets (`6 + 2N` DWORDs, VX800/VX855 H6 path):**

| N | `04/00` | `04/04` | `04/05` | `04/06` | `04/07` | `04/08` | `04/25` | `04/26` |
|---:|---|---|---|---|---|---|---|---|
| 1 | `00A80008` | `04000000` | `05000000` | `06000000` | `07000000` | `08000000` | `25F6C000` | `26000000` |
| 2 | `00A8000A` | `0400000D` | `05000000` | `06000000` | `07000000` | `08000000` | `25F6CC00` | `26000000` |
| 3 | `00A8000C` | `0411100D` | `05000000` | `06000000` | `07000000` | `08000000` | `25F6CCC0` | `26000000` |
| 4 | `00A8000E` | `0411100D` | `05001514` | `06000000` | `07000000` | `08000000` | `25F6CCCC` | `26000000` |
| 5 | `00A80010` | `0411100D` | `05181514` | `06000019` | `07000000` | `08000000` | `25F6CCCC` | `2600C000` |
| 6 | `00A80012` | `0411100D` | `05181514` | `061D1C19` | `07000000` | `08000000` | `25F6CCCC` | `2600CC00` |
| 7 | `00A80014` | `0411100D` | `05181514` | `061D1C19` | `07002120` | `08000000` | `25F6CCCC` | `2600CCC0` |
| 8 | `00A80016` | `0411100D` | `05181514` | `061D1C19` | `07242120` | `08000025` | `25F6CCCC` | `2600CCCC` |

*(Common words: `04/01 = 01020100`, `04/02 = 02060503`; `04/03 = 03000908` for N=1, `030C0908` for N≥2. `04/28`–`04/29` mirror the active interpolated slot masks with `0xFF` in `04/28[23:16]` for Diff+Spec.)*

*VX900 (`chip_id == 5`, H5S2) note **[Code]**:* Confirmed in `s3ginv.asm:0xc1184`, `s3ginvA.asm:0xc534e`–`0xc53c5`, and `d3dm_via.dll:10011C87`: VX900 uses Float2/Float4 input-register descriptors (`04/01..04/10`) plus `04/12` (`+0x2128` IR-enable mask) and `[11:8]` input count in `04/00`.

### 1.2 General Texture State (`selector 0xFE020000`, `FE/00`–`FE/03` & `FE/08`–`FE/0A`) **[PDB + Code]**
From `CHIPIMAGE_INV_TYPE02_FE` (PDB type `1B22`), `s3ginv.asm:0xc37f0`/`0xc7d17`, and `s3ginvA.asm:0xcbeb1`:

| Reg | Shadow Offset | Layout |
| :--- | :--- | :--- |
| **`FE/00`** | `+0x1c90` | `[7:4]` = active hardware interpolated coordinate slot count (`0..8`, NOT sampler count) |
| **`FE/01`** | `+0x1c94` | `[6:0]` = Route/Slot 0 • `[14:8]` = Route/Slot 1 • `[22:16]` = Route/Slot 2 |
| **`FE/02`** | `+0x1c98` | `[6:0]` = Route/Slot 3 • `[14:8]` = Route/Slot 4 • `[22:16]` = Route/Slot 5 |
| **`FE/03`** | `+0x1c9c` | `[6:0]` = Route/Slot 6 • `[14:8]` = Route/Slot 7 • `[22:16]` = reserved |
| **`FE/08`** | `+0x1cb0` | `[4:0]` = `NumTexinVB` (count of vertex texcoord sets) • `[9:8]` = Set A dim−1 • `[17:16]` = Set B dim−1 *(bits `13:10`, `21:18` = Q/R/T/S mode bits)* |
| **`FE/09`** | `+0x1cb4` | `[1:0]` = Set C dim−1 • `[9:8]` = Set D dim−1 • `[17:16]` = Set E dim−1 |
| **`FE/0A`** | `+0x1cb8` | `[1:0]` = Set F dim−1 • `[9:8]` = Set G dim−1 • `[17:16]` = Set H dim−1 |

**Per-slot routing byte (`FE/01`–`FE/03`):**
- `[1:0]` = `TexCrdNDim` (`(dim - 1) & 3`: 0=1D, 1=2D, 2=3D, 3=4D)
- `[4:2]` = `TexCrdNSrc` (vertex set `0..7` = A–H)
- `[6:5]` = `TexCrdNPerspective` (`01b` = `0x20` for ordinary perspective path)
- For 2D coordinates: **`0x21 | (set << 2)`** → A=`21`, B=`25`, C=`29`, D=`2D`, E=`31`, F=`35`, G=`39`, H=`3D`.

### 1.3 How TAU and ALU Select `t0`–`t7` **[Code + Emulated]**
- **TAU word:** `bits[15:12]` (`SRC0_S0INDEX`) selects hardware slot `0..7` from `FE/01`–`FE/03`.
- **ALU instruction:** `D3DSPR_TEXTURE` (`t0..t7`) uses **source bank `3` (`011b`)** and 6-bit index = hardware slot `0..7`:
  - Source A: `w2[16:14] = 3`, `w2[13:8] = slot` (`w2[15:8] = 0xC0 | slot`)
  - Source B: `w1[20:18] = 3`, `w1[17:12] = slot` (`0x000C0000 | (slot << 12)`)
  - Source C: `w0[24:22] = 3`, `w0[21:16] = slot` (`0x00C00000 | (slot << 16)`)
  - Any slot read directly by ALU must set bit `1 << slot` in **`01/90[14:0]`** (and bit 15 in `01/91[23]`).

### 1.4 Concrete Examples: `t2`/`t3` Compacted & All 8 Sets Live (`t0`–`t7`) **[Emulated]**
- **Compacted `t2` + `t3` (`texld r0, t2, s0; texld r1, t3, s1; add oC0, r0, r1`):**
  - `04/00..05`: `00A8000E 01020100 02060503 030C0908 0411100D 05001514`
  - `04/25..26`: `25F6CCCC 26000000` • `04/28..29`: `28FFCC00 29000000`
  - `FE/00..03`: `00000020 01212D29 02212121 03002121` • `FE/08..0A`: `08010104 09000101 0A000000`
  - `01/90..95`: `90018000 91000003 92020001 93000002 94000000 95000000`
  - `TAU (21030000)`: `301001B0 311111B1` • `ALU (20030000)`: `02010530 30140924 00F20005 00000820`
- **All 8 sets live (`t0..t7`, `s0..s7` summed to `oC0`):**
  - `04/25..26`: `25F6CCCC 2600CCCC` • `04/28..29`: `28FFCCCC 2900CCCC`
  - `FE/00..03`: `00000080 01292521 0235312D 03003D39` • `FE/08..0A`: `08010108 09010101 0A010101`
  - `01/90..95`: `90000000 910000FF 92080008 93000080 94000000 95000000`
  - `TAU`: `301001B0 311111B1 321221B2 331331B3 341441B4 351551B5 361661B6 371771B7`

---

## 2. More Texture Units (16 Samplers) & `01/93` Scheduling

### 2.1 Sixteen Sampler Bindings — Linear Addressing (`u = 0..15`) **[PDB + Code]**
Confirmed in `CHIPIMAGE_INV` (PDB), `s3ginv.asm:0xc0cb5..0xc0fd8`, and `s3ginvA.asm:0xc306b..0xc5063` (no bank switch at 4 or 8):

| Block | Entries × Entry Size | Exact Selector Formula (`u = 0..15`) | Range |
| :--- | :--- | :--- | :--- |
| **Unit attributes** (`pAttrOfTexture`) | 16 × 196 bytes (`0xC4`) | `((u & 0xF) << 24) \| 0x00020000` | `0x00020000` .. `0x0F020000` |
| **Samplers** (`pAttrOfSampler`) | 16 × 220 bytes (`0xDC`) | `((u & 0xF) << 24) \| 0x20020000` | `0x20020000` .. `0x2F020000` |
| **Mip offsets** (`pTexOffset`) | 16 × 32 bytes (8 DWORDs) | `0x10030000 + 8 * u` | `0x10030000` .. `0x10030078` |

*Note:* `FE/00[7:4]` is the **active interpolated coordinate slot count** (not sampler count); a 16-sampler shader using 1 coordinate set writes `FE/00[7:4] = 1` and `01/91 = 1` while TAU uses sampler IDs `0..15` (`3F1001BF` for `s15`).

### 2.2 Exact Encoding of `01/93`–`01/94` (TAU→ALU) & `01/95`–`01/9A` (ALU→TAU) **[PDB + Code + Emulated]**
- **`01/93[23:0]` (`TAU2ALU23`)** and **`01/94[7:0]` (`TAU2ALU31`)** are a **32-bit TAU-to-ALU phase-switch bitmap** (`bit (t % 24)` in reg `0x93 + t/24`), NOT a unit-count encoding.
- **`01/95`–`01/9A` (`ALU2TAU`)** are the matching **ALU-to-TAU phase-switch bitmaps** (24 bits per register: `95` = ALU `0..23`, `96` = `24..47`, `97` = `48..71`, `98` = `72..95`, `99` = `96..119`, `9A[7:0]` = `120..127`).
- **Why 1, 2, 3 units gave `01/93 = 1, 2, 4` and why `7` drew nothing:**
  - For `N` consecutive TAU fetches (`0..N-1`) followed by ALU, only the **last** TAU (`N - 1`) yields to ALU: `01/93 = 1 << (N - 1)` for `1..24`, `01/94 = 1 << (N - 25)` for `25..32`.
  - Setting `01/93 = 7` (`0b111`) with `01/95 = 0` yields to ALU right after TAU 0 and never switches back for TAU 1–2. Conversely, `01/93 = 7` **with** `01/95 = 7` is completely valid for 3 interleaved `(fetch, add)` pairs; 32 interleaved fetches use `01/93 = 93FFFFFF`, `01/94 = 940000FF`, `01/95 = 95FFFFFF`, `01/96 = 960000FF`.

---

## 3. Full ALU (128-Bit) and TAU (32-Bit) Instruction Encoding

### 3.1 128-Bit ALU Layout (`INVPS_AINST`, PDB Type `1C4F`, Uploaded to `0x20030000`) **[PDB + Code + Proven-Blob]**

| Word | Bits | Width | PDB Field | Meaning |
| :--- | :--- | :--- | :--- | :--- |
| **`w0`** | `31:28` | 4 | `SRC1_S1MOD` | Source B modifier |
| | `27:26` | 2 | `SRC2_RESERVED` | `0` |
| | `25` | 1 | `SRC2_S2FIRE` | Source C last-read / fire flag |
| | `24:22` | 3 | `SRC2_S2REG` | Source C register bank |
| | `21:16` | 6 | `SRC2_S2INDEX` | Source C register index `0..63` |
| | `15:4` | 12 | `SRC2_S2SEL_R/G/B/A` | Source C 4×3-bit swizzle: `X[15:13] Y[12:10] Z[9:7] W[6:4]` |
| | `3:0` | 4 | `SRC2_S2MOD` | Source C modifier |
| **`w1`** | `31:28` | 4 | `SRC0_S0SEL_BL/A` | Low 4 bits of Source A 12-bit swizzle (`Z_lo[31]` + `W[30:28]`) |
| | `27:24` | 4 | `SRC0_S0MOD` | Source A modifier |
| | `23:22` | 2 | `SRC1_RESERVED` | `0` |
| | `21` | 1 | `SRC1_S1FIRE` | Source B last-read / fire flag |
| | `20:18` | 3 | `SRC1_S1REG` | Source B register bank |
| | `17:12` | 6 | `SRC1_S1INDEX` | Source B register index `0..63` |
| | `11:0` | 12 | `SRC1_S1SEL_R/G/B/A` | Source B 4×3-bit swizzle: `X[11:9] Y[8:6] Z[5:3] W[2:0]` |
| **`w2`** | `31:24` | 8 | `DEST_RESERVED1..4` | `0` |
| | `23:20` | 4 | `DEST_DWMASK` | Write mask (`bit20`=R/X, `21`=G/Y, `22`=B/Z, `23`=A/W; `F`=XYZW, `7`=RGB, `8`=A) |
| | `19:18` | 2 | `SRC0_RESERVED` | `0` |
| | `17` | 1 | `SRC0_S0FIRE` | Source A last-read / fire flag |
| | `16:14` | 3 | `SRC0_S0REG` | Source A register bank |
| | `13:8` | 6 | `SRC0_S0INDEX` | Source A register index `0..63` |
| | `7:0` | 8 | `SRC0_S0SEL_R/G/BH` | High 8 bits of Source A 12-bit swizzle (`X[7:5] Y[4:2] Z_hi[1:0]`) |
| **`w3`** | `31:30` | 2 | Reserved | `0` |
| | `29` | 1 | `DEST_D0FIRE` | Destination 0 release/fire flag (set if never subsequently read) |
| | `28` | 1 | `DEST_D1FIRE` | Destination 1 release/fire flag |
| | `27` | 1 | `MISC_DEBUG` | `0` |
| | `26` | 1 | `MISC_COISSUE` | Dual-issue / co-issue pairing flag (RGB `0x7` + A `0x8`) |
| | `25:21` | 5 | Reserved | `0` |
| | `20:16` | 5 | **`OP`** | **5-bit ALU opcode** |
| | `15:13` | 3 | `IM_ISCALE` | Result scale: `0`=×1, `1`=×2, `2`=×4, `3`=×8, `5`=/2, `6`=/4, `7`=/8 |
| | `12` | 1 | `IM_ISAT` | Saturate output to `[0, 1]` |
| | `11:10` | 2 | `DEST_DREG0` | Primary dest bank (`0`=r0..15, `1`=dep UV `T0..15`, `2`=oC0..3/oDepth, `3`=r12..15 (`idx+0xC`) / `idx=15` null) |
| | `9:6` | 4 | `DEST_DINDEX0` | Primary dest index `0..15` |
| | `5:4` | 2 | `DEST_DREG1` | Secondary dest bank (`2` = `0x20` = **disabled/unused**) |
| | `3:0` | 4 | `DEST_DINDEX1` | Secondary dest index `0..15` (`0` when unused) |

### 3.2 Native 5-Bit ALU Opcode Table (`w3[20:16]`) **[Code + Emulated]**
Verified across `d3dm_via.dll` (CE5), `s3ginv.asm` (VX855 XP), AND `s3ginvA.asm` (VX900 XP):

| `OP` | Mnemonic | Operation | Example Words (`oC0`, operands `c0, c1, c2`) | Notes |
|---:|---|---|---|---|
| `0x00` | `MAD` | `A * B + C` (also `ADD` `B=1.0`, `SUB` `B=1.0, C=-s1`, `MUL` `C=0.0`) | `MAD`: `00820530 30081053 00F08005 00000820`<br>`ADD`: `00810530 30140924 00F08005 00000820`<br>`MUL`: `0140B6D0 30081053 00F08005 00000820` | Universal |
| `0x02` | `DP3` | `Ax*Bx + Ay*By + Az*Bz` | `01C00530 50081055 00F08005 00020820` | Preserve `.xyz0` (`0x055`) swizzle |
| `0x03` | `DP4` | `Ax*Bx + Ay*By + Az*Bz + Aw*Bw` | `01C00530 30081053 00F08005 00030820` | Universal |
| `0x04` | `EXP` | `2^A` | — | Universal |
| `0x05` | `LOG` | `log2(A)` | — | Universal |
| `0x06` | `RCP` | `1 / A` | `01C00530 B01C0053 00F080B6 00060820` | Scalar source replicated |
| `0x07` | `RSQ` | `1 / sqrt(A)` | `01C00530 B01C0053 00F080B6 00070820` | Scalar source replicated |
| `0x09` | `CMP` | `(A >= 0) ? B : C` | `00820530 30081053 00F08005 00090820` | Also used for `ABS`, `SGE`, `SLT` |
| `0x0A` | `CND` | `(A > 0.5) ? B : C` | — | PS 1.x (`s3ginv:0xec39d`) |
| `0x0B` | `MAX` | `max(A, B)` | `01C00530 30081053 00F08005 000B0820` | Universal |
| `0x0C` | `MIN` | `min(A, B)` | `01C00530 30081053 00F08005 000C0820` | Universal |
| `0x0D` | `MOV` | `A` | `01C00530 301C0053 00F08005 000D0820` | Universal |
| `0x0E` | `FRC` | `frac(A)` | — | Universal |
| `0x0F` | `SINCOS` | Final trig step of `SINCOS` macro | — | `s3ginv:0xf5465` |
| `0x10` | `MAD_FFP` | FFP/clamped `MAD` | — | Present in `s3ginv` and `s3ginvA:0xf5811` (`0x10002<<4`) |
| `0x11` | `LRP` | `C * A + (1 - C) * B` (**D3D `(s0,s1,s2)` → native `(C,A,B)`!**) | `00800530 30082053 00F08105 00110820` | Confirmed in CE5 `10036A4B`, VX855 `s3ginv`, AND VX900 `s3ginvA:0xf59c2` (`0x11002<<4`) |

### 3.3 Source Banks, Swizzles & All 9 Source Modifiers **[PDB + Code + Proven-Blob]**
- **Source banks (`SRC*_REG`, 3 bits):** `0` = temp/TAU result (`r0..15`), `1` = color (`v0` diffuse, `v1` specular), `2` = constant (`c0..15` at `0x00..0x0F`, internal at `0x10..0x16`, `c16..31` at `0x20..0x2F`), `3` = interpolated texcoord (`t0..t7`), `5` = inline constant (`0.0`/`1.0` via swizzle), `7` = null/unused.
- **Swizzle (12 bits = 4 × 3-bit channels `X[11:9] Y[8:6] Z[5:3] W[2:0]`):** `0`=.x, `1`=.y, `2`=.z, `3`=.w, **`4`=`1.0`**, **`5`=`0.0`**. Common: `.xyzw`=`0x053`, `.xxxx`=`0x000`, `.yyyy`=`0x249`, `.zzzz`=`0x492`, `.wwww`=`0x6DB`, `.1111`=`0x924`, `.0000`=`0xB6D`.
- **Source modifiers (`SRC*_MOD`, 4 bits, `stmPPS_GetALUSrcMod_MSFFPS`, `1002BA49`):**

| Modifier | Nibble | Modifier | Nibble | Modifier | Nibble |
|---|---:|---|---:|---|---:|
| `x` | **`0`** | `x - 0.5` | **`1`** | `2x` | **`4`** |
| `-x` | **`8`** | `-(x - 0.5)` | **`9`** | `-2x` | **`C`** |
| `1 - x` | **`2`** | `2x - 1` (`bx2`) | **`5`** | `-(2x - 1)` | **`D`** |

### 3.4 32-Bit TAU Layout (`INVPS_TINST`, PDB Type `1C9A`, Uploaded to `0x21030000`) **[PDB + Code]**

| Bits | Width | PDB Field | Meaning |
| :--- | :--- | :--- | :--- |
| `31` | 1 | `MISC_DFIRE` | Destination fire / unused-dst flag (`0x80000000`) |
| `30` | 1 | `MISC_DEBUG` | `0` |
| `29` | 1 | `MISC_PVALID` | **Always set to `1` (`0x20000000`)** — 100% of TAU words in VX900 `s3ginvA.dll` & `s3gIGPglA.dll` set bit 29 |
| `28` | 1 | `MISC_SFIRE` | Source coordinate last-read / fire flag (`0x10000000`, turns `0x2...` into `0x3...`) |
| `27:24` | 4 | `MISC_TSTAGE` | Sampler / texture stage index `0..15` |
| **`23:21`** | **3** | **`OP`** | **3-bit TAU opcode:** **`0`** = `TEXLD`, **`1`** = `TEXLDB` (bias), **`2`** = `TEXKILL`, **`3`** = `TEXLDP` (projected) |
| **`20`** | **1** | **`DEST_DREG`** | **Destination register class:** **`1`** for `TEXLD`/`TEXLDB`/`TEXLDP` (gives nibble `1, 3, 7`), **`0`** for `TEXKILL` (no dest → nibble `4`) |
| `19:16` | 4 | `DEST_DINDEX` | Destination temp register `r0..r15` |
| `15:12` | 4 | `SRC0_S0INDEX` | Coordinate source register (`t0..t7` or ALU-written `T#`) |
| `11:4` | 8 | `SRC0_S0SEL_R/G/B/A` | 4×2-bit coordinate swizzle (`X[11:10] Y[9:8] Z[7:6] W[5:4]`; **`0x1B`** = `.xyzw`) |
| `3:0` | 4 | `SRC1_S1INDEX` | Sampler index `0..15` (matches `MISC_TSTAGE`; `1` for `TEXKILL`) |

*Verified TAU examples:* `texld`=`301001B0`, `texldb`=`303001B0`, `texldp`=`307001B0`, `texld s15`=`3F1001BF`, `texkill`=`204001B1`.

---

## 4. Limits & Header Registers (`01/90`–`01/9B`)

### 4.1 Software Append Ceilings & Register Capacities **[PDB + Code + Emulated]**
- **ALU instructions:** Software append ceiling **96 (`0x60`)** (`INVPS_AddAInst`, `s3ginv:0xdbc98`, `s3ginvA:0xdfb48`; `01/92[8:0]`). *(Driver policy field `dwHW_MAX_PS_INST = 128`, but compiler rejects append #97.)*
- **TAU instructions:** Software append ceiling **32 (`0x20`)** (`INVPS_AddTInst`, `s3ginv:0xdbd48`, `s3ginvA:0xdfbf8`; `01/92[21:16]`).
- **Temporaries:** **16 hardware regs (`r0..r15`)** (`dwHW_MAX_PS_TMPREG = 16`, `MaxTmp = 12`, `MaxIR = 4`, `IR0Idx = 12`).
- **Constants (`0x22030000 + 4*n`):** 32 PS 2.0 user constants mapped non-contiguously: `c0..c15` → slots `0x00..0x0F` (`0x22030000..0x2203003C`), `c16..c31` → slots `0x20..0x2F` (`0x22030080..0x220300BC`); internal/FFP constants in `0x10..0x16` and `0x30..0x36` (`dwHW_MAX_PS_CONS = 46`).

### 4.2 Header Registers `01/90`–`01/9B` (`CHIPIMAGE_INV_TYPE01`, PDB Type `1B96`) **[PDB + Code]**

| Reg | Bits | PDB Field / Meaning |
| :--- | :--- | :--- |
| **`01/90`** | `14:0` | `PST0ALUInput..PSTEALUInput`: bit `k`=1 if ALU reads bank 3 (`t_k`) |
| | `16:15` | `PSConfig` (H5/HCM/HD finalizer `stmUpdateConfig` `1002EECE` & `s3ginv:0xddc20`):<br>• **`11b` (`0x18000`)**: ≤4 input/tex span AND ≤3 temp span<br>• **`10b` (`0x10000`)**: ≤5 input/tex span AND ≤4 temp span<br>• **`01b` (`0x08000`)**: ≤8 input/tex span AND ≤6 temp span<br>• **`00b` (`0x00000`)**: larger (up to 16T / 10I) *(HC/HC3 uses bit 16 only: `1`=8T/5I, `0`=16T/10I)* |
| | `17` | `PSDBConstReg` (`0`) |
| | `18` | `PSFireALU` (`0x40000`): `0` = start in TAU, `1` = start in ALU |
| | `23:19` | `19`: `PSLocationReg`, `20`: `PSDependTXKILL`, `21`: `PSDependTAU`, `22`: `PSSWDependTAU`, `23`: `PSDetectALUOut` |
| **`01/91`** | `15:0` / `23` | `PST0TAUInput..PST15TAUInput` (TAU `SRC0_S0INDEX` read mask) / `PSTFALUInput` (relocated ALU input bit 15) |
| **`01/92`** | `21:16` / `8:0` | `TAUInstruLength` (`0..32`) / `ALUInstruLength` (`0..96`) |
| **`01/93`–`94`** | `23:0` / `7:0` | `TAU2ALU23` (TAU `0..23`) / `TAU2ALU31` (TAU `24..31`) |
| **`01/95`–`9A`** | `23:0` / `7:0` | `ALU2TAU` bitmaps (`95`=ALU `0..23`, ..., `9A[7:0]`=`120..127`; `9A[23:8]` = partial-write TAU-result mask) |
| **`01/9B`** | `23:0` | Software shader handle (`0x9B000000` in FFP uploader; `-1`=`0x9BFFFFFF`, `-2`=`0x9BFFFFFE` in FFP cache). Does **not** need to change on every upload. |

---

## 5. Three-Stage Bump Environment Map (3DMark 2001 Style)

**Setup:** Stage 0 = `MODULATE` (base × diffuse), Stage 1 = `BUMPENVMAP` (`0x16`) or `BUMPENVMAPLUMINANCE` (`0x17`), Stage 2 = `MODULATE` (envmap × current).

### 5.1 Critical Matrix Ordering Note **[Code + Emulated]**
The D3D perturbation equation is:
$$u' = u + du \cdot M_{00} + dv \cdot M_{10}, \qquad v' = v + du \cdot M_{01} + dv \cdot M_{11}$$
- **XP `s3ginv.asm:0xcce6a`** uploads `c17` (`0x22030044`) in D3D enum order **`(M00, M01, M10, M11)`** → ALU must swizzle **`.xy`** (`0x06D`) for `du` and **`.zw`** (`0x4ED`) for `dv`.
- **CE5 `d3dm_via.dll:10023848`** uploads `c12` (`0x22030030`) in transposed order **`(M00, M10, M01, M11)`** → ALU swizzles **`.xz`** (`0x092`) for `du` and **`.yw`** (`0x2DB`) for `dv`.
- **Match your constant upload order to your ALU swizzle** so asymmetric bump matrices are not transposed!

### 5.2 Compact Universal VX800 + VX855 + VX900 Shader (4 ALU + 3 TAU, `c17 = (M00, M01, M10, M11)`) **[Code + Proven-Blob]**
- **Header (`01/90`–`01/95`):** `90018004 91000007 92030004 93000006 94000000 95000004`
- **TAU (`0x21030000`):** `301001B0` (`r0←s0(t0)`), `311111B1` (`r1←s1(t1)`), `321221B2` (`r2←s2(T2)`)
- **ALU (`0x20030000`):**
  1. `0140B6D0 30040053 00F20005 00001C20` — `MAD_sat r12.xyzw, r0_last.xyzw, v0.xyzw, 0.0`
  2. `02C206D0 D009106D 00300102 00000C60` — `MAD r13.xy, r1.xx, c17.xy (M00,M01), t2_last.xy`
  3. `020D06D0 D00914ED 00320126 000004A0` — `MAD T2.xy, r1_last.yy, c17.zw (M10,M11), r13_last.xy` *(→ `01/95` bit 2 → TAU 2 → `01/93` bit 2)*
  4. `0140B6D0 3020C053 00F20205 00001820` — `MAD_sat oC0.xyzw, r2_last.xyzw, r12_last.xyzw, 0.0`
- **To share Stage 0's coordinate set (`t0` instead of `t2`):** Change ALU 1 `w0` from `02C206D0` → **`02C006D0`** and `01/90` from `90018004` → **`90018001`** (or route slot 2 → A via `FE/01 = 01212521`).

### 5.3 Full Emulated CE5 Vendor Composer Outputs (`c12 = (M00, M10, M01, M11)` at `22030030`) **[Emulated]**
*(Alpha ops: `SELECTARG1 texture` on all 3 stages; luminance `c36` = `(scale, offset, 0, 0)` at `22030090`.)*

- **BUMPENVMAP, 3 sets A/B/C** (`01/90..95 = 90008004 9100000B 92030008 93000007 94000000 95000012`, `TAU = 301001B0 311111B1 321231B2`):
  ```text
  0140B6D0 50040055 00700005 000010E0
  01C00530 B01C0053 008200B6 000D00E0
  02C20530 0008C092 00300100 00000120
  000406C0 9008C2DB 00320124 00000120
  01C00530 C01C0053 00F20406 000D04E0
  0140B6D0 50003055 00700205 000010E0
  01C00530 B01C0053 008202B6 000D00E0
  01C00530 301C0053 00F20305 000D0820
  ```
- **BUMPENVMAP, A/B/A (reuse base set):** `FE/00 = 00000020`, `FE/01 = 01212521`, `01/90 = 90008001`, `01/91 = 91000007`, `TAU[2] = 321221B2`, `ALU[2] w0 = 02C00530`, `ALU[4] w3 = 000D04A0`.
- **BUMPENVMAPLUMINANCE (A/B/C):** `01/90..95 = 90008004 9100000B 9203000A 93000007 94000000 95000022` (10 ALU ops; adds luminance `MAD_sat` using `c36` at `22030090` and multiplies envmap by luminance before modulating with Stage 0).

---

## 6. Coordinate Wrap (`D3DRS_WRAP0`–`D3DRS_WRAP7`)

**Yes — per-set U/V cylindrical wrap correction exists in `FE/0B` (A–D) and `FE/0C` (E–H) under `0xFE020000`.** **[PDB + Code + Emulated]**
- **PDB:** `TexCrdAWrapCorrecS/T` .. `TexCrdHWrapCorrecS/T` in `CHIPIMAGE_INV_TYPE02_FE`.
- **Code:** `s3ginv:0xcc000..0xcc18d`, `s3ginvA:0xcfc70..0xcfe00`, `d3dm_via:1001ACA4` (`STM_Wrap_INV`).
- **Encoding:** For set `i = 0..7`, `reg = (i < 4) ? 0x0B : 0x0C`, `shift = 2 + 4*(i & 3)`, value = `((wrap & 1) << 1) | ((wrap >> 1) & 1)` (bit `shift+1` = U/S, bit `shift` = V/T). R/Q wrap flags are ignored.
- **Errata:** Suppressed (`0`) when `D3DRS_FILLMODE` is `POINT` (`1`) or `WIREFRAME` (`2`).
- **Examples:** `WRAP0 U|V = 0B00000C`, `WRAP2 U|V = 0B000C00`, `WRAP7 U|V = 0C00C000`, all A–H U|V = `0B00CCCC 0C00CCCC`.

---

## 7. Fog in the Pixel Program (`01/70` Bit 7 `FogSrc`)

### Neither XP (VX855/VX900 D3D9 & OpenGL) Nor CE5 Uses Pixel-Shader Fog for Table Fog **[PDB + Code]**
- **PDB** confirms `01/70` fields: `[2:0] FogMode`, `[3] FogEq`, `[4] FlogZWSelect`, `[5] FogSpecularA`, `[6] FogFactorSelect`, `[7] FogSrc`.
- Auditing **all four XP binaries** (`s3ginv.dll`, `s3ginvA.dll`, `s3gIGPgl.dll`, `s3gIGPglA.dll`) plus CE5 `d3dm_via.dll` proves **`01/70` bit 7 (`FogSrc`) is NEVER set anywhere**, and no fog ALU instructions or fog constants are ever emitted to `0x20030000`/`0x22030000`.
- **All per-pixel table fog (linear, EXP, EXP2) runs in the fixed hardware fog unit (`01/00`, `01/70`–`01/78`)** after the pixel shader outputs `oC0`:

*(Helper `ftrunc(f, n)` at `s3ginv:0xd7ab0` = `(f & 0x7fffffff) >> (23 - n)`: unsigned truncated IEEE-754 float, 8-bit exp + `n`-bit mantissa.)*

| Reg | `s3ginv.asm` Handler | Bit Layout |
| :--- | :--- | :--- |
| **`01/00`** | `0xd4400`–`0xd449f` | `bits[11:8]` = `0xF` (`0x00000F00`) when `D3DRS_FOGENABLE != 0`, else `0` |
| **`01/70`** | `0xd3dd0`, `0xd3ee8`, `0xd919b` | `bits[2:0]`: `0`=NONE/vertex, `2`=LINEAR, `4`=EXP, `5`=EXP2 • `bit 4` (`0x10`): `1`=Z-fog, `0`=W-fog • `bit 5` (`0x20`): `1`=no vertex specular/fog |
| **`01/71`** | `0xd3be0`–`0xd3ce8` | `bits[22:12]` = G (11-bit fixed `0xd79f0(g/255, 10)`), `bits[10:0]` = B |
| **`01/72`** | `0xd3be0`–`0xd3ce8` | `bits[10:0]` = R (11-bit fixed) |
| **`01/73`** | `0xd3ea0`–`0xd413e` | `bits[23:0]` = `ftrunc(fog_start, 7)` (15-bit float: 8e+7m) |
| **`01/75`** | `0xd4039`–`0xd4066` | `bits[3:0]` = `ftrunc(1/(end - start), 4) & 0xF` (4-bit mantissa) |
| **`01/76`** | `0xd4039`–`0xd4066` | `bits[7:0]` = `ftrunc(1/(end - start), 4) >> 4` (8-bit exponent) |
| **`01/77`** | `0xd3ea0`–`0xd413e` | `bits[23:0]` = `ftrunc(fog_end, 7)` (15-bit float: 8e+7m) |
| **`01/78`** | `0xd3cf0`–`0xd3dc5` | `bits[20:8]` = `ftrunc(fog_density, 5) << 8` (13-bit float: 8e+5m) |

*Example (linear W-fog, `start=10.0f`, `end=100.0f`, color `0x00808080`, `density=0.05f`):*
`01/00 |= 0x00000F00`, `01/70 = 0x70000002`, `01/71 = 0x71201201`, `01/72 = 0x72000201`, `01/73 = 0x73004120`, `01/75 = 0x75000006`, `01/76 = 0x76000078`, `01/77 = 0x770042C8`, `01/78 = 0x780F5300`.

---

## 8. Cross-Driver Validation Summary (WinCE + VX855 XP + VX900 XP) **[Proven-Blob]**

Every bit in §3 was round-trip verified (`res = 0x0`) against real binary shader blobs from three independent drivers:
- **WinCE shared H6/H5S2 multi-blend (`0x100088B4`, VX800/855/900):**
  - `00802490 B8080000 00F0006D 00000C20` → `MAD r12(3:0).xyzw, -r0.wwww, c0.xxxx, c0.yyyy` (`1 - alpha*src.a`)
  - `0140B6D0 3000C053 00F20105 00000C20` → `MAD r12(3:0).xyzw, r1.xyzw_last, r12.xyzw, 0.0` (`dst*(1 - alpha*src.a)`)
  - `020C0530 30080000 00F20005 00000820` → `MAD oC0.xyzw, r0.xyzw_last, c0.xxxx, r12.xyzw_last` (`src*alpha + dst*(1 - alpha*src.a)`)
- **VX900 XP (`s3ginvA.dll` & `s3gIGPglA.dll`, `DEV_7122`):** Confirmed identical `01/90`–`01/9B`, 96/32 limits, 16-unit addressing, `FE/08`–`0C`, hardware fog, `0x11` native `LRP` (`s3ginvA:0xf59c2`), and 4-DWORD `0x31030000` VS emitter (`0xcb980`), while confirming **bit 29 (`MISC_PVALID`) is always `1`** on 100% of VX900 TAU words.

---

## 9. Ready-to-Use C Bit-Packers & Emission Checklist

```c
/* Swizzle channels: 0=X, 1=Y, 2=Z, 3=W, 4=1.0, 5=0.0 */
#define C9_SWIZ(x, y, z, w) (((x) << 9) | ((y) << 6) | ((z) << 3) | (w))
#define C9_SWIZ_XYZW 0x053
#define C9_SWIZ_1111 0x924
#define C9_SWIZ_0000 0xB6D

/* Source banks: 0=temp/TAU(r0..15), 1=color(v0..1), 2=const(c0..63), 3=texcoord(t0..7), 5=imm(0/1), 7=null */
/* Source mods:  0=x, 8=-x, 1=x-0.5, 9=-(x-0.5), 5=2x-1, D=-(2x-1), 2=1-x, 4=2x, C=-2x */
/* Dest banks:   0=r0..15, 1=dep_uv(T0..15), 2=oC0..3/4=oDepth, 3=r12..15(idx+12)/15=null */
/* Opcodes:      00=MAD, 02=DP3, 03=DP4, 04=EXP, 05=LOG, 06=RCP, 07=RSQ, 09=CMP,
                 0A=CND, 0B=MAX, 0C=MIN, 0D=MOV, 0E=FRC, 0F=SINCOS, 11=LRP(C,A,B) */
static inline void c9_pack_alu(
    uint32_t out[4],
    uint32_t op, uint32_t d0_type, uint32_t d0_idx, uint32_t wmask,
    uint32_t a_type, uint32_t a_idx, uint32_t a_swiz, uint32_t a_mod, uint32_t a_fire,
    uint32_t b_type, uint32_t b_idx, uint32_t b_swiz, uint32_t b_mod, uint32_t b_fire,
    uint32_t c_type, uint32_t c_idx, uint32_t c_swiz, uint32_t c_mod, uint32_t c_fire,
    uint32_t dshift, uint32_t sat, uint32_t coissue)
{
    out[0] = ((b_mod & 0xF) << 28) | ((c_fire & 1) << 25) | ((c_type & 7) << 22)
           | ((c_idx & 0x3F) << 16) | ((c_swiz & 0xFFF) << 4) | (c_mod & 0xF);
    out[1] = ((a_swiz & 0xF) << 28) | ((a_mod & 0xF) << 24) | ((b_fire & 1) << 21)
           | ((b_type & 7) << 18) | ((b_idx & 0x3F) << 12) | (b_swiz & 0xFFF);
    out[2] = ((wmask & 0xF) << 20) | ((a_fire & 1) << 17) | ((a_type & 7) << 14)
           | ((a_idx & 0x3F) << 8) | ((a_swiz >> 4) & 0xFF);
    out[3] = ((coissue & 1) << 26) | ((op & 0x1F) << 16) | ((dshift & 7) << 13)
           | ((sat & 1) << 12) | ((d0_type & 3) << 10) | ((d0_idx & 0xF) << 6) | 0x20;
}

/* TAU op (3-bit): 0=TEXLD, 1=TEXLDB, 2=TEXKILL, 3=TEXLDP; dreg=1 for fetches, 0 for TEXKILL. */
static inline uint32_t c9_pack_tau(
    uint32_t sampler, uint32_t op3, uint32_t dreg, uint32_t dst_idx,
    uint32_t coord_idx, uint32_t coord_swiz, uint32_t sfire)
{
    return (1u << 29) | ((sfire & 1) << 28) | ((sampler & 0xF) << 24)
         | ((op3 & 7) << 21) | ((dreg & 1) << 20) | ((dst_idx & 0xF) << 16)
         | ((coord_idx & 0xF) << 12) | ((coord_swiz & 0xFF) << 4) | (sampler & 0xF);
}

/* FE/01..FE/03 slot byte: vertex_set in 0..7 (A..H), dim in 1..4 */
static inline uint8_t c9_fe_slot_byte(uint32_t vertex_set, uint32_t dim) {
    return (uint8_t)(0x20 | ((vertex_set & 7) << 2) | ((dim - 1) & 3));
}
```

### Emission Checklist (Per Draw / Program Change)
1. **Type-04 (`0x00040000`):** `04/00` (DWORD count), `04/01`–`04/10` (attribute IDs), **`04/25`–`04/26`** (vertex input masks for sets 0–7), **`04/28`–`04/29`** (interpolator masks for active slots 0–7).
2. **Type-02 FE (`0xFE020000`):** `FE/00[7:4]` (active slot count `0..8`), `FE/01`–`FE/03` (3 slot bytes/reg), **`FE/08`–`FE/0A`** (`NumTexinVB` + A–H dim−1), and `FE/0B`–`FE/0C` (`(U<<1)|V` wrap, forced `0` in POINT/WIREFRAME).
3. **Texture Units (`u = 0..15`):** Attributes `(u<<24)|0x00020000`, samplers `(u<<24)|0x20020000`, mip blocks `0x10030000 + 8*u`.
4. **Constants (`0x22030000 + 4*n`):** 4 floats/slot (`c0..15` at `0x00..0x0F`, internal/bump at `0x10..0x16`, `c16..31` at `0x20..0x2F`).
5. **PS Header (`01/90`–`01/9B`):** `01/90` (`PSConfig[16:15]` | `PSFireALU[18]` | ALU bank-3 mask `[14:0]`), `01/91` (TAU coord mask `[15:0]` | ALU bit 15 `[23]`), `01/92` (`tau_cnt<<16 | alu_cnt`), `01/93`–`94` (`TAU2ALU`), `01/95`–`9A` (`ALU2TAU`), `01/9B` (`0x9B000000`).
6. **Program Upload:** 16-byte align (`0xCC000000`), emit `0xFE03043C`, `alu_cnt*4`, `0x20030000`, `0xCC000000`, ALU words; then `0xFE03043C`, `tau_cnt`, `0x21030000`, `0xCC000000`, TAU words.
7. **Table Fog (`0x00010000`):** Program `01/00[11:8]`, `01/70`–`01/78` directly; leave `01/70[7]` (`FogSrc`) = `0`.
