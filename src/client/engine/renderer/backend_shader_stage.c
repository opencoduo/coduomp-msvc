#ifndef BACKEND_SHADER_STAGE_C_DECLS
#define BACKEND_SHADER_STAGE_C_DECLS
#include "reference_client_crt.h"
#include "backend.h"

#include "../math/vector_math.h"
#include "math/q_math.h"
#include "../platform/crt_boundary.h"
#include "gl_api.h"
#include "gl_state.h"

#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

float Q_rsqrt(float number);

#define FUNCTABLE_SIZE 1024
#define FUNCTABLE_MASK (FUNCTABLE_SIZE - 1)
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

enum {
    RB_ANIMATION_FRAME_FRACTION_BITS = 10,
    RB_ANIMATION_FRAME_SCALE = 1 << RB_ANIMATION_FRAME_FRACTION_BITS
};

/* Source: CoDUOMP.exe 0x00521c20..0x00521fb0.
 * Name: exact same-module Mac symbol DeformText. The original replaces the
 * input quad with one atlas-mapped quad per non-space byte. Its center and
 * height come from the first four input vertices; the first staged normal
 * supplies the horizontal direction. */
/* Retail stores and reloads its float temporaries (the -0.75 width scale,
 * len - 1, each row/column conversion): the body is float-consistent. */
/* Source: CoDUOMP.exe 0x00523990..0x005239a0.
 * The Windows compiler retained this out-of-line copy of the renderer's
 * inline x87 FISTP conversion while expanding the same operation at its live
 * call sites. No Mac traceback name survives; this role name distinguishes
 * its active-rounding-mode behavior from the CRT `_ftol2` helper. */
typedef enum renderer_dlight_clip_bits_e {
    R_DLIGHT_CLIP_S_LOW  = 0x01,
    R_DLIGHT_CLIP_S_HIGH = 0x02,
    R_DLIGHT_CLIP_T_LOW  = 0x04,
    R_DLIGHT_CLIP_T_HIGH = 0x08,
    R_DLIGHT_CLIP_Z_HIGH = 0x10,
    R_DLIGHT_CLIP_Z_LOW  = 0x20
}
renderer_dlight_clip_bits_t;
/* Vertex, color and first texture-coordinate arrays of a stage pass. */
#define GLS_CLIENT_STAGE_ARRAYS \
    (GLS_CLIENT_VERTEX_ARRAY | GLS_CLIENT_COLOR_ARRAY | GLS_CLIENT_TEXCOORD0_ARRAY)

/* Source: CoDUOMP.exe 0x0051d810..0x0051e182.
 * Name and source-level calls to RB_GetBuffersNV, RB_SetupMultitexture,
 * GL_State, and GL_DrawElements: exact same-module Mac symbols. The four
 * common packed layouts are written sequentially through one output cursor;
 * the general layout writes each enabled array at its record offset, one
 * explicit block per texture unit (0x0051dd23..0x0051e03d test the eight
 * unit flags without reading maxActiveTextures). Every element is copied
 * with a 32-bit MOV. The record tail is zero-filled up to the next 32-byte
 * boundary of the output cursor (0x0051e0fe..0x0051e11a). */
#define RB_STAGE_TEXCOORD_COMPONENTS_2D 2
#define RB_STAGE_VERTEX_COMPONENTS_3D 3
#define RB_STAGE_VERTEX_COMPONENTS_4D 4
#define RB_STAGE_TEXCOORD_COMPONENTS_3D 3
#define RB_STAGE_TEXCOORD_COMPONENTS_4D 4
#define RB_STAGE_OUTPUT_ALIGNMENT_MASK (R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1)

#define RB_STAGE_RECORD_FLOAT(offset, component) \
    (((float *)((uint8_t *)out + (offset)))[component])

#define RB_STAGE_COPY_TEXCOORDS(unit) \
    if (stage->flags & (SHADER_STAGE_TEXCOORD_ARRAY0 << (unit))) { \
        RB_STAGE_RECORD_FLOAT(texCoordOffset[unit], 0) = *texCoords[unit]++; \
        RB_STAGE_RECORD_FLOAT(texCoordOffset[unit], 1) = *texCoords[unit]++; \
        if (texCoordCount[unit] >= RB_STAGE_TEXCOORD_COMPONENTS_3D) { \
            RB_STAGE_RECORD_FLOAT(texCoordOffset[unit], 2) = *texCoords[unit]++; \
            if (texCoordCount[unit] == RB_STAGE_TEXCOORD_COMPONENTS_4D) \
                RB_STAGE_RECORD_FLOAT(texCoordOffset[unit], 3) = *texCoords[unit]++; \
        } \
    }

#pragma warning(disable : 4035) /* the asm block leaves the result in EAX */
#pragma warning(default : 4035)
/* Declarations for objects defined in a later piece of this file. */
extern vec3_t rbSpecularLightOrigin;

#endif /* BACKEND_SHADER_STAGE_C_DECLS */

#if !defined(BACKEND_SHADER_STAGE_C_PIECE) || BACKEND_SHADER_STAGE_C_PIECE == 1
/* 0x03984d40..0x04884da7: Quake III tr_shade.c data. Retail common data is allocated by object in reverse
 * load order; tess lies between the tr_flares and tr_scene commons, the tr_shade position. */
shaderCommands_t tess;
/* RTCW tr_shade.c `static qboolean setArraysOnce;` (region 1 0x0387be98). RB_StageIteratorGeneric sets this
 * while the client arrays point at the generated tessellation storage before stage processing;
 * RB_ComputeTexCoords must therefore copy even an otherwise unmodified base coordinate set. */
static qboolean setArraysOnce;

/* Quake 3 tr_shade.c strip counters c_vertexes/c_begins (region 1 0x0387be9c and 0x0387bea0; the Quake 3
 * names give retail's key order). No executable range outside R_DrawStripElements reads
 * either counter. */
static int32_t c_vertexes;
static int32_t c_begins;

/* Source: CoDUOMP.exe 0x004e9f70..0x004ea173.
 * Name: exact same-module Mac symbol RB_ChooseSurfaceCountColor. Values above
 * showtris level 6 use the Windows-domain random provider, seeded from this
 * surface's total vertex/index workload and restored to the saved rand output
 * afterwards. Lower levels use fixed workload bands. */
void RB_ChooseSurfaceCountColor(int32_t indexCount, uint8_t color[4])
{
    if (r_showtris->integer > 6) {
        int savedRandom;
        vec3_t randomColor;

        savedRandom = rand();
        srand((tess.shader->sortedIndex + indexCount) * 31337);
        randomColor[0] = rand() * (1.0f / 32768.0f);
        randomColor[1] = rand() * (1.0f / 32768.0f);
        randomColor[2] = rand() * (1.0f / 32768.0f);
        VectorNormalize(randomColor);
        /* Retail 0x004e9ff7 inlines FastRound once per component, unrolled
         * (three statements); each inlined copy homes its double bias on
         * the stack, which is the 8-byte alignment demand its callers pad
         * for. Retail tests the > 3000 band before the 1200..3000 band. */
        color[0] = FastRound(randomColor[0] * 255.0f);
        color[1] = FastRound(randomColor[1] * 255.0f);
        color[2] = FastRound(randomColor[2] * 255.0f);
        srand(savedRandom);
    } else if (indexCount <= 30) {
        color[0] = tr.identityLightByte;
        color[1] = tr.identityLightByte;
        color[2] = tr.identityLightByte;
    } else if (indexCount <= 150) {
        color[0] = tr.identityLightByte;
        color[1] = tr.identityLightByte >> 1;
        color[2] = tr.identityLightByte >> 1;
    } else if (indexCount <= 450) {
        color[0] = tr.identityLightByte;
        color[1] = 0;
        color[2] = 0;
    } else if (indexCount <= 1200) {
        color[0] = tr.identityLightByte;
        color[1] = tr.identityLightByte;
        color[2] = 0;
    } else if (indexCount > 3000) {
        color[0] = 0;
        color[1] = tr.identityLightByte;
        color[2] = 0;
    } else {
        color[0] = tr.identityLightByte >> 2;
        color[1] = tr.identityLightByte >> 2;
        color[2] = tr.identityLightByte;
    }

    color[3] = 255;
}

/* Source: CoDUOMP.exe 0x004ea180..0x004ea19a.
 * Name: exact same-module Mac symbol RB_SetSurfaceCountColor. */
void RB_SetSurfaceCountColor(int32_t indexCount)
{
    uint8_t color[4];

    RB_ChooseSurfaceCountColor(indexCount, color);
    qglColor4ubv(color);
}

/* Source: CoDUOMP.exe 0x004ea1a0..0x004ea267.
 * Name: exact same-module Mac symbol RB_MakeNormalVectors. The Windows caller
 * at 0x004ebabb identifies the input as tess.stageNormals and the two outputs
 * as the tangent-space arrays at original offsets +0x580000 and +0x4c0000. */
void RB_MakeNormalVectors(const vec3_t normal, vec3_t tangent,
                          vec3_t bitangent)
{
    float inverse;
    float square0;
    float shared;
    float square1;

    /* Retail 0x004ea1b0 forms all three products before the first store
     * (the outputs may alias the input); bitangent[0] rereads the input. */
    if (normal[0] > -1.0f) {
        inverse = 1.0f / (normal[0] + 1.0f);
        square0 = normal[1] * normal[1] * inverse;
        shared = normal[2] * normal[1] * inverse;
        square1 = normal[2] * normal[2] * inverse;

        tangent[0] = normal[1];
        tangent[1] = square0 - 1.0f;
        tangent[2] = shared;
        bitangent[0] = normal[2];
        bitangent[1] = shared;
        bitangent[2] = square1 - 1.0f;
        return;
    }

    inverse = 1.0f / (normal[2] + 1.0f);
    square0 = normal[0] * normal[0] * inverse;
    shared = normal[1] * normal[0] * inverse;
    square1 = normal[1] * normal[1] * inverse;

    tangent[0] = -shared;
    tangent[1] = 1.0f - square1;
    tangent[2] = -normal[1];
    bitangent[0] = square0 - 1.0f;
    bitangent[1] = shared;
    bitangent[2] = normal[0];
}

/* Source: CoDUOMP.exe 0x004ea270..0x004ea3a6.
 * Name: exact same-module Mac symbol R_DrawStripElements. The callback is the
 * active qglArrayElement dispatch entry supplied by R_DrawElements. Retail
 * keeps Q3's int last[3] cache (0x004ea276 reserves it; last[1] lives at
 * [esp+0x10]) and its even/odd comparison operand order. */
static void R_DrawStripElements(int32_t indexCount, const uint16_t *indexes,
                                renderer_gl_array_element_func_t element)
{
    int32_t i;
    int32_t last[3] = {-1, -1, -1};
    qboolean even;

    c_begins++;

    if (indexCount <= 0)
        return;

    qglBegin(GL_TRIANGLE_STRIP);

    /* prime the strip */
    element(indexes[0]);
    element(indexes[1]);
    element(indexes[2]);
    c_vertexes += 3;

    last[0] = indexes[0];
    last[1] = indexes[1];
    last[2] = indexes[2];

    even = qfalse;

    for (i = 3; i < indexCount; i += 3) {
        /* odd numbered triangle in potential strip */
        if (!even) {
            /* check previous triangle to see if we're continuing a strip */
            if (indexes[i + 0] == last[2] && indexes[i + 1] == last[1]) {
                element(indexes[i + 2]);
                c_vertexes++;
                even = qtrue;
            } else {
                /* otherwise we're done with this strip so finish it and
                 * start a new one */
                qglEnd();

                qglBegin(GL_TRIANGLE_STRIP);
                c_begins++;

                element(indexes[i + 0]);
                element(indexes[i + 1]);
                element(indexes[i + 2]);

                c_vertexes += 3;

                even = qfalse;
            }
        } else {
            /* check previous triangle to see if we're continuing a strip */
            if (last[2] == indexes[i + 1] && last[0] == indexes[i + 0]) {
                element(indexes[i + 2]);
                c_vertexes++;

                even = qfalse;
            } else {
                /* otherwise we're done with this strip so finish it and
                 * start a new one */
                qglEnd();

                qglBegin(GL_TRIANGLE_STRIP);
                c_begins++;

                element(indexes[i + 0]);
                element(indexes[i + 1]);
                element(indexes[i + 2]);
                c_vertexes += 3;

                even = qfalse;
            }
        }

        /* cache the last three vertices */
        last[0] = indexes[i + 0];
        last[1] = indexes[i + 1];
        last[2] = indexes[i + 2];
    }

    qglEnd();
}

/* Source: CoDUOMP.exe 0x004ea3b0..0x004ea41f.
 * Name: exact same-module Mac symbol R_DrawElements. Q3 selector shape: the
 * automatic mode assigns the selected primitive and MSVC threads both
 * assignments into the two draw paths (0x004ea3bc, 0x004ea3c6). The
 * GL_DrawElements call is inlined in the Windows direct-draw path. */
void R_DrawElements(int32_t indexCount, const uint16_t *indexes)
{
    int32_t primitives;

    primitives = r_primitives->integer;

    /* default is to use triangles if compiled vertex arrays are present */
    if (primitives == R_PRIMITIVES_AUTOMATIC) {
        if (qglLockArraysEXT)
            primitives = R_PRIMITIVES_DRAW_ELEMENTS;
        else
            primitives = R_PRIMITIVES_ARRAY_ELEMENTS;
    }

    if (primitives == R_PRIMITIVES_DRAW_ELEMENTS) {
        GL_DrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_SHORT, indexes);
        return;
    }

    if (primitives == R_PRIMITIVES_ARRAY_ELEMENTS) {
        R_DrawStripElements(indexCount, indexes, qglArrayElement);
        return;
    }
}

/* Source: CoDUOMP.exe 0x004ea420..0x004ea4d7.
 * Name and argument order: exact same-module Mac symbol RB_GetAnimatedImage
 * (PowerPC r3=textureUnit forwarded to RB_UploadWaterTexture, r4=bundle). The two x87
 * products are retained until one binary32 store; FISTP then uses the active
 * floating-point rounding mode and signed 32-bit range before the ten
 * fixed-point fraction bits are discarded. Out-of-range results select the
 * first image through the negative-index clamp below. */
image_t *RB_GetAnimatedImage(int32_t textureUnit, textureBundle_t *bundle)
{
    int32_t imageIndex;

    if (bundle->isVideoMap != 0) {
        ri.CIN_RunCinematic(bundle->videoMapHandle);
        ri.CIN_UploadCinematic(bundle->videoMapHandle);
        return tr.scratchImages[bundle->videoMapHandle];
    }

    if (bundle->waterMap != NULL) {
        RB_UploadWaterTexture(bundle->waterMap, tr.refdef.time,
                              textureUnit);
        return bundle->image[0];
    }

    if (bundle->numImageAnimations <= 1)
        return bundle->image[0];

    imageIndex = RB_X87RoundFloatToInt(
        tess.shaderTime * bundle->imageAnimationSpeed *
        RB_ANIMATION_FRAME_SCALE) >> RB_ANIMATION_FRAME_FRACTION_BITS;
    if (imageIndex < 0)
        imageIndex = 0;

    if (bundle->clampAnimation != 0) {
        if (imageIndex >= bundle->numImageAnimations)
            imageIndex = bundle->numImageAnimations - 1;
    } else {
        imageIndex %= bundle->numImageAnimations;
    }

    return bundle->image[imageIndex];
}

/* Source: CoDUOMP.exe 0x004ea4e0..0x004ea4f9.
 * Name: exact same-module Mac symbol RB_BindAnimatedImage. Retail has no
 * direct call to 0x004ea4e0: every caller inlines it, computing the bundle
 * register argument before pushing glState.currenttmu (0x004ecd02). */
__forceinline void RB_BindAnimatedImage(textureBundle_t *bundle)
{
    image_t *image = RB_GetAnimatedImage(glState.currenttmu, bundle);

    GL_Bind(image);
}

/* Source: CoDUOMP.exe 0x004ea500..0x004ea8ce.
 * Name and argument order: exact same-module Mac symbol RB_EnableTMU (PowerPC
 * r3=textureUnit, r4=bundle). Besides binding the stage's
 * selected image, this installs ARB texture-combine and NV texture-shader
 * state. The per-unit caches are updated exactly where the Windows body
 * updates them; merely inspecting a different unit does not change the active
 * server TMU. Retail caches only the image target (EBP); every combine and
 * texture-shader operand is reloaded through the bundle after each GL call,
 * and the constant-eye case falls through into the dot-product case. */
void RB_EnableTMU(int32_t textureUnit, textureBundle_t *bundle)
{
    uint32_t textureEnvMode;
    image_t *image;
    uint32_t target;

    textureEnvMode = bundle->textureEnvMode;
    if (bundle->isLightmap && r_lightmap->integer)
        textureEnvMode = GL_REPLACE;

    image = RB_GetAnimatedImage(textureUnit, bundle);
    target = image->target;
    if (glState.currentTextureTargets[textureUnit] != target ||
        image->texnum != glState.currenttextures[textureUnit] ||
        textureEnvMode != glState.texEnv[textureUnit]) {
        if (textureUnit != glState.currenttmu) {
            qglActiveTextureARB(GL_TEXTURE0_ARB + textureUnit);
            glState.currenttmu = textureUnit;
        }

        if (glState.currentTextureTargets[textureUnit] != target) {
            if (glState.currentTextureTargets[textureUnit])
                qglDisable(glState.currentTextureTargets[textureUnit]);
            qglEnable(target);
            glState.currentTextureTargets[textureUnit] = target;
        }
        if (image->texnum != glState.currenttextures[textureUnit]) {
            image->frameUsed = tr.frameCount;
            qglBindTexture(target, image->texnum);
            glState.currenttextures[textureUnit] = image->texnum;
        }
        if (textureEnvMode != glState.texEnv[textureUnit]) {
            qglTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, textureEnvMode);
            glState.texEnv[textureUnit] = textureEnvMode;
        }
    }

    if (textureEnvMode == GL_COMBINE_ARB) {
        if (textureUnit != glState.currenttmu) {
            qglActiveTextureARB(GL_TEXTURE0_ARB + textureUnit);
            glState.currenttmu = textureUnit;
        }
        qglTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, bundle->textureCombine->environmentColor);
        qglTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB_ARB, bundle->textureCombine->rgb.operation);
        qglTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE_ARB, bundle->textureCombine->rgb.scale);
        qglTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB_ARB, bundle->textureCombine->rgb.sources[0]);
        qglTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB_ARB, bundle->textureCombine->rgb.sources[1]);
        qglTexEnvi(GL_TEXTURE_ENV, GL_SOURCE2_RGB_ARB, bundle->textureCombine->rgb.sources[2]);
        qglTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB_ARB, bundle->textureCombine->rgb.operands[0]);
        qglTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_RGB_ARB, bundle->textureCombine->rgb.operands[1]);
        qglTexEnvi(GL_TEXTURE_ENV, GL_OPERAND2_RGB_ARB, bundle->textureCombine->rgb.operands[2]);
        qglTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA_ARB, bundle->textureCombine->alpha.operation);
        qglTexEnvf(GL_TEXTURE_ENV, GL_ALPHA_SCALE, bundle->textureCombine->alpha.scale);
        qglTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA_ARB, bundle->textureCombine->alpha.sources[0]);
        qglTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_ALPHA_ARB, bundle->textureCombine->alpha.sources[1]);
        qglTexEnvi(GL_TEXTURE_ENV, GL_SOURCE2_ALPHA_ARB, bundle->textureCombine->alpha.sources[2]);
        qglTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA_ARB, bundle->textureCombine->alpha.operands[0]);
        qglTexEnvi(GL_TEXTURE_ENV, GL_OPERAND1_ALPHA_ARB, bundle->textureCombine->alpha.operands[1]);
        qglTexEnvi(GL_TEXTURE_ENV, GL_OPERAND2_ALPHA_ARB, bundle->textureCombine->alpha.operands[2]);
    }

    if (!bundle->textureShader)
        return;
    if (!bundle->textureShader->operation && !glState.textureShaderEnabled[textureUnit])
        return;

    if (textureUnit != glState.currenttmu) {
        qglActiveTextureARB(GL_TEXTURE0_ARB + textureUnit);
        glState.currenttmu = textureUnit;
    }
    qglTexEnvi(GL_TEXTURE_SHADER_NV, GL_SHADER_OPERATION_NV, bundle->textureShader->operation);

    switch (bundle->textureShader->operation) {
    case GL_CULL_FRAGMENT_NV:
        qglTexEnvfv(GL_TEXTURE_SHADER_NV, GL_CULL_MODES_NV, bundle->textureShader->parameters.floats);
        break;
    case GL_DEPENDENT_AR_TEXTURE_2D_NV:
    case GL_DEPENDENT_GB_TEXTURE_2D_NV:
        qglTexEnvi(GL_TEXTURE_SHADER_NV, GL_PREVIOUS_TEXTURE_INPUT_NV, bundle->textureShader->previousTextureInput);
        break;
    case GL_DOT_PRODUCT_CONST_EYE_REFLECT_CUBE_MAP_NV:
        qglTexEnvfv(GL_TEXTURE_SHADER_NV, GL_CONST_EYE_NV, bundle->textureShader->parameters.floats);
        /* fall through */
    case GL_DOT_PRODUCT_NV:
    case GL_DOT_PRODUCT_TEXTURE_2D_NV:
    case GL_DOT_PRODUCT_TEXTURE_CUBE_MAP_NV:
    case GL_DOT_PRODUCT_DIFFUSE_CUBE_MAP_NV:
    case GL_DOT_PRODUCT_REFLECT_CUBE_MAP_NV:
        qglTexEnvi(GL_TEXTURE_SHADER_NV, GL_PREVIOUS_TEXTURE_INPUT_NV, bundle->textureShader->previousTextureInput);
        qglTexEnvi(GL_TEXTURE_SHADER_NV, GL_RGBA_UNSIGNED_DOT_PRODUCT_MAPPING_NV, bundle->textureShader->dotProductMapping);
        break;
    }

    glState.textureShaderEnabled[textureUnit] = bundle->textureShader->operation != 0;
}

/* Source: CoDUOMP.exe 0x004ea900..0x004ea96e.
 * Name: same-module Mac symbol RB_DisableTMU. */
void RB_DisableTMU(int32_t textureUnit)
{
    if (glState.currentTextureTargets[textureUnit] == 0)
        return;

    if (textureUnit != glState.currenttmu) {
        qglActiveTextureARB(GL_TEXTURE0_ARB + textureUnit);
        glState.currenttmu = textureUnit;
    }

    qglDisable(glState.currentTextureTargets[textureUnit]);
    glState.currentTextureTargets[textureUnit] = 0;

    if (glState.textureShaderEnabled[textureUnit] != qfalse) {
        qglTexEnvi(GL_TEXTURE_SHADER_NV, GL_SHADER_OPERATION_NV, 0);
        glState.textureShaderEnabled[textureUnit] = qfalse;
    }
}

/* Source: CoDUOMP.exe 0x004ea970..0x004ea996.
 * Name: exact same-module Mac symbol RB_SetupTmu. */
void RB_SetupTmu(int32_t textureUnit, shaderStage_t *stage)
{
    if (stage->bundle[textureUnit].textureEnvMode != 0)
        RB_EnableTMU(textureUnit, &stage->bundle[textureUnit]);
    else
        RB_DisableTMU(textureUnit);
}

/* Source: CoDUOMP.exe 0x004ea9a0..0x004eaa0d.
 * Name: exact same-module Mac symbol RB_EnableClientTmu. The array bit is
 * shifted by the cached client unit, which retail reloads after the
 * glEnableClientState call (0x004ea9da). */
