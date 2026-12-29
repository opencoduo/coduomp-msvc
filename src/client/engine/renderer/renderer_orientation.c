#ifndef RENDERER_ORIENTATION_C_DECLS
#define RENDERER_ORIENTATION_C_DECLS
#include "backend.h"

#include <math.h>
#include <string.h>

#include "../math/vector_math.h"
#include "math/vector_macros.h"
#include "math/q_math.h"
#include "gl_api.h"
#include "gl_state.h"

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
/* Quake 3 VectorLength as a macro (as in the cgame units). */
#define VectorLength(v) ((float)sqrt(DotProduct(v, v)))
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

/* 0x005b9b44 = float32 bits 0x3a83126f. The value is the uniform-axis-scale
 * tolerance used to select GL_RESCALE_NORMAL_EXT instead of GL_NORMALIZE. */
#define R_UNIFORM_SCALE_TOLERANCE 0.0010000000474974513f

/* Original float32 constants used by the projection setup. The comments give
 * their mathematical roles; the literals preserve the PE values rather than
 * depending on a host M_PI definition.
 *   0x005b9d64 = pi / 360
 *   0x005b9d58 = pi / 2 */
#define R_DEGREES_TO_HALF_RADIANS 0.008726646192371845f
#define R_HALF_PI 1.5707963705062866f

/* Portal-camera constants from the PE. The comments state their source roles;
 * the decimal literals preserve the original float32 values on every host. */
#define R_PORTAL_PLANE_TOLERANCE 64.0f
#define R_MILLISECONDS_PER_SECOND 1000.0f
#define R_PORTAL_OSCILLATION_RATE 0.003000000026077032f /* cycles argument per renderer millisecond */
#define R_PORTAL_OSCILLATION_AMPLITUDE 4.0f
#define R_PORTAL_PLANE_EPSILON 0.0010000000474974513f /* 0x005b9b44 */
#define R_PORTAL_INITIAL_DISTANCE_SQUARED 100000000.0f /* 0x4cbebc20 */

enum renderer_portal_clip_flag_e {
    R_PORTAL_CLIP_X_POSITIVE = 0x01,
    R_PORTAL_CLIP_X_NEGATIVE = 0x02,
    R_PORTAL_CLIP_Y_POSITIVE = 0x04,
    R_PORTAL_CLIP_Y_NEGATIVE = 0x08,
    R_PORTAL_CLIP_Z_POSITIVE = 0x10,
    R_PORTAL_CLIP_Z_NEGATIVE = 0x20,
    R_TRIANGLE_INDEX_COUNT = 3
};
#endif /* RENDERER_ORIENTATION_C_DECLS */

#if !defined(RENDERER_ORIENTATION_C_PIECE) || RENDERER_ORIENTATION_C_PIECE == 1
/* Source data: CoDUOMP.exe 0x005ce918..0x005ce958. The only PE reference is
 * R_RotateForViewer at 0x004e4163. This is the fixed id-renderer coordinate
 * conversion multiplied onto the camera model-view matrix. */
float rendererFlipMatrix[16] = {
     0.0f,  0.0f, -1.0f, 0.0f,
    -1.0f,  0.0f,  0.0f, 0.0f,
     0.0f,  1.0f,  0.0f, 0.0f,
     0.0f,  0.0f,  0.0f, 1.0f
};

/* Source: CoDUOMP.exe 0x004e4610..0x004e48c2.
 * Name: same-module Mac symbol R_SetupFrustum. Plane order is left, right,
 * bottom, top. FSINCOS stores cosine at stack +0x00 and sine at +0x04;
 * 0x004e464e..0x004e4739 then multiplies the forward axis by sine and the
 * signed side axis by cosine (and 0x004e476b..0x004e484c does the same for
 * the up axis). The angle divide/multiply narrows immediately before FSINCOS;
 * each plane-distance dot narrows only at its destination. Each plane then
 * receives the original type and negative-component sign mask. */
/* 0x004e4610..0x004e48c2: float-consistent code generation; the angle keeps
 * its FDIV, the shared axis products and the negated cosine are rounded to
 * binary32 temporaries, and no multiply-add is folded into a subtraction. */

/* Source: CoDUOMP.exe 0x004e3e50..0x004e4068.
 * Name: same-module Mac symbol R_RotateForModelEntity. The Windows register
 * inputs and the myGlMultMatrix call prove entity/viewParms/orientation roles.
 * The body keeps all three origin deltas live in x87 across the view-origin
 * dot products, compensates the stored results by the retained axis lengths,
 * and chooses the fixed-function OpenGL normal correction. */
