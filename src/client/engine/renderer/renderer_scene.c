#ifndef RENDERER_SCENE_C_DECLS
#define RENDERER_SCENE_C_DECLS
#include "reference_client_crt.h"
#include "backend.h"
#include "math/q_math.h"

#include "gl_debug.h"
#include "../math/vector_math.h"
#include "math/vector_macros.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum {
    R_CORONA_ID_LIMIT = 1024,
    R_REPLACEABLE_ENTITY_WARNING_THRESHOLD = 919,
    R_MAX_ACTIVE_SCENE_ENTITIES = 1022,
    R_VISIBLE_MODEL_WARNING_LIMIT = 1021,
    R_VISIBLE_MODEL_STATMON_ENTRY = 9,
    R_VISIBLE_MODEL_STATMON_DURATION_MSEC = 3000
};

#define R_TIME_TO_SECONDS 0.0010000000474974513f /* 0x3a83126f */
#define R_DYNAMIC_LIGHT_INTENSITY_SCALE 0.03125f /* 0x3d000000, 1 / 32 */
#define R_DYNAMIC_LIGHT_CONSTANT_ATTENUATION 0.0010000000474974513f /* 0x3a83126f */
#define R_HALF_DEGREES_TO_RADIANS 0.0087266461923718452f /* 0x3c0efa35, pi / 360 */
#define R_LOD_REFERENCE_HALF_FOV_RADIANS 0.6981317400932312 /* 0x3fe6571860000000, 40 degrees */

#define R_VISIBLE_MODEL_WARNING_SHADER "gfx/2d/warning@models.jpg"
#endif /* RENDERER_SCENE_C_DECLS */

#if !defined(RENDERER_SCENE_C_PIECE) || RENDERER_SCENE_C_PIECE == 1
/* tr_scene's only region-1 object, a file static (0x027937d0). The stock
 * RE_AddRefEntityToScene path emits the text warning at most once for a given renderer viewCount. */
static int32_t rendererVisibleModelWarningView;

/* Original 0x04884dac..0x04884dd3: the Quake III scene counters. */
int32_t r_firstSceneDrawSurf;
int32_t r_numdlights;
int32_t r_firstSceneDlight;
int32_t r_numcoronas;
int32_t r_firstSceneCorona;
int32_t r_numentities;
int32_t r_firstSceneEntity;
int32_t r_numpolys;
int32_t r_firstScenePoly;
int32_t r_numpolyverts;

/* RTCW tr_scene.c skybox-portal flags. skyboxportal (original 0x04884dd4) is
 * set by RE_RenderScene for a skybox-portal refdef and cleared by
 * RE_LoadWorldMap; drawskyboxportal (original 0x04884da8) follows refdef bit
 * 0x10 every frame. Retail's tr_scene common group runs drawskyboxportal ..
 * r_numpolys .. skyboxportal in c1 symbol-hash order, and tr_backend's
 * reference to skyboxportal pulls tr_scene from the renderer library right
 * after tr_main. */
int32_t skyboxportal;
qboolean drawskyboxportal;

/* Source: CoDUOMP.exe 0x004e5f80..0x004e6050.
 * Name and VectorDistance source boundary: exact same-module Mac symbol
 * R_FurthestReplaceableRefEntity and its call graph. Windows proves the scene
 * range, the two non-replaceable model types, and the strict furthest-distance
 * selection below. */
/* 0x004e5fcc..0x004e6036: float-consistent code generation; the delta,
 * the square root result and the distance are stored as binary32. */

/* Source: CoDUOMP.exe 0x004e5c70..0x004e5cb0.
 * Name: exact same-module Mac symbol R_ToggleSmpFrame. The Windows body
 * resets the command cursor and all ten scene-frame counters. */
void R_ToggleSmpFrame(void)
{
    backEndData->commands.used = 0;

    /* Quake III order: 0x004e5c7e..0x004e5cb0 store each counter. */
    r_firstSceneDrawSurf = 0;
    r_numdlights = 0;
    r_firstSceneDlight = 0;
    r_numcoronas = 0;
    r_firstSceneCorona = 0;
    r_numentities = 0;
    r_firstSceneEntity = 0;
    r_numpolys = 0;
    r_firstScenePoly = 0;
    r_numpolyverts = 0;
}

