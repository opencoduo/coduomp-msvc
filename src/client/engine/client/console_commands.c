#ifndef CONSOLE_COMMANDS_C_DECLS
#define CONSOLE_COMMANDS_C_DECLS
#include "console.h"

#include "cgame.h"
#include "filesystem/filesystem.h"
#include "../platform/crt_boundary.h"

#include <stdlib.h>
#include <string.h>

#define CON_CHAT_FIELD_CHAR_HEIGHT 16.0f

enum {
    CON_CHAT_FIELD_WIDTH = 588,
    CON_TEAM_CHAT_FIELD_WIDTH = 543,
    CON_MESSAGE_COMMAND_SIZE = 1024
};
/* Declarations for objects defined in a later piece of this file. */
extern console_input_field_t g_consoleField;
extern console_input_field_t historyEditLines[CON_HISTORY_FIELD_COUNT];
extern int32_t historyLine;
extern int32_t nextHistoryLine;
extern int32_t con_fieldWidthPixels;
extern float con_fieldCharWidth;
extern float con_fieldCharHeight;
extern console_input_field_t chatField;
extern qboolean chat_team;
extern qboolean chat_squad;
extern int32_t chat_playerNum;

#endif /* CONSOLE_COMMANDS_C_DECLS */

#if !defined(CONSOLE_COMMANDS_C_PIECE) || CONSOLE_COMMANDS_C_PIECE == 1
/* The console field's source defaults are at 0x005c3d58..0x005c3d63. CL_InitRenderer later changes the pixel
 * width to the active video width minus 32 while retaining the 8x16 glyph metrics. The field itself and the
 * history state are Quake 3 keys.c globals, defined in key_input.c (cl_keys). */
int32_t con_fieldWidthPixels = 620;
float con_fieldCharWidth = 8.0f;
float con_fieldCharHeight = 16.0f;
/* Quake 3 cl_console.c's console_color: retail keeps the unreferenced { 1, 1, 1, 1 } right after the field
 * metrics (0x005c3d64..0x005c3d73), ahead of cl_input's keyNames. */
vec4_t console_color = { 1.0f, 1.0f, 1.0f, 1.0f };

/* Registered by Con_Init as con_restricted; original pointer 0x04e1cc04. */
cvar_t *con_restricted;
cvar_t *con_debug;
cvar_t *con_conspeed;
/* Registered as "cl_noprint"; original Win32 pointer is 0x04e1995c (defined in cl_main). */
extern cvar_t *cl_noprint;

/* Original Win32 console state begins at 0x04e1cc20. */
console_state_t con;

/* Source: CoDUOMP.exe 0x00408ec0..0x00408f5c.
 * Name and signature: exact same-module Mac symbol Con_ToggleConsole_f. */
void Con_ToggleConsole_f(void)
{

    /* Closing a full-screen console restarts the demo loop through the inlined
     * CL_StartDemoLoop: retail's "d1\n" is a cl_main literal (0x00594978). */
    if (cls.state == CA_DISCONNECTED && cls.keyCatchers == KEYCATCH_CONSOLE) {
        CL_StartDemoLoop();
        return;
    }

    if (con_restricted->integer != 0 &&
        keys[K_SHIFT].down == qfalse &&
        (cls.keyCatchers & KEYCATCH_CONSOLE) == 0) {
        return;
    }

    Field_Clear(&g_consoleField);
    g_consoleField.widthInPixels = con_fieldWidthPixels;
    g_consoleField.charWidth = con_fieldCharWidth;
    g_consoleField.charHeight = con_fieldCharHeight;
    g_consoleField.fixedSize = qtrue;
    cls.keyCatchers ^= KEYCATCH_CONSOLE;
}

/* Source: CoDUOMP.exe 0x00408f60..0x00408fca.
 * Name and signature: exact same-module Mac symbol Con_MessageMode_f. */
void Con_MessageMode_f(void)
{
    chat_playerNum = -1;
    chat_team = qfalse;
    chat_squad = qfalse;
    Field_Clear(&chatField);
    chatField.widthInPixels = CON_CHAT_FIELD_WIDTH;
    chatField.charWidth = 0.0f;
    chatField.charHeight = CON_CHAT_FIELD_CHAR_HEIGHT;
    chatField.fixedSize = qfalse;
    cls.keyCatchers ^= KEYCATCH_MESSAGE;
}

/* Source: CoDUOMP.exe 0x00408fd0..0x0040903e.
 * Name and signature: exact same-module Mac symbol Con_MessageMode2_f. */
