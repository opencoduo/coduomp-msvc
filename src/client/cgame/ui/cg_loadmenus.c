// Source: uo_cgame_mp_x86.dll 0x3002d2d0..0x3002d46d
//
// CG_LoadMenus — load and register every menu named by a menu-list file. Strict
// translation of the Windows i386 machine code.
//
// Behavior proven from the machine code and the referenced .rdata strings:
//   1. Snapshot the engine milliseconds (CG_MILLISECONDS) as the load start time.
//   2. Open `menuFile` (arriving in EDI) via CG_FS_FOPEN_FILE (mode FS_READ = 0),
//      writing the file handle into a local out slot; the trap returns the byte
//      length. If the returned handle is 0 (open failed), CG_ERROR-print
//      "^3menu file not found: %s, using default\n" and retry with the built-in
//      default "ui_mp/hud.txt" (0x300769a8). If that default also fails, CG_ERROR
//      "^1default menu file not found: ui/hud.txt, unable to continue!\n".
//   3. If the file length is >= MAX_MENULIST_FILE (4096), CG_ERROR
//      "^1menu file too large: %s is %i, max allowed is %i", close the file, and
//      return without loading anything.
//   4. Otherwise read the text into cg_menuListText[4096] via CG_FS_READ, close the
//      file (CG_FS_FCLOSE_FILE), NUL-terminate at [length], and Com_Compress() the
//      buffer in place (strips comments/whitespace runs).
//   5. Reset menuCount to 0, point a local parse cursor at the buffer, then walk the
//      top-level tokens with Com_Parse. Skip tokens until the "loadmenu" keyword;
//      for each "loadmenu" dispatch CG_Load_Menu to consume its `{ "file" ... }`
//      list. Stop at end-of-text, an empty token, or a top-level "}".
//   6. Print "UI menu load time = %d milli seconds\n" with (endMs - startMs).
//
// REJECTED: there is no weapon-record walk here —
// this is the ui_shared menu-list loader. The real name CG_LoadMenus comes from the
// same-module PPC bank (cgame_mp.dll) and the callgraph: its only caller
// (FUN_3002da90) selects the menu-list filename and calls this, and it dispatches
// CG_Load_Menu on each "loadmenu" block. Note that the mechanical export also
// mislabeled menuCount (0x30134d40) and the text buffer (0x300da888) with the same
// wrong `bg_setupweaponalts` owner; both are corrected in globals.{h,c}.
//
// Register ABI: `menuFile` is the incoming EDI register argument (the caller loads
// EDI before the CALL). `loadMode` is the single incoming cdecl STACK argument (the
// caller pushes the literal 5); it is read only to be forwarded, in EAX, to
// CG_Load_Menu. The prologue reserves 8 bytes of locals (the file-handle out slot
// and the parse cursor) and saves EBX/EBP/ESI; the trailing RET has no immediate
// (cdecl caller cleanup of the one stack arg). EBX is the constant 0 throughout.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// The default menu-list file used when the requested one cannot be opened.
void CG_LoadMenus(int32_t loadMode, const char *menuFile)
{
    char *token;
    char *p;
    int len, start;
    int f;

    start = trap_Milliseconds();

    len = trap_FS_FOpenFile(menuFile, &f, FS_READ);
    if (!f) {
        trap_Error(va("^3menu file not found: %s, using default\n", menuFile));
        len = trap_FS_FOpenFile("ui_mp/hud.txt", &f, FS_READ);
        if (!f) {
            trap_Error(va("^1default menu file not found: ui/hud.txt, unable to continue!\n", menuFile));
        }
    }

    if (len >= MAX_MENULIST_FILE) {
        trap_Error(va("^1menu file too large: %s is %i, max allowed is %i", menuFile, len, MAX_MENULIST_FILE));
        trap_FS_FCloseFile(f);
        return;
    }

    trap_FS_Read(cg_menuListText, len, f);
    cg_menuListText[len] = 0;
    trap_FS_FCloseFile(f);

    Com_Compress(cg_menuListText);

    Menu_Reset();

    p = cg_menuListText;

    while (1) {
        token = Com_Parse(&p);
        if (!token || token[0] == 0 || token[0] == '}') {
            break;
        }
        if (Q_stricmp(token, "}") == 0) {
            break;
        }
        if (Q_stricmp(token, "loadmenu") == 0) {
            if (CG_Load_Menu(loadMode, &p)) {
                continue;
            } else {
                break;
            }
        }
    }

    Com_Printf("UI menu load time = %d milli seconds\n", trap_Milliseconds() - start);
}
