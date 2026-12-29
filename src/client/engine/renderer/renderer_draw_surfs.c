#ifndef RENDERER_DRAW_SURFS_C_DECLS
#define RENDERER_DRAW_SURFS_C_DECLS
#include "reference_client_crt.h"
#include "backend.h"

#include "../client/debug_lines.h"
#include "gl_state.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

enum {
    R_FAST_SORT_CUTOFF = 8,
    R_FAST_SORT_STACK_DEPTH = 30
};

/* Source: CoDUOMP.exe 0x004e67a0..0x004e6827.
 * Name and entity argument: same-module Mac symbol R_GetLodDist. */
/* 0x004e67a0..0x004e6827: float-consistent code generation; the delta,
 * the square root result, the scaled distance and the quotient are each
 * stored as binary32. */
/* 0x0051f800..0x0051fd6b: both debug bodies are float-consistent; every
 * local point, model point and world point is stored and reloaded
 * (0x0051f8b8..0x0051f994, 0x0051fb9e..0x0051fc42), the shape of the inlined
 * /Op q_math transform. */
/* Source: CoDUOMP.exe 0x0051f800..0x0051faca.
 * Name: same-module Mac symbol R_XModelDebugBoxes. Retail inlines
 * DObjMatrixTransformVector43 and MatrixTransformVector for each endpoint and
 * adds the entity origin afterwards (0x0051f8d5..0x0051f994), the same shape as
 * the server bone-box debug routine. */
/* Source: CoDUOMP.exe 0x0051fad0..0x0051fd6b.
 * Name: same-module Mac symbol R_XModelDebugAxes. Each selected bone emits
 * the transformed local X/Y/Z axes at the exact original length of 6.0f. The
 * scaled axis table is stored once before the bone loop (0x0051fad3..
 * 0x0051fb1d); the start point is the constant-folded origin, and the colour
 * is cleared z, y, x, then w (0x0051fb7a..0x0051fb8d). */
/* Source: CoDUOMP.exe 0x004e5640..0x004e5684.
 * Name: same-module Mac symbol shortsort. This is the draw-surface-specific
 * selection sort used for partitions of at most eight entries. Its unsigned
 * sort-word comparison and choice of the first maximum match the PE. */
#define SWAP_DRAW_SURF(a, b) \
    temp = ((int *)(a))[0]; ((int *)(a))[0] = ((int *)(b))[0]; ((int *)(b))[0] = temp; \
    temp = ((int *)(a))[1]; ((int *)(a))[1] = ((int *)(b))[1]; ((int *)(b))[1] = temp;
/* Source: CoDUOMP.exe 0x004e5990..0x004e5aad.
 * including the
 * exact jump and byte tables at 0x004e5ab0/0x004e5ac8.
 * Name: the PE fatal string and same-module Mac symbol R_AddEntitySurfaces.
 * Model types 0..2 select their dedicated surface producers, type 11 is the
 * portal marker, and the remaining accepted types use the fixed entity
 * surface that RB_SurfaceEntity expands according to the current entity. */
/* Entity type 8 reaches the sprite path through retail's case table
 * (0x004e5ac8); it has no recovered name. */
#define R_UNNAMED_SPRITE_ENTITY_TYPE 8
#endif /* RENDERER_DRAW_SURFS_C_DECLS */

#if !defined(RENDERER_DRAW_SURFS_C_PIECE) || RENDERER_DRAW_SURFS_C_PIECE == 1
/* Source data: CoDUOMP.exe 0x005ce958. R_AddEntitySurfaces is its only PE
 * address reference, and RB_SurfaceEntity consumes only this type dword before
 * dispatching through backEnd.currentEntity. External so the comparator can
 * name it: a single-use initialized object has no static-object or
 * record-table identity, and as an unnamed static it was attributed to the
 * neighbouring rendererDpvsInitialSetup. */
renderer_surface_t rendererEntitySurface = {
    R_SURFACE_ENTITY
};

static void shortsort(drawSurf_t *lo, drawSurf_t *hi)
{
    drawSurf_t *p;
    drawSurf_t *max;
    int temp;

    while (hi > lo) {
        max = lo;
        for (p = lo + 1; p <= hi; p++) {
            if (p->sort > max->sort)
                max = p;
        }
        SWAP_DRAW_SURF(max, hi);
        hi--;
    }
}

/* Source: CoDUOMP.exe 0x004e5690..0x004e57c2.
 * Name: same-module Mac symbol qsortFast. The explicit partition stack,
 * middle-element pivot, unsigned comparisons, and strict larger-partition
 * choice preserve the PE's ordering for duplicate sort words. The element
 * width arrives in EBX (Quake III signature). */