void R_RotateForModelEntity(trRefEntity_t *entity,
                            const viewParms_t *viewParms,
                            orientationr_t *orientation)
{
    float entityMatrix[16];
    float axisLengths[3];
    vec3_t viewDelta;
    int32_t axisIndex;

    VectorCopy(entity->e.origin, orientation->origin);
    VectorCopy(entity->e.axis[0], orientation->axis[0]);
    VectorCopy(entity->e.axis[1], orientation->axis[1]);
    VectorCopy(entity->e.axis[2], orientation->axis[2]);

    entityMatrix[0] = orientation->axis[0][0];
    entityMatrix[4] = orientation->axis[1][0];
    entityMatrix[8] = orientation->axis[2][0];
    entityMatrix[12] = orientation->origin[0];

    entityMatrix[1] = orientation->axis[0][1];
    entityMatrix[5] = orientation->axis[1][1];
    entityMatrix[9] = orientation->axis[2][1];
    entityMatrix[13] = orientation->origin[1];

    entityMatrix[2] = orientation->axis[0][2];
    entityMatrix[6] = orientation->axis[1][2];
    entityMatrix[10] = orientation->axis[2][2];
    entityMatrix[14] = orientation->origin[2];

    entityMatrix[3] = 0.0f;
    entityMatrix[7] = 0.0f;
    entityMatrix[11] = 0.0f;
    entityMatrix[15] = 1.0f;

    myGlMultMatrix(entityMatrix, viewParms->world.modelMatrix,
                   orientation->modelMatrix);

    /* Quake 3 R_RotateForEntity: VectorCopy / VectorSubtract / DotProduct
     * macros (code-identical to the earlier explicit lanes
     * with float-cast regrouped dot products). */
    VectorSubtract(viewParms->orientation.origin, orientation->origin, viewDelta);

    orientation->viewOrigin[0] = DotProduct(viewDelta, orientation->axis[0]);
    orientation->viewOrigin[1] = DotProduct(viewDelta, orientation->axis[1]);
    orientation->viewOrigin[2] = DotProduct(viewDelta, orientation->axis[2]);

    entity->normalizationTarget = 0;
    if (entity->e.nonNormalizedAxes == 0.0f)
        return;

    for (axisIndex = 0; axisIndex < 3; ++axisIndex) {
        /* 0x004e3fa0..0x004e3fed: Quake 3 VectorLength as the parenthesised
         * macro (not the /Op q_math _VectorLength call at 0x00431400), stored
         * to axisLengths[] and tested/divided through the stored element.
         * The macro's outer parentheses around the (float)sqrt and the reread
         * element make c2 define the a[1] load inside the sum, after a[2]^2,
         * so it takes a[2]'s dead x87 slot (fld [edx]; fstp st(2) at
         * 0x004e3fae); a[0] is copied as an integer to its frame home
         * (0x004e3fa3) and multiplied from memory. */
        axisLengths[axisIndex] = VectorLength(entity->e.axis[axisIndex]);
        if (axisLengths[axisIndex] != 0)
            orientation->viewOrigin[axisIndex] /= axisLengths[axisIndex];
    }

    entity->normalizationTarget = GL_NORMALIZE;
    if (glConfig.rescaleNormalAvailable == qfalse)
        return;

    if (Q_fabs(axisLengths[2] - axisLengths[0]) <
            R_UNIFORM_SCALE_TOLERANCE &&
        Q_fabs(axisLengths[2] - axisLengths[1]) <
            R_UNIFORM_SCALE_TOLERANCE) {
        entity->normalizationTarget = GL_RESCALE_NORMAL_EXT;
    }
}

/* Source: CoDUOMP.exe 0x004e4070..0x004e409f.
 * Name: same-module Mac symbol R_RotateForEntity. Types 0..2 use the model
 * transform; all other render kinds inherit the already-built world
 * orientation at viewParms +0x7c. */
/* 0x004e4070 has no direct caller in retail: RB_RenderDrawSurfList inlines it. */
__forceinline void R_RotateForEntity(trRefEntity_t *entity,
                                const viewParms_t *viewParms,
                                orientationr_t *orientation)
{
    if (entity->e.reType == RT_MODEL ||
        entity->e.reType == RT_STATIC_MODEL ||
        entity->e.reType == RT_BRUSH_MODEL) {
        R_RotateForModelEntity(entity, viewParms, orientation);
    } else {
        *orientation = viewParms->world;
    }
}

/* Source: CoDUOMP.exe 0x004e40a0..0x004e4200.
 * Name: same-module Mac symbol R_RotateForViewer. The three translation terms
 * retain the PE's x87 multiplication/addition order and 53-bit intermediates
 * through the final negated float store. Plain float expressions make the
 * native arm64 build round the moving-camera dot products in binary32. */
