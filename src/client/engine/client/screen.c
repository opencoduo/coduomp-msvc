#ifndef SCREEN_C_DECLS
#define SCREEN_C_DECLS
#include "reference_static_assert.h"
#include "cgame.h"
#include "reference_client_crt.h"

#include "cinematic.h"
#include "console.h"
#include "../animation/dobj.h"
#include "qcommon/hunk.h"
#include "../platform/crt_boundary.h"
#include "../renderer/renderer_api.h"
#include "../system_event.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* Exact binary float constants. Semantically these are 1.0f / 640.0f and
 * 1.0f / 480.0f; spelling the stored values directly makes cross-platform
 * rounding independent of constant folding. */
#define SCREEN_SCALE_X 0.0015625000232830644f /* 0x3acccccd */
#define SCREEN_SCALE_Y 0.0020833334419876337f /* 0x3b088889 */
#define SCR_SMALL_TEXT_SCALE \
    0.3333333432674408f /* 0x3eaaaaab, semantically 1/3 */
#define SCR_SMALL_TEXT_ADVANCE 8.0f

enum {
    SCR_DEBUG_GRAPH_SAMPLE_COUNT = 1024,
    SCR_DEBUG_GRAPH_SAMPLE_MASK = SCR_DEBUG_GRAPH_SAMPLE_COUNT - 1,
    SCR_SMALL_TEXT_FONT = 5,
    SCR_SMALL_TEXT_BASELINE_OFFSET = 16,
    SCR_SMALL_TEXT_STYLE = 0,
    CL_CUBEMAP_BASENAME_MAX_LENGTH = 40,
    CL_CUBEMAP_MIN_FACE_SIZE = 4,
    CL_CUBEMAP_MAX_FACE_SIZE = 1024,
    CL_CUBEMAP_FACE_COUNT =
        CUBEMAP_FACE_BACK - CUBEMAP_FACE_UP + 1
};

#define CL_CUBEMAP_DEFAULT_FRESNEL_N0 \
    1.0f
#define CL_CUBEMAP_DEFAULT_FRESNEL_N1 \
    1.3329999446868896f /* exact 0x3faa9fbe; approximately 1.333 */
#define CL_CUBEMAP_MIN_REFRACTION_INDEX \
    1.0f

typedef struct scr_debug_graph_sample_s {
    float value;
    int32_t color; /* Original +0x04; written but never read by CoDUOMP.exe. */
} scr_debug_graph_sample_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_client_screen, __LINE__, __alignof(scr_debug_graph_sample_t) == 4,
               "i386 debug-graph sample alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_screen, __LINE__, offsetof(scr_debug_graph_sample_t, value) == 0x00,
               "original debug-graph value offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_screen, __LINE__, offsetof(scr_debug_graph_sample_t, color) == 0x04,
               "original debug-graph color offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_client_screen, __LINE__, sizeof(scr_debug_graph_sample_t) == 0x08,
               "original debug-graph sample extent");
#endif /* SCREEN_C_DECLS */

#if !defined(SCREEN_C_PIECE) || SCREEN_C_PIECE == 1
/* Quake 3 cl_scrn.c names: their keys give retail cl_scrn group order. */
cvar_t *cl_timegraph;   /* original 0x04957f34 */
cvar_t *cl_debuggraph;  /* original 0x04957f28 */
cvar_t *cl_graphheight; /* original 0x04957f38 */
cvar_t *cl_graphscale;  /* original 0x04957f2c */
cvar_t *cl_graphshift;  /* original 0x04957f30 */
qboolean scr_initialized; /* original 0x04957f3c */
/* Order-chosen placeholders (re-tiled): retail COMMON 0x04957f40..0x04957f5f
 * (0x20 bytes) is unreferenced and lies between cl_scrn's last object (scr_initialized 0x04957f3c, key 725) and
 * cl_parse's entLastVisible 0x04957f60 (CoD 1 has no such extent). No source names are known and the object count is
 * not proven by layout; it is chosen by whole-program numbering (mod 64): with the per-unit q_endian.h statics
 * count replays at the unit's end (trials e1..e8) keep every victim only with eight words (five, the
 * count, loses Com_Meminfo_f and Netchan_Process). Keys 742 < 785 < 848 < 866 < 878 < 934 < 982 < 1008 lay
 * them out in declaration order at the cl_scrn group's tail. */
