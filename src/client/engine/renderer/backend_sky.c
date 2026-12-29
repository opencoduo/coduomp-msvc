#ifndef BACKEND_SKY_C_DECLS
#define BACKEND_SKY_C_DECLS
#include "reference_static_assert.h"
#include "reference_client_crt.h"
#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"
#include "renderer_cvars.h"
#include "../math/vector_math.h"
#include "math/vector_macros.h"
#include "../platform/crt_boundary.h"

#include <math.h>
#include <string.h>

enum renderer_sky_box_set_e {
    R_SKY_BOX_OUTER = 0,
    R_SKY_BOX_INNER = 1
};

enum {
    R_SUN_SURFACE_VERTEX_COMPONENTS = 4,
    R_SKY_SURFACE_VERTEX_COMPONENTS = 3,
    R_SUN_FLARE_ID = -1,
    R_SKY_GRID_SIDE = 9,
    R_SKY_GRID_CENTER = 4,
    R_SKY_TRIANGLE_VERTEX_COUNT = 3,
    R_SKY_INITIAL_CLIP_STAGE = 0,
    R_SKY_CLIP_PLANE_COUNT = 6,
    R_SKY_MAX_CLIP_VERTICES = 64,
    R_SKY_MAX_INPUT_CLIP_VERTICES = R_SKY_MAX_CLIP_VERTICES - 2,
    R_SKY_SUBDIVISION_COUNT = R_SKY_GRID_SIDE - 1,
    R_SUN_CVAR_COUNT = 20,
    R_SUN_CVAR_GROUP_PREFIX_LENGTH = 8,
    R_SUN_FILE_BUFFER_SIZE = 65536,
    R_SUN_INITIAL_UPDATE_MSEC = 10,
    R_SUN_SPRITE_SHADER_LIGHTMAP_MODE = -3,
    R_SUN_SPRITE_SHADER_USAGE = 4,
    R_SKY_VERTEX_COUNT =
        R_SKYBOX_FACE_COUNT * R_SKY_GRID_SIDE * R_SKY_GRID_SIDE,
    R_SKY_MAX_INDEX_COUNT =
        (R_SKY_GRID_SIDE - 1) * (R_SKY_GRID_SIDE - 1) * 4
};

/* The original descriptor is s_worldData.skyVertexStorage at
 * 0x0388bfa8, reached through the fixed pointer at 0x0389c4d0.
 * R_BuildSkyBox fills it according to the selected static-memory backend. */
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, __alignof(renderer_sky_vertex_t) == 0x04,
               "i386 sky-vertex alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, offsetof(renderer_sky_vertex_t, texCoord) == 0x00,
               "i386 sky-vertex texture-coordinate offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, sizeof(((renderer_sky_vertex_t *)0)->texCoord) == 0x08,
               "i386 sky-vertex texture-coordinate extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, offsetof(renderer_sky_vertex_t, position) == 0x08,
               "i386 sky-vertex position offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, sizeof(((renderer_sky_vertex_t *)0)->position) == 0x10,
               "i386 sky-vertex position extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, sizeof(renderer_sky_vertex_t) == 0x18,
               "original i386 sky-vertex stride changed");

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, __alignof(renderer_sky_vertex_base_t) == 0x04,
               "i386 sky-vertex base-union alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, offsetof(renderer_sky_vertex_base_t, vertices) == 0x00,
               "i386 sky-vertex client-base offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, sizeof(((renderer_sky_vertex_base_t *)0)->vertices) == 0x04,
               "i386 sky-vertex client-base extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, offsetof(renderer_sky_vertex_base_t, bufferObject) == 0x00,
               "i386 sky-vertex object-base offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, sizeof(((renderer_sky_vertex_base_t *)0)->bufferObject) ==
                   0x04,
               "i386 sky-vertex object-base extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, sizeof(renderer_sky_vertex_base_t) == 0x04,
               "original i386 sky-vertex base-union size changed");

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, __alignof(renderer_sky_vertex_storage_t) == 0x04,
               "i386 sky-storage alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, offsetof(renderer_sky_vertex_storage_t, memorySource) == 0x00,
               "i386 sky-storage memory-source offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, sizeof(((renderer_sky_vertex_storage_t *)0)->memorySource) ==
                   0x04,
               "i386 sky-storage memory-source extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, offsetof(renderer_sky_vertex_storage_t, backend) == 0x04,
               "i386 sky-storage backend offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, sizeof(((renderer_sky_vertex_storage_t *)0)->backend) == 0x04,
               "i386 sky-storage backend extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, offsetof(renderer_sky_vertex_storage_t, base) == 0x08,
               "i386 sky-storage base offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, sizeof(((renderer_sky_vertex_storage_t *)0)->base) == 0x04,
               "i386 sky-storage base extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, offsetof(renderer_sky_vertex_storage_t, objectOffset) == 0x0c,
               "i386 sky-storage object offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, sizeof(((renderer_sky_vertex_storage_t *)0)->objectOffset) ==
                   0x04,
               "i386 sky-storage object extent changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_backend_sky, __LINE__, sizeof(renderer_sky_vertex_storage_t) == 0x10,
               "original i386 sky-storage descriptor size changed");

/* Exact 0x005b9cf4 float; semantically 1.0f / 640.0f. */
#define R_SUN_FLARE_VIEWPORT_SCALE 0.0015625000232830644f
/* Exact 0x005b9d00 double; semantically 2^-30. */
#define R_INTEGER_ROUNDING_BIAS 9.31322574615478515625e-10
/* Exact 0x0389c574/0x0389ada0 values used to keep sky sampling inside an
 * image's edge texels: 1/256 and 255/256. */
#define R_SKY_TEXCOORD_MIN 0.00390625f
#define R_SKY_TEXCOORD_MAX 0.99609375f
/* Exact cloud-sphere constants at 0x005b9ecc..0x005b9ed4. */
#define R_SKY_CLOUD_WORLD_RADIUS 4096.0f
#define R_SKY_CLOUD_WORLD_DIAMETER 8192.0f
#define R_SKY_CLOUD_WORLD_RADIUS_SQUARED 16777216.0f
/* Exact +/-pi floats at 0x005b9ca4/0x005b9ca8. */
#define R_NEGATIVE_PI (-3.1415927410125732f)
#define R_PI 3.1415927410125732f
/* Retail 0x00515797 keeps two FMULs (pi, then this exact 0x005b9da8
 * reciprocal of 180); `(x * R_PI) / 180` folds to one 0.0174533 FMUL. */
#define R_INV_DEGREES_PER_HALF_TURN 0.0055555556900799274f
/* Exact 0x005b9d30 tangent-scale float used to turn the configured angular
 * sprite size into a displacement around the unit sun direction. */
#define R_SUN_SPRITE_ANGULAR_SCALE 0.0013110929867252707f
/* Exact 0x005b9d2c float selecting a stable reference direction. */
#define R_SUN_SPRITE_REFERENCE_THRESHOLD 0.9900000095367432f
/* Exact original +/-0.1f clipping thresholds at 0x005b9cc0/0x005b9cc4. */
#define R_SKY_CLIP_EPSILON 0.10000000149011612f
typedef enum renderer_sky_clip_side_e {
    R_SKY_CLIP_FRONT = 0,
    R_SKY_CLIP_BACK = 1,
    R_SKY_CLIP_ON_PLANE = 2
}
renderer_sky_clip_side_t;
/* Declarations for objects defined in a later piece of this file. */
extern int32_t rendererSkyFaceImageOrder[R_SKYBOX_FACE_COUNT];
extern const char *rendererSunCvarNames[R_SUN_CVAR_COUNT];
extern const char *rendererSunCvarDescriptions[R_SUN_CVAR_COUNT];
extern int32_t
    rendererSkyAxisMap[R_SKYBOX_FACE_COUNT][R_SKY_TRIANGLE_VERTEX_COUNT];
extern vec3_t rendererSkyClipNormals[R_SKY_CLIP_PLANE_COUNT];
extern int32_t rendererSkyProjectionMap
    [R_SKYBOX_FACE_COUNT][R_SKY_TRIANGLE_VERTEX_COUNT];

#endif /* BACKEND_SKY_C_DECLS */

#if !defined(BACKEND_SKY_C_PIECE) || BACKEND_SKY_C_PIECE == 1
/* Source: CoDUOMP.exe 0x005151b0..0x0051544a.
 * Exact
 * same-module Mac symbol and float argument R_InitSkyTexCoords. Windows proves
 * the 6x9x9 traversal, ray/cloud-sphere quadratic, angular lookup generation,
 * and final R_BuildSkyBox upload. */
/* Retail stores each int-to-float grid conversion, the binary32 root and
 * the scale before reuse, calls _CIsqrt and inlines the /Op Q_acos: the body
 * is float-consistent. */

