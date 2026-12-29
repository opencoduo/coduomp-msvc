#ifndef SCRIPT_VARIABLE_CLIENT_C_DECLS
#define SCRIPT_VARIABLE_CLIENT_C_DECLS
#include "script_runtime.h"
#endif /* SCRIPT_VARIABLE_CLIENT_C_DECLS */

#if !defined(SCRIPT_VARIABLE_CLIENT_C_PIECE) || SCRIPT_VARIABLE_CLIENT_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00488120..0x00488160.
 * This distinct Windows entry has the same object-release operation as the
 * common variable subsystem, but no corresponding retained Linux entry has
 * yet been identified. */
void ScriptVariable_Release(uint16_t object)
{
    script_variable_node_t *node = &script_varNodes[object];

    if (node->payload.halves.valueOrRefCount != 0) {
        --node->payload.halves.valueOrRefCount;
        return;
    }

    ClearObject(object);
    FreeVariable(object);
}
#endif

#if !defined(SCRIPT_VARIABLE_CLIENT_C_PIECE) || SCRIPT_VARIABLE_CLIENT_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004884d0..0x004884d2.
 * Name and return type: same-module Mac symbol Scr_GetNumScriptThreads. */
int32_t Scr_GetNumScriptThreads(void)
{
    return 0;
}
#endif
