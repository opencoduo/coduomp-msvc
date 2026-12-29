#include "console.h"

#include "../math/vector_math.h"
#include "../platform/crt_boundary.h"
#include "../platform/pbsdk.h"
#include "../server/server.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    CON_DEFAULT_COLOR = 7,
    CON_COLOR_DIGIT_COUNT = 10,
    CON_PRINT_LINE_BUFFER_SIZE = 4096,
    CON_COLOR_COMPONENT_BYTE_MAX = 255,
    CON_SUBTITLE_DEFAULT_TIME_MSEC = 5000,
    CON_DEATH_COLOR_FIRST_TAG = 10,
    CON_DEATH_VICTIM_COLOR_FIRST_TAG = 13,
    CON_DEATH_VICTIM_NAME_TAG = 18,
    CON_DEATH_ICON_SIZE_SCALE = 32,
    CON_DEATH_ICON_WIDTH_TAG = 16,
    CON_DEATH_ICON_HEIGHT_TAG = 17
};

/* Source: CoDUOMP.exe 0x00409dc0..0x00409fd7.
 * Name and signature: exact same-module Mac symbol
 * CL_ConsolePrint_AddLine; the destination comes first (Mac CL_ConsolePrint
 * passes it in r3 and the line in r4). Each text cell stores the unsigned
 * input byte in its low byte and the active color index in its high byte. */
int32_t CL_ConsolePrint_AddLine(
    console_message_destination_t destination, const char *text,
    int32_t messageTime, int32_t lineWidth, int32_t color)
{
    const uint8_t *txt;
    int32_t c, l, y;
    int32_t balancedLineWidth;
    qboolean lineWrapped;

    if (lineWidth <= 0 || lineWidth > con.lineWidth)
        lineWidth = con.lineWidth;
    balancedLineWidth = lineWidth;

    if (destination == CON_DEST_GAME_MESSAGE || destination == CON_DEST_BOLD_GAME_MESSAGE) {
        const int32_t visibleLength = SEH_PrintStrlen(text);
        if (visibleLength > lineWidth) {
            /* Retail 0x409e01..0x409e35: float quotients, ceil, then two
             * _ftol2 truncations (no round-to-nearest). */
            const float visibleLengthFloat = (float)visibleLength;
            const int32_t lineCount = (int32_t)ceil(visibleLengthFloat / lineWidth);
            balancedLineWidth = (int32_t)(visibleLengthFloat / lineCount);
        }
    }

    if (destination != con.lastMessageDestination && con.lineCursor > 0)
        Con_Linefeed(con.lastMessageDestination, messageTime);

    txt = (const uint8_t *)text;
    lineWrapped = qfalse;
    while ((c = *txt) != 0) {
        if (txt[0] == '^' && txt[1] && txt[1] != '^' && txt[1] >= '0' && txt[1] <= '9') {
            /* Retail 0x409e8a: byte digit, default 7 when not 0..9. */
            const uint8_t digit = (uint8_t)(txt[1] - '0');
            color = (uint8_t)(digit < CON_COLOR_DIGIT_COUNT ? digit : CON_DEFAULT_COLOR);
            txt += 2;
            continue;
        }

        /* count word length */
        for (l = 0; l < lineWidth; l++) {
            if (txt[l] <= ' ')
                break;
        }

        /* word wrap */
        if (l != lineWidth && con.lineCursor + l > lineWidth) {
            Con_Linefeed(destination, messageTime);
            lineWrapped = qtrue;
        }

        txt++;

        switch (c) {
        case '\n':
            /* Retail 0x409f5f does not set the wrapped flag here. */
            Con_Linefeed(destination, messageTime);
            break;
        case '\r':
            con.lineCursor = 0;
            break;
        default:
            if (con.lineCursor == 0 && c == ' ' && lineWrapped)
                break;
            y = con.currentLine % con.totalLines;
            con.text[y * con.lineWidth + con.lineCursor] = (uint16_t)((color << 8) | c);
            con.lineCursor++;
            if (con.lineCursor >= lineWidth || (con.lineCursor >= balancedLineWidth && c == ' ')) {
                Con_Linefeed(destination, messageTime);
                lineWrapped = qtrue;
            }
            break;
        }
    }

    if (con.lineCursor > 0) {
        if (destination)
            Con_Linefeed(destination, messageTime);
        else
            Con_UpdateNotifyLine(destination, qfalse, messageTime); /* destination is the miniconsole here; retail passes messageTime in EAX */
    }

    con.lastMessageDestination = destination;
    return color;
}

/* Source: CoDUOMP.exe 0x00409fe0..0x0040a15b.
 * Name and signature: exact same-module Mac symbol CL_ConsolePrint; the
 * destination comes first (Mac 0x10c5e0 tests r3 against CON_DEST_NONE and
 * passes r4 to strchr; CL_ConsoleFixPosition and PbMsgToScreen pass the
 * destination in r3). Game and bold-game messages are split at newlines so
 * each segment retains the color left active by the preceding segment. */
