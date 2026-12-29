// Sources: uo_cgame_mp_x86.dll 0x30008410..0x300085ce,
//          uo_game_mp_x86.dll  0x200081c0..0x2000837e,
//          game.mp.uo.i386.so  RVA 0x0002342d..0x0002379e
//
// PM_Friction — the CoD:UO pmove velocity-friction step (Quake3
// movement.c PM_Friction lineage). Operates on the global pmove context
// pm (0x30539850): move = pm, ps = move->ps.
// That is REJECTED: this body performs no angle
// math whatsoever — it reads playerState velocity, forms a speed, accumulates a
// friction "drop", and rescales velocity. That is exactly PM_Friction. The
// same-module PPC bank lists a PM_Friction whose *size* (0x288) differs; per the
// worker contract sizes do not correspond across builds and are ignored — the
// name is adopted from proven behavior, not size.
//
// ABI: __cdecl, no source arguments (all state comes from the global pmove
// context). The SUB ESP,8 frame holds two 4-byte float spill locals at [ESP+8]
// (`speed`) and [ESP+0xc] (`control` / scratch). Plain RET; PUSH/POP EBX,ESI are
// register preservation.
//
// x87 note: the whole body is x87 stack arithmetic. Each C expression below is
// written to preserve the exact instruction order, operand widths (all single-
// precision float loads/stores), and the fcom/fnstsw/test-ah/jp compare idiom.
// A `TEST AH,0x5 ; JP taken` after `FCOM/FCOMP mem` means "ST0 >= mem" (parity of
// C0|C2 is even for greater/equal/unordered-none; odd only for the less-than
// case where C0=1); the JP-not-taken fall-through is the `ST0 < mem` branch.

#include <math.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#include "bg_pmove.h"

/* Friction tuning constants used by this step. Natural float forms of the
 * .rdata single-precision literals the machine code loads (raw hex kept for
 * traceability). Exact original source names are unresolved; named by role. */
enum { PM_STOPSPEED_MS = 100 };            /* speed floor for the "control" value */
/* pm_stopspeed (cgame 0x300715ec) and pm_friction (cgame 0x3007161c, game
 * 0x2006f5d4) are the Quake 3 named constants (bg_pmove.h). */
#define PM_LAND_STUN_FRICTION 0.3f         /* 0x3007bea0: reduced coefficient when
                                            * PMF_LAND_STUN (0x100) is set */
/* pm_spectatorfriction: extra drag for PM_TYPE_SPECTATOR (game 0x2006f5e0). */

/* Recently-jumped window: friction is boosted while ps->pmTime is within this
 * window (and PMF_WALLJUMP is set); past it the flag is dropped. */
enum { PM_JUMP_FRICTION_WINDOW_MS = 1800 };  /* compared as [EDX+0x10] > 0x708 */

/* waterlevel values above this (2/3 == waist/head submerged) skip ground friction
 * entirely (MOV AL,[ESI+0xf1]; CMP AL,1; JA). The byte is pm->waterlevel. */
enum { PM_FRICTION_WATERLEVEL_MAX = 1 };

#define PM_JUMP_FRICTION_SCALE_MAX 2.5f
#define PM_JUMP_FRICTION_SCALE_RAMP 1.5f
#define PM_JUMP_FRICTION_SCALE_BASE 1.0f
#define PM_JUMP_FRICTION_TIME_SCALE 0.00058823527f
enum { PM_JUMP_FRICTION_SCALE_SATURATE_MS = 1700 };

/* The two source-level helpers are retained as adjacent identical bodies in
 * both Windows DLLs (cgame 0x30008410/0x30008440, game
 * 0x200081c0/0x200081f0).  The optimized Windows jump body inlines the second;
 * Linux calls both at RVAs 0x0002342d and 0x0002348e. */
float PM_GetSlowdownFriction(void)
{
    if (pm->ps->pmTime >= PM_JUMP_FRICTION_SCALE_SATURATE_MS) {
        return PM_JUMP_FRICTION_SCALE_MAX;
    }
    return pm->ps->pmTime * PM_JUMP_FRICTION_SCALE_RAMP * PM_JUMP_FRICTION_TIME_SCALE + PM_JUMP_FRICTION_SCALE_BASE;
}