/* Source: CoDUOMP.exe 0x004ef370..0x004ef423.
 * Name and the
 * call to RB_AddFlare are corroborated by the same-module Mac symbols. */
void RB_UpdateSunFlare(shader_t *shader, float alpha, float size,
                       float spriteSize, int32_t fadeInMsec,
                       int32_t fadeOutMsec)
{
    renderer_flare_source_t source;

    source.id = R_SUN_FLARE_ID;
    source.shader = shader;
    source.origin[0] = tr.world->sunLight->position[0];
    source.origin[1] = tr.world->sunLight->position[1];
    source.origin[2] = tr.world->sunLight->position[2];
    source.depthOffset = 0.0f;
    source.color[0] = alpha;
    source.color[1] = alpha;
    source.color[2] = alpha;
    source.color[3] = 1.0f;
    source.size = size;

    /* Retail 0x004ef373: float FILD/FMUL/FMUL DWORD, then inlined FastRound. */
    source.screenRadius = FastRound(backEnd.viewParms.viewportWidth * spriteSize * R_SUN_FLARE_VIEWPORT_SCALE);
    source.fadeInMsec = fadeInMsec;
    source.fadeOutMsec = fadeOutMsec;
    source.active = qtrue;

    RB_AddFlare(&source, NULL);
}
#endif

#if !defined(BACKEND_SKY_C_PIECE) || BACKEND_SKY_C_PIECE == 2
/* The tr_sky unit opens with the sky/sun writable tables: retail .data
 * places them after tr_dpvs and before tr_xmodel (0x005ceac4..0x005cec57, axis map last), and
 * the sun cvar descriptions are the last tr_sky string literals (0x005b7b48.., before
 * tr_vertexprog), so the tables precede every tr_sky function. */
/* Exact six-dword writable (.data) table at original 0x005ceac4, directly
 * before the sun cvar tables. Sky shader face arrays use a
 * different order from the clipping/grid side order. */
int32_t rendererSkyFaceImageOrder[R_SKYBOX_FACE_COUNT] = {
    0, 2, 1, 3, 4, 5
};

/* Original writable (.data) pointer tables at 0x005ceae0 and 0x005ceb30. Their order is also
 * the serialized .sun-file order and the order printed by R_SunHelp_f. */
const char *rendererSunCvarNames[R_SUN_CVAR_COUNT] = {
    "r_sunsprite_shader",
    "r_sunsprite_size",
    "r_sunflare_shader",
    "r_sunflare_min_size",
    "r_sunflare_min_angle",
    "r_sunflare_max_size",
    "r_sunflare_max_angle",
    "r_sunflare_max_alpha",
    "r_sunflare_fadein",
    "r_sunflare_fadeout",
    "r_sunblind_min_angle",
    "r_sunblind_max_angle",
    "r_sunblind_max_darken",
    "r_sunblind_fadein",
    "r_sunblind_fadeout",
    "r_sunglare_min_angle",
    "r_sunglare_max_angle",
    "r_sunglare_max_lighten",
    "r_sunglare_fadein",
    "r_sunglare_fadeout"
};

/* Original pointer table 0x005ceb30. */
const char *rendererSunCvarDescriptions[R_SUN_CVAR_COUNT] = {
    "name for static sprite; can be any shader",
    "diameter in pixels at 640x480 and 80 fov",
    "name for flare effect; can be any shader",
    "smallest size of flare effect in pixels at 640x480",
    "angle from sun in degrees outside which effect is 0",
    "largest size of flare effect in pixels at 640x480",
    "angle from sun in degrees inside which effect is max",
    "0-1 vertex color and alpha of sun at max effect",
    "time in seconds to fade alpha from 0% to 100%",
    "time in seconds to fade alpha from 100% to 0%",
    "angle from sun in degres outside which blinding is 0",
    "angle from sun in degres inside which blinding is max",
    "0-1 fraction for how black the world is at max blind",
    "time in seconds to fade blind from 0% to 100%",
    "time in seconds to fade blind from 100% to 0%",
    "angle from sun in degres outside which glare is 0",
    "angle from sun in degres inside which glare is max",
    "0-1 fraction for how white the world is at max glare",
    "time in seconds to fade glare from 0% to 100%",
    "time in seconds to fade glare from 100% to 0%"
}; /* original 0x005ceb30 */

/* Original writable (.data) 0x005ceb80 plane normals used by ClipSkyPolygon. */
vec3_t rendererSkyClipNormals[R_SKY_CLIP_PLANE_COUNT] = {
    { 1.0f,  1.0f, 0.0f},
    { 1.0f, -1.0f, 0.0f},
    { 0.0f, -1.0f, 1.0f},
    { 0.0f,  1.0f, 1.0f},
    { 1.0f,  0.0f, 1.0f},
    {-1.0f,  0.0f, 1.0f}
};
/* Original writable (.data) 0x005cebc8 table used to project a dominant cube
 * face into sky s/t coordinates. It uses the same signed one-based selector
 * convention as rendererSkyAxisMap. */
int32_t rendererSkyProjectionMap
    [R_SKYBOX_FACE_COUNT][R_SKY_TRIANGLE_VERTEX_COUNT] = {
        {-2,  3,  1},
        { 2,  3, -1},
        { 1,  3,  2},
        {-1,  3, -2},
        {-2, -1,  3},
        {-2,  1, -3}
    };
/* Original 0x005cec10 table. Positive entries select source coordinate n-1;
 * negative entries select and negate source coordinate -n-1. */
int32_t
    rendererSkyAxisMap[R_SKYBOX_FACE_COUNT][R_SKY_TRIANGLE_VERTEX_COUNT] = {
        { 3, -1,  2},
        {-3,  1,  2},
        { 1,  3,  2},
        {-1, -3,  2},
        {-2, -1,  3},
        { 2, -1, -3}
    };

/* tr_sky's region-1 file statics, in retail address order: sky_max 0x0389ada0, s_cloudTexP
 * 0x0389ada8..0x0389b53f, sky_mins 0x0389b540, sky_maxs 0x0389b570, s_cloudTexCoords 0x0389b5a0..0x0389c4cf,
 * rendererSkyBox 0x0389c4d0, rendererSunState 0x0389c4d8 and sky_min 0x0389c574. The Quake 3 tr_sky.c names
 * give retail's key order. R_InitSkyTexCoords' loop end compare (0x00515428) addresses the object that follows
 * s_cloudTexP. The first sky_mins/sky_maxs dimension is the sky s/t coordinate and the second is the cube side;
 * ClearSkyBox and the clipping chain produce these bounds, and DrawSkyBox snaps them to the 9x9 vertex grid.
 * R_InitSkyTexCoords fills one ray/sphere intersection scale and one angular cloud coordinate for every point
 * of every cube face. rendererSkyBox is the selected-pointer slot for the descriptor at 0x0388bfa8, which
 * RE_LoadWorldMap publishes before any sky construction. */
static float sky_max;
static float s_cloudTexP[R_SKYBOX_FACE_COUNT][R_SKY_GRID_SIDE][R_SKY_GRID_SIDE];
static float sky_mins[2][R_SKYBOX_FACE_COUNT];
static float sky_maxs[2][R_SKYBOX_FACE_COUNT];
static vec2_t s_cloudTexCoords[R_SKYBOX_FACE_COUNT][R_SKY_GRID_SIDE][R_SKY_GRID_SIDE];
static renderer_sky_vertex_storage_t *rendererSkyBox;
static renderer_sun_state_t rendererSunState;
static float sky_min;

/* Source: CoDUOMP.exe 0x00513c50..0x00513ec7.
 * Exact
 * same-module Mac symbol/signature AddSkyPolygon. Windows proves the dominant
 * axis tie ordering, signed projection table, 0.001 double threshold, and all
 * four bound comparisons. */
void AddSkyPolygon(int32_t vertexCount, float *vertices)
{
    vec3_t v;
    vec3_t av;
    int32_t axis;
    int32_t vertexIndex;
    const float *vp;

    /* decide which face it maps to */
    v[0] = 0;
    v[1] = 0;
    v[2] = 0;
    for (vertexIndex = 0, vp = vertices; vertexIndex < vertexCount; vertexIndex++, vp += 3) {
        v[0] = vp[0] + v[0];
        v[1] = vp[1] + v[1];
        v[2] = vp[2] + v[2];
    }
    av[0] = (float)fabs(v[0]);
    av[1] = (float)fabs(v[1]);
    av[2] = (float)fabs(v[2]);
    if (av[0] > av[1] && av[0] > av[2]) {
        if (v[0] < 0)
            axis = 1;
        else
            axis = 0;
    } else if (av[1] > av[2] && av[1] > av[0]) {
        if (v[1] < 0)
            axis = 3;
        else
            axis = 2;
    } else {
        if (v[2] < 0)
            axis = 5;
        else
            axis = 4;
    }

    /* project new texture coords */
    for (vertexIndex = 0; vertexIndex < vertexCount; vertexIndex++, vertices += 3) {
        int32_t j;
        float dv;
        float s;
        float t;

        j = rendererSkyProjectionMap[axis][2];
        if (j > 0)
            dv = vertices[j - 1];
        else
            dv = -vertices[-j - 1];
        /* Exact 0x005b9b78 double comparison. */
        if (dv < 0.001)
            continue; /* don't divide by zero */
        j = rendererSkyProjectionMap[axis][0];
        if (j < 0)
            s = -vertices[-j - 1] / dv;
        else
            s = vertices[j - 1] / dv;
        j = rendererSkyProjectionMap[axis][1];
        if (j < 0)
            t = -vertices[-j - 1] / dv;
        else
            t = vertices[j - 1] / dv;

        if (s < sky_mins[0][axis])
            sky_mins[0][axis] = s;
        if (t < sky_mins[1][axis])
            sky_mins[1][axis] = t;
        if (s > sky_maxs[0][axis])
            sky_maxs[0][axis] = s;
        if (t > sky_maxs[1][axis])
            sky_maxs[1][axis] = t;
    }
}

