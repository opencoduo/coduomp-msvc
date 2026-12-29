// Source: uo_cgame_mp_x86.dll 0x300291c0..0x30029204
//
// CG_FlameUpdateClientDamageClient — throttled per-client flame-damage notification to
// the server. For client `clientNum`, if at least 2000 ms have passed since this
// client's last flame-damage pain event, latch the current time and send the
// reliable client command va("fdc %i", painId) via cgame_syscall(0x18).
// This function reads cg.time, indexes the per-client
// cg_flameInfo array (stride 0xb8) by clientNum, does a 2000ms throttle on
// the .lastPainTime field, and forwards a formatted "fdc %i" reliable command to
// the server through the cgame VM trap (id 0x18 = CG_SEND_CLIENT_COMMAND). Named
// by the Mac PowerPC traceback symbol, whose body has the same throttle, store
// and command.
// "fdc" is the reliable-command verb this cgame sends for flame damage.
//
// ABI: register (fastcall-style) arguments — clientNum in EAX, painId in ECX; no
// incoming stack arguments. `RET` with no immediate, so the caller cleans (there
// are no stack args to clean). The sole caller (0x300268c1) loads EAX from a
// client-number field and ECX from its own local before the CALL.
//
// THROTTLE / SIGNEDNESS: the compare is signed 32-bit. EDI=lastPainTime,
// ESI=cg.time-2000 (0x300291d4 LEA ESI,[cg.time-0x7d0]); JG skips the send when
// lastPainTime > cg.time - 2000. So the send fires only when
// lastPainTime <= cg.time - 2000, i.e. at least 2000 ms have elapsed. cg.time is
// read as a 32-bit value; the subtraction and compare are signed like the sibling
// "score" throttle in CG_DrawScoreboard (0x30037d90).

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

/* ms between successive flame-damage notifications for one client (LEA cg.time-0x7d0). */
enum { CG_FLAME_DAMAGE_COMMAND_INTERVAL = 2000 };

void CG_FlameUpdateClientDamageClient(int32_t clientNum, int32_t painId)
{
    /* Retail indexes cg_flameInfo[clientNum].field directly (folded absolute
     * displacement), not through an element pointer. */
    if (cg_flameInfo[clientNum].lastPainTime > cg.time - CG_FLAME_DAMAGE_COMMAND_INTERVAL) {
        return;
    }

    cg_flameInfo[clientNum].lastPainTime = cg.time;
    cg_flameInfo[clientNum].painCounter = painId;

    trap_SendClientCommand(va("fdc %i", painId));
}
