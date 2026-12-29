#include "backend.h"

#include "gl_state.h"

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum renderer_console_text_control_e {
    R_CONSOLE_TEXT_RED = 10,
    R_CONSOLE_TEXT_GREEN = 11,
    R_CONSOLE_TEXT_BLUE = 12,
    R_CONSOLE_ICON_RED = 13,
    R_CONSOLE_ICON_GREEN = 14,
    R_CONSOLE_ICON_BLUE = 15,
    R_CONSOLE_ICON_WIDTH = 16,
    R_CONSOLE_ICON_HEIGHT = 17,
    R_CONSOLE_ICON_SHADER = 18
};

enum {
    R_CONSOLE_ICON_NAME_SIZE = 64,
    R_TEXT_COLOR_WHITE_CODE = '7',
    R_CONSOLE_ICON_SHADER_LOAD_MODE = 5
};

/* Exact original binary32 constants. The comments retain their semantic
 * source forms without asking each host compiler to re-evaluate them. */
#define R_CONSOLE_BYTE_TO_UNIT 0.0039215688593685627f /* 0x3b808081, approximately 1/255 */
#define R_CONSOLE_ICON_BASE_SIZE 48.0f /* 0x42400000 */
#define R_CONSOLE_ICON_SIZE_UNIT 0.03125f /* 0x3d000000, 1/32 */
#define R_CONSOLE_ICON_BASELINE_HEIGHT 38.40000152587890625f /* 0x4219999a, 48 * 0.8 */
#define R_TEXT_COLOR_BYTE_SCALE 255.0f /* 0x437f0000 */

/* tr_font file static, region 1 0x0387ba90..0x0387be8f (name chosen for key order).
 * R_Text_GetConsoleString deliberately returns this shared scratch buffer rather than caller-owned storage. */
static char consoleTextBuffer[MAX_STRING_CHARS];

/* Source: CoDUOMP.exe 0x004e9470..0x004e9735.
 * Name and source signature: exact same-module Mac symbol RE_Text_Width.
 * The Windows body inlines SEH_ReadCharFromString (0x004e952e..0x004e9631)
 * and R_GetGlyphHorizAdvance (0x004e967f..0x004e96f5). A NULL text reaches
 * the shared (int)(0 * scale) return (0x004e94ea). */
int32_t RE_Text_Width(const char *text, int32_t fontHandle, float scale,
                      float fixedAdvance, int32_t limit)
{
    fontInfo_t *font;
    float finalScale;
    float asianScale;
    float lineWidth;
    float maximumWidth;
    int32_t glyphCount;
    uint32_t letter;
    float advance;
    /* Retail loads text into the walk register at entry (0x004e947e), before
     * R_GetFontInfo: the walk runs on a copy initialised at the top. The
     * entry reference also ranks font above the hoisted
     * asianFontLoaded for EBP. */
    const char *s = text;

    font = R_GetFontInfo(fontHandle, scale);
    /* 0x004e94a0 JNP takes the glyph-scale arm when fixedAdvance is zero. */
    if (fixedAdvance != 0.0f)
        finalScale = fixedAdvance;
    else
        finalScale = scale * font->glyphScale;

    /* Mac 0x1003b0 calls Language_IsAsian (retail inlines 0x00470eb0). */
    asianScale = 1.0f;
    if (Language_IsAsian())
        asianScale = R_GetAsianScale(font, scale);

    lineWidth = 0.0f;
    maximumWidth = 0.0f;
    if (s != NULL) {
        if (limit <= 0)
            limit = INT_MAX;

        glyphCount = 0;
        while (*s != '\0' && glyphCount < limit) {
            letter = SEH_ReadCharFromString(&s, NULL);
            if (letter == '\n') {
                lineWidth = 0.0f;
                continue;
            }

            if (letter == '^' && s != NULL && *s != '^' &&
                *s >= '0' && *s <= '9') {
                ++s;
                continue;
            }

            if (fixedAdvance != 0.0f) {
                /* Retail 0x004e9674 adds a float 1.0f (FADD DWORD). */
                lineWidth += 1.0f;
            } else {
                advance = R_GetGlyphHorizAdvance(font, letter);
                if (letter > 255)
                    advance *= asianScale;
                lineWidth += advance;
            }

            /* 0x004e9704 keeps the line width on the x87 stack through the
             * maximum comparison and stores only the new maximum. */
            if (lineWidth > maximumWidth)
                maximumWidth = lineWidth;
            ++glyphCount;
        }
    }

    return (int32_t)(maximumWidth * finalScale);
}