/* Source: CoDUOMP.exe 0x00513ed0..0x00514200.
 * Exact
 * same-module Mac symbol/signature ClipSkyPolygon. The input needs one spare
 * vector because the original body closes the polygon in place before
 * splitting it; every maintained caller provides that storage. */
void ClipSkyPolygon(int32_t vertexCount, vec3_t *vertices,
                    int32_t clipStage)
{
    const float *norm;
    float *v;
    qboolean front, back;
    float d, e;
    float dists[R_SKY_MAX_CLIP_VERTICES];
    int sides[R_SKY_MAX_CLIP_VERTICES];
    vec3_t newv[2][R_SKY_MAX_CLIP_VERTICES];
    int newc[2];
    int i, j;

    if (vertexCount > R_SKY_MAX_INPUT_CLIP_VERTICES)
        ri.Error(ERR_DROP, "\x15" "ClipSkyPolygon: MAX_CLIP_VERTS");
    if (clipStage == R_SKY_CLIP_PLANE_COUNT) {
        /* fully clipped, so draw it */
        AddSkyPolygon(vertexCount, vertices[0]);
        return;
    }

    front = back = qfalse;
    norm = rendererSkyClipNormals[clipStage];
    for (i = 0, v = vertices[0]; i < vertexCount; i++, v += 3) {
        d = v[1] * norm[1] + (v[0] * norm[0] + v[2] * norm[2]);
        if (d > R_SKY_CLIP_EPSILON) {
            front = qtrue;
            sides[i] = R_SKY_CLIP_FRONT;
        } else if (d < -R_SKY_CLIP_EPSILON) {
            back = qtrue;
            sides[i] = R_SKY_CLIP_BACK;
        } else {
            sides[i] = R_SKY_CLIP_ON_PLANE;
        }
        dists[i] = d;
    }

    if (!front || !back) {
        /* not clipped */
        ClipSkyPolygon(vertexCount, vertices, clipStage + 1);
        return;
    }

    /* clip it */
    sides[i] = sides[0];
    dists[i] = dists[0];
    vertices[i][0] = vertices[0][0];
    vertices[i][1] = vertices[0][1];
    vertices[i][2] = vertices[0][2];
    newc[0] = newc[1] = 0;

    for (i = 0, v = vertices[0]; i < vertexCount; i++, v += 3) {
        switch (sides[i]) {
        case R_SKY_CLIP_FRONT:
            newv[0][newc[0]][0] = v[0];
            newv[0][newc[0]][1] = v[1];
            newv[0][newc[0]][2] = v[2];
            newc[0]++;
            break;
        case R_SKY_CLIP_BACK:
            newv[1][newc[1]][0] = v[0];
            newv[1][newc[1]][1] = v[1];
            newv[1][newc[1]][2] = v[2];
            newc[1]++;
            break;
        case R_SKY_CLIP_ON_PLANE:
            newv[0][newc[0]][0] = v[0];
            newv[0][newc[0]][1] = v[1];
            newv[0][newc[0]][2] = v[2];
            newc[0]++;
            newv[1][newc[1]][0] = v[0];
            newv[1][newc[1]][1] = v[1];
            newv[1][newc[1]][2] = v[2];
            newc[1]++;
            break;
        }

        if (sides[i] == R_SKY_CLIP_ON_PLANE || sides[i + 1] == R_SKY_CLIP_ON_PLANE || sides[i + 1] == sides[i])
            continue;

        d = dists[i] / (dists[i] - dists[i + 1]);
        for (j = 0; j < 3; j++) {
            e = v[j] + d * (v[j + 3] - v[j]);
            newv[0][newc[0]][j] = e;
            newv[1][newc[1]][j] = e;
        }
        newc[0]++;
        newc[1]++;
    }

    /* continue */
    ClipSkyPolygon(newc[0], newv[0], clipStage + 1);
    ClipSkyPolygon(newc[1], newv[1], clipStage + 1);
}

/* Source: CoDUOMP.exe 0x00514210..0x00514300.
 * Exact
 * same-module Mac symbol ClearSkyBox. Windows stores prove both complete
 * 2x6 arrays and the exact +/-9999.0f sentinels. */
static void ClearSkyBox(void)
{
    int32_t side;

    for (side = 0; side < R_SKYBOX_FACE_COUNT; ++side) {
        sky_mins[0][side] = sky_mins[1][side] = 9999.0f;
        sky_maxs[0][side] = sky_maxs[1][side] = -9999.0f;
    }
}

/* Source: CoDUOMP.exe 0x00514310..0x0051440d.
 * The Mac
 * RB_ClipSkyPolygons signature independently proves the tessellation argument
 * that MSVC LTCG carries in ESI in the Windows caller. */
void RB_ClipSkyPolygons(shaderCommands_t *tessellation)
{
    vec3_t triangle[5]; /* Quake 3 p[5]: retail reserves the 0x3c frame */
    int32_t firstIndex;

    ClearSkyBox();

    for (firstIndex = 0;
         firstIndex < tessellation->indexCount;
         firstIndex += R_SKY_TRIANGLE_VERTEX_COUNT) {
        int32_t triangleVertex;

        for (triangleVertex = 0;
             triangleVertex < R_SKY_TRIANGLE_VERTEX_COUNT;
             ++triangleVertex) {
            const uint16_t vertexIndex =
                tessellation->indexes[firstIndex + triangleVertex];
            const int32_t componentOffset =
                (int32_t)vertexIndex * tessellation->vertexComponentCount;

            triangle[triangleVertex][0] =
                tessellation->xyz[componentOffset + 0] -
                backEnd.viewParms.orientation.origin[0];
            triangle[triangleVertex][1] =
                tessellation->xyz[componentOffset + 1] -
                backEnd.viewParms.orientation.origin[1];
            triangle[triangleVertex][2] =
                tessellation->xyz[componentOffset + 2] -
                backEnd.viewParms.orientation.origin[2];
        }

        ClipSkyPolygon(R_SKY_TRIANGLE_VERTEX_COUNT, triangle,
                       R_SKY_INITIAL_CLIP_STAGE);
    }
}

/* Source: CoDUOMP.exe 0x00514410..0x0051454d.
 * Exact
 * same-module Mac symbol and five-argument signature MakeSkyVec. Windows
 * instructions prove the signed axis table, homogeneous zero, and clamped
 * sky-image texcoord transformation. */
void MakeSkyVec(float s, float t, int32_t axis,
                vec2_t texCoord, vec4_t position)
{
    float source[R_SKY_TRIANGLE_VERTEX_COUNT];
    int32_t component;

    source[0] = s;
    source[1] = t;
    source[2] = 1.0f;

    for (component = 0;
         component < R_SKY_TRIANGLE_VERTEX_COUNT;
         ++component) {
        const int32_t sourceSelector =
            rendererSkyAxisMap[axis][component];

        if (sourceSelector < 0) {
            position[component] = -source[-sourceSelector - 1];
        } else {
            position[component] = source[sourceSelector - 1];
        }
    }
    position[3] = 0.0f;

    /* avoid bilerp seam; retail clamps the parameters in place (t is
     * written back to its argument slot at 0x005144c9) */
    s = (s + 1.0f) * 0.5f;
    t = (t + 1.0f) * 0.5f;
    if (s < sky_min)
        s = sky_min;
    else if (s > sky_max)
        s = sky_max;
    if (t < sky_min)
        t = sky_min;
    else if (t > sky_max)
        t = sky_max;

    if (texCoord != NULL) {
        texCoord[0] = s;
        texCoord[1] = 1.0f - t;
    }
}

/* Source: CoDUOMP.exe 0x00514550..0x00514a83.
 * Name,
 * source-level helper boundaries, and the four storage cases are corroborated
 * by the exact same-module Mac DrawSkyBox symbol. Windows machine code proves
 * the bound rounding, clamp limits, quad winding, face remap, GL ordering, and
 * counter updates below. */