void RB_EnableClientTmu(int32_t textureUnit,
                        const textureBundle_t *bundle,
                        const void *texCoords, int32_t vertexStride)
{
    if (glState.currentClientTmu != textureUnit) {
        qglClientActiveTextureARB(GL_TEXTURE0_ARB + textureUnit);
        glState.currentClientTmu = textureUnit;
    }
    if (!(glState.clientStateBits & (1 << glState.currentClientTmu))) {
        qglEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glState.clientStateBits |= 1 << glState.currentClientTmu;
    }
    qglTexCoordPointer(bundle->texCoordComponentCount, GL_FLOAT,
                       vertexStride, texCoords);
}

/* Source: CoDUOMP.exe 0x004eaa10..0x004eaa58.
 * Name: exact same-module Mac symbol RB_DisableClientTmu. */
void RB_DisableClientTmu(int32_t textureUnit)
{
    /* No named bit local: retail's inlined loop copies in RB_SetupMultitexture
     * and RB_SetupMultitextureATI test the state word first and build the
     * client-unit argument in ECX (`test eax,edi`, `lea ecx,[esi+0x84c0]`,
     * 0x004eaf36/0x004eaf42, 0x004eb0bb/0x004eb0c7); a named local gives
     * `test edi,eax` and `lea eax` there. The standalone body
     * is the same either way. */
    if (!(glState.clientStateBits & (1 << textureUnit)))
        return;

    if (glState.currentClientTmu != textureUnit) {
        qglClientActiveTextureARB(GL_TEXTURE0_ARB + textureUnit);
        glState.currentClientTmu = textureUnit;
    }
    qglDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glState.clientStateBits &= ~(1 << textureUnit);
}

/* Source: CoDUOMP.exe 0x004eaa60..0x004eaa96.
 * Name and argument order: exact same-module Mac symbol RB_SetupClientTmu. */
void RB_SetupClientTmu(
    int32_t textureUnit, shaderStage_t *stage,
    const void *const baseTexCoords[R_MAX_TEXTURE_UNITS],
    int32_t vertexStride)
{
    if (stage->bundle[textureUnit].textureEnvMode != 0) {
        RB_EnableClientTmu(textureUnit, &stage->bundle[textureUnit],
                           baseTexCoords[textureUnit], vertexStride);
    } else {
        RB_DisableClientTmu(textureUnit);
    }
}

/* Source: CoDUOMP.exe 0x004eaaa0..0x004eab17.
 * Name: exact same-module Mac symbol RB_EnableClientTmuATI. Unlike the client
 * pointer path, ATI array objects receive the object-buffer handle and a byte
 * offset into that buffer as separate scalar arguments. */
void RB_EnableClientTmuATI(int32_t textureUnit,
                           const textureBundle_t *bundle,
                           uint32_t objectBuffer, uint32_t texCoordOffset,
                           int32_t vertexStride)
{
    if (glState.currentClientTmu != textureUnit) {
        qglClientActiveTextureARB(GL_TEXTURE0_ARB + textureUnit);
        glState.currentClientTmu = textureUnit;
    }
    if (!(glState.clientStateBits & (1 << glState.currentClientTmu))) {
        qglEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glState.clientStateBits |= 1 << glState.currentClientTmu;
    }
    qglArrayObjectATI(GL_TEXTURE_COORD_ARRAY,
                      bundle->texCoordComponentCount, GL_FLOAT,
                      vertexStride, objectBuffer, texCoordOffset);
}

/* Source: CoDUOMP.exe 0x004eab20..0x004eab5b.
 * Name and argument order: exact same-module Mac symbol
 * RB_SetupClientTmuATI. */
void RB_SetupClientTmuATI(
    int32_t textureUnit, shaderStage_t *stage, uint32_t objectBuffer,
    const uint32_t texCoordOffsets[R_MAX_TEXTURE_UNITS],
    int32_t vertexStride)
{
    if (stage->bundle[textureUnit].textureEnvMode != 0) {
        RB_EnableClientTmuATI(textureUnit, &stage->bundle[textureUnit],
                              objectBuffer,
                              texCoordOffsets[textureUnit], vertexStride);
    } else {
        RB_DisableClientTmu(textureUnit);
    }
}

/* Source: CoDUOMP.exe 0x004eab60..0x004ead54.
 * Name: exact same-module Mac symbol RB_SetupRegisterCombiners. */
void RB_SetupRegisterCombiners(
    renderer_register_combiners_t *registerCombiners)
{
    int32_t stageIndex;
    int32_t inputIndex;

    qglCombinerParameterfvNV(GL_CONSTANT_COLOR0_NV, registerCombiners->constantColors[0]);
    qglCombinerParameterfvNV(GL_CONSTANT_COLOR1_NV, registerCombiners->constantColors[1]);
    qglCombinerParameteriNV(GL_NUM_GENERAL_COMBINERS_NV, registerCombiners->generalCombinerCount);

    if (glConfig.registerCombinerMode >= R_REGISTER_COMBINERS_NV2) {
        if (registerCombiners->perStageConstants != qfalse)
            qglEnable(GL_PER_STAGE_CONSTANTS_NV);
        else
            qglDisable(GL_PER_STAGE_CONSTANTS_NV);
    }

    /* Retail 0x004eabd4 walks separate RGB and alpha portion pointers (the
     * alpha inputs are addressed through their distance from the RGB
     * inputs) and strength-reduces the combiner and variable enums. */
    for (stageIndex = 0; stageIndex < registerCombiners->generalCombinerCount; ++stageIndex) {
        const renderer_combiner_portion_t *rgb = &registerCombiners->general[stageIndex].rgb;
        const renderer_combiner_portion_t *alpha = &registerCombiners->general[stageIndex].alpha;

        for (inputIndex = 0; inputIndex < R_NV_COMBINER_INPUT_COUNT; ++inputIndex) {
            qglCombinerInputNV(GL_COMBINER0_NV + stageIndex, GL_RGB, GL_VARIABLE_A_NV + inputIndex,
                               rgb->inputs[inputIndex].input, rgb->inputs[inputIndex].mapping,
                               rgb->inputs[inputIndex].componentUsage);
            qglCombinerInputNV(GL_COMBINER0_NV + stageIndex, GL_ALPHA, GL_VARIABLE_A_NV + inputIndex,
                               alpha->inputs[inputIndex].input, alpha->inputs[inputIndex].mapping,
                               alpha->inputs[inputIndex].componentUsage);
        }

        qglCombinerOutputNV(GL_COMBINER0_NV + stageIndex, GL_RGB, rgb->output.abOutput, rgb->output.cdOutput,
                            rgb->output.sumOutput, rgb->output.scale, rgb->output.bias,
                            rgb->output.flags[R_NV_OUTPUT_AB_DOT_PRODUCT], rgb->output.flags[R_NV_OUTPUT_CD_DOT_PRODUCT],
                            rgb->output.flags[R_NV_OUTPUT_MUX_SUM]);
        qglCombinerOutputNV(GL_COMBINER0_NV + stageIndex, GL_ALPHA, alpha->output.abOutput, alpha->output.cdOutput,
                            alpha->output.sumOutput, alpha->output.scale, alpha->output.bias,
                            alpha->output.flags[R_NV_OUTPUT_AB_DOT_PRODUCT], alpha->output.flags[R_NV_OUTPUT_CD_DOT_PRODUCT],
                            alpha->output.flags[R_NV_OUTPUT_MUX_SUM]);

        if (registerCombiners->perStageConstants != qfalse) {
            qglCombinerStageParameterfvNV(GL_COMBINER0_NV + stageIndex, GL_CONSTANT_COLOR0_NV,
                                          registerCombiners->general[stageIndex].constantColors[0]);
            qglCombinerStageParameterfvNV(GL_COMBINER0_NV + stageIndex, GL_CONSTANT_COLOR1_NV,
                                          registerCombiners->general[stageIndex].constantColors[1]);
        }
    }

    for (inputIndex = 0; inputIndex < R_NV_FINAL_COMBINER_INPUT_COUNT; ++inputIndex) {
        qglFinalCombinerInputNV(GL_VARIABLE_A_NV + inputIndex, registerCombiners->final.inputs[inputIndex].input,
                                registerCombiners->final.inputs[inputIndex].mapping,
                                registerCombiners->final.inputs[inputIndex].componentUsage);
    }

    GL_CheckErrors("RB_SetupRegisterCombiners");
}

/* Source: CoDUOMP.exe 0x004ead60..0x004eae46.
 * Name: exact same-module Mac symbol RB_SetupVertexProgram. Program-local
 * parameters (retail calls the glProgramLocalParameter4fvARB/4fARB entries
 * 0x04898f3c/0x048991bc) 0 and 1 are positions in the current model space; parameter 2
 * is the current light's scaled diffuse color and parameter 3 contains its
 * attenuation coefficients. */
void RB_SetupVertexProgram(renderer_vertex_program_t *vertexProgram)
{
    vec4_t parameter;

    if (vertexProgram != glState.currentVertexProgram) {
        qglBindProgramARB(GL_VERTEX_PROGRAM_ARB, vertexProgram->glProgramName);
        glState.currentVertexProgram = vertexProgram;
    }

    GlobalPositionToLocal(
        backEnd.viewParms.orientation.origin, parameter);
    parameter[3] = 1.0f;
    qglProgramLocalParameter4fvARB(GL_VERTEX_PROGRAM_ARB, 0, parameter);

    if (backEnd.currentLight == NULL)
        return;

    GlobalPositionToLocal(backEnd.currentLight->position, parameter);
    parameter[3] = 1.0f;
    qglProgramLocalParameter4fvARB(GL_VERTEX_PROGRAM_ARB, 1, parameter);

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    parameter[0] = backEnd.currentLightScale *
                   backEnd.currentLight->diffuse[0];
    parameter[1] = backEnd.currentLightScale *
                   backEnd.currentLight->diffuse[1];
    parameter[2] = backEnd.currentLightScale *
                   backEnd.currentLight->diffuse[2];
    parameter[3] = backEnd.currentLightScale *
                   backEnd.currentLight->diffuse[3];
    qglProgramLocalParameter4fvARB(GL_VERTEX_PROGRAM_ARB, 2,
                                   backEnd.currentLight->diffuse);

    qglProgramLocalParameter4fARB(
        GL_VERTEX_PROGRAM_ARB, 3,
        backEnd.currentLight->constantAttenuation,
        backEnd.currentLight->linearAttenuation,
        backEnd.currentLight->quadraticAttenuation, 1.0f);
}

/* Source: CoDUOMP.exe 0x004eae50..0x004eae65.
 * Name: exact same-module Mac symbol GL_BindFragmentShaderATI. Repeated
 * Windows inline instances additionally prove the cached-binding comparison,
 * GL call, and cache update; R_DeleteFragmentShaders contains the shader-zero
 * instance at 0x004c5089..0x004c50a3. */
void GL_BindFragmentShaderATI(uint32_t shader)
{
    if (shader == glState.currentFragmentShader)
        return;

    qglBindFragmentShaderATI(shader);
    glState.currentFragmentShader = shader;
}

/* Source: CoDUOMP.exe 0x004eae70..0x004eafe6.
 * Name: exact same-module Mac symbol RB_SetupMultitexture. This routine keeps
 * both the client texture-coordinate arrays and the server texture units in
 * sync for every hardware unit before installing the stage's extension
 * programs. */
void RB_SetupMultitexture(
    shaderStage_t *stage,
    const void *const baseTexCoords[R_MAX_TEXTURE_UNITS],
    int32_t vertexStride)
{
    int32_t originalClientTmu;
    int32_t originalTmu;
    int32_t textureUnit;

    /* Mac 0x85370 calls RB_SetupClientTmu and RB_SetupTmu (retail inlines
     * both; their bodies 0x004eaa60/0x004ea970 have no caller). Retail reads
     * the active TMU only after the client-TMU call. */
    /* Retail loads each TMU global once into the inlined helper's argument
     * register and only stores it to the local's home (0x004eae77/0x004eae91,
     * 0x004eaeb9/0x004eaed3): the helpers take the global read, so the locals
     * lose the colour to stage (EBP). */
    originalClientTmu = glState.currentClientTmu;
    RB_SetupClientTmu(glState.currentClientTmu, stage, baseTexCoords, vertexStride);
    originalTmu = glState.currenttmu;
    RB_SetupTmu(glState.currenttmu, stage);

    for (textureUnit = 0; textureUnit < glConfig.maxActiveTextures; ++textureUnit) {
        if (textureUnit != originalClientTmu)
            RB_SetupClientTmu(textureUnit, stage, baseTexCoords, vertexStride);
        if (textureUnit != originalTmu)
            RB_SetupTmu(textureUnit, stage);
    }

    if (stage->registerCombiners != NULL)
        RB_SetupRegisterCombiners(stage->registerCombiners);
    if (stage->vertexProgram != NULL)
        RB_SetupVertexProgram(stage->vertexProgram);
    GL_BindFragmentShaderATI(stage->fragmentShaderATI);
}

/* Source: CoDUOMP.exe 0x004eaff0..0x004eb171.
 * Name: exact same-module Mac symbol RB_SetupMultitextureATI. It has the same
 * texture-unit and shader
 * extension coordination, but supplies object-buffer offsets through the
 * exact Mac RB_EnableClientTmuATI operation. */
void RB_SetupMultitextureATI(
    shaderStage_t *stage, uint32_t objectBuffer,
    const uint32_t texCoordOffsets[R_MAX_TEXTURE_UNITS],
    int32_t vertexStride)
{
    int32_t originalClientTmu;
    int32_t originalTmu;
    int32_t textureUnit;

    /* Mac 0x85250 calls RB_SetupClientTmuATI and RB_SetupTmu (retail inlines
     * both; their bodies 0x004eab20/0x004ea970 have no caller). */
    /* As in RB_SetupMultitexture: the helper takes the global read
     * (0x004eaffe/0x004eb018), so vertexStride takes EBP. */
    originalClientTmu = glState.currentClientTmu;
    RB_SetupClientTmuATI(glState.currentClientTmu, stage, objectBuffer, texCoordOffsets, vertexStride);
    originalTmu = glState.currenttmu;
    RB_SetupTmu(originalTmu, stage);

    for (textureUnit = 0; textureUnit < glConfig.maxActiveTextures; ++textureUnit) {
        if (textureUnit != originalClientTmu)
            RB_SetupClientTmuATI(textureUnit, stage, objectBuffer, texCoordOffsets, vertexStride);
        if (textureUnit != originalTmu)
            RB_SetupTmu(textureUnit, stage);
    }

    if (stage->registerCombiners != NULL)
        RB_SetupRegisterCombiners(stage->registerCombiners);
    if (stage->vertexProgram != NULL)
        RB_SetupVertexProgram(stage->vertexProgram);
    GL_BindFragmentShaderATI(stage->fragmentShaderATI);
}

/* Source: CoDUOMP.exe 0x004eb180..0x004eb251.
 * Name: same-module Mac symbol RB_EndMultitexture. */
void RB_EndMultitexture(void)
{
    int32_t textureUnit;

    for (textureUnit = 1;
         textureUnit < glConfig.maxActiveTextures; ++textureUnit) {
        int32_t texcoordArrayBit = 1 << textureUnit;

        if ((glState.clientStateBits & texcoordArrayBit) != 0) {
            if (glState.currentClientTmu != textureUnit) {
                qglClientActiveTextureARB(GL_TEXTURE0_ARB +
                                          (uint32_t)textureUnit);
                glState.currentClientTmu = textureUnit;
            }
            qglDisableClientState(GL_TEXTURE_COORD_ARRAY);
            glState.clientStateBits &= ~texcoordArrayBit;
        }

        RB_DisableTMU(textureUnit);
    }

    if (glState.currenttmu != 0) {
        qglActiveTextureARB(GL_TEXTURE0_ARB);
        glState.currenttmu = 0;
    }
    if (glState.currentClientTmu != 0) {
        qglClientActiveTextureARB(GL_TEXTURE0_ARB);
        glState.currentClientTmu = 0;
    }
    GL_TexEnv(GL_MODULATE);
}

/* Source: CoDUOMP.exe 0x004eb260..0x004eb27e.
 * Name and source-level argument order: exact same-module Mac symbol
 * RB_SetupStage. */
void RB_SetupStage(
    shaderStage_t *stage,
    const void *const baseTexCoords[R_MAX_TEXTURE_UNITS],
    int32_t vertexStride)
{
    GL_State(stage->stateBits);
    RB_SetupMultitexture(stage, baseTexCoords, vertexStride);
}

/* Source: CoDUOMP.exe 0x004eb280..0x004eb2a3.
 * Name and source-level argument order: exact same-module Mac symbol
 * RB_SetupStageATI. */
void RB_SetupStageATI(
    shaderStage_t *stage, uint32_t objectBuffer,
    const uint32_t texCoordOffsets[R_MAX_TEXTURE_UNITS],
    int32_t vertexStride)
{
    GL_State(stage->stateBits);
    RB_SetupMultitextureATI(stage, objectBuffer, texCoordOffsets,
                            vertexStride);
}
#endif

#if !defined(BACKEND_SHADER_STAGE_C_PIECE) || BACKEND_SHADER_STAGE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004eb8f0..0x004eb9b2.
 * Name: exact same-module Mac symbol RB_BeginSurface. The validity words at
 * tess +0x28/+0x2c independently gate the recovered tangent and bitangent
 * arrays. */
void RB_BeginSurface(shader_t *shader, int32_t vertexComponentCount)
{
    /* Source order; MSVC sinks the vertexComponentCount store past the
     * zero stores (retail 0x004eb8f8..0x004eb96d). */
    tess.indexCount = 0;
    tess.vertexCount = 0;
    tess.optimizedFirstVertex = 0;
    tess.optimizedVertexEnd = 0;
    tess.dlightBits = 0;
    tess.shader = shader;
    tess.activeStages = shader->stages;
    tess.activeStageCount = shader->numUnfoggedPasses;
    tess.stageIterator = shader->optimalStageIteratorFunc;
    tess.entity = backEnd.currentEntity;
    tess.requiresVertexBasis = (shader->surfaceFlags & SHADER_SURFACE_REQUIRES_VERTEX_BASIS) != 0;
    tess.vertexComponentCount = vertexComponentCount;
    tess.stageBitangentsValid = qfalse;
    tess.stageTangentsValid = qfalse;
    tess.renderedIndexCount = 0;
    tess.renderedVertexCount = 0;

    tess.shaderTime = backEnd.refdef.floatTime - shader->timeOffset;
    if (shader->clampTime != 0.0f && tess.shaderTime >= shader->clampTime)
        tess.shaderTime = shader->clampTime;
}

/* Source: CoDUOMP.exe 0x004eb9c0..0x004eba00.
 * Name and argument order: exact same-module Mac symbol DrawMultitextured. */
void DrawMultitextured(shaderStage_t *stage, int32_t indexCount,
                       const uint16_t *indexes)
{
    GL_State(stage->stateBits);
    if (backEnd.viewParms.isPortal != qfalse)
        qglPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    RB_SetupMultitexture(stage, tess.activeTexCoords, 0);
    R_DrawElements(indexCount, indexes);
}

/* Source: CoDUOMP.exe 0x004eba10..0x004ebdbe.
 * Name and source-level argument order: exact same-module Mac symbol
 * RB_BuildDlightArrays. The Windows body keeps one clip byte per possible
 * tessellation vertex on the stack, generates projected light coordinates
 * and colors, then copies only triangles that are not wholly outside one
 * common projection plane. */
int32_t RB_BuildDlightArrays(const renderer_light_t *light,
                             vec2_t *texCoords, uint8_t (*colors)[4],
                             uint16_t *hitIndexes)
{
    uint8_t clipBits[R_MAX_TESS_VERTICES];
    vec3_t floatColor;
    vec3_t proj;
    vec3_t origin;
    float radius;
    float scale;
    float modulate;
    float s;
    float t;
    const float *xyz;
    int i;
    int numIndexes;

    origin[0] = light->transformedPosition[0];
    origin[1] = light->transformedPosition[1];
    origin[2] = light->transformedPosition[2];
    radius = light->radius;
    scale = 1.0f / radius;
    floatColor[0] = light->color[0] * 255.0f;
    floatColor[1] = light->color[1] * 255.0f;
    floatColor[2] = light->color[2] * 255.0f;

    if (r_dlightQuality->integer && tess.requiresVertexBasis &&
        (!tess.stageBitangentsValid || !tess.stageTangentsValid)) {
        for (i = 0; i < tess.vertexCount; i++)
            RB_MakeNormalVectors(tess.stageNormals[i], tess.stageTangents[i], tess.stageBitangents[i]);
        tess.stageBitangentsValid = qtrue;
        tess.stageTangentsValid = qtrue;
    }

    xyz = tess.xyz;
    for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, texCoords++, colors++) {
        uint8_t clip;

        if (r_dlightQuality->integer && tess.requiresVertexBasis) {
            vec3_t dist;

            /* project the light offset into the vertex basis */
            dist[0] = origin[0] - xyz[0];
            dist[1] = origin[1] - xyz[1];
            dist[2] = origin[2] - xyz[2];
            proj[0] = dist[2] * tess.stageTangents[i][2] + dist[0] * tess.stageTangents[i][0] + dist[1] * tess.stageTangents[i][1];
            proj[1] = dist[2] * tess.stageBitangents[i][2] + dist[1] * tess.stageBitangents[i][1] + dist[0] * tess.stageBitangents[i][0];
            proj[2] = dist[1] * tess.stageNormals[i][1] + dist[2] * tess.stageNormals[i][2] + dist[0] * tess.stageNormals[i][0];
        } else {
            proj[0] = origin[0] - xyz[0];
            proj[1] = origin[1] - xyz[1];
            proj[2] = origin[2] - xyz[2];
        }

        backEnd.pc.dlightVertexCount++;
        clip = 0;
        s = proj[0] * scale + 0.5f;
        (*texCoords)[0] = s;
        t = proj[1] * scale + 0.5f;
        (*texCoords)[1] = t;

        if (s < 0.0f)
            clip |= R_DLIGHT_CLIP_S_LOW;
        else if (s > 1.0f)
            clip |= R_DLIGHT_CLIP_S_HIGH;
        if (t < 0.0f)
            clip |= R_DLIGHT_CLIP_T_LOW;
        else if (t > 1.0f)
            clip |= R_DLIGHT_CLIP_T_HIGH;

        /* modulate the strength based on the height and color */
        if (proj[2] > radius) {
            clip |= R_DLIGHT_CLIP_Z_HIGH;
            modulate = 0.0f;
        } else if (proj[2] < -radius) {
            clip |= R_DLIGHT_CLIP_Z_LOW;
            modulate = 0.0f;
        } else {
            proj[2] = Q_fabs(proj[2]);
            if (proj[2] < radius * 0.5f)
                modulate = 1.0f;
            else
                modulate = 2.0f * (radius - proj[2]) * scale;
        }

        clipBits[i] = clip;
        (*colors)[0] = RB_X87RoundFloatToInt(floatColor[0] * modulate);
        (*colors)[1] = RB_X87RoundFloatToInt(floatColor[1] * modulate);
        (*colors)[2] = RB_X87RoundFloatToInt(floatColor[2] * modulate);
        (*colors)[3] = 255;
    }

    /* build a list of triangles that need light */
    numIndexes = 0;
    for (i = 0; i < tess.indexCount; i += 3) {
        uint16_t a, b, c;

        a = tess.indexes[i];
        b = tess.indexes[i + 1];
        c = tess.indexes[i + 2];
        if (clipBits[a] & clipBits[b] & clipBits[c])
            continue; /* not lighted */
        hitIndexes[numIndexes] = a;
        hitIndexes[numIndexes + 1] = b;
        hitIndexes[numIndexes + 2] = c;
        numIndexes += 3;
    }

    return numIndexes;
}

