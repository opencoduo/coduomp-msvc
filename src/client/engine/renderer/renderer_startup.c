#ifndef RENDERER_STARTUP_C_DECLS
#define RENDERER_STARTUP_C_DECLS
#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"
#include "renderer_cvars.h"
#include "../animation/dobj.h"

#include <math.h>
#include <stdint.h>
#include <string.h>

enum {
    R_WAVE_TABLE_SIZE = 1024,
    R_WAVE_TABLE_HALF = 512,
    R_WAVE_TABLE_QUARTER = 256,
    R_IMAGE_HASH_SIZE = 4096,
    R_MIN_POLYS = 4096,
    R_MIN_POLY_VERTS = 16384,
    R_DIFFUSE_SUN_QUALITY_MIN = 0,
    R_DIFFUSE_SUN_QUALITY_MAX = 2,
    R_DIFFUSE_SUN_STEPS_MIN = 1,
    R_DIFFUSE_SUN_STEPS_MAX = 5
};

/* Exact single-precision constants loaded by the Windows x87 sequence. Their
 * mathematical forms are pi, 1/1024, and 1/256. Keeping the
 * binary values explicit prevents host headers from selecting a different pi
 * approximation. */
#define R_PI_F                  3.1415927410125732f     /* 0x40490fdb */
#define DEG2RAD(a)              (((a) * R_PI_F) / 180.0F)
#define R_INV_WAVE_TABLE_F      0.0009765625f           /* 0x3a800000 */
#define R_INV_WAVE_QUARTER_F    0.00390625f             /* 0x3b800000 */
#define R_DIFFUSE_SUN_HALF_WEIGHT 0.5f                   /* 0x3f000000 */
/* Declarations for objects defined in a later piece of this file. */
extern trGlobals_t tr;
extern glconfig_t glConfig;

#endif /* RENDERER_STARTUP_C_DECLS */

#if !defined(RENDERER_STARTUP_C_PIECE) || RENDERER_STARTUP_C_PIECE == 1
/* Original renderer GL state/config objects at 0x04899e80 and 0x0489a020.
 * Their relative Windows addresses are not a native-layout requirement. */
glstate_t glState;               /* 0x04899e80 */
glconfig_t glConfig;             /* 0x0489a020 */
int32_t max_polys;
int32_t max_polyverts;

/* rendererTextureMinFilter and rendererTextureMagFilter are defined with the tr_image unit's texture modes; the
 * image hash and gamma tables are tr_image file statics (renderer_image.c). */


/* Source: CoDUOMP.exe 0x004c4de0..0x004c507a.
 * Name and the source-level subsystem calls are corroborated by the exact
 * same-module Mac R_Init symbol. Windows instructions remain authoritative:
 * they prove all clear spans, table values, allocation sizes, call order,
 * model registration, GL error handling, and final state writes below. */
