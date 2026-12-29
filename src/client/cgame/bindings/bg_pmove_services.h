#ifndef CGAME_BG_PMOVE_SERVICES_H
#define CGAME_BG_PMOVE_SERVICES_H

#include "client/cgame/client_recovered.h"

/* The shared PmoveSingle body's trap_SnapVector is the retained cgame veneer
 * 0x3003e560 (syscall 102; Mac name trap_SnapVector), which LTCG inlines. */
void trap_SnapVector(const vec3_t velocity);

/* Retained trap veneer 0x3003eed0; the Mac PM_UpdateViewAngles calls it. */
void trap_AddDebugLine(const vec3_t start, const vec3_t end, const vec4_t color, qboolean depthTest, int duration);

/* The common BG source uses one role name for the module-owned prone-debug
 * cvar.  The cgame binary's original registration keeps its cg_ spelling. */
#define bg_debugProneCheck cg_debugProneCheck
/* The cgame PM_CheckDuck prone trace runs for debug values >= 2. */
#define BG_PM_PRONE_DEBUG_TRACE_ENABLED() (cg_debugProneCheck.integer >= 2)
#define BG_PM_WEAPON_INFO(weaponIndex) (bg_weaponInfos[(weaponIndex)])
/* The cgame PM_CrashLand (0x30009d30) has no invalid-threshold warning: the
 * branch only clears the damage, and the image lacks the string. */
#define BG_PM_FALL_DAMAGE_WARNING(text) ((void)0)
/* The cgame prone debug draw uses the debug-line veneer and debug-circle
 * helper, in white. */
#define BG_PM_DEBUG_LINE(start, end) \
    trap_AddDebugLine((start), (end), colorWhite, qtrue, qtrue)
#define BG_PM_DEBUG_ARC(center, radius, startAngle, endAngle) \
    CG_DebugArc((center), (radius), (startAngle), (endAngle), colorWhite, qtrue, qtrue)

/*
 * NOT_FROM_ORIGINAL_SOURCE: the otherwise common Windows PM_CheckDuck body
 * enables this diagnostic for cgame values >= 2, while the game modules test
 * for exactly 2.  Keep the proven module-owned cvar contract at the edge.
 */
static inline qboolean bg_compat_pmove_prone_debug_trace_enabled(void)
{
    return cg_debugProneCheck.integer >= 2 ? qtrue : qfalse;
}

/* NOT_FROM_ORIGINAL_SOURCE: the client uses print-target value 3 (a macro:
 * a used static inline helper keeps an out-of-line copy). */
#define bg_compat_pmove_weapon_debug_target_none() 3

#endif
