#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"

/* Source: CoDUOMP.exe 0x004bec70..0x004bf1f0.
 *
 * Name: same-module Mac symbol RB_RenderDrawSurfList.
 *
 * The Windows sort word is proved directly by the shifts and masks at
 * 0x004becfb..0x004bed2c: shader[29:18], storage[31:30], entity[17:8],
 * two batch-separation bits at 0 and 2, and bit 1 selecting the renderer's
 * world entity. The four-entry depth-range behavior is proved by the jump and
 * byte tables at 0x004bf1f4..0x004bf21c. */
void RB_RenderDrawSurfList(const drawSurf_t *drawSurfs,
                           int32_t drawSurfCount)
{
    shader_t *shader, *oldShader;
    int32_t entityNum, oldEntityNum;
    renderer_static_vertex_memory_source_t storageMode, oldStorageMode;
    uint32_t batchFlag0, oldBatchFlag0;
    uint32_t batchFlag2, oldBatchFlag2;
    uint32_t depthRange, oldDepthRange;
    uint32_t shaderFlagChanges;
    int32_t i;
    const drawSurf_t *drawSurf;
    uint32_t oldSort;
    float originalTime;

    /* save original time for entity shader offsets */
    originalTime = backEnd.refdef.floatTime;

    RB_BeginDrawingView();

    /* draw everything; retail 0x004bec8d..0x004becc0 stores in this order */
    oldStorageMode = R_STATIC_VERTEX_MEMORY_NONE;
    oldEntityNum = -1;
    backEnd.currentEntity = &tr.worldEntity;
    oldShader = NULL;
    oldDepthRange = 0;
    oldBatchFlag0 = 0;
    oldSort = UINT32_MAX;
    depthRange = 0;
    shaderFlagChanges = 0;
    oldBatchFlag2 = UINT32_MAX;

    backEnd.pc.surfaceCount += drawSurfCount;

    for (i = 0, drawSurf = drawSurfs; i < drawSurfCount; i++, drawSurf++) {
        if (drawSurf->sort == oldSort) {
            /* fast path, same as previous sort */
            rb_surfaceTable[drawSurf->surface->surfaceType](drawSurf->surface);
            continue;
        }
        oldSort = drawSurf->sort;
        R_DecomposeSort(drawSurf->sort, &storageMode, &entityNum, &shader, &batchFlag0, &batchFlag2);

        /* change the tess parameters if needed; a mergable shader keeps
         * batching across entity changes */
        if (shader != oldShader || storageMode != oldStorageMode ||
            batchFlag0 != oldBatchFlag0 || batchFlag2 != oldBatchFlag2 ||
            (entityNum != oldEntityNum && !(shader->flags & SHADER_FLAG_ENTITY_MERGABLE))) {
            if (oldShader != NULL) {
                RB_EndSurface();
                shaderFlagChanges = shader->flags ^ oldShader->flags;
            }

            if (entityNum != R_WORLD_ENTITY_NUMBER)
                backEnd.currentEntity = &backEnd.refdef.entities[entityNum];
            else
                backEnd.currentEntity = &tr.worldEntity;

            RB_SelectStorage(storageMode);

            RB_BeginSurface(shader, R_DYNAMIC_TESS_STORAGE);
            oldShader = shader;
            oldBatchFlag0 = batchFlag0;
            oldBatchFlag2 = batchFlag2;
            oldStorageMode = storageMode;
        }

        /* change the modelview matrix if needed */
        if (entityNum != oldEntityNum) {
            depthRange = 0;

            if (entityNum != R_WORLD_ENTITY_NUMBER) {
                backEnd.currentEntity = &backEnd.refdef.entities[entityNum];
                backEnd.refdef.floatTime = originalTime - backEnd.currentEntity->e.shaderTime;
                /* we have to reset the shaderTime as well otherwise image
                 * animations start from the wrong frame */
                tess.shaderTime = backEnd.refdef.floatTime - tess.shader->timeOffset;

                /* set up the transformation matrix (Mac calls R_RotateForEntity at both sites; that call form inverts
                 * retail's block order here, 26 rows) */
                if (tess.shader->flags & SHADER_FLAG_ENTITY_MERGABLE) {
                    backEnd.orientation = backEnd.viewParms.world;
                } else {
                    if (backEnd.currentEntity->e.reType != RT_MODEL && backEnd.currentEntity->e.reType != RT_STATIC_MODEL && backEnd.currentEntity->e.reType != RT_BRUSH_MODEL)
                        backEnd.orientation = backEnd.viewParms.world;
                    else
                        R_RotateForModelEntity(backEnd.currentEntity, &backEnd.viewParms, &backEnd.orientation);
                }

                /* set up the dynamic lighting if needed */
                if (backEnd.currentEntity->dlightBits)
                    R_TransformDlights(backEnd.refdef.entityDlightCount, backEnd.refdef.dlights, &backEnd.orientation);

                depthRange = backEnd.currentEntity->e.renderfx & RF_DEPTH_RANGE_FLAGS;

                /* 0x004beec6: hardware lights only for non-world
                 * entities; the world arm normalizes with target 0. */
                if (tess.shader->lightingFlags & SHADER_LIGHTING_ENTITY_MASK) {
                    RB_EnableHWLights();
                    GL_Normalize(backEnd.currentEntity->normalizationTarget);
                } else {
                    GL_Normalize(0);
                }
            } else {
                backEnd.refdef.floatTime = originalTime;
                backEnd.currentEntity = &tr.worldEntity;
                backEnd.orientation = backEnd.viewParms.world;
                tess.shaderTime = originalTime - tess.shader->timeOffset;
                R_TransformDlights(backEnd.refdef.num_dlights, backEnd.refdef.dlights, &backEnd.orientation);
                GL_Normalize(0);
            }

            qglLoadMatrixf(backEnd.orientation.modelMatrix);

            /* change depthrange if needed */
            if (oldDepthRange != depthRange) {
                /* Retail 0x004befb6..0x004beffd: each arm loads its far
                 * value and shares one qglDepthRange tail; the masked value
                 * has no other arm, so the default skips the call. */
                switch (depthRange) {
                case 0:
                    qglDepthRange(0.0, 1.0);
                    break;
                case RF_DEPTHHACK:
                    qglMatrixMode(GL_PROJECTION);
                    qglLoadMatrixf(backEnd.viewParms.depthHackProjectionMatrix);
                    qglMatrixMode(GL_MODELVIEW);
                    qglDepthRange(0.0, 0.20000000298023224);
                    break;
                case RF_CROSSHAIR:
                case RF_DEPTHHACK | RF_CROSSHAIR:
                    qglDepthRange(0.0, 0.5);
                    break;
                }

                if (oldDepthRange == RF_DEPTHHACK) {
                    qglMatrixMode(GL_PROJECTION);
                    qglLoadMatrixf(backEnd.viewParms.projectionMatrix);
                    qglMatrixMode(GL_MODELVIEW);
                }
                oldDepthRange = depthRange;
            }

            oldEntityNum = entityNum;
        } else {
            if (tess.shader->lightingFlags & SHADER_LIGHTING_ENTITY_MASK) {
                if (RB_EnableHWLights())
                    qglLoadMatrixf(backEnd.orientation.modelMatrix);
                GL_Normalize(backEnd.currentEntity->normalizationTarget);
            } else {
                GL_Normalize(0);
            }

            if (entityNum != R_WORLD_ENTITY_NUMBER && (shaderFlagChanges & SHADER_FLAG_ENTITY_MERGABLE)) {
                if (tess.shader->flags & SHADER_FLAG_ENTITY_MERGABLE) {
                    backEnd.orientation = backEnd.viewParms.world;
                } else {
                    if (backEnd.currentEntity->e.reType != RT_MODEL && backEnd.currentEntity->e.reType != RT_STATIC_MODEL && backEnd.currentEntity->e.reType != RT_BRUSH_MODEL)
                        backEnd.orientation = backEnd.viewParms.world;
                    else
                        R_RotateForModelEntity(backEnd.currentEntity, &backEnd.viewParms, &backEnd.orientation);
                }
                qglLoadMatrixf(backEnd.orientation.modelMatrix);
            }
        }

        /* add the triangles for this surface */
        rb_surfaceTable[drawSurf->surface->surfaceType](drawSurf->surface);
    }

    /* draw the contents of the last shader batch */
    if (oldShader != NULL)
        RB_EndSurface();

    RB_SelectStorage(tr.defaultStorageMode);

    /* go back to the world modelview matrix */
    backEnd.refdef.floatTime = originalTime;
    backEnd.currentEntity = &tr.worldEntity;
    backEnd.orientation = backEnd.viewParms.world;
    R_TransformDlights(backEnd.refdef.num_dlights, backEnd.refdef.dlights, &backEnd.orientation);
    qglLoadMatrixf(backEnd.viewParms.world.modelMatrix);
    if (depthRange)
        qglDepthRange(0.0, 1.0);

    RB_ShadowFinish();
    RB_RenderFlares();
}