void R_Init(void)
{
    size_t backendAllocationSize;
    uint32_t glError;
    int32_t waveIndex;

    ri.Printf(R_PRINT_ALL, "----- R_Init -----\n");

    /* 0x004c4df1..0x004c4dfd clears 0x04885020..0x04898bf7 in one span:
     * tr, including its trailing debug state. */
    memset(&tr, 0, sizeof(tr));
    memset(&backEnd, 0, sizeof(backEnd));
    memset(&tess, 0, sizeof(tess));

    Swap_Init();

    if (((uintptr_t)tess.xyz & 15U) != 0U)
        Com_Printf("WARNING: tess.xyz not 16 byte aligned\n");

    memset(tess.constantColor255, 0xff, sizeof(tess.constantColor255));

    /* 0x004c4e50..0x004c4ef4: plain float table arithmetic. The Quake III
     * DEG2RAD division keeps three separate multiplies (360/1024, pi, 1/180);
     * the inverse sawtooth reuses the stored sawtooth value. */
    for (waveIndex = 0; waveIndex < R_WAVE_TABLE_SIZE; ++waveIndex) {
        tr.sinTable[waveIndex] = sin(DEG2RAD(waveIndex * 360.0f / (float)R_WAVE_TABLE_SIZE));
        tr.squareTable[waveIndex] = (waveIndex < R_WAVE_TABLE_HALF) ? 1.0f : -1.0f;
        tr.sawToothTable[waveIndex] = (float)waveIndex * R_INV_WAVE_TABLE_F;
        tr.inverseSawToothTable[waveIndex] = 1.0f - tr.sawToothTable[waveIndex];

        if (waveIndex < R_WAVE_TABLE_HALF) {
            if (waveIndex < R_WAVE_TABLE_QUARTER)
                tr.triangleTable[waveIndex] = (float)waveIndex * R_INV_WAVE_QUARTER_F;
            else
                tr.triangleTable[waveIndex] = 1.0f - tr.triangleTable[waveIndex - R_WAVE_TABLE_QUARTER];
        } else {
            tr.triangleTable[waveIndex] = -tr.triangleTable[waveIndex - R_WAVE_TABLE_HALF];
        }
    }

    Com_NoiseInit();
    R_Register();

    max_polys = r_maxpolys->integer;
    if (max_polys < R_MIN_POLYS)
        max_polys = R_MIN_POLYS;

    max_polyverts = r_maxpolyverts->integer;
    if (max_polyverts < R_MIN_POLY_VERTS)
        max_polyverts = R_MIN_POLY_VERTS;

    backendAllocationSize =
        sizeof(*backEndData) +
        (size_t)max_polys * sizeof(srfPoly_t) +
        (size_t)max_polyverts * sizeof(polyVert_t);
    backEndData = ri.Hunk_Alloc(backendAllocationSize);
    backEndData->commands.used = 0;

    /* The Windows build emits the startup frame-state reset inline. The ten
     * stores are exact at 0x004c4f62..0x004c4f9d. */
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

    InitOpenGL();
    R_InitAllocators();

    /* Same-module Mac R_InitImages, emitted inline by the Windows compiler. */
    R_InitImages();

    R_InitVertexPrograms();
    R_InitShaders();
    R_ModelInit();
    R_InitFreeType();
    R_SetHwLightGlobals();
    R_ClearLightVisCache();

    glError = qglGetError();
    if (glError != 0)
        ri.Printf(R_PRINT_ALL, "glGetError() = 0x%x\n", glError);

    R_InitDebug();
    XModelSetOptimize(qfalse);

    /* Same-module Mac R_InitWater, emitted inline by the Windows compiler. */
    R_InitWater();

    ri.Printf(R_PRINT_ALL, "----- finished R_Init -----\n");
}
#endif

#if !defined(RENDERER_STARTUP_C_PIECE) || RENDERER_STARTUP_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004c50e0..0x004c5223.
 * Name, destroyWindow argument, and subsystem names are corroborated by the
 * exact same-module Mac RE_Shutdown symbol. The Windows calls and registered
 * gate independently prove the command removal and teardown order. */
void RE_Shutdown(qboolean destroyWindow)
{
    ri.Printf(R_PRINT_ALL, "RE_Shutdown( %i )\n", destroyWindow);

    ri.Cmd_RemoveCommand("modellist");
    ri.Cmd_RemoveCommand("screenshotJPEG");
    ri.Cmd_RemoveCommand("screenshot");
    ri.Cmd_RemoveCommand("imagelist");
    ri.Cmd_RemoveCommand("shaderlist");
    ri.Cmd_RemoveCommand("skinlist");
    ri.Cmd_RemoveCommand("gfxinfo");
    ri.Cmd_RemoveCommand("modelist");
    ri.Cmd_RemoveCommand("shaderstate");
    ri.Cmd_RemoveCommand("taginfo");
    ri.Cmd_RemoveCommand("cropimages");
    ri.Cmd_RemoveCommand("r_meminfo");
    ri.Cmd_RemoveCommand("r_vc_stats");
    ri.Cmd_RemoveCommand("r_smc_stats");
    ri.Cmd_RemoveCommand("r_smc_flush");
    ri.Cmd_RemoveCommand("r_loadsun");
    ri.Cmd_RemoveCommand("r_savesun");
    ri.Cmd_RemoveCommand("r_sunhelp");
    ri.Cmd_RemoveCommand("r_vbo_refresh");

    if (tr.registered != qfalse) {
        R_DeleteTextures();
        R_DeleteVertexPrograms();
        R_DeleteFragmentShaders();
        R_DeleteBuffersARB();
    }

    R_SaveLightVisHistory();
    R_DoneFreeType();
    R_ShutdownAllocators();
    R_ShutdownStaticModels();

    if (destroyWindow != qfalse) {
        GLimp_Shutdown();
    }

    R_ShutdownDebug();
    tr.registered = qfalse;
}