/* Source: CoDUOMP.exe 0x004ebdc0..0x004ec6f5.
 * Name: exact same-module Mac symbol RB_ComputeColors. The shader parser at
 * 0x004ff3c8..0x004ff927 proves every generator value and its source spelling.
 * The color-wave branch passes stage+0x650 at 0x004ebfce, while the alpha-wave
 * branch passes the distinct stage+0x668 record at 0x004ec125.
 * The four dot modes share the same normalized local eye vector but retain
 * their distinct clamp formulas: dot, oneMinusDot, onePlusDot, negativeDot. */
void RB_ComputeColors(const shaderStage_t *stage)
{
    /* Retail indexes tess.stageVertexColors and tess.vertexColors directly
     * ([index*4+base], e.g. 0x004ebeb0); local array pointers become
     * strength-reduced pointer loops. */
    int32_t vertexIndex;

    switch (stage->rgbGen) {
    /* Retail 0x004ebde4..0x004ec04c lays the cases out in Quake III's
     * source order (identity, default, diffuse, exact vertex, constant,
     * vertex, one-minus-vertex, wave, entity, one-minus-entity), with the
     * debug surface-count case last; lighting precalc joins the default. */
    case CGEN_IDENTITY:
        memset(tess.stageVertexColors, UINT8_MAX,
               (size_t)((uint32_t)tess.vertexCount *
                        (uint32_t)sizeof(tess.stageVertexColors[0])));
        break;

    case CGEN_BAD:
    case CGEN_IDENTITY_LIGHTING:
    case CGEN_LIGHTING_PRECALC:
    default:
        memset(tess.stageVertexColors, tr.identityLightByte,
               (size_t)((uint32_t)tess.vertexCount *
                        (uint32_t)sizeof(tess.stageVertexColors[0])));
        break;

    case CGEN_LIGHTING_AMBIENT:
    case CGEN_LIGHTING_DIFFUSE:
        if (tr.world->lightIndexCount != 0) {
            memset(tess.stageVertexColors, UINT8_MAX,
                   (size_t)((uint32_t)tess.vertexCount *
                            (uint32_t)sizeof(tess.stageVertexColors[0])));
        } else {
            RB_CalcDiffuseColor((unsigned char *)tess.stageVertexColors);
        }
        break;

    case CGEN_EXACT_VERTEX:
        memcpy(tess.stageVertexColors, tess.vertexColors,
               (size_t)((uint32_t)tess.vertexCount *
                        (uint32_t)sizeof(tess.stageVertexColors[0])));
        break;

    case CGEN_CONSTANT:
        for (vertexIndex = 0;
             vertexIndex < tess.vertexCount; ++vertexIndex) {
            memcpy(((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex], stage->constantColor,
                   sizeof(tess.stageVertexColors[0]));
        }
        break;

    case CGEN_VERTEX:
        if (tr.overbrightBits == 0) {
            memcpy(tess.stageVertexColors, tess.vertexColors,
                   (size_t)((uint32_t)tess.vertexCount *
                            (uint32_t)sizeof(tess.stageVertexColors[0])));
        } else {
            for (vertexIndex = 0;
                 vertexIndex < tess.vertexCount; ++vertexIndex) {
                ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][0] =
                    ((const uint8_t (*)[4])tess.vertexColors)[vertexIndex][0] >> tr.overbrightBits;
                ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][1] =
                    ((const uint8_t (*)[4])tess.vertexColors)[vertexIndex][1] >> tr.overbrightBits;
                ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][2] =
                    ((const uint8_t (*)[4])tess.vertexColors)[vertexIndex][2] >> tr.overbrightBits;
                ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][3] = ((const uint8_t (*)[4])tess.vertexColors)[vertexIndex][3];
            }
        }
        break;

    case CGEN_ONE_MINUS_VERTEX:
        /* Retail 0x004ebebe tests identityLight once and keeps two loops;
         * the scaled loop converts each product with _ftol (0x004ebf5d). */
        if (tr.identityLight == 1.0f) {
            for (vertexIndex = 0; vertexIndex < tess.vertexCount; vertexIndex++) {
                ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][0] = 255 - ((const uint8_t (*)[4])tess.vertexColors)[vertexIndex][0];
                ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][1] = 255 - ((const uint8_t (*)[4])tess.vertexColors)[vertexIndex][1];
                ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][2] = 255 - ((const uint8_t (*)[4])tess.vertexColors)[vertexIndex][2];
            }
        } else {
            for (vertexIndex = 0; vertexIndex < tess.vertexCount; vertexIndex++) {
                ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][0] = (255 - ((const uint8_t (*)[4])tess.vertexColors)[vertexIndex][0]) * tr.identityLight;
                ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][1] = (255 - ((const uint8_t (*)[4])tess.vertexColors)[vertexIndex][1]) * tr.identityLight;
                ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][2] = (255 - ((const uint8_t (*)[4])tess.vertexColors)[vertexIndex][2]) * tr.identityLight;
            }
        }
        break;

    case CGEN_WAVEFORM:
        RB_CalcWaveColor(&stage->rgbWave, (unsigned char *)tess.stageVertexColors);
        break;

    case CGEN_ENTITY:
        RB_CalcColorFromEntity((uint8_t *)tess.stageVertexColors);
        break;

    case CGEN_ONE_MINUS_ENTITY:
        RB_CalcColorFromOneMinusEntity((uint8_t *)tess.stageVertexColors);
        break;

    case CGEN_DEBUG_SURFACE_COUNT: {
        if (r_showtris->integer >= 5) {
            RB_ChooseSurfaceCountColor(tess.indexCount, ((uint8_t (*)[4])tess.stageVertexColors)[0]);
        } else {
            memcpy(((uint8_t (*)[4])tess.stageVertexColors)[0], stage->constantColor, sizeof(tess.stageVertexColors[0]));
        }
        for (vertexIndex = 1;
             vertexIndex < tess.vertexCount; ++vertexIndex) {
            memcpy(((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex], ((uint8_t (*)[4])tess.stageVertexColors)[0], sizeof(tess.stageVertexColors[0]));
        }
        break;
    }
    }

    switch (stage->alphaGen) {
    /* Retail 0x004ec080.. lays the alpha cases out in Quake III order
     * (unspecified, constant, wave, specular, entity, one-minus-entity,
     * vertex, one-minus-vertex, portal), then the dot modes. */
    case AGEN_IDENTITY:
        return;

    case AGEN_UNSPECIFIED:
        if (stage->rgbGen == CGEN_IDENTITY ||
            (stage->rgbGen == CGEN_VERTEX &&
             tr.identityLight == 1.0f)) {
            return;
        }
        for (vertexIndex = 0;
             vertexIndex < tess.vertexCount; ++vertexIndex) {
            ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][3] = UINT8_MAX;
        }
        return;

    case AGEN_CONSTANT:
        if (stage->rgbGen != CGEN_CONSTANT) {
            for (vertexIndex = 0;
                 vertexIndex < tess.vertexCount; ++vertexIndex) {
                ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][3] = stage->constantColor[3];
            }
        }
        return;

    case AGEN_WAVEFORM:
        RB_CalcWaveAlpha(&stage->alphaWave, (uint8_t *)tess.stageVertexColors);
        return;

    case AGEN_LIGHTING_SPECULAR:
        RB_CalcSpecularAlpha((unsigned char *)tess.stageVertexColors);
        return;

    case AGEN_ENTITY:
        RB_CalcAlphaFromEntity((uint8_t *)tess.stageVertexColors);
        return;

    case AGEN_ONE_MINUS_ENTITY:
        RB_CalcAlphaFromOneMinusEntity((uint8_t *)tess.stageVertexColors);
        return;

    case AGEN_VERTEX:
        if (stage->rgbGen != CGEN_VERTEX) {
            for (vertexIndex = 0;
                 vertexIndex < tess.vertexCount; ++vertexIndex) {
                ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][3] = ((const uint8_t (*)[4])tess.vertexColors)[vertexIndex][3];
            }
        }
        return;

    case AGEN_ONE_MINUS_VERTEX:
        for (vertexIndex = 0;
             vertexIndex < tess.vertexCount; ++vertexIndex) {
            ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][3] =
                (uint8_t)(UINT8_MAX - ((const uint8_t (*)[4])tess.vertexColors)[vertexIndex][3]);
        }
        return;

    case AGEN_PORTAL: {
        const float *xyz = tess.xyz;

        /* Retail 0x004ec200 keeps the view delta on the x87 stack, rounds
         * the distance ratio to a float local and converts len * 255 with
         * _ftol (0x004ec272). */
        for (vertexIndex = 0; vertexIndex < tess.vertexCount; vertexIndex++, xyz += tess.vertexComponentCount) {
            float len;
            vec3_t v;
            uint8_t alpha;

            v[0] = xyz[0] - backEnd.viewParms.orientation.origin[0];
            v[1] = xyz[1] - backEnd.viewParms.orientation.origin[1];
            v[2] = xyz[2] - backEnd.viewParms.orientation.origin[2];
            len = sqrt(v[2] * v[2] + v[1] * v[1] + v[0] * v[0]);
            len /= tess.shader->portalRange;

            if (len < 0)
                alpha = 0;
            else if (len > 1)
                alpha = 0xff;
            else
                alpha = len * 0xff;
            ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][3] = alpha;
        }
        return;
    }

    /* The entity-space view origin is rotated out of the direction vector
     * itself (one 12-byte slot below localViewOrigin, 0x004ec2d3), and each
     * dot is the plain x+y+z DotProduct (normal base +4, 0x004ec312).
     * Retail 0x004ec29c..0x004ec6f5 emits one complete view-vector block
     * per dot mode (VectorRotate and the vertex loop four times); the
     * clamps are signed sign-mask ANDs on the float bits, done in place on
     * the float's own slot (0x004ec365..0x004ec376). */
    case AGEN_DOT: {
        vec3_t localViewOrigin;
        vec3_t direction;
        const float *xyz;

        if (backEnd.currentEntity == &tr.worldEntity) {
            localViewOrigin[0] = backEnd.viewParms.orientation.origin[0];
            localViewOrigin[1] = backEnd.viewParms.orientation.origin[1];
            localViewOrigin[2] = backEnd.viewParms.orientation.origin[2];
        } else {
            direction[0] = backEnd.viewParms.orientation.origin[0] - backEnd.currentEntity->e.origin[0];
            direction[1] = backEnd.viewParms.orientation.origin[1] - backEnd.currentEntity->e.origin[1];
            direction[2] = backEnd.viewParms.orientation.origin[2] - backEnd.currentEntity->e.origin[2];
            VectorRotate(direction, backEnd.currentEntity->e.axis, localViewOrigin);
        }

        xyz = tess.xyz;
        for (vertexIndex = 0; vertexIndex < tess.vertexCount; vertexIndex++, xyz += tess.vertexComponentCount) {
            float alpha;
            /* The clamped bits are a separate int: retail ANDs into the shifted sign mask and stores it to the
             * alpha home (0x004ec370), which this local shares. */
            int32_t clampedBits;

            direction[0] = localViewOrigin[0] - xyz[0];
            direction[1] = localViewOrigin[1] - xyz[1];
            direction[2] = localViewOrigin[2] - xyz[2];
            VectorNormalizeFast(direction);
            alpha = direction[0] * tess.stageNormals[vertexIndex][0] + direction[1] * tess.stageNormals[vertexIndex][1] + direction[2] * tess.stageNormals[vertexIndex][2];
            clampedBits = *(int32_t *)&alpha & ~(*(int32_t *)&alpha >> 31);
            ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][3] = (uint8_t)(int32_t)(*(float *)&clampedBits * 255.0f + 0.5f);
        }
        return;
    }
    case AGEN_ONE_MINUS_DOT: {
        vec3_t localViewOrigin;
        vec3_t direction;
        const float *xyz;

        if (backEnd.currentEntity == &tr.worldEntity) {
            localViewOrigin[0] = backEnd.viewParms.orientation.origin[0];
            localViewOrigin[1] = backEnd.viewParms.orientation.origin[1];
            localViewOrigin[2] = backEnd.viewParms.orientation.origin[2];
        } else {
            direction[0] = backEnd.viewParms.orientation.origin[0] - backEnd.currentEntity->e.origin[0];
            direction[1] = backEnd.viewParms.orientation.origin[1] - backEnd.currentEntity->e.origin[1];
            direction[2] = backEnd.viewParms.orientation.origin[2] - backEnd.currentEntity->e.origin[2];
            VectorRotate(direction, backEnd.currentEntity->e.axis, localViewOrigin);
        }

        xyz = tess.xyz;
        for (vertexIndex = 0; vertexIndex < tess.vertexCount; vertexIndex++, xyz += tess.vertexComponentCount) {
            float alpha;
            int32_t clampedBits;

            direction[0] = localViewOrigin[0] - xyz[0];
            direction[1] = localViewOrigin[1] - xyz[1];
            direction[2] = localViewOrigin[2] - xyz[2];
            VectorNormalizeFast(direction);
            alpha = direction[0] * tess.stageNormals[vertexIndex][0] + direction[1] * tess.stageNormals[vertexIndex][1] + direction[2] * tess.stageNormals[vertexIndex][2];
            clampedBits = *(int32_t *)&alpha & ~(*(int32_t *)&alpha >> 31);
            ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][3] = (uint8_t)(int32_t)((1.0f - *(float *)&clampedBits) * 255.0f + 0.5f);
        }
        return;
    }
    case AGEN_ONE_PLUS_DOT: {
        vec3_t localViewOrigin;
        vec3_t direction;
        const float *xyz;
        /* Both direction writes go through dir, so the dot product below is
         * the first place that names direction's scalars, in its y, z, x
         * order; with those numbers the sum is emitted x, z, y as retail
         * (0x004ec56e..0x004ec584). */
        float *dir = direction;

        if (backEnd.currentEntity == &tr.worldEntity) {
            localViewOrigin[0] = backEnd.viewParms.orientation.origin[0];
            localViewOrigin[1] = backEnd.viewParms.orientation.origin[1];
            localViewOrigin[2] = backEnd.viewParms.orientation.origin[2];
        } else {
            dir[0] = backEnd.viewParms.orientation.origin[0] - backEnd.currentEntity->e.origin[0];
            dir[1] = backEnd.viewParms.orientation.origin[1] - backEnd.currentEntity->e.origin[1];
            dir[2] = backEnd.viewParms.orientation.origin[2] - backEnd.currentEntity->e.origin[2];
            VectorRotate(direction, backEnd.currentEntity->e.axis, localViewOrigin);
        }

        xyz = tess.xyz;
        for (vertexIndex = 0; vertexIndex < tess.vertexCount; vertexIndex++, xyz += tess.vertexComponentCount) {
            float alpha;
            int32_t clampedBits;

            dir[0] = localViewOrigin[0] - xyz[0];
            dir[1] = localViewOrigin[1] - xyz[1];
            dir[2] = localViewOrigin[2] - xyz[2];
            VectorNormalizeFast(direction);
            alpha = direction[1] * tess.stageNormals[vertexIndex][1] + direction[2] * tess.stageNormals[vertexIndex][2] + direction[0] * tess.stageNormals[vertexIndex][0];
            clampedBits = *(int32_t *)&alpha & *(int32_t *)&alpha >> 31;
            ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][3] = (uint8_t)(int32_t)((*(float *)&clampedBits + 1.0f) * 255.0f + 0.5f);
        }
        return;
    }
    case AGEN_NEGATIVE_DOT: {
        vec3_t localViewOrigin;
        vec3_t direction;
        const float *xyz;

        if (backEnd.currentEntity == &tr.worldEntity) {
            localViewOrigin[0] = backEnd.viewParms.orientation.origin[0];
            localViewOrigin[1] = backEnd.viewParms.orientation.origin[1];
            localViewOrigin[2] = backEnd.viewParms.orientation.origin[2];
        } else {
            direction[0] = backEnd.viewParms.orientation.origin[0] - backEnd.currentEntity->e.origin[0];
            direction[1] = backEnd.viewParms.orientation.origin[1] - backEnd.currentEntity->e.origin[1];
            direction[2] = backEnd.viewParms.orientation.origin[2] - backEnd.currentEntity->e.origin[2];
            VectorRotate(direction, backEnd.currentEntity->e.axis, localViewOrigin);
        }

        xyz = tess.xyz;
        for (vertexIndex = 0; vertexIndex < tess.vertexCount; vertexIndex++, xyz += tess.vertexComponentCount) {
            float alpha;
            int32_t clampedBits;

            direction[0] = localViewOrigin[0] - xyz[0];
            direction[1] = localViewOrigin[1] - xyz[1];
            direction[2] = localViewOrigin[2] - xyz[2];
            VectorNormalizeFast(direction);
            alpha = -(direction[0] * tess.stageNormals[vertexIndex][0] + direction[1] * tess.stageNormals[vertexIndex][1] + direction[2] * tess.stageNormals[vertexIndex][2]);
            clampedBits = *(int32_t *)&alpha & ~(*(int32_t *)&alpha >> 31);
            ((uint8_t (*)[4])tess.stageVertexColors)[vertexIndex][3] = (uint8_t)(int32_t)(*(float *)&clampedBits * 255.0f + 0.5f);
        }
        return;
    }
    }
}

/* Source: CoDUOMP.exe 0x004ec760..0x004ecace.
 * Name and dispatch roles: same-module Mac RB_ComputeTexCoords and its named
 * callees. The Windows body proves the eight 0xc8-byte bundle iterations,
 * all generator/modifier values, copy widths, array choices, and the special
 * set-arrays-once copy rule. */
void RB_ComputeTexCoords(shaderStage_t *pStage)
{
    int i;
    int b;
    int tm;
    const float *xyz;

    /* Dead store: tm takes the first local number, so xyz is local 4 and the TCGEN_VECTOR second-row products tie
     * and keep retail's x-first order (0x004ec84c). */
    tm = 0;
    /* Retail 0x004ec781 writes the generated array into the active slot,
     * then each copy and generator below addresses tess.activeTexCoords[b]
     * (reloaded after any call). */
    for (b = 0; b < R_MAX_TEXTURE_UNITS; b++) {
        tess.activeTexCoords[b] = tess.generatedTexCoords[b];

        switch (pStage->bundle[b].tcGen) {
        case TCGEN_BAD:
            return;
        case TCGEN_IDENTITY:
            memset((void *)tess.activeTexCoords[b], 0, sizeof(vec2_t) * tess.vertexCount);
            break;
        case TCGEN_TEXTURE:
            if (!setArraysOnce && !pStage->bundle[b].numTexMods)
                tess.activeTexCoords[b] = tess.texCoords[R_TESS_BASE_TEXCOORD_SET];
            else
                memcpy((void *)tess.activeTexCoords[b], tess.texCoords[R_TESS_BASE_TEXCOORD_SET], sizeof(vec2_t) * tess.vertexCount);
            break;
        case TCGEN_LIGHTMAP:
            if (!setArraysOnce && !pStage->bundle[b].numTexMods)
                tess.activeTexCoords[b] = tess.texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET];
            else
                memcpy((void *)tess.activeTexCoords[b], tess.texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET], sizeof(vec2_t) * tess.vertexCount);
            break;
        case TCGEN_VECTOR:
            xyz = tess.xyz;
            for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount) {
                ((float *)tess.activeTexCoords[b])[i * 2 + 0] = (xyz[0] * pStage->bundle[b].tcGenVectors[0][0] + xyz[1] * pStage->bundle[b].tcGenVectors[0][1] + xyz[2] * pStage->bundle[b].tcGenVectors[0][2]);
                ((float *)tess.activeTexCoords[b])[i * 2 + 1] = (xyz[0] * pStage->bundle[b].tcGenVectors[1][0] + xyz[1] * pStage->bundle[b].tcGenVectors[1][1] + xyz[2] * pStage->bundle[b].tcGenVectors[1][2]);
            }
            break;
        case TCGEN_ENVIRONMENT_MAPPED:
            RB_CalcEnvironmentTexCoords((float *)tess.activeTexCoords[b]);
            break;
        case TCGEN_FOG:
            break;
        case TCGEN_NORMAL:
            if (!pStage->bundle[b].numTexMods)
                tess.activeTexCoords[b] = tess.stageNormals;
            else
                memcpy((void *)tess.activeTexCoords[b], tess.stageNormals, sizeof(vec3_t) * tess.vertexCount);
            break;
        case TCGEN_TANGENT:
            if (!tess.stageTangentsValid)
                RB_CalcTangentSpace();
            if (!pStage->bundle[b].numTexMods)
                tess.activeTexCoords[b] = tess.stageTangents;
            else
                memcpy((void *)tess.activeTexCoords[b], tess.stageTangents, sizeof(vec3_t) * tess.vertexCount);
            break;
        case TCGEN_BITANGENT:
            if (!tess.stageBitangentsValid)
                RB_CalcTangentSpace();
            if (!pStage->bundle[b].numTexMods)
                tess.activeTexCoords[b] = tess.stageBitangents;
            else
                memcpy((void *)tess.activeTexCoords[b], tess.stageBitangents, sizeof(vec3_t) * tess.vertexCount);
            break;
        case TCGEN_TBN_S:
            RB_CalcCubeMapTbnTexCoords((float *)tess.activeTexCoords[b], 0);
            break;
        case TCGEN_TBN_T:
            RB_CalcCubeMapTbnTexCoords((float *)tess.activeTexCoords[b], 1);
            break;
        case TCGEN_TBN_R:
            RB_CalcCubeMapTbnTexCoords((float *)tess.activeTexCoords[b], 2);
            break;
        case TCGEN_CUBEMAP_VERTEX_TO_EYE:
            RB_CalcCubeMapVertexToEyeTexCoords((float *)tess.activeTexCoords[b]);
            break;
        case TCGEN_CUBEMAP_EYE_TO_VERTEX:
            RB_CalcCubeMapEyeToVertexTexCoords((float *)tess.activeTexCoords[b]);
            break;
        case TCGEN_CUBEMAP_REFLECTION:
            RB_CalcCubeMapReflectionTexCoords((float *)tess.activeTexCoords[b]);
            break;
        case TCGEN_CUBEMAP_LIGHT_VECTOR:
            RB_CalcCubeMapLightVectorTexCoords((float *)tess.activeTexCoords[b]);
            break;
        case TCGEN_CUBEMAP_LIGHT_HALF_ANGLE:
            RB_CalcCubeMapLightHalfAngleTexCoords((float *)tess.activeTexCoords[b]);
            break;
        case TCGEN_CUBEMAP_SUN_HALF_ANGLE:
            RB_CalcCubeMapSunHalfAngleTexCoords((float *)tess.activeTexCoords[b]);
            break;
        case TCGEN_CUBEMAP_DOT3_REFLECT_S:
            RB_CalcCubeMapDot3ReflectTexCoords((float *)tess.activeTexCoords[b], 0);
            break;
        case TCGEN_CUBEMAP_DOT3_REFLECT_T:
            RB_CalcCubeMapDot3ReflectTexCoords((float *)tess.activeTexCoords[b], 1);
            break;
        case TCGEN_CUBEMAP_DOT3_REFLECT_R:
            RB_CalcCubeMapDot3ReflectTexCoords((float *)tess.activeTexCoords[b], 2);
            break;
        }

        for (tm = 0; tm < pStage->bundle[b].numTexMods; tm++) {
            switch (pStage->bundle[b].texMods[tm].type) {
            /* Retail 0x004ec9c0 lays the case blocks out in Quake III order with
             * the CoD additions inserted (swap first, cube-map modifiers last). */
            case TMOD_NONE:
                tm = R_MAX_SHADER_TEXMODS; /* break out of for loop */
                break;
            case TMOD_SWAP:
                RB_CalcSwapTexCoords((float *)tess.activeTexCoords[b]);
                break;
            case TMOD_TURBULENT:
                RB_CalcTurbulentTexCoords(&pStage->bundle[b].texMods[tm].wave, (float *)tess.activeTexCoords[b]);
                break;
            case TMOD_ENTITY_TRANSLATE:
                RB_CalcScrollTexCoords(backEnd.currentEntity->e.shaderTexCoord, (float *)tess.activeTexCoords[b]);
                break;
            case TMOD_SCROLL:
                RB_CalcScrollTexCoords(pStage->bundle[b].texMods[tm].scroll, (float *)tess.activeTexCoords[b]);
                break;
            case TMOD_SCALE:
                RB_CalcScaleTexCoords(pStage->bundle[b].texMods[tm].scale, (float *)tess.activeTexCoords[b]);
                break;
            case TMOD_STRETCH:
                RB_CalcStretchTexCoords(&pStage->bundle[b].texMods[tm].wave, (float *)tess.activeTexCoords[b]);
                break;
            case TMOD_TRANSFORM:
                RB_CalcTransformTexCoords(&pStage->bundle[b].texMods[tm], (float *)tess.activeTexCoords[b]);
                break;
            case TMOD_ROTATE:
                RB_CalcRotateTexCoords(pStage->bundle[b].texMods[tm].rotateSpeed, (float *)tess.activeTexCoords[b]);
                break;
            case TMOD_CUBEMAP_NEGATE:
                RB_CalcCubeMapNegateTexCoords((float *)tess.activeTexCoords[b]);
                break;
            case TMOD_CUBEMAP_BUMPMAP_FRAME:
                RB_CalcCubeMapBumpmapFrameTexCoords((float *)tess.activeTexCoords[b]);
                break;
            default:
                ri.Error(ERR_DROP, "\x15" "ERROR: unknown texmod '%d' in shader '%s'\n", pStage->bundle[b].texMods[tm].type, tess.shader->name);
                break;
            }
        }
    }
}
#endif

