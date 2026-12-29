// Sources: uo_cgame_mp_x86.dll 0x300527e0..0x30052918 and
//          uo_ui_mp_x86.dll    0x40014330..0x40014468
//
// Item_EnableShowViaCvar — ui_shared.c menu-item show/hide (or enable/disable)
// predicate. It reads the item's linked cvar string value and
// matches it against a list of accepted tokens, exactly the same-module PPC-bank
// role Item_EnableShowViaCvar. Proven by:
//   - item arrives in ECX (thiscall this); `flag` is a single stack arg at [EBP+0x8],
//     caller-cleaned.
//   - item->enableCvar (+0x11c) names a cvar whose current string is fetched via
//     DC->getCVarString (DC+0x68) into a 0x400 buffer (0x3005284c).
//   - item->cvarTest (+0x120) is a whitespace/';'-separated value list, copied into a
//     zeroed 0x400 buffer via Q_strcat (0x3004e740) and tokenized with String_Parse
//     (0x300505a0); each token is compared case-insensitively to the cvar value with
//     Q_stricmpn (0x3004e620) using the 99999 (0x1869f) limit (i.e. Q_stricmp).
//   - item->cvarFlags (+0x124) ANDed with `flag` (0x30052893 TEST) selects polarity.
//
// Register/ABI notes recorded here, not modeled as source:
//   - MSVC /GS prologue: snapshot __security_cookie [0x30081650] into a frame slot
//     ([ESP+0x81c]) and verify it via __security_check_cookie (0x30061639, ECX=cookie)
//     before each RET.
//   - AND ESP,~7 frame alignment and callee register saves are ABI, not behavior.

#include "ui_runtime.h"

#include <string.h>

extern displayContextDef_t *DC;

void Q_strcat(char *destination, int32_t destinationSize,
              const char *source);
int32_t Q_stricmp(const char *left, const char *right);
qboolean String_Parse(char **data, const char **string);

qboolean Item_EnableShowViaCvar(itemDef_t *item, int flag)
{
    char script[MAX_STRING_CHARS], *p;

    memset(script, 0, sizeof(script));
    if (item && item->enableCvar && *item->enableCvar && item->cvarTest && *item->cvarTest) {
        char buff[MAX_STRING_CHARS];
        DC->getCVarString(item->cvarTest, buff, sizeof(buff));

        Q_strcat(script, sizeof(script), item->enableCvar);
        p = script;
        while (1) {
            const char *val;
            /* expect value then ; or NULL, NULL ends list */
            if (!String_Parse(&p, &val)) {
                return (item->cvarFlags & flag) ? qfalse : qtrue;
            }

            if (val[0] == ';' && val[1] == '\0') {
                continue;
            }

            /* enable it if any of the values are true */
            if (item->cvarFlags & flag) {
                if (Q_stricmp(buff, val) == 0) {
                    return qtrue;
                }
            } else {
                /* disable it if any of the values are true */
                if (Q_stricmp(buff, val) == 0) {
                    return qfalse;
                }
            }
        }
    }
    return qtrue;
}
