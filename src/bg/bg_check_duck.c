// Source: uo_cgame_mp_x86.dll 0x3000b010..0x3000b941
//         uo_game_mp_x86.dll  0x2000add0..0x2000b701
//         game.mp.uo.i386.so  RVA 0x00027e16..0x0002937c
//
// PM_CheckDuck -- update prone/crouch state, collision bounds, view height, and
// the prone ground-pitch offsets for the current pmove. The identity is proved by
// the same-module PPC symbol and the body. The two Windows bodies have the same 637-instruction graph
// after relocation normalization. Their only semantic instruction difference
// is the module-owned prone-debug threshold, selected directly for game here.
// Supporting Mac cgame/game symbols independently name equal-size
// 0xb58-byte PM_CheckDuck bodies at code offsets 0x5ba0 and 0x6480.

#include "bg_pmove.h"

#include "bg_animation.h"
#include "bg_player_state.h"
#include "bg_pmove_services.h"
#include "bg_weapon.h"
#include "math/q_math.h"

#include <stdint.h>

enum {
    PM_EVENT_PRONE_BLOCKED_ALT = 142,
    PM_EVENT_PRONE_BLOCKED = 143,
    PM_EVENT_STANCE_RAISE_BLOCKED = 144,
    PM_VIEWHEIGHT_PRONE_LERP_TIME = 1800
};

