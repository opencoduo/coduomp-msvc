#ifndef CODUOMP_CLIENT_CONSOLE_H
#define CODUOMP_CLIENT_CONSOLE_H

#include "reference_static_assert.h"
#include <stddef.h>
#include <stdint.h>

#include "cgame.h"
#include "../q_shared.h"
#include "qcommon/console_field_types.h"
#include "qcommon/q_key_types.h"

enum {
    CON_TEXT_CELL_COUNT = 65536,
    CON_DUMP_BUFFER_SIZE = 1024, /* retail Con_Dump_f frame 0x404 */
    CON_COMPLETION_MATCH_SIZE = 1024,
    /* PunkBuster completion scratch: the retail frames of CompleteCommand
     * (0x0040e0b0) and Sys_ConsoleCompleteCommand (0x0046ecf0) reserve 268
     * bytes; only the first CON_INPUT_BUFFER_SIZE are used. */
    CON_PB_COMMAND_BUFFER_SIZE = 268,
    CON_MINICON_MIN_LINES = 0,
    CON_MINICON_MAX_LINES = 100,
    CON_STANDARD_MESSAGE_CAPACITY = 8,
    CON_EMPTY_TEXT_CELL = 0x0720
};

typedef struct key_state_s {
    qboolean down;       /* original +0x00 */
    int32_t repeatCount; /* original +0x04 */
    char *binding;       /* original +0x08 */
} key_state_t;

typedef enum console_message_destination_e {
    CON_DEST_MINICONSOLE = 0,
    CON_DEST_GAME_MESSAGE = 1,
    CON_DEST_BOLD_GAME_MESSAGE = 2,
    CON_DEST_SUBTITLE = 3,
    CON_DEST_NONE = 4
} console_message_destination_t;

typedef struct console_message_window_s {
    int32_t *lineStartTimes; /* original +0x00 */
    int32_t *lineEndTimes;   /* original +0x04 */
    int32_t *lineIndices;    /* original +0x08: console line for each slot */
    int32_t activeLineIndex; /* original +0x0c: next circular slot */
    int32_t lineCapacity;    /* original +0x10 */
    int32_t visibleLineCount;/* original +0x14 */
    int32_t scrollTime;      /* original +0x18, milliseconds */
    int32_t fadeInTime;      /* original +0x1c, milliseconds */
    int32_t fadeOutTime;     /* original +0x20, milliseconds */
} console_message_window_t;

/* Original console_t at 0x04e1cc20..0x04e3d2bb. Each 16-bit text cell stores its character in the low byte and
 * color in the high byte. The four message windows, their slot arrays and the mini-console color follow
 * visiblePixelHeight inside this object: retail's cl_console common group lays out in name-key order, and the
 * window data at 0x04e3cc4c..0x04e3d2bb sits after `con` (key 734) in an order no set of separate objects with
 * these roles fits; CoD4's Console likewise holds its message windows and color. */