void DrawSkyBox(shader_t *shader, int32_t boxSet)
{
    uint16_t indexes[R_SKY_MAX_INDEX_COUNT];
    qboolean arraysLocked;
    int32_t side;
    int32_t indexCount;

    /* Retail rereads rendererSkyBox (0x0389c4d0) at every use. */
    RB_EndMultitexture();
    RB_SelectStorage(rendererSkyBox->memorySource);
    GL_State(GLS_DEPTHMASK_TRUE);
    GL_Cull(CT_FRONT_SIDED);
    GL_ClientState(GLS_CLIENT_TEXCOORD0_ARRAY |
                   GLS_CLIENT_VERTEX_ARRAY);
    qglColor3f(tr.identityLight, tr.identityLight, tr.identityLight);

    if (boxSet != R_SKY_BOX_OUTER) {
        qglBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        qglEnable(GL_BLEND);
        GL_TexEnv(GL_MODULATE);
    }

    arraysLocked = qfalse;
    switch (rendererSkyBox->backend) {
    case R_SKY_VERTEX_BACKEND_CLIENT:
        qglTexCoordPointer(2, GL_FLOAT,
                          (int32_t)sizeof(renderer_sky_vertex_t),
                          &rendererSkyBox->base.vertices[0].texCoord);
        qglVertexPointer(4, GL_FLOAT,
                         (int32_t)sizeof(renderer_sky_vertex_t),
                         &rendererSkyBox->base.vertices[0].position);
        if (qglLockArraysEXT != NULL) {
            qglLockArraysEXT(0, R_SKY_VERTEX_COUNT);
            arraysLocked = qtrue;
        }
        break;

    case R_SKY_VERTEX_BACKEND_ARB_BUFFER:
        qglBindBufferARB(GL_ARRAY_BUFFER_ARB, rendererSkyBox->base.bufferObject);
        qglTexCoordPointer(
            2, GL_FLOAT, (int32_t)sizeof(renderer_sky_vertex_t), NULL);
        qglVertexPointer(
            4, GL_FLOAT, (int32_t)sizeof(renderer_sky_vertex_t),
            (const void *)(uintptr_t)offsetof(renderer_sky_vertex_t,
                                              position));
        break;

    case R_SKY_VERTEX_BACKEND_ATI_OBJECT:
        qglArrayObjectATI(
            GL_TEXTURE_COORD_ARRAY, 2, GL_FLOAT,
            (int32_t)sizeof(renderer_sky_vertex_t),
            rendererSkyBox->base.bufferObject, rendererSkyBox->objectOffset);
        qglArrayObjectATI(
            GL_VERTEX_ARRAY, 4, GL_FLOAT,
            (int32_t)sizeof(renderer_sky_vertex_t),
            rendererSkyBox->base.bufferObject,
            rendererSkyBox->objectOffset +
                (uint32_t)offsetof(renderer_sky_vertex_t, position));
        break;

    case R_SKY_VERTEX_BACKEND_NV_MEMORY:
        qglTexCoordPointer(2, GL_FLOAT,
                          (int32_t)sizeof(renderer_sky_vertex_t),
                          &rendererSkyBox->base.vertices[0].texCoord);
        qglVertexPointer(4, GL_FLOAT,
                         (int32_t)sizeof(renderer_sky_vertex_t),
                         &rendererSkyBox->base.vertices[0].position);
        break;

    default:
        return;
    }

    /* 0x00514752 and 0x00514a20: one function-scope count, zeroed before the
     * side loop and again after each drawn side (`xor edi,edi`). */
    indexCount = 0;
    for (side = 0; side < R_SKYBOX_FACE_COUNT; ++side) {
        int32_t minS;
        int32_t minT;
        int32_t maxS;
        int32_t maxT;
        int32_t t;
        int32_t s;

        /* Exact original constants are 4.0f and 0.25f: snap each bound to
         * the 9-point grid before deciding whether this side is visible. */
        sky_mins[0][side] = (float)floor(sky_mins[0][side] * R_SKY_GRID_CENTER) / R_SKY_GRID_CENTER;
        sky_mins[1][side] = (float)floor(sky_mins[1][side] * R_SKY_GRID_CENTER) / R_SKY_GRID_CENTER;
        sky_maxs[0][side] = (float)ceil(sky_maxs[0][side] * R_SKY_GRID_CENTER) / R_SKY_GRID_CENTER;
        sky_maxs[1][side] = (float)ceil(sky_maxs[1][side] * R_SKY_GRID_CENTER) / R_SKY_GRID_CENTER;

        if (sky_mins[0][side] >= sky_maxs[0][side] ||
            sky_mins[1][side] >= sky_maxs[1][side]) {
            continue;
        }

        minS = (int32_t)(sky_mins[0][side] * 4.0f);
        minT = (int32_t)(sky_mins[1][side] * 4.0f);
        maxS = (int32_t)(sky_maxs[0][side] * 4.0f);
        maxT = (int32_t)(sky_maxs[1][side] * 4.0f);

        if (minS < -R_SKY_GRID_CENTER)
            minS = -R_SKY_GRID_CENTER;
        else if (minS > R_SKY_GRID_CENTER)
            minS = R_SKY_GRID_CENTER;
        if (minT < -R_SKY_GRID_CENTER)
            minT = -R_SKY_GRID_CENTER;
        else if (minT > R_SKY_GRID_CENTER)
            minT = R_SKY_GRID_CENTER;
        if (maxS < -R_SKY_GRID_CENTER)
            maxS = -R_SKY_GRID_CENTER;
        else if (maxS > R_SKY_GRID_CENTER)
            maxS = R_SKY_GRID_CENTER;
        if (maxT < -R_SKY_GRID_CENTER)
            maxT = -R_SKY_GRID_CENTER;
        else if (maxT > R_SKY_GRID_CENTER)
            maxT = R_SKY_GRID_CENTER;

        /* 0x005148ba..0x005148cf: the grid offset is applied in the loop
         * bounds; minS + 4 and maxS + 4 are formed only past the t guard. */
        for (t = minT + R_SKY_GRID_CENTER; t < maxT + R_SKY_GRID_CENTER; ++t) {
            for (s = minS + R_SKY_GRID_CENTER; s < maxS + R_SKY_GRID_CENTER; ++s) {
                /* 16-bit vertex (Mac clrlwi r16,r8,16 at 0xa28cc): the
                 * narrowing keeps side*81 and t*9 out of c2's IV rebasing. */
                const uint16_t vertex =
                    side * R_SKY_GRID_SIDE * R_SKY_GRID_SIDE +
                    t * R_SKY_GRID_SIDE + s;

                indexes[indexCount + 0] = (uint16_t)(vertex + 1);
                indexes[indexCount + 1] = (uint16_t)vertex;
                indexes[indexCount + 2] =
                    (uint16_t)(vertex + R_SKY_GRID_SIDE);
                indexes[indexCount + 3] =
                    (uint16_t)(vertex + R_SKY_GRID_SIDE + 1);
                indexCount += 4;
            }
        }

        if (boxSet != R_SKY_BOX_OUTER)
            GL_Bind(shader->skyInnerBox[rendererSkyFaceImageOrder[side]]);
        else
            GL_Bind(shader->skyOuterBox[rendererSkyFaceImageOrder[side]]);
        GL_DrawElements(GL_QUADS, indexCount, GL_UNSIGNED_SHORT, indexes);

        if (r_showtris->integer != 0) {
            qglPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            qglDisable(GL_TEXTURE_2D);
            qglColor3f(1.0f, 1.0f, 1.0f);
            GL_DrawElements(GL_QUADS, indexCount, GL_UNSIGNED_SHORT,
                            indexes);
            qglEnable(GL_TEXTURE_2D);
            qglPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        backEnd.pc.indexCount = (int32_t)(
            (uint32_t)backEnd.pc.indexCount +
            (uint32_t)indexCount);
        backEnd.pc.vertexCount = (int32_t)(
            (uint32_t)backEnd.pc.vertexCount +
            (uint32_t)R_SKY_VERTEX_COUNT);
        indexCount = 0;
    }

    if (arraysLocked != qfalse)
        qglUnlockArraysEXT();
    if (boxSet != R_SKY_BOX_OUTER)
        qglDisable(GL_BLEND);
    if (rendererSkyBox->backend == R_SKY_VERTEX_BACKEND_ARB_BUFFER)
        qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
}

/* Source: CoDUOMP.exe 0x00514aa0..0x00514cee.
 * Exact
 * same-module Mac symbol and four-argument signature FillCloudySkySide.
 * Windows proves the inclusive 9-point grid walks through zero-extended
 * 16-bit loop values and dimensions, cloud-coordinate lookup, vertex-limit
 * check, and both triangle windings. */
static void FillCloudySkySide(const int32_t mins[2], const int32_t maxs[2], int32_t side, qboolean addIndexes)
{
    unsigned short s, t;
    int vertexStart = tess.vertexCount;
    unsigned short tHeight, sWidth;

    tHeight = maxs[1] - mins[1] + 1;
    sWidth = maxs[0] - mins[0] + 1;

    for (t = mins[1] + R_SKY_GRID_CENTER; t <= maxs[1] + R_SKY_GRID_CENTER; t++) {
        for (s = mins[0] + R_SKY_GRID_CENTER; s <= maxs[0] + R_SKY_GRID_CENTER; s++) {
            MakeSkyVec((s - R_SKY_GRID_CENTER) * 0.25f, (t - R_SKY_GRID_CENTER) * 0.25f, side, NULL, &tess.xyz[tess.vertexCount * tess.vertexComponentCount]);
            tess.texCoords[R_TESS_BASE_TEXCOORD_SET][tess.vertexCount][0] = s_cloudTexCoords[side][t][s][0];
            tess.texCoords[R_TESS_BASE_TEXCOORD_SET][tess.vertexCount][1] = s_cloudTexCoords[side][t][s][1];

            tess.vertexCount++;
            if (tess.vertexCount >= R_MAX_TESS_VERTICES)
                ri.Error(ERR_DROP, "\x15" "SHADER_MAX_VERTEXES hit in FillCloudySkySide()\n");
        }
    }

    /* only add indexes for one pass, otherwise it would draw multiple times for each pass */
    if (addIndexes) {
        for (t = 0; t < tHeight - 1; t++) {
            for (s = 0; s < sWidth - 1; s++) {
                tess.indexes[tess.indexCount++] = vertexStart + s + t * sWidth;
                tess.indexes[tess.indexCount++] = vertexStart + s + (t + 1) * sWidth;
                tess.indexes[tess.indexCount++] = vertexStart + s + 1 + t * sWidth;

                tess.indexes[tess.indexCount++] = vertexStart + s + (t + 1) * sWidth;
                tess.indexes[tess.indexCount++] = vertexStart + s + 1 + (t + 1) * sWidth;
                tess.indexes[tess.indexCount++] = vertexStart + s + 1 + t * sWidth;
            }
        }
    }
}

/* Source: CoDUOMP.exe 0x00514cf0..0x00514f06.
 * The exact
 * same-module Mac body preserves the otherwise optimized-away shader argument
 * in the source signature. The function deliberately omits cube side 5. */
static void FillCloudBox(const shader_t *shader, int32_t stage)
{
    int sky_maxs_subd[2], sky_mins_subd[2];
    int i;

    for (i = 0; i < R_SKYBOX_FACE_COUNT; i++) {
        float MIN_T;

        MIN_T = -R_SKY_GRID_CENTER;

        /* still don't want to draw the bottom, even if fullClouds */
        if (i == R_SKYBOX_FACE_COUNT - 1)
            continue;

        sky_mins[0][i] = (float)floor(sky_mins[0][i] * R_SKY_GRID_CENTER) / R_SKY_GRID_CENTER;
        sky_mins[1][i] = (float)floor(sky_mins[1][i] * R_SKY_GRID_CENTER) / R_SKY_GRID_CENTER;
        sky_maxs[0][i] = (float)ceil(sky_maxs[0][i] * R_SKY_GRID_CENTER) / R_SKY_GRID_CENTER;
        sky_maxs[1][i] = (float)ceil(sky_maxs[1][i] * R_SKY_GRID_CENTER) / R_SKY_GRID_CENTER;

        if ((sky_mins[0][i] >= sky_maxs[0][i]) ||
            (sky_mins[1][i] >= sky_maxs[1][i])) {
            continue;
        }

        sky_mins_subd[0] = RB_X87RoundFloatToInt(sky_mins[0][i] * R_SKY_GRID_CENTER);
        sky_mins_subd[1] = RB_X87RoundFloatToInt(sky_mins[1][i] * R_SKY_GRID_CENTER);
        sky_maxs_subd[0] = RB_X87RoundFloatToInt(sky_maxs[0][i] * R_SKY_GRID_CENTER);
        sky_maxs_subd[1] = RB_X87RoundFloatToInt(sky_maxs[1][i] * R_SKY_GRID_CENTER);

        if (sky_mins_subd[0] < -R_SKY_GRID_CENTER)
            sky_mins_subd[0] = -R_SKY_GRID_CENTER;
        else if (sky_mins_subd[0] > R_SKY_GRID_CENTER)
            sky_mins_subd[0] = R_SKY_GRID_CENTER;
        if (sky_mins_subd[1] < MIN_T)
            sky_mins_subd[1] = MIN_T;
        else if (sky_mins_subd[1] > R_SKY_GRID_CENTER)
            sky_mins_subd[1] = R_SKY_GRID_CENTER;

        if (sky_maxs_subd[0] < -R_SKY_GRID_CENTER)
            sky_maxs_subd[0] = -R_SKY_GRID_CENTER;
        else if (sky_maxs_subd[0] > R_SKY_GRID_CENTER)
            sky_maxs_subd[0] = R_SKY_GRID_CENTER;
        if (sky_maxs_subd[1] < MIN_T)
            sky_maxs_subd[1] = MIN_T;
        else if (sky_maxs_subd[1] > R_SKY_GRID_CENTER)
            sky_maxs_subd[1] = R_SKY_GRID_CENTER;

        FillCloudySkySide(sky_mins_subd, sky_maxs_subd, i, (stage == 0));
    }
}

/* Source: CoDUOMP.exe 0x00514f10..0x00514f7c.
 * The exact
 * same-module Mac RB_BuildCloudData body preserves both this boundary and the
 * two-argument FillCloudBox source call that Windows register allocation
 * obscures. */
void RB_BuildCloudData(shaderCommands_t *input)
{
    shader_t *shader;
    int32_t i;

    /* Q3 shape: the counters are reset through the global tess
     * (0x00514f16..0x00514f2a); only the shader is read through input. */
    tess.indexCount = 0;
    tess.vertexCount = 0;
    tess.vertexComponentCount = R_SUN_SURFACE_VERTEX_COMPONENTS;

    shader = input->shader;
    sky_min = R_SKY_TEXCOORD_MIN;
    sky_max = R_SKY_TEXCOORD_MAX;

    if (shader->skyCloudHeight) {
        for (i = 0; i < R_MAX_SHADER_STAGES; i++) {
            if (!tess.activeStages[i])
                break;
            FillCloudBox(input->shader, i);
        }
    }
}

/* Source: CoDUOMP.exe 0x00514f80..0x00515198.
 * Exact
 * same-module Mac symbol R_BuildSkyBox. Windows proves backend priority
 * ARB-VBO, NV vertex-array range, ATI object buffer, then client hunk memory;
 * it also proves the ATI pool-selection rewrite to storage mode 3. */
static void R_BuildSkyBox(const renderer_sky_vertex_t skyVertices
                             [R_SKY_VERTEX_COUNT])
{
    const size_t skyVertexBytes = sizeof(renderer_sky_vertex_t) *
                                  R_SKY_VERTEX_COUNT;

    if (glConfig.vertexBufferObjectAvailable != qfalse) {
        rendererSkyBox->memorySource = tr.defaultStorageMode;
        rendererSkyBox->backend = R_SKY_VERTEX_BACKEND_ARB_BUFFER;
        rendererSkyBox->base.bufferObject = R_CreateBufferARB(
            GL_ARRAY_BUFFER_ARB, skyVertexBytes, skyVertices,
            GL_STATIC_DRAW_ARB);
        if (rendererSkyBox->base.bufferObject != 0)
            return;
    } else if (glConfig.vertexArrayRangeMode !=
               R_VERTEX_ARRAY_RANGE_NONE) {
        rendererSkyBox->memorySource = R_AllocMemoryNV(
            R_STATIC_VERTEX_MEMORY_PRIMARY, skyVertexBytes,
            (uint8_t **)&rendererSkyBox->base.vertices);
        rendererSkyBox->backend = R_SKY_VERTEX_BACKEND_NV_MEMORY;
        memcpy(rendererSkyBox->base.vertices, skyVertices, skyVertexBytes);
        return;
    } else if (glConfig.vertexArrayObjectATIAvailable != qfalse) {
        rendererSkyBox->memorySource = R_AllocMemoryATI(
            R_STATIC_VERTEX_MEMORY_PRIMARY, skyVertexBytes,
            &rendererSkyBox->objectOffset);
        rendererSkyBox->backend = R_SKY_VERTEX_BACKEND_ATI_OBJECT;
        switch (rendererSkyBox->memorySource) {
        case R_STATIC_VERTEX_MEMORY_PRIMARY:
            rendererSkyBox->memorySource = R_STATIC_VERTEX_MEMORY_HUNK;
            rendererSkyBox->base.bufferObject = tr.staticVertexMemoryPrimary.base.atiObjectBuffer;
            qglUpdateObjectBufferATI(rendererSkyBox->base.bufferObject, rendererSkyBox->objectOffset, skyVertexBytes, skyVertices, GL_PRESERVE_ATI);
            return;
        case R_STATIC_VERTEX_MEMORY_SECONDARY:
            rendererSkyBox->memorySource = R_STATIC_VERTEX_MEMORY_HUNK;
            rendererSkyBox->base.bufferObject = tr.staticVertexMemorySecondary.base.atiObjectBuffer;
            qglUpdateObjectBufferATI(rendererSkyBox->base.bufferObject, rendererSkyBox->objectOffset, skyVertexBytes, skyVertices, GL_PRESERVE_ATI);
            return;
        }
    }

    rendererSkyBox->memorySource = R_STATIC_VERTEX_MEMORY_HUNK;
    rendererSkyBox->backend = R_SKY_VERTEX_BACKEND_CLIENT;
    rendererSkyBox->base.vertices = ri.Hunk_Alloc(skyVertexBytes);
    memcpy(rendererSkyBox->base.vertices, skyVertices, skyVertexBytes);
}

/* Source: CoDUOMP.exe 0x005151a0..0x005151a5.
 * Name and signature: exact same-module Mac symbol R_SetSkyBox. */
void R_SetSkyBox(renderer_sky_vertex_storage_t *storage)
{
    rendererSkyBox = storage;
}

#pragma optimize("p", on)
void R_InitSkyTexCoords(float cloudHeight)
{
    renderer_sky_vertex_t skyVertices[R_SKY_VERTEX_COUNT];
    int i, s, t;
    float cloudHeightSquared;
    /* Retail stores the three squares once and reloads them for every sum
     * (0x005152af..0x00515327); none of the sums is shared, which the
     * volatile x term reproduces. */
    volatile float xSquared;
    float ySquared, zSquared;
    float p;
    float sRad, tRad;
    vec3_t skyVec;
    vec3_t v;

    sky_min = 0;
    sky_max = 1.0f - sky_min;
    /* The original store targets backEnd.viewParms.zFar at 0x0489a4a0.
     * RB_DrawSurfs replaces it with the active view value before rendering. */
    backEnd.viewParms.zFar = R_SKY_SUBDIVISION_COUNT;

    cloudHeightSquared = cloudHeight * cloudHeight;

    for (i = 0; i < R_SKYBOX_FACE_COUNT; i++) {
        for (t = 0; t <= R_SKY_SUBDIVISION_COUNT; t++) {
            for (s = 0; s <= R_SKY_SUBDIVISION_COUNT; s++) {
                renderer_sky_vertex_t *vertex = &skyVertices[i * R_SKY_GRID_SIDE * R_SKY_GRID_SIDE + t * R_SKY_GRID_SIDE + s];

                MakeSkyVec((s - R_SKY_GRID_CENTER) / (float)R_SKY_GRID_CENTER, (t - R_SKY_GRID_CENTER) / (float)R_SKY_GRID_CENTER, i, vertex->texCoord, vertex->position);
                VectorCopy(vertex->position, skyVec);

                zSquared = skyVec[2] * skyVec[2];
                ySquared = skyVec[1] * skyVec[1];
                xSquared = skyVec[0] * skyVec[0];
                p = (2 * (float)sqrt((xSquared + ySquared + zSquared) * cloudHeight * R_SKY_CLOUD_WORLD_DIAMETER + (xSquared + ySquared) * cloudHeightSquared + (cloudHeightSquared + R_SKY_CLOUD_WORLD_RADIUS_SQUARED) * zSquared) - skyVec[2] * R_SKY_CLOUD_WORLD_DIAMETER) * (1.0f / (2 * (xSquared + ySquared + zSquared)));
                s_cloudTexP[i][t][s] = p;

                v[0] = skyVec[0] * p;
                v[1] = skyVec[1] * p;
                v[2] = skyVec[2] * p;
                v[2] += R_SKY_CLOUD_WORLD_RADIUS;
                VectorNormalize(v);

                sRad = Q_acos(v[0]);
                tRad = Q_acos(v[1]);
                s_cloudTexCoords[i][t][s][0] = sRad;
                s_cloudTexCoords[i][t][s][1] = tRad;
            }
        }
    }

    R_BuildSkyBox(skyVertices);
}

/* Source: CoDUOMP.exe 0x00515450..0x00515494.
 * Exact
 * same-module Mac symbol and string argument R_FindSunSpriteShader. The
 * Windows return register proves the shader result consumed by its caller;
 * each live stage has depth writes disabled. */
#pragma optimize("", on)
shader_t *R_FindSunSpriteShader(const char *name)
{
    shader_t *shader = R_FindShader(
        name, R_SUN_SPRITE_SHADER_LIGHTMAP_MODE,
        qfalse,
        R_SUN_SPRITE_SHADER_USAGE);
    int32_t stageIndex;

    for (stageIndex = 0; stageIndex < R_MAX_SHADER_STAGES; stageIndex++) {
        if (!shader->stages[stageIndex])
            break;
        shader->stages[stageIndex]->stateBits &= ~GLS_DEPTHMASK_TRUE;
    }
    return shader;
}

/* Source: CoDUOMP.exe 0x005154a0..0x005156f5.
 * Exact
 * same-module Mac symbol and float argument R_SetSunSpriteSize. Windows proves
 * both cross-product orders, the 0.99 reference-axis threshold, all four
 * corner signs, homogeneous zeros, and the retained configured size. */
void R_SetSunSpriteSize(float spriteSize)
{
    vec3_t reference;
    vec3_t right;
    vec3_t up;
    vec3_t rightPlusUp;
    vec3_t rightMinusUp;
    float scale;
    float z;

    scale = spriteSize * R_SUN_SPRITE_ANGULAR_SCALE;

    /* Retail 0x005154a7 squares a local copy of the sun's Z and keeps the
     * (1, 0, 0) reference on the fall-through of test ah,0x41 / jne. */
    z = tr.sunDirection[2];
    if (z * z > R_SUN_SPRITE_REFERENCE_THRESHOLD) {
        reference[0] = 1.0f;
        reference[1] = 0.0f;
        reference[2] = 0.0f;
    } else {
        reference[0] = tr.sunDirection[1];
        reference[1] = -tr.sunDirection[0];
        reference[2] = 0.0f;
    }

    /* Retail keeps reference, right and up in memory (0x00515513..):
     * the inlined CrossProduct takes their addresses. */
    CrossProduct(tr.sunDirection, reference, right);
    VectorNormalize(right);
    right[0] *= scale;
    right[1] *= scale;
    right[2] *= scale;

    CrossProduct(right, tr.sunDirection, up);

    rightPlusUp[0] = right[0] + up[0];
    rightPlusUp[1] = right[1] + up[1];
    rightPlusUp[2] = right[2] + up[2];
    rightMinusUp[0] = right[0] - up[0];
    rightMinusUp[1] = right[1] - up[1];
    rightMinusUp[2] = right[2] - up[2];

    rendererSunState.spriteVertices[0][0] = tr.sunDirection[0] + rightPlusUp[0];
    rendererSunState.spriteVertices[0][1] = tr.sunDirection[1] + rightPlusUp[1];
    rendererSunState.spriteVertices[0][2] = tr.sunDirection[2] + rightPlusUp[2];
    rendererSunState.spriteVertices[1][0] = tr.sunDirection[0] + rightMinusUp[0];
    rendererSunState.spriteVertices[1][1] = tr.sunDirection[1] + rightMinusUp[1];
    rendererSunState.spriteVertices[1][2] = tr.sunDirection[2] + rightMinusUp[2];
    rendererSunState.spriteVertices[2][0] = tr.sunDirection[0] - rightPlusUp[0];
    rendererSunState.spriteVertices[2][1] = tr.sunDirection[1] - rightPlusUp[1];
    rendererSunState.spriteVertices[2][2] = tr.sunDirection[2] - rightPlusUp[2];
    rendererSunState.spriteVertices[3][0] = tr.sunDirection[0] - rightMinusUp[0];
    rendererSunState.spriteVertices[3][1] = tr.sunDirection[1] - rightMinusUp[1];
    rendererSunState.spriteVertices[3][2] = tr.sunDirection[2] - rightMinusUp[2];
    rendererSunState.spriteVertices[0][3] = 0.0f;
    rendererSunState.spriteVertices[1][3] = 0.0f;
    rendererSunState.spriteVertices[2][3] = 0.0f;
    rendererSunState.spriteVertices[3][3] = 0.0f;
    rendererSunState.spriteSize = spriteSize;
}

/* Source: CoDUOMP.exe 0x00515700..0x0051598e.
 * Exact
 * same-module Mac symbol R_SetSunFromCvars. Windows proves every cvar source,
 * destination field, degree-to-radian multiply order, cosine, half-size, and
 * millisecond conversion. */
void R_SetSunFromCvars(void)
{
    rendererSunState.spriteShader = NULL;
    if (r_sunsprite_shader->string[0] != '\0') {
        rendererSunState.spriteShader =
            R_FindSunSpriteShader(r_sunsprite_shader->string);
    }
    R_SetSunSpriteSize(r_sunsprite_size->value);

    rendererSunState.flareShader = NULL;
    if (r_sunflare_shader->string[0] != '\0') {
        rendererSunState.flareShader = R_FindShader(
            r_sunflare_shader->string,
            R_SUN_SPRITE_SHADER_LIGHTMAP_MODE,
            qfalse,
            R_SUN_SPRITE_SHADER_USAGE);
    }
    rendererSunState.flareMinHalfSize =
        r_sunflare_min_size->value * 0.5f;
    rendererSunState.flareMinCosAngle = cos((float)(r_sunflare_min_angle->value * R_PI) * R_INV_DEGREES_PER_HALF_TURN);
    rendererSunState.flareMaxHalfSize =
        r_sunflare_max_size->value * 0.5f;
    rendererSunState.flareMaxCosAngle = cos((float)(r_sunflare_max_angle->value * R_PI) * R_INV_DEGREES_PER_HALF_TURN);
    rendererSunState.flareMaxAlpha = r_sunflare_max_alpha->value;

    rendererSunState.flareFadeInMsec = FastRound(r_sunflare_fadein->value * 1000.0f);
    /* The no-op float cast keeps retail's x87 schedule of the next angle
     * (the two cvar loads between its FMULs, 0x005158f1..0x005158fc). */
    rendererSunState.flareFadeOutMsec = FastRound((float)(r_sunflare_fadeout->value * 1000.0f));

    rendererSunState.blindMinCosAngle = cos((float)(r_sunblind_min_angle->value * R_PI) * R_INV_DEGREES_PER_HALF_TURN);
    rendererSunState.blindMaxCosAngle = cos((float)(r_sunblind_max_angle->value * R_PI) * R_INV_DEGREES_PER_HALF_TURN);
    rendererSunState.blindMaxDarken = r_sunblind_max_darken->value;
    rendererSunState.blindFadeInMsec = FastRound(r_sunblind_fadein->value * 1000.0f);
    rendererSunState.blindFadeOutMsec = FastRound(r_sunblind_fadeout->value * 1000.0f);

    rendererSunState.glareMinCosAngle = cos((float)(r_sunglare_min_angle->value * R_PI) * R_INV_DEGREES_PER_HALF_TURN);
    rendererSunState.glareMaxCosAngle = cos((float)(r_sunglare_max_angle->value * R_PI) * R_INV_DEGREES_PER_HALF_TURN);
    rendererSunState.glareMaxLighten = r_sunglare_max_lighten->value;
    rendererSunState.glareFadeInMsec = FastRound(r_sunglare_fadein->value * 1000.0f);
    rendererSunState.glareFadeOutMsec = FastRound(r_sunglare_fadeout->value * 1000.0f);
}

/* Source: CoDUOMP.exe 0x00515990..0x00515a10.
 * The Windows
 * instructions prove the 64 KiB stack buffer, 20-name table, save-helper
 * result gate, exact path format, byte count, and FS_WriteFile call. The
 * same-module Mac symbol provides R_SaveSunFromCvars. */
void R_SaveSunFromCvars(const char *sunName)
{
    char buffer[R_SUN_FILE_BUFFER_SIZE];

    if (ri.Com_SaveCvarsToBuffer(rendererSunCvarNames, R_SUN_CVAR_COUNT,
                                 buffer, sizeof(buffer)) != qfalse) {
        ri.FS_WriteFile(va("scripts/%s.sun", sunName), buffer,
                        (int32_t)strlen(buffer));
    }
}

/* Source: CoDUOMP.exe 0x00515a20..0x00515a84.
 * Windows proves
 * the path, read/failure branches, 20-name load-helper call, configuration
 * refresh gate, and unconditional free after a successful read. The
 * same-module Mac symbol provides R_LoadSunThroughCvars. */
void R_LoadSunThroughCvars(const char *sunName)
{
    const char *fileName = va("scripts/%s.sun", sunName);
    char *fileBuffer;

    if (ri.FS_ReadFile(fileName, (void **)&fileBuffer) < 0) {
        ri.Printf(R_PRINT_ALL,
                  "^3WARNING: couldn't load sun file '%s'\n", fileName);
        return;
    }

    if (ri.Com_LoadCvarsFromBuffer(rendererSunCvarNames,
                                   R_SUN_CVAR_COUNT,
                                   fileBuffer, fileName) != qfalse) {
        R_SetSunFromCvars();
    }
    ri.FS_FreeFile(fileBuffer);
}

/* Source: CoDUOMP.exe 0x00515a90..0x00515abd.
 * Evidence: the original executable gap at this range and direct objdump
 * disassembly. The same-module Mac symbol confirms
 * R_SaveSun_f. */
void R_SaveSun_f(void)
{
    if (ri.Cmd_Argc() != 2) {
        ri.Printf(R_PRINT_ALL,
                  "USAGE: r_savesun <sunname>\n"
                  "  sunname must not have an extension\n");
        return;
    }

    R_SaveSunFromCvars(ri.Cmd_Argv(1));
}

/* Source: CoDUOMP.exe 0x00515ac0..0x00515b08.
 * Evidence: the original executable gap at this range and direct objdump
 * disassembly. The machine code proves the argc and r_cheats gates and the
 * tail call to R_LoadSunThroughCvars. R_Register and the same-module Mac
 * symbol confirm R_LoadSun_f. */
void R_LoadSun_f(void)
{
    if (ri.Cmd_Argc() != 2) {
        ri.Printf(R_PRINT_ALL,
                  "USAGE: r_loadsun <sunname>\n"
                  "  sunname must not have an extension\n");
        return;
    }
    if (r_cheats->integer == 0) {
        ri.Printf(R_PRINT_ALL,
                  "You must have cheats enabled to use r_loadsun\n");
        return;
    }

    R_LoadSunThroughCvars(ri.Cmd_Argv(1));
}

/* Source: CoDUOMP.exe 0x00515b10..0x00515bae.
 * Evidence: the original executable gap at this range and direct objdump
 * disassembly. Windows proves all five headings, the 20-entry iteration,
 * eight-character case-insensitive group comparison, conditional blank line,
 * and name/description print. The same-module Mac symbol confirms
 * R_SunHelp_f. */
void R_SunHelp_f(void)
{
    int32_t cvarIndex;

    ri.Printf(R_PRINT_ALL, "\n=== SUN COMMANDS ===\n");
    ri.Printf(R_PRINT_ALL,
              "r_loadsun <sunname> -- loads sun from "
              "'scripts/<sunname>.sun'\n");
    ri.Printf(R_PRINT_ALL,
              "r_savesun <sunname> -- saves sun as "
              "'scripts/<sunname>.sun'\n");
    ri.Printf(R_PRINT_ALL, "\n=== SUN CVARS ===\n");
    ri.Printf(R_PRINT_ALL,
              "(must have r_suntest set to 1 to tweak these values)\n");

    for (cvarIndex = 0;
         cvarIndex < sizeof(rendererSunCvarNames) / sizeof(rendererSunCvarNames[0]);
         ++cvarIndex) {
        if (cvarIndex > 0 &&
            coduo_crt_strnicmp(rendererSunCvarNames[cvarIndex - 1],
                                 rendererSunCvarNames[cvarIndex],
                                 R_SUN_CVAR_GROUP_PREFIX_LENGTH) != 0) {
            ri.Printf(R_PRINT_ALL, "\n");
        }
        ri.Printf(R_PRINT_ALL, "^2%-22s^7 %s\n",
                  rendererSunCvarNames[cvarIndex],
                  rendererSunCvarDescriptions[cvarIndex]);
    }
}

/* Source: CoDUOMP.exe 0x00515bb0..0x00515cc1.
 * The Windows
 * optimizer inlines RB_SelectStorage; the Mac call graph preserves the source
 * helper boundary. */
void RB_DrawSunSprite(void)
{
    if (rendererSunState.spriteShader == NULL)
        return;

    RB_SelectStorage(tr.defaultStorageMode);
    RB_BeginSurface(rendererSunState.spriteShader,
                    R_SUN_SURFACE_VERTEX_COMPONENTS);
    tess.stageIterator = tr.stageIteratorFunc;

    memcpy(tess.xyz, rendererSunState.spriteVertices,
           sizeof(rendererSunState.spriteVertices));

    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][0][0] = 1.0f;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][0][1] = 1.0f;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][1][0] = 0.0f;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][1][1] = 1.0f;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][2][0] = 0.0f;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][2][1] = 0.0f;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][3][0] = 1.0f;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][3][1] = 0.0f;

    tess.vertexCount = 4;
    tess.indexes[0] = 0;
    tess.indexes[1] = 1;
    tess.indexes[2] = 2;
    tess.indexes[3] = 0;
    tess.indexes[4] = 2;
    tess.indexes[5] = 3;
    tess.indexCount = 6;

    RB_EndSurface();
}

