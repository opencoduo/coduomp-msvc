// Source: uo_cgame_mp_x86.dll 0x3000aa70..0x3000b003
//
// PM_ViewHeightAdjust - update the player-state floating viewheight toward its
// integer stance target. Handles the four machine-code-resident easing tables,
// mid-transition reversals, and the optional table-driven horizontal velocity
// adjustment. No arguments; operates on pm/pml globals. Name is from
// the same-module PPC bank. The CanDamage size guess is rejected.
// Windows game 0x2000a830 is instruction-identical to Windows cgame
// 0x3000aa70 apart from relocations; both Mac modules retain the same name and
// 0x74c-byte body size.

#include "bg_pmove.h"

#include "math/q_math.h"

#include <math.h>
#pragma intrinsic(fabs)


enum {
    VIEWHEIGHT_PERCENT_MAX = 100
};

void PM_ViewHeightAdjust(void)
{
    pmove_t *move = pm;
    playerState_t *ps = move->ps;
    int32_t target = ps->viewHeightTarget;
    int32_t percent;
    float originAdjust;

    if (target == 0 || ps->viewHeightCurrent == 0.0f) {
        if (ps->pmType == PM_TYPE_SPECTATOR) {
            ps->viewHeightCurrent = 0.0f;
        } else {
            ps->viewHeightCurrent = (float)target;
        }
        return;
    }

    if (ps->viewHeightCurrent == target &&
        ps->viewHeightLerpTime == 0) {
        return;
    }

    percent = 0;
    if (target != ps->proneViewHeight &&
        target != ps->crouchViewHeight &&
        target != ps->standViewHeight) {
        ps->viewHeightLerpTime = 0;
        ps = move->ps; /* 0x3000aaf8 reload after clearing the lerp timer. */
        /* The target/current comparison is issued before this load. step stays
         * live in st0 through the branch-specific FADD/FSUBR. */
        if (ps->viewHeightTarget > ps->viewHeightCurrent) {
            ps->viewHeightCurrent += pml.frametime * 180.0f;
            ps = move->ps;
            if (ps->viewHeightTarget <= ps->viewHeightCurrent) {
                ps->viewHeightCurrent = (float)ps->viewHeightTarget;
            }
        } else {
            ps->viewHeightCurrent -= pml.frametime * 180.0f;
            ps = move->ps;
            if (ps->viewHeightTarget >= ps->viewHeightCurrent) {
                ps->viewHeightCurrent = (float)ps->viewHeightTarget;
            }
        }
        return;
    }

    if (ps->viewHeightLerpTime != 0) {
        int32_t lerpStartTime = ps->viewHeightLerpTime;
        int32_t lerpTarget = ps->viewHeightLerpTarget;
        int32_t lerpDown = ps->viewHeightLerpDown;
        int32_t duration = PM_GetViewHeightLerpTime(
            ps, lerpTarget, lerpDown);

        int32_t elapsed = move->command.commandTime - lerpStartTime;
        int32_t scaledElapsed = elapsed * VIEWHEIGHT_PERCENT_MAX;
        percent = scaledElapsed / duration;
        if (percent < 0) {
            percent = 0;
        } else if (percent > VIEWHEIGHT_PERCENT_MAX) {
            percent = VIEWHEIGHT_PERCENT_MAX;
        }

        if (percent == VIEWHEIGHT_PERCENT_MAX) {
        playerState_t *timePs;
        playerState_t *adjustPs;

            /* 0x3000abe6 fild [esp+0x18]; fstp [ecx+0xf8]: [esp+0x18] aliases the
             * spill of edi=[ecx+0x100] (viewHeightLerpTarget) at 0x3000ab9d, so the
             * binary sets viewHeightCurrent from viewHeightLerpTarget (+0x100), matching the
             * second lerp block's 100% case (fild [eax+0x100]). A prior pass used
             * `target` (viewHeightTarget, +0xf4) here. */
            ps->viewHeightCurrent = (float)lerpTarget;
            timePs = move->ps;
            timePs->viewHeightLerpTime = 0;
            adjustPs = move->ps;
            adjustPs->viewHeightLerpPosAdj = 0.0f;
        } else {
        float adjustmentDelta;

            if (lerpTarget == ps->proneViewHeight) {
                move->ps->viewHeightCurrent = PM_ViewHeightTableLerp(percent, pmViewHeightLerpProne, &originAdjust);
            } else if (lerpTarget == ps->crouchViewHeight) {
                if (lerpDown) {
                    move->ps->viewHeightCurrent = PM_ViewHeightTableLerp(percent, pmViewHeightLerpCrouchedRising, &originAdjust);
                } else {
                    move->ps->viewHeightCurrent = PM_ViewHeightTableLerp(percent, pmViewHeightLerpCrouchedFalling, &originAdjust);
                }
            } else {
                move->ps->viewHeightCurrent = PM_ViewHeightTableLerp(percent, pmViewHeightLerpStanding, &originAdjust);
            }
            ps = move->ps;
            /* FABS is on the 80-bit diff and FCOMP is against (double)0.05f
             * (0x3007c240 == 0.05f widened, so the value is 0.05f). The period
             * compiler's intrinsic fabs keeps the difference in x87. */
            adjustmentDelta = ps->viewHeightLerpPosAdj - originAdjust;
            if (fabs((double)adjustmentDelta) > 0.05f) {
            playerState_t *velocityYPs;
            playerState_t *velocityZPs;
            playerState_t *restoreXPs;
            playerState_t *restoreYPs;
            playerState_t *restoreZPs;
            playerState_t *publishPs;

                vec3_t savedVelocity;
                vec3_t direction;
                /* speed is one 80-bit chain (FSUB; optional FMUL 0.5f; FDIV
                 * pml.frametime) kept in st0 and rounded ONCE at FSTP [ESP+0x18]
                 * (0x3000accb) before the velocity rescale reloads it. */
                float speed;

                savedVelocity[0] = ps->velocity[0];
                speed = originAdjust - ps->viewHeightLerpPosAdj;
                savedVelocity[1] = ps->velocity[1];
                savedVelocity[2] = ps->velocity[2];
                if (ps->groundEntityNum == ENTITYNUM_NONE) {
                    speed *= 0.5f;
                }
                speed /= pml.frametime;
                direction[0] = pml.forward[0];
                direction[1] = pml.forward[1];
                direction[2] = 0.0f;
                /* FSTP float [ESP+0x18] retains speed across the call. */
                VectorNormalize(direction);
                ps->velocity[0] =
                    direction[0] * speed;
                velocityYPs = move->ps;
                velocityYPs->velocity[1] =
                    direction[1] * speed;
                velocityZPs = move->ps;
                velocityZPs->velocity[2] =
                    direction[2] * speed;
                PM_StepSlideMove(1);
                move = pm; /* 0x3000ad04 callback-boundary reload. */
                restoreXPs = move->ps;
                restoreXPs->velocity[0] = savedVelocity[0];
                restoreYPs = move->ps;
                restoreYPs->velocity[1] = savedVelocity[1];
                restoreZPs = move->ps;
                restoreZPs->velocity[2] = savedVelocity[2];
                publishPs = move->ps;
                publishPs->viewHeightLerpPosAdj = originAdjust;
            }
        }
    }

    ps = move->ps; /* 0x3000ad3a reload before reversal/new-transition handling. */
    if (ps->viewHeightLerpTime != 0) {
        if (ps->viewHeightTarget == ps->viewHeightLerpTarget) {
            return;
        }
        if (!((ps->viewHeightTarget < ps->viewHeightLerpTarget && ps->viewHeightLerpDown == 0) ||
              (ps->viewHeightTarget > ps->viewHeightLerpTarget && ps->viewHeightLerpDown != 0))) {
            return;
        }

        percent = VIEWHEIGHT_PERCENT_MAX - percent;
        move->ps->viewHeightLerpDown ^= 1;
        ps = move->ps;
        if (ps->viewHeightLerpDown != 0) {
            int32_t currentLerpTarget = ps->viewHeightLerpTarget;
            if (currentLerpTarget == ps->standViewHeight) {
                int32_t crouchHeight = ps->crouchViewHeight;
                ps->viewHeightLerpTarget = crouchHeight;
            } else if (currentLerpTarget == ps->crouchViewHeight) {
                int32_t proneHeight = ps->proneViewHeight;
                ps->viewHeightLerpTarget = proneHeight;
            }
        } else {
            int32_t currentLerpTarget = ps->viewHeightLerpTarget;
            if (currentLerpTarget == ps->proneViewHeight) {
                int32_t crouchHeight = ps->crouchViewHeight;
                ps->viewHeightLerpTarget = crouchHeight;
            } else if (currentLerpTarget == ps->crouchViewHeight) {
                int32_t standHeight = ps->standViewHeight;
                ps->viewHeightLerpTarget = standHeight;
            }
        }

        if (percent == VIEWHEIGHT_PERCENT_MAX) {
        playerState_t *timePs;
        playerState_t *adjustPs;

            playerState_t *heightPs = move->ps;
            heightPs->viewHeightCurrent = (float)heightPs->viewHeightLerpTarget;
            timePs = move->ps;
            timePs->viewHeightLerpTime = 0;
            adjustPs = move->ps;
            adjustPs->viewHeightLerpPosAdj = 0.0f;
            return;
        }

        {
        int32_t reversedLerpDown;
        int32_t reversedLerpTarget;
        int32_t duration;
        float reversedElapsed;
        int32_t elapsed;

            ps = move->ps; /* 0x3000ae2c reload before duration selection. */
            reversedLerpDown = ps->viewHeightLerpDown;
            reversedLerpTarget = ps->viewHeightLerpTarget;
            duration = PM_GetViewHeightLerpTime(
                ps, reversedLerpTarget, reversedLerpDown);
            reversedElapsed = (float)duration * percent;
            reversedElapsed *= 0.01f;
            elapsed = (int32_t)reversedElapsed;

            ps->viewHeightLerpTime = move->command.commandTime - elapsed;
            ps = move->ps;
            /* 0x3000ad97..0x3000ad9c already replaced percent with
             * 100-oldPercent; ESI passes that complemented value directly. */
            if (ps->viewHeightLerpTarget == ps->proneViewHeight) {
                (void)PM_ViewHeightTableLerp(percent, pmViewHeightLerpProne, &originAdjust);
            } else if (ps->viewHeightLerpTarget == ps->crouchViewHeight) {
                if (ps->viewHeightLerpDown) {
                    (void)PM_ViewHeightTableLerp(percent, pmViewHeightLerpCrouchedRising, &originAdjust);
                } else {
                    (void)PM_ViewHeightTableLerp(percent, pmViewHeightLerpCrouchedFalling, &originAdjust);
                }
            } else {
                (void)PM_ViewHeightTableLerp(percent, pmViewHeightLerpStanding, &originAdjust);
            }
            ps = move->ps;
            ps->viewHeightLerpPosAdj = originAdjust;
        }
        return;
    }

    target = ps->viewHeightTarget; /* 0x3000aecb uses the live target. */
    if (ps->viewHeightCurrent == target) {
        return;
    }

    ps->viewHeightLerpTime = move->command.commandTime;
    ps = move->ps;
    target = ps->viewHeightTarget;
    if (target == ps->proneViewHeight) {
    int32_t crouchHeight;

        ps->viewHeightLerpDown = 1;
        ps = move->ps;
        crouchHeight = ps->crouchViewHeight;
        if (crouchHeight < ps->viewHeightCurrent) {
            ps->viewHeightLerpTarget = crouchHeight;
        } else {
            ps->viewHeightLerpTarget = ps->proneViewHeight;
        }
    } else if (target == ps->crouchViewHeight) {
        if (target < ps->viewHeightCurrent) {
            ps->viewHeightLerpDown = 1;
        } else {
            ps->viewHeightLerpDown = 0;
        }
        ps = move->ps;
        ps->viewHeightLerpTarget = ps->crouchViewHeight;
    } else if (target == ps->standViewHeight) {
    int32_t crouchHeight;

        ps->viewHeightLerpDown = 0;
        ps = move->ps;
        crouchHeight = ps->crouchViewHeight;
        if (crouchHeight > ps->viewHeightCurrent) {
            ps->viewHeightLerpTarget = crouchHeight;
        } else {
            ps->viewHeightLerpTarget = ps->standViewHeight;
        }
    }
}
