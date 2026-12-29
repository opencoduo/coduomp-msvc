#ifndef CGAME_BG_PRONE_SERVICES_H
#define CGAME_BG_PRONE_SERVICES_H

#include "client/cgame/client_recovered.h"

/* Retained trap veneer 0x3003eed0 (module/ui_display_context_traps.c). */
void trap_AddDebugLine(const vec3_t start, const vec3_t end, const vec4_t color, qboolean depthTest, int duration);

/* Diagnostic identities named by the shared BG_CheckProneValid body: the
 * cgame-owned cvars, renderer debug-line trap, debug box/circle helpers and
 * prone color objects. The cgame helpers take no duration argument. */
#define BG_PRONE_DEBUG_CVAR cg_debugProneCheck
#define BG_PRONE_DEPTH_CVAR cg_debugProneCheckDepthCheck
#define BG_PRONE_DRAW_LINE(start, end, color, depthTest, duration) \
    trap_AddDebugLine((start), (end), (color), (depthTest), (duration))
#define BG_PRONE_DRAW_BOX(mins, maxs, color, depthTest, duration) \
    CG_DebugBox((mins), (maxs), (color), (depthTest))
#define BG_PRONE_DRAW_CIRCLE(center, radius, normal, color, depthTest, duration) \
    CG_DebugCircleEx((center), (normal), (radius), (color), (depthTest), (duration))
#define BG_PRONE_COLOR_RED colorRed
#define BG_PRONE_COLOR_GREEN colorGreen
#define BG_PRONE_COLOR_YELLOW colorYellow
#define BG_PRONE_COLOR_MAGENTA colorMagenta
#define BG_PRONE_COLOR_CYAN colorCyan
#define BG_PRONE_COLOR_MEDIUM_CYAN colorMdCyan

#endif
