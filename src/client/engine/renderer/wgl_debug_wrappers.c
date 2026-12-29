#ifndef WGL_DEBUG_WRAPPERS_C_DECLS
#define WGL_DEBUG_WRAPPERS_C_DECLS
#include "wgl_debug.h"

#include "gl_debug.h"
#include "client/engine/q_shared.h"
#include <windows.h>
#endif /* WGL_DEBUG_WRAPPERS_C_DECLS */

#if !defined(WGL_DEBUG_WRAPPERS_C_PIECE) || WGL_DEBUG_WRAPPERS_C_PIECE == 1
/* Source: CoDUOMP.exe 0x004d0070..0x004d05d5. The 29 Win32/WGL logging
 * wrappers write their exact .rdata entry-point names, flush the shared QGL
 * stream, and tail-call the corresponding platform entry. Return values and
 * opaque native handles pass through unchanged. */
int32_t RENDERER_GL_API_CALL WGL_LogCopyContext(
    renderer_wgl_render_context_t source,
    renderer_wgl_render_context_t destination, uint32_t mask)
{
    fprintf(glw_state.log_fp, "wglCopyContext\n");
    fflush(glw_state.log_fp);
    return dllCopyContext(source, destination, mask);
}

renderer_wgl_render_context_t RENDERER_GL_API_CALL WGL_LogCreateContext(
    renderer_wgl_device_context_t deviceContext)
{
    fprintf(glw_state.log_fp, "wglCreateContext\n");
    fflush(glw_state.log_fp);
    return dllCreateContext(deviceContext);
}

renderer_wgl_render_context_t RENDERER_GL_API_CALL WGL_LogCreateLayerContext(
    renderer_wgl_device_context_t deviceContext, int32_t layerPlane)
{
    fprintf(glw_state.log_fp, "wglCreateLayerContext\n");
    fflush(glw_state.log_fp);
    return dllCreateLayerContext(deviceContext, layerPlane);
}

int32_t RENDERER_GL_API_CALL WGL_LogDeleteContext(
    renderer_wgl_render_context_t renderContext)
{
    fprintf(glw_state.log_fp, "wglDeleteContext\n");
    fflush(glw_state.log_fp);
    return dllDeleteContext(renderContext);
}

renderer_wgl_render_context_t RENDERER_GL_API_CALL
WGL_LogGetCurrentContext(void)
{
    fprintf(glw_state.log_fp, "wglGetCurrentContext\n");
    fflush(glw_state.log_fp);
    return dllGetCurrentContext();
}

renderer_wgl_device_context_t RENDERER_GL_API_CALL WGL_LogGetCurrentDC(void)
{
    fprintf(glw_state.log_fp, "wglGetCurrentDC\n");
    fflush(glw_state.log_fp);
    return dllGetCurrentDC();
}

renderer_wgl_proc_t RENDERER_GL_API_CALL WGL_LogGetProcAddress(
    const char *name)
{
    fprintf(glw_state.log_fp, "wglGetProcAddress\n");
    fflush(glw_state.log_fp);
    return dllGetProcAddress(name);
}

int32_t RENDERER_GL_API_CALL WGL_LogMakeCurrent(
    renderer_wgl_device_context_t deviceContext,
    renderer_wgl_render_context_t renderContext)
{
    fprintf(glw_state.log_fp, "wglMakeCurrent\n");
    fflush(glw_state.log_fp);
    return dllMakeCurrent(deviceContext, renderContext);
}

int32_t RENDERER_GL_API_CALL WGL_LogShareLists(
    renderer_wgl_render_context_t source,
    renderer_wgl_render_context_t destination)
{
    fprintf(glw_state.log_fp, "wglShareLists\n");
    fflush(glw_state.log_fp);
    return dllShareLists(source, destination);
}

int32_t RENDERER_GL_API_CALL WGL_LogUseFontBitmaps(
    renderer_wgl_device_context_t deviceContext, renderer_wgl_dword_t firstGlyph,
    renderer_wgl_dword_t glyphCount, renderer_wgl_dword_t listBase)
{
    fprintf(glw_state.log_fp, "wglUseFontBitmaps\n");
    fflush(glw_state.log_fp);
    return dllUseFontBitmaps(
        deviceContext, firstGlyph, glyphCount, listBase);
}

