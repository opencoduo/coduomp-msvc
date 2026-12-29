#include "compat/coduo_posix.h"
#include "collision_static_models.h"

#include "reference_client_crt.h"
#include "reference_client_crt.h"
#include "collision_world_sector.h"
#include "qcommon/com_parse.h"
#include "math/q_math.h"
#include "qcommon/hunk.h"
#include "qcommon/q_shared_types.h"
#include "animation/xmodel.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "collision_map_load.h"

#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))

void Com_Error(errorParm_t code, const char *format, ...);

enum {
    CM_STATIC_MODEL_AXIS_COUNT = 3,
    CM_STATIC_MODEL_NAME_BUFFER_SIZE = MAX_QPATH,
    CM_STATIC_MODEL_KEY_SIZE = MAX_QPATH,
    CM_STATIC_MODEL_XMODEL_PREFIX_LENGTH = 7
};
typedef char cm_static_model_name_has_prefix_and_payload_capacity[
    CM_STATIC_MODEL_NAME_BUFFER_SIZE >=
            CM_STATIC_MODEL_XMODEL_PREFIX_LENGTH + 2
        ? 1 : -1];


/*
 * Complete static collision-model construction and entity loader:
 *
 *   CoDUOMP.exe  0x004230e0..0x00423796
 *   coduo_lnxded 0x0805366c..0x08053fa1
 *
 * Platform bodies retain their proven allocator, parser/CRT, and
 * floating-point behavior. Retail copies every key, value and model name
 * into fixed 64-byte buffers with unbounded strcpy (0x004233c1, 0x00423640)
 * and skips the seven-byte model prefix without a length check.
 */

enum {
    CM_STATIC_MODEL_HUNK_ALIGNMENT = 32
};
/* Source: CoDUOMP.exe 0x004230e0..0x004230ed. Name: exact same-module Mac symbol
 * CM_Hunk_AllocXModelMesh. */
void *CM_Hunk_AllocXModelMesh(size_t size)
{
    return Hunk_AllocInternal(size);
}

/* Source: CoDUOMP.exe 0x004230f0..0x004230fd. Name: exact same-module Mac symbol
 * CM_Hunk_AllocXModel. */
void *CM_Hunk_AllocXModel(size_t size)
{
    return Hunk_AllocInternal(size);
}

/* Source: CoDUOMP.exe 0x00423100..0x004232e8.
 * Name: exact same-module Mac symbol CM_CreateStaticModel. */
void CM_CreateStaticModel(
    worldSectorAreaLink_t *areaLink,
    const char *modelName,
    const vec3_t origin,
    const vec3_t angles,
    const vec3_t scale)
{
    axis_t scaledAxis;

    if (modelName == NULL ||
        modelName[0] == '\0') {
        Com_Error(
            ERR_DROP,
            "\x15"
            "Invalid static model name @ %f %f %f\n",
            (double)origin[0],
            (double)origin[1],
            (double)origin[2]);
    }
    if (scale[0] == 0.0f) {
        Com_Error(
            ERR_DROP,
            "\x15"
            "Static model [%s] has x scale of 0.0\n",
            modelName);
    }
    if (scale[1] == 0.0f) {
        Com_Error(
            ERR_DROP,
            "\x15"
            "Static model [%s] has y scale of 0.0\n",
            modelName);
    }
    if (scale[2] == 0.0f) {
        Com_Error(
            ERR_DROP,
            "\x15"
            "Static model [%s] has z scale of 0.0\n",
            modelName);
    }

    areaLink->model = XModelPrecache(
        modelName, XMODEL_LOAD_SURFACES,
        CM_Hunk_AllocXModelMesh,
        CM_Hunk_AllocXModel);
    areaLink->origin[0] = origin[0];
    areaLink->origin[1] = origin[1];
    areaLink->origin[2] = origin[2];

    AnglesToAxis(angles, scaledAxis);
    VectorScale(scaledAxis[0], scale[0], scaledAxis[0]);
    VectorScale(scaledAxis[1], scale[1], scaledAxis[1]);
    VectorScale(scaledAxis[2], scale[2], scaledAxis[2]);

    MatrixInverse(scaledAxis, areaLink->inverseAxis);
    if (!XModelGetStaticBounds(areaLink->model, scaledAxis, areaLink->linkMins, areaLink->linkMaxs))
        return;

    VectorAdd(areaLink->linkMins, origin, areaLink->linkMins);
    VectorAdd(areaLink->linkMaxs, origin, areaLink->linkMaxs);

    if (XModelGetContents(areaLink->model) != 0)
        CM_LinkStaticModel(areaLink);
}