float PM_GetJumpFactor(void)
{
    if (pm->ps->pmTime >= PM_JUMP_FRICTION_SCALE_SATURATE_MS) {
        return PM_JUMP_FRICTION_SCALE_MAX;
    }
    return pm->ps->pmTime * PM_JUMP_FRICTION_SCALE_RAMP * PM_JUMP_FRICTION_TIME_SCALE + PM_JUMP_FRICTION_SCALE_BASE;
}

void PM_Friction(void)
{
    float speed;
    float drop;
    qboolean skipGroundFriction /* TEST [..],0x2; JNZ */
        ;
    uint8_t waterlevel;
    playerState_t *spectatorPs;
    float newspeed;

    pmove_t   *move = pm;                 /* ESI = [0x30539850] */
    playerState_t  *ps = move->ps;                     /* EDX = [ESI] */
    /* pml.walking on-ground gate (0x305395ac). Only READ here (compared != 0);
     * loaded once into ECX at entry (0x30008470). Resolved to pml.walking (see
     * globals.h) — the pmove locals flag that the player is on a walkable ground
     * plane this frame. */
    int32_t            walking = pml.walking;

    /* speed = length of {vx, vy, vc}, where vc is velocity[2] normally, but is
     * substituted by 0.0f while pml.walking is set (0x30008490..0x30008494 FSTP
     * ST0; FLD 0.0f), i.e. the Q3 PM_Friction "vec[2]=0 on ground" idiom.
     * The three velocity components are loaded once (FLD +0x20/+0x24/+0x28). */
    float vx = ps->velocity[0];
    float vy = ps->velocity[1];
    float vc = ps->velocity[2];
    if (walking != 0) {
        vc = 0.0f;                                         /* 0.0f @ 0x3007bcec */
    }

    /* FLD ST0; FMUL ST1; FLD ST2; FMUL ST3; FADDP; FLD ST3; FMUL ST4; FADDP;
     * FSQRT — vc*vc + vy*vy + vx*vx, then sqrt. FSQRT (0x300084aa) leaves an
     * 53-bit result that FST-keep (0x300084b2) rounds to float for [ESP+8] while
     * the FCOMP below tests the unrounded chain still in ST0. The period
     * compiler retains float-expression excess precision under the game's
     * x87 control word, with a separate float stack home. */
    /* Written as the C++ <math.h> sqrtf body spells it, parenthesized
     * whole: MSVC then keeps the root on the x87 stack (FSTP ST(3), then the
     * float store), as retail; the unparenthesized cast stores the root first. */
    speed = ((float)sqrt((double)(vx * vx + vy * vy + vc * vc)));           /* FST float [ESP+8] */

    /* if (speed < 1.0f) { VectorClear(velocity); return; }  (0x300084b6 FCOMP
     * against 1.0f @ 0x3007bce0; JP-not-taken == speed < 1.0f). The FCOMP consumes
     * the unrounded 53-bit sqrt result, not the rounded [ESP+8] copy. */
    if (speed < 1.0f) {
        ps->velocity[2] = 0.0f;                              /* MOV [EDX+0x28],0 */
        ps->velocity[1] = 0.0f;                              /* MOV [EDX+0x24],0 */
        ps->velocity[0] = 0.0f;                              /* MOV [EDX+0x20],0 */
        return;
    }

    /* drop starts at 0.0f (FLD 0.0 @ 0x3007bcec). Ground-friction accumulation is
     * only performed when the player is eligible; each disqualifier below leaves
     * drop == 0 and jumps to the hasDObj/spectator terms at 0x3000855a.
     * drop uses a live x87 carrier: the DLL carries it in ST0 across the entire body
     * (branch factor, *pml.frametime*5.5, +=water, +=spectator, up to the FSUBR at
     * 0x30008595) with NO intervening float store. The period compiler keeps
     * this float local in x87 through those operations. */
    drop = 0.0f;

    skipGroundFriction =
        ((uint8_t)move->waterlevel > PM_FRICTION_WATERLEVEL_MAX) || /* CMP AL,1; JA */
        (walking == 0) ||                                     /* CMP ECX,EBX; JZ */
        ((pml.groundTrace.surfaceFlags & SURF_SLICK) != 0);

    if (!skipGroundFriction) {
        /* 0x300084ef performs this load only after all three earlier ground-
         * friction gates pass. Keep it inside the gate rather than speculatively
         * reading the state word on paths that jump directly to water drag. */
        /* MOV ECX,[EDX+0xc] supplies the following flag tests. */
        if ((move->ps->playerStateFlags & PMF_NO_GROUNDFRICTION) == 0) { /* TEST CH,0x2; JNZ */

            /* control = max(speed, PM_STOPSPEED) (0x300084f9 FCOMP 100.0f; the
             * JP-taken path == speed >= 100 keeps speed, else loads 100.0f). */
            float control = (speed < pm_stopspeed) ? pm_stopspeed : speed;

            /* Select the friction coefficient by playerState flags. */
            if (move->ps->playerStateFlags & PMF_LAND_STUN) { /* TEST CH,0x1; JZ */
                /* reduced-traction friction */
                drop = control * PM_LAND_STUN_FRICTION;     /* FMUL 0.3f */
            } else if (move->ps->playerStateFlags & PMF_WALLJUMP) { /* TEST CH,0x20; JZ */
                if (move->ps->pmTime <= PM_JUMP_FRICTION_WINDOW_MS) { /* CMP [EDX+0x10],0x708; JG skips ramp */
                    /* Within the window: scale friction up by the jump-time ramp. */
                    drop = PM_GetSlowdownFriction() * control; /* CALL 0x30008410; FMUL [ESP+0xc] */
                } else {
                    /* Recently-jumped window has elapsed: drop the jumped flag and
                     * clear the take-off-height latch; friction reverts to base. */
                    move->ps->playerStateFlags &= ~(uint32_t)PMF_WALLJUMP; /* AND [EDX+0xc],0xffffdfff */
                    move->ps->jumpOriginZ = 0;               /* MOV [EAX+0x6c],0 (EAX=[ESI]) */
                    drop = control;
                }
            } else {
                drop = control;
            }

            /* drop *= pml.frametime * PM_FRICTION (0x3000854e/0x30008554). */
            drop = drop * pml.frametime * pm_friction;
        }
    }

    /* Additional drag proportional to the water depth (swim drag grows with how
     * deep the player is submerged). drop += (float)waterlevel * pml.frametime *
     * speed. Only applied when waterlevel != 0 (0x3000855a CMP AL,BL; JZ). */
    waterlevel = move->waterlevel;                     /* MOV AL,[ESI+0xf1] */
    if (waterlevel != 0) {
        drop += (float)waterlevel * pml.frametime * speed;
    }

    /* Spectator movement gets extra friction: drop += pml.frametime*speed*5.0. */
    spectatorPs = move->ps;                     /* 0x3000857b reload [ESI] */
    if (spectatorPs->pmType == PM_TYPE_SPECTATOR) {          /* CMP [EAX+0x4],4; JNZ */
        drop += pml.frametime * speed * pm_spectatorfriction;
    }

    /* newspeed = speed - drop; if (newspeed < 0) newspeed = 0; (0x30008595 FSUBR
     * mem - ST0, then FCOM against 0.0f). newspeed stays live in x87: the DLL keeps it
     * in st0 through the FCOM, the max-with-0, the FDIV [ESP+8] and into the three
     * velocity FMULs — no float store until each velocity component is written. */
    newspeed = speed - drop;
    if (newspeed < 0.0f) {
        newspeed = 0.0f;                                     /* FLD 0.0f @ 0x3007bcec */
    }

    /* newspeed /= speed; VectorScale(velocity, newspeed, velocity). */
    newspeed = newspeed / speed;                             /* FDIV [ESP+8] */
    ps->velocity[0] = newspeed * ps->velocity[0];            /* FLD ST0; FMUL [EDX+0x20]; FSTP */
    ps->velocity[1] = newspeed * ps->velocity[1];            /* FLD ST0; FMUL [EDX+0x24]; FSTP */
    ps->velocity[2] = newspeed * ps->velocity[2];            /* FMUL [EDX+0x28]; FSTP */
}

#ifdef __cplusplus
}
#endif
