// Source: uo_cgame_mp_x86.dll 0x30016c00..0x3001720d
//
// CG_DrawCompassTanks - refresh and render the 64 allied vehicle compass blips.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>
#include "math/vector_macros.h"

#pragma intrinsic(sqrt, fabs)

/*
 * Rewrite in the CG_DrawPlayerCompassPointers (0x2fe70) style. The unit
 * stores explicit (float) casts (consistent-float); the bearing and rotation
 * pass through the 16-bit short-angle round trip, and BG_SinCos (0x1190) is
 * inlined with its pointer outputs.
 */
#define COMPASS_BLIP_LIFETIME 800
#define COMPASS_CENTER_BIAS   160.0f
#define COMPASS_TANK_SIZE     16.0f
#define COMPASS_ICON_SCALE    43.75f
#define COMPASS_PI            3.14159265f

enum {
    COMPASS_TANK_KIND_1 = 1,
    COMPASS_TANK_KIND_5 = 5
};

void CG_DrawCompassTanks(const rectDef_t *rect, const vec4_t color)
{
    team_t team;
    centity_t *cent;
    cgCompassBlip_t *blip;
    int i;
    int vehicle;
    int index;
    int packed;
    vec3_t vec;
    vec3_t origin;
    float centerX;
    float centerY;
    vec4_t drawColor;
    float angle;
    float dist;
    volatile float length;
    float scale;
    float s;
    float c;
    float w;
    float h;
    float x;
    float y;

    if (!bgs.clientinfo[cg.nextSnap->ps.psClientNum].infoValid) {
        return;
    }
    team = bgs.clientinfo[cg.nextSnap->ps.psClientNum].team;
    if (team == TEAM_SPECTATOR || team == TEAM_FREE) {
        return;
    }

    for (i = 0; i < cg.nextSnap->numEntities; i++) {
        cent = &cg_entities[cg.nextSnap->entities[i].number];
        if (cent->nextState.eType != ET_VEHICLE) {
            continue;
        }
        vehicle = cent->currentState.vehicleEntityNum;
        if (vehicle == ENTITYNUM_NONE || vehicle == cg.nextSnap->ps.psClientNum) {
            continue;
        }
        if (!cent->currentValid || team != bgs.clientinfo[vehicle].team) {
            continue;
        }
        if (cent->currentState.compassBlipIndex < 0) {
            continue;
        }
        index = cent->currentState.compassBlipIndex;
        cg.compassTanks[index].updateTime = cg.time;
        cg.compassTanks[index].origin[0] = cent->lerpOrigin[0];
        cg.compassTanks[index].origin[1] = cent->lerpOrigin[1];
        cg.compassTanks[index].kindOrExpireTime = cent->currentState.stateFilter;
        if (cent->currentState.stateFilter != COMPASS_TANK_KIND_5) {
            cg.compassTanks[index].origin[2] = cent->lerpAngles[1];
        } else {
            cg.compassTanks[index].origin[2] = cent->currentState.loopedFxInterval;
        }
    }

    if (cg.nextSnap->ps.compassTankInfo) {
        index = cg.nextSnap->ps.compassTankInfo & 63;
        cg.compassTanks[index].updateTime = cg.time;
        packed = cg.nextSnap->ps.compassTankInfo;
        vec[0] = ((packed >> 6) & 511) * 4 - 1020;
        vec[1] = ((packed >> 15) & 511) * 4 - 1020;
        if (vec[0] != 1024 && vec[0] != -1020 && vec[1] != 1024 && vec[1] != -1020) {
            VectorCopy(cg.nextSnap->ps.psOrigin, origin);
            cg.compassTanks[index].origin[0] = origin[0] + vec[0];
            cg.compassTanks[index].origin[1] = origin[1] + vec[1];
        } else {
            VectorNormalize2D(vec);
            VectorCopy(vec, cg.compassTanks[index].origin);
        }
        cg.compassTanks[index].origin[2] = (float)(signed char)(cg.nextSnap->ps.compassTankInfo >> 24) * 1.40625f;
    }

    CG_UpdateCompPointerOrientation();

    centerX = cg_hudCompassSize.value * rect->w * 0.5f + rect->x;
    /* The cast issues the bias term's FLD before the colour load (0x30016e5f). */
    centerY = (float)(cg_hudCompassSize.value * rect->h * 0.5f) + rect->y - (cg_hudCompassSize.value - 1.0f) * COMPASS_CENTER_BIAS;
    drawColor[0] = color[0];
    drawColor[1] = color[1];
    drawColor[2] = color[2];
    drawColor[3] = color[3];

    for (blip = cg.compassTanks, i = 0; i < CG_COMPASS_BLIP_COUNT; i++, blip++) {
        if (blip->updateTime > cg.time) {
            blip->updateTime = 0;
        }
        if (blip->updateTime < cg.time - COMPASS_BLIP_LIFETIME) {
            continue;
        }

        if (fabs(cg.compassTanks[i].origin[0]) <= 1.0 && fabs(cg.compassTanks[i].origin[1]) <= 1.0) {
            angle = AngleNormalize360(vectoyaw(cg.compassTanks[i].origin) - cg.compassRefYaw);
            dist = cg_hudCompassMaxRange.value;
            drawColor[3] = (1.0f - cg_hudObjectiveMinAlpha.value) * 0.5f + cg_hudObjectiveMinAlpha.value;
        } else {
            vec[0] = cg.compassTanks[i].origin[0] - cg.refdef.vieworg[0];
            vec[1] = cg.compassTanks[i].origin[1] - cg.refdef.vieworg[1];
            angle = AngleNormalize360(vectoyaw(vec) - cg.compassRefYaw);
            /* Retail stores and reloads the _CIsqrt result (0x30016fac/0x30016fb0). */
            length = (float)sqrt(vec[1] * vec[1] + vec[0] * vec[0]);
            dist = length;

            drawColor[3] = dist;
            if (drawColor[3] > cg_hudObjectiveMaxRange.value) {
                drawColor[3] = cg_hudObjectiveMaxRange.value;
            } else if (drawColor[3] < cg_hudCompassMaxRange.value) {
                drawColor[3] = cg_hudCompassMaxRange.value;
            }
            drawColor[3] -= cg_hudCompassMaxRange.value;
            drawColor[3] /= cg_hudObjectiveMaxRange.value - cg_hudCompassMaxRange.value;
            drawColor[3] = (cg_hudObjectiveMinAlpha.value - 1.0f) * drawColor[3] + 1.0f;

            if (dist > cg_hudCompassMaxRange.value) {
                dist = cg_hudCompassMaxRange.value;
            } else if (dist < cg_hudCompassMinRange.value) {
                dist = cg_hudCompassMinRange.value;
            }
        }

        scale = ((dist - cg_hudCompassMinRange.value) / (cg_hudCompassMaxRange.value - cg_hudCompassMinRange.value) * (1.0f - cg_hudCompassMinRadius.value) + cg_hudCompassMinRadius.value) * cg_hudCompassSize.value * COMPASS_ICON_SCALE;
        BG_SinCos(angle * COMPASS_PI / 180.0f, &s, &c);
        w = cg_hudCompassSize.value * COMPASS_TANK_SIZE;
        h = cg_hudCompassSize.value * COMPASS_TANK_SIZE;
        x = centerX - w * 0.5f - s * scale;
        y = centerY - h * 0.5f - c * scale;
        angle = AngleNormalize360(cg.refdefViewAngles[1] - cg.compassTanks[i].origin[2]);

        drawColor[0] = 0;
        drawColor[1] = 1.0f;
        drawColor[2] = 0;
        trap_R_SetColor(drawColor);
        switch (cg.compassTanks[i].kindOrExpireTime) {
        case COMPASS_TANK_KIND_1:
            CG_DrawRotatedPic(x, y, w, h, angle, cgs.media.compassTankShaders[1]);
            break;
        case COMPASS_TANK_KIND_5:
            CG_DrawRotatedPic(x, y, w, h, angle, cgs.media.compassTankShaders[2]);
            break;
        default:
            CG_DrawRotatedPic(x, y, w, h, angle, cgs.media.compassTankShaders[0]);
            break;
        }
    }

    trap_R_SetColor(NULL);
}
