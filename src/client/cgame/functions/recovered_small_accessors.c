// Small machine-code-exact accessors and default callbacks. Each body maps
// directly to the complete instruction record named in the adjacent comment.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "client/menu/ui_display_context_types.h"

// 0x300162f0 / 0x30016300 / 0x30016330: scriptVmExports defaults.
// Source RVA: 0x300162f0
script_function_callback_t CGAME_ABI_CDECL Scr_GetFunction(
    const char **name, int32_t *developerOnly)
{
    (void)name;
    (void)developerOnly;
    return NULL;
}
// Source RVA: 0x30016300
script_method_callback_t CGAME_ABI_CDECL Scr_GetMethod(
    const char **name, int32_t *developerOnly)
{
    (void)name;
    (void)developerOnly;
    return NULL;
}
