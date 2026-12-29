#include "backend.h"

#include "gl_state.h"

#include <string.h>

enum {
    SHADER_STAGE_STATIC_MODEL_CACHE_STATE = GLS_LIGHTING
};

/* Source: CoDUOMP.exe 0x00503590..0x00503639.
 * Name and ordinary two-argument source boundary: exact same-module Mac
 * symbol R_CanOptimizeStaticModelStage. The Windows selector bytes at
 * 0x00503644 prove the four accepted color generators; the parser's string
 * comparisons at 0x004ff429..0x004ff676 prove their names. */
qboolean R_CanOptimizeStaticModelStage(
    const shaderStage_t *stage, const shaderStage_t *firstStage)
{
    if (stage->bundle[0].numTexMods != 0)
        return qfalse;

    switch (stage->rgbGen) {
    case CGEN_IDENTITY_LIGHTING:
    case CGEN_IDENTITY:
    case CGEN_LIGHTING_DIFFUSE:   /* rgbGen 10: selector table @0x50364d = 0x00
                                   * (accept -> fall through to the alphaGen check).
                                   * A prior pass omitted this accepted case. */
    case CGEN_LIGHTING_PRECALC:
    case CGEN_CONSTANT:
        break;
    default:
        return qfalse;
    }

    switch (stage->alphaGen) {
    case AGEN_UNSPECIFIED:
    case AGEN_IDENTITY:
    case AGEN_CONSTANT:
        break;
    default:
        return qfalse;
    }

    if (firstStage == NULL)
        return qtrue;

    if (stage->rgbGen != firstStage->rgbGen)
        return qfalse;

    if (stage->rgbGen == CGEN_CONSTANT) {
        if (stage->constantColor[0] != firstStage->constantColor[0])
            return qfalse;
        if (stage->constantColor[1] != firstStage->constantColor[1])
            return qfalse;
        if (stage->constantColor[2] != firstStage->constantColor[2])
            return qfalse;
    }

    if (stage->alphaGen != firstStage->alphaGen)
        return qfalse;

    if (stage->alphaGen == AGEN_CONSTANT &&
        stage->constantColor[3] != firstStage->constantColor[3]) {
        return qfalse;
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x00503650..0x005036b9.
 * Name and source-level copy boundary: exact same-module Mac symbol
 * CloneShader. Windows proves the complete 0x198-byte shader copy, clearing
 * all eight 0x688-byte scratch stages, and copying only the live stages. */
void CloneShader(const shader_t *source)
{
    int32_t stageIndex;

    shader = *source;
    memset(stages, 0,
           sizeof(stages));

    for (stageIndex = 0;
         stageIndex < source->numUnfoggedPasses;
         ++stageIndex) {
        shader.stages[stageIndex] =
            &stages[stageIndex];
        stages[stageIndex] = *source->stages[stageIndex];
    }
}

/* Source: CoDUOMP.exe 0x005036c0..0x0050384e.
 * Name and source shape: exact same-module Mac symbol
 * R_CacheableStaticModelShader. Windows behavior is authoritative: a shader
 * with deforms, the high lighting bit, incompatible surface flags, no stages,
 * or an incompatible stage returns NULL. A compatible shader is cached under
 * its '?' prefixed name after removing entity-lighting behavior. */
shader_t *R_CacheableStaticModelShader(const shader_t *source)
{
    enum {
        SHADER_SURFACE_CACHE_MASK_A = 0x3ff5fd00,
        SHADER_SURFACE_CACHE_MASK_B = 0x3ff7fc00
    };
    char cachedName[MAX_QPATH + 1];
    shader_t *cachedShader;
    int32_t stageIndex;

    if (source->numDeforms != 0)
        return NULL;
    if ((source->lightingFlags & SHADER_LIGHTING_PER_ENTITY) != 0)
        return NULL;
    if ((source->surfaceFlags & SHADER_SURFACE_CACHE_MASK_A) != 0 &&
        (source->surfaceFlags & SHADER_SURFACE_CACHE_MASK_B) != 0) {
        return NULL;
    }
    if (source->numUnfoggedPasses == 0)
        return NULL;

    if (R_CanOptimizeStaticModelStage(source->stages[0], NULL) == qfalse)
        return NULL;

    for (stageIndex = 1;
         stageIndex < source->numUnfoggedPasses;
         ++stageIndex) {
        if (R_CanOptimizeStaticModelStage(
                source->stages[stageIndex], source->stages[0]) == qfalse) {
            return NULL;
        }
    }

    /* 0x00503774..0x00503789 and 0x005037b0..0x005037bd: unbounded inline
     * strcpy copies; the stage loop reads the source shader's pass count and
     * the static parse stage array. */
    cachedName[0] = '?';
    strcpy(&cachedName[1], source->name);
    cachedShader = R_FindShaderByName(cachedName);
    if (cachedShader != tr.defaultShader)
        return cachedShader;

    CloneShader(source);
    strcpy(shader.name, cachedName);
    shader.lightingFlags &=
        ~SHADER_LIGHTING_ENTITY_MASK;
    shader.flags |= SHADER_FLAG_ENTITY_MERGABLE;
    shader.optimizedBackend =
        (shader_optimized_backend_t)tr.cachedStaticModelSurfaceType;

    for (stageIndex = 0;
         stageIndex < source->numUnfoggedPasses;
         ++stageIndex) {
        stages[stageIndex].flags &= ~SHADER_LIGHTING_ENTITY_MASK;
        stages[stageIndex].stateBits &= ~SHADER_STAGE_STATIC_MODEL_CACHE_STATE;
    }

    return GeneratePermanentShader();
}
