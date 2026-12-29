#ifndef BACKEND_ENTITY_SURFACES_C_DECLS
#define BACKEND_ENTITY_SURFACES_C_DECLS
#include "backend.h"

#include "../math/vector_math.h"
#include "math/vector_macros.h"

#include <math.h>
#include <string.h>

#define RB_SPRITE_RADIANS_PER_DEGREE \
    0.01745329238474369f /* 0x3c8efa35 */
#define RB_AXIS_LENGTH        16.0f
#define RB_AXIS_LINE_WIDTH     3.0f
#define RB_DEFAULT_LINE_WIDTH  1.0f
#define RB_RAIL_TEXTURE_SCALE  0.00390625f /* 0x3b800000, 1 / 256 */
#define RB_RAIL_DISC_RADIUS_SCALE 0.25f
#define RB_RAIL_DISC_START_ANGLE_DEGREES 45
#define RB_RAIL_DISC_ANGLE_STEP_DEGREES 90
#define RB_RAIL_DISC_POINT_COUNT 4
#define RB_PI_F 3.1415927410125732f /* 0x40490fdb */
#define RB_INV_180_F \
    0.0055555556900799274f /* 0x3bb60b61, 1 / 180 */
#define RB_LIGHTNING_CORE_WIDTH 8.0f
#define RB_LIGHTNING_PLANE_COUNT 4
#define RB_LIGHTNING_ROTATION_DEGREES 45.0f
#define RB_CYLINDER_MIN_SIDE_COUNT 8
#define RB_CYLINDER_MAX_SIDE_COUNT 32
#define RB_CYLINDER_INV_90 \
    0.011111111380159855f /* 0x3c360b61, 1 / 90 */
#define RB_CYLINDER_INV_1024 0.0009765625f /* 0x3a800000, 1 / 1024 */
#define RB_CYLINDER_TWO_PI \
    6.2831854820251465f /* 0x40c90fdb, 2 * pi as float */
#define RB_BEAM_SEGMENT_COUNT 6
#define RB_BEAM_RADIUS 4.0f
#define RB_BEAM_DEGREES_PER_SEGMENT 60.0f
#endif /* BACKEND_ENTITY_SURFACES_C_DECLS */

#if !defined(BACKEND_ENTITY_SURFACES_C_PIECE) || BACKEND_ENTITY_SURFACES_C_PIECE == 1
/* Source: CoDUOMP.exe 0x004f1400..0x004f1483.
 *
 * Name: exact same-module Mac symbol RB_SurfaceSplash. Renderer-entity type 5
 * selects this body in RB_SurfaceEntity. MSVC inlines the separately emitted
 * RB_AddQuadStamp wrapper here and calls RB_AddQuadStampExt directly.
 *
 * The initial negation and optional mirror negation are kept as two operations
 * because they also preserve the original signed-zero result for a zero-radius
 * entity. */
void RB_SurfaceSplash(void)
{
    vec3_t left, up;
    float radius;

    /* Retail 0x004f1408 keeps the radius on the x87 stack for both the
     * negated left and the plain up component; the Q3 VectorSet comma
     * expressions give retail's store order (up[1] before up[0]). */
    radius = backEnd.currentEntity->e.radius;

    VectorSet(left, -radius, 0.0f, 0.0f);
    VectorSet(up, 0.0f, radius, 0.0f);

    /* Retail 0x004f1441 negates left[0] and stores zero to left[1] and
     * left[2] again: Q3's VectorSubtract(vec3_origin, left, left). */
    if (backEnd.viewParms.isMirror != qfalse) {
        left[0] = vec3_origin[0] - left[0];
        left[1] = vec3_origin[1] - left[1];
        left[2] = vec3_origin[2] - left[2];
    }

    RB_AddQuadStampExt(backEnd.currentEntity->e.origin, left, up, backEnd.currentEntity->e.shaderRGBA, 0.0f, 0.0f, 1.0f, 1.0f);
}

/* Source: CoDUOMP.exe 0x004f1490..0x004f1661.
 * Name: exact same-module Mac symbol RB_SurfaceSprite. Renderer-entity type 4
 * selects this body. A zero rotation keeps the camera right/up basis; a
 * nonzero rotation applies the entity's authored clockwise screen rotation.
 * MSVC again inlines RB_AddQuadStamp. */
