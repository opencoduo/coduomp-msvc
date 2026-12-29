#include "bg_pmove.h"



#include <math.h>
#include <stdint.h>

#define PM_JUMP_SLOWDOWN_WINDOW_MS 1800
#define PM_JUMP_SCALE_SATURATE_MS 1700
#define PM_JUMP_SCALE_MAX 2.5f
#define PM_JUMP_SCALE_SLOPE 0.00088235294f
#define PM_JUMP_SCALE_BASE 1.0f

// Sources: uo_cgame_mp_x86.dll 0x30008c70..0x30008cf8,
//          uo_game_mp_x86.dll  0x20008a20..0x20008aa8,
//          game.mp.uo.i386.so  RVA 0x00024380..0x00024482
//
// The behavior is a jump launch.
//
// Resolved name: PM_Jump. Evidence, all from the machine code:
//   * The function operates on the BG pmove context pm (0x30539850) and
//     dereferences pm->ps, the server playerState_s (playerState_t).
//   * It sets ps->groundEntityNum (+0x58) to 1023 == ENTITYNUM_NONE, the canonical
//     "leave the ground" write of a jump.
//   * It computes ps->velocity[2] (+0x28) = sqrt( gravity * 2 * jumpHeight ), the
//     standard launch-speed formula v = sqrt(2*g*h). gravity is ps->gravity (+0x40,
//     FILD as a signed int); jumpHeight is the sole float argument (the caller at
//     0x30008d6d pushes 0x421c0000 == 39.0f). ps->velocity[2] is +0x20+8.
//   * It resets ps->pmTime (+0x10) to 0 and OR-sets the pmove flags (+0x0c) with
//     PMF_WALLJUMP|PMF_JUMP_HELD (0x2000|0x8).
//   * It records the take-off height: ps->jumpOriginZ (+0x6c) = ps->psOrigin[2]
//     (+0x1c == +0x14+8).
// The caller (0x30008d00) is the jump-eligibility gate (checks time-since-ground
// >= 500, ground/lean state, then calls this to perform the jump), consistent with
// a Quake3/CoD PM_CheckJump -> PM_Jump split. Exact source name is highly likely
// PM_Jump; kept with this note rather than an address-shaped symbol.
//
// Fatigue scaling: when PMF_WALLJUMP (0x2000) is already set on entry (the
// player jumped recently), the launch energy (gravity*2*jumpHeight) is divided by a
// fatigue divisor derived from ps->pmTime (+0x10, an int) BEFORE the sqrt, reducing
// jump height. The compiler inlines the adjacent PM_GetJumpFactor body here; its
// piecewise map is:
//   pmTime >  1800        -> no division (full jump)
//   1700 <= pmTime <= 1800 -> divide by 2.5
//   pmTime <  1700        -> divide by (pmTime * 0.00088235294f + 1.0f)
// The 0.00088235294f constant is 1.5/1700 (linear ramp from 1.0 at pmTime==0 up to
// ~2.5 at pmTime==1700). Constants read from .rdata: 2.5f @0x3007be68,
// 0.00088235294f @0x3007be64, 1.0f @0x3007bce0.
//
// x87 stack order (proven against the bytes):
//   FILD  [gravity]           st0 = (float)(int)gravity
//   FLD   [jumpHeight arg]     st1=gravity, st0=jumpHeight
//   FADD  ST0,ST0             st0 = jumpHeight+jumpHeight = 2*jumpHeight
//   FMULP                     st0 = gravity * (2*jumpHeight)
//   (optional) FDIVP by divisor
//   FSQRT                     st0 = sqrt(...)
//   FSTP  [velocity[2]]
//
// Three adjacent pmove globals (0x305395ac/b0/b4) are zeroed together on entry.
// Their exact source names are unresolved: 0x305395ac is used as a pointer (null-
// checked at 0x30008470 and 0x30009661), the other two are scalar pmove state; all
// three are reset by several pmove routines. They are left as their existing
// mechanical symbols (the exporter's owner= labels on them are wrong, as this
// reconstruction proves, but resolving their real identity needs more pmove
// reconstruction than this unit's budget). No alias is introduced.
//
// ABI: __cdecl, single float arg (caller pushes then `add esp,4`); RET with no
// immediate. EBP is not used; the lone PUSH ESI/POP ESI is register preservation.


void PM_Jump(float jumpHeight)
{
    float launchEnergy;

    /* Leaving the ground clears the pmove-locals ground state, as PM_GroundTrace's
     * ground-miss path does: pml.groundPlane, pml.groundLiftFlag, pml.walking. */
    pml.groundPlane = 0;
    pml.groundLiftFlag = 0;
    pml.walking = 0;

    pm->ps->groundEntityNum = ENTITYNUM_NONE;

    /* The Linux game's statement shape (0x24380): every access through
     * pm->ps, one launchEnergy local, one `&&` test around the inlined
     * PM_GetJumpFactor. The energy stays on the x87 stack through the divide
     * and FSQRT; the velocity store is the only rounding. */
    launchEnergy = (jumpHeight + jumpHeight) * pm->ps->gravity;
    if ((pm->ps->playerStateFlags & PMF_WALLJUMP) != 0 && pm->ps->pmTime <= PM_JUMP_SLOWDOWN_WINDOW_MS) {
        launchEnergy /= PM_GetJumpFactor();
    }

    pm->ps->velocity[2] = (float)sqrt((double)launchEnergy);

    pm->ps->playerStateFlags |= (PMF_WALLJUMP | PMF_JUMP_HELD);
    pm->ps->pmTime = 0;
    pm->ps->jumpOriginZ = pm->ps->psOrigin[2];
}
