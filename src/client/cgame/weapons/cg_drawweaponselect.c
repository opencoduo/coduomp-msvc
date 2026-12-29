// Source: uo_cgame_mp_x86.dll 0x30046bb0..0x3004736e
//
// CG_DrawWeaponSelect - draw the weapon-selection HUD strip: one icon per
// occupied inventory slot (slots 7..1, right to left from x=632), each slot
// expanding while current and collapsing otherwise. The current slot also
// shows its alt-fire chain below the strip, sliding between the rows pos[]
// while cg_weaponSelectTransition decays toward zero after an alt switch.

#include "../client_recovered.h"

#include <math.h>

enum {
    WEAPON_SELECT_FADE_TIME = 1800,
    WEAPON_SELECT_MAX_CHAIN = 8
};

#define WEAPON_SELECT_X 632.0f
#define WEAPON_SELECT_Y 8.0f
#define WEAPON_SELECT_ICON_SIZE 32.0f
#define WEAPON_SELECT_WIDE_ICON_SIZE 64.0f
#define WEAPON_SELECT_GAP 2.0f
#define WEAPON_SELECT_SCALE_RATE 0.01f
#define WEAPON_SELECT_TRANSITION_RATE (1.0f / 150.0f)

/* CG_FloatSign (0x30042a10, cg_view) has no caller in retail: every site is
 * this function's inlined pos[] index, whose PASSFLOAT copy keeps two 4-byte
 * frame homes (0x28, 0x48) that a union sign test does not. */
int CG_FloatSign(float value);

