#include "../client_recovered.h"
#include "../globals.h"

#include <string.h>

/*
 * CG_ServerShaderName (0x3002fd10) — copy the CS_SHADERS config string
 * for a shader index (1..255) into `dest`. Returns qfalse for an out-of-range
 * index, an empty string, or a name that does not fit `size` (unsigned strlen
 * compare). CG_ConfigString (0x3002c990) is inlined with its bounds-check
 * CG_Error; strlen and strcpy are compiler intrinsics. Under LTCG the
 * index arrives in EAX. Callers: 0x3002a01c, 0x3002a1e9, 0x3002fdca.
 */
qboolean CG_ServerShaderName(int index, char *dest, int size)
{
    const char *s;

    if (index <= 0 || index >= CS_SHADERS_COUNT) {
        return qfalse;
    }
    s = CG_ConfigString(CS_SHADERS + index);
    if (!s[0]) {
        return qfalse;
    }
    if (strlen(s) >= (size_t)size) {
        return qfalse;
    }
    strcpy(dest, s);
    return qtrue;
}