void R_RotateForViewer(void)
{
    float viewerMatrix[16];
    vec3_t origin;

    memset(&tr.orientation, 0, sizeof(tr.orientation));
    tr.orientation.axis[0][0] = 1.0f;
    tr.orientation.axis[1][1] = 1.0f;
    tr.orientation.axis[2][2] = 1.0f;

    /* 0x004e40b3..0x004e41d9: the local origin copy stays on the x87 stack
     * while each translation term multiplies the stored matrix entries. The
     * Q3 negated-term form compiles to the z, y, x sum followed by one FCHS
     * and a single float store; writing that order directly schedules the
     * integer matrix copies differently. */
    VectorCopy(tr.viewParms.orientation.origin, tr.orientation.viewOrigin);
    VectorCopy(tr.viewParms.orientation.origin, origin);

    viewerMatrix[0] = tr.viewParms.orientation.axis[0][0];
    viewerMatrix[4] = tr.viewParms.orientation.axis[0][1];
    viewerMatrix[8] = tr.viewParms.orientation.axis[0][2];
    viewerMatrix[12] = -origin[0] * viewerMatrix[0] + -origin[1] * viewerMatrix[4] + -origin[2] * viewerMatrix[8];

    viewerMatrix[1] = tr.viewParms.orientation.axis[1][0];
    viewerMatrix[5] = tr.viewParms.orientation.axis[1][1];
    viewerMatrix[9] = tr.viewParms.orientation.axis[1][2];
    viewerMatrix[13] = -origin[0] * viewerMatrix[1] + -origin[1] * viewerMatrix[5] + -origin[2] * viewerMatrix[9];

    viewerMatrix[2] = tr.viewParms.orientation.axis[2][0];
    viewerMatrix[6] = tr.viewParms.orientation.axis[2][1];
    viewerMatrix[10] = tr.viewParms.orientation.axis[2][2];
    viewerMatrix[14] = -origin[0] * viewerMatrix[2] + -origin[1] * viewerMatrix[6] + -origin[2] * viewerMatrix[10];

    viewerMatrix[3] = 0.0f;
    viewerMatrix[7] = 0.0f;
    viewerMatrix[11] = 0.0f;
    viewerMatrix[15] = 1.0f;

    myGlMultMatrix(viewerMatrix, rendererFlipMatrix, tr.orientation.modelMatrix);
    tr.viewParms.world = tr.orientation;
}
#endif

#if !defined(RENDERER_ORIENTATION_C_PIECE) || RENDERER_ORIENTATION_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004e44e0..0x004e460c.
 * Name: same-module Mac symbol R_SetupProjection. The Windows function builds
 * the renderer's infinite-far-plane OpenGL matrix. Both FPTAN inputs and
 * results remain live in x87; only the vertical span spills to float before
 * its reciprocal. The matrix is copied for depth-hacked entities, then only
 * that copy's near-plane term is replaced. */
void R_SetupProjection(void)
{
    float xmin, xmax, ymin, ymax;
    float width, height;
    float zNear;

    SetFarClip();

    zNear = r_znear->value;
    ymax = tan(tr.refdef.fov_y * R_DEGREES_TO_HALF_RADIANS);
    ymin = -ymax;
    xmax = tan(tr.refdef.fov_x * R_DEGREES_TO_HALF_RADIANS);
    xmin = -xmax;
    width = xmax - xmin;
    height = ymax - ymin;

    /* 0x004e459a..0x004e45dc: the two divisions by each span become one
     * reciprocal; the vertical span spills to float before its divide. */
    tr.viewParms.projectionMatrix[0] = 2 / width;
    tr.viewParms.projectionMatrix[4] = 0;
    tr.viewParms.projectionMatrix[8] = (xmin + xmax) / width;
    tr.viewParms.projectionMatrix[12] = 0;

    tr.viewParms.projectionMatrix[1] = 0;
    tr.viewParms.projectionMatrix[5] = 2 / height;
    tr.viewParms.projectionMatrix[9] = (ymin + ymax) / height;
    tr.viewParms.projectionMatrix[13] = 0;

    /* infinite far plane */
    tr.viewParms.projectionMatrix[2] = 0;
    tr.viewParms.projectionMatrix[6] = 0;
    tr.viewParms.projectionMatrix[10] = -1;
    tr.viewParms.projectionMatrix[14] = -2 * zNear;

    tr.viewParms.projectionMatrix[3] = 0;
    tr.viewParms.projectionMatrix[7] = 0;
    tr.viewParms.projectionMatrix[11] = -1;
    tr.viewParms.projectionMatrix[15] = 0;

    zNear = r_znear_depthhack->value;
    memcpy(tr.viewParms.depthHackProjectionMatrix, tr.viewParms.projectionMatrix,
           sizeof(tr.viewParms.projectionMatrix));
    tr.viewParms.depthHackProjectionMatrix[14] = -2 * zNear;
}

