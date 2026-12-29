#ifndef CONSOLE_CLEAR_C_DECLS
#define CONSOLE_CLEAR_C_DECLS
#include "console.h"

#include <stddef.h>
#include <string.h>
#endif /* CONSOLE_CLEAR_C_DECLS */

#if !defined(CONSOLE_CLEAR_C_PIECE) || CONSOLE_CLEAR_C_PIECE == 1
/* Registered by the client common initialization; original pointer
 * 0x04929080 and cvar name "cl_running" are both directly referenced (defined with the common.c globals). */
extern cvar_t *com_cl_running;

/* Source: CoDUOMP.exe 0x00409300..0x0040933c.
 * Name and signature: exact same-module Mac symbol Con_ClearMessageWindow. */
void Con_ClearMessageWindow(console_message_window_t *window)
{
    memset(window->lineStartTimes, 0, window->lineCapacity * sizeof(window->lineStartTimes[0]));
    memset(window->lineEndTimes, 0, window->lineCapacity * sizeof(window->lineEndTimes[0]));
    window->activeLineIndex = 0;
}

/* Source: CoDUOMP.exe 0x00409340..0x0040938a.
 * Name: exact same-module Mac symbol Con_ClearNotify. */
void Con_ClearNotify(void)
{
    Con_ClearMessageWindow(&con.gameMessageWindow);
    Con_ClearMessageWindow(&con.boldGameMessageWindow);
}

/* Source: CoDUOMP.exe 0x00409390..0x004093b5.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol Con_ClearMiniConsole. */
void Con_ClearMiniConsole(void)
{
    Con_ClearMessageWindow(&con.miniConsoleWindow);
}

/* Source: CoDUOMP.exe 0x004093c0..0x004093e5.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol Con_ClearSubtitles. */
void Con_ClearSubtitles(void)
{
    memset(con.subtitleWindow.lineStartTimes, 0, con.subtitleWindow.lineCapacity * sizeof(int));
    memset(con.subtitleWindow.lineEndTimes, 0, con.subtitleWindow.lineCapacity * sizeof(int));
    con.subtitleWindow.activeLineIndex = 0;
}
#endif

#if !defined(CONSOLE_CLEAR_C_PIECE) || CONSOLE_CLEAR_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0040b490..0x0040b52e.
 * Name and signature: exact same-module Mac symbol Con_Close. */
void Con_Close(void)
{
    if (com_cl_running->integer == 0)
        return;

    memset(g_consoleField.buffer, 0, sizeof(g_consoleField.buffer));
    g_consoleField.cursor = 0;
    g_consoleField.scroll = 0;
    g_consoleField.widthInChars = CON_INPUT_BUFFER_SIZE;

    Con_ClearNotify();
    /* The shared mini-console clear applies the original-bug capacity guard. */
    Con_ClearMiniConsole();
    Con_ClearSubtitles();
    cls.keyCatchers &= ~KEYCATCH_CONSOLE;
    con.finalFrac = 0.0f;
    con.displayFrac = 0.0f;
}
#endif
