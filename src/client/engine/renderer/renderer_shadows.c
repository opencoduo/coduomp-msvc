#include "reference_static_assert.h"
#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"
#include "renderer_cvars.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    R_MAX_SHADOW_VERTICES = R_MAX_TESS_VERTICES / 2,
    R_MAX_SHADOW_EDGES_PER_VERTEX = 32,
    R_MAX_SHADOW_TRIANGLES = R_MAX_TESS_INDEXES / 3
};

typedef struct renderer_shadow_edge_s {
    int32_t secondVertex;
    qboolean facing;
} renderer_shadow_edge_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shadows, __LINE__, __alignof(renderer_shadow_edge_t) == 4,
               "i386 shadow-edge alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shadows, __LINE__, offsetof(renderer_shadow_edge_t, secondVertex) == 0x00,
               "i386 shadow-edge second vertex moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shadows, __LINE__, offsetof(renderer_shadow_edge_t, facing) == 0x04,
               "i386 shadow-edge facing flag moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shadows, __LINE__, sizeof(renderer_shadow_edge_t) == 0x08,
               "i386 shadow-edge size changed");

/* Quake 3 tr_shadows.c file statics (region 1: triangle-facing flags at 0x027937d8, the 65,536-by-32 edge
 * table at 0x028137d8, per-vertex edge counts at 0x038137d8; the Quake 3 names give retail's key order). Only the first half of the tessellation vertices may be used by a shadow volume because
 * its extruded copy occupies the second half. */
static renderer_shadow_edge_t edgeDefs[R_MAX_TESS_VERTICES][R_MAX_SHADOW_EDGES_PER_VERTEX];
static int32_t numEdgeDefs[R_MAX_TESS_VERTICES];
static qboolean facing[R_MAX_SHADOW_TRIANGLES];

/* Source: CoDUOMP.exe 0x004e7e10..0x004e7e45.
 * Name: exact same-module Mac symbol R_AddEdgeDef. The Windows LTCG body of
 * RB_ShadowTessEnd at 0x004e83df..0x004e8471 additionally contains three
 * inlined copies of this append operation. */
void R_AddEdgeDef(int32_t firstVertex, int32_t secondVertex,
                  qboolean facing)
{
    if (numEdgeDefs[firstVertex] == R_MAX_SHADOW_EDGES_PER_VERTEX)
        return;

    edgeDefs[firstVertex][numEdgeDefs[firstVertex]]
        .secondVertex = secondVertex;
    edgeDefs[firstVertex][numEdgeDefs[firstVertex]]
        .facing = facing;
    numEdgeDefs[firstVertex]++;
}

/* Source: CoDUOMP.exe 0x004e7e50..0x004e81d1.
 * Name and source-level immediate-mode calls: exact same-module Mac symbol
 * R_RenderShadowEdges. The Windows LTCG body inlines the four vertex helpers,
 * RB_glEnd, and RB_EndImmediateMode. */
void R_RenderShadowEdges(void)
{
    int32_t i;
    int32_t c, c2;
    int32_t j, k;
    int32_t i2;
    int32_t hit[2];

    RB_BeginImmediateMode();

    /* An edge is not a silhouette edge if its face does not face the light
     * or if a reverse paired edge also faces the light. */
    for (i = 0; i < tess.vertexCount; i++) {
        c = numEdgeDefs[i];
        for (j = 0; j < c; j++) {
            if (!edgeDefs[i][j].facing)
                continue;

            hit[0] = 0;
            hit[1] = 0;

            i2 = edgeDefs[i][j].secondVertex;
            c2 = numEdgeDefs[i2];
            for (k = 0; k < c2; k++) {
                if (edgeDefs[i2][k].secondVertex == i)
                    hit[edgeDefs[i2][k].facing]++;
            }

            /* Not shared with another front-facing triangle: a silhouette
             * edge. */
            if (hit[1] == 0) {
                RB_glBegin(GL_TRIANGLE_STRIP);
                RB_glVertex3fv(&tess.xyz[i * tess.vertexComponentCount]);
                RB_glVertex3fv(&tess.xyz[(i + tess.vertexCount) * tess.vertexComponentCount]);
                RB_glVertex3fv(&tess.xyz[i2 * tess.vertexComponentCount]);
                RB_glVertex3fv(&tess.xyz[(i2 + tess.vertexCount) * tess.vertexComponentCount]);
                RB_glEnd();
            }
        }
    }

    RB_EndImmediateMode();
}