/* Source: CoDUOMP.exe 0x004232f0..0x00423796.
 * Name: exact same-module Mac symbol CM_LoadStaticModels. The first pass
 * counts misc_model entities, then the second parses the same entity string
 * into the exactly sized allocation. The source-only safety adaptation
 * classifies each key before Com_Parse reuses its token buffer and bounds the
 * only token retained beyond the current parse step: the model name. */
void CM_LoadStaticModels(void)
{
    char *data = cm.entityString;
    const char *token;
    char key[CM_STATIC_MODEL_KEY_SIZE];
    char value[CM_STATIC_MODEL_KEY_SIZE];
    char name[CM_STATIC_MODEL_NAME_BUFFER_SIZE];
    vec3_t origin;
    vec3_t angles;
    vec3_t scale;
    int32_t staticModelIndex;
    qboolean isMiscModel;

    cm.numStaticModels = 0;
    cm.staticModelList = NULL;

    // count the misc_model entities
    while (1) {
        token = Com_Parse(&data);
        if (!token[0] || token[0] != '{')
            break;

        isMiscModel = qfalse;
        while (1) {
            token = Com_Parse(&data);
            if (!token[0] || token[0] == '}')
                break;
            strcpy(key, token);

            token = Com_Parse(&data);
            if (!token[0])
                break;
            strcpy(value, token);

            if (!coduo_crt_stricmp(key, "classname") && !coduo_crt_stricmp(value, "misc_model"))
                isMiscModel = qtrue;
        }

        if (isMiscModel)
            cm.numStaticModels++;
    }

    if (!cm.numStaticModels)
        return;

    cm.staticModelList = Hunk_AllocInternal(cm.numStaticModels * sizeof(cm.staticModelList[0]));

    data = cm.entityString;
    staticModelIndex = 0;
    while (1) {
        token = Com_Parse(&data);
        if (!token[0] || token[0] != '{')
            break;

        name[0] = 0;
        origin[0] = origin[1] = origin[2] = 0.0f;
        angles[0] = angles[1] = angles[2] = 0.0f;
        scale[0] = scale[1] = scale[2] = 1.0f;
        isMiscModel = qfalse;

        while (1) {
            token = Com_Parse(&data);
            if (!token[0] || token[0] == '}')
                break;
            strcpy(key, token);

            token = Com_Parse(&data);
            if (!token[0])
                break;
            strcpy(value, token);

            if (!coduo_crt_stricmp(key, "classname")) {
                if (!coduo_crt_stricmp(value, "misc_model"))
                    isMiscModel = qtrue;
            } else if (!coduo_crt_stricmp(key, "model")) {
                strcpy(name, value);
            } else if (!coduo_crt_stricmp(key, "origin")) {
                sscanf(value, "%f %f %f", &origin[0], &origin[1], &origin[2]);
            } else if (!coduo_crt_stricmp(key, "angles")) {
                sscanf(value, "%f %f %f", &angles[0], &angles[1], &angles[2]);
            } else if (!coduo_crt_stricmp(key, "modelscale_vec")) {
                sscanf(value, "%f %f %f", &scale[0], &scale[1], &scale[2]);
            } else if (!coduo_crt_stricmp(key, "modelscale")) {
                scale[0] = scale[1] = scale[2] = coduo_compat_atof(value);
            }
        }

        if (isMiscModel) {
            // skip the "xmodel/" prefix
            CM_CreateStaticModel(&cm.staticModelList[staticModelIndex],
                                 name + CM_STATIC_MODEL_XMODEL_PREFIX_LENGTH, origin, angles, scale);
            staticModelIndex++;
        }
    }
}
