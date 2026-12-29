#include "../client_recovered.h"
#include "../globals.h"

#include <string.h>

// Source: uo_cgame_mp_x86.dll 0x300310b0..0x300311e1
//
// CG_GetTranslatedLocationString — localized display text for map location
// `location`: the CS_LOCATIONS config string (inlined CG_ConfigString), or
// "CGAME_UNKNOWN" when it is empty, translated by the engine. On a miss it
// follows CG_GetTranslatedVoiceChatString (0x3003a150): a plain copy, or with
// cl_languagewarnings a warning (fatal with cl_languagewarningsaserrors) and an
// "^1UNLOCALIZED(^7...^1)^7" placeholder, in the static result buffer. The
// location arrives in EAX under LTCG.

/* Level 7 is a raw com_error code not covered by the ERR_* enum in this build
 * (PUSH 0x7 at 0x30031117). */
#define CG_LOCATION_TRANSLATE_ERROR_LEVEL 7

const char *CG_GetTranslatedLocationString(int32_t location)
{
    const char *s;
    const char *translated;

    s = CG_ConfigString(CS_LOCATIONS + location);
    if (!s || !s[0]) {
        s = "CGAME_UNKNOWN";
    }

    translated = (const char *)trap_SE_TranslateReference(s);
    if (translated) {
        return translated;
    }

    if (cg_languagewarnings.integer) {
        if (cg_languagewarningsaserrors.integer) {
            Com_Error(CG_LOCATION_TRANSLATE_ERROR_LEVEL, "Could not translate map location string \"%s\"", s);
        } else {
            Com_Printf("^3WARNING: Could not translate map location string \"%s\"\n", s);
        }
        strcpy(cg_translatedLocationString, "^1UNLOCALIZED(^7");
        strcat(cg_translatedLocationString, s);
        strcat(cg_translatedLocationString, "^1)^7");
        return cg_translatedLocationString;
    }

    strcpy(cg_translatedLocationString, s);
    return cg_translatedLocationString;
}
