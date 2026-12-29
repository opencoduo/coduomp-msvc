#include "q_math.h"

#include <math.h>
#include <stdint.h>

#pragma intrinsic(atan2, acos)

/*
 * NormalToLatLong is byte-identical within the four Windows targets at
 * CoDUOMP.exe 0x00434aa0, cgame 0x3004cc00, UI 0x40004c10, and game
 * 0x20019c50.  Linux coduo_lnxded 0x0806ac7e and game RVA 0x0003eb22 have the
 * same branches, operation graph and byte stores. Windows converts through
 * the CRT integer helper; Linux uses a truncating 16-bit conversion. Windows
 * widens binary32 pi to binary64, while Linux loads binary64 pi. This
 * independent reference keeps the ordinary Windows integer conversions.
 */
void NormalToLatLong(const vec3_t normal, uint8_t encoded[2])
{
    const double degrees = 180.0;
    const double pi = 3.1415927410125732;
    const double byteScale = 0.7083333134651184;
    uint8_t longitude;
    uint8_t latitude;

    if (normal[0] == 0.0f && normal[1] == 0.0f) {
        if (normal[2] > 0.0f) {
            encoded[0] = 0;
            encoded[1] = 0;
        } else {
            encoded[0] = 128;
            encoded[1] = 0;
        }
        return;
    }

    longitude = (uint8_t)(int)(atan2((double)normal[1], (double)normal[0]) * degrees / pi * byteScale);
    latitude = (uint8_t)(int)(acos((double)normal[2]) * degrees / pi * byteScale);
    encoded[0] = latitude;
    encoded[1] = longitude;
}