/* Source: CoDUOMP.exe 0x004e81e0..0x004e85a5.
 * Name: exact same-module Mac symbol RB_ShadowTessEnd. The Windows build
 * inlines R_AddEdgeDef, GL_Bind, GL_State, GL_Cull, CrossProduct (whose /Op
 * unit stores the difference vectors, normal and dot product), and both calls
 * to R_RenderShadowEdges; the maintained source restores those boundaries. */
void RB_ShadowTessEnd(void)
{
    int32_t i;
    int32_t numTris;
    vec3_t lightDir;
    float *src;
    float *dst;

    if (tess.vertexCount >= R_MAX_SHADOW_VERTICES)
        return;
    if (glConfig.stencilBits < 4)
        return;

    lightDir[0] = backEnd.currentEntity->lightDir[0];
    lightDir[1] = backEnd.currentEntity->lightDir[1];
    lightDir[2] = backEnd.currentEntity->lightDir[2];

    /* project vertexes away from light direction */
    src = tess.xyz;
    dst = &tess.xyz[tess.vertexComponentCount * tess.vertexCount];
    for (i = 0; i < tess.vertexCount; i++) {
        dst[0] = src[0] - lightDir[0] * 512.0f;
        dst[1] = src[1] - lightDir[1] * 512.0f;
        dst[2] = src[2] - lightDir[2] * 512.0f;
        src += tess.vertexComponentCount;
        dst += tess.vertexComponentCount;
    }

    /* decide which triangles face the light */
    memset(numEdgeDefs, 0, 4 * tess.vertexCount);

    numTris = tess.indexCount / 3;
    for (i = 0; i < numTris; i++) {
        int32_t i1, i2, i3;
        vec3_t d1, d2, normal;
        float *v1, *v2, *v3;
        float d;

        i1 = tess.indexes[i * 3 + 0];
        i2 = tess.indexes[i * 3 + 1];
        i3 = tess.indexes[i * 3 + 2];

        v1 = &tess.xyz[i1 * tess.vertexComponentCount];
        v2 = &tess.xyz[i2 * tess.vertexComponentCount];
        v3 = &tess.xyz[i3 * tess.vertexComponentCount];

        d1[0] = v2[0] - v1[0];
        d1[1] = v2[1] - v1[1];
        d1[2] = v2[2] - v1[2];
        d2[0] = v3[0] - v1[0];
        d2[1] = v3[1] - v1[1];
        d2[2] = v3[2] - v1[2];
        CrossProduct(d1, d2, normal);

        d = normal[2] * lightDir[2] + normal[1] * lightDir[1] + normal[0] * lightDir[0];
        if (d > 0.0f)
            facing[i] = qtrue;
        else
            facing[i] = qfalse;

        /* create the edges */
        R_AddEdgeDef(i1, i2, facing[i]);
        R_AddEdgeDef(i2, i3, facing[i]);
        R_AddEdgeDef(i3, i1, facing[i]);
    }

    GL_Bind(tr.whiteImage);
    /* 0x004e8496 MOV EAX,0x12 = GLS_SRCBLEND_ONE(0x02) | GLS_DSTBLEND_ZERO(0x10),
     * i.e. blend func (GL_ONE, GL_ZERO). A prior pass used GLS_DSTBLEND_ONE (0x20 ->
     * 0x22), an additive dest factor that over-brightens the shadow fill. */
    GL_State(GLS_SRCBLEND_ONE | GLS_DSTBLEND_ZERO);
    qglColor3f(0.20000000298023224f,
               0.20000000298023224f,
               0.20000000298023224f);
    qglColorMask(qfalse, qfalse, qfalse, qfalse);
    qglEnable(GL_STENCIL_TEST);
    qglStencilFunc(GL_ALWAYS, 1, UINT8_MAX);

    GL_Cull(CT_BACK_SIDED);
    qglStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
    R_RenderShadowEdges();

    GL_Cull(CT_FRONT_SIDED);
    qglStencilOp(GL_KEEP, GL_KEEP, GL_DECR);
    R_RenderShadowEdges();

    qglColorMask(qtrue, qtrue, qtrue, qtrue);
}