void Con_MessageMode2_f(void)
{
    chat_playerNum = -1;
    chat_team = qtrue;
    chat_squad = qfalse;
    Field_Clear(&chatField);
    chatField.widthInPixels = CON_TEAM_CHAT_FIELD_WIDTH;
    chatField.charWidth = 0.0f;
    chatField.charHeight = CON_CHAT_FIELD_CHAR_HEIGHT;
    chatField.fixedSize = qfalse;
    cls.keyCatchers ^= KEYCATCH_MESSAGE;
}

/* Source: CoDUOMP.exe 0x00409040..0x004090c8.
 * Name and signature: exact same-module Mac symbol Con_MessageMode3_f. */
void Con_MessageMode3_f(void)
{
    chat_playerNum = VM_Call(cgvm, CGVM_CROSSHAIR_PLAYER);
    if (chat_playerNum < 0 || chat_playerNum >= MAX_CLIENTS) {
        chat_playerNum = -1;
        return;
    }

    chat_team = qfalse;
    chat_squad = qfalse;
    Field_Clear(&chatField);
    chatField.widthInPixels = CON_CHAT_FIELD_WIDTH;
    chatField.charWidth = 0.0f;
    chatField.charHeight = CON_CHAT_FIELD_CHAR_HEIGHT;
    chatField.fixedSize = qfalse;
    cls.keyCatchers ^= KEYCATCH_MESSAGE;
}

/* Source: CoDUOMP.exe 0x004090d0..0x0040913e.
 * Name and signature: exact same-module Mac symbol Con_MessageSquad_f. */
void Con_MessageSquad_f(void)
{
    chat_playerNum = -1;
    chat_team = qfalse;
    chat_squad = qtrue;
    Field_Clear(&chatField);
    chatField.widthInPixels = CON_TEAM_CHAT_FIELD_WIDTH;
    chatField.charWidth = 0.0f;
    chatField.charHeight = CON_CHAT_FIELD_CHAR_HEIGHT;
    chatField.fixedSize = qfalse;
    cls.keyCatchers ^= KEYCATCH_MESSAGE;
}

/* Source: CoDUOMP.exe 0x00409140..0x0040915d.
 * Name and signature: exact same-module Mac symbol Con_Clear_f. */
void Con_Clear_f(void)
{
    int32_t cell;

    for (cell = 0; cell < CON_TEXT_CELL_COUNT; ++cell)
        con.text[cell] = CON_EMPTY_TEXT_CELL;
    con.displayLine = con.currentLine;
}

/* Source: CoDUOMP.exe 0x00409160..0x004092f5.
 * Name and signature: exact same-module Mac symbol Con_Dump_f. */
void Con_Dump_f(void)
{
    int32_t l, x, i;
    uint16_t *line;
    int32_t f;
    char buffer[CON_DUMP_BUFFER_SIZE];

    if (Cmd_Argc() != 2) {
        Com_Printf("usage: condump <filename>\n");
        return;
    }

    Com_Printf("Dumped console text to %s.\n", Cmd_Argv(1));

    f = FS_FOpenFileWrite(Cmd_Argv(1));
    if (!f) {
        Com_Printf("ERROR: couldn't open.\n");
        return;
    }

    /* skip empty lines */
    for (l = con.currentLine - con.totalLines + 1; l <= con.currentLine; l++) {
        line = con.text + (l % con.totalLines) * con.lineWidth;
        for (x = 0; x < con.lineWidth; x++)
            if ((line[x] & 0xff) != ' ')
                break;
        if (x != con.lineWidth)
            break;
    }

    /* write the remaining lines */
    buffer[con.lineWidth] = 0;
    for (; l <= con.currentLine; l++) {
        line = con.text + (l % con.totalLines) * con.lineWidth;
        for (i = 0; i < con.lineWidth; i++)
            buffer[i] = line[i] & 0xff;
        for (x = con.lineWidth - 1; x >= 0; x--) {
            if (buffer[x] == ' ')
                buffer[x] = 0;
            else
                break;
        }
        strcat(buffer, "\n");
        FS_Write(buffer, strlen(buffer), f);
    }

    FS_FCloseFile(f);
}
#endif

#if !defined(CONSOLE_COMMANDS_C_PIECE) || CONSOLE_COMMANDS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00409620..0x004097f7.
 * Name and source-level helper calls: exact same-module Mac symbol
 * Con_JumpToDemoEnd_f. The Windows optimizer inlines FS_Seek, FS_FTell, and
 * FS_filelength after the first calls to each helper. The optional argument
 * is the number of file bytes to leave unread at the end. If playback is
 * already within that trailing span, the original rewinds before scanning. */
