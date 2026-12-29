#include "reference_static_assert.h"
#include "q_shared.h"

#include "platform/crt_boundary.h"

#include <string.h>


#define COBJMACROS
#include <windows.h>
#include <ddraw.h>

/* Retail defines this GUID in project .rdata (0x0058fcc8, before the four Quake 3
 * DirectInput GUIDs of win_input); its Rich header has no dxguid.lib object. */
const GUID IID_IDirectDraw7 = { 0x15e65ec0, 0x3b9c, 0x11d2, { 0xb9, 0x2f, 0x00, 0x60, 0x97, 0x97, 0xea, 0x5b } };


typedef struct videoMemoryRendererEstimate_s {
    const char *rendererPrefix;
    int32_t memoryMegabytes;
} videoMemoryRendererEstimate_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_system_video_memory, __LINE__, __alignof(videoMemoryRendererEstimate_t) == 4,
               "i386 renderer-memory estimate alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_system_video_memory, __LINE__, offsetof(videoMemoryRendererEstimate_t, rendererPrefix) == 0x00,
               "i386 renderer-memory prefix moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_system_video_memory, __LINE__, offsetof(videoMemoryRendererEstimate_t, memoryMegabytes) == 0x04,
               "i386 renderer-memory estimate moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_system_video_memory, __LINE__, sizeof(videoMemoryRendererEstimate_t) == 0x08,
               "i386 renderer-memory estimate stride changed");

enum {
    WIN_DDRAW_LOCAL_VIDEO_MEMORY = 0x4000,
    WIN_DDRAW_COOPERATIVE_FLAGS = 17,
    WIN_OPENGL_RENDERER_NAME = 0x1f01,
    WIN_OPENGL_PIXEL_FLAGS = 37
};

/* Source: CoDUOMP.exe 0x00469260..0x004692d0.
 * Role name: DirectDrawCreateEx produces IDirectDraw7, whose
 * GetAvailableVidMem method receives DDSCAPS_LOCALVIDMEM.
 * deviceDescription is unused: CoD 1 CoDMP.exe (0x00466190/0x00466240) still pushes it, the enumeration
 * callbacks' lpDriverDescription and Sys_GetVideoMemoryMB's "NULL device"; UO's LTCG drops the dead argument,
 * leaving that literal unreferenced at the head of win_cpu's run (0x0059e8a4). */
static uint32_t Win_GetDirectDrawVideoMemoryBytes(GUID *adapterGuid, const char *deviceDescription)
{
    IDirectDraw7 *directDraw;
    DDSCAPS2 caps;
    DWORD totalBytes;
    DWORD freeBytes;
    HRESULT result;

    result = DirectDrawCreateEx(adapterGuid, (void **)&directDraw,
                                &IID_IDirectDraw7, NULL);
    if (FAILED(result))
        return 0;

    memset(&caps, 0, sizeof(caps));
    caps.dwCaps = WIN_DDRAW_LOCAL_VIDEO_MEMORY;
    result = IDirectDraw7_GetAvailableVidMem(
        directDraw, &caps, &totalBytes, &freeBytes);
    IDirectDraw7_Release(directDraw);
    return SUCCEEDED(result) ? (uint32_t)totalBytes : 0;
}

/* Source: CoDUOMP.exe 0x004692e0..0x00469302. */
static BOOL WINAPI Win_CollectDirectDrawVideoMemory(
    GUID *adapterGuid, LPSTR description, LPSTR name, LPVOID context,
    HMONITOR monitor)
{
    uint32_t *maximumBytes = (uint32_t *)context;
    (void)name;

    if (monitor == NULL) {
        const uint32_t bytes =
            Win_GetDirectDrawVideoMemoryBytes(adapterGuid, description);
        if (*maximumBytes < bytes)
            *maximumBytes = bytes;
    }
    return TRUE;
}

/* Source: CoDUOMP.exe 0x00469310..0x004693e4.
 * This fallback gives IDirectDraw7 a one-pixel dummy window and exclusive
 * fullscreen cooperative level before querying local video memory. */
