#include <string.h>

#include "../module/ui_functions.h"

enum {
    UI_BYTES_PER_KILOBYTE = 1024,
    UI_BYTES_PER_MEGABYTE = 1024 * 1024,
    UI_BYTES_PER_GIGABYTE = 1024 * 1024 * 1024,
    UI_SECONDS_PER_MINUTE = 60,
    UI_SECONDS_PER_HOUR = 60 * 60,
    UI_SIZE_FRACTION_SCALE = 100
};

// Source: uo_ui_mp_x86.dll 0x40010450..0x400105c8
// Exact same-module PPC symbol: UI_ReadableSize.
void UI_ReadableSize(char *buffer, int32_t bufferSize, int32_t value)
{
    if (value > UI_BYTES_PER_GIGABYTE) {
        Com_sprintf(buffer, bufferSize, "%d", value / UI_BYTES_PER_GIGABYTE);
        Com_sprintf(buffer + strlen(buffer), bufferSize - strlen(buffer), ".%02d %s",
                    (value % UI_BYTES_PER_GIGABYTE) * UI_SIZE_FRACTION_SCALE / UI_BYTES_PER_GIGABYTE,
                    UI_SafeTranslateString("EXE_GIGABYTE"));
    } else if (value > UI_BYTES_PER_MEGABYTE) {
        Com_sprintf(buffer, bufferSize, "%d", value / UI_BYTES_PER_MEGABYTE);
        Com_sprintf(buffer + strlen(buffer), bufferSize - strlen(buffer), ".%02d %s",
                    (value % UI_BYTES_PER_MEGABYTE) * UI_SIZE_FRACTION_SCALE / UI_BYTES_PER_MEGABYTE,
                    UI_SafeTranslateString("EXE_MEGABYTE"));
    } else if (value > UI_BYTES_PER_KILOBYTE) {
        Com_sprintf(buffer, bufferSize, "%d %s", value / UI_BYTES_PER_KILOBYTE, UI_SafeTranslateString("EXE_KILOBYTE"));
    } else {
        Com_sprintf(buffer, bufferSize, "%d %s", value, UI_SafeTranslateString("EXE_BYTES"));
    }
}

// Source: uo_ui_mp_x86.dll 0x400105d0..0x4001068d
// Exact same-module PPC symbol: UI_PrintTime.
void UI_PrintTime(char *buffer, int32_t bufferSize, int32_t time)
{
    if (time > UI_SECONDS_PER_HOUR) {
        Com_sprintf(buffer, bufferSize, "%d %s %d %s", time / UI_SECONDS_PER_HOUR, UI_SafeTranslateString("EXE_HOURS"),
                    (time % UI_SECONDS_PER_HOUR) / UI_SECONDS_PER_MINUTE, UI_SafeTranslateString("EXE_MINUTES"));
    } else if (time > UI_SECONDS_PER_MINUTE) {
        Com_sprintf(buffer, bufferSize, "%d %s %d %s", time / UI_SECONDS_PER_MINUTE, UI_SafeTranslateString("EXE_MINUTES"),
                    time % UI_SECONDS_PER_MINUTE, UI_SafeTranslateString("EXE_SECONDS"));
    } else {
        Com_sprintf(buffer, bufferSize, "%d %s", time, UI_SafeTranslateString("EXE_SECONDS"));
    }
}
