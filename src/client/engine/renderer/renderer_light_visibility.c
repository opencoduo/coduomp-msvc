#ifndef RENDERER_LIGHT_VISIBILITY_C_DECLS
#define RENDERER_LIGHT_VISIBILITY_C_DECLS
#include "backend.h"

#include "../math/vector_math.h"
#include "math/q_math.h"
#include "../physics/cm_trace.h"
#include "../system_fatal.h"
#include "gl_state.h"
#include "qcommon/q_memory.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum {
    REVERSE_BITS_TABLE_SIZE = UINT8_MAX + 1,
    LIGHT_CACHE_TRACE_CONTENTS = 0x2001,
    LIGHT_CACHE_SKY_VISIBLE = 2,
    LIGHT_VIS_DIFFUSE_SUN_BIT = 0x8000,
    DIFFUSE_SUN_WIDE_SAMPLE_MAX_STEPS = 3,
    LIGHT_VIS_GRID_X_MASK = 0x3ff,
    LIGHT_VIS_CLUSTER_MASK = 0xfff,
    LIGHT_VIS_BUCKET_MASK = 0x1fff,
    LIGHT_VIS_GRID_Y_HASH_FACTOR = 0x0c41,
    LIGHT_VIS_GRID_X_HASH_FACTOR = 0x0c3d,
    LIGHT_VIS_GRID_XY_BIAS = 4096,
    LIGHT_VIS_GRID_Z_BIAS = 2048,
    LIGHT_VIS_GRID_XY_SCALE = 32,
    LIGHT_VIS_GRID_Z_SCALE = 64,
    LIGHT_VIS_GRID_WORLD_SPAN = 0x80000,
    LIGHT_VIS_GRID_XY_SHIFT = 5,
    LIGHT_VIS_GRID_Z_SHIFT = 6,
    LIGHT_VIS_HISTORY_FIND = 0,
    LIGHT_VIS_HISTORY_INSERT = 1,
    LIGHT_VIS_HISTORY_INSERT_DUPLICATE = 2,
    LIGHT_VIS_CACHE_DISK_TYPE = 32
};

#define DIFFUSE_SUN_WIDE_SAMPLE_SPACING 32768.0f /* 0x47000000 */
#define DIFFUSE_SUN_NARROW_SAMPLE_SPACING 16384.0f /* 0x46800000 */
#define DIFFUSE_SUN_TRACE_START_SCALE \
    6.103515488575795e-07f /* 0x3523d70a (~1/1638400). FMUL ds:0x5b9f04 at
                            * 0x4c5958/0x4c5996 (R_SampleDiffuseSunVisibility) and
                            * 0x4c6308/0x4c6348 (R_ShowLeafLights). A prior pass used
                            * the ADJACENT .rdata slot 0x5b9f00 = 38.4 (0x4219999a),
                            * which is referenced only by an unrelated function
                            * (0x4e9d7c) -- displacing the sun sample-ray start by
                            * ~offset*38.4 instead of ~0. */
#define DIFFUSE_SUN_TRACE_START_HEIGHT \
    0.100000001490116119384765625f /* 0x3dcccccd */
#define DIFFUSE_SUN_TRACE_END_HEIGHT 32768.0f /* 0x47000000 */

#define LIGHT_CACHE_TRACE_START_OFFSET \
    0.00999999977648258203125f /* 0x3c23d70a */
#define LIGHT_CACHE_DIRECTIONAL_START_SCALE \
    0.100000001490116119384765625f /* 0x3dcccccd */
#define LIGHT_CACHE_DIRECTIONAL_END_SCALE 32768.0f /* 0x47000000 */

#define SHOW_LEAF_LIGHT_VIEW_DOT_MINIMUM \
    0.949999988079071044921875f /* 0x3f733333 */
#define SHOW_LEAF_LIGHT_MAX_DISTANCE_SQUARED 9216.0f /* 0x46100000 */
#define SHOW_LEAF_LIGHT_DIRECTION_LENGTH 1024.0f /* 0x44800000 */

/* Exact original 0x005b9bc0 float. Semantically this is one cache entry as a
 * percentage of the 8192 * 32 entry light-visibility cache. */
#define LIGHT_VIS_CACHE_PERCENT_PER_ENTRY \
    0.0003814697265625f /* 0x39c80000 = 100 / 262144 */

/* World-space origin of the light-vis grid; FastRound and FastFloor map the
 * biased view origin onto grid cells. */
#define LIGHT_VIS_GRID_WORLD_MIN -131072.0f /* 0xc8000000 */

/* Shared renderer debug colors (renderer_debug.c). */
extern const vec4_t colorRed;
extern const vec4_t colorGreen;
extern const vec4_t colorBlue;
extern const vec4_t colorYellow;
extern const vec4_t colorLtGrey;
extern const vec4_t colorOrange;
#endif /* RENDERER_LIGHT_VISIBILITY_C_DECLS */

#if !defined(RENDERER_LIGHT_VISIBILITY_C_PIECE) || RENDERER_LIGHT_VISIBILITY_C_PIECE == 1
/* One object at CoDUOMP.exe 0x00d92fa8..0x00d92fb7: R_SaveLightVisHistory
 * clears its four dwords in field order (0x004c7f20..0x004c7f32) and
 * R_AddSortedHistoryEntry reloads the sorted pointer after its first copy
 * store (0x004c84c5). The Mac image addresses the same fields from one base. */
static renderer_light_vis_history_state_t rendererLightVisHistoryState;

/* Original storage: lazy-initialization guard at 0x005ce914 (.data, initially
 * one); the 256-byte table (region 1 0x00d92ea8) is reverse_bits' local static. */
qboolean reverseBitsTableNeedsInitialization = qtrue;

/* Source: CoDUOMP.exe 0x004c56b0..0x004c5774.
 * Name and four-byte result ordering: same-module Mac symbol reverse_bits.
 * Each output byte reverses the bits of the corresponding input byte; the
 * bytes themselves remain in their original positions. */