void Con_JumpToDemoEnd_f(void)
{
    int32_t trailingBytes;
    int32_t currentPosition;
    int32_t fileLength;

    if (clc.demoPlayback == qfalse ||
        clc.demoFile == 0) {
        return;
    }

    trailingBytes =
        Cmd_Argc() >= 2 ? coduo_crt_atoi(Cmd_Argv(1)) : 0;

    currentPosition =
        FS_FTell(clc.demoFile);
    fileLength =
        FS_filelength(clc.demoFile);
    if ((int32_t)((uint32_t)fileLength -
                  (uint32_t)trailingBytes) <
        currentPosition) {
        (void)FS_Seek(
            clc.demoFile, 0, FS_SEEK_ORIGIN_SET);
    }

    while (clc.demoFile != 0) {
        int32_t remainingBytes;
        currentPosition =
            FS_FTell(clc.demoFile);
        fileLength =
            FS_filelength(clc.demoFile);
        remainingBytes =
            (int32_t)((uint32_t)fileLength -
                      (uint32_t)currentPosition);
        if (remainingBytes < trailingBytes)
            break;

        CL_ReadDemoMessage();
        cl.serverTime = cl.snap.serverTime;
        cls.realtime =
            (int32_t)((uint32_t)cl.snap.serverTime -
                      (uint32_t)cl.serverTimeDelta);
    }
}

/* Source: CoDUOMP.exe 0x00409800..0x0040995f.
 * Name and signature: exact same-module Mac symbol Con_Init. */
void Con_Init(void)
{
    int32_t history;

    con_conspeed = Cvar_Get("scr_conspeed", "3", 0);
    con_debug = Cvar_Get("con_debug", "0", CVAR_ARCHIVE);
    con_restricted = Cvar_Get("con_restricted", "0", CVAR_INIT);

    Field_Clear(&g_consoleField);
    g_consoleField.widthInPixels = con_fieldWidthPixels;
    g_consoleField.charWidth = con_fieldCharWidth;
    g_consoleField.charHeight = con_fieldCharHeight;
    g_consoleField.fixedSize = qtrue;

    for (history = 0; history < CON_HISTORY_FIELD_COUNT; ++history) {
        Field_Clear(&historyEditLines[history]);
        historyEditLines[history].widthInPixels = con_fieldWidthPixels;
        historyEditLines[history].charWidth = con_fieldCharWidth;
        historyEditLines[history].charHeight = con_fieldCharHeight;
        historyEditLines[history].fixedSize = qtrue;
    }

    Cmd_AddCommand("toggleconsole", Con_ToggleConsole_f);
    Cmd_AddCommand("messagemode", Con_MessageMode_f);
    Cmd_AddCommand("messagemode2", Con_MessageMode2_f);
    Cmd_AddCommand("messagemode3", Con_MessageMode3_f);
    Cmd_AddCommand("messagesquad", Con_MessageSquad_f);
    Cmd_AddCommand("clear", Con_Clear_f);
    Cmd_AddCommand("condump", Con_Dump_f);
    Cmd_AddCommand("jumptodemoend", Con_JumpToDemoEnd_f);
}
#endif

#if !defined(CONSOLE_COMMANDS_C_PIECE) || CONSOLE_COMMANDS_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0040e360..0x0040e714.
 * Name and signature: exact same-module Mac symbol Console_Key. The Windows
 * optimizer copies whole 284-byte history records with REP MOVSD and inlines
 * Con_Bottom as con.displayLine = con.currentLine. */