#if !defined(BACKEND_SHADER_STAGE_C_PIECE) || BACKEND_SHADER_STAGE_C_PIECE == 3
/* Source: CoDUOMP.exe 0x004ecc10..0x004ecd70.
 * Name and source-level parameter order: exact same-module Mac symbol
 * RB_SingleStageGeneric. A second populated image bundle selects the existing
 * DrawMultitextured source path; the single-bundle path installs only texture
 * unit zero and then applies the stage's optional extension programs. */
void RB_SingleStageGeneric(shaderStage_t *stage, int32_t indexCount,
                           const uint16_t *indexes)
{
    RB_ComputeColors(stage);
    RB_ComputeTexCoords(stage);

    if (setArraysOnce == qfalse) {
        if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) == 0) {
            qglEnableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
        }
        qglColorPointer(4, GL_UNSIGNED_BYTE, 0,
                        tess.stageVertexColors);
    }

    if (stage->bundle[1].image[0] != NULL) {
        DrawMultitextured(stage, indexCount, indexes);
        return;
    }

    if (setArraysOnce == qfalse) {
        qglTexCoordPointer(stage->bundle[0].texCoordComponentCount,
                           GL_FLOAT, 0, tess.activeTexCoords[0]);
    }

    /* Retail 0x004ecced reads r_debugEntLight (0x04899d20, registered at
     * 0x004c4334), not r_lightmap (0x04899c9c). */
    if ((tess.shader->stages[0]->stateBits & GLS_LIGHTING) != 0 &&
        r_debugEntLight->integer != 0) {
        GL_Bind(tr.whiteImage);
    } else {
        RB_BindAnimatedImage(&stage->bundle[0]);
    }
    GL_State(stage->stateBits);

    if (stage->registerCombiners != NULL)
        RB_SetupRegisterCombiners(stage->registerCombiners);
    if (stage->vertexProgram != NULL)
        RB_SetupVertexProgram(stage->vertexProgram);
    GL_BindFragmentShaderATI(stage->fragmentShaderATI);

    R_DrawElements(indexCount, indexes);
}

/* Source: CoDUOMP.exe 0x004ecd80..0x004ece88.
 * Name: exact same-module Mac symbol ProjectDlightTexture. The 393,216-entry
 * stack array is the original projected-light index scratch span; the stack
 * probe emitted ahead of the body is compiler support, not a source call.
 * The default projected-light arm reads tr.dlightShader at original address
 * 0x048850f4, then its first stage at shader +0x154. */
void ProjectDlightTexture(void)
{
    uint16_t filteredIndexes[R_MAX_TESS_INDEXES];
    int32_t lightIndex;

    if (backEnd.refdef.num_dlights == 0)
        return;

    RB_EndMultitexture();
    for (lightIndex = 0;
         lightIndex < backEnd.refdef.num_dlights;
         ++lightIndex) {
        renderer_light_t *light;
        int32_t filteredIndexCount;

        if ((tess.dlightBits &
             (1u << (uint32_t)lightIndex)) == 0) {
            continue;
        }

        light = &backEnd.refdef.dlights[lightIndex];
        filteredIndexCount = RB_BuildDlightArrays(
            light,
            tess.texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET],
            (uint8_t (*)[4])tess.vertexColors,
            filteredIndexes);

        if (filteredIndexCount == 0)
            continue;

        if ((tess.shader->lightingFlags &
             SHADER_LIGHTING_PER_ENTITY) != 0) {
            int32_t stageIndex;

            backEnd.currentLight = light;
            for (stageIndex = 0;
                 stageIndex < R_MAX_SHADER_STAGES;
                 ++stageIndex) {
                shaderStage_t *stage = tess.activeStages[stageIndex];

                if (stage == NULL)
                    break;
                if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0) {
                    RB_SingleStageGeneric(stage, filteredIndexCount,
                                          filteredIndexes);
                }
            }
        } else if (tr.dlightShader->stages[0] != NULL) {
            RB_SingleStageGeneric(tr.dlightShader->stages[0],
                                  filteredIndexCount,
                                  filteredIndexes);
        }
    }
}

/* Source: CoDUOMP.exe 0x004ece90..0x004ecef3.
 * Name: exact same-module Mac symbol RB_IterateStagesGeneric. Per-light stages
 * are deferred to the light passes, while lightmap-debug mode stops after the
 * first stage that consumes a lightmap bundle. */
void RB_IterateStagesGeneric(void)
{
    int32_t stageIndex;

    RB_EndMultitexture();
    for (stageIndex = 0;
         stageIndex < R_MAX_SHADER_STAGES;
         ++stageIndex) {
        shaderStage_t *stage = tess.activeStages[stageIndex];

        if (stage == NULL)
            return;
        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;

        RB_SingleStageGeneric(stage, tess.indexCount, tess.indexes);
        if (r_lightmap->integer != 0 &&
            (stage->bundle[0].isLightmap != 0 ||
             stage->bundle[1].isLightmap != 0)) {
            return;
        }
    }
}

/* Source: CoDUOMP.exe 0x004ecf00..0x004ed184.
 * Name: exact same-module Mac symbol RB_StageIteratorGeneric. The one-stage
 * fixed-function path locks stable vertex storage once and points texture
 * unit zero at generatedTexCoords[0]; RB_ComputeTexCoords observes
 * setArraysOnce and fills that storage rather than changing the pointer.
 * Projected dynamic lights use the original exact 5.0f sort threshold. */
void RB_StageIteratorGeneric(qboolean portalPass)
{
    const float projectedDlightSortLimit = 5.0f;
    int32_t lightIndex;
    qboolean usesNormalArray;

    if (tess.activeStageCount <= 0)
        return;
    if (portalPass != qfalse && tess.dlightBits == 0)
        return;

    RB_DeformTessGeometry();

    usesNormalArray =
        (tess.shader->surfaceFlags &
         SHADER_SURFACE_REQUIRES_NORMAL_ARRAY) != 0
            ? qtrue
            : qfalse;
    if (r_logFile->integer != 0) {
        GLimp_LogComment(va("--- RB_StageIteratorGeneric( %s ) ---\n",
                            tess.shader->name));
    }

    RB_EndMultitexture();
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);

    /* Retail 0x004ecf91 compares the pass count with JG and selects each
     * GL_ClientState constant at its own call site. */
    if (tess.activeStageCount <= 1 &&
        tess.shader->stages[0]->bundle[1].textureEnvMode == 0) {
        setArraysOnce = qtrue;
        if (usesNormalArray)
            GL_ClientState(GLS_CLIENT_STAGE_ARRAYS | GLS_CLIENT_NORMAL_ARRAY);
        else
            GL_ClientState(GLS_CLIENT_STAGE_ARRAYS);
        qglColorPointer(4, GL_UNSIGNED_BYTE, 0,
                        tess.stageVertexColors);
        qglTexCoordPointer(
            tess.shader->stages[0]->bundle[0].texCoordComponentCount,
            GL_FLOAT, 0, tess.generatedTexCoords[0]);
    } else {
        if (usesNormalArray)
            GL_ClientState(GLS_CLIENT_VERTEX_ARRAY | GLS_CLIENT_NORMAL_ARRAY);
        else
            GL_ClientState(GLS_CLIENT_VERTEX_ARRAY);
    }

    if (usesNormalArray != qfalse)
        qglNormalPointer(GL_FLOAT, (int32_t)sizeof(vec3_t),
                         tess.stageNormals);
    qglVertexPointer(tess.vertexComponentCount, GL_FLOAT, 0, tess.xyz);

    if (qglLockArraysEXT != NULL)
        qglLockArraysEXT(0, tess.vertexCount);

    if (setArraysOnce == qfalse) {
        if (usesNormalArray)
            GL_ClientState(GLS_CLIENT_STAGE_ARRAYS | GLS_CLIENT_NORMAL_ARRAY);
        else
            GL_ClientState(GLS_CLIENT_STAGE_ARRAYS);
    }

    if (portalPass == qfalse)
        RB_IterateStagesGeneric();

    if (tess.dlightBits != 0 &&
        tess.shader->sort <= projectedDlightSortLimit &&
        (tess.shader->surfaceParmFlags &
         SHADER_DLIGHT_PROJECTION_BLOCK_MASK) == 0) {
        ProjectDlightTexture();
        goto cleanup;
    }

    if ((tess.shader->lightingFlags &
         SHADER_LIGHTING_PER_ENTITY) == 0) {
        goto cleanup;
    }
    if (backEnd.currentEntity == NULL ||
        backEnd.currentEntity->lightCount == 0) {
        goto cleanup;
    }

    for (lightIndex = 0; lightIndex < backEnd.currentEntity->lightCount; lightIndex++) {
        int32_t stageIndex;

        backEnd.currentLight = backEnd.currentEntity->lights[lightIndex].light;
        if (backEnd.currentLight->type == R_LIGHT_TYPE_DIFFUSE_SUN)
            continue;

        backEnd.currentLightScale = backEnd.currentEntity->lights[lightIndex].scale;
        for (stageIndex = 0; stageIndex < R_MAX_SHADER_STAGES; stageIndex++) {
            shaderStage_t *stage = tess.activeStages[stageIndex];

            if (!stage)
                break;
            if (stage->flags & SHADER_STAGE_PER_LIGHT)
                RB_SingleStageGeneric(stage, tess.indexCount, tess.indexes);
        }
    }
    backEnd.currentLight = NULL;

cleanup:
    if (qglUnlockArraysEXT != NULL)
        qglUnlockArraysEXT();
    setArraysOnce = qfalse;
}
#endif

#if !defined(BACKEND_SHADER_STAGE_C_PIECE) || BACKEND_SHADER_STAGE_C_PIECE == 4
/* Source: CoDUOMP.exe 0x0051d000..0x0051d015 and exact same-module Mac symbol
 * RB_PickBufferOffsetATI. The Windows compiler
 * also inlined this source helper at 0x0051d07b, 0x0051d0f0, 0x0051d1bb, and
 * 0x0051d24c inside RB_SingleStageGenericATI. Its signed comparison wraps the
 * next allocation to byte offset zero only when the allocation end would
 * exceed the object-buffer capacity. */
int32_t RB_PickBufferOffsetATI(int32_t *currentOffset, int32_t size,
                               int32_t capacity)
{
    const int32_t offset =
        *currentOffset + size > capacity ? 0 : *currentOffset;

    *currentOffset = offset + size;
    return offset;
}

/* Source: CoDUOMP.exe 0x0051d020..0x0051d2fd.
 * Name and the RB_PickBufferOffsetATI source boundary: exact same-module Mac
 * symbols; the element array is a client array (EnableClientState 0x0051d033,
 * DisableClientState 0x0051d2eb). The offset picker is inlined for all four. */
void RB_SingleStageGenericATI(shaderStage_t *stage, int32_t indexCount,
                              const uint16_t *indexes)
{
    uint32_t texCoordOffsets[R_MAX_TEXTURE_UNITS];
    int32_t capacity;
    int32_t currentOffset;
    int32_t size;
    int32_t offset;
    int i;

    capacity = backEnd.dynamicBuffer.capacity;
    currentOffset = backEnd.dynamicBuffer.currentOffset;

    qglEnableClientState(GL_ELEMENT_ARRAY_ATI);
    RB_ComputeTexCoords(stage);

    for (i = 0; i < glConfig.maxActiveTextures; i++) {
        texCoordOffsets[i] = 0;
        if (stage->flags & (SHADER_STAGE_TEXCOORD_ARRAY0 << i)) {
            size = stage->bundle[i].texCoordComponentCount * tess.vertexCount * sizeof(float);
            offset = RB_PickBufferOffsetATI(&currentOffset, size, capacity);
            texCoordOffsets[i] = offset;
            qglUpdateObjectBufferATI(backEnd.dynamicBuffer.storage.atiObjectBuffer, offset, size, tess.activeTexCoords[i], GL_PRESERVE_ATI);
        }
    }

    RB_SetupMultitextureATI(stage, backEnd.dynamicBuffer.storage.atiObjectBuffer, texCoordOffsets, 0);

    if (stage->flags & SHADER_STAGE_COLOR_ARRAY) {
        size = tess.vertexCount * sizeof(tess.stageVertexColors[0]);
        offset = RB_PickBufferOffsetATI(&currentOffset, size, capacity);
        RB_ComputeColors(stage);
        if (!(glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY)) {
            qglEnableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
        }
        qglUpdateObjectBufferATI(backEnd.dynamicBuffer.storage.atiObjectBuffer, offset, size, tess.stageVertexColors, GL_PRESERVE_ATI);
        qglArrayObjectATI(GL_COLOR_ARRAY, 4, GL_UNSIGNED_BYTE, 0, backEnd.dynamicBuffer.storage.atiObjectBuffer, offset);
    } else {
        if (glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) {
            qglDisableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits &= ~GLS_CLIENT_COLOR_ARRAY;
        }
        if (stage->rgbGen == CGEN_LIGHTING_PRECALC)
            qglColor4ubv(backEnd.currentEntity->e.shaderRGBA);
        else
            qglColor4ubv(stage->constantColor);
    }

    if (stage->flags & SHADER_STAGE_NORMAL_ARRAY) {
        size = tess.vertexCount * sizeof(tess.stageNormals[0]);
        offset = RB_PickBufferOffsetATI(&currentOffset, size, capacity);
        qglUpdateObjectBufferATI(backEnd.dynamicBuffer.storage.atiObjectBuffer, offset, size, tess.stageNormals, GL_PRESERVE_ATI);
        if (!(glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY)) {
            qglEnableClientState(GL_NORMAL_ARRAY);
            glState.clientStateBits |= GLS_CLIENT_NORMAL_ARRAY;
        }
        qglArrayObjectATI(GL_NORMAL_ARRAY, 3, GL_FLOAT, 0, backEnd.dynamicBuffer.storage.atiObjectBuffer, offset);
    } else if (glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY) {
        qglDisableClientState(GL_NORMAL_ARRAY);
        glState.clientStateBits &= ~GLS_CLIENT_NORMAL_ARRAY;
    }

    size = tess.vertexComponentCount * tess.vertexCount * sizeof(float);
    offset = RB_PickBufferOffsetATI(&currentOffset, size, capacity);
    qglUpdateObjectBufferATI(backEnd.dynamicBuffer.storage.atiObjectBuffer, offset, size, tess.xyz, GL_PRESERVE_ATI);
    if (!(glState.clientStateBits & GLS_CLIENT_VERTEX_ARRAY)) {
        qglEnableClientState(GL_VERTEX_ARRAY);
        glState.clientStateBits |= GLS_CLIENT_VERTEX_ARRAY;
    }
    qglArrayObjectATI(GL_VERTEX_ARRAY, tess.vertexComponentCount, GL_FLOAT, 0, backEnd.dynamicBuffer.storage.atiObjectBuffer, offset);

    GL_State(stage->stateBits);
    backEnd.dynamicBuffer.currentOffset = currentOffset;
    qglDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_SHORT, indexes);
    qglDisableClientState(GL_ELEMENT_ARRAY_ATI);
}

/* Source: CoDUOMP.exe 0x0051d300..0x0051d353.
 * Name: exact same-module Mac symbol RB_IterateStagesGenericATI. The lightmap
 * debug mode draws only the first enabled stage whose first or second bundle
 * is a lightmap; otherwise all eight active-stage slots are considered. */
void RB_IterateStagesGenericATI(shaderCommands_t *input)
{
    int32_t stageIndex;

    for (stageIndex = 0;
         stageIndex < R_MAX_SHADER_STAGES;
         ++stageIndex) {
        shaderStage_t *stage = tess.activeStages[stageIndex];

        if (stage == NULL)
            return;
        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;

        RB_SingleStageGenericATI(stage, input->indexCount, input->indexes);
        if (r_lightmap->integer != 0 &&
            (stage->bundle[0].isLightmap != 0 ||
             stage->bundle[1].isLightmap != 0)) {
            return;
        }
    }
}

/* Source: CoDUOMP.exe 0x0051d360..0x0051d463.
 * Name: exact same-module Mac symbol ProjectDlightTextureATI. The local index
 * array is the original 393,216-element scratch span; RB_BuildDlightArrays
 * fills only the returned prefix. The default arm reads tr.dlightShader from
 * original address 0x048850f4. */
void ProjectDlightTextureATI(void)
{
    uint16_t filteredIndexes[R_MAX_TESS_INDEXES];
    int32_t lightIndex;

    /* 0x0051d37d tests the count once before the loop's own guard. */
    if (!backEnd.refdef.num_dlights)
        return;

    for (lightIndex = 0;
         lightIndex < backEnd.refdef.num_dlights;
         ++lightIndex) {
        int32_t filteredIndexCount;

        if (!(tess.dlightBits & (1 << lightIndex)))
            continue;

        /* Retail rereads backEnd.refdef.dlights for the argument and again
         * for backEnd.currentLight after the call (no cached light pointer). */
        filteredIndexCount = RB_BuildDlightArrays(
            &backEnd.refdef.dlights[lightIndex],
            tess.texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET],
            (uint8_t (*)[4])tess.vertexColors,
            filteredIndexes);

        if (filteredIndexCount == 0)
            continue;

        if ((tess.shader->lightingFlags & SHADER_LIGHTING_PER_ENTITY) != 0) {
            int32_t stageIndex;

            backEnd.currentLight = &backEnd.refdef.dlights[lightIndex];
            for (stageIndex = 0;
                 stageIndex < R_MAX_SHADER_STAGES;
                 ++stageIndex) {
                shaderStage_t *stage = tess.activeStages[stageIndex];

                if (stage == NULL)
                    break;
                if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0) {
                    RB_SingleStageGenericATI(stage, filteredIndexCount,
                                             filteredIndexes);
                }
            }
        } else if (tr.dlightShader->stages[0] != NULL) {
            RB_SingleStageGenericATI(tr.dlightShader->stages[0],
                                     filteredIndexCount,
                                     filteredIndexes);
        }
    }
}

/* Source: CoDUOMP.exe 0x0051d470..0x0051d5ce.
 * Name: exact same-module Mac symbol RB_StageIteratorGenericATI. The 5.0f
 * limit is the original shader-sort threshold for projected dynamic lights. */
void RB_StageIteratorGenericATI(qboolean portalPass)
{
    const float projectedDlightSortLimit = 5.0f;
    int32_t lightIndex;

    if (tess.activeStageCount <= 0)
        return;
    if (portalPass != qfalse && tess.dlightBits == 0)
        return;

    if (r_logFile->integer != 0) {
        GLimp_LogComment(va("--- RB_StageIteratorGenericATI( %s ) ---\n",
                            tess.shader->name));
    }
    RB_DeformTessGeometry();
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);

    if (portalPass == qfalse)
        RB_IterateStagesGenericATI(&tess);

    if (tess.dlightBits != 0 &&
        (tess.shader->sort <= projectedDlightSortLimit ||
         (tess.shader->lightingFlags & SHADER_LIGHTING_PER_ENTITY) != 0)) {
        if ((tess.shader->surfaceParmFlags &
             SHADER_DLIGHT_PROJECTION_BLOCK_MASK) == 0) {
            ProjectDlightTextureATI();
            return;
        }
    }

    if (!(tess.shader->lightingFlags & SHADER_LIGHTING_PER_ENTITY))
        return;
    /* Retail 0x0051d545 rereads backEnd.currentEntity->lights[i] by index
     * on every pass and tests a zero light count with JE. */
    if (!backEnd.currentEntity || !backEnd.currentEntity->lightCount)
        return;

    for (lightIndex = 0; lightIndex < backEnd.currentEntity->lightCount; lightIndex++) {
        int32_t stageIndex;

        backEnd.currentLight = backEnd.currentEntity->lights[lightIndex].light;
        if (backEnd.currentLight->type == R_LIGHT_TYPE_DIFFUSE_SUN)
            continue;

        backEnd.currentLightScale = backEnd.currentEntity->lights[lightIndex].scale;
        for (stageIndex = 0; stageIndex < R_MAX_SHADER_STAGES; stageIndex++) {
            shaderStage_t *stage = tess.activeStages[stageIndex];

            if (!stage)
                break;
            if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0) {
                RB_SingleStageGenericATI(stage, tess.indexCount,
                                         tess.indexes);
            }
        }
    }

    backEnd.currentLight = NULL;
}
#endif

