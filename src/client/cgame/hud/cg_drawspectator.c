#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/*
 * CG_DrawSpectator (0x3001b720; Mac CG_DrawSpectator, called from the
 * spectator arm of CG_Draw2D as here): the translated CGAME_SPECTATOR
 * line, centered horizontally at y 443 in white. Both trap wrappers are inlined.
 */

#define CG_SPECTATOR_FONT 4        /* big-string font, as CG_DrawBigString */
#define CG_SPECTATOR_TEXT_STYLE 3  /* trap 54 style word */

void CG_DrawSpectator(void)
{
    vec4_t color = {1.0f, 1.0f, 1.0f, 1.0f};
    const char *s = CG_SafeTranslateString("CGAME_SPECTATOR");
    float x = (640.0f - trap_R_Text_Width(s, CG_SPECTATOR_FONT, 0.33333334f, 0)) * 0.5f;

    trap_R_Text_Paint(x, 443.0f, CG_SPECTATOR_FONT, 0.33333334f, color, s, 0, 0, CG_SPECTATOR_TEXT_STYLE);
}