void Console_Key(int32_t key)
{

    if (key == 'l' && keys[K_CTRL].down != qfalse) {
        Cbuf_AddText("clear\n");
        return;
    }

    if (key == K_ENTER || key == K_KP_ENTER) {
        char command[CON_MESSAGE_COMMAND_SIZE];

        if ((cl_autocmd->integer != 0 || cls.state != CA_ACTIVE) &&
            g_consoleField.buffer[0] != '\\' &&
            g_consoleField.buffer[0] != '/') {
            strncpy(command, g_consoleField.buffer, sizeof(command) - 1);
            command[sizeof(command) - 1] = '\0';
            Com_sprintf(g_consoleField.buffer, CON_INPUT_BUFFER_SIZE,
                        "\\%s", command);
            ++g_consoleField.cursor;
        }

        Com_Printf("]%s\n", g_consoleField.buffer);

        if (g_consoleField.buffer[0] != '\\' &&
            g_consoleField.buffer[0] != '/') {
            if (g_consoleField.buffer[0] == '\0')
                return;

            Cbuf_AddText("cmd say ");
            Cbuf_AddText(g_consoleField.buffer);
        } else {
            Cbuf_AddText(&g_consoleField.buffer[1]);
        }
        Cbuf_AddText("\n");

        historyEditLines[
            nextHistoryLine % CON_HISTORY_FIELD_COUNT] = g_consoleField;
        ++nextHistoryLine;
        historyLine = nextHistoryLine;

        memset(g_consoleField.buffer, 0, sizeof(g_consoleField.buffer));
        g_consoleField.cursor = 0;
        g_consoleField.scroll = 0;
        g_consoleField.widthInChars = CON_INPUT_BUFFER_SIZE;
        g_consoleField.widthInPixels = con_fieldWidthPixels;
        g_consoleField.charWidth = con_fieldCharWidth;
        g_consoleField.charHeight = con_fieldCharHeight;
        g_consoleField.fixedSize = qtrue;

        if (cls.state == CA_DISCONNECTED)
            SCR_UpdateScreen();
        return;
    }

    if (key == K_TAB) {
        CompleteCommand();
        return;
    }

    if ((key == K_MWHEELUP && keys[K_SHIFT].down != qfalse) ||
        key == K_UPARROW || key == K_KP_UPARROW ||
        (coduo_crt_tolower(key) == 'p' &&
         keys[K_CTRL].down != qfalse)) {
        if (nextHistoryLine - historyLine <
                CON_HISTORY_FIELD_COUNT &&
            historyLine > 0) {
            --historyLine;
        }
        g_consoleField =
            historyEditLines[historyLine % CON_HISTORY_FIELD_COUNT];
        Field_AdjustScroll(&g_consoleField);
        return;
    }

    if ((key == K_MWHEELDOWN && keys[K_SHIFT].down != qfalse) ||
        key == K_DOWNARROW || key == K_KP_DOWNARROW ||
        (coduo_crt_tolower(key) == 'n' &&
         keys[K_CTRL].down != qfalse)) {
        if (historyLine == nextHistoryLine)
            return;

        ++historyLine;
        g_consoleField =
            historyEditLines[historyLine % CON_HISTORY_FIELD_COUNT];
        Field_AdjustScroll(&g_consoleField);
        return;
    }

    if (key == K_PGUP) {
        Con_PageUp();
        return;
    }
    if (key == K_PGDN) {
        Con_PageDown();
        return;
    }
    if (key == K_MWHEELUP) {
        Con_PageUp();
        if (keys[K_CTRL].down) {
            Con_PageUp();
            Con_PageUp();
        }
        return;
    }
    if (key == K_MWHEELDOWN) {
        Con_PageDown();
        if (keys[K_CTRL].down) {
            Con_PageDown();
            Con_PageDown();
        }
        return;
    }
    if (key == K_HOME && keys[K_CTRL].down != qfalse) {
        Con_Top();
        return;
    }
    if (key == K_END && keys[K_CTRL].down != qfalse) {
        Con_Bottom();
        return;
    }

    Field_KeyDownEvent(&g_consoleField, key);
}

/* Source: CoDUOMP.exe 0x0040e720..0x0040e835.
 * Name and signature: exact same-module Mac symbol Message_Key. The embedded
 * 0x15 byte in each command format is part of the original wire command. */
void Message_Key(int32_t key)
{
    char command[CON_MESSAGE_COMMAND_SIZE];

    if (key == K_ESCAPE) {
        cls.keyCatchers &= ~KEYCATCH_MESSAGE;
        memset(chatField.buffer, 0, sizeof(chatField.buffer));
        chatField.cursor = 0;
        chatField.scroll = 0;
        chatField.widthInChars = CON_INPUT_BUFFER_SIZE;
        return;
    }

    if (key == K_ENTER || key == K_KP_ENTER) {
        if (chatField.buffer[0] && cls.state == CA_ACTIVE) {
            if (chat_playerNum != -1) {
                Com_sprintf(command, sizeof(command),
                            "tell %i \"\x15%s\"\n",
                            chat_playerNum, chatField.buffer);
            } else if (chat_squad) {
                /* Retail .rdata 0x00592668 has no space before the quote. */
                Com_sprintf(command, sizeof(command),
                            "say_squad\"\x15%s\"\n", chatField.buffer);
            } else if (chat_team) {
                Com_sprintf(command, sizeof(command),
                            "say_team \"\x15%s\"\n", chatField.buffer);
            } else {
                Com_sprintf(command, sizeof(command),
                            "say \"\x15%s\"\n", chatField.buffer);
            }
            CL_AddReliableCommand(command);
        }
        cls.keyCatchers &= ~KEYCATCH_MESSAGE;
        memset(chatField.buffer, 0, sizeof(chatField.buffer));
        chatField.cursor = 0;
        chatField.scroll = 0;
        chatField.widthInChars = CON_INPUT_BUFFER_SIZE;
        return;
    }

    Field_KeyDownEvent(&chatField, key);
}
#endif