/* Source: CoDUOMP.exe 0x00515cd0..0x00515d5f. */
void RB_CalcSunFlare(float sunViewDot)
{
    float fraction;

    if (rendererSunState.flareShader == NULL ||
        sunViewDot <= rendererSunState.flareMinCosAngle) {
        return;
    }

    /* A float local: retail loads the 1.0f constant as a DWORD (0x00515d00)
     * and keeps the quotient on the x87 stack for both uses. */
    if (sunViewDot >= rendererSunState.flareMaxCosAngle)
        fraction = 1.0f;
    else
        fraction = (sunViewDot - rendererSunState.flareMinCosAngle) / (rendererSunState.flareMaxCosAngle - rendererSunState.flareMinCosAngle);

    RB_UpdateSunFlare(rendererSunState.flareShader, rendererSunState.flareMaxAlpha * fraction,
                      rendererSunState.flareMinHalfSize + rendererSunState.flareMaxHalfSize * fraction,
                      rendererSunState.spriteSize, rendererSunState.flareFadeInMsec, rendererSunState.flareFadeOutMsec);
}

/* Source: CoDUOMP.exe 0x00515d60..0x00515ed6.
 * Windows proves
 * the view/sun dot product, initial ten-millisecond step, persistent update
 * time, both angular ramps, visibility scaling, fade directions, persistent
 * fractions, and output scaling. The same-module Mac symbol and ABI prove the
 * float visibility followed by blind/glare output pointers. */
