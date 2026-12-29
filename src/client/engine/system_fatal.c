#include "system_fatal.h"

#include "system_localization.h"
#include "system_platform.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <stdlib.h>

#ifndef SYS_FATAL_EXIT_STATUS
#define SYS_FATAL_EXIT_STATUS (-1)
#endif
enum {
    SYS_ERROR_DIALOG_TYPE = 16
};


/* Source: CoDUOMP.exe 0x0046af50..0x0046af81.
 * The original
 * calls MessageBoxA directly; Sys_ShowErrorDialog is the portable platform
 * boundary for that one operation. */
void Sys_OutOfMemory(void)
{
    Sys_Shutdown();
    MessageBoxA(NULL, Sys_LocalizeString("WIN_OUT_OF_MEM_BODY"), Sys_LocalizeString("WIN_OUT_OF_MEM_TITLE"),
                SYS_ERROR_DIALOG_TYPE);
    exit(SYS_FATAL_EXIT_STATUS);
}
