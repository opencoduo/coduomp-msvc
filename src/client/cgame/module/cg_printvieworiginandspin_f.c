// Source: uo_cgame_mp_x86.dll 0x300172d0..0x3001730e
//
// Console debug-dump command: prints the current client view origin
// (cg.refdef.vieworg, the vec3 at 0x30487a90) and the animated view-effect yaw
// angle (cg.refdefViewAngles[1], the float at 0x30487acc), each truncated toward
// zero by MSVC's `_ftol2`, through the low-level print backend
// CG_Printf using the format "(%i %i %i) : %i\n".
//
// That is a SERVER sound routine; this body touches no sound API, no server, no
// alias table. It reads two client render/effect globals and prints them. The
// 0x3e size match is meaningless (sizes do not correspond across builds). The
// name below is role-derived from behavior (a viewpos-style state dump). The
// exact original CoD command symbol is not proven, so the name carries no
// address and is flagged provisional.
//
// ABI: no register/stack inputs are read (it has no prologue and no argument
// slots) and it returns void. `ADD ESP,0x14` at the tail is the caller-clean
// cleanup of the five 32-bit args CG_Printf was called with (cdecl
// varargs); it is a calling-convention detail, not source behavior. This is
// registered as a Cmd_* console-command callback, so it has no direct CALL site
// inside .text.

#include "client/cgame/globals.h"          /* cg.refdef.vieworg, cg.refdefViewAngles[1] */
#include "client/cgame/client_recovered.h" /* Q_rint, CG_Printf */

/*
 * Print format at .rdata 0x300769c0: "(%i %i %i) : %i\n".
 * Evidence order (last-pushed arg is read first by cdecl):
 *   FLD [0x30487acc]; CALL _ftol2             -> effectSpinAngle truncated (pushed last)
 *   FLD [0x30487a98]; PUSH; CALL _ftol2       -> refdefViewOrg.z truncated
 *   FLD [0x30487a94]; PUSH; CALL _ftol2       -> refdefViewOrg.y truncated
 *   FLD [0x30487a90]; PUSH; CALL _ftol2       -> refdefViewOrg.x truncated
 *   PUSH (x); PUSH format; CALL CG_Printf
 * so the printed arguments are (x, y, z, effectSpinAngle) in that order.
 */
void CG_Viewpos_f(void)
{
    /* Right-to-left argument evaluation gives the retail _ftol2 order spin,z,y,x. */
    CG_Printf("(%i %i %i) : %i\n", (int)cg.refdef.vieworg[0], (int)cg.refdef.vieworg[1],
                     (int)cg.refdef.vieworg[2], (int)cg.refdefViewAngles[1]);
}