static void qsortFast(void *base, unsigned num, unsigned width)
{
    char *lo;
    char *hi;
    char *mid;
    char *loguy;
    char *higuy;
    unsigned size;
    char *lostk[R_FAST_SORT_STACK_DEPTH];
    char *histk[R_FAST_SORT_STACK_DEPTH];
    int stkptr;
    int temp;

    if (num < 2 || width == 0)
        return;

    stkptr = 0;

    lo = base;
    hi = (char *)base + width * (num - 1);

recurse:
    size = (hi - lo) / width + 1;

    if (size <= R_FAST_SORT_CUTOFF) {
        shortsort((drawSurf_t *)lo, (drawSurf_t *)hi);
    } else {
        mid = lo + (size / 2) * width;
        SWAP_DRAW_SURF(mid, lo);

        loguy = lo;
        higuy = hi + width;

        for (;;) {
            do {
                loguy += width;
            } while (loguy <= hi &&
                     ((drawSurf_t *)loguy)->sort <= ((drawSurf_t *)lo)->sort);

            do {
                higuy -= width;
            } while (higuy > lo &&
                     ((drawSurf_t *)higuy)->sort >= ((drawSurf_t *)lo)->sort);

            if (higuy < loguy)
                break;

            SWAP_DRAW_SURF(loguy, higuy);
        }

        SWAP_DRAW_SURF(lo, higuy);

        if (higuy - 1 - lo >= hi - loguy) {
            if (lo + width < higuy) {
                lostk[stkptr] = lo;
                histk[stkptr] = higuy - width;
                ++stkptr;
            }

            if (loguy < hi) {
                lo = loguy;
                goto recurse;
            }
        } else {
            if (loguy < hi) {
                lostk[stkptr] = loguy;
                histk[stkptr] = hi;
                ++stkptr;
            }

            if (lo + width < higuy) {
                hi = higuy - width;
                goto recurse;
            }
        }
    }

    --stkptr;
    if (stkptr >= 0) {
        lo = lostk[stkptr];
        hi = histk[stkptr];
        goto recurse;
    }
}

/* Source: CoDUOMP.exe 0x004e57d0..0x004e5829.
 * Name and source parameter order: same-module Mac symbol R_AddDrawSurf. The
 * sort-word construction is written from the shifts proved by the PE rather
 * than relying on the host layout of drawSurf_t. */
void R_AddDrawSurf(renderer_surface_t *surface, int32_t storageMode,
                   shader_t *shader, uint32_t batchFlag0,
                   uint32_t batchFlag2, uint32_t worldEntity)
{
    if (tr.refdef.numDrawSurfs >= R_MAX_DRAW_SURFS)
        return;

    /* Quake III indexing: 0x004e5812..0x004e5820 reload the array and the
     * count after the sort-key store. */
    tr.refdef.drawSurfs[tr.refdef.numDrawSurfs].sort =
        ((uint32_t)storageMode << R_SORT_STORAGE_SHIFT) |
        ((uint32_t)shader->sortedIndex << R_SORT_SHADER_SHIFT) |
        (batchFlag2 << 2) |
        (worldEntity << 1) |
        tr.shiftedEntityNumber |
        batchFlag0;
    tr.refdef.drawSurfs[tr.refdef.numDrawSurfs].surface = surface;
    tr.refdef.numDrawSurfs++;
}

/* Source: CoDUOMP.exe 0x004e5830..0x004e5885, exporter-gap recovery.
 * Name and parameter order: exact same-module Mac symbol R_DecomposeSort.
 * The PPC stores r3's fields through r4..r8 in the order represented below;
 * the Windows optimizer gives the emitted helper a private register convention
 * and inlines the same extraction into its live callers. */
void R_DecomposeSort(
    uint32_t sort, renderer_static_vertex_memory_source_t *storageMode,
    int32_t *entityNumber, shader_t **shader, uint32_t *batchFlag0,
    uint32_t *batchFlag2)
{
    *storageMode = (renderer_static_vertex_memory_source_t)(
        (sort >> R_SORT_STORAGE_SHIFT) & R_SORT_STORAGE_MASK);
    *entityNumber =
        (int32_t)((sort >> R_SORT_ENTITY_SHIFT) & R_SORT_ENTITY_MASK);
    *shader = tr.sortedShaders[
        (sort >> R_SORT_SHADER_SHIFT) & R_SORT_SHADER_MASK];
    *batchFlag0 = sort & R_SORT_BATCH_FLAG0;
    *batchFlag2 = (sort & R_SORT_BATCH_FLAG2) != 0;

    if ((sort & R_SORT_WORLD_ENTITY) != 0)
        *entityNumber = R_WORLD_ENTITY_NUMBER;
}

/* Source: CoDUOMP.exe 0x004e5890..0x004e5985.
 * Name: same-module Mac symbol R_SortDrawSurfs. Only shaders through the
 * portal sort participate in the portal-view scan; later sorts terminate it. */
void R_SortDrawSurfs(drawSurf_t *drawSurfs, int32_t drawSurfCount)
{
    int32_t drawSurfIndex;

    if (drawSurfCount < 1) {
        R_AddDrawSurfCmd(drawSurfs, drawSurfCount);
        return;
    }

    if (drawSurfCount > R_MAX_DRAW_SURFS)
        drawSurfCount = R_MAX_DRAW_SURFS;

    qsortFast(drawSurfs, drawSurfCount, sizeof(drawSurf_t));

    for (drawSurfIndex = 0;
         drawSurfIndex < drawSurfCount;
         ++drawSurfIndex) {
        const drawSurf_t *drawSurf = &drawSurfs[drawSurfIndex];
        const uint32_t sort = drawSurf->sort;
        int32_t entityNumber =
            (int32_t)((sort >> R_SORT_ENTITY_SHIFT) & R_SORT_ENTITY_MASK);
        shader_t *shader = tr.sortedShaders[
            (sort >> R_SORT_SHADER_SHIFT) & R_SORT_SHADER_MASK];

        if ((sort & R_SORT_WORLD_ENTITY) != 0)
            entityNumber = R_WORLD_ENTITY_NUMBER;

        if (shader->sort > SHADER_SORT_PORTAL)
            break;

        if (shader->sort == SHADER_SORT_BAD) {
            ri.Error(ERR_DROP,
                     "\x15" "Shader '%s'with sort == SS_BAD",
                     shader->name);
        }

        if (shader->sort == SHADER_SORT_PORTAL &&
            R_MirrorViewBySurface(drawSurf, entityNumber) != qfalse &&
            r_portalOnly->integer != 0) {
            return;
        }
    }

    R_AddDrawSurfCmd(drawSurfs, drawSurfCount);
}

