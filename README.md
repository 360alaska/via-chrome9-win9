# VIA Chrome9 display driver for Windows 98 (VX800 / VX855 / VX900)

A from-scratch Windows 98 display driver for the VIA VX800, VX855 and VX900 integrated graphics: accelerated 2D, DirectDraw, Direct3D and OpenGL from one set of files. VIA never shipped a Windows 9x driver for these chips.

Current release: **0.900** (the files report build .900): full test runs on a VX800, two VX855 and a VX900 board on 2026-12-08, 3DMark 2001 SE included (see [Checking an install](#checking-an-install)). Against 0.800: 3DMark 2001 SE +14% to +25%, Direct3D +4% to +10%, OpenGL +6% to +9% (see [Benchmarks](#benchmarks)).

**Download:** [`VIA_Chrome9_900.zip`](downloads/VIA_Chrome9_900.zip) (the driver) and [`VIA_Chrome9_900_tools.zip`](downloads/VIA_Chrome9_900_tools.zip) (optional test tools), also on the [releases page](https://github.com/360alaska/via-chrome9-win9/releases) with the source and the changes since 0.800.

![3DMark 2001 SE: release 0.900 against 0.800 on the VX800, VX855 and VX900](release-0900.png)

**Support the project:** if this driver is useful to you, you can [donate through PayPal](https://www.paypal.com/donate/?hosted_button_id=45HAEA4K4KTXU).

## Supported hardware

| Chipset | Graphics | PCI ID | What works |
|---|---|---|---|
| VX800 / VX820 | Chrome9 HC3 | 1106:1122 | 2D, DirectDraw, Direct3D, OpenGL, video overlay |
| VX855 / VX875 | Chrome9 HCM | 1106:5122 | 2D, DirectDraw, Direct3D, OpenGL, video overlay |
| VX900 | Chrome9 HD | 1106:7122 | 2D, DirectDraw, Direct3D, OpenGL, video overlay |

**VX900 boards need a boot fix first.** Stock Windows 98 freezes at its start-up logo on the VX900, before any display driver loads. The fix is a patched `VDD.VXD`, published separately: [vx900-win9x-bootfix](https://github.com/360alaska/vx900-win9x-bootfix). Apply it, confirm the desktop comes up on the standard VGA driver, then install this driver.

## Where these chips sit in VIA's line-up

![VIA integrated graphics lineage: the UniChrome and Chrome9 families, showing which chips have a Windows 98 driver from VIA and which this driver covers](chip-lineage.png)

VIA's integrated graphics come in two families. This driver covers three members of the newer one.

**UniChrome family** (DirectX 7 class, older 2D engine), oldest first:

1. UniChrome: CLE266, KM400, KN400
2. UniChrome Pro: CN700, P4M800 Pro, K8M800
3. UniChrome Pro II: CX700, VX700

**Chrome9 family** (DirectX 9 class, vertex processing in hardware), oldest first:

1. Chrome9 HC: CN896, P4M900. A cousin of the chips below: the same 3D core, but an older 2D engine with a different register layout.
2. Chrome9 HC3: VX800, VX820. **Supported.**
3. Chrome9 HCM: VX855, VX875. **Supported.**
4. Chrome9 HD: VX900. **Supported**, with the boot fix above. The driver was tested on a Gigabyte M7V90PI board; the boot fix on that board and on an HP t510.

The last three are close relatives: they share the newer 2D engine and the same display core, which is why one set of driver files serves all three. As platforms, the CN896 followed the UniChrome Pro boards and the VX800 followed the CX700 and VX700.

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
| WinTune Direct3D, Windows 98, 640x480 16-bit (old builds, before 0.800) | not tested | 90.9 (VIA's driver) | 233.9 (this driver) | 417 (this driver) | not tested |
| Quake II demo (OpenGL), Windows 98, this driver (build .608, before 0.800) | not supported | not supported | about 90% of the VX855 | 34 fps | 54 fps |
| **3D uplift over the chip before it** | baseline | **about +150%** (fill rate on paper) | **about +157%** (WinTune Direct3D) | **about +78%** (WinTune Direct3D) | **about +59%** (Quake II demo, with a faster processor) |

The 3DMark and WinTune rows are measurements, not specifications, and the uplift row is worked out from them: each chip against the one in the column to its left. The CN896-to-VX800 step compares VIA's driver with this one on different boards, so part of that gain is the driver, not the chip. The 3DMark figures are typical stock results from the HWBOT database, run under Windows XP or later on different processors (the CN896 results mostly on much faster desktop processors than the VX900 ones). The WinTune row is from the Benchmarks section below: three different boards, and VIA's driver on the CN896. **The WinTune and Quake II rows are old:** they were measured in mid-November 2026 on builds up to .608, before releases 0.800 and 0.900, and have not been run again since. For current figures on this driver, see the 3DMark 2001 SE results in [Benchmarks](#benchmarks). The Quake II row is the game's own demo on three boards with this driver; the VX900 board has a 1.2 GHz Nano against the VX855 board's 1.0 GHz Eden, so part of that step is the processor.

What that means for Windows 98 games:

- **The big step is from UniChrome to any Chrome9 chip:** about 2.5 times the fill rate, plus hardware vertex processing.
- **The Chrome9 chips are the same class on paper but not the same speed.** Published 3DMark results put the VX900 at more than twice the CN896, and on this driver the VX855 scores about 1.8 times the VX800 in WinTune's Direct3D and OpenGL tests, and the VX900 board runs the Quake II demo about 1.6 times as fast as the VX855 board.
- **The processor often matters more than the graphics chip.** A VIA Nano is roughly 1.5 to 2 times a C7 or Eden at the same clock, and games of this era lean heavily on the processor.

The specification rows are there to set expectations. This driver's own measured figures are in the Benchmarks section.

**Other chips.** The CN896 and P4M900 are not supported. A port would be possible, since the 3D core and most display registers carry over, but it needs a second 2D register layout, an older pixel-clock encoding and per-chip display FIFO values. VIA's own Windows 98 driver exists for that chip, and it is the one measured in the benchmarks.

## What it does

- **2D (GDI):** engine fills, screen copies, pattern and hatch fills, lines, text, 1-bit and colour bitmap blits, ROP blits that read the screen, with solid, dithered and bitmap brushes. Anything the engine cannot draw exactly goes to Windows' own DIB engine, so the picture is always the one Windows would have drawn.
- **DirectDraw:** hardware blits, stretches (by the 3D engine), colour keys, page flipping through the 3D command ring with or without vertical sync, and a video overlay with scaling. The low-resolution modes older games use (320x200, 320x240, 400x300, 512x384, 640x400 at 8, 16 and 32 bits) are shown enlarged on the BIOS's own modes, so the monitor always sees a standard mode.
- **Direct3D:** DirectX 7 and DirectX 8 driver interfaces (textures, four texture stages, blending, fog, depth and stencil, bump mapping), pixel shaders 1.0 to 1.3 on the chip's own shader hardware, vertex shaders 1.1 run by the driver (off at boot; `VXREG VS ON` turns them on), and the driver's own transform and lighting (SSE, kernels scheduled for the C7 and Nano, point, spot and specular lights) for programs that ask for hardware T&L. The texture settings of DirectX 5 and older programs are honoured, and the 3D engine clips triangles that cross the screen edge (a guard band), so the processor does not.
- **OpenGL:** an installable client driver built on Mesa 7.0.4 (OpenGL 2.0), with the chip's 3D engine doing the drawing and Mesa's software path covering what the chip cannot.
- **Display modes:** 8, 16 and 32 bits per pixel; the driver sets its own mode timings and reads the monitor's EDID.
- **Laptop panels:** a panel on the chip's second display unit gets the pointer, page flips and vertical sync (reported working on a Samsung NC20).

## Requirements

- Windows 98 (Second Edition recommended).
- **DirectX 7 or later.** Tested with DirectX 9.0c. On DirectX 6.1 the desktop and 2D acceleration work, but DirectDraw and Direct3D are not hardware accelerated and OpenGL falls back to Microsoft's software renderer.
- A VX900 board needs the boot fix described under Supported hardware.
- More than 512 MB of memory needs the usual Windows 98 precautions (a memory limit in `SYSTEM.INI` or HimemX); that is Windows, not this driver.

## Installing

1. Unzip the driver files into one folder: `CHROME9.INF`, `CHROME9.DRV`, `CHROME9.VXD`, `VXDDRAW.DLL`, `VXGL.DLL`.
2. In Device Manager, open the display adapter, choose **Update Driver**, then **Have Disk**, and point it at that folder.
3. Pick the entry for your chip and restart when asked.

To update an existing install, replace the same five files and restart. All five must come from the same build.

## Files

| File | What it is |
|---|---|
| `CHROME9.DRV` | The 16-bit display driver Windows loads |
| `CHROME9.VXD` | The virtual device: mode setting, the 2D engine, the 3D command path |
| `VXDDRAW.DLL` | DirectDraw and Direct3D |
| `VXGL.DLL` | OpenGL |
| `CHROME9.INF` | Installation script |

## Checking an install

The test set is a separate download (`downloads/VIA_Chrome9_900_tools.zip`) and needs no games. Unpack it next to the driver files. Each batch file first checks that the installed driver is the build the tools belong to, then runs its tests in order and gathers their reports in a results folder (`tools\T900N`). Do not move the mouse while one runs.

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

The driver needs none. These registry values exist under `HKEY_LOCAL_MACHINE\Software\VX85598`:

- `NOEDIDHIGHRES`: for a monitor with no readable EDID, 1 offers the sizes above 1024x768 anyway.
- `VSYNCOFF`: 1 forces vertical sync off, for benchmarks that have no setting of their own.
- `GLCOMPAT`: 1 hides OpenGL extensions newer than about 2001, for old programs that overflow on a long extension list.
- `ACCEL_D3D_RINGKB`: the 3D command buffer's size in KB (default 1024).
- Logging, off by default: `ACCEL_DEBUG_LOG`, `ACCEL_D3D_LOG`, `VXGL_LOG`, `VXGL_FRAMELOG`, `VXGL_FTRACE`. With logging on, a draw the driver cannot do is drawn pink so it can be found.

`VXREG` lists what the loaded driver reads. Switches that earlier builds had for finished features are gone: those features are always on.

## Benchmarks

WinTune 98 results at 640x480, 16-bit, in millions of pixels per second (higher is better).

**These WinTune figures are old.** This driver's rows were last measured on build .597 and earlier, in mid-November 2026, before releases 0.800 and 0.900. WinTune has not been run on 0.800 or 0.900, so the chart and table below do not include the speed-ups since then. The 0.900 against 0.800 comparison further down is the current one.

![WinTune results](benchmarks.png)

| Machine and driver | Video (2D) | Direct3D | OpenGL |
|---|---|---|---|
| CN896 (Chrome9 HC), VIA's driver | 48.2 | 90.9 | 36.4 |
| VX800 (Chrome9 HC3), this driver | 112.4 | 233.9 | 81.1 |
| VX855 (Chrome9 HCM), this driver | 120 | 417 | 150 |
| Intel 852/855GM, Intel's driver | 136.7 | 126.1 | 109.1 |

The VIA rows run from the oldest Chrome9 chip to the newest; the Intel machine is listed last for reference.

How to read this: these are four different computers with different processors, and WinTune's video scores depend on the processor as well as the graphics chip and driver. Against VIA's own driver on the older CN896, both boards on this driver are ahead in all three tests. The Intel machine has the highest 2D score. In Direct3D both boards on this driver are well ahead of it. In OpenGL the VX855 is ahead of it and the VX800 behind. So the table shows roughly where this driver stands beside the chip makers' own Windows 98 drivers for neighbouring hardware; it is not a controlled comparison, and there is no vendor driver for the VX800 or VX855 to compare against directly. The VX900 has not been run through WinTune yet; its Quake II demo figure is in the comparison table above.

**Release 0.900 against 0.800**, on the same chips:

| | VX800 | VX855 | VX900 |
|---|---|---|---|
| 3DMark 2001 SE, default settings | 818 (+23%) | 980 (+25%) | 2081 (+14%) |
| Direct3D, hardware T&L, HarborBench (17 game scenes) | +10% | +10% | +4% |
| OpenGL, HarborBench (4 scenes) | +8% | +9% | +6% |

The HarborBench figures are the average speed-up in frame time over the scenes. Scenes that make many small draws gain the most: the draw-call tests run 1.7 to 7 times faster. A VX855 with a VIA Nano CPU scores 1141 in 3DMark 2001 SE.

HarborBench pursuit (a heavy city scene), hardware transform and lighting, milliseconds a frame (lower is better):

| Chip | .723 | 0.800 | 0.900 |
|---|---|---|---|
| VX800 | not measured | 211.9 | 198.7 |
| VX855 | 268.6 | 193.9 | 184.3 |
| VX900 | 125.3 | 95.6 | 89.5 |

## Known limits

- No DirectX 9 driver interface and no pixel shader 2.0 yet: DirectX 9 programs run through the DirectX 8 interface. Vertex shaders are off at boot.
- OpenGL is slower than Direct3D on the same scene, and full-screen OpenGL presents by copy, not by page flip.
- Sizes above 1024x768 need a monitor whose EDID can be read at boot, or `NOEDIDHIGHRES`. Some cheap DVI-to-VGA adapters do not carry the EDID.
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