uint32_t reverse_bits(uint32_t value)
{
    /* Region 1 0x00d92ea8, between the cache statistics; name chosen for key order. */
    static uint8_t reversed[REVERSE_BITS_TABLE_SIZE];
    uint32_t result;
    int32_t i;

    if (reverseBitsTableNeedsInitialization) {
        reverseBitsTableNeedsInitialization = qfalse;
        for (i = 0; i < REVERSE_BITS_TABLE_SIZE; i++) {
            reversed[i] = 0;
            if (i & 0x01)
                reversed[i] |= 0x80;
            if (i & 0x02)
                reversed[i] |= 0x40;
            if (i & 0x04)
                reversed[i] |= 0x20;
            if (i & 0x08)
                reversed[i] |= 0x10;
            if (i & 0x10)
                reversed[i] |= 0x08;
            if (i & 0x20)
                reversed[i] |= 0x04;
            if (i & 0x40)
                reversed[i] |= 0x02;
            if (i & 0x80)
                reversed[i] |= 0x01;
        }
    }

    ((uint8_t *)&result)[0] = reversed[((uint8_t *)&value)[0]];
    ((uint8_t *)&result)[1] = reversed[((uint8_t *)&value)[1]];
    ((uint8_t *)&result)[2] = reversed[((uint8_t *)&value)[2]];
    ((uint8_t *)&result)[3] = reversed[((uint8_t *)&value)[3]];
    return result;
}

/* Source: CoDUOMP.exe 0x004c5780..0x004c57a7, exporter-gap recovery.
 * Name: same-module Mac symbol R_SkyTracePassed. Windows proves the contents,
 * fraction, surfaceFlags, and startsolid offsets against trace_t directly. */
qboolean R_SkyTracePassed(const trace_t *trace)
{
    if (trace->startsolid != 0) {
        return ((uint32_t)trace->contents &
                CONTENTS_SKY) != 0U
                   ? qtrue
                   : qfalse;
    }

    if (trace->fraction == 1.0f ||
        ((uint32_t)trace->surfaceFlags & SURF_SKY) != 0U) {
        return qtrue;
    }
    return qfalse;
}
#endif

#if !defined(RENDERER_LIGHT_VISIBILITY_C_PIECE) || RENDERER_LIGHT_VISIBILITY_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004c57f0..0x004c5856.
 * Name and source-level R_SkyTracePassed call: same-module Mac symbol
 * R_LightCacheSkyTrace. Windows inlines that predicate after the exact
 * CM_BoxTrace call and returns the byte-valued visibility weight 0 or 2. */
uint8_t R_LightCacheSkyTrace(const vec3_t start, const vec3_t end)
{
    trace_t trace;

    CM_BoxTrace(&trace, start, end, vec3_origin, vec3_origin,
                CM_WORLD_MODEL, LIGHT_CACHE_TRACE_CONTENTS, qfalse);
    /* 0x004c5830/0x004c584f branch straight to the two byte returns, the
     * visible return (mov al,2) placed last. */
    if (!R_SkyTracePassed(&trace))
        return 0;
    return LIGHT_CACHE_SKY_VISIBLE;
}

/* Source: CoDUOMP.exe 0x004c5860..0x004c58b2.
 * Name: same-module Mac symbol R_LightCacheTrace. A light-cache ray passes
 * only when the world trace neither starts solid nor stops before fraction
 * one. Writing the comparison as a less-than rejection matches the Windows
 * x87 unordered path as well. */