void PM_CheckDuck(void)
{
    trace_t trace;
    vec3_t end;
    float pitchDelta;
    qboolean wasProne;
    effectiveStance_t stance;
    playerState_t *ps;

    pm->weaponAnimscriptEnabled = qfalse;
    if (pm->ps->pmType == PM_TYPE_SPECTATOR) {
        pm->mins[0] = -8.0f;
        pm->mins[1] = -8.0f;
        pm->mins[2] = -8.0f;
        pm->maxs[0] = 8.0f;
        pm->maxs[1] = 8.0f;
        pm->maxs[2] = 16.0f;
        pm->ps->playerStateFlags &= ~(PMF_PRONE | PMF_DUCKED);
        if (pm->command.wbuttons & PM_WBUTTON_PRONE) {
            pm->command.wbuttons &= (uint8_t)~PM_WBUTTON_PRONE;
            BG_AddPredictableEventToPlayerstate(PM_EVENT_PRONE_BLOCKED_ALT, 0, pm->ps);
        }
        pm->trace = pm->trace3;
        pm->ps->entityStateFlags |= EF_STANCE_VALID;
        pm->ps->viewHeightTarget = 0;
        pm->ps->viewHeightCurrent = 0.0f;
        return;
    }

    wasProne = (pm->ps->playerStateFlags & PMF_PRONE) != 0;
    pm->mins[0] = pm->ps->playerMins[0];
    pm->mins[1] = pm->ps->playerMins[1];
    pm->maxs[0] = pm->ps->playerMaxs[0];
    pm->maxs[1] = pm->ps->playerMaxs[1];
    pm->mins[2] = pm->ps->playerMins[2];

    if (pm->ps->pmType >= PM_TYPE_DEAD) {
        pm->maxs[2] = pm->ps->playerMaxs[2];
        pm->ps->viewHeightTarget = pm->ps->deadViewHeight;
        pm->trace = (pm->ps->playerStateFlags & PMF_PRONE) ? pm->trace2 : pm->trace3;
        pm->ps->entityStateFlags |= EF_STANCE_VALID;
        PM_ViewHeightAdjust();
        return;
    }

    if (pm->ps->entityStateFlags & EF_RESTRICTED_MASK) {
        if ((pm->ps->entityStateFlags & EF_FORCE_PRONE) && !(pm->ps->entityStateFlags & EF_FORCE_CROUCH)) {
            pm->ps->playerStateFlags |= PMF_PRONE;
            pm->ps->playerStateFlags &= ~PMF_DUCKED;
        } else if ((pm->ps->entityStateFlags & EF_FORCE_CROUCH) && !(pm->ps->entityStateFlags & EF_FORCE_PRONE)) {
            pm->ps->playerStateFlags |= PMF_DUCKED;
            pm->ps->playerStateFlags &= ~PMF_PRONE;
        } else {
            pm->ps->playerStateFlags &= ~(PMF_PRONE | PMF_DUCKED);
        }
    } else if (!(pm->ps->playerStateFlags & PMF_FOLLOW) &&
               (!(pm->ps->playerStateFlags & PMF_ADS) ||
                BG_GetInfoForWeapon(pm->ps->currentWeapon)->weaponClass != WEAPCLASS_LMG)) {
        if ((pm->ps->playerStateFlags & PMF_LADDER) && (pm->command.wbuttons & PM_WBUTTON_STANCE_MASK)) {
            pm->command.wbuttons &= (uint8_t)~PM_WBUTTON_STANCE_MASK;
            BG_AddPredictableEventToPlayerstate(PM_EVENT_PRONE_BLOCKED_ALT, 0, pm->ps);
        }
        if (pm->command.wbuttons & PM_WBUTTON_PRONE) {
            if ((pm->ps->playerStateFlags & PMF_PRONE) ||
                (pm->ps->groundEntityNum != ENTITYNUM_NONE && pm->waterlevel == 0 &&
                 BG_CheckProne(pm->ps->psClientNum, pm->ps->psOrigin, pm->maxs[0], 30.0f,
                               pm->ps->viewAngles[1], &pm->ps->torsoHeight, &pm->ps->torsoPitch,
                               &pm->ps->waistPitch, qfalse, qtrue, NULL, pm->trace3,
                               pm->trace2, qfalse, 60.0f, pm->entityType))) {
                /* 0x3000b2a8: the compiler reloads pm after BG_CheckProne. */
                pm->ps->playerStateFlags |= PMF_PRONE;
                pm->ps->playerStateFlags &= ~PMF_DUCKED;
            } else if (pm->ps->groundEntityNum != ENTITYNUM_NONE) {
                pm->ps->playerStateFlags |= PMF_PRONE_BLOCKED;
                if (!(pm->command.wbuttons & PM_WBUTTON_STANCE_LATCH)) {
                    if (pm->ps->playerStateFlags & PMF_DUCKED) {
                        BG_AddPredictableEventToPlayerstate(PM_EVENT_PRONE_BLOCKED, 0, pm->ps);
                    } else {
                        BG_AddPredictableEventToPlayerstate(PM_EVENT_PRONE_BLOCKED_ALT, 0, pm->ps);
                    }
                }
            }
        } else if (pm->command.wbuttons & PM_WBUTTON_CROUCH) {
            if (pm->ps->playerStateFlags & PMF_PRONE) {
                pm->maxs[2] = bg_crouchMaxsZ;
                pm->trace3(&trace, pm->ps->psOrigin, pm->mins, pm->maxs, pm->ps->psOrigin,
                           pm->ps->psClientNum, pm->traceMask & ~CONTENTS_BODY);
                /* 0x3000b345: unconditional callback reload. */
                if (!trace.allsolid) {
                    pm->ps->playerStateFlags &= ~PMF_PRONE;
                    pm->ps->playerStateFlags |= PMF_DUCKED;
                } else if (!(pm->command.wbuttons & PM_WBUTTON_STANCE_LATCH)) {
                    BG_AddPredictableEventToPlayerstate(PM_EVENT_STANCE_RAISE_BLOCKED, 0, pm->ps);
                }
            } else {
                pm->ps->playerStateFlags |= PMF_DUCKED;
            }
        } else if (pm->ps->playerStateFlags & PMF_PRONE) {
            pm->maxs[2] = pm->ps->playerMaxs[2];
            pm->trace3(&trace, pm->ps->psOrigin, pm->mins, pm->maxs, pm->ps->psOrigin,
                       pm->ps->psClientNum, pm->traceMask & ~CONTENTS_BODY);
            /* 0x3000b3b8: unconditional callback reload. */
            if (!trace.allsolid) {
                pm->ps->playerStateFlags &= ~(PMF_PRONE | PMF_DUCKED);
            } else {
                pm->maxs[2] = bg_crouchMaxsZ;
                pm->trace3(&trace, pm->ps->psOrigin, pm->mins, pm->maxs, pm->ps->psOrigin,
                           pm->ps->psClientNum, pm->traceMask & ~CONTENTS_BODY);
                /* 0x3000b40c: unconditional callback reload. */
                if (!trace.allsolid) {
                    pm->ps->playerStateFlags &= ~PMF_PRONE;
                    pm->ps->playerStateFlags |= PMF_DUCKED;
                } else if (!(pm->command.wbuttons & PM_WBUTTON_STANCE_LATCH)) {
                    BG_AddPredictableEventToPlayerstate(PM_EVENT_STANCE_RAISE_BLOCKED, 0, pm->ps);
                }
            }
        } else if (pm->ps->playerStateFlags & PMF_DUCKED) {
            pm->maxs[2] = pm->ps->playerMaxs[2];
            pm->trace3(&trace, pm->ps->psOrigin, pm->mins, pm->maxs, pm->ps->psOrigin,
                       pm->ps->psClientNum, pm->traceMask & ~CONTENTS_BODY);
            /* 0x3000b463: unconditional callback reload. */
            if (!trace.allsolid) {
                pm->ps->playerStateFlags &= ~PMF_DUCKED;
            } else if (!(pm->command.wbuttons & PM_WBUTTON_STANCE_LATCH)) {
                /* 0x3000b472..0x3000b4a1: standing up from crouch is blocked;
                 * append event 143 (parm 0) when the stance latch is clear. */
                BG_AddPredictableEventToPlayerstate(PM_EVENT_PRONE_BLOCKED, 0, pm->ps);
            }
        }
    }

    /* 0x3000b4a7: path join reload. */
    if (!pm->ps->viewHeightLerpTime) {
        if (pm->ps->playerStateFlags & PMF_PRONE) {
            if (pm->ps->viewHeightTarget == pm->ps->standViewHeight) {
                pm->ps->viewHeightTarget = pm->ps->crouchViewHeight;
            } else {
                /* Retail cgame enables this trace for debug values >= 2
                 * (0x3000b4e2 JL); the game twin tests exactly 2. */
#ifdef BG_PM_PRONE_DEBUG_TRACE_ENABLED
                if (BG_PM_PRONE_DEBUG_TRACE_ENABLED()) {
#else
                if (bg_debugProneCheck.integer == 2) {
#endif
                    BG_CheckProne(pm->ps->psClientNum, pm->ps->psOrigin, pm->maxs[0], 30.0f,
                                  pm->ps->viewAngles[1], NULL, NULL, NULL, qfalse,
                                  pm->ps->groundEntityNum != ENTITYNUM_NONE, NULL, pm->trace3,
                                  pm->trace2, qfalse, 60.0f, pm->entityType);
                    /* 0x3000b542: reload after BG_CheckProne. */
                }
                if (pm->ps->viewHeightTarget != pm->ps->proneViewHeight) {
                    pm->ps->viewHeightTarget = pm->ps->proneViewHeight;
                    pm->weaponAnimscriptEnabled = qtrue;
                    if (pm->ps->weaponState != WEAPON_STATE_DEPLOYING && pm->ps->weaponState != WEAPON_STATE_BREAKING_DOWN) {
                        BG_PlayAnim(pm->ps, 0, ANIM_BP_TORSO, 0, qfalse, qtrue, qtrue);
                    }
                    pm->ps->playerStateFlags |= PMF_WALLJUMP;
                    pm->ps->pmTime = PM_VIEWHEIGHT_PRONE_LERP_TIME;
                }
            }
        } else if (pm->ps->viewHeightTarget == pm->ps->proneViewHeight) {
            pm->ps->viewHeightTarget = pm->ps->crouchViewHeight;
            pm->weaponAnimscriptEnabled = qtrue;
            if (pm->ps->weaponState != WEAPON_STATE_DEPLOYING && pm->ps->weaponState != WEAPON_STATE_BREAKING_DOWN) {
                BG_PlayAnim(pm->ps, 0, ANIM_BP_TORSO, 0, qfalse, qtrue, qtrue);
            }
        } else {
            /* 0x3000b5f8..0x3000b610: no crouchViewHeight guard; the select
             * runs whenever viewHeightTarget != proneViewHeight. */
            if (pm->ps->playerStateFlags & PMF_DUCKED) {
                pm->ps->viewHeightTarget = pm->ps->crouchViewHeight;
            } else {
                pm->ps->viewHeightTarget = pm->ps->standViewHeight;
            }
        }
    }

    PM_ViewHeightAdjust();
    /* 0x3000b61b: callback-boundary reload. */
    stance = PM_GetEffectiveStance(pm->ps);
    if (stance == EFFECTIVE_STANCE_PRONE) {
        /* 0x3000b63d..0x3000b67c: prone viewheight selects a 50/30-unit hull,
         * turns prone eflag 0x40 on and crouch eflag 0x20 off. */
        if (!(pm->ps->playerStateFlags & (PMF_PRONE | PMF_DUCKED))) {
            pm->maxs[2] = pm->ps->playerMaxs[2];
        } else if (pm->ps->playerStateFlags & PMF_DUCKED) {
            pm->maxs[2] = bg_crouchMaxsZ;
        } else {
            pm->maxs[2] = 30.0f;
        }
        pm->ps->entityStateFlags |= EF_PRONE;
        pm->ps->entityStateFlags &= ~EF_CROUCHING;
    } else if (stance == EFFECTIVE_STANCE_CROUCH) {
        /* 0x3000b680..0x3000b6ad: crouched viewheight uses a 50-unit hull when
         * a stance bit is set; crouch eflag 0x20 is on and prone eflag 0x40 off. */
        if (!(pm->ps->playerStateFlags & (PMF_PRONE | PMF_DUCKED))) {
            pm->maxs[2] = pm->ps->playerMaxs[2];
        } else {
            pm->maxs[2] = bg_crouchMaxsZ;
        }
        pm->ps->entityStateFlags |= EF_CROUCHING;
        pm->ps->entityStateFlags &= ~EF_PRONE;
    } else {
        pm->maxs[2] = pm->ps->playerMaxs[2];
        pm->ps->entityStateFlags &= ~(EF_CROUCHING | EF_PRONE);
    }

    if (pm->ps->playerStateFlags & PMF_PRONE) {
        pm->trace = pm->trace2;
        pm->ps->entityStateFlags |= EF_STANCE_VALID;
        if (!wasProne) {
            vec3_t start;
            if (pm->command.forwardmove || pm->command.rightmove) {
                pm->ps->playerStateFlags &= ~PMF_PRONE_MOVEMENT_OVERRIDE;
                PM_ClearAimDownSightFlag();
            }
            ps = pm->ps;
            start[0] = ps->psOrigin[0];
            start[1] = ps->psOrigin[1];
            start[2] = ps->psOrigin[2];
            start[2] += 10.0f;
            pm->trace2(&trace, ps->psOrigin, pm->mins, pm->maxs, start,
                       ps->psClientNum, pm->traceMask & ~CONTENTS_BODY);
            start[0] = trace.endpos[0];
            start[1] = trace.endpos[1];
            start[2] = trace.endpos[2];

            /* 0x3000b77d: reload after the upward trace. */
            pm->trace2(&trace, start, pm->mins, pm->maxs, pm->ps->psOrigin,
                       pm->ps->psClientNum, pm->traceMask & ~CONTENTS_BODY);
            /* 0x3000b7bf: reload after the return trace. */
            pm->ps->psOrigin[0] = trace.endpos[0];
            pm->ps->psOrigin[1] = trace.endpos[1];
            pm->ps->psOrigin[2] = trace.endpos[2];

            /* 0x3000b7df..0x3000b7e7: seed the prone yaw baseline from the current
             * view yaw on prone entry. */
            pm->ps->proneDirection = pm->ps->viewAngles[1];
            end[0] = pm->ps->psOrigin[0];
            end[1] = pm->ps->psOrigin[1];
            end[2] = pm->ps->psOrigin[2];
            end[2] -= 0.25f;
            pm->trace2(&trace, pm->ps->psOrigin, pm->mins, pm->maxs, end,
                       pm->ps->psClientNum, pm->traceMask & ~CONTENTS_BODY);

            /* 0x3000b855..0x3000b868: TEST AH,0x5; JP selects zero on startsolid
             * or fraction >= 1.0; the normal projection requires fraction < 1.0. */
            if (!trace.startsolid && trace.fraction < 1.0f) {
                /* 0x3000b86a: reload before pitch projection. */
                pm->ps->proneDirectionPitch = PitchForYawOnNormal(pm->ps->proneDirection, trace.normal);
            } else {
                /* 0x3000b890: reload for the zero-pitch store. */
                pm->ps->proneDirectionPitch = 0.0f;
            }

            ps = pm->ps;
            pitchDelta = AngleDelta(ps->proneDirectionPitch, ps->viewAngles[0]);
            /* 0x3000b8c4/0x3000b8ee: both clamp compares are strict; at exactly
             * +/-45 the targetPitch copy is taken. */
            if (pitchDelta < -45.0f) {
                ps->proneTorsoPitch = ps->viewAngles[0] - 45.0f;
            } else if (pitchDelta > 45.0f) {
                ps->proneTorsoPitch = ps->viewAngles[0] + 45.0f;
            } else {
                ps->proneTorsoPitch = ps->proneDirectionPitch;
            }
        }
    } else {
        pm->trace = pm->trace3;
        pm->ps->entityStateFlags |= EF_STANCE_VALID;
    }
}