void CL_ConsolePrint(console_message_destination_t destination,
                     const char *text, int32_t messageTime,
                     int32_t lineWidth)
{
    int32_t color;

    if (cl_noprint != NULL && cl_noprint->integer != 0)
        return;
    if (destination == CON_DEST_NONE)
        return;
    if (con.initialized == qfalse)
        Con_OneTimeInit();

    if (messageTime == 0) {
        switch (destination) {
        case CON_DEST_MINICONSOLE:
            messageTime = FastRound(con_minicontime->value * 1000.0f);
            break;
        case CON_DEST_GAME_MESSAGE:
            messageTime =
                FastRound(con_gamemessagetime->value * 1000.0f);
            break;
        case CON_DEST_BOLD_GAME_MESSAGE:
            messageTime =
                FastRound(con_boldgamemessagetime->value * 1000.0f);
            break;
        case CON_DEST_SUBTITLE:
            messageTime = CON_SUBTITLE_DEFAULT_TIME_MSEC;
            break;
        default:
            break;
        }
    }
    if (messageTime < 0)
        messageTime = 0;

    color = CON_DEFAULT_COLOR;
    if (destination == CON_DEST_GAME_MESSAGE ||
        destination == CON_DEST_BOLD_GAME_MESSAGE) {
        const char *newline;

        /* Mac 0x10c5e0 has one strchr call site (the loop test); MSVC
         * rotates the loop and duplicates the call (0x0040a09d/0x0040a104). */
        while ((newline = strchr(text, '\n')) != NULL) {
            char line[CON_PRINT_LINE_BUFFER_SIZE];
            size_t byteCount = (size_t)(newline - text) + 1;
            if (byteCount > sizeof(line) - 1)
                byteCount = sizeof(line) - 1;
            memcpy(line, text, byteCount);
            line[byteCount] = '\0';

            color = CL_ConsolePrint_AddLine(
                destination, line, messageTime, lineWidth, color);
            text = newline + 1;
        }
    }

    (void)CL_ConsolePrint_AddLine(
        destination, text, messageTime, lineWidth, color);
}

/* Source: CoDUOMP.exe 0x0040a170..0x0040a2c3.
 * Name and signature: exact same-module Mac symbol PbMsgToScreen. The client
 * and server PunkBuster message adapters pass their persistent label buffer
 * first and the incoming message second. */
void PbMsgToScreen(const char *prefix, const char *message)
{
    if (dedicated != NULL && dedicated->integer != 0) {
        Com_Printf("%s: %s\n", prefix, message);
        return;
    }

    CL_ConsolePrint(CON_DEST_GAME_MESSAGE, va("%s: %s", prefix, message),
                    0, 0);
}

/* Source: CoDUOMP.exe 0x0040a2d0..0x0040a35a.
 * Name and signature: exact same-module Mac symbol CL_ConsoleFixPosition.
 * Printing the newline can advance currentLine; the display position is then
 * fixed relative to that resulting line even when cl_noprint suppresses it. */
void CL_ConsoleFixPosition(void)
{
    CL_ConsolePrint(CON_DEST_MINICONSOLE, "\n", 0, 0);
    con.displayLine = con.currentLine - 1;
}

/* Source: CoDUOMP.exe 0x0040a360..0x0040a390.
 * Name and parameter order: same-module Mac symbol CL_AddConsoleInfoChar
 * (0x10c420 shifts its first argument into the cell's high byte, so the tag
 * comes first). The helper appends one packed console metadata cell; MSVC
 * inlines it into the two retained CL_AddConsoleInfo functions below. */
void CL_AddConsoleInfoChar(int32_t tag, int32_t value)
{
    con.text[(con.currentLine % con.totalLines) * con.lineWidth + con.lineCursor] = (tag << 8) | value;
    con.lineCursor++;
}

/* Source: CoDUOMP.exe 0x0040a3a0..0x0040a49a.
 * Name and signature: exact same-module Mac symbol
 * CL_AddConsoleInfoColor. Death-message records encode each RGB component in
 * the low byte of a console cell and its consecutive metadata tag in the high
 * byte. Mac 0x10c300 takes the first tag before the color. */
void CL_AddConsoleInfoColor(int32_t firstComponentTag, const vec3_t color)
{
    int32_t value;

    value = color[0] * 255.0f;
    if (value < 0)
        value = 0;
    else if (value > CON_COLOR_COMPONENT_BYTE_MAX)
        value = CON_COLOR_COMPONENT_BYTE_MAX;
    CL_AddConsoleInfoChar(firstComponentTag, value);

    value = color[1] * 255.0f;
    if (value < 0)
        value = 0;
    else if (value > CON_COLOR_COMPONENT_BYTE_MAX)
        value = CON_COLOR_COMPONENT_BYTE_MAX;
    CL_AddConsoleInfoChar(firstComponentTag + 1, value);

    value = color[2] * 255.0f;
    if (value < 0)
        value = 0;
    else if (value > CON_COLOR_COMPONENT_BYTE_MAX)
        value = CON_COLOR_COMPONENT_BYTE_MAX;
    CL_AddConsoleInfoChar(firstComponentTag + 2, value);
}