int32_t scr_unusedFrame;
int32_t scr_unusedRate;
int32_t scr_unusedTotal;
int32_t scr_unusedIndex;
int32_t scr_unusedPad;
int32_t scr_unusedSize;
int32_t scr_unusedWord;
cvar_t *scr_unusedCvar;
/* Original graph ring at 0x008ce9a0 and its cursor at 0x008d09a0. The
 * adjacent dword is the sample color accepted by SCR_DebugGraph; the Win32
 * graph renderer itself only reads the value lane. Quake 3 cl_scrn.c's statics `values` and `current`:
 * retail keeps them in cl_scrn's name-hashed static region in that order. */
static scr_debug_graph_sample_t values[SCR_DEBUG_GRAPH_SAMPLE_COUNT];
static uint32_t current;
/* SCR_UpdateScreen's recursion guard. Com_Error clears it immediately before
 * leaving the current frame through abortframe. */
qboolean scr_updateScreenRecursionGuard = qfalse; /* original 0x0389fcf4 (region 2) */


/* Source: CoDUOMP.exe 0x004196d0..0x00419731.
 * Role name: SCR_DrawNamedPic, matching the equivalent UI-module helper. The
 * original receives name and shader usage in registers, registers the shader,
 * and draws it with full texture coordinates after applying the 640x480
 * virtual-screen scale. No Win32 instruction directly calls the emitted body. */
void SCR_DrawNamedPic(float x, float y, float width, float height,
                      const char *name, int32_t shaderUsage)
{
    int32_t shaderHandle;
    float xScale;
    float yScale;

    shaderHandle = re.RegisterShader(name, shaderUsage);
    xScale = (float)cls.rendererConfig.vidWidth * SCREEN_SCALE_X;
    yScale = (float)cls.rendererConfig.vidHeight * SCREEN_SCALE_Y;
    re.StretchPic(
        x * xScale, y * yScale, width * xScale, height * yScale,
        0.0f, 0.0f, 1.0f, 1.0f, shaderHandle);
}

/* Source: CoDUOMP.exe 0x00419740..0x00419799.
 * Name and signature: exact same-module Mac symbol SCR_AdjustFrom640. */
void SCR_AdjustFrom640(float *x, float *y, float *width, float *height)
{
    const float xScale = (float)cls.rendererConfig.vidWidth * SCREEN_SCALE_X;
    const float yScale = (float)cls.rendererConfig.vidHeight * SCREEN_SCALE_Y;

    if (x != NULL)
        *x *= xScale;
    if (y != NULL)
        *y *= yScale;
    if (width != NULL)
        *width *= xScale;
    if (height != NULL)
        *height *= yScale;
}

/* Source: CoDUOMP.exe 0x004197a0..0x00419808.
 * Name: exact same-module Mac symbol SCR_FillRect. The original carries color
 * in EAX and inlines SCR_AdjustFrom640. */
void SCR_FillRect(float x, float y, float width, float height,
                  const vec4_t color)
{
    float xScale;
    float yScale;

    re.SetColor(color);
    xScale = (float)cls.rendererConfig.vidWidth * SCREEN_SCALE_X;
    yScale = (float)cls.rendererConfig.vidHeight * SCREEN_SCALE_Y;
    re.StretchPic(
        x * xScale, y * yScale, width * xScale, height * yScale,
        0.0f, 0.0f, 0.0f, 0.0f, cls.whiteShader);
    re.SetColor(NULL);
}