void RB_CalcSunBlind(float sunVisibility, float *blindFraction,
                     float *glareFraction)
{
    int32_t elapsedTime;
    float sunViewDot;
    float fraction;

    if (rendererSunState.lastUpdateTime == 0)
        elapsedTime = R_SUN_INITIAL_UPDATE_MSEC;
    else
        elapsedTime = backEnd.refdef.time - rendererSunState.lastUpdateTime;
    rendererSunState.lastUpdateTime = backEnd.refdef.time;

    sunViewDot = tr.sunDirection[0] * backEnd.viewParms.orientation.axis[0][0] +
                 tr.sunDirection[1] * backEnd.viewParms.orientation.axis[0][1] +
                 tr.sunDirection[2] * backEnd.viewParms.orientation.axis[0][2];

    if (rendererSunState.blindMaxDarken <= 0.0f) {
        *blindFraction = 0.0f;
    } else {
        if (sunViewDot <= rendererSunState.blindMinCosAngle)
            fraction = 0.0f;
        else if (sunViewDot >= rendererSunState.blindMaxCosAngle)
            fraction = 1.0f;
        else
            fraction = (sunViewDot - rendererSunState.blindMinCosAngle) / (rendererSunState.blindMaxCosAngle - rendererSunState.blindMinCosAngle);
        rendererSunState.currentBlindFraction = R_UpdateOverTime(rendererSunState.currentBlindFraction, fraction * sunVisibility,
                                                                 rendererSunState.blindFadeInMsec, rendererSunState.blindFadeOutMsec, elapsedTime);
        *blindFraction = rendererSunState.currentBlindFraction * rendererSunState.blindMaxDarken;
    }

    if (rendererSunState.glareMaxLighten <= 0.0f) {
        *glareFraction = 0.0f;
    } else {
        if (sunViewDot <= rendererSunState.glareMinCosAngle)
            fraction = 0.0f;
        else if (sunViewDot >= rendererSunState.glareMaxCosAngle)
            fraction = 1.0f;
        else
            fraction = (sunViewDot - rendererSunState.glareMinCosAngle) / (rendererSunState.glareMaxCosAngle - rendererSunState.glareMinCosAngle);
        rendererSunState.currentGlareFraction = R_UpdateOverTime(rendererSunState.currentGlareFraction, fraction * sunVisibility,
                                                                 rendererSunState.glareFadeInMsec, rendererSunState.glareFadeOutMsec, elapsedTime);
        *glareFraction = rendererSunState.currentGlareFraction * rendererSunState.glareMaxLighten;
    }
}

