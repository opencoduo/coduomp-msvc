#include "ui_module_loader.h"

#include "client/engine/client/cgame.h"
#include "qcommon/game_module_abi_types.h"
#include "qcommon/q_string.h"
#include "sound/alias/sound_alias.h"
#include "client/engine/system_localization.h"
#include "client/engine/system_platform.h"

#include <string.h>

extern void Com_Error(errorParm_t errorCode, const char *format, ...);

// Source: CoDUOMP.exe 0x04957f24: Quake 3 cl_ui.c's `uivm`, the cl_ui unit's only common object.
vm_t *uivm;

/* Source: CoDUOMP.exe 0x0041c300..0x0041c36b.
 * The VM_Create callee at 0x00468640 proves the native loader resolves
 * dllEntry/vmMain and invokes dllEntry with CL_UISystemCalls before returning
 * this record. The same-version Mac symbol/call record identifies the initial
 * 0x00437f40 call as Com_LoadSoundAliases. */
void CL_InitUI(void)
{
    intptr_t apiVersion;

    Com_LoadSoundAliases("menu", SND_ALIAS_BANK_COMMON);
    uivm = VM_Create("ui", CL_UISystemCalls);
    if (uivm == NULL) {
        Com_Error(ERR_FATAL, "\x15" "VM_Create on UI failed");
    }

    apiVersion = VM_Call(uivm, UIVM_GET_API_VERSION);
    if (apiVersion != UIVM_API_VERSION) {
        Com_Error(ERR_FATAL,
                  "\x15" "User Interface is version %d, expected %d",
                  (int32_t)apiVersion, UIVM_API_VERSION);
    }

    (void)VM_Call(uivm, UIVM_INIT);
}

/* Source: CoDUOMP.exe 0x0041c370..0x0041c38d.
 * Evidence: original objdump
 * at 0x0041c370. Exact same-version Mac symbol: UI_usesUniqueCDKey. */
int32_t UI_usesUniqueCDKey(void)
{
    if (uivm) {
        return VM_Call(uivm, UIVM_USES_UNIQUE_CD_KEY) == qtrue;
    } else {
        return qfalse;
    }
}

/* Source: CoDUOMP.exe 0x0041c390..0x0041c3a8.
 * Exact same-version Mac symbol: UI_checkKeyExec. */
int32_t UI_checkKeyExec(int32_t key)
{
    if (uivm) {
        return VM_Call(uivm, UIVM_CHECK_EXEC_KEY, key);
    } else {
        return qfalse;
    }
}

/* Source: CoDUOMP.exe 0x0041c3b0..0x0041c3cc.
 * Exact same-version Mac symbol: UI_GameCommand. */
qboolean UI_GameCommand(void)
{
    if (uivm == NULL)
        return qfalse;

    return (qboolean)VM_Call(uivm, UIVM_CONSOLE_COMMAND, cls.realtime);
}


/* NOT_FROM_ORIGINAL_SOURCE: ordinal placeholder, never called and never emitted (no bytes, no symbol); it exists only
 * for c2 ordinal numbering of CM_LoadMap (window W1, cl_parse..cl_ui: +40). Contents are arbitrary:
 * only the number of distinct new string literals counts (20 here = +40 ordinals). Literal length does not matter;
 * a literal repeated within one module counts once; the uncalled function itself and its Com_Printf calls cost
 * nothing. Keep the "&&&N" literals unique across the image. */
static void coduomp_cl_ui_ordinal_placeholder(void)
{
    Com_Printf("&&&1");
    Com_Printf("&&&2");
    Com_Printf("&&&3");
    Com_Printf("&&&4");
    Com_Printf("&&&5");
    Com_Printf("&&&6");
    Com_Printf("&&&7");
    Com_Printf("&&&8");
    Com_Printf("&&&9");
    Com_Printf("&&&10");
    Com_Printf("&&&11");
    Com_Printf("&&&12");
    Com_Printf("&&&13");
    Com_Printf("&&&14");
    Com_Printf("&&&15");
    Com_Printf("&&&16");
    Com_Printf("&&&17");
    Com_Printf("&&&18");
    Com_Printf("&&&19");
    Com_Printf("&&&20");
}