/* Source: CoDUOMP.exe 0x00419810..0x00419866.
 * Name: exact same-module Mac symbol SCR_DrawPic. The Windows body inlines
 * SCR_AdjustFrom640 before forwarding to the renderer. */
void SCR_DrawPic(float x, float y, float width, float height,
                 int32_t shaderHandle)
{
    const float xScale =
        (float)cls.rendererConfig.vidWidth * SCREEN_SCALE_X;
    const float yScale =
        (float)cls.rendererConfig.vidHeight * SCREEN_SCALE_Y;

    re.StretchPic(
        x * xScale, y * yScale, width * xScale, height * yScale,
        0.0f, 0.0f, 1.0f, 1.0f, shaderHandle);
}

/* Source: CoDUOMP.exe 0x00419870..0x004198c0.
 * Name and signature: exact same-module Mac symbol SCR_AdjustTo640. MSVC
 * emitted this standalone body even though the live Win32 callers inline it. */
void SCR_AdjustTo640(float *x, float *y, float *height, float *width)
{
    /* Retail recomputes each quotient inside its branch (0x419874..); the
     * third pointer is scaled by the height ratio (0x4198a2). */
    if (x)
        *x = (float)(640.0f / cls.rendererConfig.vidWidth) * *x;
    if (y)
        *y = (float)(480.0f / cls.rendererConfig.vidHeight) * *y;
    if (height)
        *height = (float)(480.0f / cls.rendererConfig.vidHeight) * *height;
    if (width)
        *width = (float)(640.0f / cls.rendererConfig.vidWidth) * *width;
}

/* Source: CoDUOMP.exe 0x004198d0..0x00419970.
 * Name: exact same-module Mac symbol SCR_DrawSmallChar. The original receives
 * character in ECX and x/y on the stack. */
void SCR_DrawSmallChar(int32_t x, int32_t y, int32_t character)
{
    vec4_t color;
    float fx;
    float fy;
    float scale;
    float advance;

    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = 1.0f;
    /* Mac SCR_DrawSmallChar, SCR_DrawSmallStringExt and SCR_DrawConsoleString scale through SCR_AdjustTo640;
     * retail inlines it in all three (0x00419870 has no caller), and the dependency compiles them in the pass
     * after SCR_AdjustTo640's 480/640 pool slots (0.333f and 16.0f at 0x005b9cf8/0x005b9d84). */
    fx = (float)x;
    fy = (float)y + SCR_SMALL_TEXT_BASELINE_OFFSET;
    scale = SCR_SMALL_TEXT_SCALE;
    advance = SCR_SMALL_TEXT_ADVANCE;
    SCR_AdjustTo640(&fx, &fy, &scale, &advance);
    re.TextPaint(fx, fy, SCR_SMALL_TEXT_FONT, scale, color, va("%c", character), advance, 0, SCR_SMALL_TEXT_STYLE);
}

/* Source: CoDUOMP.exe 0x00419980..0x004199e1.
 * Name: exact same-module Mac symbol SCR_DrawSmallStringExt. The Win32 body
 * receives text/color in EAX/ECX and x/y on the stack. */
void SCR_DrawSmallStringExt(int32_t x, int32_t y, const char *text,
                            const vec4_t color)
{
    float fx;
    float fy;
    float scale;
    float advance;

    fx = (float)x;
    fy = (float)y + SCR_SMALL_TEXT_BASELINE_OFFSET;
    scale = SCR_SMALL_TEXT_SCALE;
    advance = SCR_SMALL_TEXT_ADVANCE;
    SCR_AdjustTo640(&fx, &fy, &scale, &advance);
    re.TextPaint(fx, fy, SCR_SMALL_TEXT_FONT, scale, color, text, advance, 0, SCR_SMALL_TEXT_STYLE);
}

/* Source: CoDUOMP.exe 0x004199f0..0x00419a50.
 * Name: exact same-module Mac symbol SCR_DrawConsoleString. The Windows LTCG
 * body carries encodedCount, encodedText, and color in EAX, ECX, and EDX. */
