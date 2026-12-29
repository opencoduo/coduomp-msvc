#ifndef SYSTEM_CONSOLE_C_DECLS
#define SYSTEM_CONSOLE_C_DECLS
#include "reference_static_assert.h"
#include "system_console.h"

#include "system_localization.h"
#include "system_platform.h"
#include "system_input.h"
#include "system_event.h"
#include "client/cgame.h"
#include "client/console.h"
#include "platform/crt_boundary.h"
#include "renderer/renderer_cvars.h"
#include "server/server.h"
#include "sound/sound_system.h"
#include "qcommon/q_string.h"

#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Windows 2000 input messages and keys, defined here as the period SDK
 * headers do only for _WIN32_WINNT >= 0x0500. */
#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL 0x020a
#endif
#ifndef VK_XBUTTON1
#define VK_XBUTTON1 0x05
#endif
#ifndef VK_XBUTTON2
#define VK_XBUTTON2 0x06
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

enum {
    SYS_CONSOLE_PRINT_SOURCE_LIMIT = 16383,
    SYS_CONSOLE_PRINT_BUFFER_CAPACITY = 32768,
    SYS_CONSOLE_TEXT_RETAIN_LIMIT = 16384,
    SYS_CONSOLE_APPEND_POSITION = 65535,
    SYS_CONSOLE_SCROLL_TO_END_LINES = 65535,
    SYS_CONSOLE_SELECT_ALL_END = -1,
    SYS_CONSOLE_ERROR_TEXT_CAPACITY = 512,
    SYS_CONSOLE_INPUT_CAPACITY = 512,
    SYS_CONSOLE_INPUT_APPEND_LIMIT = 507,
    SYS_CONSOLE_HISTORY_COUNT = 64,
    SYS_CONSOLE_COPY_BUTTON_ID = 1,
    SYS_CONSOLE_QUIT_BUTTON_ID = 2,
    SYS_CONSOLE_CLEAR_BUTTON_ID = 3,
    SYS_CONSOLE_HIDDEN = 0,
    SYS_CONSOLE_VISIBLE = 1,
    SYS_CONSOLE_MINIMIZED = 2,
    SYS_ERROR_DIALOG_TYPE = 16
};

#define CODUOMP_WIN_ALLOW_ALT_TAB_DEFAULT "0"

/* Original storage 0x009d5950..0x009d5f9b: the Q3 console window record. */
typedef struct {
    HWND hWnd;                  /* 0x009d5950 */
    HWND hwndBuffer;
    HWND hwndButtonClear;
    HWND hwndButtonCopy;
    HWND hwndButtonQuit;
    HWND hwndErrorBox;
    HWND hwndErrorText;
    HBITMAP hbmLogo;
    HBITMAP hbmClearBitmap;
    HBRUSH hbrEditBackground;
    HBRUSH hbrErrorBackground;
    HFONT hfBufferFont;
    HFONT hfButtonFont;
    HWND hwndInputLine;
    char errorString[SYS_CONSOLE_ERROR_TEXT_CAPACITY];
    char consoleText[SYS_CONSOLE_INPUT_CAPACITY];
    char returnedText[SYS_CONSOLE_INPUT_CAPACITY];
    int32_t visLevel;
    qboolean quitOnClose;
    int32_t windowWidth;
    int32_t windowHeight;
    WNDPROC SysInputLineWndProc;
} WinConData;

/* Defined in piece 1, read by the window procedure in piece 2 (win_wndproc). */
extern cvar_t *vid_xpos;
extern cvar_t *vid_ypos;
extern cvar_t *win_allowalttab;
#endif /* SYSTEM_CONSOLE_C_DECLS */

#if !defined(SYSTEM_CONSOLE_C_PIECE) || SYSTEM_CONSOLE_C_PIECE == 1
/* win_syscon's region-1 .bss is laid out by c1 name key: win_historyEditLines
 * 0x009d0920, win_matchCount 0x009d5020, win_currentMatch 0x009d5028, Conbuf_AppendText's s_totalChars
 * 0x009d5428, win_findMatchIndex 0x009d542c, win_consoleField 0x009d5430, win_matchIndex 0x009d554c,
 * win_completionString 0x009d5550, s_wcd 0x009d5950, ConWndProc's s_timePolarity 0x009d5f9c, win_acLength
 * 0x009d5fa0. win_findMatchIndex/win_consoleField and win_matchIndex/win_completionString share a key; of two
 * equal keys the later declaration is laid out first, so each pair is declared in reverse. The two explicit-zero history counters are region 2 (0x0389fde4,
 * 0x0389fde8). Quake 3 names s_wcd/s_totalChars/s_timePolarity; the win_* console-completion names follow
 * the id-derived dedicated-console spelling and reproduce every retail position. Queued input is
 * s_wcd.consoleText (0x009d5b88); Sys_ConsoleInput moves it to s_wcd.returnedText (0x009d5d88), valid until
 * the next nonempty poll. */
static int32_t win_acLength;
static char win_currentMatch[CON_COMPLETION_MATCH_SIZE];
static int32_t win_matchCount;
static char win_completionString[CON_COMPLETION_MATCH_SIZE];
static int32_t win_matchIndex;
static console_input_field_t win_consoleField;
static int32_t win_findMatchIndex;
/* Order-chosen placeholder: retail region-2 word 0x0389fde0 is unreferenced and sits between
 * win_shared's Sys_Milliseconds flag (0x0389fddc) and these history counters (0x0389fde4/0x0389fde8). Region 2 is
 * laid out per unit in declaration order, so it is win_syscon's first explicit-zero object; no source name is known
 * (UO-only, no CoD 1 slot). */
static int32_t win_consoleUnused = 0;
static int32_t win_nextHistoryLine = 0;
static int32_t win_historyLine = 0;
static console_input_field_t win_historyEditLines[SYS_CONSOLE_HISTORY_COUNT];

static WinConData s_wcd;


/* Source: CoDUOMP.exe 0x0046e4f0..0x0046e918.
 * Evidence: repaired function record, the original switch
 * tables at 0x0046e91c..0x0046e93f, and PE imports for the Win32 calls.
 * Provisional established id-engine name: callback registered by
 * Sys_CreateConsole at 0x0046f34f. */
