/* NOT_FROM_ORIGINAL_SOURCE: stand-in for the Miles import-library startup
 * helper that the mss.h AIL_startup macro calls (retail CoDUOMP.exe
 * 0x005399d0, linked between the mss32.dll import thunks). Retail's member
 * carries its own 16-byte-aligned AIL_shutdown jump (0x005399c0, ahead of the
 * ordinary thunk run that resumes at 0x005399e0), registers that jump with
 * atexit and returns zero. */
#include <stdlib.h>

__declspec(dllimport) void __stdcall AIL_shutdown(void);

static __declspec(naked) void mss_auto_cleanup_shutdown(void)
{
    __asm jmp dword ptr [AIL_shutdown]
}

/* Retail calls the helper out of line (0x0045520f); it is not LTCG code.
 * module.mk compiles it as plain C into mss32.lib, so the linker places it
 * among the mss32 import thunks as retail does. */
__declspec(noinline) int MSS_auto_cleanup(void)
{
    atexit(mss_auto_cleanup_shutdown);
    return 0;
}
