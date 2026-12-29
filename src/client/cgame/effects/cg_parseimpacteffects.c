// Source: uo_cgame_mp_x86.dll 0x3001dd30..0x3001df86
//
// CG_ParseImpactEffects — parse one CSV impact-effect definition file.  Each
// non-comment row is:
//
//     effect-type, surface-type, effect-definition
//
// The first column selects one of the caller's effect-type rows, the second is
// resolved by the engine's surface-name service, and the third is copied into the
// corresponding 64-byte effectDef_t.  Empty third columns mark a deliberately
// optional surface definition.
// The same-module PPC name
// CG_ParseImpactEffects is corroborated by the caller CG_RegisterImpactEffects.

#include "../client_recovered.h"
#include "../globals.h"

#include <string.h>

#define CG_IMPACT_EFFECT_NAME_LAST 63
#define CG_SURFACE_TYPE_VEHICLE 23
#define CG_IMPACT_EFFECT_OPTIONAL_MARK 1

/* The effect name is copied unbounded; its last byte is preset to zero and a
 * nonzero byte there afterwards reports the overlong name (0x3001de9d).
 * Each branch skips the rest of its line itself, and the table entry is
 * indexed in place rather than through a pointer local: together these give
 * retail's zero constant in EDI, the third token in EAX and the entry address
 * in EDI after the parse (0x3001de8a). */
char *CG_ParseImpactEffects(const char *path, char *text, int32_t effectTypeCount,
                            const char *const *effectTypeNames, effectDef_t *defTables)
{
    char *token;
    int effectType;
    int surfaceType;

    while (1) {
        token = Com_Parse(&text);
        if (!text) {
            return NULL;
        }
        if (token[0] && token[0] != '#') {
            for (effectType = 0; effectType < effectTypeCount; effectType++) {
                if (!stricmp(effectTypeNames[effectType], token)) {
                    break;
                }
            }
            if (effectType == effectTypeCount) {
                return va("unknown effect type '%s' in first column of file '%s'", token, path);
            }

            token = Com_ParseOnLine(&text);
            if (!token[0]) {
                return va("missing surface type in second column of file '%s'", path);
            }
            surfaceType = trap_SurfaceTypeFromName(token);
            if (surfaceType < 0) {
                if (strcmp(token, "vehicle")) {
                    return va("unknown surface type '%s' in second column of file '%s'", token, path);
                }
                surfaceType = CG_SURFACE_TYPE_VEHICLE;
            }

            token = Com_ParseOnLine(&text);
            defTables[effectType * CG_IMPACT_SURFACE_TYPES + surfaceType].name[CG_IMPACT_EFFECT_NAME_LAST] = 0;
            strcpy(defTables[effectType * CG_IMPACT_SURFACE_TYPES + surfaceType].name, token);
            if (defTables[effectType * CG_IMPACT_SURFACE_TYPES + surfaceType].name[CG_IMPACT_EFFECT_NAME_LAST]) {
                return va("effect filename '%s' in third column of file '%s' is longer than %i characters", token,
                          path, CG_IMPACT_EFFECT_NAME_LAST);
            }
            if (!token[0]) {
                defTables[effectType * CG_IMPACT_SURFACE_TYPES + surfaceType].name[1] = CG_IMPACT_EFFECT_OPTIONAL_MARK;
            }
            Com_SkipRestOfLine(&text);
        } else {
            Com_SkipRestOfLine(&text);
        }
    }
}