void RB_SurfaceSprite(void)
{
    vec3_t left, up;
    float radius;
    float radius2;

    /* Retail 0x004f14a5 copies both radii into frame locals first. */
    radius = backEnd.currentEntity->e.radius;
    radius2 = backEnd.currentEntity->e.radius2;

    if (backEnd.currentEntity->e.rotation == 0) {
        left[0] = backEnd.viewParms.orientation.axis[1][0] * radius;
        left[1] = backEnd.viewParms.orientation.axis[1][1] * radius;
        left[2] = backEnd.viewParms.orientation.axis[1][2] * radius;
        up[0] = backEnd.viewParms.orientation.axis[2][0] * radius2;
        up[1] = backEnd.viewParms.orientation.axis[2][1] * radius2;
        up[2] = backEnd.viewParms.orientation.axis[2][2] * radius2;
    } else {
        float s, c;
        float ang;

        /* Retail 0x004f152f inlines BG_SinCos's FSINCOS block. */
        ang = backEnd.currentEntity->e.rotation * RB_SPRITE_RADIANS_PER_DEGREE;
        BG_SinCos(ang, &s, &c);

        /* Q3 VectorScale(axis[1], c * radius, left) and
         * VectorMA(left, -s * radius, axis[2], left). */
        left[0] = backEnd.viewParms.orientation.axis[1][0] * (c * radius);
        left[1] = backEnd.viewParms.orientation.axis[1][1] * (c * radius);
        left[2] = backEnd.viewParms.orientation.axis[1][2] * (c * radius);
        left[0] = left[0] + backEnd.viewParms.orientation.axis[2][0] * (-s * radius);
        left[1] = left[1] + backEnd.viewParms.orientation.axis[2][1] * (-s * radius);
        left[2] = left[2] + backEnd.viewParms.orientation.axis[2][2] * (-s * radius);

        /* VectorScale(axis[2], c * radius2, up) and
         * VectorMA(up, s * radius2, axis[1], up). */
        up[0] = backEnd.viewParms.orientation.axis[2][0] * (c * radius2);
        up[1] = backEnd.viewParms.orientation.axis[2][1] * (c * radius2);
        up[2] = backEnd.viewParms.orientation.axis[2][2] * (c * radius2);
        up[0] = up[0] + backEnd.viewParms.orientation.axis[1][0] * (s * radius2);
        up[1] = up[1] + backEnd.viewParms.orientation.axis[1][1] * (s * radius2);
        up[2] = up[2] + backEnd.viewParms.orientation.axis[1][2] * (s * radius2);
    }

    /* Q3 VectorSubtract(vec3_origin, left, left). */
    if (backEnd.viewParms.isMirror) {
        left[0] = vec3_origin[0] - left[0];
        left[1] = vec3_origin[1] - left[1];
        left[2] = vec3_origin[2] - left[2];
    }

    RB_AddQuadStampExt(backEnd.currentEntity->e.origin, left, up, backEnd.currentEntity->e.shaderRGBA,
                       0.0f, 0.0f, 1.0f, 1.0f);
}

/* Source: CoDUOMP.exe 0x004f1670..0x004f184f.
 * Name: exact same-module Mac symbol RB_SurfaceOrientedQuad. Renderer-entity
 * type 12 selects this body. Its forward axis supplies an orthogonal local
 * right/up basis; the remaining rotation, scale, mirror, and stamp operations
 * match RB_SurfaceSprite. */
void RB_SurfaceOrientedQuad(void)
{
    vec3_t left, up;
    float radius;
    float radius2;

    radius = backEnd.currentEntity->e.radius;
    radius2 = backEnd.currentEntity->e.radius2;
    MakeNormalVectors(backEnd.currentEntity->e.axis[0], left, up);

    if (backEnd.currentEntity->e.rotation == 0) {
        left[0] = left[0] * radius;
        left[1] = left[1] * radius;
        left[2] = left[2] * radius;
        up[0] = up[0] * radius2;
        up[1] = up[1] * radius2;
        up[2] = up[2] * radius2;
    } else {
        vec3_t tempLeft, tempUp;
        float s, c;
        float ang;

        ang = backEnd.currentEntity->e.rotation * RB_SPRITE_RADIANS_PER_DEGREE;
        BG_SinCos(ang, &s, &c);

        /* rotate the generated basis about the quad normal */
        tempLeft[0] = left[0] * (c * radius);
        tempLeft[1] = left[1] * (c * radius);
        tempLeft[2] = left[2] * (c * radius);
        tempLeft[0] = tempLeft[0] + up[0] * (-s * radius);
        tempLeft[1] = tempLeft[1] + up[1] * (-s * radius);
        tempLeft[2] = tempLeft[2] + up[2] * (-s * radius);

        tempUp[0] = up[0] * (c * radius2);
        tempUp[1] = up[1] * (c * radius2);
        tempUp[2] = up[2] * (c * radius2);
        up[0] = tempUp[0] + left[0] * (s * radius2);
        up[1] = tempUp[1] + left[1] * (s * radius2);
        up[2] = tempUp[2] + left[2] * (s * radius2);

        left[0] = tempLeft[0];
        left[1] = tempLeft[1];
        left[2] = tempLeft[2];
    }

    if (backEnd.viewParms.isMirror) {
        left[0] = -left[0];
        left[1] = -left[1];
        left[2] = -left[2];
    }

    RB_AddQuadStampExt(backEnd.currentEntity->e.origin, left, up, backEnd.currentEntity->e.shaderRGBA,
                       0.0f, 0.0f, 1.0f, 1.0f);
}

/* Source: CoDUOMP.exe 0x004f1850..0x004f1aa2.
 * and
 * rb_surfaceTable[2] at 0x005ce978.
 * Name and source-level RB_CheckOverflow call: exact same-module Mac symbol
 * RB_SurfacePolychain. The source vertex is the public 32-byte polyVert_t:
 * XYZ, base ST, lightmap ST, then four packed color bytes. */
