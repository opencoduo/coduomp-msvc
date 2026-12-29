// Source: uo_cgame_mp_x86.dll 0x30048460..0x300489f6
//
// CG_DrawTracer - submit the moving tracer as a camera-facing ribbon
// (the Q3 CG_Tracer side vector) plus a camera-facing square centred halfway
// along it. Original ABI: tail in EDI, head and width on the stack.

#include "client/cgame/client_recovered.h"

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

void CG_DrawTracer(const vec3_t tail, const vec3_t head, float width)
{
    vec3_t forward;
    vec3_t right;
    vec3_t midpoint;
    float line0;
    float line1;
    polyVert_t verts[4];

    VectorSubtract(head, tail, forward);

    line0 = DotProduct(cg.refdef.viewaxis[1], forward);
    line1 = DotProduct(cg.refdef.viewaxis[2], forward);

    VectorScale(cg.refdef.viewaxis[1], line1, right);
    VectorMA(right, -line0, cg.refdef.viewaxis[2], right);
    VectorNormalize(right);

    if (cg_night.integer)
        width *= cg_tracerNightScale.value;

    VectorMA(head, width, right, verts[0].xyz);
    verts[0].st[0] = 1;
    verts[0].st[1] = 1;
    verts[0].lightmapCoords[0] = 1;
    verts[0].lightmapCoords[1] = 1;
    verts[0].modulate[0] = 255;
    verts[0].modulate[1] = 255;
    verts[0].modulate[2] = 255;
    verts[0].modulate[3] = 255;

    VectorMA(head, -width, right, verts[1].xyz);
    verts[1].st[0] = 1;
    verts[1].st[1] = 0;
    verts[1].lightmapCoords[0] = 1;
    verts[1].lightmapCoords[1] = 0;
    verts[1].modulate[0] = 255;
    verts[1].modulate[1] = 255;
    verts[1].modulate[2] = 255;
    verts[1].modulate[3] = 255;

    VectorMA(tail, -width, right, verts[2].xyz);
    verts[2].st[0] = 0;
    verts[2].st[1] = 0;
    verts[2].lightmapCoords[0] = 0;
    verts[2].lightmapCoords[1] = 0;
    verts[2].modulate[0] = 255;
    verts[2].modulate[1] = 255;
    verts[2].modulate[2] = 255;
    verts[2].modulate[3] = 255;

    VectorMA(tail, width, right, verts[3].xyz);
    verts[3].st[0] = 0;
    verts[3].st[1] = 1;
    verts[3].lightmapCoords[0] = 0;
    verts[3].lightmapCoords[1] = 1;
    verts[3].modulate[0] = 255;
    verts[3].modulate[1] = 255;
    verts[3].modulate[2] = 255;
    verts[3].modulate[3] = 255;

    /* The trap wrapper (inlined, same code) puts this function and
     * CG_Tracer in retail's LTCG compile pass (CG_Tracer's literals). */
    trap_R_AddPolyToScene(cgs.media.tracerShader, 4, verts);

    VectorMA(tail, 0.5f, forward, midpoint);

    VectorMA(midpoint, width, cg.refdef.viewaxis[1], verts[0].xyz);
    VectorMA(verts[0].xyz, width, cg.refdef.viewaxis[2], verts[0].xyz);
    verts[0].st[0] = 1;
    verts[0].st[1] = 1;
    verts[0].lightmapCoords[0] = 1;
    verts[0].lightmapCoords[1] = 1;
    verts[0].modulate[0] = 255;
    verts[0].modulate[1] = 255;
    verts[0].modulate[2] = 255;
    verts[0].modulate[3] = 255;

    VectorMA(midpoint, -width, cg.refdef.viewaxis[1], verts[1].xyz);
    VectorMA(verts[1].xyz, width, cg.refdef.viewaxis[2], verts[1].xyz);
    verts[1].st[0] = 1;
    verts[1].st[1] = 0;
    verts[1].lightmapCoords[0] = 1;
    verts[1].lightmapCoords[1] = 0;
    verts[1].modulate[0] = 255;
    verts[1].modulate[1] = 255;
    verts[1].modulate[2] = 255;
    verts[1].modulate[3] = 255;

    VectorMA(midpoint, -width, cg.refdef.viewaxis[1], verts[2].xyz);
    VectorMA(verts[2].xyz, -width, cg.refdef.viewaxis[2], verts[2].xyz);
    verts[2].st[0] = 0;
    verts[2].st[1] = 0;
    verts[2].lightmapCoords[0] = 0;
    verts[2].lightmapCoords[1] = 0;
    verts[2].modulate[0] = 255;
    verts[2].modulate[1] = 255;
    verts[2].modulate[2] = 255;
    verts[2].modulate[3] = 255;

    VectorMA(midpoint, width, cg.refdef.viewaxis[1], verts[3].xyz);
    VectorMA(verts[3].xyz, -width, cg.refdef.viewaxis[2], verts[3].xyz);
    verts[3].st[0] = 0;
    verts[3].st[1] = 1;
    verts[3].lightmapCoords[0] = 0;
    verts[3].lightmapCoords[1] = 1;
    verts[3].modulate[0] = 255;
    verts[3].modulate[1] = 255;
    verts[3].modulate[2] = 255;
    verts[3].modulate[3] = 255;

    trap_R_AddPolyToScene(cgs.media.tracerShader, 4, verts);
}