/* 0x004c5860 has no direct caller in retail: R_SampleLightVisibility inlines it. */
__forceinline qboolean R_LightCacheTrace(const vec3_t start, const vec3_t end)
{
    trace_t trace;

    CM_BoxTrace(&trace, start, end, vec3_origin, vec3_origin,
                CM_WORLD_MODEL, LIGHT_CACHE_TRACE_CONTENTS, qfalse);
    if (trace.startsolid != 0 || trace.fraction < 1.0f)
        return qfalse;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004c58c0..0x004c5a52.
 * Name and source-level trace helper: same-module Mac symbol
 * R_SampleDiffuseSunVisibility. R_LoadNodesAndLeafs proves that the tested
 * leaf field is a sun-light marker: a negative first light-list entry is
 * skipped and represented by hasSunLight. The original LTCG register ABI is
 * cacheEntry=ESI, origin=EDI, and leaf=EAX. Trace coordinates preserve each
 * retained multiply/add until its binary32 destination store. */
void R_SampleDiffuseSunVisibility(
    renderer_light_vis_cache_entry_t *cacheEntry,
    const vec3_t origin,
    const mnode_t *leaf)
{
    float sampleSpacing;
    float sampleRadius;
    float xOffset;
    float yOffset;
    vec3_t traceStart;
    vec3_t traceEnd;
    uint8_t visibility;

    if (leaf->data.leaf.hasSunLight == qfalse)
        return;

    sampleSpacing = DIFFUSE_SUN_WIDE_SAMPLE_SPACING;
    if (tr.diffuseSunSteps > DIFFUSE_SUN_WIDE_SAMPLE_MAX_STEPS)
        sampleSpacing = DIFFUSE_SUN_NARROW_SAMPLE_SPACING;
    sampleRadius = (tr.diffuseSunSteps - 1) * (sampleSpacing * 0.5f);

    traceStart[2] = origin[2] + DIFFUSE_SUN_TRACE_START_HEIGHT;
    traceEnd[2] = origin[2] + DIFFUSE_SUN_TRACE_END_HEIGHT;

    /* 0x004c5a05/0x004c5a20: each loop stores the advanced offset and tests
     * the still-retained x87 sum. */
    for (yOffset = -sampleRadius; yOffset <= sampleRadius; yOffset += sampleSpacing) {
        traceStart[1] = yOffset * DIFFUSE_SUN_TRACE_START_SCALE + origin[1];
        traceEnd[1] = yOffset + origin[1];

        for (xOffset = -sampleRadius; xOffset <= sampleRadius; xOffset += sampleSpacing) {
            traceStart[0] = xOffset * DIFFUSE_SUN_TRACE_START_SCALE + origin[0];
            traceEnd[0] = xOffset + origin[0];
            visibility = R_LightCacheSkyTrace(traceStart, traceEnd);
            if (visibility != 0) {
                cacheEntry->visibleLightBits |= LIGHT_VIS_DIFFUSE_SUN_BIT;
                cacheEntry->diffuseSunVisibility += visibility;
            }
        }
    }
}

/* Source: CoDUOMP.exe 0x004c5a60..0x004c5ca1.
 * Name, parameter roles, and source-level helper calls: same-module Mac symbol
 * R_SampleLightVisibility. Windows instructions prove the original LTCG ABI
 * (cacheEntry=EBX, origin=ECX, traceTarget=EAX), every leaf rejection, both
 * light trace constructions, the indexed-light bit writes, and cache state.
 * R_LoadNodesAndLeafs separately proves that a leaf has at most 15 indexed
 * lights, so each shift below is within the 16-bit result. */
mnode_t *R_SampleLightVisibility(
    renderer_light_vis_cache_entry_t *cacheEntry,
    const vec3_t origin,
    int32_t lightCount,
    renderer_light_t *const *lights,
    const vec3_t traceTarget)
{
    mnode_t *leaf;
    qboolean blocked;
    int32_t lightIndex;
    vec3_t traceStart;
    vec3_t traceEnd;

    cacheEntry->visibleLightBits = 0;
    cacheEntry->diffuseSunVisibility = 0;
    leaf = R_PointInLeaf(origin);

    /* 0x004c5a83..0x004c5b20: both leaf rejections and a blocked target
     * trace share one blocked store ahead of the light loop. */
    if ((leaf->contents & CONTENTS_SOLID) || leaf->data.leaf.cluster < 0) {
        blocked = qtrue;
    } else {
        blocked = qfalse;
        traceStart[0] = traceTarget[0] - origin[0];
        traceStart[1] = traceTarget[1] - origin[1];
        traceStart[2] = traceTarget[2] - origin[2];
        VectorNormalizeFast(traceStart);
        traceStart[0] = origin[0] + traceStart[0] * LIGHT_CACHE_TRACE_START_OFFSET;
        traceStart[1] = origin[1] + traceStart[1] * LIGHT_CACHE_TRACE_START_OFFSET;
        traceStart[2] = origin[2] + traceStart[2] * LIGHT_CACHE_TRACE_START_OFFSET;
        if (CM_BoxSightTrace(0, traceTarget, traceStart, vec3_origin, vec3_origin, CM_WORLD_MODEL, LIGHT_CACHE_TRACE_CONTENTS, qfalse))
            blocked = qtrue;
    }

    if (!blocked) {
        for (lightIndex = 0; lightIndex < lightCount; lightIndex++) {
            if (lights[lightIndex]->position[3] == 0.0f) {
                traceStart[0] = origin[0] + lights[lightIndex]->position[0] * LIGHT_CACHE_DIRECTIONAL_START_SCALE;
                traceStart[1] = origin[1] + lights[lightIndex]->position[1] * LIGHT_CACHE_DIRECTIONAL_START_SCALE;
                traceStart[2] = origin[2] + lights[lightIndex]->position[2] * LIGHT_CACHE_DIRECTIONAL_START_SCALE;
                traceEnd[0] = origin[0] + lights[lightIndex]->position[0] * LIGHT_CACHE_DIRECTIONAL_END_SCALE;
                traceEnd[1] = origin[1] + lights[lightIndex]->position[1] * LIGHT_CACHE_DIRECTIONAL_END_SCALE;
                traceEnd[2] = origin[2] + lights[lightIndex]->position[2] * LIGHT_CACHE_DIRECTIONAL_END_SCALE;
                if (R_LightCacheSkyTrace(traceStart, traceEnd) == LIGHT_CACHE_SKY_VISIBLE)
                    cacheEntry->visibleLightBits |= 1 << lightIndex;
            } else {
                traceStart[0] = lights[lightIndex]->position[0] - origin[0];
                traceStart[1] = lights[lightIndex]->position[1] - origin[1];
                traceStart[2] = lights[lightIndex]->position[2] - origin[2];
                VectorNormalizeFast(traceStart);
                traceStart[0] = origin[0] + traceStart[0] * LIGHT_CACHE_DIRECTIONAL_START_SCALE;
                traceStart[1] = origin[1] + traceStart[1] * LIGHT_CACHE_DIRECTIONAL_START_SCALE;
                traceStart[2] = origin[2] + traceStart[2] * LIGHT_CACHE_DIRECTIONAL_START_SCALE;
                if (R_LightCacheTrace(traceStart, lights[lightIndex]->position))
                    cacheEntry->visibleLightBits |= 1 << lightIndex;
            }
        }

        R_SampleDiffuseSunVisibility(cacheEntry, origin, leaf);
    }

    cacheEntry->sampleState = blocked ? R_LIGHT_VIS_SAMPLE_BLOCKED : R_LIGHT_VIS_SAMPLE_VALID;
    return leaf;
}

/* Source: CoDUOMP.exe 0x004c5cb0..0x004c5cff.
 * Name and source parameter roles: same-module Mac symbol R_LightVisHash.
 * Windows proves the packed key, bit-reversed Z contribution, both hash
 * coefficients, and 8192-bucket mask. Unsigned arithmetic states the original
 * 32-bit shift/wrap behavior for negative grid coordinates explicitly. */
void R_LightVisHash(int32_t gridX, int32_t gridY, int32_t gridZ,
                    int32_t cluster,
                    uint32_t *cacheKey, uint32_t *bucketIndex)
{
    *cacheKey = ((uint32_t)gridY << 22) |
                (((uint32_t)gridX & LIGHT_VIS_GRID_X_MASK) << 12) |
                ((uint32_t)cluster & LIGHT_VIS_CLUSTER_MASK);
    *bucketIndex =
        (reverse_bits((uint32_t)gridZ) +
         (uint32_t)gridY * LIGHT_VIS_GRID_Y_HASH_FACTOR -
         (uint32_t)gridX * LIGHT_VIS_GRID_X_HASH_FACTOR) &
        LIGHT_VIS_BUCKET_MASK;
}

/* Source: CoDUOMP.exe 0x004c5d00..0x004c5f16.
 * Name and source parameter roles: same-module Mac symbol
 * R_GetCachedVisibility. Windows proves the 32-entry bucket walk, history
 * record layout and limit, miss statistics, full-bucket move, grid-to-world
 * conversion, sampling call, output byte, and -1 blocked sentinel. */
int32_t R_GetCachedVisibility(
    int32_t gridX, int32_t gridY, int32_t gridZ, int32_t cluster,
    int32_t lightCount, renderer_light_t *const *lights,
    const vec3_t traceTarget, uint8_t *diffuseSunVisibility)
{
    uint32_t cacheKey;
    uint32_t bucketIndex;
    renderer_light_vis_cache_entry_t *cacheEntry;
    int32_t remainingEntries;
    int32_t probeDepth;
    vec3_t origin;

    R_LightVisHash(gridX, gridY, gridZ, cluster, &cacheKey, &bucketIndex);

    cacheEntry = rendererLightVisCache[bucketIndex];
    for (remainingEntries = R_LIGHT_VIS_ENTRIES_PER_BUCKET; remainingEntries; cacheEntry++, remainingEntries--) {
        if (cacheEntry->sampleState == R_LIGHT_VIS_SAMPLE_EMPTY)
            break;
        if (cacheEntry->key == cacheKey) {
            *diffuseSunVisibility = cacheEntry->diffuseSunVisibility;
            if (cacheEntry->sampleState == R_LIGHT_VIS_SAMPLE_VALID)
                return cacheEntry->visibleLightBits;
            return R_LIGHT_VIS_BLOCKED;
        }
    }

    if (rendererLightVisHistoryState.history && rendererLightVisHistoryState.historyCount < R_LIGHT_VIS_HISTORY_MAX_ENTRIES) {
        rendererLightVisHistoryState.history[rendererLightVisHistoryState.historyCount].gridX = gridX;
        rendererLightVisHistoryState.history[rendererLightVisHistoryState.historyCount].gridY = gridY;
        rendererLightVisHistoryState.history[rendererLightVisHistoryState.historyCount].gridZ = gridZ;
        rendererLightVisHistoryState.history[rendererLightVisHistoryState.historyCount].traceTarget[0] = traceTarget[0];
        rendererLightVisHistoryState.history[rendererLightVisHistoryState.historyCount].traceTarget[1] = traceTarget[1];
        rendererLightVisHistoryState.history[rendererLightVisHistoryState.historyCount].traceTarget[2] = traceTarget[2];
        R_SortedHistoryEntry(gridX, gridY, gridZ, LIGHT_VIS_HISTORY_INSERT);
        rendererLightVisHistoryState.historyCount++;
    }

    rendererLightVisRuntimeCount++;
    if (!remainingEntries) {
        memmove(&rendererLightVisCache[bucketIndex][1], &rendererLightVisCache[bucketIndex][0],
                (R_LIGHT_VIS_ENTRIES_PER_BUCKET - 1) * sizeof(rendererLightVisCache[0][0]));
        cacheEntry = rendererLightVisCache[bucketIndex];
        rendererLightVisFlushedEntryCount++;
    } else {
        rendererLightVisFilledEntryCount++;
        probeDepth = R_LIGHT_VIS_ENTRIES_PER_BUCKET + 1 - remainingEntries;
        if (rendererLightVisMaxAssoc < probeDepth)
            rendererLightVisMaxAssoc = probeDepth;
    }

    origin[0] = (float)((gridX - LIGHT_VIS_GRID_XY_BIAS) * LIGHT_VIS_GRID_XY_SCALE);
    origin[1] = (float)((gridY - LIGHT_VIS_GRID_XY_BIAS) * LIGHT_VIS_GRID_XY_SCALE);
    origin[2] = (float)((gridZ - LIGHT_VIS_GRID_Z_BIAS) * LIGHT_VIS_GRID_Z_SCALE);
    cacheEntry->key = cacheKey;
    R_SampleLightVisibility(cacheEntry, origin, lightCount, lights, traceTarget);

    *diffuseSunVisibility = cacheEntry->diffuseSunVisibility;
    if (cacheEntry->sampleState == R_LIGHT_VIS_SAMPLE_VALID)
        return cacheEntry->visibleLightBits;
    return R_LIGHT_VIS_BLOCKED;
}
#endif

#if !defined(RENDERER_LIGHT_VISIBILITY_C_PIECE) || RENDERER_LIGHT_VISIBILITY_C_PIECE == 3
/* Source: CoDUOMP.exe 0x004c60c0..0x004c63c3.
 * Name, parameter roles, and debug-draw purpose: same-module Mac symbol
 * R_ShowLeafLights. Windows proves both optional view gates, the leaf light
 * table walk, entity-light membership test, positional/directional colors,
 * and the diffuse-sun debug sample grid. */
void R_ShowLeafLights(const vec3_t point, const trRefEntity_t *entity)
{
    mnode_t *leaf;
    int32_t leafLightIndex;

    if (tr.world == NULL || tr.world->nodes == NULL)
        return;

    /* 0x004c60e9..0x004c6157: both mode tests read the cvar; the second
     * test is not folded into the view-cone arm. */
    if (r_showLeafLights->integer == R_SHOW_LEAF_LIGHTS_VIEW_CONE) {
        vec3_t viewDirection;
        float viewDot;

        viewDirection[0] = point[0] - tr.refdef.vieworg[0];
        viewDirection[1] = point[1] - tr.refdef.vieworg[1];
        viewDirection[2] = point[2] - tr.refdef.vieworg[2];
        VectorNormalizeFast(viewDirection);
        viewDot = tr.refdef.viewaxis[0][2] * viewDirection[2] +
                  tr.refdef.viewaxis[0][1] * viewDirection[1] +
                  tr.refdef.viewaxis[0][0] * viewDirection[0];
        if (viewDot < SHOW_LEAF_LIGHT_VIEW_DOT_MINIMUM)
            return;
    }

    if (r_showLeafLights->integer == R_SHOW_LEAF_LIGHTS_NEARBY &&
        VectorDistanceSquared(point, tr.refdef.vieworg) >
            SHOW_LEAF_LIGHT_MAX_DISTANCE_SQUARED) {
        return;
    }

    leaf = R_PointInLeaf(point);
    if (leaf == NULL)
        return;

    /* 0x004c61a0..0x004c626c: the colour pointer starts red, becomes green
     * for a light the entity uses, and a directional light then maps green
     * to yellow and anything else to blue. */
    for (leafLightIndex = 0; leafLightIndex < leaf->data.leaf.lightCount; ++leafLightIndex) {
        const renderer_light_t *light = &tr.world->lights[tr.world->lightIndexes[leaf->data.leaf.firstLightIndex + leafLightIndex]];
        const float *color;
        int32_t entityLightIndex;

        color = colorRed;
        for (entityLightIndex = 0; entityLightIndex < entity->lightCount; ++entityLightIndex) {
            if (entity->lights[entityLightIndex].light == light) {
                color = colorGreen;
                break;
            }
        }

        if (light->position[3] == 0.0f) {
            vec3_t lineEnd;

            if (color == colorGreen)
                color = colorYellow;
            else
                color = colorBlue;
            lineEnd[0] = point[0] + light->position[0] * SHOW_LEAF_LIGHT_DIRECTION_LENGTH;
            lineEnd[1] = point[1] + light->position[1] * SHOW_LEAF_LIGHT_DIRECTION_LENGTH;
            lineEnd[2] = point[2] + light->position[2] * SHOW_LEAF_LIGHT_DIRECTION_LENGTH;
            R_AddDebugLine(point, lineEnd, color);
        } else {
            R_AddDebugLine(point, light->position, color);
        }
    }

    if (r_showLeafLights->integer >= R_SHOW_LEAF_LIGHTS_NEARBY &&
        leaf->data.leaf.hasSunLight != qfalse) {
        float sampleSpacing;
        float sampleRadius;
        float xOffset;
        float yOffset;
        vec3_t traceStart;
        vec3_t traceEnd;
        trace_t trace;

        sampleSpacing = DIFFUSE_SUN_WIDE_SAMPLE_SPACING;
        if (tr.diffuseSunSteps > DIFFUSE_SUN_WIDE_SAMPLE_MAX_STEPS)
            sampleSpacing = DIFFUSE_SUN_NARROW_SAMPLE_SPACING;
        sampleRadius = (tr.diffuseSunSteps - 1) * (sampleSpacing * 0.5f);

        traceStart[2] = point[2] + DIFFUSE_SUN_TRACE_START_HEIGHT;
        traceEnd[2] = point[2] + DIFFUSE_SUN_TRACE_END_HEIGHT;

        /* 0x004c6392/0x004c63a9: each loop stores the advanced offset and
         * tests the still-retained x87 sum. */
        for (yOffset = -sampleRadius; yOffset <= sampleRadius; yOffset += sampleSpacing) {
            traceStart[1] = yOffset * DIFFUSE_SUN_TRACE_START_SCALE + point[1];
            traceEnd[1] = yOffset + point[1];

            for (xOffset = -sampleRadius; xOffset <= sampleRadius; xOffset += sampleSpacing) {
                traceStart[0] = xOffset * DIFFUSE_SUN_TRACE_START_SCALE + point[0];
                traceEnd[0] = xOffset + point[0];

                /* 0x004c637c..0x004c6385: a blocked sample draws to the end
                 * position of a frame trace_t (0x30 bytes at the top of the
                 * 0x5c frame) that is never traced into (original defect:
                 * the trace happens inside R_LightCacheSkyTrace). */
                if (R_LightCacheSkyTrace(traceStart, traceEnd) != 0)
                    R_AddDebugLine(traceStart, traceEnd, colorOrange);
                else
                    R_AddDebugLine(traceStart, trace.endpos, colorLtGrey);
            }
        }
    }
}
#endif

#if !defined(RENDERER_LIGHT_VISIBILITY_C_PIECE) || RENDERER_LIGHT_VISIBILITY_C_PIECE == 4
/* Source: CoDUOMP.exe 0x004c7bf0..0x004c7c5e.
 * Name: exact same-module Mac symbol R_VC_Stats_f, independently confirmed by
 * the r_vc_stats command registration at 0x004c4d64 and the function's
 * complete light-visibility-cache statistics output. */
void R_VC_Stats_f(void)
{
    ri.Printf(R_PRINT_ALL, "light visibility cache performance:\n");
    ri.Printf(R_PRINT_ALL, "%i entries used (%.1f%%)\n",
              rendererLightVisFilledEntryCount,
              rendererLightVisFilledEntryCount *
                  LIGHT_VIS_CACHE_PERCENT_PER_ENTRY);
    ri.Printf(R_PRINT_ALL, "%i max associativity\n",
              rendererLightVisMaxAssoc);
    ri.Printf(R_PRINT_ALL, "%i entries flushed\n",
              rendererLightVisFlushedEntryCount);
    ri.Printf(R_PRINT_ALL,
              "%i entries filled in at runtime instead of read from disk\n",
              rendererLightVisRuntimeCount);
}

/* Source: CoDUOMP.exe 0x004c7c60..0x004c7cd5.
 * Name: same-module Mac symbol R_LightVisHistoryFilename. The Windows body
 * proves that world.name is a 64-byte path at world +0x000: it copies up to
 * the first period, checks the completed name, and appends ".vclog". */
void R_LightVisHistoryFilename(char *filename)
{
    const char *in = tr.world->name;
    char *out = filename;

    while (*in && *in != '.')
        *out++ = *in++;
    *out = 0;

    if (strlen(filename) + sizeof(".vclog") - 1 >= R_WORLD_NAME_SIZE) {
        ri.Error(ERR_DROP,
                 "\x15" "light vis cache log filename '%s.vclog' is too long\n",
                 filename);
    }
    strcat(filename, ".vclog");
}

/* Source: CoDUOMP.exe 0x004c7ce0..0x004c7ebe.
 * Name: same-module Mac symbol R_InitLightVisHistory. Windows proves both
 * allocation extents, the r_vc_makelog mode-2 file load, 24-byte record
 * validation/clamping, and replay of each saved point through the cache. */
void R_InitLightVisHistory(void)
{
    /* 0x004c7ce0's 0x8c frame keeps the file name, light list and buffer
     * pointer in separate slots: all are function-scope locals. */
    char filename[R_WORLD_NAME_SIZE];
    renderer_light_t *lights[R_LIGHT_VIS_MAX_LEAF_LIGHTS];
    uint8_t diffuseSunVisibility;
    void *fileBuffer;
    uint32_t fileSize;
    int32_t entryCount;
    int32_t entryIndex;

    rendererLightVisHistoryState.historyCount = 0;
    rendererLightVisHistoryState.sortedHistoryCount = 0;

    if (r_vc_makelog->integer) {
        rendererLightVisHistoryState.history = Z_MallocInternal(
            R_LIGHT_VIS_HISTORY_MAX_ENTRIES *
            sizeof(*rendererLightVisHistoryState.history));
        rendererLightVisHistoryState.sortedHistory = Z_MallocInternal(
            R_LIGHT_VIS_HISTORY_MAX_ENTRIES *
            sizeof(*rendererLightVisHistoryState.sortedHistory));

        if (r_vc_makelog->integer == 2) {
            R_LightVisHistoryFilename(filename);
            fileSize = ri.FS_ReadFile(filename, &fileBuffer);

            if (fileSize % sizeof(renderer_light_vis_history_entry_t) == 0) {
                if (fileSize > R_LIGHT_VIS_HISTORY_MAX_ENTRIES *
                                   sizeof(renderer_light_vis_history_entry_t)) {
                    fileSize = R_LIGHT_VIS_HISTORY_MAX_ENTRIES *
                               sizeof(renderer_light_vis_history_entry_t);
                }

                memcpy(rendererLightVisHistoryState.history, fileBuffer, fileSize);
                entryCount = fileSize / sizeof(renderer_light_vis_history_entry_t);

                /* 0x004c7df0..0x004c7e2a reads each record from the file
                 * buffer, not from the history copy. */
                for (entryIndex = 0; entryIndex < entryCount; ++entryIndex) {
                    mnode_t *leaf = R_PointInLeaf(
                        ((renderer_light_vis_history_entry_t *)fileBuffer)[entryIndex].traceTarget);

                    if (leaf->data.leaf.cluster >= 0) {
                        int32_t lightIndex;

                        for (lightIndex = 0;
                             lightIndex < leaf->data.leaf.lightCount;
                             ++lightIndex) {
                            lights[lightIndex] = &tr.world->lights[
                                tr.world->lightIndexes[
                                    leaf->data.leaf.firstLightIndex +
                                    lightIndex]];
                        }

                        R_GetCachedVisibility(
                            ((renderer_light_vis_history_entry_t *)fileBuffer)[entryIndex].gridX,
                            ((renderer_light_vis_history_entry_t *)fileBuffer)[entryIndex].gridY,
                            ((renderer_light_vis_history_entry_t *)fileBuffer)[entryIndex].gridZ,
                            leaf->data.leaf.cluster,
                            leaf->data.leaf.lightCount, lights,
                            ((renderer_light_vis_history_entry_t *)fileBuffer)[entryIndex].traceTarget,
                            &diffuseSunVisibility);
                    }
                }
            }

            ri.FS_FreeFile(fileBuffer);
        }
    } else {
        rendererLightVisHistoryState.history = NULL;
        rendererLightVisHistoryState.sortedHistory = NULL;
    }
}

/* Source: CoDUOMP.exe 0x004c7ec0..0x004c7f45.
 * Name: same-module Mac symbol R_SaveLightVisHistory. */
void R_SaveLightVisHistory(void)
{
    char filename[R_WORLD_NAME_SIZE];

    if (rendererLightVisHistoryState.history == NULL || tr.world == NULL)
        return;

    R_LightVisHistoryFilename(filename);
    ri.FS_WriteFile(filename, rendererLightVisHistoryState.history,
                    rendererLightVisHistoryState.historyCount *
                        sizeof(*rendererLightVisHistoryState.history));

    free(rendererLightVisHistoryState.history);
    free(rendererLightVisHistoryState.sortedHistory);
    memset(&rendererLightVisHistoryState, 0, sizeof(rendererLightVisHistoryState));
}

/* Source: CoDUOMP.exe 0x004c7f50..0x004c8121.
 * Name: same-module Mac symbol R_PrecalcLightVisCachePoint. Windows proves the
 * 8192x32 table of 12-byte disk records and its five diffuse-sun samples,
 * taken with tr.diffuseSunSteps set successively to one through five. Grid
 * conversion uses wrapping 32-bit subtract/shift arithmetic before FILD. */
void R_PrecalcLightVisCachePoint(
    int32_t gridX, int32_t gridY, int32_t gridZ,
    const vec3_t traceTarget,
    renderer_light_vis_disk_entry_t
        cache[R_LIGHT_VIS_BUCKET_COUNT][R_LIGHT_VIS_ENTRIES_PER_BUCKET])
{
    mnode_t *leaf = R_PointInLeaf(traceTarget);
    renderer_light_t *lights[R_LIGHT_VIS_MAX_LEAF_LIGHTS];
    uint32_t cacheKey;
    uint32_t bucketIndex;
    renderer_light_vis_disk_entry_t *diskEntry;
    vec3_t origin;
    renderer_light_vis_cache_entry_t sampled;
    mnode_t *sampledLeaf;
    int32_t lightIndex;
    int32_t entryIndex;
    int32_t originX;
    int32_t originY;
    int32_t originZ;

    if (leaf->data.leaf.cluster < 0)
        return;

    for (lightIndex = 0;
         lightIndex < leaf->data.leaf.lightCount;
         ++lightIndex) {
        const int32_t worldLightIndex = tr.world->lightIndexes[
            leaf->data.leaf.firstLightIndex + lightIndex];

        lights[lightIndex] = &tr.world->lights[worldLightIndex];
    }

    R_LightVisHash(gridX, gridY, gridZ, leaf->data.leaf.cluster,
                   &cacheKey, &bucketIndex);
    /* 0x004c7ffb..0x004c801f: the slot is an index; the first empty slot
     * is filled in place and a full bucket falls through to the return. */
    for (entryIndex = 0;
         entryIndex < R_LIGHT_VIS_ENTRIES_PER_BUCKET;
         ++entryIndex) {
        if (cache[bucketIndex][entryIndex].sampleState == R_LIGHT_VIS_SAMPLE_EMPTY) {
            originX = (int32_t)(
                ((uint32_t)gridX - LIGHT_VIS_GRID_XY_BIAS) *
                LIGHT_VIS_GRID_XY_SCALE);
            originY = (int32_t)(
                ((uint32_t)gridY - LIGHT_VIS_GRID_XY_BIAS) *
                LIGHT_VIS_GRID_XY_SCALE);
            originZ = (int32_t)(
                ((uint32_t)gridZ - LIGHT_VIS_GRID_Z_BIAS) *
                LIGHT_VIS_GRID_Z_SCALE);
            origin[0] = (float)originX;
            origin[1] = (float)originY;
            origin[2] = (float)originZ;

            tr.diffuseSunSteps = 1;
            sampledLeaf = R_SampleLightVisibility(
                &sampled, origin, leaf->data.leaf.lightCount, lights, traceTarget);

            /* 0x004c8099..0x004c80a3 forms the entry address after the sample. */
            diskEntry = &cache[bucketIndex][entryIndex];
            diskEntry->key = cacheKey;
            diskEntry->sampleState = sampled.sampleState;
            diskEntry->diffuseSunVisibility[0] = sampled.diffuseSunVisibility;
            diskEntry->visibleLightBits = sampled.visibleLightBits;

            /* 0x004c80b2..0x004c80c8 tests the trace-target leaf (stack slot), while
             * the diffuse-sun samples below take the sampled origin's leaf (EBX). */
            if (leaf->data.leaf.hasSunLight != qfalse) {
                /* 0x004c80ca..0x004c80d8: the step count is incremented from its
                 * stored value before each test. */
                while (++tr.diffuseSunSteps <= 5) {
                    if (sampled.sampleState != R_LIGHT_VIS_SAMPLE_BLOCKED) {
                        sampled.diffuseSunVisibility = 0;
                        R_SampleDiffuseSunVisibility(&sampled, origin, sampledLeaf);
                    }
                    diskEntry->diffuseSunVisibility[tr.diffuseSunSteps - 1] =
                        sampled.diffuseSunVisibility;
                }
            }
            return;
        }
        if (cache[bucketIndex][entryIndex].key == cacheKey)
            return;
    }
}

/* Source: CoDUOMP.exe 0x004c8130..0x004c8273.
 * Name: same-module Mac symbol R_PrecalcLightVisCache. The 3 MiB cache extent
 * is exactly 8192 buckets * 32 entries * 12 bytes. */
void R_PrecalcLightVisCache(int32_t *checksum)
{
    char filename[R_WORLD_NAME_SIZE];
    void *fileBuffer;
    int32_t fileSize;
    int32_t historyEntryCount;
    int32_t savedDiffuseSunSteps;
    renderer_light_vis_disk_entry_t (*cache)
        [R_LIGHT_VIS_ENTRIES_PER_BUCKET];
    int32_t entryIndex;

    if (tr.world->lightIndexCount == 0) {
        ri.Error(ERR_DROP,
                 "\x15" "cannot precalculate light vis cache; no lights "
                 "compiled into map '%s'\n",
                 tr.world->name);
    }

    R_LightVisHistoryFilename(filename);
    fileSize = ri.FS_ReadFile(filename, &fileBuffer);
    if (fileSize <= 0) {
        ri.Error(ERR_DROP,
                 "\x15" "light vis cache file '%s' is missing or empty\n",
                 filename);
    }

    historyEntryCount =
        (uint32_t)fileSize / sizeof(renderer_light_vis_history_entry_t);
    if ((uint32_t)fileSize % sizeof(renderer_light_vis_history_entry_t)) {
        /* 0x004c81a7..0x004c81b4 also passes the unused file name. */
        ri.Error(ERR_DROP, "\x15" "light vis cache has funny size\n",
                 filename);
    }

    savedDiffuseSunSteps = tr.diffuseSunSteps;
    /* 0x004c81c3..0x004c81c8: the cache comes from Z_Malloc, not the
     * temporary hunk. */
    cache = ri.Z_Malloc(
        sizeof(renderer_light_vis_disk_entry_t) *
        R_LIGHT_VIS_BUCKET_COUNT * R_LIGHT_VIS_ENTRIES_PER_BUCKET);

    for (entryIndex = 0; entryIndex < historyEntryCount; ++entryIndex) {
        const renderer_light_vis_history_entry_t *historyEntry =
            &((const renderer_light_vis_history_entry_t *)fileBuffer)
                [entryIndex];

        R_PrecalcLightVisCachePoint(
            historyEntry->gridX, historyEntry->gridY,
            historyEntry->gridZ, historyEntry->traceTarget, cache);
    }

    tr.diffuseSunSteps = savedDiffuseSunSteps;
    ri.FS_FreeFile(fileBuffer);
    ri.CM_SaveLump(
        LIGHT_VIS_CACHE_DISK_TYPE, cache,
        sizeof(renderer_light_vis_disk_entry_t) *
            R_LIGHT_VIS_BUCKET_COUNT * R_LIGHT_VIS_ENTRIES_PER_BUCKET,
        checksum);
    ri.Z_Free(cache);

    if (r_vc_compile->integer == 2)
        ri.Cmd_ExecuteText(EXEC_NOW, "quit");
    ri.Cvar_Set("r_vc_compile", "0");
}

/* Source: CoDUOMP.exe 0x004c8280..0x004c848e.
 * Name: same-module Mac symbol R_InitLightVisCacheFromBuffer. The Windows body
 * selects diskCache[i].diffuseSunVisibility[tr.diffuseSunSteps - 1] and
 * rebuilds the used-entry and maximum-associativity statistics. Mac converts the key with LittleLong (lwbrx,
 * 0x76d58) and the light bits with LittleShort (lhbrx, 0x76d7c); the tr_lightvis unit's two statics are
 * retail 0x004c5590/0x004c55a0. */
qboolean R_InitLightVisCacheFromBuffer(
    const renderer_light_vis_disk_entry_t *diskCache,
    int32_t diskCacheSize)
{
    const int32_t expectedSize =
        (int32_t)(sizeof(*diskCache) *
                  R_LIGHT_VIS_BUCKET_COUNT *
                  R_LIGHT_VIS_ENTRIES_PER_BUCKET);
    int32_t entryIndex;
    int32_t associativity;
    renderer_light_vis_cache_entry_t *destination;

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (r_vc_makelog->integer != 0 ||
        r_vc_compile->integer != 0 ||
        diskCache == NULL || diskCacheSize != expectedSize) {
        return qtrue;
    }

    rendererLightVisFilledEntryCount = 0;
    rendererLightVisMaxAssoc = 0;
    rendererLightVisFlushedEntryCount = 0;
    rendererLightVisRuntimeCount = 0;

    /* 0x004c8370..0x004c846f: one flat pass over every cache entry; the
     * associativity is the low five bits of the entry index. */
    for (entryIndex = 0;
         entryIndex < R_LIGHT_VIS_BUCKET_COUNT * R_LIGHT_VIS_ENTRIES_PER_BUCKET;
         ++entryIndex) {
        destination = &rendererLightVisCache[0][entryIndex];
        destination->key = LittleLong(diskCache[entryIndex].key);
        destination->sampleState = diskCache[entryIndex].sampleState;
        destination->diffuseSunVisibility = diskCache[entryIndex].diffuseSunVisibility[tr.diffuseSunSteps - 1];
        /* Stored through the array rather than `destination`: this orders
         * c2's latch increments as retail (disk pointer before cache
         * pointer, 0x004c8466). */
        rendererLightVisCache[0][entryIndex].visibleLightBits = LittleShort(diskCache[entryIndex].visibleLightBits);

        if (destination->sampleState != R_LIGHT_VIS_SAMPLE_EMPTY) {
            ++rendererLightVisFilledEntryCount;
            associativity = entryIndex & (R_LIGHT_VIS_ENTRIES_PER_BUCKET - 1);
            if (rendererLightVisMaxAssoc <= associativity)
                rendererLightVisMaxAssoc = associativity + 1;
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004c8490..0x004c84e3.
 * Name: same-module Mac symbol R_AddSortedHistoryEntry. */
qboolean R_AddSortedHistoryEntry(
    const renderer_light_vis_sort_entry_t *entry,
    int32_t insertIndex)
{
    /* Mac parameter order (entry, index); R_SortedHistoryEntry sets the
     * index register before the entry pointer (0x004c8557..0x004c8559). */
    if (rendererLightVisHistoryState.sortedHistoryCount >=
        R_LIGHT_VIS_HISTORY_MAX_ENTRIES) {
        return qfalse;
    }

    memmove(&rendererLightVisHistoryState.sortedHistory[insertIndex + 1],
            &rendererLightVisHistoryState.sortedHistory[insertIndex],
            (rendererLightVisHistoryState.sortedHistoryCount - insertIndex) *
                sizeof(*rendererLightVisHistoryState.sortedHistory));
    /* 0x004c84b8..0x004c84cb copy the record as two dwords and reload the
     * array pointer before the second store. */
    ((int32_t *)&rendererLightVisHistoryState.sortedHistory[insertIndex])[0] =
        ((const int32_t *)entry)[0];
    ((int32_t *)&rendererLightVisHistoryState.sortedHistory[insertIndex])[1] =
        ((const int32_t *)entry)[1];
    ++rendererLightVisHistoryState.sortedHistoryCount;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004c84f0..0x004c8595.
 * Name: same-module Mac symbol R_SortedHistoryEntry. Windows compares the
 * packed X/Y shorts first and Z second, then optionally inserts at the binary
 * search position. Mode 2 inserts a duplicate even when the key exists. */
int32_t R_SortedHistoryEntry(int32_t gridX, int32_t gridY,
                             int32_t gridZ, int32_t updateMode)
{
    renderer_light_vis_sort_entry_t sought;
    int32_t lower;
    int32_t upper;
    int32_t middle;
    int32_t comparison;

    sought.gridX = (int16_t)gridX;
    sought.gridY = (int16_t)gridY;
    sought.gridZ = (int16_t)gridZ;

    upper = rendererLightVisHistoryState.sortedHistoryCount - 1;
    lower = 0;
    while (lower <= upper) {
        middle = (lower + upper) >> 1;
        /* 0x004c8525..0x004c852e subtract the packed X/Y dword of the
         * stack record from the entry's dword, then the Z halves. */
        comparison = *(const int32_t *)&sought.gridX -
                     *(const int32_t *)&rendererLightVisHistoryState.sortedHistory[middle].gridX;
        if (comparison == 0) {
            comparison = (uint16_t)gridZ -
                         (uint16_t)rendererLightVisHistoryState.sortedHistory[middle].gridZ;
            if (comparison == 0) {
                if (updateMode == LIGHT_VIS_HISTORY_INSERT_DUPLICATE)
                    R_AddSortedHistoryEntry(&sought, middle);
                return middle;
            }
        }

        if (comparison < 0)
            upper = middle - 1;
        else
            lower = middle + 1;
    }

    if (updateMode != LIGHT_VIS_HISTORY_FIND &&
        R_AddSortedHistoryEntry(&sought, lower) != qfalse) {
        return lower;
    }

    return -1;
}

/* Source: CoDUOMP.exe 0x004c85a0..0x004c8812.
 * Name and source-level callees: same-module Mac symbol
 * R_ShowLightVisCachePoints, whose call graph independently identifies
 * R_SortedHistoryEntry, R_CullPointAndRadius, and R_AddDebugString. Windows
 * proves the exact view-grid conversion, three Z layers, bounded X/Y radius,
 * history rejection, frustum gate, layer colors, scale, and "." marker. */
void R_ShowLightVisCachePoints(void)
{
    int32_t showRadius;
    int32_t centerGridX;
    int32_t centerGridY;
    int32_t centerGridZ;
    int32_t zOffset;
    int32_t yOffset;
    int32_t xOffset;
    vec3_t point;

    if (rendererLightVisHistoryState.history == NULL)
        return;

    showRadius = r_vc_showlog->integer;
    if (showRadius <= 0)
        return;

    /* 0x004c85c8..0x004c864c: inlined FastRound for X/Y and FastFloor for
     * Z, each taking the biased float coordinate. */
    centerGridX = FastRound(tr.viewParms.orientation.origin[0] - LIGHT_VIS_GRID_WORLD_MIN) >> 5;
    centerGridY = FastRound(tr.viewParms.orientation.origin[1] - LIGHT_VIS_GRID_WORLD_MIN) >> 5;
    centerGridZ = FastFloor(tr.viewParms.orientation.origin[2] - LIGHT_VIS_GRID_WORLD_MIN) >> 6;

    /* 0x004c8654..0x004c869d stores the center cell's world point before
     * the loops recompute it per cell. */
    point[0] = (float)((centerGridX - LIGHT_VIS_GRID_XY_BIAS) * LIGHT_VIS_GRID_XY_SCALE);
    point[1] = (float)((centerGridY - LIGHT_VIS_GRID_XY_BIAS) * LIGHT_VIS_GRID_XY_SCALE);
    point[2] = (float)((centerGridZ - LIGHT_VIS_GRID_Z_BIAS) * LIGHT_VIS_GRID_Z_SCALE);

    for (zOffset = -1; zOffset <= 1; ++zOffset) {
        const int32_t gridZ = centerGridZ + zOffset;

        if (gridZ < 0 || (gridZ << LIGHT_VIS_GRID_Z_SHIFT) > LIGHT_VIS_GRID_WORLD_SPAN)
            continue;

        for (yOffset = -showRadius;
             yOffset <= showRadius;
             ++yOffset) {
            const int32_t gridY = centerGridY + yOffset;

            if (gridY < 0 || (gridY << LIGHT_VIS_GRID_XY_SHIFT) > LIGHT_VIS_GRID_WORLD_SPAN)
                continue;

            for (xOffset = -showRadius;
                 xOffset <= showRadius;
                 ++xOffset) {
                const int32_t gridX = centerGridX + xOffset;
                const vec4_t *color;

                if (gridX < 0 || (gridX << LIGHT_VIS_GRID_XY_SHIFT) > LIGHT_VIS_GRID_WORLD_SPAN)
                    continue;
                if (R_SortedHistoryEntry(
                        gridX, gridY, gridZ,
                        LIGHT_VIS_HISTORY_FIND) >= 0) {
                    continue;
                }

                point[0] = (float)((gridX - LIGHT_VIS_GRID_XY_BIAS) *
                                   LIGHT_VIS_GRID_XY_SCALE);
                point[1] = (float)((gridY - LIGHT_VIS_GRID_XY_BIAS) *
                                   LIGHT_VIS_GRID_XY_SCALE);
                point[2] = (float)((gridZ - LIGHT_VIS_GRID_Z_BIAS) *
                                   LIGHT_VIS_GRID_Z_SCALE);

                if (R_CullPointAndRadius(point, 0.0f) != CULL_IN)
                    continue;

                /* 0x004c878c..0x004c879e tests the layer offsets 0 and 1. */
                color = zOffset == 0 || zOffset == 1 ? &colorGreen : &colorYellow;
                R_AddDebugString(point, *color, 1.0f, ".");
            }
        }
    }
}
#endif