/* Source: CoDUOMP.exe 0x0040a4a0..0x0040a53e.
 * Name and signature: exact same-module Mac symbol
 * CL_AddDeathMessageText. A negative initial color enables inline ^n color
 * changes and otherwise the caller-supplied color remains fixed. Newline and
 * carriage-return bytes are metadata separators and are not stored. */
void CL_AddDeathMessageText(const char *text, int32_t initialColor)
{
    int32_t c;
    int32_t color;
    int32_t row;

    color = initialColor;
    if (initialColor < 0)
        color = CON_DEFAULT_COLOR;
    row = con.currentLine % con.totalLines;

    /* The original stores the sign-extended text byte, so a byte above 0x7f
     * also overwrites the cell's color byte. */
    while ((c = *text) != 0) {
        if (*text == '^' && text[1] && text[1] != '^' && text[1] >= '0' && text[1] <= '9') {
            if (initialColor < 0)
                color = (uint8_t)ColorIndex(text[1]);
            text += 2;
            continue;
        }

        text++;
        if (c == '\n' || c == '\r')
            continue;

        con.text[row * con.lineWidth + con.lineCursor] = (color << 8) | c;
        con.lineCursor++;
    }
}

/* Source: CoDUOMP.exe 0x0040a540..0x0040a705.
 * Name and signature: exact same-module Mac symbol CL_DeathMessagePrint.
 * MSVC also inlines this helper in CL_CgameSystemCalls at
 * 0x004021aa..0x0040235f. The two scalar metadata cells use the original x87
 * truncation path and the 0x10/0x11 console-cell tags. */
void CL_DeathMessagePrint(
    console_message_destination_t destination, const char *attackerName,
    const float *attackerColor, const char *weaponName,
    const float *weaponColor, const char *victimName,
    float weaponIconWidth, float weaponIconHeight,
    const float *victimColor, int32_t messageTime)
{
    if (cl_noprint != NULL && cl_noprint->integer != 0)
        return;
    if (destination == CON_DEST_NONE)
        return;
    if (con.initialized == qfalse)
        Con_OneTimeInit();

    if (messageTime == 0) {
        switch (destination) {
        case CON_DEST_MINICONSOLE:
            messageTime = FastRound(con_minicontime->value * 1000.0f);
            break;
        case CON_DEST_GAME_MESSAGE:
            messageTime =
                FastRound(con_gamemessagetime->value * 1000.0f);
            break;
        case CON_DEST_BOLD_GAME_MESSAGE:
            messageTime =
                FastRound(con_boldgamemessagetime->value * 1000.0f);
            break;
        case CON_DEST_SUBTITLE:
            messageTime = CON_SUBTITLE_DEFAULT_TIME_MSEC;
            break;
        default:
            break;
        }
    }
    if (messageTime < 0)
        messageTime = 0;

    if (con.lineCursor > 0)
        Con_Linefeed(con.lastMessageDestination, messageTime);

    if (attackerName[0] != '\0') {
        CL_AddConsoleInfoColor(CON_DEATH_COLOR_FIRST_TAG, attackerColor);
        CL_AddDeathMessageText(attackerName, CON_DEFAULT_COLOR);
        CL_AddDeathMessageText(" ", CON_DEFAULT_COLOR);
    }

    CL_AddConsoleInfoColor(CON_DEATH_VICTIM_COLOR_FIRST_TAG, victimColor);

    CL_AddConsoleInfoChar(CON_DEATH_ICON_WIDTH_TAG, (uint16_t)(weaponIconWidth * CON_DEATH_ICON_SIZE_SCALE));
    CL_AddConsoleInfoChar(CON_DEATH_ICON_HEIGHT_TAG, (uint16_t)(weaponIconHeight * CON_DEATH_ICON_SIZE_SCALE));

    CL_AddDeathMessageText(victimName, CON_DEATH_VICTIM_NAME_TAG);
    CL_AddDeathMessageText(" ", CON_DEFAULT_COLOR);
    CL_AddConsoleInfoColor(CON_DEATH_COLOR_FIRST_TAG, weaponColor);
    CL_AddDeathMessageText(weaponName, CON_DEFAULT_COLOR);

    if (destination != CON_DEST_MINICONSOLE) {
        Con_Linefeed(destination, messageTime);
    } else {
        Con_UpdateNotifyLine(destination, qfalse, messageTime);
    }
    con.lastMessageDestination = destination;
}