/* Source: CoDUOMP.exe 0x004e5cc0..0x004e5cec.
 * Name: exact same-module Mac symbol RE_ClearScene. This advances the four
 * per-scene list boundaries without discarding data already queued this
 * frame. */
void RE_ClearScene(void)
{
    r_firstSceneDlight =
        r_numdlights;
    r_firstSceneCorona =
        r_numcoronas;
    r_firstSceneEntity =
        r_numentities;
    r_firstScenePoly =
        r_numpolys;
}
#endif

#if !defined(RENDERER_SCENE_C_PIECE) || RENDERER_SCENE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004e5db0..0x004e5e46.
 * Name and signature: exact same-module Mac symbol RE_AddPolyToScene and the
 * renderer export table. */
void RE_AddPolyToScene(int32_t shaderHandle, int32_t vertexCount,
                       const polyVert_t *vertices)
{
    srfPoly_t *poly;

    if (tr.registered == qfalse)
        return;

    if (shaderHandle == 0)
        shaderHandle = tr.defaultShader->index;

    if (r_numpolyverts + vertexCount >
        max_polyverts)
        return;
    if (r_numpolys >= max_polys)
        return;

    poly = &backEndData->polys[r_numpolys];
    poly->surfaceType = R_SURFACE_POLY;
    poly->hShader = shaderHandle;
    poly->numVerts = vertexCount;
    poly->verts =
        &backEndData
             ->polyVertices[r_numpolyverts];
    memcpy(poly->verts, vertices, vertexCount * sizeof(*vertices));

    r_numpolys++;
    r_numpolyverts += vertexCount;
}

/* Source: CoDUOMP.exe 0x004e5e50..0x004e5f7b.
 * Name and signature: exact same-module Mac symbol RE_AddPolysToScene and
 * renderer export-table position 20. */
void RE_AddPolysToScene(int32_t shaderHandle, int32_t vertexCount,
                        const polyVert_t *vertices, int32_t polyCount)
{
    srfPoly_t *poly;
    int32_t polyIndex;

    if (tr.registered == qfalse)
        return;

    if (shaderHandle == 0) {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: RE_AddPolysToScene: NULL poly shader\n");
        return;
    }

    for (polyIndex = 0; polyIndex < polyCount; polyIndex++) {
        if (r_numpolyverts + vertexCount >
                max_polyverts ||
            r_numpolys >= max_polys)
            return;

        poly = &backEndData->polys[r_numpolys];
        poly->surfaceType = R_SURFACE_POLY;
        poly->hShader = shaderHandle;
        poly->numVerts = vertexCount;
        poly->verts =
            &backEndData
                 ->polyVertices[r_numpolyverts];
        memcpy(poly->verts, &vertices[vertexCount * polyIndex],
               vertexCount * sizeof(*vertices));

        r_numpolys++;
        r_numpolyverts += vertexCount;
    }
}

#pragma optimize("p", on)
int32_t R_FurthestReplaceableRefEntity(void)
{
    float furthestDistance = 0.0f;
    int32_t furthestEntity = -1;
    int32_t entityIndex;

    for (entityIndex = r_firstSceneEntity;
         entityIndex < r_numentities;
         ++entityIndex) {
        const trRefEntity_t *sceneEntity =
            &backEndData->sceneEntities[entityIndex];
        volatile float length;
        float distance;

        if (sceneEntity->e.reType == RT_MODEL ||
            sceneEntity->e.reType == RT_BRUSH_MODEL) {
            continue;
        }

        /* Mac VectorDistance(entity origin, view origin), 0x80a40..0x80a48;
         * retail inlines it. */
        length = VectorDistance(sceneEntity->e.origin, tr.refdef.vieworg);
        distance = length;

        if (furthestDistance < distance) {
            furthestDistance = distance;
            furthestEntity = entityIndex;
        }
    }

    return furthestEntity;
}

