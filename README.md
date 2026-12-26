# VIA Chrome9 display driver for Windows 98 (VX800 / VX855 / VX900 / CN896)

A Windows 98 display driver for the VIA VX800, VX855, VX900 and CN896 integrated graphics: accelerated 2D, DirectDraw, Direct3D and OpenGL from one set of files. VIA never shipped a Windows 9x driver for the VX chips.

Current release: **0.953**. New since 0.900: the CN896 / VN896 / P4M900 and laptops with it, vertex shaders on by default, a settings panel in Control Panel, antialiasing on the VX chips, and faster 3D: a heavy city scene takes 24% less time a frame on the VX855 and 16% less on the VX900 (see [Benchmarks](#benchmarks)).

**Download:** the driver and its source are on the [releases page](https://github.com/360alaska/via-chrome9-win9/releases), with the full list of changes.

![3DMark 2001 SE: release 0.900 against 0.800 on the VX800, VX855 and VX900](release-0900.png)

**Support the project:** if this driver is useful to you, you can [donate through PayPal](https://www.paypal.com/donate/?hosted_button_id=45HAEA4K4KTXU).

## Supported hardware

| Chipset | Graphics | PCI ID | What works |
|---|---|---|---|
| VX800 / VX820 | Chrome9 HC3 | 1106:1122 | 2D, DirectDraw, Direct3D, OpenGL, video overlay |
| VX855 / VX875 | Chrome9 HCM | 1106:5122 | 2D, DirectDraw, Direct3D, OpenGL, video overlay |
| VX900 | Chrome9 HD | 1106:7122 | 2D, DirectDraw, Direct3D, OpenGL, video overlay |
| CN896 / VN896 / P4M900 | Chrome9 HC | 1106:3371 | 2D, DirectDraw, Direct3D, OpenGL; a laptop's own panel. No antialiasing yet. Tested on a Dell Wyse Xn0L |

**VX900 boards need a boot fix first.** Stock Windows 98 freezes at its start-up logo on the VX900, before any display driver loads. The fix is a patched `VDD.VXD`, published separately: [vx900-win9x-bootfix](https://github.com/360alaska/vx900-win9x-bootfix). Apply it, confirm the desktop comes up on the standard VGA driver, then install this driver.

## Where these chips sit in VIA's line-up

![VIA integrated graphics lineage: the UniChrome and Chrome9 families, showing which chips have a Windows 98 driver from VIA and which this driver covers](chip-lineage.png)

VIA's integrated graphics come in two families. This driver covers the whole newer one. The CN896 is half blue and half green: VIA's own Windows 98 driver and this one both support it.

**UniChrome family** (DirectX 7 class, older 2D engine), oldest first:

1. UniChrome: CLE266, KM400, KN400
2. UniChrome Pro: CN700, P4M800 Pro, K8M800
3. UniChrome Pro II: CX700, VX700

**Chrome9 family** (DirectX 9 class, vertex processing in hardware), oldest first:

1. Chrome9 HC: CN896, P4M900. A cousin of the chips below: the same 3D core, but an older 2D engine with a different register layout. **Supported** since 0.953; VIA has a Windows 98 driver for it too.
2. Chrome9 HC3: VX800, VX820. **Supported.**
3. Chrome9 HCM: VX855, VX875. **Supported.**
4. Chrome9 HD: VX900. **Supported**, with the boot fix above. The driver was tested on a Gigabyte M7V90PI board; the boot fix on that board and on an HP t510.

The last three are close relatives: they share the newer 2D engine and the same display core, which is why one set of driver files serves all three; the CN896 has its own 2D code in the same files. As platforms, the CN896 followed the UniChrome Pro boards and the VX800 followed the CX700 and VX700.

**How the chips compare.** The upper rows come from published specifications, and several are unverified; the lower rows are measured results. The memory figures are theoretical peaks, shared with the processor.

| | CX700 | CN896 | VX800 | VX855 | VX900 |
|---|---|---|---|---|---|
| Graphics core | UniChrome Pro II | Chrome9 HC | Chrome9 HC3 | Chrome9 HCM | Chrome9 HD |
| 3D class | DirectX 7, no hardware T&L | DirectX 9, shader model 2.0 | DirectX 9, shader model 2.0 | DirectX 9, shader model 2.0 | DirectX 9, shader model 2.0 |
| Peak fill rate | about 200 Mpixels/s | about 500 | similar (not published; 250 MHz engine clock) | about 500 (not published) | similar (not published) |
| Shared memory, peak | DDR2-533, about 4.3 GB/s (unverified) | DDR2-667, about 5.3 GB/s | DDR2-667, about 5.3 GB/s | DDR2-800, about 6.4 GB/s | DDR3-1066, about 8.5 GB/s |
| Video decode | MPEG-2 | MPEG-2, partial H.264 | MPEG-2, MPEG-4, WMV9, VC-1 | H.264, VC-1, MPEG-2/4 | ChromotionHD 2.0 |
| 3DMark05, published results | needs DirectX 9 hardware | about 300 to 350 | none found | none found | about 700 to 760 |
| 3DMark06, published results | needs DirectX 9 hardware | about 100 to 125 | none found | none found | about 290 to 300 |
| 3DMark 2001 SE, Windows 98, this driver (0.900) | not supported | not supported in 0.900 | 818 | 980 | 2081 |
| Quake II demo (OpenGL), Windows 98, this driver (build .608, before 0.800) | not supported | not supported in .608 | about 90% of the VX855 | 34 fps | 54 fps |
| **3D uplift over the chip before it** | baseline | **about +150%** (fill rate on paper) | not measured on the same test | **about +20%** (3DMark 2001 SE) | **about +112%** (3DMark 2001 SE, with a faster processor) |

The 3DMark and Quake II rows are measurements, not specifications, and the uplift row is worked out from them: each chip against the one in the column to its left. The 3DMark05 and 3DMark06 figures are typical stock results from the HWBOT database, run under Windows XP or later on different processors (the CN896 results mostly on much faster desktop processors than the VX900 ones). The 3DMark 2001 SE row is this driver's release 0.900 on three boards; the VX900 board has a 1.2 GHz Nano against the VX855 board's 1.0 GHz Eden, so part of that step is the processor. The Quake II row is the game's own demo on this driver, last run in mid-November 2026 on build .608, before releases 0.800 and 0.900.

What that means for Windows 98 games:

- **The big step is from UniChrome to any Chrome9 chip:** about 2.5 times the fill rate, plus hardware vertex processing.
- **The Chrome9 chips are the same class on paper but not the same speed.** Published 3DMark results put the VX900 at more than twice the CN896, and on this driver the VX855 scores about 1.2 times the VX800 in 3DMark 2001 SE and the VX900 board about 2.1 times the VX855 board.
- **The processor often matters more than the graphics chip.** A VIA Nano is roughly 1.5 to 2 times a C7 or Eden at the same clock, and games of this era lean heavily on the processor.

The specification rows are there to set expectations. This driver's own measured figures are in the Benchmarks section.

**Other chips.** The UniChrome chips (CLE266, CN700, K8M800, CX700, VX700 and their relatives) are not supported: they have another 3D engine, and VIA's own Windows 98 driver covers them.

## What it does

- **2D (GDI):** engine fills, screen copies, pattern and hatch fills, lines, text, 1-bit and colour bitmap blits, ROP blits that read the screen, with solid, dithered and bitmap brushes. Anything the engine cannot draw exactly goes to Windows' own DIB engine, so the picture is always the one Windows would have drawn.
- **DirectDraw:** hardware blits, stretches (by the 3D engine), colour keys, page flipping through the 3D command ring with or without vertical sync, and a video overlay with scaling. The low-resolution modes older games use (320x200, 320x240, 400x300, 512x384, 640x400 at 8, 16 and 32 bits) are shown enlarged on the BIOS's own modes, so the monitor always sees a standard mode.
- **Direct3D:** DirectX 7 and DirectX 8 driver interfaces (textures, four texture stages, blending, fog, depth and stencil, bump mapping), pixel shaders 1.0 to 1.3 on the chip's own shader hardware, vertex shaders 1.1 run by the driver, and the driver's own transform and lighting (SSE, kernels scheduled for the C7 and Nano, point, spot and specular lights) for programs that ask for hardware T&L. The texture settings of DirectX 5 and older programs are honoured, and the 3D engine clips triangles that cross the screen edge (a guard band), so the processor does not.
- **OpenGL:** an installable client driver built on Mesa 7.0.4 (OpenGL 2.0), with the chip's 3D engine doing the drawing and Mesa's software path covering what the chip cannot.
- **Display modes:** 8, 16 and 32 bits per pixel; the driver sets its own mode timings and reads the monitor's EDID.
- **Laptop panels:** a panel on the chip's second display unit gets the pointer, page flips and vertical sync (reported working on a Samsung NC20). On the CN896 small pictures can be stretched over the panel.
- **Antialiasing:** 2 or 4 samples on the VX800, VX855 and VX900, for programs that ask for it. Off until it is turned on in the settings panel.
- **Settings panel:** "Chrome9 Display Settings" in Control Panel.

## Requirements

- Windows 98 (Second Edition recommended).
- **DirectX 7 or later.** Tested with DirectX 9.0c. On DirectX 6.1 the desktop and 2D acceleration work, but DirectDraw and Direct3D are not hardware accelerated and OpenGL falls back to Microsoft's software renderer.
- A VX900 board needs the boot fix described under Supported hardware.
- More than 512 MB of memory needs the usual Windows 98 precautions (a memory limit in `SYSTEM.INI` or HimemX); that is Windows, not this driver.

## Installing

1. Unzip the driver files into one folder: `CHROME9.INF`, `CHROME9.DRV`, `CHROME9.VXD`, `VXDDRAW.DLL`, `VXGL.DLL`, `CHROME9.CPL`.
2. In Device Manager, open the display adapter, choose **Update Driver**, then **Have Disk**, and point it at that folder.
3. Pick the entry for your chip and restart when asked.

To update an existing install, do the same with the new files. All six must come from the same release.

## Files

| File | What it is |
|---|---|
| `CHROME9.DRV` | The 16-bit display driver Windows loads |
| `CHROME9.VXD` | The virtual device: mode setting, the 2D engine, the 3D command path |
| `VXDDRAW.DLL` | DirectDraw and Direct3D |
| `VXGL.DLL` | OpenGL |
| `CHROME9.CPL` | "Chrome9 Display Settings" in Control Panel |
| `CHROME9.INF` | Installation script |

## Checking an install

Control Panel, "Chrome9 Display Settings", Information shows the chip, the driver's build, and whether DirectX and OpenGL use it. To report a fault, Troubleshooting, "Collect information" puts the facts into one text file on the desktop.

The test set below belongs to release **0.900** and its batch files stop at any other build. It is a separate download (`downloads/VIA_Chrome9_900_tools.zip`) and needs no games. Unpack it next to the driver files. Each batch file first checks that the installed driver is the build the tools belong to, then runs its tests in order and gathers their reports in a results folder (`tools\T900N`). Do not move the mouse while one runs.

- `QUICK.BAT` (at the top of the zip): about 50 minutes, with a percentage shown as it goes. The build check, the transform-and-lighting pictures, the 2D and DirectDraw checks, the low-resolution modes, OpenGL, the monitor's EDID and the profiles. VXRALLY asks three questions about what the screen showed.
- `tools\ALL.BAT`: about 70 minutes. The full picture grids, every HarborBench scene, the flip and engine-capture tests, and 3DMark 2001 SE if it is installed.

| Tool | What it checks |
|---|---|
| VXREG | The build that is loaded, the chip found, DirectX version, whether DirectDraw uses the hardware, the registry values the driver reads |
| VXTLP | The driver's transform and lighting: pictures compared pixel for pixel with Direct3D's own |
| VXCLIP, VXRHW | Clipping at the screen edges and the near plane; vertices with unusual rhw values |
| VXDX7 | Direct3D as DirectX 7 programs use it |
| VXGL | OpenGL scenes, with the engine against software |
| VX2GDI | 2D drawing against Windows' own, pixel for pixel |
| VXNOSYNC, VXREUSE | Page flips and their timing; Direct3D handles reused by many programs |
| VXLOWRES, VXRALLY | The low-resolution modes, and a game's menu shown by flips after 3D at other sizes |
| VX2EDID | What the driver read from the monitor at start, a DDC read on every bus, and which modes it offers |
| VXTIME | The driver's own mode timings on your monitor, one size and refresh rate at a time (`TIME.BAT`, run by hand) |
| VXD3DMON, VXHANG | Watchers: what a running game asks of the driver, and where a program that stops is stopped |
| VXCRASH | Programs that crash on purpose while full screen (`CRASH.BAT`, run by hand, never inside the other two) |

A report that ends in `PASSED: 0 wrong` is good. `STEPS.TXT` in the results folder names the last step started if one hangs.

`REGRESS.TXT` in the tools lists every change with the test that checks it. VX800, VX855 and VX900 owners: a results folder from your board is welcome.

## Settings

The driver needs none. "Chrome9 Display Settings" in Control Panel has the ones most people want: vsync, vertex shaders, OpenGL extensions up to a year, antialiasing (not on the CN896), sizes above 1024x768, the panel's stretch (CN896 laptops), and logs. Behind it are registry values under `HKEY_LOCAL_MACHINE\Software\VX85598`, among them:

- `NOEDIDHIGHRES`: for a monitor with no readable EDID, 1 offers the sizes above 1024x768 anyway.
- `VSYNCOFF`: 1 forces vertical sync off, for benchmarks that have no setting of their own.
- `GLCOMPAT`: a year. OpenGL then lists only the extensions that first shipped in that year or earlier, for old programs that break on a long extension list. 1 (or any value up to 1994) means 1999, the safe choice for old programs; 1995 to 2009 cut at that year; 0, 2010 or later, or no value lists every extension. Only the list changes: the extensions still work. To set it for one program only, put `SET GLCOMPAT=1999` (or another year) in a .BAT that starts it.
- `ACCEL_D3D_RINGKB`: the 3D command buffer's size in KB (default 1024).
- Logging, off by default: `ACCEL_DEBUG_LOG`, `ACCEL_D3D_LOG`, `VXGL_LOG`, `VXGL_FRAMELOG`, `VXGL_FTRACE`. With logging on, a draw the driver cannot do is drawn pink so it can be found.

`VXREG` lists what the loaded driver reads. Switches that earlier builds had for finished features are gone: those features are always on.

## Benchmarks

**Release 0.900 against 0.800**, on the same chips:

| | VX800 | VX855 | VX900 |
|---|---|---|---|
| 3DMark 2001 SE, default settings | 818 (+23%) | 980 (+25%) | 2081 (+14%) |
| Direct3D, hardware T&L, HarborBench (17 game scenes) | +10% | +10% | +4% |
| OpenGL, HarborBench (4 scenes) | +8% | +9% | +6% |

The HarborBench figures are the average speed-up in frame time over the scenes. Scenes that make many small draws gain the most: the draw-call tests run 1.7 to 7 times faster. A VX855 with a VIA Nano CPU scores 1141 in 3DMark 2001 SE.

HarborBench pursuit (a heavy city scene), hardware transform and lighting, milliseconds a frame (lower is better):

| Chip | .723 | 0.800 | 0.900 | 0.953 |
|---|---|---|---|---|
| VX800 | not measured | 211.9 | 198.7 | not measured |
| VX855 | 268.6 | 193.9 | 184.3 | 139.9 |
| VX900 | 125.3 | 95.6 | 89.5 | 75.5 |
| CN896 (Dell Wyse Xn0L) | not supported | not supported | not supported | 190.3 |

## Known limits

- No DirectX 9 driver interface and no pixel shader 2.0 yet: DirectX 9 programs run through the DirectX 8 interface.
- CN896: no antialiasing.
- OpenGL is slower than Direct3D on the same scene, and full-screen OpenGL presents by copy, not by page flip.
- Sizes above 1024x768 need a monitor whose EDID can be read at boot, or "Large sizes" in the settings panel (`NOEDIDHIGHRES`). Some cheap DVI-to-VGA adapters do not carry the EDID.
- A monitor on VGA that takes 1280x960 for 1600x900 (the two share one standard timing) shows it cut off; pick another size on such a monitor.

- DirectX 6.1 and earlier: no hardware DirectDraw or Direct3D (see Requirements).
- Blits from an 8-bit DIB section with a ROP are drawn by Windows, not the engine.
- The video overlay has not been tested at 256 colours on the VX800.
- A second monitor is not set up by the driver. On the desktop boards it mirrors the first display on its own; an independent second display (extended desktop) is not supported. A laptop's own panel is handled.
- VX900: Windows 98 needs the boot fix before it starts at all (see Supported hardware).

## Building from source

The source builds on Linux with Open Watcom:

```
python3 build.py --watcom <path to Open Watcom>
```

The driver files land in `driver/`, map files in `build/`. `python3 verification/verify.py` runs the compiled-code checks. `BUILDING.md` has the details.

## Documentation

In the `docs` folder of the source:

- `COOKBOOK.md`: "VX855 Win98: building every proven function from scratch". How every part of the driver works, the rules found on real hardware, and the approaches that failed.
- `VX900_SUPPLEMENT.md`: what differs on the VX900 (device and memory layout, 2D engine, command transport, 3D vertex input, overlay) and where each fact comes from.
- `Chrome9_HC3_HCM_HD_programming_research.md`: programming research across the VX800, VX855 and VX900, drawn from VIA's manuals, OpenChrome and analysis of VIA's Windows CE and XP drivers.
- `VX800_VX855_VX900_XP_comparison.md`: how VIA's XP drivers differ between the three chips, with Windows CE cross-checks.

## Licence and sources

See `LICENSE` for the licence terms and `SOURCES.md` for the references the driver was built from. The OpenGL part builds on Mesa 7.0.4, which carries its own licence in `gl/mesa/COPYING`.

## Donate

This driver is free. If you want to support the work: https://www.paypal.com/donate/?hosted_button_id=45HAEA4K4KTXU
