/* Retail cgame bg_slidemove translation unit: the module units in retail address order. */
/* Retail keeps one abs body, PM_FloatAbs (bg_pmove); Q_fabs users inline it. */
#define Q_fabs PM_FloatAbs
/* Shared bg files include their retail-unit pieces in place unless the unit
 * includes them itself. */
#define BG_UNIT_PIECES
#include "bg/bg_pmove.h"

#include "bg/bg_verify_prone_position.c"
#pragma optimize("p", on)
#include "bg/bg_slide_move.c"
#pragma optimize("", on)
#include "bg/bg_step_slide_move.c"
