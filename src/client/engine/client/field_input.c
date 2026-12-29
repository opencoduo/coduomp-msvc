#include "console.h"

#include "cgame.h"
#include "../platform/crt_boundary.h"
#include "qcommon/q_string.h"
#include "../renderer/renderer_api.h"
#include "../ui/ui_module_loader.h"

#include <stdlib.h>
#include <string.h>

enum {
    FIELD_CHAR_HOME = 1,
    FIELD_CHAR_CLEAR = 3,
    FIELD_CHAR_END = 5,
    FIELD_CHAR_BACKSPACE = 8,
    FIELD_CHAR_PASTE = 22
};

#define FIELD_FONT_SCALE 0.02083333395421505f /* 0x3caaaaab, approximately 1/48 */
#define FIELD_VIRTUAL_WIDTH 640.0f            /* 0x44200000 */
#define FIELD_VIRTUAL_HEIGHT 480.0f           /* 0x43f00000 */

enum {
    FIELD_DEFAULT_VISIBLE_CHARS = CON_INPUT_BUFFER_SIZE,
    FIELD_FIXED_FONT_HANDLE = 5,
    FIELD_FIXED_TEXT_STYLE = 0,
    FIELD_VARIABLE_TEXT_STYLE = 3,
    FIELD_FIXED_INSERT_CURSOR = 10,
    FIELD_FIXED_OVERSTRIKE_CURSOR = 11
};

/* Source: CoDUOMP.exe 0x0040d6d0..0x0040d822.
 * Name: exact same-module Mac symbol Field_Draw. The Win32 function receives
 * field in ESI and x/y on the stack; the maintained source uses an ordinary
 * portable signature. */
void Field_Draw(console_input_field_t *field, int32_t x, int32_t y)
{
    char visibleText[MAX_STRING_CHARS];
    const vec4_t color = {1.0f, 1.0f, 1.0f, 1.0f};
    int32_t copyExtent;
    int32_t cursorPosition;
    float drawX;
    float drawY;
    float scale;
    float fixedAdvance;
    int32_t fontHandle;
    int32_t textStyle;
    uint8_t cursorCharacter;

    copyExtent = CON_INPUT_BUFFER_SIZE - field->scroll;
    strncpy(visibleText, &field->buffer[field->scroll], copyExtent - 1);
    visibleText[copyExtent - 1] = '\0';

    drawX = x;
    fixedAdvance = field->charWidth;
    cursorPosition = field->cursor - field->scroll;
    drawY = y + field->charHeight;
    scale = field->charHeight * FIELD_FONT_SCALE;

    if (field->fixedSize != qfalse) {
        float horizontalScale;
        float verticalScale;

        horizontalScale = FIELD_VIRTUAL_WIDTH / (float)cls.rendererConfig.vidWidth;
        drawX *= horizontalScale;
        verticalScale = FIELD_VIRTUAL_HEIGHT / (float)cls.rendererConfig.vidHeight;
        drawY *= verticalScale;
        scale *= verticalScale;
        fixedAdvance *= horizontalScale;
        fontHandle = FIELD_FIXED_FONT_HANDLE;
        textStyle = FIELD_FIXED_TEXT_STYLE;
        cursorCharacter = key_overstrikeMode != qfalse
            ? FIELD_FIXED_OVERSTRIKE_CURSOR
            : FIELD_FIXED_INSERT_CURSOR;
    } else {
        fontHandle = 0;
        textStyle = FIELD_VARIABLE_TEXT_STYLE;
        cursorCharacter =
            key_overstrikeMode != qfalse ? (uint8_t)'_' : (uint8_t)'|';
    }

    if (field->widthInChars == 0)
        field->widthInChars = FIELD_DEFAULT_VISIBLE_CHARS;

    re.TextPaintWithCursor(
        drawX, drawY, fontHandle, scale, color, visibleText,
        cursorPosition, cursorCharacter, fixedAdvance,
        field->widthInChars, textStyle);
}

