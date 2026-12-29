// Source: uo_cgame_mp_x86.dll 0x3000fd90..0x3000fdd2
//
// SetConfigString — duplicate a NUL-terminated string into an engine-allocated
// buffer, returning the empty-string singleton when the source is empty.
// It is a pure
// size guess (`win size 0x42, matched size 0x42`); forbids identifying a
// function by size. The real BG_GetAnimString (server_name_bank.txt) is
// `char *BG_GetAnimString(int unusedClientNum, uint32_t animationIndex)` — a
// table-indexing lookup with a completely different shape (two int args, indexes an
// animation-name table). This function takes a string pointer, measures its length,
// allocates via the engine allocator, and byte-copies the string. It is the general
// CopyString helper, not a BG anim-table accessor. The mechanical
// owner=bg_getanimstring label on bg_weaponEmptyString (0x300a7e34) is likewise the
// first-touching-function guess and is already annotated as such in globals.h.
//
// Role proven by behavior:
//   - empty-source fast path returns bg_weaponEmptyString (0x300a7e34), the cached ""
//     pointer that globals.h already documents the CopyString helpers returning;
//   - otherwise strlen(src), then cgame_syscall(CG_HUNK_ALLOC_LOW_ALIGN_EXPLICIT /*208*/, len+1, 1)
//     — the exact CopyString allocation idiom documented at CG_HUNK_ALLOC_LOW_ALIGN_EXPLICIT in
//     client_recovered.h (which names 0x3000fd90 among the CopyString helpers);
//   - then a byte-by-byte strcpy of src (including the NUL) into the buffer.
//
// Calling convention (register in-args, out-param, no stack args at entry):
//   EDI = src (source string), EBX = out (pointer to a char* result slot).
// The result string pointer is stored through *out (MOV [EBX],EAX at both exits)
// and also returned in EAX. ESI is callee-saved (pushed 0x3000fda9 / popped
// 0x3000fdce) only around the allocating branch. Plain RET, no callee stack cleanup;
// the internal cgame_syscall call is cdecl (ADD ESP,0xc cleans its three dwords).

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void *trap_Hunk_AllocLowAlignInternal(int size, int alignment);

char *SetConfigString(const char *src, char **out)
{
    char *buf;

    if (!src[0]) {
        buf = (char *)bg_weaponEmptyString;
        *out = buf;
        return buf;
    }

    buf = (char *)trap_Hunk_AllocLowAlignInternal(strlen(src) + 1, 1);
    strcpy(buf, src);
    *out = buf;
    return buf;
}