void RB_SurfacePolychain(renderer_surface_t *surfaceData)
{
    srfPoly_t *p = (srfPoly_t *)surfaceData;
    int i, j;
    float *xyz;
    float *st;
    float *lightmapSt;
    uint32_t *color;
    const renderer_light_t *light;
    float radiusSquared;
    float d0, d1, d2;

    RB_CHECKOVERFLOW(p->numVerts, 3 * (p->numVerts - 2));

    /* fan triangles into the tess array; the reads of tess.vertexCount
     * follow the RB_CheckOverflow flush (0x004f188f) */
    xyz = &tess.xyz[tess.vertexComponentCount * tess.vertexCount];
    st = tess.texCoords[R_TESS_BASE_TEXCOORD_SET][tess.vertexCount];
    lightmapSt = tess.texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET][tess.vertexCount];
    color = &tess.vertexColors[tess.vertexCount];
    for (i = 0; i < p->numVerts; xyz += tess.vertexComponentCount, st += 2, lightmapSt += 2, color++, i++) {
        xyz[0] = p->verts[i].xyz[0];
        xyz[1] = p->verts[i].xyz[1];
        xyz[2] = p->verts[i].xyz[2];
        st[0] = p->verts[i].st[0];
        st[1] = p->verts[i].st[1];
        lightmapSt[0] = p->verts[i].lightmapCoords[0];
        lightmapSt[1] = p->verts[i].lightmapCoords[1];
        *color = *(const uint32_t *)p->verts[i].modulate;
    }

    if (tr.refdef.num_dlights && (tess.shader->lightingFlags & SHADER_LIGHTING_PER_ENTITY)) {
        for (i = 0; i < tr.refdef.num_dlights; i++) {
            if (tess.dlightBits & (1 << i))
                continue;

            light = &tr.refdef.dlights[i];
            radiusSquared = light->radius * light->radius;
            for (j = 0; j < p->numVerts; j++) {
                d0 = p->verts[j].xyz[0] - light->transformedPosition[0];
                d1 = p->verts[j].xyz[1] - light->transformedPosition[1];
                d2 = p->verts[j].xyz[2] - light->transformedPosition[2];
                if ((d2 * d2 + d1 * d1) + d0 * d0 < radiusSquared) {
                    tess.dlightBits |= 1 << i;
                    break;
                }
            }
        }
    }

    /* generate fan indexes into the tess array */
    for (i = 0; i < p->numVerts - 2; i++) {
        tess.indexes[tess.indexCount + 0] = tess.vertexCount;
        tess.indexes[tess.indexCount + 1] = tess.vertexCount + i + 1;
        tess.indexes[tess.indexCount + 2] = tess.vertexCount + i + 2;
        tess.indexCount += 3;
    }

    tess.vertexCount += p->numVerts;
}

/* Source: CoDUOMP.exe 0x004f1ab0..0x004f22c6.
 *
 * Name and source-level vector, GL-state, and immediate-mode calls: exact
 * same-module Mac symbol RB_SurfaceBeam. MSVC inlines the immediate-mode
 * color, begin, vertex, end, and cleanup helpers, which accounts for most of
 * the much larger Windows body.
 *
 * Both rings intentionally remain in beam-local coordinates: one is centered
 * at zero and the other at oldorigin-origin. This body itself applies no
 * entity-origin translation. */
void RB_SurfaceBeam(void)
{
    const refEntity_t *e;
    int i;
    vec3_t perpvec;
    vec3_t direction, normalized_direction;
    vec3_t start_points[RB_BEAM_SEGMENT_COUNT], end_points[RB_BEAM_SEGMENT_COUNT];
    vec3_t oldorigin, origin;

    /* Quake III RB_SurfaceBeam: retail 0x004f1ab0 copies both entity origins
     * into locals before forming the two beam directions. */
    e = &backEnd.currentEntity->e;

    oldorigin[0] = e->oldorigin[0];
    oldorigin[1] = e->oldorigin[1];
    oldorigin[2] = e->oldorigin[2];

    origin[0] = e->origin[0];
    origin[1] = e->origin[1];
    origin[2] = e->origin[2];

    normalized_direction[0] = direction[0] = oldorigin[0] - origin[0];
    normalized_direction[1] = direction[1] = oldorigin[1] - origin[1];
    normalized_direction[2] = direction[2] = oldorigin[2] - origin[2];

    if (VectorNormalize(normalized_direction) == 0.0f)
        return;

    PerpendicularVector(perpvec, normalized_direction);

    perpvec[0] *= RB_BEAM_RADIUS;
    perpvec[1] *= RB_BEAM_RADIUS;
    perpvec[2] *= RB_BEAM_RADIUS;

    for (i = 0; i < RB_BEAM_SEGMENT_COUNT; i++) {
        RotatePointAroundVector(start_points[i], normalized_direction, perpvec, (float)i * RB_BEAM_DEGREES_PER_SEGMENT);
        end_points[i][0] = start_points[i][0] + direction[0];
        end_points[i][1] = start_points[i][1] + direction[1];
        end_points[i][2] = start_points[i][2] + direction[2];
    }

    GL_Bind(tr.whiteImage);
    GL_State(GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE);
    RB_BeginImmediateMode();
    RB_glColor3f(1.0f, 0.0f, 0.0f);
    RB_glBegin(GL_TRIANGLE_STRIP);
    for (i = 0; i <= RB_BEAM_SEGMENT_COUNT; i++) {
        RB_glVertex3fv(start_points[i % RB_BEAM_SEGMENT_COUNT]);
        RB_glVertex3fv(end_points[i % RB_BEAM_SEGMENT_COUNT]);
    }
    RB_glEnd();
    RB_EndImmediateMode();
}

/* Source: CoDUOMP.exe 0x004f22d0..0x004f2504.
 * Name and source-level RB_CheckOverflow call: exact same-module Mac symbol
 * DoLine. The side vector is already normalized; radius supplies the signed
 * offset on both sides of the two endpoints. */
