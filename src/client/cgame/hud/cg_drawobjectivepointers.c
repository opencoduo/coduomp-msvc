#include "../client_recovered.h"
#include "../globals.h"

#include <math.h>
#include "math/vector_macros.h"

#ifndef VectorSubtract
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#endif

/*
 * CG_DrawPlayerCompassPointers (0x3002fe70) — owner draw for the compass
 * objective markers. Each current objective is placed on the compass ring by
 * its bearing from the view (or the locked vehicle), faded by distance
 * between cg_hudCompassMaxRange and cg_hudObjectiveMaxRange, scaled between
 * cg_hudCompassMinRange and cg_hudCompassMaxRange, and drawn with the
 * up/down/level objective shader. `rect` arrives in EAX.
 */
#define OBJPTR_CENTER_BIAS    160.0f
#define OBJPTR_RING_SIZE      20.0f
#define OBJPTR_ICON_SCALE     43.75
#define OBJPTR_PI             3.14159265f

enum {
    OBJPTR_DIR_LEVEL = 0,
    OBJPTR_DIR_UP = 1,
    OBJPTR_DIR_DOWN = 2
};

void CG_DrawPlayerCompassPointers(const rectDef_t *rect, const vec4_t color)
{
    float centerX;
    float centerY;
    int i;
    objective_t *obj;
    centity_t *cent;
    vec3_t origin;
    vec3_t delta;
    float angle;
    float dist;
    volatile float length;
    vec4_t drawColor;
    float alphaFrac;
    float sizeFrac;
    float size;
    float scale;
    float s;
    float c;
    float x;
    float y;
    float w;
    float h;
    qhandle_t shader;

    CG_UpdateCompPointerOrientation();

    /* The cast lets the infoValid test issue inside centerX (0x3002fea3). */
    centerX = (float)(cg_hudCompassSize.value * rect->w * 0.5f) + rect->x;
    centerY = cg_hudCompassSize.value * rect->h * 0.5f + rect->y
              - (cg_hudCompassSize.value - 1.0f) * OBJPTR_CENTER_BIAS;

    if (!bgs.clientinfo[cg.snap->ps.psClientNum].infoValid)
        return;

    for (i = 0; i < PLAYERSTATE_OBJECTIVE_COUNT; i++) {
        obj = &cg.snap->ps.objectives[i];
        if (obj->state != OBJECTIVE_STATE_CURRENT)
            continue;

        if (obj->entityNum != ENTITYNUM_NONE) {
            cent = &cg_entities[obj->entityNum];
            VectorCopy(cent->lerpOrigin, origin);
        } else {
            VectorCopy(obj->origin, origin);
        }

        if ((cg.snap->ps.entityStateFlags & EF_IN_VEHICLE) && cg.snap->ps.viewLockedEntityNum != ENTITYNUM_NONE) {
            cent = &cg_entities[cg.snap->ps.viewLockedEntityNum];
            VectorSubtract(origin, cent->lerpOrigin, delta);
        } else
            VectorSubtract(origin, cg.refdef.vieworg, delta);

        angle = AngleNormalize360(vectoyaw(delta) - cg.compassRefYaw);
        /* Retail stores and reloads the _CIsqrt result (0x30030017/0x3003001b). */
        length = (float)sqrt(delta[0] * delta[0] + delta[1] * delta[1]);
        /* The explicit float node on the dist store lets the colour copy's
         * third dword load issue before the store/reload (0x30030025). */
        dist = (float)(length * 1.0f);

        drawColor[0] = color[0];
        drawColor[1] = color[1];
        drawColor[2] = color[2];
        drawColor[3] = color[3];
        if (dist <= cg_hudCompassMaxRange.value) {
            drawColor[3] = 1.0f;
        } else if (dist >= cg_hudObjectiveMaxRange.value) {
            drawColor[3] = cg_hudObjectiveMinAlpha.value;
        } else {
            alphaFrac = 0.0f;
            if (cg_hudObjectiveMaxRange.value - cg_hudCompassMaxRange.value != 0.0f)
                alphaFrac = (dist - cg_hudCompassMaxRange.value)
                            / (cg_hudObjectiveMaxRange.value - cg_hudCompassMaxRange.value);
            drawColor[3] = 1.0f - (1.0f - cg_hudObjectiveMinAlpha.value) * alphaFrac;
        }

        if (dist <= cg_hudCompassMinRange.value) {
            scale = cg_hudCompassMinRadius.value;
        } else if (dist >= cg_hudCompassMaxRange.value) {
            scale = 1.0f;
        } else {
            sizeFrac = 0.0f;
            if (cg_hudCompassMaxRange.value - cg_hudCompassMinRange.value != 0.0f)
                sizeFrac = (cg_hudCompassMaxRange.value - dist)
                           / (cg_hudCompassMaxRange.value - cg_hudCompassMinRange.value);
            scale = 1.0f - (1.0f - cg_hudCompassMinRadius.value) * sizeFrac;
        }
        scale = cg_hudCompassSize.value * scale * OBJPTR_ICON_SCALE;

        BG_SinCos(angle * OBJPTR_PI / 180.0f, &s, &c);
        w = cg_hudCompassSize.value * OBJPTR_RING_SIZE;
        h = cg_hudCompassSize.value * OBJPTR_RING_SIZE;
        x = centerX - w * 0.5f - s * scale;
        y = centerY - h * 0.5f - c * scale;

        if (delta[2] > cg_hudObjectiveMaxHeight.value)
            shader = CG_ObjectiveIcon(OBJPTR_DIR_UP, obj->icon);
        else if (delta[2] < cg_hudObjectiveMinHeight.value)
            shader = CG_ObjectiveIcon(OBJPTR_DIR_DOWN, obj->icon);
        else
            shader = CG_ObjectiveIcon(OBJPTR_DIR_LEVEL, obj->icon);

        trap_R_SetColor(drawColor);
        CG_DrawPic(x, y, w, h, shader);
    }

    trap_R_SetColor(NULL);
}
