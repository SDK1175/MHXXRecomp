<h1 align="center">MHXX Recomp</h1>

<p align="center"><a href="README.md">한국어</a> · <b>English</b></p>

<p align="center">A native PC port of <b>Monster Hunter XX Nintendo Switch Ver.</b>, no emulator</p>

<p align="center">
  <a href="https://github.com/SDK1175/MHXXRecomp/releases/latest"><img src="https://img.shields.io/github/v/release/SDK1175/MHXXRecomp?style=flat-square&label=release&labelColor=1d1e22&color=c58a2e" alt="Latest release"></a>
  <img src="https://img.shields.io/badge/platform-Windows-c58a2e?style=flat-square&labelColor=1d1e22" alt="Windows">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-c58a2e?style=flat-square&labelColor=1d1e22" alt="MIT"></a>
  <a href="https://github.com/morerokk/MHGURecomp"><img src="https://img.shields.io/badge/based%20on-MHGU%20Recomp-1d1e22?style=flat-square" alt="Based on MHGU Recomp"></a>
  <a href="https://mhxx-port-report.duckdns.org"><img src="https://img.shields.io/badge/report-site-c58a2e?style=flat-square&labelColor=1d1e22" alt="Report site"></a>
</p>

> **No game files are included.** You need your own copy of the game, dumped from your own Switch (the Japanese
> release + the 1.5.1 update). This project does not explain how to dump it and does not provide game files, keys or
> links to them. Get the Korean patch from where its makers distribute it.