void R_AddEntitySurfaces(void)
{
    trRefEntity_t *ent;
    shader_t *shader;

    if (!r_drawentities->integer)
        return;

    for (tr.currentEntityNumber = 0;
         tr.currentEntityNumber < tr.refdef.num_entities;
         tr.currentEntityNumber++) {
        ent = tr.currentEntity =
            &tr.refdef.entities[tr.currentEntityNumber];
        ent->dlightBits = 0;
        tr.shiftedEntityNumber =
            tr.currentEntityNumber << R_SORT_ENTITY_SHIFT;

        /* the weapon model must be handled special -- it is not drawn in
         * mirrors */
        if ((ent->e.renderfx & RF_FIRST_PERSON) && tr.viewParms.isPortal)
            continue;

        switch (ent->e.reType) {
        case RT_PORTALSURFACE:
            break;

        case RT_SPRITE:
        case RT_SPLASH:
        case RT_BEAM:
        case RT_RAIL_CORE:
        case R_UNNAMED_SPRITE_ENTITY_TYPE:
        case RT_RAIL_RINGS:
        case RT_LIGHTNING:
        case RT_ORIENTED_QUAD:
        case RT_LINE:
        case RT_ELECTRICITY:
        case RT_CYLINDER:
            if ((ent->e.renderfx & RF_THIRD_PERSON) && !tr.viewParms.isPortal)
                break;
            shader = R_GetShaderByHandle(ent->e.spriteShaderHandle);
            R_AddDrawSurf(&rendererEntitySurface, tr.defaultStorageMode,
                          shader, 0, 0, 0);
            break;

        case RT_BRUSH_MODEL:
            R_AddBrushModelSurfaces(ent);
            break;

        case RT_MODEL:
            R_AddXModelSurfaces(ent);
            break;

        case RT_STATIC_MODEL:
            R_AddStaticModelSurfaces(ent);
            break;

        default:
            ri.Error(ERR_DROP, "\x15" "R_AddEntitySurfaces: Bad reType");
            break;
        }
    }
}

/* Source: CoDUOMP.exe 0x004e5ae0..0x004e5b21.
 * Name: same-module Mac symbol R_GenerateDrawSurfs. The world pointer guard,
 * front-end producer order, and optional light-visibility debug overlay all
 * follow the PE call sequence. */
void R_GenerateDrawSurfs(void)
{
    R_SetupProjection();

    if (tr.world != NULL && tr.world->cells != NULL)
        R_AddWorldSurfacesDPVS();

    R_AddPolygonSurfaces();
    R_AddEntitySurfaces();

    if (r_vc_makelog->integer != 0)
        R_ShowLightVisCachePoints();
}

/* Source: CoDUOMP.exe 0x004e5b30..0x004e5c68.
 * Name: same-module Mac symbol R_RenderView. The four LOD assignments are the
 * PE-inlined bodies of XModelSetTestLods/XModelSetTestLodDist: using those
 * recovered source functions preserves their exact negative-distance clamps
 * without exposing their private state here. */
void R_RenderView(const viewParms_t *viewParms)
{
    int32_t firstDrawSurf;
    int32_t drawSurfCount;

    if (viewParms->viewportWidth <= 0 || viewParms->viewportHeight <= 0)
        return;

    ++tr.viewCount;
    tr.viewParms = *viewParms;

    tr.viewParms.frameSceneNum = tr.frameSceneNum;
    firstDrawSurf = tr.refdef.numDrawSurfs;
    ++tr.viewCount;
    tr.viewParms.frameCount = tr.frameCount;

    XModelSetTestLods(0, r_highLodDist->value);
    XModelSetTestLods(1, r_mediumLodDist->value);
    XModelSetTestLods(2, r_lowLodDist->value);
    XModelSetTestLodDist(r_lodViewDist->value);

    R_RotateForViewer();
    R_SetupFrustum();
    R_GenerateDrawSurfs();

    drawSurfCount = (int32_t)(
        (uint32_t)tr.refdef.numDrawSurfs - (uint32_t)firstDrawSurf);
    R_SortDrawSurfs(&tr.refdef.drawSurfs[firstDrawSurf],
                    drawSurfCount);
}
#endif

#if !defined(RENDERER_DRAW_SURFS_C_PIECE) || RENDERER_DRAW_SURFS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004e5cf0..0x004e5dad.
 * Name: same-module Mac symbol R_AddPolygonSurfaces. The polygon index is the
 * synthetic entity number, masked to the ten sort-word entity bits, while bit
 * 1 selects the renderer's world entity during back-end expansion. */
void R_AddPolygonSurfaces(void)
{
    int32_t i;
    shader_t *sh;
    srfPoly_t *poly;

    for (i = 0, poly = tr.refdef.polys; i < tr.refdef.numPolys; i++, poly++) {
        tr.currentEntityNumber = i & R_SORT_ENTITY_MASK;
        tr.shiftedEntityNumber =
            (uint32_t)tr.currentEntityNumber << R_SORT_ENTITY_SHIFT;
        sh = R_GetShaderByHandle(poly->hShader);
        R_AddDrawSurf((renderer_surface_t *)poly, tr.defaultStorageMode, sh,
                      0, 0, 1);
    }
}
#endif

