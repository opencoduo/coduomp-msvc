#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x40007b30..0x40007b9c
// Same-module PPC role: UI_FillRect.
void UI_FillRect(float x, float y, float width, float height,
                 const vec4_t color)
{
    trap_R_SetColor(color);
    UI_AdjustFrom640(&x, &y, &width, &height);
    trap_R_DrawStretchPic(x, y, width, height, 0.0f, 0.0f, 0.0f, 0.0f, uiInfo.uiDC.whiteShader);
    trap_R_SetColor(NULL);
}

// Source: uo_ui_mp_x86.dll 0x40007ba0..0x40007c33
// Role name: UI_DrawSides.
void UI_DrawSides(float x, float y, float width, float height)
{
    x *= uiInfo.uiDC.xscale;
    y *= uiInfo.uiDC.yscale;
    width *= uiInfo.uiDC.xscale;
    height *= uiInfo.uiDC.yscale;
    trap_R_DrawStretchPic(x, y, 1.0f, height,
                          0.0f, 0.0f, 0.0f, 0.0f,
                          uiInfo.uiDC.whiteShader);
    trap_R_DrawStretchPic(x + width - 1.0f, y, 1.0f, height,
                          0.0f, 0.0f, 0.0f, 0.0f,
                          uiInfo.uiDC.whiteShader);
}

// Source: uo_ui_mp_x86.dll 0x40007c40..0x40007cd3
// Role name: UI_DrawTopBottom.
void UI_DrawTopBottom(float x, float y, float width, float height)
{
    x *= uiInfo.uiDC.xscale;
    y *= uiInfo.uiDC.yscale;
    width *= uiInfo.uiDC.xscale;
    height *= uiInfo.uiDC.yscale;
    trap_R_DrawStretchPic(x, y, width, 1.0f,
                          0.0f, 0.0f, 0.0f, 0.0f,
                          uiInfo.uiDC.whiteShader);
    trap_R_DrawStretchPic(x, y + height - 1.0f, width, 1.0f,
                          0.0f, 0.0f, 0.0f, 0.0f,
                          uiInfo.uiDC.whiteShader);
}

// Source: uo_ui_mp_x86.dll 0x40007ce0..0x40007d21
// Role name: UI_DrawRect.
void UI_DrawRect(float x, float y, float width, float height,
                 const vec4_t color)
{
    trap_R_SetColor(color);
    UI_DrawTopBottom(x, y, width, height);
    UI_DrawSides(x, y, width, height);
    trap_R_SetColor(NULL);
}

// Source: uo_ui_mp_x86.dll 0x40007d30..0x40007d41
// Same-module PPC symbol: UI_SetColor.
void UI_SetColor(const vec4_t rgba)
{
    trap_R_SetColor(rgba);
}

// Source: uo_ui_mp_x86.dll 0x40007d50..0x40007d5a
// Role name: UI_UpdateScreen.
void UI_UpdateScreen(void)
{
    trap_UpdateScreen();
}

// Source: uo_ui_mp_x86.dll 0x40007d60..0x40007e27
// Role name: UI_DrawTextBox.
void UI_DrawTextBox(int32_t x, int32_t y, int32_t width, int32_t lines)
{
    /* Retail (0x7d60) converts each integer and adds/multiplies in float. */
    UI_FillRect(x + 8.0f, y + 8.0f, (width + 1.0f) * 16.0f, (lines + 1.0f) * 16.0f, colorBlack);
    UI_DrawRect(x + 8.0f, y + 8.0f, (width + 1.0f) * 16.0f, (lines + 1.0f) * 16.0f, colorWhite);
}
