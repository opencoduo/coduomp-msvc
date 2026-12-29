#include "../client_recovered.h"
#include "../globals.h"

#include <string.h>

// Source: uo_cgame_mp_x86.dll 0x3003a150..0x3003a242
//
// CG_GetTranslatedVoiceChatString — resolve the localized display text for a voice
// chat string reference. It first asks the engine to translate the reference via
// cgame_syscall(CG_SE_TRANSLATE_REFERENCE /* 0x38 */, string); if the engine returns a non-null
// pointer that translated string is returned directly. On a miss (return 0) the
// behavior depends on the cg_languagewarnings.integer flag:
//   - flag == 0: silently return a plain strcpy of the input in the static result
//     buffer cg_translatedVoiceChatString.
//   - flag != 0: emit a diagnostic — fatal BG_AnimParseError(7,...) when
//     cg_languagewarningsaserrors.integer is set, otherwise a Com_Printf warning — and
//     return an "^1UNLOCALIZED(^7" + input + "^1)^7" decorated placeholder built in
//     the same static buffer.
//
// Naming: adopted from the same-module (cgame_mp) PPC name bank
// (CG_GetTranslatedVoiceChatString, in the voice-chat cluster) and corroborated by
// the two hardcoded .rdata error strings that name the subject "voice chat string",
// and by the sole caller CG_VoiceChatLocal (0x3003a250). This is the voice-chat sibling of
// CG_SafeTranslateString_Internal (0x3002d6e0): same structure and shared gating globals
// (cg_languagewarnings.integer 0x30452aec, cg_languagewarningsaserrors.integer 0x30451b2c),
// but the domain here is fixed to voice chat and there is no format/domain argument.
//
// ABI: input string arrives in EAX (register calling convention). Returns a char *
// (either the engine-owned translated string or the static result buffer).

/* Level 7 is a raw com_error code not covered by the ERR_* enum in this build
 * (PUSH 0x7 at 0x3003a183). */
#define CG_VOICE_CHAT_TRANSLATE_ERROR_LEVEL 7

const char *CG_GetTranslatedVoiceChatString(const char *string)
{
    const char *translated;

    translated = (const char *)trap_SE_TranslateReference(string);
    if (translated) {
        return translated;
    }

    if (cg_languagewarnings.integer) {
        if (cg_languagewarningsaserrors.integer) {
            Com_Error(CG_VOICE_CHAT_TRANSLATE_ERROR_LEVEL, "Could not translate voice chat string \"%s\"", string);
        } else {
            Com_Printf("^3WARNING: Could not translate voice chat string \"%s\"\n", string);
        }
        strcpy(cg_translatedVoiceChatString, "^1UNLOCALIZED(^7");
        strcat(cg_translatedVoiceChatString, string);
        strcat(cg_translatedVoiceChatString, "^1)^7");
        return cg_translatedVoiceChatString;
    }

    strcpy(cg_translatedVoiceChatString, string);
    return cg_translatedVoiceChatString;
}
