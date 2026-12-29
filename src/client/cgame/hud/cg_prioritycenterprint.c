// Source: uo_cgame_mp_x86.dll 0x30019050..0x3001918c
//
// CG_PriorityCenterPrint — RTCW cg_draw.c shape: queue a center-screen
// message unless a pending one has higher priority. The text is localized
// (CG_TranslateMessage(str, "Center Print")), copied with the CRT strncpy,
// word-wrapped at the first space once a line reaches 75 glyphs (walking the
// CG_SE_READ_CHAR_FROM_STRING glyph iterator), shown for 2000 ms, and its lines
// counted, including literal "\n" escapes. The priority arrives in EAX under
// LTCG; y and charWidth are truncated into the integer fields.

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

#include <string.h>

#define CP_LINEWIDTH 75
#define CG_CENTERPRINT_TIME 2000

void CG_PriorityCenterPrint(const char *str, float y, float charWidth, int32_t priority)
{
    char *s;
    int c;
    int i;
    qboolean neednewline = qfalse;

    if (cg.centerPrintTime && priority < cg.centerPrintPriority) {
        return;
    }

    str = CG_TranslateMessage(str, "Center Print");
    Q_strncpyz(cg.centerPrint, str, sizeof(cg.centerPrint));
    cg.centerPrintPriority = priority;
    

    i = 0;
    s = cg.centerPrint;
    while (*s) {
        c = trap_SE_ReadCharFromString(&s, 0);
        if (c == '\n') {
            neednewline = qfalse;
            i = 0;
        } else {
            if (++i >= CP_LINEWIDTH) {
                neednewline = qtrue;
            }
            if (neednewline && c == ' ') {
                s[-1] = '\n';
                neednewline = qfalse;
                i = 0;
            }
        }
    }

    cg.centerPrintTime = cg.time + CG_CENTERPRINT_TIME;
    cg.centerPrintY = y;
    cg.centerPrintCharWidth = charWidth;

    cg.centerPrintLines = 1;
    s = cg.centerPrint;
    while (*s) {
        c = trap_SE_ReadCharFromString(&s, 0);
        if (c == '\n') {
            cg.centerPrintLines++;
        } else if (c == '\\' && *s == 'n') {
            cg.centerPrintLines++;
            s++;
        }
    }
}
