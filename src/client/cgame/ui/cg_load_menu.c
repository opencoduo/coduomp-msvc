// Source: uo_cgame_mp_x86.dll 0x3002d200..0x3002d2c3
//
// CG_Load_Menu — parse a brace-delimited list of menu filenames from the shared
// Com parse cursor and load each named menu file.
//
// The menu file format for a `loadmenu` directive is:
//     loadmenu { "ui_mp/main.menu" "ui_mp/hud.menu" ... }
// The caller (CG_LoadMenus, 0x3002d3c0) matches the "loadmenu" keyword and then
// invokes this to consume the `{ ... }` filename list. This function expects the
// next token to be `{`, then loops reading filename tokens and calling
// CG_ParseMenu on each until it reaches the closing `}`.
//
// Returns qtrue when the block closes cleanly on `}`; qfalse on a missing opening
// `{`, end-of-text (Com_Parse returned NULL), or an empty token.
//
// Name derivation: same-module PPC bank (cgame_mp.dll CG_Load_Menu) + callgraph.

#include "client/cgame/client_recovered.h"

qboolean CG_Load_Menu(int32_t loadMode, char **p)
{
    char *token;

    token = Com_Parse(p);
    if (token[0] != '{') {
        return qfalse;
    }

    while (1) {
        token = Com_Parse(p);
        if (Q_stricmp(token, "}") == 0) {
            return qtrue;
        }
        if (!token || token[0] == 0) {
            return qfalse;
        }
        CG_ParseMenu(loadMode, token);
    }
    return qfalse;
}
