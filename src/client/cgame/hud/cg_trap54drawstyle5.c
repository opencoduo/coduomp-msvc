// Source: uo_cgame_mp_x86.dll 0x3001d070..0x3001d0cb

#include "../client_recovered.h"

/* Both string sizes put the baseline at y + 16 - 2. */
#define CG_SMALLCHAR_HEIGHT 8
#define CG_SMALLSTRING_FONT 5  /* trap 54 font argument */
#define CG_SMALLSTRING_STYLE 0 /* trap 54 style argument */
#define CG_STRING_SCALE (1.0f / 3) /* 0x3eaaaaab */

void CG_Trap54DrawStyle5(float x, float y, const char *string, const vec4_t color)
{
    trap_R_Text_Paint(x, y + 16 - 2, CG_SMALLSTRING_FONT, CG_STRING_SCALE, color, string, CG_SMALLCHAR_HEIGHT, 0,
                      CG_SMALLSTRING_STYLE);
}