/* Source: CoDUOMP.exe 0x004e9760..0x004e9781.
 * Name: exact same-module Mac symbol. */
int32_t RE_Text_Height(int32_t fontHandle, float scale)
{
    fontInfo_t *font = R_GetFontInfo(fontHandle, scale);

    return (int32_t)(scale * font->lineHeight);
}

/* Source: CoDUOMP.exe 0x004e9790..0x004e97c9.
 * Name and wrapper shape: exact same-module Mac symbol RE_Text_Paint. */
void RE_Text_Paint(float x, float y, int32_t fontHandle, float scale,
                   const float color[4], const char *text,
                   float fixedAdvance, int32_t limit, int32_t textStyle)
{
    RE_Text_PaintWithCursor(x, y, fontHandle, scale, color, text,
                            -1, 0, fixedAdvance, limit, textStyle);
}

/* Source: CoDUOMP.exe 0x004e97d0..0x004e9960.
 * Name and five-argument source signature: exact same-module Mac symbol
 * R_Text_GetConsoleString. */
static qboolean R_Text_GetConsoleString(const uint16_t *encoded,
                                        int32_t *remainingCount,
                                        const char **outText,
                                        const uint16_t **outNext,
                                        float color[4])
{
    int outputIndex;
    int sourceIndex;
    int trailingSpaceStart;
    int currentColorCode;
    int control;
    qboolean stoppedAtIcon;

    *outText = consoleTextBuffer;
    if (*remainingCount > MAX_STRING_CHARS - 1)
        *remainingCount = MAX_STRING_CHARS - 1;
    consoleTextBuffer[0] = '\0';

    outputIndex = 0;
    trailingSpaceStart = -1;
    /* Mac R_Text_GetConsoleString calls ColorIndex('7'); retail inlines it (ColorIndex 0x0044f2d0 has no caller),
     * and the inline dependency compiles this function after RB_Hyperspace, whose pass introduces the shared
     * 1/255 pool slot (0x005b9be0). */
    currentColorCode = ColorIndex(R_TEXT_COLOR_WHITE_CODE);
    stoppedAtIcon = qfalse;
    for (sourceIndex = 0; sourceIndex < *remainingCount; ++sourceIndex) {
        control = encoded[sourceIndex] >> 8;
        if (control != currentColorCode) {
            if (control == R_CONSOLE_ICON_RED ||
                control == R_CONSOLE_ICON_WIDTH ||
                control == R_CONSOLE_ICON_HEIGHT ||
                control == R_CONSOLE_ICON_SHADER) {
                *outNext = &encoded[sourceIndex];
                trailingSpaceStart = -1;
                stoppedAtIcon = qtrue;
                break;
            }
            if (control == R_CONSOLE_TEXT_RED) {
                if (color)
                    color[0] = (encoded[sourceIndex] & 0xff) * R_CONSOLE_BYTE_TO_UNIT;
                continue;
            }
            if (control == R_CONSOLE_TEXT_GREEN) {
                if (color)
                    color[1] = (encoded[sourceIndex] & 0xff) * R_CONSOLE_BYTE_TO_UNIT;
                continue;
            }
            if (control == R_CONSOLE_TEXT_BLUE) {
                if (color)
                    color[2] = (encoded[sourceIndex] & 0xff) * R_CONSOLE_BYTE_TO_UNIT;
                continue;
            }
            /* ORIGINAL_BINARY_BEHAVIOR: 0x004e98c5 writes the color escape
             * without checking the 1024-byte buffer bound. */
            consoleTextBuffer[outputIndex] = '^';
            currentColorCode = control;
            outputIndex++;
            consoleTextBuffer[outputIndex] = control + '0';
            outputIndex++;
        }

        consoleTextBuffer[outputIndex] = (char)encoded[sourceIndex];
        if (consoleTextBuffer[outputIndex] == ' ') {
            if (trailingSpaceStart == -1)
                trailingSpaceStart = outputIndex;
        } else {
            trailingSpaceStart = -1;
        }
        outputIndex++;
    }

    consoleTextBuffer[outputIndex] = '\0';
    if (trailingSpaceStart >= 0)
        consoleTextBuffer[trailingSpaceStart] = '\0';

    if (sourceIndex == *remainingCount)
        *outNext = NULL;
    else
        *outNext = &encoded[sourceIndex];
    *remainingCount -= sourceIndex;
    return stoppedAtIcon;
}