static uint32_t Win_GetExclusiveDirectDrawVideoMemoryBytes(
    GUID *adapterGuid, const char *deviceDescription)
{
    IDirectDraw7 *directDraw;
    DDSCAPS2 caps;
    DWORD totalBytes;
    DWORD freeBytes;
    HWND window;
    HRESULT result;

    result = DirectDrawCreateEx(adapterGuid, (void **)&directDraw,
                                &IID_IDirectDraw7, NULL);
    if (FAILED(result))
        return 0;

    /* 0x0046932f..0x00469355: DirectDraw is created before the dummy window.
     * Every post-window exit destroys the window before releasing DirectDraw. */
    window = CreateWindowExA(
        0, "static", "dummy", 0, 0, 0, 1, 1,
        NULL, NULL, GetModuleHandleA(NULL), NULL);
    if (window == NULL) {
        IDirectDraw7_Release(directDraw);
        return 0;
    }
    result = IDirectDraw7_SetCooperativeLevel(
        directDraw, window, WIN_DDRAW_COOPERATIVE_FLAGS);
    if (FAILED(result)) {
        DestroyWindow(window);
        IDirectDraw7_Release(directDraw);
        return 0;
    }

    memset(&caps, 0, sizeof(caps));
    caps.dwCaps = WIN_DDRAW_LOCAL_VIDEO_MEMORY;
    result = IDirectDraw7_GetAvailableVidMem(
        directDraw, &caps, &totalBytes, &freeBytes);
    DestroyWindow(window);
    IDirectDraw7_Release(directDraw);
    return SUCCEEDED(result) ? (uint32_t)totalBytes : 0;
}

/* Source: CoDUOMP.exe 0x004693f0..0x0046940a. */
static BOOL WINAPI Win_CollectExclusiveDirectDrawVideoMemory(
    GUID *adapterGuid, LPSTR description, LPSTR name, LPVOID context,
    HMONITOR monitor)
{
    uint32_t *maximumBytes = (uint32_t *)context;
    const uint32_t bytes =
        Win_GetExclusiveDirectDrawVideoMemoryBytes(adapterGuid, description);
    (void)name;
    (void)monitor;

    if (*maximumBytes < bytes)
        *maximumBytes = bytes;
    return TRUE;
}

/* Source: CoDUOMP.exe 0x00469410..0x00469768.
 * Role name: the OpenGL fallback passes GL_RENDERER here, and every table
 * result is shifted left by 20 before returning. Ordering is significant:
 * model-specific prefixes precede their generic family prefix. */
static uint32_t Win_EstimateVideoMemoryBytesFromRenderer(
    const char *renderer)
{
    /* The original constructs all 47 records in its 0x178-byte stack frame at
     * 0x00469427..0x00469714; there is no static estimate table. */
    const videoMemoryRendererEstimate_t estimates[] = {
        {"Radeon 7200", 64},
        {"Radeon 7500", 64},
        {"Radeon 8500", 64},
        {"Radeon 9000", 64},
        {"Radeon 9100", 64},
        {"Radeon 9200", 64},
        {"Radeon 9500", 64},
        {"Radeon 9600", 128},
        {"Radeon 9700", 128},
        {"Radeon 9800", 128},
        {"Radeon", 32},
        {"GeForce 256", 32},
        {"GeForce2 GTS", 32},
        {"GeForce2 MX", 32},
        {"GeForce2", 32},
        {"GeForce3", 64},
        {"GeForce4 420 Go", 64},
        {"GeForce4 4200 Go", 64},
        {"GeForce4 440 Go", 64},
        {"GeForce4 460 Go", 64},
        {"GeForce4 MX 420", 64},
        {"GeForce4 MX 440", 64},
        {"GeForce4 MX 460", 64},
        {"GeForce4 MX", 64},
        {"GeForce4 Ti 4200", 64},
        {"GeForce4 Ti 4400", 128},
        {"GeForce4 Ti 4600", 128},
        {"GeForce4 Ti 4800", 128},
        {"GeForce4", 64},
        {"GeForce FX 5200", 64},
        {"GeForce FX 5600", 128},
        {"GeForce FX 5800 Ultra", 128},
        {"GeForce FX 5800", 128},
        {"GeForce FX 5900 Ultra", 128},
        {"GeForce FX 5900", 128},
        {"Quadro FX 1000", 128},
        {"Quadro FX", 128},
        {"Quadro4 500", 64},
        {"Quadro4 700", 64},
        {"Quadro4 900", 64},
        {"Quadro4", 64},
        {"Quadro2 Pro", 32},
        {"Quadro2 MXR", 32},
        {"Quadro2", 32},
        {"Quadro DCC", 32},
        {"Quadro", 32},
        {"Matrox ICD for Parhelia", 128}
    };

    size_t index;

    for (index = 0;
         index < sizeof(estimates) / sizeof(estimates[0]);
         ++index) {
        const size_t prefixLength = strlen(estimates[index].rendererPrefix);
        if (coduo_crt_strnicmp(
                estimates[index].rendererPrefix, renderer,
                prefixLength) == 0) {
            return (uint32_t)estimates[index].memoryMegabytes * 1024u * 1024u;
        }
    }
    return 0;
}

/* Source: CoDUOMP.exe 0x00469770..0x004698dc.
 * Final Windows fallback: construct a temporary OpenGL context, read
 * GL_RENDERER, and estimate memory through the original 47-entry table. */