void CG_DrawWeaponSelect(void)
{
    float x;
    float height;
    float width;
    int32_t frameMsec;
    int32_t currentSlot;
    weaponInfo_t *weapInfo;
    int32_t i;
    cgWeaponInfo_t *cgWeapInfo;
    float y;
    float xOffset;
    float shift;
    float grow;
    float drawWidth;
    float slotWidth;
    vec4_t color;
    float pos[WEAPON_SELECT_MAX_CHAIN];
    int32_t j;
    char weapon;
    int32_t altWeapon;
    int32_t firstAlt;
    int32_t count;
    float *fade;
    weaponInfo_t *altInfo;
    cgWeaponInfo_t *altCgInfo;

    frameMsec = cg.time - cg.weaponSelectLastTime;
    cg.weaponSelectLastTime = cg.time;
    if (frameMsec < 0) {
        frameMsec = 0;
    }

    if (cg.predictedPlayerState.pmType >= PM_TYPE_DEAD) {
        return;
    }

    fade = CG_FadeColor(cg.weaponSelectTime, WEAPON_SELECT_FADE_TIME);
    if (!fade) {
        return;
    }

    Controls_GetConfig();

    color[0] = 0.5f;
    color[1] = 0.5f;
    color[2] = 0.5f;
    color[3] = fade[3];
    trap_R_SetColor(color);

    currentSlot = BG_IsPlayerWeaponInSlot(&cg.predictedPlayerState, cg_weaponSelect.integer, 1);
    x = WEAPON_SELECT_X;

    for (i = WEAPSLOT_COUNT - 1; i > 0; i--) {
        weapon = cg.predictedPlayerState.weaponSlots[i];
        if (!weapon || !Com_BitCheck(cg.predictedPlayerState.weaponBits, weapon)) {
            x -= WEAPON_SELECT_ICON_SIZE;
            cg.weaponSelectSlotScale[i] = 0.0f;
            x -= WEAPON_SELECT_GAP;
            continue;
        }
        weapInfo = (weaponInfo_t *)BG_GetInfoForWeapon(weapon);
        cgWeapInfo = &cg_weapons[weapon];
        if (!cgWeapInfo->hudIconShader) {
            x -= WEAPON_SELECT_ICON_SIZE;
            CG_DrawPic(x, WEAPON_SELECT_Y, WEAPON_SELECT_ICON_SIZE, WEAPON_SELECT_ICON_SIZE, cgs.media.hudNoWeaponIcon);
            cg.weaponSelectSlotScale[i] = 0.0f;
            x -= WEAPON_SELECT_GAP;
            continue;
        }
        if (currentSlot != i) {
            if (cg.weaponSelectSlotScale[i] > 0.0f && frameMsec) {
                cg.weaponSelectSlotScale[i] -= frameMsec * WEAPON_SELECT_SCALE_RATE;
                if (cg.weaponSelectSlotScale[i] < 0.0f) {
                    cg.weaponSelectSlotScale[i] = 0.0f;
                }
            }
            height = (cg.weaponSelectSlotScale[i] + 1.0f) * WEAPON_SELECT_ICON_SIZE;
            width = height;
            if (weapInfo->wideListIcon) {
                width = height * 2.0f;
            }
            x -= width;
            CG_DrawPic(x, WEAPON_SELECT_Y, width, height, cgWeapInfo->hudIconShader);
        } else {
            if (cg.weaponSelectSlotScale[i] < 1.0f && frameMsec) {
                cg.weaponSelectSlotScale[i] += frameMsec * WEAPON_SELECT_SCALE_RATE;
                if (cg.weaponSelectSlotScale[i] > 1.0f) {
                    cg.weaponSelectSlotScale[i] = 1.0f;
                }
            }

            firstAlt = BG_GetInfoForWeapon(cg_weaponSelect.integer)->altWeapon;
            count = 1;
            for (altWeapon = firstAlt; altWeapon && altWeapon != cg_weaponSelect.integer; altWeapon = BG_GetInfoForWeapon(altWeapon)->altWeapon) {
                count++;
            }

            if (count == 1) {
                cg_weaponSelectTransition = 0.0f;
                cg_weaponSelectPreviousSlot = currentSlot;
                cg_weaponSelectPreviousWeapon = cg_weaponSelect.integer;
                color[0] = 1.0f;
                color[1] = 1.0f;
                color[2] = 1.0f;
                trap_R_SetColor(color);
                height = (cg.weaponSelectSlotScale[i] + 1.0f) * WEAPON_SELECT_ICON_SIZE;
                width = height;
                if (weapInfo->wideListIcon) {
                    width = height * 2.0f;
                }
                CG_DrawPic(x - width, WEAPON_SELECT_Y, width, height, cgWeapInfo->hudIconShader);
                x -= width;
                /* Mac shape (body +0x308..0x31c, +0x7ac..0x7c0): each
                 * arm restores the half-grey colour; MSVC cross-jumps the two
                 * resets (0x300472de) and defers the draw pop into them
                 * (0x3004730d), which also orders the i home first. */
                color[0] = 0.5f;
                color[1] = 0.5f;
                color[2] = 0.5f;
                trap_R_SetColor(color);
            } else {
                if (cg_weaponSelectPreviousSlot != currentSlot) {
                    cg_weaponSelectPreviousSlot = currentSlot;
                    cg_weaponSelectPreviousWeapon = cg_weaponSelect.integer;
                    cg_weaponSelectTransition = 0.0f;
                } else if (cg_weaponSelectPreviousWeapon != cg_weaponSelect.integer) {
                    if (BG_GetInfoForWeapon(cg_weaponSelectPreviousWeapon)->altWeapon == cg_weaponSelect.integer) {
                        cg_weaponSelectTransition = 1.0f;
                    } else {
                        cg_weaponSelectTransition = -1.0f;
                    }
                    cg_weaponSelectPreviousWeapon = cg_weaponSelect.integer;
                }
                if (cg_weaponSelectTransition != 0.0f) {
                    if (cg_weaponSelectTransition < 0.0f) {
                        cg_weaponSelectTransition += frameMsec * WEAPON_SELECT_TRANSITION_RATE;
                        if (cg_weaponSelectTransition > 0.0f) {
                            cg_weaponSelectTransition = 0.0f;
                        }
                    } else {
                        cg_weaponSelectTransition -= frameMsec * WEAPON_SELECT_TRANSITION_RATE;
                        if (cg_weaponSelectTransition < 0.0f) {
                            cg_weaponSelectTransition = 0.0f;
                        }
                    }
                }

                height = (cg.weaponSelectSlotScale[i] + 1.0f) * WEAPON_SELECT_ICON_SIZE;
                pos[0] = WEAPON_SELECT_Y;
                width = height;
                if (weapInfo->wideListIcon) {
                    width = height * 2.0f;
                }
                /* The final icon below reuses width, so the slot advance is
                 * saved apart: width then dies at xOffset and stays on the
                 * x87 stack across the pos loop while height is homed, and
                 * slotWidth gets the last frame slot (retail 0x4c). */
                slotWidth = width;
                pos[1] = pos[0] + height + WEAPON_SELECT_GAP;
                j = 2;
                while (j < count) {
                    pos[j] = pos[j - 1] + WEAPON_SELECT_ICON_SIZE + WEAPON_SELECT_GAP;
                    j++;
                }
                xOffset = width * -0.5f;

                /* The alt-icon row is written through a pointer into a
                 * one-element array, so c2 numbers the scalarised element after
                 * cgs.screenYScale (S2 0x3c) and the inlined UnresolvedFunction_3001c4c0
                 * product loads the row first (retail `fmul screenYScale`,
                 * 0x30047165; no dead pop). Same value as a plain float. */
                {
                    float altPos[1];
                    float *altY = altPos;

                    altWeapon = BG_GetInfoForWeapon(cg_weaponSelect.integer)->altWeapon;
                    while (altWeapon && altWeapon != cg_weaponSelect.integer) {
                        altInfo = (weaponInfo_t *)BG_GetInfoForWeapon(altWeapon);
                        altCgInfo = &cg_weapons[altWeapon];
                        drawWidth = WEAPON_SELECT_ICON_SIZE;
                        height = WEAPON_SELECT_ICON_SIZE;
                        if (altInfo->wideListIcon) {
                            drawWidth = WEAPON_SELECT_WIDE_ICON_SIZE;
                        }
                        if (cg_weaponSelectTransition != 0.0f) {
                            shift = (float)fabs(cg_weaponSelectTransition);
                            *altY = pos[1] - (pos[1] - pos[(1 + CG_FloatSign(cg_weaponSelectTransition)) % count]) * shift;
                            if (cg_weaponSelectTransition > 0.0f || (count - 1 == 1 && cg_weaponSelectTransition < 0.0f)) {
                                grow = shift * cg.weaponSelectSlotScale[i] + 1.0f;
                                drawWidth *= grow;
                                height *= grow;
                            }
                        } else {
                            *altY = pos[1];
                        }
                        CG_DrawPic(x + xOffset - drawWidth * 0.5f, *altY, drawWidth, height, altCgInfo->hudIconShader);
                        altWeapon = altInfo->altWeapon;
                    }
                }

                color[0] = 1.0f;
                color[1] = 1.0f;
                color[2] = 1.0f;
                trap_R_SetColor(color);
                /* Mac shape (0x57288..0x5731c): both arms scale the icon
                 * by grow; retail then homes grow (0x30047264, 0x30047281)
                 * and scales height in memory. */
                height = WEAPON_SELECT_ICON_SIZE;
                width = WEAPON_SELECT_ICON_SIZE;
                if (weapInfo->wideListIcon) {
                    width = WEAPON_SELECT_WIDE_ICON_SIZE;
                }
                if (cg_weaponSelectTransition != 0.0f) {
                    shift = (float)fabs(cg_weaponSelectTransition);
                    y = pos[0] - (pos[0] - pos[CG_FloatSign(cg_weaponSelectTransition) % count]) * shift;
                    grow = (1.0f - shift) * cg.weaponSelectSlotScale[i] + 1.0f;
                    width *= grow;
                    height *= grow;
                } else {
                    y = pos[0];
                    grow = cg.weaponSelectSlotScale[i] + 1.0f;
                    width *= grow;
                    height *= grow;
                }
                CG_DrawPic(x + xOffset - width * 0.5f, y, width, height, cgWeapInfo->hudIconShader);
                x -= slotWidth;
                color[0] = 0.5f;
                color[1] = 0.5f;
                color[2] = 0.5f;
                trap_R_SetColor(color);
            }
        }
        CG_DrawWeapSlotBinding(i, x, WEAPON_SELECT_Y, color);
        x -= WEAPON_SELECT_GAP;
    }
}