typedef struct console_state_s {
    qboolean initialized;                         /* original +0x00000 */
    uint16_t text[CON_TEXT_CELL_COUNT];           /* original +0x00004 */
    int32_t currentLine;                          /* original +0x20004 */
    int32_t lineCursor;                           /* original +0x20008 */
    int32_t displayLine;                          /* original +0x2000c */
    console_message_destination_t
        lastMessageDestination;                   /* original +0x20010 */
    int32_t lineWidth;                            /* original +0x20014 */
    int32_t totalLines;                           /* original +0x20018 */
    float xAdjust;                                /* original +0x2001c */
    float displayFrac;                            /* original +0x20020 */
    float finalFrac;                              /* original +0x20024 */
    int32_t visiblePixelHeight;                   /* original +0x20028 */
    int32_t gameMessageStartTimes[CON_STANDARD_MESSAGE_CAPACITY];   /* original +0x2002c */
    int32_t gameMessageEndTimes[CON_STANDARD_MESSAGE_CAPACITY];     /* original +0x2004c */
    int32_t gameMessageLineIndices[CON_STANDARD_MESSAGE_CAPACITY];  /* original +0x2006c */
    console_message_window_t gameMessageWindow;                     /* original +0x2008c */
    int32_t boldMessageStartTimes[CON_STANDARD_MESSAGE_CAPACITY];   /* original +0x200b0 */
    int32_t boldMessageEndTimes[CON_STANDARD_MESSAGE_CAPACITY];     /* original +0x200d0 */
    int32_t boldMessageLineIndices[CON_STANDARD_MESSAGE_CAPACITY];  /* original +0x200f0 */
    console_message_window_t boldGameMessageWindow;                 /* original +0x20110 */
    int32_t subtitleStartTimes[CON_STANDARD_MESSAGE_CAPACITY];      /* original +0x20134 */
    int32_t subtitleEndTimes[CON_STANDARD_MESSAGE_CAPACITY];        /* original +0x20154 */
    int32_t subtitleLineIndices[CON_STANDARD_MESSAGE_CAPACITY];     /* original +0x20174 */
    console_message_window_t subtitleWindow;                        /* original +0x20194 */
    int32_t miniconStartTimes[CON_MINICON_MAX_LINES];               /* original +0x201b8 */
    int32_t miniconEndTimes[CON_MINICON_MAX_LINES];                 /* original +0x20348 */
    int32_t miniconLineIndices[CON_MINICON_MAX_LINES];              /* original +0x204d8 */
    console_message_window_t miniConsoleWindow;                     /* original +0x20668 */
    vec4_t miniconColor;                                            /* original +0x2068c */
} console_state_t;


extern console_input_field_t g_consoleField;
extern console_input_field_t chatField;
extern console_input_field_t historyEditLines[CON_HISTORY_FIELD_COUNT];
extern int32_t historyLine;
extern int32_t nextHistoryLine;
extern console_state_t con;
extern key_state_t keys[MAX_KEYS];
extern qboolean key_overstrikeMode;
extern qboolean chat_team;
extern qboolean chat_squad;
extern int32_t chat_playerNum;
extern cvar_t *con_restricted;
extern cvar_t *con_debug;
extern cvar_t *con_conspeed;
extern cvar_t *cl_noprint;
extern cvar_t *con_gamemessagetime;
extern cvar_t *con_boldgamemessagetime;
extern cvar_t *con_minicontime;
extern cvar_t *con_minicon;
extern cvar_t *con_miniconlines;
extern int32_t con_fieldWidthPixels;
extern float con_fieldCharWidth;
extern float con_fieldCharHeight;

void Con_ClearNotify(void);
void Con_ClearMiniConsole(void);
void Con_ClearSubtitles(void);
void Con_InitMessageWindow(console_message_window_t *window,
                           int32_t *lineStartTimes, int32_t *lineEndTimes,
                           int32_t *lineIndices, int32_t lineCapacity,
                           int32_t visibleLineCount, int32_t scrollTime,
                           int32_t fadeInTime, int32_t fadeOutTime);
void Con_ClearMessageWindow(console_message_window_t *window);
void Con_UpdateMessageWindowLine(console_message_window_t *window,
                                 qboolean advanceLine,
                                 int32_t messageTime);
void Con_UpdateNotifyLine(console_message_destination_t destination,
                          qboolean advanceLine, int32_t messageTime);
void Con_Linefeed(console_message_destination_t destination,
                  int32_t messageTime);
void Con_CheckResize(void);
void Con_Close(void);
void Con_Bottom(void);
void Con_Top(void);
void Con_PageDown(void);
void Con_PageUp(void);
void Con_RunConsole(void);
void Con_DrawConsole(void);
void Con_DrawSolidConsole(float fraction);
void Con_DrawMessageWindow(console_message_window_t *window,
                           int32_t x, int32_t y, float alpha,
                           int32_t drawMode);
void Con_DrawMessageWindowBottomUp(console_message_window_t *window,
                                   int32_t x, int32_t y, float alpha,
                                   qboolean centered);
void Con_DrawStringOnHUD(int32_t x, int32_t y, const uint16_t *encodedText,
                         int32_t encodedCount, float alpha, qboolean centered);
void Con_DrawSubtitles(int32_t x, int32_t y, float alpha,
                       int32_t drawMode);
void Con_DrawMiniConsole(int32_t x, int32_t y, float alpha);
void Con_DrawBoldMessages(int32_t x, int32_t y, float alpha,
                          int32_t drawMode);