#if !defined(BACKEND_SHADER_STAGE_C_PIECE) || BACKEND_SHADER_STAGE_C_PIECE == 5
void RB_SingleStageGenericNV(shaderStage_t *stage, int32_t indexCount,
                             const uint16_t *indexes)
{
    int i;
    int unit;
    int stride;
    int colorOffset;
    int normalOffset;
    int xyzOffset;
    int texCoordOffset[R_MAX_TEXTURE_UNITS];
    int texCoordCount[R_MAX_TEXTURE_UNITS];
    const float *texCoords[R_MAX_TEXTURE_UNITS];
    const void *texCoordPointers[R_MAX_TEXTURE_UNITS];
    const float *xyz;
    float *out;
    int padCount;

    colorOffset = 0;
    normalOffset = 0;
    stride = 0;

    RB_ComputeTexCoords(stage);

    for (unit = 0; unit < glConfig.maxActiveTextures; unit++) {
        if (stage->flags & (SHADER_STAGE_TEXCOORD_ARRAY0 << unit)) {
            texCoordOffset[unit] = stride;
            texCoordCount[unit] = stage->bundle[unit].texCoordComponentCount;
            stride += texCoordCount[unit] * sizeof(float);
            texCoords[unit] = tess.activeTexCoords[unit];
        }
    }

    if (stage->flags & SHADER_STAGE_COLOR_ARRAY) {
        colorOffset = stride;
        stride += sizeof(tess.stageVertexColors[0]);
        RB_ComputeColors(stage);
    }

    if (stage->flags & SHADER_STAGE_NORMAL_ARRAY) {
        normalOffset = stride;
        stride += sizeof(tess.stageNormals[0]);
    }

    xyzOffset = stride;
    stride += tess.vertexComponentCount * sizeof(float);

    xyz = tess.xyz;
    out = (float *)RB_GetBuffersNV(tess.vertexCount * stride);

    for (unit = 0; unit < glConfig.maxActiveTextures; unit++)
        texCoordPointers[unit] = (uint8_t *)out + texCoordOffset[unit];
    RB_SetupMultitexture(stage, texCoordPointers, stride);

    if (stage->flags & SHADER_STAGE_COLOR_ARRAY) {
        if (!(glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY)) {
            qglEnableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
        }
        qglColorPointer(4, GL_UNSIGNED_BYTE, stride, (uint8_t *)out + colorOffset);
    } else {
        if (glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) {
            qglDisableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits &= ~GLS_CLIENT_COLOR_ARRAY;
        }
        if (stage->rgbGen == CGEN_LIGHTING_PRECALC)
            qglColor4ubv(backEnd.currentEntity->e.shaderRGBA);
        else
            qglColor4ubv(stage->constantColor);
    }

    if (stage->flags & SHADER_STAGE_NORMAL_ARRAY) {
        if (!(glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY)) {
            qglEnableClientState(GL_NORMAL_ARRAY);
            glState.clientStateBits |= GLS_CLIENT_NORMAL_ARRAY;
        }
        qglNormalPointer(GL_FLOAT, stride, (uint8_t *)out + normalOffset);
    } else if (glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY) {
        qglDisableClientState(GL_NORMAL_ARRAY);
        glState.clientStateBits &= ~GLS_CLIENT_NORMAL_ARRAY;
    }

    if (!(glState.clientStateBits & GLS_CLIENT_VERTEX_ARRAY)) {
        qglEnableClientState(GL_VERTEX_ARRAY);
        glState.clientStateBits |= GLS_CLIENT_VERTEX_ARRAY;
    }
    qglVertexPointer(tess.vertexComponentCount, GL_FLOAT, stride, (uint8_t *)out + xyzOffset);

    if ((stage->flags & SHADER_STAGE_DYNAMIC_ARRAY_MASK) == (SHADER_STAGE_TEXCOORD_ARRAY0 | SHADER_STAGE_NORMAL_ARRAY)
        && texCoordCount[0] == RB_STAGE_TEXCOORD_COMPONENTS_2D && tess.vertexComponentCount == RB_STAGE_VERTEX_COMPONENTS_3D) {
        for (i = 0; i < tess.vertexCount; i++) {
            *out++ = *texCoords[0]++;
            *out++ = *texCoords[0]++;
            *out++ = tess.stageNormals[i][0];
            *out++ = tess.stageNormals[i][1];
            *out++ = tess.stageNormals[i][2];
            *out++ = *xyz++;
            *out++ = *xyz++;
            *out++ = *xyz++;
        }
    } else if ((stage->flags & SHADER_STAGE_DYNAMIC_ARRAY_MASK) == (SHADER_STAGE_TEXCOORD_ARRAY0 | SHADER_STAGE_COLOR_ARRAY)
               && texCoordCount[0] == RB_STAGE_TEXCOORD_COMPONENTS_2D && tess.vertexComponentCount == RB_STAGE_VERTEX_COMPONENTS_3D) {
        for (i = 0; i < tess.vertexCount; i++) {
            *out++ = *texCoords[0]++;
            *out++ = *texCoords[0]++;
            *out++ = *(float *)&tess.stageVertexColors[i];
            *out++ = *xyz++;
            *out++ = *xyz++;
            *out++ = *xyz++;
        }
    } else if ((stage->flags & SHADER_STAGE_DYNAMIC_ARRAY_MASK) == SHADER_STAGE_TEXCOORD_ARRAY0
               && texCoordCount[0] == RB_STAGE_TEXCOORD_COMPONENTS_2D && tess.vertexComponentCount == RB_STAGE_VERTEX_COMPONENTS_3D) {
        for (i = 0; i < tess.vertexCount; i++) {
            *out++ = *texCoords[0]++;
            *out++ = *texCoords[0]++;
            *out++ = *xyz++;
            *out++ = *xyz++;
            *out++ = *xyz++;
        }
    } else if ((stage->flags & SHADER_STAGE_DYNAMIC_ARRAY_MASK) == ((SHADER_STAGE_TEXCOORD_ARRAY0 << 1) | SHADER_STAGE_TEXCOORD_ARRAY0 | SHADER_STAGE_COLOR_ARRAY)
               && texCoordCount[0] == RB_STAGE_TEXCOORD_COMPONENTS_2D && texCoordCount[1] == RB_STAGE_TEXCOORD_COMPONENTS_2D
               && tess.vertexComponentCount == RB_STAGE_VERTEX_COMPONENTS_3D) {
        for (i = 0; i < tess.vertexCount; i++) {
            *out++ = *texCoords[0]++;
            *out++ = *texCoords[0]++;
            *out++ = *texCoords[1]++;
            *out++ = *texCoords[1]++;
            *out++ = *(float *)&tess.stageVertexColors[i];
            *out++ = *xyz++;
            *out++ = *xyz++;
            *out++ = *xyz++;
        }
    } else {
        for (i = 0; i < tess.vertexCount; i++) {
            RB_STAGE_COPY_TEXCOORDS(0)
            RB_STAGE_COPY_TEXCOORDS(1)
            RB_STAGE_COPY_TEXCOORDS(2)
            RB_STAGE_COPY_TEXCOORDS(3)
            RB_STAGE_COPY_TEXCOORDS(4)
            RB_STAGE_COPY_TEXCOORDS(5)
            RB_STAGE_COPY_TEXCOORDS(6)
            RB_STAGE_COPY_TEXCOORDS(7)
            if (stage->flags & SHADER_STAGE_COLOR_ARRAY)
                RB_STAGE_RECORD_FLOAT(colorOffset, 0) = *(float *)&tess.stageVertexColors[i];
            if (stage->flags & SHADER_STAGE_NORMAL_ARRAY) {
                RB_STAGE_RECORD_FLOAT(normalOffset, 0) = tess.stageNormals[i][0];
                RB_STAGE_RECORD_FLOAT(normalOffset, 1) = tess.stageNormals[i][1];
                RB_STAGE_RECORD_FLOAT(normalOffset, 2) = tess.stageNormals[i][2];
            }
            RB_STAGE_RECORD_FLOAT(xyzOffset, 0) = *xyz++;
            RB_STAGE_RECORD_FLOAT(xyzOffset, 1) = *xyz++;
            RB_STAGE_RECORD_FLOAT(xyzOffset, 2) = *xyz++;
            if (tess.vertexComponentCount == RB_STAGE_VERTEX_COMPONENTS_4D)
                RB_STAGE_RECORD_FLOAT(xyzOffset, 3) = *xyz++;
            out = (float *)((uint8_t *)out + stride);
        }
    }

    if ((int)out & RB_STAGE_OUTPUT_ALIGNMENT_MASK) {
        padCount = (R_STATIC_VERTEX_MEMORY_ALIGNMENT - ((int)out & RB_STAGE_OUTPUT_ALIGNMENT_MASK)) >> 2;
        do {
            *out++ = 0;
        } while (--padCount);
    }

    GL_State(stage->stateBits);
    GL_DrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_SHORT, indexes);
    RB_SetFenceNV();
}

/* Source: CoDUOMP.exe 0x0051e190..0x0051e1e3.
 * Name: exact same-module Mac symbol RB_IterateStagesGenericNV. The control
 * flow is the original NV twin of RB_IterateStagesGenericATI. */
void RB_IterateStagesGenericNV(shaderCommands_t *input)
{
    int32_t stageIndex;

    for (stageIndex = 0;
         stageIndex < R_MAX_SHADER_STAGES;
         ++stageIndex) {
        shaderStage_t *stage = tess.activeStages[stageIndex];

        if (stage == NULL)
            return;
        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;

        RB_SingleStageGenericNV(stage, input->indexCount, input->indexes);
        if (r_lightmap->integer != 0 &&
            (stage->bundle[0].isLightmap != 0 ||
             stage->bundle[1].isLightmap != 0)) {
            return;
        }
    }
}

/* Source: CoDUOMP.exe 0x0051e1f0..0x0051e303.
 * Name: exact same-module Mac symbol ProjectDlightTextureNV. NV requires the
 * dynamic ring capacity in addition to a nonempty world-dlight list. Its
 * default arm reads tr.dlightShader from original address 0x048850f4. */
void ProjectDlightTextureNV(void)
{
    uint16_t filteredIndexes[R_MAX_TESS_INDEXES];
    int32_t lightIndex;

    if (backEnd.refdef.num_dlights == 0 ||
        backEnd.dynamicBuffer.capacity == 0) {
        return;
    }

    for (lightIndex = 0;
         lightIndex < backEnd.refdef.num_dlights;
         ++lightIndex) {
        int32_t filteredIndexCount;

        if (!(tess.dlightBits & (1 << lightIndex)))
            continue;

        /* Retail rereads backEnd.refdef.dlights for the argument and again
         * for backEnd.currentLight after the call (no cached light pointer). */
        filteredIndexCount = RB_BuildDlightArrays(
            &backEnd.refdef.dlights[lightIndex],
            tess.texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET],
            (uint8_t (*)[4])tess.vertexColors,
            filteredIndexes);

        if (filteredIndexCount == 0)
            continue;

        if ((tess.shader->lightingFlags & SHADER_LIGHTING_PER_ENTITY) != 0) {
            int32_t stageIndex;

            backEnd.currentLight = &backEnd.refdef.dlights[lightIndex];
            for (stageIndex = 0;
                 stageIndex < R_MAX_SHADER_STAGES;
                 ++stageIndex) {
                shaderStage_t *stage = tess.activeStages[stageIndex];

                if (stage == NULL)
                    break;
                if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0) {
                    RB_SingleStageGenericNV(stage, filteredIndexCount,
                                            filteredIndexes);
                }
            }
        } else if (tr.dlightShader->stages[0] != NULL) {
            RB_SingleStageGenericNV(tr.dlightShader->stages[0],
                                    filteredIndexCount,
                                    filteredIndexes);
        }
    }
}

/* Source: CoDUOMP.exe 0x0051e310..0x0051e46e.
 * Name: exact same-module Mac symbol RB_StageIteratorGenericNV. This is the
 * original NV backend twin of RB_StageIteratorGenericATI. */
void RB_StageIteratorGenericNV(qboolean portalPass)
{
    const float projectedDlightSortLimit = 5.0f;
    int32_t lightIndex;

    if (tess.activeStageCount <= 0)
        return;
    if (portalPass != qfalse && tess.dlightBits == 0)
        return;

    if (r_logFile->integer != 0) {
        GLimp_LogComment(va("--- RB_StageIteratorGenericNV( %s ) ---\n",
                            tess.shader->name));
    }
    RB_DeformTessGeometry();
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);

    if (portalPass == qfalse)
        RB_IterateStagesGenericNV(&tess);

    if (tess.dlightBits != 0 &&
        (tess.shader->sort <= projectedDlightSortLimit ||
         (tess.shader->lightingFlags & SHADER_LIGHTING_PER_ENTITY) != 0)) {
        if ((tess.shader->surfaceParmFlags &
             SHADER_DLIGHT_PROJECTION_BLOCK_MASK) == 0) {
            ProjectDlightTextureNV();
            return;
        }
    }

    if (!(tess.shader->lightingFlags & SHADER_LIGHTING_PER_ENTITY))
        return;
    /* Retail 0x0051d545 rereads backEnd.currentEntity->lights[i] by index
     * on every pass and tests a zero light count with JE. */
    if (!backEnd.currentEntity || !backEnd.currentEntity->lightCount)
        return;

    for (lightIndex = 0; lightIndex < backEnd.currentEntity->lightCount; lightIndex++) {
        int32_t stageIndex;

        backEnd.currentLight = backEnd.currentEntity->lights[lightIndex].light;
        if (backEnd.currentLight->type == R_LIGHT_TYPE_DIFFUSE_SUN)
            continue;

        backEnd.currentLightScale = backEnd.currentEntity->lights[lightIndex].scale;
        for (stageIndex = 0; stageIndex < R_MAX_SHADER_STAGES; stageIndex++) {
            shaderStage_t *stage = tess.activeStages[stageIndex];

            if (!stage)
                break;
            if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0) {
                RB_SingleStageGenericNV(stage, tess.indexCount,
                                        tess.indexes);
            }
        }
    }

    backEnd.currentLight = NULL;
}
#endif

#if !defined(BACKEND_SHADER_STAGE_C_PIECE) || BACKEND_SHADER_STAGE_C_PIECE == 6
/* Source: CoDUOMP.exe 0x0051e470..0x0051eedf.
 * Name and source calls to RB_SetupMultitexture, GL_State, and
 * GL_DrawElements: exact same-module Mac symbols. Same record packing as
 * RB_SingleStageGenericNV. A persistent VBO receives one interleaved
 * BufferSubData upload from temporary memory at the current offset when the
 * record fits (open-coded at 0x0051e556..0x0051e568, branching, unlike the
 * RB_PickBufferOffsetARB body), else at offset 0. Stream mode maps a freshly
 * orphaned buffer, falling back to temporary memory and BufferData (size
 * recomputed from vertexCount * stride, 0x0051ee69). A failed UnmapBufferARB
 * skips the draw (0x0051ee65) but still unbinds. */
void RB_SingleStageGenericARB(shaderStage_t *stage, int32_t indexCount,
                              const uint16_t *indexes)
{
    int i;
    int unit;
    int stride;
    int colorOffset;
    int normalOffset;
    int xyzOffset;
    int size;
    int bufferOffset;
    int texCoordOffset[R_MAX_TEXTURE_UNITS];
    int texCoordCount[R_MAX_TEXTURE_UNITS];
    const float *texCoords[R_MAX_TEXTURE_UNITS];
    const void *texCoordPointers[R_MAX_TEXTURE_UNITS];
    const float *xyz;
    float *out;
    float *temp;

    colorOffset = 0;
    normalOffset = 0;
    stride = 0;

    RB_ComputeTexCoords(stage);

    for (unit = 0; unit < glConfig.maxActiveTextures; unit++) {
        if (stage->flags & (SHADER_STAGE_TEXCOORD_ARRAY0 << unit)) {
            texCoordOffset[unit] = stride;
            texCoordCount[unit] = stage->bundle[unit].texCoordComponentCount;
            stride += texCoordCount[unit] * sizeof(float);
            texCoords[unit] = tess.activeTexCoords[unit];
        }
    }

    if (stage->flags & SHADER_STAGE_COLOR_ARRAY) {
        colorOffset = stride;
        stride += sizeof(tess.stageVertexColors[0]);
        RB_ComputeColors(stage);
    }

    if (stage->flags & SHADER_STAGE_NORMAL_ARRAY) {
        normalOffset = stride;
        stride += sizeof(tess.stageNormals[0]);
    }

    xyzOffset = stride;
    stride += tess.vertexComponentCount * sizeof(float);
    xyz = tess.xyz;
    bufferOffset = 0;
    size = tess.vertexCount * stride;

    if (backEnd.dynamicBuffer.storage.glBuffer) {
        qglBindBufferARB(GL_ARRAY_BUFFER_ARB, backEnd.dynamicBuffer.storage.glBuffer);
        if (backEnd.dynamicBuffer.currentOffset + size <= backEnd.dynamicBuffer.capacity)
            bufferOffset = backEnd.dynamicBuffer.currentOffset;
    } else {
        qglBindBufferARB(GL_ARRAY_BUFFER_ARB, ++backEnd.dynamicBuffer.frameSerial);
    }

    for (unit = 0; unit < glConfig.maxActiveTextures; unit++)
        texCoordPointers[unit] = (const void *)(texCoordOffset[unit] + bufferOffset);
    RB_SetupMultitexture(stage, texCoordPointers, stride);

    if (stage->flags & SHADER_STAGE_COLOR_ARRAY) {
        if (!(glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY)) {
            qglEnableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
        }
        qglColorPointer(4, GL_UNSIGNED_BYTE, stride, (const void *)(bufferOffset + colorOffset));
    } else {
        if (glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) {
            qglDisableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits &= ~GLS_CLIENT_COLOR_ARRAY;
        }
        if (stage->rgbGen == CGEN_LIGHTING_PRECALC)
            qglColor4ubv(backEnd.currentEntity->e.shaderRGBA);
        else
            qglColor4ubv(stage->constantColor);
    }

    if (stage->flags & SHADER_STAGE_NORMAL_ARRAY) {
        if (!(glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY)) {
            qglEnableClientState(GL_NORMAL_ARRAY);
            glState.clientStateBits |= GLS_CLIENT_NORMAL_ARRAY;
        }
        qglNormalPointer(GL_FLOAT, stride, (const void *)(bufferOffset + normalOffset));
    } else if (glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY) {
        qglDisableClientState(GL_NORMAL_ARRAY);
        glState.clientStateBits &= ~GLS_CLIENT_NORMAL_ARRAY;
    }

    if (!(glState.clientStateBits & GLS_CLIENT_VERTEX_ARRAY)) {
        qglEnableClientState(GL_VERTEX_ARRAY);
        glState.clientStateBits |= GLS_CLIENT_VERTEX_ARRAY;
    }
    qglVertexPointer(tess.vertexComponentCount, GL_FLOAT, stride, (const void *)(bufferOffset + xyzOffset));

    if (backEnd.dynamicBuffer.storage.glBuffer) {
        temp = ri.Hunk_AllocateTempMemory(size);
        out = temp;
    } else {
        temp = NULL;
        qglBufferDataARB(GL_ARRAY_BUFFER_ARB, size, NULL, GL_STREAM_DRAW_ARB);
        out = qglMapBufferARB(GL_ARRAY_BUFFER_ARB, GL_WRITE_ONLY_ARB);
        if (!out) {
            temp = ri.Hunk_AllocateTempMemory(size);
            out = temp;
        }
    }

    if ((stage->flags & SHADER_STAGE_DYNAMIC_ARRAY_MASK) == (SHADER_STAGE_TEXCOORD_ARRAY0 | SHADER_STAGE_NORMAL_ARRAY)
        && texCoordCount[0] == RB_STAGE_TEXCOORD_COMPONENTS_2D && tess.vertexComponentCount == RB_STAGE_VERTEX_COMPONENTS_3D) {
        for (i = 0; i < tess.vertexCount; i++) {
            *out++ = *texCoords[0]++;
            *out++ = *texCoords[0]++;
            *out++ = tess.stageNormals[i][0];
            *out++ = tess.stageNormals[i][1];
            *out++ = tess.stageNormals[i][2];
            *out++ = *xyz++;
            *out++ = *xyz++;
            *out++ = *xyz++;
        }
    } else if ((stage->flags & SHADER_STAGE_DYNAMIC_ARRAY_MASK) == (SHADER_STAGE_TEXCOORD_ARRAY0 | SHADER_STAGE_COLOR_ARRAY)
               && texCoordCount[0] == RB_STAGE_TEXCOORD_COMPONENTS_2D && tess.vertexComponentCount == RB_STAGE_VERTEX_COMPONENTS_3D) {
        for (i = 0; i < tess.vertexCount; i++) {
            *out++ = *texCoords[0]++;
            *out++ = *texCoords[0]++;
            *out++ = *(float *)&tess.stageVertexColors[i];
            *out++ = *xyz++;
            *out++ = *xyz++;
            *out++ = *xyz++;
        }
    } else if ((stage->flags & SHADER_STAGE_DYNAMIC_ARRAY_MASK) == SHADER_STAGE_TEXCOORD_ARRAY0
               && texCoordCount[0] == RB_STAGE_TEXCOORD_COMPONENTS_2D && tess.vertexComponentCount == RB_STAGE_VERTEX_COMPONENTS_3D) {
        for (i = 0; i < tess.vertexCount; i++) {
            *out++ = *texCoords[0]++;
            *out++ = *texCoords[0]++;
            *out++ = *xyz++;
            *out++ = *xyz++;
            *out++ = *xyz++;
        }
    } else if ((stage->flags & SHADER_STAGE_DYNAMIC_ARRAY_MASK) == ((SHADER_STAGE_TEXCOORD_ARRAY0 << 1) | SHADER_STAGE_TEXCOORD_ARRAY0 | SHADER_STAGE_COLOR_ARRAY)
               && texCoordCount[0] == RB_STAGE_TEXCOORD_COMPONENTS_2D && texCoordCount[1] == RB_STAGE_TEXCOORD_COMPONENTS_2D
               && tess.vertexComponentCount == RB_STAGE_VERTEX_COMPONENTS_3D) {
        for (i = 0; i < tess.vertexCount; i++) {
            *out++ = *texCoords[0]++;
            *out++ = *texCoords[0]++;
            *out++ = *texCoords[1]++;
            *out++ = *texCoords[1]++;
            *out++ = *(float *)&tess.stageVertexColors[i];
            *out++ = *xyz++;
            *out++ = *xyz++;
            *out++ = *xyz++;
        }
    } else {
        for (i = 0; i < tess.vertexCount; i++) {
            RB_STAGE_COPY_TEXCOORDS(0)
            RB_STAGE_COPY_TEXCOORDS(1)
            RB_STAGE_COPY_TEXCOORDS(2)
            RB_STAGE_COPY_TEXCOORDS(3)
            RB_STAGE_COPY_TEXCOORDS(4)
            RB_STAGE_COPY_TEXCOORDS(5)
            RB_STAGE_COPY_TEXCOORDS(6)
            RB_STAGE_COPY_TEXCOORDS(7)
            if (stage->flags & SHADER_STAGE_COLOR_ARRAY)
                RB_STAGE_RECORD_FLOAT(colorOffset, 0) = *(float *)&tess.stageVertexColors[i];
            if (stage->flags & SHADER_STAGE_NORMAL_ARRAY) {
                RB_STAGE_RECORD_FLOAT(normalOffset, 0) = tess.stageNormals[i][0];
                RB_STAGE_RECORD_FLOAT(normalOffset, 1) = tess.stageNormals[i][1];
                RB_STAGE_RECORD_FLOAT(normalOffset, 2) = tess.stageNormals[i][2];
            }
            RB_STAGE_RECORD_FLOAT(xyzOffset, 0) = *xyz++;
            RB_STAGE_RECORD_FLOAT(xyzOffset, 1) = *xyz++;
            RB_STAGE_RECORD_FLOAT(xyzOffset, 2) = *xyz++;
            if (tess.vertexComponentCount == RB_STAGE_VERTEX_COMPONENTS_4D)
                RB_STAGE_RECORD_FLOAT(xyzOffset, 3) = *xyz++;
            out = (float *)((uint8_t *)out + stride);
        }
    }

    GL_State(stage->stateBits);

    if (backEnd.dynamicBuffer.storage.glBuffer) {
        qglBufferSubDataARB(GL_ARRAY_BUFFER_ARB, bufferOffset, size, temp);
        backEnd.dynamicBuffer.currentOffset = (size + bufferOffset + (R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1)) & ~(R_STATIC_VERTEX_MEMORY_ALIGNMENT - 1);
        ri.Hunk_FreeTempMemory(temp);
        GL_DrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_SHORT, indexes);
    } else if (!temp) {
        if (!qglUnmapBufferARB(GL_ARRAY_BUFFER_ARB))
            goto unbind;
        goto draw;
    } else {
        qglBufferDataARB(GL_ARRAY_BUFFER_ARB, tess.vertexCount * stride, temp, GL_STREAM_DRAW_ARB);
        ri.Hunk_FreeTempMemory(temp);
draw:
        GL_DrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_SHORT, indexes);
    }

unbind:
    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
}

/* Source: CoDUOMP.exe 0x0051eee0..0x0051eef5.
 * Name and signature: exact same-module Mac symbol
 * RB_PickBufferOffsetARB. The Windows compiler also inlined this helper
 * throughout RB_SingleStageGenericARB2 at 0x0051ef8a..0x0051f167. */
