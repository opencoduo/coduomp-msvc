#include "../client_recovered.h"
#include "../globals.h"

#include <string.h>

// Source: uo_cgame_mp_x86.dll 0x3002d6e0..0x3002d7e2
//
// CG_SafeTranslateString_Internal — resolve the localized text for the string `reference`
// (a "^"-coded string-editor token such as "CGAME_HEALTH") within domain
// `domain` ("cgame"), returning a pointer either to the engine-owned translated
// string or to the static result buffer cg_translatedString.
// 0x3002d6e0..0x3002d6f4: EAX = cgame_syscall(CG_SE_TRANSLATE_REFERENCE /* 0x38 */, reference).
//      Only the reference is pushed (ESI); on a nonzero return (JNZ 0x3002d7df ->
//      POP EDI; POP ESI; RET) the engine translation is returned directly.
//   2. 0x3002d6fa..0x3002d701: on a miss, read cg_languagewarnings.integer
//      (0x30452aec). If zero (JZ 0x3002d7c2) skip the diagnostic and just copy the
//      reference into the static buffer.
//   3. 0x3002d707..0x3002d72d: reporting enabled — select the diagnostic by
//      cg_languagewarningsaserrors.integer (0x30451b2c). Both messages are printed with
//      (domain, reference) as their two %s arguments (PUSH ESI=reference,
//      PUSH EDI=domain before the call):
//        - flag != 0 (JNZ falls through at 0x3002d710): fatal
//          Com_Error(7, "Could not translate %s string \"%s\"", domain,
//          reference). Level 7 is a raw com_error code (PUSH 0x7 at 0x3002d717)
//          not covered by the ERR_* enum in this build, so it is the literal 7.
//        - flag == 0 (JZ 0x3002d723): Com_Printf("^3WARNING: Could not translate
//          %s string \"%s\"\n", domain, reference).
//   4. 0x3002d730..0x3002d7b6: build "^1UNLOCALIZED(^7" + reference + "^1)^7" in
//      cg_translatedString: the 17-byte constant prefix at 0x30077b38 is copied by
//      inlined moves (0x3002d730..0x3002d764), the reference is appended with an
//      inlined strcat (strlen scan 0x3002d770 + rep movs 0x3002d78f/0x3002d796),
//      and the 6-byte constant suffix "^1)^7"+NUL from 0x30077b30/0x30077b34 is
//      appended as a dword+word store after re-scanning to the end. Returns
//      &cg_translatedString (0x3002d7bb).
//   5. 0x3002d7c2..0x3002d7da (report-disabled path): inlined strcpy of the
//      reference into cg_translatedString, then return &cg_translatedString.
//
// ABI (register calling convention, proven from every call site, e.g. 0x3002fca8
// EAX=0x30077b28="cgame", ECX=token): domain in EAX, reference in ECX; under
// LTCG the (reference, domain) prototype order selects that assignment. Returns
// char *. Callee-saved ESI/EDI restored on both RET paths; plain RET (no stack
// args). This is the domain-tagged sibling of CG_GetTranslatedVoiceChatString
// (0x3003a150) and CG_GetTranslatedLocationString (0x300310b0); they share the
// gating globals cg_languagewarnings.integer (0x30452aec) and
// cg_languagewarningsaserrors.integer (0x30451b2c).

char *CG_SafeTranslateString_Internal(const char *reference, const char *domain)
{
    char *translated;

    /* 0x3002d6e0..0x3002d6f4: a nonzero syscall result is the engine-owned translation. */
    translated = (char *)trap_SE_TranslateReference(reference);
    if (translated) {
        return translated;
    }

    if (cg_languagewarnings.integer) {
        if (cg_languagewarningsaserrors.integer) {
            Com_Error(ERR_LOCALIZATION, "Could not translate %s string \"%s\"", domain, reference);
        } else {
            Com_Printf("^3WARNING: Could not translate %s string \"%s\"\n", domain, reference);
        }
        /* 0x3002d750..0x3002d7da: inlined strcpy/strcat intrinsics; the buffer is unbounded as in retail. */
        strcpy(cg_translatedString, "^1UNLOCALIZED(^7");
        strcat(cg_translatedString, reference);
        strcat(cg_translatedString, "^1)^7");
        return cg_translatedString;
    }

    strcpy(cg_translatedString, reference);
    return cg_translatedString;
}