/* Source: CoDUOMP.exe 0x00515ee0..0x00515f4c. */
void RB_AddSunEffects(void)
{
    float dot;

    if (!tr.world->sunLight)
        return;

    if (r_suntest->integer)
        R_SetSunFromCvars();

    dot = tr.sunDirection[0] * backEnd.viewParms.orientation.axis[0][0] +
          tr.sunDirection[1] * backEnd.viewParms.orientation.axis[0][1] +
          tr.sunDirection[2] * backEnd.viewParms.orientation.axis[0][2];
    /* Retail 0x00515f58 leaves on test ah,0x41 / jnp: unordered draws. */
    if (dot <= 0)
        return;

    RB_DrawSunSprite();
    RB_CalcSunFlare(dot);
}

/* Source: CoDUOMP.exe 0x00515f50..0x00515f75. */
void RB_DrawSun(void)
{
    shader_t *shader;

    if (r_drawSun->integer == 0)
        return;

    shader = tess.shader;
    RB_AddSunEffects();
    RB_BeginSurface(shader, R_SKY_SURFACE_VERTEX_COMPONENTS);
}

/* Source: CoDUOMP.exe 0x00515f80..0x00515f9e.
 * The same-module Mac R_ClearSun body and its RE_ClearFlares caller prove that
 * only the two persistent fade fractions and their update time are reset. */
