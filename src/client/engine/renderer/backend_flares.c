#ifndef BACKEND_FLARES_C_DECLS
#define BACKEND_FLARES_C_DECLS
#include "reference_static_assert.h"
#include "backend.h"
#include "gl_api.h"
#include "gl_state.h"
#include "renderer_cvars.h"

#include "../math/vector_math.h"
#include "../platform/crt_boundary.h"

#include <math.h>
#include <string.h>

/* Quake 3 q_shared.h vector macros (RB_AddFlare). */
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])

enum {
    R_MAX_FLARES = 128
};

/* Persistent flare state shared by RB_AddFlare, RB_TestFlare, and
 * RB_RenderFlare. The adjacent Windows bodies prove every i386 offset: the
 * view identity prevents a portal view from reusing a main-view flare, while
 * fadeTime/drawIntensity preserve visibility transitions across frames. */
typedef struct renderer_flare_s {
    struct renderer_flare_s *next;          /* original +0x00 */
    int32_t addedFrame;                      /* original +0x04 */
    qboolean portalView;                     /* original +0x08 */
    int32_t frameSceneNum;                   /* original +0x0c */
    int32_t fadeInMsec;                      /* original +0x10 */
    int32_t fadeOutMsec;                     /* original +0x14 */
    shader_t *shader;                        /* original +0x18 */
    qboolean active;                         /* original +0x1c */
    int32_t fadeTime;                        /* original +0x20 */
    float drawIntensity;                     /* original +0x24 */
    int32_t windowX;                         /* original +0x28 */
    int32_t windowY;                         /* original +0x2c */
    float eyeZ;                              /* original +0x30 */
    vec3_t color;                            /* original +0x34 */
    float size;                              /* original +0x40 */
    int32_t screenRadius;                    /* original +0x44 */
    int32_t id;                              /* original +0x48 */
} renderer_flare_t;

/* Exact 0x005b9cf4 float: flare sizes are authored for a 640-wide view. */
#define R_FLARE_VIEWPORT_SCALE 0.0015625000232830644f
/* RB_RenderFlare begins its surface with fog number 3 (retail 0x004ef736). */
#define R_FLARE_FOG_NUM 3


REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, __alignof(renderer_flare_t) == 0x4,
               "renderer_flare_t original alignment");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, next) == 0x00,
               "renderer_flare_t next offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->next) == 0x04,
               "renderer_flare_t next extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, addedFrame) == 0x04,
               "renderer_flare_t addedFrame offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->addedFrame) == 0x04,
               "renderer_flare_t addedFrame extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, portalView) == 0x08,
               "renderer_flare_t portalView offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->portalView) == 0x04,
               "renderer_flare_t portalView extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, frameSceneNum) == 0x0c,
               "renderer_flare_t frameSceneNum offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->frameSceneNum) == 0x04,
               "renderer_flare_t frameSceneNum extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, fadeInMsec) == 0x10,
               "renderer_flare_t fadeInMsec offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->fadeInMsec) == 0x04,
               "renderer_flare_t fadeInMsec extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, fadeOutMsec) == 0x14,
               "renderer_flare_t fadeOutMsec offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->fadeOutMsec) == 0x04,
               "renderer_flare_t fadeOutMsec extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, shader) == 0x18,
               "renderer_flare_t shader offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->shader) == 0x04,
               "renderer_flare_t shader extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, active) == 0x1c,
               "renderer_flare_t active offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->active) == 0x04,
               "renderer_flare_t active extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, fadeTime) == 0x20,
               "renderer_flare_t fadeTime offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->fadeTime) == 0x04,
               "renderer_flare_t fadeTime extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, drawIntensity) == 0x24,
               "renderer_flare_t drawIntensity offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->drawIntensity) == 0x04,
               "renderer_flare_t drawIntensity extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, windowX) == 0x28,
               "renderer_flare_t windowX offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->windowX) == 0x04,
               "renderer_flare_t windowX extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, windowY) == 0x2c,
               "renderer_flare_t windowY offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->windowY) == 0x04,
               "renderer_flare_t windowY extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, eyeZ) == 0x30,
               "renderer_flare_t eyeZ offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->eyeZ) == 0x04,
               "renderer_flare_t eyeZ extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, color) == 0x34,
               "renderer_flare_t color offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->color) == 0x0c,
               "renderer_flare_t color extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, size) == 0x40,
               "renderer_flare_t size offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->size) == 0x04,
               "renderer_flare_t size extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, screenRadius) == 0x44,
               "renderer_flare_t screenRadius offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->screenRadius) == 0x04,
               "renderer_flare_t screenRadius extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, offsetof(renderer_flare_t, id) == 0x48,
               "renderer_flare_t id offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(((renderer_flare_t *)0)->id) == 0x04,
               "renderer_flare_t id extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_flares, __LINE__, sizeof(renderer_flare_t) == 0x4c,
               "renderer_flare_t original size");