#if !defined(RENDERER_DRAW_SURFS_C_PIECE) || RENDERER_DRAW_SURFS_C_PIECE == 3
#pragma optimize("p", on)
float R_GetLodDist(const trRefEntity_t *entity)
{
    volatile float length;
    float lodDistance;

    /* 0x004e67a0..0x004e67f1: the inlined Mac VectorDistance(entity origin, view
     * origin) call (Mac 0x80008..0x80018); its float result is stored, reloaded
     * and stored again before the scale. The call also orders code generation:
     * retail's late math group starts with Q_SwayRand's cos. */
    length = VectorDistance(entity->e.origin, tr.viewParms.orientation.origin);
    lodDistance = length;
    lodDistance = tr.viewParms.lodScale * lodDistance + tr.viewParms.lodBias;
    if (entity->e.nonNormalizedAxes != 0.0f)
        lodDistance /= entity->e.nonNormalizedAxes;
    return lodDistance;
}

#pragma optimize("", on)
#endif

#if !defined(RENDERER_DRAW_SURFS_C_PIECE) || RENDERER_DRAW_SURFS_C_PIECE == 4
/* Source: CoDUOMP.exe 0x004f0080..0x004f00e4.
 * Name: same-module Mac symbol R_AddDrawSurfCmd. The command buffer ends with
 * eight reserved bytes in the original 256 KiB allocation, hence the proved
 * 262136-byte usable limit. */
void R_AddDrawSurfCmd(drawSurf_t *drawSurfs, int32_t drawSurfCount)
{
    drawSurfsCommand_t *command;

    command = R_GetCommandBuffer(sizeof(*command));
    if (command == NULL)
        return;

    command->drawSurfs = drawSurfs;
    command->commandId = RC_DRAW_SURFS;
    command->numDrawSurfs = drawSurfCount;
    command->refdef = tr.refdef;
    command->viewParms = tr.viewParms;
}
#endif

#if !defined(RENDERER_DRAW_SURFS_C_PIECE) || RENDERER_DRAW_SURFS_C_PIECE == 5
/* Source: CoDUOMP.exe 0x0050ef60..0x0050efce.
 * Name and record roles: same-module Mac symbol R_AddWorldSurfaceNoCull. For
 * surface kinds below 24 the PE has inlined R_DlightSurface's proved result
 * of zero; kinds 24 and above retain only lights overlapping their bounds. */
void R_AddWorldSurfaceNoCull(msurface_t *worldSurface,
                             uint32_t dlightBits)
{
    renderer_surface_t *surface = worldSurface->data;

    worldSurface->viewCount = tr.viewCount;

    /* 0x0050ef72 tests the surface kind before the light mask; each arm
     * tests the mask on its own and the low kinds clear it (0x0050efb0). */
    if (surface->surfaceType >= R_SURFACE_INDEXED_POSITION_FIRST) {
        renderer_lit_surface_t *litSurface =
            (renderer_lit_surface_t *)surface;

        if (dlightBits != 0) {
            dlightBits = R_CullDlightsForBox(
                litSurface->bounds[0], litSurface->bounds[1], dlightBits);
            litSurface->dlightBits = dlightBits;
            dlightBits = dlightBits != 0;
        }
        R_AddDrawSurf(worldSurface->data, litSurface->storageMode,
                      worldSurface->shader, dlightBits, 0, 0);
    } else {
        if (dlightBits != 0)
            dlightBits = 0;
        R_AddDrawSurf(surface, tr.defaultStorageMode,
                      worldSurface->shader, dlightBits, 0, 0);
    }
}
#endif

#if !defined(RENDERER_DRAW_SURFS_C_PIECE) || RENDERER_DRAW_SURFS_C_PIECE == 6
/* Source: CoDUOMP.exe 0x0051ca00..0x0051ca25.
 * Exact source name is absent from the Mac symbol set; the role-proven name
 * describes the separately emitted helper that LTCG inlines into
 * R_AddWorldSurface. Only lit world-surface kinds have the bounds prefix. */
qboolean R_CullWorldSurface(const renderer_surface_t *surface)
{
    const renderer_lit_surface_t *litSurface;

    if (r_nocull->integer != 0 ||
        surface->surfaceType < R_SURFACE_INDEXED_POSITION_FIRST) {
        return qfalse;
    }

    litSurface =
        (const renderer_lit_surface_t *)surface;
    return R_CullLocalBox(litSurface->bounds) == CULL_OUT;
}
#endif

#if !defined(RENDERER_DRAW_SURFS_C_PIECE) || RENDERER_DRAW_SURFS_C_PIECE == 7
/* Source: CoDUOMP.exe 0x0051cd40..0x0051cdd6.
 * Exact source name is absent from the Mac symbol set; this is the proved
 * culled counterpart to R_AddWorldSurfaceNoCull. The Windows body inlines
 * R_CullWorldSurface and R_DlightSurface and retains the original input-mask
 * boolean as the draw-surface batch flag. */
void R_AddWorldSurface(msurface_t *worldSurface,
                       uint32_t dlightBits)
{
    if (worldSurface->viewCount == tr.viewCount)
        return;
    worldSurface->viewCount = tr.viewCount;

    if (R_CullWorldSurface(worldSurface->data) != qfalse)
        return;

    if (dlightBits != 0) {
        dlightBits = R_DlightSurface(worldSurface, dlightBits);
        dlightBits = dlightBits != 0;
    }

    /* 0x0051cda4 reloads the surface after the dynamic-light update; the
     * two storage choices are separate calls (0x0051cdb8, 0x0051cdcc). */
    if (worldSurface->data->surfaceType >= R_SURFACE_INDEXED_POSITION_FIRST) {
        R_AddDrawSurf(worldSurface->data,
                      ((renderer_lit_surface_t *)worldSurface->data)
                          ->storageMode,
                      worldSurface->shader, dlightBits, 0, 0);
    } else {
        R_AddDrawSurf(worldSurface->data, tr.defaultStorageMode,
                      worldSurface->shader, dlightBits, 0, 0);
    }
}

