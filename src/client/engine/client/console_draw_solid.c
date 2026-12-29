#ifndef CONSOLE_DRAW_SOLID_C_DECLS
#define CONSOLE_DRAW_SOLID_C_DECLS
#include "console.h"

#include "cgame.h"
#include "../math/vector_math.h"
#include "../renderer/renderer_api.h"

#include <string.h>

enum {
    CON_VIRTUAL_WIDTH = 640,
    CON_VIRTUAL_HEIGHT = 480,
    CON_SMALL_CHAR_WIDTH = 8,
    CON_SMALL_CHAR_HEIGHT = 16,
    CON_VERSION_BASELINE_OFFSET = 18,
    CON_TEXT_BOTTOM_OFFSET = 48,
    CON_INPUT_BOTTOM_OFFSET = 32,
    CON_BACKSCROLL_INDICATOR_STEP = 4,
    CON_TEXT_FONT = 5,
    CON_TEXT_STYLE = 0
};

/* Exact stored Win32 float constants. SCREEN_SCALE_X is semantically 1/640;
 * CONSOLE_TEXT_SCALE is semantically 1/3. */
#define SCREEN_SCALE_X 0.0015625000232830644f /* 0x3acccccd */
#define CONSOLE_TEXT_SCALE 0.3333333432674408f /* 0x3eaaaaab */
#define CONSOLE_SEPARATOR_ALPHA 0.6000000238418579f /* 0x3f19999a */
#define COLOR_WHITE '7'
#endif /* CONSOLE_DRAW_SOLID_C_DECLS */

#if !defined(CONSOLE_DRAW_SOLID_C_PIECE) || CONSOLE_DRAW_SOLID_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0040a720..0x0040a77c.
 * Name and source boundary: exact same-module Mac symbol Con_DrawInput.
 * MSVC also inlines this helper at the end of Con_DrawSolidConsole. */
void Con_DrawInput(void)
{
    int32_t y;

    if (cls.state != CA_DISCONNECTED &&
        (cls.keyCatchers & KEYCATCH_CONSOLE) == 0) {
        return;
    }

    y =
        con.visiblePixelHeight - CON_INPUT_BOTTOM_OFFSET;

    re.SetColor(con.miniconColor);
    /* The original truncates xAdjust with _ftol2 (0x0040a74e, 0x0040a765). */
    SCR_DrawSmallChar(con.xAdjust, y, ']');
    Field_Draw(&g_consoleField, (int32_t)con.xAdjust + CON_SMALL_CHAR_WIDTH, y);
}
#endif

#if !defined(CONSOLE_DRAW_SOLID_C_PIECE) || CONSOLE_DRAW_SOLID_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0040afa0..0x0040b290.
 * Name and argument: exact same-module Mac symbol Con_DrawSolidConsole. The
 * Win32 optimizer inlines the console-string and input-line drawing wrappers. */
void Con_DrawSolidConsole(float frac)
{
    int32_t i, x, y;
    int32_t rows;
    const uint16_t *text;
    int32_t row;
    int32_t lines;
    vec4_t color;

    lines = cls.rendererConfig.vidHeight * frac;
    if (lines <= 0)
        return;

    if (lines > cls.rendererConfig.vidHeight)
        lines = cls.rendererConfig.vidHeight;

    /* on wide screens, we will center the text */
    con.xAdjust = CON_SMALL_CHAR_WIDTH;
    SCR_AdjustFrom640(&con.xAdjust, NULL, NULL, NULL);

    /* draw the background */
    y = frac * CON_VIRTUAL_HEIGHT - 2;
    if (y < 1)
        y = 0;
    else
        SCR_DrawPic(0, 0, CON_VIRTUAL_WIDTH, y, cls.consoleShader);

    color[0] = 0;
    color[1] = 0;
    color[2] = 0;
    color[3] = CONSOLE_SEPARATOR_ALPHA;
    SCR_FillRect(0, y, CON_VIRTUAL_WIDTH, 2, color);

    /* draw the version number */
    i = strlen(com_version->string);
    CL_LookupColor(COLOR_WHITE, color);
    SCR_DrawSmallStringExt(cls.rendererConfig.vidWidth - i * CON_SMALL_CHAR_WIDTH, lines - CON_VERSION_BASELINE_OFFSET,
                           com_version->string, color);

    /* draw the text */
    con.visiblePixelHeight = lines;
    rows = (lines - CON_SMALL_CHAR_WIDTH) / CON_SMALL_CHAR_WIDTH; /* rows of text to draw */

    y = lines - CON_TEXT_BOTTOM_OFFSET;

    /* draw from the bottom up */
    if (con.displayLine != con.currentLine) {
        /* draw arrows to show the buffer is backscrolled */
        CL_LookupColor(COLOR_WHITE, color);
        re.SetColor(color);
        for (x = 0; x < con.lineWidth; x += CON_BACKSCROLL_INDICATOR_STEP)
            SCR_DrawSmallChar((int32_t)con.xAdjust + (x + 1) * CON_SMALL_CHAR_WIDTH, y, '^');
        y -= CON_SMALL_CHAR_HEIGHT;
        rows--;
    }

    row = con.displayLine;

    if (con.lineCursor == 0)
        row--;

    CL_LookupColor(COLOR_WHITE, color);

    for (i = 0; i < rows; i++, y -= CON_SMALL_CHAR_HEIGHT, row--) {
        if (row < 0)
            break;
        if (con.currentLine - row >= con.totalLines) {
            /* past scrollback wrap point */
            continue;
        }

        text = con.text + (row % con.totalLines) * con.lineWidth;

        /* Mac call set: SCR_DrawConsoleString (inlined by Windows LTCG). */
        SCR_DrawConsoleString((int32_t)con.xAdjust, y, text, con.lineWidth, color);
    }

    /* draw the input prompt, user text, and cursor if desired */
    Con_DrawInput();

    re.SetColor(NULL);
}
#endif