void SCR_DrawConsoleString(int32_t x, int32_t y,
                           const uint16_t *encodedText,
                           int32_t encodedCount, const vec4_t color)
{
    float fx;
    float fy;
    float scale;
    float advance;

    fx = (float)x;
    fy = (float)y + SCR_SMALL_TEXT_BASELINE_OFFSET;
    scale = SCR_SMALL_TEXT_SCALE;
    advance = SCR_SMALL_TEXT_ADVANCE;
    SCR_AdjustTo640(&fx, &fy, &scale, &advance);
    re.TextConsolePaint(fx, fy, SCR_SMALL_TEXT_FONT, scale, color, encodedText, advance, encodedCount,
                                     SCR_SMALL_TEXT_STYLE);
}
#endif

#if !defined(SCREEN_C_PIECE) || SCREEN_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00419b60..0x00419b8b, recovered from an exporter
 * function-boundary gap. Exact same-module Mac symbol SCR_DebugGraph. MSVC
 * also inlines it at 0x0040ca2e..0x0040ca57 and
 * 0x004139f2..0x00413a19; all three instruction sequences prove the two-field
 * ring write and wrapping 1024-entry index. */
void SCR_DebugGraph(float value, int32_t color)
{
    values[current & SCR_DEBUG_GRAPH_SAMPLE_MASK].value = value;
    values[current & SCR_DEBUG_GRAPH_SAMPLE_MASK].color = color;
    current++;
}

/* Source: CoDUOMP.exe 0x00419b90..0x00419ce3.
 * Name and no-argument signature: exact same-module Mac symbol
 * SCR_DrawDebugGraph. */
void SCR_DrawDebugGraph(void)
{
    int32_t a, x, y, w, i, h;
    float v;
    vec4_t color;

    w = cls.rendererConfig.vidWidth;
    x = 0;
    y = cls.rendererConfig.vidHeight;
    CL_LookupColor('0', color);
    re.SetColor(color);
    re.StretchPic(x, y - (float)cl_graphheight->integer, w, cl_graphheight->integer, 0, 0, 0, 0, cls.whiteShader);
    re.SetColor(NULL);

    for (a = 0; a < w; a++) {
        i = (current - 1 - a) & SCR_DEBUG_GRAPH_SAMPLE_MASK;
        v = values[i].value;
        v = v * cl_graphscale->integer + cl_graphshift->integer;
        if (v < 0)
            v += cl_graphheight->integer * (1 - (int32_t)(v / cl_graphheight->integer));
        h = (int32_t)v % cl_graphheight->integer;
        re.StretchPic(x + w - 1 - a, y - h, 1, h, 0, 0, 0, 0, cls.whiteShader);
    }
}

/* Source: CoDUOMP.exe 0x00419cf0..0x00419d7a.
 * Name and no-argument signature: exact same-module Mac symbol SCR_Init. */
void SCR_Init(void)
{
    cl_timegraph = Cvar_Get("timegraph", "0", CVAR_CHEAT);
    cl_debuggraph = Cvar_Get("debuggraph", "0", CVAR_CHEAT);
    cl_graphheight = Cvar_Get("graphheight", "32", CVAR_CHEAT);
    cl_graphscale = Cvar_Get("graphscale", "1", CVAR_CHEAT);
    cl_graphshift = Cvar_Get("graphshift", "0", CVAR_CHEAT);
    scr_initialized = qtrue;
}

/* Source: CoDUOMP.exe 0x00419d80..0x00419f9f.
 * Evidence: the two
 * state-dispatch tables at 0x00419fa0/0x00419fc4.
 * Name and stereo-frame argument: exact same-module Mac symbol
 * SCR_DrawScreenField. */