MHXX Recomp is a fork of [MHGU Recomp](https://github.com/morerokk/MHGURecomp): it recompiles the game's code for the
PC and reimplements the Switch's system and graphics on the PC to run **Monster Hunter XX Nintendo Switch Ver.
(Japanese) 1.5.1**. The Korean patch works as is.

The project is developed in Korean: the in-game settings menu, the launcher, the manual and the release notes are in
Korean.

## Features

| | |
|---|---|
| **Launcher** | Installs the game files, settings before you start (resolution, window mode, mods), desktop shortcut, **automatic updates** (tells you about a new version with its patch notes and installs it), **tools** (save backup and restore, mod zip install, PC spec check, cache cleanup, problem report). Its background and logo are read from your own game files' title screen |
| **Game file install** | Pick the game (NSP / XCI), the 1.5.1 update (NSP), your own device's prod.keys and the Korean patch (zip); the launcher decrypts, merges the update and installs everything |
| **Korean patch** | `MHXX_NX_1.5_kor_v2` used as a mod as is. The settings menu is in Korean too |
| **High-resolution rendering** | Any resolution and aspect ratio (ultrawide included), field of view, AMD FSR 3.1 upscaling, 16x anisotropic filtering |
| **High frame rate** | Up to 240 fps, with monster movement, jumps, simultaneous inputs and more corrected for high frame rates |
| **High-resolution textures** | The launcher makes them on your PC from your own game files with AI upscaling (Real-ESRGAN): equipment 4x, monsters 2x. It measures your graphics memory and suggests fitting settings |
| **Quality of life** | Mouse camera, mouse-wheel item bar, keyboard and controller rebinding, faster loading, skippable village events, lower FPS while another window has focus, in-game update notice |
| **Button prompts** | In-game button prompts (hints, HUD, item bar, lobby) as Xbox / PlayStation / keyboard, following your bindings live |
| **Settings menu (F1)** | Opens any time in game. 4 themes (Double Cross included). Exit to the launcher or the desktop |
| **Mods and cheats** | Mod folder (load order, conflict check), cheat files. **English-version (MHGU) mods** work without changes: Forge plugins, texture / model / sound mods, code patches (`.ips`, `.pchtxt`) and cheats are translated to MHXX's addresses ([checked list](docs/gu-plugins.md)). Text and data-table mods are not supported yet |
| **Multiplayer** | Virtual LAN (Radmin, Hamachi) or direct connection by address, version check. **Voice chat** (push-to-talk / always on, noise suppression, per-player volume, the speaker's hunter name shown) |

### Monster Hunter 4 Ultimate content

[MHXX Definitive Edition](https://github.com/SDK1175/MHXX-Definitive-Edition/releases/latest) is
[Scrimas' MHGU Definitive Edition](https://github.com/Scrimas/MHGU-Definitive-Edition) rebuilt for MHXX: 4U monsters
and maps, the Apex system, Wystones and an expanded Item Box. It needs MHXX Recomp 0.11.3 or later.

## Getting started

1. Download `Windows-MHXXRecomp.<version>.zip` from [Releases](https://github.com/SDK1175/MHXXRecomp/releases) and extract it to a new folder (for example `C:\Games\MHXXRecomp` or `D:\Games\MHXXRecomp`). **Avoid `Program Files`, the desktop and the Documents folder**: administrator rights or OneDrive sync can make updates, mods and caches fail to save.
2. Run `mhxx-launcher.exe`.
3. On the **game file install** screen, pick the game, the update, prod.keys (and the Korean patch), then **install**.
4. **Start the game**.

The **[play manual](docs/manual.md)** (Korean) covers controls, settings, high-resolution textures and troubleshooting.

## Requirements

| | |
|---|---|
| OS | Windows 10 / 11, 64-bit |
| CPU | A CPU with AVX2 (roughly Intel Core / AMD Ryzen from 2014 on). Most low-power CPUs such as Celeron and Pentium Silver lack it |
| Graphics | Vulkan 1.2, 1 GB of memory or more. 4 GB or more recommended for high-resolution textures (equipment + monsters) |
| Game | Monster Hunter XX Nintendo Switch Ver. **Japanese release + 1.5.1 update** (title ID `0100C3800049C000`) |

## Release notes

Every version's notes (Korean) are in [docs/changelog](docs/changelog), and each release on the
[Releases](https://github.com/SDK1175/MHXXRecomp/releases) page carries its own.

## If something goes wrong

- **[Report site](https://mhxx-port-report.duckdns.org)**: bugs, feature requests, plugin problems. No sign-up and no
  GitHub account needed; paste screenshots into the text and attach logs or zips. IP addresses are not stored
  ([privacy notice](https://mhxx-port-report.duckdns.org/privacy)). The hub server's open lobbies and connected hunters
  are on the [hub status](https://mhxx-port-report.duckdns.org/hub) page.
- With a GitHub account, open an [issue](https://github.com/SDK1175/MHXXRecomp/issues) here and attach the zip from the
  launcher's **Tools → Problem report** (it holds your logs and PC specs).

**Please do not report MHXX problems to the original MHGU Recomp repository.**

## Credits

- **[MHGU Recomp](https://github.com/morerokk/MHGURecomp)**: Rokk (morerokk) and contributors, the base of almost all of
  this project. Its original README is kept as is in [docs/README.MHGU.md](docs/README.MHGU.md).
- **LAS Recomp**, Forge, Dear ImGui / cimgui, AMD FidelityFX FSR 3.1, FSR-Vulkan, VulkanMemoryAllocator, FFmpeg, SDL:
  [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES)
- **Korean patch**: its makers. It is not included in this project.
- **Real-ESRGAN** (xinntao): downloaded and used by the launcher to make high-resolution textures.

## License and legal notice

The code in this repository is under the [MIT license](LICENSE), as the original's. That license does not cover the
game or its code, nor the recompiled game code (`mhgugame.dll`) the build produces.

This project is not affiliated with or endorsed by Capcom or Nintendo. Monster Hunter is a trademark of Capcom. The
repository holds no game code, data or keys; the program reads them from a copy the user provides. High-resolution
textures are not distributed either. Please support the developers by buying the game.

---

<sub>For developers: building from source is in [docs/BUILD.md](docs/BUILD.md), the development log in
[docs/devlog.md](docs/devlog.md).</sub>