static void DoLine(const vec3_t start, const vec3_t end, const vec3_t up, float spanWidth)
{
    float spanWidth2;
    int vbase;
    float *xyz;
    float *st;
    uint32_t *color;
    uint32_t rgba;

    RB_CHECKOVERFLOW(4, 6);

    spanWidth2 = -spanWidth;

    xyz = &tess.xyz[tess.vertexCount * tess.vertexComponentCount];
    st = tess.texCoords[R_TESS_BASE_TEXCOORD_SET][tess.vertexCount];
    color = &tess.vertexColors[tess.vertexCount];
    rgba = *(const uint32_t *)backEnd.currentEntity->e.shaderRGBA;

    xyz[0] = start[0] + spanWidth * up[0];
    xyz[1] = start[1] + spanWidth * up[1];
    xyz[2] = start[2] + spanWidth * up[2];
    xyz += tess.vertexComponentCount;
    *st++ = 0;
    *st++ = 0;
    *color++ = rgba;

    xyz[0] = start[0] + spanWidth2 * up[0];
    xyz[1] = start[1] + spanWidth2 * up[1];
    xyz[2] = start[2] + spanWidth2 * up[2];
    xyz += tess.vertexComponentCount;
    *st++ = 1;
    *st++ = 0;
    *color++ = rgba;

    xyz[0] = end[0] + spanWidth * up[0];
    xyz[1] = end[1] + spanWidth * up[1];
    xyz[2] = end[2] + spanWidth * up[2];
    xyz += tess.vertexComponentCount;
    *st++ = 0;
    *st++ = 1;
    *color++ = rgba;

    xyz[0] = end[0] + spanWidth2 * up[0];
    xyz[1] = end[1] + spanWidth2 * up[1];
    xyz[2] = end[2] + spanWidth2 * up[2];
    *st++ = 1;
    *st = 1;
    *color = rgba;

    vbase = tess.vertexCount;
    tess.indexes[tess.indexCount++] = vbase;
    tess.indexes[tess.indexCount++] = vbase + 1;
    tess.indexes[tess.indexCount++] = vbase + 2;

    tess.indexes[tess.indexCount++] = vbase + 2;
    tess.indexes[tess.indexCount++] = vbase + 1;
    tess.indexes[tess.indexCount++] = vbase + 3;

    tess.vertexCount += 4;
}

/* Source: CoDUOMP.exe 0x004f2510..0x004f2601.
 * Name and source-level CrossProduct, VectorNormalize, and DoLine calls:
 * exact same-module Mac symbol RB_SurfaceLine. */
void RB_SurfaceLine(void)
{
    vec3_t right;
    vec3_t start, end;
    vec3_t v1, v2;
    const refEntity_t *e;

    e = &backEnd.currentEntity->e;

    end[0] = e->oldorigin[0];
    end[1] = e->oldorigin[1];
    end[2] = e->oldorigin[2];
    start[0] = e->origin[0];
    start[1] = e->origin[1];
    start[2] = e->origin[2];

    /* compute side vector */
    v1[0] = start[0] - backEnd.viewParms.orientation.origin[0];
    v1[1] = start[1] - backEnd.viewParms.orientation.origin[1];
    v1[2] = start[2] - backEnd.viewParms.orientation.origin[2];
    v2[0] = end[0] - backEnd.viewParms.orientation.origin[0];
    v2[1] = end[1] - backEnd.viewParms.orientation.origin[1];
    v2[2] = end[2] - backEnd.viewParms.orientation.origin[2];
    CrossProduct(v1, v2, right);
    VectorNormalize(right);

    DoLine(start, end, right, e->radius);
}

/* Source: CoDUOMP.exe 0x004f2610..0x004f2c9a.
 *
 * Name and source-level vector, trigonometric, and overflow calls: exact
 * same-module Mac symbol RB_SurfaceCylinder.
 *
 * The endpoint at entity.origin uses radius2 (+0x64); entity.oldorigin uses
 * radius (+0x7c). Each ring point is (up * c*r + right * s*r) + endpoint.
 * One step local holds 2*pi / segments for the ring and then 1 / segments
 * for the texture S coordinate: MSVC forms the reciprocal once (0x004f275e,
 * stored +0x1c), multiplies it by 2*pi for the ring step (+0x14), and copies
 * the stored reciprocal into the step slot at 0x004f28a9. Index and vertex
 * loops re-read tess.vertexCount; the vertex loop is retail's four-way
 * unrolled cursor loop. */