void SCR_DrawScreenField(stereoFrame_t stereoFrame)
{
    qboolean uiFullscreen;
    vec4_t color;

    re.BeginFrame(stereoFrame);

    /* Retail clears a wider-than-4:3 frame to black outside an active game
     * (0x00419d92..0x00419dfe). */
    if (cls.state != CA_ACTIVE && cls.rendererConfig.vidWidth * 480 > cls.rendererConfig.vidHeight * 640) {
        CL_LookupColor('0', color);
        re.SetColor(color);
        re.StretchPic(0, 0, cls.rendererConfig.vidWidth, cls.rendererConfig.vidHeight, 0, 0, 0, 0,
                                   cls.whiteShader);
        re.SetColor(NULL);
    }

    if (uivm == NULL) {
        Com_DPrintf("draw screen without UI loaded\n");
        return;
    }

    uiFullscreen = (qboolean)VM_Call(uivm, UIVM_IS_FULLSCREEN);

    if (uiFullscreen == qfalse) {
        switch (cls.state) {
        default:
            Com_Error(ERR_FATAL, "\x15" "SCR_DrawScreenField: bad cls.state");
            break;

        case CA_CINEMATIC:
            SCR_DrawCinematic();
            break;

        case CA_LOGO:
            CL_DrawLogo();
            if (cls.state != CA_LOGO)
                return;
            break;

        case CA_DISCONNECTED:
            MSS_StopSounds(0);
            (void)VM_Call(uivm, UIVM_SET_ACTIVE_MENU, UI_MENU_MAIN);
            break;

        case CA_CONNECTING:
        case CA_CHALLENGING:
        case CA_CONNECTED:
            (void)VM_Call(uivm, UIVM_REFRESH, cls.realtime);
            (void)VM_Call(uivm, UIVM_DRAW_CONNECT_SCREEN, qfalse);
            break;

        case CA_LOADING:
        case CA_PRIMED:
            CL_CGameRendering(stereoFrame, qtrue);
            (void)VM_Call(uivm, UIVM_REFRESH, cls.realtime);
            /* 0x00419eca pushes the overlay flag 1 after rendering the
             * loading/primed cgame frame. */
            (void)VM_Call(uivm, UIVM_DRAW_CONNECT_SCREEN, qtrue);
            break;

        case CA_ACTIVE:
            CL_CGameRendering(stereoFrame, qtrue);
            SCR_DrawDemoRecording();
            break;
        }
    } else {
        switch (cls.state) {
        default:
            Com_Error(ERR_FATAL, "\x15" "SCR_DrawScreenField: bad cls.state");
            break;
        case CA_DISCONNECTED:
        case CA_CONNECTING:
        case CA_CHALLENGING:
        case CA_CONNECTED:
        case CA_CINEMATIC:
        case CA_LOGO:
            break;
        case CA_LOADING:
        case CA_PRIMED:
        case CA_ACTIVE:
            CL_CGameRendering(stereoFrame, qfalse);
            break;
        }
    }

    if ((cls.keyCatchers & KEYCATCH_UI) != 0 && uivm) {
        (void)VM_Call(uivm, UIVM_REFRESH, cls.realtime);
    }

    Con_DrawConsole();
    if (cl_debuggraph->integer != 0 ||
        cl_timegraph->integer != 0 ||
        cl_debugMove->integer != 0) {
        SCR_DrawDebugGraph();
    }

    if (net_showprofile->integer != 0)
        Net_DisplayProfile();
}

/* Source: CoDUOMP.exe 0x00419fe0..0x0041a0a6.
 * Name and no-argument signature: exact same-module Mac symbol
 * SCR_UpdateScreen. The Windows loading-state path directly pumps platform
 * events before testing the screen guards. */