/* Source: CoDUOMP.exe 0x004e9970..0x004e9acc.
 * Name and argument roles: exact same-module Mac symbol
 * R_Text_GetConsoleIcon. The cursor is an owning typed view of the pointer
 * slot that the i386 body advances by two bytes per consumed code unit. */
static void R_Text_GetConsoleIcon(const uint16_t *text,
                                  int32_t *remainingCount,
                                  const uint16_t **cursor,
                                  float scale,
                                  float *width, float *height,
                                  int32_t *shaderHandle, float color[4])
{
    /* Retail 0x004e99dd homes the byte value in this argument's dead slot
     * ([esp+0x58]); a working copy of the text pointer reproduces that. */
    const uint16_t *encoded = text;
    char shaderName[R_CONSOLE_ICON_NAME_SIZE];
    int32_t nameLength;
    int32_t sourceIndex;
    short codeUnit;
    int32_t control;
    int32_t value;
    float sizeScale;

    *width = R_CONSOLE_ICON_BASE_SIZE * scale;
    *height = R_CONSOLE_ICON_BASE_SIZE * scale;
    *shaderHandle = 0;
    memset(shaderName, 0, sizeof(shaderName));

    for (sourceIndex = 0; sourceIndex < *remainingCount; sourceIndex++) {
        codeUnit = encoded[sourceIndex];
        control = (codeUnit >> 8) & 0xff;
        value = codeUnit & 0xff;

        switch (control) {
        case R_CONSOLE_ICON_RED:
            if (color)
                color[0] = value * R_CONSOLE_BYTE_TO_UNIT;
            ++*cursor;
            break;
        case R_CONSOLE_ICON_GREEN:
            if (color)
                color[1] = value * R_CONSOLE_BYTE_TO_UNIT;
            ++*cursor;
            break;
        case R_CONSOLE_ICON_BLUE:
            if (color)
                color[2] = value * R_CONSOLE_BYTE_TO_UNIT;
            ++*cursor;
            break;
        case R_CONSOLE_ICON_WIDTH:
            /* Retail 0x004e9a36 scales the byte before multiplying the size. */
            sizeScale = value * R_CONSOLE_ICON_SIZE_UNIT;
            *width *= sizeScale;
            ++*cursor;
            break;
        case R_CONSOLE_ICON_HEIGHT:
            sizeScale = value * R_CONSOLE_ICON_SIZE_UNIT;
            *height *= sizeScale;
            ++*cursor;
            break;
        case R_CONSOLE_ICON_SHADER:
            /* Retail 0x4e9a70..0x4e9a9f copies the name into the 64-byte
             * local with no destination bound. */
            nameLength = 0;
            while (control == R_CONSOLE_ICON_SHADER && value &&
                   sourceIndex < *remainingCount - 1) {
                shaderName[nameLength++] = value;
                ++*cursor;
                sourceIndex++;
                codeUnit = encoded[sourceIndex];
                control = (codeUnit >> 8) & 0xff;
                value = codeUnit & 0xff;
            }

            *shaderHandle = RE_RegisterShaderNoMip(shaderName, R_CONSOLE_ICON_SHADER_LOAD_MODE);
            *remainingCount -= sourceIndex;
            return;
        }
    }
}