#endif /* BACKEND_FLARES_C_DECLS */

#if !defined(BACKEND_FLARES_C_PIECE) || BACKEND_FLARES_C_PIECE == 1
/* Quake 3 tr_flares.c's globals: the tr_flares common group orders them by name key, r_activeFlares 0x0398270c,
 * r_flareStructs 0x03982720, r_inactiveFlares 0x03984d20 (directly after the pool, so RE_ClearFlares's loop end
 * is the free-list head's address). */
renderer_flare_t r_flareStructs[R_MAX_FLARES];
renderer_flare_t *r_activeFlares, *r_inactiveFlares;
/* Explicit zero: retail region 2 0x0389feb8, tr_flares' place between tr_font's registeredFontCount/
 * asianFontLoaded and win_glimp's s_classRegistered. */
static float rendererSunFlareVisibility = 0;

/* Source: CoDUOMP.exe 0x004eed90..0x004eedd9.
 * Name: exact same-module Mac symbol RE_ClearFlares. MSVC inlines R_ClearSun
 * and the zero fill, then links the 128 pool records from the highest address
 * back toward the first record. */
void RE_ClearFlares(void)
{
    renderer_flare_t *previous;
    int32_t flareIndex;

    memset(r_flareStructs, 0, sizeof(r_flareStructs));
    r_activeFlares = NULL;
    rendererSunFlareVisibility = 0.0f;
    R_ClearSun();

    previous = NULL;
    for (flareIndex = 0;
         flareIndex < R_MAX_FLARES;
         ++flareIndex) {
        r_flareStructs[flareIndex].next = previous;
        previous = &r_flareStructs[flareIndex];
    }
    r_inactiveFlares = previous;
}

/* Source: CoDUOMP.exe 0x004eede0..0x004ef108.
 * Name and source signature: exact same-module Mac symbol RB_AddFlare. A
 * persistent flare is keyed by source id, portal-view identity, and scene
 * number. New records are clipped before allocation; existing records remain
 * linked while their visibility fades. The depthOffset path uses the exact
 * -12.0f displacement constant at 0x005b9da0. */
