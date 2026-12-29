/* Retail game bg_slidemove translation unit (0x2000e6e0..0x2000f7c0). */
/* Retail keeps one abs body, PM_FloatAbs (bg_pmove); Q_fabs users inline it. */
#define Q_fabs PM_FloatAbs
/* Shared bg files include their retail-unit pieces in place unless the unit
 * includes them itself; the game units include them in retail order. */
#define BG_UNIT_PIECES
#pragma optimize("p", on)
#include "bg/bg_slide_move.c"
#pragma optimize("", on)
#include "bg/bg_step_slide_move.c"