/* Source: CoDUOMP.exe 0x004e6060..0x004e609d.
 * Name: exact same-module Mac symbol R_SetSceneRefEntity. The 39-dword copy is
 * exactly one original refEntity_t; the four following stores prove the
 * renderer-owned lighting, cull, and static-lighting initialization. */
#pragma optimize("", on)
void R_SetSceneRefEntity(
    int32_t entityIndex, const refEntity_t *entity,
    renderer_static_model_t *staticLighting)
{
    backEndData->sceneEntities[entityIndex].e = *entity;
    backEndData->sceneEntities[entityIndex].lightingCalculated = 0;
    backEndData->sceneEntities[entityIndex].cullState = CULL_IN;
    backEndData->sceneEntities[entityIndex].staticModelLighting =
        staticLighting;
    backEndData->sceneEntities[entityIndex].lightCount = 0;
}

/* Source: CoDUOMP.exe 0x004e60a0..0x004e61ac.
 * Name, arguments, and calls: exact same-module Mac symbol
 * RE_AddRefEntityToScene and its calls to StatMon_Warning,
 * R_FurthestReplaceableRefEntity, R_SetSceneRefEntity, and the retail
 * once-per-view console warning. The second argument is a static-lighting
 * pointer, not the previously inferred scene number: Windows stores it at
 * trRefEntity_t +0x2b0, and static-model callers pass the owning lighting
 * record while FX callers pass NULL. */
void RE_AddRefEntityToScene(
    const refEntity_t *entity,
    renderer_static_model_t *staticLighting)
{
    int32_t entityIndex;

    if (tr.registered == qfalse)
        return;

    if (com_statmon->integer != 0 &&
        r_numentities >=
            R_REPLACEABLE_ENTITY_WARNING_THRESHOLD) {
        StatMon_Warning(R_VISIBLE_MODEL_STATMON_ENTRY,
                        R_VISIBLE_MODEL_STATMON_DURATION_MSEC,
                        R_VISIBLE_MODEL_WARNING_SHADER);
    }

    if (r_numentities >=
        R_MAX_ACTIVE_SCENE_ENTITIES) {
        if (rendererVisibleModelWarningView != tr.viewCount) {
            rendererVisibleModelWarningView = tr.viewCount;
            ri.Printf(R_PRINT_WARNING,
                      "too many visible models (more than %i)\n",
                      R_VISIBLE_MODEL_WARNING_LIMIT);
        }

        entityIndex = R_FurthestReplaceableRefEntity();
        if (entityIndex < 0)
            return;

        R_SetSceneRefEntity(entityIndex, entity, staticLighting);
        return;
    }

    if (entity->reType < RT_BRUSH_MODEL ||
        entity->reType >= RT_MAX_REF_ENTITY_TYPE) {
        ri.Error(ERR_DROP,
                 "\x15RE_AddRefEntityToScene: bad reType %i",
                 entity->reType);
    }

    entityIndex = r_numentities;
    R_SetSceneRefEntity(entityIndex, entity, staticLighting);
    ++r_numentities;
    ++tr.refdef.num_entities;
}

/* Source: CoDUOMP.exe 0x004e61b0..0x004e62b4.
 * Name and signature: exact same-module Mac symbol RE_AddLightToScene and the
 * renderer export table. Fields not written by the Windows body deliberately
 * retain their previous frame-storage bytes. */
