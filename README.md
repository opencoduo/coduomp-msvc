# coduomp-msvc

A binary-matching reconstruction of the Call of Duty: United Offensive 1.51 multiplayer executable and DLLs for Windows. Compiled with Microsoft Visual C++ 7.1 (compiler 13.10.3077, linker 7.10.3077, from Visual C++ Toolkit 2003), every catalogued function is byte-identical to the original.

| Module | Output |
|---|---|
| `engine` | `CoDUOMP.exe` |
| `cgame` | `uo_cgame_mp_x86.dll` |
| `game` | `uo_game_mp_x86.dll` |
| `ui` | `uo_ui_mp_x86.dll` |

The built files are the same size as the originals but not identical: a few hundred bytes of build metadata, such as timestamps and debug IDs, differ.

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

Output goes to `build/<module>/`.

## Third-party code

`src/jpeg` (Independent JPEG Group library 6b), `src/zlib` (zlib 1.1.4 and unzip 0.15) and `src/libwww` (W3C libwww) are under their own licences, included in those folders. They contain the changes found in the original game. This software is based in part on the work of the Independent JPEG Group.
