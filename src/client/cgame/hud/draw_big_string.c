#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawBigString (0x3001cf10)
 *
 * Q3 cg_drawtools.c shape: a white color with the caller's alpha, then the
 * big-character string draw. Its sibling CG_Trap54DrawStyle4 (0x3001cf90) is
 * the matching CG_DrawBigStringColor body. The text reaches cgame trap 54
 * (trap_R_Text_Paint, inlined): font 4, scale 1/3, adjust = character width,
 * baseline y + charHeight - 2, style 3 (shadowed). Callers: 0x30018078,
 * 0x30018316, 0x30019032.
 */

#define BIGCHAR_WIDTH 16
#define BIGCHAR_HEIGHT 16
#define CG_BIGSTRING_FONT 4        /* trap 54 font argument */
#define CG_STRING_SCALE (1.0f / 3) /* 0x3eaaaaab */
#define CG_TEXTSTYLE_SHADOWED 3

void CG_DrawBigString(float x, float y, const char *string, float alpha)
{
    float color[4];

    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = alpha;
    trap_R_Text_Paint(x, y + BIGCHAR_HEIGHT - 2, CG_BIGSTRING_FONT, CG_STRING_SCALE, color, string, BIGCHAR_WIDTH, 0,
                      CG_TEXTSTYLE_SHADOWED);
}
