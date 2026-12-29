#ifndef CONSOLE_MESSAGE_WINDOW_C_DECLS
#define CONSOLE_MESSAGE_WINDOW_C_DECLS
#include "console.h"

enum {
    CON_STANDARD_VISIBLE_LINES = 3,
    CON_STANDARD_SCROLL_MSEC = 250,
    CON_STANDARD_FADE_IN_MSEC = 250,
    CON_STANDARD_FADE_OUT_MSEC = 500
};
#endif /* CONSOLE_MESSAGE_WINDOW_C_DECLS */

#if !defined(CONSOLE_MESSAGE_WINDOW_C_PIECE) || CONSOLE_MESSAGE_WINDOW_C_PIECE == 1
/* Named after their cvar strings: retail 0x04e1cc0c and 0x04e1cc08, whose cl_console group order fits these keys. */
cvar_t *con_gamemessagetime;
cvar_t *con_boldgamemessagetime;
cvar_t *con_minicontime;
cvar_t *con_minicon;
cvar_t *con_miniconlines;

/* Source: CoDUOMP.exe 0x004095e0..0x00409616.
 * Name and signature: same-module Mac symbol Con_InitMessageWindow; argument
 * roles are proved by the original Con_OneTimeInit stores and update path. */
void Con_InitMessageWindow(console_message_window_t *window,
                           int32_t *lineStartTimes, int32_t *lineEndTimes,
                           int32_t *lineIndices, int32_t lineCapacity,
                           int32_t visibleLineCount, int32_t scrollTime,
                           int32_t fadeInTime, int32_t fadeOutTime)
{
    window->lineStartTimes = lineStartTimes;
    window->lineEndTimes = lineEndTimes;
    window->lineIndices = lineIndices;
    window->activeLineIndex = 0;
    window->lineCapacity = lineCapacity;
    window->visibleLineCount = visibleLineCount;
    window->scrollTime = scrollTime;
    window->fadeInTime = fadeInTime;
    window->fadeOutTime = fadeOutTime;
}
#endif

#if !defined(CONSOLE_MESSAGE_WINDOW_C_PIECE) || CONSOLE_MESSAGE_WINDOW_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00409960..0x00409acd.
 * Name: exact same-module Mac symbol Con_UpdateMessageWindowLine. The original
 * samples the millisecond clock separately for each stored value; the repeated
 * calls below preserve that observable ordering. */
void Con_UpdateMessageWindowLine(console_message_window_t *window,
                                 qboolean advanceLine,
                                 int32_t messageTime)
{
    int i;
    int index;
    int duration;

    window->lineStartTimes[window->activeLineIndex] = Sys_Milliseconds();
    window->lineEndTimes[window->activeLineIndex] = Sys_Milliseconds() + messageTime;
    window->lineIndices[window->activeLineIndex] = con.currentLine;

    if (!advanceLine || window->lineCapacity <= 0)
        return;

    window->activeLineIndex = (window->activeLineIndex + 1) % window->lineCapacity;

    for (i = 0; i < window->visibleLineCount; i++) {
        index = (window->activeLineIndex + i) % window->lineCapacity;
        if (window->lineEndTimes[index] - window->fadeOutTime > Sys_Milliseconds()) {
            duration = window->lineEndTimes[index] - window->lineStartTimes[index];
            window->lineStartTimes[index] = window->fadeOutTime - duration + Sys_Milliseconds();
            window->lineEndTimes[index] = window->fadeOutTime + Sys_Milliseconds();
        }
    }
}

/* Source: CoDUOMP.exe 0x00409ad0..0x00409b2a.
 * Name: exact same-module Mac symbol Con_UpdateNotifyLine. */