void RB_SurfaceCylinder(void)
{
    vec3_t lowerPoints[RB_CYLINDER_MAX_SIDE_COUNT + 1];
    vec3_t upperPoints[RB_CYLINDER_MAX_SIDE_COUNT + 1];
    vec3_t vr, vu;
    float detail, length;
    float s, c;
    float step;
    int i, segments;
    uint32_t rgba;
    float *xyz;
    float *st;
    uint32_t *color;
    refEntity_t *e;

    e = &backEnd.currentEntity->e;

    {
        vec3_t midpoint;

        midpoint[0] = e->origin[0] + e->oldorigin[0];
        midpoint[1] = e->origin[1] + e->oldorigin[1];
        midpoint[2] = e->origin[2] + e->oldorigin[2];
        midpoint[0] = midpoint[0] * 0.5f;
        midpoint[1] = midpoint[1] * 0.5f;
        midpoint[2] = midpoint[2] * 0.5f;
        midpoint[0] = midpoint[0] - backEnd.viewParms.orientation.origin[0];
        midpoint[1] = midpoint[1] - backEnd.viewParms.orientation.origin[1];
        midpoint[2] = midpoint[2] - backEnd.viewParms.orientation.origin[2];
        length = VectorNormalize(midpoint);
    }

    length *= (backEnd.viewParms.fovX * RB_CYLINDER_INV_90);
    detail = 1.0f - (length * RB_CYLINDER_INV_1024);
    segments = FastRound(detail * RB_CYLINDER_MAX_SIDE_COUNT);

    if (segments < RB_CYLINDER_MIN_SIDE_COUNT)
        segments = RB_CYLINDER_MIN_SIDE_COUNT;
    else if (segments > RB_CYLINDER_MAX_SIDE_COUNT)
        segments = RB_CYLINDER_MAX_SIDE_COUNT;

    RB_CHECKOVERFLOW(segments * 2 + 2, segments * 6);

    {
        vec3_t dir;

        dir[0] = e->origin[0] - e->oldorigin[0];
        dir[1] = e->origin[1] - e->oldorigin[1];
        dir[2] = e->origin[2] - e->oldorigin[2];
        VectorNormalize(dir);
        MakeNormalVectors(dir, vr, vu);
    }

    step = RB_CYLINDER_TWO_PI / segments;

    for (i = 0; i < segments; i++) {
        BG_SinCos(i * step, &s, &c);

        lowerPoints[i][0] = vu[0] * (c * e->radius2) + vr[0] * (s * e->radius2) + e->origin[0];
        lowerPoints[i][1] = vu[1] * (c * e->radius2) + vr[1] * (s * e->radius2) + e->origin[1];
        lowerPoints[i][2] = vu[2] * (c * e->radius2) + vr[2] * (s * e->radius2) + e->origin[2];
        upperPoints[i][0] = vu[0] * (c * e->radius) + vr[0] * (s * e->radius) + e->oldorigin[0];
        upperPoints[i][1] = vu[1] * (c * e->radius) + vr[1] * (s * e->radius) + e->oldorigin[1];
        upperPoints[i][2] = vu[2] * (c * e->radius) + vr[2] * (s * e->radius) + e->oldorigin[2];
    }

    lowerPoints[segments][0] = lowerPoints[0][0];
    lowerPoints[segments][1] = lowerPoints[0][1];
    lowerPoints[segments][2] = lowerPoints[0][2];
    upperPoints[segments][0] = upperPoints[0][0];
    upperPoints[segments][1] = upperPoints[0][1];
    upperPoints[segments][2] = upperPoints[0][2];

    step = 1.0f / segments;

    for (i = 0; i < segments; i++) {
        tess.indexes[tess.indexCount + 0] = tess.vertexCount + i * 2;
        tess.indexes[tess.indexCount + 1] = tess.vertexCount + i * 2 + 1;
        tess.indexes[tess.indexCount + 2] = tess.vertexCount + i * 2 + 3;
        tess.indexCount += 3;
        tess.indexes[tess.indexCount + 0] = tess.vertexCount + i * 2 + 3;
        tess.indexes[tess.indexCount + 1] = tess.vertexCount + i * 2 + 2;
        tess.indexes[tess.indexCount + 2] = tess.vertexCount + i * 2;
        tess.indexCount += 3;
    }

    xyz = &tess.xyz[tess.vertexCount * tess.vertexComponentCount];
    st = tess.texCoords[R_TESS_BASE_TEXCOORD_SET][tess.vertexCount];
    color = &tess.vertexColors[tess.vertexCount];
    rgba = *(const uint32_t *)backEnd.currentEntity->e.shaderRGBA;

    for (i = 0; i <= segments; i++) {
        xyz[0] = lowerPoints[i][0];
        xyz[1] = lowerPoints[i][1];
        xyz[2] = lowerPoints[i][2];
        xyz += tess.vertexComponentCount;
        *st++ = i * step;
        *st++ = 1.0f;
        *color++ = rgba;

        xyz[0] = upperPoints[i][0];
        xyz[1] = upperPoints[i][1];
        xyz[2] = upperPoints[i][2];
        xyz += tess.vertexComponentCount;
        *st++ = i * step;
        *st++ = 0.0f;
        *color++ = rgba;
    }

    tess.vertexCount += i * 2;
}

/* Source: CoDUOMP.exe 0x004f2ca0..0x004f2e86.
 * Name: exact same-module Mac symbol DoRailCore. Unlike DoLine, this original
 * helper relies on its callers' surface capacity and does not invoke
 * RB_CheckOverflow. */
static void DoRailCore(const vec3_t start, const vec3_t end, const vec3_t up, float len, float spanWidth)
{
    float spanWidth2;
    int vbase;
    float t = len / 256.0f;
    float *xyz;
    float *st;
    uint32_t *color;
    uint32_t rgba;

    spanWidth2 = -spanWidth;

    xyz = &tess.xyz[tess.vertexCount * tess.vertexComponentCount];
    st = tess.texCoords[R_TESS_BASE_TEXCOORD_SET][tess.vertexCount];
    color = &tess.vertexColors[tess.vertexCount];
    rgba = *(const uint32_t *)backEnd.currentEntity->e.shaderRGBA;

    xyz[0] = start[0] + spanWidth * up[0];
    xyz[1] = start[1] + spanWidth * up[1];
    xyz[2] = start[2] + spanWidth * up[2];
    xyz += tess.vertexComponentCount;
    *st++ = 0;
    *st++ = 0;
    *color++ = rgba;

    xyz[0] = start[0] + spanWidth2 * up[0];
    xyz[1] = start[1] + spanWidth2 * up[1];
    xyz[2] = start[2] + spanWidth2 * up[2];
    xyz += tess.vertexComponentCount;
    *st++ = 0;
    *st++ = 1;
    *color++ = rgba;

    xyz[0] = end[0] + spanWidth * up[0];
    xyz[1] = end[1] + spanWidth * up[1];
    xyz[2] = end[2] + spanWidth * up[2];
    xyz += tess.vertexComponentCount;
    *st++ = t;
    *st++ = 0;
    *color++ = rgba;

    xyz[0] = end[0] + spanWidth2 * up[0];
    xyz[1] = end[1] + spanWidth2 * up[1];
    xyz[2] = end[2] + spanWidth2 * up[2];
    *st++ = t;
    *st = 1;
    *color = rgba;

    vbase = tess.vertexCount;
    tess.indexes[tess.indexCount++] = vbase;
    tess.indexes[tess.indexCount++] = vbase + 1;
    tess.indexes[tess.indexCount++] = vbase + 2;

    tess.indexes[tess.indexCount++] = vbase + 2;
    tess.indexes[tess.indexCount++] = vbase + 1;
    tess.indexes[tess.indexCount++] = vbase + 3;

    tess.vertexCount += 4;
}

/* Source: CoDUOMP.exe 0x004f2e90..0x004f31b0.
 * Name and source-level RB_CheckOverflow calls: exact same-module Mac symbol
 * DoRailDiscs. The Windows FSINCOS consumes one float-rounded radians value;
 * the Mac build exposes the original separate sin/cos source calls. */
