#include "../module/ui_functions.h"

/* uo_ui_mp_x86.dll .rdata 0x4003251c..0x4003264b: the q_math color table, as in
 * game (movement.c); UI_DrawTextBox and UI_DrawConnectScreen read black/white. */
const vec4_t colorBlack = {0.0f, 0.0f, 0.0f, 1.0f};
const vec4_t colorRed = {1.0f, 0.0f, 0.0f, 1.0f};
const vec4_t colorGreen = {0.0f, 1.0f, 0.0f, 1.0f};
const vec4_t colorLtGreen = {0.0f, 0.7f, 0.0f, 1.0f};
const vec4_t colorBlue = {0.0f, 0.0f, 1.0f, 1.0f};
const vec4_t colorYellow = {1.0f, 1.0f, 0.0f, 1.0f};
const vec4_t colorLtYellow = {0.75f, 0.75f, 0.0f, 1.0f};
const vec4_t colorMdYellow = {0.5f, 0.5f, 0.0f, 1.0f};
const vec4_t colorMagenta = {1.0f, 0.0f, 1.0f, 1.0f};
const vec4_t colorCyan = {0.0f, 1.0f, 1.0f, 1.0f};
const vec4_t colorLtCyan = {0.0f, 0.75f, 0.75f, 1.0f};
const vec4_t colorMdCyan = {0.0f, 0.5f, 0.5f, 1.0f};
const vec4_t colorDkCyan = {0.0f, 0.25f, 0.25f, 1.0f};
const vec4_t colorWhite = {1.0f, 1.0f, 1.0f, 1.0f};
const vec4_t colorLtGrey = {0.75f, 0.75f, 0.75f, 1.0f};
const vec4_t colorMdGrey = {0.5f, 0.5f, 0.5f, 1.0f};
const vec4_t colorDkGrey = {0.25f, 0.25f, 0.25f, 1.0f};
const vec4_t colorOrange = {1.0f, 0.7f, 0.0f, 1.0f};
const vec4_t colorLtOrange = {0.75f, 0.525f, 0.0f, 1.0f};

/* uo_ui_mp_x86.dll 0x40003f90: Quake 3 AngleDelta with AngleNormalize180 and
 * AngleNormalize360 inlined; (angle1 - angle2) stays on the x87 stack into the
 * scale, and the /Op unit stores the converted and scaled values to binary32
 * (cgame's AngleDelta 0x3004bfc0 calls AngleNormalize180 instead). */
float AngleDelta(float angle1, float angle2)
{
    /* Quake 3 form; LTCG inlines AngleNormalize180 (defined earlier in
     * the unit), which also gives retail's compile pass (float pool order). */
    return AngleNormalize180(angle1 - angle2);
}
