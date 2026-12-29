// Source: uo_cgame_mp_x86.dll 0x3001d970..0x3001d9f0
//
// CG_DebugBox — draw the 12 edges of the axis-aligned box [mins, maxs] as debug
// lines in `color`. Same-module PPC bank (cgame_mp.dll) lists CG_DebugBox; the
// mechanical name guess "YawToAxis" is REJECTED (it is a size match only, takes
// (float yaw, float *axis), and does not build box corners or draw lines).
//
// Register-arg ABI (this i386 build): mins in EAX (moved to ESI), maxs in EDX,
// color in EBX, param in EDI. EBX and EDI are never written by this function;
// they arrive from the caller (e.g. 0x30006e94 sets EBX=&{0,0.5,0.5,1} and
// EDI=[0x30452e4c]) and are forwarded unchanged to every trap call. Modeled here
// as ordinary parameters. Callee saves/restores ESI (push esi / pop esi); the
// caller-side push of EDI/EBX at each call site is argument passing, not a save.
//
// Two-phase body:
//  1) corner build (EAX = 0..7): for each of the 8 box corners, select each of
//     the 3 float components from maxs if the matching low bit of the index is
//     set, else from mins:  X<-bit0, Y<-bit1, Z<-bit2. FLD/FSTP copy one float
//     (32-bit) at a time — no arithmetic, just component selection.
//  2) edge draw (ESI = 0,8,...,0x58; 12 iterations): read the corner-index pair
//     for edge i from cg_debugBoxEdges[i] and call the debug-line trap with the
//     two selected corners, forwarding color and param. Six syscall args are
//     pushed and cleaned by ADD ESP,0x18: (id, &corner[a], &corner[b], color,
//     param, 0).

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/* Source: uo_cgame_mp_x86.dll 0x300718b8..0x30071918 (.rdata); consumed by
 * CG_DebugBox (0x3001d970), which indexes it with ESI = 0,8,...,0x58.
 *   3001d9b5   8b 86 bc 18 07 30   MOV EAX,dword ptr [ESI + 0x300718bc]  (edge[i][1])
 *   3001d9c4   8b 86 b8 18 07 30   MOV EAX,dword ptr [ESI + 0x300718b8]  (edge[i][0])
 * These are the 12 edges of an axis-aligned box: each record is a pair of
 * corner indices (0..7) into the 8-corner array. Values verified byte-for-byte
 * from the .rdata dump. Supersedes the two mislabeled mechanical scalars. */
const uint32_t cg_debugBoxEdges[12][2] = {
    { 0, 1 }, { 0, 2 }, { 0, 4 }, { 1, 3 },
    { 1, 5 }, { 2, 3 }, { 2, 6 }, { 3, 7 },
    { 4, 5 }, { 4, 6 }, { 5, 7 }, { 6, 7 },
};
void CG_DebugBox(const vec3_t mins, const vec3_t maxs, const float color[4], int param)
{
    vec3_t v[8];
    int i;
    int j;

    /* Corner i takes maxs on axis j when bit j of i is set. Retail keeps the
     * outer loop and unrolls only the three axes (TEST AL,1/2/4). */
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 3; j++) {
            v[i][j] = (i & (1 << j)) ? maxs[j] : mins[j];
        }
    }

    /* The sizeof bound makes the edge loop compare unsigned (CMP ESI,0x60; JB). */
    for (i = 0; i < sizeof(cg_debugBoxEdges) / sizeof(cg_debugBoxEdges[0]); i++) {
        trap_AddDebugLine(v[cg_debugBoxEdges[i][0]], v[cg_debugBoxEdges[i][1]], color, param, 0);
    }
}
