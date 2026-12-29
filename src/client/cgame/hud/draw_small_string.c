#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawSmallString (0x3001cff0)
 *
 * Q3 cg_drawtools.c shape: a white color with the caller's alpha, then the
 * small-character string draw. Its sibling CG_Trap54DrawStyle5 (0x3001d070) is
 * the matching CG_DrawSmallStringColor body. The text reaches cgame trap 54
 * (trap_R_Text_Paint, inlined): font 5, scale 1/3, adjust = character width
 * 8, baseline y + charHeight(16) - 2, style 0.
 */

#define SMALLCHAR_WIDTH 8
#define SMALLCHAR_HEIGHT 16
#define CG_SMALLSTRING_FONT 5      /* trap 54 font argument */
#define CG_STRING_SCALE (1.0f / 3) /* 0x3eaaaaab */
#define CG_TEXTSTYLE_NORMAL 0

void CG_DrawSmallString(float x, float y, const char *string, float alpha)
{
    float color[4];

    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = alpha;
    trap_R_Text_Paint(x, y + SMALLCHAR_HEIGHT - 2, CG_SMALLSTRING_FONT, CG_STRING_SCALE, color, string,
                      SMALLCHAR_WIDTH, 0, CG_TEXTSTYLE_NORMAL);
}
