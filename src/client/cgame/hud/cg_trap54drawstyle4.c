// Source: uo_cgame_mp_x86.dll 0x3001cf90..0x3001cfeb

#include "../client_recovered.h"

/* Both string sizes put the baseline at y + 16 - 2. */
#define CG_BIGCHAR_HEIGHT 16
#define CG_BIGSTRING_FONT 4  /* trap 54 font argument */
#define CG_BIGSTRING_STYLE 3 /* trap 54 style argument */
#define CG_STRING_SCALE (1.0f / 3) /* 0x3eaaaaab */

void CG_Trap54DrawStyle4(float x, float y, const char *string, const vec4_t color)
{
    trap_R_Text_Paint(x, y + 16 - 2, CG_BIGSTRING_FONT, CG_STRING_SCALE, color, string, CG_BIGCHAR_HEIGHT, 0,
                      CG_BIGSTRING_STYLE);
}
