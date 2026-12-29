// Source: uo_cgame_mp_x86.dll 0x30038830..0x30038e69
//
// CG_SetConfigValues — precache the config-string-backed HUD assets at
// map load: seed three signed HUD-stat integers from config strings, parse the fog
// config, register the script-menu files, then register the HUD shader, HUD
// material, and server shader config-string ranges. Every shader-range entry is
// preceded by an inlined loading-screen "pump" (the loading-half of CG_DrawActive,
// 0x3001c120, replicated in-place at 0x300389a6..0x30038b33 and
// 0x30038c40..0x30038e32) so the progress screen animates while assets stream in.
//
// The former BG_Player_DoControllersInternal name was a size-only server match and
// is rejected: this function issues no player-controller work; it drives cgame
// asset registration traps.
//
// Machine-code facts and adjudications:
//   * The body NEVER calls CG_DrawInformation (0x3002a530). It INLINES that
//     function's loading pump twice. Each pump: (a) resolves the CS_SERVERINFO
//     "mapname" via Info_ValueForKey and registers "levelshots/<map>.tga" (or the
//     "menu/art/unknownmap" fallback) as a 2D-UI shader via
//     trap_R_RegisterShaderNoMip(name, R_IMAGE_TRACK_UI); (b) resets the 2D color
//     with cgame_syscall(CG_R_SETCOLOR, 0); (c) draws the levelshot full-screen via
//     cgame_syscall(CG_R_DRAWSTRETCHPIC, ...) with x = cgs.screenXScale*0,
//     y = cgs.screenYScale*0, w = cgs.screenXScale*640, h = cgs.screenYScale*480,
//     s/t = (0,0)-(1,1); (d) reads "com_expectedhunkusage" via
//     cgame_syscall(CG_CVAR_VARIABLE_STRING_BUFFER, ...) into a 64-byte buffer and
//     atoi's it, and when positive draws the styled loading bar at (200,468,240,10)
//     with fraction = trap(CG_HUNK_USED)/expected clamped to 1.0; (e) forces a
//     present with cgame_syscall(CG_UPDATE_SCREEN). The pump only runs when
//     cg.snap == NULL AND the reentry latch cg_updateScreenActive == 0, exactly the
//     CG_DrawActive loading-screen gate. The first pump calls the wrapper
//     CG_HorizontalPercentBar (0x3001c860); the second inlines that wrapper's body
//     (same {0.5,0.5,0.5,0.3}/{1,1,1,0.3} colors, flags 0x18, rect 200,468,240,10)
//     into a direct CG_FilledBar (0x3001c5d0) call — semantically identical.
//   * Config-string reads are inlined as
//     &cgs.gameState.stringData[cgs.gameState.stringOffsets[cfg]] (offset table
//     0x30440a00, data base 0x30442a00), carrying CG_ConfigString's out-of-range
//     CG_Error("CG_ConfigString: bad index: %i", cfg) diagnostic (bounds
//     [0, MAX_CONFIGSTRINGS); the error is emitted but the lookup still proceeds).
//     Same inline idiom as sibling CG_ParseWolfinfo (0x30038430).
//   * The HUD-stat seeds store into the parallel signed-int trio
//     cgs.scores1/cgs.scores2/cgs.levelStartTime from config strings
//     5, 6, 14.
//
// i386/ABI facts recorded but not source behavior: /GS stack cookie
// (__security_cookie 0x30081650 snapshotted into the frame at entry, verified by
// __security_check_cookie 0x30061639 on exit), the Q_atoi JMP-thunk (0x3005b6ce ->
// 0x3005b646, modeled as coduo_crt_atoi), the interleaved x87 stretch-pic frame
// build, and the register-argument ABIs of Info_ValueForKey (ECX/EBX),
// CG_HorizontalPercentBar/CG_FilledBar (EBX/ECX/EDX). Omitted from the body.

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

#include <stdlib.h>


enum {
    CS_HUD_STAT_14 = 14,
};

/*
 * Each status-icon and shader registration goes through
 * trap_R_RegisterShaderNoMip, whose CG_DrawInformation(qfalse) LTCG inlines
 * (twice in retail; the second copy also inlines CG_HorizontalPercentBar).
 * The variable-index CG_ConfigString calls keep their bad-index check.
 */
void CG_SetConfigValues(void)
{
    int i;

    cgs.scores1 = atoi(CG_ConfigString(CS_TEAM_SCORE_AXIS));
    cgs.scores2 = atoi(CG_ConfigString(CS_TEAM_SCORE_ALLIES));
    cgs.levelStartTime = atoi(CG_ConfigString(CS_HUD_STAT_14));

    CG_ParseFog();

    /* The Mac body calls CG_PrecacheScriptMenu and
     * CG_RegisterServerShader per index; LTCG inlines both here. */
    for (i = CS_SCRIPTMENUS; i < CS_SCRIPTMENUS + CS_SCRIPTMENUS_COUNT; i++) {
        CG_PrecacheScriptMenu(i);
    }

    for (i = CS_STATUS_ICONS; i < CS_HEAD_ICONS; i++) {
        trap_R_RegisterShaderNoMip(CG_ConfigString(i), R_IMAGE_TRACK_HUD);
    }

    for (i = CS_HEAD_ICONS; i < CS_LOCATIONS; i++) {
        trap_R_RegisterShader(CG_ConfigString(i), R_IMAGE_TRACK_HUD);
    }

    for (i = CS_SHADERS + 1; i < CS_SHADERS + CS_SHADERS_COUNT; i++) {
        CG_RegisterServerShader(i);
    }
}
