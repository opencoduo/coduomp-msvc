#include "../module/ui_functions.h"
#include <ctype.h>

// Source: uo_ui_mp_x86.dll 0x4000e370..0x4000e3dd
// Exact same-module PPC symbol: stristr.
const char *stristr(const char *string, const char *substring)
{
    int i;

    while (*string) {
        for (i = 0; substring[i] && string[i]; i++) {
            if (toupper(substring[i]) != toupper(string[i])) {
                break;
            }
        }
        if (!substring[i]) {
            return string;
        }
        string++;
    }
    return NULL;
}
