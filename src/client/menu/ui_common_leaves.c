#include "ui_runtime.h"

#include "ui_menu_globals.h"
#include "ui_parse.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * These complete UI-runtime utility leaves are instruction-identical between
 * the two authoritative Windows module binaries after rebasing:
 *
 *                               cgame          UI
 * Display_KeyBindPending       0x30057010     0x40018b70
 * AdjustFrom640                0x30057210     0x40018d70
 */

qboolean Display_KeyBindPending(void)
{
    return g_waitingForKey;
}
