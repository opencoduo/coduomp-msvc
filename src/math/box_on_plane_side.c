#include "q_math.h"

enum {
    BOX_PLANE_SIGNBITS_COUNT = 8,
    BOX_PLANE_TABLE_READY = 1
};

void Com_Error(errorParm_t code, const char *format, ...);

static int boxPlaneTableInitialized;
static void *boxPlaneJumpTable[BOX_PLANE_SIGNBITS_COUNT];

/* Windows game 0x19890: a naked assembly body initializes eight local label
 * addresses, then evaluates both support corners on the x87 stack. The
 * front distance is (x+y)+z; the back distance is z+(y+x). Neither is stored
 * before comparison. The byte at cplane_t +17 selects the corner pair.
 * This is the original native assembly boundary, not a portable math adapter. */
__declspec(naked) int32_t BoxOnPlaneSide(const vec3_t mins, const vec3_t maxs, const cplane_t *plane)
{
    __asm {
        push ebx
        cmp boxPlaneTableInitialized, BOX_PLANE_TABLE_READY
        je initialized
        mov boxPlaneTableInitialized, BOX_PLANE_TABLE_READY
        mov boxPlaneJumpTable[0], offset signs0
        mov boxPlaneJumpTable[4], offset signs1
        mov boxPlaneJumpTable[8], offset signs2
        mov boxPlaneJumpTable[12], offset signs3
        mov boxPlaneJumpTable[16], offset signs4
        mov boxPlaneJumpTable[20], offset signs5
        mov boxPlaneJumpTable[24], offset signs6
        mov boxPlaneJumpTable[28], offset signs7

    initialized:
        mov edx, [esp+16]
        mov ecx, [esp+8]
        xor eax, eax
        mov ebx, [esp+12]
        mov al, [edx]cplane_t.signbits
        cmp al, BOX_PLANE_SIGNBITS_COUNT
        jae invalidSignbits
        fld dword ptr [edx]
        fld st(0)
        jmp dword ptr boxPlaneJumpTable[eax*4]

    signs0:
        fmul dword ptr [ebx]
        fld dword ptr [edx+4]
        fxch st(2)
        fmul dword ptr [ecx]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ebx+4]
        fld dword ptr [edx+8]
        fxch st(2)
        fmul dword ptr [ecx+4]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ebx+8]
        fxch st(5)
        faddp st(3), st(0)
        fmul dword ptr [ecx+8]
        fxch st(1)
        faddp st(3), st(0)
        fxch st(3)
        faddp st(2), st(0)
        jmp compareDistances

    signs1:
        fmul dword ptr [ecx]
        fld dword ptr [edx+4]
        fxch st(2)
        fmul dword ptr [ebx]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ebx+4]
        fld dword ptr [edx+8]
        fxch st(2)
        fmul dword ptr [ecx+4]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ebx+8]
        fxch st(5)
        faddp st(3), st(0)
        fmul dword ptr [ecx+8]
        fxch st(1)
        faddp st(3), st(0)
        fxch st(3)
        faddp st(2), st(0)
        jmp compareDistances

    signs2:
        fmul dword ptr [ebx]
        fld dword ptr [edx+4]
        fxch st(2)
        fmul dword ptr [ecx]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ecx+4]
        fld dword ptr [edx+8]
        fxch st(2)
        fmul dword ptr [ebx+4]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ebx+8]
        fxch st(5)
        faddp st(3), st(0)
        fmul dword ptr [ecx+8]
        fxch st(1)
        faddp st(3), st(0)
        fxch st(3)
        faddp st(2), st(0)
        jmp compareDistances

    signs3:
        fmul dword ptr [ecx]
        fld dword ptr [edx+4]
        fxch st(2)
        fmul dword ptr [ebx]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ecx+4]
        fld dword ptr [edx+8]
        fxch st(2)
        fmul dword ptr [ebx+4]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ebx+8]
        fxch st(5)
        faddp st(3), st(0)
        fmul dword ptr [ecx+8]
        fxch st(1)
        faddp st(3), st(0)
        fxch st(3)
        faddp st(2), st(0)
        jmp compareDistances

    signs4:
        fmul dword ptr [ebx]
        fld dword ptr [edx+4]
        fxch st(2)
        fmul dword ptr [ecx]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ebx+4]
        fld dword ptr [edx+8]
        fxch st(2)
        fmul dword ptr [ecx+4]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ecx+8]
        fxch st(5)
        faddp st(3), st(0)
        fmul dword ptr [ebx+8]
        fxch st(1)
        faddp st(3), st(0)
        fxch st(3)
        faddp st(2), st(0)
        jmp compareDistances

    signs5:
        fmul dword ptr [ecx]
        fld dword ptr [edx+4]
        fxch st(2)
        fmul dword ptr [ebx]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ebx+4]
        fld dword ptr [edx+8]
        fxch st(2)
        fmul dword ptr [ecx+4]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ecx+8]
        fxch st(5)
        faddp st(3), st(0)
        fmul dword ptr [ebx+8]
        fxch st(1)
        faddp st(3), st(0)
        fxch st(3)
        faddp st(2), st(0)
        jmp compareDistances

    signs6:
        fmul dword ptr [ebx]
        fld dword ptr [edx+4]
        fxch st(2)
        fmul dword ptr [ecx]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ecx+4]
        fld dword ptr [edx+8]
        fxch st(2)
        fmul dword ptr [ebx+4]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ecx+8]
        fxch st(5)
        faddp st(3), st(0)
        fmul dword ptr [ebx+8]
        fxch st(1)
        faddp st(3), st(0)
        fxch st(3)
        faddp st(2), st(0)
        jmp compareDistances

    signs7:
        fmul dword ptr [ecx]
        fld dword ptr [edx+4]
        fxch st(2)
        fmul dword ptr [ebx]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ecx+4]
        fld dword ptr [edx+8]
        fxch st(2)
        fmul dword ptr [ebx+4]
        fxch st(2)
        fld st(0)
        fmul dword ptr [ecx+8]
        fxch st(5)
        faddp st(3), st(0)
        fmul dword ptr [ebx+8]
        fxch st(1)
        faddp st(3), st(0)
        fxch st(3)
        faddp st(2), st(0)

    compareDistances:
        faddp st(2), st(0)
        fcomp dword ptr [edx]cplane_t.dist
        xor ecx, ecx
        fnstsw ax
        fcomp dword ptr [edx]cplane_t.dist
        and ah, BOX_ON_PLANE_SIDE_FRONT
        xor ah, BOX_ON_PLANE_SIDE_FRONT
        add cl, ah
        fnstsw ax
        and ah, BOX_ON_PLANE_SIDE_FRONT
        add ah, ah
        add cl, ah
        pop ebx
        mov eax, ecx
        ret

    invalidSignbits:
        int 3
    }
    Com_Error(ERR_DROP, "\x15" "BoxOnPlaneSide: invalid signbits for plane");
    __asm { int 3 }
}
