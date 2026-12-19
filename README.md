# Ymir

**English** | [简体中文](README.zh-CN.md)

[![Stable release](https://github.com/ymir-emu/Ymir/actions/workflows/stable-release.yaml/badge.svg)](https://github.com/ymir-emu/Ymir/actions/workflows/stable-release.yaml) [![Nightly release](https://github.com/ymir-emu/Ymir/actions/workflows/nightly-release.yaml/badge.svg)](https://github.com/ymir-emu/Ymir/actions/workflows/nightly-release.yaml) <a href="https://discord.gg/NN3A7n5dzn">![Discord Shield](https://discord.com/api/guilds/1368676375627694341/widget.png?style=shield)</a> <a href="https://patreon.com/StrikerX3">![Patreon Shield](https://img.shields.io/badge/Patreon-F96854?style=flat&logo=patreon&logoColor=white)</a>

A work-in-progress Sega Saturn emulator.

Join the [Discord community](https://discord.gg/NN3A7n5dzn).

Find the official compatibility list [here](https://docs.google.com/spreadsheets/d/1SLZzL9LelSlpEmTKy8cjaQnE7mew2uW1rfCgcekO58Q/edit?usp=sharing).

Grab the latest upstream release: [stable](https://github.com/ymir-emu/Ymir/releases/latest), [nightly](https://github.com/ymir-emu/Ymir/releases/latest-nightly).

> [!IMPORTANT]
> **Windows users**: install the latest [Microsoft Visual C++ Redistributable package](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist) ([x86_64 installer](https://aka.ms/vc14/vc_redist.x64.exe), [AArch64/ARM64 installer](https://aka.ms/vc14/vc_redist.arm64.exe)) before running the emulator.
> This is **mandatory** to avoid crashes on startup.
>
> **macOS users**: follow [these instructions](https://support.apple.com/guide/mac-help/open-a-mac-app-from-an-unknown-developer-mh40616/mac) to allow Ymir to run on your system. Ymir is signed with an ad-hoc certificate, flagging it as unverified.
>
> **Linux users**: if you installed the Flatpak version, make sure to [grant it permission to access the filesystem](TROUBLESHOOTING.md#game-discs-dont-load-with-the-flatpak-release) or your disc images won't load properly.

<div class="grid" markdown>
  <img width="49.5%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/cd-player.png"/>
  <img width="49.5%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/sonic-r.png"/>
  <img width="49.5%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/virtua-fighter-2.png"/>
  <img width="49.5%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/radiant-silvergun.png"/>
  <img width="49.5%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/panzer-dragoon-saga.png"/>
  <img width="49.5%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/nights-into-dreams.png"/>
  <img width="100%" src="https://github.com/ymir-emu/Ymir/blob/main/docs/images/debugger.png"/>
</div>

## Features

- Load games from MAME CHD, BIN+CUE, IMG+CCD, MDF+MDS or ISO files
- Automatic IPL (BIOS) ROM detection and automatic region switching
- Up to two players with a variety of controllers on both ports and fully customizable keybindings
- Backup RAM, DRAM and ROM cartridges (more to come)
- Integrated backup memory manager to import/export saves and transfer between internal and cartridge RAM
- Forwards-compatible save states
- Rewinding (up to one minute at 60 fps), turbo speed, and frame step (forwards and backwards)
- Full screen mode with VRR support and low input lag
- Graphics enhancements: software VDP internal resolution scaling (`1x`–`4x`), optional deinterlaced/progressive rendering of high-resolution modes, and transparent mesh polygon rendering
- Optional low-level CD block emulation (LLE)
- **MPEG Card (Movie Card) HLE** with MPEG-1 video overlay, EXBG `$A1` display window support, `$90` VSYNC status reporting, and real-time MP2 audio mixing
- **Cheat Engine & Cheats Database** with embedded Sega Saturn cheat library, automatic game matching, Action Replay conditional codes, RetroArch `.cht` import/export, and a live memory searcher
- A work-in-progress feature-rich debugger

Ymir runs on Windows 10 or later, macOS 12 (Monterey) or later, most modern and popular Linux distributions and FreeBSD, and supports x86-64 (Intel, AMD) and ARM CPUs.

## Usage

Grab the latest release [here](https://github.com/ymir-emu/Ymir/releases/latest) or check the [Releases](https://github.com/ymir-emu/Ymir/releases) page for previous versions.

Ymir does not require installation. Simply download it to any directory and run the executable.
On Windows you also need to install the latest [Microsoft Visual C++ Redistributable package](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist) ([x86_64 installer](https://aka.ms/vc14/vc_redist.x64.exe), [AArch64/ARM64 installer](https://aka.ms/vc14/vc_redist.arm64.exe)).
It is recommended to install the latest GPU drivers in order to use Direct3D or Vulkan:
- Nvidia: [Find your GPU here](https://www.nvidia.com/Download/index.aspx?lang=en-us) or [use the Nvidia App to update drivers automatically](https://www.nvidia.com/en-us/software/nvidia-app/)
- AMD: [Find your GPU or CPU here](https://www.amd.com/en/support) or use the download buttons at the top to update drivers automatically
- Intel: [Find your GPU or CPU here](https://www.intel.com/content/www/us/en/download-center/home.html)

The program accepts command-line arguments. Invoke `ymir-sdl3 --help` to list the options:

```
Ymir - Sega Saturn emulator
Usage:
  Ymir [OPTION...] path to disc image

  -d, --disc arg      Path to Saturn disc image (.ccd, .chd, .cue, .iso,
                      .mds)
  -p, --profile arg   Path to profile directory
  -u, --user          Force user profile
  -h, --help          Display help text
  -f, --fullscreen    Start in fullscreen mode
  -P, --paused        Start paused
  -F, --fast-forward  Start in fast-forward mode
  -D, --debug         Start with debug tracing enabled
  -E, --exceptions    Capture all unhandled exceptions
```

The options are case-sensitive — lowercase `-p` sets the profile path, uppercase `-P` makes the emulator start paused.

Pass a path to a valid Saturn disc image as an argument to `ymir-sdl3` to launch the emulator with the disc (`-d`/`--disc` is optional).

- `-p <profile-path>`: point to a separate set of configuration and state files.
- `-u`: force usage of the OS's user profile folder (e.g. `C:\Users\<username>\AppData\Roaming\StrikerX3\Ymir` on Windows or `~/.local/share/Ymir` on Linux).
- `-f`: force fullscreen mode on startup, ignoring `Ymir.toml`.
- `-D`: enable debug tracing on startup.
- `-F`: start in fast-forward mode.
- `-E`: capture all unhandled exceptions for troubleshooting crashes.

Note that the Windows version does not output anything to the console, but it does honor command-line parameters. You can redirect output to a file:

```sh
ymir-sdl3 > out.txt
```

Ymir requires an IPL (BIOS) ROM to work. Place ROMs in the `roms/ipl` directory created alongside the executable (or inside your profile directory) on first run.
The emulator scans and automatically selects the IPL ROM matching the loaded disc; if no disc is loaded, it uses the first preferred region or any available ROM. You can override this in **Settings > IPL**.

Ymir can load game disc images from MAME CHD, BIN+CUE, IMG+CCD, MDF+MDS or ISO files. Direct `.elf` injection is not currently supported.

When using low-level CD block emulation (LLE), place the CD block ROM in `roms/cdb`.

## Software VDP Enhancements

- **Internal Resolution Scaling (`1x`–`4x`)**: upscale the software VDP renderer cleanly up to 4x internal resolution (configured in **Settings > Video**).
- **Deinterlaced / Progressive Rendering**: optional deinterlacing for high-resolution interlaced modes.
- **Transparent Mesh Polygons**: render dithered mesh polygons as smooth translucency.

## MPEG Card (Movie Card) Emulation

Ymir includes an HLE (High-Level Emulation) implementation of the Sega Saturn MPEG Card (Video CD Card), required by certain games for full-motion video playback.

### Highlights

- CD sectors matching the MPEG audio/video partition are routed to an integrated MPEG-1 decoder ([pl_mpeg](https://github.com/phoboslab/pl_mpeg)).
- Decoded video frames are overlaid onto the VDP software renderer framebuffer each VBlank, with support for EXBG `$A1` display window positioning and sizing.
- Decoded MP2 audio is mixed into the SCSP output stream in real time.
- Full `$90 MpegGetStatus` video-status (`CR3`) and VSYNC operation-interval counter (`CR4`) reporting, plus automatic post-MPEG Mode 1 sector handoff and switch-on-system-end stream disconnect.
- Automatically enabled for games that require it via the built-in game database.
- All 20 MPEG CDC commands (`0x90`–`0xAF`) and `GetMpegROM` (`0xE2`) are implemented.

### Verified Games

| Game | Disc ID | Status |
|------|---------|--------|
| Lunar: Silver Star Story Complete (Japan) (MPEG version) | `T-27904G` | Playable — FMV video & audio, Start-skip, multi-FMV playback |
| Vatlva (Japan) (Rev A) | `T-31501G` | Playable — raw video ES, host-synchronized decode (`$97`), single FMV through to title |
| Moon Cradle (Japan) | `T-9109G` | Playable — MPEG-PS, VSYNC-paced decode, EXBG `$A1` window (288×160 opening / 160×120 in-game), Start-skip & natural end to title/main menu |

> [!NOTE]
> MPEG card support is still in active development. Other MPEG-required titles (e.g. *Grandia*, *Road Avenger*, *True Love Story*) may not work completely yet.

## Cheat Engine & Cheats Database

Open **System > Cheat manager** to access the built-in cheat engine, cheats database, and memory searcher.

- **Built-in Sega Saturn Cheats Database**: embeds **133 games and 1,175 usable cheats** compiled from [libretro-database](https://github.com/libretro/libretro-database) (CC BY-SA 4.0) with Redump serial mappings.
- **Automatic Game Matching**: automatically detects and loads cheats when a disc is inserted, matching by **product number** (with `MK-` prefix normalization), **disc filename**, or **Saturn IP.BIN game title**, and clears previous cheats on disc swap or eject.
- **Action Replay & Raw Code Support**: supports Saturn Action Replay write codes (`16`/`10` 16-bit, `36`/`30` 8-bit), conditional codes (`D6`/`D0` equal, `E6`/`E0` not-equal), RetroArch `+`-delimited multi-line codes, automatic Master Code (`F6`/`B6`) skipping, and direct raw hex addresses.
- **Custom `.cht` Files & Export**: drop standard RetroArch `.cht` files into `<profile>/cheats/` to add or override cheats (user files take precedence over built-in entries), or click **Save to .cht** to persist your custom/searched cheats.
- **Searchable Database Browser & Filter**: manually browse and load cheats for any title (useful for fan translations or regional variants) and filter long cheat lists in real time.
- **Memory Searcher**: Cheat-Engine-style 8-bit / 16-bit / 32-bit WRAM scanner supporting exact, relational, and differential searches with live auto-refresh and one-click **Freeze**.

## Troubleshooting

See [TROUBLESHOOTING.md](TROUBLESHOOTING.md) if the emulator crashes or misbehaves.

> [!NOTE]
> The upstream author (@StrikerX3) works primarily on Windows and Linux and provides support for other platforms on a best-effort basis. Community support covers other Linux packages, macOS, and FreeBSD.

## Compiling

See [COMPILING.md](COMPILING.md).

## Support Upstream Development

If you enjoy Ymir and want to support the upstream author (@StrikerX3):
- [Patreon](https://www.patreon.com/StrikerX3) for ongoing support
- PIX for one-time donations in Brazil: ask on Discord.