int32_t RB_PickBufferOffsetARB(int32_t *currentOffset, int32_t size,
                               int32_t capacity)
{
    const int32_t offset =
        *currentOffset + size > capacity ? 0 : *currentOffset;

    *currentOffset = offset + size;
    return offset;
}

/* Source: CoDUOMP.exe 0x0051ef00..0x0051f249.
 * Name and source calls to RB_PickBufferOffsetARB, RB_SetupMultitexture,
 * GL_State, and GL_DrawElements: exact same-module Mac symbols. This ARB2
 * path keeps source arrays separate and issues one BufferSubData upload for
 * each enabled array; retail keeps the upload offsets, sources and sizes in
 * three stack arrays and clears each texture-unit offset inside the loop.
 * Buffer offsets are passed through OpenGL's pointer parameters only while
 * GL_ARRAY_BUFFER_ARB is bound. */
void RB_SingleStageGenericARB2(shaderStage_t *stage, int32_t indexCount,
                               const uint16_t *indexes)
{
    enum {
        RB_ARB_UPLOAD_CAPACITY = R_MAX_TEXTURE_UNITS + 3
    };
    int32_t capacity;
    int32_t offsets[RB_ARB_UPLOAD_CAPACITY];
    const void *sources[RB_ARB_UPLOAD_CAPACITY];
    int32_t sizes[RB_ARB_UPLOAD_CAPACITY];
    const void *texCoordOffsets[R_MAX_TEXTURE_UNITS];
    int32_t currentOffset;
    int32_t uploadCount;
    uint32_t buffer;
    int i;

    if (backEnd.dynamicBuffer.storage.glBuffer) {
        buffer = backEnd.dynamicBuffer.storage.glBuffer;
        capacity = backEnd.dynamicBuffer.capacity;
        currentOffset = backEnd.dynamicBuffer.currentOffset;
    } else {
        currentOffset = 0;
        capacity = INT32_MAX;
        buffer = ++backEnd.dynamicBuffer.frameSerial;
    }

    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, buffer);
    uploadCount = 0;
    RB_ComputeTexCoords(stage);

    for (i = 0; i < glConfig.maxActiveTextures; i++) {
        texCoordOffsets[i] = NULL;
        if (stage->flags & (SHADER_STAGE_TEXCOORD_ARRAY0 << i)) {
            sizes[uploadCount] = stage->bundle[i].texCoordComponentCount * tess.vertexCount * sizeof(float);
            offsets[uploadCount] = RB_PickBufferOffsetARB(&currentOffset, sizes[uploadCount], capacity);
            sources[uploadCount] = tess.activeTexCoords[i];
            texCoordOffsets[i] = (const void *)offsets[uploadCount];
            uploadCount++;
        }
    }

    RB_SetupMultitexture(stage, texCoordOffsets, 0);

    if (stage->flags & SHADER_STAGE_COLOR_ARRAY) {
        sizes[uploadCount] = tess.vertexCount * sizeof(tess.stageVertexColors[0]);
        sources[uploadCount] = tess.stageVertexColors;
        offsets[uploadCount] = RB_PickBufferOffsetARB(&currentOffset, sizes[uploadCount], capacity);
        RB_ComputeColors(stage);
        if (!(glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY)) {
            qglEnableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits |= GLS_CLIENT_COLOR_ARRAY;
        }
        qglColorPointer(4, GL_UNSIGNED_BYTE, 0, (const void *)offsets[uploadCount]);
        uploadCount++;
    } else {
        if (glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) {
            qglDisableClientState(GL_COLOR_ARRAY);
            glState.clientStateBits &= ~GLS_CLIENT_COLOR_ARRAY;
        }
        if (stage->rgbGen == CGEN_LIGHTING_PRECALC)
            qglColor4ubv(backEnd.currentEntity->e.shaderRGBA);
        else
            qglColor4ubv(stage->constantColor);
    }

    if (stage->flags & SHADER_STAGE_NORMAL_ARRAY) {
        sizes[uploadCount] = tess.vertexCount * sizeof(tess.stageNormals[0]);
        sources[uploadCount] = tess.stageNormals;
        offsets[uploadCount] = RB_PickBufferOffsetARB(&currentOffset, sizes[uploadCount], capacity);
        if (!(glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY)) {
            qglEnableClientState(GL_NORMAL_ARRAY);
            glState.clientStateBits |= GLS_CLIENT_NORMAL_ARRAY;
        }
        qglNormalPointer(GL_FLOAT, 0, (const void *)offsets[uploadCount]);
        uploadCount++;
    } else if (glState.clientStateBits & GLS_CLIENT_NORMAL_ARRAY) {
        qglDisableClientState(GL_NORMAL_ARRAY);
        glState.clientStateBits &= ~GLS_CLIENT_NORMAL_ARRAY;
    }

    sizes[uploadCount] = tess.vertexComponentCount * tess.vertexCount * sizeof(float);
    sources[uploadCount] = tess.xyz;
    offsets[uploadCount] = RB_PickBufferOffsetARB(&currentOffset, sizes[uploadCount], capacity);
    if (!(glState.clientStateBits & GLS_CLIENT_VERTEX_ARRAY)) {
        qglEnableClientState(GL_VERTEX_ARRAY);
        glState.clientStateBits |= GLS_CLIENT_VERTEX_ARRAY;
    }
    qglVertexPointer(tess.vertexComponentCount, GL_FLOAT, 0, (const void *)offsets[uploadCount]);
    uploadCount++;

    if (!backEnd.dynamicBuffer.storage.glBuffer)
        qglBufferDataARB(GL_ARRAY_BUFFER_ARB, currentOffset, NULL, GL_STREAM_DRAW_ARB);
    else
        backEnd.dynamicBuffer.currentOffset = currentOffset;

    for (i = 0; i < uploadCount; i++)
        qglBufferSubDataARB(GL_ARRAY_BUFFER_ARB, offsets[i], sizes[i], sources[i]);

    GL_State(stage->stateBits);
    GL_DrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_SHORT, indexes);
    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
}

/* Source: CoDUOMP.exe 0x0051f250..0x0051f2ba.
 * Name and source-level no-argument boundary: exact same-module Mac symbol
 * RB_IterateStagesGenericARB. Interleaving selects packed vertex uploads;
 * otherwise each enabled array is uploaded separately. */
void RB_IterateStagesGenericARB(shaderCommands_t *input)
{
    int32_t stageIndex;

    for (stageIndex = 0;
         stageIndex < R_MAX_SHADER_STAGES;
         ++stageIndex) {
        shaderStage_t *stage = tess.activeStages[stageIndex];

        if (stage == NULL)
            return;
        if ((stage->flags & SHADER_STAGE_PER_LIGHT) != 0)
            continue;

        if (tr.vboInterleaved != qfalse) {
            RB_SingleStageGenericARB(stage, input->indexCount,
                                     input->indexes);
        } else {
            RB_SingleStageGenericARB2(stage, input->indexCount,
                                      input->indexes);
        }

        if (r_lightmap->integer != 0 &&
            (stage->bundle[0].isLightmap != 0 ||
             stage->bundle[1].isLightmap != 0)) {
            return;
        }
    }
}

/* Source: CoDUOMP.exe 0x0051f2c0..0x0051f3f4.
 * Name: exact same-module Mac symbol ProjectDlightTextureARB. The selector
 * between the two ARB upload paths is repeated for both per-light shader
 * stages and the dedicated tr.dlightShader stage read from original address
 * 0x048850f4. */
void ProjectDlightTextureARB(void)
{
    uint16_t filteredIndexes[R_MAX_TESS_INDEXES];
    int32_t lightIndex;

    if (backEnd.refdef.num_dlights == 0)
        return;

    for (lightIndex = 0;
         lightIndex < backEnd.refdef.num_dlights;
         ++lightIndex) {
        int32_t filteredIndexCount;

        if ((tess.dlightBits &
             (1u << (uint32_t)lightIndex)) == 0) {
            continue;
        }

        /* Retail rereads backEnd.refdef.dlights for the argument and again
         * for backEnd.currentLight after the call (no cached light pointer). */
        filteredIndexCount = RB_BuildDlightArrays(
            &backEnd.refdef.dlights[lightIndex],
            tess.texCoords[R_TESS_LIGHTMAP_TEXCOORD_SET],
            (uint8_t (*)[4])tess.vertexColors,
            filteredIndexes);

        if (filteredIndexCount == 0)
            continue;

        if ((tess.shader->lightingFlags &
             SHADER_LIGHTING_PER_ENTITY) != 0) {
            int32_t stageIndex;

            backEnd.currentLight = &backEnd.refdef.dlights[lightIndex];
            for (stageIndex = 0;
                 stageIndex < R_MAX_SHADER_STAGES;
                 ++stageIndex) {
                shaderStage_t *stage = tess.activeStages[stageIndex];

                if (stage == NULL)
                    break;
                if ((stage->flags & SHADER_STAGE_PER_LIGHT) == 0)
                    continue;

                if (tr.vboInterleaved != qfalse) {
                    RB_SingleStageGenericARB(stage, filteredIndexCount,
                                             filteredIndexes);
                } else {
                    RB_SingleStageGenericARB2(stage, filteredIndexCount,
                                              filteredIndexes);
                }
            }
        } else if (tr.dlightShader->stages[0] != NULL) {
            if (tr.vboInterleaved != qfalse) {
                RB_SingleStageGenericARB(tr.dlightShader->stages[0],
                                         filteredIndexCount,
                                         filteredIndexes);
            } else {
                RB_SingleStageGenericARB2(tr.dlightShader->stages[0],
                                          filteredIndexCount,
                                          filteredIndexes);
            }
        }
    }
}

/* Source: CoDUOMP.exe 0x0051f400..0x0051f587.
 * Name: exact same-module Mac symbol RB_StageIteratorGenericARB. Its stage,
 * projected-light, and entity-light control flow is the ARB twin of the ATI
 * and NV iterators, with the original upload-path selector at every draw. */
void RB_StageIteratorGenericARB(qboolean portalPass)
{
    const float projectedDlightSortLimit = 5.0f;
    int32_t lightIndex;

    if (tess.activeStageCount <= 0)
        return;
    if (portalPass != qfalse && tess.dlightBits == 0)
        return;

    if (r_logFile->integer != 0) {
        GLimp_LogComment(va("--- RB_StageIteratorGenericARB( %s ) ---\n",
                            tess.shader->name));
    }
    RB_DeformTessGeometry();
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);

    if (portalPass == qfalse)
        RB_IterateStagesGenericARB(&tess);

    if (tess.dlightBits != 0 &&
        (tess.shader->sort <= projectedDlightSortLimit ||
         (tess.shader->lightingFlags & SHADER_LIGHTING_PER_ENTITY) != 0)) {
        if ((tess.shader->surfaceParmFlags &
             SHADER_DLIGHT_PROJECTION_BLOCK_MASK) == 0) {
            ProjectDlightTextureARB();
            return;
        }
    }

    if (!(tess.shader->lightingFlags & SHADER_LIGHTING_PER_ENTITY))
        return;
    /* Retail 0x0051d545 rereads backEnd.currentEntity->lights[i] by index
     * on every pass and tests a zero light count with JE. */
    if (!backEnd.currentEntity || !backEnd.currentEntity->lightCount)
        return;

    for (lightIndex = 0; lightIndex < backEnd.currentEntity->lightCount; lightIndex++) {
        int32_t stageIndex;

        backEnd.currentLight = backEnd.currentEntity->lights[lightIndex].light;
        if (backEnd.currentLight->type == R_LIGHT_TYPE_DIFFUSE_SUN)
            continue;

        backEnd.currentLightScale = backEnd.currentEntity->lights[lightIndex].scale;
        for (stageIndex = 0; stageIndex < R_MAX_SHADER_STAGES; stageIndex++) {
            shaderStage_t *stage = tess.activeStages[stageIndex];

            if (!stage)
                break;
            if ((stage->flags & SHADER_STAGE_PER_LIGHT) == 0)
                continue;

            if (tr.vboInterleaved != qfalse) {
                RB_SingleStageGenericARB(stage, tess.indexCount,
                                         tess.indexes);
            } else {
                RB_SingleStageGenericARB2(stage, tess.indexCount,
                                          tess.indexes);
            }
        }
    }

    backEnd.currentLight = NULL;
}
#endif

#if !defined(BACKEND_SHADER_STAGE_C_PIECE) || BACKEND_SHADER_STAGE_C_PIECE == 7
/* Source: CoDUOMP.exe 0x005ced78..0x005ced83 (.data). The only consumer is
 * RB_CalcSpecularAlpha, matching the same-module Mac routine's fixed light
 * origin. Defined with tr_shade_calc: retail .data has it after tr_xmodel's tables. */
vec3_t rbSpecularLightOrigin = {-960.0f, 1980.0f, 96.0f};

/* Source: CoDUOMP.exe 0x005213e0..0x00521426.
 * Name: exact same-module Mac symbol TableForFunc. The Windows jump table
 * proves values 1..5 and their exact renderer waveform tables. */
const float *TableForFunc(shader_wave_func_t function)
{
    switch (function) {
    /* Q3 case order: retail lays the triangle block before the square
     * block (0x005213f5, 0x005213fb). */
    case SHADER_WAVE_SIN:
        return tr.sinTable;
    case SHADER_WAVE_TRIANGLE:
        return tr.triangleTable;
    case SHADER_WAVE_SQUARE:
        return tr.squareTable;
    case SHADER_WAVE_SAWTOOTH:
        return tr.sawToothTable;
    case SHADER_WAVE_INVERSE_SAWTOOTH:
        return tr.inverseSawToothTable;
    default:
        ri.Error(ERR_DROP,
                 "\x15" "TableForFunc called with invalid function '%d' "
                 "in shader '%s'\n",
                 function, tess.shader->name);
        return NULL;
    }
}

/* Source: CoDUOMP.exe 0x00521440..0x0052147c.
 * Name: exact same-module Mac symbol EvalWaveForm. The table coordinate is
 * stored as float before the original current-rounding-mode x87 FISTP. */
float EvalWaveForm(const waveForm_t *waveform)
{
    const float *table = TableForFunc(waveform->func);

    return table[RB_X87RoundFloatToInt(
                     (tess.shaderTime * waveform->frequency +
                      waveform->phase) * 1024.0f) & 1023] *
               waveform->amplitude +
           waveform->base;
}

/* Source: CoDUOMP.exe 0x00521480..0x005214e8.
 * Name: exact same-module Mac symbol EvalWaveFormClamped. The Windows x87
 * comparisons leave NaN unchanged while clamping ordinary values to [0, 1]. */
float EvalWaveFormClamped(const waveForm_t *waveform)
{
    const float glow = EvalWaveForm(waveform);

    if (glow < 0)
        return 0;
    if (glow > 1)
        return 1;
    return glow;
}

/* Source: CoDUOMP.exe 0x005214f0..0x00521573.
 * Name: exact same-module Mac symbol RB_CalcStretchTexCoords. The waveform
 * table coordinate is stored to float before the original signed-dword x87
 * FISTP, which retains the active rounding mode and returns integer-indefinite
 * when the coordinate is outside the signed 32-bit range. */
void RB_CalcStretchTexCoords(const waveForm_t *wf, float *st)
{
    float p;
    texModInfo_t tmi;

    p = 1.0f / EvalWaveForm(wf);

    tmi.matrix[0][0] = p;
    tmi.matrix[1][0] = 0;
    tmi.translate[0] = 0.5f - 0.5f * p;

    tmi.matrix[0][1] = 0;
    tmi.matrix[1][1] = p;
    tmi.translate[1] = 0.5f - 0.5f * p;

    RB_CalcTransformTexCoords(&tmi, st);
}

/* Source: CoDUOMP.exe 0x00521580..0x005216ec.
 * Name: exact same-module Mac symbol RB_CalcDeformVertexes. Windows evaluates
 * one synchronized displacement when frequency is zero; otherwise it adds the
 * position sum times deformationSpread to each vertex's waveform phase. */
void RB_CalcDeformVertexes(const deformStage_t *ds)
{
    int i;
    vec3_t offset;
    float scale;
    float *xyz = tess.xyz;
    const float *normal = (const float *)tess.stageNormals;
    const float *table;

    if (ds->deformationWave.frequency == 0) {
        scale = EvalWaveForm(&ds->deformationWave);

        for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, normal += 3) {
            offset[0] = normal[0] * scale;
            offset[1] = normal[1] * scale;
            offset[2] = normal[2] * scale;

            xyz[0] += offset[0];
            xyz[1] += offset[1];
            xyz[2] += offset[2];
        }
    } else {
        table = TableForFunc(ds->deformationWave.func);

        for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, normal += 3) {
            float off = (xyz[2] + xyz[1] + xyz[0]) * ds->deformationSpread;

            scale = table[RB_X87RoundFloatToInt(((float)(ds->deformationWave.phase + off) + tess.shaderTime * ds->deformationWave.frequency) * FUNCTABLE_SIZE) & FUNCTABLE_MASK] * ds->deformationWave.amplitude + ds->deformationWave.base;

            offset[0] = normal[0] * scale;
            offset[1] = normal[1] * scale;
            offset[2] = normal[2] * scale;

            xyz[0] += offset[0];
            xyz[1] += offset[1];
            xyz[2] += offset[2];
        }
    }
}

/* Source: CoDUOMP.exe 0x005216f0..0x00521874.
 * Name: exact same-module Mac symbol RB_CalcFlapVertexes. This is the same
 * wave displacement as RB_CalcDeformVertexes, additionally scaled by either
 * the base S or T coordinate selected by the caller. */
void RB_CalcFlapVertexes(const deformStage_t *ds, int axis)
{
    int i;
    vec3_t offset;
    float scale;
    float *xyz;
    const float *normal = NULL;
    const float *st = NULL;
    const float *table;

    /* LTCG ties: retail's sum loads xyz[0] before xyz[2] (0x005217e0) only
     * when normal and st are named before xyz, and computes st after the
     * frequency compare (0x0052170c) only when xyz is assigned first. */
    xyz = tess.xyz;
    normal = (const float *)tess.stageNormals;
    st = &tess.texCoords[R_TESS_BASE_TEXCOORD_SET][0][axis];

    if (ds->deformationWave.frequency == 0) {
        scale = EvalWaveForm(&ds->deformationWave);

        for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, normal += 3, st += 2) {
            float flap = scale * st[0];

            offset[0] = flap * normal[0];
            offset[1] = flap * normal[1];
            offset[2] = flap * normal[2];

            xyz[0] += offset[0];
            xyz[1] += offset[1];
            xyz[2] += offset[2];
        }
    } else {
        table = TableForFunc(ds->deformationWave.func);

        for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, normal += 3, st += 2) {
            /* Retail 0x005217e0 sums xyz[0], xyz[2], xyz[1]. */
            float off = (xyz[1] + (xyz[2] + xyz[0])) * ds->deformationSpread;

            scale = table[RB_X87RoundFloatToInt(((float)(off + ds->deformationWave.phase) + tess.shaderTime * ds->deformationWave.frequency) * FUNCTABLE_SIZE) & FUNCTABLE_MASK] * ds->deformationWave.amplitude + ds->deformationWave.base;
            scale *= st[0];

            offset[0] = scale * normal[0];
            offset[1] = scale * normal[1];
            offset[2] = scale * normal[2];

            xyz[0] += offset[0];
            xyz[1] += offset[1];
            xyz[2] += offset[2];
        }
    }
}

/* Source: CoDUOMP.exe 0x00521880..0x00521993.
 * Name: exact same-module Mac symbol RB_CalcDeformSyncNormals. The adjacent
 * table-sample difference supplies the wave slope used to rotate each normal
 * consistently with position-synchronized wave deformation. */
void RB_CalcDeformSyncNormals(const deformStage_t *ds)
{
    int i;
    int index;
    float scale;
    float sum;
    float off;
    vec3_t factor;
    float *xyz = tess.xyz;
    float *normal = (float *)tess.stageNormals;
    const float *table;

    table = TableForFunc(ds->deformationWave.func);

    for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, normal += 3) {
        sum = (float)(normal[2] + normal[0]) + normal[1];
        factor[0] = 1.0f - sum * normal[0];
        factor[1] = 1.0f - sum * normal[1];
        factor[2] = 1.0f - sum * normal[2];

        off = (xyz[2] + xyz[1] + xyz[0]) * ds->deformationSpread;
        index = RB_X87RoundFloatToInt(((float)(ds->deformationWave.phase + off) + tess.shaderTime * ds->deformationWave.frequency) * FUNCTABLE_SIZE);
        /* Slope of the synchronized wave: the adjacent table-sample
         * difference, scaled back to position units and negated. */
        scale = -((float)((table[(index + 1) & FUNCTABLE_MASK] - table[index & FUNCTABLE_MASK]) * ds->deformationWave.amplitude * FUNCTABLE_SIZE) * ds->deformationSpread);

        normal[0] += factor[0] * scale;
        normal[1] += factor[1] * scale;
        normal[2] += factor[2] * scale;

        VectorNormalizeFast(normal);
    }

    tess.stageTangentsValid = qfalse;
    tess.stageBitangentsValid = qfalse;
}

/* Source: CoDUOMP.exe 0x005219a0..0x00521ad3.
 * Name: exact same-module Mac symbol RB_CalcDeformNormals. Windows samples
 * four-dimensional noise at three X offsets (0, 100, 200), adds the scaled
 * results to the normal components, and fast-normalizes the result. */
void RB_CalcDeformNormals(const deformStage_t *ds)
{
    int i;
    float scale;
    const float *xyz = tess.xyz;
    float *normal = tess.stageNormals[0];

    /* Q3 shape: 0x005219c4..0x00521a88 recomputes all four noise arguments
     * before each call; the x/y/z pointers walk the vertex arrays. */
    for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, normal += 3) {
        scale = 0.98f;
        scale = Com_NoiseGet4f(xyz[0] * scale, xyz[1] * scale, xyz[2] * scale,
                               tess.shaderTime * ds->deformationWave.frequency);
        normal[0] += ds->deformationWave.amplitude * scale;

        scale = 0.98f;
        scale = Com_NoiseGet4f(100 + xyz[0] * scale, xyz[1] * scale, xyz[2] * scale,
                               tess.shaderTime * ds->deformationWave.frequency);
        normal[1] += ds->deformationWave.amplitude * scale;

        scale = 0.98f;
        scale = Com_NoiseGet4f(200 + xyz[0] * scale, xyz[1] * scale, xyz[2] * scale,
                               tess.shaderTime * ds->deformationWave.frequency);
        normal[2] += ds->deformationWave.amplitude * scale;

        VectorNormalizeFast(normal);
    }

    tess.stageTangentsValid = qfalse;
    tess.stageBitangentsValid = qfalse;
}

/* Source: CoDUOMP.exe 0x00521ae0..0x00521b7b.
 * Name: exact same-module Mac symbol RB_CalcBulgeVertexes. The Windows table
 * phase uses milliseconds*0.001 and 1024/(2*pi), whose original float bit
 * patterns are retained below. */
void RB_CalcBulgeVertexes(const deformStage_t *ds)
{
    int i;
    const float *st = (const float *)tess.texCoords[R_TESS_BASE_TEXCOORD_SET];
    float *xyz = tess.xyz;
    const float *normal = (const float *)tess.stageNormals;
    float now;

    now = backEnd.refdef.time * ds->bulgeSpeed * 0.001f;

    for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, st += 2, normal += 3) {
        int off;
        float scale;

        off = (ds->bulgeWidth * st[0] + now) * (float)(FUNCTABLE_SIZE / (M_PI * 2));

        scale = tr.sinTable[off & FUNCTABLE_MASK] * ds->bulgeHeight;

        xyz[0] += normal[0] * scale;
        xyz[1] += normal[1] * scale;
        xyz[2] += normal[2] * scale;
    }
}