/* Source: CoDUOMP.exe 0x004e85b0..0x004e8702.
 * Name: exact same-module Mac symbol RB_ShadowFinish. The Windows LTCG body
 * inlines GL_Cull, GL_Bind, GL_State, the immediate vertex calls, RB_glEnd,
 * and RB_EndImmediateMode. */
void RB_ShadowFinish(void)
{
    if (r_shadows->integer != 2 || glConfig.stencilBits < 4)
        return;

    qglEnable(GL_STENCIL_TEST);
    qglStencilFunc(GL_NOTEQUAL, 0, UINT8_MAX);
    qglDisable(GL_CLIP_PLANE0);
    GL_Cull(CT_TWO_SIDED);
    GL_Bind(tr.whiteImage);
    qglLoadIdentity();

    RB_BeginImmediateMode();
    RB_glColor3f(0.60000002384185791f,
                 0.60000002384185791f,
                 0.60000002384185791f);
    GL_State(GLS_DEPTHMASK_TRUE |
             GLS_SRCBLEND_DST_COLOR |
             GLS_DSTBLEND_ZERO);
    RB_glBegin(GL_QUADS);
    RB_glVertex3f(-100.0f, 100.0f, -10.0f);
    RB_glVertex3f(100.0f, 100.0f, -10.0f);
    RB_glVertex3f(100.0f, -100.0f, -10.0f);
    RB_glVertex3f(-100.0f, -100.0f, -10.0f);
    RB_glEnd();

    qglDisable(GL_STENCIL_TEST);
    RB_EndImmediateMode();
}

/* Source: CoDUOMP.exe 0x004e8710..0x004e8842.
 * Name: exact same-module Mac symbol RB_ProjectionShadowDeform. The three
 * orientation-axis Z components form world-up in the entity's local frame;
 * every tessellation vertex is projected along the adjusted entity light
 * direction onto the entity's world-Z shadow plane. */
void RB_ProjectionShadowDeform(void)
{
    float *xyz;
    int32_t i;
    float h;
    vec3_t ground;
    vec3_t light;
    float groundDist;
    float d;
    vec3_t lightDir;

    /* Quake III shape: the scalarized lightDir keeps X/Y in x87 and Z in
     * its float home (0x004e8710..0x004e87eb). */
    xyz = tess.xyz;

    ground[0] = backEnd.orientation.axis[0][2];
    ground[1] = backEnd.orientation.axis[1][2];
    ground[2] = backEnd.orientation.axis[2][2];

    groundDist = backEnd.orientation.origin[2] -
                 backEnd.currentEntity->e.shadowPlane;

    lightDir[0] = backEnd.currentEntity->lightDir[0];
    lightDir[1] = backEnd.currentEntity->lightDir[1];
    lightDir[2] = backEnd.currentEntity->lightDir[2];
    d = lightDir[0] * ground[0] + lightDir[1] * ground[1] + lightDir[2] * ground[2];
    /* don't let the shadows get too long or go negative */
    if (d < 0.5f) {
        lightDir[0] = lightDir[0] + (0.5f - d) * ground[0];
        lightDir[1] = lightDir[1] + (0.5f - d) * ground[1];
        lightDir[2] = lightDir[2] + (0.5f - d) * ground[2];
        d = lightDir[0] * ground[0] + lightDir[1] * ground[1] + lightDir[2] * ground[2];
    }
    d = 1.0f / d;

    light[0] = lightDir[0] * d;
    light[1] = lightDir[1] * d;
    light[2] = lightDir[2] * d;

    for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount) {
        /* The grouped y+z pair gives retail's z, y, x order (0x004e87f1). */
        h = xyz[0] * ground[0] + (xyz[1] * ground[1] + xyz[2] * ground[2]) + groundDist;

        xyz[0] -= light[0] * h;
        xyz[1] -= light[1] * h;
        xyz[2] -= light[2] * h;
    }
}