/* Source: CoDUOMP.exe 0x0051cde0..0x0051ce58.
 * Name and model lookup: same-module Mac symbols R_AddBrushModelSurfaces and
 * R_GetModelByHandle. The latter is a direct model-registry array lookup and
 * is inlined by the Windows compiler. */
void R_AddBrushModelSurfaces(trRefEntity_t *entity)
{
    bmodel_t *bmodel;
    int32_t surfaceIndex;

    if (entity->cullState == CULL_OUT ||
        r_drawBModels->integer == 0) {
        return;
    }

    R_RotateForModelEntity(entity, &tr.viewParms, &tr.orientation);
    bmodel = tr.models[entity->e.hModel]->bmodel;
    R_DlightBmodel(bmodel);

    for (surfaceIndex = 0;
         surfaceIndex < bmodel->numSurfaces;
         ++surfaceIndex) {
        R_AddWorldSurfaceNoCull(&bmodel->firstSurface[surfaceIndex],
                                tr.currentEntity->dlightBits);
    }
}
#endif

#if !defined(RENDERER_DRAW_SURFS_C_PIECE) || RENDERER_DRAW_SURFS_C_PIECE == 8
/* Source: CoDUOMP.exe 0x0051ced0..0x0051cff1.
 * Exact source name is absent from the Mac symbol set. The behavior-proven
 * name distinguishes this unreferenced all-surfaces path from
 * R_AddWorldSurfacesDPVS: it disables world dynamic lights, submits every
 * world surface through R_AddWorldSurface, then installs every static model
 * linked from every world cell once per view. */
void R_AddWorldSurfaces(void)
{
    int32_t surfaceIndex;
    int32_t cellIndex;
    renderer_world_cell_t *cell;
    renderer_cell_model_link_t *link;

    if (r_drawworld->integer == 0 ||
        (tr.refdef.rdflags & RDF_NOWORLDMODEL) != 0) {
        return;
    }

    tr.currentEntityNumber = R_WORLD_ENTITY_NUMBER;
    tr.shiftedEntityNumber =
        (uint32_t)R_WORLD_ENTITY_NUMBER << R_SORT_ENTITY_SHIFT;
    tr.refdef.num_dlights = 0;

    for (surfaceIndex = 0;
         surfaceIndex < tr.world->numsurfaces;
         ++surfaceIndex) {
        R_AddWorldSurface(&tr.world->surfaces[surfaceIndex], 0);
    }

    cell = tr.world->cells;
    for (cellIndex = 0; cellIndex < tr.world->cellCount; ++cellIndex, ++cell) {
        for (link = cell->modelLinks; link != NULL; link = link->next) {
            if (link->model->viewCount == tr.viewCount)
                continue;

            link->model->viewCount = tr.viewCount;
            RE_AddRefEntityToScene(&link->model->entity, link->model);
        }
    }
}
#endif

#if !defined(RENDERER_DRAW_SURFS_C_PIECE) || RENDERER_DRAW_SURFS_C_PIECE == 9
/* Source: CoDUOMP.exe 0x0051f590..0x0051f5ac.
 * Name: exact same-module Mac symbol R_CullModel. Disabling XModel drawing
 * deliberately reports CULL_OUT; otherwise DPVS supplied the stored result. */
cull_result_t R_CullModel(const trRefEntity_t *entity)
{
    return r_drawXModels->integer == 0
        ? CULL_OUT
        : entity->cullState;
}

/* Source: CoDUOMP.exe 0x0051f5b0..0x0051f6ce.
 * Name and five-argument source order: same-module Mac symbol
 * R_AddEntityDrawSurf. The surface-type choices match the seven
 * RB_SurfaceXModel* symbols in the Mac renderer. */
void R_AddEntityDrawSurf(trRefEntity_t *entity, DObj *obj,
                         XSurface *surface, shader_t *shader,
                         int32_t modelIndex)
{
    int32_t storageMode = tr.defaultStorageMode;
    renderer_entity_surface_t *entitySurface =
        &tr.refdef.entitySurfaces[tr.refdef.entitySurfaceCount];

    if (XSurfaceGetBoneIndex(surface) == -1) {
        entitySurface->base.surfaceType = sysSseSupported != qfalse
            ? R_SURFACE_XMODEL_WEIGHT_SSE
            : R_SURFACE_XMODEL_WEIGHT;
    } else {
        entitySurface->base.surfaceType = sysSseSupported != qfalse
            ? R_SURFACE_XMODEL_RIGID_SSE
            : R_SURFACE_XMODEL_RIGID;

        if ((shader->surfaceFlags &
             SHADER_XMODEL_OPTIMIZATION_BLOCK_MASK) == 0) {
            if (surface->optimizedDataARB != NULL) {
                entitySurface->base.surfaceType =
                    R_SURFACE_XMODEL_RIGID_ARB;
                /* 0x0051f606 rereads the default storage after the type
                 * store on this path only. */
                storageMode = tr.defaultStorageMode;
            } else if (surface->optimizedDataNV != NULL) {
                entitySurface->base.surfaceType =
                    R_SURFACE_XMODEL_RIGID_NV;
                storageMode = surface->optimizedDataNV->memorySource;
            } else if (surface->optimizedDataATI != NULL) {
                entitySurface->base.surfaceType =
                    R_SURFACE_XMODEL_RIGID_ATI;
                storageMode = surface->optimizedDataATI->memorySource;
            }
        }
    }

    entitySurface->obj = obj;
    entitySurface->surface = surface;
    entitySurface->modelIndex = modelIndex;
    R_AddDrawSurf(&entitySurface->base, storageMode, shader, 0, 1, 0);
    ++tr.refdef.entitySurfaceCount;

    if (r_shadows->integer == 2 &&
        (entity->e.renderfx & RF_DOBJ_MODEL) != 0) {
        R_AddDrawSurf(&entitySurface->base, storageMode,
                      tr.stencilShadowShader, 0, 0, 0);
        /* 0x0051f6bb..0x0051f6c6 advances the surface count again. */
        ++tr.refdef.entitySurfaceCount;
    }
}