void Con_DrawNotify(int32_t x, int32_t y, float alpha,
                    int32_t drawMode);
void Con_Init(void);
void Con_OneTimeInit(void);
int32_t CL_ConsolePrint_AddLine(
    console_message_destination_t destination, const char *text,
    int32_t messageTime, int32_t lineWidth, int32_t initialColor);
void CL_AddConsoleInfoColor(int32_t firstComponentTag, const vec3_t color);
void CL_AddDeathMessageText(const char *text, int32_t initialColor);
void CL_ConsolePrint(console_message_destination_t destination,
                     const char *text, int32_t messageTime,
                     int32_t lineWidth);
void CL_DeathMessagePrint(
    console_message_destination_t destination, const char *attackerName,
    const float *attackerColor, const char *weaponName,
    const float *weaponColor, const char *victimName,
    float weaponIconWidth, float weaponIconHeight,
    const float *victimColor, int32_t messageTime);
void Con_DrawInput(void);
void Con_DrawSay(int32_t y);
void CL_ConsoleFixPosition(void);
void Con_JumpToDemoEnd_f(void);
void Con_ToggleConsole_f(void);
void Con_MessageMode_f(void);
void Con_MessageMode2_f(void);
void Con_MessageMode3_f(void);
void Con_MessageSquad_f(void);
void Con_Clear_f(void);
void Con_Dump_f(void);
void Console_Key(int32_t key);
void Message_Key(int32_t key);

void Field_Clear(console_input_field_t *field);
void Field_CompleteCommand(console_input_field_t *field);
void Field_CharEvent(console_input_field_t *field, int32_t character);
void Field_Paste(console_input_field_t *field);
void Field_KeyDownEvent(console_input_field_t *field, int32_t key);
void Field_AdjustScroll(console_input_field_t *field);
void Field_Draw(console_input_field_t *field, int32_t x, int32_t y);
void FindMatches(const char *candidate);
void PrintMatches(const char *candidate);
void PrintCvarMatches(const char *candidate);
void keyConcatArgs(void);
void ConcatRemaining(const char *source, const char *separator);
void CompleteCommand(void);
void PbClientCompleteCommand(char *command, int32_t commandSize);
void PbServerCompleteCommand(char *command, int32_t commandSize);

REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, __alignof(console_input_field_t) == 0x4,
               "console_input_field_t original alignment");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_input_field_t, cursor) == 0x000,
               "console_input_field_t cursor offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_input_field_t *)0)->cursor) == 0x004,
               "console_input_field_t cursor extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_input_field_t, scroll) == 0x004,
               "console_input_field_t scroll offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_input_field_t *)0)->scroll) == 0x004,
               "console_input_field_t scroll extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_input_field_t, widthInChars) == 0x008,
               "console_input_field_t widthInChars offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_input_field_t *)0)->widthInChars) == 0x004,
               "console_input_field_t widthInChars extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_input_field_t, widthInPixels) == 0x00c,
               "console_input_field_t widthInPixels offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_input_field_t *)0)->widthInPixels) == 0x004,
               "console_input_field_t widthInPixels extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_input_field_t, charWidth) == 0x010,
               "console_input_field_t charWidth offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_input_field_t *)0)->charWidth) == 0x004,
               "console_input_field_t charWidth extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_input_field_t, charHeight) == 0x014,
               "console_input_field_t charHeight offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_input_field_t *)0)->charHeight) == 0x004,
               "console_input_field_t charHeight extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_input_field_t, fixedSize) == 0x018,
               "console_input_field_t fixedSize offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_input_field_t *)0)->fixedSize) == 0x004,
               "console_input_field_t fixedSize extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_input_field_t, buffer) == 0x1c,
               "console_input_field_t buffer offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_input_field_t *)0)->buffer) == 0x100,
               "console_input_field_t buffer extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(console_input_field_t) == 0x11c,
               "console_input_field_t original size");

REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, __alignof(console_state_t) == 0x4,
               "console_state_t original alignment");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_state_t, initialized) == 0x00000,
               "console_state_t initialized offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_state_t *)0)->initialized) == 0x00004,
               "console_state_t initialized extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_state_t, text) == 0x00004,
               "console_state_t text offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_state_t *)0)->text) == 0x20000,
               "console_state_t text extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_state_t, currentLine) == 0x20004,
               "console_state_t currentLine offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_state_t *)0)->currentLine) == 0x00004,
               "console_state_t currentLine extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_state_t, lineCursor) == 0x20008,
               "console_state_t lineCursor offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_state_t *)0)->lineCursor) == 0x00004,
               "console_state_t lineCursor extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_state_t, displayLine) == 0x2000c,
               "console_state_t displayLine offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_state_t *)0)->displayLine) == 0x00004,
               "console_state_t displayLine extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_state_t, lastMessageDestination) == 0x20010,
               "console_state_t lastMessageDestination offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_state_t *)0)->lastMessageDestination) ==
                   0x00004,
               "console_state_t lastMessageDestination extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_state_t, lineWidth) == 0x20014,
               "console_state_t lineWidth offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_state_t *)0)->lineWidth) == 0x00004,
               "console_state_t lineWidth extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_state_t, totalLines) == 0x20018,
               "console_state_t totalLines offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_state_t *)0)->totalLines) == 0x00004,
               "console_state_t totalLines extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_state_t, xAdjust) == 0x2001c,
               "console_state_t xAdjust offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_state_t *)0)->xAdjust) == 0x00004,
               "console_state_t xAdjust extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_state_t, displayFrac) == 0x20020,
               "console_state_t displayFrac offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_state_t *)0)->displayFrac) == 0x00004,
               "console_state_t displayFrac extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_state_t, finalFrac) == 0x20024,
               "console_state_t finalFrac offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_state_t *)0)->finalFrac) == 0x00004,
               "console_state_t finalFrac extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_state_t, visiblePixelHeight) == 0x20028,
               "console_state_t visiblePixelHeight offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_state_t *)0)->visiblePixelHeight) == 0x00004,
               "console_state_t visiblePixelHeight extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(console_state_t) == 0x2069c,
               "console_state_t original size");

REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, __alignof(console_message_window_t) == 0x4,
               "console_message_window_t original alignment");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_message_window_t, lineStartTimes) == 0x00,
               "console_message_window_t lineStartTimes offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_message_window_t *)0)->lineStartTimes) == 0x04,
               "console_message_window_t lineStartTimes extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_message_window_t, lineEndTimes) == 0x04,
               "console_message_window_t lineEndTimes offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_message_window_t *)0)->lineEndTimes) == 0x04,
               "console_message_window_t lineEndTimes extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_message_window_t, lineIndices) == 0x08,
               "console_message_window_t lineIndices offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_message_window_t *)0)->lineIndices) == 0x04,
               "console_message_window_t lineIndices extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_message_window_t, activeLineIndex) == 0x0c,
               "console_message_window_t activeLineIndex offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_message_window_t *)0)->activeLineIndex) == 0x04,
               "console_message_window_t activeLineIndex extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_message_window_t, lineCapacity) == 0x10,
               "console_message_window_t lineCapacity offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_message_window_t *)0)->lineCapacity) == 0x04,
               "console_message_window_t lineCapacity extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_message_window_t, visibleLineCount) == 0x14,
               "console_message_window_t visibleLineCount offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_message_window_t *)0)->visibleLineCount) ==
                   0x04,
               "console_message_window_t visibleLineCount extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_message_window_t, scrollTime) == 0x18,
               "console_message_window_t scrollTime offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_message_window_t *)0)->scrollTime) == 0x04,
               "console_message_window_t scrollTime extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_message_window_t, fadeInTime) == 0x1c,
               "console_message_window_t fadeInTime offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_message_window_t *)0)->fadeInTime) == 0x04,
               "console_message_window_t fadeInTime extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, offsetof(console_message_window_t, fadeOutTime) == 0x20,
               "console_message_window_t fadeOutTime offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(((console_message_window_t *)0)->fadeOutTime) == 0x04,
               "console_message_window_t fadeOutTime extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_console_h, __LINE__, sizeof(console_message_window_t) == 0x24,
               "console_message_window_t original size");

#endif