void SCR_UpdateScreen(void)
{
    if (cls.state == CA_LOADING)
        Sys_LoadingKeepAlive();

    if (scr_initialized == qfalse ||
        scr_updateScreenRecursionGuard != qfalse) {
        return;
    }

    scr_updateScreenRecursionGuard = qtrue;
    if (cls.state == CA_ACTIVE) {
        com_skelTimeStamp =
            (int32_t)((uint32_t)com_skelTimeStamp + 1u);
        if (com_skelTimeStamp == 0)
            com_skelTimeStamp = 1;
        cl_frameRunning = qtrue;
    }

    if (cls.rendererConfig.stereoEnabled != qfalse) {
        SCR_DrawScreenField(STEREO_LEFT);
        SCR_DrawScreenField(STEREO_RIGHT);
    } else {
        SCR_DrawScreenField(STEREO_CENTER);
    }

    if (com_speeds->integer != 0) {
        re.EndFrame(
            &time_frontend, &time_backend);
    } else {
        re.EndFrame(NULL, NULL);
    }


    if (cls.state == CA_ACTIVE) {
        cl_frameRunning = qfalse;
        Hunk_ClearTempMemory();
    }
    scr_updateScreenRecursionGuard = qfalse;
}

/* Source: CoDUOMP.exe 0x0041a0b0..0x0041a119.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_CubemapShotUsage. */
void CL_CubemapShotUsage(void)
{
    Com_Printf(
        "Syntax: cubemapShot size basefilename "
        "[water r0 g0 b0 r90 g90 b90 | fresnel n0 n1]\n");
    Com_Printf("size must be a power of 2 >= 4 and <= 1024\n");
    Com_Printf(
        "screenshots will be written to 'env/basefilename_*.tga'\n");
    Com_Printf("basefilename must not exceed %i chars\n",
               CL_CUBEMAP_BASENAME_MAX_LENGTH);
    Com_Printf(
        "If 'water' is specified, a diffuse water color cubemap is "
        "generated using local lighting.\n");
    Com_Printf(
        "The water has the given colors at the given angles, and blends "
        "between them in the middle.\n");
    Com_Printf(
        "If 'fresnel' is specified, the alpha channel of the cubemap "
        "contains the reflection factor.\n");
    Com_Printf(
        "n0 and n1 are the index of refraction of the 'air' and 'water' "
        "surfaces, respectively.\n");
    Com_Printf(
        "The index of refraction must always be 1 or greater.\n");
    Com_Printf(
        "This is always calculated, and defaults to air-water interface "
        "(n0 = 1, n1 = 1.333).\n");
}

/* Source: CoDUOMP.exe 0x0041a120..0x0041a12e.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_UpdateScreen_f. */
void CL_UpdateScreen_f(void)
{
    if (cls.state == CA_LOADING)
        SCR_UpdateScreen();
}

/* Source: CoDUOMP.exe 0x005c49a0..0x005c49b8. The pointer order is consumed
 * with public cubemap face values 1..6. */
/* Retail keeps the pointer table in writable .data. Defined just before its
 * user: retail emits "_up".."_bk" between CL_CubemapShotUsage's and
 * CL_CubemapShot_f's literals (0x00595130..0x00595144). */
const char *cl_cubemapFaceSuffixes[CL_CUBEMAP_FACE_COUNT] = {
        "_up", "_dn", "_lf", "_rt", "_ft", "_bk"
    };

/* Source: CoDUOMP.exe 0x0041a130..0x0041a45a.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_CubemapShot_f. The renderer export slots and direct Mac call sequence
 * prove the water/fresnel argument layouts and the six face passes. */