int32_t RENDERER_GL_API_CALL WGL_LogUseFontOutlines(
    renderer_wgl_device_context_t deviceContext, renderer_wgl_dword_t firstGlyph,
    renderer_wgl_dword_t glyphCount, renderer_wgl_dword_t listBase, float deviation, float extrusion,
    int32_t format, renderer_wgl_glyph_metrics_float_t *metrics)
{
    fprintf(glw_state.log_fp, "wglUseFontOutlines\n");
    fflush(glw_state.log_fp);
    return dllUseFontOutlines(
        deviceContext, firstGlyph, glyphCount, listBase, deviation, extrusion,
        format, metrics);
}

int32_t RENDERER_GL_API_CALL WGL_LogDescribeLayerPlane(
    renderer_wgl_device_context_t deviceContext, int32_t pixelFormat,
    int32_t layerPlane, uint32_t descriptorBytes,
    renderer_wgl_layer_plane_descriptor_t *descriptor)
{
    fprintf(glw_state.log_fp, "wglDescribeLayerPlane\n");
    fflush(glw_state.log_fp);
    return dllDescribeLayerPlane(
        deviceContext, pixelFormat, layerPlane, descriptorBytes, descriptor);
}

int32_t RENDERER_GL_API_CALL WGL_LogSetLayerPaletteEntries(
    renderer_wgl_device_context_t deviceContext, int32_t layerPlane,
    int32_t firstEntry, int32_t entryCount, const renderer_wgl_color_t *colors)
{
    fprintf(glw_state.log_fp, "wglSetLayerPaletteEntries\n");
    fflush(glw_state.log_fp);
    return dllSetLayerPaletteEntries(
        deviceContext, layerPlane, firstEntry, entryCount, colors);
}

int32_t RENDERER_GL_API_CALL WGL_LogGetLayerPaletteEntries(
    renderer_wgl_device_context_t deviceContext, int32_t layerPlane,
    int32_t firstEntry, int32_t entryCount, renderer_wgl_color_t *colors)
{
    fprintf(glw_state.log_fp, "wglGetLayerPaletteEntries\n");
    fflush(glw_state.log_fp);
    return dllGetLayerPaletteEntries(
        deviceContext, layerPlane, firstEntry, entryCount, colors);
}

int32_t RENDERER_GL_API_CALL WGL_LogRealizeLayerPalette(
    renderer_wgl_device_context_t deviceContext, int32_t layerPlane,
    int32_t realize)
{
    fprintf(glw_state.log_fp, "wglRealizeLayerPalette\n");
    fflush(glw_state.log_fp);
    return dllRealizeLayerPalette(
        deviceContext, layerPlane, realize);
}

int32_t RENDERER_GL_API_CALL WGL_LogSwapLayerBuffers(
    renderer_wgl_device_context_t deviceContext, uint32_t planes)
{
    fprintf(glw_state.log_fp, "wglSwapLayerBuffers\n");
    fflush(glw_state.log_fp);
    return dllSwapLayerBuffers(deviceContext, planes);
}

const char *RENDERER_GL_API_CALL WGL_LogGetExtensionsStringEXT(void)
{
    fprintf(glw_state.log_fp, "wglGetExtensionsStringEXT\n");
    fflush(glw_state.log_fp);
    return dllGetExtensionsStringEXT();
}

int32_t RENDERER_GL_API_CALL WGL_LogSwapIntervalEXT(int32_t interval)
{
    fprintf(glw_state.log_fp, "wglSwapIntervalEXT\n");
    fflush(glw_state.log_fp);
    return dllSwapIntervalEXT(interval);
}

int32_t RENDERER_GL_API_CALL WGL_LogGetPixelFormatAttribivARB(
    renderer_wgl_device_context_t deviceContext, int32_t pixelFormat,
    int32_t layerPlane, uint32_t attributeCount, const int32_t *attributes,
    int32_t *values)
{
    fprintf(glw_state.log_fp, "wglGetPixelFormatAttribivARB\n");
    fflush(glw_state.log_fp);
    return dllGetPixelFormatAttribivARB(
        deviceContext, pixelFormat, layerPlane, attributeCount, attributes,
        values);
}

int32_t RENDERER_GL_API_CALL WGL_LogGetPixelFormatAttribfvARB(
    renderer_wgl_device_context_t deviceContext, int32_t pixelFormat,
    int32_t layerPlane, uint32_t attributeCount, const int32_t *attributes,
    float *values)
{
    fprintf(glw_state.log_fp, "wglGetPixelFormatAttribfvARB\n");
    fflush(glw_state.log_fp);
    return dllGetPixelFormatAttribfvARB(
        deviceContext, pixelFormat, layerPlane, attributeCount, attributes,
        values);
}