LRESULT CALLBACK ConWndProc(HWND window, UINT message,
                            WPARAM wParam, LPARAM lParam)
{
    enum {
        SYS_CONSOLE_ERROR_TIMER_ID = 1,
        SYS_CONSOLE_ERROR_TIMER_MSEC = 1000,
        SYS_CONSOLE_SIDE_INSET = 5,
        SYS_CONSOLE_CONTROL_WIDTH_INSET = 15,
        SYS_CONSOLE_OUTPUT_TOP = 40,
        SYS_CONSOLE_OUTPUT_HEIGHT_INSET = 100,
        SYS_CONSOLE_INPUT_HEIGHT = 20,
        SYS_CONSOLE_BUTTON_HEIGHT = 24,
        SYS_CONSOLE_DEFAULT_WIDTH = 620,
        SYS_CONSOLE_INPUT_GAP = 8,
        SYS_CONSOLE_BUTTON_ROW_GAP = 4,
        SYS_CONSOLE_BUTTON_WIDTH = 72,
        SYS_CONSOLE_BUTTON_SPACING = 2
    };
    char *cmdString;
    int cx, cy;
    float sx;
    int x, y, w, h;
    static qboolean s_timePolarity;
/* RGB() macro colours, as id's console: retail pushes immediates and its const
 * .rdata block holds no win_syscon objects. */
#define SYS_CONSOLE_OUTPUT_BACKGROUND RGB(0x56, 0x75, 0x64)
#define SYS_CONSOLE_ERROR_BACKGROUND RGB(0x80, 0x80, 0x80)
#define SYS_CONSOLE_OUTPUT_TEXT RGB(0xff, 0xff, 0xff)
#define SYS_CONSOLE_ERROR_FLASH_TEXT RGB(0xff, 0x00, 0x00)

    switch (message) {
    case WM_SIZE:
        /* Quake 3-family (NERVE) x/y/w/h layout: retail keeps w = cx - 15
         * in cx's register after spilling cx and advances y in h's register
         * (0x0046e534..0x0046e569); 1/620 and 72 are the floats at
         * 0x005b9f18/0x005b9f14. */
        cx = LOWORD(lParam);
        cy = HIWORD(lParam);
        sx = (float)cx / SYS_CONSOLE_DEFAULT_WIDTH;

        x = SYS_CONSOLE_SIDE_INSET;
        y = SYS_CONSOLE_OUTPUT_TOP;
        w = cx - SYS_CONSOLE_CONTROL_WIDTH_INSET;
        h = cy - SYS_CONSOLE_OUTPUT_HEIGHT_INSET;
        SetWindowPos(s_wcd.hwndBuffer, NULL, x, y, w, h, 0);

        y = y + h + SYS_CONSOLE_INPUT_GAP;
        h = SYS_CONSOLE_INPUT_HEIGHT;
        SetWindowPos(s_wcd.hwndInputLine, NULL, x, y, w, h, 0);

        y = y + h + SYS_CONSOLE_BUTTON_ROW_GAP;
        w = SYS_CONSOLE_BUTTON_WIDTH * sx;
        h = SYS_CONSOLE_BUTTON_HEIGHT;
        SetWindowPos(s_wcd.hwndButtonCopy, NULL, x, y, w, h, 0);

        x = x + w + SYS_CONSOLE_BUTTON_SPACING;
        SetWindowPos(s_wcd.hwndButtonClear, NULL, x, y, w, h, 0);

        x = cx - SYS_CONSOLE_CONTROL_WIDTH_INSET - w;
        SetWindowPos(s_wcd.hwndButtonQuit, NULL, x, y, w, h, 0);

        s_wcd.windowWidth = cx;
        s_wcd.windowHeight = cy;
        break;

    case WM_ACTIVATE:
        if (LOWORD(wParam) != WA_INACTIVE)
            SetFocus((HWND)s_wcd.hwndInputLine);

        if (dedicated && !dedicated->integer && com_viewlog) {
            /* if the viewlog is open, check to see if it's being minimized */
            if (com_viewlog->integer == SYS_CONSOLE_VISIBLE) {
                if (HIWORD(wParam))
                    Cvar_Set2("viewlog", "2", qtrue);
            } else if (com_viewlog->integer == SYS_CONSOLE_MINIMIZED) {
                if (!HIWORD(wParam))
                    Cvar_Set2("viewlog", "1", qtrue);
            }
        }
        break;

    case WM_CLOSE:
        if (dedicated && dedicated->integer) {
            cmdString = CopyStringInternal("quit");
            Sys_QueEvent(0, SE_CONSOLE, 0, 0, strlen(cmdString) + 1, cmdString);
        } else if (s_wcd.quitOnClose) {
            PostQuitMessage(0);
        } else {
            Sys_ShowConsole(SYS_CONSOLE_HIDDEN, qfalse);
            Cvar_Set2("viewlog", "0", qtrue);
        }
        return 0;

    case WM_CREATE:
        s_wcd.hbrEditBackground = CreateSolidBrush(SYS_CONSOLE_OUTPUT_BACKGROUND);
        s_wcd.hbrErrorBackground = CreateSolidBrush(SYS_CONSOLE_ERROR_BACKGROUND);
        SetTimer(window, SYS_CONSOLE_ERROR_TIMER_ID, SYS_CONSOLE_ERROR_TIMER_MSEC, NULL);
        break;

    case WM_ERASEBKGND:
        return DefWindowProcA(window, message, wParam, lParam);

    case WM_CTLCOLORSTATIC:
        if ((HWND)lParam == (HWND)s_wcd.hwndBuffer) {
            SetBkColor((HDC)wParam, SYS_CONSOLE_OUTPUT_BACKGROUND);
            SetTextColor((HDC)wParam, SYS_CONSOLE_OUTPUT_TEXT);
            return (LRESULT)s_wcd.hbrEditBackground;
        } else if ((HWND)lParam == (HWND)s_wcd.hwndErrorBox) {
            if (s_timePolarity & 1) {
                SetBkColor((HDC)wParam, SYS_CONSOLE_ERROR_BACKGROUND);
                SetTextColor((HDC)wParam, SYS_CONSOLE_ERROR_FLASH_TEXT);
            } else {
                SetBkColor((HDC)wParam, SYS_CONSOLE_ERROR_BACKGROUND);
                SetTextColor((HDC)wParam, 0);
            }
            return (LRESULT)s_wcd.hbrErrorBackground;
        }
        break;

    case WM_TIMER:
        if (wParam == SYS_CONSOLE_ERROR_TIMER_ID) {
            s_timePolarity = !s_timePolarity;
            if (s_wcd.hwndErrorBox)
                InvalidateRect((HWND)s_wcd.hwndErrorBox, NULL, FALSE);
        }
        break;

    case WM_COMMAND:
        if (wParam == SYS_CONSOLE_COPY_BUTTON_ID) {
            SendMessageA((HWND)s_wcd.hwndBuffer, EM_SETSEL, 0, -1);
            SendMessageA((HWND)s_wcd.hwndBuffer, WM_COPY, 0, 0);
        } else if (wParam == SYS_CONSOLE_QUIT_BUTTON_ID) {
            if (s_wcd.quitOnClose) {
                PostQuitMessage(0);
            } else {
                cmdString = CopyStringInternal("quit");
                Sys_QueEvent(0, SE_CONSOLE, 0, 0, strlen(cmdString) + 1, cmdString);
            }
        } else if (wParam == SYS_CONSOLE_CLEAR_BUTTON_ID) {
            SendMessageA((HWND)s_wcd.hwndBuffer, EM_SETSEL, 0, -1);
            SendMessageA((HWND)s_wcd.hwndBuffer, EM_REPLACESEL, FALSE, (LPARAM)"");
            UpdateWindow((HWND)s_wcd.hwndBuffer);
        }
        break;
    }

    return DefWindowProcA(window, message, wParam, lParam);
}

/* Source: CoDUOMP.exe 0x0046e940..0x0046e994.
 * Evidence: repaired function record.
 * Provisional role name: completion callback that selects the current
 * case-insensitive prefix match while cycling repeated Tab presses. */
static void Sys_ConsoleSelectMatch(const char *candidate)
{
    const int32_t prefixLength =
        (int32_t)strlen(win_completionString);

    if (Q_stricmpn(candidate, win_completionString, prefixLength) != 0) {
        return;
    }

    if (win_findMatchIndex ==
        win_matchIndex) {
        Q_strncpyz(win_currentMatch, candidate,
                   CON_COMPLETION_MATCH_SIZE);
    }
    ++win_findMatchIndex;
}

