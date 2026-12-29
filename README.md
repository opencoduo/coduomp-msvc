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

The build runs on x86 Linux with GNU Make, Wine, Python 3, awk and `flock`. It was tested with Wine 8.0 on Debian.

You need to supply three things that can't be included here.

1. **Visual C++ Toolkit 2003**, in a 32-bit Wine prefix:

   ```
   <toolkit>/bin/msvc                      copy of tools/msvc
   <toolkit>/wineprefix/drive_c/VC71/      the toolkit's bin, include and lib folders
   ```

2. **SDK files**, in `inputs/sdk/`. The DLLs only need the Platform SDK.

   ```
   inputs/sdk/psdk-2600.2180/              Include and Lib from the Platform SDK for Windows XP SP2
   inputs/sdk/dxsdk-sum2004/               Include and Lib from the DirectX SDK, Summer 2004
   inputs/sdk/khronos-gl-20190326/Include/ GL/glext.h, GL/wglext.h and KHR/khrplatform.h from Khronos
   ```

3. **The game icon**, for the engine only: icon group 133 from your own `CoDUOMP.exe`, saved as `inputs/resources/engine/CoDUOMP.ico`.

Then build everything, or a single module:

```sh
make modules MSVC=/path/to/toolkit/bin/msvc
make -j4 MODULE=game MSVC=/path/to/toolkit/bin/msvc
```

The finished files go to `build/<module>/final/`, and the build reports whether each one is identical to the original. The linker's own output, before the metadata step, is in `build/<module>/` with its map and PDB.

## Third-party code

`src/jpeg` (Independent JPEG Group library 6b), `src/zlib` (zlib 1.1.4 and unzip 0.15) and `src/libwww` (W3C libwww) are under their own licences, included in those folders. They contain the changes found in the original game. This software is based in part on the work of the Independent JPEG Group.
