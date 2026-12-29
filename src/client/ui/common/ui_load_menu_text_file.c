#include "../module/ui_functions.h"

enum {
    UI_MENU_TEXT_BUFFER_SIZE = 32768
};

/* Quake 3's defaultMenu (retail explicit-zero .bss 0x401c46a4) is defined
 * with the unit's other explicit-zero objects in units/ui_main.c. */

// Source: uo_ui_mp_x86.dll 0x40008c30..0x40008cd6
// Quake 3 name GetMenuBuffer (its static buf reproduces retail's name-hashed
// .bss slot); exact menu diagnostics, 32 KiB bound, shared
// buffer, and filesystem syscall path establish the behavior.
char *GetMenuBuffer(const char *filename)
{
    static char buf[UI_MENU_TEXT_BUFFER_SIZE];
    int32_t handle;
    int32_t length = trap_FS_FOpenFile(filename, &handle, FS_READ);

    if (handle == 0) {
        trap_Print(va("^1menu file not found: %s, using default\n", filename));
        return uiMenuTextFailureResult;
    }
    if (length >= UI_MENU_TEXT_BUFFER_SIZE) {
        trap_Print(va("^1menu file too large: %s is %i, max allowed is %i",
                      filename, length, UI_MENU_TEXT_BUFFER_SIZE));
        trap_FS_FCloseFile(handle);
        return uiMenuTextFailureResult;
    }

    trap_FS_Read(buf, length, handle);
    buf[length] = '\0';
    trap_FS_FCloseFile(handle);
    return buf;
}