/* Quake III color-escape test; CoD accepts only a digit after the escape. */
#define Q_IsColorString(p) ((p) && *(p) == Q_COLOR_ESCAPE && *((p) + 1) && \
    *((p) + 1) != Q_COLOR_ESCAPE && *((p) + 1) >= '0' && *((p) + 1) <= '9')
#define Q_COLOR_ESCAPE '^'

/* Source: CoDUOMP.exe 0x004e9af0..0x004e9b21.
 * Name: exact same-module Mac symbol R_DrawStrlen. */
int32_t R_DrawStrlen(const char *str)
{
    const char *s = str;
    int32_t count = 0;

    /* Retail advances past a color code and then once more, so the
     * character after each code is skipped (original behavior). */
    while (*s) {
        if (Q_IsColorString(s))
            s += 2;
        else
            count++;
        s++;
    }

    return count;
}

/* Source: CoDUOMP.exe 0x004e9b30..0x004e9c1c.
 * Name and source signature: exact same-module Mac symbol
 * RE_Text_ConsoleWidth. */
int32_t RE_Text_ConsoleWidth(const uint16_t *encoded, int32_t fontHandle,
                             float scale, float fixedAdvance,
                             int32_t encodedCount)
{
    float width = 0.0f;
    const uint16_t *cursor = encoded;

    while (cursor != NULL) {
        const char *text;
        const qboolean hasIcon =
            R_Text_GetConsoleString(cursor, &encodedCount,
                                    &text, &cursor, NULL);

        if (text != NULL && *text != '\0') {
            if (fixedAdvance != 0.0f) {
                width += (float)R_DrawStrlen(text) * fixedAdvance;
            } else {
                width += (float)RE_Text_Width(text, fontHandle, scale,
                                             fixedAdvance, encodedCount);
            }
        }

        if (hasIcon != qfalse) {
            float iconWidth;
            float iconHeight;
            int32_t shaderHandle;

            R_Text_GetConsoleIcon(cursor, &encodedCount, &cursor, scale,
                                  &iconWidth, &iconHeight,
                                  &shaderHandle, NULL);
            width += iconWidth;
        }
    }

    return (int32_t)width;
}

/* Source: CoDUOMP.exe 0x004e9c20..0x004e9c69.
 * This was a third real function hidden in the original executable-gap record.
 * Name and source signature: exact same-module Mac symbol
 * R_Text_PaintConsoleIcon. */
static void R_Text_PaintConsoleIcon(float x, float y,
                                    float width, float height,
                                    int32_t shaderHandle)
{
    ri.AdjustFrom640(&x, &y, &width, &height);
    RE_StretchPic(x, y, width, height,
                  0.0f, 0.0f, 1.0f, 1.0f, shaderHandle);
}

/* Source: CoDUOMP.exe 0x004e9c70..0x004e9e1e.
 * Name and source signature: exact same-module Mac symbol
 * RE_Text_ConsolePaint. Windows LTCG inlines R_Text_PaintConsoleIcon here. */
void RE_Text_ConsolePaint(float x, float y, int32_t fontHandle, float scale,
                          const float color[4], const uint16_t *encoded,
                          float fixedAdvance, int32_t encodedCount,
                          int32_t textStyle)
{
    float currentColor[4];
    const uint16_t *cursor;
    float xOffset;

    currentColor[0] = color[0];
    currentColor[1] = color[1];
    currentColor[2] = color[2];
    currentColor[3] = color[3];
    xOffset = 0.0f;
    cursor = encoded;

    while (cursor != NULL) {
        const char *text;
        const qboolean hasIcon =
            R_Text_GetConsoleString(cursor, &encodedCount,
                                    &text, &cursor, currentColor);

        if (text != NULL && *text != '\0') {
            RE_Text_Paint(x + xOffset, y, fontHandle, scale,
                          currentColor, text, fixedAdvance, 0, textStyle);
            if (hasIcon != qfalse) {
                xOffset += (float)RE_Text_Width(
                    text, fontHandle, scale, fixedAdvance, encodedCount);
            }
        }

        if (hasIcon != qfalse) {
            float iconWidth;
            float iconHeight;
            int32_t shaderHandle;
            float iconY;

            R_Text_GetConsoleIcon(cursor, &encodedCount, &cursor, scale,
                                  &iconWidth, &iconHeight,
                                  &shaderHandle, currentColor);
            RE_SetColor(currentColor);
            /* The no-op float casts give retail's x87 schedule around the
             * icon-call pushes (FSUBR before `push ecx`, 0x004e9da5). */
            iconY = y - (float)((iconHeight + (float)(scale * R_CONSOLE_ICON_BASELINE_HEIGHT)) * 0.5f);
            R_Text_PaintConsoleIcon(x + xOffset, iconY,
                                    iconWidth, iconHeight, shaderHandle);
            xOffset += iconWidth;
        }
    }
}