/* Source: CoDUOMP.exe 0x0051f6d0..0x0051f6eb.
 * Name and two-argument signature: exact same-module Mac symbol
 * R_DObjGetSurfIndex. The Windows compiler also inlines this body into
 * R_AddXModelSurfaces at 0x0051ffb7 and 0x00520159. */
int32_t R_DObjGetSurfIndex(const DObj *obj, int32_t modelIndex)
{
    /* 0x0051f6d0 loads the index once into CX: the int compare and return
     * use MOVSX EAX,CX and the negated CX is pushed as the short argument. */
    short surfaceModelIndex = obj->modelIndices[modelIndex];
    int32_t surfaceIndex = surfaceModelIndex;

    if (surfaceIndex >= 0)
        return surfaceIndex;
    return (short)ri.CG_GetGameModel(-surfaceModelIndex);
}
#endif

#if !defined(RENDERER_DRAW_SURFS_C_PIECE) || RENDERER_DRAW_SURFS_C_PIECE == 10
/* Source: CoDUOMP.exe 0x005cec58..0x005ced77. The original table contains
 * one min/max selector for each axis of both endpoints of all 12 edges.
 * External so the comparator can name it: as an unnamed function-local
 * static it was attributed to the neighbouring rendererDpvsInitialSetup once
 * R_XModelDebugBoxes matched. */
int32_t rendererBoxCornerSelectors[12][2][3] = {
    {{0, 0, 0}, {1, 0, 0}}, {{0, 0, 0}, {0, 1, 0}},
    {{1, 1, 0}, {1, 0, 0}}, {{1, 1, 0}, {0, 1, 0}},
    {{0, 0, 1}, {1, 0, 1}}, {{0, 0, 1}, {0, 1, 1}},
    {{1, 1, 1}, {1, 0, 1}}, {{1, 1, 1}, {0, 1, 1}},
    {{0, 0, 0}, {0, 0, 1}}, {{1, 0, 0}, {1, 0, 1}},
    {{0, 1, 0}, {0, 1, 1}}, {{1, 1, 0}, {1, 1, 1}}
};

#pragma optimize("p", on)
void R_XModelDebugBoxes(trRefEntity_t *entity,
                        const uint32_t *partBits)
{
    DObj *obj;
    XModelPartColl **partCollisions;
    DObjSkelMat *boneMatrices;
    vec4_t color;
    int32_t boneCount;
    int32_t boneIndex;
    int32_t edgeIndex;
    const XModelPartColl *collision;
    const int32_t (*corner)[3];
    vec3_t localPoint;
    vec3_t modelPoint;
    vec3_t start;
    vec3_t end;
    const float *origin = entity->e.origin;

    /* 0x0051f80b..0x0051f836: the DObj is re-read through the entity after
     * DObjGetBoneInfo. */
    obj = entity->e.dobj;
    boneCount = DObjNumBones(obj);
    partCollisions = CODUO_ALLOCA(boneCount * sizeof(*partCollisions));
    DObjGetBoneInfo(obj, partCollisions);
    boneMatrices = DObjGetMatrixArray(entity->e.dobj, 0);
    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = 0.0f;

    /* 0x0051faa6..0x0051fab8: the part-collision pointer advances with the
     * bone index; the DObj stays in EBX for DObjGetBoneInfo. */
    for (boneIndex = 0; boneIndex < boneCount; boneIndex++, partCollisions++) {
        if ((((const char *)partBits)[boneIndex >> 3] & (1 << (boneIndex & 7))) == 0)
            continue;

        collision = *partCollisions;
        corner = rendererBoxCornerSelectors[0];
        for (edgeIndex = 0; edgeIndex < 12; edgeIndex++) {
            localPoint[0] = (&collision->mins)[(*corner)[0]][0];
            localPoint[1] = (&collision->mins)[(*corner)[1]][1];
            localPoint[2] = (&collision->mins)[(*corner)[2]][2];
            corner++;
            DObjMatrixTransformVector43(localPoint, &boneMatrices[boneIndex], modelPoint);
            MatrixTransformVector(modelPoint, entity->e.axis, start);
            /* 0x0051f97c..0x0051f994: the start point is offset through a
             * pointer, and both offsets read the origin through the pointer
             * local named first; with those symbol numbers the inlined
             * transforms' products and sums take retail's operand order
             * (0x0051f99d..0x0051f9d4, 0x0051fa40..0x0051fa59). */
            {
                float *world = start;

                world[0] = world[0] + origin[0];
                world[1] = world[1] + origin[1];
                world[2] = world[2] + origin[2];
            }

            localPoint[0] = (&collision->mins)[(*corner)[0]][0];
            localPoint[1] = (&collision->mins)[(*corner)[1]][1];
            localPoint[2] = (&collision->mins)[(*corner)[2]][2];
            corner++;
            DObjMatrixTransformVector43(localPoint, &boneMatrices[boneIndex], modelPoint);
            MatrixTransformVector(modelPoint, entity->e.axis, end);
            end[0] = end[0] + origin[0];
            end[1] = end[1] + origin[1];
            end[2] = end[2] + origin[2];

            CL_AddDebugLine(start, end, color, qfalse, 0, qfalse);
        }
    }
}