#pragma optimize("p", on)
void R_SetupFrustum(void)
{
    int32_t i;
    float xc;
    float xs;
    float ang;

    ang = tr.viewParms.fovX / 180.0f * R_HALF_PI;
    BG_SinCos(ang, &xs, &xc);

    VectorScale(tr.viewParms.orientation.axis[0], xs, tr.viewParms.frustum[0].normal);
    VectorMA(tr.viewParms.frustum[0].normal, xc, tr.viewParms.orientation.axis[1], tr.viewParms.frustum[0].normal);

    VectorScale(tr.viewParms.orientation.axis[0], xs, tr.viewParms.frustum[1].normal);
    VectorMA(tr.viewParms.frustum[1].normal, -xc, tr.viewParms.orientation.axis[1], tr.viewParms.frustum[1].normal);

    ang = tr.viewParms.fovY / 180.0f * R_HALF_PI;
    BG_SinCos(ang, &xs, &xc);

    VectorScale(tr.viewParms.orientation.axis[0], xs, tr.viewParms.frustum[2].normal);
    VectorMA(tr.viewParms.frustum[2].normal, xc, tr.viewParms.orientation.axis[2], tr.viewParms.frustum[2].normal);

    VectorScale(tr.viewParms.orientation.axis[0], xs, tr.viewParms.frustum[3].normal);
    VectorMA(tr.viewParms.frustum[3].normal, -xc, tr.viewParms.orientation.axis[2], tr.viewParms.frustum[3].normal);

    for (i = 0; i < R_FRUSTUM_PLANE_COUNT; i++) {
        tr.viewParms.frustum[i].type = R_PLANE_NON_AXIAL;
        tr.viewParms.frustum[i].distance =
            tr.viewParms.orientation.origin[0] * tr.viewParms.frustum[i].normal[0] +
            (tr.viewParms.orientation.origin[1] * tr.viewParms.frustum[i].normal[1] +
             tr.viewParms.orientation.origin[2] * tr.viewParms.frustum[i].normal[2]);
        /* The frustum plane has cplane_t's layout; retail inlines the
         * q_math sign-bit helper here (0x004e4879..0x004e48b0), and its
         * loop pointer carries the helper's normal[2] bias. */
        SetPlaneSignbits((cplane_t *)&tr.viewParms.frustum[i]);
    }
}

/* Source: CoDUOMP.exe 0x004e48d0..0x004e499a.
 * Name: same-module Mac symbol R_MirrorPoint. The Windows ESI/ECX/EAX/EDX
 * inputs prove point/surface/camera/output roles. The point is converted to
 * surface-local coordinates and then rebuilt in the camera orientation. */
#pragma optimize("", on)
void R_MirrorPoint(const vec3_t point,
                   const orientation_t *surface,
                   const orientation_t *camera,
                   vec3_t mirroredPoint)
{
    int i;
    vec3_t local;
    vec3_t transformed;
    float d;

    local[0] = point[0] - surface->origin[0];
    local[1] = point[1] - surface->origin[1];
    local[2] = point[2] - surface->origin[2];

    transformed[0] = transformed[1] = transformed[2] = 0;
    for (i = 0; i < 3; i++) {
        d = local[2] * surface->axis[i][2] + local[1] * surface->axis[i][1] + local[0] * surface->axis[i][0];
        transformed[0] = transformed[0] + camera->axis[i][0] * d;
        transformed[1] = transformed[1] + camera->axis[i][1] * d;
        transformed[2] = transformed[2] + camera->axis[i][2] * d;
    }

    mirroredPoint[0] = transformed[0] + camera->origin[0];
    mirroredPoint[1] = transformed[1] + camera->origin[1];
    mirroredPoint[2] = transformed[2] + camera->origin[2];
}

/* Source: CoDUOMP.exe 0x004e49a0..0x004e4a43.
 * Name: same-module Mac symbol R_MirrorVector. Unlike R_MirrorPoint, vectors
 * have no origin translation; only their surface-local axis weights are
 * rebuilt against the camera axes. */
void R_MirrorVector(const vec3_t vector,
                    const orientation_t *surface,
                    const orientation_t *camera,
                    vec3_t mirroredVector)
{
    int i;
    float d;

    mirroredVector[0] = mirroredVector[1] = mirroredVector[2] = 0;
    for (i = 0; i < 3; i++) {
        d = surface->axis[i][2] * vector[2] + surface->axis[i][1] * vector[1] + surface->axis[i][0] * vector[0];
        mirroredVector[0] = mirroredVector[0] + camera->axis[i][0] * d;
        mirroredVector[1] = mirroredVector[1] + camera->axis[i][1] * d;
        mirroredVector[2] = mirroredVector[2] + camera->axis[i][2] * d;
    }
}

