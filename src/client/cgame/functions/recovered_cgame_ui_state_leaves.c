// Small cgame/UI state leaves recovered from their complete machine-code bodies.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <math.h>

void CG_QuickMessage_f(void) /* 0x300176f0 */
{
    if (cg.snap != 0 &&
        (cg.snap->ps.playerStateFlags & PSF_ACTIVE_PLAYER) != 0) {
        (void)trap_UI_Popup("UIMENU_WM_QUICKMESSAGE");
    }
}

void CG_Purchase_f(void) /* 0x30017720 */
{
    if (cg.snap != 0 &&
        (cg.snap->ps.playerStateFlags & PSF_ACTIVE_PLAYER) != 0) {
        trap_UI_Popup("UIMENU_WM_PURCHASE");
    }
}

/* The corresponding Mac command-table leaves are CG_QuickMap_f and
 * CG_QuickMessage_f; the Windows menu strings distinguish the two entries. */
void CG_QuickMap_f(void) /* 0x30017750 */
{
    if (cg.snap != 0 &&
        (cg.snap->ps.playerStateFlags & PSF_ACTIVE_PLAYER) != 0) {
        (void)trap_UI_Popup("UIMENU_QUICKMAP");
    }
}