void R_XModelDebugAxes(trRefEntity_t *entity,
                       const uint32_t *partBits)
{
    vec3_t axisEnds[3] = {
        {6.0f, 0.0f, 0.0f}, {0.0f, 6.0f, 0.0f}, {0.0f, 0.0f, 6.0f}
    };
    DObj *obj = entity->e.dobj;
    int32_t boneCount = obj->boneCount;
    DObjSkelMat *boneMatrices = DObjGetMatrixArray(obj, 0);
    int32_t boneIndex;
    int32_t axisIndex;
    vec3_t modelPoint;
    vec3_t start;
    vec3_t end;
    vec4_t color;

    for (boneIndex = 0; boneIndex < boneCount; boneIndex++) {
        if ((((const char *)partBits)[boneIndex >> 3] & (1 << (boneIndex & 7))) == 0)
            continue;

        for (axisIndex = 0; axisIndex < 3; axisIndex++) {
            color[0] = color[1] = color[2] = 0.0f;
            color[3] = 0.0f;
            color[axisIndex] = 1.0f;

            DObjMatrixTransformVector43(vec3_origin, &boneMatrices[boneIndex], modelPoint);
            MatrixTransformVector(modelPoint, entity->e.axis, start);
            start[0] = start[0] + entity->e.origin[0];
            start[1] = start[1] + entity->e.origin[1];
            start[2] = start[2] + entity->e.origin[2];

            DObjMatrixTransformVector43(axisEnds[axisIndex], &boneMatrices[boneIndex], modelPoint);
            MatrixTransformVector(modelPoint, entity->e.axis, end);
            end[0] = end[0] + entity->e.origin[0];
            end[1] = end[1] + entity->e.origin[1];
            end[2] = end[2] + entity->e.origin[2];

            CL_AddDebugLine(start, end, color, qfalse, 0, qfalse);
        }
    }
}

/* Source: CoDUOMP.exe 0x0051fd70..0x0051fe2f.
 * Name and the boxes/axes command modes: same-module Mac symbol
 * R_XModelDebug and its two named callees. */
#pragma optimize("", on)
void R_XModelDebug(trRefEntity_t *entity, const uint32_t *partBits)
{
    qboolean drewBoxes = qfalse;
    qboolean drawAxes;

    /* 0x0051fd81..0x0051fde0 call the CRT stricmp (0x0057e52f). The axes
     * call falls through to its own return and the help text is the else
     * arm (0x0051fdf8). */
    if (stricmp(r_xdebug->string, "boxes") == 0 ||
        stricmp(r_xdebug->string, "both") == 0) {
        drewBoxes = qtrue;
        R_XModelDebugBoxes(entity, partBits);
    }

    /* A named axes test gives retail's layout: the axes call falls
     * through (0x0051fdec) and the help text is the jumped-to arm. */
    drawAxes = stricmp(r_xdebug->string, "axes") == 0 ||
               stricmp(r_xdebug->string, "both") == 0;
    if (drawAxes) {
        R_XModelDebugAxes(entity, partBits);
    } else if (drewBoxes == qfalse) {
        Cvar_Set("r_xdebug", "");
        Com_Printf("boxes - show bounding boxes\n");
        Com_Printf("axes - show axes\n");
        Com_Printf("both - show bounding boxes and axes\n");
    }
}

/* Source: CoDUOMP.exe 0x0051fe30..0x0052028b.
 * Name and source structure: same-module Mac R_AddXModelSurfaces. Windows
 * inlines R_CullModel, R_DObjGetSurfIndex, R_GetShaderByHandle, and the first
 * DObjBad test; their exact data dependencies remain explicit below. */