static void DoRailDiscs(int numSegs, const vec3_t start, const vec3_t dir, const vec3_t right, const vec3_t up)
{
    int i;
    vec3_t pos[RB_RAIL_DISC_POINT_COUNT];
    vec3_t v;
    int spanWidth = r_railWidth->integer;
    float c, s;
    float scale;
    float *xyz;
    float *st;
    uint32_t *color;
    uint32_t rgba;

    if (numSegs > 1)
        numSegs--;
    if (!numSegs)
        return;

    scale = RB_RAIL_DISC_RADIUS_SCALE;

    for (i = 0; i < RB_RAIL_DISC_POINT_COUNT; i++) {
        /* The no-op outer float cast keeps retail's x87 schedule: the
         * right[0] FMUL before the numSegs compare (0x004f2f1e) and the
         * dir/pos load order of the segment loop (0x004f30c2..0x004f30d4). */
        BG_SinCos((float)((float)((RB_RAIL_DISC_START_ANGLE_DEGREES + i * RB_RAIL_DISC_ANGLE_STEP_DEGREES) * RB_PI_F) * RB_INV_180_F), &s, &c);
        v[0] = (right[0] * c + up[0] * s) * scale * spanWidth;
        v[1] = (right[1] * c + up[1] * s) * scale * spanWidth;
        v[2] = (right[2] * c + up[2] * s) * scale * spanWidth;
        pos[i][0] = start[0] + v[0];
        pos[i][1] = start[1] + v[1];
        pos[i][2] = start[2] + v[2];

        if (numSegs > 1) {
            /* offset by 1 segment if we're doing a long distance shot */
            pos[i][0] = pos[i][0] + dir[0];
            pos[i][1] = pos[i][1] + dir[1];
            pos[i][2] = pos[i][2] + dir[2];
        }
    }

    rgba = *(const uint32_t *)backEnd.currentEntity->e.shaderRGBA;

    for (i = 0; i < numSegs; i++) {
        int j;

        RB_CHECKOVERFLOW(4, 6);

        xyz = &tess.xyz[tess.vertexCount * tess.vertexComponentCount];
        st = tess.texCoords[R_TESS_BASE_TEXCOORD_SET][tess.vertexCount];
        color = &tess.vertexColors[tess.vertexCount];
        for (j = 0; j < RB_RAIL_DISC_POINT_COUNT; j++) {
            xyz[0] = pos[j][0];
            xyz[1] = pos[j][1];
            xyz[2] = pos[j][2];
            xyz += tess.vertexComponentCount;
            *st++ = (j < 2);
            *st++ = (j && j != 3);
            *color++ = rgba;

            pos[j][0] = pos[j][0] + dir[0];
            pos[j][1] = pos[j][1] + dir[1];
            pos[j][2] = pos[j][2] + dir[2];
        }

        tess.indexes[tess.indexCount++] = tess.vertexCount + 0;
        tess.indexes[tess.indexCount++] = tess.vertexCount + 1;
        tess.indexes[tess.indexCount++] = tess.vertexCount + 3;
        tess.indexes[tess.indexCount++] = tess.vertexCount + 3;
        tess.indexes[tess.indexCount++] = tess.vertexCount + 1;
        tess.indexes[tess.indexCount++] = tess.vertexCount + 2;
        tess.vertexCount += 4;
    }
}

/* Source: CoDUOMP.exe 0x004f31c0..0x004f3283.
 * Name and source-level VectorNormalize, MakeNormalVectors, and DoRailDiscs
 * calls: exact same-module Mac symbol RB_SurfaceRailRings. The segment ratio
 * remains retained through the original _ftol2 conversion; only its low
 * dword becomes the signed segment count. */
void RB_SurfaceRailRings(void)
{
    const refEntity_t *e;
    int numSegs;
    float len;
    vec3_t vec;
    vec3_t right, up;
    vec3_t start, end;

    e = &backEnd.currentEntity->e;

    start[0] = e->oldorigin[0];
    start[1] = e->oldorigin[1];
    start[2] = e->oldorigin[2];
    end[0] = e->origin[0];
    end[1] = e->origin[1];
    end[2] = e->origin[2];

    /* compute variables */
    vec[0] = end[0] - start[0];
    vec[1] = end[1] - start[1];
    vec[2] = end[2] - start[2];
    len = VectorNormalize(vec);
    MakeNormalVectors(vec, right, up);
    numSegs = len / r_railSegmentLength->value;
    if (numSegs <= 0)
        numSegs = 1;

    vec[0] = vec[0] * r_railSegmentLength->value;
    vec[1] = vec[1] * r_railSegmentLength->value;
    vec[2] = vec[2] * r_railSegmentLength->value;

    DoRailDiscs(numSegs, start, vec, right, up);
}

/* Source: CoDUOMP.exe 0x004f3290..0x004f33cf.
 * Name and source-level vector/helper calls: exact same-module Mac symbol
 * RB_SurfaceRailCore. */
void RB_SurfaceRailCore(void)
{
    const refEntity_t *e;
    vec3_t right;
    vec3_t start, end;
    vec3_t v1, v2;
    float len;

    e = &backEnd.currentEntity->e;

    start[0] = e->oldorigin[0];
    start[1] = e->oldorigin[1];
    start[2] = e->oldorigin[2];
    end[0] = e->origin[0];
    end[1] = e->origin[1];
    end[2] = e->origin[2];

    right[0] = end[0] - start[0];
    right[1] = end[1] - start[1];
    right[2] = end[2] - start[2];
    len = VectorNormalize(right);

    /* compute side vector */
    v1[0] = start[0] - backEnd.viewParms.orientation.origin[0];
    v1[1] = start[1] - backEnd.viewParms.orientation.origin[1];
    v1[2] = start[2] - backEnd.viewParms.orientation.origin[2];
    VectorNormalize(v1);
    v2[0] = end[0] - backEnd.viewParms.orientation.origin[0];
    v2[1] = end[1] - backEnd.viewParms.orientation.origin[1];
    v2[2] = end[2] - backEnd.viewParms.orientation.origin[2];
    VectorNormalize(v2);
    CrossProduct(v1, v2, right);
    VectorNormalize(right);

    DoRailCore(start, end, right, len, r_railCoreWidth->value);
}