void RB_AddFlare(const renderer_flare_source_t *source,
                 const vec3_t direction)
{
    vec4_t eye;
    vec4_t sourcePosition;
    vec4_t clip;
    vec4_t normalized;
    vec4_t window;
    renderer_flare_t *flare;

    ++backEnd.pc.flareAddCount;

    for (flare = r_activeFlares;
         flare != NULL;
         flare = flare->next) {
        if (flare->id == source->id &&
            flare->frameSceneNum == backEnd.viewParms.frameSceneNum &&
            flare->portalView == backEnd.viewParms.isPortal) {
            break;
        }
    }

    /* Retail 0x004eee25 copies the source position after the search and
     * reads the offset terms from that copy. */
    sourcePosition[0] = source->origin[0];
    sourcePosition[1] = source->origin[1];
    sourcePosition[2] = source->origin[2];
    sourcePosition[3] = source->depthOffset;

    if (sourcePosition[3] != 0.0f) {
        vec3_t offsetDirection;
        float displacement;

        /* Quake 3 macro forms: the offset is
         * VectorMA(position, -depth, viewOrigin) as Mac 0x61fa0+0xac..0xd8
         * (one fneg, fmadds origin * -depth + position); the negated depth
         * is an expression, not a named local, so the third lane's product
         * consumes it (`fmul [origin+8]`, 0x004eee7e). */
        VectorMA(sourcePosition, -sourcePosition[3], backEnd.viewParms.orientation.origin, offsetDirection);
        VectorNormalizeFast(offsetDirection);

        displacement = sourcePosition[3] * -12.0f;
        VectorMA(sourcePosition, displacement, offsetDirection, sourcePosition);
    }

    R_TransformHomogenousModelToClip(
        sourcePosition, backEnd.orientation.modelMatrix,
        backEnd.viewParms.projectionMatrix, eye, clip);

    if (flare == NULL && source->screenRadius == 0) {
        int32_t component;

        for (component = 0; component < 3; ++component) {
            if (clip[component] >= clip[3] ||
                clip[component] <= -clip[3]) {
                return;
            }
        }
    }

    R_TransformClipToWindow(clip, &backEnd.viewParms,
                            normalized, window);

    if (flare == NULL) {
        /* Retail 0x004eef3d tests the free list before the screen bounds;
         * the converted radius is a stored temporary reused by all four
         * tests (0x004eef4b..0x004eef56). */
        flare = r_inactiveFlares;
        if (flare == NULL)
            return;

        if (window[0] + source->screenRadius < 0.0f ||
            window[0] - source->screenRadius >= backEnd.viewParms.viewportWidth ||
            window[1] + source->screenRadius < 0.0f ||
            window[1] - source->screenRadius >= backEnd.viewParms.viewportHeight) {
            return;
        }

        r_inactiveFlares = flare->next;
        flare->next = r_activeFlares;
        r_activeFlares = flare;
        flare->frameSceneNum = backEnd.viewParms.frameSceneNum;
        flare->portalView = backEnd.viewParms.isPortal;
        flare->addedFrame = -1;
        flare->id = source->id;
        flare->drawIntensity = 0.0f;
        flare->fadeTime = backEnd.refdef.time - 10;
    }

    flare->shader = source->shader;
    flare->active = source->active;
    flare->fadeInMsec = source->fadeInMsec;
    flare->fadeOutMsec = source->fadeOutMsec;
    flare->addedFrame = backEnd.viewParms.frameCount;
    flare->color[0] = source->color[0];
    flare->color[1] = source->color[1];
    flare->color[2] = source->color[2];
    /* 0x004ef035..0x004ef040 copies the fourth source-color lane into
     * flare->size, then the following source-size store overwrites it. */
    flare->size = source->color[3];
    flare->size = source->size;
    flare->screenRadius = source->screenRadius;

    if (direction != NULL) {
        vec3_t viewDirection;
        float facing;

        VectorSubtract(backEnd.viewParms.orientation.origin, source->origin, viewDirection);
        VectorNormalizeFast(viewDirection);

        facing = DotProduct(viewDirection, direction);
        VectorScale(flare->color, facing, flare->color);
    }

    /* Retail 0x004ef0ab/0x004ef0bd convert with plain _ftol2 calls. */
    flare->windowX = (int)window[0] + backEnd.viewParms.viewportX;
    flare->windowY = (int)window[1] + backEnd.viewParms.viewportY;
    if (source->depthOffset != 0.0f)
        flare->eyeZ = (clip[2] / clip[3] + 1.0f) * 0.5f;
    else
        flare->eyeZ = 1.0f;
}

/* Source: CoDUOMP.exe 0x004ef110..0x004ef22f.
 * Name: exact same-module Mac symbol RB_AddDlightFlares. World dynamic lights
 * use persistent ids beginning at 1024 and the built-in flare shader. Their
 * homogeneous position W becomes the source depth offset. */
void RB_AddDlightFlares(void)
{
    enum {
        R_DLIGHT_FLARE_FIRST_ID = 1024
    };
    renderer_flare_source_t source;
    const renderer_light_t *light;
    int32_t lightIndex;

    if (r_flares->integer < 2)
        return;

    /* Retail 0x004ef126 sets only the fields the loop does not refill. */
    source.id = R_DLIGHT_FLARE_FIRST_ID;
    source.shader = tr.flareShader;
    source.color[3] = 1.0f;
    source.size = r_flareSize->value;
    source.screenRadius = 0;
    source.fadeInMsec = FastRound(r_flareFadeIn->value * 1000.0f);
    source.fadeOutMsec = FastRound(r_flareFadeOut->value * 1000.0f);
    source.active = qtrue;

    light = backEnd.refdef.dlights;
    for (lightIndex = 0; lightIndex < backEnd.refdef.num_dlights; lightIndex++, light++) {
        source.origin[0] = light->position[0];
        source.origin[1] = light->position[1];
        source.origin[2] = light->position[2];
        source.depthOffset = light->position[3];
        source.color[0] = light->color[0];
        source.color[1] = light->color[1];
        source.color[2] = light->color[2];
        RB_AddFlare(&source, NULL);
        /* Retail 0x004ef20e advances the id before the loop step. */
        source.id++;
    }
}

