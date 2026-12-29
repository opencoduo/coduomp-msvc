#ifndef RENDERER_SHADER_PARSE_C_DECLS
#define RENDERER_SHADER_PARSE_C_DECLS
#include "reference_static_assert.h"
#include "backend.h"
#include "gl_api.h"

#include "../client/cinematic.h"
#include "../math/vector_math.h"
#include "../platform/crt_boundary.h"
#include "../surface_types.h"
#include "reference_client_crt.h"
#include "reference_client_crt.h"

#include <ctype.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    R_SHADER_HASH_SIZE = 4096,
    R_SHADER_HASH_CHARACTER_WEIGHT = 119,
    R_MAX_SHADER_FILES = 4096,
    R_MAX_SHADER_STRING_POINTERS = 100000,
    R_MAX_SHADER_BRACE_DEPTH = 5,
    R_INTERNAL_SHADER_TEXCOORD_COMPONENTS = 2,
    R_MAX_TEXTURE_MODIFIERS = 4,
    R_SHADER_TOKEN_COMPARE_LIMIT = 99999,
    R_PARSE_IMAGE_COLOR_SOURCE_FLAG = 0x10,
    R_PARSE_IMAGE_LIGHTMAP_SOURCE_FLAG = 0x20,
    R_PARSE_IMAGE_16_BIT_COLOR_DEPTH = 16,
    R_PARSE_IMAGE_NO_LIGHTMAP_MODE = -1,
    R_PARSE_IMAGE_GRAYMAP_EXCLUDED_MODE_A = -4,
    R_PARSE_IMAGE_GRAYMAP_EXCLUDED_MODE_B = -2,
    R_WATER_MAP_MIN_TEXTURE_SIZE = 4,
    R_WATER_MAP_MAX_TEXTURE_SIZE = 256,
    R_STAGE_TEXMOD_TEXT_SIZE = 1024,
    /* One less than the 18 prefix and suffix characters (0x00502939). */
    R_SHADER_TYPE_PATH_CHARACTER_OVERHEAD = 17
};
 /* 0x038838b8 */

typedef struct shader_text_hash_node_s {
    char *definitionText;
    struct shader_text_hash_node_s *next;
} shader_text_hash_node_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shader_parse, __LINE__, __alignof(shader_text_hash_node_t) == 4,
               "i386 shader-text hash node alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shader_parse, __LINE__, offsetof(shader_text_hash_node_t, definitionText) == 0x00,
               "i386 shader-text definition pointer moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shader_parse, __LINE__, offsetof(shader_text_hash_node_t, next) == 0x04,
               "i386 shader-text collision link moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shader_parse, __LINE__, sizeof(shader_text_hash_node_t) == 0x08,
               "i386 shader-text hash node size changed");

typedef struct shader_multitexture_collapse_rule_s {
    uint32_t firstBlendBits;
    uint32_t secondBlendBits;
    uint32_t textureEnvMode;
    uint32_t collapsedBlendBits;
} shader_multitexture_collapse_rule_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shader_parse, __LINE__, __alignof(shader_multitexture_collapse_rule_t) == 4,
               "i386 multitexture-collapse rule alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shader_parse, __LINE__, offsetof(shader_multitexture_collapse_rule_t,
                        firstBlendBits) == 0x00,
               "i386 first multitexture blend bits moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shader_parse, __LINE__, offsetof(shader_multitexture_collapse_rule_t,
                        secondBlendBits) == 0x04,
               "i386 second multitexture blend bits moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shader_parse, __LINE__, offsetof(shader_multitexture_collapse_rule_t,
                        textureEnvMode) == 0x08,
               "i386 multitexture environment mode moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shader_parse, __LINE__, offsetof(shader_multitexture_collapse_rule_t,
                        collapsedBlendBits) == 0x0c,
               "i386 collapsed multitexture blend bits moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_shader_parse, __LINE__, sizeof(shader_multitexture_collapse_rule_t) == 0x10,
               "i386 multitexture-collapse rule size changed");

/* Source: CoDUOMP.exe 0x004f7150..0x004f727c.
 *
 * Name: same-module Mac symbol MergableShader (original spelling).
 *
 * A mergeable shader must reduce to one ordinary texture image. Images using
 * generated coordinates are remembered separately so the chosen primary image
 * can be rejected if it is also consumed through a non-texture coordinate
 * generator. */
/* Retail MergableShader reserves 0x400 bytes (0x004f7153) for this list. */
#define R_MERGABLE_NON_TEXTURE_IMAGE_LIMIT 256
/* Retail passes pooled string literals (0x005b43c0 and its sibling). */
#define NVRC_FINAL_RGB_LERP_CONTEXT "final rgb lerp function in nvRegCombiners"
#define NVRC_FINAL_RGB_CONTEXT "final rgb function in nvRegCombiners"
#endif /* RENDERER_SHADER_PARSE_C_DECLS */

#if !defined(RENDERER_SHADER_PARSE_C_PIECE) || RENDERER_SHADER_PARSE_C_PIECE == 1
/* tr_shader's region-1 file statics, in retail address order: texMods 0x0387bed0, shader
 * 0x038802d0, rendererPrerequisites 0x03880468..0x03880476, stages 0x03880478, hashTable 0x038838b8 (4096
 * buckets, ending at 0x038878b8) and s_shaderText 0x038878b8 (the combined shader text; its 4096-bucket
 * definition index is at 0x0397a6c0). The Quake 3 tr_shader.c names give retail's key order; the requirement
 * bank's name is chosen for key order (no source name known). A parsed or cloned shader redirects its live
 * stage pointers into the eight-stage bank before GeneratePermanentShader consumes it. */
static texModInfo_t texMods[R_MAX_SHADER_STAGES][R_MAX_TEXTURE_UNITS][R_MAX_TEXTURE_MODIFIERS];
static shader_t shader;
static uint8_t rendererPrerequisites[SHADER_REQUIREMENT_COUNT];
static shaderStage_t stages[R_MAX_SHADER_STAGES];
static shader_t *hashTable[R_SHADER_HASH_SIZE];
static char *s_shaderText;
/* Original collision-node bank 0x038b71c0..0x0397a6c0 (exactly 100000
 * two-pointer records, RTCW shaderStringPointerList) followed by the 4096
 * buckets at 0x0397a6c0 (RTCW shaderChecksumLookup). Separate objects:
 * BuildShaderChecksumLookup 0x00504051 loads the bucket link before storing
 * the new node, which the compiler may only do across distinct arrays.
 * They are the tr_shader unit's whole common group (0x038b71c0, 0x0397a6c0: the first COMMON objects), contiguous
 * in name-key order; the node loop end at 0x00504063 is the bucket base. */
shader_text_hash_node_t shaderStringPointerList[R_MAX_SHADER_STRING_POINTERS];
shader_text_hash_node_t shaderChecksumLookup[R_SHADER_HASH_SIZE];


/* Source: CoDUOMP.exe 0x004f70f0..0x004f70fa.
 * Role name: the Mac traceback table has no separate symbol. The helper uses
 * the original power-of-two predicate; zero also satisfies it, while callers
 * constrain the accepted range separately. External: retail has no call to
 * this body; LTCG inlines it here and into LoadDDS (renderer_image.c). */
qboolean R_IsPowerOfTwo(int32_t value)
{
    return (value & (value - 1)) == 0 ? qtrue : qfalse;
}

/* Source: CoDUOMP.exe 0x004f7100..0x004f7149.
 * The Mac renderer calls each subsystem-local version generateHashValue;
 * this role-qualified name distinguishes the shader-text table hash from the
 * separately recovered image hash with the same original static name. */
uint32_t R_GenerateShaderHashValue(const char *name)
{
    uint32_t hash = 0;
    uint32_t index;

    for (index = 0; name[index] != '\0'; ++index) {
        /* MOVSX at 0x004f7114 passes the original signed byte to tolower. */
        int32_t character =
            coduo_crt_tolower((int8_t)(uint8_t)name[index]);
        if (character == '.')
            break;
        if (character == '\\')
            character = '/';
        hash += (uint32_t)character *
                (R_SHADER_HASH_CHARACTER_WEIGHT + index);
    }

    return hash & (R_SHADER_HASH_SIZE - 1);
}

qboolean MergableShader(shader_t *shader)
{
    image_t *nonTextureImages[R_MERGABLE_NON_TEXTURE_IMAGE_LIMIT];
    int32_t nonTextureImageCount;
    int32_t stageIndex;
    int32_t imageIndex;

    shader->primaryImage = NULL;
    if ((shader->flags & (SHADER_FLAG_DEFAULTED | SHADER_FLAG_SKY)) != 0)
        return qfalse;

    shader->flags |= SHADER_FLAG_DELAYED_IMAGES;

    /* Retail 0x004f717f zeroes the list count only after the early exit. */
    nonTextureImageCount = 0;

    for (stageIndex = 0;
         stageIndex < shader->numUnfoggedPasses;
         ++stageIndex) {
        shaderStage_t *stage = shader->stages[stageIndex];
        /* Retail 0x004f7212 compares the bundle counter unsigned (JB). */
        uint32_t bundleIndex;

        if (stage->vertexProgram != NULL) {
            shader->primaryImage = NULL;
            return qfalse;
        }

        for (bundleIndex = 0;
             bundleIndex < R_MAX_TEXTURE_UNITS;
             ++bundleIndex) {
            if (stage->bundle[bundleIndex].image[0] == NULL)
                break;

            if (stage->bundle[bundleIndex].tcGen != TCGEN_TEXTURE) {
                nonTextureImages[nonTextureImageCount++] =
                    stage->bundle[bundleIndex].image[0];
                continue;
            }

            /* Retail 0x004f71cd..0x004f71dc skips an unanimated white image
             * (JLE on numImageAnimations <= 1). */
            if (stage->bundle[bundleIndex].image[0] == tr.whiteImage &&
                stage->bundle[bundleIndex].numImageAnimations <= 1) {
                continue;
            }

            if (shader->primaryImage != NULL &&
                shader->primaryImage != stage->bundle[bundleIndex].image[0]) {
                shader->primaryImage = NULL;
                return qfalse;
            }

            /* These branches intentionally do not clear a primary image
             * selected by an earlier bundle; that state distinction is
             * explicit in the original return paths. */
            if (stage->bundle[bundleIndex].numTexMods != 0 ||
                stage->bundle[bundleIndex].numImageAnimations > 1 ||
                stage->bundle[bundleIndex].textureShader != NULL) {
                return qfalse;
            }

            shader->primaryImage = stage->bundle[bundleIndex].image[0];
        }
    }

    if (shader->primaryImage == NULL)
        return qfalse;

    for (imageIndex = 0;
         imageIndex < nonTextureImageCount;
         ++imageIndex) {
        if (nonTextureImages[imageIndex] == shader->primaryImage) {
            shader->primaryImage = NULL;
            return qfalse;
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004f7280..0x004f735e.
 *
 * Name: exact same-module Mac symbol UpdateDelayLoadImagesForShader.
 *
 * Delayed image grouping is useful only while a model group is active and its
 * tile mode remains below r_optimizeTextures. Texture quality controls mip
 * reduction separately; changing it must not change packing eligibility.
 * Outside the allowed group/tile mode the original forces each referenced
 * image to load immediately. */
void UpdateDelayLoadImagesForShader(shader_t *shader, qboolean forceLoad)
{
    int32_t stageIndex;

    if ((shader->flags & SHADER_FLAG_DELAYED_IMAGES) == 0)
        return;

    if (tr.delayedImageGroup == 0 ||
        tr.delayedImageGroupTileMode >= r_optimizeTextures->integer) {
        forceLoad = qtrue;
    }

    shader->flags &= ~SHADER_FLAG_DELAYED_IMAGES;

    for (stageIndex = 0;
         stageIndex < shader->numUnfoggedPasses;
         ++stageIndex) {
        shaderStage_t *stage = shader->stages[stageIndex];
        unsigned int bundleIndex;

        for (bundleIndex = 0;
             bundleIndex < R_MAX_TEXTURE_UNITS;
             ++bundleIndex) {
            textureBundle_t *bundle =
                &stage->bundle[bundleIndex];
            int32_t imageIndex;

            if (bundle->image[0] == NULL)
                break;

            /* The machine loop processes images[0] before comparing the
             * incremented index with numImageAnimations. Valid bundle have
             * at least one image; the do/while preserves that exact ordering. */
            imageIndex = 0;
            do {
                image_t *image = bundle->image[imageIndex];
                R_UpdateDelayLoadImage(image, shader, forceLoad);
                if ((image->flags & IMAGE_FLAG_DELAYED_UPLOAD) != 0)
                    shader->flags |= SHADER_FLAG_DELAYED_IMAGES;
                ++imageIndex;
            } while (imageIndex < bundle->numImageAnimations);
        }
    }
}

/* Source: CoDUOMP.exe 0x004f7360..0x004f73c0.
 * Name: exact same-module Mac symbol CompareTexEnvCombineArgs. */
int32_t CompareTexEnvCombineArgs(
    const shader_texture_combine_args_t *second,
    const shader_texture_combine_args_t *first)
{
    int32_t diff;

    diff = second->operation - first->operation;
    if (diff)
        return diff;
    diff = second->sources[0] - first->sources[0];
    if (diff)
        return diff;
    diff = second->sources[1] - first->sources[1];
    if (diff)
        return diff;
    diff = second->sources[2] - first->sources[2];
    if (diff)
        return diff;
    diff = second->operands[0] - first->operands[0];
    if (diff)
        return diff;
    diff = second->operands[1] - first->operands[1];
    if (diff)
        return diff;
    diff = second->operands[2] - first->operands[2];
    if (diff)
        return diff;

    if (second->scale != first->scale)
        return second->scale < first->scale ? -1 : 1;
    return 0;
}

/* Source: CoDUOMP.exe 0x004f73c0..0x004f746c.
 * Name: exact same-module Mac symbol CompareTexEnvCombine. The original first
 * compares the typed-pointer distance and then tests only the first pointer
 * (0x004f73db); all recovered consumers use only its zero/nonzero result. */
int32_t CompareTexEnvCombine(const shader_texture_combine_t *first,
                             const shader_texture_combine_t *second)
{
    int32_t diff;

    diff = first - second;
    if (diff != 0 || first == NULL)
        return diff;

    diff = CompareTexEnvCombineArgs(&first->rgb, &second->rgb);
    if (diff)
        return diff;
    diff = CompareTexEnvCombineArgs(&first->alpha, &second->alpha);
    if (diff)
        return diff;

    if (first->environmentColor[0] != second->environmentColor[0])
        return first->environmentColor[0] < second->environmentColor[0] ? -1 : 1;
    if (first->environmentColor[1] != second->environmentColor[1])
        return first->environmentColor[1] < second->environmentColor[1] ? -1 : 1;
    if (first->environmentColor[2] != second->environmentColor[2])
        return first->environmentColor[2] < second->environmentColor[2] ? -1 : 1;
    if (first->environmentColor[3] != second->environmentColor[3])
        return first->environmentColor[3] < second->environmentColor[3] ? -1 : 1;
    return 0;
}

/* Source: CoDUOMP.exe 0x004f7470..0x004f74c4.
 * Name: exact same-module Mac symbol CompareNvTexShaders. */
int32_t CompareNvTexShaders(const shader_texture_shader_t *first,
                            const shader_texture_shader_t *second)
{
    /* Retail 0x004f7470 orders distinct records by pointer distance and
     * compares the fields of one shared record by subtraction. */
    int32_t difference = first - second;

    if (difference != 0 || first == NULL)
        return difference;
    if ((difference = first->operation - second->operation) != 0)
        return difference;
    if ((difference = first->previousTextureInput -
                      second->previousTextureInput) != 0)
        return difference;
    if ((difference = first->dotProductMapping -
                      second->dotProductMapping) != 0)
        return difference;
    if ((difference = first->parameters.cullModes[0] -
                      second->parameters.cullModes[0]) != 0)
        return difference;
    if ((difference = first->parameters.cullModes[1] -
                      second->parameters.cullModes[1]) != 0)
        return difference;
    if ((difference = first->parameters.cullModes[2] -
                      second->parameters.cullModes[2]) != 0)
        return difference;
    return first->parameters.cullModes[3] - second->parameters.cullModes[3];
}

/* Source: CoDUOMP.exe 0x004f74d0..0x004f7502.
 * Name: exact same-module Mac symbol CompareNvRegisterCombiners. */
int32_t CompareNvRegisterCombiners(
    const renderer_register_combiners_t *first,
    const renderer_register_combiners_t *second)
{
    /* Retail 0x004f74d0: pointer distance first, then memcmp of a shared
     * record; null pointers are not special-cased. */
    const int32_t difference = first - second;

    if (difference != 0 || first == NULL)
        return difference;
    return memcmp(first, second, sizeof(*first));
}

/* Source: CoDUOMP.exe 0x004f7510..0x004f758e.
 * Name: exact same-module Mac symbol CompareWaveForms. */
int32_t CompareWaveForms(const waveForm_t *first,
                         const waveForm_t *second)
{
    if (first->func != second->func)
        return first->func - second->func;

    if (first->base != second->base)
        return first->base < second->base ? -1 : 1;
    if (first->amplitude != second->amplitude)
        return first->amplitude < second->amplitude ? -1 : 1;
    if (first->phase != second->phase)
        return first->phase < second->phase ? -1 : 1;
    if (first->frequency != second->frequency)
        return first->frequency < second->frequency ? -1 : 1;
    return 0;
}

/* Source: CoDUOMP.exe 0x004f7590..0x004f77d6.
 *
 * Name: exact same-module Mac symbol CompareTextureBundles.
 *
 * The designated image pair permits one image substitution at animation frame
 * zero. Every later frame must retain pointer identity. Retail
 * 0x004f759d..0x004f77cc returns the first nonzero difference itself: typed
 * pointer distances, field differences and memcmp results, which order the
 * qsort in R_MergeShadersForImageSheets. */
int32_t CompareTextureBundles(
    const textureBundle_t *first,
    const textureBundle_t *second,
    const image_t *firstEquivalentImage,
    const image_t *secondEquivalentImage)
{
    int32_t diff;
    int32_t i;

    diff = first->image[0] - second->image[0];
    if (diff) {
        if (first->image[0] != firstEquivalentImage ||
            second->image[0] != secondEquivalentImage)
            return diff;
    }
    if (!first->image[0] || !second->image[0])
        return diff;

    if (first->numImageAnimations > 1 || second->numImageAnimations > 1) {
        diff = first->numImageAnimations - second->numImageAnimations;
        if (diff)
            return diff;
        if (first->imageAnimationSpeed != second->imageAnimationSpeed)
            return first->imageAnimationSpeed < second->imageAnimationSpeed ? -1 : 1;
        /* Retail 0x4f7640 compares every later frame of the first bundle
         * with the second bundle's frame one; apparently an original-source
         * slip, kept as shipped. */
        for (i = 1; i < first->numImageAnimations; i++) {
            diff = first->image[i] - second->image[1];
            if (diff)
                return diff;
        }
    }

    diff = first->waterMap - second->waterMap;
    if (diff)
        return diff;
    diff = first->texCoordComponentCount - second->texCoordComponentCount;
    if (diff)
        return diff;
    diff = first->textureEnvMode - second->textureEnvMode;
    if (diff)
        return diff;
    diff = first->tcGen - second->tcGen;
    if (diff)
        return diff;

    if (first->tcGen != TCGEN_TEXTURE) {
        if (first->tcGen == TCGEN_VECTOR) {
            diff = memcmp(first->tcGenVectors, second->tcGenVectors,
                          sizeof(first->tcGenVectors));
            if (diff)
                return diff;
        }

        diff = first->numTexMods - second->numTexMods;
        if (diff)
            return diff;
        for (i = 0; i < first->numTexMods; i++) {
            diff = memcmp(&first->texMods[i], &second->texMods[i],
                          sizeof(first->texMods[i]));
            if (diff)
                return diff;
        }

        /* Retail 0x4f7767..0x4f7773 passes first's shader in ECX. */
        diff = CompareNvTexShaders(first->textureShader,
                                   second->textureShader);
        if (diff)
            return diff;
    }

    diff = first->videoMapHandle - second->videoMapHandle;
    if (diff)
        return diff;
    diff = first->isLightmap - second->isLightmap;
    if (diff)
        return diff;
    diff = first->isVideoMap - second->isVideoMap;
    if (diff)
        return diff;
    diff = first->clampAnimation - second->clampAnimation;
    if (diff)
        return diff;

    return CompareTexEnvCombine(first->textureCombine,
                                second->textureCombine);
}

/* Source: CoDUOMP.exe 0x004f77e0..0x004f7a17.
 *
 * Name: exact same-module Mac symbol CompareMergableShaders.
 *
 * Only state that affects merge compatibility is compared. In particular,
 * waveform payloads are conditional on their generators, and constant color
 * channels follow the two separate color/alpha gates proven by the switch
 * branches. */
int32_t CompareMergableShaders(const shader_t *left,
                               const shader_t *right,
                               const image_t *leftImage,
                               const image_t *rightImage)
{
    const shaderStage_t *leftStage;
    const shaderStage_t *rightStage;
    int32_t stageIndex;
    int32_t bundleIndex;
    int32_t diff;

    if (left == right)
        return 0;

    /* Retail returns each first nonzero difference straight from its SUB. */
    diff = left->lightmapIndex - right->lightmapIndex;
    if (diff)
        return diff;
    diff = left->flags - right->flags;
    if (diff)
        return diff;
    diff = left->surfaceFlags - right->surfaceFlags;
    if (diff)
        return diff;
    diff = left->lightingFlags - right->lightingFlags;
    if (diff)
        return diff;
    if (left->sort != right->sort)
        return left->sort < right->sort ? -1 : 1;
    diff = left->cullType - right->cullType;
    if (diff)
        return diff;
    diff = left->numUnfoggedPasses - right->numUnfoggedPasses;
    if (diff)
        return diff;

    for (stageIndex = 0; stageIndex < left->numUnfoggedPasses; ++stageIndex) {
        leftStage = left->stages[stageIndex];
        rightStage = right->stages[stageIndex];

        diff = leftStage->flags - rightStage->flags;
        if (diff)
            return diff;

        for (bundleIndex = 0; bundleIndex < R_MAX_TEXTURE_UNITS; ++bundleIndex) {
            diff = CompareTextureBundles(&leftStage->bundle[bundleIndex],
                                         &rightStage->bundle[bundleIndex],
                                         leftImage, rightImage);
            if (diff)
                return diff;
        }

        diff = leftStage->fragmentShaderATI - rightStage->fragmentShaderATI;
        if (diff)
            return diff;
        diff = CompareNvRegisterCombiners(leftStage->registerCombiners,
                                          rightStage->registerCombiners);
        if (diff)
            return diff;

        diff = leftStage->rgbGen - rightStage->rgbGen;
        if (diff)
            return diff;
        /* Retail 0x004f7937..0x004f799a: a waveform falls through to the
         * constant case, which compares only the three color bytes. */
        switch (leftStage->rgbGen) {
        case CGEN_WAVEFORM:
            diff = CompareWaveForms(&leftStage->rgbWave, &rightStage->rgbWave);
            if (diff)
                return diff;
        case CGEN_CONSTANT:
            diff = leftStage->constantColor[0] - rightStage->constantColor[0];
            if (diff)
                return diff;
            diff = leftStage->constantColor[1] - rightStage->constantColor[1];
            if (diff)
                return diff;
            diff = leftStage->constantColor[2] - rightStage->constantColor[2];
            if (diff)
                return diff;
            break;
        default:
            break;
        }

        diff = leftStage->alphaGen - rightStage->alphaGen;
        if (diff)
            return diff;
        switch (leftStage->alphaGen) {
        case AGEN_WAVEFORM:
            diff = CompareWaveForms(&leftStage->alphaWave, &rightStage->alphaWave);
            if (diff)
                return diff;
        case AGEN_CONSTANT:
            diff = leftStage->constantColor[3] - rightStage->constantColor[3];
            if (diff)
                return diff;
            break;
        default:
            break;
        }

        diff = leftStage->stateBits - rightStage->stateBits;
        if (diff)
            return diff;
    }

    return 0;
}

/* Source: CoDUOMP.exe 0x004f7a20..0x004f7a9a.
 * Name: exact same-module Mac symbol MatchShaderTokenOnLine. */
qboolean MatchShaderTokenOnLine(char **text, const char *expected,
                                const char *functionName)
{
    const char *token = Com_ParseOnLine(text);
    /* _stricmp at 0x0057e52f: the token match is case-insensitive. */
    if (coduo_crt_stricmp(token, expected) != 0) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: %s missing '%s', found '%s' instead in shader '%s'\n",
            functionName, expected, token, shader.name);
        return qfalse;
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004f7aa0..0x004f7b0d.
 * Name: exact same-module Mac symbol MatchShaderToken. */
qboolean MatchShaderToken(char **text, const char *expected,
                          const char *functionName)
{
    const char *token = Com_Parse(text);
    /* _stricmp at 0x0057e52f: the token match is case-insensitive. */
    if (coduo_crt_stricmp(token, expected) != 0) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: %s missing '%s', found '%s' instead in shader '%s'\n",
            functionName, expected, token, shader.name);
        return qfalse;
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004f7b10..0x004f7c66.
 * Name and ordinary three-argument signature: exact same-module Mac symbol
 * ParseVector. Every element, including both parentheses, must remain on the
 * current line. */
qboolean ParseVector(char **text, int32_t componentCount, float *values)
{
    const char *token = Com_ParseOnLine(text);
    int32_t component;
    if (strcmp(token, "(") != 0) {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: missing parenthesis in shader '%s'\n",
                  shader.name);
        return qfalse;
    }

    for (component = 0;
         component < componentCount;
         ++component) {
        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing vector element in shader '%s'\n",
                      shader.name);
            return qfalse;
        }
        values[component] = (float)coduo_compat_atof(token);
    }

    token = Com_ParseOnLine(text);
    if (strcmp(token, ")") != 0) {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: missing parenthesis in shader '%s'\n",
                  shader.name);
        return qfalse;
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004f7c70..0x004f7cde.
 * Name: exact same-module Mac symbol NameToAFunc. */
uint32_t NameToAFunc(const char *name)
{
    if (Q_stricmp(name, "GT0") == 0)
        return GLS_ATEST_GT_0;
    if (Q_stricmp(name, "LT128") == 0)
        return GLS_ATEST_LT_128;
    if (Q_stricmp(name, "GE128") == 0)
        return GLS_ATEST_GE_128;

    ri.Printf(R_PRINT_WARNING,
              "WARNING: invalid alphaFunc name '%s' in shader '%s'\n",
              name, shader.name);
    return 0;
}

/* Source: CoDUOMP.exe 0x004f7ce0..0x004f7de1.
 * Name: exact same-module Mac symbol NameToSrcBlendMode. */
uint32_t NameToSrcBlendMode(const char *name)
{
    if (Q_stricmp(name, "GL_ONE") == 0)
        return GLS_SRCBLEND_ONE;
    if (Q_stricmp(name, "GL_ZERO") == 0)
        return GLS_SRCBLEND_ZERO;
    if (Q_stricmp(name, "GL_DST_COLOR") == 0)
        return GLS_SRCBLEND_DST_COLOR;
    if (Q_stricmp(name, "GL_ONE_MINUS_DST_COLOR") == 0)
        return GLS_SRCBLEND_ONE_MINUS_DST_COLOR;
    if (Q_stricmp(name, "GL_SRC_ALPHA") == 0)
        return GLS_SRCBLEND_SRC_ALPHA;
    if (Q_stricmp(name, "GL_ONE_MINUS_SRC_ALPHA") == 0)
        return GLS_SRCBLEND_ONE_MINUS_SRC_ALPHA;
    if (Q_stricmp(name, "GL_DST_ALPHA") == 0)
        return GLS_SRCBLEND_DST_ALPHA;
    if (Q_stricmp(name, "GL_ONE_MINUS_DST_ALPHA") == 0)
        return GLS_SRCBLEND_ONE_MINUS_DST_ALPHA;
    if (Q_stricmp(name, "GL_SRC_ALPHA_SATURATE") == 0)
        return GLS_SRCBLEND_ALPHA_SATURATE;

    ri.Printf(
        R_PRINT_WARNING,
        "WARNING: unknown blend mode '%s' in shader '%s', "
        "substituting GL_ONE\n",
        name, shader.name);
    return GLS_SRCBLEND_ONE;
}

/* Source: CoDUOMP.exe 0x004f7df0..0x004f7edb.
 * Name: exact same-module Mac symbol NameToDstBlendMode. */
uint32_t NameToDstBlendMode(const char *name)
{
    if (Q_stricmp(name, "GL_ONE") == 0)
        return GLS_DSTBLEND_ONE;
    if (Q_stricmp(name, "GL_ZERO") == 0)
        return GLS_DSTBLEND_ZERO;
    if (Q_stricmp(name, "GL_SRC_ALPHA") == 0)
        return GLS_DSTBLEND_SRC_ALPHA;
    if (Q_stricmp(name, "GL_ONE_MINUS_SRC_ALPHA") == 0)
        return GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA;
    if (Q_stricmp(name, "GL_DST_ALPHA") == 0)
        return GLS_DSTBLEND_DST_ALPHA;
    if (Q_stricmp(name, "GL_ONE_MINUS_DST_ALPHA") == 0)
        return GLS_DSTBLEND_ONE_MINUS_DST_ALPHA;
    if (Q_stricmp(name, "GL_SRC_COLOR") == 0)
        return GLS_DSTBLEND_SRC_COLOR;
    if (Q_stricmp(name, "GL_ONE_MINUS_SRC_COLOR") == 0)
        return GLS_DSTBLEND_ONE_MINUS_SRC_COLOR;

    ri.Printf(
        R_PRINT_WARNING,
        "WARNING: unknown blend mode '%s' in shader '%s', "
        "substituting GL_ONE\n",
        name, shader.name);
    return GLS_DSTBLEND_ONE;
}

/* Source: CoDUOMP.exe 0x004f7ee0..0x004f7f9f.
 * Name: exact same-module Mac symbol NameToGenFunc. */
shader_wave_func_t NameToGenFunc(const char *name)
{
    if (Q_stricmp(name, "sin") == 0)
        return SHADER_WAVE_SIN;
    if (Q_stricmp(name, "square") == 0)
        return SHADER_WAVE_SQUARE;
    if (Q_stricmp(name, "triangle") == 0)
        return SHADER_WAVE_TRIANGLE;
    if (Q_stricmp(name, "sawtooth") == 0)
        return SHADER_WAVE_SAWTOOTH;
    if (Q_stricmp(name, "inversesawtooth") == 0)
        return SHADER_WAVE_INVERSE_SAWTOOTH;
    if (Q_stricmp(name, "noise") == 0)
        return SHADER_WAVE_NOISE;

    ri.Printf(R_PRINT_WARNING,
              "WARNING: invalid genfunc name '%s' in shader '%s'\n",
              name, shader.name);
    return SHADER_WAVE_SIN;
}

/* Source: CoDUOMP.exe 0x004f7fa0..0x004f8069.
 * Name: exact same-module Mac symbol ParseWaveForm. */
void ParseWaveForm(char **text, waveForm_t *waveform)
{
    const char *token = Com_ParseOnLine(text);
    if (token[0] == '\0')
        goto missing_parameter;
    waveform->func = NameToGenFunc(token);

    token = Com_ParseOnLine(text);
    if (token[0] == '\0')
        goto missing_parameter;
    waveform->base = (float)coduo_compat_atof(token);

    token = Com_ParseOnLine(text);
    if (token[0] == '\0')
        goto missing_parameter;
    waveform->amplitude = (float)coduo_compat_atof(token);

    token = Com_ParseOnLine(text);
    if (token[0] == '\0')
        goto missing_parameter;
    waveform->phase = (float)coduo_compat_atof(token);

    token = Com_ParseOnLine(text);
    if (token[0] == '\0')
        goto missing_parameter;
    waveform->frequency = (float)coduo_compat_atof(token);
    return;

missing_parameter:
    ri.Printf(R_PRINT_WARNING,
              "WARNING: missing waveform parm in shader '%s'\n",
              shader.name);
}

/* Source: CoDUOMP.exe 0x004f8070..0x004f8099.
 * Name: exact same-module Mac symbol MaxWaveFormDeformation. */
float MaxWaveFormDeformation(const waveForm_t *waveform)
{
    return __max(fabs(waveform->base - waveform->amplitude), fabs(waveform->base + waveform->amplitude));
}

/* Source: CoDUOMP.exe 0x004f80a0..0x004f85f3.
 *
 * Name: exact same-module Mac symbol ParseTexMod.
 *
 * The Windows register allocation receives stage in ECX and bundleIndex in
 * EAX, so its stage-relative accesses are four bytes beyond the corresponding
 * textureBundle_t offsets. Parameters already parsed before a missing
 * later parameter remain written, while the modifier type and count change
 * only after a complete recognized mode. An unknown mode still consumes one
 * of the four modifier slots, exactly as the original does. Parameter order
 * follows the Mac caller (r3 = text, r4 = stage, r5 = bundle) and Q3, which
 * also take the text first. */
void ParseTexMod(char *_text, shaderStage_t *stage, int32_t bundleIndex)
{
    char **text = &_text;
    texModInfo_t *texMod;
    const char *token;

    /* Retail returns after each ri.Error call (0x004f80cd, 0x004f8104). */
    if (stage->bundle[bundleIndex].numTexMods == R_MAX_TEXTURE_MODIFIERS) {
        ri.Error(ERR_DROP,
                 "\x15" "ERROR: too many tcMod stages in shader '%s'\n",
                 shader.name);
        return;
    }

    texMod = &stage->bundle[bundleIndex].texMods[stage->bundle[bundleIndex].numTexMods];
    token = Com_ParseOnLine(text);

    if (stage->bundle[bundleIndex].image[0] == NULL) {
        ri.Error(ERR_DROP,
                 "\x15" "ERROR: tcMod stage before texture in shader '%s'\n",
                 shader.name);
        return;
    }

    /* Mac and retail (0x004f814a, the shared warning at 0x004f85cc) end
     * every recognised arm at one modifier-count increment; any other
     * cube-map tcMod is unknown and the ordinary modes are never tried. */
    if (stage->bundle[bundleIndex].image[0]->target == GL_TEXTURE_CUBE_MAP_ARB) {
        if (Q_stricmp(token, "negate") == 0 ||
            Q_stricmp(token, "reverse") == 0) {
            texMod->type = TMOD_CUBEMAP_NEGATE;
        } else if (Q_stricmp(token, "bumpmapFrame") == 0) {
            texMod->type = TMOD_CUBEMAP_BUMPMAP_FRAME;
            shader.surfaceFlags |=
                SHADER_SURFACE_REQUIRES_VERTEX_BASIS;
        } else {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: unknown or invalid tcMod '%s' in shader '%s'\n",
                      token, shader.name);
        }
    } else if (Q_stricmp(token, "swap") == 0) {
        texMod->type = TMOD_SWAP;
    } else if (Q_stricmp(token, "turb") == 0) {
        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing tcMod turb parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->wave.base = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing tcMod turb in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->wave.amplitude = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing tcMod turb in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->wave.phase = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing tcMod turb in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->wave.frequency = (float)coduo_compat_atof(token);

        texMod->type = TMOD_TURBULENT;
        shader.surfaceFlags |=
            SHADER_SURFACE_TIME_DEPENDENT;
    } else if (Q_stricmp(token, "scale") == 0) {
        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing scale parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->scale[0] = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing scale parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->scale[1] = (float)coduo_compat_atof(token);

        texMod->type = TMOD_SCALE;
    } else if (Q_stricmp(token, "scroll") == 0) {
        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing scale scroll parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->scroll[0] = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing scale scroll parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->scroll[1] = (float)coduo_compat_atof(token);

        texMod->type = TMOD_SCROLL;
        shader.surfaceFlags |=
            SHADER_SURFACE_TIME_DEPENDENT;
    } else if (Q_stricmp(token, "stretch") == 0) {
        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing stretch parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->wave.func = NameToGenFunc(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing stretch parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->wave.base = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing stretch parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->wave.amplitude = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing stretch parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->wave.phase = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing stretch parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->wave.frequency = (float)coduo_compat_atof(token);

        texMod->type = TMOD_STRETCH;
        shader.surfaceFlags |=
            SHADER_SURFACE_TIME_DEPENDENT;
    } else if (Q_stricmp(token, "transform") == 0) {
        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing transform parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->matrix[0][0] = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing transform parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->matrix[0][1] = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing transform parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->matrix[1][0] = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing transform parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->matrix[1][1] = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing transform parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->translate[0] = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing transform parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->translate[1] = (float)coduo_compat_atof(token);

        texMod->type = TMOD_TRANSFORM;
    } else if (Q_stricmp(token, "rotate") == 0) {
        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing tcMod rotate parms in shader '%s'\n",
                      shader.name);
            return;
        }
        texMod->rotateSpeed = (float)coduo_compat_atof(token);

        texMod->type = TMOD_ROTATE;
        shader.surfaceFlags |=
            SHADER_SURFACE_TIME_DEPENDENT;
    } else if (Q_stricmp(token, "entityTranslate") == 0) {
        texMod->type = TMOD_ENTITY_TRANSLATE;
    } else {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: unknown or invalid tcMod '%s' in shader '%s'\n",
                  token, shader.name);
    }
    ++stage->bundle[bundleIndex].numTexMods;
}

/* texEnvCombine source spellings: CoDUOMP.exe .rdata 0x00590f68..0x00591067
 * (sixteen {name, source, operand, alpha} records; names "Ct".."1-Ap" at
 * 0x005b6168 down to 0x005b610c, emitted between ParseTexMod's and
 * ParseTexEnvCombineFunction's literals, so defined here). No retail code
 * reads it: ParseTexEnvCombineFunction (0x004f8953..0x004f897c) spells the
 * same mapping as a compare chain. Name not recovered. */
typedef struct {
    const char *name;
    GLenum source;
    GLenum operand;
    qboolean alpha;
} shader_tex_env_combine_source_t;

const shader_tex_env_combine_source_t texEnvCombineSources[] = {
    {"Ct", GL_TEXTURE, GL_SRC_COLOR, qfalse},
    {"1-Ct", GL_TEXTURE, GL_ONE_MINUS_SRC_COLOR, qfalse},
    {"At", GL_TEXTURE, GL_SRC_ALPHA, qtrue},
    {"1-At", GL_TEXTURE, GL_ONE_MINUS_SRC_ALPHA, qtrue},
    {"Cc", GL_CONSTANT_EXT, GL_SRC_COLOR, qfalse},
    {"1-Cc", GL_CONSTANT_EXT, GL_ONE_MINUS_SRC_COLOR, qfalse},
    {"Ac", GL_CONSTANT_EXT, GL_SRC_ALPHA, qtrue},
    {"1-Ac", GL_CONSTANT_EXT, GL_ONE_MINUS_SRC_ALPHA, qtrue},
    {"Cf", GL_PRIMARY_COLOR_EXT, GL_SRC_COLOR, qfalse},
    {"1-Cf", GL_PRIMARY_COLOR_EXT, GL_ONE_MINUS_SRC_COLOR, qfalse},
    {"Af", GL_PRIMARY_COLOR_EXT, GL_SRC_ALPHA, qtrue},
    {"1-Af", GL_PRIMARY_COLOR_EXT, GL_ONE_MINUS_SRC_ALPHA, qtrue},
    {"Cp", GL_PREVIOUS_EXT, GL_SRC_COLOR, qfalse},
    {"1-Cp", GL_PREVIOUS_EXT, GL_ONE_MINUS_SRC_COLOR, qfalse},
    {"Ap", GL_PREVIOUS_EXT, GL_SRC_ALPHA, qtrue},
    {"1-Ap", GL_PREVIOUS_EXT, GL_ONE_MINUS_SRC_ALPHA, qtrue}
};

/* Source: CoDUOMP.exe 0x004f8600..0x004f8b91.
 *
 * Name: exact same-module Mac symbol ParseTexEnvCombineFunction.
 *
 * Sources use a compact two-character grammar: the first character selects
 * the color/alpha operand and the second selects texture, constant, primary,
 * or previous as the source. A leading "1 -" changes only the operand to its
 * one-minus form. Fields written before a later syntax failure intentionally
 * remain written, matching the original parser scratch behavior. */
/* Inline invalid-source reports (Quake III style, merged by the compiler) give the retail
 * literal order 0x005b5cf0..0x005b5d48. */
qboolean ParseTexEnvCombineFunction(
    shader_texture_combine_args_t *arguments,
    qboolean alphaChannel, char **text)
{
    int32_t argumentCount;
    const char *token;
    int32_t argumentIndex;
    /* Retail 0x004f8615 clears this two-byte expected-token buffer; each
     * argument writes ',' or ')' into its first byte (0x004f89a9). */
    char separator[2] = {0, 0};

    if (MatchShaderTokenOnLine(
            text, "=", "texEnvCombine funxtion") == qfalse) {
        return qfalse;
    }

    token = Com_ParseOnLine(text);
    if (token[0] == '\0') {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: missing equation name in texEnvCombine function "
            "in shader '%s'\n",
            shader.name);
        return qfalse;
    }

    if (Q_stricmp(token, "REPLACE") == 0) {
        arguments->operation = GL_REPLACE;
        argumentCount = 1;
    } else if (Q_stricmp(token, "MODULATE") == 0) {
        arguments->operation = GL_MODULATE;
        argumentCount = 2;
    } else if (Q_stricmp(token, "ADD") == 0) {
        arguments->operation = GL_ADD;
        argumentCount = 2;
    } else if (Q_stricmp(token, "ADD_SIGNED_ARB") == 0) {
        arguments->operation = GL_ADD_SIGNED_EXT;
        argumentCount = 2;
    } else if (Q_stricmp(token, "SUBTRACT_ARB") == 0) {
        arguments->operation = GL_SUBTRACT_ARB;
        argumentCount = 2;
    } else if (Q_stricmp(token, "INTERPOLATE_ARB") == 0) {
        arguments->operation = GL_INTERPOLATE_EXT;
        argumentCount = 3;
    } else if (Q_stricmp(token, "DOT3_RGB_ARB") == 0) {
        if (rendererPrerequisites[
                SHADER_REQUIREMENT_TEXTURE_ENV_DOT3_ARB] == 0) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: shader '%s' uses DOT3_RGB_ARB without "
                "'requires GL_ARB_texture_env_dot3'\n",
                shader.name);
            return qfalse;
        }
        if (alphaChannel != qfalse) {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: DOT3_RGB_ARB only valid for rgb channel\n");
            return qfalse;
        }
        arguments->operation = GL_DOT3_RGB_ARB;
        argumentCount = 2;
    } else if (Q_stricmp(token, "DOT3_RGBA_ARB") == 0) {
        if (rendererPrerequisites[
                SHADER_REQUIREMENT_TEXTURE_ENV_DOT3_ARB] == 0) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: shader '%s' uses DOT3_RGBA_ARB without "
                "'requires GL_ARB_texture_env_dot3'\n",
                shader.name);
            return qfalse;
        }
        if (alphaChannel != qfalse) {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: DOT3_RGBA_ARB only valid for rgb channel\n");
            return qfalse;
        }
        arguments->operation = GL_DOT3_RGBA_ARB;
        argumentCount = 2;
    } else {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: unknown equation name '%s' in texEnvCombine "
            "in shader '%s'\n",
            token, shader.name);
        return qfalse;
    }

    if (MatchShaderTokenOnLine(
            text, "(", "texEnvCombine function") == qfalse) {
        return qfalse;
    }

    for (argumentIndex = 0;
         argumentIndex < argumentCount;
         ++argumentIndex) {
        qboolean oneMinusSource;

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: missing argument in texEnvCombine function "
                "in shader '%s'\n",
                shader.name);
            return qfalse;
        }
        /* Mac 0x95c98 clears the flag after the missing-argument test (`li r16,0` before Q_stricmp). With the
         * clear here the `+ 1` separator select below keeps retail's allocation. */
        oneMinusSource = qfalse;

        if (Q_stricmp(token, "1") == 0) {
            oneMinusSource = qtrue;
            if (MatchShaderTokenOnLine(
                    text, "-",
                    "after 1 for 1 - source in texEnvCombine function:") ==
                qfalse) {
                return qfalse;
            }
            if (argumentIndex == 2) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: the third argument cannot be 1 - source "
                    "for texEnvCombine function in shader '%s'\n",
                    shader.name);
                return qfalse;
            }

            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing source for 1 - source in "
                    "texEnvCombine function in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
        }

        if (token[1] == '\0' || token[2] != '\0') {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: '%s' is not a valid source for texEnvCombine "
                "function in shader '%s'\n",
                token, shader.name);
            return qfalse;
        }

        if (token[0] == 'C') {
            if (alphaChannel != qfalse) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: '%s' is not a valid source for "
                    "texEnvCombine alpha function in shader '%s'\n",
                    token, shader.name);
                return qfalse;
            }
            if (argumentIndex == 2) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: the third argument must be an alpha for "
                    "texEnvCombine function in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            arguments->operands[argumentIndex] =
                oneMinusSource != qfalse
                    ? GL_ONE_MINUS_SRC_COLOR
                    : GL_SRC_COLOR;
        } else if (token[0] == 'A') {
            arguments->operands[argumentIndex] =
                oneMinusSource != qfalse
                    ? GL_ONE_MINUS_SRC_ALPHA
                    : GL_SRC_ALPHA;
        } else {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: '%s' is not a valid source for texEnvCombine "
                "function in shader '%s'\n",
                token, shader.name);
            return qfalse;
        }

        /* Retail 0x004f8953..0x004f897c is a compare chain, not a table. */
        if (token[1] == 't') {
            arguments->sources[argumentIndex] = GL_TEXTURE;
        } else if (token[1] == 'c') {
            arguments->sources[argumentIndex] = GL_CONSTANT_EXT;
        } else if (token[1] == 'f') {
            arguments->sources[argumentIndex] = GL_PRIMARY_COLOR_EXT;
        } else if (token[1] == 'p') {
            arguments->sources[argumentIndex] = GL_PREVIOUS_EXT;
        } else {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: '%s' is not a valid source for texEnvCombine "
                "function in shader '%s'\n",
                token, shader.name);
            return qfalse;
        }

        /* Retail selects the separator branch-free (setne/dec/and 0xfd/add 0x2c at 0x004f8997) from the
         * `argumentIndex + 1` it shares with the loop increment; Mac 0x95eb4 compares the same `i + 1` with the
         * count. With oneMinusSource cleared after the missing-argument test this ternary is retail's 1425-byte
         * body; with the clear at the declaration the `+ 1` temp outranks token (1402 bytes). */
        separator[0] = argumentIndex + 1 == argumentCount ? ')' : ',';
        if (MatchShaderTokenOnLine(
                text, separator, "texEnvCombine function") == qfalse) {
            return qfalse;
        }
    }

    arguments->scale = 1.0f;
    token = Com_ParseOnLine(text);
    if (token[0] != '\0') {
        if (token[0] != '*') {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: unknown token '%s' following texEnvCombine "
                "function in shader '%s'\n",
                token, shader.name);
            return qfalse;
        }

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: missing scale for texEnvCombine function "
                "in shader '%s'\n",
                shader.name);
            return qfalse;
        }

        arguments->scale = (float)coduo_compat_atof(token);
        if (arguments->scale != 1.0f &&
            arguments->scale != 2.0f &&
            arguments->scale != 4.0f) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: bad scale '%s' for texEnvCombine function "
                "in shader '%s'\n",
                token, shader.name);
            return qfalse;
        }
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004f8ba0..0x004f8ff2.
 *
 * Name: exact same-module Mac symbol ParseTextureEnvCombine.
 *
 * The combine record is attached to the bundle before any syntax checks.
 * Consequently a failed parse retains both the allocation and every field
 * written before the failure; no cleanup or rollback is performed. */
/* The empty-token test joins the rgb test, matching the retail literal order
 * 0x005b5950..0x005b59e0. */
qboolean ParseTextureEnvCombine(
    textureBundle_t *bundle, char **text)
{
    const char *token;

    /* Retail 0x004f8ba0.. reloads bundle->textureCombine for every store. */
    bundle->textureEnvMode = GL_COMBINE_ARB;
    bundle->textureCombine = ri.Hunk_Alloc(sizeof(*bundle->textureCombine));

    bundle->textureCombine->rgb.operation = GL_REPLACE;
    bundle->textureCombine->rgb.scale = 1.0f;
    bundle->textureCombine->rgb.sources[0] = GL_TEXTURE;
    bundle->textureCombine->rgb.sources[1] = GL_TEXTURE;
    bundle->textureCombine->rgb.sources[2] = GL_TEXTURE;
    bundle->textureCombine->rgb.operands[0] = GL_SRC_COLOR;
    bundle->textureCombine->rgb.operands[1] = GL_SRC_COLOR;
    bundle->textureCombine->rgb.operands[2] = GL_SRC_ALPHA;

    bundle->textureCombine->alpha.operation = GL_REPLACE;
    bundle->textureCombine->alpha.scale = 1.0f;
    bundle->textureCombine->alpha.sources[0] = GL_TEXTURE;
    bundle->textureCombine->alpha.sources[1] = GL_TEXTURE;
    bundle->textureCombine->alpha.sources[2] = GL_TEXTURE;
    bundle->textureCombine->alpha.operands[0] = GL_SRC_ALPHA;
    bundle->textureCombine->alpha.operands[1] = GL_SRC_ALPHA;
    bundle->textureCombine->alpha.operands[2] = GL_SRC_ALPHA;

    if (MatchShaderToken(text, "{", "texEnvCombine") == qfalse)
        return qfalse;

    Com_SkipRestOfLine(text);
    bundle->textureCombine->environmentColor[0] = 1.0f;
    bundle->textureCombine->environmentColor[1] = 1.0f;
    bundle->textureCombine->environmentColor[2] = 1.0f;
    bundle->textureCombine->environmentColor[3] = 1.0f;

    token = Com_Parse(text);
    if (token[0] != '\0' &&
        Q_stricmpn(token, "const",
                   R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        if (MatchShaderTokenOnLine(
                text, "=", "texEnvCombine const") == qfalse) {
            return qfalse;
        }
        if (MatchShaderTokenOnLine(
                text, "(", "texEnvCombine const") == qfalse) {
            return qfalse;
        }

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: missing color in texEnvCombine const "
                "in shader '%s'\n",
                shader.name);
            return qfalse;
        }
        bundle->textureCombine->environmentColor[0] = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: truncated color in texEnvCombine const "
                "in shader '%s'\n",
                shader.name);
            return qfalse;
        }
        bundle->textureCombine->environmentColor[1] = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: truncated color in texEnvCombine const "
                "in shader '%s'\n",
                shader.name);
            return qfalse;
        }
        bundle->textureCombine->environmentColor[2] = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] != '\0' && token[0] != ')') {
            bundle->textureCombine->environmentColor[3] = (float)coduo_compat_atof(token);
            token = Com_Parse(text);
        }
        if (token[0] != ')') {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: missing ')' in texEnvCombine const "
                "in shader '%s'\n",
                shader.name);
            return qfalse;
        }

        token = Com_ParseOnLine(text);
        if (token[0] != '\0') {
            if (token[0] != '*') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: unexpected '%s' in texEnvCombine const "
                    "in shader '%s'\n",
                    token, shader.name);
                return qfalse;
            }
            token = Com_ParseOnLine(text);
            if (Q_stricmp(token, "identityLighting") != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: expected 'identityLighting' in "
                    "texEnvCombine const in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            bundle->textureCombine->environmentColor[0] *= tr.identityLight;
            bundle->textureCombine->environmentColor[1] *= tr.identityLight;
            bundle->textureCombine->environmentColor[2] *= tr.identityLight;
        }
        token = Com_Parse(text);
    }

    if (token[0] == '\0' ||
        Q_stricmpn(token, "rgb", R_SHADER_TOKEN_COMPARE_LIMIT) != 0) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: missing 'rgb' equation in texEnvCombine "
            "in shader '%s'\n",
            shader.name);
        return qfalse;
    }

    if (ParseTexEnvCombineFunction(
            &bundle->textureCombine->rgb, qfalse, text) == qfalse) {
        return qfalse;
    }

    token = Com_Parse(text);
    if (token[0] != '\0' && Q_stricmp(token, "alpha") == 0) {
        if (bundle->textureCombine->rgb.operation == GL_DOT3_RGBA_ARB) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: alpha not allowed in texEnvCombine if rgb "
                "is DOT3_RGBA_ARB in shader '%s'\n",
                shader.name);
            return qfalse;
        }

        if (ParseTexEnvCombineFunction(
                &bundle->textureCombine->alpha, qtrue, text) == qfalse) {
            return qfalse;
        }
        token = Com_Parse(text);
    } else {
        bundle->textureCombine->alpha.operation = GL_REPLACE;
        bundle->textureCombine->alpha.scale = 1.0f;
        bundle->textureCombine->alpha.sources[0] = GL_TEXTURE;
        bundle->textureCombine->alpha.operands[0] = GL_SRC_ALPHA;
    }

    if (token[0] != '}') {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: missing '}' in texEnvCombine in shader '%s'\n",
            shader.name);
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004f9000..0x004f9417.
 *
 * Name: exact same-module Mac symbol ParseStageRequirementsOperand.
 *
 * Capability names are converted to their current numeric values while their
 * dependency indices are retained for the later shader-feature audit. The
 * original accepts loose numeric spellings (including repeated decimal
 * points) and only inspects the first character of a cvar name. */
qboolean ParseStageRequirementsOperand(
    char **text, shader_requirement_operand_t *operand)
{
    const char *value;
    char *token;
    cvar_t *cvar;
    int32_t length;
    int32_t index;

    operand->type = SHADER_REQUIREMENT_OPERAND_NONE;
    operand->dependency = -1;
    operand->leadingNotCount = 0;

    /* Retail 0x004f906c jumps past the empty-token retest when the first
     * character is not '!'. */
    do {
        token = Com_ParseOnLine(text);
        if (token[0] == '\0')
            return qfalse;
        if (*token != '!')
            break;

        while (*token == '!') {
            ++operand->leadingNotCount;
            if (operand->leadingNotCount == 0)
                return qfalse;
            ++token;
        }
    } while (*token == '\0');

    /* Retail 0x004f908a..0x004f92e3 formats each capability straight into
     * the operand with _itoa; the missing multitexture entry point uses the
     * literal "1". */
    value = token;
    if (Q_stricmpn(token, "GL_MAX_TEXTURE_UNITS_ARB",
                   R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        operand->dependency = SHADER_REQUIREMENT_MAX_TEXTURE_UNITS_ARB;
        operand->type = SHADER_REQUIREMENT_OPERAND_NUMBER;
        if (qglActiveTextureARB) {
            itoa(glConfig.maxActiveTextures, operand->value, 10);
            value = operand->value;
        } else {
            value = "1";
        }
    } else if (Q_stricmpn(token, "GL_ARB_texture_cube_map",
                          R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        operand->dependency = SHADER_REQUIREMENT_TEXTURE_CUBE_MAP_ARB;
        operand->type = SHADER_REQUIREMENT_OPERAND_NUMBER;
        itoa(glConfig.cubeMapAvailable, operand->value, 10);
        value = operand->value;
    } else if (Q_stricmpn(token, "GL_ARB_texture_env_add",
                          R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        operand->dependency = SHADER_REQUIREMENT_TEXTURE_ENV_ADD_ARB;
        operand->type = SHADER_REQUIREMENT_OPERAND_NUMBER;
        itoa(glConfig.textureEnvAddAvailable, operand->value, 10);
        value = operand->value;
    } else if (Q_stricmpn(token, "GL_ARB_texture_env_combine",
                          R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        operand->dependency = SHADER_REQUIREMENT_TEXTURE_ENV_COMBINE_ARB;
        operand->type = SHADER_REQUIREMENT_OPERAND_NUMBER;
        itoa(glConfig.textureEnvCombineAvailable, operand->value, 10);
        value = operand->value;
    } else if (Q_stricmpn(token, "GL_ARB_texture_env_dot3",
                          R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        operand->dependency = SHADER_REQUIREMENT_TEXTURE_ENV_DOT3_ARB;
        operand->type = SHADER_REQUIREMENT_OPERAND_NUMBER;
        itoa(glConfig.textureEnvDot3Available, operand->value, 10);
        value = operand->value;
    } else if (Q_stricmp(token, "GL_ARB_vertex_program") == 0) {
        operand->dependency = SHADER_REQUIREMENT_VERTEX_PROGRAM_ARB;
        operand->type = SHADER_REQUIREMENT_OPERAND_NUMBER;
        itoa(glConfig.vertexProgramAvailable, operand->value, 10);
        value = operand->value;
    } else if (Q_stricmp(token, "GL_NV_register_combiners") == 0) {
        operand->dependency = SHADER_REQUIREMENT_REGISTER_COMBINERS_NV;
        operand->type = SHADER_REQUIREMENT_OPERAND_NUMBER;
        itoa(glConfig.registerCombinerMode >= R_REGISTER_COMBINERS_NV, operand->value, 10);
        value = operand->value;
    } else if (Q_stricmp(token, "GL_NV_register_combiners2") == 0) {
        operand->dependency = SHADER_REQUIREMENT_REGISTER_COMBINERS2_NV;
        operand->type = SHADER_REQUIREMENT_OPERAND_NUMBER;
        itoa(glConfig.registerCombinerMode >= R_REGISTER_COMBINERS_NV2, operand->value, 10);
        value = operand->value;
    } else if (Q_stricmp(token, "GL_NV_texture_shader") == 0) {
        operand->dependency = SHADER_REQUIREMENT_TEXTURE_SHADER_NV;
        operand->type = SHADER_REQUIREMENT_OPERAND_NUMBER;
        itoa(glConfig.textureShaderNVAvailable, operand->value, 10);
        value = operand->value;
    } else if (Q_stricmp(token, "GL_ATI_fragment_shader") == 0) {
        operand->dependency = SHADER_REQUIREMENT_FRAGMENT_SHADER_ATI;
        operand->type = SHADER_REQUIREMENT_OPERAND_NUMBER;
        itoa(glConfig.fragmentShaderATIAvailable, operand->value, 10);
        value = operand->value;
    } else if (Q_stricmp(token, "cvar") == 0) {
        /* Retail 0x004f92ee passes the sign-extended first character to
         * isalpha (0x0056ce4d, ctype mask 0x103), not isalnum. */
        token = Com_ParseOnLine(text);
        if (!isalpha(token[0]) && token[0] != '_')
            return qfalse;

        cvar = ri.Cvar_Get(token, "", CVAR_LATCH);
        if (Q_stricmp(cvar->name, "BADNAME") == 0)
            return qfalse;
        value = cvar->string;
    }

    length = strlen(value);
    if (length) {
        operand->type = SHADER_REQUIREMENT_OPERAND_NUMBER;
        index = 0;
        if (value[0] == '-' || value[0] == '+')
            index = 1;
        for (; index < length; index++) {
            if (!isdigit(value[index]) && value[index] != '.') {
                operand->type = SHADER_REQUIREMENT_OPERAND_STRING;
                break;
            }
        }
    } else {
        operand->type = SHADER_REQUIREMENT_OPERAND_STRING;
    }

    /* Retail 0x004f938f..0x004f9399 terminates the operand text before atof
     * reads value, which may be that same buffer. */
    if (operand->leadingNotCount) {
        operand->type = SHADER_REQUIREMENT_OPERAND_NUMBER;
        operand->value[1] = '\0';
        if (operand->leadingNotCount & 1)
            operand->value[0] = atof(value) == 0.0 ? '1' : '0';
        else
            operand->value[0] = atof(value) != 0.0 ? '1' : '0';
    } else {
        /* Retail 0x004f93f6 copies even when value is the operand's own text. */
        strncpy(operand->value, value, sizeof(operand->value) - 1);
        operand->value[sizeof(operand->value) - 1] = '\0';
    }
    return qtrue;
}

/* Original CoDUOMP.exe 0x00591068..0x0059107f: the operator that results from
 * swapping a comparison's operands. */
const shader_requirement_operator_t shaderRequirementReverseOperators[] = {
    SHADER_REQUIREMENT_EQUAL,
    SHADER_REQUIREMENT_NOT_EQUAL,
    SHADER_REQUIREMENT_GREATER,
    SHADER_REQUIREMENT_GREATER_OR_EQUAL,
    SHADER_REQUIREMENT_LESS,
    SHADER_REQUIREMENT_LESS_OR_EQUAL
};

/* Source: CoDUOMP.exe 0x004f9420..0x004f9580.
 *
 * Name: exact same-module Mac symbol UpdateRequiresCondition.
 *
 * This records which hardware features a successfully parsed expression
 * explicitly depends on. It intentionally recognizes only the comparison
 * shapes handled by the original; arbitrary equivalent Boolean expressions
 * do not acquire requirement flags. Parameter order follows the Mac caller
 * (r3 = &first, r4 = &second, r5 = operator). */
void UpdateRequiresCondition(
    const shader_requirement_operand_t *first,
    const shader_requirement_operand_t *second,
    shader_requirement_operator_t operatorKind)
{
    const shader_requirement_operand_t *swapOperand;
    float literalValue;
    int32_t integerValue;
    int32_t textureUnitCount;
    int32_t dependency;
    long double literalValueRaw;

    if (first->dependency < 0) {
        if (second->dependency < 0)
            return;
        operatorKind = shaderRequirementReverseOperators[operatorKind];
        swapOperand = first;
        first = second;
        second = swapOperand;
    } else if (second->dependency >= 0) {
        return;
    }

    if (second->type !=
        SHADER_REQUIREMENT_OPERAND_NUMBER) {
        return;
    }

    /* 0x004f9462..0x004f9473 stores atof's result as float, but _ftol
     * consumes the retained x87 return value. */
    literalValueRaw =
        (long double)coduo_compat_atof(second->value);
    literalValue = (float)literalValueRaw;
    integerValue = (int32_t)literalValueRaw;
    if ((float)integerValue != literalValue)
        return;

    dependency = first->dependency;
    if (dependency != SHADER_REQUIREMENT_MAX_TEXTURE_UNITS_ARB) {
        /* Retail 0x004f94a0..0x004f94e6 compares the literal with 0.0f:
         * "x != 0" and "!x == 0" record the dependency, as do "x == n"
         * and "!x != n" for nonzero n. */
        switch (operatorKind) {
        case SHADER_REQUIREMENT_EQUAL:
            if (!(first->leadingNotCount & 1)) {
                if (literalValue != 0.0f)
                    rendererPrerequisites[dependency] = 1;
            } else {
                if (literalValue == 0.0f)
                    rendererPrerequisites[dependency] = 1;
            }
            break;
        case SHADER_REQUIREMENT_NOT_EQUAL:
            if (!(first->leadingNotCount & 1)) {
                if (literalValue == 0.0f)
                    rendererPrerequisites[dependency] = 1;
            } else {
                if (literalValue != 0.0f)
                    rendererPrerequisites[dependency] = 1;
            }
            break;
        default:
            break;
        }
        return;
    }

    if (first->leadingNotCount != 0)
        return;

    /* Retail 0x004f950e..0x004f956c compares the float literal with each
     * texture-unit count in turn. */
    switch (operatorKind) {
    case SHADER_REQUIREMENT_EQUAL:
    case SHADER_REQUIREMENT_GREATER_OR_EQUAL:
        for (textureUnitCount = 3; textureUnitCount <= R_MAX_TEXTURE_UNITS; textureUnitCount++) {
            if (literalValue == textureUnitCount) {
                rendererPrerequisites[textureUnitCount - 3] = 1;
                return;
            }
        }
        break;
    case SHADER_REQUIREMENT_GREATER:
        for (textureUnitCount = 3; textureUnitCount <= R_MAX_TEXTURE_UNITS; textureUnitCount++) {
            if (literalValue == textureUnitCount - 1) {
                rendererPrerequisites[textureUnitCount - 3] = 1;
                return;
            }
        }
        break;
    default:
        break;
    }
}

/* Source: CoDUOMP.exe 0x004f9590..0x004f9997.
 *
 * Name: exact same-module Mac symbol ParseStageRequirements.
 *
 * The expression grammar is deliberately small: a value may stand alone or
 * participate in one comparison, and clauses may be joined recursively with
 * "||". Bitwise OR preserves the original eager evaluation of every clause. */
qboolean ParseStageRequirements(
    char **text, qboolean suppressDependencyUpdates)
{
    shader_requirement_operand_t first;
    shader_requirement_operand_t second;
    shader_requirement_operator_t operatorKind;
    char operatorText[8];
    char *token;
    qboolean result;

    if (ParseStageRequirementsOperand(text, &first) == qfalse) {
        ri.Error(
            ERR_DROP,
            "\x15^1bad or missing arguments to 'requires' "
            "in shader '%s'\n",
            shader.name);
        return qtrue;
    }

    token = Com_ParseOnLine(text);
    if (token[0] == '\0' || strcmp(token, "||") == 0)
        goto evaluate_single_operand;

    if (strlen(token) > sizeof(operatorText) - 1) {
        /* Retail 0x004f9604 passes only the shader name for this
         * two-%s format; the second conversion reads past the arguments. */
        ri.Error(
            ERR_DROP,
            "\x15^1bad operator '%s' in 'requires' "
            "in shader '%s'\n",
            shader.name);
        return qtrue;
    }
    strcpy(operatorText, token);

    if (ParseStageRequirementsOperand(text, &second) == qfalse) {
        ri.Error(
            ERR_DROP,
            "\x15^1bad or missing second operand to 'requires' "
            "in shader '%s'\n",
            shader.name);
        return qtrue;
    }

    if (first.type != second.type) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: operands to 'requires' in shader '%s' "
            "have different types, comparing as strings\n",
            shader.name);
    }

    if (strcmp(operatorText, "==") == 0) {
        operatorKind = SHADER_REQUIREMENT_EQUAL;
        result = coduo_compat_atof(first.value) == coduo_compat_atof(second.value);
    } else if (strcmp(operatorText, "!=") == 0) {
        operatorKind = SHADER_REQUIREMENT_NOT_EQUAL;
        result = coduo_compat_atof(first.value) != coduo_compat_atof(second.value);
    } else if (strcmp(operatorText, ">") == 0) {
        operatorKind = SHADER_REQUIREMENT_GREATER;
        result = coduo_compat_atof(first.value) > coduo_compat_atof(second.value);
    } else if (strcmp(operatorText, ">=") == 0) {
        operatorKind = SHADER_REQUIREMENT_GREATER_OR_EQUAL;
        result = coduo_compat_atof(first.value) >= coduo_compat_atof(second.value);
    } else if (strcmp(operatorText, "<") == 0) {
        operatorKind = SHADER_REQUIREMENT_LESS;
        result = coduo_compat_atof(first.value) < coduo_compat_atof(second.value);
    } else if (strcmp(operatorText, "<=") == 0) {
        operatorKind = SHADER_REQUIREMENT_LESS_OR_EQUAL;
        result = coduo_compat_atof(first.value) <= coduo_compat_atof(second.value);
    } else {
        ri.Error(
            ERR_DROP,
            "\x15^1unknown operator '%s' in 'requires' "
            "for shader '%s'\n",
            operatorText, shader.name);
        return qtrue;
    }

    token = Com_ParseOnLine(text);
    if (token[0] != '\0' && strcmp(token, "||") == 0) {
        result |= ParseStageRequirements(text, qtrue);
    } else if (suppressDependencyUpdates == qfalse) {
        UpdateRequiresCondition(&first, &second, operatorKind);
    }
    return result;

evaluate_single_operand:
    result = coduo_compat_atof(first.value) != 0.0;
    if (token[0] != '\0') {
        result |= ParseStageRequirements(text, qtrue);
    } else if (suppressDependencyUpdates == qfalse &&
               first.dependency >= 0 &&
               first.dependency !=
                   SHADER_REQUIREMENT_MAX_TEXTURE_UNITS_ARB &&
               first.dependency !=
                   SHADER_REQUIREMENT_MAX_TEXTURE_UNITS_4 &&
               (first.leadingNotCount & 1) == 0) {
        rendererPrerequisites[first.dependency] = 1;
    }
    return result;
}

/* Source: CoDUOMP.exe 0x004f99a0..0x004f9edc.
 *
 * Name: exact same-module Mac symbol ParseImage.
 *
 * Options preceding the image name adjust the R_FindImageFile flags. Built-in
 * names return renderer-owned images directly. The original's optional
 * heightToNormal scale probe ungets an exact 1.0 token; although surprising,
 * that parser behavior is retained verbatim. */
qboolean ParseImage(
    char **text, qboolean allowTextureName, qboolean loadImage,
    renderer_image_track_t imageTrack, const float colorScale[4],
    image_t **outImage)
{
    const char *imageName;
    uint32_t imageFlags;
    float heightScale;
    qboolean only16Bit;
    qboolean only32Bit;

    *outImage = NULL;

    /* Retail 0x004f99b6..0x004f99bc derives this bit with shr/and. */
    imageFlags = (shader.flags &
                  SHADER_FLAG_USE_PICMIP2) != 0
                     ? IMAGE_FLAG_USE_PICMIP2
                     : IMAGE_FLAG_NONE;
    if ((shader.flags &
         SHADER_FLAG_NO_PICMIP) == 0) {
        imageFlags |= IMAGE_FLAG_ALLOW_PICMIP;
    }
    if ((shader.flags &
         SHADER_FLAG_NO_MIPMAPS) == 0) {
        imageFlags |= IMAGE_FLAG_MIPMAP;
    }
    if ((shader.flags &
         SHADER_FLAG_NO_IMAGE_OVERBRIGHT) != 0) {
        imageFlags |= IMAGE_FLAG_NO_OVERBRIGHT;
    }
    only16Bit = qfalse;
    only32Bit = qfalse;
    heightScale = 1.0f;

    for (;;) {
        imageName = Com_ParseOnLine(text);
        if (imageName[0] == '\0') {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: missing image name in shader %s\n",
                shader.name);
            return qfalse;
        }

        if (Q_stricmp(imageName, "nopicmip") == 0) {
            imageFlags &= ~IMAGE_FLAG_ALLOW_PICMIP;
        } else if (Q_stricmp(imageName, "picmip") == 0) {
            imageFlags |= IMAGE_FLAG_ALLOW_PICMIP;
        } else if (Q_stricmp(imageName, "nomipmaps") == 0) {
            imageFlags &= ~IMAGE_FLAG_MIPMAP;
        } else if (Q_stricmp(imageName, "mipmaps") == 0) {
            imageFlags |= IMAGE_FLAG_MIPMAP;
        } else if (Q_stricmp(imageName, "clamp") == 0) {
            imageFlags |= IMAGE_FLAG_CLAMP_S | IMAGE_FLAG_CLAMP_T;
        } else if (Q_stricmp(imageName, "clampx") == 0 ||
            Q_stricmp(imageName, "clamps") == 0) {
            imageFlags |= IMAGE_FLAG_CLAMP_S;
        } else if (Q_stricmp(imageName, "clampy") == 0 ||
            Q_stricmp(imageName, "clampt") == 0) {
            imageFlags |= IMAGE_FLAG_CLAMP_T;
        } else if (Q_stricmp(imageName, "heightToNormal") == 0) {
            imageFlags |= IMAGE_FLAG_HEIGHT_TO_NORMAL;
            heightScale = (float)coduo_compat_atof(Com_ParseOnLine(text));
            /* Retail 0x004f9b59 compares with 0.0f (0x005b9b3c): a missing
             * scale returns the token and defaults to 1.0f. */
            if (heightScale == 0.0f) {
                Com_UngetToken();
                heightScale = 1.0f;
            }
        } else if (Q_stricmp(imageName, "only16bit") == 0) {
            only16Bit = qtrue;
        } else if (Q_stricmp(imageName, "only32bit") == 0) {
            only32Bit = qtrue;
        } else if (Q_stricmp(imageName, "noopt") == 0) {
            imageFlags |= IMAGE_FLAG_NO_TEXTURE_SHEET;
        } else {
            break;
        }
    }

    if (Q_stricmpn(imageName, "$lightmap",
                   R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        if (colorScale != NULL) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: shader '%s' tried to use multiplyImage "
                "with image '%s'\n",
                shader.name, imageName);
            return qfalse;
        }

        shader.surfaceFlags |=
            R_PARSE_IMAGE_LIGHTMAP_SOURCE_FLAG;
        if (shader.lightmapIndex < 0) {
            *outImage = tr.identityLightImage;
        } else {
            *outImage =
                tr.lightmaps[shader.lightmapIndex];
        }
        return qtrue;
    }

    if (Q_stricmpn(imageName, "$whiteimage",
                   R_SHADER_TOKEN_COMPARE_LIMIT) == 0 ||
        Q_stricmpn(imageName, "*white",
                   R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        if (colorScale != NULL) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: shader '%s' tried to use multiplyImage "
                "with image '%s'\n",
                shader.name, imageName);
            return qfalse;
        }
        shader.surfaceFlags |=
            R_PARSE_IMAGE_COLOR_SOURCE_FLAG;
        *outImage = tr.whiteImage;
        return qtrue;
    }

    if (Q_stricmpn(imageName, "$dlight",
                   R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        if (colorScale != NULL) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: shader '%s' tried to use multiplyImage "
                "with image '%s'\n",
                shader.name, imageName);
            return qfalse;
        }
        *outImage = tr.dlightImage;
        return qtrue;
    }

    if (Q_stricmp(imageName, "$screen") == 0) {
        if (colorScale != NULL) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: shader '%s' tried to use multiplyImage "
                "with image '%s'\n",
                shader.name, imageName);
            return qfalse;
        }
        *outImage = tr.screenImage;
        return qtrue;
    }

    if ((imageFlags & IMAGE_FLAG_HEIGHT_TO_NORMAL) == 0 &&
        r_graymap->integer != 0 &&
        shader.lightmapIndex !=
            R_PARSE_IMAGE_GRAYMAP_EXCLUDED_MODE_A &&
        shader.lightmapIndex !=
            R_PARSE_IMAGE_GRAYMAP_EXCLUDED_MODE_B) {
        shader.surfaceFlags |=
            R_PARSE_IMAGE_COLOR_SOURCE_FLAG;
        *outImage = tr.grayImage;
    } else if (Q_stricmp(imageName, "$texturename") == 0) {
        shader.surfaceFlags |=
            R_PARSE_IMAGE_COLOR_SOURCE_FLAG;
        if (allowTextureName == qfalse) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: $texturename used in shader '%s', "
                "which is not a shader type file\n",
                shader.name);
            return qfalse;
        }

        /* Retail 0x004f9da7 compares the separator with "+" (0x0059a0e8). */
        imageName = Com_ParseOnLine(text);
        if (Q_stricmp(imageName, "+") == 0)
            imageName = Com_ParseOnLine(text);
        else
            imageName = "";

        *outImage = R_FindImageFile(
            imageName, GL_TEXTURE_2D, imageFlags,
            R_IMAGE_TRACK_GENERATED_TEXTURE,
            colorScale, heightScale);
    }

    if (only16Bit != qfalse) {
        if (only32Bit != qfalse) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: only16bit and only32bit are mutually "
                "exclusive in shader %s\n",
                shader.name);
            return qfalse;
        }
        if (glConfig.colorBits >
            R_PARSE_IMAGE_16_BIT_COLOR_DEPTH) {
            return qtrue;
        }
    } else if (only32Bit != qfalse &&
               glConfig.colorBits <=
                   R_PARSE_IMAGE_16_BIT_COLOR_DEPTH) {
        return qtrue;
    }

    if (loadImage != qfalse && *outImage == NULL) {
        if (tr.delayedImageGroup != 0 &&
            shader.lightmapIndex ==
                R_PARSE_IMAGE_NO_LIGHTMAP_MODE) {
            imageFlags &= ~IMAGE_FLAG_DELAYED_UPLOAD;
        }

        *outImage = R_FindImageFile(
            imageName, GL_TEXTURE_2D, imageFlags, imageTrack,
            colorScale, heightScale);
        if (*outImage == NULL) {

            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: Couldn't load image '%s' in shader %s\n",
                imageName, shader.name);
            return qfalse;
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004f9ee0..0x004f9f75.
 * Name and parameter order: exact same-module Mac symbol
 * ParseWaterMapPositiveFloat. Both original platforms return floating
 * 0.0f/1.0f status values even though the parsed value is written separately. */
float ParseWaterMapPositiveFloat(
    const char *parameterName, char **text, float *value)
{
    const char *token = Com_ParseOnLine(text);
    if (token[0] == '\0') {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: waterMap missing %s in shader %s\n",
            parameterName, shader.name);
        return 0.0f;
    }

    *value = (float)coduo_compat_atof(token);
    if (*value <= 0.0f) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: %s must be > 0 in waterMap in shader %s\n",
            parameterName, shader.name);
        return 0.0f;
    }

    return 1.0f;
}

/* Source: CoDUOMP.exe 0x004f9f80..0x004f9ffd.
 * Name and parameter order: exact same-module Mac symbol ParseWaterMapFloat.
 * Like the positive variant, its status result is a float in both binaries. */
float ParseWaterMapFloat(
    const char *parameterName, char **text, float *value)
{
    const char *token = Com_ParseOnLine(text);
    if (token[0] == '\0') {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: waterMap missing %s in shader %s\n",
            parameterName, shader.name);
        return 0.0f;
    }

    *value = (float)coduo_compat_atof(token);
    return 1.0f;
}

/* Source: CoDUOMP.exe 0x004fa000..0x004fa0b7.
 * Name and parameter order: exact same-module Mac symbol ParseWaterMapInt. */
qboolean ParseWaterMapInt(
    const char *parameterName, char **text, int32_t minimum,
    int32_t maximum, int32_t *value)
{
    const char *token = Com_ParseOnLine(text);
    if (token[0] == '\0') {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: waterMap missing %s in shader %s\n",
            parameterName, shader.name);
        return qfalse;
    }

    *value = coduo_crt_atoi(token);
    if (*value < minimum || *value > maximum) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: %s must be >= %i and <= %i in waterMap "
            "in shader %s\n",
            parameterName, minimum, maximum,
            shader.name);
        return qfalse;
    }

    if (R_IsPowerOfTwo(*value) == qfalse) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: %s must be a power of 2 in waterMap "
            "in shader %s\n",
            parameterName, shader.name);
        return qfalse;
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fa0c0..0x004fa299.
 *
 * Name and parameter order: exact same-module Mac symbol ParseWaterMap.
 *
 * The parser supplies the nine user-configurable fields. R_GetWaterTexture
 * owns the image, upload-frame state, and frequency buffers in the leading
 * four fields of the permanent cached record. */
qboolean ParseWaterMap(
    shaderStage_t *stage, char **text, int32_t bundleIndex)
{
    /* Retail 0x004fa0cb..0x004fa265 parses into separate locals and only
     * then fills the configuration record passed to R_GetWaterTexture. */
    int32_t textureWidth;
    int32_t textureHeight;
    float horizontalWorldLength;
    float verticalWorldLength;
    float windVelocity;
    float amplitude;
    vec2_t windDirection;
    shader_water_map_t configuration;

    if (ParseWaterMapInt(
            "texture width", text,
            R_WATER_MAP_MIN_TEXTURE_SIZE,
            R_WATER_MAP_MAX_TEXTURE_SIZE,
            &textureWidth) == qfalse ||
        /* Both binaries reuse "texture width" here for the height error. */
        ParseWaterMapInt(
            "texture width", text,
            R_WATER_MAP_MIN_TEXTURE_SIZE,
            R_WATER_MAP_MAX_TEXTURE_SIZE,
            &textureHeight) == qfalse ||
        ParseWaterMapPositiveFloat(
            "horizontal world length", text,
            &horizontalWorldLength) == 0.0f ||
        ParseWaterMapPositiveFloat(
            "vertical world length", text,
            &verticalWorldLength) == 0.0f ||
        ParseWaterMapPositiveFloat(
            "wind velocity", text,
            &windVelocity) == 0.0f ||
        ParseWaterMapFloat(
            "wind x direction", text,
            &windDirection[0]) == 0.0f ||
        ParseWaterMapFloat(
            "wind y direction", text,
            &windDirection[1]) == 0.0f) {
        return qfalse;
    }

    if (VectorNormalize2D(windDirection) == 0.0f) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: wind direction is 0 0 in waterMap in shader %s\n",
            shader.name);
        return qfalse;
    }

    if (ParseWaterMapPositiveFloat(
            "amplitude", text, &amplitude) == 0.0f) {
        return qfalse;
    }

    configuration.textureWidth = textureWidth;
    configuration.textureHeight = textureHeight;
    configuration.horizontalWorldLength = horizontalWorldLength;
    configuration.verticalWorldLength = verticalWorldLength;
    /* Exact 0x44480000 float from both original binaries. */
    configuration.gravity = 800.0f;
    configuration.windVelocity = windVelocity;
    configuration.windDirection[0] = windDirection[0];
    configuration.windDirection[1] = windDirection[1];
    configuration.amplitude = amplitude;

    /* Retail 0x004fa26a addresses the bundle only after the call. */
    stage->bundle[bundleIndex].waterMap = R_GetWaterTexture(&configuration);
    if (stage->bundle[bundleIndex].waterMap == NULL)
        return qfalse;

    stage->bundle[bundleIndex].image[0] = stage->bundle[bundleIndex].waterMap->image;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fa2a0..0x004fa367.
 * Name and parameter order: exact same-module Mac symbol ParseNVCullParm.
 * The original stores the GL comparison enumerants as raw words in the same
 * four-slot union used for ordinary floating texture-shader parameters. */
qboolean ParseNVCullParm(
    shaderStage_t *stage, char **text, int32_t bundleIndex,
    int32_t parameterIndex)
{
    const char *token = Com_ParseOnLine(text);

    if (coduo_crt_stricmp(token, "LESS_THAN_ZERO") == 0) {
        stage->bundle[bundleIndex].textureShader->parameters.cullModes[parameterIndex] = GL_LESS;
        return qtrue;
    }
    if (coduo_crt_stricmp(token, "GEQUAL_TO_ZERO") == 0) {
        stage->bundle[bundleIndex].textureShader->parameters.cullModes[parameterIndex] = GL_GEQUAL;
        return qtrue;
    }

    ri.Printf(
        R_PRINT_WARNING,
        "WARNING: shader '%s' - cull argument must be "
        "'LESS_THAN_ZERO' or 'GEQUAL_TO_ZERO'\n",
        shader.name);
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004fa370..0x004fa3fb.
 * Name and parameter order: exact same-module Mac symbol ParseNVFloatParm. */
qboolean ParseNVFloatParm(
    shaderStage_t *stage, char **text, int32_t bundleIndex,
    int32_t parameterIndex)
{
    const char *token = Com_ParseOnLine(text);
    if (token[0] == '\0') {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: shader '%s' - missing value in 'nvTexShader'\n",
            shader.name);
        return qfalse;
    }

    stage->bundle[bundleIndex]
        .textureShader->parameters.floats[parameterIndex] =
        (float)coduo_compat_atof(token);
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fa400..0x004fa5a2.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVTextureInput. */
qboolean ParseNVTextureInput(
    shaderStage_t *stage, char **text, int32_t bundleIndex,
    qboolean allowExpandMapping)
{
    shader_texture_shader_t *previousTextureShader;
    shader_texture_shader_t *twoBundlesBack;
    const char *token;

    if (bundleIndex == 0) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: texture op in 'nvTexShader' invalid for "
            "first bundle in shader %s\n",
            shader.name);
        return qfalse;
    }

    /* 0x004fa436..0x004fa4df: a reflect operation needs dot3 or
     * dot3_diffuse_cubemap in the previous bundle (reported for
     * bundleIndex - 1) and, separately, dot3 two bundles back (reported
     * for bundleIndex - 2), even when the previous bundle is dot3. */
    previousTextureShader =
        stage->bundle[bundleIndex - 1].textureShader;
    if (previousTextureShader == NULL ||
        previousTextureShader->operation != GL_DOT_PRODUCT_NV) {
        switch (stage->bundle[bundleIndex].textureShader->operation) {
        case GL_DOT_PRODUCT_REFLECT_CUBE_MAP_NV:
        case GL_DOT_PRODUCT_CONST_EYE_REFLECT_CUBE_MAP_NV:
            if (previousTextureShader == NULL ||
                previousTextureShader->operation !=
                    GL_DOT_PRODUCT_DIFFUSE_CUBE_MAP_NV) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: bundle %i (from 0) must use "
                    "'nvTexShader dot3' or "
                    "'nvTexShader dot3_diffuse_cubemap' in shader %s\n",
                    bundleIndex - 1, shader.name);
                return qfalse;
            }
            break;

        case GL_DEPENDENT_AR_TEXTURE_2D_NV:
        case GL_DEPENDENT_GB_TEXTURE_2D_NV:
        case GL_DOT_PRODUCT_NV:
            break;

        default:
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: bundle %i (from 0) must use "
                "'nvTexShader dot3' in shader %s\n",
                bundleIndex - 1, shader.name);
            return qfalse;
        }
    }

    if (stage->bundle[bundleIndex].textureShader->operation >=
            GL_DOT_PRODUCT_REFLECT_CUBE_MAP_NV &&
        stage->bundle[bundleIndex].textureShader->operation <=
            GL_DOT_PRODUCT_CONST_EYE_REFLECT_CUBE_MAP_NV) {
        if (bundleIndex < 2 ||
            (twoBundlesBack = stage->bundle[bundleIndex - 2].textureShader) == NULL ||
            twoBundlesBack->operation != GL_DOT_PRODUCT_NV) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: bundle %i (from 0) must use "
                "'nvTexShader dot3' in shader %s\n",
                bundleIndex - 2, shader.name);
            return qfalse;
        }
    }

    token = Com_ParseOnLine(text);
    if (allowExpandMapping != qfalse) {
        stage->bundle[bundleIndex].textureShader->dotProductMapping =
            GL_UNSIGNED_IDENTITY_NV;
        if (coduo_crt_stricmp(token, "expand") == 0) {
            stage->bundle[bundleIndex].textureShader->dotProductMapping =
                GL_EXPAND_NORMAL_NV;
            token = Com_ParseOnLine(text);
        }
    }

    if (coduo_crt_strnicmp(token, "tex", 3) == 0 &&
        isdigit(token[3]) != 0 &&
        token[3] - '0' < bundleIndex &&
        token[4] == '\0') {
        stage->bundle[bundleIndex].textureShader->previousTextureInput =
            GL_TEXTURE0_ARB + (uint32_t)(token[3] - '0');
        return qtrue;
    }

    ri.Printf(
        R_PRINT_WARNING,
        "WARNING: input source to texture op in 'nvTexShader' "
        "in shader %s must be tex0%s\n",
        shader.name,
        bundleIndex != 0 ? va(" to tex%i", bundleIndex) : "");
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004fa5c0..0x004fa6c5.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVTexShaderArgs. */
qboolean ParseNVTexShaderArgs(
    shaderStage_t *stage, char **text, int32_t bundleIndex,
    int32_t argumentCount,
    const nv_texture_shader_argument_type_t *argumentTypes)
{
    int32_t argumentIndex;

    if (MatchShaderTokenOnLine(
            text, "(", "nvTexShader function") == qfalse) {
        return qfalse;
    }

    for (argumentIndex = 0;
         argumentIndex < argumentCount; ++argumentIndex) {
        if (argumentIndex != 0 &&
            MatchShaderTokenOnLine(
                text, ",", "nvTexShader argument list") == qfalse) {
            return qfalse;
        }

        switch (argumentTypes[argumentIndex]) {
        case NV_TEXTURE_SHADER_ARG_TEXTURE_INPUT:
            if (ParseNVTextureInput(
                    stage, text, bundleIndex, qfalse) == qfalse) {
                return qfalse;
            }
            break;

        case NV_TEXTURE_SHADER_ARG_EXPANDABLE_TEXTURE_INPUT:
            if (ParseNVTextureInput(
                    stage, text, bundleIndex, qtrue) == qfalse) {
                return qfalse;
            }
            break;

        case NV_TEXTURE_SHADER_ARG_CULL_MODE_0:
        case NV_TEXTURE_SHADER_ARG_CULL_MODE_1:
        case NV_TEXTURE_SHADER_ARG_CULL_MODE_2:
        case NV_TEXTURE_SHADER_ARG_CULL_MODE_3:
            if (ParseNVCullParm(
                    stage, text, bundleIndex,
                    argumentTypes[argumentIndex] -
                        NV_TEXTURE_SHADER_ARG_CULL_MODE_0) == qfalse) {
                return qfalse;
            }
            break;

        case NV_TEXTURE_SHADER_ARG_FLOAT_0:
        case NV_TEXTURE_SHADER_ARG_FLOAT_1:
        case NV_TEXTURE_SHADER_ARG_FLOAT_2:
        case NV_TEXTURE_SHADER_ARG_FLOAT_3:
            if (ParseNVFloatParm(
                    stage, text, bundleIndex,
                    argumentTypes[argumentIndex] -
                        NV_TEXTURE_SHADER_ARG_FLOAT_0) == qfalse) {
                return qfalse;
            }
            break;
        }
    }

    /* Retail 0x004fa6b4 normalizes the match result to qtrue/qfalse. */
    if (!MatchShaderTokenOnLine(text, ")", "nvTexShader function"))
        return qfalse;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fa6f0..0x004fab4d.
 * Name and parameter order: exact same-module Mac symbol ParseNVTexShader. */
qboolean ParseNVTexShader(
    shaderStage_t *stage, char **text, int32_t bundleIndex)
{
    const char *operationName;

    if (rendererPrerequisites[
            SHADER_REQUIREMENT_TEXTURE_SHADER_NV] == 0) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: used nvTexShader without "
            "'requires GL_NV_texture_shader' in shader '%s'\n",
            shader.name);
        return qfalse;
    }

    /* Retail 0x004fa7e2 and its siblings reload the stored pointer for
     * every operation store. */
    stage->bundle[bundleIndex].textureShader =
        ri.Hunk_Alloc(sizeof(*stage->bundle[bundleIndex].textureShader));

    operationName = Com_ParseOnLine(text);
    if (operationName[0] == '\0') {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: missing arguments to nvTexShader in shader '%s'\n",
            shader.name);
        return qfalse;
    }

    /* The original is this ordered comparison/argument-dispatch chain; it
     * has no operation-definition table. Names sharing an operation and
     * argument list are tested in one condition (retail 0x004fa8c7..). */
#define NV_NAME_IS(name_) (coduo_crt_stricmp(operationName, (name_)) == 0)
    if (NV_NAME_IS("texture_2d")) {
        stage->bundle[bundleIndex].textureShader->operation = GL_TEXTURE_2D;
        return ParseNVTexShaderArgs(stage, text, bundleIndex, 0, NULL);
    }
    if (NV_NAME_IS("texture_cube_map")) {
        stage->bundle[bundleIndex].textureShader->operation = GL_TEXTURE_CUBE_MAP_ARB;
        return ParseNVTexShaderArgs(stage, text, bundleIndex, 0, NULL);
    }
    if (NV_NAME_IS("cull_fragment")) {
        nv_texture_shader_argument_type_t argumentTypes[4];

        argumentTypes[0] = NV_TEXTURE_SHADER_ARG_CULL_MODE_0;
        argumentTypes[1] = NV_TEXTURE_SHADER_ARG_CULL_MODE_1;
        argumentTypes[2] = NV_TEXTURE_SHADER_ARG_CULL_MODE_2;
        argumentTypes[3] = NV_TEXTURE_SHADER_ARG_CULL_MODE_3;
        stage->bundle[bundleIndex].textureShader->operation = GL_CULL_FRAGMENT_NV;
        return ParseNVTexShaderArgs(stage, text, bundleIndex, 4, argumentTypes);
    }
    if (NV_NAME_IS("pass_through")) {
        stage->bundle[bundleIndex].textureShader->operation = GL_PASS_THROUGH_NV;
        return ParseNVTexShaderArgs(stage, text, bundleIndex, 0, NULL);
    }
    if (NV_NAME_IS("dependent_ar")) {
        nv_texture_shader_argument_type_t argumentTypes[1];

        argumentTypes[0] = NV_TEXTURE_SHADER_ARG_TEXTURE_INPUT;
        stage->bundle[bundleIndex].textureShader->operation = GL_DEPENDENT_AR_TEXTURE_2D_NV;
        return ParseNVTexShaderArgs(stage, text, bundleIndex, 1, argumentTypes);
    }
    if (NV_NAME_IS("dependent_gb")) {
        nv_texture_shader_argument_type_t argumentTypes[1];

        argumentTypes[0] = NV_TEXTURE_SHADER_ARG_TEXTURE_INPUT;
        stage->bundle[bundleIndex].textureShader->operation = GL_DEPENDENT_GB_TEXTURE_2D_NV;
        return ParseNVTexShaderArgs(stage, text, bundleIndex, 1, argumentTypes);
    }
    if (NV_NAME_IS("dot_product_2d_1of2") ||
        NV_NAME_IS("dot_product_cube_map_1of3") ||
        NV_NAME_IS("dot_product_cube_map_2of3") ||
        NV_NAME_IS("dot_product_depth_replace_1of2") ||
        NV_NAME_IS("dot_product_reflect_cube_map_const_eye_1of3") ||
        NV_NAME_IS("dot_product_reflect_cube_map_const_eye_2of3") ||
        NV_NAME_IS("dot_product_reflect_cube_map_eye_from_qs_1of3") ||
        NV_NAME_IS("dot_product_reflect_cube_map_eye_from_qs_2of3") ||
        NV_NAME_IS("dot_product_cube_map_and_reflect_cube_map_const_eye_1of3") ||
        NV_NAME_IS("dot_product_cube_map_and_reflect_cube_map_eye_from_qs_1of3")) {
        nv_texture_shader_argument_type_t argumentTypes[1];

        argumentTypes[0] = NV_TEXTURE_SHADER_ARG_EXPANDABLE_TEXTURE_INPUT;
        stage->bundle[bundleIndex].textureShader->operation = GL_DOT_PRODUCT_NV;
        return ParseNVTexShaderArgs(stage, text, bundleIndex, 1, argumentTypes);
    }
    if (NV_NAME_IS("dot_product_2d_2of2")) {
        nv_texture_shader_argument_type_t argumentTypes[1];

        argumentTypes[0] = NV_TEXTURE_SHADER_ARG_EXPANDABLE_TEXTURE_INPUT;
        stage->bundle[bundleIndex].textureShader->operation = GL_DOT_PRODUCT_TEXTURE_2D_NV;
        return ParseNVTexShaderArgs(stage, text, bundleIndex, 1, argumentTypes);
    }
    if (NV_NAME_IS("dot_product_cube_map_3of3")) {
        nv_texture_shader_argument_type_t argumentTypes[1];

        argumentTypes[0] = NV_TEXTURE_SHADER_ARG_EXPANDABLE_TEXTURE_INPUT;
        stage->bundle[bundleIndex].textureShader->operation = GL_DOT_PRODUCT_TEXTURE_CUBE_MAP_NV;
        return ParseNVTexShaderArgs(stage, text, bundleIndex, 1, argumentTypes);
    }
    if (NV_NAME_IS("dot_product_cube_map_and_reflect_cube_map_const_eye_2of3") ||
        NV_NAME_IS("dot_product_cube_map_and_reflect_cube_map_eye_from_qs_2of3")) {
        nv_texture_shader_argument_type_t argumentTypes[1];

        argumentTypes[0] = NV_TEXTURE_SHADER_ARG_EXPANDABLE_TEXTURE_INPUT;
        stage->bundle[bundleIndex].textureShader->operation = GL_DOT_PRODUCT_DIFFUSE_CUBE_MAP_NV;
        return ParseNVTexShaderArgs(stage, text, bundleIndex, 1, argumentTypes);
    }
    if (NV_NAME_IS("dot_product_reflect_cube_map_eye_from_qs_3of3") ||
        NV_NAME_IS("dot_product_cube_map_and_reflect_cube_map_eye_from_qs_3of3")) {
        nv_texture_shader_argument_type_t argumentTypes[1];

        argumentTypes[0] = NV_TEXTURE_SHADER_ARG_EXPANDABLE_TEXTURE_INPUT;
        stage->bundle[bundleIndex].textureShader->operation = GL_DOT_PRODUCT_REFLECT_CUBE_MAP_NV;
        return ParseNVTexShaderArgs(stage, text, bundleIndex, 1, argumentTypes);
    }
    if (NV_NAME_IS("dot_product_reflect_cube_map_const_eye_3of3") ||
        NV_NAME_IS("dot_product_cube_map_and_reflect_cube_map_const_eye_3of3")) {
        nv_texture_shader_argument_type_t argumentTypes[4];

        argumentTypes[0] = NV_TEXTURE_SHADER_ARG_EXPANDABLE_TEXTURE_INPUT;
        argumentTypes[1] = NV_TEXTURE_SHADER_ARG_FLOAT_0;
        argumentTypes[2] = NV_TEXTURE_SHADER_ARG_FLOAT_1;
        argumentTypes[3] = NV_TEXTURE_SHADER_ARG_FLOAT_2;
        stage->bundle[bundleIndex].textureShader->operation = GL_DOT_PRODUCT_CONST_EYE_REFLECT_CUBE_MAP_NV;
        return ParseNVTexShaderArgs(stage, text, bundleIndex, 4, argumentTypes);
    }
#undef NV_NAME_IS

    ri.Printf(
        R_PRINT_WARNING,
        "WARNING: unknown nvTexShader function '%s' in shader '%s'\n",
        operationName, shader.name);
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004fab50..0x004facc6.
 *
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_ConstColor.
 *
 * A token other than const0/const1 is not an error here: it terminates the
 * leading constant-declaration sequence and is pushed back for the next
 * register-combiner parser. `finished` distinguishes that normal stop from a
 * malformed constant declaration. */
qboolean ParseNVRC_ConstColor(
    char **text, vec4_t constantColors[2], qboolean *finished)
{
    const char *token;
    int32_t constantIndex;
    int32_t component;

    *finished = qfalse;

    token = Com_Parse(text);
    if (coduo_crt_stricmp(token, "const0") == 0) {
        constantIndex = 0;
    } else if (coduo_crt_stricmp(token, "const1") == 0) {
        constantIndex = 1;
    } else {
        *finished = qtrue;
        Com_UngetToken();
        return qfalse;
    }

    if (MatchShaderToken(text, "=",
                         "nvRegCombiners const") == qfalse ||
        MatchShaderToken(text, "(",
                         "nvRegCombiners const") == qfalse) {
        return qfalse;
    }

    for (component = 0;; ++component) {
        token = Com_Parse(text);
        constantColors[constantIndex][component] = coduo_compat_atof(token);

        /* The original accepts any nonzero atof result and also accepts a
         * zero result whose token begins with a digit: 0x004fac57 calls
         * _isctype(c, _DIGIT) (CRT 0x0056cf00), not isalpha. */
        /* 0x004fac3d stores the float component but compares the retained
         * atof result with zero. */
        if (constantColors[constantIndex][component] == 0 &&
            !isdigit(token[0])) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: unexpected token '%s' in nvRegCombiners "
                "const in shader '%s'\n",
                token, shader.name);
            return qfalse;
        }

        if (component == 3) {
            return MatchShaderToken(
                text, ")", "nvRegCombiners const");
        }
        if (MatchShaderToken(
                text, ",", "nvRegCombiners const") == qfalse) {
            return qfalse;
        }
    }

}

/* Source: CoDUOMP.exe 0x004facd0..0x004fad23.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_ConstColors. */
qboolean ParseNVRC_ConstColors(
    char **text, vec4_t constantColors[2],
    qboolean perStageConstants)
{
    qboolean finished;

    while (ParseNVRC_ConstColor(
               text, constantColors, &finished) != qfalse) {
        if (perStageConstants != qfalse &&
            rendererPrerequisites[
                SHADER_REQUIREMENT_REGISTER_COMBINERS2_NV] == 0) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: bundle uses per-combiner constants without "
                "'requires GL_NV_register_combiners2' in shader '%s'\n",
                shader.name);
            return qfalse;
        }
    }

    return finished;
}

/* Source: CoDUOMP.exe 0x004fad30..0x004fad8e.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_RegisterFromTable. */
qboolean ParseNVRC_RegisterFromTable(
    const char *name,
    const renderer_nv_register_definition_t *definitions,
    int32_t definitionCount, uint32_t *registerName,
    uint32_t *componentUsage, uint32_t defaultComponentUsage)
{
    int32_t definitionIndex;

    for (definitionIndex = 0;
         definitionIndex < definitionCount; ++definitionIndex) {
        if (coduo_crt_stricmp(definitions[definitionIndex].token, name) == 0) {
            *registerName = definitions[definitionIndex].glRegister;
            *componentUsage = definitions[definitionIndex].componentUsage;
            if (*componentUsage == 0)
                *componentUsage = defaultComponentUsage;
            return qtrue;
        }
    }

    return qfalse;
}

/* ParseNVRC_ReadWriteRegister's original table. Each register has an
 * unsuffixed spelling whose component usage comes from the caller, plus
 * explicit .a, .rgb, and .b spellings. */
const renderer_nv_register_definition_t
    nvReadWriteRegisterDefinitions[] = {
        {"col0", GL_PRIMARY_COLOR_NV, 0},
        {"col0.a", GL_PRIMARY_COLOR_NV, GL_ALPHA},
        {"col0.rgb", GL_PRIMARY_COLOR_NV, GL_RGB},
        {"col0.b", GL_PRIMARY_COLOR_NV, GL_BLUE},
        {"col1", GL_SECONDARY_COLOR_NV, 0},
        {"col1.a", GL_SECONDARY_COLOR_NV, GL_ALPHA},
        {"col1.rgb", GL_SECONDARY_COLOR_NV, GL_RGB},
        {"col1.b", GL_SECONDARY_COLOR_NV, GL_BLUE},
        {"spare0", GL_SPARE0_NV, 0},
        {"spare0.a", GL_SPARE0_NV, GL_ALPHA},
        {"spare0.rgb", GL_SPARE0_NV, GL_RGB},
        {"spare0.b", GL_SPARE0_NV, GL_BLUE},
        {"spare1", GL_SPARE1_NV, 0},
        {"spare1.a", GL_SPARE1_NV, GL_ALPHA},
        {"spare1.rgb", GL_SPARE1_NV, GL_RGB},
        {"spare1.b", GL_SPARE1_NV, GL_BLUE},
        {"tex0", GL_TEXTURE0_ARB, 0},
        {"tex0.a", GL_TEXTURE0_ARB, GL_ALPHA},
        {"tex0.rgb", GL_TEXTURE0_ARB, GL_RGB},
        {"tex0.b", GL_TEXTURE0_ARB, GL_BLUE},
        {"tex1", GL_TEXTURE0_ARB + 1, 0},
        {"tex1.a", GL_TEXTURE0_ARB + 1, GL_ALPHA},
        {"tex1.rgb", GL_TEXTURE0_ARB + 1, GL_RGB},
        {"tex1.b", GL_TEXTURE0_ARB + 1, GL_BLUE},
        {"tex2", GL_TEXTURE0_ARB + 2, 0},
        {"tex2.a", GL_TEXTURE0_ARB + 2, GL_ALPHA},
        {"tex2.rgb", GL_TEXTURE0_ARB + 2, GL_RGB},
        {"tex2.b", GL_TEXTURE0_ARB + 2, GL_BLUE},
        {"tex3", GL_TEXTURE0_ARB + 3, 0},
        {"tex3.a", GL_TEXTURE0_ARB + 3, GL_ALPHA},
        {"tex3.rgb", GL_TEXTURE0_ARB + 3, GL_RGB},
        {"tex3.b", GL_TEXTURE0_ARB + 3, GL_BLUE}
    };

/* Source: CoDUOMP.exe 0x004fad90..0x004faeb7.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_ReadWriteRegister. */
qboolean ParseNVRC_ReadWriteRegister(
    char **text, uint32_t *registerName, uint32_t *componentUsage,
    uint32_t defaultComponentUsage, qboolean *valid)
{
    const char *token = Com_Parse(text);

    /* Mac and retail (0x004fadf8) place the unmatched-token tail last. */
    if (ParseNVRC_RegisterFromTable(
            token, nvReadWriteRegisterDefinitions,
            (int32_t)(sizeof(nvReadWriteRegisterDefinitions) /
                      sizeof(nvReadWriteRegisterDefinitions[0])),
            registerName, componentUsage,
            defaultComponentUsage) != qfalse) {
        if (*registerName == GL_TEXTURE0_ARB + 2) {
            if (rendererPrerequisites[
                    SHADER_REQUIREMENT_MAX_TEXTURE_UNITS_3] == 0 &&
                rendererPrerequisites[
                    SHADER_REQUIREMENT_MAX_TEXTURE_UNITS_4] == 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: register combiner uses tex2 without suitable "
                    "'requires GL_MAX_TEXTURE_UNITS_ARB' in shader '%s'\n",
                    shader.name);
                *valid = qfalse;
                return qfalse;
            }
        } else if (*registerName == GL_TEXTURE0_ARB + 3 &&
            rendererPrerequisites[
                SHADER_REQUIREMENT_MAX_TEXTURE_UNITS_4] == 0) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: register combiner uses tex3 without suitable "
                "'requires GL_MAX_TEXTURE_UNITS_ARB' in shader '%s'\n",
                shader.name);
            *valid = qfalse;
            return qfalse;
        }

        *valid = qtrue;
        return qtrue;
    }

    Com_UngetToken();
    *valid = qtrue;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004faec0..0x004faf61.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_GeneralOutputRegister. */
qboolean ParseNVRC_GeneralOutputRegister(
    char **text, uint32_t *registerName,
    uint32_t requiredComponentUsage, qboolean *valid)
{
    const char *token;
    uint32_t parsedComponentUsage;

    *valid = qtrue;

    token = Com_Parse(text);
    if (coduo_crt_stricmp(token, "discard") == 0) {
        *registerName = GL_DISCARD_NV;
        return qtrue;
    }

    Com_UngetToken();
    if (ParseNVRC_ReadWriteRegister(
            text, registerName, &parsedComponentUsage,
            requiredComponentUsage, valid) == qfalse) {
        return qfalse;
    }

    if (requiredComponentUsage == parsedComponentUsage)
        return qtrue;

    /* ORIGINAL_BINARY_BEHAVIOR: 0x004faf42 passes only the shader name to
     * this two-%s format. */
    *valid = qfalse;
    ri.Printf(
        R_PRINT_WARNING,
        "WARNING: output type must be %s in general combiner function "
        "in shader '%s'\n",
        shader.name);
    return qfalse;
}

/* Additional source-only inputs accepted after the shared read/write table.
 * As in that table, an unsuffixed name inherits the caller's requested
 * component usage. */
const renderer_nv_register_definition_t
    nvReadOnlyRegisterDefinitions[] = {
        {"fog", GL_FOG, 0},
        {"fog.a", GL_FOG, GL_ALPHA},
        {"fog.rgb", GL_FOG, GL_RGB},
        {"fog.b", GL_FOG, GL_BLUE},
        {"zero", GL_ZERO, 0},
        {"zero.a", GL_ZERO, GL_ALPHA},
        {"zero.rgb", GL_ZERO, GL_RGB},
        {"zero.b", GL_ZERO, GL_BLUE},
        {"one", GL_ONE, 0},
        {"one.a", GL_ONE, GL_ALPHA},
        {"one.rgb", GL_ONE, GL_RGB},
        {"one.b", GL_ONE, GL_BLUE},
        {"const0", GL_CONSTANT_COLOR0_NV, 0},
        {"const0.a", GL_CONSTANT_COLOR0_NV, GL_ALPHA},
        {"const0.rgb", GL_CONSTANT_COLOR0_NV, GL_RGB},
        {"const0.b", GL_CONSTANT_COLOR0_NV, GL_BLUE},
        {"const1", GL_CONSTANT_COLOR1_NV, 0},
        {"const1.a", GL_CONSTANT_COLOR1_NV, GL_ALPHA},
        {"const1.rgb", GL_CONSTANT_COLOR1_NV, GL_RGB},
        {"const1.b", GL_CONSTANT_COLOR1_NV, GL_BLUE}
    };

/* Source: CoDUOMP.exe 0x004faf70..0x004fafe0.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_ReadRegister. */
qboolean ParseNVRC_ReadRegister(
    char **text, uint32_t *registerName, uint32_t *componentUsage,
    uint32_t defaultComponentUsage)
{
    qboolean valid;

    if (ParseNVRC_ReadWriteRegister(
            text, registerName, componentUsage,
            defaultComponentUsage, &valid) != qfalse) {
        return qtrue;
    }
    if (valid == qfalse)
        return qfalse;

    /* 0x004faf9f..0x004fafa1: the token is parsed after the other
     * arguments are pushed, so Com_Parse is a nested call argument. */
    if (ParseNVRC_RegisterFromTable(
            Com_Parse(text), nvReadOnlyRegisterDefinitions,
            (int32_t)(sizeof(nvReadOnlyRegisterDefinitions) /
                      sizeof(nvReadOnlyRegisterDefinitions[0])),
            registerName, componentUsage,
            defaultComponentUsage) != qfalse) {
        return qtrue;
    }

    ri.Printf(
        R_PRINT_WARNING,
        "WARNING: missing register in nvRegCombiners in shader '%s'\n",
        shader.name);
    Com_UngetToken();
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004faff0..0x004fb0a5.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_FinalRegister. */
qboolean ParseNVRC_FinalRegister(
    char **text, uint32_t *registerName, uint32_t *componentUsage,
    uint32_t defaultComponentUsage)
{
    if (defaultComponentUsage == GL_RGB) {
        const char *token = Com_Parse(text);

        if (coduo_crt_stricmp(token, "final_product") == 0) {
            *registerName = GL_E_TIMES_F_NV;
            *componentUsage = GL_RGB;
            return qtrue;
        }
        if (coduo_crt_stricmp(token, "color_sum") == 0) {
            *registerName = GL_SPARE0_PLUS_SECONDARY_COLOR_NV;
            *componentUsage = GL_RGB;
            return qtrue;
        }
        Com_UngetToken();
    }

    return ParseNVRC_ReadRegister(
        text, registerName, componentUsage,
        defaultComponentUsage);
}

/* Source: CoDUOMP.exe 0x004fb0b0..0x004fb35c.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_GeneralMappedRegister. */
qboolean ParseNVRC_GeneralMappedRegister(
    char **text, renderer_combiner_input_t *input,
    uint32_t defaultComponentUsage)
{
    const char *token;
    qboolean negate = qfalse;
    qboolean parenthesizedMapping = qtrue;

    token = Com_Parse(text);
    if (strcmp(token, "-") == 0) {
        negate = qtrue;
        token = Com_Parse(text);
    }

    if (coduo_crt_stricmp(token, "expand") == 0) {
        input->mapping =
            negate != qfalse ? GL_EXPAND_NEGATE_NV
                             : GL_EXPAND_NORMAL_NV;
    } else if (coduo_crt_stricmp(token, "half_bias") == 0) {
        input->mapping =
            negate != qfalse ? GL_HALF_BIAS_NEGATE_NV
                             : GL_HALF_BIAS_NORMAL_NV;
    } else if (coduo_crt_stricmp(token, "unsigned") == 0) {
        if (negate != qfalse) {
            ri.Printf(
                R_PRINT_WARNING,
                "'-' not valid with 'unsigned' in nvRegCombiners "
                "in shader '%s'\n",
                shader.name);
            return qfalse;
        }
        input->mapping = GL_UNSIGNED_IDENTITY_NV;
    } else if (coduo_crt_stricmp(
                   token, "unsigned_invert") == 0) {
        if (negate != qfalse) {
            ri.Printf(
                R_PRINT_WARNING,
                "'-' not valid with 'unsigned_invert' in "
                "nvRegCombiners in shader '%s'\n",
                shader.name);
            return qfalse;
        }
        input->mapping = GL_UNSIGNED_INVERT_NV;
    } else {
        input->mapping =
            negate != qfalse ? GL_SIGNED_NEGATE_NV
                             : GL_SIGNED_IDENTITY_NV;
        parenthesizedMapping = qfalse;
        Com_UngetToken();
    }

    if (parenthesizedMapping != qfalse &&
        MatchShaderToken(
            text, "(",
            "nvRegCombiners register mapping") == qfalse) {
        return qfalse;
    }

    /* Retail 0x004fb1a1 calls ParseNVRC_ReadRegister (0x004faf70): a
     * general-combiner input does not accept final_product or color_sum. */
    if (ParseNVRC_ReadRegister(
            text, &input->input, &input->componentUsage,
            defaultComponentUsage) == qfalse) {
        return qfalse;
    }

    if (input->input == GL_FOG &&
        input->componentUsage == GL_ALPHA) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: tried to use non-existent fog.a in "
            "nvRegCombiners in shader '%s'\n",
            shader.name);
        return qfalse;
    }

    if (parenthesizedMapping != qfalse &&
        MatchShaderToken(
            text, ")",
            "nvRegCombiners register mapping") == qfalse) {
        return qfalse;
    }

    /* GL_ONE is represented as GL_ZERO with the complementary mapping. The
     * result reaching the combiner is identical, while the stored register
     * falls within the hardware's final-input subset. */
    if (input->input == GL_ONE) {
        input->input = GL_ZERO;
        /* Retail 0x004fb2eb..0x004fb34a lays the case bodies out in this
         * order. */
        switch (input->mapping) {
        case GL_HALF_BIAS_NEGATE_NV:
            input->mapping = GL_HALF_BIAS_NORMAL_NV;
            break;
        case GL_HALF_BIAS_NORMAL_NV:
            input->mapping = GL_HALF_BIAS_NEGATE_NV;
            break;
        case GL_UNSIGNED_IDENTITY_NV:
            input->mapping = GL_UNSIGNED_INVERT_NV;
            break;
        case GL_UNSIGNED_INVERT_NV:
            input->mapping = GL_UNSIGNED_IDENTITY_NV;
            break;
        case GL_EXPAND_NEGATE_NV:
        case GL_SIGNED_NEGATE_NV:
            input->mapping = GL_EXPAND_NORMAL_NV;
            break;
        case GL_EXPAND_NORMAL_NV:
        case GL_SIGNED_IDENTITY_NV:
            input->mapping = GL_EXPAND_NEGATE_NV;
            break;
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fb380..0x004fb4b0.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_FinalMappedRegister. */
qboolean ParseNVRC_FinalMappedRegister(
    char **text, renderer_combiner_input_t *input,
    uint32_t defaultComponentUsage)
{
    const char *token;
    qboolean parenthesizedMapping = qfalse;

    token = Com_Parse(text);
    if (coduo_crt_stricmp(token, "unsigned") == 0) {
        input->mapping = GL_UNSIGNED_IDENTITY_NV;
        parenthesizedMapping = qtrue;
    } else if (coduo_crt_stricmp(
                   token, "unsigned_invert") == 0) {
        input->mapping = GL_UNSIGNED_INVERT_NV;
        parenthesizedMapping = qtrue;
    } else {
        input->mapping = GL_UNSIGNED_IDENTITY_NV;
        Com_UngetToken();
    }

    if (parenthesizedMapping != qfalse &&
        MatchShaderToken(
            text, "(",
            "nvRegCombiners final combiner register mapping") == qfalse) {
        return qfalse;
    }

    if (ParseNVRC_FinalRegister(
            text, &input->input, &input->componentUsage,
            defaultComponentUsage) == qfalse) {
        return qfalse;
    }

    if (defaultComponentUsage == GL_ALPHA &&
        input->componentUsage == GL_RGB) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: alpha component of final combiner can only "
            "access alpha and blue in nvRegCombiners in shader '%s'\n",
            shader.name);
        return qfalse;
    }

    if (parenthesizedMapping != qfalse &&
        MatchShaderToken(
            text, ")",
            "nvRegCombiners register mapping") == qfalse) {
        return qfalse;
    }

    if (input->input == GL_ONE) {
        input->input = GL_ZERO;
        switch (input->mapping) {
        case GL_UNSIGNED_INVERT_NV:
            input->mapping = GL_UNSIGNED_IDENTITY_NV;
            break;
        case GL_UNSIGNED_IDENTITY_NV:
            input->mapping = GL_UNSIGNED_INVERT_NV;
            break;
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fb4c0..0x004fb5d9.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_SingleGeneralFunction. */
qboolean ParseNVRC_SingleGeneralFunction(
    char **text, renderer_combiner_portion_t *portion,
    uint32_t componentUsage, int32_t functionIndex,
    qboolean *valid)
{
    const char *operatorToken;

    /* Retail indexes the output registers and the dot-product flags as
     * arrays: 0x4fb4d9 takes abOutput + functionIndex, and 0x4fb558/0x4fb579
     * store the flag at flags[functionIndex * 2], so the second function
     * writes the mux-sum flag (+0x46) rather than the CD dot flag. */
    if (ParseNVRC_GeneralOutputRegister(
            text, &(&portion->output.abOutput)[functionIndex],
            componentUsage, valid) == qfalse) {
        return qfalse;
    }

    *valid = qfalse;
    if (MatchShaderToken(
            text, "=",
            "nvRegCombiners general combiner function") == qfalse) {
        return qfalse;
    }

    if (ParseNVRC_GeneralMappedRegister(
            text, &portion->inputs[functionIndex * 2],
            componentUsage) == qfalse) {
        return qfalse;
    }

    operatorToken = Com_Parse(text);
    if (strcmp(operatorToken, ".") == 0) {
        portion->output.flags[functionIndex * 2] = qtrue;
    } else if (strcmp(operatorToken, "*") == 0) {
        portion->output.flags[functionIndex * 2] = qfalse;
    } else {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: expected '.' or '*' operator in general "
            "combiner function in shader '%s'\n",
            shader.name);
        return qfalse;
    }

    if (ParseNVRC_GeneralMappedRegister(
            text, &portion->inputs[functionIndex * 2 + 1],
            componentUsage) == qfalse) {
        return qfalse;
    }

    if (MatchShaderToken(
            text, ";",
            "nvRegCombiners general combiner function") == qfalse) {
        return qfalse;
    }

    *valid = qtrue;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fb5e0..0x004fb73b.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_GeneralFunction. */
qboolean ParseNVRC_GeneralFunction(
    char **text, renderer_combiner_portion_t *portion,
    uint32_t componentUsage)
{
    qboolean valid;
    const char *token;

    if (ParseNVRC_SingleGeneralFunction(
            text, portion, componentUsage, 0, &valid) == qfalse) {
        if (valid != qfalse) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: general combiner doesn't specify any "
                "function in shader '%s'\n",
                shader.name);
        }
        return qfalse;
    }

    if (ParseNVRC_SingleGeneralFunction(
            text, portion, componentUsage, 1, &valid) == qfalse) {
        return valid;
    }

    if (portion->output.flags[R_NV_OUTPUT_AB_DOT_PRODUCT] != 0 ||
        portion->output.flags[R_NV_OUTPUT_CD_DOT_PRODUCT] != 0) {
        return qtrue;
    }

    if (ParseNVRC_GeneralOutputRegister(
            text, &portion->output.sumOutput,
            componentUsage, &valid) == qfalse) {
        return valid;
    }

    if (MatchShaderToken(
            text, "=",
            "sum/mux function in nvRegCombiners") == qfalse) {
        return qfalse;
    }

    token = Com_Parse(text);
    if (coduo_crt_stricmp(token, "sum") == 0) {
        portion->output.flags[R_NV_OUTPUT_MUX_SUM] = qfalse;
    } else if (coduo_crt_stricmp(token, "mux") == 0) {
        portion->output.flags[R_NV_OUTPUT_MUX_SUM] = qtrue;
    } else {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: final function must be mux or sum in "
            "nvRegCombiners in shader '%s'\n",
            shader.name);
        return qfalse;
    }

    if (MatchShaderToken(
            text, "(",
            "sum/mux function in nvRegCombiners") == qfalse) {
        return qfalse;
    }
    if (MatchShaderToken(
            text, ")",
            "sum/mux function in nvRegCombiners") == qfalse) {
        return qfalse;
    }
    if (MatchShaderToken(
            text, ";",
            "sum/mux function in nvRegCombiners") == qfalse) {
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fb740..0x004fb92b.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_GeneralPortion. */
qboolean ParseNVRC_GeneralPortion(
    char **text, renderer_general_combiner_t *combiner,
    qboolean *valid)
{
    renderer_combiner_portion_t *portion;
    uint32_t componentUsage;
    const char *token;

    *valid = qfalse;

    token = Com_Parse(text);
    if (coduo_crt_stricmp(token, "rgb") == 0) {
        portion = &combiner->rgb;
        componentUsage = GL_RGB;
    } else if (coduo_crt_stricmp(token, "alpha") == 0) {
        portion = &combiner->alpha;
        componentUsage = GL_ALPHA;
    } else {
        *valid = qtrue;
        Com_UngetToken();
        return qfalse;
    }

    if (MatchShaderToken(
            text, "{",
            "nvRegCombiners general combiner") == qfalse) {
        return qfalse;
    }
    if (ParseNVRC_GeneralFunction(
            text, portion, componentUsage) == qfalse) {
        return qfalse;
    }

    token = Com_Parse(text);
    if (coduo_crt_stricmp(
            token,
            "bias_by_negative_one_half_scale_by_two") == 0) {
        portion->output.scale = GL_SCALE_BY_TWO_NV;
        portion->output.bias = GL_BIAS_BY_NEGATIVE_ONE_HALF_NV;
    } else if (coduo_crt_stricmp(
                   token, "bias_by_negative_one_half") == 0) {
        portion->output.scale = GL_NONE;
        portion->output.bias = GL_BIAS_BY_NEGATIVE_ONE_HALF_NV;
    } else if (coduo_crt_stricmp(
                   token, "scale_by_one_half") == 0) {
        portion->output.scale = GL_SCALE_BY_ONE_HALF_NV;
        portion->output.bias = GL_NONE;
    } else if (coduo_crt_stricmp(
                   token, "scale_by_two") == 0) {
        portion->output.scale = GL_SCALE_BY_TWO_NV;
        portion->output.bias = GL_NONE;
    } else if (coduo_crt_stricmp(
                   token, "scale_by_four") == 0) {
        portion->output.scale = GL_SCALE_BY_FOUR_NV;
        portion->output.bias = GL_NONE;
    } else {
        Com_UngetToken();
        *valid = MatchShaderToken(
            text, "}",
            "nvRegCombiners general combiner");
        return *valid;
    }

    if (MatchShaderToken(
            text, "(",
            "nvRegCombiners general combiner scale-and-bias") ==
        qfalse) {
        return qfalse;
    }
    if (MatchShaderToken(
            text, ")",
            "nvRegCombiners general combiner scale-and-bias") ==
        qfalse) {
        return qfalse;
    }
    if (MatchShaderToken(
            text, ";",
            "nvRegCombiners general combiner scale-and-bias") ==
        qfalse) {
        return qfalse;
    }

    *valid = MatchShaderToken(
        text, "}",
        "nvRegCombiners general combiner");
    return *valid;
}

/* Source: CoDUOMP.exe 0x004fb930..0x004fb9ac.
 * Name and parameter order: exact same-module Mac symbol ParseNVRC_General. */
qboolean ParseNVRC_General(
    char **text, renderer_general_combiner_t *combiner)
{
    qboolean valid;

    if (ParseNVRC_ConstColors(
            text, combiner->constantColors, qtrue) == qfalse) {
        return qfalse;
    }

    if (ParseNVRC_GeneralPortion(
            text, combiner, &valid) == qfalse) {
        if (valid != qfalse) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: general combiner doesn't specify alpha "
                "or rgb in shader '%s'\n",
                shader.name);
        }
        return qfalse;
    }

    /* A second portion is optional. A non-portion token is ungot and reported
     * through valid=true; a malformed portion leaves valid=false. */
    (void)ParseNVRC_GeneralPortion(text, combiner, &valid);
    if (valid == qfalse)
        return qfalse;

    return MatchShaderToken(
        text, "}",
        "nvRegCombiners general combiner");
}

/* Source: CoDUOMP.exe 0x004fb9b0..0x004fbca6.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_FinalMulSum. */
qboolean ParseNVRC_FinalMulSum(
    char **text, renderer_final_combiner_t *combiner)
{
    qboolean finalProductSeen = qfalse;
    qboolean clampColorSumSeen = qfalse;
    const char *token;

    /* Retail 0x004fbc98: the non-keyword arm ungets the token and returns
     * from inside the loop; a `break` to a shared tail keeps the same
     * behaviour but makes MSVC keep the final_product "*" error block as
     * the cross-jump survivor instead of retail's last clamp_color_sum
     * block (0x004fbc11..0x004fbc3a). */
    for (;;) {
        token = Com_Parse(text);

        if (coduo_crt_stricmp(token, "final_product") == 0) {
            if (finalProductSeen != qfalse) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: duplicate final_product in "
                    "nvRegCombiners in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            finalProductSeen = qtrue;

            if (ParseNVRC_FinalMappedRegister(
                    text, &combiner->inputs[4],
                    GL_RGB) == qfalse) {
                return qfalse;
            }
            if (MatchShaderToken(
                    text, "*",
                    "nvRegCombiners final combiner final_product") ==
                qfalse) {
                return qfalse;
            }
            if (ParseNVRC_FinalMappedRegister(
                    text, &combiner->inputs[5],
                    GL_RGB) == qfalse) {
                return qfalse;
            }

            if (combiner->inputs[4].componentUsage != GL_RGB ||
                combiner->inputs[5].componentUsage != GL_RGB) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: final_product can only multiply rgb "
                    "in nvRegCombiners in shader '%s'\n",
                    shader.name);
                return qfalse;
            }

            if (MatchShaderToken(
                    text, ";",
                    "nvRegCombiners final combiner final_product") ==
                qfalse) {
                return qfalse;
            }
        } else if (coduo_crt_stricmp(token, "clamp_color_sum") == 0) {
            if (clampColorSumSeen != qfalse) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: duplicate clamp_color_sum in "
                    "nvRegCombiners in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            clampColorSumSeen = qtrue;

            if (MatchShaderToken(
                    text, "(",
                    "nvRegCombiners final combiner clamp_color_sum") ==
                qfalse) {
                return qfalse;
            }
            if (MatchShaderToken(
                    text, ")",
                    "nvRegCombiners final combiner clamp_color_sum") ==
                qfalse) {
                return qfalse;
            }
            if (MatchShaderToken(
                    text, ";",
                    "nvRegCombiners final combiner clamp_color_sum") ==
                qfalse) {
                return qfalse;
            }

            combiner->clampColorSum = qtrue;
        } else {
            Com_UngetToken();
            return qtrue;
        }
    }
}

/* Source: CoDUOMP.exe 0x004fbcb0..0x004fbd7f.
 * Name and parameter order: exact same-module Mac symbol ParseNVRC_FinalLerp. */
qboolean ParseNVRC_FinalLerp(
    char **text, renderer_final_combiner_t *combiner)
{
    if (MatchShaderToken(text, "(", NVRC_FINAL_RGB_LERP_CONTEXT) == qfalse)
        return qfalse;
    if (ParseNVRC_FinalMappedRegister(
            text, &combiner->inputs[0], GL_RGB) == qfalse) {
        return qfalse;
    }

    if (combiner->inputs[0].input == GL_E_TIMES_F_NV) {
        ri.Printf(
            R_PRINT_WARNING,
            "Cannot use final_product as first argument to lerp in "
            "nvRegCombiners in shader '%s'\n",
            shader.name);
        return qfalse;
    }

    if (MatchShaderToken(text, ",", NVRC_FINAL_RGB_LERP_CONTEXT) == qfalse)
        return qfalse;
    if (ParseNVRC_FinalMappedRegister(
            text, &combiner->inputs[1], GL_RGB) == qfalse) {
        return qfalse;
    }
    if (MatchShaderToken(text, ",", NVRC_FINAL_RGB_LERP_CONTEXT) == qfalse)
        return qfalse;
    if (ParseNVRC_FinalMappedRegister(
            text, &combiner->inputs[2], GL_RGB) == qfalse) {
        return qfalse;
    }

    if (MatchShaderToken(text, ")", NVRC_FINAL_RGB_LERP_CONTEXT) == qfalse)
        return qfalse;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fbd80..0x004fc19a.
 *
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_FinalRgbFunc.
 *
 * The final-combiner equation is A*B + (1-A)*C + D. This parser rewrites
 * source-level sums, products, and lerps into those four hardware inputs. */
qboolean ParseNVRC_FinalRgbFunc(
    char **text, renderer_final_combiner_t *combiner)
{
    renderer_combiner_input_t first;
    renderer_combiner_input_t second;
    renderer_combiner_input_t third;
    const char *token = Com_Parse(text);

    if (coduo_crt_stricmp(token, "lerp") == 0) {
        if (ParseNVRC_FinalLerp(text, combiner) == qfalse)
            return qfalse;

        token = Com_Parse(text);
        if (strcmp(token, "+") == 0) {
            if (ParseNVRC_FinalMappedRegister(
                    text, &combiner->inputs[3],
                    GL_RGB) == qfalse) {
                return qfalse;
            }
            return MatchShaderToken(text, ";", NVRC_FINAL_RGB_CONTEXT);
        }
        if (strcmp(token, ";") == 0) {
            combiner->inputs[3].input = GL_ZERO;
            combiner->inputs[3].mapping = GL_UNSIGNED_IDENTITY_NV;
            combiner->inputs[3].componentUsage = GL_RGB;
            return qtrue;
        }
        goto unexpected_token;
    }

    Com_UngetToken();
    if (ParseNVRC_FinalMappedRegister(
            text, &first, GL_RGB) == qfalse) {
        return qfalse;
    }

    token = Com_Parse(text);
    if (strcmp(token, "+") == 0) {
        token = Com_Parse(text);
        if (coduo_crt_stricmp(token, "lerp") == 0) {
            combiner->inputs[3] = first;
            if (ParseNVRC_FinalLerp(text, combiner) == qfalse)
                return qfalse;
            return MatchShaderToken(text, ";", NVRC_FINAL_RGB_CONTEXT);
        }

        Com_UngetToken();
        if (ParseNVRC_FinalMappedRegister(
                text, &second, GL_RGB) == qfalse) {
            return qfalse;
        }

        token = Com_Parse(text);
        if (strcmp(token, "*") == 0) {
            if (ParseNVRC_FinalMappedRegister(
                    text, &third, GL_RGB) == qfalse) {
                return qfalse;
            }

            if (second.input == GL_E_TIMES_F_NV) {
                if (third.input == GL_E_TIMES_F_NV) {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "cannot multiply final_product by itself in "
                        "nvRegcombiners in shader '%s'\n",
                        shader.name);
                    return qfalse;
                }
                combiner->inputs[0] = third;
                combiner->inputs[1] = second;
            } else {
                combiner->inputs[0] = second;
                combiner->inputs[1] = third;
            }
            combiner->inputs[2].input = GL_ZERO;
            combiner->inputs[2].mapping = GL_UNSIGNED_IDENTITY_NV;
            combiner->inputs[2].componentUsage = GL_RGB;
            combiner->inputs[3] = first;
            return MatchShaderToken(text, ";", NVRC_FINAL_RGB_CONTEXT);
        }

        if (strcmp(token, ";") == 0) {
            combiner->inputs[0].input = GL_ZERO;
            combiner->inputs[0].mapping = GL_UNSIGNED_IDENTITY_NV;
            combiner->inputs[0].componentUsage = GL_RGB;
            combiner->inputs[1].input = GL_ZERO;
            combiner->inputs[1].mapping = GL_UNSIGNED_IDENTITY_NV;
            combiner->inputs[1].componentUsage = GL_RGB;
            combiner->inputs[2] = first;
            combiner->inputs[3] = second;
            return qtrue;
        }
        goto unexpected_token;
    }

    if (strcmp(token, "*") == 0) {
        /* Retail 0x004fbff3 keeps this operand in the third input's frame slot. */
        renderer_combiner_input_t factor;

        if (ParseNVRC_FinalMappedRegister(
                text, &factor, GL_RGB) == qfalse) {
            return qfalse;
        }

        if (first.input == GL_E_TIMES_F_NV) {
            if (factor.input == GL_E_TIMES_F_NV) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "cannot multiply final_product by itself in "
                    "nvRegcombiners in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            combiner->inputs[0] = factor;
            combiner->inputs[1] = first;
        } else {
            combiner->inputs[0] = first;
            combiner->inputs[1] = factor;
        }
        combiner->inputs[2].input = GL_ZERO;
        combiner->inputs[2].mapping = GL_UNSIGNED_IDENTITY_NV;
        combiner->inputs[2].componentUsage = GL_RGB;

        token = Com_Parse(text);
        if (strcmp(token, "+") == 0) {
            if (ParseNVRC_FinalMappedRegister(
                    text, &combiner->inputs[3],
                    GL_RGB) == qfalse) {
                return qfalse;
            }
            return MatchShaderToken(text, ";", NVRC_FINAL_RGB_CONTEXT);
        }
        if (strcmp(token, ";") == 0) {
            combiner->inputs[3].input = GL_ZERO;
            combiner->inputs[3].mapping = GL_UNSIGNED_IDENTITY_NV;
            combiner->inputs[3].componentUsage = GL_RGB;
            return qtrue;
        }
        goto unexpected_token;
    }

    if (strcmp(token, ";") == 0) {
        combiner->inputs[0].input = GL_ZERO;
        combiner->inputs[0].mapping = GL_UNSIGNED_IDENTITY_NV;
        combiner->inputs[0].componentUsage = GL_RGB;
        combiner->inputs[1].input = GL_ZERO;
        combiner->inputs[1].mapping = GL_UNSIGNED_IDENTITY_NV;
        combiner->inputs[1].componentUsage = GL_RGB;
        combiner->inputs[2].input = GL_ZERO;
        combiner->inputs[2].mapping = GL_UNSIGNED_IDENTITY_NV;
        combiner->inputs[2].componentUsage = GL_RGB;
        combiner->inputs[3] = first;
        return qtrue;
    }

unexpected_token:
    ri.Printf(
        R_PRINT_WARNING,
        "unexpected token '%s' in final rgb function in "
        "nvRegCombiners in shader '%s'\n",
        token, shader.name);
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004fc1a0..0x004fc3e6.
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRC_FinalRgbAlpha. */
qboolean ParseNVRC_FinalRgbAlpha(
    char **text, renderer_final_combiner_t *combiner)
{
    qboolean rgbSeen = qfalse;
    qboolean alphaSeen = qfalse;
    const char *token;

    for (;;) {
        token = Com_Parse(text);
        if (strcmp(token, "}") == 0)
            break;

        if (coduo_crt_stricmp(token, "out.rgb") == 0) {
            if (rgbSeen != qfalse) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: duplicate rgb in final stage in "
                    "nvRegCombiners in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            rgbSeen = qtrue;

            if (MatchShaderToken(
                    text, "=",
                    "out.rgb in nvRegCombiners") == qfalse) {
                return qfalse;
            }
            if (ParseNVRC_FinalRgbFunc(text, combiner) == qfalse)
                return qfalse;
        } else if (coduo_crt_stricmp(token, "out.a") == 0) {
            if (alphaSeen != qfalse) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: duplicate alpha in final stage "
                    "nvRegCombiners in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            alphaSeen = qtrue;

            if (MatchShaderToken(
                    text, "=",
                    "out.a in nvRegCombiners") == qfalse) {
                return qfalse;
            }
            if (ParseNVRC_FinalMappedRegister(
                    text, &combiner->inputs[6],
                    GL_ALPHA) == qfalse) {
                return qfalse;
            }
            if (MatchShaderToken(
                    text, ";",
                    "out.a in nvRegCombiners") == qfalse) {
                return qfalse;
            }
        } else {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: unexpected '%s' in final stage in "
                "nvRegCombiners in shader '%s'\n",
                token, shader.name);
            return qfalse;
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fc3f0..0x004fc40d.
 * Name and parameter order: exact same-module Mac symbol ParseNVRC_Final. */
qboolean ParseNVRC_Final(
    char **text, renderer_final_combiner_t *combiner)
{
    if (ParseNVRC_FinalMulSum(text, combiner) == qfalse)
        return qfalse;
    return ParseNVRC_FinalRgbAlpha(text, combiner);
}

/* Source: CoDUOMP.exe 0x004fc410..0x004fc459.
 * Name and parameter roles: exact same-module Mac symbol
 * ParseNVRC_ClearGeneralCombinerPortion. */
void ParseNVRC_ClearGeneralCombinerPortion(
    renderer_combiner_portion_t *portion, uint32_t componentUsage)
{
    int32_t inputIndex;

    for (inputIndex = 0;
         inputIndex < R_NV_COMBINER_INPUT_COUNT;
         ++inputIndex) {
        portion->inputs[inputIndex].input = GL_ZERO;
        portion->inputs[inputIndex].mapping = GL_UNSIGNED_IDENTITY_NV;
        portion->inputs[inputIndex].componentUsage = componentUsage;
    }

    portion->output.abOutput = GL_DISCARD_NV;
    portion->output.cdOutput = GL_DISCARD_NV;
    portion->output.sumOutput = GL_DISCARD_NV;
    portion->output.scale = GL_NONE;
    portion->output.bias = GL_NONE;
    portion->output.flags[R_NV_OUTPUT_AB_DOT_PRODUCT] = qfalse;
    portion->output.flags[R_NV_OUTPUT_CD_DOT_PRODUCT] = qfalse;
    portion->output.flags[R_NV_OUTPUT_MUX_SUM] = qfalse;
}

/* Source: CoDUOMP.exe 0x004fc460..0x004fc8dc.
 *
 * Name and parameter order: exact same-module Mac symbol
 * ParseNVRegCombiners.
 *
 * The parser builds the complete 0x600-byte NV register-combiner description
 * on its stack, then copies it into permanent renderer hunk storage. General
 * stages inherit the two global constants before optional per-stage constant
 * declarations are parsed. */
qboolean ParseNVRegCombiners(shaderStage_t *stage, char **text)
{
    renderer_register_combiners_t combiners;
    int32_t stageIndex;
    int32_t inputIndex;

    if (rendererPrerequisites[
            SHADER_REQUIREMENT_REGISTER_COMBINERS_NV] == 0 &&
        rendererPrerequisites[
            SHADER_REQUIREMENT_REGISTER_COMBINERS2_NV] == 0) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: stage uses nvRegCombiners without "
            "'requires GL_NV_register_combiners(2)' in shader '%s'\n",
            shader.name);
        return qfalse;
    }

    if (MatchShaderToken(
            text, "{", "nvRegCombiners") == qfalse) {
        return qfalse;
    }

    for (stageIndex = 0;
         stageIndex < R_NV_GENERAL_COMBINER_LIMIT;
         ++stageIndex) {
        ParseNVRC_ClearGeneralCombinerPortion(
            &combiners.general[stageIndex].rgb, GL_RGB);
        ParseNVRC_ClearGeneralCombinerPortion(
            &combiners.general[stageIndex].alpha, GL_ALPHA);
    }

    /* Retail 0x004fc57a..0x004fc62f stores each final input and the
     * clampColorSum byte only; the record's three tail padding bytes stay
     * uninitialised (original defect, not a memory-safety issue). */
    for (inputIndex = 0;
         inputIndex < R_NV_FINAL_COMBINER_INPUT_COUNT;
         ++inputIndex) {
        combiners.final.inputs[inputIndex].input = GL_ZERO;
        combiners.final.inputs[inputIndex].mapping =
            GL_UNSIGNED_IDENTITY_NV;
        combiners.final.inputs[inputIndex].componentUsage =
            inputIndex == R_NV_FINAL_ALPHA_INPUT_INDEX
                ? GL_ALPHA
                : GL_RGB;
    }
    combiners.final.clampColorSum = qfalse;

    memset(combiners.constantColors, 0,
           sizeof(combiners.constantColors));
    if (ParseNVRC_ConstColors(
            text, combiners.constantColors, qfalse) == qfalse) {
        return qfalse;
    }

    for (stageIndex = 0;
         stageIndex < R_NV_GENERAL_COMBINER_LIMIT;
         ++stageIndex) {
        memcpy(combiners.general[stageIndex].constantColors,
               combiners.constantColors,
               sizeof(combiners.constantColors));
    }

    combiners.generalCombinerCount = 0;
    for (;;) {
        const char *token = Com_Parse(text);
        if (strcmp(token, "{") != 0) {
            Com_UngetToken();
            break;
        }

        if (combiners.generalCombinerCount ==
                R_NV_REGISTER_COMBINERS1_GENERAL_LIMIT &&
            rendererPrerequisites[
                SHADER_REQUIREMENT_REGISTER_COMBINERS2_NV] == 0) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: stage uses more that 2 general combiners "
                "without 'requires GL_NV_register_combiners2' in "
                "shader '%s'\n",
                shader.name);
            return qfalse;
        }

        if (combiners.generalCombinerCount ==
            R_NV_GENERAL_COMBINER_LIMIT) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: stage uses more that %i general combiners "
                "in shader '%s'\n",
                R_NV_GENERAL_COMBINER_LIMIT,
                shader.name);
            return qfalse;
        }

        if (ParseNVRC_General(
                text,
                &combiners.general[
                    combiners.generalCombinerCount]) == qfalse) {
            return qfalse;
        }
        ++combiners.generalCombinerCount;
    }

    if (ParseNVRC_Final(text, &combiners.final) == qfalse)
        return qfalse;

    combiners.perStageConstants = qfalse;
    for (stageIndex = 0;
         stageIndex < combiners.generalCombinerCount;
         ++stageIndex) {
        if (memcmp(combiners.constantColors,
                   combiners.general[stageIndex].constantColors,
                   sizeof(combiners.constantColors)) != 0) {
            combiners.perStageConstants = qtrue;
            break;
        }
    }

    stage->registerCombiners =
        (renderer_register_combiners_t *)ri.Hunk_Alloc(
            sizeof(*stage->registerCombiners));
    memcpy(stage->registerCombiners, &combiners, sizeof(combiners));
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fc8e0..0x004fc950.
 * Name: exact same-module Mac symbol ParseATIFS_ConstReg. */
uint32_t ParseATIFS_ConstReg(char **text)
{
    const char *token = Com_Parse(text);

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (coduo_crt_strnicmp(token, "const", 5) == 0 &&
        token[5] >= '0' && token[5] <= '8' &&
        token[6] == '\0') {
        return GL_CON_0_ATI + (uint32_t)(token[5] - '0');
    }

    Com_UngetToken();
    return GL_NONE;
}

/* Source: CoDUOMP.exe 0x004fc960..0x004fc9c8.
 * Name: exact same-module Mac symbol ParseATIFS_Reg. */
uint32_t ParseATIFS_Reg(char **text)
{
    const char *token = Com_Parse(text);

    if ((token[0] == 'r' || token[0] == 'R') &&
        token[1] >= '0' && token[1] < '6' &&
        token[2] == '\0') {
        return GL_REG_0_ATI + (uint32_t)(token[1] - '0');
    }

    Com_UngetToken();
    return GL_NONE;
}

/* Source: CoDUOMP.exe 0x004fc9d0..0x004fca40.
 * Name: exact same-module Mac symbol ParseATIFS_TexCoord. */
uint32_t ParseATIFS_TexCoord(char **text)
{
    const char *token = Com_Parse(text);

    if (coduo_crt_strnicmp(token, "tc", 2) == 0 &&
        token[2] >= '0' && token[2] < '8' &&
        token[3] == '\0') {
        return GL_TEXTURE0_ARB + (uint32_t)(token[2] - '0');
    }

    Com_UngetToken();
    return GL_NONE;
}

/* Source: CoDUOMP.exe 0x004fca50..0x004fcbbf.
 *
 * Name and parameter order: exact same-module Mac symbol
 * ParseATIFS_ConstDefs.
 *
 * A non-constant token normally ends this leading declaration sequence, so
 * ParseATIFS_ConstReg pushes it back and this routine succeeds. The original
 * accepts const8 even though the later ATI upload loop only visits const0..7;
 * that parser behavior is preserved here. */
qboolean ParseATIFS_ConstDefs(
    char **text,
    renderer_atifs_constant_definition_t *constantDefinitions)
{
    const uint32_t constantRegister = ParseATIFS_ConstReg(text);
    renderer_atifs_constant_definition_t *definition;
    float *value;
    int32_t component;
    if (constantRegister == GL_NONE)
        return qtrue;

    if (MatchShaderToken(
            text, "=",
            "atiFragmentShader constant definitions") == qfalse) {
        return qfalse;
    }
    if (MatchShaderToken(
            text, "(",
            "atiFragmentShader constant definitions") == qfalse) {
        return qfalse;
    }

    /* Retail 0x004fcab3..0x004fcab9 clears the component before storing
     * the definition and its separate value cursor, and compares against
     * float 0.0f/1.0f constants. */
    component = 0;
    definition =
        &constantDefinitions[constantRegister - GL_CON_0_ATI];
    for (value = definition->value; component < 4; ++component, ++value) {
        const char *token = Com_Parse(text);
        const float componentValue = coduo_compat_atof(token);
        *value = componentValue;

        /* 0x004fcafd stores the float but retains the atof result on the x87
         * stack for the lexical-zero and range comparisons (float constants). */
        if ((componentValue == 0.0f &&
             token[0] != '0' && token[0] != '.') ||
            componentValue < 0.0f ||
            componentValue > 1.0f) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: expected a number from 0 to 1, found '%s' "
                "instead in atiFragmentShader constant in shader %s\n",
                token, shader.name);
            return qfalse;
        }

        if (MatchShaderToken(
                text, component < 3 ? "," : ")",
                "atiFragmentShader constant definitions") == qfalse) {
            return qfalse;
        }
    }

    if (MatchShaderToken(
            text, ";",
            "atiFragmentShader constant definitions") == qfalse) {
        return qfalse;
    }

    definition->defined = qtrue;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fcbc0..0x004fd0ef.
 *
 * Name and parameter order: exact same-module Mac symbol
 * ParseATIFS_TexReads.
 *
 * Routing statements are speculative because the following fragment-op
 * grammar also begins with r#. A mark restores the parser when the statement
 * lacks '=' or a recognized routing opcode, leaving that token sequence for
 * ParseATIFS_FragOps. */
qboolean ParseATIFS_TexReads(
    char **text, renderer_atifs_texture_read_t *textureReads,
    qboolean allowTemporaryRegisterSource)
{
    int32_t readIndex;
    com_parse_mark_t mark;
    uint32_t destination;

    /* Retail 0x004fcbc8 and 0x004fcf19 set the mark before each register
     * test: the loop condition is rotated to the bottom. */
    Com_ParseSetMark(text, &mark);
    while ((destination = ParseATIFS_Reg(text)) != GL_NONE) {
        const char *token;
        const char *operation;
        uint32_t source;
        int32_t destinationIndex;

        destinationIndex =
            (int32_t)(destination - GL_REG_0_ATI);

        /* Retail 0x004fcc4e..0x004fcc5e tests the two bytes of "=". */
        token = Com_Parse(text);
        if (token[0] != '=' || token[1] != '\0') {
            Com_ParseReturnToMark(text, &mark);
            break;
        }

        operation = Com_Parse(text);
        if (coduo_crt_stricmp(operation, "copy") == 0) {
            textureReads[destinationIndex].sampleMap = qfalse;
            textureReads[destinationIndex].swizzle = GL_SWIZZLE_STR_ATI;
        } else if (coduo_crt_stricmp(operation, "copy_dr") == 0) {
            textureReads[destinationIndex].sampleMap = qfalse;
            textureReads[destinationIndex].swizzle = GL_SWIZZLE_STR_DR_ATI;
        } else if (coduo_crt_stricmp(operation, "tex") == 0) {
            textureReads[destinationIndex].sampleMap = qtrue;
            textureReads[destinationIndex].swizzle = GL_SWIZZLE_STR_ATI;
        } else if (coduo_crt_stricmp(operation, "tex_dr") == 0) {
            textureReads[destinationIndex].sampleMap = qtrue;
            textureReads[destinationIndex].swizzle = GL_SWIZZLE_STR_DR_ATI;
        } else if (coduo_crt_stricmp(operation, "copy_stq") == 0) {
            textureReads[destinationIndex].sampleMap = qfalse;
            textureReads[destinationIndex].swizzle = GL_SWIZZLE_STQ_ATI;
        } else if (coduo_crt_stricmp(
                       operation, "copy_stq_dq") == 0) {
            textureReads[destinationIndex].sampleMap = qfalse;
            textureReads[destinationIndex].swizzle = GL_SWIZZLE_STQ_DQ_ATI;
        } else if (coduo_crt_stricmp(operation, "tex_stq") == 0) {
            textureReads[destinationIndex].sampleMap = qtrue;
            textureReads[destinationIndex].swizzle = GL_SWIZZLE_STQ_ATI;
        } else if (coduo_crt_stricmp(
                       operation, "tex_stq_dq") == 0) {
            textureReads[destinationIndex].sampleMap = qtrue;
            textureReads[destinationIndex].swizzle = GL_SWIZZLE_STQ_DQ_ATI;
        } else {
            Com_ParseReturnToMark(text, &mark);
            break;
        }

        if (textureReads[destinationIndex].source != GL_NONE) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: already encountered a routing instruction "
                "for r%i in atiFragmentShader in shader '%s'\n",
                destinationIndex, shader.name);
            return qfalse;
        }

        if (MatchShaderToken(
                text, "(",
                "routing instruction of atiFragmentShader") == qfalse) {
            return qfalse;
        }

        source = ParseATIFS_TexCoord(text);
        if (source == GL_NONE) {
            source = ParseATIFS_Reg(text);
            if (source == GL_NONE) {
                const char *unexpected = Com_Parse(text);
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: expected r# or tc# instead of '%s' in "
                    "routing instruction of atiFragmentShader in "
                    "shader '%s'\n",
                    unexpected, shader.name);
                return qfalse;
            }

            if (textureReads[destinationIndex].swizzle == GL_SWIZZLE_STQ_ATI ||
                textureReads[destinationIndex].swizzle == GL_SWIZZLE_STQ_DQ_ATI) {
                /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: cannot use _stq forms with r# in "
                    "routing instruction of atiFragmentShader in "
                    "shader '%s'\n",
                    operation, shader.name);
                return qfalse;
            }
            if (allowTemporaryRegisterSource == qfalse) {
                /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: cannot use r# in routing instruction "
                    "of first phase of atiFragmentShader in shader "
                    "'%s'\n",
                    operation, shader.name);
                return qfalse;
            }
        }

        textureReads[destinationIndex].source = source;
        if (MatchShaderToken(
                text, ")",
                "routing instruction of atiFragmentShader") == qfalse ||
            MatchShaderToken(
                text, ";",
                "routing instruction of atiFragmentShader") == qfalse) {
            return qfalse;
        }
        Com_ParseSetMark(text, &mark);
    }

    /* Retail 0x004fd061..0x004fd0ea tests the texture-unit range last,
     * inside the previous-read loop, and reloads the source for the
     * message. */
    for (readIndex = 0;
         readIndex < R_ATIFS_TEMP_REGISTER_COUNT;
         ++readIndex) {
        int32_t previousIndex;

        if (textureReads[readIndex].source == GL_NONE)
            continue;

        for (previousIndex = 0;
             previousIndex < readIndex;
             ++previousIndex) {
            if (textureReads[previousIndex].source != GL_NONE &&
                textureReads[readIndex].source == textureReads[previousIndex].source &&
                textureReads[readIndex].swizzle != textureReads[previousIndex].swizzle &&
                textureReads[readIndex].source >= GL_TEXTURE0_ARB &&
                textureReads[readIndex].source <= GL_TEXTURE8_ARB) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: cannot use tc%c with different "
                    "instruction suffixes (such as _stq and _stq_dq) "
                    "in atiFragmentShader in shader '%s'\n",
                    (int)('0' +
                          (textureReads[readIndex].source - GL_TEXTURE0_ARB)),
                    shader.name);
                return qfalse;
            }
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fd0f0..0x004fd288.
 *
 * Name and parameter order: exact same-module Mac symbol
 * ParseATIFS_DestReg.
 *
 * Invalid input is not itself an error: the token is pushed back and the zero
 * destination tells ParseATIFS_FragOps that its instruction sequence ended. */
void ParseATIFS_DestReg(
    char **text, uint32_t *destination, uint32_t *rgbWriteMask,
    qboolean *writesRgb, qboolean *writesAlpha)
{
    const char *token;

    *destination = GL_NONE;
    *rgbWriteMask = GL_NONE;
    *writesRgb = qfalse;
    *writesAlpha = qfalse;

    token = Com_Parse(text);
    if ((token[0] != 'r' && token[0] != 'R') ||
        token[1] < '0' || token[1] >= '6') {
        Com_UngetToken();
        return;
    }

    *destination =
        GL_REG_0_ATI + (uint32_t)(token[1] - '0');
    if (token[2] == '\0') {
        /* 0x004fd181 stores the cleared mask again before returning. */
        *rgbWriteMask = GL_NONE;
        *writesRgb = qtrue;
        return;
    }
    if (token[2] != '.') {
        Com_UngetToken();
        return;
    }

    /* 0x004fd198 tests token[4] first and reads token[3] only inside each
     * arm; the two-letter form stores writesAlpha before the colour test. */
    if (token[4] == '\0') {
        if (token[3] == 'r' || token[3] == 'R') {
            *rgbWriteMask = GL_RED_BIT_ATI;
            *writesRgb = qtrue;
            return;
        }
        if (token[3] == 'g' || token[3] == 'G') {
            *rgbWriteMask = GL_GREEN_BIT_ATI;
            *writesRgb = qtrue;
            return;
        }
        if (token[3] == 'b' || token[3] == 'B') {
            *rgbWriteMask = GL_BLUE_BIT_ATI;
            *writesRgb = qtrue;
            return;
        }
        if (token[3] == 'a' || token[3] == 'A') {
            *rgbWriteMask = GL_NONE;
            *writesAlpha = qtrue;
            return;
        }
    } else if ((token[4] == 'a' || token[4] == 'A') && token[5] == '\0') {
        /* The retail routine sets this output before validating the first
         * component, so malformed two-letter masks retain writesAlpha. */
        *writesAlpha = qtrue;
        if (token[3] == 'r' || token[3] == 'R') {
            *rgbWriteMask = GL_RED_BIT_ATI;
            *writesRgb = qtrue;
            return;
        }
        if (token[3] == 'g' || token[3] == 'G') {
            *rgbWriteMask = GL_GREEN_BIT_ATI;
            *writesRgb = qtrue;
            return;
        }
        if (token[3] == 'b' || token[3] == 'B') {
            *rgbWriteMask = GL_BLUE_BIT_ATI;
            *writesRgb = qtrue;
            return;
        }
    } else if (coduo_crt_stricmp(&token[3], "rgba") == 0) {
        *rgbWriteMask = GL_RGB;
        *writesRgb = qtrue;
        *writesAlpha = qtrue;
        return;
    } else if (coduo_crt_stricmp(&token[3], "rgb") == 0) {
        *rgbWriteMask = GL_RGB;
        *writesRgb = qtrue;
        return;
    }

    Com_UngetToken();
}

/* Source: CoDUOMP.exe 0x004fd290..0x004fd41e.
 * Name and parameter order: exact same-module Mac symbol
 * ParseATIFS_ArgReg. */
qboolean ParseATIFS_ArgReg(
    char **text, renderer_atifs_argument_t *argument)
{
    const char *token = Com_Parse(text);
    const char *component;
    int32_t prefixLength;

    /* Retail 0x004fd2cd..0x004fd375 tests the register prefix first but lays
     * its body out after the const/col0/col1 alternatives, and an
     * out-of-range digit goes straight to the invalid-argument warning. */
    if (token[0] != 'r' && token[0] != 'R') {
        if (coduo_crt_strnicmp(token, "const", 5) == 0) {
            if (token[5] < '0' || token[5] > '8')
                goto invalid_argument;
            argument->source =
                GL_CON_0_ATI + (uint32_t)(token[5] - '0');
            prefixLength = 6;
        } else if (coduo_crt_strnicmp(token, "col0", 4) == 0) {
            argument->source = GL_PRIMARY_COLOR_ARB;
            prefixLength = 4;
        } else if (coduo_crt_strnicmp(token, "col1", 4) == 0) {
            argument->source = GL_SECONDARY_INTERPOLATOR_ATI;
            prefixLength = 4;
        } else {
            goto invalid_argument;
        }
    } else {
        if (token[1] < '0' || token[1] > '6')
            goto invalid_argument;
        argument->source =
            GL_REG_0_ATI + (uint32_t)(token[1] - '0');
        prefixLength = 2;
    }

    if (token[prefixLength] == '\0')
        return qtrue;
    if (token[prefixLength] != '.')
        goto invalid_argument;

    component = &token[prefixLength + 1];
    if (component[1] == '\0') {
        if (component[0] == 'r' || component[0] == 'R') {
            argument->componentUsage = GL_RED;
            return qtrue;
        }
        if (component[0] == 'g' || component[0] == 'G') {
            argument->componentUsage = GL_GREEN;
            return qtrue;
        }
        if (component[0] == 'b' || component[0] == 'B') {
            argument->componentUsage = GL_BLUE;
            return qtrue;
        }
        if (component[0] == 'a' || component[0] == 'A') {
            argument->componentUsage = GL_ALPHA;
            return qtrue;
        }
    }

    ri.Printf(
        R_PRINT_WARNING,
        "WARNING: expected .r, .g, .b or .a instead of '.%s' "
        "in function argument in atiFragmentShader in shader "
        "'%s'\n",
        component, shader.name);
    return qfalse;

invalid_argument:
    ri.Printf(
        R_PRINT_WARNING,
        "WARNING: expected r#, const#, col0 or col1 instead of '%s' "
        "in function argument in atiFragmentShader in shader '%s'\n",
        token, shader.name);
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004fd420..0x004fdd03.
 *
 * Name and parameter order: exact same-module Mac symbol
 * ParseATIFS_FunctionArgs.
 *
 * ATI source modifiers are applied in complement, bias, scale, negate order.
 * The accepted expressions below are reduced to the exact modifier masks
 * emitted by the original parser. */
qboolean ParseATIFS_FunctionArgs(
    char **text, renderer_atifs_argument_t *arguments,
    int32_t argumentCount,
    qboolean *usesPrimaryOrSecondaryColor)
{
    int32_t argumentIndex;

    for (argumentIndex = 0;
         argumentIndex < argumentCount;
         ++argumentIndex) {
        const char *token = Com_Parse(text);

        if (strcmp(token, "-") == 0) {
            token = Com_Parse(text);
            if (strcmp(token, "2") == 0) {
                token = Com_Parse(text);
                if (strcmp(token, "*") == 0) {
                    if (ParseATIFS_ArgReg(text, &arguments[argumentIndex]) == qfalse)
                        return qfalse;
                    arguments[argumentIndex].modifier =
                        GL_2X_BIT_ATI | GL_NEGATE_BIT_ATI;
                } else {
                    Com_UngetToken();
                    arguments[argumentIndex].source = GL_ONE;
                    arguments[argumentIndex].modifier =
                        GL_2X_BIT_ATI | GL_NEGATE_BIT_ATI;
                }
            } else if (strcmp(token, "0.5") == 0 ||
                       strcmp(token, ".5") == 0) {
                arguments[argumentIndex].source = GL_ZERO;
                arguments[argumentIndex].modifier = GL_BIAS_BIT_ATI;
            } else if (strcmp(token, "1") == 0) {
                arguments[argumentIndex].source = GL_ONE;
                arguments[argumentIndex].modifier = GL_NEGATE_BIT_ATI;
            } else {
                Com_UngetToken();
                if (ParseATIFS_ArgReg(text, &arguments[argumentIndex]) == qfalse)
                    return qfalse;

                token = Com_Parse(text);
                if (strcmp(token, "*") == 0) {
                    token = Com_Parse(text);
                    if (strcmp(token, "2") != 0) {
                        ri.Printf(
                            R_PRINT_WARNING,
                            "WARNING: expected 2 instead of '%s' in "
                            "function argument in atiFragmentShader in "
                            "shader '%s'\n",
                            token, shader.name);
                        return qfalse;
                    }
                    arguments[argumentIndex].modifier =
                        GL_2X_BIT_ATI | GL_NEGATE_BIT_ATI;
                } else {
                    Com_UngetToken();
                    arguments[argumentIndex].modifier = GL_NEGATE_BIT_ATI;
                }
            }
        } else if (strcmp(token, "2") == 0) {
            token = Com_Parse(text);
            if (strcmp(token, "*") == 0) {
                if (ParseATIFS_ArgReg(text, &arguments[argumentIndex]) == qfalse)
                    return qfalse;

                token = Com_Parse(text);
                if (strcmp(token, "-") == 0) {
                    token = Com_Parse(text);
                    if (strcmp(token, "1") == 0) {
                        arguments[argumentIndex].modifier =
                            GL_2X_BIT_ATI | GL_BIAS_BIT_ATI;
                    } else if (strcmp(token, "2") == 0) {
                        /* Original quirk: this spelling receives the same
                         * complement-and-scale mask as "2 - 2 * arg". */
                        arguments[argumentIndex].modifier =
                            GL_2X_BIT_ATI | GL_COMP_BIT_ATI;
                    } else {
                        ri.Printf(
                            R_PRINT_WARNING,
                            "WARNING: expected N to be 1 or 2 instead "
                            "of '%s' in 2 * arg - N in "
                            "atiFragmentShader in shader '%s'\n",
                            token, shader.name);
                        return qfalse;
                    }
                } else {
                    Com_UngetToken();
                    arguments[argumentIndex].modifier = GL_2X_BIT_ATI;
                }
            } else if (strcmp(token, "-") == 0) {
                token = Com_Parse(text);
                if (strcmp(token, "2") == 0) {
                    if (MatchShaderToken(
                            text, "*",
                            "2 - 2 * arg in fragment argument in "
                            "atiFragmentShader") == qfalse ||
                        ParseATIFS_ArgReg(text, &arguments[argumentIndex]) == qfalse) {
                        return qfalse;
                    }
                    arguments[argumentIndex].modifier =
                        GL_2X_BIT_ATI | GL_COMP_BIT_ATI;
                } else {
                    Com_UngetToken();
                    if (ParseATIFS_ArgReg(text, &arguments[argumentIndex]) == qfalse ||
                        MatchShaderToken(
                            text, "*",
                            "2 - arg * 2 in fragment argument in "
                            "atiFragmentShader") == qfalse ||
                        MatchShaderToken(
                            text, "2",
                            "2 - arg * 2 in fragment argument in "
                            "atiFragmentShader") == qfalse) {
                        return qfalse;
                    }
                    /* Retail 0x004fd873 stores the mask in each arm. */
                    arguments[argumentIndex].modifier =
                        GL_2X_BIT_ATI | GL_COMP_BIT_ATI;
                }
            } else {
                /* Retail 0x004fd87f..0x004fd894 does not push this token
                 * back: an original-source defect that consumes the
                 * argument separator after a bare "2". */
                arguments[argumentIndex].source = GL_ONE;
                arguments[argumentIndex].modifier = GL_2X_BIT_ATI;
            }
        } else if (strcmp(token, "1") == 0) {
            token = Com_Parse(text);
            if (strcmp(token, "-") == 0) {
                token = Com_Parse(text);
                if (strcmp(token, "2") == 0) {
                    if (MatchShaderToken(
                            text, "*",
                            "1 - 2 * arg in fragment argument in "
                            "atiFragmentShader") == qfalse ||
                        ParseATIFS_ArgReg(text, &arguments[argumentIndex]) == qfalse) {
                        return qfalse;
                    }
                    arguments[argumentIndex].modifier =
                        GL_2X_BIT_ATI | GL_COMP_BIT_ATI |
                        GL_NEGATE_BIT_ATI;
                } else {
                    /* Retail 0x004fd93b..0x004fd996 calls ParseATIFS_ArgReg
                     * without pushing this token back (unlike "2 - arg"):
                     * an original-source defect that consumes the register
                     * token of "1 - arg". */
                    if (ParseATIFS_ArgReg(text, &arguments[argumentIndex]) == qfalse)
                        return qfalse;

                    token = Com_Parse(text);
                    if (strcmp(token, "*") == 0) {
                        if (MatchShaderToken(
                                text, "2",
                                "1 - arg * 2 in fragment argument in "
                                "atiFragmentShader") == qfalse) {
                            return qfalse;
                        }
                        arguments[argumentIndex].modifier =
                            GL_2X_BIT_ATI | GL_COMP_BIT_ATI |
                            GL_NEGATE_BIT_ATI;
                    } else {
                        Com_UngetToken();
                        arguments[argumentIndex].modifier = GL_COMP_BIT_ATI;
                    }
                }
            } else {
                Com_UngetToken();
                arguments[argumentIndex].source = GL_ONE;
            }
        } else if (strcmp(token, ".5") == 0 ||
                   strcmp(token, "0.5") == 0) {
            token = Com_Parse(text);
            if (strcmp(token, "-") == 0) {
                if (ParseATIFS_ArgReg(text, &arguments[argumentIndex]) == qfalse)
                    return qfalse;
                arguments[argumentIndex].modifier =
                    GL_BIAS_BIT_ATI | GL_NEGATE_BIT_ATI;
            } else {
                Com_UngetToken();
                arguments[argumentIndex].source = GL_ONE;
                arguments[argumentIndex].modifier = GL_BIAS_BIT_ATI;
            }
        } else if (strcmp(token, "0") == 0) {
            arguments[argumentIndex].source = GL_ZERO;
        } else {
            Com_UngetToken();
            if (ParseATIFS_ArgReg(text, &arguments[argumentIndex]) == qfalse)
                return qfalse;

            token = Com_Parse(text);
            if (strcmp(token, "-") == 0) {
                token = Com_Parse(text);
                if (strcmp(token, "0.5") == 0 ||
                    strcmp(token, ".5") == 0) {
                    arguments[argumentIndex].modifier = GL_BIAS_BIT_ATI;
                } else if (strcmp(token, "1") == 0) {
                    arguments[argumentIndex].modifier =
                        GL_COMP_BIT_ATI | GL_NEGATE_BIT_ATI;
                } else {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "WARNING: expected N to be 1 or .5 instead of "
                        "'%s' in arg - N in atiFragmentShader in "
                        "shader '%s'\n",
                        token, shader.name);
                    return qfalse;
                }
            } else if (strcmp(token, "*") == 0) {
                if (MatchShaderToken(
                        text, "2",
                        "arg * 2 in function argument in "
                        "atiFragmentShader") == qfalse) {
                    return qfalse;
                }

                token = Com_Parse(text);
                if (strcmp(token, "-") == 0) {
                    token = Com_Parse(text);
                    if (strcmp(token, "1") == 0) {
                        arguments[argumentIndex].modifier =
                            GL_2X_BIT_ATI | GL_BIAS_BIT_ATI;
                    } else if (strcmp(token, "2") == 0) {
                        /* Preserves the same original quirk as the
                         * commuted "2 * arg - 2" spelling above. */
                        arguments[argumentIndex].modifier =
                            GL_2X_BIT_ATI | GL_COMP_BIT_ATI;
                    } else {
                        ri.Printf(
                            R_PRINT_WARNING,
                            "WARNING: expected N to be 1 or 2 instead "
                            "of '%s' in arg * 2 - N in "
                            "atiFragmentShader in shader '%s'\n",
                            token, shader.name);
                        return qfalse;
                    }
                } else {
                    Com_UngetToken();
                    arguments[argumentIndex].modifier = GL_2X_BIT_ATI;
                }
            } else {
                Com_UngetToken();
            }
        }

        if (MatchShaderToken(
                text,
                argumentIndex == argumentCount - 1 ? ")" : ",",
                "instruction argument list in atiFragmentShader") ==
            qfalse) {
            return qfalse;
        }

        if (arguments[argumentIndex].source == GL_PRIMARY_COLOR_ARB ||
            arguments[argumentIndex].source == GL_SECONDARY_INTERPOLATOR_ATI) {
            *usesPrimaryOrSecondaryColor = qtrue;
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fdd10..0x004fe553.
 *
 * Name and signature: same-module Mac symbol ParseATIFS_FragOps, with the
 * three-argument Windows call sites proving the corrected parameter list.
 *
 * Color and alpha instructions are packed into the same hardware operation
 * pair when their write lanes permit it. A destination token with no explicit
 * mask and no recognized operation is speculative: restoring the parser mark
 * lets a following phase consume that token as a routing instruction. */
qboolean ParseATIFS_FragOps(
    char **text, renderer_atifs_operation_pair_t *operationPairs,
    qboolean *usesPrimaryOrSecondaryColor)
{
    int32_t pairIndex = 0;
    qboolean pairHasColor = qfalse;
    qboolean forceNextPair = qfalse;

    for (;;) {
        com_parse_mark_t mark;
        uint32_t destination;
        uint32_t rgbWriteMask;
        qboolean writesRgb;
        qboolean writesAlpha;
        uint32_t destinationModifier;
        qboolean clamped;
        qboolean prescaled;
        uint32_t operation;
        int32_t argumentCount;
        const char *token;

        Com_ParseSetMark(text, &mark);
        ParseATIFS_DestReg(
            text, &destination, &rgbWriteMask,
            &writesRgb, &writesAlpha);
        if (destination == GL_NONE)
            return qtrue;

        if (MatchShaderToken(
                text, "=",
                "fragment instruction of atiFragmentShader") == qfalse) {
            return qfalse;
        }

        /* Retail 0x004fdde3..0x004fdeb6 clears the modifier after "=",
         * stores the clamp flag in each arm and clears prescaled last. */
        destinationModifier = GL_NONE;
        token = Com_Parse(text);
        if (coduo_crt_stricmp(token, "clamp") == 0) {
            clamped = qtrue;
            if (MatchShaderToken(
                    text, "(",
                    "clamp fragment instruction of "
                    "atiFragmentShader") == qfalse) {
                return qfalse;
            }
            token = Com_Parse(text);
        } else {
            clamped = qfalse;
        }

        prescaled = qfalse;

        if (token[1] == '\0' &&
            (token[0] == '2' ||
             token[0] == '4' ||
             token[0] == '8')) {
            if (token[0] == '2')
                destinationModifier = GL_2X_BIT_ATI;
            else if (token[0] == '4')
                destinationModifier = GL_4X_BIT_ATI;
            else
                destinationModifier = GL_8X_BIT_ATI;

            prescaled = qtrue;
            if (MatchShaderToken(
                    text, "*",
                    "prescaled fragment instruction of "
                    "atiFragmentShader") == qfalse) {
                return qfalse;
            }
            token = Com_Parse(text);
        }

        if (coduo_crt_stricmp(token, "mov") == 0) {
            operation = GL_MOV_ATI;
            argumentCount = 1;
        } else if (coduo_crt_stricmp(token, "add") == 0) {
            operation = GL_ADD_ATI;
            argumentCount = 2;
        } else if (coduo_crt_stricmp(token, "sub") == 0) {
            operation = GL_SUB_ATI;
            argumentCount = 2;
        } else if (coduo_crt_stricmp(token, "mul") == 0) {
            operation = GL_MUL_ATI;
            argumentCount = 2;
        } else if (coduo_crt_stricmp(token, "dot3") == 0) {
            if (writesRgb == qfalse) {
                /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: dot3 cannot write only alpha in "
                    "atiTexShader in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            operation = GL_DOT3_ATI;
            argumentCount = 2;
        } else if (coduo_crt_stricmp(token, "dot4") == 0) {
            if (writesRgb == qfalse) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: dot4 cannot write only alpha in "
                    "atiTexShader in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            operation = GL_DOT4_ATI;
            argumentCount = 2;
        } else if (coduo_crt_stricmp(token, "mad") == 0) {
            operation = GL_MAD_ATI;
            argumentCount = 3;
        } else if (coduo_crt_stricmp(token, "lerp") == 0) {
            operation = GL_LERP_ATI;
            argumentCount = 3;
        } else if (coduo_crt_stricmp(token, "cnd") == 0) {
            operation = GL_CND_ATI;
            argumentCount = 3;
        } else if (coduo_crt_stricmp(token, "cnd0") == 0) {
            operation = GL_CND0_ATI;
            argumentCount = 3;
        } else if (coduo_crt_stricmp(token, "dot2_add") == 0) {
            if (writesRgb == qfalse) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: dot2_add cannot write only alpha in "
                    "atiTexShader in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            operation = GL_DOT2_ADD_ATI;
            argumentCount = 3;
        } else {
            if (clamped == qfalse &&
                prescaled == qfalse &&
                rgbWriteMask == GL_NONE) {
                Com_ParseReturnToMark(text, &mark);
                return qtrue;
            }
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: unknown function '%s' in "
                "atiFragmentShader in shader '%s'\n",
                token, shader.name);
            return qfalse;
        }

        if ((writesRgb != qfalse && pairHasColor != qfalse) ||
            forceNextPair != qfalse) {
            ++pairIndex;
            if (pairIndex >= R_ATIFS_OPERATION_PAIR_COUNT) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: more than %i merged operations in "
                    "atiFragmentShader in shader '%s'\n",
                    R_ATIFS_OPERATION_PAIR_COUNT,
                    shader.name);
                return qfalse;
            }
        }

        if (MatchShaderToken(
                text, "(",
                "fragment instruction of atiFragmentShader") == qfalse) {
            return qfalse;
        }

        /* Retail 0x004fe135..0x004fe146 indexes the pair's instruction by
         * the alpha flag: (2 * pair + writesAlpha) * 0x34. */
        if (ParseATIFS_FunctionArgs(
                text, operationPairs[pairIndex].instructions[writesAlpha].arguments, argumentCount,
                usesPrimaryOrSecondaryColor) == qfalse) {
            return qfalse;
        }

        if (prescaled == qfalse) {
            token = Com_Parse(text);
            if (token[1] == '\0' &&
                (token[0] == '*' || token[0] == '/')) {
                const qboolean multiply = token[0] == '*';
                token = Com_Parse(text);
                if (token[1] != '\0' ||
                    (token[0] != '2' &&
                     token[0] != '4' &&
                     token[0] != '8')) {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "WARNING: bad scale '%s' in "
                        "atiFragmentShader in shader '%s'\n",
                        token, shader.name);
                    return qfalse;
                }

                if (token[0] == '2') {
                    destinationModifier =
                        multiply != qfalse
                            ? GL_2X_BIT_ATI
                            : GL_HALF_BIT_ATI;
                } else if (token[0] == '4') {
                    destinationModifier =
                        multiply != qfalse
                            ? GL_4X_BIT_ATI
                            : GL_QUARTER_BIT_ATI;
                } else {
                    destinationModifier =
                        multiply != qfalse
                            ? GL_8X_BIT_ATI
                            : GL_EIGHTH_BIT_ATI;
                }
            } else {
                Com_UngetToken();
            }
        }

        if (clamped != qfalse) {
            if (MatchShaderToken(
                    text, ")",
                    "clamped fragment instruction of "
                    "atiFragmentShader") == qfalse) {
                return qfalse;
            }
            destinationModifier |= GL_SATURATE_BIT_ATI;
        }

        if (MatchShaderToken(
                text, ";",
                "fragment instruction of atiFragmentShader") == qfalse) {
            return qfalse;
        }

        operationPairs[pairIndex].instructions[writesAlpha].operation = operation;
        operationPairs[pairIndex].instructions[writesAlpha].destination = destination;
        operationPairs[pairIndex].instructions[writesAlpha].destinationModifier = destinationModifier;

        if (writesRgb != qfalse && writesAlpha != qfalse)
            operationPairs[pairIndex].instructions[R_ATIFS_COLOR_INSTRUCTION] = operationPairs[pairIndex].instructions[R_ATIFS_ALPHA_INSTRUCTION];

        if (writesRgb != qfalse) {
            operationPairs[pairIndex].instructions[R_ATIFS_COLOR_INSTRUCTION].destinationMask =
                rgbWriteMask == GL_RGB
                    ? GL_NONE
                    : rgbWriteMask;
        }

        pairHasColor = writesRgb;
        forceNextPair =
            writesAlpha != qfalse || operation == GL_DOT4_ATI;
    }
}

/* Source: CoDUOMP.exe 0x004fe560..0x004fe58f.
 * Name and signature: exact same-module Mac symbol ParseATIFS_Phase. */
qboolean ParseATIFS_Phase(
    char **text, renderer_atifs_phase_t *phase,
    qboolean allowTemporaryRegisterSource,
    qboolean *usesPrimaryOrSecondaryColor)
{
    if (ParseATIFS_TexReads(
            text, phase->textureReads,
            allowTemporaryRegisterSource) == qfalse) {
        return qfalse;
    }

    return ParseATIFS_FragOps(
        text, phase->operationPairs,
        usesPrimaryOrSecondaryColor) != qfalse;
}

/* Source: CoDUOMP.exe 0x004fe590..0x004fe633.
 * Name and signature: exact same-module Mac symbol ATIFS_ColorOp. */
void ATIFS_ColorOp(
    const renderer_atifs_instruction_t *instruction)
{
    const renderer_atifs_argument_t *arguments =
        instruction->arguments;

    switch (instruction->operation) {
    case GL_MOV_ATI:
        qglColorFragmentOp1ATI(
            instruction->operation, instruction->destination,
            instruction->destinationMask,
            instruction->destinationModifier,
            arguments[0].source, arguments[0].componentUsage,
            arguments[0].modifier);
        break;
    case GL_ADD_ATI:
    case GL_MUL_ATI:
    case GL_SUB_ATI:
    case GL_DOT3_ATI:
    case GL_DOT4_ATI:
        qglColorFragmentOp2ATI(
            instruction->operation, instruction->destination,
            instruction->destinationMask,
            instruction->destinationModifier,
            arguments[0].source, arguments[0].componentUsage,
            arguments[0].modifier,
            arguments[1].source, arguments[1].componentUsage,
            arguments[1].modifier);
        break;
    case GL_MAD_ATI:
    case GL_LERP_ATI:
    case GL_CND_ATI:
    case GL_CND0_ATI:
    case GL_DOT2_ADD_ATI:
        qglColorFragmentOp3ATI(
            instruction->operation, instruction->destination,
            instruction->destinationMask,
            instruction->destinationModifier,
            arguments[0].source, arguments[0].componentUsage,
            arguments[0].modifier,
            arguments[1].source, arguments[1].componentUsage,
            arguments[1].modifier,
            arguments[2].source, arguments[2].componentUsage,
            arguments[2].modifier);
        break;
    }
}

/* Source: CoDUOMP.exe 0x004fe650..0x004fe6e7.
 * Name and signature: exact same-module Mac symbol ATIFS_AlphaOp. */
void ATIFS_AlphaOp(
    const renderer_atifs_instruction_t *instruction)
{
    const renderer_atifs_argument_t *arguments =
        instruction->arguments;

    switch (instruction->operation) {
    case GL_MOV_ATI:
        qglAlphaFragmentOp1ATI(
            instruction->operation, instruction->destination,
            instruction->destinationModifier,
            arguments[0].source, arguments[0].componentUsage,
            arguments[0].modifier);
        break;
    case GL_ADD_ATI:
    case GL_MUL_ATI:
    case GL_SUB_ATI:
    case GL_DOT3_ATI:
    case GL_DOT4_ATI:
        qglAlphaFragmentOp2ATI(
            instruction->operation, instruction->destination,
            instruction->destinationModifier,
            arguments[0].source, arguments[0].componentUsage,
            arguments[0].modifier,
            arguments[1].source, arguments[1].componentUsage,
            arguments[1].modifier);
        break;
    case GL_MAD_ATI:
    case GL_LERP_ATI:
    case GL_CND_ATI:
    case GL_CND0_ATI:
    case GL_DOT2_ADD_ATI:
        qglAlphaFragmentOp3ATI(
            instruction->operation, instruction->destination,
            instruction->destinationModifier,
            arguments[0].source, arguments[0].componentUsage,
            arguments[0].modifier,
            arguments[1].source, arguments[1].componentUsage,
            arguments[1].modifier,
            arguments[2].source, arguments[2].componentUsage,
            arguments[2].modifier);
        break;
    }
}

/* Source: CoDUOMP.exe 0x004fe710..0x004fe9aa.
 *
 * Name and signature: exact same-module Mac symbol
 * ParseATIFragmentShader, with the Windows caller proving stage/text/compile
 * parameter roles.
 *
 * Primary and secondary interpolated colors may occur only in the last
 * phase. Their use in phase zero therefore terminates a one-phase program;
 * otherwise the parser requires a second phase before the closing brace. */
qboolean ParseATIFragmentShader(
    shaderStage_t *stage, char **text,
    qboolean compileShader)
{
    renderer_atifs_program_t program;
    qboolean usesPrimaryOrSecondaryColor;
    int32_t phaseCount;
    uint32_t fragmentShader;
    int32_t constantIndex;
    int32_t phaseIndex;
    int32_t registerIndex;
    int32_t pairIndex;
    uint32_t error;

    if (rendererPrerequisites[
            SHADER_REQUIREMENT_FRAGMENT_SHADER_ATI] == 0) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: shader '%s' uses atiFragmentShader without "
            "'requires GL_ATI_fragment_shader'\n",
            shader.name);
        return qfalse;
    }

    if (MatchShaderToken(
            text, "{",
            "start of atiFragmentShader") == qfalse) {
        return qfalse;
    }

    memset(&program, 0, sizeof(program));
    usesPrimaryOrSecondaryColor = qfalse;
    /* Retail 0x004fe772..0x004fe7c3 calls the first phase's two parsers
     * directly; only the second phase goes through ParseATIFS_Phase. */
    if (ParseATIFS_ConstDefs(text, program.constantDefinitions) == qfalse)
        return qfalse;
    if (ParseATIFS_TexReads(text, program.parsed.phases[0].textureReads, qfalse) == qfalse)
        return qfalse;
    if (ParseATIFS_FragOps(text, program.parsed.phases[0].operationPairs, &usesPrimaryOrSecondaryColor) == qfalse)
        return qfalse;

    if (usesPrimaryOrSecondaryColor != qfalse) {
        const char *token = Com_Parse(text);
        if (strcmp(token, "}") != 0) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: missing '}' at end of atiFragmentShader... "
                "might be because 'col0' or 'col1' was referenced in "
                "first phase in shader %s\n",
                shader.name);
            return qfalse;
        }
        phaseCount = 1;
    } else {
        if (ParseATIFS_Phase(text, &program.parsed.phases[1], qtrue, &usesPrimaryOrSecondaryColor) == qfalse)
            return qfalse;
        if (MatchShaderToken(text, "}", "end of atiFragmentShader") == qfalse)
            return qfalse;
        phaseCount = 2;
    }

    if (compileShader == qfalse)
        return qtrue;

    fragmentShader = tr.fragmentShaderCount + 1;
    qglGetError();
    qglBindFragmentShaderATI(fragmentShader);
    qglBeginFragmentShaderATI();

    for (constantIndex = 0; constantIndex < 8; ++constantIndex) {
        if (program.parsed.uploadConstants[constantIndex].defined != qfalse) {
            qglSetFragmentShaderConstantATI(GL_CON_0_ATI + constantIndex,
                                            program.parsed.uploadConstants[constantIndex].value);
        }
    }

    for (phaseIndex = 0; phaseIndex < phaseCount; ++phaseIndex) {
        for (registerIndex = 0; registerIndex < R_ATIFS_TEMP_REGISTER_COUNT; ++registerIndex) {
            if (program.parsed.phases[phaseIndex].textureReads[registerIndex].source == GL_NONE)
                continue;
            if (program.parsed.phases[phaseIndex].textureReads[registerIndex].sampleMap != qfalse) {
                qglSampleMapATI(GL_REG_0_ATI + registerIndex,
                                program.parsed.phases[phaseIndex].textureReads[registerIndex].source,
                                program.parsed.phases[phaseIndex].textureReads[registerIndex].swizzle);
            } else {
                qglPassTexCoordATI(GL_REG_0_ATI + registerIndex,
                                   program.parsed.phases[phaseIndex].textureReads[registerIndex].source,
                                   program.parsed.phases[phaseIndex].textureReads[registerIndex].swizzle);
            }
        }

        for (pairIndex = 0; pairIndex < R_ATIFS_OPERATION_PAIR_COUNT; ++pairIndex) {
            if (program.parsed.phases[phaseIndex].operationPairs[pairIndex].instructions[R_ATIFS_COLOR_INSTRUCTION].operation == GL_NONE &&
                program.parsed.phases[phaseIndex].operationPairs[pairIndex].instructions[R_ATIFS_ALPHA_INSTRUCTION].operation == GL_NONE) {
                break;
            }
            ATIFS_ColorOp(&program.parsed.phases[phaseIndex].operationPairs[pairIndex].instructions[R_ATIFS_COLOR_INSTRUCTION]);
            ATIFS_AlphaOp(&program.parsed.phases[phaseIndex].operationPairs[pairIndex].instructions[R_ATIFS_ALPHA_INSTRUCTION]);
        }
    }

    qglEndFragmentShaderATI();
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    error = qglGetError();
    if (error != GL_NO_ERROR) {
        qglBindFragmentShaderATI(0);
        qglDeleteFragmentShaderATI(fragmentShader);
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: glGetError() returned 0x%04X when compiling "
            "atiFragmentShader in shader %s\n",
            error, shader.name);
        return qfalse;
    }

    stage->fragmentShaderATI = fragmentShader;
    qglBindFragmentShaderATI(0);
    ++tr.fragmentShaderCount;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fe9b0..0x004fea29.
 * Name and signature: exact same-module Mac symbol ParseVertexProgram. */
qboolean ParseVertexProgram(
    shaderStage_t *stage, char **text)
{
    const char *name = Com_ParseOnLine(text);
    stage->vertexProgram = R_FindVertexProgram(name);
    if (stage->vertexProgram == NULL) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: couldn't load vertex program '%s' in shader '%s'\n",
            name, shader.name);
        return qfalse;
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x004fea30..0x005004a5.
 *
 * Name: exact same-module Mac symbol ParseStage.
 *
 * `stageActive` is the accumulated result of the stage's `requires`
 * expressions. The parser still consumes and validates an inactive stage,
 * but ParseShader does not copy it into the live stage bank. The original
 * parser also deliberately builds tcMod's remaining line in a temporary
 * string and reparses that string through ParseTexMod. */
/* Keyword branches fall through to the loop end instead of `continue`:
 * with one loop latch LTCG halves the call frequency at each keyword test, so
 * only the first Q_stricmp tests inline and Com_ParseOnLine,
 * Com_SkipRestOfLine and the later Q_stricmp tests stay calls, as retail. */
/* '}' leaves the loop and the stage is finished after it, matching the retail literal
 * order ("has bundle with no map" after "nextbundle"). */
qboolean ParseStage(
    shaderStage_t *stage, char **text,
    qboolean allowTextureName, renderer_image_track_t imageTrack,
    qboolean *outStageActive)
{
    uint32_t depthMaskBits;
    uint32_t srcBlendBits;
    uint32_t dstBlendBits;
    uint32_t alphaTestBits;
    uint32_t depthFuncBits;
    uint32_t textureShaderBits;
    uint32_t registerCombinerBits;
    uint32_t fragmentShaderBits;
    uint32_t vertexProgramBits;
    uint32_t lightingBits;
    qboolean explicitDepthWrite;
    qboolean stageActive;
    qboolean multiplyImage;
    int32_t bundleIndex;
    vec4_t imageColorScale;

    /* 0x004fea42..0x004feab7: the flags load precedes the zero stores and
     * the OR/store follows them; c2 schedules that order when the active flag
     * is set after srcBlendBits. bundleIndex follows lightingBits (zero-store
     * order) and the bundle-0 defaults follow the locals. */
    depthMaskBits = GLS_DEPTHMASK_TRUE;
    srcBlendBits = 0;
    stage->flags |= SHADER_STAGE_ACTIVE;
    dstBlendBits = 0;
    alphaTestBits = 0;
    depthFuncBits = 0;
    textureShaderBits = 0;
    registerCombinerBits = 0;
    fragmentShaderBits = 0;
    vertexProgramBits = 0;
    lightingBits = 0;
    bundleIndex = 0;
    explicitDepthWrite = qfalse;
    stageActive = qtrue;
    multiplyImage = qfalse;
    imageColorScale[0] = 1.0f;
    imageColorScale[1] = 1.0f;
    imageColorScale[2] = 1.0f;
    imageColorScale[3] = 1.0f;
    stage->bundle[0].texCoordComponentCount = 2;
    stage->bundle[0].textureEnvMode = GL_MODULATE;
    memset(rendererPrerequisites, 0,
           sizeof(rendererPrerequisites));

    for (;;) {
        char *token = Com_Parse(text);

        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: no matching '}' found\n");
            return qfalse;
        }

        if (token[0] == '}')
            break;

        if (registerCombinerBits != 0) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: nvRegCombiners must be the last thing "
                "in a stage\n");
            return qfalse;
        } else if (Q_stricmp(token, "map") == 0) {
            image_t **outImage =
                &stage->bundle[bundleIndex].image[stage->bundle[bundleIndex].numImageAnimations];

            if (ParseImage(
                    text, allowTextureName, stageActive, imageTrack,
                    multiplyImage != qfalse ? imageColorScale : NULL,
                    outImage) == qfalse) {
                return qfalse;
            }

            if (*outImage != NULL) {
                image_t *image = *outImage;
                if ((shader.lightmapIndex >= 0 &&
                     image ==
                         tr.lightmaps[
                             shader.lightmapIndex]) ||
                    image == tr.identityLightImage ||
                    image == tr.dlightImage) {
                    stage->bundle[bundleIndex].isLightmap = 1;
                }

                ++stage->bundle[bundleIndex].numImageAnimations;
                if (stage->bundle[bundleIndex].numImageAnimations > 1 &&
                    stage->bundle[bundleIndex].imageAnimationSpeed == 0.0f) {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "WARNING: multiple 'map' specifications "
                        "without preceding 'animmap' in shader'%s'\n",
                        shader.name);
                    return qfalse;
                }
            }
        } else if (Q_stricmp(token, "animMap") == 0 ||
            Q_stricmp(token, "oneshotanimMap") == 0) {
            const qboolean oneShot =
                Q_stricmp(token, "oneshotanimMap") == 0
                    ? qtrue
                    : qfalse;
            shader.surfaceFlags |=
                SHADER_SURFACE_BASE_TEXCOORDS;
            token = Com_ParseOnLine(text);

            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing parameter for 'animMmap' "
                    "keyword in shader '%s'\n",
                    shader.name);
                return qfalse;
            }

            stage->bundle[bundleIndex].imageAnimationSpeed = (float)coduo_compat_atof(token);
            /* The Windows store is stage+0xca, hence bundle zero even if the
             * keyword appears after `nextbundle`. */
            stage->bundle[0].clampAnimation = (uint8_t)oneShot;
            Com_SkipRestOfLine(text);
        } else if (Q_stricmp(token, "videoMap") == 0) {
            shader.surfaceFlags |=
                SHADER_SURFACE_TIME_DEPENDENT |
                SHADER_SURFACE_BASE_TEXCOORDS;
            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing parameter for 'videoMap' "
                    "keyword in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            if (multiplyImage != qfalse) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: tried to use multiplyImage with "
                    "videoMap in shader '%s'\n",
                    shader.name);
                return qfalse;
            }

            stage->bundle[bundleIndex].videoMapHandle = ri.CIN_PlayCinematic(
                token, 0, 0, 256, 256,
                CIN_LOOP | CIN_SILENT | CIN_SHADER);
            if (stage->bundle[bundleIndex].videoMapHandle != -1) {
                stage->bundle[bundleIndex].isVideoMap = 1;
                stage->bundle[bundleIndex].image[0] =
                    tr.scratchImages[stage->bundle[bundleIndex].videoMapHandle];
            }
        } else if (Q_stricmp(token, "cubeMap") == 0) {
            uint32_t imageFlags =
                IMAGE_FLAG_MIPMAP |
                IMAGE_FLAG_ALLOW_PICMIP |
                IMAGE_FLAG_CLAMP_S |
                IMAGE_FLAG_CLAMP_T;
            image_t *image = NULL;
            char *imageName;

            if ((shader.flags &
                 SHADER_FLAG_USE_PICMIP2) != 0) {
                imageFlags |= IMAGE_FLAG_USE_PICMIP2;
            }
            if ((shader.flags &
                 SHADER_FLAG_NO_MIPMAPS) != 0) {
                imageFlags &= ~IMAGE_FLAG_MIPMAP;
            }
            if ((shader.flags &
                 SHADER_FLAG_NO_PICMIP) != 0) {
                imageFlags &= ~IMAGE_FLAG_ALLOW_PICMIP;
            }

            if (rendererPrerequisites[
                    SHADER_REQUIREMENT_TEXTURE_CUBE_MAP_ARB] == 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: shader '%s' uses cubeMap without "
                    "'requires GL_ARB_texture_cube_map'\n",
                    shader.name);
                return qfalse;
            }

            imageName = Com_ParseOnLine(text);
            if (imageName[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing parameter for 'cubeMap' "
                    "in shader '%s'\n",
                    shader.name);
                return qfalse;
            }

            if (Q_stricmp(imageName, "$texturename") == 0) {
                if (allowTextureName == qfalse) {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "WARNING: $texturename used in shader '%s', "
                        "which is not a shader type file\n",
                        shader.name);
                    return qfalse;
                }
                /* Retail 0x004fed72 compares the separator with "+". */
                imageName = Com_ParseOnLine(text);
                if (Q_stricmp(imageName, "+") == 0)
                    imageName = Com_ParseOnLine(text);
                else
                    imageName = "";
                /* Retail 0x004fedb4..0x004fee67 inlines this generated-
                 * texture call; the plain-name call at 0x004fee99 is not. */
                if (stageActive != qfalse) {
                    image = R_FindImageFile(
                        imageName, GL_TEXTURE_CUBE_MAP_ARB, imageFlags,
                        R_IMAGE_TRACK_GENERATED_TEXTURE,
                        multiplyImage != qfalse
                            ? imageColorScale
                            : NULL,
                        1.0f);
                }
            } else if (stageActive != qfalse) {
                image = R_FindImageFile(
                    imageName, GL_TEXTURE_CUBE_MAP_ARB, imageFlags,
                    imageTrack,
                    multiplyImage != qfalse
                        ? imageColorScale
                        : NULL,
                    1.0f);
            }

            if (stageActive != qfalse) {
                if (image == NULL) {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "WARNING: R_FindImageFile could not find "
                        "'%s' in shader '%s'\n",
                        imageName, shader.name);
                    return qfalse;
                }

                stage->bundle[bundleIndex].image[stage->bundle[bundleIndex].numImageAnimations] =
                    image;
                if (stage->bundle[bundleIndex].numImageAnimations == 0)
                    stage->bundle[bundleIndex].texCoordComponentCount = 3;
                ++stage->bundle[bundleIndex].numImageAnimations;
                if (stage->bundle[bundleIndex].numImageAnimations > 1 &&
                    stage->bundle[bundleIndex].imageAnimationSpeed == 0.0f) {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "WARNING: multiple 'cubemap' specifications "
                        "without preceding 'animmap' in shader'%s'\n",
                        shader.name);
                    return qfalse;
                }
            }
            Com_SkipRestOfLine(text);
        } else if (Q_stricmp(token, "waterMap") == 0) {
            if (stage->bundle[bundleIndex].numImageAnimations != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: multiple 'waterMap' must be only map "
                    "in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            if (ParseWaterMap(stage, text, bundleIndex) == qfalse)
                return qfalse;
            Com_SkipRestOfLine(text);
        } else if (Q_stricmp(token, "nvTexShader") == 0) {
            qboolean parsed;
            Com_SetSpaceDelimited(qfalse);
            parsed = ParseNVTexShader(stage, text, bundleIndex);
            Com_SetSpaceDelimited(qtrue);
            if (parsed == qfalse)
                return qfalse;
            Com_SkipRestOfLine(text);
            textureShaderBits = GLS_TEXTURE_SHADER_NV;
        } else if (Q_stricmp(token, "nvRegCombiners") == 0) {
            qboolean parsed;
            Com_SetSpaceDelimited(qfalse);
            parsed = ParseNVRegCombiners(stage, text);
            Com_SetSpaceDelimited(qtrue);
            if (parsed == qfalse)
                return qfalse;
            Com_SkipRestOfLine(text);
            registerCombinerBits = GLS_REGISTER_COMBINERS_NV;
        } else if (Q_stricmp(token, "atiFragmentShader") == 0) {
            qboolean parsed;
            Com_SetSpaceDelimited(qfalse);
            Com_SetParseNegativeNumbers(qfalse);
            parsed =
                ParseATIFragmentShader(stage, text, stageActive);
            Com_SetSpaceDelimited(qtrue);
            Com_SetParseNegativeNumbers(qtrue);
            if (parsed == qfalse)
                return qfalse;
            Com_SkipRestOfLine(text);
            fragmentShaderBits = GLS_FRAGMENT_SHADER_ATI;
        } else if (Q_stricmp(token, "alphaFunc") == 0) {
            if (bundleIndex != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: 'alphaFunc' not allowed in nextbundle "
                    "in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing parameter for 'alphaFunc' "
                    "keyword in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            alphaTestBits = NameToAFunc(token);
        } else if (Q_stricmp(token, "depthfunc") == 0) {
            if (bundleIndex != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: 'depthFunc' not allowed in nextbundle "
                    "in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing parameter for 'depthfunc' "
                    "keyword in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            if (Q_stricmp(token, "lequal") == 0) {
                depthFuncBits = 0;
            } else if (Q_stricmp(token, "equal") == 0) {
                depthFuncBits = GLS_DEPTHFUNC_EQUAL;
            } else if (Q_stricmp(token, "always") == 0) {
                depthFuncBits = GLS_DEPTHFUNC_GREATER;
            } else {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: unknown depthfunc '%s' in shader '%s'\n",
                    token, shader.name);
            }
        } else if (Q_stricmp(token, "detail") == 0) {
            if (bundleIndex != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: 'detail' not allowed in nextbundle "
                    "in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            stage->flags |= SHADER_STAGE_DETAIL;
        } else if (Q_stricmp(token, "perLight") == 0) {
            if (bundleIndex != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: 'perLight' not allowed in nextbundle "
                    "in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            stage->flags |= SHADER_STAGE_PER_LIGHT;
        } else if (Q_stricmp(token, "fog") == 0) {
            if (bundleIndex != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: 'fog' not allowed in nextbundle "
                    "in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing parm for fog in shader '%s'\n",
                    shader.name);
            } else if (Q_stricmp(token, "on") == 0) {
                stage->flags |= SHADER_STAGE_FOG;
            } else {
                stage->flags &= ~SHADER_STAGE_FOG;
            }
        } else if (Q_stricmp(token, "blendfunc") == 0) {
            uint32_t parsedSrcBlend;
            uint32_t parsedDstBlend;

            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing parm for blendFunc in "
                    "shader '%s'\n",
                    shader.name);
                continue;
            }

            if (Q_stricmp(token, "add") == 0) {
                parsedSrcBlend = GLS_SRCBLEND_ONE;
                parsedDstBlend = GLS_DSTBLEND_ONE;
            } else if (Q_stricmp(token, "filter") == 0) {
                parsedSrcBlend = GLS_SRCBLEND_DST_COLOR;
                parsedDstBlend = GLS_DSTBLEND_ZERO;
            } else if (Q_stricmp(token, "blend") == 0) {
                parsedSrcBlend = GLS_SRCBLEND_SRC_ALPHA;
                parsedDstBlend =
                    GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA;
            } else {
                parsedSrcBlend = NameToSrcBlendMode(token);
                token = Com_ParseOnLine(text);
                if (token[0] == '\0') {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "WARNING: missing parm for localFunc in "
                        "shader '%s'\n",
                        shader.name);
                    continue;
                }
                parsedDstBlend = NameToDstBlendMode(token);
            }

            if (bundleIndex != 0) {
                if (parsedSrcBlend == GLS_SRCBLEND_ONE &&
                    parsedDstBlend == GLS_DSTBLEND_ONE) {
                    if (rendererPrerequisites[
                            SHADER_REQUIREMENT_TEXTURE_ENV_ADD_ARB] ==
                        0) {
                        ri.Printf(
                            R_PRINT_WARNING,
                            "WARNING: shader '%s' uses optional "
                            "GL_ARB_texture_env_add without suitable "
                            "'requires' statement\n",
                            shader.name);
                        return qfalse;
                    }
                    stage->bundle[bundleIndex].textureEnvMode = GL_ADD;
                } else if (
                    (parsedSrcBlend == GLS_SRCBLEND_DST_COLOR &&
                     parsedDstBlend == GLS_DSTBLEND_ZERO) ||
                    (parsedSrcBlend == GLS_SRCBLEND_ZERO &&
                     parsedDstBlend == GLS_DSTBLEND_SRC_COLOR)) {
                    stage->bundle[bundleIndex].textureEnvMode = GL_MODULATE;
                } else if (
                    parsedSrcBlend == GLS_SRCBLEND_SRC_ALPHA &&
                    parsedDstBlend ==
                        GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA) {
                    stage->bundle[bundleIndex].textureEnvMode = GL_DECAL;
                } else {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "WARNING: bad blendFunc for nextbundle %i "
                        "in shader '%s'\n",
                        bundleIndex, shader.name);
                    return qfalse;
                }
            } else {
                /* State blending is owned by the first bundle; later bundle
                 * blend functions select only a fixed-function texenv. */
                srcBlendBits = parsedSrcBlend;
                dstBlendBits = parsedDstBlend;
            }

            if (explicitDepthWrite == qfalse)
                depthMaskBits = 0;
        } else if (Q_stricmp(token, "rgbGen") == 0) {
            qboolean constantLighting;

            if (bundleIndex != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: 'rgbGen' not allowed in nextbundle "
                    "in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing parameters for rgbGen in "
                    "shader '%s'\n",
                    shader.name);
                continue;
            }

            lightingBits = 0;
            if (Q_stricmp(token, "wave") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_TIME_DEPENDENT;
                ParseWaveForm(text, &stage->rgbWave);
                stage->rgbGen = CGEN_WAVEFORM;
                continue;
            }

            /* 0x004ff415..0x004ff5ef: the constLighting test is repeated
             * inside the constant arm, and the three channels are written
             * separately. */
            if (Q_stricmp(token, "const") == 0 ||
                Q_stricmp(token, "constLighting") == 0) {
                vec3_t color;

                constantLighting =
                    Q_stricmp(token, "constLighting") == 0
                        ? qtrue
                        : qfalse;
                (void)ParseVector(text, 3, color);
                if (constantLighting != qfalse) {
                    color[0] *= tr.identityLight;
                    color[1] *= tr.identityLight;
                    color[2] *= tr.identityLight;
                }
                stage->constantColor[0] = (uint8_t)(int32_t)(255.0f * color[0]);
                stage->constantColor[1] = (uint8_t)(int32_t)(255.0f * color[1]);
                stage->constantColor[2] = (uint8_t)(int32_t)(255.0f * color[2]);
                stage->rgbGen = CGEN_CONSTANT;
            } else if (Q_stricmp(token, "identity") == 0) {
                stage->rgbGen = CGEN_IDENTITY;
            } else if (Q_stricmp(token, "identityLighting") == 0) {
                stage->rgbGen = CGEN_IDENTITY_LIGHTING;
            } else if (Q_stricmp(token, "entity") == 0) {
                stage->rgbGen = CGEN_ENTITY;
            } else if (Q_stricmp(token, "oneMinusEntity") == 0) {
                stage->rgbGen = CGEN_ONE_MINUS_ENTITY;
            } else if (Q_stricmp(token, "vertex") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_VERTEX_COLORS;
                stage->rgbGen = CGEN_VERTEX;
                if (stage->alphaGen == AGEN_UNSPECIFIED)
                    stage->alphaGen = AGEN_VERTEX;
            } else if (Q_stricmp(token, "exactVertex") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_VERTEX_COLORS;
                stage->rgbGen = CGEN_EXACT_VERTEX;
                if (stage->alphaGen == AGEN_UNSPECIFIED)
                    stage->alphaGen = AGEN_VERTEX;
            } else if (Q_stricmp(token, "lightingAmbient") == 0) {
                stage->rgbGen = CGEN_LIGHTING_AMBIENT;
                lightingBits = GLS_LIGHTING;
            } else if (Q_stricmp(token, "lightingDiffuse") == 0) {
                stage->rgbGen = CGEN_LIGHTING_DIFFUSE;
                lightingBits = GLS_LIGHTING;
            } else if (Q_stricmp(token, "oneMinusVertex") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_VERTEX_COLORS;
                stage->rgbGen = CGEN_ONE_MINUS_VERTEX;
            } else if (Q_stricmp(token, "lightingPrecalc") == 0) {
                stage->rgbGen = CGEN_LIGHTING_PRECALC;
            } else {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: unknown rgbGen parameter '%s' "
                    "in shader '%s'\n",
                    token, shader.name);
                Com_SkipRestOfLine(text);
            }
        } else if (Q_stricmp(token, "alphaGen") == 0) {
            if (bundleIndex != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: 'alphaGen' not allowed in nextbundle "
                    "in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing parameters for alphaGen in "
                    "shader '%s'\n",
                    shader.name);
                continue;
            }

            if (Q_stricmp(token, "wave") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_TIME_DEPENDENT;
                ParseWaveForm(text, &stage->alphaWave);
                stage->alphaGen = AGEN_WAVEFORM;
            } else if (Q_stricmp(token, "const") == 0) {
                stage->constantColor[3] =
                    (uint8_t)(int32_t)(
                        255.0 * coduo_compat_atof(Com_ParseOnLine(text)));
                stage->alphaGen = AGEN_CONSTANT;
            } else if (Q_stricmp(token, "constLighting") == 0) {
                stage->constantColor[3] =
                    (uint8_t)(int32_t)(
                        255.0 * tr.identityLight *
                        coduo_compat_atof(Com_ParseOnLine(text)));
                stage->alphaGen = AGEN_CONSTANT;
            } else if (Q_stricmp(token, "identity") == 0) {
                stage->alphaGen = AGEN_UNSPECIFIED;
            } else if (Q_stricmp(token, "entity") == 0) {
                stage->alphaGen = AGEN_ENTITY;
            } else if (Q_stricmp(token, "oneMinusEntity") == 0) {
                stage->alphaGen = AGEN_ONE_MINUS_ENTITY;
            } else if (Q_stricmp(token, "vertex") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_VERTEX_COLORS;
                stage->alphaGen = AGEN_VERTEX;
            } else if (Q_stricmp(token, "lightingSpecular") == 0) {
                stage->alphaGen = AGEN_LIGHTING_SPECULAR;
            } else if (Q_stricmp(token, "oneMinusVertex") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_VERTEX_COLORS;
                stage->alphaGen = AGEN_ONE_MINUS_VERTEX;
            } else if (Q_stricmp(token, "portal") == 0) {
                stage->alphaGen = AGEN_PORTAL;
                token = Com_ParseOnLine(text);
                if (token[0] == '\0') {
                    shader.portalRange = 256.0f;
                    ri.Printf(
                        R_PRINT_WARNING,
                        "WARNING: missing range parameter for "
                        "alphaGen portal in shader '%s', "
                        "defaulting to 256\n",
                        shader.name);
                } else {
                    shader.portalRange =
                        (float)coduo_compat_atof(token);
                }
            } else if (Q_stricmp(token, "dot") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS;
                stage->alphaGen = AGEN_DOT;
            } else if (Q_stricmp(token, "oneMinusDot") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS;
                stage->alphaGen = AGEN_ONE_MINUS_DOT;
            } else if (Q_stricmp(token, "onePlusDot") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS;
                stage->alphaGen = AGEN_ONE_PLUS_DOT;
            } else if (Q_stricmp(token, "negativeDot") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS;
                stage->alphaGen = AGEN_NEGATIVE_DOT;
            } else {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: unknown alphaGen parameter '%s' "
                    "in shader '%s'\n",
                    token, shader.name);
            }
        } else if (Q_stricmp(token, "texgen") == 0 ||
            Q_stricmp(token, "tcGen") == 0) {
            if (stageActive == qfalse) {
                Com_SkipRestOfLine(text);
                continue;
            }
            if (stage->bundle[bundleIndex].image[0] == NULL) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: texgen before image in shader '%s'\n",
                    shader.name);
                return qfalse;
            }

            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing texgen parm in shader '%s'\n",
                    shader.name);
                continue;
            }

            if (Q_stricmp(token, "normal") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS;
                stage->bundle[bundleIndex].tcGen = TCGEN_NORMAL;
                stage->bundle[bundleIndex].texCoordComponentCount = 3;
            } else if (Q_stricmp(token, "tangent") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_TANGENT;
                stage->bundle[bundleIndex].tcGen = TCGEN_TANGENT;
                stage->bundle[bundleIndex].texCoordComponentCount = 3;
            } else if (Q_stricmp(token, "binormal") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_BITANGENT;
                stage->bundle[bundleIndex].tcGen = TCGEN_BITANGENT;
                stage->bundle[bundleIndex].texCoordComponentCount = 3;
            } else if (Q_stricmp(token, "tbn_x") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS |
                    SHADER_SURFACE_TANGENT_SPACE_INPUT_MASK;
                stage->bundle[bundleIndex].tcGen = TCGEN_TBN_S;
                stage->bundle[bundleIndex].texCoordComponentCount = 3;
            } else if (Q_stricmp(token, "tbn_y") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS |
                    SHADER_SURFACE_TANGENT_SPACE_INPUT_MASK;
                stage->bundle[bundleIndex].tcGen = TCGEN_TBN_T;
                stage->bundle[bundleIndex].texCoordComponentCount = 3;
            } else if (Q_stricmp(token, "tbn_z") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS |
                    SHADER_SURFACE_TANGENT_SPACE_INPUT_MASK;
                stage->bundle[bundleIndex].tcGen = TCGEN_TBN_R;
                stage->bundle[bundleIndex].texCoordComponentCount = 3;
            } else if (Q_stricmp(token, "eyeToVertex") == 0) {
                stage->bundle[bundleIndex].tcGen =
                    TCGEN_CUBEMAP_EYE_TO_VERTEX;
                stage->bundle[bundleIndex].texCoordComponentCount = 3;
            } else if (Q_stricmp(token, "vertexToEye") == 0) {
                stage->bundle[bundleIndex].tcGen =
                    TCGEN_CUBEMAP_VERTEX_TO_EYE;
                stage->bundle[bundleIndex].texCoordComponentCount = 3;
            } else if (Q_stricmp(token, "reflection") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS;
                stage->bundle[bundleIndex].tcGen =
                    TCGEN_CUBEMAP_REFLECTION;
                stage->bundle[bundleIndex].texCoordComponentCount = 3;
            } else if (Q_stricmp(token, "lightvector") == 0) {
                stage->bundle[bundleIndex].tcGen =
                    TCGEN_CUBEMAP_LIGHT_VECTOR;
                stage->bundle[bundleIndex].texCoordComponentCount = 3;
            } else if (Q_stricmp(token, "lighthalfangle") == 0) {
                stage->bundle[bundleIndex].tcGen =
                    TCGEN_CUBEMAP_LIGHT_HALF_ANGLE;
                stage->bundle[bundleIndex].texCoordComponentCount = 3;
            } else if (Q_stricmp(token, "sunhalfangle") == 0) {
                stage->bundle[bundleIndex].tcGen =
                    TCGEN_CUBEMAP_SUN_HALF_ANGLE;
                stage->bundle[bundleIndex].texCoordComponentCount = 3;
            } else if (
                Q_stricmp(
                    token,
                    "nv_dot_product_reflect_cube_map_eye_from_qs_1of3") ==
                0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS |
                    SHADER_SURFACE_TANGENT_SPACE_INPUT_MASK;
                stage->bundle[bundleIndex].tcGen =
                    TCGEN_CUBEMAP_DOT3_REFLECT_S;
                stage->bundle[bundleIndex].texCoordComponentCount = 4;
            } else if (
                Q_stricmp(
                    token,
                    "nv_dot_product_reflect_cube_map_eye_from_qs_2of3") ==
                0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS |
                    SHADER_SURFACE_TANGENT_SPACE_INPUT_MASK;
                stage->bundle[bundleIndex].tcGen =
                    TCGEN_CUBEMAP_DOT3_REFLECT_T;
                stage->bundle[bundleIndex].texCoordComponentCount = 4;
            } else if (
                Q_stricmp(
                    token,
                    "nv_dot_product_reflect_cube_map_eye_from_qs_3of3") ==
                0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS |
                    SHADER_SURFACE_TANGENT_SPACE_INPUT_MASK;
                stage->bundle[bundleIndex].tcGen =
                    TCGEN_CUBEMAP_DOT3_REFLECT_R;
                stage->bundle[bundleIndex].texCoordComponentCount = 4;
            } else if (Q_stricmp(token, "environment") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_REQUIRES_VERTEX_BASIS;
                stage->bundle[bundleIndex].tcGen =
                    TCGEN_ENVIRONMENT_MAPPED;
            } else if (Q_stricmp(token, "lightmap") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_LIGHTMAP_TEXCOORDS;
                stage->bundle[bundleIndex].tcGen = TCGEN_LIGHTMAP;
            } else if (Q_stricmp(token, "texture") == 0 ||
                       Q_stricmp(token, "base") == 0) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_BASE_TEXCOORDS;
                stage->bundle[bundleIndex].tcGen = TCGEN_TEXTURE;
            } else if (Q_stricmp(token, "vector") == 0) {
                (void)ParseVector(
                    text, 3, stage->bundle[bundleIndex].tcGenVectors[0]);
                (void)ParseVector(
                    text, 3, stage->bundle[bundleIndex].tcGenVectors[1]);
                stage->bundle[bundleIndex].tcGen = TCGEN_VECTOR;
            } else {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: unknown or invalid texgen parm '%s' "
                    "in shader '%s'\n",
                    token, shader.name);
            }
        } else if (Q_stricmp(token, "tcMod") == 0) {
            char buffer[R_STAGE_TEXMOD_TEXT_SIZE] = "";

            /* Retail 0x004ff9a0..0x004ff9ec appends with inline strcat
             * and no length bound. */
            while (1) {
                token = Com_ParseOnLine(text);
                if (token[0] == 0)
                    break;
                strcat(buffer, token);
                strcat(buffer, " ");
            }

            if (stageActive != qfalse)
                ParseTexMod(buffer, stage, bundleIndex);
        } else if (Q_stricmp(token, "depthwrite") == 0) {
            if (bundleIndex != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: 'depthwrite' not allowed in "
                    "nextbundle in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            depthMaskBits = GLS_DEPTHMASK_TRUE;
            explicitDepthWrite = qtrue;
        } else if (Q_stricmp(token, "nextbundle") == 0) {
            if (stageActive != qfalse &&
                stage->bundle[bundleIndex].image[0] == NULL) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: shader '%s' has bundle with no map\n",
                    shader.name);
                return qfalse;
            }

            ++bundleIndex;
            if (bundleIndex >= 2) {
                int32_t unit;

                /* 0x004ffa7d..0x004ffa94: the scan starts at the new bundle
                 * index; requirement slot unit - 2 asks for unit + 1 units. */
                for (unit = bundleIndex; ; ++unit) {
                    if (unit >= R_MAX_TEXTURE_UNITS) {
                        ri.Printf(
                            R_PRINT_WARNING,
                            "WARNING: shader '%s' has %i or more "
                            "bundles without suitable 'requires "
                            "GL_MAX_TEXTURE_UNITS_ARB\n",
                            shader.name,
                            bundleIndex + 1);
                        return qfalse;
                    }
                    if (rendererPrerequisites[unit - 2] != 0)
                        break;
                }
            }

            stage->bundle[bundleIndex].texCoordComponentCount = 2;
            stage->bundle[bundleIndex].textureEnvMode = GL_MODULATE;
            imageColorScale[0] = 1.0f;
            imageColorScale[1] = 1.0f;
            imageColorScale[2] = 1.0f;
            imageColorScale[3] = 1.0f;
            multiplyImage = qfalse;
        } else if (Q_stricmp(token, "requires") == 0) {
            if (bundleIndex != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: 'requires' not allowed in nextbundle "
                    "in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            if (stage->bundle[bundleIndex].image[0] != NULL) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: 'requires' should be before textures "
                    "are specified in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            stageActive &=
                ParseStageRequirements(text, qfalse);
        } else if (Q_stricmp(token, "texEnvCombine") == 0) {
            qboolean parsed;
            if (rendererPrerequisites[
                    SHADER_REQUIREMENT_TEXTURE_ENV_COMBINE_ARB] ==
                0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: shader '%s' uses texEnvCombine "
                    "without 'requires GL_ARB_texture_env_combine'\n",
                    shader.name);
                return qfalse;
            }
            Com_SetSpaceDelimited(qfalse);
            parsed = ParseTextureEnvCombine(&stage->bundle[bundleIndex], text);
            Com_SetSpaceDelimited(qtrue);
            if (parsed == qfalse)
                return qfalse;
        } else if (Q_stricmp(token, "vertexProgram") == 0) {
            if (bundleIndex != 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: 'vertexProgram' not allowed in "
                    "nextbundle in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            if (rendererPrerequisites[
                    SHADER_REQUIREMENT_VERTEX_PROGRAM_ARB] == 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: shader '%s' uses vertexProgram "
                    "without 'requires GL_ARB_vertex_program'\n",
                    shader.name);
                return qfalse;
            }
            vertexProgramBits = GLS_VERTEX_PROGRAM_ARB;
            if (ParseVertexProgram(stage, text) == qfalse)
                return qfalse;
            shader.surfaceFlags |=
                SHADER_SURFACE_REQUIRES_VERTEX_BASIS |
                SHADER_SURFACE_REQUIRES_NORMAL_ARRAY;
            stage->flags |= SHADER_STAGE_NORMAL_ARRAY;
        } else if (Q_stricmp(token, "multiplyImage") == 0) {
            int32_t argumentCount;

            if (stage->bundle[bundleIndex].image[0] != NULL) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: shader '%s' uses 'multiplyImage' "
                    "after the images are defined\n",
                    shader.name);
                return qfalse;
            }

            /* Retail clears the count after the image check (0x004ffc16, in
             * the block after the jne), not at the declaration. */
            argumentCount = 0;
            while (argumentCount < 4) {
                token = Com_ParseOnLine(text);
                if (token[0] == '\0')
                    break;

                /* _stricmp at 0x0057e52f (call 0x004ffc2c). */
                if (coduo_crt_stricmp(token, "identityLighting") == 0) {
                    imageColorScale[argumentCount] =
                        tr.identityLight;
                } else if (
                    /* Retail 0x004ffc40..0x004ffc50 open-codes a signed
                     * '0'..'9' range test, not a CRT isdigit call. */
                    (token[0] < '0' || token[0] > '9') &&
                    token[0] != '.' && token[0] != '+') {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "WARNING: argument '%s' to multiplyImage "
                        "in shader '%s' should be "
                        "'identityLighting' or a number >= 0\n",
                        token, shader.name);
                    return qfalse;
                } else {
                    imageColorScale[argumentCount] =
                        (float)coduo_compat_atof(token);
                }
                ++argumentCount;
            }

            if (argumentCount == 0) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing arguments to 'multiplyImage' "
                    "in shader '%s'\n",
                    shader.name);
                return qfalse;
            }
            if (argumentCount == 2) {
                imageColorScale[3] = imageColorScale[2];
            } else if (argumentCount != 4) {
                imageColorScale[3] = 1.0f;
            }
            if (argumentCount < 3) {
                imageColorScale[1] = imageColorScale[0];
                imageColorScale[2] = imageColorScale[0];
            }
            multiplyImage = qtrue;
        } else {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: unknown parameter '%s' in shader '%s'\n",
                      token, shader.name);
            return qfalse;
        }
    }

    if (stageActive != qfalse &&
        stage->bundle[bundleIndex].image[0] == NULL) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: shader '%s' has bundle with no map\n",
            shader.name);
        return qfalse;
    }

    if (textureShaderBits != 0) {
        int32_t textureUnit;

        for (textureUnit = 0;
             textureUnit < glConfig.maxActiveTextures;
             ++textureUnit) {
            textureBundle_t *textureBundle =
                &stage->bundle[textureUnit];
            if (textureBundle->textureShader != NULL)
                continue;

            textureBundle->textureShader =
                ri.Hunk_Alloc(
                    sizeof(*textureBundle->textureShader));
            if (textureBundle->image[0] == NULL) {
                textureBundle->textureShader->operation = 0;
            } else {
                textureBundle->textureShader->operation =
                    textureBundle->image[0]->target;
            }
        }
    }

    if (stage->rgbGen == CGEN_BAD) {
        if (srcBlendBits == 0 ||
            srcBlendBits == GLS_SRCBLEND_ONE ||
            srcBlendBits == GLS_SRCBLEND_SRC_ALPHA) {
            stage->rgbGen = CGEN_IDENTITY_LIGHTING;
        } else {
            stage->rgbGen = CGEN_IDENTITY;
        }
    }

    /* The source spellings `blendFunc GL_ONE GL_ZERO` collapse to
     * the renderer's no-blend representation and restore the depth
     * write that an ordinary blendFunc would have removed. */
    if (srcBlendBits == GLS_SRCBLEND_ONE &&
        dstBlendBits == GLS_DSTBLEND_ZERO) {
        srcBlendBits = 0;
        dstBlendBits = 0;
        depthMaskBits = GLS_DEPTHMASK_TRUE;
    }

    if (stage->alphaGen == AGEN_UNSPECIFIED &&
        (stage->rgbGen == CGEN_IDENTITY ||
         stage->rgbGen == CGEN_LIGHTING_AMBIENT ||
         stage->rgbGen == CGEN_LIGHTING_DIFFUSE)) {
        stage->alphaGen = AGEN_IDENTITY;
    }

    stage->stateBits =
        depthMaskBits | srcBlendBits | dstBlendBits |
        alphaTestBits | depthFuncBits | lightingBits |
        textureShaderBits | registerCombinerBits |
        fragmentShaderBits | vertexProgramBits;
    *outStageActive = stageActive;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x005004b0..0x00500ab2.
 *
 * Name and signature: exact same-module Mac symbol ParseDeform.
 *
 * Failed parameter parses deliberately retain any requirement flags and
 * partially written fields established before the failure. ParseWaveForm also
 * reports its own missing parameter without returning a status, after which
 * this function still installs the deformation, matching the original path. */
void ParseDeform(char **text)
{
    const char *token = Com_ParseOnLine(text);
    deformStage_t *deform;

    if (token[0] == '\0') {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: missing deform parm in shader '%s'\n",
                  shader.name);
        return;
    }

    if (shader.numDeforms == R_MAX_SHADER_DEFORMS) {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: MAX_SHADER_DEFORMS in '%s'\n",
                  shader.name);
        return;
    }

    deform =
        &shader.deforms[shader.numDeforms];

    if (Q_stricmpn(token, "projectionShadow",
                   R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        deform->deformation = DEFORM_PROJECTION_SHADOW;
    } else if (Q_stricmpn(token, "autosprite",
                          R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        deform->deformation = DEFORM_AUTOSPRITE;
    } else if (Q_stricmpn(token, "autosprite2",
                          R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        deform->deformation = DEFORM_AUTOSPRITE2;
    } else if (Q_stricmpn(token, "text", 4) == 0) {
        int32_t textIndex =
            (int32_t)(int8_t)(uint8_t)token[4] - '0';
        if (textIndex < 0 || textIndex > 7)
            textIndex = 0;
        deform->deformation =
            (shader_deform_type_t)(DEFORM_TEXT0 + textIndex);
    } else if (Q_stricmp(token, "bulge") == 0) {
        shader.surfaceFlags |=
            SHADER_SURFACE_TIME_DEPENDENT |
            SHADER_SURFACE_REQUIRES_VERTEX_BASIS |
            SHADER_SURFACE_BASE_TEXCOORDS;

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing deformVertexes bulge parm in shader '%s'\n",
                      shader.name);
            return;
        }
        deform->bulgeWidth = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing deformVertexes bulge parm in shader '%s'\n",
                      shader.name);
            return;
        }
        deform->bulgeHeight = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing deformVertexes bulge parm in shader '%s'\n",
                      shader.name);
            return;
        }
        deform->bulgeSpeed = (float)coduo_compat_atof(token);

        shader.boundsExpansion +=
            fabsf(deform->bulgeHeight);
        deform->deformation = DEFORM_BULGE;
    } else if (Q_stricmp(token, "wave") == 0) {
        shader.surfaceFlags |=
            SHADER_SURFACE_TIME_DEPENDENT |
            SHADER_SURFACE_REQUIRES_VERTEX_BASIS;

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing deformVertexes parm in shader '%s'\n",
                      shader.name);
            return;
        }
        if (coduo_compat_atof(token) != 0.0) {
            /* Retail 0x00500734 divides by a float 1.0f (FDIVR DWORD). */
            deform->deformationSpread = 1.0f / (float)coduo_compat_atof(token);
        } else {
            deform->deformationSpread = 100.0f;
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: illegal div value of 0 in deformVertexes command "
                "for shader '%s'\n",
                shader.name);
        }

        ParseWaveForm(text, &deform->deformationWave);
        shader.boundsExpansion +=
            MaxWaveFormDeformation(&deform->deformationWave);
        deform->deformation = DEFORM_WAVE;
    } else if (Q_stricmp(token, "flap") == 0) {
        shader.surfaceFlags |=
            SHADER_SURFACE_TIME_DEPENDENT |
            SHADER_SURFACE_REQUIRES_VERTEX_BASIS |
            SHADER_SURFACE_BASE_TEXCOORDS;

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing flap axis in shader '%s'\n",
                      shader.name);
            return;
        }

        if (Q_stricmp(token, "s") == 0 ||
            Q_stricmp(token, "x") == 0) {
            deform->deformation = DEFORM_FLAP_S;
        } else if (Q_stricmp(token, "t") == 0 ||
                   Q_stricmp(token, "y") == 0) {
            deform->deformation = DEFORM_FLAP_T;
        } else {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: flap axis must be one of (s, t, x, y) "
                "in shader '%s'\n",
                shader.name);
            return;
        }

        /* Retail 0x00500846 converts the spread token without an empty
         * check (the wave branch checks it). */
        token = Com_ParseOnLine(text);
        if (coduo_compat_atof(token) != 0.0) {
            /* Retail 0x00500734 divides by a float 1.0f (FDIVR DWORD). */
            deform->deformationSpread = 1.0f / (float)coduo_compat_atof(token);
        } else {
            deform->deformationSpread = 100.0f;
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: illegal div value of 0 in deformVertexes command "
                "for shader '%s'\n",
                shader.name);
        }

        ParseWaveForm(text, &deform->deformationWave);
        shader.boundsExpansion +=
            MaxWaveFormDeformation(&deform->deformationWave);
    } else if (Q_stricmp(token, "normal") == 0) {
        shader.surfaceFlags |=
            SHADER_SURFACE_TIME_DEPENDENT |
            SHADER_SURFACE_REQUIRES_VERTEX_BASIS;

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing deformVertexes parm in shader '%s'\n",
                      shader.name);
            return;
        }
        deform->deformationWave.amplitude = (float)coduo_compat_atof(token);

        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing deformVertexes parm in shader '%s'\n",
                      shader.name);
            return;
        }
        deform->deformationWave.frequency = (float)coduo_compat_atof(token);
        deform->deformation = DEFORM_NORMALS;
    } else if (Q_stricmp(token, "syncnormal") == 0) {
        shader.surfaceFlags |=
            SHADER_SURFACE_TIME_DEPENDENT |
            SHADER_SURFACE_REQUIRES_VERTEX_BASIS;

        /* Retail 0x0050095d reads the previous deform through deform - 1. */
        if (shader.numDeforms == 0 ||
            deform[-1].deformation != DEFORM_WAVE) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: deformVertexes syncNormal must follow "
                "deformVertexes wave in shader '%s'\n",
                shader.name);
            return;
        }

        *deform = deform[-1];
        token = Com_ParseOnLine(text);
        if (token[0] == '\0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: missing scale to syncNormal in shader '%s'\n",
                      shader.name);
            return;
        }
        deform->deformationWave.amplitude *= (float)coduo_compat_atof(token);
        deform->deformation = DEFORM_SYNC_NORMALS;
    } else if (Q_stricmp(token, "move") == 0) {
        int32_t component;
        float moveX;
        float moveY;
        float moveZ;
        float maximumDeformation;
        float moveLength;

        shader.surfaceFlags |=
            SHADER_SURFACE_TIME_DEPENDENT;

        for (component = 0; component < 3; ++component) {
            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(R_PRINT_WARNING,
                          "WARNING: missing deformVertexes parm in shader '%s'\n",
                          shader.name);
                return;
            }
            deform->moveVector[component] = (float)coduo_compat_atof(token);
        }

        /* Retail 0x00500a2e..0x00500a68 copies the vector before the
         * MaxWaveFormDeformation call and stores the length as a float while
         * the product uses the unrounded square root. */
        ParseWaveForm(text, &deform->deformationWave);
        /* MSVC orders the sum by these copies: z, y, x gives retail's
         * (x*x + y*y) + z*z at 0x00500a4a. */
        moveZ = deform->moveVector[2];
        moveY = deform->moveVector[1];
        moveX = deform->moveVector[0];
        maximumDeformation =
            MaxWaveFormDeformation(&deform->deformationWave);
        moveLength = sqrt(moveX * moveX + moveY * moveY + moveZ * moveZ);
        shader.boundsExpansion += maximumDeformation * moveLength;
        deform->deformation = DEFORM_MOVE;
    } else {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: unknown deformVertexes subtype '%s' found "
            "in shader '%s'\n",
            token, shader.name);
        return;
    }

    ++shader.numDeforms;
}

/* Original pointer table at 0x005ce9e4. Its order is the image-slot order in
 * shader_t; backend sky drawing applies its separate face-order permutation. */
const char *rendererSkyImageSuffixes[R_SKYBOX_FACE_COUNT] = {
    "rt", "bk", "lf", "ft", "up", "dn"
};

/* Source: CoDUOMP.exe 0x00500ac0..0x00500d16.
 *
 * Name and signature: same-module Mac symbol ParseSkyParms, with the second
 * argument proved by its direct pass-through to R_FindImageFile.
 *
 * A missing token aborts without installing SHADER_FLAG_SKY, even when the
 * outer images and cloud height were already written. Missing cube faces use
 * the renderer's default image exactly as the original does. */
/* Quake III per-parameter warnings (merged by the compiler) put the warning literal before
 * "%s_%s.tga", as in retail 0x005b22b8..0x005b22c4. */
void ParseSkyParms(char **text, renderer_image_track_t imageTrack)
{
    const uint32_t imageFlags =
        IMAGE_FLAG_MIPMAP |
        IMAGE_FLAG_ALLOW_PICMIP |
        IMAGE_FLAG_CLAMP_S |
        IMAGE_FLAG_CLAMP_T;
    char imageName[MAX_QPATH];
    const char *token = Com_ParseOnLine(text);

    if (token[0] == '\0') {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: 'skyParms' missing parameter in shader '%s'\n",
                  shader.name);
        return;
    }

    if (strcmp(token, "-") != 0) {
        int32_t side;

        for (side = 0; side < R_SKYBOX_FACE_COUNT; ++side) {
            Com_sprintf(
                imageName, sizeof(imageName), "%s_%s.tga",
                token, rendererSkyImageSuffixes[side]);
            shader.skyOuterBox[side] =
                R_FindImageFile(
                    imageName, GL_TEXTURE_2D, imageFlags, imageTrack,
                    NULL, 1.0f);
            if (shader.skyOuterBox[side] == NULL)
                shader.skyOuterBox[side] =
                    tr.defaultImage;
        }
    }

    token = Com_ParseOnLine(text);
    if (token[0] == '\0') {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: 'skyParms' missing parameter in shader '%s'\n",
                  shader.name);
        return;
    }

    shader.skyCloudHeight = (float)coduo_compat_atof(token);
    if (shader.skyCloudHeight == 0.0f)
        shader.skyCloudHeight = 512.0f;
    R_InitSkyTexCoords(shader.skyCloudHeight);

    token = Com_ParseOnLine(text);
    if (token[0] == '\0') {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: 'skyParms' missing parameter in shader '%s'\n",
                  shader.name);
        return;
    }

    if (strcmp(token, "-") != 0) {
        int32_t side;

        for (side = 0; side < R_SKYBOX_FACE_COUNT; ++side) {
            Com_sprintf(
                imageName, sizeof(imageName), "%s_%s.tga",
                token, rendererSkyImageSuffixes[side]);
            shader.skyInnerBox[side] =
                R_FindImageFile(
                    imageName, GL_TEXTURE_2D, imageFlags, imageTrack,
                    NULL, 1.0f);
            if (shader.skyInnerBox[side] == NULL)
                shader.skyInnerBox[side] =
                    tr.defaultImage;
        }
    }

    shader.flags |= SHADER_FLAG_SKY;
}

/* Source: CoDUOMP.exe 0x00500d20..0x00501051.
 *
 * Name and signature: exact same-module Mac symbol ParseSort.
 *
 * Numeric zero is accepted only when its token begins with '0'. This preserves
 * the original rejection of ordinary nonnumeric tokens after atof returns
 * zero, while retaining spellings such as "0.0". */
qboolean ParseSort(char **text)
{
    const char *token = Com_ParseOnLine(text);

    if (token[0] == '\0') {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: missing sort parameter in shader '%s'\n",
                  shader.name);
        return qfalse;
    }

    if (Q_stricmpn(token, "portal",
                   R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        shader.sort = SHADER_SORT_PORTAL;
    } else if (Q_stricmpn(token, "sky",
                          R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        shader.sort = SHADER_SORT_SKY;
    } else if (Q_stricmpn(token, "ocean",
                          R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        shader.sort = SHADER_SORT_OCEAN;
    } else if (Q_stricmpn(token, "boathull",
                          R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
        shader.sort = SHADER_SORT_BOAT_HULL;
    } else if (Q_stricmp(token, "opaque") == 0) {
        shader.sort = SHADER_SORT_OPAQUE;
    } else if (Q_stricmp(token, "decal") == 0) {
        shader.sort = SHADER_SORT_DECAL;
    } else if (Q_stricmp(token, "seeThrough") == 0) {
        shader.sort = SHADER_SORT_SEE_THROUGH;
    } else if (Q_stricmp(token, "banner") == 0) {
        shader.sort = SHADER_SORT_BANNER;
    } else if (Q_stricmp(token, "underwater") == 0) {
        shader.sort = SHADER_SORT_UNDERWATER;
    } else if (Q_stricmp(token, "water") == 0) {
        shader.sort = SHADER_SORT_WATER;
    } else if (Q_stricmp(token, "corona") == 0) {
        shader.sort = SHADER_SORT_CORONA;
    } else if (Q_stricmp(token, "innerBlend") == 0) {
        shader.sort = SHADER_SORT_INNER_BLEND;
    } else if (Q_stricmp(token, "outerBlend") == 0) {
        shader.sort = SHADER_SORT_OUTER_BLEND;
    } else if (Q_stricmp(token, "blend") == 0) {
        shader.sort = SHADER_SORT_BLEND;
    } else if (Q_stricmp(token, "blend2") == 0) {
        shader.sort = SHADER_SORT_BLEND_2;
    } else if (Q_stricmp(token, "blend3") == 0) {
        shader.sort = SHADER_SORT_BLEND_3;
    } else if (Q_stricmp(token, "blend4") == 0) {
        shader.sort = SHADER_SORT_BLEND_4;
    } else if (Q_stricmp(token, "additive") == 0) {
        shader.sort = SHADER_SORT_ADDITIVE;
    } else if (Q_stricmp(token, "nearest") == 0) {
        shader.sort = SHADER_SORT_NEAREST;
    } else {
        shader.sort = (float)coduo_compat_atof(token);
        if (shader.sort == 0.0f &&
            token[0] != '0') {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: bad shader sort '%s'\n", token);
            return qfalse;
        }
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x00501060..0x005010fa.
 *
 * Name and signature: exact same-module Mac symbol ParseSurfaceParm.
 *
 * The original loop begins at the material surface-type rows and continues
 * through every general surface parm to the shared null sentinel. Only the
 * row's surfaceFlags word is applied here. RE_PickShader separately consumes
 * contents; no CoDUOMP.exe consumer reads clearSolid. Unknown names are
 * deliberately ignored. */
void ParseSurfaceParm(char **text)
{
    const char *token = Com_ParseOnLine(text);
    int32_t i;

    /* Quake III indexed loop; Q_stricmp's null checks are inlined. */
    for (i = 0; surfaceParms[i].name != NULL; i++) {
        if (Q_stricmp(token, surfaceParms[i].name) == 0) {
            shader.surfaceParmFlags |=
                surfaceParms[i].surfaceFlags;
            return;
        }
    }
}

/* Source: CoDUOMP.exe 0x00501100..0x00501895.
 *
 * Name and signature: exact same-module Mac symbol ParseShader.
 *
 * Inactive `requires` stages are parsed completely but discarded. ParseStage
 * may set shader-wide flags while doing so, so the original restores the
 * incoming flag word for an inactive stage while preserving its other parser
 * side effects. Active stages retain a private eight-bundle texmod bank. */
/* Same single-latch keyword chain as ParseStage (see there); `qer` and
 * `radialNormals` are separate branches with their own Com_SkipRestOfLine
 * calls (0x005012c3, 0x005012e4). */
qboolean ParseShader(char **text, qboolean allowTextureName,
                     renderer_image_track_t imageTrack)
{
    /* Exact source constant at 0x005b9c90 (0x3c8efa35): degrees to radians. */
    const float degreesToRadians = 0.017453292384743690f;
    int32_t activeStageCount = 0;
    const char *token = Com_Parse(text);

    if (token[0] != '{') {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: expecting '{', found '%s' instead in shader '%s'\n",
            token, shader.name);
        return qfalse;
    }

    for (;;) {
        token = Com_Parse(text);
        if (token[0] == '\0') {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: no concluding '}' in shader %s\n",
                shader.name);
            return qfalse;
        }

        if (token[0] == '}') {
            break;
        } else if (token[0] == '{') {
            shaderStage_t temporaryStage;
            texModInfo_t temporaryTexMods
                [R_MAX_TEXTURE_UNITS][R_MAX_TEXTURE_MODIFIERS];
            qboolean stageActive;
            const uint32_t incomingShaderFlags =
                shader.flags;
            int32_t bundleIndex;

            memset(&temporaryStage, 0, sizeof(temporaryStage));
            for (bundleIndex = 0;
                 bundleIndex < R_MAX_TEXTURE_UNITS; ++bundleIndex) {
                temporaryStage.bundle[bundleIndex].texMods =
                    temporaryTexMods[bundleIndex];
            }

            if (ParseStage(&temporaryStage, text, allowTextureName,
                           imageTrack, &stageActive) == qfalse) {
                return qfalse;
            }

            if (stageActive != qfalse) {
                /* Retail 0x0050116f/0x00501292 sets up and advances the
                 * texMods cursor before the stage cursor: stageTexMods is named
                 * first. */
                texModInfo_t (*const stageTexMods)
                    [R_MAX_TEXTURE_MODIFIERS] =
                    texMods[activeStageCount];
                shaderStage_t *const stage =
                    &stages[activeStageCount];

                /* The original copies all four slots for all eight bundle;
                 * only entries below each bundle's numTexMods are live. */
                memcpy(stageTexMods, temporaryTexMods,
                       sizeof(temporaryTexMods));
                memcpy(stage, &temporaryStage, sizeof(*stage));
                for (bundleIndex = 0;
                     bundleIndex < R_MAX_TEXTURE_UNITS; ++bundleIndex) {
                    stage->bundle[bundleIndex].texMods =
                        stageTexMods[bundleIndex];
                }
                stage->flags |= SHADER_STAGE_ACTIVE;
                ++activeStageCount;
            } else {
                shader.flags = incomingShaderFlags;
            }
        } else if (Q_stricmpn(token, "qer", 3) == 0) {
            Com_SkipRestOfLine(text);
        } else if (Q_stricmp(token, "radialNormals") == 0) {
            Com_SkipRestOfLine(text);
        } else if (Q_stricmp(token, "q3map_sun") == 0) {
            float intensity;
            float azimuth;
            float elevation;
            float elevationCosine;

            tr.sunLight[0] = (float)coduo_compat_atof(Com_ParseOnLine(text));
            tr.sunLight[1] = (float)coduo_compat_atof(Com_ParseOnLine(text));
            tr.sunLight[2] = (float)coduo_compat_atof(Com_ParseOnLine(text));
            (void)VectorNormalize(tr.sunLight);

            intensity = (float)coduo_compat_atof(Com_ParseOnLine(text));
            tr.sunLight[0] *= intensity;
            tr.sunLight[1] *= intensity;
            tr.sunLight[2] *= intensity;

            azimuth =
                (float)coduo_compat_atof(Com_ParseOnLine(text)) *
                degreesToRadians;
            elevation =
                (float)coduo_compat_atof(Com_ParseOnLine(text)) *
                degreesToRadians;
            elevationCosine = cosf(elevation);
            tr.sunDirection[0] =
                cosf(azimuth) * elevationCosine;
            tr.sunDirection[1] =
                sinf(azimuth) * elevationCosine;
            tr.sunDirection[2] = sinf(elevation);
        } else if (Q_stricmp(token, "deformVertexes") == 0) {
            ParseDeform(text);
        } else if (Q_stricmp(token, "tesssize") == 0) {
            Com_SkipRestOfLine(text);
        } else if (Q_stricmp(token, "clampTime") == 0) {
            token = Com_ParseOnLine(text);
            if (token[0] != '\0')
                shader.clampTime = (float)coduo_compat_atof(token);
        } else if (Q_stricmpn(token, "q3map", 5) == 0) {
            Com_SkipRestOfLine(text);
        } else if (Q_stricmp(token, "surfaceParm") == 0) {
            ParseSurfaceParm(text);
        } else if (Q_stricmp(token, "nomipmaps") == 0) {
            shader.flags |= SHADER_FLAG_NO_MIPMAPS;
        } else if (Q_stricmp(token, "nolightscale") == 0) {
            shader.flags |=
                SHADER_FLAG_NO_IMAGE_OVERBRIGHT;
        } else if (Q_stricmp(token, "nopicmip") == 0) {
            shader.flags |= SHADER_FLAG_NO_PICMIP;
        } else if (Q_stricmp(token, "picmip2") == 0) {
            shader.flags |= SHADER_FLAG_USE_PICMIP2;
        } else if (Q_stricmp(token, "polygonOffset") == 0) {
            shader.flags =
                (shader.flags &
                 ~SHADER_FLAG_POLYGON_OFFSET_MASK) |
                SHADER_FLAG_POLYGON_OFFSET;
        } else if (Q_stricmp(token, "polygonOffset2") == 0) {
            shader.flags =
                (shader.flags &
                 ~SHADER_FLAG_POLYGON_OFFSET_MASK) |
                SHADER_FLAG_POLYGON_OFFSET_DOUBLE;
        } else if (Q_stricmp(token, "polygonOffsetConst") == 0) {
            shader.flags =
                (shader.flags &
                 ~SHADER_FLAG_POLYGON_OFFSET_MASK) |
                SHADER_FLAG_POLYGON_OFFSET_CONSTANT;
        } else if (Q_stricmp(token, "entityMergable") == 0) {
            shader.flags |=
                SHADER_FLAG_ENTITY_MERGABLE;
        } else if (Q_stricmp(token, "fogParms") == 0) {
            if (ParseVector(text, 3,
                            shader.fogColor) == qfalse) {
                return qfalse;
            }

            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing parm for 'fogParms' "
                    "keyword in shader '%s'\n",
                    shader.name);
                continue;
            }

            shader.fogDepthForOpaque =
                (float)coduo_compat_atof(token);
            Com_SkipRestOfLine(text);
        } else if (Q_stricmp(token, "portal") == 0) {
            /* Retail 0x00501634..0x00501646 loads the flags, stores the sort
             * and then the flags: the sort assignment comes first. */
            shader.sort = SHADER_SORT_PORTAL;
            shader.surfaceFlags |=
                SHADER_SURFACE_REQUIRES_VERTEX_BASIS;
        } else if (Q_stricmp(token, "skyparms") == 0) {
            ParseSkyParms(text, imageTrack);
        } else if (Q_stricmp(token, "sunfile") == 0) {
            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing sun name for 'sunfile'\n");
                continue;
            }

            /* Retail 0x005016a9..0x005016c7 pre-clears the final byte, calls
             * strncpy for the full extent, then uses that byte as its
             * truncation detector. */
            tr.sunName[R_WORLD_NAME_SIZE - 1] = '\0';
            strncpy(tr.sunName, token, sizeof(tr.sunName));
            if (tr.sunName[R_WORLD_NAME_SIZE - 1] != '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: name '%s' too long for sunfile\n",
                    token);
                tr.sunName[0] = '\0';
            }
        } else if (Q_stricmp(token, "nofog") == 0) {
            shader.flags |= SHADER_FLAG_NO_FOG;
        } else if (Q_stricmp(token, "light") == 0) {
            (void)Com_ParseOnLine(text);
        } else if (Q_stricmp(token, "cull") == 0) {
            token = Com_ParseOnLine(text);
            if (token[0] == '\0') {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: missing cull parms in shader '%s'\n",
                    shader.name);
                continue;
            }

            if (Q_stricmp(token, "none") == 0 ||
                Q_stricmp(token, "twosided") == 0 ||
                Q_stricmp(token, "disable") == 0) {
                shader.cullType = CT_TWO_SIDED;
            } else if (Q_stricmp(token, "back") == 0 ||
                       Q_stricmp(token, "backside") == 0 ||
                       Q_stricmp(token, "backsided") == 0) {
                shader.cullType = CT_BACK_SIDED;
            } else {
                ri.Printf(
                    R_PRINT_WARNING,
                    "WARNING: invalid cull parm '%s' "
                    "in shader '%s'\n",
                    token, shader.name);
            }
        } else if (Q_stricmp(token, "sort") == 0) {
            if (ParseSort(text) == qfalse)
                return qfalse;
        } else {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: unknown general shader parameter '%s' in '%s'\n",
                token, shader.name);
            return qfalse;
        }
    }

    if (activeStageCount == 0 &&
        (shader.flags & SHADER_FLAG_SKY) == 0) {
        return qfalse;
    }

    shader.flags |= SHADER_FLAG_EXPLICITLY_DEFINED;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x005018a0..0x005018bd.
 * Name and no-argument signature: exact same-module Mac symbol
 * ComputeStageIteratorFunc. */
void ComputeStageIteratorFunc(void)
{
    shader.optimalStageIteratorFunc = tr.stageIteratorFunc;
    if ((shader.flags & SHADER_FLAG_SKY) != 0)
        shader.optimalStageIteratorFunc = RB_StageIteratorSky;
}

/* Source: CoDUOMP.exe 0x005018c0..0x00501b35.
 * Evidence: its switch
 * tables at 0x00501b38..0x00501b85.
 * Name and no-argument signature: exact same-module Mac symbol
 * ComputeHardwareNeeds.
 *
 * This pass converts parser choices into the per-stage array flags consumed
 * by the fixed-function backends and the shader-wide surface requirements
 * used when choosing and building vertex formats. Active stages and bundle
 * are contiguous; the first inactive stage or zero texture-env mode ends the
 * corresponding scan. */
void ComputeHardwareNeeds(void)
{
    int32_t stageIndex;
    uint32_t lightingGeneratorFlags;
    int32_t deformIndex;

    shader.lightingFlags = 0;

    for (stageIndex = 0;
         stageIndex < R_MAX_SHADER_STAGES; ++stageIndex) {
        shaderStage_t *const stage =
            &stages[stageIndex];
        int32_t bundleCount;
        int32_t bundleIndex;

        if ((stage->flags & SHADER_STAGE_ACTIVE) == 0)
            break;

        stage->flags |= SHADER_STAGE_HARDWARE_NEEDS_COMPUTED;
        switch (stage->rgbGen) {
        case CGEN_IDENTITY_LIGHTING:
        case CGEN_LIGHTING_PRECALC:
        case CGEN_CONSTANT:
            shader.surfaceFlags |=
                SHADER_SURFACE_COLOR_INPUT;
            break;

        case CGEN_IDENTITY:
            break;

        /* Retail 0x00501919..0x00501939 places the lighting cases before
         * the vertex-colour case. */
        case CGEN_LIGHTING_AMBIENT:
            shader.surfaceFlags |=
                SHADER_SURFACE_REQUIRES_VERTEX_BASIS |
                SHADER_SURFACE_REQUIRES_NORMAL_ARRAY;
            stage->flags |=
                SHADER_LIGHTING_AMBIENT |
                SHADER_STAGE_NORMAL_ARRAY;
            break;

        case CGEN_LIGHTING_DIFFUSE:
            shader.surfaceFlags |=
                SHADER_SURFACE_REQUIRES_VERTEX_BASIS |
                SHADER_SURFACE_REQUIRES_NORMAL_ARRAY;
            stage->flags |=
                SHADER_LIGHTING_DIFFUSE |
                SHADER_STAGE_NORMAL_ARRAY;
            break;

        case CGEN_EXACT_VERTEX:
        case CGEN_VERTEX:
        case CGEN_ONE_MINUS_VERTEX:
            shader.surfaceFlags |=
                SHADER_SURFACE_COLOR_INPUT;
            stage->flags |= SHADER_STAGE_COLOR_ARRAY;
            break;

        default:
            shader.surfaceFlags |=
                SHADER_SURFACE_COLOR_INPUT |
                SHADER_SURFACE_DYNAMIC_COLORS;
            stage->flags |= SHADER_STAGE_COLOR_ARRAY;
            break;
        }

        switch (stage->alphaGen) {
        case AGEN_UNSPECIFIED:
        case AGEN_IDENTITY:
            break;

        case AGEN_CONSTANT:
            shader.surfaceFlags |=
                SHADER_SURFACE_COLOR_INPUT;
            break;

        case AGEN_VERTEX:
        case AGEN_ONE_MINUS_VERTEX:
            shader.surfaceFlags |=
                SHADER_SURFACE_COLOR_INPUT;
            stage->flags |= SHADER_STAGE_COLOR_ARRAY;
            break;

        default:
            shader.surfaceFlags |=
                SHADER_SURFACE_COLOR_INPUT |
                SHADER_SURFACE_DYNAMIC_COLORS;
            stage->flags |= SHADER_STAGE_COLOR_ARRAY;
            break;
        }

        if ((stage->flags & SHADER_STAGE_COLOR_ARRAY) == 0) {
            if (stage->rgbGen == CGEN_IDENTITY_LIGHTING) {
                stage->constantColor[0] =
                    (uint8_t)tr.identityLightByte;
                stage->constantColor[1] =
                    (uint8_t)tr.identityLightByte;
                stage->constantColor[2] =
                    (uint8_t)tr.identityLightByte;
            } else if (stage->rgbGen == CGEN_IDENTITY) {
                stage->constantColor[0] = UINT8_MAX;
                stage->constantColor[1] = UINT8_MAX;
                stage->constantColor[2] = UINT8_MAX;
            }

            if (stage->alphaGen == AGEN_UNSPECIFIED ||
                stage->alphaGen == AGEN_IDENTITY) {
                stage->constantColor[3] = UINT8_MAX;
            }
        }

        bundleCount = 0;
        while (bundleCount < R_MAX_TEXTURE_UNITS &&
               stage->bundle[bundleCount].textureEnvMode != 0) {
            shader.surfaceFlags |=
                SHADER_SURFACE_TEXTURE_UNIT0 <<
                (uint32_t)bundleCount;
            stage->flags |=
                SHADER_STAGE_TEXCOORD_ARRAY0 <<
                (uint32_t)bundleCount;
            ++bundleCount;
        }

        for (bundleIndex = 0;
             bundleIndex < bundleCount; ++bundleIndex) {
            int32_t texModIndex;
            shader_texcoord_gen_t tcGen;

            if (stage->bundle[bundleIndex].numImageAnimations > 1) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_TIME_DEPENDENT |
                    SHADER_SURFACE_ANIMATED_TEXTURES;
            } else {
                stage->bundle[bundleIndex].numImageAnimations = 0;
            }

            tcGen = stage->bundle[bundleIndex].tcGen;
            if (tcGen <= TCGEN_BAD || tcGen > TCGEN_TEXTURE) {
                shader.surfaceFlags |=
                    SHADER_SURFACE_GENERATED_TEXCOORD0 << bundleIndex;
            }

            for (texModIndex = 0;
                 texModIndex < stage->bundle[bundleIndex].numTexMods; ++texModIndex) {
                switch (stage->bundle[bundleIndex].texMods[texModIndex].type) {
                case TMOD_TURBULENT:
                case TMOD_SCROLL:
                case TMOD_STRETCH:
                case TMOD_ROTATE:
                case TMOD_ENTITY_TRANSLATE:
                    shader.surfaceFlags |=
                        SHADER_SURFACE_GENERATED_TEXCOORD0 << bundleIndex;
                    break;

                default:
                    break;
                }
            }
        }

        shader.lightingFlags |= stage->flags;
    }

    /* The first test reads the shader flags again (retail 0x00501ad4 keeps the
     * masked copy apart from the accumulated flags, `mov eax,edi; and eax,0x18`). */
    lightingGeneratorFlags =
        shader.lightingFlags &
        SHADER_LIGHTING_ENTITY_MASK;
    if ((shader.lightingFlags & SHADER_LIGHTING_ENTITY_MASK) != 0 &&
        (lightingGeneratorFlags &
         (lightingGeneratorFlags - 1)) != 0) {
        ri.Printf(
            R_PRINT_ALL,
            "WARNING: shader '%s' uses more than one of rgbGen "
            "lightingAmbient, lightingDiffuse, and lightingSpecular\n",
            shader.name);
    }

    for (deformIndex = 0;
         deformIndex < shader.numDeforms;
         ++deformIndex) {
        if (shader.deforms[deformIndex].deformation ==
            DEFORM_NORMALS) {
            shader.surfaceFlags |=
                SHADER_SURFACE_DEFORMED_NORMALS;
        } else {
            shader.surfaceFlags |=
                SHADER_SURFACE_DEFORMED_POSITIONS;
        }
    }
}

/* Source: CoDUOMP.exe 0x00501b90..0x00501c83.
 * and the
 * blend-state acceptance table at 0x00501c8c..0x00501cf1.
 * Name and no-argument signature: exact same-module Mac symbol
 * CreateDlightStage.
 *
 * A conventional single-pass base-texture/lightmap shader can reuse a copy
 * of that pass for per-entity lights. The copied pass retains the base image,
 * replaces its lightmap with the renderer dynamic-light image, and switches
 * to an additive blend. Source-alpha shaders retain source-alpha weighting.
 * The image load at 0x00501c1a reads tr.dlightImage from original address
 * 0x048850bc; tr.grayImage is the distinct built-in at 0x048850cc. */
void CreateDlightStage(void)
{
    int blendBits;

    if (shader.numUnfoggedPasses != 1)
        return;
    if (stages[0].bundle[0].image[0] == NULL ||
        stages[0].bundle[1].image[0] == NULL ||
        stages[0].bundle[2].image[0] != NULL) {
        return;
    }
    if (stages[0].bundle[0].isLightmap != 0 ||
        stages[0].bundle[1].isLightmap == 0) {
        return;
    }
    if (stages[0].bundle[0].textureEnvMode != GL_MODULATE ||
        stages[0].bundle[1].textureEnvMode != GL_MODULATE) {
        return;
    }

    blendBits = stages[0].stateBits &
        (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS);
    switch (blendBits) {
    case 0:
    case GLS_SRCBLEND_ONE | GLS_DSTBLEND_ZERO:
    case GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE:
    case GLS_SRCBLEND_SRC_ALPHA | GLS_DSTBLEND_ONE:
    case GLS_SRCBLEND_SRC_ALPHA | GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA:
        break;
    default:
        return;
    }

    stages[1] = stages[0];
    stages[1].bundle[1].image[0] = tr.dlightImage;
    stages[1].stateBits &=
        ~(GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS);
    if ((blendBits & GLS_SRCBLEND_BITS) == GLS_SRCBLEND_SRC_ALPHA)
        stages[1].stateBits |= GLS_SRCBLEND_SRC_ALPHA | GLS_DSTBLEND_ONE;
    else
        stages[1].stateBits |= GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE;

    stages[1].flags |= SHADER_STAGE_PER_LIGHT;
    shader.lightingFlags |= stages[1].flags;
    shader.numUnfoggedPasses = 2;
}

/* Original CoDUOMP.exe 0x005912f0..0x0059137f. */
static const shader_multitexture_collapse_rule_t
    shaderMultitextureCollapseRules[] = {
        {0, GLS_SRCBLEND_ZERO | GLS_DSTBLEND_SRC_COLOR,
         GL_MODULATE, 0},
        {0, GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO,
         GL_MODULATE, 0},
        {GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO,
         GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO,
         GL_MODULATE,
         GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO},
        {GLS_SRCBLEND_ZERO | GLS_DSTBLEND_SRC_COLOR,
         GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO,
         GL_MODULATE,
         GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO},
        {GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO,
         GLS_SRCBLEND_ZERO | GLS_DSTBLEND_SRC_COLOR,
         GL_MODULATE,
         GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO},
        {GLS_SRCBLEND_ZERO | GLS_DSTBLEND_SRC_COLOR,
         GLS_SRCBLEND_ZERO | GLS_DSTBLEND_SRC_COLOR,
         GL_MODULATE,
         GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO},
        {0, GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE,
         GL_ADD, 0},
        {GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE,
         GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE,
         GL_ADD, GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE},
        {0,
         GLS_SRCBLEND_SRC_ALPHA |
             GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA,
         GL_DECAL, 0}
    };

/* Source: CoDUOMP.exe 0x00501d00..0x00501f51.
 * Evidence: the exact
 * rule table at 0x005912f0..0x0059137f.
 * Name and no-argument qboolean signature: exact same-module Mac symbol
 * CollapseMultitexture.
 *
 * The first two active stages can be collapsed when their non-coordinate
 * hardware requirements, blending, generators, and waveforms are compatible.
 * The second stage's sole bundle is appended to the first stage, and the
 * remaining scratch stages are shifted down. FinishShader owns the matching
 * decrement of its live-stage count after a successful return. */
/* Q3's direct stages[0]/stages[1] accesses (no stage pointer locals) give
 * retail's registers: the rule's textureEnvMode is loaded once (0x00501dee) and
 * stored from EDX after the bundle copy (0x00501ef4). */
qboolean CollapseMultitexture(void)
{
    int32_t bundleCounts[2];
    int32_t stageIndex;
    uint32_t firstBlendBits;
    uint32_t secondBlendBits;
    size_t ruleIndex;

    if (qglActiveTextureARB == NULL ||
        (stages[0].flags & SHADER_STAGE_ACTIVE) == 0 ||
        (stages[1].flags & SHADER_STAGE_ACTIVE) == 0) {
        return qfalse;
    }
    /* Retail 0x00501d37..0x00501d4c compares the stages' stateBits
     * (0x03880afc, 0x03881184) apart from blend and depth-mask bits. */
    if (((stages[0].stateBits ^ stages[1].stateBits) &
         ~(GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS | GLS_DEPTHMASK_TRUE)) != 0) {
        return qfalse;
    }

    /* Retail 0x00501d52..0x00501d97 counts bundles with no upper bound: the
     * scan stops only at the first bundle whose textureEnvMode is zero. */
    for (stageIndex = 0; stageIndex < 2; ++stageIndex) {
        bundleCounts[stageIndex] = 0;
        while (stages[stageIndex]
                   .bundle[bundleCounts[stageIndex]].textureEnvMode != 0) {
            ++bundleCounts[stageIndex];
        }
    }

    if (bundleCounts[1] != 1 ||
        bundleCounts[0] + 1 > glConfig.maxActiveTextures) {
        return qfalse;
    }

    firstBlendBits =
        stages[0].stateBits &
        (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS);
    secondBlendBits =
        stages[1].stateBits &
        (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS);
    for (ruleIndex = 0;
         ruleIndex <
             sizeof(shaderMultitextureCollapseRules) /
                 sizeof(shaderMultitextureCollapseRules[0]);
         ++ruleIndex) {
        if (firstBlendBits ==
                shaderMultitextureCollapseRules[ruleIndex].firstBlendBits &&
            secondBlendBits ==
                shaderMultitextureCollapseRules[ruleIndex].secondBlendBits) {
            break;
        }
    }
    if (ruleIndex ==
        sizeof(shaderMultitextureCollapseRules) /
            sizeof(shaderMultitextureCollapseRules[0])) {
        return qfalse;
    }

    if (shaderMultitextureCollapseRules[ruleIndex].textureEnvMode == GL_ADD &&
        glConfig.textureEnvAddAvailable == qfalse) {
        return qfalse;
    }
    if (shaderMultitextureCollapseRules[ruleIndex].textureEnvMode == GL_ADD &&
        stages[0].rgbGen != CGEN_IDENTITY) {
        return qfalse;
    }

    if (stages[0].rgbGen != stages[1].rgbGen ||
        stages[0].alphaGen != stages[1].alphaGen) {
        if (shaderMultitextureCollapseRules[ruleIndex].textureEnvMode != GL_MODULATE ||
            stages[1].rgbGen != CGEN_IDENTITY ||
            (stages[1].alphaGen != AGEN_UNSPECIFIED &&
             stages[1].alphaGen != AGEN_IDENTITY)) {
            return qfalse;
        }
    }

    if (stages[0].rgbGen == CGEN_WAVEFORM &&
        memcmp(&stages[0].rgbWave,
               &stages[1].rgbWave,
               sizeof(stages[0].rgbWave)) != 0) {
        return qfalse;
    }
    if (stages[0].alphaGen == AGEN_WAVEFORM &&
        memcmp(&stages[0].alphaWave,
               &stages[1].alphaWave,
               sizeof(stages[0].alphaWave)) != 0) {
        return qfalse;
    }

    if (bundleCounts[0] == 1 &&
        stages[0].bundle[0].isLightmap != 0) {
        const textureBundle_t lightmapBundle =
            stages[0].bundle[0];
        stages[0].bundle[0] = stages[1].bundle[0];
        stages[0].bundle[1] = lightmapBundle;
    } else {
        stages[0].bundle[bundleCounts[0]] =
            stages[1].bundle[0];
    }
    stages[0].bundle[bundleCounts[0]].textureEnvMode =
        shaderMultitextureCollapseRules[ruleIndex].textureEnvMode;
    stages[0].stateBits &=
        ~(GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS);
    stages[0].stateBits |= shaderMultitextureCollapseRules[ruleIndex].collapsedBlendBits;

    memmove(&stages[1],
            &stages[2],
            sizeof(stages[0]) *
                (R_MAX_SHADER_STAGES - 2));
    memset(&stages[R_MAX_SHADER_STAGES - 1],
           0, sizeof(stages[0]));
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00501f60..0x00502216.
 *
 * Name and no-argument signature: exact same-module Mac symbol SortNewShader.
 *
 * The newest shader already occupies the last slot in tr.shaders. Insert it
 * into the ascending sort-order table, using the first two texture object
 * names as deterministic tie breakers. The Windows compiler shifts four
 * entries per iteration when possible; this source loop preserves the same
 * comparison and stable-insertion behavior. */
void SortNewShader(void)
{
    shader_t *const newShader = tr.shaders[tr.numShaders - 1];
    const float newSort = newShader->sort;
    uint32_t newFirstTexture = 0;
    uint32_t newSecondTexture = 0;
    int32_t sortedIndex;

    if (newShader->stages[0] != NULL) {
        shaderStage_t *const firstStage = newShader->stages[0];
        if (firstStage->bundle[0].image[0] != NULL) {
            newFirstTexture =
                firstStage->bundle[0].image[0]->texnum;
        }
        if (firstStage->bundle[1].image[0] != NULL) {
            newSecondTexture =
                firstStage->bundle[1].image[0]->texnum;
        }
    }

    for (sortedIndex = tr.numShaders - 2;
         sortedIndex >= 0; --sortedIndex) {
        shader_t *const existingShader =
            tr.sortedShaders[sortedIndex];

        if (existingShader->sort < newSort)
            break;

        if (existingShader->sort == newSort &&
            existingShader->stages[0] != NULL) {
            shaderStage_t *const firstStage =
                existingShader->stages[0];
            image_t *const firstImage =
                firstStage->bundle[0].image[0];
            image_t *secondImage;

            if (firstImage != NULL) {
                if (firstImage->texnum < newFirstTexture)
                    break;
                if (firstImage->texnum != newFirstTexture)
                    goto shift_existing_shader;
            }

            secondImage =
                firstStage->bundle[1].image[0];
            if (secondImage != NULL &&
                secondImage->texnum <= newSecondTexture) {
                break;
            }
        }

shift_existing_shader:
        tr.sortedShaders[sortedIndex + 1] = existingShader;
        ++existingShader->sortedIndex;
    }

    newShader->sortedIndex = sortedIndex + 1;
    tr.sortedShaders[sortedIndex + 1] = newShader;
}

/* Source: CoDUOMP.exe 0x00502220..0x005023fd.
 *
 * Name and return type: exact same-module Mac symbol
 * GeneratePermanentShader.
 *
 * Promote the parser scratch shader into hunk-owned storage, including an
 * independent copy of every active stage and texture-modifier array. The new
 * shader is installed in handle order, sorted for draw submission, and linked
 * into the name hash. */
shader_t *GeneratePermanentShader(void)
{
    shader_t *newShader;
    int32_t stageIndex;
    uint32_t hash;

    if (tr.numShaders == R_MAX_SHADERS) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: GeneratePermanentShader - MAX_SHADERS hit\n");
        UpdateDelayLoadImagesForShader(
            &shader, qtrue);
        return tr.defaultShader;
    }

    newShader = ri.Hunk_Alloc(sizeof(*newShader));
    *newShader = shader;

    tr.shaders[tr.numShaders] = newShader;
    newShader->index = tr.numShaders;
    tr.sortedShaders[tr.numShaders] = newShader;
    newShader->sortedIndex = tr.numShaders;
    tr.numShaders++;

    /* Retail 0x00502312..0x0050237b rereads shader->stages[stageIndex] for
     * every bundle access, as in Quake III's copy loop. */
    for (stageIndex = 0; stageIndex < newShader->numUnfoggedPasses; stageIndex++) {
        int32_t bundleIndex;

        if (!(stages[stageIndex].flags & SHADER_STAGE_ACTIVE)) {
            newShader->stages[stageIndex] = NULL;
            break;
        }

        newShader->stages[stageIndex] = ri.Hunk_Alloc(sizeof(stages[stageIndex]));
        *newShader->stages[stageIndex] = stages[stageIndex];

        for (bundleIndex = 0; bundleIndex < R_MAX_TEXTURE_UNITS; bundleIndex++) {
            int32_t size;

            if (!newShader->stages[stageIndex]->bundle[bundleIndex].numTexMods) {
                newShader->stages[stageIndex]->bundle[bundleIndex].texMods = NULL;
                continue;
            }
            size = newShader->stages[stageIndex]->bundle[bundleIndex].numTexMods * sizeof(texModInfo_t);
            newShader->stages[stageIndex]->bundle[bundleIndex].texMods = ri.Hunk_Alloc(size);
            memcpy(newShader->stages[stageIndex]->bundle[bundleIndex].texMods,
                   stages[stageIndex].bundle[bundleIndex].texMods, size);
        }
    }

    UpdateDelayLoadImagesForShader(
        newShader, MergableShader(newShader) == qfalse);
    SortNewShader();

    hash =
        R_GenerateShaderHashValue(newShader->name);
    newShader->next = hashTable[hash];
    hashTable[hash] = newShader;
    return newShader;
}

/* Source: CoDUOMP.exe 0x00502400..0x005027ae.
 *
 * Name and return type: exact same-module Mac symbol FinishShader.
 *
 * Normalize the parsed stage bank, discard disabled detail stages, derive
 * missing texture-coordinate generators and fixed-function state, collapse
 * compatible passes, and select the final iterator before promoting the
 * shader into permanent storage. */
shader_t *FinishShader(void)
{
    int32_t stageIndex;
    qboolean hasLightmapStage = qfalse;

    if ((shader.flags & SHADER_FLAG_SKY) != 0)
        shader.sort = SHADER_SORT_SKY;
    if ((shader.flags &
         SHADER_FLAG_POLYGON_OFFSET_MASK) != 0 &&
        shader.sort == SHADER_SORT_BAD) {
        shader.sort = SHADER_SORT_DECAL;
    }

    for (stageIndex = 0; stageIndex < R_MAX_SHADER_STAGES; ++stageIndex) {
        shaderStage_t *stage =
            &stages[stageIndex];
        int32_t bundleIndex;

        if ((stage->flags & SHADER_STAGE_ACTIVE) == 0)
            break;

        if ((stage->flags & SHADER_STAGE_DETAIL) != 0 &&
            r_detailTextures->integer == 0) {
            if (stageIndex < R_MAX_SHADER_STAGES - 1) {
                int32_t lastStage;

                memmove(stage, stage + 1,
                        sizeof(*stage) *
                            (size_t)(R_MAX_SHADER_STAGES -
                                     stageIndex - 1));

                for (lastStage =
                         R_MAX_SHADER_STAGES - 1;
                     lastStage > stageIndex; --lastStage) {
                    if ((stages[lastStage].flags &
                         SHADER_STAGE_ACTIVE) != 0) {
                        memset(
                            &stages[lastStage], 0,
                            sizeof(stages[0]));
                        break;
                    }
                }
                --stageIndex;
            } else {
                memset(stage, 0, sizeof(*stage));
            }
            continue;
        }

        /* Retail 0x00502505..0x005025a7 indexes the bundle fields through
         * one tcGen-based induction pointer. */
        for (bundleIndex = 0;
             bundleIndex < R_MAX_TEXTURE_UNITS;
             ++bundleIndex) {
            int32_t imageIndex;

            for (imageIndex = 0;
                 imageIndex < stage->bundle[bundleIndex].numImageAnimations;
                 ++imageIndex) {
                if (stage->bundle[bundleIndex].image[imageIndex] == NULL) {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "Shader %s has a missing image\n",
                        shader.name);
                    stage->flags &= ~SHADER_STAGE_ACTIVE;
                    goto next_stage;
                }
                if (stage->bundle[bundleIndex].image[imageIndex]->target !=
                    stage->bundle[bundleIndex].image[0]->target) {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "Shader %s has non-uniform image types in an "
                        "animMap\n",
                        shader.name);
                    stage->flags &= ~SHADER_STAGE_ACTIVE;
                    goto next_stage;
                }
            }

            if (stage->bundle[bundleIndex].isLightmap != 0) {
                if (stage->bundle[bundleIndex].tcGen == TCGEN_BAD)
                    stage->bundle[bundleIndex].tcGen = TCGEN_LIGHTMAP;
                hasLightmapStage = qtrue;
            } else if (stage->bundle[bundleIndex].image[0] != NULL &&
                       stage->bundle[bundleIndex].image[0]->target ==
                           GL_TEXTURE_CUBE_MAP_ARB) {
                if (stage->bundle[bundleIndex].tcGen == TCGEN_BAD) {
                    stage->bundle[bundleIndex].tcGen =
                        TCGEN_CUBEMAP_REFLECTION;
                }
            } else if (stage->bundle[bundleIndex].tcGen == TCGEN_BAD) {
                stage->bundle[bundleIndex].tcGen = TCGEN_TEXTURE;
            }
        }


        if ((shader.flags &
             SHADER_FLAG_POLYGON_OFFSET_DOUBLE) != 0) {
            stage->stateBits |= GLS_POLYGON_OFFSET_DOUBLE;
        } else if ((shader.flags &
                    SHADER_FLAG_POLYGON_OFFSET) != 0) {
            stage->stateBits |= GLS_POLYGON_OFFSET;
        } else if ((shader.flags &
                    SHADER_FLAG_POLYGON_OFFSET_CONSTANT) != 0) {
            stage->stateBits |= GLS_POLYGON_OFFSET_ZERO_FACTOR;
        }

        if ((shader.flags & SHADER_FLAG_NO_FOG) == 0 ||
            (stage->flags & SHADER_STAGE_FOG) != 0) {
            stage->stateBits |= GLS_FOG;
        }

        if ((stage->stateBits & GLS_ATEST_BITS) == 0) {
            const uint32_t blendBits =
                stage->stateBits &
                (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS);
            if (blendBits ==
                    (GLS_SRCBLEND_SRC_ALPHA |
                     GLS_DSTBLEND_ONE) ||
                blendBits ==
                    (GLS_SRCBLEND_SRC_ALPHA |
                     GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA)) {
                stage->stateBits |= GLS_ATEST_GT_0;
            }
        }

        if ((stage->stateBits &
             (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS)) != 0 &&
            (stages[0].stateBits &
             (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS)) != 0 &&
            shader.sort == SHADER_SORT_BAD) {
            if ((stage->stateBits & GLS_DEPTHMASK_TRUE) != 0) {
                shader.sort =
                    SHADER_SORT_SEE_THROUGH;
            } else if ((stages[0].stateBits &
                        GLS_DSTBLEND_BITS) ==
                       GLS_DSTBLEND_ONE) {
                shader.sort =
                    SHADER_SORT_ADDITIVE;
            } else {
                shader.sort = SHADER_SORT_BLEND;
            }
        }

next_stage:
        ;
    }

    if (shader.sort == SHADER_SORT_BAD)
        shader.sort = SHADER_SORT_OPAQUE;

    while (stageIndex > 1 &&
           CollapseMultitexture() != qfalse) {
        --stageIndex;
    }

    if (shader.lightmapIndex >= 0 &&
        hasLightmapStage == qfalse) {
        /* Retail 0x0050274c pushes print level 1 (developer). */
        ri.Printf(
            R_PRINT_DEVELOPER,
            "WARNING: shader '%s' has lightmap but no lightmap stage!\n",
            shader.name);
        shader.lightmapIndex = -1;
    }

    shader.numUnfoggedPasses = stageIndex;
    if (stageIndex == 0)
        shader.sort = SHADER_SORT_FOG;

    if ((shader.lightingFlags &
         SHADER_LIGHTING_PER_ENTITY) == 0) {
        CreateDlightStage();
    }
    ComputeHardwareNeeds();
    ComputeStageIteratorFunc();
    return GeneratePermanentShader();
}

/* Source: CoDUOMP.exe 0x005027b0..0x0050284a.
 *
 * Name and return type: exact same-module Mac symbol
 * FindShaderInShaderText.
 *
 * Each hash entry retains a parser input cursor. Parsing a private copy
 * leaves the indexed cursor unchanged. A matching name returns the advanced
 * private cursor for ParseShader. */
char *FindShaderInShaderText(const char *shaderName)
{
    uint16_t checksum;
    shader_text_hash_node_t *node;

    if (s_shaderText == NULL)
        return NULL;

    /* RTCW `unsigned short checksum`: MOVZX ESI,AX at 0x005027c6. */
    checksum = R_GenerateShaderHashValue(shaderName);
    node = &shaderChecksumLookup[checksum];
    while (node != NULL && node->definitionText != NULL) {
        char *parseCursor = node->definitionText;
        const char *const token = Com_Parse(&parseCursor);

        if (token[0] != '\0' && shaderName != NULL &&
            Q_stricmpn(token, shaderName,
                       R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
            return parseCursor;
        }
        node = node->next;
    }
    return NULL;
}

/* Source: CoDUOMP.exe 0x00502850..0x005028e8.
 *
 * Name and signature: exact same-module Mac symbol R_FindShaderByName.
 *
 * Shader registry keys omit the filename extension. The original copies up
 * to the first dot into a MAX_QPATH local and then searches the corresponding
 * collision chain case-insensitively. */
shader_t *R_FindShaderByName(const char *name)
{
    char strippedName[MAX_QPATH];
    shader_t *shader;

    if (name == NULL || name[0] == '\0')
        return tr.defaultShader;

    /* Retail 0x00502866..0x00502883 is Com_StripExtension inlined (its EDX
     * input register is this function's name register). */
    Com_StripExtension(name, strippedName);

    shader = hashTable[
        R_GenerateShaderHashValue(strippedName)];
    for (; shader != NULL; shader = shader->next) {
        if (Q_stricmp(shader->name, strippedName) == 0)
            return shader;
    }
    return tr.defaultShader;
}

/* Source: CoDUOMP.exe 0x005028f0..0x00502a7d.
 *
 * Name and signature: exact same-module Mac symbol R_LoadShaderType.
 *
 * A shader name beginning with '@' names a reusable shader-type definition.
 * Its body is loaded from shadertypes/<name>.stype into the normal parser
 * scratch state, then finalized under the original '@'-prefixed shader name.
 * The machine-code length preflight undercounts the full pathname overhead by
 * one byte. */
shader_t *R_LoadShaderType(const char *shaderTypeName,
                           renderer_image_track_t imageTrack)
{
    char fileName[MAX_QPATH];
    void *fileBuffer;
    char *parseCursor;

    /* 0x005028f8..0x0050291e copies only the 13-byte prefix (inlined
     * strcpy); 0x00502939 compares strlen + 17 with 64, so a 46-character
     * name passes and the final NUL lands one byte past fileName. */
    strcpy(fileName, "shadertypes/");
    if (strlen(shaderTypeName + 1) + R_SHADER_TYPE_PATH_CHARACTER_OVERHEAD >=
        sizeof(fileName)) {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: shader type '%s' is too long\n",
                  shaderTypeName);
        return NULL;
    }

    strcat(fileName, shaderTypeName + 1);
    strcat(fileName, ".stype");
    if (ri.FS_ReadFile(fileName, &fileBuffer) < 0) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: could not read shader type file '%s'\n",
            fileName);
        return NULL;
    }

    parseCursor = (char *)fileBuffer;
    if (ParseShader(&parseCursor, qtrue, imageTrack) == qfalse) {
        ri.FS_FreeFile(fileBuffer);
        ri.Error(
            ERR_DROP,
            "\x15" "ERROR: invalid shader type in file '%s'\n",
            fileName);
        return NULL;
    }

    ri.FS_FreeFile(fileBuffer);
    strcpy(shader.name, shaderTypeName);
    return FinishShader();
}

/* Source: CoDUOMP.exe 0x00502a80..0x00502de6.
 *
 * Name and signature: exact same-module Mac symbol ShaderFromShaderType.
 *
 * Shader-type instances derive their template name from the basename before
 * the final '@'. The use site selects the world/model/2D template directory.
 * After cloning the permanent template into parser scratch storage, generated
 * image placeholders are instantiated from the complete requested name and a
 * world-template lightmap is remapped to the requested lightmap index. */
shader_t *ShaderFromShaderType(const char *name, int32_t lightmapIndex,
                               renderer_image_track_t imageTrack)
{
    char shaderTypeName[MAX_QPATH];
    const char *const typeMarker = strrchr(name, '@');
    const char *baseName = name;
    size_t baseNameLength;
    size_t prefixLength;
    shader_t *shaderType;
    int32_t charIndex;
    int32_t stageIndex;

    /* baseName tracks the last separator and is then advanced past it in
     * place (retail 0x00502aa4..0x00502aec keeps both in EDI; the scan
     * pointer is set up only after the empty-name test). */
    for (charIndex = 0; name[charIndex] != '\0'; ++charIndex) {
        if (name[charIndex] == '/' || name[charIndex] == '\\')
            baseName = &name[charIndex];
    }
    /* Retail 0x00502ac4 is one unsigned compare; a missing '@' (NULL)
     * takes the same warning. */
    if (baseName > typeMarker) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: found '/' or '\\' after '@' in shader '%s'\n",
            name);
        return NULL;
    }

    ++baseName;
    baseNameLength = (size_t)(typeMarker - baseName);
    shaderTypeName[0] = '@';

    if (lightmapIndex == LIGHTMAP_NONE) {
        strcpy(&shaderTypeName[1], "model/");
    } else if (lightmapIndex == LIGHTMAP_2D) {
        strcpy(&shaderTypeName[1], "2d/");
    } else if (lightmapIndex == LIGHTMAP_WHITEIMAGE ||
               lightmapIndex >= 0) {
        strcpy(&shaderTypeName[1], "world/");
    } else {
        ri.Error(
            ERR_DROP,
            "\x15" "Bad lightmap index %i loading shader %s\n",
            lightmapIndex, name);
    }

    prefixLength = strlen(shaderTypeName);
    if (prefixLength + baseNameLength >= sizeof(shaderTypeName)) {
        ri.Printf(
            R_PRINT_WARNING,
            "WARNING: shader type in '%s' is too long\n",
            name);
        return NULL;
    }
    strncpy(&shaderTypeName[prefixLength], baseName, baseNameLength);
    shaderTypeName[prefixLength + baseNameLength] = '\0';

    shaderType = R_FindShaderByName(shaderTypeName);
    if (shaderType == tr.defaultShader) {
        shaderType = R_LoadShaderType(shaderTypeName, imageTrack);
        if (shaderType == NULL)
            return NULL;
    }

    /* Retail 0x00502be6..0x00502d1d reads the copied numUnfoggedPasses and
     * lightmapIndex and indexes the scratch stages without element locals. */
    shader = *shaderType;
    for (stageIndex = 0;
         stageIndex < shader.numUnfoggedPasses;
         ++stageIndex) {
        int32_t bundleIndex;

        stages[stageIndex] = *shaderType->stages[stageIndex];

        for (bundleIndex = 0;
             bundleIndex < R_MAX_TEXTURE_UNITS;
             ++bundleIndex) {
            int32_t imageIndex = stages[stageIndex].bundle[bundleIndex].numImageAnimations - 1;

            if (imageIndex < 0)
                imageIndex = 0;

            for (;;) {
                image_t *image = stages[stageIndex].bundle[bundleIndex].image[imageIndex];

                if (image != NULL &&
                    image->imageTrack ==
                        R_IMAGE_TRACK_GENERATED_TEXTURE) {
                    /* Retail 0x00502c62: the flag is formed before the
                     * stack arguments, so its compare temporary takes EDI. */
                    qboolean immediate = tr.delayedImageGroup == 0;

                    image = R_FindImageInstance(
                        name, imageTrack, image->imgName, NULL,
                        immediate);
                    stages[stageIndex].bundle[bundleIndex].image[imageIndex] = image;
                    if (image == NULL) {
                        ri.Printf(
                            R_PRINT_WARNING,
                            "WARNING: shadertype '%s' couldn't load "
                            "image for '%s'\n",
                            shaderTypeName, name);
                        return NULL;
                    }
                } else if (shader.lightmapIndex >= 0 &&
                           image ==
                               tr.lightmaps[
                                   shader.lightmapIndex]) {
                    if (lightmapIndex < 0) {
                        const char *usage;

                        if (lightmapIndex == LIGHTMAP_NONE) {
                            usage = "used as a model skin";
                        } else if (lightmapIndex ==
                                   LIGHTMAP_WHITEIMAGE) {
                            usage =
                                "not used as a world shader";
                        } else if (lightmapIndex ==
                                   LIGHTMAP_BY_VERTEX) {
                            usage =
                                "used as a vertex-lit surface";
                        } else if (lightmapIndex == LIGHTMAP_2D) {
                            usage = "used as a 2D image";
                        } else {
                            usage = "used some other way";
                        }
                        ri.Printf(
                            R_PRINT_WARNING,
                            "WARNING: shader type '%s' is a world "
                            "shader type, but '%s' is %s\n",
                            shaderTypeName, name, usage);
                        return NULL;
                    }
                    stages[stageIndex].bundle[bundleIndex].image[imageIndex] =
                        tr.lightmaps[lightmapIndex];
                }

                --imageIndex;
                if (imageIndex <= 0)
                    break;
            }
        }
    }

    strcpy(shader.name, name);
    shader.lightmapIndex = lightmapIndex;
    return GeneratePermanentShader();
}

/* Source: CoDUOMP.exe 0x00502df0..0x00502f6f.
 *
 * Name and signature: exact same-module Mac symbol R_BuildShaderFromImage;
 * the Mac body takes the image in r3 and the lightmap index in r4.
 *
 * Construct the fallback shader stages used when no authored shader text
 * exists. Model, vertex-lit, 2D, white-lightmap, and indexed-lightmap uses
 * receive distinct fixed-function color generation and render state.
 * Mac shape (0x88e10): five complete arms, each storing the shader flags
 * and the first bundle's texture-env mode itself; retail cross-jumps the
 * shared stores into tails (0x00502f51, 0x00502f5b). The second stage's
 * alphaGen is never written (R_FindShader cleared it). */
void R_BuildShaderFromImage(image_t *image, int32_t lightmapIndex)
{
    enum {
        R_FALLBACK_SURFACE_MODEL = 0x00000010,
        R_FALLBACK_SURFACE_WORLD = 0x00000030,
        R_FALLBACK_SURFACE_VERTEX_OR_2D = 0x00020050,
        R_FALLBACK_TEXCOORD_COMPONENTS = 2
    };
    shaderStage_t *const firstStage = &stages[0];
    shaderStage_t *const secondStage = &stages[1];
    textureBundle_t *const firstBundle = &firstStage->bundle[0];
    textureBundle_t *const secondBundle = &secondStage->bundle[0];

    if (lightmapIndex == LIGHTMAP_NONE) {
        shader.flags = 0;
        shader.surfaceFlags = R_FALLBACK_SURFACE_MODEL;
        firstBundle->image[0] = image;
        firstBundle->texCoordComponentCount = R_FALLBACK_TEXCOORD_COMPONENTS;
        firstBundle->textureEnvMode = GL_MODULATE;
        firstStage->flags = SHADER_STAGE_ACTIVE;
        firstStage->rgbGen = CGEN_LIGHTING_DIFFUSE;
        firstStage->alphaGen = AGEN_IDENTITY;
        firstStage->stateBits = GLS_LIGHTING | GLS_DEPTHMASK_TRUE;
    } else if (lightmapIndex == LIGHTMAP_BY_VERTEX) {
        shader.flags = 0;
        shader.surfaceFlags = R_FALLBACK_SURFACE_VERTEX_OR_2D;
        firstBundle->image[0] = image;
        firstBundle->texCoordComponentCount = R_FALLBACK_TEXCOORD_COMPONENTS;
        firstBundle->textureEnvMode = GL_MODULATE;
        firstStage->flags = SHADER_STAGE_ACTIVE;
        firstStage->rgbGen = CGEN_EXACT_VERTEX;
        firstStage->alphaGen = AGEN_IDENTITY;
        firstStage->stateBits = GLS_DEPTHMASK_TRUE;
    } else if (lightmapIndex == LIGHTMAP_2D) {
        shader.flags = 0;
        shader.surfaceFlags = R_FALLBACK_SURFACE_VERTEX_OR_2D;
        firstBundle->image[0] = image;
        firstBundle->texCoordComponentCount = R_FALLBACK_TEXCOORD_COMPONENTS;
        firstBundle->textureEnvMode = GL_MODULATE;
        firstStage->flags = SHADER_STAGE_ACTIVE;
        firstStage->rgbGen = CGEN_VERTEX;
        firstStage->alphaGen = AGEN_VERTEX;
        firstStage->stateBits = GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_SRC_ALPHA | GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA;
        shader.cullType = CT_TWO_SIDED;
    } else if (lightmapIndex == LIGHTMAP_WHITEIMAGE) {
        shader.flags = 0;
        shader.surfaceFlags = R_FALLBACK_SURFACE_WORLD;
        firstBundle->image[0] = tr.identityLightImage;
        firstBundle->texCoordComponentCount = R_FALLBACK_TEXCOORD_COMPONENTS;
        firstBundle->textureEnvMode = GL_MODULATE;
        firstStage->flags = SHADER_STAGE_ACTIVE;
        firstStage->rgbGen = CGEN_IDENTITY_LIGHTING;
        firstStage->stateBits = GLS_DEPTHMASK_TRUE;
        secondBundle->image[0] = image;
        secondBundle->texCoordComponentCount = R_FALLBACK_TEXCOORD_COMPONENTS;
        secondBundle->textureEnvMode = GL_MODULATE;
        secondStage->flags = SHADER_STAGE_ACTIVE;
        secondStage->rgbGen = CGEN_IDENTITY;
        firstStage->alphaGen = AGEN_IDENTITY;
        secondStage->stateBits |= GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO;
    } else {
        shader.flags = 0;
        shader.surfaceFlags = R_FALLBACK_SURFACE_WORLD;
        firstBundle->image[0] = tr.lightmaps[lightmapIndex];
        firstBundle->texCoordComponentCount = R_FALLBACK_TEXCOORD_COMPONENTS;
        firstBundle->textureEnvMode = GL_MODULATE;
        firstBundle->isLightmap = qtrue;
        firstStage->flags = SHADER_STAGE_ACTIVE;
        firstStage->rgbGen = CGEN_IDENTITY;
        firstStage->stateBits = GLS_DEPTHMASK_TRUE;
        secondBundle->image[0] = image;
        secondBundle->texCoordComponentCount = R_FALLBACK_TEXCOORD_COMPONENTS;
        secondBundle->textureEnvMode = GL_MODULATE;
        secondStage->flags = SHADER_STAGE_ACTIVE;
        secondStage->rgbGen = CGEN_IDENTITY;
        firstStage->alphaGen = AGEN_IDENTITY;
        secondStage->stateBits |= GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO;
    }
}

/* Source: CoDUOMP.exe 0x00502f70..0x00503288.
 *
 * Name and signature: exact same-module Mac symbol R_FindShader.
 *
 * Resolve a shader through the permanent registry, shader-type templates,
 * authored shader text, or the raw-image fallback. The Windows LTCG body
 * inlines R_SyncRenderThread before touching parser scratch storage.
 * Retail passes all four arguments on the stack (0x00502f76) because LTCG
 * enters the R_FindShader -> RB_ExecuteRenderCommands -> ... -> RE_RegisterFont
 * call cycle here; linking this unit just before renderer_image.c (retail
 * layout 0x004f70f0..0x005046a0, then 0x00504780) reproduces that entry. */
shader_t *R_FindShader(const char *name, int32_t lightmapIndex,
                       qboolean mipRawImage, int32_t shaderUsage)
{
    char strippedName[MAX_QPATH];
    char imageName[MAX_QPATH];
    shader_t *sh;
    char *definitionText;
    int32_t stageIndex;
    uint32_t imageFlags;
    image_t *image;
    int32_t hash;

    if (name[0] == '\0')
        return tr.defaultShader;

    if (lightmapIndex >= 0 &&
        lightmapIndex >= tr.lightmapCount) {
        lightmapIndex = LIGHTMAP_WHITEIMAGE;
    }

    /* Q3's separate hash local: with it the name[0] record takes ECX ahead
     * of the /GS cookie and the inlined strip cursor takes EAX (0x00502f7d,
     * 0x00502fb3). */
    Com_StripExtension(name, strippedName);
    hash = R_GenerateShaderHashValue(strippedName);
    for (sh = hashTable[hash];
         sh != NULL; sh = sh->next) {
        if ((sh->lightmapIndex == lightmapIndex ||
             (sh->lightmapIndex == LIGHTMAP_NONE &&
              lightmapIndex >= 0 &&
              shaderUsage == R_IMAGE_TRACK_FX)) &&
            Q_stricmp(sh->name, strippedName) == 0) {
            UpdateDelayLoadImagesForShader(sh, qfalse);
            return sh;
        }
    }

    R_SyncRenderThread();
    memset(&shader, 0,
           sizeof(shader));
    memset(stages, 0,
           sizeof(stages));
    Q_strncpyz(shader.name, strippedName,
               sizeof(shader.name));
    shader.lightmapIndex = lightmapIndex;
    if (lightmapIndex == LIGHTMAP_NONE)
        shader.flags = SHADER_FLAG_USE_PICMIP2;

    /* Retail 0x005030b0..0x005030dc keeps the bundle loop rolled with a
     * down-counter and no entry test: a bottom-tested inner loop. */
    for (stageIndex = 0; stageIndex < R_MAX_SHADER_STAGES; ++stageIndex) {
        int32_t bundleIndex = 0;

        do {
            stages[stageIndex].bundle[bundleIndex].texMods = texMods[stageIndex][bundleIndex];
        } while (++bundleIndex < R_MAX_TEXTURE_UNITS);
    }

    if (strrchr(strippedName, '@') != NULL) {
        sh = ShaderFromShaderType(
            strippedName, lightmapIndex,
            (renderer_image_track_t)shaderUsage);
        return sh != NULL ? sh : tr.defaultShader;
    }

    definitionText = FindShaderInShaderText(strippedName);
    if (definitionText != NULL) {
        if (r_printShaders->integer != 0)
            ri.Printf(R_PRINT_ALL, "*SHADER* %s\n", name);

        if (ParseShader(&definitionText, qfalse,
                        (renderer_image_track_t)shaderUsage) ==
            qfalse) {
            shader.flags =
                SHADER_FLAG_DEFAULTED |
                SHADER_FLAG_EXPLICITLY_DEFINED;
            shader.surfaceFlags = SURF_NOIMPACT;
        }
    } else {
        /* Mac and retail (0x005031c9) share one R_BuildShaderFromImage call
         * for the gray and the loaded image. */
        if (r_graymap->integer != 0 &&
            shader.lightmapIndex != LIGHTMAP_2D &&
            shader.lightmapIndex != LIGHTMAP_WHITEIMAGE) {
            /* 0x005031a8 reads 0x04899d54. R_Register stores the return from
             * Cvar_Get("r_graymap", "0", 0x220) into that slot at 0x004c4494.
             * Retail 0x005031b2 tests the parser's lightmapIndex field. */
            image = tr.grayImage;
        } else {
            imageFlags =
                mipRawImage != qfalse
                    ? IMAGE_FLAG_MIPMAP | IMAGE_FLAG_ALLOW_PICMIP
                    : IMAGE_FLAG_CLAMP_S | IMAGE_FLAG_CLAMP_T;
            if (tr.delayedImageGroup != 0 &&
                shader.lightmapIndex == LIGHTMAP_NONE) {
                imageFlags &= ~IMAGE_FLAG_DELAYED_UPLOAD;
            }

            Q_strncpyz(imageName, name, sizeof(imageName));
            Com_DefaultExtension(imageName, sizeof(imageName), ".tga");
            image =
                R_FindImageFile(imageName, GL_TEXTURE_2D, imageFlags,
                                (renderer_image_track_t)shaderUsage,
                                NULL, 1.0f);
            if (image == NULL) {
                ri.Printf(R_PRINT_DEVELOPER,
                          "Couldn't find image for shader %s\n", name);
                shader.flags |= SHADER_FLAG_DEFAULTED;
                return FinishShader();
            }
        }
        R_BuildShaderFromImage(image, lightmapIndex);
    }

    /* Retail 0x005031d0 is the single FinishShader call every path joins. */
    return FinishShader();
}

/* Source: CoDUOMP.exe 0x00503290..0x00503474.
 *
 * Name inferred from its proven role; no same-module Mac traceback symbol
 * names this retained Windows helper.
 *
 * Register an already-created image as a permanent shader. A defaulted shader
 * with the same name is reused across lightmap modes, matching R_FindShader's
 * failure-cache behavior. */
int32_t R_RegisterShaderFromImage(const char *name,
                                  int32_t lightmapIndex,
                                  image_t *image)
{
    shader_t *sh;
    int32_t stageIndex;

    for (sh = hashTable[R_GenerateShaderHashValue(name)];
         sh != NULL; sh = sh->next) {
        if ((sh->lightmapIndex == lightmapIndex ||
             (sh->flags & SHADER_FLAG_DEFAULTED) != 0) &&
            Q_stricmp(sh->name, name) == 0) {
            UpdateDelayLoadImagesForShader(sh, qfalse);
            return sh->index;
        }
    }

    R_SyncRenderThread();
    /* Retail 0x00503313..0x005033af inlines Com_Memset's id386 body. */
    Com_Memset(&shader, 0, sizeof(shader));
    Com_Memset(stages, 0,
               sizeof(stages));
    Q_strncpyz(shader.name, name,
               sizeof(shader.name));
    shader.lightmapIndex = lightmapIndex;

    for (stageIndex = 0;
         stageIndex < R_MAX_SHADER_STAGES;
         ++stageIndex) {
        int32_t bundleIndex;

        for (bundleIndex = 0;
             bundleIndex < R_MAX_TEXTURE_UNITS;
             ++bundleIndex) {
            stages[stageIndex]
                .bundle[bundleIndex].texMods =
                texMods[stageIndex]
                                            [bundleIndex];
        }
    }

    R_BuildShaderFromImage(image, lightmapIndex);
    return FinishShader()->index;
}

/* Source: CoDUOMP.exe 0x00503480..0x005034c6.
 * Evidence: manually repaired function boundary.
 * Name inferred from the ordinary source role retained in the Windows image;
 * the helper has no direct call after LTCG inlining and no Mac traceback
 * symbol. */
int32_t RE_RegisterShaderLightMap(const char *name,
                                  int32_t lightmapIndex,
                                  int32_t shaderUsage)
{
    shader_t *shader;

    if (strlen(name) >= MAX_QPATH) {
        Com_Printf("Shader name exceeds MAX_QPATH\n");
        return 0;
    }

    shader = R_FindShader(
        name, lightmapIndex, qtrue, shaderUsage);
    if ((shader->flags & SHADER_FLAG_DEFAULTED) != 0)
        return 0;
    return shader->index;
}

/* Source: CoDUOMP.exe 0x005034d0..0x00503524.
 * Evidence: manually repaired function boundary.
 * Name and signature: same-module Mac symbol RE_RegisterShader and renderer
 * export slot 4. */
int32_t RE_RegisterShader(const char *name, int32_t shaderUsage)
{
    shader_t *shader;

    if (tr.registered == qfalse)
        return 0;
    if (strlen(name) >= MAX_QPATH) {
        Com_Printf("Shader name exceeds MAX_QPATH\n");
        return 0;
    }

    shader = R_FindShader(
        name, LIGHTMAP_2D, qtrue, shaderUsage);
    if ((shader->flags & SHADER_FLAG_DEFAULTED) != 0)
        return 0;
    return shader->index;
}

/* Source: CoDUOMP.exe 0x00503530..0x00503584.
 * Name and signature: same-module Mac symbol RE_RegisterShaderNoMip and
 * renderer export slot 5. */
int32_t RE_RegisterShaderNoMip(const char *name,
                               int32_t shaderUsage)
{
    shader_t *shader;

    if (tr.registered == qfalse)
        return 0;
    if (strlen(name) >= MAX_QPATH) {
        Com_Printf("Shader name exceeds MAX_QPATH\n");
        return 0;
    }

    shader = R_FindShader(
        name, LIGHTMAP_2D, qfalse, shaderUsage);
    if ((shader->flags & SHADER_FLAG_DEFAULTED) != 0)
        return 0;
    return shader->index;
}
#endif

#if !defined(RENDERER_SHADER_PARSE_C_PIECE) || RENDERER_SHADER_PARSE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00503850..0x00503980.
 *
 * Name and signature: exact same-module Mac symbol R_MergeShaderList.
 *
 * A one-element compatibility group keeps its original shader. Larger groups
 * clone the first shader under an internal sheet name. Every occurrence of
 * the first logical image in the target is changed to its physical sheet
 * image; the other logical shaders retain their own textureSheet links. */
void R_MergeShaderList(shader_t **shaders, int32_t shaderCount,
                       int32_t mergeIndex)
{
    shader_t *targetShader;
    image_t *logicalImage;
    image_t *textureSheet;
    int32_t stageIndex;
    int32_t shaderIndex;

    if (shaderCount == 1) {
        targetShader = shaders[0];
    } else {
        CloneShader(shaders[0]);
        /* Retail 0x0050394b calls the CRT sprintf. */
        sprintf(shader.name, "*sheet%03i", mergeIndex);
        targetShader = GeneratePermanentShader();
        if (targetShader == tr.defaultShader) {
            ri.Printf(
                R_PRINT_WARNING,
                "WARNING: too many shaders after building "
                "texture sheets\n");
            return;
        }
    }

    targetShader->flags &= ~SHADER_FLAG_DELAYED_IMAGES;
    /* Retail 0x0050386a reads the logical image after the target exists. */
    logicalImage = shaders[0]->primaryImage;
    textureSheet = logicalImage->link.textureSheet;
    for (stageIndex = 0;
         stageIndex < targetShader->numUnfoggedPasses;
         ++stageIndex) {
        shaderStage_t *const stage =
            targetShader->stages[stageIndex];
        /* Retail 0x005038b3 compares the bundle counter unsigned (JB). */
        uint32_t bundleIndex;

        for (bundleIndex = 0;
             bundleIndex < R_MAX_TEXTURE_UNITS;
             ++bundleIndex) {
            textureBundle_t *const bundle =
                &stage->bundle[bundleIndex];

            if (bundle->image[0] == NULL)
                break;
            /* 0x0050389e CMP images[0],logicalImage; JNE skip; 0x5038a4/a8 store
             * textureSheet into images[0]. A prior pass swapped the compare key and
             * the assigned value (compared textureSheet, assigned logicalImage). */
            if (bundle->image[0] == logicalImage)
                bundle->image[0] = textureSheet;
        }
    }

    if (r_debugOptTex->integer != 0) {
        ri.Printf(R_PRINT_ALL, "merging %i shader(s):\n",
                  shaderCount);
    }
    for (shaderIndex = 0;
         shaderIndex < shaderCount;
         ++shaderIndex) {
        if (r_debugOptTex->integer != 0)
            ri.Printf(R_PRINT_ALL, "-> %s\n",
                      shaders[shaderIndex]->name);

        shaders[shaderIndex]->flags |= SHADER_FLAG_REMAPPED;
        shaders[shaderIndex]->remappedShader = targetShader;
    }
}

/* Source: CoDUOMP.exe 0x00503980..0x005039ca.
 *
 * Name and qsort signature: exact same-module Mac symbol
 * compare_mergable_shaders.
 *
 * Images are hunk-allocated as fixed-size records. Their physical sheet
 * address therefore provides the original primary ordering key; shaders on
 * the same sheet are then ordered by their complete merge compatibility. */
int32_t compare_mergable_shaders(const void *left,
                                 const void *right)
{
    shader_t *leftShader = *(shader_t **)left;
    shader_t *rightShader = *(shader_t **)right;
    int sheetOrder;

    /* Mac 0x88210: one result variable; Windows keeps its dead home store
     * after the inlined call site's branch is threaded (0x00503ab6). */
    sheetOrder = leftShader->primaryImage->link.textureSheet -
                 rightShader->primaryImage->link.textureSheet;
    if (sheetOrder == 0)
        sheetOrder = CompareMergableShaders(leftShader, rightShader,
                                            leftShader->primaryImage,
                                            rightShader->primaryImage);
    return sheetOrder;
}

/* Source: CoDUOMP.exe 0x005039d0..0x00503b15.
 *
 * Name and signature: exact same-module Mac symbol
 * R_MergeShadersForImageSheets.
 *
 * Consume the delayed-image marker once, discard shaders whose logical image
 * was not packed, sort the remaining shaders by physical sheet and compatible
 * state, then remap each equal run through one shared shader. */
void R_MergeShadersForImageSheets(void)
{
    shader_t *shaders[R_MAX_SHADERS];
    int count;
    int mergeIndex;
    int i;
    int first;
    int end;

    count = 0;
    for (i = 0; i < tr.numShaders; i++) {
        if (!(tr.shaders[i]->flags & SHADER_FLAG_DELAYED_IMAGES))
            continue;
        tr.shaders[i]->flags &= ~SHADER_FLAG_DELAYED_IMAGES;
        if (!tr.shaders[i]->primaryImage->link.textureSheet)
            tr.shaders[i]->primaryImage = NULL;
        else
            shaders[count++] = tr.shaders[i];
    }

    mergeIndex = 0;
    coduo_crt_qsort(shaders, count, sizeof(shaders[0]),
                    compare_mergable_shaders);

    /* Mac 0x88160: each candidate is compared through the qsort callback,
     * which Windows LTCG inlines. */
    for (first = 0; first < count; first = end) {
        for (end = first + 1; end < count; end++) {
            if (compare_mergable_shaders(&shaders[first], &shaders[end]))
                break;
        }
        R_MergeShaderList(&shaders[first], end - first, mergeIndex);
        mergeIndex++;
    }
}
#endif

#if !defined(RENDERER_SHADER_PARSE_C_PIECE) || RENDERER_SHADER_PARSE_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00503f30..0x0050409b.
 *
 * Name and void signature: exact same-module Mac symbol
 * BuildShaderChecksumLookup.
 *
 * Each entry retains the input cursor captured immediately before parsing
 * its shader-name token. A bucket's first definition lives directly in the
 * bucket; later collisions are prepended from the fixed 100000-node bank.
 * Capture the cursor before Com_Parse applies any pending unget rewind. */
void BuildShaderChecksumLookup(void)
{
    /* Retail 0x00503f31 reads the text pointer before the table clear. */
    char *parseCursor = s_shaderText;
    /* Retail 0x00504063 compares the strength-reduced node cursor signed. */
    int32_t collisionNodeCount;
    qboolean excessiveBraceDepth;

    memset(shaderChecksumLookup, 0,
           sizeof(shaderChecksumLookup));
    if (parseCursor == NULL)
        return;

    /* Retail 0x00503f4e..0x00503f53 clears both after the early return. */
    excessiveBraceDepth = qfalse;
    collisionNodeCount = 0;

    for (;;) {
        char *definitionText;
        char *token;
        uint16_t checksum;

        definitionText = parseCursor;
        token = Com_Parse(&parseCursor);

        if (token[0] == '\0')
            return;

        if (Q_stricmpn(token, "{",
                       R_SHADER_TOKEN_COMPARE_LIMIT) == 0) {
            Com_UngetToken();
            if (Com_SkipBracedSection(
                    &parseCursor, R_MAX_SHADER_BRACE_DEPTH) != qfalse) {
                ri.Printf(
                    R_PRINT_WARNING,
                    "Shader brace nesting depth exceeded... missing '}'?\n");
                excessiveBraceDepth = qtrue;
            }
            continue;
        }

        if (excessiveBraceDepth != qfalse) {
            ri.Printf(R_PRINT_WARNING,
                      "Look before shader '%s'\n", token);
            excessiveBraceDepth = qfalse;
        }

        /* RTCW `unsigned short checksum`: MOVZX ESI,AX at 0x00504048. */
        checksum = R_GenerateShaderHashValue(token);
        if (shaderChecksumLookup[checksum].definitionText == NULL) {
            shaderChecksumLookup[checksum].definitionText = definitionText;
        } else {
            shader_text_hash_node_t *node;

            if (collisionNodeCount >=
                R_MAX_SHADER_STRING_POINTERS) {
                ri.Error(
                    ERR_DROP,
                    "\x15" "MAX_SHADER_STRING_POINTERS exceeded, "
                    "too many shaders");
            }

            node = &shaderStringPointerList[
                collisionNodeCount++];
            node->definitionText = definitionText;
            node->next = shaderChecksumLookup[checksum].next;
            shaderChecksumLookup[checksum].next = node;
        }
    }
}

/* Source: CoDUOMP.exe 0x005040a0..0x005042ea.
 *
 * Name and void signature: exact same-module Mac symbol
 * ScanAndLoadShaderFiles.
 *
 * Ordinary renderer shaders are loaded first, followed by effect shaders.
 * The Windows function caps the combined list at 4096 entries, retains every
 * file buffer until the combined hunk string has been assembled, then frees
 * the buffers and both filesystem lists before building the definition
 * lookup. */
void ScanAndLoadShaderFiles(void)
{
    char **shaderFiles;
    char **fxShaderFiles;
    char *fileBuffers[R_MAX_SHADER_FILES];
    char fileName[MAX_QPATH];
    int32_t shaderFileCount;
    int32_t fxShaderFileCount;
    int32_t fileCount;
    int32_t shaderTextLength = 0;
    int32_t fileIndex;

    /* Retail 0x005040d4 reads the first count before the second listing. */
    shaderFiles = ri.FS_ListFiles(
        "scripts", ".shader", &shaderFileCount);
    fileCount = shaderFileCount;
    fxShaderFiles = ri.FS_ListFiles(
        "fxshaders", ".shader", &fxShaderFileCount);
    fileCount += fxShaderFileCount;

    if (shaderFiles == NULL || shaderFileCount == 0) {
        /* 0x005042c5..0x005042e1: retail returns without freeing either
         * file list (an original leak; memory-safe). */
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: no shader files found\n");
        return;
    }

    if (fileCount > R_MAX_SHADER_FILES)
        fileCount = R_MAX_SHADER_FILES;

    for (fileIndex = 0;
         fileIndex < fileCount;
         ++fileIndex) {
        if (fileIndex < shaderFileCount) {
            Com_sprintf(fileName, sizeof(fileName),
                        "scripts/%s", shaderFiles[fileIndex]);
        } else {
            Com_sprintf(
                fileName, sizeof(fileName), "fxshaders/%s",
                fxShaderFiles[fileIndex - shaderFileCount]);
        }

        if (r_debugOptTex->integer != 0)
            ri.Printf(R_PRINT_ALL, "...loading '%s'\n", fileName);

        shaderTextLength += ri.FS_ReadFile(
            fileName, (void **)&fileBuffers[fileIndex]);
        if (fileBuffers[fileIndex] == NULL) {
            ri.Error(
                ERR_DROP,
                va("EXE_ERR_COULDNT_LOAD\x15%s", fileName));
        }
    }

    s_shaderText = ri.Hunk_Alloc(
        (size_t)(shaderTextLength + fileCount * 2));
    for (fileIndex = 0;
         fileIndex < fileCount;
         ++fileIndex) {
        strcat(s_shaderText, "\n");
        strcat(s_shaderText, fileBuffers[fileIndex]);
    }

    for (fileIndex = fileCount - 1;
         fileIndex >= 0;
         --fileIndex) {
        /* Retail 0x0050428f clears each freed slot. */
        ri.FS_FreeFile(fileBuffers[fileIndex]);
        fileBuffers[fileIndex] = NULL;
    }

    ri.FS_FreeFileList(fxShaderFiles);
    ri.FS_FreeFileList(shaderFiles);
    BuildShaderChecksumLookup();
}

/* Source: CoDUOMP.exe 0x005042f0..0x0050437e.
 * Name and void signature: exact same-module Mac symbol
 * CreateDefaultShader. */
void CreateDefaultShader(void)
{
    shaderStage_t *const stage = &stages[0];
    textureBundle_t *const bundle = &stage->bundle[0];

    memset(&shader, 0,
           sizeof(shader));
    memset(stages, 0,
           sizeof(stages));
    strncpy(shader.name, "<default>",
            sizeof(shader.name) - 1);
    shader.name[
        sizeof(shader.name) - 1] = '\0';

    shader.lightmapIndex = LIGHTMAP_NONE;
    shader.flags = SHADER_FLAG_DEFAULTED;
    shader.surfaceFlags = SURF_NOIMPACT;
    bundle->image[0] = tr.defaultImage;
    bundle->texCoordComponentCount =
        R_INTERNAL_SHADER_TEXCOORD_COMPONENTS;
    bundle->textureEnvMode = GL_MODULATE;
    /* 0x00504369 activates the stage after its bundle is filled. */
    stage->flags = SHADER_STAGE_ACTIVE;
    stage->stateBits = GLS_DEPTHMASK_TRUE;

    tr.defaultShader = FinishShader();
}

/* Source: CoDUOMP.exe 0x00504380..0x005043d5.
 * Name and void signature: exact same-module Mac symbol
 * CreateShadowShader. */
void CreateShadowShader(void)
{
    memset(&shader, 0,
           sizeof(shader));
    memset(stages, 0,
           sizeof(stages));
    strncpy(shader.name, "<stencil shadow>",
            sizeof(shader.name) - 1);
    shader.name[
        sizeof(shader.name) - 1] = '\0';

    shader.lightmapIndex = LIGHTMAP_NONE;
    shader.sort = SHADER_SORT_STENCIL_SHADOW;
    tr.stencilShadowShader = FinishShader();
}

/* Source: CoDUOMP.exe 0x005043e0..0x005044af.
 * Name and void signature: exact same-module Mac symbol
 * CreateShowTrisShader. The blue channel distinguishes the optimized
 * renderer path: yellow when optimization is enabled, white otherwise. */
void CreateShowTrisShader(void)
{
    shaderStage_t *const stage = &stages[0];
    textureBundle_t *const bundle = &stage->bundle[0];

    memset(&shader, 0,
           sizeof(shader));
    memset(stages, 0,
           sizeof(stages));
    strncpy(shader.name, "<showtris>",
            sizeof(shader.name) - 1);
    shader.name[
        sizeof(shader.name) - 1] = '\0';

    shader.lightmapIndex = LIGHTMAP_NONE;
    shader.flags = SHADER_FLAG_NO_FOG;
    shader.surfaceFlags = SURF_NOIMPACT;
    shader.cullType = CT_TWO_SIDED;

    bundle->image[0] = tr.whiteImage;
    bundle->texCoordComponentCount =
        R_INTERNAL_SHADER_TEXCOORD_COMPONENTS;
    bundle->textureEnvMode = GL_MODULATE;
    /* Store order 0x0050445c..0x005044a0. */
    stage->flags = SHADER_STAGE_ACTIVE;
    stage->stateBits =
        GLS_DEPTHMASK_TRUE | GLS_POLYMODE_LINE;
    stage->rgbGen = CGEN_DEBUG_SURFACE_COUNT;
    stage->alphaGen = AGEN_UNSPECIFIED;
    if (r_optimize->integer) {
        stage->constantColor[0] = tr.identityLightByte;
        stage->constantColor[1] = tr.identityLightByte;
        stage->constantColor[2] = 0;
    } else {
        stage->constantColor[0] = tr.identityLightByte;
        stage->constantColor[1] = tr.identityLightByte;
        stage->constantColor[2] = tr.identityLightByte;
    }

    tr.showTrisShader = FinishShader();
}

/* Source: CoDUOMP.exe 0x005044b0..0x00504568.
 * Name and void signature: exact same-module Mac symbol
 * CreateShowImagesShader. */
void CreateShowImagesShader(void)
{
    shaderStage_t *const stage = &stages[0];
    textureBundle_t *const bundle = &stage->bundle[0];

    memset(&shader, 0,
           sizeof(shader));
    memset(stages, 0,
           sizeof(stages));
    strncpy(shader.name, "<showimages>",
            sizeof(shader.name) - 1);
    shader.name[
        sizeof(shader.name) - 1] = '\0';

    shader.lightmapIndex = LIGHTMAP_NONE;
    shader.flags = SHADER_FLAG_NO_FOG;
    shader.surfaceFlags = SURF_NOIMPACT;
    shader.cullType = CT_TWO_SIDED;

    bundle->image[0] = tr.whiteImage;
    bundle->texCoordComponentCount =
        R_INTERNAL_SHADER_TEXCOORD_COMPONENTS;
    bundle->textureEnvMode = GL_MODULATE;
    /* Store order 0x0050453e..0x00504558. */
    stage->flags = SHADER_STAGE_ACTIVE;
    stage->rgbGen = CGEN_IDENTITY_LIGHTING;
    stage->stateBits = GLS_DEPTHTEST_DISABLE;
    stage->alphaGen = AGEN_UNSPECIFIED;
    stage->constantColor[0] = tr.identityLightByte;
    stage->constantColor[1] = tr.identityLightByte;
    stage->constantColor[2] = tr.identityLightByte;

    tr.showImagesShader = FinishShader();
}

/* Source: CoDUOMP.exe 0x00504570..0x0050461c.
 * Name and void signature: exact same-module Mac symbol
 * CreateScreenShader. */
void CreateScreenShader(void)
{
    shaderStage_t *const stage = &stages[0];
    textureBundle_t *const bundle = &stage->bundle[0];

    memset(&shader, 0,
           sizeof(shader));
    memset(stages, 0,
           sizeof(stages));
    strncpy(shader.name, "<screen>",
            sizeof(shader.name) - 1);
    shader.name[
        sizeof(shader.name) - 1] = '\0';

    shader.lightmapIndex = LIGHTMAP_2D;
    shader.flags = SHADER_FLAG_NO_FOG;
    shader.surfaceFlags =
        SHADER_SURFACE_BASE_TEXCOORDS |
        SHADER_SURFACE_VERTEX_COLORS;
    shader.cullType = CT_TWO_SIDED;

    bundle->image[0] = tr.screenImage;
    bundle->texCoordComponentCount =
        R_INTERNAL_SHADER_TEXCOORD_COMPONENTS;
    bundle->textureEnvMode = GL_MODULATE;
    /* Store order 0x005045e9..0x00504610: flags, stateBits, then gens. */
    stage->flags = SHADER_STAGE_ACTIVE;
    stage->stateBits =
        GLS_SRCBLEND_SRC_ALPHA |
        GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA;
    stage->rgbGen = CGEN_EXACT_VERTEX;
    stage->alphaGen = AGEN_VERTEX;

    tr.screenImageShader = FinishShader();
}

/* Source: CoDUOMP.exe 0x00504620..0x00504642.
 * Name and void signature: exact same-module Mac symbol
 * CreateInternalShaders. */
void CreateInternalShaders(void)
{
    tr.numShaders = 0;
    CreateDefaultShader();
    CreateShadowShader();
    CreateShowTrisShader();
    CreateShowImagesShader();
    CreateScreenShader();
}

/* Source: CoDUOMP.exe 0x00504650..0x00504692.
 * Name and void signature: exact same-module Mac symbol
 * CreateExternalShaders. */
void CreateExternalShaders(void)
{
    tr.flareShader = R_FindShader(
        "flareShader", LIGHTMAP_NONE, qtrue,
        R_IMAGE_TRACK_EFFECT);
    tr.spotLightShader = R_FindShader(
        "spotLight", LIGHTMAP_NONE, qtrue,
        R_IMAGE_TRACK_EFFECT);
    tr.dlightShader = R_FindShader(
        "dlightshader", LIGHTMAP_NONE, qtrue,
        R_IMAGE_TRACK_EFFECT);
}

/* Source: CoDUOMP.exe 0x005046a0..0x0050472c.
 * Name and void signature: exact same-module Mac symbol R_InitShaders.
 * The Windows LTCG body inlines CreateInternalShaders and
 * CreateExternalShaders; the separately retained helper bodies above and
 * same-module Mac symbols prove the original source-level factoring. */
void R_InitShaders(void)
{
    glfogNum = 0;
    ri.Printf(R_PRINT_ALL, "Initializing Shaders\n");
    memset(hashTable, 0,
           sizeof(hashTable));

    CreateInternalShaders();
    ScanAndLoadShaderFiles();
    CreateExternalShaders();
}
#endif
