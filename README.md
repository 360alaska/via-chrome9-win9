# VIA Chrome9 display driver for Windows 98

This is a Windows 98 display driver for the graphics built into VIA's Chrome9 chipsets: the VX800, VX855, VX900 and CN896 families. It gives them accelerated 2D, DirectDraw, Direct3D and OpenGL from one set of files. VIA never released a Windows 9x driver for the VX chips.

It is made for **Windows 98 Second Edition**. Windows 95, Me and NT are not tested.

**Download:** the driver, its source and an optional test package are on the [releases page](https://github.com/360alaska/via-chrome9-win9/releases), with the list of changes for each release.

**Support the project:** the driver is free. If it is useful to you, you can [donate through PayPal](https://www.paypal.com/donate/?hosted_button_id=45HAEA4K4KTXU).

## Supported chips

| Chip | Supported | PCI ID | Graphics core | Found in, for example |
|---|---|---|---|---|
| VX800, VX820 | Yes | 1106:1122 | Chrome9 HC3 | Mini-ITX boards (VIA EPIA-M700), small laptops (Samsung NC20) |
| VX855, VX875 | Yes | 1106:5122 | Chrome9 HCM | Thin clients (Wyse Cx0, Dell OptiPlex FX130, IGEL M310C and D210) |
| VX900 | Yes, after a [boot fix](#vx900-boards-need-a-boot-fix-first) | 1106:7122 | Chrome9 HD | Mini-ITX boards (Gigabyte M7V90PI), thin clients (HP t510, IGEL M320C, M330C and H710C) |
| CN896, VN896, P4M900 | Yes | 1106:3371 | Chrome9 HC | Socket 775 desktop boards (MSI P4M900M), mini-ITX boards (Gigabyte M7CN896IDK), laptops (HP 2133 Mini-Note, Dell Wyse Xn0L), thin clients (IGEL H700C) |
| K8M890, K8N890 | Planned, not supported | 1106:3230 | Chrome9 | Athlon 64 desktop boards |

The machines are examples of where each chip is used, not a list of tested ones. The driver has been run on a Wyse Cx0, a Gigabyte M7V90PI, a PC Chips P53G (P4M900), an HP 2133 Mini-Note, a Dell Wyse Xn0L and a Samsung NC20.

### Check your chip by its PCI ID

Go by the PCI ID, not by the name of the board. Names can mislead: the P4M890 and the P4M900 sound alike and are both found on Socket 775 boards, but the P4M890 (1106:3343) has an older graphics core that this driver does not support. At least one board with P4M890 in its name, the MSI P4M890M-IL, is reported to have a P4M900. The ID always tells you which chip is really there.

- **In Windows 98:** Start, Run, `regedit`, and open `HKEY_LOCAL_MACHINE\Enum\PCI`. Look for a key that starts with `VEN_1106&DEV_1122`, `DEV_5122`, `DEV_7122` or `DEV_3371`. Only look; change nothing.
- **In newer versions of Windows:** Device Manager, Display adapters, the adapter's Properties, Details tab, Hardware Ids.

`VEN_1106` is VIA. The four characters after `DEV_` are the chip.

## The VIA graphics family

![VIA integrated graphics lineage: the UniChrome and Chrome9 families, showing which chips have a Windows 98 driver from VIA and which this driver covers](via-chip-lineup.png)

Green is supported by this driver, purple is planned, and blue has VIA's own Windows 98 driver. A box in two colors is both.

**UniChrome family** (DirectX 7 class), oldest first. Not supported here: these chips have a different 3D engine, and VIA's own Windows 98 driver covers them.

1. UniChrome: CLE266, KM400, KN400, P4M800
2. UniChrome Pro: CN400, PM800, CN700, VN800, P4M800 Pro, P4M890, K8M800
3. UniChrome Pro II: CX700, VX700

**Chrome9 family** (DirectX 9 class), oldest first:

1. Chrome9: K8M890, K8N890. Planned.
2. Chrome9 HC: CN896, VN896, P4M900. Supported. VIA has a Windows 98 driver for these too.
3. Chrome9 HC3: VX800, VX820. Supported.
4. Chrome9 HCM: VX855, VX875. Supported.
5. Chrome9 HD: VX900. Supported.

The three VX generations are close relatives. The CN896 is a cousin: the same 3D core, but an older 2D engine.

### The supported chips in general

| | CN896, VN896, P4M900 | VX800 | VX855 | VX900 |
|---|---|---|---|---|
| Graphics core | Chrome9 HC | Chrome9 HC3 | Chrome9 HCM | Chrome9 HD |
| 3D class of the chip | DirectX 9 | DirectX 9 | DirectX 9 | DirectX 9 |
| Memory | DDR or DDR2 | DDR2 | DDR2 | DDR3 or DDR2 |
| Processors | VIA C7; Intel Socket 775 (P4M900) | VIA C7, Eden, Nano | VIA C7, Eden, Nano | VIA C7, Eden, Nano |

None of them has video memory of its own. They use part of the computer's main memory, and the BIOS setup decides how much.

## What the driver does

- **2D:** the graphics engine draws fills, copies, patterns, lines, text and bitmaps. What it cannot draw exactly, Windows draws itself.
- **DirectDraw:** hardware copies, stretching, color keys, page flipping with or without vsync, and a video overlay with scaling. The low resolutions of older games (320x200 to 640x400) are enlarged to a standard screen mode, so the monitor can always show them.
- **Direct3D:** the DirectX 7 and DirectX 8 driver interfaces, with four texture stages, bump mapping, fog, and depth and stencil buffers. Pixel shaders 1.0 to 1.3 run on the chip. Vertex shaders 1.1, and transform and lighting for programs that ask for hardware T&L, are worked out by the driver on the processor.
- **OpenGL:** version 2.0, built on Mesa 7.0.4. The chip draws, and Mesa's software covers what the chip cannot do.
- **Antialiasing:** 2 or 4 samples on the VX800, VX855 and VX900, for programs that ask for it. You turn it on in the settings panel.
- **Screen sizes:** up to 1024x768 in 256 colors, and up to 1920x1200 in 16-bit and 32-bit color. The driver reads the monitor's own data (EDID) to choose what to offer.
- **Laptop panels:** a laptop's own screen works. On CN896 laptops, small pictures can be stretched over the whole panel.
- **Settings panel:** "Chrome9 Display Settings" in Control Panel.

## Before you install

- **Windows 98 Second Edition.**
- **DirectX 9.0c or 8.1.** Install it first. DirectX 7 is the minimum and is enough for DirectX 7 and older games. With the DirectX 6.1 that comes with Windows 98, the desktop is accelerated, but games get no hardware 3D, and OpenGL falls back to Microsoft's software version.
- **VX900 only:** the boot fix below.
- **More than 512 MB of memory:** see below.

### VX900 boards need a boot fix first

Windows 98 freezes at its startup logo on VX900 boards, with any display driver. The fix is a patched Windows file, `VDD.VXD`, published separately: [vx900-win9x-bootfix](https://github.com/360alaska/vx900-win9x-bootfix). Apply it, check that the desktop comes up with the standard VGA driver, and then install this driver.

### More than 512 MB of memory

This is a problem of Windows 98 itself, not of the driver. If Windows does not start, or reports too little memory, put these lines in `C:\WINDOWS\SYSTEM.INI`, each under the section shown:

```ini
[386Enh]
MaxPhysPage=20000

[vcache]
MaxFileCache=262144
```

The first line limits Windows to 512 MB. If a section is already in the file, add the line to it instead of making a second one.

## Install

1. Unzip the driver into one folder on the hard disk. It has six files: `CHROME9.INF`, `CHROME9.DRV`, `CHROME9.VXD`, `VXDDRAW.DLL`, `VXGL.DLL` and `CHROME9.CPL`.
2. Open Control Panel, System, Device Manager, Display adapters. Open the adapter, then Driver, **Update Driver**.
3. Choose "Display a list of all the drivers", then **Have Disk**, and give it the folder.
4. Pick the line with your chip, let it copy the files, and restart.

To check the result, open Control Panel, **Chrome9 Display Settings**, Information. It shows the chip, the driver's version, and whether DirectX and OpenGL use the driver.

### Update

Do the same with the new files. All six must come from the same release; do not mix releases.

### Go back to the standard VGA driver

1. In Device Manager, open the display adapter, then Driver, Update Driver.
2. Choose "Display a list of all the drivers", then "Show all hardware".
3. Pick (Standard display types), Standard Display Adapter (VGA), and restart.
4. Remove "Chrome9 Display Settings" in Add/Remove Programs.

If Windows does not come up, do this in Safe Mode: press F8 while the computer starts.

## Settings

The driver needs no settings. **Chrome9 Display Settings** in Control Panel has the ones people ask for:

| Setting | What it is for |
|---|---|
| Vsync | Off shows pictures at once, but they can tear |
| Vertex shaders | Turn it off if a game draws its shapes wrong; DirectX then does this work |
| OpenGL extensions up to a year | For old games that stop at a long list of extensions |
| Antialiasing | Smoother edges, more work for the chip (VX800, VX855, VX900) |
| Large sizes | Offers sizes above 1024x768 when the monitor's data cannot be read |
| Stretch | Stretches small pictures over the panel (CN896 laptops) |
| Logs | Only for finding a fault |

To limit the OpenGL extensions for one program only, start it from a `.BAT` file with this line before it:

```bat
SET GLCOMPAT=1999
```

Any year from 1995 to 2009 works. The settings are kept in the registry, under `HKEY_LOCAL_MACHINE\Software\VX85598`.

## Known limitations

- **No shader model 2.0.** The chips have it, but the driver works at the DirectX 8 level. DirectX 9 programs run through that and get pixel shaders 1.0 to 1.3 and vertex shaders 1.1.
- **OpenGL stops at version 2.0.** Some features are drawn by the processor instead of the chip.
- **One desktop at a time.** Two screens show the same picture. An extended desktop is not supported.
- **Sizes above 1024x768 need the monitor's data (EDID).** Some cheap DVI-to-VGA adapters do not pass it on. "Large sizes" in the settings panel offers the sizes anyway.
- **256 colors go up to 1024x768.**
- **DirectX 6.1 and older get no hardware DirectDraw or Direct3D.**
- **Windows 98 Second Edition only.** Other versions of Windows are not tested.

## Report a problem

Open Chrome9 Display Settings, Troubleshooting, and press **Collect information**. It writes `CHROME9.TXT` to the desktop, with facts about the display, its settings and its logs. Nothing is sent anywhere. Open an [issue](https://github.com/360alaska/via-chrome9-win9/issues), attach that file, and say which computer or board you have and what you saw.

Reports of boards and laptops that work are welcome too.

**Optional tests:** there is a separate package on the releases page, with `tools` in its name. The driver works without it. Unzip it to the hard disk, start `COMBO.BAT`, and leave the mouse alone: the screen changes size many times. It checks 2D, Direct3D and OpenGL by itself and saves the results in a folder. If the computer stops, restart it and start `COMBO.BAT` again; it goes on after the step that stopped it. Use the test package of the release you have installed.

## Files

| File | What it is |
|---|---|
| `CHROME9.INF` | Installation script |
| `CHROME9.DRV` | The display driver that Windows loads |
| `CHROME9.VXD` | Screen modes, the 2D engine and the path to the 3D engine |
| `VXDDRAW.DLL` | DirectDraw and Direct3D |
| `VXGL.DLL` | OpenGL |
| `CHROME9.CPL` | The settings panel |

## Build from source

The newest release has its own source package, with `src` in its name. The files in this repository can be older than that, so use the package to build the release. It builds on 64-bit Linux with Python 3 and Open Watcom 2.0:

```
python3 build_driver.py --watcom <path to Open Watcom>
```

The driver files land in `driver/`. In this repository the script is called `build.py` and takes the same option, and `python3 verification/verify.py` runs the checks. [BUILDING.md](BUILDING.md) has the details and the exact compiler version.

## Documentation

For programmers, in the [docs](docs) folder:

- [COOKBOOK.md](docs/COOKBOOK.md): how every part of the driver works, the rules found on real hardware, and what failed.
- [VX900_SUPPLEMENT.md](docs/VX900_SUPPLEMENT.md): what is different on the VX900.
- [Chrome9_HC3_HCM_HD_programming_research.md](docs/Chrome9_HC3_HCM_HD_programming_research.md): programming notes for the VX800, VX855 and VX900.
- [VX800_VX855_VX900_XP_comparison.md](docs/VX800_VX855_VX900_XP_comparison.md): how VIA's Windows XP drivers differ between the three chips.

## License and sources

The driver is under the MIT license; see [LICENSE](LICENSE). The OpenGL part is built on Mesa 7.0.4, which has its own license in [gl/mesa/COPYING](gl/mesa/COPYING). A few header files are under the LGPL 2.1 or later; its text is in [src/ddhal32/COPYING.LIB](src/ddhal32/COPYING.LIB). [SOURCES.md](SOURCES.md) lists the references the driver was built from.