void CL_CubemapShot_f(void)
{
    float fresnelN0 = CL_CUBEMAP_DEFAULT_FRESNEL_N0;
    float fresnelN1 = CL_CUBEMAP_DEFAULT_FRESNEL_N1;
    cvar_t *cheats;
    /* The original 64-byte local occupies 0x40 bytes immediately below the
     * stack cookie; the smaller command limit leaves room for the suffix. */
    char baseFilename[MAX_QPATH];
    int32_t faceSize;
    int32_t faceIndex;

    cheats = Cvar_Get("sv_cheats", "0", CVAR_SYSTEMINFO | CVAR_ROM);
    if (cheats->integer == 0) {
        Com_Printf("Must have cheats enabled to use this command\n");
        return;
    }
    if (cgvm == NULL) {
        Com_Printf("must be in a map to use this command\n");
        return;
    }

    if (Cmd_Argc() < 3 ||
        strlen(Cmd_Argv(2)) >
            (size_t)CL_CUBEMAP_BASENAME_MAX_LENGTH) {
        CL_CubemapShotUsage();
        return;
    }

    strcpy(baseFilename, Cmd_Argv(2));

    faceSize = coduo_crt_atoi(Cmd_Argv(1));
    if (faceSize < CL_CUBEMAP_MIN_FACE_SIZE ||
        faceSize > CL_CUBEMAP_MAX_FACE_SIZE ||
        (faceSize & (faceSize - 1)) != 0) {
        CL_CubemapShotUsage();
        return;
    }

    if (Cmd_Argc() == 10) {
        vec3_t horizonColor;
        vec3_t zenithColor;

        if (coduo_crt_stricmp(Cmd_Argv(3), "water") != 0) {
            CL_CubemapShotUsage();
            return;
        }

        horizonColor[0] = (float)coduo_compat_atof(Cmd_Argv(4));
        horizonColor[1] = (float)coduo_compat_atof(Cmd_Argv(5));
        horizonColor[2] = (float)coduo_compat_atof(Cmd_Argv(6));
        zenithColor[0] = (float)coduo_compat_atof(Cmd_Argv(7));
        zenithColor[1] = (float)coduo_compat_atof(Cmd_Argv(8));
        zenithColor[2] = (float)coduo_compat_atof(Cmd_Argv(9));

        for (faceIndex = CUBEMAP_FACE_UP;
             faceIndex <= CUBEMAP_FACE_BACK; ++faceIndex) {
            const cubemap_face_t face =
                (cubemap_face_t)faceIndex;
            re.CubemapWaterShot(
                va("env/%s%s.tga", baseFilename,
                   cl_cubemapFaceSuffixes[
                       faceIndex - CUBEMAP_FACE_UP]),
                faceSize, face, horizonColor, zenithColor);
        }
        return;
    }

    if (Cmd_Argc() == 6) {
        if (coduo_crt_stricmp(Cmd_Argv(3), "fresnel") != 0) {
            CL_CubemapShotUsage();
            return;
        }
        fresnelN0 = (float)coduo_compat_atof(Cmd_Argv(4));
        fresnelN1 = (float)coduo_compat_atof(Cmd_Argv(5));
        if (fresnelN0 < CL_CUBEMAP_MIN_REFRACTION_INDEX ||
            fresnelN1 < CL_CUBEMAP_MIN_REFRACTION_INDEX) {
            CL_CubemapShotUsage();
            return;
        }
    } else if (Cmd_Argc() != 3) {
        CL_CubemapShotUsage();
        return;
    }

    com_skelTimeStamp =
        (int32_t)((uint32_t)com_skelTimeStamp + 1u);
    if (com_skelTimeStamp == 0)
        com_skelTimeStamp = 1;
    cl_frameRunning = qtrue;

    for (faceIndex = CUBEMAP_FACE_UP;
         faceIndex <= CUBEMAP_FACE_BACK; ++faceIndex) {
        const cubemap_face_t face =
            (cubemap_face_t)faceIndex;

        re.BeginFrame(STEREO_CENTER);
        (void)VM_Call(cgvm, CGVM_DRAW_ACTIVE_FRAME, cl.serverTime, STEREO_CENTER, clc.demoPlayback, face, faceSize, qtrue);
        re.EndFrame(NULL, NULL);
        re.CubemapShot(
            va("env/%s%s.tga", baseFilename,
               cl_cubemapFaceSuffixes[
                   faceIndex - CUBEMAP_FACE_UP]),
            faceSize, face, fresnelN0, fresnelN1);
    }

    cl_frameRunning = qfalse;
    Hunk_ClearTempMemory();
}
#endif
