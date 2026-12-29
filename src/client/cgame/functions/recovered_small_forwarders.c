// Complete forwarding/accessor leaves recovered from the exact DLL instructions.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * 0x30004d40..0x30004d9a: the cgame bindings of the shared player-DObj
 * builder (Mac cgame symbols trap_DObjExists, BG_GetSurfIndex, BG_GetXModel,
 * BG_DObjCreate around BG_UpdatePlayerDObj). Retail keeps these bodies
 * without incoming references; BG_UpdatePlayerDObj inlines them.
 */

// Source RVA: 0x30004d40
qboolean trap_DObjExists(const DObj *obj)
{
    return obj != NULL;
}

// Source RVA: 0x30004d50 (Mac BG_GetSurfIndex: register category 7, return the 16-bit handle)
short BG_GetSurfIndex(const char *name)
{
    enum { WORLD_MODEL_CATEGORY = 7 };
    return trap_R_RegisterModel(name, WORLD_MODEL_CATEGORY);
}