void R_AddXModelSurfaces(trRefEntity_t *entity)
{
    DObj *obj;
    int32_t modelCount;
    int32_t *lodIndices;
    uint32_t partBits[DOBJ_PART_BITSET_WORD_COUNT];
    dobj_surface_ref_t *surfaceRefs;
    float lodDistance;
    int32_t surfaceCount;
    int32_t triangleCount;
    int32_t vertexCount;
    qboolean needsLighting;
    qboolean thirdPersonOnly;
    int32_t modelIndex;
    int32_t surfaceRefIndex;
    int32_t surfaceModelIndex;

    /* 0x0051ffda..0x0051fff2: the dead initializer gives surfaceModelIndex
     * its early front-end number, so lodIndices[modelIndex] outranks the
     * inlined model-table load and is evaluated first. */
    surfaceModelIndex = 0;

    /* 0x0051fe3b..0x0051fe69: the third-person flag is settled first; the
     * DObj is loaded with the cull test and the counters are cleared just
     * before the surface loop (0x0051ff97..0x0051ffa1). */
    thirdPersonOnly =
        (entity->e.renderfx & RF_THIRD_PERSON) != 0 &&
        tr.viewParms.isPortal == qfalse;
    obj = entity->e.dobj;

    if (R_CullModel(entity) == CULL_OUT) {
        return;
    }

    modelCount = DObjGetNumModels(obj);
    /* 0x0051fe83 and 0x0051ff17 allocate both arrays unconditionally. */
    lodIndices = CODUO_ALLOCA(modelCount * sizeof(*lodIndices));
    lodDistance = R_GetLodDist(entity);
    for (modelIndex = 0;
         modelIndex < modelCount; ++modelIndex) {
        lodIndices[modelIndex] =
            DObjGetLodForDist(obj, modelIndex, lodDistance);
    }

    surfaceCount = DObjGetNumSurfaces(obj, lodIndices);
    /* Each accepted model surface owns one entity-surface record. Its
     * optional stencil shadow draw references that same record. */
    if (tr.refdef.entitySurfaceCount + surfaceCount >
        R_MAX_ENTITY_SURFACES) {
        if (com_developer->integer != 0)
            ri.Printf(R_PRINT_ALL, "WARNING: MAX_ENTSURFS exceeded\n");
        return;
    }

    surfaceRefs = CODUO_ALLOCA(surfaceCount * sizeof(*surfaceRefs));
    DObjGetSurfaces(obj, surfaceRefs, partBits, lodIndices);

    if (entity->e.owner != NULL) {
        DObjCompleteHierarchyBits(obj, partBits);
        ri.CG_DObjCalcPose(entity->e.owner, obj, partBits);
    }

    if (DObjBad(obj) != qfalse) {
        if (com_developer->integer == 0)
            return;
        (void)DObjBad(obj);
        R_XModelDebugBoxes(entity, partBits);
        R_XModelDebugAxes(entity, partBits);
        return;
    }

    needsLighting = qfalse;
    triangleCount = 0;
    vertexCount = 0;
    for (surfaceRefIndex = 0;
         surfaceRefIndex < surfaceCount; ++surfaceRefIndex) {
        const dobj_surface_ref_t *surfaceRef =
            &surfaceRefs[surfaceRefIndex];
        int32_t lodIndex;
        int32_t shaderHandle;
        shader_t *shader;
        XSurface *surface;

        /* 0x0051ffb0..0x0051fff2: the model index stays in EDI across the
         * game-model callback for the shader-handle lookup. */
        modelIndex = surfaceRef->modelIndex;
        surfaceModelIndex = R_DObjGetSurfIndex(obj, modelIndex);
        if (surfaceModelIndex == 0)
            continue;

        lodIndex = lodIndices[modelIndex];
        shaderHandle = R_GetModelByHandle(surfaceModelIndex)->shaderHandles[lodIndex][surfaceRef->surfaceIndex];
        shader = R_GetShaderByHandle(shaderHandle);

        if ((shader->lightingFlags & SHADER_LIGHTING_ENTITY_MASK) != 0)
            needsLighting = qtrue;

        if (thirdPersonOnly != qfalse)
            continue;

        surface = DObjGetSurface(
            obj, surfaceRef->modelIndex, surfaceRef->surfaceIndex,
            lodIndices);
        R_AddEntityDrawSurf(entity, obj, surface, shader,
                            surfaceRef->modelIndex);
        triangleCount += surface->triangleCount;
        vertexCount += surface->vertexCount;
    }

    /* 0x005200d2..0x0052012f: each counter cvar is tested before the
     * depth-range flags, as in R_AddStaticModelSurfaces. */
    if (r_showtricounts->integer != 0 &&
        (entity->e.renderfx & RF_DEPTH_RANGE_FLAGS) == 0) {
        /* 0x005200e8..0x00520115: each arm pushes its own count into the
         * shared va/R_AddScaledDebugString tail. */
        if (r_showtricounts->integer == 2)
            R_AddScaledDebugString(entity->e.origin, colorWhite, va("%i", vertexCount));
        else
            R_AddScaledDebugString(entity->e.origin, colorWhite, va("%i", triangleCount));
    } else if (r_showsurfcounts->integer != 0 &&
               (entity->e.renderfx & RF_DEPTH_RANGE_FLAGS) == 0) {
        int32_t uniqueShaderCount = 1;
        int32_t currentIndex;

        /* 0x00520150..0x00520214: the current reference's model index and
         * shader-handle table are held; both handle words are re-read for
         * every comparison. */
        for (currentIndex = 1;
             currentIndex < surfaceCount; ++currentIndex) {
            const dobj_surface_ref_t *currentRef =
                &surfaceRefs[currentIndex];
            int32_t currentModel = currentRef->modelIndex;
            int32_t currentModelIndex =
                R_DObjGetSurfIndex(obj, currentModel);
            uint16_t **currentShaderHandles;
            int32_t previousIndex;

            if (currentModelIndex == 0)
                continue;

            currentShaderHandles =
                R_GetModelByHandle(currentModelIndex)->shaderHandles;
            for (previousIndex = 0;
                 previousIndex < currentIndex; ++previousIndex) {
                const dobj_surface_ref_t *previousRef =
                    &surfaceRefs[previousIndex];
                int32_t previousModel = previousRef->modelIndex;
                int32_t previousModelIndex =
                    R_DObjGetSurfIndex(obj, previousModel);

                if (previousModelIndex == 0)
                    continue;

                if (currentShaderHandles[lodIndices[currentModel]][currentRef->surfaceIndex] ==
                    R_GetModelByHandle(previousModelIndex)->shaderHandles[lodIndices[previousModel]][previousRef->surfaceIndex])
                    break;
            }
            if (currentIndex == previousIndex)
                ++uniqueShaderCount;
        }

        R_AddScaledDebugString(
            entity->e.origin, colorWhite,
            va("%i/%i", uniqueShaderCount, surfaceCount));
    }

    if (r_xdebug->string[0] != '\0')
        R_XModelDebug(entity, partBits);

    if ((thirdPersonOnly == qfalse || r_shadows->integer > 1) &&
        needsLighting != qfalse) {
        R_SetupEntityLighting(&tr.refdef, entity);
    }
}
#endif
