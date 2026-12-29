/* UI_DrawSidesWithSize: retail ui ui_main (split from ui_rect_primitives.c). */
#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x400087a0..0x4000883d
// Role name: UI_DrawSides; the suffix distinguishes this variable-thickness
// source variant from the fixed-one-pixel sibling above.
void UI_DrawSidesWithSize(float x, float y, float width, float height,
                          float size)
{
    x *= uiInfo.uiDC.xscale;
    y *= uiInfo.uiDC.yscale;
    width *= uiInfo.uiDC.xscale;
    height *= uiInfo.uiDC.yscale;
    size *= uiInfo.uiDC.xscale;
    trap_R_DrawStretchPic(x, y, size, height,
                          0.0f, 0.0f, 0.0f, 0.0f,
                          uiInfo.uiDC.whiteShader);
    trap_R_DrawStretchPic(x + width - size, y, size, height,
                          0.0f, 0.0f, 0.0f, 0.0f,
                          uiInfo.uiDC.whiteShader);
}

// Source: uo_ui_mp_x86.dll 0x40008840..0x400088dd
// Role name: UI_DrawTopBottom; variable thickness is y-scaled.
void UI_DrawTopBottomWithSize(float x, float y, float width, float height,
                              float size)
{
    x *= uiInfo.uiDC.xscale;
    y *= uiInfo.uiDC.yscale;
    width *= uiInfo.uiDC.xscale;
    height *= uiInfo.uiDC.yscale;
    size *= uiInfo.uiDC.yscale;
    trap_R_DrawStretchPic(x, y, width, size,
                          0.0f, 0.0f, 0.0f, 0.0f,
                          uiInfo.uiDC.whiteShader);
    trap_R_DrawStretchPic(x, y + height - size, width, size,
                          0.0f, 0.0f, 0.0f, 0.0f,
                          uiInfo.uiDC.whiteShader);
}

// Source: uo_ui_mp_x86.dll 0x400088e0..0x4000892f
// Role name: UI_DrawRect; variable-thickness source variant.
void UI_DrawRectWithSize(float x, float y, float width, float height,
                         float size, const vec4_t color)
{
    trap_R_SetColor(color);
    UI_DrawTopBottomWithSize(x, y, width, height, size);
    UI_DrawSidesWithSize(x, y, width, height, size);
    trap_R_SetColor(NULL);
}
