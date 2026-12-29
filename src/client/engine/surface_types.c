#ifndef SURFACE_TYPES_C_DECLS
#define SURFACE_TYPES_C_DECLS
#include "reference_static_assert.h"
#include "client/cgame.h"

#include "qcommon/q_string.h"
#include "surface_types.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Declarations for objects defined in a later piece of this file. */
extern surfaceParm_t surfaceParms[];

#endif /* SURFACE_TYPES_C_DECLS */

#if !defined(SURFACE_TYPES_C_PIECE) || SURFACE_TYPES_C_PIECE == 1
/* surfaceParms (.data 0x005ce4c8) is defined at the top of the tr_backend unit (gl_state.c). */

/* Source: CoDUOMP.exe 0x00401db0..0x00401e03.
 * Name: exact same-module Mac symbol CL_SurfaceTypeFromName. */
surfaceType_t CL_SurfaceTypeFromName(const char *name)
{
    int32_t i;

    if (!stricmp(name, "default"))
        return SURFACE_TYPE_DEFAULT;

    for (i = 0; i < SURFACE_TYPE_INFO_COUNT; i++) {
        if (!stricmp(name, surfaceParms[i].name))
            return (surfaceParms[i].surfaceFlags >> SURFACE_TYPE_SHIFT) & SURFACE_TYPE_MASK;
    }

    return SURFACE_TYPE_INVALID;
}

/* Source: CoDUOMP.exe 0x00401e10..0x00401e28.
 * Name: exact same-module Mac symbol CL_SurfaceTypeToName. */
const char *CL_SurfaceTypeToName(int32_t surfaceType)
{
    if (surfaceType > SURFACE_TYPE_DEFAULT &&
        surfaceType < SURFACE_TYPE_COUNT) {
        return surfaceParms[surfaceType - 1].name;
    }
    return "default";
}
#endif

#if !defined(SURFACE_TYPES_C_PIECE) || SURFACE_TYPES_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0043d760..0x0043d7b3.
 * Name: exact same-module Mac symbol Com_SurfaceTypeFromName. This is a
 * distinct original entry point with the same table walk as the client
 * module-service version above. */
surfaceType_t Com_SurfaceTypeFromName(const char *name)
{
    int32_t i;

    if (!stricmp(name, "default"))
        return SURFACE_TYPE_DEFAULT;

    for (i = 0; i < SURFACE_TYPE_INFO_COUNT; i++) {
        if (!stricmp(name, surfaceParms[i].name))
            return (surfaceParms[i].surfaceFlags >> SURFACE_TYPE_SHIFT) & SURFACE_TYPE_MASK;
    }

    return SURFACE_TYPE_INVALID;
}

/* Source: CoDUOMP.exe 0x0043d7c0..0x0043d7d8.
 * Name: exact same-module Mac symbol Com_SurfaceTypeToName. */
const char *Com_SurfaceTypeToName(int32_t surfaceType)
{
    if (surfaceType > SURFACE_TYPE_DEFAULT &&
        surfaceType < SURFACE_TYPE_COUNT) {
        return surfaceParms[surfaceType - 1].name;
    }
    return "default";
}
#endif
