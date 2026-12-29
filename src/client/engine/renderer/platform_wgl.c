#ifndef PLATFORM_WGL_C_DECLS
#define PLATFORM_WGL_C_DECLS
#include "reference_static_assert.h"
#include "backend.h"

#include "reference_client_crt.h"
#include "gl_api.h"
#include "gl_debug.h"
#include "platform_gamma.h"
#include "wgl_debug.h"
#include "../server/server.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../system_console.h"
#include "../system_input.h"
#include "../system_localization.h"
#include "../system_platform.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

enum renderer_pixel_format_flag_e {
    R_PFD_DOUBLEBUFFER = 0x00000001,
    R_PFD_STEREO = 0x00000002,
    R_PFD_DRAW_TO_WINDOW = 0x00000004,
    R_PFD_SUPPORT_OPENGL = 0x00000020,
    R_PFD_GENERIC_FORMAT = 0x00000040,
    R_PFD_GENERIC_ACCELERATED = 0x00001000
};

enum {
    R_PFD_TYPE_RGBA = 0,
    R_PFD_MAIN_PLANE = 0,
    R_MAX_PIXEL_FORMATS = 1024,
    R_MIN_DEPTH_BITS = 15,
    R_MIN_STENCIL_BITS = 4,
    R_MIN_ACCEPTABLE_COLOR_BITS = 15,
    R_BASE_COLOR_BITS = 16,
    R_HIGH_QUALITY_DEPTH_BITS = 24,
    R_DESKTOP_COLOR_WARNING_BITS = 24,
    R_WINDOW_ICON_RESOURCE = 133,
    R_AUTOCONFIG_MAX_CVARS = 1024,
    R_AUTOCONFIG_VALUE_SIZE = 64
};


typedef enum renderer_display_change_result_e {
    R_DISPLAY_CHANGE_BAD_PARAMETER = -5,
    R_DISPLAY_CHANGE_BAD_FLAGS = -4,
    R_DISPLAY_CHANGE_NOT_UPDATED = -3,
    R_DISPLAY_CHANGE_BAD_MODE = -2,
    R_DISPLAY_CHANGE_FAILED = -1,
    R_DISPLAY_CHANGE_RESTART_REQUIRED = 1
} renderer_display_change_result_t;

/* Retail 0x004f4555 and 0x004f467c/0x004f4681 use the pooled literal also
 * compared by RestoreGammaWindowState (0x0058e638). */
#define WINDOW_CLASS_NAME "CoD:United Offensive Multiplayer"
#endif /* PLATFORM_WGL_C_DECLS */

#if !defined(PLATFORM_WGL_C_PIECE) || PLATFORM_WGL_C_PIECE == 1
cvar_t *r_allowSoftwareGL;
glwstate_t glw_state;
/* Order-chosen placeholder: retail COMMON 0x03982708 is an unreferenced word directly after glw_state
 * (0x039826e0..0x03982707, key 879) and before tr_flares' r_activeFlares 0x0398270c; the name's key (918) puts it at the
 * win_glimp group's tail. No source name is known. */
int32_t glw_unusedWord;

/* Source: CoDUOMP.exe 0x004f3c30..0x004f3c6e.
 * Name: Quake III GLW_StartDriverAndSetMode, confirmed by its GLW_SetMode
 * call and the "...WARNING: fullscreen unavailable in this mode" / "could not
 * set the given mode (%d)" strings (0x005b18b8, 0x005b1888). Retail keeps
 * this body unreferenced: its only caller, GLW_LoadOpenGL 0x004f65d0,
 * inlines it (LTCG register arguments: driver EDX, mode ESI, colorbits ECX,
 * fullscreen EAX). */