/* Source: CoDUOMP.exe 0x0046e9a0..0x0046ea38.
 * Evidence: repaired function record.
 * Provisional role name: command/cvar enumeration callback that counts prefix
 * matches and shortens the common completion text. */
static void Sys_ConsoleFindMatches(const char *candidate)
{
    int32_t i;

    if (Q_stricmpn(candidate, win_completionString, strlen(win_completionString)))
        return;

    win_matchCount++;
    if (win_matchCount == 1) {
        strncpy(win_currentMatch, candidate, sizeof(win_currentMatch) - 1);
        win_currentMatch[sizeof(win_currentMatch) - 1] = 0;
        return;
    }

    for (i = 0; candidate[i]; i++) {
        if (tolower(win_currentMatch[i]) != tolower(candidate[i]))
            win_currentMatch[i] = 0;
    }
    win_currentMatch[i] = 0;
}

/* Source: CoDUOMP.exe 0x0046ea40..0x0046ec07.
 * Evidence: repaired function record.
 * Provisional role name: appends tokenized arguments to the native console
 * field, preserving the original quote-if-space behavior. */
static void Sys_ConsoleConcatArgs(void)
{
    int32_t i;
    const char *arg;

    for (i = 1; i < Cmd_Argc(); i++) {
        Q_strcat(win_consoleField.buffer, CON_INPUT_BUFFER_SIZE, " ");
        arg = Cmd_Argv(i);
        while (*arg) {
            if (*arg == ' ') {
                Q_strcat(win_consoleField.buffer, CON_INPUT_BUFFER_SIZE, "\"");
                break;
            }
            arg++;
        }
        Q_strcat(win_consoleField.buffer, CON_INPUT_BUFFER_SIZE, Cmd_Argv(i));
        if (*arg == ' ')
            Q_strcat(win_consoleField.buffer, CON_INPUT_BUFFER_SIZE, "\"");
    }
}

/* Source: CoDUOMP.exe 0x0046ec10..0x0046ec51.
 * Provisional role name: retains the source suffix following a completed
 * token, or reconstructs it from the tokenized argument array. */
static void Sys_ConsoleConcatRemaining(const char *source,
                                       const char *separator)
{
    const char *const remaining = strstr(source, separator);

    if (remaining == NULL) {
        Sys_ConsoleConcatArgs();
        return;
    }

    Q_strcat(win_consoleField.buffer, CON_INPUT_BUFFER_SIZE,
             remaining + strlen(separator));
}

/* Source: CoDUOMP.exe 0x0046ec60..0x0046ec91.
 * Evidence: repaired function record.
 * Provisional role name: prints command-name completion matches. */
static void Sys_ConsolePrintMatches(const char *candidate)
{
    if (Q_stricmpn(candidate, win_currentMatch, win_acLength) == 0) {
        Sys_Print(va("  ^9%s^0\n", candidate));
    }
}

/* Source: CoDUOMP.exe 0x0046eca0..0x0046ece9.
 * Evidence: repaired function record.
 * Provisional role name: prints cvar completion matches with their values. */
static void Sys_ConsolePrintCvarMatches(const char *candidate)
{
    if (Q_stricmpn(candidate, win_currentMatch, win_acLength) == 0) {
        Sys_Print(va("  ^9%s = ^5%s^0\n", candidate, Cvar_VariableString(candidate)));
    }
}

/* Source: CoDUOMP.exe 0x0046ecf0..0x0046f0a1.
 * Provisional role name: completes the native Win32 console edit field,
 * cycling individual matches on later Tab presses. */
static void Sys_ConsoleCompleteCommand(qboolean showMatches)
{
    console_input_field_t temp;
    char *command;
    char punkBusterCommand[CON_PB_COMMAND_BUFFER_SIZE];
    char lastMatch[CON_COMPLETION_MATCH_SIZE];

    /* Retail 0x0046ed09 indexes past one leading slash. */
    command = &win_consoleField.buffer[win_consoleField.buffer[0] == '/' || win_consoleField.buffer[0] == '\\'];
    if (!coduo_crt_strnicmp(command, "pb_", 3)) {
        Q_strncpyz(punkBusterCommand, command, CON_INPUT_BUFFER_SIZE);
        if (!coduo_crt_strnicmp(punkBusterCommand, "pb_sv_", 6))
            PbServerCompleteCommand(punkBusterCommand, CON_INPUT_BUFFER_SIZE - 1);
        else
            PbClientCompleteCommand(punkBusterCommand, CON_INPUT_BUFFER_SIZE - 1);
        Com_sprintf(win_consoleField.buffer, sizeof(win_consoleField.buffer), "%s", punkBusterCommand);
        win_consoleField.cursor = strlen(win_consoleField.buffer);
        return;
    }

    if (!win_acLength) {
        /* only look at the first token for completion purposes */
        Cmd_TokenizeString(win_consoleField.buffer);

        Q_strncpyz(win_completionString, Cmd_Argv(0), sizeof(win_completionString));
        if (win_completionString[0] == '\\' || win_completionString[0] == '/')
            Q_strncpyz(win_completionString, win_completionString + 1, sizeof(win_completionString));

        win_matchCount = 0;
        win_matchIndex = 0;
        win_currentMatch[0] = 0;

        if (strlen(win_completionString) == 0)
            return;

        Cmd_CommandCompletion(Sys_ConsoleFindMatches);
        Cvar_CommandCompletion(Sys_ConsoleFindMatches);

        if (win_matchCount == 0)
            return; /* no matches */

        Com_Memcpy(&temp, &win_consoleField, sizeof(temp));

        if (win_matchCount == 1) {
            Com_sprintf(win_consoleField.buffer, sizeof(win_consoleField.buffer), "%s",
                        win_currentMatch);
            if (Cmd_Argc() == 1)
                Q_strcat(win_consoleField.buffer, sizeof(win_consoleField.buffer), " ");
            else
                Sys_ConsoleConcatRemaining(temp.buffer, win_completionString);
            win_consoleField.cursor = strlen(win_consoleField.buffer);
        } else {
            /* multiple matches, complete to shortest */
            Com_sprintf(win_consoleField.buffer, sizeof(win_consoleField.buffer), "%s",
                        win_currentMatch);
            win_acLength = win_consoleField.cursor = strlen(win_consoleField.buffer);
            Sys_ConsoleConcatRemaining(temp.buffer, win_completionString);
            showMatches = qtrue;
        }
    } else if (win_matchCount != 1) {
        /* get the next match and show instead */
        Q_strncpyz(lastMatch, win_currentMatch, sizeof(lastMatch));

        win_matchIndex++;
        if (win_matchIndex == win_matchCount)
            win_matchIndex = 0;
        win_findMatchIndex = 0;
        Cmd_CommandCompletion(Sys_ConsoleSelectMatch);
        Cvar_CommandCompletion(Sys_ConsoleSelectMatch);

        Com_Memcpy(&temp, &win_consoleField, sizeof(temp));

        /* and print it */
        Com_sprintf(win_consoleField.buffer, sizeof(win_consoleField.buffer), "%s", win_currentMatch);
        win_consoleField.cursor = strlen(win_consoleField.buffer);
        Sys_ConsoleConcatRemaining(temp.buffer, lastMatch);
    }

    if (win_matchCount == 1)
        win_acLength = strlen(win_currentMatch);

    if (showMatches && win_matchCount > 0) {
        temp = win_consoleField;
        temp.buffer[win_acLength] = 0;
        Sys_Print(va("] %s\n", temp.buffer));
        Cmd_CommandCompletion(Sys_ConsolePrintMatches);
        Cvar_CommandCompletion(Sys_ConsolePrintCvarMatches);
    }
}

