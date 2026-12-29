// Source: uo_cgame_mp_x86.dll 0x3002d110..0x3002d1f4
//
// CG_ParseMenu — open one menu source file through the engine PC parser and
// dispatch its top-level "menudef" / "assetGlobalDef" blocks.
//
// It was
// assigned purely by byte-size match (win 0xe4 == corpus 0xe4), which the naming
// rules forbid, and there is no HUD-element/shader work here. The behavior — open a
// named source via the PC-parser load trap (0x61) with a "ui_mp/testhud.menu"
// fallback, read tokens (0x63), match the "assetGlobalDef"/"menudef" keywords and
// call the asset parser / Menu_New, then free the source (0x62) — is exactly
// the cgame menu-source parser. The Mac CG_ParseMenu body has the same parser-trap
// sequence and the same CG_Asset_Parse / Menu_New calls; its sole caller
// CG_Load_Menu hands it a menu filename token. This resolves the source name.
//
// Custom ABI (i386, cdecl body, RET with no imm — caller stack cleanup):
//   * filename : incoming stack argument 0 (read at [ESP+0x418] after SUB ESP,0x414).
//   * loadMode  : incoming register argument in ESI. ESI is neither saved in the
//     prologue nor written in the body; it is PUSHed as the menu-init loadMode for
//     Menu_New (0x3005ad40) and CG_Asset_Parse (0x3002cb40). The sole caller
//     (CG_Load_Menu) leaves its own `loadMode` in ESI across the call.
//   * sourceHandle: returned by CG_PC_LOAD_SOURCE and kept in EBX. Menu_New's
//     parser callee consumes this same live EBX value, independently of the
//     loadMode value pushed at 0x3002d1b6. Native C therefore passes both values
//     explicitly at that boundary.
// EBX (the PC source handle) is the only callee-saved register the function saves
// (PUSH EBX / POP EBX). The function sets no meaningful return value — its sole
// caller ignores the result — so it is modeled as void (EAX at RET is whatever the
// last trap left; there is no XOR EAX,EAX / MOV EAX,1 to establish a return code).
//
// /GS stack-cookie: the prologue stashes __security_cookie (0x30081650) at
// [ESP+0x410] and the epilogue verifies it via __security_check_cookie (0x30061639).
// That is an MSVC codegen artifact, not source-level behavior; omitted from the body.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stdint.h>

// The top-level keyword strings compared against each parsed token (.rdata).
// The
// fallback source name 0x30077c8c = "ui_mp/testhud.menu".
void CG_ParseMenu(int32_t loadMode, const char *menuFile)
{
    pc_token_t token;
    int handle;

    handle = trap_PC_LoadSource(menuFile);
    if (!handle) {
        handle = trap_PC_LoadSource("ui_mp/testhud.menu");
    }
    if (!handle) {
        return;
    }

    while (1) {
        if (!trap_PC_ReadToken(handle, &token)) {
            break;
        }
        if (token.string[0] == '}') {
            break;
        }
        if (Q_stricmp(token.string, "assetGlobalDef") == 0) {
            if (CG_Asset_Parse(handle, loadMode)) {
                continue;
            } else {
                break;
            }
        }
        if (Q_stricmp(token.string, "menudef") == 0) {
            Menu_New(handle, loadMode);
        }
    }
    trap_PC_FreeSource(handle);
}
