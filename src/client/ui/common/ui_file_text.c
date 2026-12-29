#include "../module/ui_functions.h"

enum {
    UI_FILE_TEXT_BUFFER_SIZE = 4096
};

// Source: uo_ui_mp_x86.dll 0x400563d8..0x400573d7.

// Source: uo_ui_mp_x86.dll 0x4000eb90..0x4000ebe4
// Exact same-module PPC symbol: UI_FileText.
const char *UI_FileText(const char *filename)
{
    static char buf[UI_FILE_TEXT_BUFFER_SIZE];
    int32_t handle;
    int32_t length = trap_FS_FOpenFile(filename, &handle, FS_READ);

    if (handle == 0) {
        return NULL;
    }

    /* Retail (0xeb90) reads the reported length without a bound. */
    trap_FS_Read(buf, length, handle);
    buf[length] = '\0';
    trap_FS_FCloseFile(handle);
    return buf;
}
