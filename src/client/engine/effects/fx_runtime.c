#ifndef FX_RUNTIME_C_DECLS
#define FX_RUNTIME_C_DECLS
#include "fx_runtime.h"
#include "fx_bolt.h"
#include "math/vector_macros.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "../client/debug_lines.h"
#ifdef __cplusplus
}
#endif
#include "../scripting/script_runtime.h"
#include "../ui/ui_module_loader.h"

#include <math.h>
#include <string.h>

#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))
 /* original 0x038b5010 */

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])

enum {
    FX_BONE_INDEX_NOT_FOUND = -1
};

/* Shared renderer debug colours (renderer_debug.c, 0x0058fba8, 0x0058fbb8,
 * 0x0058fbd8). */
#ifdef __cplusplus
extern "C" {
#endif
extern const vec4_t colorRed;
extern const vec4_t colorGreen;
extern const vec4_t colorBlue;
#ifdef __cplusplus
}
#endif
#endif /* FX_RUNTIME_C_DECLS */

#if !defined(FX_RUNTIME_C_PIECE) || FX_RUNTIME_C_PIECE == 1
/* fxBoltFrames is FxPrimitives' explicit-zero list head (piece 2); FX_Add's drawn-effect count is
 * fx_util's drawnFx. theFxHelper is defined with its constructor in fx_helper.c (C++). */
#endif

#if !defined(FX_RUNTIME_C_PIECE) || FX_RUNTIME_C_PIECE == 2
/* Explicit zero in FxPrimitives: region 2 0x0389fe7c, after fx_memory's high-water mark and before
 * fxModelRegistrations. */
cfx_bolt_frame_t *fxBoltFrames = 0;

/* Source: CoDUOMP.exe 0x004a0a00..0x004a0a3c. */
void ClampVec(const vec3_t color, uint8_t colorBytes[3])
{
    int32_t i;
    int32_t value;

    for (i = 0; i < 3; i++) {
        value = color[i] * 255.0f;
        if (value < 0)
            value = 0;
        else if (value > 255)
            value = 255;
        colorBytes[i] = value;
    }
}
#endif

#if !defined(FX_RUNTIME_C_PIECE) || FX_RUNTIME_C_PIECE == 4
/* Source: CoDUOMP.exe 0x004af560..0x004af883.
 * Name and signature: same-module Mac symbol
 * FX_GetBoneOrientation(SFxBoltInfo const *, orientation_t *). Windows VM
 * commands 13 and 12 respectively obtain the entity frame and force the
 * requested client's DObj bone transform current before it is read. The Mac
 * body calls DObjNumBones and DObjGetMatrixArray(obj, 0); MSVC inlines both. */
