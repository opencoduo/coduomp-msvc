#include "q_math.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>
#ifndef COLOR_MATH_C_DECLS
#define COLOR_MATH_C_DECLS



enum {
    COLOR_BYTE_SCALE = 255,
    COLOR_GREEN_SHIFT = 8,
    COLOR_BLUE_SHIFT = 16,
    COLOR_ALPHA_SHIFT = 24,
    COLOR_FISTP_I16_MINIMUM_EXCLUSIVE = -32769,
    COLOR_FISTP_I16_MAXIMUM_EXCLUSIVE = 32768
};
#endif


/*
 * The four authoritative Windows bodies are instruction-identical apart from
 * constant and `_ftol2` addresses:
 *
 *   CoDUOMP.exe                 0x00433a50, 0x00433aa0
 *   uo_cgame_mp_x86.dll        0x3004bbb0, 0x3004bc00
 *   uo_ui_mp_x86.dll           0x40003b80, 0x40003bd0
 *   uo_game_mp_x86.dll         0x20018c00, 0x20018c50
 *
 * Each channel is multiplied by binary32 255 under Windows PC=53, converted
 * through `_ftol2`, and packed from the returned low byte.
 *
 * The two Linux bodies use the same channel and packing order, but truncate
 * each live PC=64 product with FISTP m16: coduo_lnxded 0x08069bf2 and
 * 0x08069c61; game.mp.uo.i386.so RVAs 0x0003d8e5 and 0x0003d964.  The m16
 * destination makes overflow/NaN produce integer-indefinite 0x8000, whose low
 * byte is zero, rather than the Windows `_ftol2` low-dword result.
 */
uint32_t ColorBytes3(float red, float green, float blue)
{
    uint32_t color;
    uint8_t *bytes = (uint8_t *)&color;

    bytes[0] = (uint8_t)(red * COLOR_BYTE_SCALE);
    bytes[1] = (uint8_t)(green * COLOR_BYTE_SCALE);
    bytes[2] = (uint8_t)(blue * COLOR_BYTE_SCALE);
    bytes[3] = COLOR_BYTE_SCALE;
    return color;
}

uint32_t ColorBytes4(float red, float green, float blue, float alpha)
{
    uint32_t color;
    uint8_t *bytes = (uint8_t *)&color;

    bytes[0] = (uint8_t)(red * COLOR_BYTE_SCALE);
    bytes[1] = (uint8_t)(green * COLOR_BYTE_SCALE);
    bytes[2] = (uint8_t)(blue * COLOR_BYTE_SCALE);
    bytes[3] = (uint8_t)(alpha * COLOR_BYTE_SCALE);
    return color;
}

/*
 * NormalizeColor is instruction-identical within the four Windows images at
 * 0x00433b00, 0x3004bc60, 0x40003c30, and 0x20018cb0.  The Linux bodies at
 * coduo_lnxded 0x08069ce7 and game RVA 0x0003d9fa have the same max scan,
 * exact-zero branch, black fallback, lane order, and binary32 return.  Windows
 * performs each divide under PC=53; Linux performs it under PC=64.  The x87
 * backend selects that precision without duplicating comparison source.
 */
float NormalizeColor(const vec3_t input, vec3_t output)
{
    float maximum = input[0];

    if (input[1] > maximum) {
        maximum = input[1];
    }
    if (input[2] > maximum) {
        maximum = input[2];
    }

    if (maximum == 0.0f) {
        output[2] = 0.0f;
        output[1] = 0.0f;
        output[0] = 0.0f;
    } else {
        output[0] = input[0] / maximum;
        output[1] = input[1] / maximum;
        output[2] = input[2] / maximum;
    }
    return maximum;
}
#ifndef Q_UNIT_PIECES
#include "math/color_normalize.c"
#endif