/* Source: CoDUOMP.exe 0x004f33d0..0x004f3548.
 * Name and source-level vector/helper calls: exact same-module Mac symbol
 * RB_SurfaceLightningBolt. The four ribbon planes use the original fixed
 * eight-unit width and cumulative 45-degree rotation. */
void RB_SurfaceLightningBolt(void)
{
    const refEntity_t *e;
    float len;
    vec3_t vec;
    vec3_t right;
    vec3_t start, end;
    vec3_t v1, v2;
    int i;

    e = &backEnd.currentEntity->e;

    end[0] = e->oldorigin[0];
    end[1] = e->oldorigin[1];
    end[2] = e->oldorigin[2];
    start[0] = e->origin[0];
    start[1] = e->origin[1];
    start[2] = e->origin[2];

    /* compute variables */
    vec[0] = end[0] - start[0];
    vec[1] = end[1] - start[1];
    vec[2] = end[2] - start[2];
    len = VectorNormalize(vec);

    /* compute side vector */
    v1[0] = start[0] - backEnd.viewParms.orientation.origin[0];
    v1[1] = start[1] - backEnd.viewParms.orientation.origin[1];
    v1[2] = start[2] - backEnd.viewParms.orientation.origin[2];
    VectorNormalize(v1);
    v2[0] = end[0] - backEnd.viewParms.orientation.origin[0];
    v2[1] = end[1] - backEnd.viewParms.orientation.origin[1];
    v2[2] = end[2] - backEnd.viewParms.orientation.origin[2];
    VectorNormalize(v2);
    CrossProduct(v1, v2, right);
    VectorNormalize(right);

    for (i = 0; i < RB_LIGHTNING_PLANE_COUNT; i++) {
        vec3_t temp;

        DoRailCore(start, end, right, len, RB_LIGHTNING_CORE_WIDTH);
        RotatePointAroundVector(temp, vec, right, RB_LIGHTNING_ROTATION_DEGREES);
        right[0] = temp[0];
        right[1] = temp[1];
        right[2] = temp[2];
    }
}
#endif

#if !defined(BACKEND_ENTITY_SURFACES_C_PIECE) || BACKEND_ENTITY_SURFACES_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004f3a00..0x004f3b3f.
 * Name and source-level helper calls: exact same-module Mac symbol
 * RB_SurfaceAxis. MSVC inlines RB_glLineWidth, RB_glBegin, RB_glColor3f,
 * RB_glEnd, and RB_EndImmediateMode while retaining RB_glVertex3f calls. */
void RB_SurfaceAxis(void)
{
    RB_BeginImmediateMode();
    GL_Bind(tr.whiteImage);
    RB_glLineWidth(RB_AXIS_LINE_WIDTH);
    RB_glBegin(GL_LINES);

    RB_glColor3f(1.0f, 0.0f, 0.0f);
    RB_glVertex3f(0.0f, 0.0f, 0.0f);
    RB_glVertex3f(RB_AXIS_LENGTH, 0.0f, 0.0f);

    RB_glColor3f(0.0f, 1.0f, 0.0f);
    RB_glVertex3f(0.0f, 0.0f, 0.0f);
    RB_glVertex3f(0.0f, RB_AXIS_LENGTH, 0.0f);

    RB_glColor3f(0.0f, 0.0f, 1.0f);
    RB_glVertex3f(0.0f, 0.0f, 0.0f);
    RB_glVertex3f(0.0f, 0.0f, RB_AXIS_LENGTH);

    RB_glEnd();
    RB_glLineWidth(RB_DEFAULT_LINE_WIDTH);
    RB_EndImmediateMode();
}

/* Source: CoDUOMP.exe 0x004f3b40..0x004f3bc9 plus selector table
 * 0x004f3bcc..0x004f3bfb.
 * Name and target roles: exact same-module Mac symbols. Types 8 and 11 share
 * the ordinary default arm in the Windows selector table; type 14 retains the
 * shipped FX-port diagnostic instead of attempting to draw electricity. */
void RB_SurfaceEntity(renderer_surface_t *surface)
{
    (void)surface;
    /* Retail case blocks (0x004f3b5c..0x004f3bc1) follow this order. */
    switch (backEnd.currentEntity->e.reType) {
    case RT_SPLASH:
        RB_SurfaceSplash();
        break;
    case RT_SPRITE:
        RB_SurfaceSprite();
        break;
    case RT_ORIENTED_QUAD:
        RB_SurfaceOrientedQuad();
        break;
    case RT_BEAM:
        RB_SurfaceBeam();
        break;
    case RT_RAIL_CORE:
        RB_SurfaceRailCore();
        break;
    case RT_RAIL_RINGS:
        RB_SurfaceRailRings();
        break;
    case RT_LIGHTNING:
        RB_SurfaceLightningBolt();
        break;
    case RT_ELECTRICITY:
        ri.Printf(R_PRINT_ALL, "FXPORT RT_ELECTRICITY TDB\n");
        break;
    case RT_LINE:
        RB_SurfaceLine();
        break;
    case RT_CYLINDER:
        RB_SurfaceCylinder();
        break;
    default:
        RB_SurfaceAxis();
        break;
    }
}

