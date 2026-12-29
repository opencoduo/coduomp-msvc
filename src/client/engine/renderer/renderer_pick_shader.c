#include "renderer_api.h"

#include "../physics/cm_trace.h"
#include "../surface_types.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    R_PICK_SHADER_CONTENTS_MASK = 0x0f83fff7
};

#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

#define R_PICK_SHADER_TRACE_DISTANCE \
    262144.0f /* 0x48800000: the positive world-bound sentinel */

/* Source: CoDUOMP.exe 0x004f0a10..0x004f0c39.
 *
 * Name and six-argument renderer export: exact same-module Mac symbol
 * RE_PickShader, renderer export slot 43, and cgame syscall 110's sole
 * Windows caller.
 *
 * materialName intentionally has no size argument in the original interface;
 * the traced collision material is copied with strcpy. bufferSize bounds both
 * diagnostic flag buffers. As in the shipped code, a truncated strncpy leaves
 * its last byte nonzero and makes the query fail rather than repairing the
 * partial output. */
qboolean RE_PickShader(const vec3_t start, const vec3_t direction,
                       char *materialName, char *surfaceFlags,
                       char *contents, int32_t bufferSize)
{
    vec3_t end;
    trace_t trace;
    int surfaceType;
    int32_t surfaceLength;
    int32_t contentsLength;
    int i;

    VectorMA(start, R_PICK_SHADER_TRACE_DISTANCE, direction, end);

    trace.fraction = 1.0f;
    /* 0x004f0a61: mins and maxs are null (CM_Trace substitutes the origin). */
    CM_BoxTrace(&trace, start, end, NULL, NULL,
                CM_WORLD_MODEL, R_PICK_SHADER_CONTENTS_MASK, qfalse);

    if (trace.startsolid != 0 || trace.allsolid != 0 ||
        trace.fraction == 1.0f || trace.material == NULL) {
        return qfalse;
    }

    /* 0x004f0aab: unbounded copy of the traced material name. */
    strcpy(materialName, trace.material);

    surfaceFlags[0] = '\0';
    surfaceFlags[bufferSize - 1] = '\0';
    contents[0] = '\0';
    contents[bufferSize - 1] = '\0';

    surfaceType = (trace.surfaceFlags >> SURFACE_TYPE_SHIFT) & SURFACE_TYPE_MASK;
    if (surfaceType > SURFACE_TYPE_DEFAULT && surfaceType < SURFACE_TYPE_COUNT)
        strncpy(surfaceFlags, surfaceParms[surfaceType - 1].name, bufferSize);
    else
        strncpy(surfaceFlags, "^1default^7", bufferSize);
    if (surfaceFlags[bufferSize - 1] != '\0') {
        return qfalse;
    }
    surfaceLength = (int32_t)strlen(surfaceFlags);

    if (trace.contents & CONTENTS_SOLID)
        strncpy(contents, "solid", bufferSize);
    else
        strncpy(contents, "^3nonsolid^7", bufferSize);
    if (contents[bufferSize - 1] != '\0') {
        return qfalse;
    }
    contentsLength = (int32_t)strlen(contents);

    for (i = SURFACE_PARM_GENERAL_FIRST; surfaceParms[i].name != NULL; ++i) {
        if (((uint32_t)trace.surfaceFlags & surfaceParms[i].surfaceFlags) != 0U) {
            char *destination;

            surfaceFlags[surfaceLength++] = ' ';
            destination = surfaceFlags + surfaceLength;
            strncpy(destination, surfaceParms[i].name, (size_t)(bufferSize - surfaceLength));
            if (surfaceFlags[bufferSize - 1] != '\0') {
                return qfalse;
            }
            surfaceLength += (int32_t)strlen(destination);
        }

        if (((uint32_t)trace.contents & surfaceParms[i].contents) != 0U) {
            char *destination;

            contents[contentsLength++] = ' ';
            destination = contents + contentsLength;
            strncpy(destination, surfaceParms[i].name, (size_t)(bufferSize - contentsLength));
            if (contents[bufferSize - 1] != '\0') {
                return qfalse;
            }
            contentsLength += (int32_t)strlen(destination);
        }
    }

    return qtrue;
}
