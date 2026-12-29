// Source: uo_cgame_mp_x86.dll 0x30020020..0x30020189
//
// CG_DObjGetBoneBoundsWireframe — the 24 box-edge endpoints of a DObj bone's
// collision bounds in bone space. LTCG passes self in ECX and tagName in EAX;
// out is the stack argument. Resolves the bone (trap 0xb2; a negative index
// fails), fills an _alloca'd per-bone collision-pointer table (traps 0xb1, 0xb4),
// fetches the bone matrices (trap 0xa0), then for each endpoint picks mins/maxs
// per axis from cg_boxCornerSelectors (0x30071918) and transforms the corner by
// the bone matrix. Retail has no bound or NULL checks; the loop walks twelve
// edges of two endpoints.

#include <malloc.h>
#include "../client_recovered.h"
#include "../globals.h"


/* 0x3001ffd0 (functions/recovered_math_transform_leaves.c); LTCG inlines it. */
/* Source: uo_cgame_mp_x86.dll 0x30071918..0x30071a38 (.rdata); consumed by
 * CG_DObjGetBoneBoundsWireframe (0x30020020), whose loop does
 *   30020092   ba 18 19 07 30   MOV EDX,0x30071918   (table base)
 *   300200a0   8b 3a            MOV EDI,[EDX]         (selector D)
 *   300200a2   8d 3c 7f         LEA EDI,[EDI+EDI*2]   (D*3)
 *   300200a5   d9 04 be         FLD [ESI+EDI*4]       (src[D*3] = mins/maxs.x)
 * reading three dwords per box endpoint. These are the 24 endpoints of the 12
 * box edges (companion to cg_debugBoxEdges), each { selX, selY, selZ } with each
 * selector 0 (mins) or 1 (maxs). Values verified byte-for-byte from the .rdata
 * dump. Supersedes the mislabeled single-dword scalar g_const_u32_*_30071918. */
const uint32_t cg_boxCornerSelectors[24][3] = {
    { 0, 0, 0 }, { 1, 0, 0 },  /* edge 0: mins.x .. maxs.x  (y=min, z=min) */
    { 0, 0, 0 }, { 0, 1, 0 },  /* edge 1: mins.y .. maxs.y  (x=min, z=min) */
    { 1, 1, 0 }, { 1, 0, 0 },  /* edge 2 */
    { 1, 1, 0 }, { 0, 1, 0 },  /* edge 3 */
    { 0, 0, 1 }, { 1, 0, 1 },  /* edge 4 */
    { 0, 0, 1 }, { 0, 1, 1 },  /* edge 5 */
    { 1, 1, 1 }, { 1, 0, 1 },  /* edge 6 */
    { 1, 1, 1 }, { 0, 1, 1 },  /* edge 7 */
    { 0, 0, 0 }, { 0, 0, 1 },  /* edge 8: mins.z .. maxs.z  (x=min, y=min) */
    { 1, 0, 0 }, { 1, 0, 1 },  /* edge 9 */
    { 0, 1, 0 }, { 0, 1, 1 },  /* edge 10 */
    { 1, 1, 0 }, { 1, 1, 1 },  /* edge 11 */
};
void TransformPoint(const vec3_t in, const DObjSkelMat *m, vec3_t out);

qboolean CG_DObjGetBoneBoundsWireframe(DObj *self, const char *tagName, vec3_t out[24])
{
    int boneIndex;
    XModelPartColl **partColl;
    const XModelPartColl *coll;
    const DObjSkelMat *mat;
    int i, j;
    const uint32_t *sel;
    vec3_t *point;
    vec3_t corner;

    boneIndex = trap_DObjGetBoneIndex(self, tagName);
    if (boneIndex < 0)
        return qfalse;

    partColl = (XModelPartColl **)_alloca(trap_DObjNumBones(self) * sizeof(partColl[0]));
    trap_DObjBuildPartCollisionTable(self, partColl);
    mat = (const DObjSkelMat *)trap_DObjGetMatrixArray(self) + boneIndex;
    coll = partColl[boneIndex];

    /* Twelve box edges, two endpoints each. */
    point = out;
    sel = cg_boxCornerSelectors[0];
    for (i = 0; i < 12; i++) {
        for (j = 0; j < 2; j++) {
            corner[0] = (&coll->mins)[sel[0]][0];
            corner[1] = (&coll->mins)[sel[1]][1];
            corner[2] = (&coll->mins)[sel[2]][2];
            TransformPoint(corner, mat, *point);
            point++;
            sel += 3;
        }
    }

    return qtrue;
}