int32_t RENDERER_GL_API_CALL WGL_LogChoosePixelFormatARB(
    renderer_wgl_device_context_t deviceContext,
    const int32_t *integerAttributes, const float *floatAttributes,
    uint32_t maximumFormats, int32_t *formats, uint32_t *formatCount)
{
    fprintf(glw_state.log_fp, "wglChoosePixelFormatARB\n");
    fflush(glw_state.log_fp);
    return dllChoosePixelFormatARB(
        deviceContext, integerAttributes, floatAttributes, maximumFormats,
        formats, formatCount);
}

renderer_wgl_pbuffer_t RENDERER_GL_API_CALL WGL_LogCreatePbufferARB(
    renderer_wgl_device_context_t deviceContext, int32_t pixelFormat,
    int32_t width, int32_t height, const int32_t *attributes)
{
    fprintf(glw_state.log_fp, "wglCreatePbufferARB\n");
    fflush(glw_state.log_fp);
    return dllCreatePbufferARB(
        deviceContext, pixelFormat, width, height, attributes);
}

renderer_wgl_device_context_t RENDERER_GL_API_CALL WGL_LogGetPbufferDCARB(
    renderer_wgl_pbuffer_t pbuffer)
{
    fprintf(glw_state.log_fp, "wglGetPbufferDCARB\n");
    fflush(glw_state.log_fp);
    return dllGetPbufferDCARB(pbuffer);
}

int32_t RENDERER_GL_API_CALL WGL_LogReleasePbufferDCARB(
    renderer_wgl_pbuffer_t pbuffer,
    renderer_wgl_device_context_t deviceContext)
{
    fprintf(glw_state.log_fp, "wglReleasePbufferDCARB\n");
    fflush(glw_state.log_fp);
    return dllReleasePbufferDCARB(pbuffer, deviceContext);
}

int32_t RENDERER_GL_API_CALL WGL_LogDestroyPbufferARB(
    renderer_wgl_pbuffer_t pbuffer)
{
    fprintf(glw_state.log_fp, "wglDestroyPbufferARB\n");
    fflush(glw_state.log_fp);
    return dllDestroyPbufferARB(pbuffer);
}

int32_t RENDERER_GL_API_CALL WGL_LogQueryPbufferARB(
    renderer_wgl_pbuffer_t pbuffer, int32_t attribute, int32_t *value)
{
    fprintf(glw_state.log_fp, "wglQueryPbufferARB\n");
    fflush(glw_state.log_fp);
    return dllQueryPbufferARB(pbuffer, attribute, value);
}

int32_t RENDERER_GL_API_CALL WGL_LogBindTexImageARB(
    renderer_wgl_pbuffer_t pbuffer, int32_t buffer)
{
    fprintf(glw_state.log_fp, "wglBindTexImageARB\n");
    fflush(glw_state.log_fp);
    return dllBindTexImageARB(pbuffer, buffer);
}

int32_t RENDERER_GL_API_CALL WGL_LogReleaseTexImageARB(
    renderer_wgl_pbuffer_t pbuffer, int32_t buffer)
{
    fprintf(glw_state.log_fp, "wglReleaseTexImageARB\n");
    fflush(glw_state.log_fp);
    return dllReleaseTexImageARB(pbuffer, buffer);
}

int32_t RENDERER_GL_API_CALL WGL_LogSetPbufferAttribARB(
    renderer_wgl_pbuffer_t pbuffer, const int32_t *attributes)
{
    fprintf(glw_state.log_fp, "wglSetPbufferAttribARB\n");
    fflush(glw_state.log_fp);
    return dllSetPbufferAttribARB(pbuffer, attributes);
}
#endif

#if !defined(WGL_DEBUG_WRAPPERS_C_PIECE) || WGL_DEBUG_WRAPPERS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004d6910..0x004d7000. The checked WGL layer preserves
 * each native return value across the unconditional GetLastError call, prints
 * a diagnostic only for a nonzero error, and then returns the saved value. */
int32_t RENDERER_GL_API_CALL WGL_CheckedCopyContext(
    renderer_wgl_render_context_t source,
    renderer_wgl_render_context_t destination, uint32_t mask)
{
    int32_t result = dllCopyContext(source, destination, mask);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf("^3wglCopyContext: GetLastError() = 0x%04x\n", error);
    return result;
}

