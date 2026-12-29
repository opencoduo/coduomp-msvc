#include "../module/ui_functions.h"

typedef enum {
    UI_FONT_BIG = 2,
    UI_FONT_SMALL = 3,
    UI_FONT_BOLD = 4,
    UI_FONT_CONSOLE = 5
} uiFontMode_t;

// Source: uo_ui_mp_x86.dll 0x40008930..0x400089b4
// Role name: Text_GetFont.
fontInfo_t *Text_GetFont(int32_t font, float scale)
{
    float scaledSize;

    if (font == UI_FONT_BIG) return &uiInfo.uiDC.bigFont;
    if (font == UI_FONT_SMALL) return &uiInfo.uiDC.smallFont;
    if (font == UI_FONT_CONSOLE) return &uiInfo.uiDC.consoleFont;

    scaledSize = uiInfo.uiDC.yscale * scale;
    if (font == UI_FONT_BOLD) {
        if (scaledSize <= ui_smallFont.value) {
            return &uiInfo.uiDC.smallFont;
        }
        if (!(scaledSize >= ui_bigFont.value)) {
            return &uiInfo.uiDC.textFont;
        }
        return &uiInfo.uiDC.boldFont;
    }

    if (scaledSize <= ui_smallFont.value) {
        return &uiInfo.uiDC.smallFont;
    }
    if (scaledSize >= ui_extraBigFont.value) {
        return &uiInfo.uiDC.extraBigFont;
    }
    if (scaledSize >= ui_bigFont.value) {
        return &uiInfo.uiDC.bigFont;
    }
    return &uiInfo.uiDC.textFont;
}

// Source: uo_ui_mp_x86.dll 0x400089c0..0x400089ca
// Exact same-module PPC symbol: Text_SetActiveFont.
void Text_SetActiveFont(int32_t font)
{
    activeFontIdx = font;
}