/* Source: CoDUOMP.exe 0x004ef230..0x004ef36c.
 * Name: exact same-module Mac symbol RB_AddCoronaFlares. Corona mode is
 * enabled by r_flares values 1 and 3; the stored selector bit chooses the
 * built-in spotlight material for that source. */
void RB_AddCoronaFlares(void)
{
    enum {
        R_FLARES_CORONAS_ONLY = 1,
        R_FLARES_DLIGHTS_AND_CORONAS = 3
    };
    renderer_flare_source_t source;
    const renderer_corona_t *corona;
    int32_t coronaIndex;

    if ((r_flares->integer != R_FLARES_CORONAS_ONLY &&
         r_flares->integer != R_FLARES_DLIGHTS_AND_CORONAS) ||
        tr.world == NULL) {
        return;
    }

    /* Retail 0x004ef278 sets only the fields the loop does not refill. */
    source.depthOffset = 1.0f;
    source.color[3] = 1.0f;
    source.screenRadius = 0;
    source.fadeInMsec = FastRound(r_flareFadeIn->value * 1000.0f);
    source.fadeOutMsec = FastRound(r_flareFadeOut->value * 1000.0f);
    source.active = qtrue;

    corona = backEnd.refdef.coronas;
    for (coronaIndex = 0; coronaIndex < backEnd.refdef.coronaCount; coronaIndex++, corona++) {
        source.id = corona->id;
        if (corona->flags & R_CORONA_FLAG_SPOT_LIGHT_SHADER)
            source.shader = tr.spotLightShader;
        else
            source.shader = tr.flareShader;
        source.origin[0] = corona->origin[0];
        source.origin[1] = corona->origin[1];
        source.origin[2] = corona->origin[2];
        source.color[0] = corona->color[0];
        source.color[1] = corona->color[1];
        source.color[2] = corona->color[2];
        source.size = r_flareSize->value * corona->scale;
        RB_AddFlare(&source, NULL);
    }
}
#endif

#if !defined(BACKEND_FLARES_C_PIECE) || BACKEND_FLARES_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004ef430..0x004ef655.
 * Name: exact same-module Mac symbol RB_TestFlare. The 65-pixel cap bounds
 * the fixed depth-sample square. Pixels are visible when the flare depth is
 * no farther than the stored depth; the denominator remains the unclipped
 * square area so off-screen samples contribute zero visibility. */
static void RB_TestFlare(renderer_flare_t *flare)
{
    enum {
        R_FLARE_DEPTH_SAMPLE_LIMIT = 65
    };

    float depthSamples[R_FLARE_DEPTH_SAMPLE_LIMIT *
                       R_FLARE_DEPTH_SAMPLE_LIMIT];
    float targetVisibility =
        (flare->active & 1) != 0 ? 1.0f : 0.0f;

    ++backEnd.pc.flareTestCount;

    if (flare->windowX + flare->screenRadius < 0 ||
        flare->windowX - flare->screenRadius >=
            backEnd.viewParms.viewportWidth ||
        flare->windowY + flare->screenRadius < 0 ||
        flare->windowY - flare->screenRadius >=
            backEnd.viewParms.viewportHeight) {
        targetVisibility = (flare->active & 1) != 0 ? 1.0f : 0.0f;
    } else {
        int32_t sampleSide;
        int32_t visiblePixelCount;
        int32_t sampleArea;
        int32_t sampleHalfSide;
        int32_t sampleX;
        int32_t sampleY;
        int32_t sampleWidth;
        int32_t sampleHeight;

        /* Retail 0x004ef48e clears the finish flag before sizing. */
        glState.finishCalled = qfalse;
        sampleSide = flare->screenRadius * 2 + 1;
        if (sampleSide > R_FLARE_DEPTH_SAMPLE_LIMIT)
            sampleSide = R_FLARE_DEPTH_SAMPLE_LIMIT;
        else if (sampleSide < 1)
            sampleSide = 1;

        sampleHalfSide = sampleSide / 2;
        sampleX = flare->windowX - sampleHalfSide;
        sampleY = flare->windowY - sampleHalfSide;
        sampleWidth = sampleSide;
        sampleHeight = sampleSide;
        /* Retail 0x004ef4c7 squares the side after both origins. */
        sampleArea = sampleSide * sampleSide;

        if (sampleX < 0) {
            sampleWidth += sampleX;
            sampleX = 0;
        } else if (sampleWidth >
                   backEnd.viewParms.viewportWidth - sampleX) {
            sampleWidth = backEnd.viewParms.viewportWidth - sampleX;
        }

        if (sampleY < 0) {
            sampleHeight += sampleY;
            sampleY = 0;
        } else if (sampleHeight >
                   backEnd.viewParms.viewportHeight - sampleY) {
            sampleHeight = backEnd.viewParms.viewportHeight - sampleY;
        }

        /* Retail 0x004ef501 clears the count after the clamps and forms the
         * sample count after qglReadPixels (0x004ef530). */
        visiblePixelCount = 0;
        if (sampleWidth > 0 && sampleHeight > 0) {
            int32_t sampleIndex;

            qglReadPixels(sampleX, sampleY, sampleWidth, sampleHeight,
                          GL_DEPTH_COMPONENT, GL_FLOAT, depthSamples);
            for (sampleIndex = 0;
                 sampleIndex < sampleHeight * sampleWidth;
                 ++sampleIndex) {
                visiblePixelCount += flare->eyeZ <= depthSamples[sampleIndex];
            }
        }

        targetVisibility = (float)visiblePixelCount / sampleArea;
    }

    if (flare->id == -1)
        rendererSunFlareVisibility = targetVisibility;

    flare->drawIntensity = R_UpdateOverTime(
        flare->drawIntensity, targetVisibility,
        flare->fadeInMsec, flare->fadeOutMsec,
        backEnd.refdef.time - flare->fadeTime);
    flare->fadeTime = backEnd.refdef.time;
}