/* Source: CoDUOMP.exe 0x004f3c00..0x004f3c10.
 * and the
 * rb_surfaceTable initializer at 0x005ce970.
 * Name: exact same-module Mac symbol RB_SurfaceBad. Surface-table slot zero
 * prints the diagnostic through ri.Printf (0x004f3c07 calls the import at
 * 0x04898c00 with PRINT_ALL), as in Q3; it is not a fatal error. */
void RB_SurfaceBad(renderer_surface_t *surface)
{
    ri.Printf(R_PRINT_ALL, "Bad surface tesselated.\n");
}

/* Source: CoDUOMP.exe 0x004f3c20.
 * and the
 * rb_surfaceTable initializer at 0x005ce970.
 * Name: exact same-module Mac symbol RB_SurfaceSkip. Surface-table slot one
 * deliberately consumes no data and emits no geometry. */
void RB_SurfaceSkip(renderer_surface_t *surface)
{
    (void)surface;
}

#undef RB_DEFAULT_LINE_WIDTH
#undef RB_AXIS_LINE_WIDTH
#undef RB_AXIS_LENGTH
#undef RB_SPRITE_RADIANS_PER_DEGREE
#undef RB_LIGHTNING_ROTATION_DEGREES
#undef RB_LIGHTNING_PLANE_COUNT
#undef RB_LIGHTNING_CORE_WIDTH
#undef RB_INV_180_F
#undef RB_PI_F
#undef RB_RAIL_DISC_POINT_COUNT
#undef RB_RAIL_DISC_ANGLE_STEP_DEGREES
#undef RB_RAIL_DISC_START_ANGLE_DEGREES
#undef RB_RAIL_DISC_RADIUS_SCALE
#undef RB_RAIL_TEXTURE_SCALE
#undef RB_CYLINDER_TWO_PI
#undef RB_CYLINDER_INV_1024
#undef RB_CYLINDER_INV_90
#undef RB_CYLINDER_MAX_SIDE_COUNT
#undef RB_CYLINDER_MIN_SIDE_COUNT
#undef RB_BEAM_DEGREES_PER_SEGMENT
#undef RB_BEAM_RADIUS
#undef RB_BEAM_SEGMENT_COUNT

/* Original surface dispatch table at 0x005ce970. Its 29 entries were read
 * directly from the PE initialized-data image; repeated entries are deliberate
 * aliases for surface formats sharing the same renderer.
 * Quake 3 defines it at the end of tr_surface.c; retail .data has
 * it after tr_cmds' gradient colour. */
renderer_surface_fn_t rb_surfaceTable[] = {
    /* R_SURFACE_BAD */ RB_SurfaceBad,
    /* R_SURFACE_SKIP */ RB_SurfaceSkip,
    /* R_SURFACE_POLY */ RB_SurfacePolychain,
    /* R_SURFACE_ENTITY */ RB_SurfaceEntity,
    /* R_SURFACE_XMODEL_RIGID */ RB_SurfaceXModelRigid,
    /* R_SURFACE_XMODEL_RIGID_SSE */ RB_SurfaceXModelRigidSSE,
    /* R_SURFACE_XMODEL_RIGID_ARB */ RB_SurfaceXModelRigidARB,
    /* R_SURFACE_XMODEL_RIGID_ATI */ RB_SurfaceXModelRigidATI,
    /* R_SURFACE_XMODEL_RIGID_NV */ RB_SurfaceXModelRigidNV,
    /* R_SURFACE_XMODEL_WEIGHT */ RB_SurfaceXModelWeight,
    /* R_SURFACE_XMODEL_WEIGHT_SSE */ RB_SurfaceXModelWeightSSE,
    /* R_SURFACE_STATIC_MODEL */ RB_SurfaceStaticModel,
    /* R_SURFACE_CACHED_STATIC_MODEL_GENERIC */ RB_SurfaceStaticModelCached,
    /* R_SURFACE_CACHED_STATIC_MODEL_ARB */ RB_SurfaceStaticModelCached,
    /* R_SURFACE_CACHED_STATIC_MODEL_ATI */ RB_SurfaceStaticModelCached,
    /* R_SURFACE_CACHED_STATIC_MODEL_NV */ RB_SurfaceStaticModelCached,
    /* R_SURFACE_STATIC_MODEL_T2V3_GENERIC */ RB_SurfaceStaticModelT2V3_Generic,
    /* R_SURFACE_STATIC_MODEL_T2V3_ARB */ RB_SurfaceStaticModelT2V3_ARB,
    /* R_SURFACE_STATIC_MODEL_T2V3_ATI */ RB_SurfaceStaticModelATI,
    /* R_SURFACE_STATIC_MODEL_T2V3_NV */ RB_SurfaceStaticModelT2V3_NV,
    /* R_SURFACE_STATIC_MODEL_T2N3V3_GENERIC */ RB_SurfaceStaticModelT2N3V3_Generic,
    /* R_SURFACE_STATIC_MODEL_T2N3V3_ARB */ RB_SurfaceStaticModelT2N3V3_ARB,
    /* R_SURFACE_STATIC_MODEL_T2N3V3_ATI */ RB_SurfaceStaticModelATI,
    /* R_SURFACE_STATIC_MODEL_T2N3V3_NV */ RB_SurfaceStaticModelT2N3V3_NV,
    /* R_SURFACE_WORLD_UNOPTIMIZED */ RB_SurfaceTriangles,
    /* R_SURFACE_OPTIMIZED_GENERIC */ RB_SurfaceOptimized,
    /* R_SURFACE_OPTIMIZED_ARB */ RB_SurfaceOptimized,
    /* R_SURFACE_OPTIMIZED_ATI */ RB_SurfaceOptimized,
    /* R_SURFACE_OPTIMIZED_NV */ RB_SurfaceOptimized,
};
#endif
