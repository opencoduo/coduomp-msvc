#include "../module/ui_functions.h"

enum {
    UI_GL_INFO_X_INSET = 2,
    UI_GL_INFO_VERSION_Y = 15,
    UI_GL_INFO_PIXEL_FORMAT_Y = 30,
    UI_GL_INFO_EXTENSIONS_Y = 45,
    UI_GL_INFO_ROW_HEIGHT = 10,
    UI_GL_INFO_BOTTOM_MARGIN = 11,
    UI_GL_INFO_HEADER_LIMIT = 80,
    UI_GL_INFO_EXTENSION_LIMIT = 36,
    UI_GL_INFO_TEXT_STYLE = 0,
    UI_GL_INFO_MAX_WORDS = 256,
    UI_GL_INFO_EXTENSION_BUFFER_SIZE = 4096
};

// Source: uo_ui_mp_x86.dll 0x4000a890..0x4000abe5
// Exact same-module PPC symbol: UI_DrawGLInfo.
void UI_DrawGLInfo(const rectDef_t *rect, int32_t font, float scale,
                   const vec4_t color, int32_t textStyle)
{
    char extensions[UI_GL_INFO_EXTENSION_BUFFER_SIZE];
    char *words[UI_GL_INFO_MAX_WORDS];
    int32_t wordCount;
    int32_t wordIndex;
    float y;
    char *cursor;

    trap_R_Text_Paint(rect->x + UI_GL_INFO_X_INSET, rect->y, font, scale,
                      color,
                      va("VENDOR: %s",
                         uiInfo.uiDC.glConfig.vendorString),
                      UI_GL_INFO_TEXT_STYLE, UI_GL_INFO_HEADER_LIMIT,
                      textStyle);
    trap_R_Text_Paint(
        rect->x + UI_GL_INFO_X_INSET, rect->y + UI_GL_INFO_VERSION_Y,
        font, scale, color,
        va("VERSION: %s: %s",
           uiInfo.uiDC.glConfig.versionString,
           uiInfo.uiDC.glConfig.rendererString),
        UI_GL_INFO_TEXT_STYLE, UI_GL_INFO_HEADER_LIMIT, textStyle);
    trap_R_Text_Paint(
        rect->x + UI_GL_INFO_X_INSET, rect->y + UI_GL_INFO_PIXEL_FORMAT_Y,
        font, scale, color,
        va("PIXELFORMAT: color(%d-bits) Z(%d-bits) stencil(%d-bits)",
           uiInfo.uiDC.glConfig.colorBits,
           uiInfo.uiDC.glConfig.depthBits,
           uiInfo.uiDC.glConfig.stencilBits),
        UI_GL_INFO_TEXT_STYLE, UI_GL_INFO_HEADER_LIMIT, textStyle);

    /* strncpy(dst, src, 0xfff) + dst[0xfff] = 0: 4095 characters survive. */
    Q_strncpyz(extensions,
               uiInfo.uiDC.glConfig.extensionsString,
               UI_GL_INFO_EXTENSION_BUFFER_SIZE);
    cursor = extensions;
    y = rect->y + UI_GL_INFO_EXTENSIONS_Y;
    wordCount = 0;
    while (y < rect->y + rect->h && *cursor && wordCount < UI_GL_INFO_MAX_WORDS) {
        while (*cursor && *cursor == ' ') {
            *cursor++ = '\0';
        }

        // track start of valid string
        if (*cursor && *cursor != ' ') {
            words[wordCount++] = cursor;
        }

        while (*cursor && *cursor != ' ') {
            cursor++;
        }
    }

    wordIndex = 0;
    while (wordIndex < wordCount) {
        trap_R_Text_Paint(rect->x + UI_GL_INFO_X_INSET, y, font, scale,
                          color, words[wordIndex++], UI_GL_INFO_TEXT_STYLE,
                          UI_GL_INFO_EXTENSION_LIMIT, textStyle);
        if (wordIndex < wordCount) {
            /* Mac divides by 3 (fdivs, then 2 * (w / 3) for the third
             * column); MSVC emits the reciprocal multiply (0x4003599c). */
            trap_R_Text_Paint(rect->x + rect->w / 3, y, font,
                              scale, color, words[wordIndex++],
                              UI_GL_INFO_TEXT_STYLE,
                              UI_GL_INFO_EXTENSION_LIMIT, textStyle);
        }
        if (wordIndex < wordCount) {
            /* The cast on the doubled column offset is what schedules the
             * final fadd [esi] after the color/scale pushes (0x4000ab88). */
            trap_R_Text_Paint(rect->x + (float)(2 * (rect->w / 3)), y,
                              font, scale, color, words[wordIndex++],
                              UI_GL_INFO_TEXT_STYLE,
                              UI_GL_INFO_EXTENSION_LIMIT, textStyle);
        }

        y += UI_GL_INFO_ROW_HEIGHT;
        /* The row loop keeps painting while y <= rect->y + rect->h - 11;
         * it stops only when the limit is strictly below y. */
        if (rect->y + rect->h - UI_GL_INFO_BOTTOM_MARGIN < y) {
            break;
        }
    }
}
