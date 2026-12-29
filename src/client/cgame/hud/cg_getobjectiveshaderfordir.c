#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

/*
 * CG_ObjectiveIcon (0x3002fd90) — the objective icon for direction
 * `dir` (0 level, 1 up, 2 down). An objective with its own shader config
 * string registers "<name without extension><suffix>" (Com_StripExtension in
 * place, strcat, trap_R_RegisterShaderNoMip all inlined); otherwise the
 * preregistered cgs.media.objectiveShaders[dir] is used. `dir` arrives in ECX under
 * LTCG; the 64-byte name buffer brings in the /GS cookie (units.mk).
 */
qhandle_t CG_ObjectiveIcon(int dir, int shaderIndex)
{
    const char *suffix[3] = { "", "_up", "_down" };
    char name[MAX_QPATH];

    if (shaderIndex && CG_ServerShaderName(shaderIndex, name, sizeof(name))) {
        Com_StripExtension(name, name);
        strcat(name, suffix[dir]);
        return trap_R_RegisterShaderNoMip(name, R_IMAGE_TRACK_HUD);
    }
    return cgs.media.objectiveShaders[dir];
}
