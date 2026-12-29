// Source: uo_cgame_mp_x86.dll 0x300191b0..0x30019361
//
// CG_DrawCenterString — Q3 cg_draw.c shape: while the center print's fade is
// live, draws each line (at most 75 glyphs) centered on the virtual screen at
// scale charWidth/32, the block centered on centerPrintY, stepping 1.2 line
// heights. An expired fade clears the print and its priority. The 1024-byte
// line buffer carries the /GS cookie (units.mk).

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

#include <stddef.h>

#define CG_CENTERPRINT_LINE_CHARS 75
#define CG_CENTERPRINT_FONT 0
#define CG_CENTERPRINT_STYLE 3
#define SCREEN_WIDTH 640

void CG_DrawCenterString(void)
{
    char *start;
    int l;
    float x, y, w, h;
    float scale;
    float *color;

    if (!cg.centerPrintTime) {
        return;
    }

    color = CG_FadeColor(cg.centerPrintTime, cg_centertime.value * 1000);
    if (!color) {
        cg.centerPrintTime = 0;
        cg.centerPrintPriority = 0;
        return;
    }

    trap_R_SetColor(color);

    scale = cg.centerPrintCharWidth / 32.0f;
    start = cg.centerPrint;
    h = trap_R_Text_Height(CG_CENTERPRINT_FONT, scale);
    y = cg.centerPrintY - cg.centerPrintLines * (h * 0.5f) - h;

    while (1) {
        char linebuffer[1024];

        for (l = 0; l < CG_CENTERPRINT_LINE_CHARS; l++) {
            if (!start[l] || start[l] == '\n') {
                break;
            }
            linebuffer[l] = start[l];
        }
        linebuffer[l] = 0;

        w = trap_R_Text_Width(linebuffer, CG_CENTERPRINT_FONT, scale, 0);
        x = (SCREEN_WIDTH - w) / 2;
        trap_R_Text_Paint(x, y, CG_CENTERPRINT_FONT, scale, color, linebuffer, 0, 0, CG_CENTERPRINT_STYLE);
        y += h * 1.2f;

        while (*start && (*start != '\n')) {
            start++;
        }
        if (!*start) {
            break;
        }
        start++;
    }

    trap_R_SetColor(NULL);
}