/* Source: CoDUOMP.exe 0x0040d830..0x0040da31.
 * Name and signature: exact same-module Mac symbol Field_AdjustScroll. */
void Field_AdjustScroll(console_input_field_t *field)
{
    float scale;
    float fixedAdvance;
    float availableWidth;
    int32_t fontHandle;
    int32_t textWidth;
    int32_t remainingLength;

    /* Statement shape: same-module Mac Field_AdjustScroll (two
     * SCR_AdjustTo640 calls, three width loops); retail inlines both calls and
     * shares the 640/vidWidth quotient (0x0040d871). */
    scale = field->charHeight * FIELD_FONT_SCALE;
    fixedAdvance = field->charWidth;
    availableWidth = (float)field->widthInPixels;
    if (field->fixedSize) {
        SCR_AdjustTo640(NULL, NULL, &scale, &fixedAdvance);
        SCR_AdjustTo640(NULL, NULL, NULL, &availableWidth);
        fontHandle = 5;
    } else {
        fontHandle = 0;
    }

    if ((float)re.TextWidth(field->buffer, fontHandle, scale, fixedAdvance, 0) < availableWidth) {
        field->scroll = 0;
        field->widthInChars = SEH_PrintStrlen(field->buffer);
        return;
    }

    textWidth = 0;
    while ((float)textWidth < availableWidth && field->scroll > 0) {
        textWidth = re.TextWidth(&field->buffer[field->scroll - 1], fontHandle, scale, fixedAdvance, 0);
        if ((float)textWidth >= availableWidth)
            break;
        field->scroll--;
    }

    /* Retail measures from the scroll position first (0x0040d940). */
    do {
        textWidth = re.TextWidth(&field->buffer[field->scroll], fontHandle, scale, fixedAdvance, 0) -
                    re.TextWidth(&field->buffer[field->cursor], fontHandle, scale, fixedAdvance, 0);
        if (textWidth < 0 || (float)textWidth >= availableWidth) {
            if (textWidth < 0) {
                if (field->scroll == 0)
                    textWidth = 0;
                else
                    field->scroll--;
            } else {
                field->scroll++;
            }
        }
    } while (textWidth < 0 || (float)textWidth >= availableWidth);

    remainingLength = (int32_t)strlen(&field->buffer[field->scroll]);
    field->widthInChars = field->cursor - field->scroll;
    textWidth = 0;
    while ((float)textWidth < availableWidth && field->widthInChars < remainingLength) {
        textWidth = re.TextWidth(&field->buffer[field->scroll], fontHandle, scale, fixedAdvance,
                                              field->widthInChars + 1);
        if ((float)textWidth < availableWidth)
            field->widthInChars++;
    }
}

/* Source: CoDUOMP.exe 0x0040da40..0x0040da8f.
 * Name and signature: exact same-module Mac symbol Field_Paste. The system
 * clipboard function returns malloc-owned storage, matching the original call
 * to the statically linked CRT free routine after all characters are inserted. */
void Field_Paste(console_input_field_t *field)
{
    char *clipboard = Sys_GetClipboardData();
    int32_t length;
    int32_t index;
    if (clipboard == NULL)
        return;

    length = (int32_t)strlen(clipboard);
    for (index = 0; index < length; ++index) {
        Field_CharEvent(field, (signed char)clipboard[index]);
    }
    Z_FreeInternal(clipboard);
}

/* Source: CoDUOMP.exe 0x0040da90..0x0040dc36.
 * Name and signature: exact same-module Mac symbol Field_KeyDownEvent. */
