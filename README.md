# coduomp-msvc

A binary-matching reconstruction of the Call of Duty: United Offensive 1.51 multiplayer executable and DLLs for Windows. Compiled with Microsoft Visual C++ 7.1 (compiler 13.10.3077, linker 7.10.3077, from Visual C++ Toolkit 2003), it builds files with the same SHA-256 as the originals.

| Module | Output | SHA-256 |
|---|---|---|
| `engine` | `CoDUOMP.exe` | `64a5aab259160324078fb5f13f835d26128ba2c3c19d104a493f228434d9d205` |
| `cgame` | `uo_cgame_mp_x86.dll` | `06bbb23ad398949bc081235b5d533486e18e0a598418f7301d64138b781d7e1b` |
| `game` | `uo_game_mp_x86.dll` | `9ad513d1a6c0b19711a1c1c2051560c723f92b2ba583bdc3604ffc1ccc9fbfd3` |
| `ui` | `uo_ui_mp_x86.dll` | `75638ba8a57261a0a6261ca64aba74db5c3724b1b96fd297603b99066e4caa07` |

All code, data, relocations and resources come from the compiler and linker. The last build step then writes in the original build's metadata, which source code can't reproduce: timestamps, the random debug ID, the linker's hidden tool-version header and its padding, and 17 import hints in the engine. The values are listed in `modules/<module>/config/image.txt`.

## Building

The build runs on x86 Linux with GNU Make, Python 3, awk, `flock` and Wine. It was tested with [Wine 8.0](https://dl.winehq.org/wine/source/8.0/) on Debian.

You need to supply the files below, which can't be included here. The links were checked on 2026-12-28, and the hashes are those of the files this build was tested with. The Microsoft files are linked from third-party archives, not from Microsoft, so check the hashes.

### Compiler

| | Version | Download | Hash |
|---|---|---|---|
| Microsoft Visual C++ Toolkit 2003 | 1.01: compiler 13.10.3077, linker 7.10.3077 | [VCToolkitSetup.exe](https://ftp.zx.net.nz/pub/dev/VC2003Toolkit/VCToolkitSetup.exe) | SHA-256 `c040f6ffbc2259426dd523b7561575fe1704b58bc37092fbfe27b64aefc449f6` |

Other copies may be version 1.0, whose compiler is 13.10.3052 and does not match; the [copy on archive.org](https://archive.org/details/microsoft-visual-c-toolkit-2003) is one of these. `cl.exe` prints its version when run.

The installer failed under Wine 8.0, so install it on Windows and copy its `bin`, `include` and `lib` folders into a 32-bit Wine prefix:

```
<toolkit>/bin/msvc                      copy of tools/msvc
<toolkit>/wineprefix/drive_c/VC71/      bin, include and lib
```

### SDK files

The DLLs only need the Platform SDK. The engine needs all of them.

| | Version | Download | Hash |
|---|---|---|---|
| Microsoft Platform SDK | Windows XP SP2, 2600.2180 | [psdk-2600.2180](https://archive.org/details/psdk-2600.2180) (`PSDK-FULL.*.cab`, `PSDK-FULL.bat`, `Extract.exe`) | [SHA-1 of each file](https://archive.org/metadata/psdk-2600.2180/files) |
| Microsoft DirectX SDK | Summer 2004 | [dxsdk_sum2004.exe](https://archive.org/download/dxsdk_sum2004/dxsdk_sum2004.exe) | SHA-1 `73d875b97591f48707c38ec0dbc63982ff45c661` |
| Khronos `glext.h` | 20190326 | [glext.h](https://raw.githubusercontent.com/KhronosGroup/OpenGL-Registry/4aa041a5bc6b763aebe9cd3a1b5bc5e04d564584/api/GL/glext.h) | SHA-256 `1cadfb067a0cc5e09f9372e3319a71a2eed6f56a839738ebe82f82635fb89801` |
| Khronos `wglext.h` | same commit | [wglext.h](https://raw.githubusercontent.com/KhronosGroup/OpenGL-Registry/4aa041a5bc6b763aebe9cd3a1b5bc5e04d564584/api/GL/wglext.h) | SHA-256 `68a1671dc40068fa1bbc270f71f23a99f3d6870b52876975ac5b86a78653c53b` |
| Khronos `khrplatform.h` | EGL-Registry commit `94ba8ee` | [khrplatform.h](https://raw.githubusercontent.com/KhronosGroup/EGL-Registry/94ba8ee876206364cf45a9bc08b8db5a52cb9543/api/KHR/khrplatform.h) | SHA-256 `bbca133eec0bd0b62fc6f8d27d993aedda3c79f0de8ad3637f8cf42ffbeb8e7b` |

The Khronos headers are newer than the game. They only supply declarations, and stand in for the original copies.

To unpack the Platform SDK, run `PSDK-FULL.bat <folder>` on Windows, then install it from that folder.

Put the files here:

```
inputs/sdk/psdk-2600.2180/               Include and Lib
inputs/sdk/dxsdk-sum2004/                Include and Lib
inputs/sdk/khronos-gl-20190326/Include/  GL/glext.h, GL/wglext.h and KHR/khrplatform.h
```

The Miles Sound System SDK is not needed: the build generates the import library for `mss32.dll`.

### Game icon

The engine also needs icon group 133 from your own `CoDUOMP.exe`, saved as `inputs/resources/engine/CoDUOMP.ico` (3262 bytes, SHA-256 `64c5f8111bd3ee55eebcdf6bbd2561fba7c33fb29372b87afe89428f8d92e510`).

### Running the build

Build everything, or a single module:

```sh
make modules MSVC=/path/to/toolkit/bin/msvc
make -j4 MODULE=game MSVC=/path/to/toolkit/bin/msvc
```

The finished files go to `build/<module>/final/`, and the build reports whether each one is identical to the original. The linker's own output, before the metadata step, is in `build/<module>/` with its map and PDB.

## Third-party code

These libraries are included in the source, so you don't need to download them. The links are to the original releases.

| Folder | Library | Version | Original release | SHA-256 | Licence |
|---|---|---|---|---|---|
| `src/jpeg` | Independent JPEG Group library | 6b, 27 March 1998 | [jpegsrc.v6b.tar.gz](https://www.ijg.org/files/jpegsrc.v6b.tar.gz) | `75c3ec241e9996504fe02a9ed4d12f16b74ade713972f3db9e65ce95cd27e35d` | `src/jpeg/README` |
| `src/zlib` | zlib | 1.1.4, 11 March 2002 | [zlib-1.1.4.tar.gz](https://zlib.net/fossils/zlib-1.1.4.tar.gz) | `9e3e973174f9910fd51539ef9ce94c86a3943d4f897fab8e9adf4b19e6a8291e` | `src/zlib/zlib.h` |
| `src/zlib/unzip.*` | unzip, by Gilles Vollant | 0.15 beta, 19 March 1998 | `contrib/minizip` in the zlib 1.1.4 archive | same archive | `src/zlib/unzip.h` |
| `src/libwww` | W3C libwww | 5.4.0 | [w3c-libwww-5.4.0.zip](https://www.w3.org/Library/Distribution/old/w3c-libwww-5.4.0.zip) | `844cf1a5c59077c8912a050896d2c05872869339538fe0ba6b6e0292eb864aa6` | `src/libwww/COPYRIGH` |

All of them contain changes found in the original game, so they differ from those releases. The game's libwww was a development copy slightly newer than 5.4.0, and 5.4.0 is the closest release. This software is based in part on the work of the Independent JPEG Group.