/* Source: CoDUOMP.exe 0x004ef660..0x004ef90e.
 * Name: exact same-module Mac symbol RB_RenderFlare. The flare is emitted as
 * one independently flushed, screen-space tessellation quad at r_znear. */
static void RB_RenderFlare(renderer_flare_t *flare)
{
    float size;
    vec3_t color;
    uint8_t c[4];
    float *xyz;
    float *st;
    uint32_t *vertexColor;
    uint32_t packed;

    backEnd.pc.flareRenderCount++;

    color[0] = flare->color[0] * tr.identityLight;
    color[1] = flare->color[1] * tr.identityLight;
    color[2] = flare->color[2] * tr.identityLight;
    c[0] = color[0] * 255;
    c[1] = color[1] * 255;
    c[2] = color[2] * 255;
    c[3] = flare->drawIntensity * 255;

    size = (float)(flare->size * R_FLARE_VIEWPORT_SCALE) * backEnd.viewParms.viewportWidth;

    backEnd.currentEntity = &tr.worldEntity;
    RB_SelectStorage(tr.defaultStorageMode);
    RB_BeginSurface(flare->shader, R_FLARE_FOG_NUM);

    /* Retail 0x004ef740 writes the quad through running pointers; positions
     * advance three floats per vertex. */
    xyz = &tess.xyz[tess.vertexCount * tess.vertexComponentCount];
    st = tess.texCoords[R_TESS_BASE_TEXCOORD_SET][tess.vertexCount];
    vertexColor = &tess.vertexColors[tess.vertexCount];
    packed = *(uint32_t *)c;

    *xyz++ = flare->windowX - size;
    *xyz++ = flare->windowY - size;
    *xyz++ = r_znear->value;
    *st++ = 0;
    *st++ = 0;
    *vertexColor++ = packed;

    *xyz++ = flare->windowX - size;
    *xyz++ = flare->windowY + size;
    *xyz++ = r_znear->value;
    *st++ = 0;
    *st++ = 1;
    *vertexColor++ = packed;

    *xyz++ = flare->windowX + size;
    *xyz++ = flare->windowY + size;
    *xyz++ = r_znear->value;
    *st++ = 1;
    *st++ = 1;
    *vertexColor++ = packed;

    *xyz++ = flare->windowX + size;
    *xyz++ = flare->windowY - size;
    *xyz = r_znear->value;
    *st++ = 1;
    *st = 0;
    *vertexColor = packed;

    tess.indexes[tess.indexCount++] = tess.vertexCount;
    tess.indexes[tess.indexCount++] = tess.vertexCount + 1;
    tess.indexes[tess.indexCount++] = tess.vertexCount + 2;
    tess.indexes[tess.indexCount++] = tess.vertexCount;
    tess.indexes[tess.indexCount++] = tess.vertexCount + 2;
    tess.indexes[tess.indexCount++] = tess.vertexCount + 3;
    tess.vertexCount += 4;

    RB_EndSurface();
}


