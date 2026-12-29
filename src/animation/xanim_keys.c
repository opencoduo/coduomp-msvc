#include "xanim.h"



/*
 * The Windows client and Linux dedicated server retain the same key-search
 * graph for both key widths:
 *
 *   CoDUOMP.exe  GetTimeIndexSmall   0x00496f00..0x00496f76
 *   CoDUOMP.exe  GetTimeIndexLarge  0x00496f80..0x00496ff6
 *   coduo_lnxded GetTimeIndexSmall   0x080b9914..0x080b9a30
 *   coduo_lnxded GetTimeIndexLarge  0x080b9a32..0x080b9b71
 *
 * Each body seeds the search by multiplying the binary32 frame fraction by
 * the signed key count in x87 and truncating the retained product to int32.
 * Windows reaches the truncating conversion through its CRT helper; Linux
 * changes the x87 rounding control, performs FISTP, and restores the control
 * word inline.  The source operation is common, while the existing x87
 * adapters preserve those target/compiler lowering requirements.
 */
int32_t GetTimeIndexSmall(float frameFrac, const uint8_t *keys,
                          int32_t high, int32_t targetKey)
{
    int low;
    int index;

    /* Retail keeps the key-count parameter as the upper bound (EBP). */
    low = 0;
    index = (int)(high * frameFrac);
    if (targetKey < keys[index]) {
        high = index;
        for (;;) {
            index = (low + high) / 2;
            if (targetKey < keys[index]) {
                high = index;
                continue;
            }
            if (targetKey < keys[index + 1])
                return index;
            low = index + 1;
            --high;
            if (targetKey < keys[high])
                continue;
            return high;
        }
    }

    if (targetKey < keys[index + 1])
        return index;
    low = index + 1;
    for (;;) {
        index = (low + high) / 2;
        if (targetKey < keys[index]) {
            ++low;
            high = index;
            if (targetKey < keys[low])
                return low - 1;
        } else {
            if (targetKey < keys[index + 1])
                return index;
            low = index + 1;
        }
    }
}

int32_t GetTimeIndexLarge(float frameFrac, const uint16_t *keys,
                          int32_t high, int32_t targetKey)
{
    int low;
    int index;

    /* Retail keeps the key-count parameter as the upper bound (EBP). */
    low = 0;
    index = (int)(high * frameFrac);
    if (targetKey < keys[index]) {
        high = index;
        for (;;) {
            index = (low + high) / 2;
            if (targetKey < keys[index]) {
                high = index;
                continue;
            }
            if (targetKey < keys[index + 1])
                return index;
            low = index + 1;
            --high;
            if (targetKey < keys[high])
                continue;
            return high;
        }
    }

    if (targetKey < keys[index + 1])
        return index;
    low = index + 1;
    for (;;) {
        index = (low + high) / 2;
        if (targetKey < keys[index]) {
            ++low;
            high = index;
            if (targetKey < keys[low])
                return low - 1;
        } else {
            if (targetKey < keys[index + 1])
                return index;
            low = index + 1;
        }
    }
}
