// Source: uo_cgame_mp_x86.dll 0x30016570..0x30016bf6
//
// CG_DrawCompassFriendlies - refresh the 64 friendly-player compass blips from
// the next snapshot and its packed local report, then draw the recent non-local
// entries around the animated compass ring. The former CG_Asset_Parse label was
// a size-only match; this body is entirely snapshot/team/compass rendering work.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>
#include "math/vector_macros.h"

#pragma intrinsic(sqrt, fabs)

/*
 * Rewrite, the CG_DrawCompassTanks (0x16c00) shape: explicit (float)
 * casts store (consistent-float), short-angle round trips, inlined BG_SinCos.
 * A blip whose chat deadline is pending flashes the chat icon (CG_DrawPic)
 * for 250 of every 500 ms.
 */
#define COMPASS_BLIP_LIFETIME   800
#define COMPASS_CHAT_TIME       4000
#define COMPASS_CHAT_PERIOD     500
#define COMPASS_CHAT_ON         250
#define COMPASS_CENTER_BIAS     160.0f
#define COMPASS_FRIEND_SIZE     10.0f
#define COMPASS_ICON_SCALE      43.75f
#define COMPASS_PI              3.14159265f
#define COMPASS_LEAN_RIGHT      16.0f
#define COMPASS_LEAN_UP         20.0f

enum {
    COMPASS_ENTITY_CHAT_FLAG = 0x40000,
    COMPASS_LOCAL_CHAT_FLAG = 0x80000
};

void CG_DrawCompassFriendlies(const rectDef_t *rect, const vec4_t color)
{
    team_t team;
    centity_t *cent;
    cgCompassBlip_t *blip;
    int i;
    int num;
    int packed;
    int flash;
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
        num = cg.nextSnap->entities[i].number;
        cent = &cg_entities[num];
        if (cent->nextState.eType != ET_PLAYER || (cent->nextState.eFlags & EF_DEAD)) {
            continue;
        }
        if (num < 0 || !bgs.clientinfo[num].infoValid || bgs.clientinfo[num].team != team) {
            continue;
        }
        cg.compassFriendlies[num].updateTime = cg.time;
        cg.compassFriendlies[num].origin[0] = cent->lerpOrigin[0];
        cg.compassFriendlies[num].origin[1] = cent->lerpOrigin[1];
        cg.compassFriendlies[num].origin[2] = cent->lerpAngles[1];
        if ((cent->nextState.eFlags & COMPASS_ENTITY_CHAT_FLAG) && cg.compassFriendlies[num].kindOrExpireTime <= cg.time) {
            cg.compassFriendlies[num].kindOrExpireTime = cg.time + COMPASS_CHAT_TIME;
        }
    }

    if (cg.nextSnap->ps.compassFriendInfo) {
        num = cg.nextSnap->ps.compassFriendInfo & 63;
        cg.compassFriendlies[num].updateTime = cg.time;
        packed = cg.nextSnap->ps.compassFriendInfo;
        vec[0] = ((packed >> 6) & 511) * 4 - 1020;
        vec[1] = ((packed >> 15) & 511) * 4 - 1020;
        if (vec[0] != 1024 && vec[0] != -1020 && vec[1] != 1024 && vec[1] != -1020) {
            VectorCopy(cg.nextSnap->ps.psOrigin, origin);
            origin[2] += cg.nextSnap->ps.viewHeightCurrent;
            AddLeanToPosition(origin, cg.nextSnap->ps.viewAngles[1], cg.nextSnap->ps.leanFraction, COMPASS_LEAN_RIGHT, COMPASS_LEAN_UP);
            cg.compassFriendlies[num].origin[0] = origin[0] + vec[0];
            cg.compassFriendlies[num].origin[1] = origin[1] + vec[1];
        } else {
            VectorNormalize2D(vec);
            VectorCopy(vec, cg.compassFriendlies[num].origin);
        }
        cg.compassFriendlies[num].origin[2] = (float)(signed char)(cg.nextSnap->ps.compassFriendInfo >> 24) * 1.40625f;
        if ((cg.nextSnap->ps.entityStateFlags & COMPASS_LOCAL_CHAT_FLAG) && cg.compassFriendlies[num].kindOrExpireTime <= cg.time) {
            cg.compassFriendlies[num].kindOrExpireTime = cg.time + COMPASS_CHAT_TIME;
        }
    }

    CG_UpdateCompPointerOrientation();

    centerX = cg_hudCompassSize.value * rect->w * 0.5f + rect->x;
    /* The cast issues the bias term's FLD before the colour load (0x30016826). */
    centerY = (float)(cg_hudCompassSize.value * rect->h * 0.5f) + rect->y - (cg_hudCompassSize.value - 1.0f) * COMPASS_CENTER_BIAS;
    drawColor[0] = color[0];
    drawColor[1] = color[1];
    drawColor[2] = color[2];
    drawColor[3] = color[3];

    for (blip = cg.compassFriendlies, i = 0; i < CG_COMPASS_BLIP_COUNT; i++, blip++) {
        if (blip->updateTime > cg.time) {
            blip->updateTime = 0;
        }
        if (blip->updateTime < cg.time - COMPASS_BLIP_LIFETIME) {
            continue;
        }
        if (cg.nextSnap->ps.psClientNum == i) {
            continue;
        }

        if (fabs(cg.compassFriendlies[i].origin[0]) <= 1.0 && fabs(cg.compassFriendlies[i].origin[1]) <= 1.0) {
            angle = AngleNormalize360(vectoyaw(cg.compassFriendlies[i].origin) - cg.compassRefYaw);
            dist = cg_hudCompassMaxRange.value;
            drawColor[3] = (1.0f - cg_hudObjectiveMinAlpha.value) * 0.5f + cg_hudObjectiveMinAlpha.value;
        } else {
            vec[0] = cg.compassFriendlies[i].origin[0] - cg.refdef.vieworg[0];
            vec[1] = cg.compassFriendlies[i].origin[1] - cg.refdef.vieworg[1];
            angle = AngleNormalize360(vectoyaw(vec) - cg.compassRefYaw);
            /* Retail stores and reloads the _CIsqrt result (0x30016989/0x3001698d). */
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
        w = cg_hudCompassSize.value * COMPASS_FRIEND_SIZE;
        h = cg_hudCompassSize.value * COMPASS_FRIEND_SIZE;
        x = centerX - w * 0.5f - s * scale;
        y = centerY - h * 0.5f - c * scale;
        angle = AngleNormalize360(cg.refdefViewAngles[1] - cg.compassFriendlies[i].origin[2]);

        if (blip->kindOrExpireTime > cg.time) {
            flash = (blip->kindOrExpireTime - cg.time) % COMPASS_CHAT_PERIOD >= COMPASS_CHAT_ON;
        } else {
            flash = 0;
        }
        trap_R_SetColor(drawColor);
        if (flash == 1) {
            CG_DrawPic(x, y, w, h, cgs.media.compassFriendlyShaders[flash]);
        } else {
            CG_DrawRotatedPic(x, y, w, h, angle, cgs.media.compassFriendlyShaders[flash]);
        }
    }

    trap_R_SetColor(NULL);
}