/* Source: CoDUOMP.exe 0x0046f0b0..0x0046f30d.
 * and PE imports
 * identifying the Win32 edit-control operations.
 * Name: established id-engine Win32 console edit-control subclass. */
LRESULT CALLBACK InputLineWndProc(HWND window, UINT message,
                                  WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CHAR:
        (void)GetWindowTextA(
            (HWND)s_wcd.hwndInputLine,
            win_consoleField.buffer, CON_INPUT_BUFFER_SIZE);
        (void)SendMessageA(
            (HWND)s_wcd.hwndInputLine, EM_GETSEL, 0,
            (LPARAM)&win_consoleField.cursor);
        win_consoleField.scroll = 0;

        if (wParam == '\r') {
            /* Retail appends with no capacity test before the bounded
             * strncat (0x0046f12f) and then strcats the newline. */
            strncat(s_wcd.consoleText, win_consoleField.buffer, SYS_CONSOLE_INPUT_APPEND_LIMIT - strlen(s_wcd.consoleText));
            strcat(s_wcd.consoleText, "\n");

            (void)SetWindowTextA(
                (HWND)s_wcd.hwndInputLine, "");
            Sys_Print(va("]%s\n", win_consoleField.buffer));
            win_acLength = 0;

            if (win_consoleField.buffer[0] == '\0')
                return 0;

            win_historyEditLines[
                win_nextHistoryLine %
                    SYS_CONSOLE_HISTORY_COUNT] =
                win_consoleField;
            ++win_nextHistoryLine;
            win_historyLine = win_nextHistoryLine;
            return 0;
        }

        if (wParam == '\t') {
            Sys_ConsoleCompleteCommand(qfalse);
            (void)SetWindowTextA(
                (HWND)s_wcd.hwndInputLine,
                win_consoleField.buffer);
            (void)SendMessageA(
                (HWND)s_wcd.hwndInputLine, EM_SETSEL,
                (WPARAM)win_consoleField.cursor,
                (LPARAM)win_consoleField.cursor);
            return 0;
        }

        win_acLength = 0;
        break;

    case WM_KEYDOWN:
        /* Retail 0x0046f22e: VK_DOWN at the newest line returns without
         * reloading the history slot (jge 0x0046f2bc). */
        switch (wParam) {
        case VK_UP:
            if (win_nextHistoryLine - win_historyLine < SYS_CONSOLE_HISTORY_COUNT &&
                win_historyLine > 0) {
                win_historyLine--;
            }
            win_consoleField = win_historyEditLines[win_historyLine % SYS_CONSOLE_HISTORY_COUNT];
            (void)SetWindowTextA((HWND)s_wcd.hwndInputLine, win_consoleField.buffer);
            (void)SendMessageA((HWND)s_wcd.hwndInputLine, EM_SETSEL, (WPARAM)win_consoleField.cursor,
                               (LPARAM)win_consoleField.cursor);
            win_acLength = 0;
            return 0;
        case VK_DOWN:
            if (win_historyLine < win_nextHistoryLine) {
                win_historyLine++;
                win_consoleField = win_historyEditLines[win_historyLine % SYS_CONSOLE_HISTORY_COUNT];
                (void)SetWindowTextA((HWND)s_wcd.hwndInputLine, win_consoleField.buffer);
                (void)SendMessageA((HWND)s_wcd.hwndInputLine, EM_SETSEL, (WPARAM)win_consoleField.cursor,
                                   (LPARAM)win_consoleField.cursor);
            }
            win_acLength = 0;
            return 0;
        }
        break;

    case WM_KILLFOCUS:
        if ((HWND)wParam == (HWND)s_wcd.hWnd ||
            (HWND)wParam == (HWND)s_wcd.hwndErrorBox) {
            SetFocus(window);
            return 0;
        }
        break;

    default:
        break;
    }

    return CallWindowProcA(
        s_wcd.SysInputLineWndProc, window, message, wParam, lParam);
}

/* Source: CoDUOMP.exe 0x0046f310..0x0046f673.
 * its literal
 * window/class strings, and PE imports identifying every Win32 operation.
 * Name and no-argument signature: exact same-module Mac symbol
 * Sys_CreateConsole. */