qboolean GLW_StartDriverAndSetMode(const char *drivername, int mode, int colorbits, qboolean cdsFullscreen)
{
    renderer_mode_set_result_t err;

    err = GLW_SetMode(drivername, mode, colorbits, cdsFullscreen);
    switch (err) {
    case R_MODE_SET_FULLSCREEN_UNAVAILABLE:
        ri.Printf(R_PRINT_ALL, "...WARNING: fullscreen unavailable in this mode\n");
        return qfalse;
    case R_MODE_SET_INVALID:
        ri.Printf(R_PRINT_ALL, "...WARNING: could not set the given mode (%d)\n", mode);
        return qfalse;
    default:
        break;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004f3c70..0x004f3f90.
 * Name: the function identifies itself in its diagnostic strings. The local
 * array is indexed by the one-based GDI pixel-format number; element zero is
 * the scratch descriptor used by the initial count query. */
int32_t GLW_ChoosePFD(
    renderer_wgl_device_context_t deviceContext,
    renderer_pixel_format_descriptor_t *preferred)
{
    renderer_pixel_format_descriptor_t formats[R_MAX_PIXEL_FORMATS + 1];
    int32_t formatCount;
    int32_t index;
    int32_t selected = 0;

    ri.Printf(R_PRINT_ALL, "...GLW_ChoosePFD( %d, %d, %d )\n",
              preferred->cColorBits, preferred->cDepthBits,
              preferred->cStencilBits);

    /* count number of PFDs */
    formatCount = DescribePixelFormat(
        (HDC)deviceContext, 1, sizeof(formats[0]), &formats[0]);
    if (formatCount > R_MAX_PIXEL_FORMATS) {
        ri.Printf(R_PRINT_WARNING,
                  "...numPFDs > MAX_PFDS (%d > %d)\n",
                  formatCount, R_MAX_PIXEL_FORMATS);
        formatCount = R_MAX_PIXEL_FORMATS;
    }

    ri.Printf(R_PRINT_ALL, "...%d PFDs found\n", formatCount - 1);

    /* grab information */
    for (index = 1; index <= formatCount; index++) {
        DescribePixelFormat(
            (HDC)deviceContext, index, sizeof(formats[index]),
            &formats[index]);
    }

    /* look for a best match */
    for (index = 1; index <= formatCount; index++) {
        /* make sure this has hardware acceleration */
        if ((formats[index].dwFlags & R_PFD_GENERIC_FORMAT) != 0) {
            if (!r_allowSoftwareGL->integer) {
                if (r_verbose->integer) {
                    ri.Printf(R_PRINT_ALL,
                              "...PFD %d rejected, software acceleration\n",
                              index);
                }
                continue;
            }
        }

        if (r_verbose->integer) {
            ri.Printf(R_PRINT_ALL,
                      "ChoosePFD: format %i: %i color %i depth %i stencil\n",
                      index, formats[index].cColorBits,
                      formats[index].cDepthBits, formats[index].cStencilBits);
        }

        /* verify pixel type */
        if (formats[index].iPixelType != R_PFD_TYPE_RGBA) {
            if (r_verbose->integer) {
                ri.Printf(R_PRINT_ALL,
                          "...PFD %d rejected, not RGBA\n", index);
            }
            continue;
        }

        /* verify proper flags */
        if (((formats[index].dwFlags & preferred->dwFlags) & preferred->dwFlags) != preferred->dwFlags) {
            if (r_verbose->integer) {
                ri.Printf(R_PRINT_ALL,
                          "...PFD %d rejected, improper flags (%x instead of %x)\n",
                          index, formats[index].dwFlags, preferred->dwFlags);
            }
            continue;
        }

        /* verify enough bits */
        if (formats[index].cDepthBits < R_MIN_DEPTH_BITS) {
            if (r_verbose->integer) {
                ri.Printf(R_PRINT_ALL,
                          "...PFD %d rejected, insufficient depth bits (%d instead of %d)\n",
                          index, formats[index].cDepthBits, preferred->cDepthBits);
            }
            continue;
        }
        if ((formats[index].cStencilBits < R_MIN_STENCIL_BITS) && (preferred->cStencilBits > 0)) {
            if (r_verbose->integer) {
                ri.Printf(R_PRINT_ALL,
                          "...PFD %d rejected, insufficient stencil bits (%d instead of %d)\n",
                          index, formats[index].cStencilBits, preferred->cStencilBits);
            }
            continue;
        }

        /* selection criteria (in order of priority): PFD_STEREO, colorBits,
         * depthBits, stencilBits */
        if (selected) {
            /* check stereo */
            if ((formats[index].dwFlags & R_PFD_STEREO) && !(formats[selected].dwFlags & R_PFD_STEREO) && (preferred->dwFlags & R_PFD_STEREO)) {
                selected = index;
                continue;
            }

            if (!(formats[index].dwFlags & R_PFD_STEREO) && (formats[selected].dwFlags & R_PFD_STEREO) && (preferred->dwFlags & R_PFD_STEREO)) {
                selected = index;
                continue;
            }

            /* check color */
            if (formats[selected].cColorBits != preferred->cColorBits) {
                /* prefer perfect match */
                if (formats[index].cColorBits == preferred->cColorBits) {
                    selected = index;
                    continue;
                }
                /* otherwise if this PFD has more bits than our best, use it */
                else if (formats[index].cColorBits > formats[selected].cColorBits) {
                    selected = index;
                    continue;
                }
            }

            /* check depth */
            if (formats[selected].cDepthBits != preferred->cDepthBits) {
                /* prefer perfect match */
                if (formats[index].cDepthBits == preferred->cDepthBits) {
                    selected = index;
                    continue;
                }
                /* otherwise if this PFD has more bits than our best, use it */
                else if (formats[index].cDepthBits > formats[selected].cDepthBits) {
                    selected = index;
                    continue;
                }
            }

            /* check stencil */
            if (formats[selected].cStencilBits != preferred->cStencilBits) {
                /* prefer perfect match */
                if (formats[index].cStencilBits == preferred->cStencilBits) {
                    selected = index;
                    continue;
                }
                /* otherwise if this PFD has more bits than our best, use it */
                else if ((formats[index].cStencilBits > formats[selected].cStencilBits) && (preferred->cStencilBits > 0)) {
                    selected = index;
                    continue;
                }
            }
        } else {
            selected = index;
        }
    }

    if (!selected)
        return 0;

    if ((formats[selected].dwFlags & R_PFD_GENERIC_FORMAT) != 0) {
        if (!r_allowSoftwareGL->integer) {
            ri.Printf(R_PRINT_ALL, "...no hardware acceleration found\n");
            return 0;
        } else {
            ri.Printf(R_PRINT_ALL, "...using software emulation\n");
        }
    } else if (formats[selected].dwFlags & R_PFD_GENERIC_ACCELERATED) {
        ri.Printf(R_PRINT_ALL, "...MCD acceleration found\n");
    } else {
        ri.Printf(R_PRINT_ALL, "...hardware acceleration found\n");
    }

    *preferred = formats[selected];

    return selected;
}

/* Source: CoDUOMP.exe 0x004f3fa0..0x004f4079.
 * Provisional role name: the following GLW_ChoosePFD call receives the exact
 * 40-byte descriptor built here. Every otherwise-unused descriptor field is
 * explicitly zeroed by the original instructions. */
void GLW_BuildPFD(renderer_pixel_format_descriptor_t *descriptor,
                  int32_t colorBits, int32_t depthBits,
                  int32_t stencilBits, qboolean stereo)
{
    renderer_pixel_format_descriptor_t preferred = {
        sizeof(renderer_pixel_format_descriptor_t), /* size of this pfd */
        1,                                          /* version number */
        R_PFD_DRAW_TO_WINDOW |                      /* support window */
        R_PFD_SUPPORT_OPENGL |                      /* support OpenGL */
        R_PFD_DOUBLEBUFFER,                         /* double buffered */
        R_PFD_TYPE_RGBA,                            /* RGBA type */
        24,                                         /* 24-bit color depth */
        0, 0, 0, 0, 0, 0,                           /* color bits ignored */
        0,                                          /* no alpha buffer */
        0,                                          /* shift bit ignored */
        0,                                          /* no accumulation buffer */
        0, 0, 0, 0,                                 /* accum bits ignored */
        24,                                         /* 24-bit z-buffer */
        8,                                          /* 8-bit stencil buffer */
        0,                                          /* no auxiliary buffer */
        R_PFD_MAIN_PLANE,                           /* main layer */
        0,                                          /* reserved */
        0, 0, 0                                     /* layer masks ignored */
    };

    preferred.cColorBits = colorBits;
    preferred.cDepthBits = depthBits;
    preferred.cStencilBits = stencilBits;

    if (stereo != qfalse) {
        ri.Printf(R_PRINT_ALL, "...attempting to use stereo\n");
        glConfig.stereoEnabled = qtrue;
        preferred.dwFlags |= R_PFD_STEREO;
    } else {
        glConfig.stereoEnabled = qfalse;
    }

    *descriptor = preferred;
}

/* Source: CoDUOMP.exe 0x004f4080..0x004f4109.
 * Provisional role name: the sole caller invokes this immediately after
 * making the new WGL context current. The four GL enum operands and error
 * strings prove that it rejects a context missing any mandatory identity
 * string. No Windows API types cross this helper boundary. */
qboolean GLW_ValidateOpenGLStrings(void)
{
    if (qglGetString(GL_VENDOR) == NULL) {
        ri.Printf(R_PRINT_ALL,
                  "glGetString(GL_VENDOR) returned NULL\n");
        return qfalse;
    }
    if (qglGetString(GL_RENDERER) == NULL) {
        ri.Printf(R_PRINT_ALL,
                  "glGetString(GL_RENDERER) returned NULL\n");
        return qfalse;
    }
    if (qglGetString(GL_VERSION) == NULL) {
        ri.Printf(R_PRINT_ALL,
                  "glGetString(GL_VERSION) returned NULL\n");
        return qfalse;
    }
    if (qglGetString(GL_EXTENSIONS) == NULL) {
        ri.Printf(R_PRINT_ALL,
                  "glGetString(GL_EXTENSIONS) returned NULL\n");
        return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004f4110..0x004f427a.
 * Provisional role name: the incoming descriptor is selected and installed
 * before this routine creates and activates the one global WGL context. The
 * three result values are distinguished by both callers at 0x004f4280. */
renderer_wgl_setup_result_t GLW_SetPFD(
    renderer_pixel_format_descriptor_t *descriptor)
{
    if (glw_state.pixelFormatSet == qfalse) {
        const int32_t pixelFormat =
            GLW_ChoosePFD(glw_state.hDC, descriptor);
        if (pixelFormat == 0) {
            ri.Printf(R_PRINT_ALL, "...GLW_ChoosePFD failed\n");
            return R_WGL_SETUP_PIXEL_FORMAT_FAILED;
        }

        ri.Printf(R_PRINT_ALL, "...PIXELFORMAT %d selected\n", pixelFormat);
        DescribePixelFormat(
            (HDC)glw_state.hDC, pixelFormat,
            sizeof(*descriptor), descriptor);
        if (SetPixelFormat(
                (HDC)glw_state.hDC, pixelFormat,
                descriptor) == FALSE) {
            ri.Printf(R_PRINT_ALL, "...SetPixelFormat failed\n",
                      glw_state.hDC);
            return R_WGL_SETUP_PIXEL_FORMAT_FAILED;
        }
        glw_state.pixelFormatSet = qtrue;
    }

    if (glw_state.hGLRC == NULL) {
        ri.Printf(R_PRINT_ALL, "...creating GL context: ");
        if ((glw_state.hGLRC =
                 qwglCreateContext(glw_state.hDC)) == NULL) {
            ri.Printf(R_PRINT_ALL, "failed\n");
            return R_WGL_SETUP_CONTEXT_FAILED;
        }
        ri.Printf(R_PRINT_ALL, "succeeded\n");

        ri.Printf(R_PRINT_ALL, "...making context current: ");
        if (!qwglMakeCurrent(glw_state.hDC,
                             glw_state.hGLRC)) {
            qwglDeleteContext(glw_state.hGLRC);
            glw_state.hGLRC = NULL;
            ri.Printf(R_PRINT_ALL, "failed\n");
            return R_WGL_SETUP_CONTEXT_FAILED;
        }
        ri.Printf(R_PRINT_ALL, "succeeded\n");

        /* Retail 0x004f4248..0x004f4275: a rejected driver releases the
         * context without printing "failed". */
        if (GLW_ValidateOpenGLStrings() == qfalse) {
            qwglMakeCurrent(NULL, NULL);
            qwglDeleteContext(glw_state.hGLRC);
            glw_state.hGLRC = NULL;
            return R_WGL_SETUP_CONTEXT_FAILED;
        }
    }

    return R_WGL_SETUP_SUCCESS;
}

/* Source: CoDUOMP.exe 0x004f4280..0x004f44b2.
 * Provisional role name: the diagnostic, device-context acquisition, pixel
 * format negotiation, context setup, and final glConfig bit-depth stores
 * establish this as the Win32 OpenGL driver initializer. */
qboolean GLW_InitDriver(const char *driverName, int32_t colorBits)
{
    /* Quake 3 `static PIXELFORMATDESCRIPTOR pfd;` (save between frames since 'tr' gets cleared): win_glimp's
     * only region-1 object, 0x0387bea4. */
    static renderer_pixel_format_descriptor_t pfd;
    int32_t depthBits;
    int32_t stencilBits;
    int32_t maximumTextureSize;
    (void)driverName;

    ri.Printf(R_PRINT_ALL, "Initializing OpenGL driver\n");

    if (glw_state.hDC == NULL) {
        ri.Printf(R_PRINT_ALL, "...getting DC: ");
        glw_state.hDC =
            (renderer_wgl_device_context_t)GetDC(g_wv.hWnd);
        if (glw_state.hDC == NULL) {
            ri.Printf(R_PRINT_ALL, "failed\n");
            return qfalse;
        }
        ri.Printf(R_PRINT_ALL, "succeeded\n");
    }

    if (colorBits == 0)
        colorBits = glw_state.desktopBitsPixel;

    if (r_depthbits->integer == 0) {
        if (colorBits > R_BASE_COLOR_BITS)
            depthBits = R_HIGH_QUALITY_DEPTH_BITS;
        else
            depthBits = R_BASE_COLOR_BITS;
    } else {
        depthBits = r_depthbits->integer;
    }

    stencilBits = r_stencilbits->integer;
    if (depthBits < R_HIGH_QUALITY_DEPTH_BITS)
        stencilBits = 0;

    if (glw_state.pixelFormatSet == qfalse) {
        renderer_wgl_setup_result_t result;

        GLW_BuildPFD(&pfd, colorBits, depthBits,
                     stencilBits, qfalse);
        result =
            GLW_SetPFD(&pfd);
        if (result != R_WGL_SETUP_SUCCESS) {
            if (result == R_WGL_SETUP_CONTEXT_FAILED) {
                /* Retail 0x004f4354..0x004f4359 prints at level 2. */
                ri.Printf(R_PRINT_WARNING, "...failed hard\n");
                return qfalse;
            }

            if (r_colorbits->integer == glw_state.desktopBitsPixel &&
                stencilBits == 0) {
                ReleaseDC(g_wv.hWnd,
                          (HDC)glw_state.hDC);
                glw_state.hDC = NULL;
                ri.Printf(R_PRINT_ALL,
                          "...failed to find an appropriate PIXELFORMAT\n");
                return qfalse;
            }

            if (colorBits > glw_state.desktopBitsPixel)
                colorBits = glw_state.desktopBitsPixel;
            GLW_BuildPFD(&pfd, colorBits, depthBits,
                         0, qfalse);
            if (GLW_SetPFD(&pfd) !=
                R_WGL_SETUP_SUCCESS) {
                /* Retail 0x004f43b5..0x004f43bc tests the DC first here. */
                if (glw_state.hDC != NULL) {
                    ReleaseDC(g_wv.hWnd,
                              (HDC)glw_state.hDC);
                    glw_state.hDC = NULL;
                }
                ri.Printf(R_PRINT_ALL,
                          "...failed to find an appropriate PIXELFORMAT\n");
                return qfalse;
            }
        }
    }

    qglGetIntegerv(GL_MAX_TEXTURE_SIZE, &maximumTextureSize);
    if (glConfig.vidWidth <= maximumTextureSize &&
        glConfig.vidHeight <= maximumTextureSize) {
        glConfig.colorBits = pfd.cColorBits;
        glConfig.depthBits = pfd.cDepthBits;
        glConfig.stencilBits = pfd.cStencilBits;
        return qtrue;
    }

    if (glw_state.hGLRC != NULL) {
        qwglMakeCurrent(NULL, NULL);
        qwglDeleteContext(glw_state.hGLRC);
        glw_state.hGLRC = NULL;
    }
    if (glw_state.hDC != NULL) {
        ReleaseDC(g_wv.hWnd, (HDC)glw_state.hDC);
        glw_state.hDC = NULL;
    }
    glw_state.pixelFormatSet = qfalse;
    ri.Printf(
        R_PRINT_ALL,
        "video card cannot set mode %ix%i because GL_MAX_TEXTURE_SIZE is only %i\n",
        glConfig.vidWidth, glConfig.vidHeight, maximumTextureSize);
    return qfalse;
}

/* Quake 3 win_glimp.c file static `static qboolean s_classRegistered = qfalse;`: explicit zero, region 2
 * 0x0389febc (a function-local static with an initializer is .data). */
static qboolean s_classRegistered = qfalse;

/* Source: CoDUOMP.exe 0x004f44c0..0x004f4770.
 * Provisional role name: callers supply the driver name, mode dimensions,
 * color depth, and fullscreen selection; this routine owns the game-window
 * class and creates or repositions g_wv.hWnd before GLW_InitDriver. */
qboolean GLW_CreateWindow(const char *driverName, int32_t width,
                          int32_t height, int32_t colorBits,
                          qboolean fullscreen)
{
    RECT windowRect;
    cvar_t *xPosition;
    cvar_t *yPosition;
    DWORD style;
    DWORD extendedStyle;
    int32_t windowX;
    int32_t windowY;
    int32_t windowWidth;
    int32_t windowHeight;

    /* Retail 0x004f44d8..0x004f4555 clears the class and then writes the
     * Q3 zero fields (style, extra bytes, menu name) again. */
    if (s_classRegistered == qfalse) {
        WNDCLASSA windowClass;

        memset(&windowClass, 0, sizeof(windowClass));
        windowClass.style = 0;
        windowClass.lpfnWndProc = glw_state.wndproc;
        windowClass.cbClsExtra = 0;
        windowClass.cbWndExtra = 0;
        windowClass.hInstance = g_wv.hInstance;
        windowClass.hIcon = LoadIconA(
            g_wv.hInstance,
            MAKEINTRESOURCEA(R_WINDOW_ICON_RESOURCE));
        windowClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
        windowClass.hbrBackground = CreateSolidBrush(0);
        windowClass.lpszMenuName = NULL;
        windowClass.lpszClassName = WINDOW_CLASS_NAME;
        if (RegisterClassA(&windowClass) == 0) {
            ri.Error(ERR_FATAL,
                     "EXE_ERR_COULDNT_REGISTER_WINDOW");
        }
        s_classRegistered = qtrue;
        ri.Printf(R_PRINT_ALL, "...registered window class\n");
    }

    windowRect.left = 0;
    windowRect.top = 0;
    windowRect.right = width;
    windowRect.bottom = height;

    if (fullscreen != qfalse) {
        extendedStyle = WS_EX_TOPMOST;
        style = WS_POPUP | WS_VISIBLE | WS_SYSMENU;
    } else {
        extendedStyle = 0;
        style = WS_VISIBLE | WS_CAPTION | WS_SYSMENU;
        AdjustWindowRect(&windowRect, style, FALSE);
    }

    windowWidth = windowRect.right - windowRect.left;
    windowHeight = windowRect.bottom - windowRect.top;

    if (fullscreen != qfalse) {
        windowX = 0;
        windowY = 0;
    } else {
        /* Retail 0x004f45f8/0x004f4609 pass the empty default string. */
        xPosition = ri.Cvar_Get("vid_xpos", "", CVAR_NONE);
        yPosition = ri.Cvar_Get("vid_ypos", "", CVAR_NONE);
        windowX = xPosition->integer;
        windowY = yPosition->integer;

        /* adjust window coordinates if necessary so that the window is
         * completely on screen */
        if (windowX < 0)
            windowX = 0;
        if (windowY < 0)
            windowY = 0;

        if (windowWidth < glw_state.desktopWidth &&
            windowHeight < glw_state.desktopHeight) {
            if (windowX + windowWidth > glw_state.desktopWidth)
                windowX = glw_state.desktopWidth - windowWidth;
            if (windowY + windowHeight > glw_state.desktopHeight)
                windowY = glw_state.desktopHeight - windowHeight;
        }
    }

    if (g_wv.hWnd == NULL) {
        g_wv.hWnd = CreateWindowExA(
            extendedStyle, WINDOW_CLASS_NAME, WINDOW_CLASS_NAME, style,
            windowX, windowY, windowWidth, windowHeight,
            NULL, NULL, g_wv.hInstance, NULL);
        if (g_wv.hWnd == NULL) {
            ri.Error(ERR_FATAL,
                     "EXE_ERR_COULDNT_CREATE_WINDOW");
        }
        ShowWindow(g_wv.hWnd, SW_SHOW);
        UpdateWindow(g_wv.hWnd);
        ri.Printf(R_PRINT_ALL,
                  "...created window@%d,%d (%dx%d)\n",
                  windowX, windowY, windowWidth, windowHeight);
    } else {
        ri.Printf(
            R_PRINT_ALL,
            "...window already present, CreateWindowEx skipped\n");
        MoveWindow(g_wv.hWnd, windowX, windowY,
                   windowWidth, windowHeight, FALSE);
        ri.Printf(R_PRINT_ALL,
                  "...moved window to %d,%d (%dx%d)\n",
                  windowX, windowY, windowWidth, windowHeight);
    }

    /* Q3 forwards the unused driver name; retail GLW_SetMode still pushes
     * it to this function (0x004f4a98). */
    if (GLW_InitDriver(driverName, colorBits) == qfalse) {
        ShowWindow(g_wv.hWnd, SW_HIDE);
        DestroyWindow(g_wv.hWnd);
        g_wv.hWnd = NULL;
        return qfalse;
    }

    SetForegroundWindow(g_wv.hWnd);
    SetFocus(g_wv.hWnd);
    Sys_HideSplashWindow();
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004f4780..0x004f4806.
 * Evidence: the jump
 * table at 0x004f4808. Provisional role name: every recognized value is a
 * ChangeDisplaySettings result and the sole caller passes that API result. */
void PrintCDSError(int32_t result)
{
    switch (result) {
    case R_DISPLAY_CHANGE_RESTART_REQUIRED:
        ri.Printf(R_PRINT_ALL, "restart required\n");
        break;
    case R_DISPLAY_CHANGE_BAD_PARAMETER:
        ri.Printf(R_PRINT_ALL, "bad param\n");
        break;
    case R_DISPLAY_CHANGE_BAD_FLAGS:
        ri.Printf(R_PRINT_ALL, "bad flags\n");
        break;
    case R_DISPLAY_CHANGE_FAILED:
        ri.Printf(R_PRINT_ALL, "DISP_CHANGE_FAILED\n");
        break;
    case R_DISPLAY_CHANGE_BAD_MODE:
        ri.Printf(R_PRINT_ALL, "bad mode\n");
        break;
    case R_DISPLAY_CHANGE_NOT_UPDATED:
        ri.Printf(R_PRINT_ALL, "not updated\n");
        break;
    default:
        ri.Printf(R_PRINT_ALL, "unknown error %d\n", result);
        break;
    }
}

/* Source: CoDUOMP.exe 0x004f4830..0x004f4c4e.
 * Provisional role name: the four source arguments and all result paths match
 * the Win32 mode-setting stage immediately above GLW_CreateWindow. */
renderer_mode_set_result_t GLW_SetMode(
    const char *driverName, int32_t mode, int32_t colorBits,
    qboolean fullscreen)
{
    const char *modeKind;
    HDC desktopDeviceContext;
    /* Retail 0x004f49fc and 0x004f4c04 use one DEVMODE slot for the mode
     * change and the final query; r_mode is formatted with sprintf into a
     * 4-byte buffer below it (0x004f4972, 0x004f4b68). */
    DEVMODEA dm;
    char modeText[4];

    ri.Printf(R_PRINT_ALL, "...setting mode %d:", mode);
    if (R_GetModeInfo(&glConfig.vidWidth, &glConfig.vidHeight,
                      &glConfig.windowAspect, mode) == qfalse) {
        ri.Printf(R_PRINT_ALL, " invalid mode\n");
        return R_MODE_SET_INVALID;
    }

    if (fullscreen != qfalse) {
        if (r_displayRefresh->integer != 0) {
            modeKind = va("FS (%i Hz)", r_displayRefresh->integer);
        } else {
            modeKind = "FS";
        }
    } else {
        modeKind = "W";
    }
    ri.Printf(R_PRINT_ALL, " %d %d %s\n",
              glConfig.vidWidth, glConfig.vidHeight, modeKind);

    desktopDeviceContext = GetDC(GetDesktopWindow());
    glw_state.desktopBitsPixel =
        GetDeviceCaps(desktopDeviceContext, BITSPIXEL);
    glw_state.desktopWidth =
        GetDeviceCaps(desktopDeviceContext, HORZRES);
    glw_state.desktopHeight =
        GetDeviceCaps(desktopDeviceContext, VERTRES);
    ReleaseDC(GetDesktopWindow(), desktopDeviceContext);

    if (fullscreen == qfalse) {
            while (glw_state.desktopWidth < glConfig.vidWidth ||
                   glw_state.desktopHeight < glConfig.vidHeight) {
                --mode;
                (void)R_GetModeInfo(
                    &glConfig.vidWidth, &glConfig.vidHeight,
                    &glConfig.windowAspect, mode);
            }
            /* Retail's "%d" here (and below) is its own item in this unit's literal run
             * (0x005b12d8), not the pooled "%d" (0x00592050): a "%d\0" literal emits it. */
            sprintf(modeText, "%d\0", mode);
            ri.Cvar_Set("r_mode", modeText);
    }

    if ((glw_state.desktopBitsPixel <
             R_MIN_ACCEPTABLE_COLOR_BITS ||
         glw_state.desktopBitsPixel ==
             R_DESKTOP_COLOR_WARNING_BITS) &&
        (colorBits == 0 ||
         (fullscreen == qfalse &&
          colorBits >= R_MIN_ACCEPTABLE_COLOR_BITS))) {
        const int32_t choice = MessageBoxA(
            NULL,
            Sys_LocalizeString("WIN_COLORDEPTH_WARN_BODY"),
            Sys_LocalizeString("WIN_COLORDEPTH_WARN_TITLE"),
            MB_OKCANCEL | MB_ICONWARNING);
        if (choice != IDOK)
            return R_MODE_SET_INVALID;
    }

    if (fullscreen != qfalse) {
        memset(&dm, 0, sizeof(dm));
        dm.dmSize = sizeof(dm);
        dm.dmPelsWidth = (DWORD)glConfig.vidWidth;
        dm.dmPelsHeight = (DWORD)glConfig.vidHeight;
        dm.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;

        if (r_displayRefresh->integer != 0) {
            dm.dmDisplayFrequency = (DWORD)r_displayRefresh->integer;
            dm.dmFields |= DM_DISPLAYFREQUENCY;
        }
        if (colorBits != 0) {
            dm.dmBitsPerPel = (DWORD)colorBits;
            dm.dmFields |= DM_BITSPERPEL;
            ri.Printf(R_PRINT_ALL,
                      "...using colorbits of %d\n", colorBits);
        } else {
            ri.Printf(
                R_PRINT_ALL,
                "...using desktop display depth of %d\n",
                glw_state.desktopBitsPixel);
        }

        if (glw_state.cdsFullscreen != qfalse) {
            ri.Printf(
                R_PRINT_ALL,
                "...already fullscreen, avoiding redundant CDS\n");
            if (GLW_CreateWindow(
                    driverName, glConfig.vidWidth, glConfig.vidHeight,
                    colorBits, qtrue) == qfalse) {
                ri.Printf(R_PRINT_ALL,
                          "...restoring display settings\n");
                ChangeDisplaySettingsA(NULL, 0);
                return R_MODE_SET_INVALID;
            }
        } else {
            int32_t displayResult;

            ri.Printf(R_PRINT_ALL, "...calling CDS: ");
            displayResult =
                ChangeDisplaySettingsA(&dm, CDS_FULLSCREEN);
            if (displayResult == DISP_CHANGE_SUCCESSFUL) {
                ri.Printf(R_PRINT_ALL, "ok\n");
                if (GLW_CreateWindow(
                        driverName, glConfig.vidWidth,
                        glConfig.vidHeight, colorBits,
                        qtrue) == qfalse) {
                    ri.Printf(R_PRINT_ALL,
                              "...restoring display settings\n");
                    ChangeDisplaySettingsA(NULL, 0);
                    return R_MODE_SET_INVALID;
                }
                glw_state.cdsFullscreen = qtrue;
            } else {
                ri.Printf(R_PRINT_ALL, "failed, ");
                ChangeDisplaySettingsA(NULL, 0);
                PrintCDSError(displayResult);

                --mode;
                sprintf(modeText, "%d\0", mode);
                ri.Cvar_Set("r_mode", modeText);
                ri.Printf(R_PRINT_ALL, "switch Mode to %d", mode);
                /* Retail 0x004f4b9f..0x004f4ba7 discards the retry's result
                 * and reports success. */
                GLW_SetMode(driverName, mode, colorBits, fullscreen);
                return R_MODE_SET_SUCCESS;
            }
        }
    } else {
        if (glw_state.cdsFullscreen != qfalse)
            ChangeDisplaySettingsA(NULL, 0);
        glw_state.cdsFullscreen = qfalse;
        if (GLW_CreateWindow(
                driverName, glConfig.vidWidth, glConfig.vidHeight,
                colorBits, qfalse) == qfalse) {
            return R_MODE_SET_INVALID;
        }
    }

    memset(&dm, 0, sizeof(dm));
    dm.dmSize = sizeof(dm);
    if (EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &dm) != FALSE)
        glConfig.displayFrequency = (int32_t)dm.dmDisplayFrequency;
    glConfig.isFullscreen = fullscreen;
    return R_MODE_SET_SUCCESS;
}

/* Source: CoDUOMP.exe 0x004f4c50..0x004f4cea.
 * Role name: parses the major and minor components of glConfig.versionString
 * and performs the lexicographic minimum-version comparison used throughout
 * GLW_InitExtensions. */
qboolean GLW_CheckOpenGLVersion(int32_t requiredMajor,
                                int32_t requiredMinor)
{
    char version[MAX_STRING_CHARS];
    const char *minorText;
    int32_t actualMajor;
    int32_t actualMinor;

    strncpy(version, glConfig.versionString, sizeof(version));
    version[sizeof(version) - 1] = '\0';

    actualMajor = coduo_crt_atoi(version);
    minorText = strchr(version, '.');
    actualMinor = minorText != NULL ? coduo_crt_atoi(minorText + 1) : 0;

    /* Retail lays the qtrue return before the shared qfalse return
     * (0x004f4caf jl, 0x004f4cb1 jne). */
    if (actualMajor >= requiredMajor &&
        (actualMajor != requiredMajor || actualMinor >= requiredMinor)) {
        return qtrue;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004f4cf0..0x004f4d6b.
 * Role name: finds a complete whitespace-delimited extension name rather
 * than accepting a substring of another extension. */
qboolean GLW_HasExtension(const char *extensionString,
                          const char *extensionName)
{
    int len;
    const char *p;

    len = strlen(extensionName);
    p = strstr(extensionString, extensionName);
    while (p) {
        /* Retail 0x004f4d24 and 0x004f4d35 pass the signed char to isspace. */
        if (p == extensionString || isspace(p[-1])) {
            if (isspace(p[len]) || p[len] == 0)
                return qtrue;
        }
        p = strstr(p + 1, extensionName);
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004f4d70..0x004f4d87, recovered from an exporter
 * function-boundary gap. The exact source name was not retained;
 * GLW_MissingDriverFeatureError describes the proved localized fatal-error
 * wrapper. GLimp_Extensions also contains inlined copies of this operation. */
void GLW_MissingDriverFeatureError(const char *featureErrorKey)
{
    ri.Error(
        ERR_FATAL,
        va("%s\x15\n\n\x14" "EXE_ERR_GET_NEWEST_DRIVERS",
           featureErrorKey));
}

/* Source: CoDUOMP.exe 0x004f4d90..0x004f4df9.
 * Role name: the callers use this common fatal path when a required OpenGL
 * version or extension is absent. The control bytes and localization keys
 * are passed through Com_Error's localization expansion unchanged. */
void GLW_MissingFeatureError(void)
{
    ri.Printf(R_PRINT_ALL, "\nGL_VENDOR: %s\n", glConfig.vendorString);
    ri.Printf(R_PRINT_ALL, "GL_RENDERER: %s\n",
              glConfig.rendererString);
    ri.Printf(R_PRINT_ALL, "GL_VERSION: %s\n", glConfig.versionString);
    ri.Printf(R_PRINT_ALL, "GL_EXTENSIONS: %s\n",
              glConfig.extensionsString);
    ri.Error(
        ERR_FATAL,
        va("%s\x15\n\n\x14" "EXE_ERR_GET_NEWEST_DRIVERS",
           "EXE_ERR_VIDEOCARD_MISSING_FEATURE"));
}
#endif

#if !defined(PLATFORM_WGL_C_PIECE) || PLATFORM_WGL_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004f5320..0x004f652c.
 * Name: exact same-module Mac symbol GLimp_Extensions. The Win32 routine
 * selects core entry points where the reported OpenGL version permits them,
 * otherwise selects extension-suffixed entry points, and installs each
 * resolved address in both the driver and public dispatch slots. */
void GLimp_Extensions(void)
{
    int32_t maxGeneralCombiners;

    /* These public slots are the subset explicitly cleared at entry by the
     * original routine. Their driver slots remain owned by QGL lifecycle. */
    qglActiveTextureARB = NULL;
    qglClientActiveTextureARB = NULL;
    qglLockArraysEXT = NULL;
    qglUnlockArraysEXT = NULL;
    qglPNTrianglesiATI = NULL;
    qglPNTrianglesfATI = NULL;
    qglNewObjectBufferATI = NULL;
    qglIsObjectBufferATI = NULL;
    qglUpdateObjectBufferATI = NULL;
    qglGetObjectBufferfvATI = NULL;
    qglGetObjectBufferivATI = NULL;
    qglFreeObjectBufferATI = NULL;
    qglArrayObjectATI = NULL;
    qglGetArrayObjectfvATI = NULL;
    qglGetArrayObjectivATI = NULL;
    qglVariantArrayObjectATI = NULL;
    qglGetVariantArrayObjectfvATI = NULL;
    qglGetVariantArrayObjectivATI = NULL;

    glConfig.textureFilterAnisotropicAvailable = qfalse;
    glConfig.fogDistanceAvailable = qfalse;
    glConfig.NVFogMode = GL_NONE;

    ri.Printf(R_PRINT_ALL, "Initializing OpenGL extensions\n");

    /* The two stores following every GetProcAddress call target the typed
     * driver slot and its public dispatch peer. */
#define GLIMP_LOAD_GL(type_, name_, symbol_) do { \
    CODUOMP_WGL_LOAD_SYMBOL(dll##name_, (symbol_)); \
    qgl##name_ = dll##name_; \
} while (0)
#define GLIMP_LOAD_WGL(type_, name_, symbol_) do { \
    CODUOMP_WGL_LOAD_SYMBOL(dll##name_, (symbol_)); \
    qwgl##name_ = dll##name_; \
} while (0)

    if (GLW_CheckOpenGLVersion(1, 3) != qfalse) {
        GLIMP_LOAD_GL(renderer_gl_compressed_tex_image_3d_func_t,
                      CompressedTexImage3DARB,
                      "glCompressedTexImage3D");
        GLIMP_LOAD_GL(renderer_gl_compressed_tex_image_2d_func_t,
                      CompressedTexImage2DARB,
                      "glCompressedTexImage2D");
        GLIMP_LOAD_GL(renderer_gl_compressed_tex_image_1d_func_t,
                      CompressedTexImage1DARB,
                      "glCompressedTexImage1D");
        GLIMP_LOAD_GL(renderer_gl_compressed_tex_sub_image_3d_func_t,
                      CompressedTexSubImage3DARB,
                      "glCompressedTexSubImage3D");
        GLIMP_LOAD_GL(renderer_gl_compressed_tex_sub_image_2d_func_t,
                      CompressedTexSubImage2DARB,
                      "glCompressedTexSubImage2D");
        /* Retail 0x004f54d6 stores this pair's dispatch slot before its
         * driver slot, unlike the neighbouring loads. */
        CODUOMP_WGL_LOAD_SYMBOL(qglCompressedTexSubImage1DARB, "glCompressedTexSubImage1D");
        dllCompressedTexSubImage1DARB = qglCompressedTexSubImage1DARB;
        GLIMP_LOAD_GL(renderer_gl_get_compressed_tex_image_func_t,
                      GetCompressedTexImageARB,
                      "glGetCompressedTexImage");
    } else {
        if (GLW_HasExtension(glConfig.extensionsString,
                             "GL_ARB_texture_compression") == qfalse) {
            GLW_MissingFeatureError();
        }
        GLIMP_LOAD_GL(renderer_gl_compressed_tex_image_3d_func_t,
                      CompressedTexImage3DARB,
                      "glCompressedTexImage3DARB");
        GLIMP_LOAD_GL(renderer_gl_compressed_tex_image_2d_func_t,
                      CompressedTexImage2DARB,
                      "glCompressedTexImage2DARB");
        GLIMP_LOAD_GL(renderer_gl_compressed_tex_image_1d_func_t,
                      CompressedTexImage1DARB,
                      "glCompressedTexImage1DARB");
        GLIMP_LOAD_GL(renderer_gl_compressed_tex_sub_image_3d_func_t,
                      CompressedTexSubImage3DARB,
                      "glCompressedTexSubImage3DARB");
        GLIMP_LOAD_GL(renderer_gl_compressed_tex_sub_image_2d_func_t,
                      CompressedTexSubImage2DARB,
                      "glCompressedTexSubImage2DARB");
        /* Retail 0x004f54d6 stores this pair's dispatch slot before its
         * driver slot, unlike the neighbouring loads. */
        CODUOMP_WGL_LOAD_SYMBOL(qglCompressedTexSubImage1DARB, "glCompressedTexSubImage1DARB");
        dllCompressedTexSubImage1DARB = qglCompressedTexSubImage1DARB;
        GLIMP_LOAD_GL(renderer_gl_get_compressed_tex_image_func_t,
                      GetCompressedTexImageARB,
                      "glGetCompressedTexImageARB");
    }
    if (GLW_HasExtension(glConfig.extensionsString,
                         "GL_EXT_texture_compression_s3tc") == qfalse) {
        GLW_MissingFeatureError();
    }

    qglDrawRangeElementsEXT = NULL;
    if (GLW_CheckOpenGLVersion(1, 2) != qfalse) {
        if (r_ext_draw_range_elements->integer != 0) {
            GLIMP_LOAD_GL(renderer_gl_draw_range_elements_func_t,
                          DrawRangeElementsEXT, "glDrawRangeElements");
            ri.Printf(R_PRINT_ALL,
                      "...using OpenGL 1.2 draw element range\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring OpenGL 1.2 draw element range\n");
        }
    } else if (GLW_HasExtension(glConfig.extensionsString,
                                "GL_EXT_draw_range_elements") != qfalse) {
        if (r_ext_draw_range_elements->integer != 0) {
            GLIMP_LOAD_GL(renderer_gl_draw_range_elements_func_t,
                          DrawRangeElementsEXT,
                          "glDrawRangeElementsEXT");
            ri.Printf(R_PRINT_ALL,
                      "...using GL_EXT_draw_range_elements\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_EXT_draw_range_elements\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_EXT_draw_range_elements not found\n");
    }

    glConfig.textureEnvAddAvailable = qfalse;
    if (GLW_CheckOpenGLVersion(1, 3) != qfalse) {
        if (r_arb_texture_env_add->integer != 0) {
            glConfig.textureEnvAddAvailable = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using OpenGL 1.3 texture add environment mode\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring OpenGL 1.3 texture add environment mode\n");
        }
    } else if (GLW_HasExtension(glConfig.extensionsString,
                                "GL_EXT_texture_env_add") != qfalse) {
        if (r_arb_texture_env_add->integer != 0) {
            glConfig.textureEnvAddAvailable = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using GL_EXT_texture_env_add\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_EXT_texture_env_add\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_EXT_texture_env_add not found\n");
    }

    glConfig.textureEnvCombineAvailable = qfalse;
    if (GLW_CheckOpenGLVersion(1, 3) != qfalse) {
        if (r_arb_texture_env_combine->integer != 0) {
            glConfig.textureEnvCombineAvailable = qtrue;
            ri.Printf(
                R_PRINT_ALL,
                "...using OpenGL 1.3 texture combine environment mode\n");
        } else {
            ri.Printf(
                R_PRINT_ALL,
                "...ignoring OpenGL 1.3 texture combine environment mode\n");
        }
    } else if (GLW_HasExtension(glConfig.extensionsString,
                                "GL_ARB_texture_env_combine") != qfalse) {
        if (r_arb_texture_env_combine->integer != 0) {
            glConfig.textureEnvCombineAvailable = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using GL_ARB_texture_env_combine\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_ARB_texture_env_combine\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_ARB_texture_env_combine not found\n");
    }

    glConfig.textureEnvDot3Available = qfalse;
    if (GLW_CheckOpenGLVersion(1, 3) != qfalse) {
        if (r_arb_texture_env_dot3->integer != 0) {
            glConfig.textureEnvDot3Available = qtrue;
            ri.Printf(
                R_PRINT_ALL,
                "...using OpenGL 1.3 texture dot3 environment mode\n");
        } else {
            ri.Printf(
                R_PRINT_ALL,
                "...ignoring OpenGL 1.3 texture dot3 environment mode\n");
        }
    } else if (GLW_HasExtension(glConfig.extensionsString,
                                "GL_ARB_texture_env_dot3") != qfalse) {
        if (r_arb_texture_env_dot3->integer != 0 &&
            glConfig.textureEnvCombineAvailable != qfalse) {
            glConfig.textureEnvDot3Available = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using GL_ARB_texture_env_dot3\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_ARB_texture_env_dot3\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_ARB_texture_env_dot3 not found\n");
    }

    glConfig.cubeMapAvailable = qfalse;
    if (GLW_CheckOpenGLVersion(1, 3) != qfalse) {
        if (r_arb_texture_cube_map->integer != 0) {
            glConfig.cubeMapAvailable = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using OpenGL 1.3 cube map textures\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring OpenGL 1.3 cube map textures\n");
        }
    } else if (GLW_HasExtension(glConfig.extensionsString,
                                "GL_ARB_texture_cube_map") != qfalse) {
        if (r_arb_texture_cube_map->integer != 0) {
            glConfig.cubeMapAvailable = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using GL_ARB_texture_cube_map\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_ARB_texture_cube_map\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_ARB_texture_cube_map not found\n");
    }

    glConfig.vertexProgramAvailable = qfalse;
    if (GLW_HasExtension(glConfig.extensionsString,
                         "GL_ARB_vertex_program") != qfalse) {
        if (r_arb_vertex_program->integer != 0) {
            glConfig.vertexProgramAvailable = qtrue;
            QGL_LoadARBVertexProgramFunctions();
            ri.Printf(R_PRINT_ALL,
                      "...using GL_ARB_vertex_program\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_ARB_vertex_program\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_ARB_vertex_program not found\n");
    }

    glConfig.textureShaderNVAvailable = qfalse;
    if (GLW_HasExtension(glConfig.extensionsString,
                         "GL_NV_texture_shader") != qfalse) {
        if (r_nv_texture_shader->integer != 0) {
            glConfig.textureShaderNVAvailable = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using GL_NV_texture_shader\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_NV_texture_shader\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_NV_texture_shader not found\n");
    }

    glConfig.registerCombinerMode = R_REGISTER_COMBINERS_UNAVAILABLE;
    if (GLW_HasExtension(glConfig.extensionsString,
                         "GL_NV_register_combiners") != qfalse) {
        if (r_nv_register_combiners->integer != 0) {
            glConfig.registerCombinerMode = R_REGISTER_COMBINERS_NV;
            ri.Printf(R_PRINT_ALL,
                      "...using GL_NV_register_combiners\n");
            GLIMP_LOAD_GL(renderer_gl_combiner_parameterfv_nv_func_t,
                          CombinerParameterfvNV,
                          "glCombinerParameterfvNV");
            GLIMP_LOAD_GL(renderer_gl_combiner_parameterf_nv_func_t,
                          CombinerParameterfNV,
                          "glCombinerParameterfNV");
            GLIMP_LOAD_GL(renderer_gl_combiner_parameteriv_nv_func_t,
                          CombinerParameterivNV,
                          "glCombinerParameterivNV");
            GLIMP_LOAD_GL(renderer_gl_combiner_parameteri_nv_func_t,
                          CombinerParameteriNV,
                          "glCombinerParameteriNV");
            GLIMP_LOAD_GL(renderer_gl_combiner_input_nv_func_t,
                          CombinerInputNV, "glCombinerInputNV");
            GLIMP_LOAD_GL(renderer_gl_combiner_output_nv_func_t,
                          CombinerOutputNV, "glCombinerOutputNV");
            GLIMP_LOAD_GL(renderer_gl_final_combiner_input_nv_func_t,
                          FinalCombinerInputNV,
                          "glFinalCombinerInputNV");
            GLIMP_LOAD_GL(
                renderer_gl_get_combiner_input_parameterfv_nv_func_t,
                GetCombinerInputParameterfvNV,
                "glGetCombinerInputParameterfvNV");
            GLIMP_LOAD_GL(
                renderer_gl_get_combiner_input_parameteriv_nv_func_t,
                GetCombinerInputParameterivNV,
                "glGetCombinerInputParameterivNV");
            GLIMP_LOAD_GL(
                renderer_gl_get_combiner_output_parameterfv_nv_func_t,
                GetCombinerOutputParameterfvNV,
                "glGetCombinerOutputParameterfvNV");
            GLIMP_LOAD_GL(
                renderer_gl_get_combiner_output_parameteriv_nv_func_t,
                GetCombinerOutputParameterivNV,
                "glGetCombinerOutputParameterivNV");
            GLIMP_LOAD_GL(
                renderer_gl_get_final_combiner_input_parameterfv_nv_func_t,
                GetFinalCombinerInputParameterfvNV,
                "glGetFinalCombinerInputParameterfvNV");
            GLIMP_LOAD_GL(
                renderer_gl_get_final_combiner_input_parameteriv_nv_func_t,
                GetFinalCombinerInputParameterivNV,
                "glGetFinalCombinerInputParameterivNV");

            if (GLW_HasExtension(
                    glConfig.extensionsString,
                    "GL_NV_register_combiners2") != qfalse) {
                qglGetIntegerv(GL_MAX_GENERAL_COMBINERS_NV,
                               &maxGeneralCombiners);
                if (maxGeneralCombiners < 8) {
                    ri.Printf(
                        R_PRINT_ALL,
                        "...ignoring GL_NV_register_combiners2 because "
                        "GL_MAX_GENERAL_COMBINERS_NV is %i < 8\n",
                        maxGeneralCombiners);
                } else if (r_nv_register_combiners->integer >= 2) {
                    glConfig.registerCombinerMode =
                        R_REGISTER_COMBINERS_NV2;
                    ri.Printf(R_PRINT_ALL,
                              "...using GL_NV_register_combiners2\n");
                    GLIMP_LOAD_GL(
                        renderer_gl_combiner_stage_parameterfv_nv_func_t,
                        CombinerStageParameterfvNV,
                        "glCombinerStageParameterfvNV");
                    GLIMP_LOAD_GL(
                        renderer_gl_get_combiner_stage_parameterfv_nv_func_t,
                        GetCombinerStageParameterfvNV,
                        "glGetCombinerStageParameterfvNV");
                } else {
                    ri.Printf(
                        R_PRINT_ALL,
                        "...ignoring GL_NV_register_combiners2\n");
                }
            } else {
                ri.Printf(R_PRINT_ALL,
                          "...GL_NV_register_combiners2 not found\n");
            }
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_NV_register_combiners\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_NV_register_combiners not found\n");
    }

    GLIMP_LOAD_WGL(renderer_wgl_swap_interval_ext_func_t,
                   SwapIntervalEXT, "wglSwapIntervalEXT");
    if (qwglSwapIntervalEXT != NULL) {
        ri.Printf(R_PRINT_ALL,
                  "...using WGL_EXT_swap_control\n");
        r_swapInterval->modified = qtrue;
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...WGL_EXT_swap_control not found\n");
    }

    if (GLW_CheckOpenGLVersion(1, 3) != qfalse) {
        GLIMP_LOAD_GL(renderer_gl_active_texture_arb_func_t,
                      ActiveTextureARB, "glActiveTexture");
        GLIMP_LOAD_GL(renderer_gl_active_texture_arb_func_t,
                      ClientActiveTextureARB, "glClientActiveTexture");
        if (qglActiveTextureARB == NULL ||
            qglClientActiveTextureARB == NULL) {
            ri.Error(
                ERR_FATAL,
                va("%s\x15\n\n\x14" "EXE_ERR_GET_NEWEST_DRIVERS",
                   "EXE_ERR_MULTITEX_INIT_FAIL"));
        }

        qglGetIntegerv(GL_MAX_TEXTURE_UNITS_ARB,
                       &glConfig.maxActiveTextures);
        if (glConfig.maxActiveTextures <= 1) {
            ri.Error(
                ERR_FATAL,
                va("%s\x15\n\n\x14" "EXE_ERR_GET_NEWEST_DRIVERS",
                   "EXE_ERR_MULTITEX_BAD_MAX"));
        }
        if (glConfig.maxActiveTextures > R_MAX_TEXTURE_UNITS)
            glConfig.maxActiveTextures = R_MAX_TEXTURE_UNITS;
        if (r_maxActiveTextures->integer >= 2 &&
            glConfig.maxActiveTextures > r_maxActiveTextures->integer) {
            glConfig.maxActiveTextures = r_maxActiveTextures->integer;
        }
        /* Retail 0x4f5b35 passes the count to a format (0x5affc0) that has
         * no conversion for it. */
        ri.Printf(R_PRINT_ALL,
                  "...using OpenGL 1.3 multitexture\n",
                  glConfig.maxActiveTextures);
    } else if (GLW_HasExtension(glConfig.extensionsString,
                                "GL_ARB_multitexture") != qfalse) {
        GLIMP_LOAD_GL(renderer_gl_active_texture_arb_func_t,
                      ActiveTextureARB, "glActiveTextureARB");
        GLIMP_LOAD_GL(renderer_gl_active_texture_arb_func_t,
                      ClientActiveTextureARB,
                      "glClientActiveTextureARB");
        if (qglActiveTextureARB == NULL ||
            qglClientActiveTextureARB == NULL) {
            ri.Error(
                ERR_FATAL,
                va("%s\x15\n\n\x14" "EXE_ERR_GET_NEWEST_DRIVERS",
                   "EXE_ERR_ARB_MULTITEX_INIT_FAILED"));
        }

        qglGetIntegerv(GL_MAX_TEXTURE_UNITS_ARB,
                       &glConfig.maxActiveTextures);
        if (glConfig.maxActiveTextures <= 1) {
            ri.Error(
                ERR_FATAL,
                va("%s\x15\n\n\x14" "EXE_ERR_GET_NEWEST_DRIVERS",
                   "EXE_ERR_ARB_MULTITEX_BAD_MAX"));
        }
        if (glConfig.maxActiveTextures > R_MAX_TEXTURE_UNITS)
            glConfig.maxActiveTextures = R_MAX_TEXTURE_UNITS;
        if (r_maxActiveTextures->integer >= 2 &&
            glConfig.maxActiveTextures > r_maxActiveTextures->integer) {
            glConfig.maxActiveTextures = r_maxActiveTextures->integer;
        }
        ri.Printf(R_PRINT_ALL,
                  "...using GL_ARB_multitexture with %i max textures\n",
                  glConfig.maxActiveTextures);
    } else {
        GLW_MissingFeatureError();
    }

    if (GLW_HasExtension(glConfig.extensionsString,
                         "GL_EXT_compiled_vertex_array") != qfalse) {
        if (r_ext_compiled_vertex_array->integer != 0) {
            ri.Printf(R_PRINT_ALL,
                      "...using GL_EXT_compiled_vertex_array\n");
            GLIMP_LOAD_GL(renderer_gl_lock_arrays_ext_func_t,
                          LockArraysEXT, "glLockArraysEXT");
            GLIMP_LOAD_GL(renderer_gl_void_func_t,
                          UnlockArraysEXT, "glUnlockArraysEXT");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_EXT_compiled_vertex_array\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_EXT_compiled_vertex_array not found\n");
    }

    glConfig.rescaleNormalAvailable = qfalse;
    if (GLW_CheckOpenGLVersion(1, 2) != qfalse) {
        if (r_ext_rescale_normal->integer != 0) {
            glConfig.rescaleNormalAvailable = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using OpenGL 1.2 normal rescaling\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring OpenGL 1.2 normal rescaling\n");
        }
    } else if (GLW_HasExtension(glConfig.extensionsString,
                                "GL_EXT_rescale_normal") != qfalse) {
        if (r_ext_rescale_normal->integer != 0) {
            ri.Printf(R_PRINT_ALL,
                      "...using GL_EXT_rescale_normal\n");
            glConfig.rescaleNormalAvailable = qtrue;
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_EXT_rescale_normal\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_EXT_rescale_normal not found\n");
    }

    if (GLW_HasExtension(glConfig.extensionsString,
                         "GL_ATI_pn_triangles") != qfalse) {
        if (r_ati_pntriangles->integer != 0) {
            ri.Printf(R_PRINT_ALL,
                      "...using GL_ATI_pn_triangles\n");
            GLIMP_LOAD_GL(renderer_gl_pn_trianglesi_ati_func_t,
                          PNTrianglesiATI, "glPNTrianglesiATI");
            GLIMP_LOAD_GL(renderer_gl_pn_trianglesf_ati_func_t,
                          PNTrianglesfATI, "glPNTrianglesfATI");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_ATI_pn_triangles\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_ATI_pn_triangles not found\n");
        ri.Cvar_Set("r_ati_pntriangles", "0");
    }

    if (GLW_HasExtension(glConfig.extensionsString,
                         "GL_ARB_vertex_buffer_object") != qfalse) {
        if (r_arb_vertex_buffer_object->integer != 0) {
            GLIMP_LOAD_GL(renderer_gl_bind_buffer_arb_func_t,
                          BindBufferARB, "glBindBufferARB");
            GLIMP_LOAD_GL(renderer_gl_delete_buffers_arb_func_t,
                          DeleteBuffersARB, "glDeleteBuffersARB");
            GLIMP_LOAD_GL(renderer_gl_gen_buffers_arb_func_t,
                          GenBuffersARB, "glGenBuffersARB");
            GLIMP_LOAD_GL(renderer_gl_is_buffer_arb_func_t,
                          IsBufferARB, "glIsBufferARB");
            GLIMP_LOAD_GL(renderer_gl_buffer_data_arb_func_t,
                          BufferDataARB, "glBufferDataARB");
            GLIMP_LOAD_GL(renderer_gl_buffer_sub_data_arb_func_t,
                          BufferSubDataARB, "glBufferSubDataARB");
            GLIMP_LOAD_GL(renderer_gl_get_buffer_sub_data_arb_func_t,
                          GetBufferSubDataARB,
                          "glGetBufferSubDataARB");
            GLIMP_LOAD_GL(renderer_gl_map_buffer_arb_func_t,
                          MapBufferARB, "glMapBufferARB");
            GLIMP_LOAD_GL(renderer_gl_unmap_buffer_arb_func_t,
                          UnmapBufferARB, "glUnmapBufferARB");
            GLIMP_LOAD_GL(renderer_gl_get_buffer_parameteriv_arb_func_t,
                          GetBufferParameterivARB,
                          "glGetBufferParameterivARB");
            GLIMP_LOAD_GL(renderer_gl_get_buffer_pointerv_arb_func_t,
                          GetBufferPointervARB,
                          "glGetBufferPointervARB");
            glConfig.vertexBufferObjectAvailable = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using GL_ARB_vertex_buffer_object\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_ARB_vertex_buffer_object\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_ARB_vertex_buffer_object not found\n");
    }

    if (GLW_HasExtension(glConfig.extensionsString,
                         "GL_NV_fog_distance") != qfalse) {
        if (r_nv_fog_dist->integer != 0) {
            glConfig.fogDistanceAvailable = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using GL_NV_fog_distance\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_NV_fog_distance\n");
            qglFogi(GL_FOG_DISTANCE_MODE_NV,
                    GL_EYE_PLANE_ABSOLUTE_NV);
        }
        ri.Cvar_Set("r_nv_fog_available", "1");
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_NV_fog_distance not found\n");
        ri.Cvar_Set("r_nv_fog_dist", "0");
        ri.Cvar_Set("r_nv_fog_available", "0");
    }

    /* Positive test first: retail's win_glimp run holds this block's literals in the reverse of this order
     * (0x005afaa4 "GL_NV_vertex_array_range2" down to 0x005af964 "... not found"). */
    if (GLW_HasExtension(glConfig.extensionsString,
                         "GL_NV_vertex_array_range") != qfalse ||
        GLW_HasExtension(glConfig.extensionsString,
                         "GL_NV_vertex_array_range2") != qfalse) {
        if (r_nv_vertex_array_range->integer != 0 &&
            glConfig.vertexBufferObjectAvailable == qfalse) {
            GLIMP_LOAD_GL(renderer_gl_void_func_t,
                          FlushVertexArrayRangeNV,
                          "glFlushVertexArrayRangeNV");
            GLIMP_LOAD_GL(renderer_gl_vertex_array_range_nv_func_t,
                          VertexArrayRangeNV, "glVertexArrayRangeNV");
            GLIMP_LOAD_WGL(renderer_gl_allocate_memory_nv_func_t,
                          AllocateMemoryNV, "wglAllocateMemoryNV");
            GLIMP_LOAD_WGL(renderer_gl_free_memory_nv_func_t,
                          FreeMemoryNV, "wglFreeMemoryNV");
            glConfig.vertexArrayRangeMode = R_VERTEX_ARRAY_RANGE_NV;
            ri.Printf(R_PRINT_ALL,
                      "...using GL_NV_vertex_array_range\n");

            if (GLW_HasExtension(glConfig.extensionsString,
                                 "GL_NV_vertex_array_range2") != qfalse) {
                if (r_nv_vertex_array_range->integer == 2) {
                    glConfig.vertexArrayRangeMode =
                        R_VERTEX_ARRAY_RANGE_NV2;
                    ri.Printf(R_PRINT_ALL,
                              "...using GL_NV_vertex_array_range2\n");
                } else {
                    ri.Printf(R_PRINT_ALL,
                              "...ignoring GL_NV_vertex_array_range2\n");
                }
            } else {
                ri.Printf(R_PRINT_ALL,
                          "...GL_NV_vertex_array_range2 not found\n");
            }
        } else {
            /* Retail 0x4f6073 pushes 0x5af98c, which has no newline. */
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_NV_vertex_array_range");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_NV_vertex_array_range not found\n");
    }

    if (GLW_HasExtension(glConfig.extensionsString,
                         "GL_NV_fence") != qfalse) {
        if (r_nv_fence->integer != 0 &&
            glConfig.vertexBufferObjectAvailable == qfalse) {
            GLIMP_LOAD_GL(renderer_gl_delete_fences_nv_func_t,
                          DeleteFencesNV, "glDeleteFencesNV");
            GLIMP_LOAD_GL(renderer_gl_gen_fences_nv_func_t,
                          GenFencesNV, "glGenFencesNV");
            GLIMP_LOAD_GL(renderer_gl_fence_test_nv_func_t,
                          IsFenceNV, "glIsFenceNV");
            GLIMP_LOAD_GL(renderer_gl_fence_test_nv_func_t,
                          TestFenceNV, "glTestFenceNV");
            GLIMP_LOAD_GL(renderer_gl_get_fenceiv_nv_func_t,
                          GetFenceivNV, "glGetFenceivNV");
            GLIMP_LOAD_GL(renderer_gl_finish_fence_nv_func_t,
                          FinishFenceNV, "glFinishFenceNV");
            GLIMP_LOAD_GL(renderer_gl_set_fence_nv_func_t,
                          SetFenceNV, "glSetFenceNV");
            glConfig.fenceNVAvailable = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using GL_NV_fence\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_NV_fence\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_NV_fence not found\n");
    }

    if (GLW_HasExtension(glConfig.extensionsString,
                         "GL_ATI_vertex_array_object") != qfalse) {
        if (r_ati_vertex_array_object->integer != 0 &&
            glConfig.vertexBufferObjectAvailable == qfalse &&
            glConfig.vertexArrayRangeMode ==
                R_VERTEX_ARRAY_RANGE_NONE) {
            GLIMP_LOAD_GL(renderer_gl_new_object_buffer_ati_func_t,
                          NewObjectBufferATI,
                          "glNewObjectBufferATI");
            GLIMP_LOAD_GL(renderer_gl_is_object_buffer_ati_func_t,
                          IsObjectBufferATI,
                          "glIsObjectBufferATI");
            GLIMP_LOAD_GL(renderer_gl_update_object_buffer_ati_func_t,
                          UpdateObjectBufferATI,
                          "glUpdateObjectBufferATI");
            GLIMP_LOAD_GL(renderer_gl_get_object_bufferfv_ati_func_t,
                          GetObjectBufferfvATI,
                          "glGetObjectBufferfvATI");
            GLIMP_LOAD_GL(renderer_gl_get_object_bufferiv_ati_func_t,
                          GetObjectBufferivATI,
                          "glGetObjectBufferivATI");
            GLIMP_LOAD_GL(renderer_gl_free_object_buffer_ati_func_t,
                          FreeObjectBufferATI,
                          "glFreeObjectBufferATI");
            GLIMP_LOAD_GL(renderer_gl_array_object_ati_func_t,
                          ArrayObjectATI, "glArrayObjectATI");
            GLIMP_LOAD_GL(renderer_gl_get_array_objectfv_ati_func_t,
                          GetArrayObjectfvATI,
                          "glGetArrayObjectfvATI");
            GLIMP_LOAD_GL(renderer_gl_get_array_objectiv_ati_func_t,
                          GetArrayObjectivATI,
                          "glGetArrayObjectivATI");
            GLIMP_LOAD_GL(renderer_gl_variant_array_object_ati_func_t,
                          VariantArrayObjectATI,
                          "glVariantArrayObjectATI");
            GLIMP_LOAD_GL(
                renderer_gl_get_variant_array_objectfv_ati_func_t,
                GetVariantArrayObjectfvATI,
                "glGetVariantArrayObjectfvATI");
            GLIMP_LOAD_GL(
                renderer_gl_get_variant_array_objectiv_ati_func_t,
                GetVariantArrayObjectivATI,
                "glGetVariantArrayObjectivATI");
            glConfig.vertexArrayObjectATIAvailable = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using GL_ATI_vertex_array_object\n");

            if (GLW_HasExtension(glConfig.extensionsString,
                                 "GL_ATI_element_array") != qfalse) {
                if (r_ati_element_array->integer != 0) {
                    GLIMP_LOAD_GL(
                        renderer_gl_element_pointer_ati_func_t,
                        ElementPointerATI, "glElementPointerATI");
                    GLIMP_LOAD_GL(
                        renderer_gl_draw_element_array_ati_func_t,
                        DrawElementArrayATI,
                        "glDrawElementArrayATI");
                    GLIMP_LOAD_GL(
                        renderer_gl_draw_range_element_array_ati_func_t,
                        DrawRangeElementArrayATI,
                        "glDrawRangeElementArrayATI");
                    glConfig.elementArrayATIAvailable = qtrue;
                    ri.Printf(R_PRINT_ALL,
                              "...using GL_ATI_element_array\n");
                } else {
                    ri.Printf(R_PRINT_ALL,
                              "...ignoring GL_ATI_element_array\n");
                }
            } else {
                ri.Printf(R_PRINT_ALL,
                          "...GL_ATI_element_array not found\n");
            }
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_ATI_vertex_array_object\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_ATI_vertex_array_object not found\n");
    }

    glConfig.fragmentShaderATIAvailable = qfalse;
    if (GLW_HasExtension(glConfig.extensionsString,
                         "GL_ATI_fragment_shader") != qfalse) {
        if (r_ati_fragment_shader->integer != 0) {
            GLIMP_LOAD_GL(renderer_gl_gen_fragment_shaders_ati_func_t,
                          GenFragmentShadersATI,
                          "glGenFragmentShadersATI");
            GLIMP_LOAD_GL(renderer_gl_bind_fragment_shader_ati_func_t,
                          BindFragmentShaderATI,
                          "glBindFragmentShaderATI");
            GLIMP_LOAD_GL(renderer_gl_capability_func_t,
                          DeleteFragmentShaderATI,
                          "glDeleteFragmentShaderATI");
            GLIMP_LOAD_GL(renderer_gl_void_func_t,
                          BeginFragmentShaderATI,
                          "glBeginFragmentShaderATI");
            GLIMP_LOAD_GL(renderer_gl_void_func_t,
                          EndFragmentShaderATI,
                          "glEndFragmentShaderATI");
            GLIMP_LOAD_GL(renderer_gl_fragment_shader_texcoord_ati_func_t,
                          PassTexCoordATI, "glPassTexCoordATI");
            GLIMP_LOAD_GL(renderer_gl_fragment_shader_texcoord_ati_func_t,
                          SampleMapATI, "glSampleMapATI");
            GLIMP_LOAD_GL(renderer_gl_color_fragment_op1_ati_func_t,
                          ColorFragmentOp1ATI,
                          "glColorFragmentOp1ATI");
            GLIMP_LOAD_GL(renderer_gl_color_fragment_op2_ati_func_t,
                          ColorFragmentOp2ATI,
                          "glColorFragmentOp2ATI");
            GLIMP_LOAD_GL(renderer_gl_color_fragment_op3_ati_func_t,
                          ColorFragmentOp3ATI,
                          "glColorFragmentOp3ATI");
            GLIMP_LOAD_GL(renderer_gl_alpha_fragment_op1_ati_func_t,
                          AlphaFragmentOp1ATI,
                          "glAlphaFragmentOp1ATI");
            GLIMP_LOAD_GL(renderer_gl_alpha_fragment_op2_ati_func_t,
                          AlphaFragmentOp2ATI,
                          "glAlphaFragmentOp2ATI");
            GLIMP_LOAD_GL(renderer_gl_alpha_fragment_op3_ati_func_t,
                          AlphaFragmentOp3ATI,
                          "glAlphaFragmentOp3ATI");
            GLIMP_LOAD_GL(
                renderer_gl_set_fragment_shader_constant_ati_func_t,
                SetFragmentShaderConstantATI,
                "glSetFragmentShaderConstantATI");
            glConfig.fragmentShaderATIAvailable = qtrue;
            ri.Printf(R_PRINT_ALL,
                      "...using GL_ATI_fragment_shader\n");
        } else {
            ri.Printf(R_PRINT_ALL,
                      "...ignoring GL_ATI_fragment_shader\n");
        }
    } else {
        ri.Printf(R_PRINT_ALL,
                  "...GL_ATI_fragment_shader not found\n");
    }

    /* The shipped executable intentionally forces this extension off even
     * when advertised; it never queries the maximum anisotropy. Retail
     * 0x004f64e3 still loads the cvar value (both arms of the Quake III
     * test were made identical) and clears the flag before the print. */
    if (GLW_HasExtension(
            glConfig.extensionsString,
            "GL_EXT_texture_filter_anisotropic") != qfalse) {
        /* 0x004f64fd and 0x004f6515: each arm makes its own call; the
         * call follows the print with one combined stack cleanup. */
        if (r_ext_texture_filter_anisotropic->integer) {
            glConfig.textureFilterAnisotropicAvailable = qfalse;
            ri.Printf(
                R_PRINT_ALL,
                "...ignoring GL_EXT_texture_filter_anisotropic\n");
            ri.Cvar_Set("r_ext_texture_filter_anisotropic", "0");
        } else {
            glConfig.textureFilterAnisotropicAvailable = qfalse;
            ri.Printf(
                R_PRINT_ALL,
                "...ignoring GL_EXT_texture_filter_anisotropic\n");
            ri.Cvar_Set("r_ext_texture_filter_anisotropic", "0");
        }
    } else {
        ri.Cvar_Set("r_ext_texture_filter_anisotropic", "0");
    }

#undef GLIMP_LOAD_WGL
#undef GLIMP_LOAD_GL
}

/* Source: CoDUOMP.exe 0x004f6530..0x004f65ca.
 * Name: proven by the original failure diagnostic. The accepted Windows
 * versions are NT 5.0 or newer, or the Win9x line beginning with 4.10. */
qboolean GLW_CheckOSVersion(void)
{
    OSVERSIONINFOA vinfo;

    vinfo.dwOSVersionInfoSize = sizeof(vinfo);
    if (!GetVersionExA(&vinfo)) {
        ri.Printf(R_PRINT_ALL, "GLW_CheckOSVersion() - GetVersionEx failed\n");
        return qfalse;
    }

    if (vinfo.dwMajorVersion >= 5)
        return qtrue;
    if (vinfo.dwMajorVersion == 4 && vinfo.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS && vinfo.dwMinorVersion >= 10)
        return qtrue;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004f65d0..0x004f66b9.
 * Name: Quake III GLW_LoadOpenGL (formerly catalogued as
 * GLW_StartDriverAndSetMode): initializes the named QGL driver, then applies
 * the current fullscreen, mode, and color-depth cvars through the inlined
 * GLW_StartDriverAndSetMode; its failed mode cases fall into the shared
 * QGL_Shutdown exit. */
qboolean GLW_LoadOpenGL(const char *driverName)
{
    char buffer[MAX_STRING_CHARS];
    char *p;
    qboolean cdsFullscreen;

    strncpy(buffer, driverName, sizeof(buffer) - 1);
    buffer[sizeof(buffer) - 1] = 0;
    for (p = buffer; *p; p++)
        *p = tolower(*p);

    if (QGL_Init(buffer)) {
        /* Retail 0x004f6637..0x004f664e reads the three cvars right to
         * left and keeps the mode for the warning. */
        cdsFullscreen = r_fullscreen->integer;
        if (!GLW_StartDriverAndSetMode(driverName, r_mode->integer, r_colorbits->integer, cdsFullscreen))
            goto fail;
        return qtrue;
    }

fail:
    QGL_Shutdown();
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004f66c0..0x004f67d3.
 * Name: exact same-module Mac symbol GLimp_EndFrame. In addition to the
 * platform buffer swap, the original applies modified swap-interval state
 * and refreshes the profiling/error/logging dispatch layers every frame. */
void GLimp_EndFrame(void)
{
    int32_t logLevel;

    if (r_swapInterval->modified != qfalse) {
        r_swapInterval->modified = qfalse;
        if (glConfig.stereoEnabled == qfalse &&
            qwglSwapIntervalEXT != NULL) {
            qwglSwapIntervalEXT(r_swapInterval->integer);
        }
    }

    if (Q_stricmp(r_drawBuffer->string, "GL_FRONT") != 0) {
        if (glConfig.vertexArrayRangeMode !=
            R_VERTEX_ARRAY_RANGE_NONE) {
            qglFlushVertexArrayRangeNV();
        }
        SwapBuffers((HDC)glw_state.hDC);
    }

    /* Retail evaluates and applies the profiling state before computing
     * the error-checking state (0x004f6729..0x004f67c4). */
    logLevel = r_logFile->integer;
    QGL_EnableDrawProfiling(!logLevel && !r_debugGLErrors->integer && r_profileDrawElements->integer);
    QGL_EnableErrorChecking(!logLevel && r_debugGLErrors->integer);
    QGL_EnableLogging(logLevel);
}

/* Source: CoDUOMP.exe 0x004f67e0..0x004f684a.
 * Role name: lowers r_mode to one candidate and retries the stock OpenGL
 * driver. Candidates at or above the current mode are deliberately skipped. */
/* Retail 0x004f67e0 formats the mode into a 4-byte buffer with _itoa and
 * returns an explicit qtrue only when the restarted driver succeeds. The
 * unit is compiled with /GS; a 4-byte buffer takes no cookie. */
qboolean GLW_TryFallbackMode(int32_t mode,
                             const char *resolutionName)
{
    char modeText[4];

    if (r_mode->integer > mode) {
        itoa(mode, modeText, 10);
        ri.Printf(R_PRINT_ALL, "Forcing %s resolution to allow OpenGL to run in fullscreen\n", resolutionName);
        ri.Cvar_Set("r_mode", modeText);
        ri.Cvar_Get("r_mode", "3", CVAR_LATCH);
        if (GLW_LoadOpenGL("opengl32"))
            return qtrue;
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004f6850..0x004f6912.
 * Name: Quake III GLW_StartOpenGL (formerly catalogued as GLW_LoadOpenGL):
 * tries the configured display settings, then removes an explicit refresh
 * constraint and walks the original descending resolution fallback list
 * before issuing the fatal load error. */
void GLW_StartOpenGL(void)
{
    if (GLW_LoadOpenGL("opengl32") != qfalse)
        return;

    if (r_displayRefresh->integer != 0) {
        ri.Printf(
            R_PRINT_ALL,
            "Forcing default value for r_displayRefresh to allow OpenGL to run in fullscreen\n");
        ri.Cvar_Set("r_displayRefresh", "0");
        (void)ri.Cvar_Get(
            "r_displayRefresh", "0", CVAR_LATCH);
        if (GLW_LoadOpenGL("opengl32") != qfalse)
            return;
    }

    if (GLW_TryFallbackMode(9, "1600x1200") ||
        GLW_TryFallbackMode(6, "1024x768") ||
        GLW_TryFallbackMode(4, "800x600") ||
        GLW_TryFallbackMode(3, "640x480")) {
        return;
    }

    ri.Error(ERR_FATAL, "EXE_ERR_COULDNT_LOAD_OPENGL");
}

/* Source: CoDUOMP.exe 0x004f6920..0x004f6c80.
 * Role name: this Windows helper loads gl.csv and applies the row whose
 * renderer column is the longest case-insensitive prefix of GL_RENDERER.
 * A later row replaces the captured values only when its matching prefix is
 * more specific. */
void GLW_ApplyRendererAutoConfig(void)
{
    cvar_t *cvars[R_AUTOCONFIG_MAX_CVARS];
    char values[R_AUTOCONFIG_MAX_CVARS][R_AUTOCONFIG_VALUE_SIZE];
    char *fileBuffer;
    char *parseCursor;
    int32_t cvarCount;
    int32_t bestRendererPrefixLength;
    int32_t prefixLength;
    char *token;
    int32_t cvarIndex;

    if (r_skip_auto_config->integer != 0)
        return;

    if (ri.FS_ReadFile("gl.csv", (void **)&fileBuffer) < 0)
        return;

    Com_BeginParseSession("gl.csv");
    Com_SetCSV(qtrue);
    parseCursor = fileBuffer;

    token = Com_Parse(&parseCursor);
    if (!token[0] || stricmp(token, "renderer")) {
        ri.Error(
            ERR_FATAL,
            "first column of gl.csv must be called 'renderer'");
    }

    cvarCount = 0;
    while ((token = Com_ParseOnLine(&parseCursor))[0] != '\0') {
        if (cvarCount >= sizeof(cvars) / sizeof(cvars[0])) {
            ri.Error(ERR_FATAL, "more than %i cvars in gl.csv",
                     R_AUTOCONFIG_MAX_CVARS);
        }

        cvars[cvarCount] = ri.Cvar_FindVar(token);
        if (cvars[cvarCount] == NULL) {
            ri.Error(ERR_FATAL,
                     "cvar %s mentioned in gl.csv does not exist", token);
        }
        ++cvarCount;
    }

    /* Retail 0x004f6aa1..0x004f6ace compares the row's renderer prefix
     * byte by byte with tolower; GL_RENDERER is read unsigned. */
    bestRendererPrefixLength = 0;
    while ((token = Com_Parse(&parseCursor))[0] != '\0') {
        for (prefixLength = 0; token[prefixLength]; prefixLength++) {
            if (tolower(token[prefixLength]) != tolower((unsigned char)glConfig.rendererString[prefixLength]))
                goto nextRow;
        }

        if (bestRendererPrefixLength < prefixLength) {
            bestRendererPrefixLength = prefixLength;

            for (cvarIndex = 0; cvarIndex < cvarCount; ++cvarIndex) {
                const char *value = Com_ParseOnLine(&parseCursor);
                const size_t valueLength = strlen(value);
                if (valueLength >= R_AUTOCONFIG_VALUE_SIZE) {
                    ri.Error(
                        ERR_FATAL,
                        "cvar '%s' value '%s' len %i > %i",
                        cvars[cvarIndex]->name, value, valueLength,
                        R_AUTOCONFIG_VALUE_SIZE - 1);
                }
                memcpy(values[cvarIndex], value, valueLength + 1);
            }
        }

nextRow:
        Com_SkipRestOfLine(&parseCursor);
    }

    Com_EndParseSession();
    ri.FS_FreeFile(fileBuffer);

    if (bestRendererPrefixLength > 0) {
        for (cvarIndex = 0; cvarIndex < cvarCount; ++cvarIndex) {
            ri.Cvar_Set(cvars[cvarIndex]->name, values[cvarIndex]);
            ri.Cvar_Get(cvars[cvarIndex]->name, cvars[cvarIndex]->resetString, cvars[cvarIndex]->flags);
        }
    }
}

/* Source: CoDUOMP.exe 0x004f6c90..0x004f6f08.
 * Name: exact same-module Mac symbol GLimp_Init. 0x004f6cce..0x004f6d13
 * parses win_hinstance and win_wndproc with "%i" (0x005942f0) directly into
 * their globals. */
void GLimp_Init(void)
{
    cvar_t *hostValue;
    cvar_t *const lastValidRenderer = ri.Cvar_Get(
        "r_lastValidRenderer", "(uninitialized)", CVAR_ARCHIVE);
    /* Retail 0x004f6c90 reserves this 4-byte buffer and fills it with
     * sprintf (0x0056c426). */
    char optimizeValue[4];

    ri.Printf(R_PRINT_ALL, "Initializing OpenGL subsystem\n");
    if (GLW_CheckOSVersion() == qfalse)
        ri.Error(ERR_FATAL, "EXE_ERR_BAD_WINDOWS_VER");

    hostValue = ri.Cvar_Get("win_hinstance", "", CVAR_NONE);
    sscanf(hostValue->string, "%i", (int *)&g_wv.hInstance);

    hostValue = ri.Cvar_Get("win_wndproc", "", CVAR_NONE);
    sscanf(hostValue->string, "%i", (int *)&glw_state.wndproc);

    r_allowSoftwareGL = ri.Cvar_Get(
        "r_allowSoftwareGL", "0", CVAR_LATCH);
    GLW_StartOpenGL();

    glConfig.vendorString =
        (const char *)qglGetString(GL_VENDOR);
    glConfig.rendererString =
        (const char *)qglGetString(GL_RENDERER);
    glConfig.versionString =
        (const char *)qglGetString(GL_VERSION);
    glConfig.extensionsString =
        (const char *)qglGetString(GL_EXTENSIONS);

    CODUOMP_WGL_LOAD_SYMBOL(dllGetExtensionsStringEXT, "wglGetExtensionsStringEXT");
    qwglGetExtensionsStringEXT =
        dllGetExtensionsStringEXT;
    if (qwglGetExtensionsStringEXT != NULL)
        glConfig.wglExtensionsString = qwglGetExtensionsStringEXT();

    /* Retail's sprintf "1" and "0" are their own items in this function's literal run
     * (0x005af18c, 0x005af180), not the pooled "1"/"0" its Cvar calls use (0x005924a4,
     * 0x00592144): "1\0" and "0\0" literals emit them there. */
    sprintf(optimizeValue, "1\0");
    if (strstr(glConfig.vendorString, "Matrox") != NULL)
        sprintf(optimizeValue, "0\0");

    if (strstr(glConfig.vendorString, "NVIDIA") != NULL) {
        ri.Printf(R_PRINT_ALL, "NVIDIA detected");
        if (strstr(glConfig.rendererString, "GeForce") != NULL &&
            strstr(glConfig.rendererString, "256") != NULL) {
            sprintf(optimizeValue, "0\0");
        }
    }

    if (strstr(glConfig.vendorString, "ATI") != NULL) {
        ri.Printf(R_PRINT_ALL, "ATI detected");
        if (strstr(glConfig.rendererString, "RADEON") != NULL &&
            strstr(glConfig.rendererString, "9000") != NULL) {
            sprintf(optimizeValue, "0\0");
        }
    }

    ri.Cvar_Set("r_optimize", optimizeValue);
    GLW_ApplyRendererAutoConfig();

    /* Retail 0x004f6eb3..0x004f6ed2 is Q_stricmp inlined. */
    if (Q_stricmp(lastValidRenderer->string, glConfig.rendererString))
        ri.Cvar_Set("r_textureMode", "GL_LINEAR_MIPMAP_NEAREST");
    ri.Cvar_Set("r_lastValidRenderer", glConfig.rendererString);

    GLimp_Extensions();
    GLimp_InitGamma();
}

/* Source: CoDUOMP.exe 0x004f6f10..0x004f70c9.
 * Name: exact same-module Mac symbol GLimp_Shutdown. The Win32 path restores
 * the captured desktop gamma ramp before releasing the current context,
 * context object, device context, and window in the original order. */
void GLimp_Shutdown(void)
{
    /* Retail 0x004f6f1d..0x004f6f25 builds this two-entry local table. */
    const char *success[] = {"failed", "success"};
    int retVal;

    if (qwglMakeCurrent == NULL)
        return;

    ri.Printf(R_PRINT_ALL, "Shutting down OpenGL subsystem\n");

    GLimp_RestoreGamma();

    /* Retail 0x004f6f77 rereads qwglMakeCurrent after the gamma restore. */
    if (qwglMakeCurrent) {
        retVal = qwglMakeCurrent(NULL, NULL) != 0;
        ri.Printf(R_PRINT_ALL, "...wglMakeCurrent( NULL, NULL ): %s\n",
                  success[retVal]);
    }

    if (glw_state.hGLRC != NULL) {
        retVal = qwglDeleteContext(glw_state.hGLRC) != 0;
        ri.Printf(R_PRINT_ALL, "...deleting GL context: %s\n",
                  success[retVal]);
        glw_state.hGLRC = NULL;
    }

    if (glw_state.hDC != NULL) {
        retVal = ReleaseDC(g_wv.hWnd,
                           (HDC)glw_state.hDC) != 0;
        ri.Printf(R_PRINT_ALL, "...releasing DC: %s\n", success[retVal]);
        glw_state.hDC = NULL;
    }

    if (g_wv.hWnd != NULL) {
        ri.Printf(R_PRINT_ALL, "...destroying window\n");
        ShowWindow(g_wv.hWnd, SW_HIDE);
        DestroyWindow(g_wv.hWnd);
        g_wv.hWnd = NULL;
        glw_state.pixelFormatSet = qfalse;

        if (dedicated->integer == 0)
            Sys_ShowSplashWindow();
    }

    if (glw_state.log_fp != NULL) {
        fclose(glw_state.log_fp);
        glw_state.log_fp = NULL;
    }

    if (glw_state.cdsFullscreen != qfalse) {
        ri.Printf(R_PRINT_ALL, "...resetting display\n");
        ChangeDisplaySettingsA(NULL, 0);
        glw_state.cdsFullscreen = qfalse;
    }

    QGL_Shutdown();
    memset(&glConfig, 0, sizeof(glConfig));
    memset(&glState, 0, sizeof(glState));
}
#endif