void RE_AddLightToScene(const vec3_t origin, float radius,
                        float red, float green, float blue)
{
    renderer_light_t *light;
    float intensity;

    if (tr.registered == qfalse ||
        r_numdlights >= R_MAX_DLIGHTS ||
        radius <= 0.0f) {
        return;
    }

    light =
        &backEndData->dlights[r_numdlights++];
    intensity = radius * radius * R_DYNAMIC_LIGHT_INTENSITY_SCALE;

    /* 0x004e6212..0x004e622f: radius and intensity precede the color. */
    light->radius = radius;
    light->intensity = intensity;
    light->color[0] = red;
    light->color[1] = green;
    light->color[2] = blue;
    light->type = R_LIGHT_TYPE_POINT;
    light->ambient[0] = 0.0f;
    light->ambient[1] = 0.0f;
    light->ambient[2] = 0.0f;
    light->ambient[3] = 1.0f;
    light->diffuse[0] = tr.identityLight * intensity * red;
    light->diffuse[1] = tr.identityLight * intensity * green;
    light->diffuse[2] = tr.identityLight * intensity * blue;
    light->diffuse[3] = 1.0f;
    light->specular[0] = 0.0f;
    light->specular[1] = 0.0f;
    light->specular[2] = 0.0f;
    light->specular[3] = 1.0f;
    light->position[0] = origin[0];
    light->position[1] = origin[1];
    light->position[2] = origin[2];
    light->position[3] = 1.0f;
    light->constantAttenuation =
        R_DYNAMIC_LIGHT_CONSTANT_ATTENUATION;
    light->linearAttenuation = 0.0f;
    light->quadraticAttenuation = 1.0f;
    light->spotExponent = 0.0f;
    light->spotCutoff = 180.0f;
}

/* Source: CoDUOMP.exe 0x004e62c0..0x004e6355.
 * Name and signature: exact same-module Mac symbol RE_AddCoronaToScene and
 * renderer export-table position 23. */
void RE_AddCoronaToScene(const vec3_t origin, float red, float green,
                         float blue, float scale, int32_t id,
                         int32_t flags)
{
    renderer_corona_t *corona;

    if (tr.registered == qfalse ||
        r_numcoronas >= R_MAX_CORONAS) {
        return;
    }

    if (id < 0 || id >= R_CORONA_ID_LIMIT) {
        ri.Printf(R_PRINT_DEVELOPER,
                  "^3added corona with invalid id %i "
                  "(should be >= 0 and < %i)\n",
                  id, R_CORONA_ID_LIMIT);
        return;
    }

    corona =
        &backEndData->coronas[r_numcoronas++];
    corona->origin[0] = origin[0];
    corona->origin[1] = origin[1];
    corona->origin[2] = origin[2];
    corona->color[0] = red;
    corona->color[1] = green;
    corona->color[2] = blue;
    corona->scale = scale;
    corona->id = id;
    corona->flags = flags;
}

/* Source: CoDUOMP.exe 0x004e6360..0x004e679d.
 * Name and signature: exact same-module Mac symbol RE_RenderScene and
 * renderer export-table position 24. Windows machine code proves the complete
 * 0x50-byte input copy, scene-list slices, dynamic-light mode handling,
 * viewport and LOD setup, R_RenderView call, and front-end timing update. */