void Field_KeyDownEvent(console_input_field_t *field, int32_t key)
{
    const int32_t length = (int32_t)strlen(field->buffer);

    if ((key == K_INS || key == K_KP_INS) &&
        keys[K_SHIFT].down != qfalse) {
        Field_Paste(field);
    } else if (key == K_DEL) {
        if (field->cursor < length) {
            memmove(&field->buffer[field->cursor],
                    &field->buffer[field->cursor + 1],
                    (size_t)(length - field->cursor));
        }
    } else if (key == K_RIGHTARROW) {
        if (field->cursor < length)
            ++field->cursor;

        if (keys[K_CTRL].down != qfalse) {
            while (field->cursor < length && coduo_crt_isalnum(
                       (int32_t)(signed char)field->buffer[field->cursor])) {
                ++field->cursor;
            }
            while (field->cursor < length && !coduo_crt_isalnum(
                       (int32_t)(signed char)field->buffer[field->cursor])) {
                ++field->cursor;
            }
        }
    } else if (key == K_LEFTARROW) {
        if (field->cursor > 0)
            --field->cursor;

        if (keys[K_CTRL].down != qfalse) {
            /* Retail 0x0040db92..0x0040dbb4 (isalnum at 0x0056cfed) skips
             * only the preceding word characters; unlike K_RIGHTARROW there
             * is no second loop. */
            while (field->cursor > 0 && coduo_crt_isalnum(
                       (int32_t)(signed char)field->buffer[field->cursor - 1])) {
                --field->cursor;
            }
        }

        if (field->cursor < field->scroll)
            field->scroll = field->cursor;
    } else if (key == K_HOME ||
               (coduo_crt_tolower(key) == 'a' &&
                keys[K_CTRL].down != qfalse)) {
        field->cursor = 0;
    } else if (key == K_END ||
               (coduo_crt_tolower(key) == 'e' &&
                keys[K_CTRL].down != qfalse)) {
        field->cursor = length;
    } else if (key == K_INS) {
        key_overstrikeMode = key_overstrikeMode == qfalse ? qtrue : qfalse;
    }

    if (uivm != NULL)
        Field_AdjustScroll(field);
}

/* Source: CoDUOMP.exe 0x0040dc40..0x0040dd4a.
 * Name and signature: exact same-module Mac symbol Field_CharEvent. */
void Field_CharEvent(console_input_field_t *field, int32_t character)
{
    int32_t length = (int32_t)strlen(field->buffer);

    if (character == FIELD_CHAR_PASTE) {
        Field_Paste(field);
        Field_AdjustScroll(field);
        return;
    }

    if (character == FIELD_CHAR_CLEAR) {
        memset(field->buffer, 0, sizeof(field->buffer));
        field->cursor = 0;
        field->scroll = 0;
        field->widthInChars = CON_INPUT_BUFFER_SIZE;
        Field_AdjustScroll(field);
        return;
    }

    if (character == FIELD_CHAR_BACKSPACE) {
        if (field->cursor > 0) {
            memmove(&field->buffer[field->cursor - 1],
                    &field->buffer[field->cursor],
                    (size_t)(length - field->cursor + 1));
            --field->cursor;
        }
        Field_AdjustScroll(field);
        return;
    }

    if (character == FIELD_CHAR_HOME) {
        field->cursor = 0;
        field->scroll = 0;
        return;
    }

    if (character == FIELD_CHAR_END) {
        field->cursor = length;
        Field_AdjustScroll(field);
        return;
    }

    if (character < ' ')
        return;

    if (key_overstrikeMode != qfalse) {
        if (field->cursor == CON_INPUT_BUFFER_SIZE - 1)
            return;
        field->buffer[field->cursor] = (char)character;
        field->cursor++;
    } else {
        if (length == CON_INPUT_BUFFER_SIZE - 1)
            return;
        memmove(&field->buffer[field->cursor + 1],
                &field->buffer[field->cursor],
                (size_t)(length - field->cursor + 1));
        field->buffer[field->cursor] = (char)character;
        field->cursor++;
    }

    if (field->cursor == length + 1)
        field->buffer[field->cursor] = 0;
    Field_AdjustScroll(field);
}
