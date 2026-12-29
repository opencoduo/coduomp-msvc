// Source: uo_cgame_mp_x86.dll 0x300592b0..0x30059364;
//         uo_ui_mp_x86.dll    0x4001ae20..0x4001aed4 (exact after rebasing).

#include "ui_parse.h"
#include "ui_runtime.h"

qboolean ItemParse_model_animplay(itemDef_t *item, int handle)
{
    modelDef_t *modelPtr;

    Item_ValidateTypeData(item, handle);
    modelPtr = Item_GetModelDef(item);
    if (!modelPtr)
        return qfalse;

    modelPtr->animated = 1;
    if (!PC_Int_Parse(handle, &modelPtr->startFrame))
        return qfalse;
    if (!PC_Int_Parse(handle, &modelPtr->numFrames))
        return qfalse;
    if (!PC_Int_Parse(handle, &modelPtr->loopFrames))
        return qfalse;
    if (!PC_Int_Parse(handle, &modelPtr->fps))
        return qfalse;

    modelPtr->frame = modelPtr->startFrame + 1;
    modelPtr->oldFrame = modelPtr->startFrame;
    modelPtr->backlerp = 0.0f;
    modelPtr->frameTime = DC->realTime;
    return qtrue;
}