void RE_RenderScene(const refdef_t *fd)
{
    viewParms_t parms;
    int32_t startTime;
    float lodScale;
    float lodBias;
    float fov;
    float lodRatio;

    if (tr.registered == qfalse)
        return;

    if (glw_state.log_fp != NULL)
        fprintf(glw_state.log_fp, "%s", "====== RE_RenderScene =====\n");

    if (r_norefresh->integer != 0)
        return;

    startTime = ri.Milliseconds();
    if (tr.world == NULL && (fd->rdflags & RDF_NOWORLDMODEL) == 0)
        ri.Error(ERR_DROP, "\x15R_RenderScene: NULL worldmodel");

    /* 0x004e63e0..0x004e648d: twenty individual dword copies. */
    tr.refdef.x = fd->x;
    tr.refdef.y = fd->y;
    tr.refdef.width = fd->width;
    tr.refdef.height = fd->height;
    tr.refdef.fov_x = fd->fov_x;
    tr.refdef.fov_y = fd->fov_y;

    VectorCopy(fd->vieworg, tr.refdef.vieworg);
    VectorCopy(fd->viewaxis[0], tr.refdef.viewaxis[0]);
    VectorCopy(fd->viewaxis[1], tr.refdef.viewaxis[1]);
    VectorCopy(fd->viewaxis[2], tr.refdef.viewaxis[2]);

    tr.refdef.time = fd->time;
    tr.refdef.rdflags = fd->rdflags;

    if ((fd->rdflags & RDF_SKYBOX_PORTAL) != 0)
        skyboxportal = 1;
    /* 0x004e649d..0x004e64be: an if/else store of qtrue/qfalse compiles to
     * the byte load, mask and shift. */
    if (fd->rdflags & RDF_SKYBOX_PORTAL_ACTIVE)
        drawskyboxportal = qtrue;
    else
        drawskyboxportal = qfalse;

    tr.refdef.floatTime = tr.refdef.time * R_TIME_TO_SECONDS;

    tr.refdef.numDrawSurfs = r_firstSceneDrawSurf;
    tr.refdef.drawSurfs = backEndData->drawSurfs;
    tr.refdef.num_entities = r_numentities - r_firstSceneEntity;
    tr.refdef.entities = &backEndData->sceneEntities[r_firstSceneEntity];
    tr.refdef.entitySurfaces = backEndData->entitySurfaces;
    tr.refdef.entitySurfaceCount = 0;

    tr.refdef.num_dlights = r_numdlights - r_firstSceneDlight;
    tr.refdef.entityDlightCount = tr.refdef.num_dlights;
    tr.refdef.dlights = &backEndData->dlights[r_firstSceneDlight];

    tr.refdef.coronaCount = r_numcoronas - r_firstSceneCorona;
    tr.refdef.coronas = &backEndData->coronas[r_firstSceneCorona];

    tr.refdef.numPolys = r_numpolys - r_firstScenePoly;
    tr.refdef.polys = &backEndData->polys[r_firstScenePoly];

    if (r_dynamiclight->integer == 0)
        tr.refdef.entityDlightCount = 0;
    if (r_dynamiclight->integer != 1)
        tr.refdef.num_dlights = 0;
    if (r_dynamiclight->integer == 3)
        ri.Printf(R_PRINT_ALL, "%i dynamic lights in scene\n", tr.refdef.num_dlights);

    memset(&parms, 0, sizeof(parms));
    parms.viewportX = tr.refdef.x;
    parms.viewportY = glConfig.vidHeight - (tr.refdef.y + tr.refdef.height);
    parms.viewportWidth = tr.refdef.width;
    parms.viewportHeight = tr.refdef.height;
    parms.isPortal = qfalse;

    parms.fovX = tr.refdef.fov_x;
    parms.fovY = tr.refdef.fov_y;

    /* 0x004e65ca..0x004e6739: constant-first CRT clamps; the narrower field
     * of view scales the LOD parameters against a 40-degree half angle. */
    lodScale = __min(4.0f, r_lodscale->value);
    lodBias = __min(0.0f, r_lodbias->value);
    fov = parms.fovX <= parms.fovY ? parms.fovX : parms.fovY;
    lodRatio = tan(fov * R_HALF_DEGREES_TO_RADIANS) / tan(R_LOD_REFERENCE_HALF_FOV_RADIANS);
    parms.lodScale = lodRatio * lodScale;
    parms.lodBias = lodRatio * lodBias;

    VectorCopy(fd->vieworg, parms.orientation.origin);
    VectorCopy(fd->viewaxis[0], parms.orientation.axis[0]);
    VectorCopy(fd->viewaxis[1], parms.orientation.axis[1]);
    VectorCopy(fd->viewaxis[2], parms.orientation.axis[2]);

    VectorCopy(fd->vieworg, parms.pvsOrigin);

    R_RenderView(&parms);

    /* the next scene rendered in this frame will tack on after this one */
    r_firstSceneDrawSurf = tr.refdef.numDrawSurfs;
    r_firstSceneEntity = r_numentities;
    r_firstSceneDlight = r_numdlights;
    r_firstScenePoly = r_numpolys;

    tr.frontEndMsec += ri.Milliseconds() - startTime;
}
#endif