/* Source: CoDUOMP.exe 0x004e4a50..0x004e4b17.
 * Name: same-module Mac symbol R_PlaneForSurface. Type 2 takes the first three
 * 32-byte-stride polygon vertices; types 24 and above use the indexed packed
 * position array. Computed paths copy only normal/distance, exactly matching
 * the PE's four-dword copy; the fallback initializes the complete classified
 * plane and uses the X-normal default. */
void R_PlaneForSurface(const renderer_surface_t *surface,
                       renderer_frustum_plane_t *plane)
{
    vec4_t plane4;
    const renderer_world_mesh_surface_t *indexedSurface;
    const srfPoly_t *polySurface;

    if (!surface) {
        memset(plane, 0, sizeof(*plane));
        plane->normal[0] = 1.0f;
        return;
    }

    if (surface->surfaceType >= R_SURFACE_INDEXED_POSITION_FIRST) {
        indexedSurface = (const renderer_world_mesh_surface_t *)surface;
        PlaneFromPoints(plane4, indexedSurface->positions[0],
                        indexedSurface->positions[indexedSurface->indices[1] -
                                                  indexedSurface->indices[0]],
                        indexedSurface->positions[indexedSurface->indices[2] -
                                                  indexedSurface->indices[0]]);
        plane->normal[0] = plane4[0];
        plane->normal[1] = plane4[1];
        plane->normal[2] = plane4[2];
        plane->distance = plane4[3];
        return;
    }

    if (surface->surfaceType == R_SURFACE_POLY) {
        polySurface = (const srfPoly_t *)surface;
        PlaneFromPoints(plane4, polySurface->verts[0].xyz,
                        polySurface->verts[1].xyz, polySurface->verts[2].xyz);
        plane->normal[0] = plane4[0];
        plane->normal[1] = plane4[1];
        plane->normal[2] = plane4[2];
        plane->distance = plane4[3];
        return;
    }

    memset(plane, 0, sizeof(*plane));
    plane->normal[0] = 1.0f;
}

/* Source: CoDUOMP.exe 0x004e4b20..0x004e5061.
 * Evidence: direct PE
 * disassembly. Name: same-module Mac symbol R_GetPortalOrientations. The caller
 * at 0x004e5539 proves the five stack arguments, while entityNumber arrives in
 * ECX. The first portal-surface entity within 64 units supplies the PVS origin
 * and either a mirror camera or a separately positioned portal camera. Dot,
 * cross-product, translated-origin, and rotating-portal graphs retain their
 * x87 intermediates through the explicit float stores. Parameter order follows
 * the Mac callee (r3 = drawSurf, r4 = entity number) and Q3. */
