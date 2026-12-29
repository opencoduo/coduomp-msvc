#include "../client_recovered.h"
#include "../abi/cgame_module_abi.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x3003d470..0x3003d47a
CGAME_EXPORT void CGAME_ABI_CDECL dllEntry(cgame_syscall_t systemCall)
{
    cgame_syscall = systemCall;
}
