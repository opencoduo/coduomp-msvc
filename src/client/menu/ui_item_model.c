#include "ui_runtime.h"

#include "math/q_math.h"
#include "math/vector_macros.h"
#include "client/math/client_math.h"

#include <stdint.h>
#include <string.h>

enum {
    UI_MODEL_ANGLE_COUNT = 360
};

extern displayContextDef_t *DC;
void Com_Printf(const char *format, ...);

/*
 * The complete menu-model painter is shared by the two original Windows
 * client DLLs.  After rebasing module-local calls, globals, strings, and
 * constants, the instruction streams agree exactly for the full functions:
 *
 *   uo_cgame_mp_x86.dll  Item_Model_Paint  0x30057240..0x30057674
 *   uo_ui_mp_x86.dll     Item_Model_Paint  0x40018da0..0x400191d4
 *
 * RTCW ui_shared.c shape: AxisClear, AdjustFrom640, AnglesToAxis and the
 * biased-round frame split are inlined; the frame wrap has no numFrames test.
 * Supporting Mac symbols independently retain the canonical function name.
 */
void Item_Model_Paint(itemDef_t *item)
{
    float x, y, w, h;
    refdef_t refdef;
    refEntity_t ent;
    vec3_t mins, maxs, origin;
    vec3_t angles;
    modelDef_t *modelPtr;

    modelPtr = Item_GetModelDef(item);
    if (modelPtr == NULL || !item->asset) {
        return;
    }

    memset(&refdef, 0, sizeof(refdef));
    AxisClear(refdef.viewaxis);
    refdef.rdflags = RDF_NOWORLDMODEL;
    x = item->window.rect.x + 1;
    y = item->window.rect.y + 1;
    w = item->window.rect.w - 2;
    h = item->window.rect.h - 2;

    AdjustFrom640(&x, &y, &w, &h);

    refdef.x = x;
    refdef.y = y;
    refdef.width = w;
    refdef.height = h;

    DC->modelBounds(item->asset, mins, maxs);

    origin[2] = -0.5f * (mins[2] + maxs[2]);
    origin[1] = 0.5f * (mins[1] + maxs[1]);
    {
        float len = 0.5f * (maxs[2] - mins[2]);

        origin[0] = len / 0.268f;
    }
    refdef.fov_x = (modelPtr->fovX) ? modelPtr->fovX : w;
    refdef.fov_y = (modelPtr->fovY) ? modelPtr->fovY : h;

    DC->clearScene();

    refdef.time = DC->realTime;

    memset(&ent, 0, sizeof(ent));

    if (modelPtr->rotationSpeed) {
        if (DC->realTime > item->window.nextTime) {
            item->window.nextTime = DC->realTime + modelPtr->rotationSpeed;
            modelPtr->angle = (int)(modelPtr->angle + 1) % UI_MODEL_ANGLE_COUNT;
        }
    }
    /* the explicit conversion is stored and reloaded under /Op (0x3005749e) */
    VectorSet(angles, 0, (float)modelPtr->angle, 0);
    AnglesToAxis(angles, ent.axis);

    if (modelPtr->frameTime) {
        modelPtr->backlerp += ((DC->realTime - modelPtr->frameTime) / 1000.0f) * (float)modelPtr->fps;
    }

    if (modelPtr->backlerp > 1) {
        int backLerpWhole = Script_BiasedRoundToInt(modelPtr->backlerp);

        modelPtr->frame += backLerpWhole;
        if ((modelPtr->frame - modelPtr->startFrame) > modelPtr->numFrames) {
            modelPtr->frame = modelPtr->startFrame + modelPtr->frame % modelPtr->numFrames;
        }
        modelPtr->oldFrame += backLerpWhole;
        if ((modelPtr->oldFrame - modelPtr->startFrame) > modelPtr->numFrames) {
            modelPtr->oldFrame = modelPtr->startFrame + modelPtr->oldFrame % modelPtr->numFrames;
        }
        modelPtr->backlerp = modelPtr->backlerp - backLerpWhole;
    }

    modelPtr->frameTime = DC->realTime;

    ent.frame = modelPtr->frame;
    ent.oldframe = modelPtr->oldFrame;
    ent.backlerp = 1.0f - modelPtr->backlerp;
    VectorCopy(origin, ent.origin);
    VectorCopy(origin, ent.lightingOrigin);
    ent.renderfx = RF_LIGHTING_ORIGIN | RF_NOSHADOW;
    VectorCopy(ent.origin, ent.oldorigin);

    DC->addRefEntityToScene(&ent);
    DC->renderScene(&refdef);
}