static uint32_t Win_GetOpenGLVideoMemoryBytes(void)
{
    typedef HGLRC (WINAPI *wgl_create_context_t)(HDC);
    typedef BOOL (WINAPI *wgl_make_current_t)(HDC, HGLRC);
    typedef BOOL (WINAPI *wgl_delete_context_t)(HGLRC);
    typedef const unsigned char *(WINAPI *gl_get_string_t)(unsigned int);

    HWND hwnd;
    HDC hdc;
    HMODULE lib;
    wgl_create_context_t createContext;
    wgl_make_current_t makeCurrent;
    wgl_delete_context_t deleteContext;
    gl_get_string_t getString;
    PIXELFORMATDESCRIPTOR pfd;
    HGLRC ctx;
    int pixelFormat;
    uint32_t memoryBytes = 0;
    const char *renderer;

    /* Retail checks only the window, DC, library, pixel format and context;
     * it ignores wglMakeCurrent's result, scans the renderer string
     * unchecked and releases the window DC with DeleteDC (0x004698c6). The
     * explicit zero colour and depth requests are retail's byte stores at
     * 0x0046984e..0x00469856. */
    hwnd = CreateWindowExA(0, "static", "dummy", 0, 0, 0, 1, 1, NULL, NULL, GetModuleHandleA(NULL), NULL);
    if (hwnd) {
        hdc = GetDC(hwnd);
        if (hdc) {
            lib = LoadLibraryA("opengl32.dll");
            if (lib) {
                createContext = (wgl_create_context_t)GetProcAddress(lib, "wglCreateContext");
                makeCurrent = (wgl_make_current_t)GetProcAddress(lib, "wglMakeCurrent");
                deleteContext = (wgl_delete_context_t)GetProcAddress(lib, "wglDeleteContext");
                getString = (gl_get_string_t)GetProcAddress(lib, "glGetString");

                memset(&pfd, 0, sizeof(pfd));
                pfd.nSize = sizeof(pfd);
                pfd.nVersion = 1;
                pfd.dwFlags = WIN_OPENGL_PIXEL_FLAGS;
                pfd.iPixelType = PFD_TYPE_RGBA;
                pfd.cColorBits = 0;
                pfd.cDepthBits = 0;

                pixelFormat = ChoosePixelFormat(hdc, &pfd);
                if (pixelFormat) {
                    DescribePixelFormat(hdc, pixelFormat, sizeof(pfd), &pfd);
                    if (SetPixelFormat(hdc, pixelFormat, &pfd)) {
                        ctx = createContext(hdc);
                        if (ctx) {
                            makeCurrent(hdc, ctx);
                            renderer = (const char *)getString(WIN_OPENGL_RENDERER_NAME);
                            memoryBytes = Win_EstimateVideoMemoryBytesFromRenderer(renderer);
                            makeCurrent(NULL, NULL);
                            deleteContext(ctx);
                        }
                    }
                }
                FreeLibrary(lib);
            }
            DeleteDC(hdc);
        }
        DestroyWindow(hwnd);
    }
    return memoryBytes;
}

/* Source: CoDUOMP.exe 0x004698e0..0x00469958.
 *
 * Role name: the result is stored at 0x009cf1e4, printed as video-card MB,
 * and used as sys_vidMB. DirectDraw is tried both directly and through
 * adapter enumeration before the OpenGL renderer-name fallback.
 *
 * The final value is a power-of-two MB bucket. If rounding upward overshoots
 * the measured ceiling by more than 32 MB, the previous bucket is selected. */
int32_t Sys_GetVideoMemoryMB(void)
{
    uint32_t memoryBytes = Win_GetDirectDrawVideoMemoryBytes(NULL, "NULL device");
    uint32_t measuredMegabytes;
    int bucketMegabytes;

    if (memoryBytes == 0) {
        DirectDrawEnumerateExA(Win_CollectDirectDrawVideoMemory,
                               &memoryBytes, 0);
    }
    if (memoryBytes == 0) {
        memoryBytes = Win_GetExclusiveDirectDrawVideoMemoryBytes(NULL, "NULL device");
    }
    if (memoryBytes == 0) {
        DirectDrawEnumerateExA(
            Win_CollectExclusiveDirectDrawVideoMemory, &memoryBytes, 0);
    }
    if (memoryBytes == 0)
        memoryBytes = Win_GetOpenGLVideoMemoryBytes();
    if (memoryBytes == 0)
        return 0;

    measuredMegabytes =
        ((memoryBytes - 1u) >> 20) + 1u;
    bucketMegabytes = 1;
    while (bucketMegabytes < measuredMegabytes)
        bucketMegabytes <<= 1;
    if (bucketMegabytes - measuredMegabytes > 32u)
        bucketMegabytes >>= 1;
    return bucketMegabytes;
}