qboolean R_GetPortalOrientations(const drawSurf_t *drawSurf,
                                 int32_t entityNumber,
                                 orientation_t *surface,
                                 orientation_t *camera,
                                 vec3_t pvsOrigin, qboolean *mirror)
{
    int32_t i;
    renderer_frustum_plane_t originalPlane, plane;
    trRefEntity_t *e;
    float d;
    /* Function-scope as in Q3: block-scoped copies change the inlined
     * CrossProduct multiply operand order and tail merges (0x004e4c4e). */
    vec3_t transformed;

    /* create plane axis for the portal we are seeing */
    R_PlaneForSurface(drawSurf->surface, &originalPlane);

    /* rotate the plane if necessary */
    if (entityNumber != R_WORLD_ENTITY_NUMBER) {
        tr.currentEntityNumber = entityNumber;
        tr.currentEntity = &tr.refdef.entities[entityNumber];

        /* get the orientation of the entity */
        R_RotateForEntity(tr.currentEntity, &tr.viewParms, &tr.orientation);

        /* rotate the plane, but keep the non-rotated version for matching
         * against the portalSurface entities */
        R_LocalNormalToWorld(originalPlane.normal, plane.normal);
        plane.distance = originalPlane.distance + DotProduct(plane.normal, tr.orientation.origin);

        /* translate the original plane */
        originalPlane.distance = originalPlane.distance + DotProduct(originalPlane.normal, tr.orientation.origin);
    } else {
        plane = originalPlane;
    }

    /* The inlined /Op CrossProduct (0x004e4c4e) puts the whole body in
     * consistent-float mode: products and negations are stored as written. */
    VectorCopy(plane.normal, surface->axis[0]);
    PerpendicularVector(surface->axis[1], surface->axis[0]);
    CrossProduct(surface->axis[0], surface->axis[1], surface->axis[2]);

    /* locate the portal entity closest to this plane.
     * origin will be the origin of the portal, origin2 will be
     * the origin of the camera */
    for (i = 0; i < tr.refdef.num_entities; i++) {
        e = &tr.refdef.entities[i];
        if (e->e.reType != RT_PORTALSURFACE)
            continue;

        d = DotProduct(e->e.origin, originalPlane.normal) - originalPlane.distance;
        if (d > R_PORTAL_PLANE_TOLERANCE || d < -R_PORTAL_PLANE_TOLERANCE)
            continue;

        /* get the pvsOrigin from the entity */
        VectorCopy(e->e.oldorigin, pvsOrigin);

        /* if the entity is just a mirror, don't use as a camera point */
        if (e->e.oldorigin[0] == e->e.origin[0] &&
            e->e.oldorigin[1] == e->e.origin[1] &&
            e->e.oldorigin[2] == e->e.origin[2]) {
            VectorScale(plane.normal, plane.distance, surface->origin);
            VectorCopy(surface->origin, camera->origin);
            VectorSubtract(vec3_origin, surface->axis[0], camera->axis[0]);
            VectorCopy(surface->axis[1], camera->axis[1]);
            VectorCopy(surface->axis[2], camera->axis[2]);

            *mirror = qtrue;
            return qtrue;
        }

        /* project the origin onto the surface plane to get
         * an origin point we can rotate around */
        d = DotProduct(e->e.origin, plane.normal) - plane.distance;
        VectorMA(e->e.origin, -d, surface->axis[0], surface->origin);

        /* now get the camera origin and orientation */
        VectorCopy(e->e.oldorigin, camera->origin);
        AxisCopy(e->e.axis, camera->axis);
        VectorSubtract(vec3_origin, camera->axis[0], camera->axis[0]);
        VectorSubtract(vec3_origin, camera->axis[1], camera->axis[1]);

        /* optionally rotate */
        if (e->e.oldframe) {
            /* if a speed is specified */
            if (e->e.frame) {
                /* continuous rotate */
                d = (tr.refdef.time / R_MILLISECONDS_PER_SECOND) * e->e.frame;
                VectorCopy(camera->axis[1], transformed);
                RotatePointAroundVector(camera->axis[1], camera->axis[0], transformed, d);
                CrossProduct(camera->axis[0], camera->axis[1], camera->axis[2]);
            } else {
                /* bobbing rotate, with the entity rotation as the offset */
                d = sin(tr.refdef.time * R_PORTAL_OSCILLATION_RATE);
                d = e->e.rotation + d * R_PORTAL_OSCILLATION_AMPLITUDE;
                VectorCopy(camera->axis[1], transformed);
                RotatePointAroundVector(camera->axis[1], camera->axis[0], transformed, d);
                CrossProduct(camera->axis[0], camera->axis[1], camera->axis[2]);
            }
        } else if (e->e.rotation) {
            d = e->e.rotation;
            VectorCopy(camera->axis[1], transformed);
            RotatePointAroundVector(camera->axis[1], camera->axis[0], transformed, d);
            CrossProduct(camera->axis[0], camera->axis[1], camera->axis[2]);
        }

        *mirror = qfalse;
        return qtrue;
    }

    /* if we didn't locate a portal entity, don't render anything */
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004e5070..0x004e51cd.
 * Name: same-module Mac symbol IsMirror. The draw surface supplies the portal
 * plane; non-world entity planes have their distance translated by the model
 * orientation. A type-11 portal entity within 64 units is a mirror exactly
 * when its origin and oldorigin are identical. The first near portal decides
 * the result, matching the PE's immediate false path on inequality. The portal
 * separation remains live in x87 across both range comparisons. Parameter
 * order follows the Mac callee (r3 = drawSurf, r4 = entity number) and Q3. */
qboolean IsMirror(const drawSurf_t *drawSurf, int32_t entityNumber)
{
    int32_t i;
    renderer_frustum_plane_t originalPlane;
    trRefEntity_t *e;
    float d;

    /* create plane axis for the portal we are seeing */
    R_PlaneForSurface(drawSurf->surface, &originalPlane);

    /* rotate the plane if necessary */
    if (entityNumber != R_WORLD_ENTITY_NUMBER) {
        tr.currentEntityNumber = entityNumber;
        tr.currentEntity = &tr.refdef.entities[entityNumber];

        /* get the orientation of the entity */
        R_RotateForEntity(tr.currentEntity, &tr.viewParms, &tr.orientation);

        /* translate the original plane */
        originalPlane.distance = originalPlane.distance + DotProduct(originalPlane.normal, tr.orientation.origin);
    }

    /* locate the portal entity closest to this plane.
     * origin will be the origin of the portal, origin2 will be
     * the origin of the camera */
    for (i = 0; i < tr.refdef.num_entities; i++) {
        e = &tr.refdef.entities[i];
        if (e->e.reType != RT_PORTALSURFACE)
            continue;

        d = DotProduct(e->e.origin, originalPlane.normal) - originalPlane.distance;
        if (d > R_PORTAL_PLANE_TOLERANCE || d < -R_PORTAL_PLANE_TOLERANCE)
            continue;

        /* if the entity is just a mirror, don't use as a camera point */
        if (e->e.oldorigin[0] == e->e.origin[0] &&
            e->e.oldorigin[1] == e->e.origin[1] &&
            e->e.oldorigin[2] == e->e.origin[2])
            return qtrue;

        return qfalse;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004e51d0..0x004e5476.
 * Evidence: direct PE
 * disassembly. Name: same-module Mac symbol SurfIsOffscreen. The surface is
 * tessellated without drawing, clipped as a complete set, culled for back-facing
 * triangles, and finally rejected beyond its shader's portal range. Vertex
 * deltas, squared distances, facing dots, and the portal-range square remain
 * unspilled x87 values through their comparisons. */
qboolean SurfIsOffscreen(const drawSurf_t *drawSurf)
{
    uint32_t sort;
    renderer_static_vertex_memory_source_t storageMode;
    int32_t entityNumber;
    shader_t *shader;
    float minimumDistanceSquared = R_PORTAL_INITIAL_DISTANCE_SQUARED;
    uint32_t pointAnd = UINT32_MAX;
    int32_t vertexNumber;
    const float *position;

    R_RotateForViewer();

    /* 0x004e51eb..0x004e5215: the sort key is decoded after the call. */
    sort = drawSurf->sort;
    entityNumber = (sort >> R_SORT_ENTITY_SHIFT) & R_SORT_ENTITY_MASK;
    shader = tr.sortedShaders[(sort >> R_SORT_SHADER_SHIFT) & R_SORT_SHADER_MASK];
    storageMode = (renderer_static_vertex_memory_source_t)((sort >> R_SORT_STORAGE_SHIFT) & R_SORT_STORAGE_MASK);
    if ((sort & R_SORT_WORLD_ENTITY) != 0)
        entityNumber = R_WORLD_ENTITY_NUMBER;
    if (entityNumber != R_WORLD_ENTITY_NUMBER)
        backEnd.currentEntity = &backEnd.refdef.entities[entityNumber];
    else
        backEnd.currentEntity = &tr.worldEntity;

    if (storageMode != glState.currentStorageMode) {
        if (glConfig.vertexArrayRangeMode != R_VERTEX_ARRAY_RANGE_NONE)
            RB_SelectStorageNV(storageMode);
        else if (glConfig.vertexArrayObjectATIAvailable != qfalse)
            RB_SelectStorageATI(storageMode);
        glState.currentStorageMode = storageMode;
    }

    RB_BeginSurface(shader, R_DYNAMIC_TESS_STORAGE);
    rb_surfaceTable[drawSurf->surface->surfaceType](drawSurf->surface);

    position = tess.xyz;
    for (vertexNumber = 0;
         vertexNumber < tess.vertexCount;
         ++vertexNumber, position += tess.vertexComponentCount) {
        vec4_t eye;
        vec4_t clip;
        uint32_t pointFlags = 0;

        R_TransformModelToClip(position, tr.orientation.modelMatrix,
                               tr.viewParms.projectionMatrix, eye, clip);

        if (clip[0] >= clip[3])
            pointFlags = R_PORTAL_CLIP_X_POSITIVE;
        else if (clip[0] <= -clip[3])
            pointFlags = R_PORTAL_CLIP_X_NEGATIVE;

        if (clip[1] >= clip[3])
            pointFlags |= R_PORTAL_CLIP_Y_POSITIVE;
        else if (clip[1] <= -clip[3])
            pointFlags |= R_PORTAL_CLIP_Y_NEGATIVE;

        if (clip[2] >= clip[3])
            pointFlags |= R_PORTAL_CLIP_Z_POSITIVE;
        else if (clip[2] <= -clip[3])
            pointFlags |= R_PORTAL_CLIP_Z_NEGATIVE;

        pointAnd &= pointFlags;
    }

    if (pointAnd != 0)
        return qtrue;

    {
        int32_t visibleTriangleCount =
            tess.indexCount / R_TRIANGLE_INDEX_COUNT;
        int32_t indexOffset;

        for (indexOffset = 0;
             indexOffset < tess.indexCount;
             indexOffset += R_TRIANGLE_INDEX_COUNT) {
            const float deltaX = tess.xyz[tess.indexes[indexOffset] * tess.vertexComponentCount + 0] - tr.viewParms.orientation.origin[0];
            const float deltaY = tess.xyz[tess.indexes[indexOffset] * tess.vertexComponentCount + 1] - tr.viewParms.orientation.origin[1];
            const float deltaZ = tess.xyz[tess.indexes[indexOffset] * tess.vertexComponentCount + 2] - tr.viewParms.orientation.origin[2];
            const float distanceSquared = deltaZ * deltaZ + deltaY * deltaY + deltaX * deltaX;

            if (distanceSquared < minimumDistanceSquared)
                minimumDistanceSquared = distanceSquared;

            if (deltaZ * tess.stageNormals[tess.indexes[indexOffset]][2] +
                    deltaY * tess.stageNormals[tess.indexes[indexOffset]][1] +
                    deltaX * tess.stageNormals[tess.indexes[indexOffset]][0] >=
                0.0f)
                --visibleTriangleCount;
        }

        if (visibleTriangleCount == 0)
            return qtrue;
    }

    if (IsMirror(drawSurf, entityNumber))
        return qfalse;

    return minimumDistanceSquared >
               tess.shader->portalRange * tess.shader->portalRange
               ? qtrue
               : qfalse;
}

/* Source: CoDUOMP.exe 0x004e5480..0x004e5635.
 * Evidence: direct PE
 * disassembly. Name: same-module Mac symbol R_MirrorViewBySurface. The current
 * view is copied twice so the derived portal view can be rendered and the
 * original front-end state restored exactly afterward. The portal-plane dot
 * narrows only at the destination float store. */
qboolean R_MirrorViewBySurface(const drawSurf_t *drawSurf,
                               int32_t entityNumber)
{
    viewParms_t oldViewParms;
    viewParms_t newViewParms;
    orientation_t surface;
    orientation_t camera;

    if (tr.viewParms.isPortal != qfalse) {
        ri.Printf(R_PRINT_DEVELOPER,
                  "WARNING: recursive mirror/portal found\n");
        return qfalse;
    }
    if (r_noportals->integer != 0 || r_fastsky->integer != 0)
        return qfalse;
    if (SurfIsOffscreen(drawSurf))
        return qfalse;

    oldViewParms = tr.viewParms;
    newViewParms = tr.viewParms;
    newViewParms.isPortal = qtrue;

    if (!R_GetPortalOrientations(drawSurf, entityNumber, &surface, &camera,
                                 newViewParms.pvsOrigin,
                                 &newViewParms.isMirror)) {
        return qfalse;
    }

    R_MirrorPoint(oldViewParms.orientation.origin, &surface, &camera,
                  newViewParms.orientation.origin);

    newViewParms.portalPlane.normal[0] = -camera.axis[0][0];
    newViewParms.portalPlane.normal[1] = -camera.axis[0][1];
    newViewParms.portalPlane.normal[2] = -camera.axis[0][2];
    newViewParms.portalPlane.distance = (float)(
        ((long double)camera.origin[2] *
             newViewParms.portalPlane.normal[2] +
         (long double)camera.origin[1] *
             newViewParms.portalPlane.normal[1]) +
        (long double)camera.origin[0] *
            newViewParms.portalPlane.normal[0]);
    R_SetPlaneSidesDPVS(&newViewParms.portalPlane);

    R_MirrorVector(oldViewParms.orientation.axis[0], &surface, &camera,
                   newViewParms.orientation.axis[0]);
    R_MirrorVector(oldViewParms.orientation.axis[1], &surface, &camera,
                   newViewParms.orientation.axis[1]);
    R_MirrorVector(oldViewParms.orientation.axis[2], &surface, &camera,
                   newViewParms.orientation.axis[2]);

    R_RenderView(&newViewParms);
    tr.viewParms = oldViewParms;
    return qtrue;
}
#endif

#if !defined(RENDERER_ORIENTATION_C_PIECE) || RENDERER_ORIENTATION_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0050ee20..0x0050ee62.
 * Name: same-module Mac symbol R_SetPlaneSidesDPVS. The three output bytes are
 * byte offsets into paired bounds values, not a conventional sign-bit mask. */
void R_SetPlaneSidesDPVS(renderer_dpvs_plane_t *plane)
{
    /* The side bytes are stored before the epsilon subtraction: inlined
     * through a plane pointer (R_LoadPortals 0x0050de4a, the portal clip
     * planes 0x0050fe58/0x0050ff64), the byte stores make the subtraction
     * reload the caller's distance store. */
    plane->sideOffsets[0] = *(int *)&plane->normal[0] > 0
        ? R_DPVS_SIDE_X_POSITIVE_OFFSET : R_DPVS_SIDE_X_NEGATIVE_OFFSET;
    plane->sideOffsets[1] = *(int *)&plane->normal[1] > 0
        ? R_DPVS_SIDE_Y_POSITIVE_OFFSET : R_DPVS_SIDE_Y_NEGATIVE_OFFSET;
    plane->sideOffsets[2] = *(int *)&plane->normal[2] > 0
        ? R_DPVS_SIDE_Z_POSITIVE_OFFSET : R_DPVS_SIDE_Z_NEGATIVE_OFFSET;
    plane->distance -= R_PORTAL_PLANE_EPSILON;
}
#endif