/* Source: CoDUOMP.exe 0x004e9e20..0x004e9f04.
 * Name and complete source signature: exact same-module Mac symbol
 * RE_Text_PaintWithCursor. */
void RE_Text_PaintWithCursor(float x, float y, int32_t fontHandle,
                             float scale, const float color[4],
                             const char *text, int32_t cursorPosition,
                             uint8_t cursorCharacter, float fixedAdvance,
                             int32_t limit, int32_t textStyle)
{
    uint32_t textLength;
    uint32_t commandSize;
    text_paint_command_t *command;

    if (text == NULL)
        return;

    textLength = (uint32_t)strlen(text);
    if (limit > 0 && (int32_t)textLength > limit)
        textLength = (uint32_t)limit;

    commandSize =
        (uint32_t)offsetof(text_paint_command_t, text) + textLength + 1u;
    commandSize = (commandSize + 3u) & ~3u;
    command = (text_paint_command_t *)R_GetCommandBuffer((int32_t)commandSize);
    if (command == NULL)
        return;

    command->commandId = RC_TEXT_PAINT_WITH_CURSOR;
    command->x = x;
    command->y = y;
    command->fontHandle = fontHandle;
    command->scale = scale;
    command->color.components[0] =
        (uint8_t)(color[0] * R_TEXT_COLOR_BYTE_SCALE);
    command->color.components[1] =
        (uint8_t)(color[1] * R_TEXT_COLOR_BYTE_SCALE);
    command->color.components[2] =
        (uint8_t)(color[2] * R_TEXT_COLOR_BYTE_SCALE);
    command->color.components[3] =
        (uint8_t)(color[3] * R_TEXT_COLOR_BYTE_SCALE);
    command->fixedAdvance = fixedAdvance;
    command->textStyle = textStyle;
    command->cursorPosition = cursorPosition;
    command->cursorCharacter = cursorCharacter;
    memcpy(command->text, text, textLength);
    command->text[textLength] = '\0';
}

/* Source: CoDUOMP.exe 0x004e9f10..0x004e9f19, 0x004e9f20..0x004e9f27,
 * 0x004e9f30..0x004e9f45 and 0x004e9f50..0x004e9f63. Four unreferenced
 * branchless sign-mask clamps: the integer pair (value in ECX) keeps the
 * value when it is non-negative (SAR/NOT/AND) or negative (SAR/AND), and the
 * float pair applies the same masks to the binary32 bits in place before
 * reloading them. LTCG inlines this operation at its users (for example
 * R_PicmipForImageFlags and the dot-product alpha generators). There are no
 * direct code/data xrefs and no named Mac counterparts, so their source
 * identities remain unresolved. */
int FUN_004e9f10(int value)
{
    return value & ~(value >> 31);
}

int FUN_004e9f20(int value)
{
    return value & (value >> 31);
}

float FUN_004e9f30(float value)
{
    int bits;

    bits = *(int *)&value;
    bits = ~(bits >> 31) & bits;
    return *(float *)&bits;
}

float FUN_004e9f50(float value)
{
    int bits;

    bits = *(int *)&value;
    bits = (bits >> 31) & bits;
    return *(float *)&bits;
}