/* Source: CoDUOMP.exe 0x004ef920..0x004efcb8.
 * Name: exact same-module Mac symbol RB_RenderFlares. This owns stale-flare
 * reclamation, visibility tests, sun blindness/glare, the full-screen overlay,
 * and the final per-view flare draw pass. */
void RB_RenderFlares(void)
{
    renderer_flare_t *f;
    renderer_flare_t **prev;
    qboolean draw;
    float blindFraction;
    float glareFraction;

    if (r_flares->integer == 0)
        return;

    RB_AddDlightFlares();
    RB_AddCoronaFlares();
    rendererSunFlareVisibility = 0.0f;
    draw = qfalse;

    prev = &r_activeFlares;
    while ((f = *prev) != NULL) {
        /* throw out any flares that weren't added last frame */
        if (f->addedFrame < backEnd.viewParms.frameCount) {
            if (f->drawIntensity <= 0.0f) {
                *prev = f->next;
                f->next = r_inactiveFlares;
                r_inactiveFlares = f;
                continue;
            }
            f->active = qfalse;
            f->eyeZ = 2.0f;
        }

        /* don't draw any here that aren't from this scene / portal */
        if (f->frameSceneNum == backEnd.viewParms.frameSceneNum &&
            f->portalView == backEnd.viewParms.isPortal) {
            RB_TestFlare(f);
            if (f->drawIntensity) {
                draw = qtrue;
            } else {
                /* this flare has completely faded out, so remove it from the chain */
                *prev = f->next;
                f->next = r_inactiveFlares;
                r_inactiveFlares = f;
                continue;
            }
        }

        prev = &f->next;
    }

    RB_CalcSunBlind(rendererSunFlareVisibility,
                    &blindFraction, &glareFraction);
    if (draw == qfalse &&
        blindFraction <= 0.0f &&
        glareFraction <= 0.0f) {
        return;
    }

    if (backEnd.viewParms.isPortal != qfalse)
        qglDisable(GL_CLIP_PLANE0);

    qglPushMatrix();
    qglLoadIdentity();
    qglMatrixMode(GL_PROJECTION);
    qglPushMatrix();
    qglLoadIdentity();
    qglOrtho((double)backEnd.viewParms.viewportX,
             (double)(backEnd.viewParms.viewportX +
                      backEnd.viewParms.viewportWidth),
             (double)backEnd.viewParms.viewportY,
             (double)(backEnd.viewParms.viewportY +
                      backEnd.viewParms.viewportHeight),
             -99999.0, 99999.0);

    if (blindFraction != 0.0f || glareFraction != 0.0f) {
        RB_BeginImmediateMode();
        GL_Bind(tr.whiteImage);
        GL_State(GLS_DEPTHTEST_DISABLE |
                 GLS_SRCBLEND_ONE |
                 GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA);
        GL_TexEnv(GL_MODULATE);
        RB_glColor4f(glareFraction, glareFraction, glareFraction,
                     blindFraction);
        RB_glBegin(GL_QUADS);
        RB_glVertex3f((float)backEnd.viewParms.viewportX,
                      (float)backEnd.viewParms.viewportY, 0.0f);
        RB_glVertex3f(
            (float)backEnd.viewParms.viewportX,
            (float)(backEnd.viewParms.viewportY +
                    backEnd.viewParms.viewportHeight),
            0.0f);
        RB_glVertex3f(
            (float)(backEnd.viewParms.viewportX +
                    backEnd.viewParms.viewportWidth),
            (float)(backEnd.viewParms.viewportY +
                    backEnd.viewParms.viewportHeight),
            0.0f);
        RB_glVertex3f(
            (float)(backEnd.viewParms.viewportX +
                    backEnd.viewParms.viewportWidth),
            (float)backEnd.viewParms.viewportY, 0.0f);
        RB_glEnd();
        RB_EndImmediateMode();
    }

    if (draw != qfalse) {
        renderer_flare_t *flare;

        for (flare = r_activeFlares;
             flare != NULL;
             flare = flare->next) {
            if (flare->frameSceneNum ==
                    backEnd.viewParms.frameSceneNum &&
                flare->portalView == backEnd.viewParms.isPortal &&
                flare->drawIntensity != 0.0f) {
                RB_RenderFlare(flare);
            }
        }
    }

    qglPopMatrix();
    qglMatrixMode(GL_MODELVIEW);
    qglPopMatrix();
}
#endif