/* Source: CoDUOMP.exe 0x00521b80..0x00521c19.
 * Name: exact same-module Mac symbol RB_CalcMoveVertexes. */
void RB_CalcMoveVertexes(const deformStage_t *ds)
{
    int i;
    float *xyz;
    const float *table;
    float scale;
    vec3_t offset;

    table = TableForFunc(ds->deformationWave.func);

    scale = table[RB_X87RoundFloatToInt((tess.shaderTime * ds->deformationWave.frequency + ds->deformationWave.phase) * FUNCTABLE_SIZE) & FUNCTABLE_MASK] * ds->deformationWave.amplitude + ds->deformationWave.base;

    offset[0] = ds->moveVector[0] * scale;
    offset[1] = ds->moveVector[1] * scale;
    offset[2] = ds->moveVector[2] * scale;

    xyz = tess.xyz;
    for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount) {
        xyz[0] += offset[0];
        xyz[1] += offset[1];
        xyz[2] += offset[2];
    }
}

#pragma optimize("p", on)
void DeformText(const char *text)
{
    int i;
    vec3_t origin, width, height;
    int len;
    int ch;
    uint8_t color[4];
    float bottom, top;
    vec3_t mid;
    const float *xyz;

    height[0] = 0;
    height[1] = 0;
    height[2] = -1;
    CrossProduct(tess.stageNormals[0], height, width);

    /* find the midpoint of the box */
    mid[0] = 0;
    mid[1] = 0;
    mid[2] = 0;
    bottom = 999999;
    top = -999999;
    xyz = tess.xyz;
    for (i = 0; i < 4; i++, xyz += tess.vertexComponentCount) {
        mid[0] = xyz[0] + mid[0];
        mid[1] = xyz[1] + mid[1];
        mid[2] = xyz[2] + mid[2];
        if (xyz[2] < bottom)
            bottom = xyz[2];
        if (xyz[2] > top)
            top = xyz[2];
    }
    origin[0] = mid[0] * 0.25f;
    origin[1] = mid[1] * 0.25f;
    origin[2] = mid[2] * 0.25f;

    /* determine the individual character size */
    height[0] = 0;
    height[1] = 0;
    height[2] = (top - bottom) * 0.5f;

    width[0] = width[0] * (height[2] * -0.75f);
    width[1] = width[1] * (height[2] * -0.75f);
    width[2] = width[2] * (height[2] * -0.75f);

    /* determine the starting position */
    len = strlen(text);
    origin[0] = origin[0] + (len - 1) * width[0];
    origin[1] = origin[1] + (len - 1) * width[1];
    origin[2] = origin[2] + (len - 1) * width[2];

    /* clear the shader indexes */
    tess.indexCount = 0;
    tess.vertexCount = 0;

    color[0] = color[1] = color[2] = color[3] = 255;

    /* draw each character */
    for (i = 0; i < len; i++) {
        ch = text[i];
        ch &= 255;

        if (ch != ' ') {
            int row, col;
            float frow, fcol, size;

            row = ch >> 4;
            col = ch & 15;

            frow = row * 0.0625f;
            fcol = col * 0.0625f;
            size = 0.0625f;

            RB_AddQuadStampExt(origin, width, height, color, fcol, frow, fcol + size, frow + size);
        }
        origin[0] = origin[0] + -2 * width[0];
        origin[1] = origin[1] + -2 * width[1];
        origin[2] = origin[2] + -2 * width[2];
    }
}

/* Source: CoDUOMP.exe 0x00521fc0..0x0052203c.
 * Name: exact same-module Mac symbol GlobalPositionToLocal. The expression
 * ordering follows the original x87 stack so each component retains its two
 * successive additions. */
#pragma optimize("", on)
void GlobalPositionToLocal(const vec3_t world, vec3_t local)
{
    /* 0x00521fc0..0x00522033 retains all three x87 subtraction results
     * across the complete unrolled transform and rounds only each output. */
    const long double translatedX =
        (long double)world[0] - backEnd.orientation.origin[0];
    const long double translatedY =
        (long double)world[1] - backEnd.orientation.origin[1];
    const long double translatedZ =
        (long double)world[2] - backEnd.orientation.origin[2];
    int32_t component;

    for (component = 0; component < 3; ++component) {
        local[component] = (float)(
            (translatedZ * backEnd.orientation.axis[component][2] +
             translatedY * backEnd.orientation.axis[component][1]) +
            translatedX * backEnd.orientation.axis[component][0]);
    }
}

/* Source: CoDUOMP.exe 0x00522040..0x005220a2.
 * Name: exact same-module Mac symbol GlobalVectorToLocal. Unlike the position
 * variant this applies only the current model orientation axes. Each sum is
 * grouped in the order emitted by the original x87 instructions. */
void GlobalVectorToLocal(const vec3_t world, vec3_t local)
{
    int32_t component;

    for (component = 0; component < 3; ++component) {
        local[component] =
            (backEnd.orientation.axis[component][0] * world[0] +
             backEnd.orientation.axis[component][2] * world[2]) +
            backEnd.orientation.axis[component][1] * world[1];
    }
}

/* Source: CoDUOMP.exe 0x005220b0..0x00522350.
 * Name: exact same-module Mac symbol AutospriteDeform. Each source group of
 * four vertices contributes its center and half-diagonal radius; the output
 * quad faces the current view and retains the first source vertex's color. */
void AutospriteDeform(void)
{
    int i;
    int oldVerts;
    float *xyz;
    vec3_t mid, delta;
    float radius;
    vec3_t left, up;
    vec3_t leftDir, upDir;

    if (tess.vertexCount & 3)
        ri.Printf(R_PRINT_WARNING, "Autosprite shader %s had odd vertex count\n", tess.shader->name);
    if (tess.indexCount != (tess.vertexCount >> 2) * 6)
        ri.Printf(R_PRINT_WARNING, "Autosprite shader %s had odd index count\n", tess.shader->name);

    oldVerts = tess.vertexCount;
    tess.vertexCount = 0;
    tess.indexCount = 0;

    if (backEnd.currentEntity != &tr.worldEntity) {
        GlobalVectorToLocal(backEnd.viewParms.orientation.axis[1], leftDir);
        GlobalVectorToLocal(backEnd.viewParms.orientation.axis[2], upDir);
    } else {
        leftDir[0] = backEnd.viewParms.orientation.axis[1][0];
        leftDir[1] = backEnd.viewParms.orientation.axis[1][1];
        leftDir[2] = backEnd.viewParms.orientation.axis[1][2];
        upDir[0] = backEnd.viewParms.orientation.axis[2][0];
        upDir[1] = backEnd.viewParms.orientation.axis[2][1];
        upDir[2] = backEnd.viewParms.orientation.axis[2][2];
    }

    xyz = tess.xyz;
    for (i = 0; i < oldVerts; i += 4, xyz += 4 * tess.vertexComponentCount) {
        /* find the midpoint */

        mid[0] = 0.25f * (xyz[0] + xyz[tess.vertexComponentCount] + xyz[tess.vertexComponentCount * 2] + xyz[tess.vertexComponentCount * 3]);
        mid[1] = 0.25f * (xyz[1] + xyz[tess.vertexComponentCount + 1] + xyz[tess.vertexComponentCount * 2 + 1] + xyz[tess.vertexComponentCount * 3 + 1]);
        mid[2] = 0.25f * (xyz[2] + xyz[tess.vertexComponentCount + 2] + xyz[tess.vertexComponentCount * 2 + 2] + xyz[tess.vertexComponentCount * 3 + 2]);

        delta[0] = xyz[0] - mid[0];
        delta[1] = xyz[1] - mid[1];
        delta[2] = xyz[2] - mid[2];
        radius = (float)sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]) * 0.707f; /* / sqrt(2) */

        left[0] = leftDir[0] * radius;
        left[1] = leftDir[1] * radius;
        left[2] = leftDir[2] * radius;
        up[0] = upDir[0] * radius;
        up[1] = upDir[1] * radius;
        up[2] = upDir[2] * radius;

        if (backEnd.viewParms.isMirror) {
            left[0] = -left[0];
            left[1] = -left[1];
            left[2] = -left[2];
        }

        /* compensate for scale in the axes if necessary */
        if (backEnd.currentEntity->e.nonNormalizedAxes) {
            const float *axis = backEnd.currentEntity->e.axis[0];
            float axisLength;

            axisLength = sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
            if (!axisLength)
                axisLength = 0;
            else
                axisLength = 1.0f / axisLength;

            left[0] = left[0] * axisLength;
            left[1] = left[1] * axisLength;
            left[2] = left[2] * axisLength;
            up[0] = up[0] * axisLength;
            up[1] = up[1] * axisLength;
            up[2] = up[2] * axisLength;
        }

        RB_AddQuadStamp(mid, left, up, (const uint8_t *)&tess.vertexColors[i]);
    }
}

/* Source: CoDUOMP.exe 0x00522360..0x005229cf.
 * Name: exact same-module Mac symbol Autosprite2Deform. For each pair of
 * indexed triangles, the original selects the two shortest directed edges,
 * treats their midpoints as the billboard's major axis, and rotates those
 * edges around that axis to face the view. The Mac body walks a six-entry
 * edge table; Windows unrolls it (0x00522420..0x005227df). */
void Autosprite2Deform(void)
{
    /* Five unused locals with dead initializers. None is individually
     * evidenced by retail; they exist because retail numbers the edges
     * elements 5 later (mod 8) than this body otherwise does, which decides
     * the j=0 lane-0 midpoint load order (fld [edi]; fadd [ebx], 0x005227e3)
     * (replay g105). */
    int unused1 = 0;
    int unused2 = 0;
    int unused3 = 0;
    int unused4 = 0;
    int unused5 = 0;
    enum {
        AUTOSPRITE2_VERTICES_PER_QUAD = 4,
        AUTOSPRITE2_INDEXES_PER_QUAD = 6,
        AUTOSPRITE2_TRIANGLE_INDEX_COUNT = 3,
        AUTOSPRITE2_EDGE_COUNT = 6
    };
    int i, j;
    vec3_t forward;

    if (tess.vertexCount & (AUTOSPRITE2_VERTICES_PER_QUAD - 1)) {
        ri.Printf(R_PRINT_WARNING, "Autosprite2 shader %s had odd vertex count\n", tess.shader->name);
    }
    if (tess.indexCount != (tess.vertexCount >> 2) * AUTOSPRITE2_INDEXES_PER_QUAD) {
        ri.Printf(R_PRINT_WARNING, "Autosprite2 shader %s had odd index count\n", tess.shader->name);
    }

    if (backEnd.currentEntity != &tr.worldEntity) {
        GlobalVectorToLocal(backEnd.viewParms.orientation.axis[0], forward);
    } else {
        forward[0] = backEnd.viewParms.orientation.axis[0][0];
        forward[1] = backEnd.viewParms.orientation.axis[0][1];
        forward[2] = backEnd.viewParms.orientation.axis[0][2];
    }

    for (i = 0; i < tess.indexCount; i += AUTOSPRITE2_INDEXES_PER_QUAD) {
        float lengths[2];
        float *edges[2][2];
        vec3_t mid[2];
        float negL;
        vec3_t major, minor;
        float *v1, *v2;
        float l;

        lengths[0] = lengths[1] = FLT_MAX;
        /* Two statements: retail clears edges[0][0] (EDI) before
         * edges[0][1] (EBX) at 0x0052248d..0x00522491; the chained form
         * clears them in the other order. */
        edges[0][0] = NULL;
        edges[0][1] = NULL;

        for (j = 0; j < AUTOSPRITE2_EDGE_COUNT; j++) {
            vec3_t temp;

            /* A six-entry edge table here flips the link-order toggle set. */
            v1 = &tess.xyz[tess.indexes[i + j / AUTOSPRITE2_TRIANGLE_INDEX_COUNT * AUTOSPRITE2_TRIANGLE_INDEX_COUNT + j % AUTOSPRITE2_TRIANGLE_INDEX_COUNT] * tess.vertexComponentCount];
            v2 = &tess.xyz[tess.indexes[i + j / AUTOSPRITE2_TRIANGLE_INDEX_COUNT * AUTOSPRITE2_TRIANGLE_INDEX_COUNT + (j + 1) % AUTOSPRITE2_TRIANGLE_INDEX_COUNT] * tess.vertexComponentCount];

            temp[0] = v2[0] - v1[0];
            temp[1] = v2[1] - v1[1];
            temp[2] = v2[2] - v1[2];
            l = temp[0] * temp[0] + temp[1] * temp[1] + temp[2] * temp[2];
            if (l < lengths[0]) {
                lengths[1] = lengths[0];
                edges[1][0] = edges[0][0];
                edges[1][1] = edges[0][1];
                edges[0][0] = v1;
                edges[0][1] = v2;
                lengths[0] = l;
            } else if (l < lengths[1]) {
                edges[1][0] = v1;
                edges[1][1] = v2;
                lengths[1] = l;
            }
        }

        for (j = 0; j < 2; j++) {
            mid[j][0] = 0.5f * (edges[j][0][0] + edges[j][1][0]);
            mid[j][1] = 0.5f * (edges[j][0][1] + edges[j][1][1]);
            mid[j][2] = 0.5f * (edges[j][0][2] + edges[j][1][2]);
        }

        /* 0x00522819..0x0052284d and the tail schedule (0x0052293d): the
         * explicit float conversions on major[0] and both l stores are one
         * IL node each (+1 front-end temporary), which gives retail's j=1
         * midpoint order and IV-increment slot; without them 8 rows. */
        major[0] = (float)(mid[1][0] - mid[0][0]);
        major[1] = mid[1][1] - mid[0][1];
        major[2] = mid[1][2] - mid[0][2];

        /* Dead clear: it names minor's scalars before negL, so the edge
         * products load negL first and minor before l as retail
         * (0x005228d2..0x005229ac). */
        minor[0] = minor[1] = minor[2] = 0;
        CrossProduct(major, forward, minor);
        VectorNormalize(minor);

        l = (float)(0.5 * sqrt(lengths[0]));
        negL = -l;
        edges[0][0][0] = mid[0][0] + negL * minor[0];
        edges[0][0][1] = mid[0][1] + negL * minor[1];
        edges[0][0][2] = mid[0][2] + negL * minor[2];
        edges[0][1][0] = mid[0][0] + minor[0] * l;
        edges[0][1][1] = mid[0][1] + minor[1] * l;
        edges[0][1][2] = mid[0][2] + minor[2] * l;

        l = (float)(0.5 * sqrt(lengths[1]));
        edges[1][0][0] = mid[1][0] + minor[0] * l;
        edges[1][0][1] = mid[1][1] + minor[1] * l;
        edges[1][0][2] = mid[1][2] + minor[2] * l;
        negL = -l;
        edges[1][1][0] = mid[1][0] + negL * minor[0];
        edges[1][1][1] = mid[1][1] + negL * minor[1];
        edges[1][1][2] = mid[1][2] + negL * minor[2];
    }
}

/* Source: CoDUOMP.exe 0x005229d0..0x00522a94.
 * Evidence: its jump
 * table at 0x00522a98. Name: exact same-module Mac symbol
 * RB_DeformTessGeometry. The jump table proves both the deform enum ordering
 * and the mapping from text modes 0..7 to the refdef's 32-byte text slots. */
void RB_DeformTessGeometry(void)
{
    int i;
    const deformStage_t *ds;

    for (i = 0; i < tess.shader->numDeforms; i++) {
        ds = &tess.shader->deforms[i];

        switch (ds->deformation) {
        case DEFORM_NORMALS:
            RB_CalcDeformNormals(ds);
            break;
        case DEFORM_SYNC_NORMALS:
            RB_CalcDeformSyncNormals(ds);
            break;
        case DEFORM_WAVE:
            RB_CalcDeformVertexes(ds);
            break;
        case DEFORM_FLAP_S:
            RB_CalcFlapVertexes(ds, 0);
            break;
        case DEFORM_FLAP_T:
            RB_CalcFlapVertexes(ds, 1);
            break;
        case DEFORM_BULGE:
            RB_CalcBulgeVertexes(ds);
            break;
        case DEFORM_MOVE:
            RB_CalcMoveVertexes(ds);
            break;
        case DEFORM_PROJECTION_SHADOW:
            RB_ProjectionShadowDeform();
            break;
        case DEFORM_AUTOSPRITE:
            AutospriteDeform();
            break;
        case DEFORM_AUTOSPRITE2:
            Autosprite2Deform();
            break;
        case DEFORM_TEXT0:
        case DEFORM_TEXT1:
        case DEFORM_TEXT2:
        case DEFORM_TEXT3:
        case DEFORM_TEXT4:
        case DEFORM_TEXT5:
        case DEFORM_TEXT6:
        case DEFORM_TEXT7:
            DeformText(backEnd.refdef.text[ds->deformation - DEFORM_TEXT0]);
            break;
        }
    }
}

/* Source: CoDUOMP.exe 0x00522ae0..0x00522b11.
 * Name: exact same-module Mac symbol RB_CalcColorFromEntity. */
void RB_CalcColorFromEntity(uint8_t *dstColors)
{
    int32_t vertexIndex;
    int32_t *packedColors = (int32_t *)dstColors;
    int32_t packedColor;

    if (backEnd.currentEntity == NULL)
        return;

    packedColor = *(int32_t *)backEnd.currentEntity->e.shaderRGBA;
    for (vertexIndex = 0; vertexIndex < tess.vertexCount;
         ++vertexIndex, ++packedColors) {
        *packedColors = packedColor;
    }
}

/* Source: CoDUOMP.exe 0x00522b20..0x00522b82.
 * Name: exact same-module Mac symbol RB_CalcColorFromOneMinusEntity. */
void RB_CalcColorFromOneMinusEntity(uint8_t *dstColors)
{
    int32_t vertexIndex;
    int32_t *packedColors = (int32_t *)dstColors;
    uint8_t invertedColor[4];
    int32_t packedColor;

    if (backEnd.currentEntity == NULL)
        return;

    invertedColor[0] = UINT8_MAX - backEnd.currentEntity->e.shaderRGBA[0];
    invertedColor[1] = UINT8_MAX - backEnd.currentEntity->e.shaderRGBA[1];
    invertedColor[2] = UINT8_MAX - backEnd.currentEntity->e.shaderRGBA[2];
    /* This also inverts alpha; the alphaGen pass rewrites it. */
    invertedColor[3] = UINT8_MAX - backEnd.currentEntity->e.shaderRGBA[3];
    packedColor = *(int32_t *)invertedColor;
    for (vertexIndex = 0; vertexIndex < tess.vertexCount;
         ++vertexIndex, ++packedColors) {
        *packedColors = packedColor;
    }
}

/* Source: CoDUOMP.exe 0x00522b90..0x00522bc9.
 * Name: exact same-module Mac symbol RB_CalcAlphaFromEntity. */
void RB_CalcAlphaFromEntity(uint8_t *dstColors)
{
    int32_t vertexIndex;

    if (backEnd.currentEntity == NULL)
        return;

    dstColors += 3;
    for (vertexIndex = 0; vertexIndex < tess.vertexCount;
         ++vertexIndex, dstColors += 4) {
        *dstColors = backEnd.currentEntity->e.shaderRGBA[3];
    }
}

/* Source: CoDUOMP.exe 0x00522bd0..0x00522c10.
 * Name: exact same-module Mac symbol RB_CalcAlphaFromOneMinusEntity. */
void RB_CalcAlphaFromOneMinusEntity(uint8_t *dstColors)
{
    int32_t vertexIndex;

    if (backEnd.currentEntity == NULL)
        return;

    dstColors += 3;
    for (vertexIndex = 0; vertexIndex < tess.vertexCount;
         ++vertexIndex, dstColors += 4) {
        *dstColors = UINT8_MAX - backEnd.currentEntity->e.shaderRGBA[3];
    }
}

/* Source: CoDUOMP.exe 0x00522c20..0x00522d14.
 * Name: exact same-module Mac symbol RB_CalcWaveColor. Noise waves use
 * Com_NoiseGet4f(0,0,0,(shaderTime+phase)*frequency); table waves apply the
 * renderer identity-light scale after evaluating the waveform. */
void RB_CalcWaveColor(const waveForm_t *wf, unsigned char *dstColors)
{
    int i;
    int v;
    float glow;
    int *colors = (int *)dstColors;
    byte color[4];

    if (wf->func == SHADER_WAVE_NOISE) {
        glow = wf->base + Com_NoiseGet4f(0, 0, 0, (tess.shaderTime + wf->phase) * wf->frequency) * wf->amplitude;
    } else {
        glow = EvalWaveForm(wf) * tr.identityLight;
    }

    if (glow < 0) {
        glow = 0;
    } else if (glow > 1) {
        glow = 1;
    }

    v = RB_X87RoundFloatToInt(255 * glow);
    color[0] = color[1] = color[2] = v;
    color[3] = 255;
    v = *(int *)color;

    for (i = 0; i < tess.vertexCount; i++, colors++) {
        *colors = v;
    }
}

/* Source: CoDUOMP.exe 0x00522d20..0x00522d57.
 * Name: exact same-module Mac symbol RB_CalcWaveAlpha. */
void RB_CalcWaveAlpha(const waveForm_t *waveform, uint8_t *dstColors)
{
    int32_t vertexIndex;
    int32_t alpha;
    float glow;

    glow = EvalWaveFormClamped(waveform);
    alpha = 255 * glow;
    for (vertexIndex = 0; vertexIndex < tess.vertexCount;
         ++vertexIndex, dstColors += 4) {
        dstColors[3] = alpha;
    }
}

/* Source: CoDUOMP.exe 0x00522d60..0x00522e28.
 * Name: exact same-module Mac symbol RB_CalcEnvironmentTexCoords. The Windows
 * code normalizes the vertex-to-eye delta, reflects its Y/Z components about
 * the vertex normal, and maps those two components into the 2D texture range. */
void RB_CalcEnvironmentTexCoords(float *st)
{
    int i;
    const float *v;
    const float *normal;
    vec3_t viewer;
    vec3_t reflected;
    float d;

    v = tess.xyz;
    normal = (const float *)tess.stageNormals;

    for (i = 0; i < tess.vertexCount; i++, v += tess.vertexComponentCount, normal += 3, st += 2) {
        viewer[0] = backEnd.orientation.viewOrigin[0] - v[0];
        viewer[1] = backEnd.orientation.viewOrigin[1] - v[1];
        viewer[2] = backEnd.orientation.viewOrigin[2] - v[2];
        VectorNormalizeFast(viewer);

        d = viewer[0] * normal[0] + viewer[1] * normal[1] + viewer[2] * normal[2];

        /* Retail computes only the Y and Z reflections (0x00522dd1). */
        reflected[1] = d * normal[1] * 2 - viewer[1];
        reflected[2] = d * normal[2] * 2 - viewer[2];

        st[0] = (reflected[1] + 1.0f) * 0.5f;
        st[1] = 0.5f - reflected[2] * 0.5f;
    }
}

/* Source: CoDUOMP.exe 0x00522e30..0x00522e7b.
 * Name: exact same-module Mac symbol RB_CalcCubeMapEyeToVertexTexCoords. */
void RB_CalcCubeMapEyeToVertexTexCoords(float *st)
{
    int i;
    const float *xyz;

    xyz = tess.xyz;
    for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, st += 3) {
        st[0] = xyz[0] - backEnd.orientation.viewOrigin[0];
        st[1] = xyz[1] - backEnd.orientation.viewOrigin[1];
        st[2] = xyz[2] - backEnd.orientation.viewOrigin[2];
    }
}

/* Source: CoDUOMP.exe 0x00522e80..0x00522ecb.
 * Name: exact same-module Mac symbol RB_CalcCubeMapVertexToEyeTexCoords. */