/* Source: CoDUOMP.exe 0x004c5230..0x004c527d, exporter-gap recovery.
 * Exact same-module Mac symbol RE_EndRegistration supplies the three source
 * calls. Windows emits R_SyncRenderThread and Sys_LowPhysicalMemory inline:
 * the latter compares the MB-valued detected-memory global with the
 * 96-MiB byte constant before the tail jump to RB_ShowImages. */
void RE_EndRegistration(void)
{
    R_SyncRenderThread();
    if (Sys_LowPhysicalMemory() == qfalse)
        RB_ShowImages();
}
#endif

#if !defined(RENDERER_STARTUP_C_PIECE) || RENDERER_STARTUP_C_PIECE == 3
/* R_ClearLightVisCache storage: tr_lightvis file statics (region 1 0x00d92e9c, 0x00d92ea0, 0x00d92fb8,
 * 0x00d92fbc; the typed 2 MiB cache at 0x00d92fc0). R_GetCachedVisibility proves each statistic's role and
 * the cache's 8192x32x8 layout. Names chosen for region-1 key order (no source names known). */
static int32_t rendererLightVisMaxAssoc;
static int32_t rendererLightVisFilledEntryCount;
static int32_t rendererLightVisFlushedEntryCount;
static int32_t rendererLightVisRuntimeCount;
static renderer_light_vis_cache_entry_t
    rendererLightVisCache[R_LIGHT_VIS_BUCKET_COUNT]
                         [R_LIGHT_VIS_ENTRIES_PER_BUCKET];

/* Source: CoDUOMP.exe 0x004c55b0..0x004c55d4.
 * Name: same-module Mac symbol R_ClearLightVisCache. The standalone Windows
 * body clears the complete 2 MiB byte cache and the two discontiguous pairs
 * of control words. The compiler emits the same source operation inline in
 * R_Init at 0x004c5012..0x004c5037. */
void R_ClearLightVisCache(void)
{
    memset(rendererLightVisCache, 0, sizeof(rendererLightVisCache));
    rendererLightVisMaxAssoc = 0;
    rendererLightVisFilledEntryCount = 0;
    rendererLightVisFlushedEntryCount = 0;
    rendererLightVisRuntimeCount = 0;
}

/* Source: CoDUOMP.exe 0x004c55e0..0x004c56a7.
 * Name: same-module Mac symbol R_SetHwLightGlobals. R_Register's exact
 * Cvar_Get return stores prove all three cvar identities. The four destination
 * addresses are tr +0xa9c..+0xaa8; their roles are independently confirmed by
 * the diffuse-sun sampling and entity-light selection consumers. */
void R_SetHwLightGlobals(void)
{
    tr.diffuseSunQuality = r_diffuseSunQuality->integer;
    if (tr.diffuseSunQuality < R_DIFFUSE_SUN_QUALITY_MIN)
        tr.diffuseSunQuality = R_DIFFUSE_SUN_QUALITY_MIN;
    else if (tr.diffuseSunQuality > R_DIFFUSE_SUN_QUALITY_MAX)
        tr.diffuseSunQuality = R_DIFFUSE_SUN_QUALITY_MAX;

    tr.diffuseSunSteps = r_diffuseSunSteps->integer;
    if (tr.diffuseSunSteps < R_DIFFUSE_SUN_STEPS_MIN)
        tr.diffuseSunSteps = R_DIFFUSE_SUN_STEPS_MIN;
    else if (tr.diffuseSunSteps > R_DIFFUSE_SUN_STEPS_MAX)
        tr.diffuseSunSteps = R_DIFFUSE_SUN_STEPS_MAX;

    tr.diffuseSunSampleScale =
        R_DIFFUSE_SUN_HALF_WEIGHT /
        (float)(tr.diffuseSunSteps * tr.diffuseSunSteps);

    tr.maxEntityLights = r_maxEntLights->integer;
    if (tr.maxEntityLights < tr.diffuseSunQuality + 1)
        tr.maxEntityLights = tr.diffuseSunQuality + 1;
    if (tr.maxEntityLights > glConfig.maxLights)
        tr.maxEntityLights = glConfig.maxLights;

    if (r_diffuseSunSteps->modified != qfalse) {
        r_diffuseSunSteps->modified = qfalse;
        R_ClearLightVisCache();
    }
}
#endif