uint8_t FX_GetBoneOrientation(const sfx_bolt_info_t *boltInfo,
                               orientation_t *orientation)
{
    orientation_t entityOrientation;
    DObj *obj;
    const DObjSkelMat *boneMatrix;

    (void)VM_Call(cgvm, CGVM_GET_ENTITY_ORIGIN_AXIS,
                  boltInfo->entityNum,
                  (intptr_t)entityOrientation.origin,
                  (intptr_t)entityOrientation.axis);

    if (boltInfo->boneIndex < 0) {
        VectorCopy(entityOrientation.origin, orientation->origin);
        AxisCopy(entityOrientation.axis, orientation->axis);
        return qtrue;
    }

    obj = Com_GetClientDObj(boltInfo->entityNum);
    if (obj == NULL) {
        return qfalse;
    }
    if (boltInfo->boneIndex >= DObjNumBones(obj)) {
        return qfalse;
    }

    (void)VM_Call(cgvm, CGVM_DOBJ_CALC_BONE_GENERIC,
                  boltInfo->entityNum, boltInfo->boneIndex);

    boneMatrix = &DObjGetMatrixArray(obj, 0)[boltInfo->boneIndex];

    /* 0x004af624..0x004af79a: straight-line products.  Retail sums the
     * first axis row's terms 2,1,0 (right-nested source) and the other rows
     * and the origin 0,2,1, which MSVC emits from the plain 0,1,2 sum for
     * row 1 and the origin.  Row 2 (0x004af6dd..0x004af72e) needs the
     * explicit (0 + 2) + 1 grouping; the plain sum emits (2 + 1) + 0 there.
     * A no-op float cast on row 2's first term 0 makes MSVC load term 0
     * first in all three row-2 pairs, as retail (operand orders are inert).
     * Retail passes only the used VM arguments. */
    orientation->axis[0][0] = entityOrientation.axis[0][0] * boneMatrix->axis[0][0] + (entityOrientation.axis[1][0] * boneMatrix->axis[0][1] + entityOrientation.axis[2][0] * boneMatrix->axis[0][2]);
    orientation->axis[0][1] = entityOrientation.axis[0][1] * boneMatrix->axis[0][0] + (entityOrientation.axis[1][1] * boneMatrix->axis[0][1] + entityOrientation.axis[2][1] * boneMatrix->axis[0][2]);
    orientation->axis[0][2] = entityOrientation.axis[0][2] * boneMatrix->axis[0][0] + (entityOrientation.axis[1][2] * boneMatrix->axis[0][1] + entityOrientation.axis[2][2] * boneMatrix->axis[0][2]);
    orientation->axis[1][0] = entityOrientation.axis[0][0] * boneMatrix->axis[1][0] + entityOrientation.axis[1][0] * boneMatrix->axis[1][1] + entityOrientation.axis[2][0] * boneMatrix->axis[1][2];
    orientation->axis[1][1] = entityOrientation.axis[0][1] * boneMatrix->axis[1][0] + entityOrientation.axis[1][1] * boneMatrix->axis[1][1] + entityOrientation.axis[2][1] * boneMatrix->axis[1][2];
    orientation->axis[1][2] = entityOrientation.axis[0][2] * boneMatrix->axis[1][0] + entityOrientation.axis[1][2] * boneMatrix->axis[1][1] + entityOrientation.axis[2][2] * boneMatrix->axis[1][2];
    orientation->axis[2][0] = entityOrientation.axis[1][0] * boneMatrix->axis[2][1] + ((float)(entityOrientation.axis[0][0] * boneMatrix->axis[2][0]) + entityOrientation.axis[2][0] * boneMatrix->axis[2][2]);
    orientation->axis[2][1] = entityOrientation.axis[1][1] * boneMatrix->axis[2][1] + (entityOrientation.axis[0][1] * boneMatrix->axis[2][0] + entityOrientation.axis[2][1] * boneMatrix->axis[2][2]);
    orientation->axis[2][2] = entityOrientation.axis[1][2] * boneMatrix->axis[2][1] + (entityOrientation.axis[0][2] * boneMatrix->axis[2][0] + entityOrientation.axis[2][2] * boneMatrix->axis[2][2]);
    orientation->origin[0] = entityOrientation.axis[0][0] * boneMatrix->origin[0] + entityOrientation.axis[1][0] * boneMatrix->origin[1] + entityOrientation.axis[2][0] * boneMatrix->origin[2] + entityOrientation.origin[0];
    orientation->origin[1] = entityOrientation.axis[0][1] * boneMatrix->origin[0] + entityOrientation.axis[1][1] * boneMatrix->origin[1] + entityOrientation.axis[2][1] * boneMatrix->origin[2] + entityOrientation.origin[1];
    orientation->origin[2] = entityOrientation.axis[0][2] * boneMatrix->origin[0] + entityOrientation.axis[1][2] * boneMatrix->origin[1] + entityOrientation.axis[2][2] * boneMatrix->origin[2] + entityOrientation.origin[2];

    /* 0x004af7a8..0x004af873: three submitted axes, each reloading and
     * converting the cvar integer (the Q3 VectorMA macro), with the shared
     * debug colours. */
    if (fx_debugBolt->integer != 0) {
        vec3_t end;

        VectorMA(orientation->origin, fx_debugBolt->integer, orientation->axis[0], end);
        CL_AddDebugLine(orientation->origin, end, colorRed, qtrue, 0, qfalse);
        VectorMA(orientation->origin, fx_debugBolt->integer, orientation->axis[1], end);
        CL_AddDebugLine(orientation->origin, end, colorGreen, qtrue, 0, qfalse);
        VectorMA(orientation->origin, fx_debugBolt->integer, orientation->axis[2], end);
        CL_AddDebugLine(orientation->origin, end, colorBlue, qtrue, 0, qfalse);
    }

    return qtrue;
}
#endif

/* FxExport (fx_export.cpp) includes pieces 5 and 6 at retail's positions. */
#if !defined(FX_RUNTIME_C_PIECE) || FX_RUNTIME_C_PIECE == 5
/* Source: CoDUOMP.exe 0x004a0350..0x004a0392.
 * Name: same-module Mac symbol FX_GetBoneIndex. The Windows compiler inlines
 * Com_GetClientDObj's handle-table and shared-pool lookup. */
int32_t FX_GetBoneIndex(int32_t entityNum, const char *tagName)
{
    DObj *obj = Com_GetClientDObj(entityNum);
    uint16_t partName;

    if (obj == NULL) {
        return FX_BONE_INDEX_NOT_FOUND;
    }

    partName = SL_FindLowercaseString(tagName);
    if (partName != 0) {
        return DObjGetBoneIndexInternal(obj, partName);
    }
    return FX_BONE_INDEX_NOT_FOUND;
}
#endif

#if !defined(FX_RUNTIME_C_PIECE) || FX_RUNTIME_C_PIECE == 6
/* Source: CoDUOMP.exe 0x004a04f0..0x004a05a4.
 * Name: same-module Mac symbol FX_SetWind, which calls AngleVectors; the
 * Windows compiler inlines it (both FSINCOS pairs, the unused roll slots). */
void FX_SetWind(const vec2_t angles, float strength)
{
    vec3_t dir;

    AngleVectors(angles, dir, NULL, NULL);
    _VectorScale(dir, strength, theFxHelper.mWind);
}
#endif