void R_ClearSun(void)
{
    rendererSunState.currentBlindFraction = 0.0f;
    rendererSunState.currentGlareFraction = 0.0f;
    rendererSunState.lastUpdateTime = 0;
}

/* Source: CoDUOMP.exe 0x00515fa0..0x00515fb4.
 * Windows proves a zero fill of exactly the complete 156-byte i386 sun state;
 * the same-module Mac R_FlushSun body and RE_LoadWorldMap caller corroborate
 * the full-state ownership. */
void R_FlushSun(void)
{
    Com_Memset(&rendererSunState, 0, sizeof(rendererSunState));
}

/* Source: CoDUOMP.exe 0x00515fc0..0x005161b5.
 * Name and source-level call sequence: exact same-module Mac
 * symbol RB_StageIteratorSky and its call graph.
 *
 * The Windows build inlines RB_DrawSun, R_FogOff, and both GLimp_LogComment
 * file guards; this maintained source restores those existing source helper
 * boundaries.
 * The iterator's portalPass parameter is part of the common stage-iterator
 * signature but is not read by the original body. */
void RB_StageIteratorSky(qboolean portalPass)
{
    shader_t *shader;

    (void)portalPass;

    if (r_fastsky->integer != 0) {
        tess.indexCount = 0;
        RB_DrawSun();
        return;
    }

    if (skyboxportal != 0 &&
        (backEnd.refdef.rdflags & RDF_SKYBOX_PORTAL) == 0) {
        return;
    }

    /* 0x00516019..0x0051603d: the embedded view fog controls the decision
     * when registered. Otherwise only an active world fog can suppress the
     * sky; JLE 0x0051603f makes the no-fog case draw by default. */
    if ((backEnd.viewParms.glFog.registered != qfalse &&
         backEnd.viewParms.glFog.drawSky == qfalse) ||
        (backEnd.viewParms.glFog.registered == qfalse &&
         glfogNum > 0 &&
         glfogsettings[R_FOG_WORLD_VIEW].drawSky == qfalse)) {
        return;
    }

    GLimp_LogComment("--- RB_StageIteratorSky ---\n");
    backEnd.refdef.rdflags |= RDF_DRAWING_SKYBOX;

    RB_ClipSkyPolygons(&tess);
    if (r_showsky->integer != 0)
        qglDepthRange(0.0, 0.0);
    else
        qglDepthRange(1.0, 1.0);

    R_FogOff();

    shader = tess.shader;
    if (shader->skyOuterBox[0] != NULL &&
        shader->skyOuterBox[0] != tr.defaultImage) {
        DrawSkyBox(shader, R_SKY_BOX_OUTER);
    }

    tess.indexCount = 0;
    RB_DrawSun();

    RB_BuildCloudData(&tess);
    if (tess.indexCount != 0)
        tr.stageIteratorFunc(qfalse);

    if (tess.shader->skyInnerBox[0] != NULL &&
        tess.shader->skyInnerBox[0] != tr.defaultImage) {
        DrawSkyBox(tess.shader, R_SKY_BOX_INNER);
    }

    R_FogOn();
    qglDepthRange(0.0, 1.0);
    backEnd.refdef.rdflags &= ~RDF_DRAWING_SKYBOX;
    backEnd.skyRenderedThisView = qtrue;
    GLimp_LogComment("----------\n");
}
#endif