void RB_CalcCubeMapVertexToEyeTexCoords(float *st)
{
    int i;
    const float *xyz;

    xyz = tess.xyz;
    for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, st += 3) {
        st[0] = backEnd.orientation.viewOrigin[0] - xyz[0];
        st[1] = backEnd.orientation.viewOrigin[1] - xyz[1];
        st[2] = backEnd.orientation.viewOrigin[2] - xyz[2];
    }
}

/* Source: CoDUOMP.exe 0x00522ed0..0x00522f7a.
 * Name: exact same-module Mac symbol RB_CalcCubeMapReflectionTexCoords. The
 * Windows helper intentionally reflects the unnormalized vertex-to-eye vector. */
void RB_CalcCubeMapReflectionTexCoords(float *st)
{
    int i;
    const float *xyz;
    const float *normal;
    vec3_t viewer;
    vec3_t reflected;
    float d;

    xyz = tess.xyz;
    normal = (const float *)tess.stageNormals;
    for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, normal += 3, st += 3) {
        viewer[0] = backEnd.orientation.viewOrigin[0] - xyz[0];
        viewer[1] = backEnd.orientation.viewOrigin[1] - xyz[1];
        viewer[2] = backEnd.orientation.viewOrigin[2] - xyz[2];

        /* Retail 0x00522f15 folds y and x from the x87 stack, then z. */
        d = 2 * (viewer[2] * normal[2] + (viewer[0] * normal[0] + viewer[1] * normal[1]));

        reflected[0] = d * normal[0];
        reflected[1] = d * normal[1];
        reflected[2] = d * normal[2];

        st[0] = reflected[0] - viewer[0];
        st[1] = reflected[1] - viewer[1];
        st[2] = reflected[2] - viewer[2];
    }
}

/* Source: CoDUOMP.exe 0x00522f80..0x0052306c.
 * Name: exact same-module Mac symbol RB_CalcCubeMapLightVectorTexCoords. The
 * light's homogeneous position is transformed into the current surface space
 * before the per-vertex subtraction. */
void RB_CalcCubeMapLightVectorTexCoords(float *st)
{
    const renderer_light_t *light = backEnd.currentLight;
    vec3_t localLightPosition;
    vec3_t transformedLightPosition;
    int i;
    const float *xyz;

    /* Retail 0x00522f9e lays the positional (w != 0) arm first. */
    if (light->position[3] != 0.0f) {
        localLightPosition[0] = light->position[0] - backEnd.orientation.origin[0];
        localLightPosition[1] = light->position[1] - backEnd.orientation.origin[1];
        localLightPosition[2] = light->position[2] - backEnd.orientation.origin[2];
    } else {
        localLightPosition[0] = light->position[0];
        localLightPosition[1] = light->position[1];
        localLightPosition[2] = light->position[2];
    }

    /* 0x00522f94..0x0052302a keeps all three source components on the x87
     * stack, grouping each result as (Z*axisZ + Y*axisY) + X*axisX. */
    transformedLightPosition[0] = localLightPosition[2] * backEnd.orientation.axis[0][2] + localLightPosition[1] * backEnd.orientation.axis[0][1] + localLightPosition[0] * backEnd.orientation.axis[0][0];
    transformedLightPosition[1] = localLightPosition[2] * backEnd.orientation.axis[1][2] + localLightPosition[1] * backEnd.orientation.axis[1][1] + localLightPosition[0] * backEnd.orientation.axis[1][0];
    transformedLightPosition[2] = localLightPosition[2] * backEnd.orientation.axis[2][2] + localLightPosition[1] * backEnd.orientation.axis[2][1] + localLightPosition[0] * backEnd.orientation.axis[2][0];

    xyz = tess.xyz;
    for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, st += 3) {
        st[0] = transformedLightPosition[0] - xyz[0];
        st[1] = transformedLightPosition[1] - xyz[1];
        st[2] = transformedLightPosition[2] - xyz[2];
    }
}

/* Source: CoDUOMP.exe 0x00523070..0x005231c7.
 * Name: exact same-module Mac symbol RB_CalcCubeMapLightHalfAngleTexCoords.
 * Windows normalizes the vertex-to-eye and light-to-vertex vectors separately,
 * adds them, and deliberately does not normalize the resulting half vector. */
void RB_CalcCubeMapLightHalfAngleTexCoords(float *st)
{
    const renderer_light_t *light = backEnd.currentLight;
    vec3_t localLightPosition;
    vec3_t transformedLightPosition;
    int i;
    const float *xyz;

    /* Retail 0x00523093 lays the positional (w != 0) arm first; the
     * transform below has RB_CalcCubeMapLightVectorTexCoords' shape. */
    if (light->position[3] != 0.0f) {
        localLightPosition[0] = light->position[0] - backEnd.orientation.origin[0];
        localLightPosition[1] = light->position[1] - backEnd.orientation.origin[1];
        localLightPosition[2] = light->position[2] - backEnd.orientation.origin[2];
    } else {
        localLightPosition[0] = light->position[0];
        localLightPosition[1] = light->position[1];
        localLightPosition[2] = light->position[2];
    }

    transformedLightPosition[0] = localLightPosition[2] * backEnd.orientation.axis[0][2] + localLightPosition[1] * backEnd.orientation.axis[0][1] + localLightPosition[0] * backEnd.orientation.axis[0][0];
    transformedLightPosition[1] = localLightPosition[2] * backEnd.orientation.axis[1][2] + localLightPosition[1] * backEnd.orientation.axis[1][1] + localLightPosition[0] * backEnd.orientation.axis[1][0];
    transformedLightPosition[2] = localLightPosition[2] * backEnd.orientation.axis[2][2] + localLightPosition[1] * backEnd.orientation.axis[2][1] + localLightPosition[0] * backEnd.orientation.axis[2][0];

    xyz = tess.xyz;
    for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, st += 3) {
        vec3_t vertexToEye;
        vec3_t vertexToLight;

        vertexToEye[0] = backEnd.orientation.viewOrigin[0] - xyz[0];
        vertexToEye[1] = backEnd.orientation.viewOrigin[1] - xyz[1];
        vertexToEye[2] = backEnd.orientation.viewOrigin[2] - xyz[2];
        VectorNormalizeFast(vertexToEye);

        vertexToLight[0] = transformedLightPosition[0] - xyz[0];
        vertexToLight[1] = transformedLightPosition[1] - xyz[1];
        vertexToLight[2] = transformedLightPosition[2] - xyz[2];
        VectorNormalizeFast(vertexToLight);

        st[0] = vertexToLight[0] + vertexToEye[0];
        st[1] = vertexToLight[1] + vertexToEye[1];
        st[2] = vertexToLight[2] + vertexToEye[2];
    }
}

/* Source: CoDUOMP.exe 0x005231d0..0x00523260.
 * Name: exact same-module Mac symbol RB_CalcCubeMapSunHalfAngleTexCoords. */
void RB_CalcCubeMapSunHalfAngleTexCoords(float *st)
{
    int i;
    const float *xyz;
    vec3_t viewer;

    xyz = tess.xyz;
    for (i = 0; i < tess.vertexCount; i++, xyz += tess.vertexComponentCount, st += 3) {
        viewer[0] = backEnd.orientation.viewOrigin[0] - xyz[0];
        viewer[1] = backEnd.orientation.viewOrigin[1] - xyz[1];
        viewer[2] = backEnd.orientation.viewOrigin[2] - xyz[2];
        VectorNormalizeFast(viewer);
        st[0] = tr.sunDirection[0] + viewer[0];
        st[1] = tr.sunDirection[1] + viewer[1];
        st[2] = tr.sunDirection[2] + viewer[2];
    }
}

/* Source: CoDUOMP.exe 0x00523270..0x005232c8.
 * Name: exact same-module Mac symbol RB_CalcCubeMapTbnTexCoords. */
void RB_CalcCubeMapTbnTexCoords(float *st, int axis)
{
    int i;

    if (!tess.stageTangentsValid || !tess.stageBitangentsValid)
        RB_CalcTangentSpace();

    for (i = 0; i < tess.vertexCount; i++, st += 3) {
        st[0] = tess.stageTangents[i][axis];
        st[1] = tess.stageBitangents[i][axis];
        st[2] = tess.stageNormals[i][axis];
    }
}

/* Source: CoDUOMP.exe 0x005232d0..0x0052333a.
 * Name: exact same-module Mac symbol RB_CalcCubeMapDot3ReflectTexCoords. The
 * fourth coordinate uses the selected world-view-origin and packed XYZ lanes;
 * unlike the other generators, this machine loop has a fixed vec3 position
 * stride rather than tess.vertexComponentCount. */
void RB_CalcCubeMapDot3ReflectTexCoords(float *st, int axis)
{
    int i;

    if (!tess.stageTangentsValid || !tess.stageBitangentsValid)
        RB_CalcTangentSpace();

    for (i = 0; i < tess.vertexCount; i++, st += 4) {
        st[0] = tess.stageTangents[i][axis];
        st[1] = tess.stageBitangents[i][axis];
        st[2] = tess.stageNormals[i][axis];
        st[3] = backEnd.viewParms.orientation.origin[axis] - tess.xyz[i * 3 + axis];
    }
}

/* Source: CoDUOMP.exe 0x00523340..0x00523372.
 * Name: exact same-module Mac symbol RB_CalcSwapTexCoords. */
void RB_CalcSwapTexCoords(float *st)
{
    int32_t vertexIndex;
    float s;

    for (vertexIndex = 0; vertexIndex < tess.vertexCount;
         ++vertexIndex, st += 2) {
        s = st[0];
        st[0] = st[1];
        st[1] = 1.0f - s;
    }
}

/* Source: CoDUOMP.exe 0x00523380..0x00523422.
 * Name: exact same-module Mac symbol RB_CalcTurbulentTexCoords. The table
 * conversion uses the original _ftol2 truncation semantics. */
void RB_CalcTurbulentTexCoords(const waveForm_t *wf, float *st)
{
    int i;
    float now;
    const float *xyz;

    now = (wf->phase + tess.shaderTime * wf->frequency);

    xyz = tess.xyz;
    for (i = 0; i < tess.vertexCount; i++, st += 2, xyz += tess.vertexComponentCount) {
        float s = st[0];
        float t = st[1];

        st[0] = s + tr.sinTable[((int)(((xyz[0] + xyz[2]) * 1.0 / 128 * 0.125 + now) * FUNCTABLE_SIZE)) & (FUNCTABLE_MASK)] * wf->amplitude;
        st[1] = t + tr.sinTable[((int)((xyz[1] * 1.0 / 128 * 0.125 + now) * FUNCTABLE_SIZE)) & (FUNCTABLE_MASK)] * wf->amplitude;
    }
}

/* Source: CoDUOMP.exe 0x00523430..0x0052345f.
 * Name: exact same-module Mac symbol RB_CalcScaleTexCoords. */
void RB_CalcScaleTexCoords(const float scale[2], float *st)
{
    int32_t vertexIndex;

    for (vertexIndex = 0; vertexIndex < tess.vertexCount;
         ++vertexIndex, st += 2) {
        st[0] *= scale[0];
        st[1] *= scale[1];
    }
}

/* Source: CoDUOMP.exe 0x00523460..0x005234da.
 * Name: exact same-module Mac symbol RB_CalcScrollTexCoords. */
void RB_CalcScrollTexCoords(const float scrollSpeed[2], float *st)
{
    int i;
    float timeScale = tess.shaderTime;
    float adjustedScrollS, adjustedScrollT;

    adjustedScrollS = scrollSpeed[0] * timeScale;
    adjustedScrollT = scrollSpeed[1] * timeScale;

    /* clamp so coordinates don't continuously get larger, causing problems
     * with hardware limits */
    /* Retail 0x0052348a subtracts from the float local itself (FSUBR DWORD),
     * not from the promoted floor() argument. */
    adjustedScrollS = adjustedScrollS - (float)floor(adjustedScrollS);
    adjustedScrollT = adjustedScrollT - (float)floor(adjustedScrollT);

    for (i = 0; i < tess.vertexCount; i++, st += 2) {
        st[0] += adjustedScrollS;
        st[1] += adjustedScrollT;
    }
}

/* Source: CoDUOMP.exe 0x005234e0..0x00523526.
 * Name: exact same-module Mac symbol RB_CalcTransformTexCoords. */
void RB_CalcTransformTexCoords(const texModInfo_t *tmi, float *st)
{
    int i;

    for (i = 0; i < tess.vertexCount; i++, st += 2) {
        float s = st[0];
        float t = st[1];

        st[0] = s * tmi->matrix[0][0] + t * tmi->matrix[1][0] + tmi->translate[0];
        st[1] = s * tmi->matrix[0][1] + t * tmi->matrix[1][1] + tmi->translate[1];
    }
}

/* Source: CoDUOMP.exe 0x00523530..0x005235c9.
 * Name: exact same-module Mac symbol RB_CalcRotateTexCoords. */
void RB_CalcRotateTexCoords(float degsPerSecond, float *st)
{
    float timeScale = tess.shaderTime;
    float degs;
    int index;
    float sinValue, cosValue;
    texModInfo_t tmi;

    degs = -degsPerSecond * timeScale;
    index = degs * (FUNCTABLE_SIZE / 360.0f);

    sinValue = tr.sinTable[index & FUNCTABLE_MASK];
    cosValue = tr.sinTable[(index + FUNCTABLE_SIZE / 4) & FUNCTABLE_MASK];

    tmi.matrix[0][0] = cosValue;
    tmi.matrix[1][0] = -sinValue;
    tmi.translate[0] = 0.5f - 0.5f * cosValue + 0.5f * sinValue;

    tmi.matrix[0][1] = sinValue;
    tmi.matrix[1][1] = cosValue;
    tmi.translate[1] = 0.5f - 0.5f * sinValue - 0.5f * cosValue;

    RB_CalcTransformTexCoords(&tmi, st);
}

/* Source: CoDUOMP.exe 0x005235d0..0x0052362d.
 * Name: exact same-module Mac symbol RB_CalcCubeMapNegateTexCoords. */
void RB_CalcCubeMapNegateTexCoords(float *st)
{
    int i;

    /* Retail 0x005235d0 walks the coordinates as one down-counted float run,
     * which MSVC unrolls four floats at a time. */
    for (i = tess.vertexCount * 3; i > 0; i--, st++)
        *st = -*st;
}

/* Source: CoDUOMP.exe 0x00523630..0x005236d8.
 * The same-module Mac compiler inlines this Windows helper, so its descriptive
 * name is inferred from its proven role in RB_CalcTangentSpace. */
static void RB_CalcTriangleTangent(int index0, int index1, int index2, vec3_t tangent)
{
    float w0, w1, w2;
    int v0, v1, v2;

    w0 = tess.texCoords[R_TESS_BASE_TEXCOORD_SET][index1][1] - tess.texCoords[R_TESS_BASE_TEXCOORD_SET][index2][1];
    w1 = tess.texCoords[R_TESS_BASE_TEXCOORD_SET][index2][1] - tess.texCoords[R_TESS_BASE_TEXCOORD_SET][index0][1];
    w2 = tess.texCoords[R_TESS_BASE_TEXCOORD_SET][index0][1] - tess.texCoords[R_TESS_BASE_TEXCOORD_SET][index1][1];

    /* Retail 0x00523670 indexes tess.xyz directly (scaled-index operands)
     * and sums w0, w1, w2 in source order. */
    v0 = index0 * tess.vertexComponentCount;
    v1 = index1 * tess.vertexComponentCount;
    v2 = index2 * tess.vertexComponentCount;
    tangent[0] = w0 * tess.xyz[v0 + 0] + w1 * tess.xyz[v1 + 0] + w2 * tess.xyz[v2 + 0];
    tangent[1] = w0 * tess.xyz[v0 + 1] + w1 * tess.xyz[v1 + 1] + w2 * tess.xyz[v2 + 1];
    tangent[2] = w0 * tess.xyz[v0 + 2] + w1 * tess.xyz[v1 + 2] + w2 * tess.xyz[v2 + 2];
    VectorNormalizeFast(tangent);
}

/* Source: CoDUOMP.exe 0x005236e0..0x005238e7.
 * Name: exact same-module Mac symbol RB_CalcTangentSpace. Windows accumulates
 * one fast-normalized tangent per indexed triangle, normalizes shared tangent
 * sums precisely, then derives and precisely normalizes normal-cross-tangent
 * bitangents. */
void RB_CalcTangentSpace(void)
{
    int triangleCounts[R_MAX_TESS_VERTICES];
    vec3_t tangent;
    int i;

    memset(tess.stageTangents, 0, tess.vertexCount * sizeof(tess.stageTangents[0]));
    memset(tess.stageBitangents, 0, tess.vertexCount * sizeof(tess.stageBitangents[0]));
    memset(triangleCounts, 0, tess.vertexCount * sizeof(triangleCounts[0]));

    for (i = 0; i < tess.indexCount; i += 3) {
        int a, b, c;

        a = tess.indexes[i];
        b = tess.indexes[i + 1];
        c = tess.indexes[i + 2];
        RB_CalcTriangleTangent(a, b, c, tangent);
        triangleCounts[a]++;
        triangleCounts[b]++;
        triangleCounts[c]++;
        tess.stageTangents[a][0] += tangent[0];
        tess.stageTangents[a][1] += tangent[1];
        tess.stageTangents[a][2] += tangent[2];
        tess.stageTangents[b][0] += tangent[0];
        tess.stageTangents[b][1] += tangent[1];
        tess.stageTangents[b][2] += tangent[2];
        tess.stageTangents[c][0] += tangent[0];
        tess.stageTangents[c][1] += tangent[1];
        tess.stageTangents[c][2] += tangent[2];
    }

    for (i = 0; i < tess.vertexCount; i++) {
        if (triangleCounts[i] > 1)
            VectorNormalize(tess.stageTangents[i]);
        CrossProduct(tess.stageNormals[i], tess.stageTangents[i], tess.stageBitangents[i]);
        VectorNormalize(tess.stageBitangents[i]);
    }

    tess.stageTangentsValid = qtrue;
    tess.stageBitangentsValid = qtrue;
}

/* Source: CoDUOMP.exe 0x005238f0..0x0052398c.
 * Name: exact same-module Mac symbol RB_CalcCubeMapBumpmapFrameTexCoords. */
void RB_CalcCubeMapBumpmapFrameTexCoords(float *st)
{
    int i;

    if (!tess.stageTangentsValid || !tess.stageBitangentsValid)
        RB_CalcTangentSpace();

    for (i = 0; i < tess.vertexCount; i++, st += 3) {
        float s0 = st[0];
        float s1 = st[1];
        float s2 = st[2];

        /* Retail 0x00523983: with explicit float stores the loop bound is
         * compared in memory (`cmp ecx,[tess.vertexCount]`). */
        st[0] = (float)(s2 * tess.stageTangents[i][2] + s0 * tess.stageTangents[i][0] + s1 * tess.stageTangents[i][1]);
        st[1] = (float)(s2 * tess.stageBitangents[i][2] + s1 * tess.stageBitangents[i][1] + s0 * tess.stageBitangents[i][0]);
        st[2] = (float)(s1 * tess.stageNormals[i][1] + s2 * tess.stageNormals[i][2] + s0 * tess.stageNormals[i][0]);
    }
}
int32_t RB_X87RoundFloatToInt(float value)
{
    /* Every retail copy, inlined or not, converts through this one static
     * slot (0x0389f6d8). */
    static int32_t result;

    __asm {
        fld value
        fistp result
        mov eax, result
    }
}

/* Source: CoDUOMP.exe 0x005239a0..0x00523b1d.
 * Name: exact same-module Mac symbol RB_CalcSpecularAlpha. The fixed light
 * direction is reflected around each staged normal, then dotted with the
 * view direction normalized by the original 0x5f3759df estimate and one
 * Newton step. The positive result is raised to the fourth power. */
void RB_CalcSpecularAlpha(unsigned char *alphas)
{
    int i;
    const float *v;
    const float *normal;
    vec3_t viewer, reflected;
    float l, d;
    int b;
    vec3_t lightDir;
    int numVertexes;

    v = tess.xyz;
    normal = (const float *)tess.stageNormals;

    alphas += 3;

    numVertexes = tess.vertexCount;
    for (i = 0; i < numVertexes; i++, v += tess.vertexComponentCount, normal += 3, alphas += 4) {
        float ilength;

        lightDir[0] = rbSpecularLightOrigin[0] - v[0];
        lightDir[1] = rbSpecularLightOrigin[1] - v[1];
        lightDir[2] = rbSpecularLightOrigin[2] - v[2];
        VectorNormalizeFast(lightDir);

        /* calculate the specular color */
        d = normal[0] * lightDir[0] + normal[1] * lightDir[1] + normal[2] * lightDir[2];

        /* we don't optimize for the d < 0 case since this tends to cause
         * visual artifacts such as faceted "snapping" */
        reflected[0] = normal[0] * 2 * d - lightDir[0];
        reflected[1] = normal[1] * 2 * d - lightDir[1];
        reflected[2] = normal[2] * 2 * d - lightDir[2];

        viewer[0] = backEnd.orientation.viewOrigin[0] - v[0];
        viewer[1] = backEnd.orientation.viewOrigin[1] - v[1];
        viewer[2] = backEnd.orientation.viewOrigin[2] - v[2];
        ilength = Q_rsqrt(viewer[0] * viewer[0] + viewer[1] * viewer[1] + viewer[2] * viewer[2]);
        l = reflected[0] * viewer[0] + reflected[1] * viewer[1] + reflected[2] * viewer[2];
        l *= ilength;

        if (l < 0) {
            b = 0;
        } else {
            l = l * l;
            l = l * l;
            b = l * 255;
            if (b > 255) {
                b = 255;
            }
        }

        *alphas = b;
    }
}

/* Source: CoDUOMP.exe 0x00523b20..0x00523c75.
 * Name: exact same-module Mac symbol RB_CalcDiffuseColor. Nonpositive light
 * incidence uses the entity's prepacked ambient color; positive incidence
 * adds the scaled directed-light components and clamps only the upper byte
 * bound, exactly as the Windows loop does. */
void RB_CalcDiffuseColor(unsigned char *colors)
{
    int i, j;
    const float *normal;
    float incoming;
    trRefEntity_t *ent;
    int ambientLightInt;
    vec3_t ambientLight;
    vec3_t lightDir;
    vec3_t directedLight;
    int numVertexes;

    ent = backEnd.currentEntity;
    ambientLightInt = ent->ambientLightInt;
    ambientLight[0] = ent->ambientLight[0];
    ambientLight[1] = ent->ambientLight[1];
    ambientLight[2] = ent->ambientLight[2];
    directedLight[0] = ent->directedLight[0];
    directedLight[1] = ent->directedLight[1];
    directedLight[2] = ent->directedLight[2];
    lightDir[0] = ent->lightDir[0];
    lightDir[1] = ent->lightDir[1];
    lightDir[2] = ent->lightDir[2];

    normal = (const float *)tess.stageNormals;

    numVertexes = tess.vertexCount;
    for (i = 0; i < numVertexes; i++, normal += 3) {
        incoming = lightDir[0] * normal[0] + lightDir[1] * normal[1] + lightDir[2] * normal[2];
        if (incoming <= 0) {
            *(int *)&colors[i * 4] = ambientLightInt;
            continue;
        }
        j = RB_X87RoundFloatToInt(ambientLight[0] + incoming * directedLight[0]);
        if (j > 255) {
            j = 255;
        }
        colors[i * 4 + 0] = j;

        j = RB_X87RoundFloatToInt(ambientLight[1] + incoming * directedLight[1]);
        if (j > 255) {
            j = 255;
        }
        colors[i * 4 + 1] = j;

        j = RB_X87RoundFloatToInt(ambientLight[2] + incoming * directedLight[2]);
        if (j > 255) {
            j = 255;
        }
        colors[i * 4 + 2] = j;

        colors[i * 4 + 3] = 255;
    }
}
#endif