renderer_wgl_render_context_t RENDERER_GL_API_CALL WGL_CheckedCreateContext(
    renderer_wgl_device_context_t deviceContext)
{
    renderer_wgl_render_context_t result =
        dllCreateContext(deviceContext);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf("^3wglCreateContext: GetLastError() = 0x%04x\n", error);
    return result;
}

renderer_wgl_render_context_t RENDERER_GL_API_CALL
WGL_CheckedCreateLayerContext(
    renderer_wgl_device_context_t deviceContext, int32_t layerPlane)
{
    renderer_wgl_render_context_t result =
        dllCreateLayerContext(deviceContext, layerPlane);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglCreateLayerContext: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedDeleteContext(
    renderer_wgl_render_context_t renderContext)
{
    int32_t result = dllDeleteContext(renderContext);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf("^3wglDeleteContext: GetLastError() = 0x%04x\n", error);
    return result;
}

renderer_wgl_render_context_t RENDERER_GL_API_CALL
WGL_CheckedGetCurrentContext(void)
{
    renderer_wgl_render_context_t result =
        dllGetCurrentContext();
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglGetCurrentContext: GetLastError() = 0x%04x\n", error);
    return result;
}

renderer_wgl_device_context_t RENDERER_GL_API_CALL
WGL_CheckedGetCurrentDC(void)
{
    renderer_wgl_device_context_t result = dllGetCurrentDC();
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf("^3wglGetCurrentDC: GetLastError() = 0x%04x\n", error);
    return result;
}

renderer_wgl_proc_t RENDERER_GL_API_CALL WGL_CheckedGetProcAddress(
    const char *name)
{
    renderer_wgl_proc_t result = dllGetProcAddress(name);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf("^3wglGetProcAddress: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedMakeCurrent(
    renderer_wgl_device_context_t deviceContext,
    renderer_wgl_render_context_t renderContext)
{
    int32_t result =
        dllMakeCurrent(deviceContext, renderContext);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf("^3wglMakeCurrent: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedShareLists(
    renderer_wgl_render_context_t source,
    renderer_wgl_render_context_t destination)
{
    int32_t result = dllShareLists(source, destination);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf("^3wglShareLists: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedUseFontBitmaps(
    renderer_wgl_device_context_t deviceContext, renderer_wgl_dword_t firstGlyph,
    renderer_wgl_dword_t glyphCount, renderer_wgl_dword_t listBase)
{
    int32_t result = dllUseFontBitmaps(
        deviceContext, firstGlyph, glyphCount, listBase);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf("^3wglUseFontBitmaps: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedUseFontOutlines(
    renderer_wgl_device_context_t deviceContext, renderer_wgl_dword_t firstGlyph,
    renderer_wgl_dword_t glyphCount, renderer_wgl_dword_t listBase, float deviation, float extrusion,
    int32_t format, renderer_wgl_glyph_metrics_float_t *metrics)
{
    int32_t result = dllUseFontOutlines(
        deviceContext, firstGlyph, glyphCount, listBase, deviation, extrusion,
        format, metrics);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf("^3wglUseFontOutlines: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedDescribeLayerPlane(
    renderer_wgl_device_context_t deviceContext, int32_t pixelFormat,
    int32_t layerPlane, uint32_t descriptorBytes,
    renderer_wgl_layer_plane_descriptor_t *descriptor)
{
    int32_t result = dllDescribeLayerPlane(
        deviceContext, pixelFormat, layerPlane, descriptorBytes, descriptor);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglDescribeLayerPlane: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedSetLayerPaletteEntries(
    renderer_wgl_device_context_t deviceContext, int32_t layerPlane,
    int32_t firstEntry, int32_t entryCount, const renderer_wgl_color_t *colors)
{
    int32_t result = dllSetLayerPaletteEntries(
        deviceContext, layerPlane, firstEntry, entryCount, colors);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglSetLayerPaletteEntries: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedGetLayerPaletteEntries(
    renderer_wgl_device_context_t deviceContext, int32_t layerPlane,
    int32_t firstEntry, int32_t entryCount, renderer_wgl_color_t *colors)
{
    int32_t result = dllGetLayerPaletteEntries(
        deviceContext, layerPlane, firstEntry, entryCount, colors);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglGetLayerPaletteEntries: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedRealizeLayerPalette(
    renderer_wgl_device_context_t deviceContext, int32_t layerPlane,
    int32_t realize)
{
    int32_t result = dllRealizeLayerPalette(
        deviceContext, layerPlane, realize);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglRealizeLayerPalette: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedSwapLayerBuffers(
    renderer_wgl_device_context_t deviceContext, uint32_t planes)
{
    int32_t result = dllSwapLayerBuffers(deviceContext, planes);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglSwapLayerBuffers: GetLastError() = 0x%04x\n", error);
    return result;
}

const char *RENDERER_GL_API_CALL WGL_CheckedGetExtensionsStringEXT(void)
{
    const char *result = dllGetExtensionsStringEXT();
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglGetExtensionsStringEXT: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedSwapIntervalEXT(int32_t interval)
{
    int32_t result = dllSwapIntervalEXT(interval);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf("^3wglSwapIntervalEXT: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedGetPixelFormatAttribivARB(
    renderer_wgl_device_context_t deviceContext, int32_t pixelFormat,
    int32_t layerPlane, uint32_t attributeCount, const int32_t *attributes,
    int32_t *values)
{
    int32_t result = dllGetPixelFormatAttribivARB(
        deviceContext, pixelFormat, layerPlane, attributeCount, attributes,
        values);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglGetPixelFormatAttribivARB: GetLastError() = 0x%04x\n",
            error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedGetPixelFormatAttribfvARB(
    renderer_wgl_device_context_t deviceContext, int32_t pixelFormat,
    int32_t layerPlane, uint32_t attributeCount, const int32_t *attributes,
    float *values)
{
    int32_t result = dllGetPixelFormatAttribfvARB(
        deviceContext, pixelFormat, layerPlane, attributeCount, attributes,
        values);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglGetPixelFormatAttribfvARB: GetLastError() = 0x%04x\n",
            error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedChoosePixelFormatARB(
    renderer_wgl_device_context_t deviceContext,
    const int32_t *integerAttributes, const float *floatAttributes,
    uint32_t maximumFormats, int32_t *formats, uint32_t *formatCount)
{
    int32_t result = dllChoosePixelFormatARB(
        deviceContext, integerAttributes, floatAttributes, maximumFormats,
        formats, formatCount);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglChoosePixelFormatARB: GetLastError() = 0x%04x\n", error);
    return result;
}

renderer_wgl_pbuffer_t RENDERER_GL_API_CALL WGL_CheckedCreatePbufferARB(
    renderer_wgl_device_context_t deviceContext, int32_t pixelFormat,
    int32_t width, int32_t height, const int32_t *attributes)
{
    renderer_wgl_pbuffer_t result = dllCreatePbufferARB(
        deviceContext, pixelFormat, width, height, attributes);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglCreatePbufferARB: GetLastError() = 0x%04x\n", error);
    return result;
}

renderer_wgl_device_context_t RENDERER_GL_API_CALL
WGL_CheckedGetPbufferDCARB(renderer_wgl_pbuffer_t pbuffer)
{
    renderer_wgl_device_context_t result =
        dllGetPbufferDCARB(pbuffer);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglGetPbufferDCARB: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedReleasePbufferDCARB(
    renderer_wgl_pbuffer_t pbuffer,
    renderer_wgl_device_context_t deviceContext)
{
    int32_t result =
        dllReleasePbufferDCARB(pbuffer, deviceContext);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglReleasePbufferDCARB: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedDestroyPbufferARB(
    renderer_wgl_pbuffer_t pbuffer)
{
    int32_t result = dllDestroyPbufferARB(pbuffer);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglDestroyPbufferARB: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedQueryPbufferARB(
    renderer_wgl_pbuffer_t pbuffer, int32_t attribute, int32_t *value)
{
    int32_t result = dllQueryPbufferARB(
        pbuffer, attribute, value);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglQueryPbufferARB: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedBindTexImageARB(
    renderer_wgl_pbuffer_t pbuffer, int32_t buffer)
{
    int32_t result = dllBindTexImageARB(pbuffer, buffer);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglBindTexImageARB: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedReleaseTexImageARB(
    renderer_wgl_pbuffer_t pbuffer, int32_t buffer)
{
    int32_t result = dllReleaseTexImageARB(pbuffer, buffer);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglReleaseTexImageARB: GetLastError() = 0x%04x\n", error);
    return result;
}

int32_t RENDERER_GL_API_CALL WGL_CheckedSetPbufferAttribARB(
    renderer_wgl_pbuffer_t pbuffer, const int32_t *attributes)
{
    int32_t result = dllSetPbufferAttribARB(
        pbuffer, attributes);
    uint32_t error = GetLastError();
    if (error != 0)
        Com_Printf(
            "^3wglSetPbufferAttribARB: GetLastError() = 0x%04x\n", error);
    return result;
}
#endif