void Sys_CreateConsole(void)
{
    enum {
        SYS_CONSOLE_ICON_RESOURCE_ID = 133,
        SYS_CONSOLE_CLIENT_WIDTH = 620,
        SYS_CONSOLE_CLIENT_HEIGHT = 450,
        /* The original centers the 620-wide client using 600 here. */
        SYS_CONSOLE_CENTERING_WIDTH = 600,
        SYS_CONSOLE_FONT_POINT_SIZE = 8,
        SYS_CONSOLE_POINTS_PER_INCH = 72,
        SYS_CONSOLE_INPUT_CONTROL_ID = 101,
        SYS_CONSOLE_OUTPUT_CONTROL_ID = 100,
        SYS_CONSOLE_INPUT_X = 6,
        SYS_CONSOLE_INPUT_Y = 400,
        SYS_CONSOLE_INPUT_WIDTH = 608,
        SYS_CONSOLE_INPUT_HEIGHT = 20,
        SYS_CONSOLE_BUTTON_WIDTH = 72,
        SYS_CONSOLE_BUTTON_HEIGHT = 24,
        SYS_CONSOLE_BUTTON_Y = 425,
        SYS_CONSOLE_COPY_BUTTON_X = 5,
        SYS_CONSOLE_CLEAR_BUTTON_X = 82,
        SYS_CONSOLE_QUIT_BUTTON_X = 542,
        SYS_CONSOLE_OUTPUT_X = 6,
        SYS_CONSOLE_OUTPUT_Y = 70,
        SYS_CONSOLE_OUTPUT_WIDTH = 606,
        SYS_CONSOLE_OUTPUT_HEIGHT = 324
    };
    const char *const consoleClassName = "CoD United Offensive WinConsole";
    const char *const consoleWindowTitle = "CoD United Offensive Console";
/* Style macros (retail immediates; no const .rdata objects). */
#define SYS_CONSOLE_WINDOW_STYLE (WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX)
#define SYS_CONSOLE_BUTTON_STYLE (WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON)

    HDC hDC;
    WNDCLASSA wc;
    RECT rect;
    int32_t nHeight;
    int32_t swidth;
    int32_t sheight;

    memset(&wc, 0, sizeof(wc));

    wc.style = 0;
    wc.lpfnWndProc = ConWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = g_wv.hInstance;
    wc.hIcon = LoadIconA(g_wv.hInstance, MAKEINTRESOURCEA(SYS_CONSOLE_ICON_RESOURCE_ID));
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    /* A WNDCLASS background brush may encode COLOR_* + 1 as a pseudo-handle;
     * COLOR_MENU + 1 is the original scalar value 5. */
    wc.hbrBackground = (HBRUSH)(INT_PTR)(COLOR_MENU + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = consoleClassName;

    if (!RegisterClassA(&wc))
        return;

    rect.left = 0;
    rect.right = SYS_CONSOLE_CLIENT_WIDTH;
    rect.top = 0;
    rect.bottom = SYS_CONSOLE_CLIENT_HEIGHT;
    AdjustWindowRect(&rect, SYS_CONSOLE_WINDOW_STYLE, FALSE);

    hDC = GetDC(GetDesktopWindow());
    swidth = GetDeviceCaps(hDC, HORZRES);
    sheight = GetDeviceCaps(hDC, VERTRES);
    ReleaseDC(GetDesktopWindow(), hDC);

    s_wcd.windowWidth = rect.right - rect.left + 1;
    s_wcd.windowHeight = rect.bottom - rect.top + 1;

    s_wcd.hWnd = CreateWindowExA(0, consoleClassName, consoleWindowTitle, SYS_CONSOLE_WINDOW_STYLE,
                                 (swidth - SYS_CONSOLE_CENTERING_WIDTH) / 2, (sheight - SYS_CONSOLE_CLIENT_HEIGHT) / 2,
                                 rect.right - rect.left + 1, rect.bottom - rect.top + 1, NULL, NULL, g_wv.hInstance, NULL);

    if (s_wcd.hWnd == NULL)
        return;

    hDC = GetDC((HWND)s_wcd.hWnd);
    nHeight = -MulDiv(
        SYS_CONSOLE_FONT_POINT_SIZE,
        GetDeviceCaps(hDC, LOGPIXELSY),
        SYS_CONSOLE_POINTS_PER_INCH);
    s_wcd.hfBufferFont = CreateFontA(
        nHeight, 0, 0, 0, FW_LIGHT,
        FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN,
        "Courier New");
    (void)ReleaseDC((HWND)s_wcd.hWnd, hDC);

    s_wcd.hwndInputLine = CreateWindowExA(
        WS_EX_CLIENTEDGE, "edit", NULL,
        WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
        SYS_CONSOLE_INPUT_X, SYS_CONSOLE_INPUT_Y,
        SYS_CONSOLE_INPUT_WIDTH, SYS_CONSOLE_INPUT_HEIGHT,
        (HWND)s_wcd.hWnd,
        (HMENU)(INT_PTR)SYS_CONSOLE_INPUT_CONTROL_ID,
        g_wv.hInstance, NULL);

    s_wcd.hwndButtonCopy = CreateWindowExA(
        0, "button", NULL, SYS_CONSOLE_BUTTON_STYLE,
        SYS_CONSOLE_COPY_BUTTON_X, SYS_CONSOLE_BUTTON_Y,
        SYS_CONSOLE_BUTTON_WIDTH, SYS_CONSOLE_BUTTON_HEIGHT,
        (HWND)s_wcd.hWnd,
        (HMENU)(INT_PTR)SYS_CONSOLE_COPY_BUTTON_ID,
        g_wv.hInstance, NULL);
    (void)SendMessageA(
        s_wcd.hwndButtonCopy, WM_SETTEXT, 0, (LPARAM)"copy");

    s_wcd.hwndButtonClear = CreateWindowExA(
        0, "button", NULL, SYS_CONSOLE_BUTTON_STYLE,
        SYS_CONSOLE_CLEAR_BUTTON_X, SYS_CONSOLE_BUTTON_Y,
        SYS_CONSOLE_BUTTON_WIDTH, SYS_CONSOLE_BUTTON_HEIGHT,
        (HWND)s_wcd.hWnd,
        (HMENU)(INT_PTR)SYS_CONSOLE_CLEAR_BUTTON_ID,
        g_wv.hInstance, NULL);
    (void)SendMessageA(
        s_wcd.hwndButtonClear, WM_SETTEXT, 0, (LPARAM)"clear");

    s_wcd.hwndButtonQuit = CreateWindowExA(
        0, "button", NULL, SYS_CONSOLE_BUTTON_STYLE,
        SYS_CONSOLE_QUIT_BUTTON_X, SYS_CONSOLE_BUTTON_Y,
        SYS_CONSOLE_BUTTON_WIDTH, SYS_CONSOLE_BUTTON_HEIGHT,
        (HWND)s_wcd.hWnd,
        (HMENU)(INT_PTR)SYS_CONSOLE_QUIT_BUTTON_ID,
        g_wv.hInstance, NULL);
    (void)SendMessageA(
        s_wcd.hwndButtonQuit, WM_SETTEXT, 0, (LPARAM)"quit");

    s_wcd.hwndBuffer = CreateWindowExA(
        WS_EX_CLIENTEDGE, "edit", NULL,
        WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL |
            ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        SYS_CONSOLE_OUTPUT_X, SYS_CONSOLE_OUTPUT_Y,
        SYS_CONSOLE_OUTPUT_WIDTH, SYS_CONSOLE_OUTPUT_HEIGHT,
        (HWND)s_wcd.hWnd,
        (HMENU)(INT_PTR)SYS_CONSOLE_OUTPUT_CONTROL_ID,
        g_wv.hInstance, NULL);
    (void)SendMessageA(
        (HWND)s_wcd.hwndBuffer, WM_SETFONT,
        (WPARAM)s_wcd.hfBufferFont, 0);

    /* SetWindowLongPtr is the pointer-width-safe spelling of the original
     * i386 SetWindowLongA(GWL_WNDPROC) operation. */
    s_wcd.SysInputLineWndProc = (WNDPROC)SetWindowLongPtrA(
        (HWND)s_wcd.hwndInputLine, GWLP_WNDPROC,
        (LONG_PTR)InputLineWndProc);
    (void)SendMessageA(
        (HWND)s_wcd.hwndInputLine, WM_SETFONT,
        (WPARAM)s_wcd.hfBufferFont, 0);

    (void)SetFocus((HWND)s_wcd.hwndInputLine);
    (void)UpdateWindow((HWND)s_wcd.hWnd);
    (void)SetForegroundWindow((HWND)s_wcd.hWnd);
    (void)SetFocus((HWND)s_wcd.hwndInputLine);
    s_wcd.visLevel = SYS_CONSOLE_HIDDEN;
}

/* Source: CoDUOMP.exe 0x0046f680..0x0046f6b5.
 * Name: established id-engine Win32 console boundary. The compiler inlines
 * the same body into Sys_Quit at 0x0046b4fd..0x0046b531. */
void Sys_DestroyConsole(void)
{
    if (s_wcd.hWnd != NULL) {
        ShowWindow((HWND)s_wcd.hWnd, SW_HIDE);
        CloseWindow((HWND)s_wcd.hWnd);
        DestroyWindow((HWND)s_wcd.hWnd);
        s_wcd.hWnd = NULL;
    }
}

/* Source: CoDUOMP.exe 0x0046f6c0..0x0046f72f.
 * Name and two-argument signature: exact same-module Mac symbol
 * Sys_ShowConsole. */
void Sys_ShowConsole(int32_t visibility, qboolean quitOnClose)
{
    s_wcd.quitOnClose = quitOnClose;
    if (visibility == s_wcd.visLevel)
        return;

    s_wcd.visLevel = visibility;
    if (s_wcd.hWnd == NULL)
        return;

    switch (visibility) {
    case SYS_CONSOLE_HIDDEN:
        ShowWindow((HWND)s_wcd.hWnd, SW_HIDE);
        return;
    case SYS_CONSOLE_VISIBLE:
        ShowWindow((HWND)s_wcd.hWnd, SW_SHOWNORMAL);
        SendMessageA((HWND)s_wcd.hwndBuffer, EM_LINESCROLL,
                     0, SYS_CONSOLE_SCROLL_TO_END_LINES);
        return;
    case SYS_CONSOLE_MINIMIZED:
        ShowWindow((HWND)s_wcd.hWnd, SW_MINIMIZE);
        return;
    default:
        Sys_Error("Invalid visLevel %d sent to Sys_ShowConsole\n",
                  visibility);
    }
}

/* Source: CoDUOMP.exe 0x0046f730..0x0046f759.
 * Name and return contract: exact same-module Mac symbol Sys_ConsoleInput.
 * The complete NUL-terminated queue is copied before the producer buffer's
 * first byte is cleared. */
char *Sys_ConsoleInput(void)
{
    if (s_wcd.consoleText[0] == 0)
        return NULL;

    strcpy(s_wcd.returnedText, s_wcd.consoleText);
    s_wcd.consoleText[0] = 0;
    return s_wcd.returnedText;
}

/* Source: CoDUOMP.exe 0x0046f760..0x0046f8e3.
 * Name: Quake 3 win_syscon.c Conbuf_AppendText (Sys_Print in win_main forwards to it, so every retail
 * caller reaches this body directly); its static s_totalChars is win_syscon region 1 at 0x009d5428, whose key
 * ?s_totalChars@?1??Conbuf_AppendText@@9@9 sorts between win_currentMatch and win_findMatchIndex as retail.
 * The Windows console keeps only the last 16383 source bytes, expands line endings to CRLF, and strips id
 * color escapes before appending to its edit control. */
void Conbuf_AppendText(const char *text)
{
    char buffer[SYS_CONSOLE_PRINT_BUFFER_CAPACITY];
    char *b = buffer;
    const char *msg;
    int32_t bufLen;
    int32_t i = 0;
    static uint32_t s_totalChars;

    if (strlen(text) > SYS_CONSOLE_PRINT_SOURCE_LIMIT)
        msg = text + strlen(text) - SYS_CONSOLE_PRINT_SOURCE_LIMIT;
    else
        msg = text;

    while (msg[i] && b - buffer < sizeof(buffer) - 1) {
        if (msg[i] == '\n' && msg[i + 1] == '\r') {
            b[0] = '\r';
            b[1] = '\n';
            b += 2;
            i++;
        } else if (msg[i] == '\r') {
            b[0] = '\r';
            b[1] = '\n';
            b += 2;
        } else if (msg[i] == '\n') {
            b[0] = '\r';
            b[1] = '\n';
            b += 2;
        } else if (&msg[i] && msg[i] == '^' && msg[i + 1] && msg[i + 1] != '^' && msg[i + 1] >= '0' &&
                   msg[i + 1] <= '9') {
            i++;
        } else {
            *b = msg[i];
            b++;
        }
        i++;
    }
    *b = 0;
    bufLen = b - buffer;

    s_totalChars += bufLen;
    if (s_totalChars > SYS_CONSOLE_TEXT_RETAIN_LIMIT) {
        SendMessageA(s_wcd.hwndBuffer, EM_SETSEL, 0, SYS_CONSOLE_SELECT_ALL_END);
        s_totalChars = bufLen;
    } else {
        SendMessageA(s_wcd.hwndBuffer, EM_SETSEL, SYS_CONSOLE_APPEND_POSITION, SYS_CONSOLE_APPEND_POSITION);
    }
    SendMessageA(s_wcd.hwndBuffer, EM_LINESCROLL, 0, SYS_CONSOLE_SCROLL_TO_END_LINES);
    SendMessageA(s_wcd.hwndBuffer, EM_SCROLLCARET, 0, 0);
    SendMessageA(s_wcd.hwndBuffer, EM_REPLACESEL, 0, (LPARAM)buffer);
}

/* Source: CoDUOMP.exe 0x0046f8f0..0x0046f99f.
 * Provisional Windows-source name: installs fatal text in the console,
 * replaces its input control with a static error control, and also presents
 * the localized modal error dialog. */
void Sys_SetErrorText(const char *text)
{
    strncpy(s_wcd.errorString, text,
            SYS_CONSOLE_ERROR_TEXT_CAPACITY - 1);
    s_wcd.errorString[SYS_CONSOLE_ERROR_TEXT_CAPACITY - 1] = '\0';

    if (s_wcd.hwndErrorBox != NULL)
        return;

    s_wcd.hwndErrorBox = CreateWindowExA(
        0, "static", NULL,
        WS_CHILD | WS_VISIBLE | SS_SUNKEN,
        6, 5, 606, 60,
        (HWND)s_wcd.hWnd, (HMENU)(uintptr_t)10,
        g_wv.hInstance, NULL);
    SendMessageA((HWND)s_wcd.hwndErrorBox, WM_SETFONT,
                 (WPARAM)s_wcd.hfBufferFont, 0);
    SetWindowTextA((HWND)s_wcd.hwndErrorBox, s_wcd.errorString);
    DestroyWindow((HWND)s_wcd.hwndInputLine);
    s_wcd.hwndInputLine = NULL;
    MessageBoxA(NULL, text, Sys_LocalizeString("WIN_ERROR"),
                SYS_ERROR_DIALOG_TYPE);
}

#endif

/* Piece 2 is retail's win_wndproc unit (0x0046f9a0..0x00470110, Quake III win_wndproc.c:
 * Alt-Tab, activation, key mapping and MainWndProc). Its literals follow win_syscon's run (vid_restart..vid_xpos
 * at 0x0059fdb8..0x0059fdf8 after "  ^9%s^0\n"); the key tables are its .data (0x005ca528, 0x005ca64c). */
#if !defined(SYSTEM_CONSOLE_C_PIECE) || SYSTEM_CONSOLE_C_PIECE == 2
/* Quake 3 win_wndproc.c's globals: the win_wndproc unit's common group in name-key order, r_fullscreen 0x0489bb6c,
 * g_wv 0x0489bb80, vid_ypos 0x0489bc30, win_allowalttab 0x0489bc34 (the cvar's name; its key fits, the former
 * win_allowAltTab's does not), vid_xpos 0x0489bc38. */
cvar_t *r_fullscreen;
WinVars_t g_wv;
cvar_t *vid_xpos;
cvar_t *vid_ypos;
cvar_t *win_allowalttab;

/* Quake 3 win_wndproc.c statics: win_wndproc region 1, MSH_MOUSEWHEEL 0x009d5fa4 and s_alttab_disabled
 * 0x009d5fa8. */
static UINT MSH_MOUSEWHEEL;
static qboolean s_alttab_disabled;

/* Source: CoDUOMP.exe 0x0046fae0..0x0046fb4c.
 * Evidence: the original
 * byte tables at 0x005ca528 and 0x005ca64c.
 * Name: established id-engine Win32 keyboard boundary. keyData is the low
 * 32-bit Win32 key-message lParam; its scan code and extended-key bit choose
 * between the original two translation-table columns. */
enum {
    WIN32_VIRTUAL_KEY_MAP_SIZE = VK_SCROLL + 1,
    WIN32_SCAN_CODE_MASK = 0xff0000,
    WIN32_GRAVE_SCAN_CODE = 0x290000,
    WIN32_EXTENDED_KEY_SHIFT = 24,
    WIN32_MAP_VIRTUAL_KEY_TO_CHARACTER = 2,
    WIN32_CHARACTER_MASK = 0xff,
    WIN32_ASCII_LIMIT = 127
};
typedef struct win32_foreign_key_s {
    uint8_t windowsCharacter;
    uint8_t engineCharacter;
}
win32_foreign_key_t;
/* Original tables at 0x005ca528 ([virtual key][extended]) and 0x005ca64c. */
uint8_t win32VirtualKeyMap[WIN32_VIRTUAL_KEY_MAP_SIZE][2] = {
    {0, 0},
    {K_MOUSE1, K_MOUSE1},
    {K_MOUSE2, K_MOUSE2},
    {0, 0},
    {K_MOUSE3, K_MOUSE3},
    {K_MOUSE4, K_MOUSE4},
    {K_MOUSE5, K_MOUSE5},
    {0, 0},
    {K_BACKSPACE, K_BACKSPACE},
    {K_TAB, K_TAB},
    {0, 0},
    {0, 0},
    {K_KP_5, 0},
    {K_ENTER, K_KP_ENTER},
    {0, 0},
    {0, 0},
    {K_SHIFT, K_SHIFT},
    {K_CTRL, K_CTRL},
    {K_ALT, K_ALT},
    {K_PAUSE, K_PAUSE},
    {K_CAPSLOCK, K_CAPSLOCK},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {K_ESCAPE, K_ESCAPE},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {K_SPACE, K_SPACE},
    {K_KP_PGUP, K_PGUP},
    {K_KP_PGDN, K_PGDN},
    {K_KP_END, K_END},
    {K_KP_HOME, K_HOME},
    {K_KP_LEFTARROW, K_LEFTARROW},
    {K_KP_UPARROW, K_UPARROW},
    {K_KP_RIGHTARROW, K_RIGHTARROW},
    {K_KP_DOWNARROW, K_DOWNARROW},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {K_KP_INS, K_INS},
    {K_KP_DEL, K_DEL},
    {0, 0},
    {'0', '0'},
    {'1', '1'},
    {'2', '2'},
    {'3', '3'},
    {'4', '4'},
    {'5', '5'},
    {'6', '6'},
    {'7', '7'},
    {'8', '8'},
    {'9', '9'},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {'a', 'A'},
    {'b', 'B'},
    {'c', 'C'},
    {'d', 'D'},
    {'e', 'E'},
    {'f', 'F'},
    {'g', 'G'},
    {'h', 'H'},
    {'i', 'I'},
    {'j', 'J'},
    {'k', 'K'},
    {'l', 'L'},
    {'m', 'M'},
    {'n', 'N'},
    {'o', 'O'},
    {'p', 'P'},
    {'q', 'Q'},
    {'r', 'R'},
    {'s', 'S'},
    {'t', 'T'},
    {'u', 'U'},
    {'v', 'V'},
    {'w', 'W'},
    {'x', 'X'},
    {'y', 'Y'},
    {'z', 'Z'},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {K_KP_INS, K_KP_INS},
    {K_KP_END, K_KP_END},
    {K_KP_DOWNARROW, K_KP_DOWNARROW},
    {K_KP_PGDN, K_KP_PGDN},
    {K_KP_LEFTARROW, K_KP_LEFTARROW},
    {K_KP_5, K_KP_5},
    {K_KP_RIGHTARROW, K_KP_RIGHTARROW},
    {K_KP_HOME, K_KP_HOME},
    {K_KP_UPARROW, K_KP_UPARROW},
    {K_KP_PGUP, K_KP_PGUP},
    {K_KP_STAR, K_KP_STAR},
    {K_KP_PLUS, K_KP_PLUS},
    {0, 0},
    {K_KP_MINUS, K_KP_MINUS},
    {K_KP_DEL, K_KP_DEL},
    {K_KP_SLASH, K_KP_SLASH},
    {K_F1, K_F1},
    {K_F2, K_F2},
    {K_F3, K_F3},
    {K_F4, K_F4},
    {K_F5, K_F5},
    {K_F6, K_F6},
    {K_F7, K_F7},
    {K_F8, K_F8},
    {K_F9, K_F9},
    {K_F10, K_F10},
    {K_F11, K_F11},
    {K_F12, K_F12},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {0, 0},
    {K_KP_NUMLOCK, K_KP_NUMLOCK},
    {0, 0},
};
win32_foreign_key_t win32ForeignKeyMap[] = {
    {181, K_CHAR_MICRO},
    {191, K_CHAR_INVERTED_QUESTION},
    {223, K_CHAR_SHARP_S},
    {224, K_CHAR_A_GRAVE},
    {225, K_CHAR_A_ACUTE},
    {228, K_CHAR_A_DIAERESIS},
    {229, K_CHAR_A_RING},
    {230, K_CHAR_AE},
    {231, K_CHAR_C_CEDILLA},
    {232, K_CHAR_E_GRAVE},
    {233, K_CHAR_E_ACUTE},
    {236, K_CHAR_I_GRAVE},
    {241, K_CHAR_N_TILDE},
    {242, K_CHAR_O_GRAVE},
    {243, K_CHAR_O_ACUTE},
    {246, K_CHAR_O_DIAERESIS},
    {248, K_CHAR_O_STROKE},
    {249, K_CHAR_U_GRAVE},
    {250, K_CHAR_U_ACUTE},
    {252, K_CHAR_U_DIAERESIS},
    {0, 0}
};

/* Source: CoDUOMP.exe 0x0046f9a0..0x0046fa10.
 * Provisional Windows-family name: disables Alt-Tab once, using an Alt+Tab
 * hotkey reservation on NT and SPI_SETSCREENSAVERRUNNING on older Windows. */
void WIN_DisableAltTab(void)
{
    if (s_alttab_disabled != qfalse)
        return;

    if (!Q_stricmp(Cvar_VariableString("arch"), "winnt")) {
        RegisterHotKey(NULL, 0, MOD_ALT, VK_TAB);
    } else {
        BOOL previousState;
        SystemParametersInfoA(SPI_SETSCREENSAVERRUNNING, TRUE,
                              &previousState, 0);
    }
    s_alttab_disabled = qtrue;
}

/* Source: CoDUOMP.exe 0x0046fa20..0x0046fa8c.
 * Provisional Windows-family name: exact inverse of WIN_DisableAltTab. */
void WIN_EnableAltTab(void)
{
    if (s_alttab_disabled == qfalse)
        return;

    if (!Q_stricmp(Cvar_VariableString("arch"), "winnt")) {
        UnregisterHotKey(NULL, 0);
    } else {
        BOOL previousState;
        SystemParametersInfoA(SPI_SETSCREENSAVERRUNNING, FALSE,
                              &previousState, 0);
    }
    s_alttab_disabled = qfalse;
}

/* Source: CoDUOMP.exe 0x0046fa90..0x0046fadf.
 * Name and two Boolean roles: established Win32 id-engine window boundary;
 * the WM_ACTIVATE caller proves active comes from LOWORD(wParam) !=
 * WA_INACTIVE and minimized from HIWORD(wParam). */
void AppActivate(qboolean active, qboolean minimized)
{
    g_wv.isMinimized = minimized;
    Key_ClearStates();

    if (active != qfalse && g_wv.isMinimized == qfalse) {
        g_wv.activeApp = qtrue;
        in_appactive = qtrue;
        return;
    }

    g_wv.activeApp = qfalse;
    in_appactive = qfalse;
    IN_DeactivateMouse();
}

static uint8_t MapKey(uint32_t virtualKey, int32_t keyData)
{
    uint32_t key;
    int32_t i;

    if ((keyData & WIN32_SCAN_CODE_MASK) == WIN32_GRAVE_SCAN_CODE)
        return '~';

    if (virtualKey > 0 && virtualKey <= VK_SCROLL) {
        key = win32VirtualKeyMap[virtualKey][(keyData >> WIN32_EXTENDED_KEY_SHIFT) & 1];
        if (key)
            return key;
    }

    key = MapVirtualKeyA(virtualKey, WIN32_MAP_VIRTUAL_KEY_TO_CHARACTER) & WIN32_CHARACTER_MASK;
    if (key <= WIN32_ASCII_LIMIT)
        return key;

    for (i = 0; win32ForeignKeyMap[i].windowsCharacter; i++) {
        if (key == win32ForeignKeyMap[i].windowsCharacter) {
            key = win32ForeignKeyMap[i].engineCharacter;
            break;
        }
    }
    return key;
}

/* Source: CoDUOMP.exe 0x0046fb50..0x0046ffb5.
 * its original
 * jump tables at 0x0046ffb8..0x00470102, and PE imports identifying every
 * Win32 call target.
 * Name: established id-engine Win32 window callback. The source keeps
 * DefWindowProcA as the common tail because the original forwards every
 * handled message except Alt-Enter, blocked screensaver commands, and the two
 * denied suspend-query messages. */
LRESULT CALLBACK MainWndProc(HWND window, UINT message,
                             WPARAM wParam, LPARAM lParam)
{
    enum {
        WIN_POWER_QUERY_SUSPEND = 0,
        WIN_POWER_QUERY_STANDBY = 1
    };

    (void)SetThreadExecutionState(ES_DISPLAY_REQUIRED);

    if (message == MSH_MOUSEWHEEL) {
        if ((int32_t)wParam > 0) {
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, K_MWHEELUP, qtrue, 0, NULL);
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, K_MWHEELUP, qfalse, 0, NULL);
        } else {
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, K_MWHEELDOWN, qtrue, 0, NULL);
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, K_MWHEELDOWN, qfalse, 0, NULL);
        }
        return DefWindowProcA(window, message, wParam, lParam);
    }

    switch (message) {
    case WM_CREATE:
        g_wv.hWnd = window;
        MSS_SetWindowHandle(window);
        vid_xpos = Cvar_Get("vid_xpos", "3", CVAR_ARCHIVE);
        vid_ypos = Cvar_Get("vid_ypos", "22", CVAR_ARCHIVE);
        r_fullscreen = Cvar_Get(
            "r_fullscreen", "1", CVAR_ARCHIVE | CVAR_LATCH);
        win_allowalttab = Cvar_Get(
            "win_allowalttab", CODUOMP_WIN_ALLOW_ALT_TAB_DEFAULT,
            CVAR_ARCHIVE | CVAR_LATCH);
        MSH_MOUSEWHEEL =
            RegisterWindowMessageA("MSWHEEL_ROLLMSG");

        if (r_fullscreen->integer != 0 &&
            win_allowalttab->integer == 0) {
            WIN_DisableAltTab();
        } else {
            WIN_EnableAltTab();
        }
        break;

    case WM_DESTROY:
        g_wv.hWnd = NULL;
        if (r_fullscreen->integer != 0)
            WIN_EnableAltTab();
        break;

    case WM_ACTIVATE:
        AppActivate(
            LOWORD((DWORD_PTR)wParam) != WA_INACTIVE ? qtrue : qfalse,
            (qboolean)HIWORD((DWORD_PTR)wParam));
        break;

    case WM_MOVE:
    {
        int32_t xPos, yPos;
        RECT r;
        LONG style;

        if (!r_fullscreen->integer) {
            xPos = (short)LOWORD(lParam); /* horizontal position */
            yPos = (short)HIWORD(lParam); /* vertical position */

            r.left = 0;
            r.top = 0;
            r.right = 1;
            r.bottom = 1;

            style = GetWindowLongA(window, GWL_STYLE);
            AdjustWindowRect(&r, style, FALSE);

            Cvar_SetValue("vid_xpos", xPos + r.left);
            Cvar_SetValue("vid_ypos", yPos + r.top);
            vid_xpos->modified = qfalse;
            vid_ypos->modified = qfalse;
            if (g_wv.activeApp)
                in_appactive = qtrue;
        }
        break;
    }

    case WM_CLOSE:
        Cbuf_AddText("quit");
        break;

    case WM_CHAR:
        Sys_QueEvent(g_wv.sysMsgTime, SE_CHAR, (int32_t)wParam, 0, 0, NULL);
        break;

    case WM_SYSKEYDOWN:
        if (wParam == VK_RETURN) {
            if (cls.state != CA_LOADING && r_fullscreen) {
                Cvar_SetValue("r_fullscreen", !r_fullscreen->integer);
                Cbuf_AddText("vid_restart\n");
            }
            return 0;
        }
        /* fall through */
    case WM_KEYDOWN:
    {
        const unsigned char key = MapKey((uint32_t)wParam, (int32_t)lParam);
        if (key != 0)
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, key, qtrue, 0, NULL);
        break;
    }

    case WM_SYSCOMMAND:
        if (wParam == SC_SCREENSAVE)
            return 0;
        break;

    case WM_KEYUP:
    case WM_SYSKEYUP:
    {
        const unsigned char key = MapKey((uint32_t)wParam, (int32_t)lParam);
        if (key != 0)
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, key, qfalse, 0, NULL);
        break;
    }

    case WM_MOUSEWHEEL:
        if ((int16_t)HIWORD(wParam) > 0) {
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, K_MWHEELUP, qtrue, 0, NULL);
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, K_MWHEELUP, qfalse, 0, NULL);
        } else {
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, K_MWHEELDOWN, qtrue, 0, NULL);
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, K_MWHEELDOWN, qfalse, 0, NULL);
        }
        break;

    case WM_POWERBROADCAST:
        if (wParam == WIN_POWER_QUERY_SUSPEND ||
            wParam == WIN_POWER_QUERY_STANDBY) {
            /* Windows SDK BROADCAST_QUERY_DENY (0x424d5144); retail returns the
             * immediate and keeps no const .rdata object. */
            return BROADCAST_QUERY_DENY;
        }
        break;

    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONUP:
    {
        int32_t buttonMask = 0;
        if ((wParam & MK_LBUTTON) != 0)
            buttonMask |= 1;
        if ((wParam & MK_RBUTTON) != 0)
            buttonMask |= 2;
        if ((wParam & MK_MBUTTON) != 0)
            buttonMask |= 4;
        IN_MouseEvent(buttonMask);
        break;
    }

    default:
        break;
    }

    return DefWindowProcA(window, message, wParam, lParam);
}
#endif