void Con_UpdateNotifyLine(console_message_destination_t destination,
                          qboolean advanceLine, int32_t messageTime)
{
    if (con.currentLine < 0)
        return;

    switch (destination) {
    case CON_DEST_MINICONSOLE:
        Con_UpdateMessageWindowLine(&con.miniConsoleWindow, advanceLine, messageTime);
        break;
    case CON_DEST_GAME_MESSAGE:
        Con_UpdateMessageWindowLine(&con.gameMessageWindow, advanceLine, messageTime);
        break;
    case CON_DEST_BOLD_GAME_MESSAGE:
        Con_UpdateMessageWindowLine(&con.boldGameMessageWindow, advanceLine, messageTime);
        break;
    case CON_DEST_SUBTITLE:
        Con_UpdateMessageWindowLine(&con.subtitleWindow, advanceLine, messageTime);
        break;
    }
}

/* Source: CoDUOMP.exe 0x00409b40..0x00409ba7.
 * Name and signature: exact same-module Mac symbol Con_Linefeed; parameter
 * roles are proved by its call sites and Con_UpdateNotifyLine dispatch. */
void Con_Linefeed(console_message_destination_t destination,
                  int32_t messageTime)
{
    int32_t i;

    /* mark time for transparent overlay */
    Con_UpdateNotifyLine(destination, qtrue, messageTime);

    con.lineCursor = 0;
    if (con.displayLine == con.currentLine)
        con.displayLine++;
    con.currentLine++;
    for (i = 0; i < con.lineWidth; i++)
        con.text[(con.currentLine % con.totalLines) * con.lineWidth + i] = CON_EMPTY_TEXT_CELL;
}

/* Source: CoDUOMP.exe 0x00409bb0..0x00409db9.
 * Name and signature: exact same-module Mac symbol Con_OneTimeInit. */
void Con_OneTimeInit(void)
{
    con_gamemessagetime = Cvar_Get("con_gamemessagetime", "5", 0);
    con_boldgamemessagetime = Cvar_Get("con_boldgamemessagetime", "8", 0);
    con_minicontime = Cvar_Get("con_minicontime", "4", CVAR_ARCHIVE);
    con_minicon = Cvar_Get("con_minicon", "0", CVAR_ARCHIVE);
    con_miniconlines = Cvar_Get("con_miniconlines", "5", CVAR_ARCHIVE);

    Con_InitMessageWindow(
        &con.gameMessageWindow, con.gameMessageStartTimes,
        con.gameMessageEndTimes, con.gameMessageLineIndices,
        CON_STANDARD_MESSAGE_CAPACITY, CON_STANDARD_VISIBLE_LINES,
        CON_STANDARD_SCROLL_MSEC, CON_STANDARD_FADE_IN_MSEC,
        CON_STANDARD_FADE_OUT_MSEC);
    Con_InitMessageWindow(
        &con.boldGameMessageWindow, con.boldMessageStartTimes,
        con.boldMessageEndTimes, con.boldMessageLineIndices,
        CON_STANDARD_MESSAGE_CAPACITY, CON_STANDARD_VISIBLE_LINES,
        CON_STANDARD_SCROLL_MSEC, CON_STANDARD_FADE_IN_MSEC,
        CON_STANDARD_FADE_OUT_MSEC);
    Con_InitMessageWindow(
        &con.subtitleWindow, con.subtitleStartTimes, con.subtitleEndTimes,
        con.subtitleLineIndices, CON_STANDARD_MESSAGE_CAPACITY,
        CON_STANDARD_VISIBLE_LINES, CON_STANDARD_SCROLL_MSEC,
        CON_STANDARD_FADE_IN_MSEC, CON_STANDARD_FADE_OUT_MSEC);

    if (con_miniconlines->integer > CON_MINICON_MAX_LINES)
        Cvar_Set("con_miniconlines", va("%d", CON_MINICON_MAX_LINES));
    Con_InitMessageWindow(
        &con.miniConsoleWindow, con.miniconStartTimes, con.miniconEndTimes,
        con.miniconLineIndices, con_miniconlines->integer,
        0, 0, 0, 0);

    con.miniconColor[0] = con.miniconColor[1] = con.miniconColor[2] = con.miniconColor[3] = 1.0f;

    con.lineWidth = -1;
    Con_CheckResize();
    con.initialized = qtrue;
}
#endif
