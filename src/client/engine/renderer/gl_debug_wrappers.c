#ifndef GL_DEBUG_WRAPPERS_C_DECLS
#define GL_DEBUG_WRAPPERS_C_DECLS
#include "gl_debug.h"

#include "backend.h"
#include "gl_state.h"

#include <string.h>
#endif /* GL_DEBUG_WRAPPERS_C_DECLS */

#if !defined(GL_DEBUG_WRAPPERS_C_PIECE) || GL_DEBUG_WRAPPERS_C_PIECE == 1
/* Source: CoDUOMP.exe 0x004c9b40..0x004c9b86.
 * The explicit
 * float-to-double promotion is the normal variadic promotion used by the
 * original fprintf call. Provisional name by exact role. */
void RENDERER_GL_API_CALL GL_LogAlphaFunc(uint32_t func, float reference)
{
    fprintf(glw_state.log_fp, "glAlphaFunc( %s, %f )\n",
            GL_DepthFuncToString(func), (double)reference);
    fflush(glw_state.log_fp);
    dllAlphaFunc(func, reference);
}

/* Source: CoDUOMP.exe 0x004c9b90..0x004c9bc7. */
void RENDERER_GL_API_CALL GL_LogBegin(uint32_t mode)
{
    fprintf(glw_state.log_fp, "glBegin( %s )\n",
            PrimToString(mode));
    fflush(glw_state.log_fp);
    dllBegin(mode);
}

/* Source: CoDUOMP.exe 0x004c9bd0..0x004c9c67.
 * The indexed
 * load uses 0x04888b20, 1024 pointer entries before tr.images at 0x04889b20,
 * to translate the texture ID into an image index. image_t begins with the
 * name passed to fprintf; the original numeric fallback uses va("%u"). */
void RENDERER_GL_API_CALL GL_LogBindTexture(uint32_t target,
                                            uint32_t texture)
{
    const char *textureName;
    image_t *image;

    /* Retail 0x004c9bd6..0x004c9bf8: no range check; texture 0 has no image. */
    image = texture ? R_GetImageByIndex(texture) : NULL;

    if (image)
        textureName = image->imgName;
    else
        textureName = va("%u", texture);

    if (target == GL_TEXTURE_2D) {
        fprintf(glw_state.log_fp,
                "glBindTexture( GL_TEXTURE_2D, %s )\n", textureName);
    } else if (target == GL_TEXTURE_CUBE_MAP_ARB) {
        fprintf(glw_state.log_fp,
                "glBindTexture( GL_TEXTURE_CUBE_MAP_ARB, %s )\n",
                textureName);
    } else {
        fprintf(glw_state.log_fp, "glBindTexture( 0x%x, %s )\n",
                target, textureName);
    }

    fflush(glw_state.log_fp);
    dllBindTexture(target, texture);
}

/* Source: CoDUOMP.exe 0x004c9c70..0x004c9caf. */
void RENDERER_GL_API_CALL GL_LogBindProgramARB(uint32_t target,
                                               uint32_t program)
{
    fprintf(glw_state.log_fp, "glBindProgramARB( %s, %u )\n",
            CapToString(target), program);
    fflush(glw_state.log_fp);
    dllBindProgramARB(target, program);
}

/* Source: CoDUOMP.exe 0x004c9cb0..0x004c9cde. */
void RENDERER_GL_API_CALL GL_LogBindFragmentShaderATI(uint32_t shader)
{
    fprintf(glw_state.log_fp, "glBindFragmentShaderATI( %u )\n", shader);
    fflush(glw_state.log_fp);
    dllBindFragmentShaderATI(shader);
}

/* Source: CoDUOMP.exe 0x004c9ce0..0x004c9d1f. */
void RENDERER_GL_API_CALL GL_LogBindBufferARB(uint32_t target,
                                              uint32_t buffer)
{
    fprintf(glw_state.log_fp, "glBindBufferARB( %s, %u )\n",
            CapToString(target), buffer);
    fflush(glw_state.log_fp);
    dllBindBufferARB(target, buffer);
}

/* Source: CoDUOMP.exe 0x004c9d20..0x004c9d76.
 * The original
 * i386 format uses %u for its 32-bit GLsizeiptrARB. GLsizeiptrARB is signed
 * pointer-width on native hosts; converting only for `%zu` preserves the
 * original unsigned rendering of its bits without changing the API type. */
void RENDERER_GL_API_CALL GL_LogBufferDataARB(uint32_t target, GLsizeiptrARB size,
                                              const void *data,
                                              uint32_t usage)
{
    fprintf(glw_state.log_fp, "glBufferDataARB( %s, %u, %p, %s )\n",
            CapToString(target), size, data,
            CapToString(usage));
    fflush(glw_state.log_fp);
    dllBufferDataARB(target, size, data, usage);
}

/* Source: CoDUOMP.exe 0x004c9d80..0x004c9dc6. */
void *RENDERER_GL_API_CALL GL_LogMapBufferARB(uint32_t target,
                                              uint32_t access)
{
    fprintf(glw_state.log_fp, "glMapBufferARB( %s, %s )\n",
            CapToString(target), CapToString(access));
    fflush(glw_state.log_fp);
    return dllMapBufferARB(target, access);
}

/* Source: CoDUOMP.exe 0x004c9dd0..0x004c9e07. */
uint8_t RENDERER_GL_API_CALL GL_LogUnmapBufferARB(uint32_t target)
{
    fprintf(glw_state.log_fp, "glUnmapBufferARB( %s )\n",
            CapToString(target));
    fflush(glw_state.log_fp);
    return dllUnmapBufferARB(target);
}
#endif

#if !defined(GL_DEBUG_WRAPPERS_C_PIECE) || GL_DEBUG_WRAPPERS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004c9f20..0x004c9fa6.
 * The Windows
 * stack-cookie sequence is compiler security instrumentation, not source
 * behavior; the two original 128-byte name buffers are retained. */
void RENDERER_GL_API_CALL GL_LogBlendFunc(uint32_t sourceFactor,
                                          uint32_t destinationFactor)
{
    char sourceName[128];
    char destinationName[128];

    GL_BlendFactorToString(sourceName, sourceFactor);
    GL_BlendFactorToString(destinationName, destinationFactor);
    fprintf(glw_state.log_fp, "glBlendFunc( %s, %s )\n",
            sourceName, destinationName);
    fflush(glw_state.log_fp);
    dllBlendFunc(sourceFactor, destinationFactor);
}

/* Source: CoDUOMP.exe 0x004c9fb0..0x004c9fde. */
void RENDERER_GL_API_CALL GL_LogCallList(uint32_t list)
{
    fprintf(glw_state.log_fp, "glCallList( %u )\n", list);
    fflush(glw_state.log_fp);
    dllCallList(list);
}

/* Source: CoDUOMP.exe 0x004c9fe0..0x004ca092. The four flag tests and their
 * output order follow the original instruction sequence exactly. */
void RENDERER_GL_API_CALL GL_LogClear(uint32_t mask)
{
    fprintf(glw_state.log_fp, "glClear( 0x%x = ", mask);
    if ((mask & GL_COLOR_BUFFER_BIT) != 0)
        fprintf(glw_state.log_fp, "GL_COLOR_BUFFER_BIT ");
    if ((mask & GL_DEPTH_BUFFER_BIT) != 0)
        fprintf(glw_state.log_fp, "GL_DEPTH_BUFFER_BIT ");
    if ((mask & GL_STENCIL_BUFFER_BIT) != 0)
        fprintf(glw_state.log_fp, "GL_STENCIL_BUFFER_BIT ");
    if ((mask & GL_ACCUM_BUFFER_BIT) != 0)
        fprintf(glw_state.log_fp, "GL_ACCUM_BUFFER_BIT ");
    fprintf(glw_state.log_fp, ")\n");
    fflush(glw_state.log_fp);
    dllClear(mask);
}

/* Source: CoDUOMP.exe 0x004ca0a0..0x004ca0d9. */
void RENDERER_GL_API_CALL GL_LogClearDepth(double depth)
{
    fprintf(glw_state.log_fp, "glClearDepth( %f )\n", depth);
    fflush(glw_state.log_fp);
    dllClearDepth(depth);
}

/* Source: CoDUOMP.exe 0x004ca0e0..0x004ca10e. */
void RENDERER_GL_API_CALL GL_LogClearStencil(int32_t stencil)
{
    fprintf(glw_state.log_fp, "glClearStencil( %d )\n", stencil);
    fflush(glw_state.log_fp);
    dllClearStencil(stencil);
}

/* Source: CoDUOMP.exe 0x004ca110..0x004ca157. */
void RENDERER_GL_API_CALL GL_LogColor4f(float red, float green, float blue,
                                        float alpha)
{
    fprintf(glw_state.log_fp, "glColor4f( %f,%f,%f,%f )\n",
            (double)red, (double)green, (double)blue, (double)alpha);
    fflush(glw_state.log_fp);
    dllColor4f(red, green, blue, alpha);
}

/* Source: CoDUOMP.exe 0x004ca160..0x004ca1ac. */
void RENDERER_GL_API_CALL GL_LogColor4fv(const float *color)
{
    fprintf(glw_state.log_fp, "glColor4fv( %f,%f,%f,%f )\n",
            (double)color[0], (double)color[1], (double)color[2],
            (double)color[3]);
    fflush(glw_state.log_fp);
    dllColor4fv(color);
}

/* Source: CoDUOMP.exe 0x004ca1b0..0x004ca206. */
void RENDERER_GL_API_CALL GL_LogColorPointer(int32_t size, uint32_t type,
                                              int32_t stride,
                                              const void *pointer)
{
    fprintf(glw_state.log_fp, "glColorPointer( %d, %s, %d, %s )\n",
            size, GL_TypeToString(type), stride,
            GL_MemoryPointerToString(pointer));
    fflush(glw_state.log_fp);
    dllColorPointer(size, type, stride, pointer);
}

/* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
void RENDERER_GL_API_CALL GL_LogCullFace(uint32_t mode)
{
    const char *name = mode == GL_FRONT ? "GL_FRONT" : "GL_BACK";
    fprintf(glw_state.log_fp, "glCullFace( %s )\n", name);
    fflush(glw_state.log_fp);
    dllCullFace(mode);
}

/* Source: CoDUOMP.exe 0x004ca260..0x004ca297. */
void RENDERER_GL_API_CALL GL_LogDepthFunc(uint32_t func)
{
    fprintf(glw_state.log_fp, "glDepthFunc( %s )\n",
            GL_DepthFuncToString(func));
    fflush(glw_state.log_fp);
    dllDepthFunc(func);
}

/* Source: CoDUOMP.exe 0x004ca2a0..0x004ca2ea. */
void RENDERER_GL_API_CALL GL_LogDepthMask(uint8_t enabled)
{
    const char *name;
    if (enabled == 0)
        name = "GL_FALSE";
    else if (enabled == 1)
        name = "GL_TRUE";
    else
        name = "OUT OF RANGE FOR BOOLEAN";

    fprintf(glw_state.log_fp, "glDepthMask( %s )\n", name);
    fflush(glw_state.log_fp);
    dllDepthMask(enabled);
}

/* Source: CoDUOMP.exe 0x004ca2f0..0x004ca339. */
void RENDERER_GL_API_CALL GL_LogDepthRange(double nearValue, double farValue)
{
    fprintf(glw_state.log_fp, "glDepthRange( %f, %f )\n",
            nearValue, farValue);
    fflush(glw_state.log_fp);
    dllDepthRange(nearValue, farValue);
}

/* Source: CoDUOMP.exe 0x004ca340..0x004ca377. */
void RENDERER_GL_API_CALL GL_LogDisable(uint32_t capability)
{
    fprintf(glw_state.log_fp, "glDisable( %s )\n",
            CapToString(capability));
    fflush(glw_state.log_fp);
    dllDisable(capability);
}

/* Source: CoDUOMP.exe 0x004ca380..0x004ca3b7. */
void RENDERER_GL_API_CALL GL_LogDisableClientState(uint32_t capability)
{
    fprintf(glw_state.log_fp, "glDisableClientState( %s )\n",
            CapToString(capability));
    fflush(glw_state.log_fp);
    dllDisableClientState(capability);
}

/* Source: CoDUOMP.exe 0x004ca3c0..0x004ca41d. */
void RENDERER_GL_API_CALL GL_LogDrawElements(uint32_t mode, int32_t count,
                                              uint32_t type,
                                              const void *indices)
{
    fprintf(glw_state.log_fp, "glDrawElements( %s, %d, %s, %s )\n",
            PrimToString(mode), count, GL_TypeToString(type),
            GL_MemoryPointerToString(indices));
    fflush(glw_state.log_fp);
    dllDrawElements(mode, count, type, indices);
}

/* Source: CoDUOMP.exe 0x004ca420..0x004ca490. */
void RENDERER_GL_API_CALL GL_LogDrawRangeElementsEXT(
    uint32_t mode, uint32_t start, uint32_t end, int32_t count,
    uint32_t type, const void *indices)
{
    fprintf(glw_state.log_fp,
            "glDrawRangeElementsEXT( %s, %u, %u, %d, %s, %s )\n",
            PrimToString(mode), start, end, count,
            GL_TypeToString(type), GL_MemoryPointerToString(indices));
    fflush(glw_state.log_fp);
    dllDrawRangeElementsEXT(mode, start, end, count, type,
                                         indices);
}

/* Source: CoDUOMP.exe 0x004ca490..0x004ca4c7. */
void RENDERER_GL_API_CALL GL_LogEnable(uint32_t capability)
{
    fprintf(glw_state.log_fp, "glEnable( %s )\n",
            CapToString(capability));
    fflush(glw_state.log_fp);
    dllEnable(capability);
}

/* Source: CoDUOMP.exe 0x004ca4d0..0x004ca507. */
void RENDERER_GL_API_CALL GL_LogEnableClientState(uint32_t capability)
{
    fprintf(glw_state.log_fp, "glEnableClientState( %s )\n",
            CapToString(capability));
    fflush(glw_state.log_fp);
    dllEnableClientState(capability);
}

/* Source: CoDUOMP.exe 0x004ca510..0x004ca548. The original logger deliberately
 * prints both GLenum values numerically instead of using CapToString. */
void RENDERER_GL_API_CALL GL_LogHint(uint32_t target, uint32_t mode)
{
    fprintf(glw_state.log_fp, "glHint( 0x%x, 0x%x )\n", target, mode);
    fflush(glw_state.log_fp);
    dllHint(target, mode);
}

/* Source: CoDUOMP.exe 0x004ca550..0x004ca58f and compiler jump table
 * 0x004ca590..0x004ca5a4. The hexadecimal fallback is produced through the
 * engine's rotating va() buffers exactly as in the original helper. */
const char *GL_FogParameterToString(uint32_t parameter)
{
    switch (parameter) {
    case GL_FOG_MODE:
        return "GL_FOG_MODE";
    case GL_FOG_DENSITY:
        return "GL_FOG_DENSITY";
    case GL_FOG_START:
        return "GL_FOG_START";
    case GL_FOG_END:
        return "GL_FOG_END";
    case GL_FOG_COLOR:
        return "GL_FOG_COLOR";
    default:
        return va("0x%4x", parameter);
    }
}

/* Source: CoDUOMP.exe 0x004ca5b0..0x004ca5ea. This wrapper does not flush the
 * log stream before forwarding; that omission is observable original behavior. */
void RENDERER_GL_API_CALL GL_LogFogf(uint32_t parameter, float value)
{
    fprintf(glw_state.log_fp, "glFogf( %s, %g )\n",
            GL_FogParameterToString(parameter), (double)value);
    dllFogf(parameter, value);
}

/* Source: CoDUOMP.exe 0x004ca5f0..0x004ca670. GL_FOG_COLOR logs all four
 * components; every other parameter logs only values[0]. The original wrapper
 * forwards without an explicit fflush in either branch. */
void RENDERER_GL_API_CALL GL_LogFogfv(uint32_t parameter,
                                      const float *values)
{
    if (parameter == GL_FOG_COLOR) {
        fprintf(glw_state.log_fp,
                "glFogfv( GL_FOG_COLOR, { %g, %g, %g, %g } )\n",
                (double)values[0], (double)values[1], (double)values[2],
                (double)values[3]);
    } else {
        fprintf(glw_state.log_fp, "glFogfv( %s, %g )\n",
                GL_FogParameterToString(parameter), (double)values[0]);
    }
    dllFogfv(parameter, values);
}

/* Source: CoDUOMP.exe 0x004ca670..0x004ca6a3. Like the adjacent fog wrappers,
 * this function forwards without an explicit fflush. */
void RENDERER_GL_API_CALL GL_LogFogi(uint32_t parameter, int32_t value)
{
    fprintf(glw_state.log_fp, "glFogi( %s, %i )\n",
            GL_FogParameterToString(parameter), value);
    dllFogi(parameter, value);
}

/* Source: CoDUOMP.exe 0x004ca6b0..0x004ca733. CapToString uses one shared
 * fallback buffer, so the original copies the first result before asking for
 * the second. The 1024-byte local and stack-cookie instrumentation are compiler
 * shape; retaining the local preserves the observable two-result behavior. */
void RENDERER_GL_API_CALL GL_LogPolygonMode(uint32_t face, uint32_t mode)
{
    char faceName[MAX_STRING_CHARS];

    strcpy(faceName, CapToString(face));
    fprintf(glw_state.log_fp, "glPolygonMode( %s, %s )\n",
            faceName, CapToString(mode));
    fflush(glw_state.log_fp);
    dllPolygonMode(face, mode);
}

/* Source: CoDUOMP.exe 0x004ca740..0x004ca788. */
void RENDERER_GL_API_CALL GL_LogScissor(int32_t x, int32_t y,
                                        int32_t width, int32_t height)
{
    fprintf(glw_state.log_fp, "glScissor( %d, %d, %d, %d )\n",
            x, y, width, height);
    fflush(glw_state.log_fp);
    dllScissor(x, y, width, height);
}

/* Source: CoDUOMP.exe 0x004ca790..0x004ca7e6. */
void RENDERER_GL_API_CALL GL_LogTexCoordPointer(int32_t size, uint32_t type,
                                                int32_t stride,
                                                const void *pointer)
{
    fprintf(glw_state.log_fp, "glTexCoordPointer( %d, %s, %d, %s )\n",
            size, GL_TypeToString(type), stride,
            GL_MemoryPointerToString(pointer));
    fflush(glw_state.log_fp);
    dllTexCoordPointer(size, type, stride, pointer);
}

/* Source: CoDUOMP.exe 0x004ca7f0..0x004ca888. The target is copied because
 * CapToString's fallback buffer is shared with the parameter conversion. */
void RENDERER_GL_API_CALL GL_LogTexEnvf(uint32_t target, uint32_t parameter,
                                        float value)
{
    char targetName[MAX_STRING_CHARS];

    strcpy(targetName, CapToString(target));
    fprintf(glw_state.log_fp, "glTexEnvf( %s, %s, %g )\n",
            targetName, CapToString(parameter), (double)value);
    fflush(glw_state.log_fp);
    dllTexEnvf(target, parameter, value);
}

/* Source: CoDUOMP.exe 0x004ca890..0x004ca946. Two values are copied before
 * converting the third because all three can use the same fallback buffer. */
void RENDERER_GL_API_CALL GL_LogTexEnvi(uint32_t target, uint32_t parameter,
                                        int32_t value)
{
    char targetName[MAX_STRING_CHARS];
    char valueName[MAX_STRING_CHARS];

    /* Retail names the target and value first (0x004ca8ae, 0x004ca8d3)
     * and formats the parameter name inline. */
    strcpy(targetName, CapToString(target));
    strcpy(valueName, CapToString(value));
    fprintf(glw_state.log_fp, "glTexEnvi( %s, %s, %s )\n",
            targetName, CapToString(parameter), valueName);
    fflush(glw_state.log_fp);
    dllTexEnvi(target, parameter, value);
}

/* Source: CoDUOMP.exe 0x004ca950..0x004ca997. */
void RENDERER_GL_API_CALL GL_LogTexParameterf(uint32_t target,
                                              uint32_t parameter,
                                              float value)
{
    fprintf(glw_state.log_fp, "glTexParameterf( 0x%x, 0x%x, %f )\n",
            target, parameter, (double)value);
    fflush(glw_state.log_fp);
    dllTexParameterf(target, parameter, value);
}

/* Source: CoDUOMP.exe 0x004ca9a0..0x004ca9e0. */
void RENDERER_GL_API_CALL GL_LogTexParameteri(uint32_t target,
                                              uint32_t parameter,
                                              int32_t value)
{
    fprintf(glw_state.log_fp, "glTexParameteri( 0x%x, 0x%x, 0x%x )\n",
            target, parameter, (uint32_t)value);
    fflush(glw_state.log_fp);
    dllTexParameteri(target, parameter, value);
}

/* Source: CoDUOMP.exe 0x004ca9e0..0x004caa2e. */
void RENDERER_GL_API_CALL GL_LogNormalPointer(uint32_t type, int32_t stride,
                                              const void *pointer)
{
    fprintf(glw_state.log_fp, "glNormalPointer( %s, %d, %s )\n",
            GL_TypeToString(type), stride,
            GL_MemoryPointerToString(pointer));
    fflush(glw_state.log_fp);
    dllNormalPointer(type, stride, pointer);
}

/* Source: CoDUOMP.exe 0x004caa30..0x004caa86. */
void RENDERER_GL_API_CALL GL_LogVertexPointer(int32_t size, uint32_t type,
                                              int32_t stride,
                                              const void *pointer)
{
    fprintf(glw_state.log_fp, "glVertexPointer( %d, %s, %d, %s )\n",
            size, GL_TypeToString(type), stride,
            GL_MemoryPointerToString(pointer));
    fflush(glw_state.log_fp);
    dllVertexPointer(size, type, stride, pointer);
}

/* Source: CoDUOMP.exe 0x004caa90..0x004caad8. */
void RENDERER_GL_API_CALL GL_LogViewport(int32_t x, int32_t y,
                                         int32_t width, int32_t height)
{
    fprintf(glw_state.log_fp, "glViewport( %d, %d, %d, %d )\n",
            x, y, width, height);
    fflush(glw_state.log_fp);
    dllViewport(x, y, width, height);
}

/* Source: CoDUOMP.exe 0x004caae0..0x004cab15. The logger intentionally omits
 * the condition argument from its text, but forwards it to the driver. */
void RENDERER_GL_API_CALL GL_LogSetFenceNV(uint32_t fence,
                                           uint32_t condition)
{
    fprintf(glw_state.log_fp, "glSetFenceNV( %d )\n", (int32_t)fence);
    fflush(glw_state.log_fp);
    dllSetFenceNV(fence, condition);
}

/* Source: CoDUOMP.exe 0x004cab20..0x004cab50. */
void RENDERER_GL_API_CALL GL_LogFinishFenceNV(uint32_t fence)
{
    fprintf(glw_state.log_fp, "glFinishFenceNV( %d )\n", (int32_t)fence);
    fflush(glw_state.log_fp);
    dllFinishFenceNV(fence);
}

/* Source: CoDUOMP.exe 0x004cab50..0x004cab87. The text reports the zero-based
 * texture-unit index, while the original GLenum is forwarded unchanged. */
void RENDERER_GL_API_CALL GL_LogActiveTextureARB(uint32_t texture)
{
    fprintf(glw_state.log_fp, "glActiveTextureARB( GL_TEXTURE%i_ARB )\n",
            (int32_t)(texture - GL_TEXTURE0_ARB));
    fflush(glw_state.log_fp);
    dllActiveTextureARB(texture);
}

/* Source: CoDUOMP.exe 0x004cab90..0x004cabc7. */
void RENDERER_GL_API_CALL GL_LogClientActiveTextureARB(uint32_t texture)
{
    fprintf(glw_state.log_fp,
            "glClientActiveTextureARB( GL_TEXTURE%i_ARB )\n",
            (int32_t)(texture - GL_TEXTURE0_ARB));
    fflush(glw_state.log_fp);
    dllClientActiveTextureARB(texture);
}

/* Source: CoDUOMP.exe 0x004cabd0..0x004cabf5. The original logger prints only
 * the entry-point name and forwards all three arguments unchanged. */
void RENDERER_GL_API_CALL GL_LogMultiTexCoord2fARB(uint32_t target,
                                                   float s, float t)
{
    fprintf(glw_state.log_fp, "glMultiTexCoord2fARB\n");
    fflush(glw_state.log_fp);
    dllMultiTexCoord2fARB(target, s, t);
}

/* Source: CoDUOMP.exe 0x004cac00..0x004cae95. These extension wrappers log
 * only the entry-point name, flush, and forward the complete original API
 * signature. Separate functions are retained because those signatures are an
 * important part of the renderer/platform boundary. */
void RENDERER_GL_API_CALL GL_LogLockArraysEXT(int32_t first, int32_t count)
{
    fprintf(glw_state.log_fp, "glLockArraysEXT\n");
    fflush(glw_state.log_fp);
    dllLockArraysEXT(first, count);
}

void RENDERER_GL_API_CALL GL_LogUnlockArraysEXT(void)
{
    fprintf(glw_state.log_fp, "glUnlockArraysEXT\n");
    fflush(glw_state.log_fp);
    dllUnlockArraysEXT();
}

void RENDERER_GL_API_CALL GL_LogPNTrianglesiATI(uint32_t parameter,
                                                int32_t value)
{
    fprintf(glw_state.log_fp, "glPNTrianglesiATI\n");
    fflush(glw_state.log_fp);
    dllPNTrianglesiATI(parameter, value);
}

void RENDERER_GL_API_CALL GL_LogPNTrianglesfATI(uint32_t parameter,
                                                float value)
{
    fprintf(glw_state.log_fp, "glPNTrianglesfATI\n");
    fflush(glw_state.log_fp);
    dllPNTrianglesfATI(parameter, value);
}

void RENDERER_GL_API_CALL GL_LogCompressedTexImage3DARB(
    uint32_t target, int32_t level, uint32_t internalFormat, int32_t width,
    int32_t height, int32_t depth, int32_t border, int32_t imageSize,
    const void *data)
{
    fprintf(glw_state.log_fp, "glCompressedTexImage3DARB\n");
    fflush(glw_state.log_fp);
    dllCompressedTexImage3DARB(
        target, level, internalFormat, width, height, depth, border,
        imageSize, data);
}

void RENDERER_GL_API_CALL GL_LogCompressedTexImage2DARB(
    uint32_t target, int32_t level, uint32_t internalFormat, int32_t width,
    int32_t height, int32_t border, int32_t imageSize, const void *data)
{
    fprintf(glw_state.log_fp, "glCompressedTexImage2DARB\n");
    fflush(glw_state.log_fp);
    dllCompressedTexImage2DARB(
        target, level, internalFormat, width, height, border, imageSize, data);
}

void RENDERER_GL_API_CALL GL_LogCompressedTexImage1DARB(
    uint32_t target, int32_t level, uint32_t internalFormat, int32_t width,
    int32_t border, int32_t imageSize, const void *data)
{
    fprintf(glw_state.log_fp, "glCompressedTexImage1DARB\n");
    fflush(glw_state.log_fp);
    dllCompressedTexImage1DARB(
        target, level, internalFormat, width, border, imageSize, data);
}

void RENDERER_GL_API_CALL GL_LogCompressedTexSubImage3DARB(
    uint32_t target, int32_t level, int32_t xOffset, int32_t yOffset,
    int32_t zOffset, int32_t width, int32_t height, int32_t depth,
    uint32_t format, int32_t imageSize, const void *data)
{
    fprintf(glw_state.log_fp, "glCompressedTexSubImage3DARB\n");
    fflush(glw_state.log_fp);
    dllCompressedTexSubImage3DARB(
        target, level, xOffset, yOffset, zOffset, width, height, depth,
        format, imageSize, data);
}

void RENDERER_GL_API_CALL GL_LogCompressedTexSubImage2DARB(
    uint32_t target, int32_t level, int32_t xOffset, int32_t yOffset,
    int32_t width, int32_t height, uint32_t format, int32_t imageSize,
    const void *data)
{
    fprintf(glw_state.log_fp, "glCompressedTexSubImage2DARB\n");
    fflush(glw_state.log_fp);
    dllCompressedTexSubImage2DARB(
        target, level, xOffset, yOffset, width, height, format, imageSize,
        data);
}

void RENDERER_GL_API_CALL GL_LogCompressedTexSubImage1DARB(
    uint32_t target, int32_t level, int32_t xOffset, int32_t width,
    uint32_t format, int32_t imageSize, const void *data)
{
    fprintf(glw_state.log_fp, "glCompressedTexSubImage1DARB\n");
    fflush(glw_state.log_fp);
    dllCompressedTexSubImage1DARB(
        target, level, xOffset, width, format, imageSize, data);
}

void RENDERER_GL_API_CALL GL_LogGetCompressedTexImageARB(
    uint32_t target, int32_t level, void *image)
{
    fprintf(glw_state.log_fp, "glGetCompressedTexImageARB\n");
    fflush(glw_state.log_fp);
    dllGetCompressedTexImageARB(target, level, image);
}

void RENDERER_GL_API_CALL GL_LogDeleteBuffersARB(
    int32_t count, const uint32_t *buffers)
{
    fprintf(glw_state.log_fp, "glDeleteBuffersARB\n");
    fflush(glw_state.log_fp);
    dllDeleteBuffersARB(count, buffers);
}

void RENDERER_GL_API_CALL GL_LogGenBuffersARB(int32_t count,
                                              uint32_t *buffers)
{
    fprintf(glw_state.log_fp, "glGenBuffersARB\n");
    fflush(glw_state.log_fp);
    dllGenBuffersARB(count, buffers);
}

uint8_t RENDERER_GL_API_CALL GL_LogIsBufferARB(uint32_t buffer)
{
    fprintf(glw_state.log_fp, "glIsBufferARB\n");
    fflush(glw_state.log_fp);
    return dllIsBufferARB(buffer);
}

/* Source: CoDUOMP.exe 0x004caea0..0x004cb045. These are the remaining ARB
 * buffer queries followed by the first ATI object-buffer operations. The ARB
 * offset/size arguments are native pointer-width API scalars; ATI object-buffer
 * sizes remain GLsizei (signed 32-bit) on every host. */
void RENDERER_GL_API_CALL GL_LogBufferSubDataARB(
    uint32_t target, GLintptrARB offset, GLsizeiptrARB size, const void *data)
{
    fprintf(glw_state.log_fp, "glBufferSubDataARB\n");
    fflush(glw_state.log_fp);
    dllBufferSubDataARB(target, offset, size, data);
}

void RENDERER_GL_API_CALL GL_LogGetBufferSubDataARB(
    uint32_t target, GLintptrARB offset, GLsizeiptrARB size, void *data)
{
    fprintf(glw_state.log_fp, "glGetBufferSubDataARB\n");
    fflush(glw_state.log_fp);
    dllGetBufferSubDataARB(target, offset, size, data);
}

void RENDERER_GL_API_CALL GL_LogGetBufferParameterivARB(
    uint32_t target, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetBufferParameterivARB\n");
    fflush(glw_state.log_fp);
    dllGetBufferParameterivARB(target, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetBufferPointervARB(
    uint32_t target, uint32_t parameter, void **pointer)
{
    fprintf(glw_state.log_fp, "glGetBufferPointervARB\n");
    fflush(glw_state.log_fp);
    dllGetBufferPointervARB(target, parameter, pointer);
}

uint32_t RENDERER_GL_API_CALL GL_LogNewObjectBufferATI(
    int32_t size, const void *data, uint32_t usage)
{
    fprintf(glw_state.log_fp, "glNewObjectBufferATI\n");
    fflush(glw_state.log_fp);
    return dllNewObjectBufferATI(size, data, usage);
}

uint8_t RENDERER_GL_API_CALL GL_LogIsObjectBufferATI(uint32_t buffer)
{
    fprintf(glw_state.log_fp, "glIsObjectBufferATI\n");
    fflush(glw_state.log_fp);
    return dllIsObjectBufferATI(buffer);
}

void RENDERER_GL_API_CALL GL_LogUpdateObjectBufferATI(
    uint32_t buffer, uint32_t offset, int32_t size, const void *data,
    uint32_t preserveMode)
{
    fprintf(glw_state.log_fp, "glUpdateObjectBufferATI\n");
    fflush(glw_state.log_fp);
    dllUpdateObjectBufferATI(
        buffer, offset, size, data, preserveMode);
}

void RENDERER_GL_API_CALL GL_LogGetObjectBufferfvATI(
    uint32_t buffer, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetObjectBufferfvATI\n");
    fflush(glw_state.log_fp);
    dllGetObjectBufferfvATI(buffer, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetObjectBufferivATI(
    uint32_t buffer, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetObjectBufferivATI\n");
    fflush(glw_state.log_fp);
    dllGetObjectBufferivATI(buffer, parameter, values);
}

/* Source: CoDUOMP.exe 0x004cb050..0x004cb225. ATI object/element-array logging
 * continues the same name-only, flush, then forward pattern. */
void RENDERER_GL_API_CALL GL_LogFreeObjectBufferATI(uint32_t buffer)
{
    fprintf(glw_state.log_fp, "glFreeObjectBufferATI\n");
    fflush(glw_state.log_fp);
    dllFreeObjectBufferATI(buffer);
}

void RENDERER_GL_API_CALL GL_LogArrayObjectATI(
    uint32_t array, int32_t size, uint32_t type, int32_t stride,
    uint32_t buffer, uint32_t offset)
{
    fprintf(glw_state.log_fp, "glArrayObjectATI\n");
    fflush(glw_state.log_fp);
    dllArrayObjectATI(array, size, type, stride, buffer, offset);
}

void RENDERER_GL_API_CALL GL_LogGetArrayObjectfvATI(
    uint32_t array, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetArrayObjectfvATI\n");
    fflush(glw_state.log_fp);
    dllGetArrayObjectfvATI(array, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetArrayObjectivATI(
    uint32_t array, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetArrayObjectivATI\n");
    fflush(glw_state.log_fp);
    dllGetArrayObjectivATI(array, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogVariantArrayObjectATI(
    uint32_t id, uint32_t type, int32_t stride, uint32_t buffer,
    uint32_t offset)
{
    fprintf(glw_state.log_fp, "glVariantArrayObjectATI\n");
    fflush(glw_state.log_fp);
    dllVariantArrayObjectATI(id, type, stride, buffer, offset);
}

void RENDERER_GL_API_CALL GL_LogGetVariantArrayObjectfvATI(
    uint32_t id, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetVariantArrayObjectfvATI\n");
    fflush(glw_state.log_fp);
    dllGetVariantArrayObjectfvATI(id, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetVariantArrayObjectivATI(
    uint32_t id, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetVariantArrayObjectivATI\n");
    fflush(glw_state.log_fp);
    dllGetVariantArrayObjectivATI(id, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogElementPointerATI(
    uint32_t type, const void *pointer)
{
    fprintf(glw_state.log_fp, "glElementPointerATI\n");
    fflush(glw_state.log_fp);
    dllElementPointerATI(type, pointer);
}

void RENDERER_GL_API_CALL GL_LogDrawElementArrayATI(
    uint32_t mode, int32_t count)
{
    fprintf(glw_state.log_fp, "glDrawElementArrayATI\n");
    fflush(glw_state.log_fp);
    dllDrawElementArrayATI(mode, count);
}

void RENDERER_GL_API_CALL GL_LogDrawRangeElementArrayATI(
    uint32_t mode, uint32_t start, uint32_t end, int32_t count)
{
    fprintf(glw_state.log_fp, "glDrawRangeElementArrayATI\n");
    fflush(glw_state.log_fp);
    dllDrawRangeElementArrayATI(mode, start, end, count);
}

/* Source: CoDUOMP.exe 0x004cb230..0x004cb3d5. NV vertex-array memory and fence
 * wrappers retain their true return and pointer types while logging only the
 * entry-point name. The Windows-specific wgl names are exposed here without
 * making the allocator storage itself platform-specific. */
void RENDERER_GL_API_CALL GL_LogFlushVertexArrayRangeNV(void)
{
    fprintf(glw_state.log_fp, "glFlushVertexArrayRangeNV\n");
    fflush(glw_state.log_fp);
    dllFlushVertexArrayRangeNV();
}

void RENDERER_GL_API_CALL GL_LogVertexArrayRangeNV(
    int32_t length, const void *pointer)
{
    fprintf(glw_state.log_fp, "glVertexArrayRangeNV\n");
    fflush(glw_state.log_fp);
    dllVertexArrayRangeNV(length, pointer);
}

void *RENDERER_GL_API_CALL GL_LogAllocateMemoryNV(
    int32_t size, float readFrequency, float writeFrequency, float priority)
{
    fprintf(glw_state.log_fp, "wglAllocateMemoryNV\n");
    fflush(glw_state.log_fp);
    return dllAllocateMemoryNV(
        size, readFrequency, writeFrequency, priority);
}

void RENDERER_GL_API_CALL GL_LogFreeMemoryNV(void *memory)
{
    fprintf(glw_state.log_fp, "wglFreeMemoryNV\n");
    fflush(glw_state.log_fp);
    dllFreeMemoryNV(memory);
}

void RENDERER_GL_API_CALL GL_LogDeleteFencesNV(
    int32_t count, const uint32_t *fences)
{
    fprintf(glw_state.log_fp, "glDeleteFencesNV\n");
    fflush(glw_state.log_fp);
    dllDeleteFencesNV(count, fences);
}

void RENDERER_GL_API_CALL GL_LogGenFencesNV(int32_t count, uint32_t *fences)
{
    fprintf(glw_state.log_fp, "glGenFencesNV\n");
    fflush(glw_state.log_fp);
    dllGenFencesNV(count, fences);
}

uint8_t RENDERER_GL_API_CALL GL_LogIsFenceNV(uint32_t fence)
{
    fprintf(glw_state.log_fp, "glIsFenceNV\n");
    fflush(glw_state.log_fp);
    return dllIsFenceNV(fence);
}

uint8_t RENDERER_GL_API_CALL GL_LogTestFenceNV(uint32_t fence)
{
    fprintf(glw_state.log_fp, "glTestFenceNV\n");
    fflush(glw_state.log_fp);
    return dllTestFenceNV(fence);
}

void RENDERER_GL_API_CALL GL_LogGetFenceivNV(
    uint32_t fence, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetFenceivNV\n");
    fflush(glw_state.log_fp);
    dllGetFenceivNV(fence, parameter, values);
}

/* Source: CoDUOMP.exe 0x004cb3e0..0x004cb585. NV register-combiner wrappers
 * log only their names, then forward their complete typed APIs. */
void RENDERER_GL_API_CALL GL_LogCombinerParameterfvNV(
    uint32_t parameter, const float *values)
{
    fprintf(glw_state.log_fp, "glCombinerParameterfvNV\n");
    fflush(glw_state.log_fp);
    dllCombinerParameterfvNV(parameter, values);
}

void RENDERER_GL_API_CALL GL_LogCombinerParameterfNV(
    uint32_t parameter, float value)
{
    fprintf(glw_state.log_fp, "glCombinerParameterfNV\n");
    fflush(glw_state.log_fp);
    dllCombinerParameterfNV(parameter, value);
}

void RENDERER_GL_API_CALL GL_LogCombinerParameterivNV(
    uint32_t parameter, const int32_t *values)
{
    fprintf(glw_state.log_fp, "glCombinerParameterivNV\n");
    fflush(glw_state.log_fp);
    dllCombinerParameterivNV(parameter, values);
}

void RENDERER_GL_API_CALL GL_LogCombinerParameteriNV(
    uint32_t parameter, int32_t value)
{
    fprintf(glw_state.log_fp, "glCombinerParameteriNV\n");
    fflush(glw_state.log_fp);
    dllCombinerParameteriNV(parameter, value);
}

void RENDERER_GL_API_CALL GL_LogCombinerInputNV(
    uint32_t stage, uint32_t portion, uint32_t variable, uint32_t input,
    uint32_t mapping, uint32_t componentUsage)
{
    fprintf(glw_state.log_fp, "glCombinerInputNV\n");
    fflush(glw_state.log_fp);
    dllCombinerInputNV(
        stage, portion, variable, input, mapping, componentUsage);
}

void RENDERER_GL_API_CALL GL_LogCombinerOutputNV(
    uint32_t stage, uint32_t portion, uint32_t abOutput, uint32_t cdOutput,
    uint32_t sumOutput, uint32_t scale, uint32_t bias,
    uint8_t abDotProduct, uint8_t cdDotProduct, uint8_t muxSum)
{
    fprintf(glw_state.log_fp, "glCombinerOutputNV\n");
    fflush(glw_state.log_fp);
    dllCombinerOutputNV(
        stage, portion, abOutput, cdOutput, sumOutput, scale, bias,
        abDotProduct, cdDotProduct, muxSum);
}

void RENDERER_GL_API_CALL GL_LogFinalCombinerInputNV(
    uint32_t variable, uint32_t input, uint32_t mapping,
    uint32_t componentUsage)
{
    fprintf(glw_state.log_fp, "glFinalCombinerInputNV\n");
    fflush(glw_state.log_fp);
    dllFinalCombinerInputNV(
        variable, input, mapping, componentUsage);
}

void RENDERER_GL_API_CALL GL_LogGetCombinerInputParameterfvNV(
    uint32_t stage, uint32_t portion, uint32_t variable, uint32_t parameter,
    float *values)
{
    fprintf(glw_state.log_fp, "glGetCombinerInputParameterfvNV\n");
    fflush(glw_state.log_fp);
    dllGetCombinerInputParameterfvNV(
        stage, portion, variable, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetCombinerInputParameterivNV(
    uint32_t stage, uint32_t portion, uint32_t variable, uint32_t parameter,
    int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetCombinerInputParameterivNV\n");
    fflush(glw_state.log_fp);
    dllGetCombinerInputParameterivNV(
        stage, portion, variable, parameter, values);
}

/* Source: CoDUOMP.exe 0x004cb590..0x004cb915. The remaining NV register-
 * combiner queries and ATI fragment-shader wrappers log only their names and
 * forward the complete extension APIs. */
void RENDERER_GL_API_CALL GL_LogGetCombinerOutputParameterfvNV(
    uint32_t stage, uint32_t portion, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetCombinerOutputParameterfvNV\n");
    fflush(glw_state.log_fp);
    dllGetCombinerOutputParameterfvNV(
        stage, portion, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetCombinerOutputParameterivNV(
    uint32_t stage, uint32_t portion, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetCombinerOutputParameterivNV\n");
    fflush(glw_state.log_fp);
    dllGetCombinerOutputParameterivNV(
        stage, portion, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetFinalCombinerInputParameterfvNV(
    uint32_t variable, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetFinalCombinerInputParameterfvNV\n");
    fflush(glw_state.log_fp);
    dllGetFinalCombinerInputParameterfvNV(
        variable, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetFinalCombinerInputParameterivNV(
    uint32_t variable, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetFinalCombinerInputParameterivNV\n");
    fflush(glw_state.log_fp);
    dllGetFinalCombinerInputParameterivNV(
        variable, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogCombinerStageParameterfvNV(
    uint32_t stage, uint32_t parameter, const float *values)
{
    fprintf(glw_state.log_fp, "glCombinerStageParameterfvNV\n");
    fflush(glw_state.log_fp);
    dllCombinerStageParameterfvNV(stage, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetCombinerStageParameterfvNV(
    uint32_t stage, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetCombinerStageParameterfvNV\n");
    fflush(glw_state.log_fp);
    dllGetCombinerStageParameterfvNV(stage, parameter, values);
}

uint32_t RENDERER_GL_API_CALL GL_LogGenFragmentShadersATI(uint32_t range)
{
    fprintf(glw_state.log_fp, "glGenFragmentShadersATI\n");
    fflush(glw_state.log_fp);
    return dllGenFragmentShadersATI(range);
}

void RENDERER_GL_API_CALL GL_LogDeleteFragmentShaderATI(uint32_t shader)
{
    fprintf(glw_state.log_fp, "glDeleteFragmentShaderATI\n");
    fflush(glw_state.log_fp);
    dllDeleteFragmentShaderATI(shader);
}

void RENDERER_GL_API_CALL GL_LogBeginFragmentShaderATI(void)
{
    fprintf(glw_state.log_fp, "glBeginFragmentShaderATI\n");
    fflush(glw_state.log_fp);
    dllBeginFragmentShaderATI();
}

void RENDERER_GL_API_CALL GL_LogEndFragmentShaderATI(void)
{
    fprintf(glw_state.log_fp, "glEndFragmentShaderATI\n");
    fflush(glw_state.log_fp);
    dllEndFragmentShaderATI();
}

void RENDERER_GL_API_CALL GL_LogPassTexCoordATI(
    uint32_t destination, uint32_t coordinate, uint32_t swizzle)
{
    fprintf(glw_state.log_fp, "glPassTexCoordATI\n");
    fflush(glw_state.log_fp);
    dllPassTexCoordATI(destination, coordinate, swizzle);
}

void RENDERER_GL_API_CALL GL_LogSampleMapATI(
    uint32_t destination, uint32_t interpolation, uint32_t swizzle)
{
    fprintf(glw_state.log_fp, "glSampleMapATI\n");
    fflush(glw_state.log_fp);
    dllSampleMapATI(destination, interpolation, swizzle);
}

void RENDERER_GL_API_CALL GL_LogColorFragmentOp1ATI(
    uint32_t operation, uint32_t destination, uint32_t destinationMask,
    uint32_t destinationModifier, uint32_t argument1,
    uint32_t argument1Replication, uint32_t argument1Modifier)
{
    fprintf(glw_state.log_fp, "glColorFragmentOp1ATI\n");
    fflush(glw_state.log_fp);
    dllColorFragmentOp1ATI(
        operation, destination, destinationMask, destinationModifier,
        argument1, argument1Replication, argument1Modifier);
}

void RENDERER_GL_API_CALL GL_LogColorFragmentOp2ATI(
    uint32_t operation, uint32_t destination, uint32_t destinationMask,
    uint32_t destinationModifier, uint32_t argument1,
    uint32_t argument1Replication, uint32_t argument1Modifier,
    uint32_t argument2, uint32_t argument2Replication,
    uint32_t argument2Modifier)
{
    fprintf(glw_state.log_fp, "glColorFragmentOp2ATI\n");
    fflush(glw_state.log_fp);
    dllColorFragmentOp2ATI(
        operation, destination, destinationMask, destinationModifier,
        argument1, argument1Replication, argument1Modifier, argument2,
        argument2Replication, argument2Modifier);
}

void RENDERER_GL_API_CALL GL_LogColorFragmentOp3ATI(
    uint32_t operation, uint32_t destination, uint32_t destinationMask,
    uint32_t destinationModifier, uint32_t argument1,
    uint32_t argument1Replication, uint32_t argument1Modifier,
    uint32_t argument2, uint32_t argument2Replication,
    uint32_t argument2Modifier, uint32_t argument3,
    uint32_t argument3Replication, uint32_t argument3Modifier)
{
    fprintf(glw_state.log_fp, "glColorFragmentOp3ATI\n");
    fflush(glw_state.log_fp);
    dllColorFragmentOp3ATI(
        operation, destination, destinationMask, destinationModifier,
        argument1, argument1Replication, argument1Modifier, argument2,
        argument2Replication, argument2Modifier, argument3,
        argument3Replication, argument3Modifier);
}

void RENDERER_GL_API_CALL GL_LogAlphaFragmentOp1ATI(
    uint32_t operation, uint32_t destination, uint32_t destinationModifier,
    uint32_t argument1, uint32_t argument1Replication,
    uint32_t argument1Modifier)
{
    fprintf(glw_state.log_fp, "glAlphaFragmentOp1ATI\n");
    fflush(glw_state.log_fp);
    dllAlphaFragmentOp1ATI(
        operation, destination, destinationModifier, argument1,
        argument1Replication, argument1Modifier);
}

void RENDERER_GL_API_CALL GL_LogAlphaFragmentOp2ATI(
    uint32_t operation, uint32_t destination, uint32_t destinationModifier,
    uint32_t argument1, uint32_t argument1Replication,
    uint32_t argument1Modifier, uint32_t argument2,
    uint32_t argument2Replication, uint32_t argument2Modifier)
{
    fprintf(glw_state.log_fp, "glAlphaFragmentOp2ATI\n");
    fflush(glw_state.log_fp);
    dllAlphaFragmentOp2ATI(
        operation, destination, destinationModifier, argument1,
        argument1Replication, argument1Modifier, argument2,
        argument2Replication, argument2Modifier);
}

void RENDERER_GL_API_CALL GL_LogAlphaFragmentOp3ATI(
    uint32_t operation, uint32_t destination, uint32_t destinationModifier,
    uint32_t argument1, uint32_t argument1Replication,
    uint32_t argument1Modifier, uint32_t argument2,
    uint32_t argument2Replication, uint32_t argument2Modifier,
    uint32_t argument3, uint32_t argument3Replication,
    uint32_t argument3Modifier)
{
    fprintf(glw_state.log_fp, "glAlphaFragmentOp3ATI\n");
    fflush(glw_state.log_fp);
    dllAlphaFragmentOp3ATI(
        operation, destination, destinationModifier, argument1,
        argument1Replication, argument1Modifier, argument2,
        argument2Replication, argument2Modifier, argument3,
        argument3Replication, argument3Modifier);
}

void RENDERER_GL_API_CALL GL_LogSetFragmentShaderConstantATI(
    uint32_t destination, const float *value)
{
    fprintf(glw_state.log_fp, "glSetFragmentShaderConstantATI\n");
    fflush(glw_state.log_fp);
    dllSetFragmentShaderConstantATI(destination, value);
}

/* Source: CoDUOMP.exe 0x004cb920..0x004cbbe5. ARB vertex-attribute scalar
 * wrappers log only their names and then forward the exact extension API.
 * The 1d/2d/3d/4d machine bodies copy each 64-bit argument through x87 before
 * the stdcall driver call; the typed double parameters preserve that ABI-level
 * forwarding without embedding 32-bit stack arithmetic in maintained source. */
void RENDERER_GL_API_CALL GL_LogVertexAttrib1sARB(
    uint32_t index, int16_t x)
{
    fprintf(glw_state.log_fp, "glVertexAttrib1sARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib1sARB(index, x);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib1fARB(uint32_t index, float x)
{
    fprintf(glw_state.log_fp, "glVertexAttrib1fARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib1fARB(index, x);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib1dARB(uint32_t index, double x)
{
    fprintf(glw_state.log_fp, "glVertexAttrib1dARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib1dARB(index, x);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib2sARB(
    uint32_t index, int16_t x, int16_t y)
{
    fprintf(glw_state.log_fp, "glVertexAttrib2sARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib2sARB(index, x, y);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib2fARB(
    uint32_t index, float x, float y)
{
    fprintf(glw_state.log_fp, "glVertexAttrib2fARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib2fARB(index, x, y);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib2dARB(
    uint32_t index, double x, double y)
{
    fprintf(glw_state.log_fp, "glVertexAttrib2dARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib2dARB(index, x, y);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib3sARB(
    uint32_t index, int16_t x, int16_t y, int16_t z)
{
    fprintf(glw_state.log_fp, "glVertexAttrib3sARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib3sARB(index, x, y, z);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib3fARB(
    uint32_t index, float x, float y, float z)
{
    fprintf(glw_state.log_fp, "glVertexAttrib3fARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib3fARB(index, x, y, z);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib3dARB(
    uint32_t index, double x, double y, double z)
{
    fprintf(glw_state.log_fp, "glVertexAttrib3dARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib3dARB(index, x, y, z);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4sARB(
    uint32_t index, int16_t x, int16_t y, int16_t z, int16_t w)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4sARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4sARB(index, x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4fARB(
    uint32_t index, float x, float y, float z, float w)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4fARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4fARB(index, x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4dARB(
    uint32_t index, double x, double y, double z, double w)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4dARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4dARB(index, x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4NubARB(
    uint32_t index, uint8_t x, uint8_t y, uint8_t z, uint8_t w)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4NubARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4NubARB(index, x, y, z, w);
}

/* Source: CoDUOMP.exe 0x004cbbf0..0x004cc0c5. ARB vertex-attribute vector,
 * array-pointer, and array-toggle wrappers; each body is the same proven
 * log/flush/tail-forward shape with the extension's exact typed signature. */
void RENDERER_GL_API_CALL GL_LogVertexAttrib1svARB(
    uint32_t index, const int16_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib1svARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib1svARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib1fvARB(
    uint32_t index, const float *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib1fvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib1fvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib1dvARB(
    uint32_t index, const double *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib1dvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib1dvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib2svARB(
    uint32_t index, const int16_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib2svARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib2svARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib2fvARB(
    uint32_t index, const float *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib2fvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib2fvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib2dvARB(
    uint32_t index, const double *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib2dvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib2dvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib3svARB(
    uint32_t index, const int16_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib3svARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib3svARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib3fvARB(
    uint32_t index, const float *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib3fvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib3fvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib3dvARB(
    uint32_t index, const double *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib3dvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib3dvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4bvARB(
    uint32_t index, const int8_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4bvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4bvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4svARB(
    uint32_t index, const int16_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4svARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4svARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4ivARB(
    uint32_t index, const int32_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4ivARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4ivARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4ubvARB(
    uint32_t index, const uint8_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4ubvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4ubvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4usvARB(
    uint32_t index, const uint16_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4usvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4usvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4uivARB(
    uint32_t index, const uint32_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4uivARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4uivARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4fvARB(
    uint32_t index, const float *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4fvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4fvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4dvARB(
    uint32_t index, const double *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4dvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4dvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4NbvARB(
    uint32_t index, const int8_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4NbvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4NbvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4NsvARB(
    uint32_t index, const int16_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4NsvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4NsvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4NivARB(
    uint32_t index, const int32_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4NivARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4NivARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4NubvARB(
    uint32_t index, const uint8_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4NubvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4NubvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4NusvARB(
    uint32_t index, const uint16_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4NusvARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4NusvARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttrib4NuivARB(
    uint32_t index, const uint32_t *values)
{
    fprintf(glw_state.log_fp, "glVertexAttrib4NuivARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttrib4NuivARB(index, values);
}

void RENDERER_GL_API_CALL GL_LogVertexAttribPointerARB(
    uint32_t index, int32_t size, uint32_t type, uint8_t normalized,
    int32_t stride, const void *pointer)
{
    fprintf(glw_state.log_fp, "glVertexAttribPointerARB\n");
    fflush(glw_state.log_fp);
    dllVertexAttribPointerARB(
        index, size, type, normalized, stride, pointer);
}

void RENDERER_GL_API_CALL GL_LogEnableVertexAttribArrayARB(uint32_t index)
{
    fprintf(glw_state.log_fp, "glEnableVertexAttribArrayARB\n");
    fflush(glw_state.log_fp);
    dllEnableVertexAttribArrayARB(index);
}

void RENDERER_GL_API_CALL GL_LogDisableVertexAttribArrayARB(uint32_t index)
{
    fprintf(glw_state.log_fp, "glDisableVertexAttribArrayARB\n");
    fflush(glw_state.log_fp);
    dllDisableVertexAttribArrayARB(index);
}

/* Source: CoDUOMP.exe 0x004cc0d0..0x004cc545. ARB program creation,
 * parameter, and query wrappers log only their names before forwarding the
 * exact extension APIs. The two scalar-double setters have explicit x87
 * forwarding in the original and clean 40 bytes of stdcall arguments,
 * proving two 32-bit selectors followed by four 64-bit values. */
void RENDERER_GL_API_CALL GL_LogProgramStringARB(
    uint32_t target, uint32_t format, int32_t length, const void *string)
{
    fprintf(glw_state.log_fp, "glProgramStringARB\n");
    fflush(glw_state.log_fp);
    dllProgramStringARB(target, format, length, string);
}

void RENDERER_GL_API_CALL GL_LogDeleteProgramsARB(
    int32_t count, const uint32_t *programs)
{
    fprintf(glw_state.log_fp, "glDeleteProgramsARB\n");
    fflush(glw_state.log_fp);
    dllDeleteProgramsARB(count, programs);
}

void RENDERER_GL_API_CALL GL_LogGenProgramsARB(
    int32_t count, uint32_t *programs)
{
    fprintf(glw_state.log_fp, "glGenProgramsARB\n");
    fflush(glw_state.log_fp);
    dllGenProgramsARB(count, programs);
}

void RENDERER_GL_API_CALL GL_LogProgramEnvParameter4fARB(
    uint32_t target, uint32_t index, float x, float y, float z, float w)
{
    fprintf(glw_state.log_fp, "glProgramEnvParameter4fARB\n");
    fflush(glw_state.log_fp);
    dllProgramEnvParameter4fARB(target, index, x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogProgramEnvParameter4dARB(
    uint32_t target, uint32_t index,
    double x, double y, double z, double w)
{
    fprintf(glw_state.log_fp, "glProgramEnvParameter4dARB\n");
    fflush(glw_state.log_fp);
    dllProgramEnvParameter4dARB(target, index, x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogProgramEnvParameter4fvARB(
    uint32_t target, uint32_t index, const float *values)
{
    fprintf(glw_state.log_fp, "glProgramEnvParameter4fvARB\n");
    fflush(glw_state.log_fp);
    dllProgramEnvParameter4fvARB(target, index, values);
}

void RENDERER_GL_API_CALL GL_LogProgramEnvParameter4dvARB(
    uint32_t target, uint32_t index, const double *values)
{
    fprintf(glw_state.log_fp, "glProgramEnvParameter4dvARB\n");
    fflush(glw_state.log_fp);
    dllProgramEnvParameter4dvARB(target, index, values);
}

void RENDERER_GL_API_CALL GL_LogProgramLocalParameter4fARB(
    uint32_t target, uint32_t index, float x, float y, float z, float w)
{
    fprintf(glw_state.log_fp, "glProgramLocalParameter4fARB\n");
    fflush(glw_state.log_fp);
    dllProgramLocalParameter4fARB(target, index, x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogProgramLocalParameter4dARB(
    uint32_t target, uint32_t index,
    double x, double y, double z, double w)
{
    fprintf(glw_state.log_fp, "glProgramLocalParameter4dARB\n");
    fflush(glw_state.log_fp);
    dllProgramLocalParameter4dARB(target, index, x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogProgramLocalParameter4fvARB(
    uint32_t target, uint32_t index, const float *values)
{
    fprintf(glw_state.log_fp, "glProgramLocalParameter4fvARB\n");
    fflush(glw_state.log_fp);
    dllProgramLocalParameter4fvARB(target, index, values);
}

void RENDERER_GL_API_CALL GL_LogProgramLocalParameter4dvARB(
    uint32_t target, uint32_t index, const double *values)
{
    fprintf(glw_state.log_fp, "glProgramLocalParameter4dvARB\n");
    fflush(glw_state.log_fp);
    dllProgramLocalParameter4dvARB(target, index, values);
}

void RENDERER_GL_API_CALL GL_LogGetProgramEnvParameterfvARB(
    uint32_t target, uint32_t index, float *values)
{
    fprintf(glw_state.log_fp, "glGetProgramEnvParameterfvARB\n");
    fflush(glw_state.log_fp);
    dllGetProgramEnvParameterfvARB(target, index, values);
}

void RENDERER_GL_API_CALL GL_LogGetProgramEnvParameterdvARB(
    uint32_t target, uint32_t index, double *values)
{
    fprintf(glw_state.log_fp, "glGetProgramEnvParameterdvARB\n");
    fflush(glw_state.log_fp);
    dllGetProgramEnvParameterdvARB(target, index, values);
}

void RENDERER_GL_API_CALL GL_LogGetProgramLocalParameterfvARB(
    uint32_t target, uint32_t index, float *values)
{
    fprintf(glw_state.log_fp, "glGetProgramLocalParameterfvARB\n");
    fflush(glw_state.log_fp);
    dllGetProgramLocalParameterfvARB(target, index, values);
}

void RENDERER_GL_API_CALL GL_LogGetProgramLocalParameterdvARB(
    uint32_t target, uint32_t index, double *values)
{
    fprintf(glw_state.log_fp, "glGetProgramLocalParameterdvARB\n");
    fflush(glw_state.log_fp);
    dllGetProgramLocalParameterdvARB(target, index, values);
}

void RENDERER_GL_API_CALL GL_LogGetProgramivARB(
    uint32_t target, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetProgramivARB\n");
    fflush(glw_state.log_fp);
    dllGetProgramivARB(target, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetProgramStringARB(
    uint32_t target, uint32_t parameter, void *string)
{
    fprintf(glw_state.log_fp, "glGetProgramStringARB\n");
    fflush(glw_state.log_fp);
    dllGetProgramStringARB(target, parameter, string);
}

void RENDERER_GL_API_CALL GL_LogGetVertexAttribdvARB(
    uint32_t index, uint32_t parameter, double *values)
{
    fprintf(glw_state.log_fp, "glGetVertexAttribdvARB\n");
    fflush(glw_state.log_fp);
    dllGetVertexAttribdvARB(index, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetVertexAttribfvARB(
    uint32_t index, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetVertexAttribfvARB\n");
    fflush(glw_state.log_fp);
    dllGetVertexAttribfvARB(index, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetVertexAttribivARB(
    uint32_t index, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetVertexAttribivARB\n");
    fflush(glw_state.log_fp);
    dllGetVertexAttribivARB(index, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetVertexAttribPointervARB(
    uint32_t index, uint32_t parameter, void **pointer)
{
    fprintf(glw_state.log_fp, "glGetVertexAttribPointervARB\n");
    fflush(glw_state.log_fp);
    dllGetVertexAttribPointervARB(index, parameter, pointer);
}

uint8_t RENDERER_GL_API_CALL GL_LogIsProgramARB(uint32_t program)
{
    fprintf(glw_state.log_fp, "glIsProgramARB\n");
    fflush(glw_state.log_fp);
    return dllIsProgramARB(program);
}

/* Source: CoDUOMP.exe 0x004cc550..0x004cc6f5. Core OpenGL accumulation,
 * bitmap/list, clear, and clipping wrappers. Each logs its API name, flushes
 * the log stream, and tail-forwards the complete typed call. */
void RENDERER_GL_API_CALL GL_LogAccum(uint32_t operation, float value)
{
    fprintf(glw_state.log_fp, "glAccum\n");
    fflush(glw_state.log_fp);
    dllAccum(operation, value);
}

uint8_t RENDERER_GL_API_CALL GL_LogAreTexturesResident(
    int32_t count, const uint32_t *textures, uint8_t *residences)
{
    fprintf(glw_state.log_fp, "glAreTexturesResident\n");
    fflush(glw_state.log_fp);
    return dllAreTexturesResident(count, textures, residences);
}

void RENDERER_GL_API_CALL GL_LogArrayElement(int32_t index)
{
    fprintf(glw_state.log_fp, "glArrayElement\n");
    fflush(glw_state.log_fp);
    dllArrayElement(index);
}

void RENDERER_GL_API_CALL GL_LogBitmap(
    int32_t width, int32_t height, float xOrigin, float yOrigin,
    float xMove, float yMove, const uint8_t *bitmap)
{
    fprintf(glw_state.log_fp, "glBitmap\n");
    fflush(glw_state.log_fp);
    dllBitmap(
        width, height, xOrigin, yOrigin, xMove, yMove, bitmap);
}

void RENDERER_GL_API_CALL GL_LogCallLists(
    int32_t count, uint32_t type, const void *lists)
{
    fprintf(glw_state.log_fp, "glCallLists\n");
    fflush(glw_state.log_fp);
    dllCallLists(count, type, lists);
}

void RENDERER_GL_API_CALL GL_LogClearAccum(
    float red, float green, float blue, float alpha)
{
    fprintf(glw_state.log_fp, "glClearAccum\n");
    fflush(glw_state.log_fp);
    dllClearAccum(red, green, blue, alpha);
}

void RENDERER_GL_API_CALL GL_LogClearColor(
    float red, float green, float blue, float alpha)
{
    fprintf(glw_state.log_fp, "glClearColor\n");
    fflush(glw_state.log_fp);
    dllClearColor(red, green, blue, alpha);
}

void RENDERER_GL_API_CALL GL_LogClearIndex(float index)
{
    fprintf(glw_state.log_fp, "glClearIndex\n");
    fflush(glw_state.log_fp);
    dllClearIndex(index);
}

void RENDERER_GL_API_CALL GL_LogClipPlane(
    uint32_t plane, const double *equation)
{
    fprintf(glw_state.log_fp, "glClipPlane\n");
    fflush(glw_state.log_fp);
    dllClipPlane(plane, equation);
}

/* Source: CoDUOMP.exe 0x004cc700..0x004cca05. Complete core OpenGL Color3
 * scalar/vector family. glColor3d's x87 forwarding and `ret 0x18` prove three
 * 64-bit scalar arguments; all other variants tail-forward their typed APIs. */
void RENDERER_GL_API_CALL GL_LogColor3b(
    int8_t red, int8_t green, int8_t blue)
{
    fprintf(glw_state.log_fp, "glColor3b\n");
    fflush(glw_state.log_fp);
    dllColor3b(red, green, blue);
}

void RENDERER_GL_API_CALL GL_LogColor3bv(const int8_t *values)
{
    fprintf(glw_state.log_fp, "glColor3bv\n");
    fflush(glw_state.log_fp);
    dllColor3bv(values);
}

void RENDERER_GL_API_CALL GL_LogColor3d(
    double red, double green, double blue)
{
    fprintf(glw_state.log_fp, "glColor3d\n");
    fflush(glw_state.log_fp);
    dllColor3d(red, green, blue);
}

void RENDERER_GL_API_CALL GL_LogColor3dv(const double *values)
{
    fprintf(glw_state.log_fp, "glColor3dv\n");
    fflush(glw_state.log_fp);
    dllColor3dv(values);
}

void RENDERER_GL_API_CALL GL_LogColor3f(float red, float green, float blue)
{
    fprintf(glw_state.log_fp, "glColor3f\n");
    fflush(glw_state.log_fp);
    dllColor3f(red, green, blue);
}

void RENDERER_GL_API_CALL GL_LogColor3fv(const float *values)
{
    fprintf(glw_state.log_fp, "glColor3fv\n");
    fflush(glw_state.log_fp);
    dllColor3fv(values);
}

void RENDERER_GL_API_CALL GL_LogColor3i(
    int32_t red, int32_t green, int32_t blue)
{
    fprintf(glw_state.log_fp, "glColor3i\n");
    fflush(glw_state.log_fp);
    dllColor3i(red, green, blue);
}

void RENDERER_GL_API_CALL GL_LogColor3iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glColor3iv\n");
    fflush(glw_state.log_fp);
    dllColor3iv(values);
}

void RENDERER_GL_API_CALL GL_LogColor3s(
    int16_t red, int16_t green, int16_t blue)
{
    fprintf(glw_state.log_fp, "glColor3s\n");
    fflush(glw_state.log_fp);
    dllColor3s(red, green, blue);
}

void RENDERER_GL_API_CALL GL_LogColor3sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glColor3sv\n");
    fflush(glw_state.log_fp);
    dllColor3sv(values);
}

void RENDERER_GL_API_CALL GL_LogColor3ub(
    uint8_t red, uint8_t green, uint8_t blue)
{
    fprintf(glw_state.log_fp, "glColor3ub\n");
    fflush(glw_state.log_fp);
    dllColor3ub(red, green, blue);
}

void RENDERER_GL_API_CALL GL_LogColor3ubv(const uint8_t *values)
{
    fprintf(glw_state.log_fp, "glColor3ubv\n");
    fflush(glw_state.log_fp);
    dllColor3ubv(values);
}

void RENDERER_GL_API_CALL GL_LogColor3ui(
    uint32_t red, uint32_t green, uint32_t blue)
{
    fprintf(glw_state.log_fp, "glColor3ui\n");
    fflush(glw_state.log_fp);
    dllColor3ui(red, green, blue);
}

void RENDERER_GL_API_CALL GL_LogColor3uiv(const uint32_t *values)
{
    fprintf(glw_state.log_fp, "glColor3uiv\n");
    fflush(glw_state.log_fp);
    dllColor3uiv(values);
}

void RENDERER_GL_API_CALL GL_LogColor3us(
    uint16_t red, uint16_t green, uint16_t blue)
{
    fprintf(glw_state.log_fp, "glColor3us\n");
    fflush(glw_state.log_fp);
    dllColor3us(red, green, blue);
}

void RENDERER_GL_API_CALL GL_LogColor3usv(const uint16_t *values)
{
    fprintf(glw_state.log_fp, "glColor3usv\n");
    fflush(glw_state.log_fp);
    dllColor3usv(values);
}

/* Source: CoDUOMP.exe 0x004cca10..0x004cccc5. Remaining core OpenGL Color4
 * scalar/vector family; Color4f and Color4fv are recovered with the earlier
 * argument-aware wrappers. GL_LogColor4d's x87 forwarding and `ret 0x20`
 * prove four 64-bit scalar arguments. Every entry logs, flushes, and forwards
 * the complete typed OpenGL call. */
void RENDERER_GL_API_CALL GL_LogColor4b(
    int8_t red, int8_t green, int8_t blue, int8_t alpha)
{
    fprintf(glw_state.log_fp, "glColor4b\n");
    fflush(glw_state.log_fp);
    dllColor4b(red, green, blue, alpha);
}

void RENDERER_GL_API_CALL GL_LogColor4bv(const int8_t *values)
{
    fprintf(glw_state.log_fp, "glColor4bv\n");
    fflush(glw_state.log_fp);
    dllColor4bv(values);
}

void RENDERER_GL_API_CALL GL_LogColor4d(
    double red, double green, double blue, double alpha)
{
    fprintf(glw_state.log_fp, "glColor4d\n");
    fflush(glw_state.log_fp);
    dllColor4d(red, green, blue, alpha);
}

void RENDERER_GL_API_CALL GL_LogColor4dv(const double *values)
{
    fprintf(glw_state.log_fp, "glColor4dv\n");
    fflush(glw_state.log_fp);
    dllColor4dv(values);
}

void RENDERER_GL_API_CALL GL_LogColor4i(
    int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    fprintf(glw_state.log_fp, "glColor4i\n");
    fflush(glw_state.log_fp);
    dllColor4i(red, green, blue, alpha);
}

void RENDERER_GL_API_CALL GL_LogColor4iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glColor4iv\n");
    fflush(glw_state.log_fp);
    dllColor4iv(values);
}

void RENDERER_GL_API_CALL GL_LogColor4s(
    int16_t red, int16_t green, int16_t blue, int16_t alpha)
{
    fprintf(glw_state.log_fp, "glColor4s\n");
    fflush(glw_state.log_fp);
    dllColor4s(red, green, blue, alpha);
}

void RENDERER_GL_API_CALL GL_LogColor4sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glColor4sv\n");
    fflush(glw_state.log_fp);
    dllColor4sv(values);
}

void RENDERER_GL_API_CALL GL_LogColor4ub(
    uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    fprintf(glw_state.log_fp, "glColor4ub\n");
    fflush(glw_state.log_fp);
    dllColor4ub(red, green, blue, alpha);
}

void RENDERER_GL_API_CALL GL_LogColor4ubv(const uint8_t *values)
{
    fprintf(glw_state.log_fp, "glColor4ubv\n");
    fflush(glw_state.log_fp);
    dllColor4ubv(values);
}

void RENDERER_GL_API_CALL GL_LogColor4ui(
    uint32_t red, uint32_t green, uint32_t blue, uint32_t alpha)
{
    fprintf(glw_state.log_fp, "glColor4ui\n");
    fflush(glw_state.log_fp);
    dllColor4ui(red, green, blue, alpha);
}

void RENDERER_GL_API_CALL GL_LogColor4uiv(const uint32_t *values)
{
    fprintf(glw_state.log_fp, "glColor4uiv\n");
    fflush(glw_state.log_fp);
    dllColor4uiv(values);
}

void RENDERER_GL_API_CALL GL_LogColor4us(
    uint16_t red, uint16_t green, uint16_t blue, uint16_t alpha)
{
    fprintf(glw_state.log_fp, "glColor4us\n");
    fflush(glw_state.log_fp);
    dllColor4us(red, green, blue, alpha);
}

void RENDERER_GL_API_CALL GL_LogColor4usv(const uint16_t *values)
{
    fprintf(glw_state.log_fp, "glColor4usv\n");
    fflush(glw_state.log_fp);
    dllColor4usv(values);
}

/* Source: CoDUOMP.exe 0x004cccd0..0x004cd245. Core OpenGL name-only logging
 * wrappers from the secondary QGL dispatch set. These are distinct from the
 * earlier argument-formatting wrappers: for example, 0x004cceb0 and
 * 0x004ca490 are separate glDrawBuffer loggers installed into separate
 * dispatch slots. Every entry here logs only the API name, flushes, and
 * forwards the complete typed call. */
void RENDERER_GL_API_CALL GL_LogColorMask(
    uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    fprintf(glw_state.log_fp, "glColorMask\n");
    fflush(glw_state.log_fp);
    dllColorMask(red, green, blue, alpha);
}

void RENDERER_GL_API_CALL GL_LogColorMaterial(uint32_t face, uint32_t mode)
{
    fprintf(glw_state.log_fp, "glColorMaterial\n");
    fflush(glw_state.log_fp);
    dllColorMaterial(face, mode);
}

void RENDERER_GL_API_CALL GL_LogCopyPixels(
    int32_t x, int32_t y, int32_t width, int32_t height, uint32_t type)
{
    fprintf(glw_state.log_fp, "glCopyPixels\n");
    fflush(glw_state.log_fp);
    dllCopyPixels(x, y, width, height, type);
}

void RENDERER_GL_API_CALL GL_LogCopyTexImage1D(
    uint32_t target, int32_t level, uint32_t internalFormat,
    int32_t x, int32_t y, int32_t width, int32_t border)
{
    fprintf(glw_state.log_fp, "glCopyTexImage1D\n");
    fflush(glw_state.log_fp);
    dllCopyTexImage1D(
        target, level, internalFormat, x, y, width, border);
}

void RENDERER_GL_API_CALL GL_LogCopyTexImage2D(
    uint32_t target, int32_t level, uint32_t internalFormat,
    int32_t x, int32_t y, int32_t width, int32_t height, int32_t border)
{
    fprintf(glw_state.log_fp, "glCopyTexImage2D\n");
    fflush(glw_state.log_fp);
    dllCopyTexImage2D(
        target, level, internalFormat, x, y, width, height, border);
}

void RENDERER_GL_API_CALL GL_LogCopyTexSubImage1D(
    uint32_t target, int32_t level, int32_t xOffset,
    int32_t x, int32_t y, int32_t width)
{
    fprintf(glw_state.log_fp, "glCopyTexSubImage1D\n");
    fflush(glw_state.log_fp);
    dllCopyTexSubImage1D(target, level, xOffset, x, y, width);
}

void RENDERER_GL_API_CALL GL_LogCopyTexSubImage2D(
    uint32_t target, int32_t level, int32_t xOffset, int32_t yOffset,
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    fprintf(glw_state.log_fp, "glCopyTexSubImage2D\n");
    fflush(glw_state.log_fp);
    dllCopyTexSubImage2D(
        target, level, xOffset, yOffset, x, y, width, height);
}

void RENDERER_GL_API_CALL GL_LogDeleteLists(uint32_t list, int32_t range)
{
    fprintf(glw_state.log_fp, "glDeleteLists\n");
    fflush(glw_state.log_fp);
    dllDeleteLists(list, range);
}

void RENDERER_GL_API_CALL GL_LogDeleteTextures(
    int32_t count, const uint32_t *textures)
{
    fprintf(glw_state.log_fp, "glDeleteTextures\n");
    fflush(glw_state.log_fp);
    dllDeleteTextures(count, textures);
}

void RENDERER_GL_API_CALL GL_LogDrawArrays(
    uint32_t mode, int32_t first, int32_t count)
{
    fprintf(glw_state.log_fp, "glDrawArrays\n");
    fflush(glw_state.log_fp);
    dllDrawArrays(mode, first, count);
}

/* Source: CoDUOMP.exe 0x004cceb0..0x004cced5. The original generic logger
 * prints only the entry-point name and deliberately omits the buffer value. */
void RENDERER_GL_API_CALL GL_LogDrawBuffer(uint32_t buffer)
{
    fprintf(glw_state.log_fp, "glDrawBuffer\n");
    fflush(glw_state.log_fp);
    dllDrawBuffer(buffer);
}

void RENDERER_GL_API_CALL GL_LogDrawPixels(
    int32_t width, int32_t height, uint32_t format, uint32_t type,
    const void *pixels)
{
    fprintf(glw_state.log_fp, "glDrawPixels\n");
    fflush(glw_state.log_fp);
    dllDrawPixels(width, height, format, type, pixels);
}

void RENDERER_GL_API_CALL GL_LogEdgeFlag(uint8_t flag)
{
    fprintf(glw_state.log_fp, "glEdgeFlag\n");
    fflush(glw_state.log_fp);
    dllEdgeFlag(flag);
}

void RENDERER_GL_API_CALL GL_LogEdgeFlagPointer(
    int32_t stride, const void *pointer)
{
    fprintf(glw_state.log_fp, "glEdgeFlagPointer\n");
    fflush(glw_state.log_fp);
    dllEdgeFlagPointer(stride, pointer);
}

void RENDERER_GL_API_CALL GL_LogEdgeFlagv(const uint8_t *flag)
{
    fprintf(glw_state.log_fp, "glEdgeFlagv\n");
    fflush(glw_state.log_fp);
    dllEdgeFlagv(flag);
}

void RENDERER_GL_API_CALL GL_LogEnd(void)
{
    fprintf(glw_state.log_fp, "glEnd\n");
    fflush(glw_state.log_fp);
    dllEnd();
}

void RENDERER_GL_API_CALL GL_LogEndList(void)
{
    fprintf(glw_state.log_fp, "glEndList\n");
    fflush(glw_state.log_fp);
    dllEndList();
}

void RENDERER_GL_API_CALL GL_LogEvalCoord1d(double u)
{
    fprintf(glw_state.log_fp, "glEvalCoord1d\n");
    fflush(glw_state.log_fp);
    dllEvalCoord1d(u);
}

void RENDERER_GL_API_CALL GL_LogEvalCoord1dv(const double *u)
{
    fprintf(glw_state.log_fp, "glEvalCoord1dv\n");
    fflush(glw_state.log_fp);
    dllEvalCoord1dv(u);
}

void RENDERER_GL_API_CALL GL_LogEvalCoord1f(float u)
{
    fprintf(glw_state.log_fp, "glEvalCoord1f\n");
    fflush(glw_state.log_fp);
    dllEvalCoord1f(u);
}

void RENDERER_GL_API_CALL GL_LogEvalCoord1fv(const float *u)
{
    fprintf(glw_state.log_fp, "glEvalCoord1fv\n");
    fflush(glw_state.log_fp);
    dllEvalCoord1fv(u);
}

void RENDERER_GL_API_CALL GL_LogEvalCoord2d(double u, double v)
{
    fprintf(glw_state.log_fp, "glEvalCoord2d\n");
    fflush(glw_state.log_fp);
    dllEvalCoord2d(u, v);
}

void RENDERER_GL_API_CALL GL_LogEvalCoord2dv(const double *values)
{
    fprintf(glw_state.log_fp, "glEvalCoord2dv\n");
    fflush(glw_state.log_fp);
    dllEvalCoord2dv(values);
}

void RENDERER_GL_API_CALL GL_LogEvalCoord2f(float u, float v)
{
    fprintf(glw_state.log_fp, "glEvalCoord2f\n");
    fflush(glw_state.log_fp);
    dllEvalCoord2f(u, v);
}

void RENDERER_GL_API_CALL GL_LogEvalCoord2fv(const float *values)
{
    fprintf(glw_state.log_fp, "glEvalCoord2fv\n");
    fflush(glw_state.log_fp);
    dllEvalCoord2fv(values);
}

void RENDERER_GL_API_CALL GL_LogEvalMesh1(
    uint32_t mode, int32_t i1, int32_t i2)
{
    fprintf(glw_state.log_fp, "glEvalMesh1\n");
    fflush(glw_state.log_fp);
    dllEvalMesh1(mode, i1, i2);
}

void RENDERER_GL_API_CALL GL_LogEvalMesh2(
    uint32_t mode, int32_t i1, int32_t i2, int32_t j1, int32_t j2)
{
    fprintf(glw_state.log_fp, "glEvalMesh2\n");
    fflush(glw_state.log_fp);
    dllEvalMesh2(mode, i1, i2, j1, j2);
}

void RENDERER_GL_API_CALL GL_LogEvalPoint1(int32_t i)
{
    fprintf(glw_state.log_fp, "glEvalPoint1\n");
    fflush(glw_state.log_fp);
    dllEvalPoint1(i);
}

void RENDERER_GL_API_CALL GL_LogEvalPoint2(int32_t i, int32_t j)
{
    fprintf(glw_state.log_fp, "glEvalPoint2\n");
    fflush(glw_state.log_fp);
    dllEvalPoint2(i, j);
}

/* Source: CoDUOMP.exe 0x004cd250..0x004cd7e5. Continuation of the core
 * OpenGL name-only dispatch logger. GL_LogFrustum's six x87 loads and
 * `ret 0x30` prove six double arguments; GL_LogGenLists and GL_LogGetError
 * preserve their OpenGL return values. */
void RENDERER_GL_API_CALL GL_LogFeedbackBuffer(
    int32_t size, uint32_t type, float *buffer)
{
    fprintf(glw_state.log_fp, "glFeedbackBuffer\n");
    fflush(glw_state.log_fp);
    dllFeedbackBuffer(size, type, buffer);
}

void RENDERER_GL_API_CALL GL_LogFinish(void)
{
    fprintf(glw_state.log_fp, "glFinish\n");
    fflush(glw_state.log_fp);
    dllFinish();
}

void RENDERER_GL_API_CALL GL_LogFlush(void)
{
    fprintf(glw_state.log_fp, "glFlush\n");
    fflush(glw_state.log_fp);
    dllFlush();
}

void RENDERER_GL_API_CALL GL_LogFogiv(
    uint32_t parameter, const int32_t *values)
{
    fprintf(glw_state.log_fp, "glFogiv\n");
    fflush(glw_state.log_fp);
    dllFogiv(parameter, values);
}

void RENDERER_GL_API_CALL GL_LogFrontFace(uint32_t mode)
{
    fprintf(glw_state.log_fp, "glFrontFace\n");
    fflush(glw_state.log_fp);
    dllFrontFace(mode);
}

void RENDERER_GL_API_CALL GL_LogFrustum(
    double left, double right, double bottom, double top,
    double nearValue, double farValue)
{
    fprintf(glw_state.log_fp, "glFrustum\n");
    fflush(glw_state.log_fp);
    dllFrustum(
        left, right, bottom, top, nearValue, farValue);
}

uint32_t RENDERER_GL_API_CALL GL_LogGenLists(int32_t range)
{
    fprintf(glw_state.log_fp, "glGenLists\n");
    fflush(glw_state.log_fp);
    return dllGenLists(range);
}

void RENDERER_GL_API_CALL GL_LogGenTextures(
    int32_t count, uint32_t *textures)
{
    fprintf(glw_state.log_fp, "glGenTextures\n");
    fflush(glw_state.log_fp);
    dllGenTextures(count, textures);
}

void RENDERER_GL_API_CALL GL_LogGetBooleanv(
    uint32_t parameter, uint8_t *values)
{
    fprintf(glw_state.log_fp, "glGetBooleanv\n");
    fflush(glw_state.log_fp);
    dllGetBooleanv(parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetClipPlane(
    uint32_t plane, double *equation)
{
    fprintf(glw_state.log_fp, "glGetClipPlane\n");
    fflush(glw_state.log_fp);
    dllGetClipPlane(plane, equation);
}

void RENDERER_GL_API_CALL GL_LogGetDoublev(
    uint32_t parameter, double *values)
{
    fprintf(glw_state.log_fp, "glGetDoublev\n");
    fflush(glw_state.log_fp);
    dllGetDoublev(parameter, values);
}

uint32_t RENDERER_GL_API_CALL GL_LogGetError(void)
{
    fprintf(glw_state.log_fp, "glGetError\n");
    fflush(glw_state.log_fp);
    return dllGetError();
}

void RENDERER_GL_API_CALL GL_LogGetFloatv(
    uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetFloatv\n");
    fflush(glw_state.log_fp);
    dllGetFloatv(parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetIntegerv(
    uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetIntegerv\n");
    fflush(glw_state.log_fp);
    dllGetIntegerv(parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetLightfv(
    uint32_t light, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetLightfv\n");
    fflush(glw_state.log_fp);
    dllGetLightfv(light, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetLightiv(
    uint32_t light, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetLightiv\n");
    fflush(glw_state.log_fp);
    dllGetLightiv(light, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetMapdv(
    uint32_t target, uint32_t query, double *values)
{
    fprintf(glw_state.log_fp, "glGetMapdv\n");
    fflush(glw_state.log_fp);
    dllGetMapdv(target, query, values);
}

void RENDERER_GL_API_CALL GL_LogGetMapfv(
    uint32_t target, uint32_t query, float *values)
{
    fprintf(glw_state.log_fp, "glGetMapfv\n");
    fflush(glw_state.log_fp);
    dllGetMapfv(target, query, values);
}

void RENDERER_GL_API_CALL GL_LogGetMapiv(
    uint32_t target, uint32_t query, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetMapiv\n");
    fflush(glw_state.log_fp);
    dllGetMapiv(target, query, values);
}

void RENDERER_GL_API_CALL GL_LogGetMaterialfv(
    uint32_t face, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetMaterialfv\n");
    fflush(glw_state.log_fp);
    dllGetMaterialfv(face, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetMaterialiv(
    uint32_t face, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetMaterialiv\n");
    fflush(glw_state.log_fp);
    dllGetMaterialiv(face, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetPixelMapfv(
    uint32_t map, float *values)
{
    fprintf(glw_state.log_fp, "glGetPixelMapfv\n");
    fflush(glw_state.log_fp);
    dllGetPixelMapfv(map, values);
}

void RENDERER_GL_API_CALL GL_LogGetPixelMapuiv(
    uint32_t map, uint32_t *values)
{
    fprintf(glw_state.log_fp, "glGetPixelMapuiv\n");
    fflush(glw_state.log_fp);
    dllGetPixelMapuiv(map, values);
}

void RENDERER_GL_API_CALL GL_LogGetPixelMapusv(
    uint32_t map, uint16_t *values)
{
    fprintf(glw_state.log_fp, "glGetPixelMapusv\n");
    fflush(glw_state.log_fp);
    dllGetPixelMapusv(map, values);
}

void RENDERER_GL_API_CALL GL_LogGetPointerv(
    uint32_t parameter, void **value)
{
    fprintf(glw_state.log_fp, "glGetPointerv\n");
    fflush(glw_state.log_fp);
    dllGetPointerv(parameter, value);
}

void RENDERER_GL_API_CALL GL_LogGetPolygonStipple(uint8_t *mask)
{
    fprintf(glw_state.log_fp, "glGetPolygonStipple\n");
    fflush(glw_state.log_fp);
    dllGetPolygonStipple(mask);
}

const uint8_t *RENDERER_GL_API_CALL GL_LogGetString(uint32_t name)
{
    fprintf(glw_state.log_fp, "glGetString\n");
    fflush(glw_state.log_fp);
    return dllGetString(name);
}

void RENDERER_GL_API_CALL GL_LogGetTexEnvfv(
    uint32_t target, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetTexEnvfv\n");
    fflush(glw_state.log_fp);
    dllGetTexEnvfv(target, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetTexEnviv(
    uint32_t target, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetTexEnviv\n");
    fflush(glw_state.log_fp);
    dllGetTexEnviv(target, parameter, values);
}

/* Source: CoDUOMP.exe 0x004cd7f0..0x004cdd55. Continuation of the core
 * OpenGL name-only dispatch logger. GL_LogIndexd's x87 load and `ret 0x08`
 * prove the scalar double ABI. The Is* wrappers return the driver's original
 * GLboolean byte. */
void RENDERER_GL_API_CALL GL_LogGetTexGendv(
    uint32_t coordinate, uint32_t parameter, double *values)
{
    fprintf(glw_state.log_fp, "glGetTexGendv\n");
    fflush(glw_state.log_fp);
    dllGetTexGendv(coordinate, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetTexGenfv(
    uint32_t coordinate, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetTexGenfv\n");
    fflush(glw_state.log_fp);
    dllGetTexGenfv(coordinate, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetTexGeniv(
    uint32_t coordinate, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetTexGeniv\n");
    fflush(glw_state.log_fp);
    dllGetTexGeniv(coordinate, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetTexImage(
    uint32_t target, int32_t level, uint32_t format, uint32_t type,
    void *pixels)
{
    fprintf(glw_state.log_fp, "glGetTexImage\n");
    fflush(glw_state.log_fp);
    dllGetTexImage(target, level, format, type, pixels);
}

void RENDERER_GL_API_CALL GL_LogGetTexLevelParameterfv(
    uint32_t target, int32_t level, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetTexLevelParameterfv\n");
    fflush(glw_state.log_fp);
    dllGetTexLevelParameterfv(target, level, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetTexLevelParameteriv(
    uint32_t target, int32_t level, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetTexLevelParameteriv\n");
    fflush(glw_state.log_fp);
    dllGetTexLevelParameteriv(target, level, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetTexParameterfv(
    uint32_t target, uint32_t parameter, float *values)
{
    fprintf(glw_state.log_fp, "glGetTexParameterfv\n");
    fflush(glw_state.log_fp);
    dllGetTexParameterfv(target, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogGetTexParameteriv(
    uint32_t target, uint32_t parameter, int32_t *values)
{
    fprintf(glw_state.log_fp, "glGetTexParameteriv\n");
    fflush(glw_state.log_fp);
    dllGetTexParameteriv(target, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogIndexMask(uint32_t mask)
{
    fprintf(glw_state.log_fp, "glIndexMask\n");
    fflush(glw_state.log_fp);
    dllIndexMask(mask);
}

void RENDERER_GL_API_CALL GL_LogIndexPointer(
    uint32_t type, int32_t stride, const void *pointer)
{
    fprintf(glw_state.log_fp, "glIndexPointer\n");
    fflush(glw_state.log_fp);
    dllIndexPointer(type, stride, pointer);
}

void RENDERER_GL_API_CALL GL_LogIndexd(double index)
{
    fprintf(glw_state.log_fp, "glIndexd\n");
    fflush(glw_state.log_fp);
    dllIndexd(index);
}

void RENDERER_GL_API_CALL GL_LogIndexdv(const double *index)
{
    fprintf(glw_state.log_fp, "glIndexdv\n");
    fflush(glw_state.log_fp);
    dllIndexdv(index);
}

void RENDERER_GL_API_CALL GL_LogIndexf(float index)
{
    fprintf(glw_state.log_fp, "glIndexf\n");
    fflush(glw_state.log_fp);
    dllIndexf(index);
}

void RENDERER_GL_API_CALL GL_LogIndexfv(const float *index)
{
    fprintf(glw_state.log_fp, "glIndexfv\n");
    fflush(glw_state.log_fp);
    dllIndexfv(index);
}

void RENDERER_GL_API_CALL GL_LogIndexi(int32_t index)
{
    fprintf(glw_state.log_fp, "glIndexi\n");
    fflush(glw_state.log_fp);
    dllIndexi(index);
}

void RENDERER_GL_API_CALL GL_LogIndexiv(const int32_t *index)
{
    fprintf(glw_state.log_fp, "glIndexiv\n");
    fflush(glw_state.log_fp);
    dllIndexiv(index);
}

void RENDERER_GL_API_CALL GL_LogIndexs(int16_t index)
{
    fprintf(glw_state.log_fp, "glIndexs\n");
    fflush(glw_state.log_fp);
    dllIndexs(index);
}

void RENDERER_GL_API_CALL GL_LogIndexsv(const int16_t *index)
{
    fprintf(glw_state.log_fp, "glIndexsv\n");
    fflush(glw_state.log_fp);
    dllIndexsv(index);
}

void RENDERER_GL_API_CALL GL_LogIndexub(uint8_t index)
{
    fprintf(glw_state.log_fp, "glIndexub\n");
    fflush(glw_state.log_fp);
    dllIndexub(index);
}

void RENDERER_GL_API_CALL GL_LogIndexubv(const uint8_t *index)
{
    fprintf(glw_state.log_fp, "glIndexubv\n");
    fflush(glw_state.log_fp);
    dllIndexubv(index);
}

void RENDERER_GL_API_CALL GL_LogInitNames(void)
{
    fprintf(glw_state.log_fp, "glInitNames\n");
    fflush(glw_state.log_fp);
    dllInitNames();
}

void RENDERER_GL_API_CALL GL_LogInterleavedArrays(
    uint32_t format, int32_t stride, const void *pointer)
{
    fprintf(glw_state.log_fp, "glInterleavedArrays\n");
    fflush(glw_state.log_fp);
    dllInterleavedArrays(format, stride, pointer);
}

uint8_t RENDERER_GL_API_CALL GL_LogIsEnabled(uint32_t capability)
{
    fprintf(glw_state.log_fp, "glIsEnabled\n");
    fflush(glw_state.log_fp);
    return dllIsEnabled(capability);
}

uint8_t RENDERER_GL_API_CALL GL_LogIsList(uint32_t list)
{
    fprintf(glw_state.log_fp, "glIsList\n");
    fflush(glw_state.log_fp);
    return dllIsList(list);
}

uint8_t RENDERER_GL_API_CALL GL_LogIsTexture(uint32_t texture)
{
    fprintf(glw_state.log_fp, "glIsTexture\n");
    fflush(glw_state.log_fp);
    return dllIsTexture(texture);
}

void RENDERER_GL_API_CALL GL_LogLightModelf(
    uint32_t parameter, float value)
{
    fprintf(glw_state.log_fp, "glLightModelf\n");
    fflush(glw_state.log_fp);
    dllLightModelf(parameter, value);
}

void RENDERER_GL_API_CALL GL_LogLightModelfv(
    uint32_t parameter, const float *values)
{
    fprintf(glw_state.log_fp, "glLightModelfv\n");
    fflush(glw_state.log_fp);
    dllLightModelfv(parameter, values);
}

void RENDERER_GL_API_CALL GL_LogLightModeli(
    uint32_t parameter, int32_t value)
{
    fprintf(glw_state.log_fp, "glLightModeli\n");
    fflush(glw_state.log_fp);
    dllLightModeli(parameter, value);
}

void RENDERER_GL_API_CALL GL_LogLightModeliv(
    uint32_t parameter, const int32_t *values)
{
    fprintf(glw_state.log_fp, "glLightModeliv\n");
    fflush(glw_state.log_fp);
    dllLightModeliv(parameter, values);
}

/* Source: CoDUOMP.exe 0x004cdd60..0x004ce365. Core fixed-function QGL
 * name-only wrappers. The x87 forwarding and stdcall stack cleanup prove the
 * complete Map1d, Map2d, MapGrid1d, and MapGrid2d double-argument layouts. */
void RENDERER_GL_API_CALL GL_LogLightf(
    uint32_t light, uint32_t parameter, float value)
{
    fprintf(glw_state.log_fp, "glLightf\n");
    fflush(glw_state.log_fp);
    dllLightf(light, parameter, value);
}

void RENDERER_GL_API_CALL GL_LogLightfv(
    uint32_t light, uint32_t parameter, const float *values)
{
    fprintf(glw_state.log_fp, "glLightfv\n");
    fflush(glw_state.log_fp);
    dllLightfv(light, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogLighti(
    uint32_t light, uint32_t parameter, int32_t value)
{
    fprintf(glw_state.log_fp, "glLighti\n");
    fflush(glw_state.log_fp);
    dllLighti(light, parameter, value);
}

void RENDERER_GL_API_CALL GL_LogLightiv(
    uint32_t light, uint32_t parameter, const int32_t *values)
{
    fprintf(glw_state.log_fp, "glLightiv\n");
    fflush(glw_state.log_fp);
    dllLightiv(light, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogLineStipple(
    int32_t factor, uint16_t pattern)
{
    fprintf(glw_state.log_fp, "glLineStipple\n");
    fflush(glw_state.log_fp);
    dllLineStipple(factor, pattern);
}

void RENDERER_GL_API_CALL GL_LogLineWidth(float width)
{
    fprintf(glw_state.log_fp, "glLineWidth\n");
    fflush(glw_state.log_fp);
    dllLineWidth(width);
}

void RENDERER_GL_API_CALL GL_LogListBase(uint32_t base)
{
    fprintf(glw_state.log_fp, "glListBase\n");
    fflush(glw_state.log_fp);
    dllListBase(base);
}

void RENDERER_GL_API_CALL GL_LogLoadIdentity(void)
{
    fprintf(glw_state.log_fp, "glLoadIdentity\n");
    fflush(glw_state.log_fp);
    dllLoadIdentity();
}

void RENDERER_GL_API_CALL GL_LogLoadMatrixd(const double *matrix)
{
    fprintf(glw_state.log_fp, "glLoadMatrixd\n");
    fflush(glw_state.log_fp);
    dllLoadMatrixd(matrix);
}

void RENDERER_GL_API_CALL GL_LogLoadMatrixf(const float *matrix)
{
    fprintf(glw_state.log_fp, "glLoadMatrixf\n");
    fflush(glw_state.log_fp);
    dllLoadMatrixf(matrix);
}

void RENDERER_GL_API_CALL GL_LogLoadName(uint32_t name)
{
    fprintf(glw_state.log_fp, "glLoadName\n");
    fflush(glw_state.log_fp);
    dllLoadName(name);
}

void RENDERER_GL_API_CALL GL_LogLogicOp(uint32_t operation)
{
    fprintf(glw_state.log_fp, "glLogicOp\n");
    fflush(glw_state.log_fp);
    dllLogicOp(operation);
}

void RENDERER_GL_API_CALL GL_LogMap1d(
    uint32_t target, double u1, double u2, int32_t stride, int32_t order,
    const double *points)
{
    fprintf(glw_state.log_fp, "glMap1d\n");
    fflush(glw_state.log_fp);
    dllMap1d(target, u1, u2, stride, order, points);
}

void RENDERER_GL_API_CALL GL_LogMap1f(
    uint32_t target, float u1, float u2, int32_t stride, int32_t order,
    const float *points)
{
    fprintf(glw_state.log_fp, "glMap1f\n");
    fflush(glw_state.log_fp);
    dllMap1f(target, u1, u2, stride, order, points);
}

void RENDERER_GL_API_CALL GL_LogMap2d(
    uint32_t target, double u1, double u2, int32_t uStride, int32_t uOrder,
    double v1, double v2, int32_t vStride, int32_t vOrder,
    const double *points)
{
    fprintf(glw_state.log_fp, "glMap2d\n");
    fflush(glw_state.log_fp);
    dllMap2d(
        target, u1, u2, uStride, uOrder, v1, v2, vStride, vOrder, points);
}

void RENDERER_GL_API_CALL GL_LogMap2f(
    uint32_t target, float u1, float u2, int32_t uStride, int32_t uOrder,
    float v1, float v2, int32_t vStride, int32_t vOrder,
    const float *points)
{
    fprintf(glw_state.log_fp, "glMap2f\n");
    fflush(glw_state.log_fp);
    dllMap2f(
        target, u1, u2, uStride, uOrder, v1, v2, vStride, vOrder, points);
}

void RENDERER_GL_API_CALL GL_LogMapGrid1d(
    int32_t count, double u1, double u2)
{
    fprintf(glw_state.log_fp, "glMapGrid1d\n");
    fflush(glw_state.log_fp);
    dllMapGrid1d(count, u1, u2);
}

void RENDERER_GL_API_CALL GL_LogMapGrid1f(
    int32_t count, float u1, float u2)
{
    fprintf(glw_state.log_fp, "glMapGrid1f\n");
    fflush(glw_state.log_fp);
    dllMapGrid1f(count, u1, u2);
}

void RENDERER_GL_API_CALL GL_LogMapGrid2d(
    int32_t uCount, double u1, double u2,
    int32_t vCount, double v1, double v2)
{
    fprintf(glw_state.log_fp, "glMapGrid2d\n");
    fflush(glw_state.log_fp);
    dllMapGrid2d(uCount, u1, u2, vCount, v1, v2);
}

void RENDERER_GL_API_CALL GL_LogMapGrid2f(
    int32_t uCount, float u1, float u2,
    int32_t vCount, float v1, float v2)
{
    fprintf(glw_state.log_fp, "glMapGrid2f\n");
    fflush(glw_state.log_fp);
    dllMapGrid2f(uCount, u1, u2, vCount, v1, v2);
}

void RENDERER_GL_API_CALL GL_LogMaterialf(
    uint32_t face, uint32_t parameter, float value)
{
    fprintf(glw_state.log_fp, "glMaterialf\n");
    fflush(glw_state.log_fp);
    dllMaterialf(face, parameter, value);
}

void RENDERER_GL_API_CALL GL_LogMaterialfv(
    uint32_t face, uint32_t parameter, const float *values)
{
    fprintf(glw_state.log_fp, "glMaterialfv\n");
    fflush(glw_state.log_fp);
    dllMaterialfv(face, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogMateriali(
    uint32_t face, uint32_t parameter, int32_t value)
{
    fprintf(glw_state.log_fp, "glMateriali\n");
    fflush(glw_state.log_fp);
    dllMateriali(face, parameter, value);
}

void RENDERER_GL_API_CALL GL_LogMaterialiv(
    uint32_t face, uint32_t parameter, const int32_t *values)
{
    fprintf(glw_state.log_fp, "glMaterialiv\n");
    fflush(glw_state.log_fp);
    dllMaterialiv(face, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogMatrixMode(uint32_t mode)
{
    fprintf(glw_state.log_fp, "glMatrixMode\n");
    fflush(glw_state.log_fp);
    dllMatrixMode(mode);
}

void RENDERER_GL_API_CALL GL_LogMultMatrixd(const double *matrix)
{
    fprintf(glw_state.log_fp, "glMultMatrixd\n");
    fflush(glw_state.log_fp);
    dllMultMatrixd(matrix);
}

void RENDERER_GL_API_CALL GL_LogMultMatrixf(const float *matrix)
{
    fprintf(glw_state.log_fp, "glMultMatrixf\n");
    fflush(glw_state.log_fp);
    dllMultMatrixf(matrix);
}

void RENDERER_GL_API_CALL GL_LogNewList(uint32_t list, uint32_t mode)
{
    fprintf(glw_state.log_fp, "glNewList\n");
    fflush(glw_state.log_fp);
    dllNewList(list, mode);
}

void RENDERER_GL_API_CALL GL_LogNormal3b(int8_t x, int8_t y, int8_t z)
{
    fprintf(glw_state.log_fp, "glNormal3b\n");
    fflush(glw_state.log_fp);
    dllNormal3b(x, y, z);
}

/* Source: CoDUOMP.exe 0x004ce370..0x004ce915. Core fixed-function QGL
 * logging wrappers from glNormal3bv through glPushClientAttrib. Each function
 * writes its exact .rdata operation name, flushes glw_state.log_fp, and then
 * invokes the corresponding driver entry. GL_LogNormal3d and GL_LogOrtho copy
 * their double arguments through x87 stack slots before the call; the typed
 * calls below preserve those original argument values and ordering. */
void RENDERER_GL_API_CALL GL_LogNormal3bv(const int8_t *values)
{
    fprintf(glw_state.log_fp, "glNormal3bv\n");
    fflush(glw_state.log_fp);
    dllNormal3bv(values);
}

void RENDERER_GL_API_CALL GL_LogNormal3d(double x, double y, double z)
{
    fprintf(glw_state.log_fp, "glNormal3d\n");
    fflush(glw_state.log_fp);
    dllNormal3d(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogNormal3dv(const double *values)
{
    fprintf(glw_state.log_fp, "glNormal3dv\n");
    fflush(glw_state.log_fp);
    dllNormal3dv(values);
}

void RENDERER_GL_API_CALL GL_LogNormal3f(float x, float y, float z)
{
    fprintf(glw_state.log_fp, "glNormal3f\n");
    fflush(glw_state.log_fp);
    dllNormal3f(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogNormal3fv(const float *values)
{
    fprintf(glw_state.log_fp, "glNormal3fv\n");
    fflush(glw_state.log_fp);
    dllNormal3fv(values);
}

void RENDERER_GL_API_CALL GL_LogNormal3i(int32_t x, int32_t y, int32_t z)
{
    fprintf(glw_state.log_fp, "glNormal3i\n");
    fflush(glw_state.log_fp);
    dllNormal3i(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogNormal3iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glNormal3iv\n");
    fflush(glw_state.log_fp);
    dllNormal3iv(values);
}

void RENDERER_GL_API_CALL GL_LogNormal3s(int16_t x, int16_t y, int16_t z)
{
    fprintf(glw_state.log_fp, "glNormal3s\n");
    fflush(glw_state.log_fp);
    dllNormal3s(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogNormal3sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glNormal3sv\n");
    fflush(glw_state.log_fp);
    dllNormal3sv(values);
}

void RENDERER_GL_API_CALL GL_LogOrtho(
    double left, double right, double bottom, double top,
    double nearValue, double farValue)
{
    fprintf(glw_state.log_fp, "glOrtho\n");
    fflush(glw_state.log_fp);
    dllOrtho(left, right, bottom, top, nearValue, farValue);
}

void RENDERER_GL_API_CALL GL_LogPassThrough(float token)
{
    fprintf(glw_state.log_fp, "glPassThrough\n");
    fflush(glw_state.log_fp);
    dllPassThrough(token);
}

void RENDERER_GL_API_CALL GL_LogPixelMapfv(
    uint32_t map, int32_t mapSize, const float *values)
{
    fprintf(glw_state.log_fp, "glPixelMapfv\n");
    fflush(glw_state.log_fp);
    dllPixelMapfv(map, mapSize, values);
}

void RENDERER_GL_API_CALL GL_LogPixelMapuiv(
    uint32_t map, int32_t mapSize, const uint32_t *values)
{
    fprintf(glw_state.log_fp, "glPixelMapuiv\n");
    fflush(glw_state.log_fp);
    dllPixelMapuiv(map, mapSize, values);
}

void RENDERER_GL_API_CALL GL_LogPixelMapusv(
    uint32_t map, int32_t mapSize, const uint16_t *values)
{
    fprintf(glw_state.log_fp, "glPixelMapusv\n");
    fflush(glw_state.log_fp);
    dllPixelMapusv(map, mapSize, values);
}

void RENDERER_GL_API_CALL GL_LogPixelStoref(uint32_t parameter, float value)
{
    fprintf(glw_state.log_fp, "glPixelStoref\n");
    fflush(glw_state.log_fp);
    dllPixelStoref(parameter, value);
}

void RENDERER_GL_API_CALL GL_LogPixelStorei(uint32_t parameter, int32_t value)
{
    fprintf(glw_state.log_fp, "glPixelStorei\n");
    fflush(glw_state.log_fp);
    dllPixelStorei(parameter, value);
}

void RENDERER_GL_API_CALL GL_LogPixelTransferf(uint32_t parameter, float value)
{
    fprintf(glw_state.log_fp, "glPixelTransferf\n");
    fflush(glw_state.log_fp);
    dllPixelTransferf(parameter, value);
}

void RENDERER_GL_API_CALL GL_LogPixelTransferi(
    uint32_t parameter, int32_t value)
{
    fprintf(glw_state.log_fp, "glPixelTransferi\n");
    fflush(glw_state.log_fp);
    dllPixelTransferi(parameter, value);
}

void RENDERER_GL_API_CALL GL_LogPixelZoom(float xFactor, float yFactor)
{
    fprintf(glw_state.log_fp, "glPixelZoom\n");
    fflush(glw_state.log_fp);
    dllPixelZoom(xFactor, yFactor);
}

void RENDERER_GL_API_CALL GL_LogPointSize(float size)
{
    fprintf(glw_state.log_fp, "glPointSize\n");
    fflush(glw_state.log_fp);
    dllPointSize(size);
}

void RENDERER_GL_API_CALL GL_LogPolygonOffset(float factor, float units)
{
    fprintf(glw_state.log_fp, "glPolygonOffset\n");
    fflush(glw_state.log_fp);
    dllPolygonOffset(factor, units);
}

void RENDERER_GL_API_CALL GL_LogPolygonStipple(const uint8_t *mask)
{
    fprintf(glw_state.log_fp, "glPolygonStipple\n");
    fflush(glw_state.log_fp);
    dllPolygonStipple(mask);
}

void RENDERER_GL_API_CALL GL_LogPopAttrib(void)
{
    fprintf(glw_state.log_fp, "glPopAttrib\n");
    fflush(glw_state.log_fp);
    dllPopAttrib();
}

void RENDERER_GL_API_CALL GL_LogPopClientAttrib(void)
{
    fprintf(glw_state.log_fp, "glPopClientAttrib\n");
    fflush(glw_state.log_fp);
    dllPopClientAttrib();
}

void RENDERER_GL_API_CALL GL_LogPopMatrix(void)
{
    fprintf(glw_state.log_fp, "glPopMatrix\n");
    fflush(glw_state.log_fp);
    dllPopMatrix();
}

void RENDERER_GL_API_CALL GL_LogPopName(void)
{
    fprintf(glw_state.log_fp, "glPopName\n");
    fflush(glw_state.log_fp);
    dllPopName();
}

void RENDERER_GL_API_CALL GL_LogPrioritizeTextures(
    int32_t count, const uint32_t *textures, const float *priorities)
{
    fprintf(glw_state.log_fp, "glPrioritizeTextures\n");
    fflush(glw_state.log_fp);
    dllPrioritizeTextures(count, textures, priorities);
}

void RENDERER_GL_API_CALL GL_LogPushAttrib(uint32_t mask)
{
    fprintf(glw_state.log_fp, "glPushAttrib\n");
    fflush(glw_state.log_fp);
    dllPushAttrib(mask);
}

void RENDERER_GL_API_CALL GL_LogPushClientAttrib(uint32_t mask)
{
    fprintf(glw_state.log_fp, "glPushClientAttrib\n");
    fflush(glw_state.log_fp);
    dllPushClientAttrib(mask);
}

/* Source: CoDUOMP.exe 0x004ce920..0x004ceee7. Core fixed-function QGL
 * logging wrappers from glPushMatrix through glRectd. Each function writes its
 * exact .rdata operation name, flushes glw_state.log_fp, and invokes the
 * corresponding driver entry. The scalar double raster/rectangle functions
 * copy their arguments through x87 stack slots in the i386 build; the typed
 * calls preserve those original values and ordering at source level. */
void RENDERER_GL_API_CALL GL_LogPushMatrix(void)
{
    fprintf(glw_state.log_fp, "glPushMatrix\n");
    fflush(glw_state.log_fp);
    dllPushMatrix();
}

void RENDERER_GL_API_CALL GL_LogPushName(uint32_t name)
{
    fprintf(glw_state.log_fp, "glPushName\n");
    fflush(glw_state.log_fp);
    dllPushName(name);
}

void RENDERER_GL_API_CALL GL_LogRasterPos2d(double x, double y)
{
    fprintf(glw_state.log_fp, "glRasterPos2d\n");
    fflush(glw_state.log_fp);
    dllRasterPos2d(x, y);
}

void RENDERER_GL_API_CALL GL_LogRasterPos2dv(const double *values)
{
    fprintf(glw_state.log_fp, "glRasterPos2dv\n");
    fflush(glw_state.log_fp);
    dllRasterPos2dv(values);
}

void RENDERER_GL_API_CALL GL_LogRasterPos2f(float x, float y)
{
    fprintf(glw_state.log_fp, "glRasterPos2f\n");
    fflush(glw_state.log_fp);
    dllRasterPos2f(x, y);
}

void RENDERER_GL_API_CALL GL_LogRasterPos2fv(const float *values)
{
    fprintf(glw_state.log_fp, "glRasterPos2fv\n");
    fflush(glw_state.log_fp);
    dllRasterPos2fv(values);
}

void RENDERER_GL_API_CALL GL_LogRasterPos2i(int32_t x, int32_t y)
{
    fprintf(glw_state.log_fp, "glRasterPos2i\n");
    fflush(glw_state.log_fp);
    dllRasterPos2i(x, y);
}

void RENDERER_GL_API_CALL GL_LogRasterPos2iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glRasterPos2iv\n");
    fflush(glw_state.log_fp);
    dllRasterPos2iv(values);
}

void RENDERER_GL_API_CALL GL_LogRasterPos2s(int16_t x, int16_t y)
{
    fprintf(glw_state.log_fp, "glRasterPos2s\n");
    fflush(glw_state.log_fp);
    dllRasterPos2s(x, y);
}

void RENDERER_GL_API_CALL GL_LogRasterPos2sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glRasterPos2sv\n");
    fflush(glw_state.log_fp);
    dllRasterPos2sv(values);
}

void RENDERER_GL_API_CALL GL_LogRasterPos3d(double x, double y, double z)
{
    fprintf(glw_state.log_fp, "glRasterPos3d\n");
    fflush(glw_state.log_fp);
    dllRasterPos3d(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogRasterPos3dv(const double *values)
{
    fprintf(glw_state.log_fp, "glRasterPos3dv\n");
    fflush(glw_state.log_fp);
    dllRasterPos3dv(values);
}

void RENDERER_GL_API_CALL GL_LogRasterPos3f(float x, float y, float z)
{
    fprintf(glw_state.log_fp, "glRasterPos3f\n");
    fflush(glw_state.log_fp);
    dllRasterPos3f(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogRasterPos3fv(const float *values)
{
    fprintf(glw_state.log_fp, "glRasterPos3fv\n");
    fflush(glw_state.log_fp);
    dllRasterPos3fv(values);
}

void RENDERER_GL_API_CALL GL_LogRasterPos3i(int32_t x, int32_t y, int32_t z)
{
    fprintf(glw_state.log_fp, "glRasterPos3i\n");
    fflush(glw_state.log_fp);
    dllRasterPos3i(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogRasterPos3iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glRasterPos3iv\n");
    fflush(glw_state.log_fp);
    dllRasterPos3iv(values);
}

void RENDERER_GL_API_CALL GL_LogRasterPos3s(int16_t x, int16_t y, int16_t z)
{
    fprintf(glw_state.log_fp, "glRasterPos3s\n");
    fflush(glw_state.log_fp);
    dllRasterPos3s(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogRasterPos3sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glRasterPos3sv\n");
    fflush(glw_state.log_fp);
    dllRasterPos3sv(values);
}

void RENDERER_GL_API_CALL GL_LogRasterPos4d(
    double x, double y, double z, double w)
{
    fprintf(glw_state.log_fp, "glRasterPos4d\n");
    fflush(glw_state.log_fp);
    dllRasterPos4d(x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogRasterPos4dv(const double *values)
{
    fprintf(glw_state.log_fp, "glRasterPos4dv\n");
    fflush(glw_state.log_fp);
    dllRasterPos4dv(values);
}

void RENDERER_GL_API_CALL GL_LogRasterPos4f(
    float x, float y, float z, float w)
{
    fprintf(glw_state.log_fp, "glRasterPos4f\n");
    fflush(glw_state.log_fp);
    dllRasterPos4f(x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogRasterPos4fv(const float *values)
{
    fprintf(glw_state.log_fp, "glRasterPos4fv\n");
    fflush(glw_state.log_fp);
    dllRasterPos4fv(values);
}

void RENDERER_GL_API_CALL GL_LogRasterPos4i(
    int32_t x, int32_t y, int32_t z, int32_t w)
{
    fprintf(glw_state.log_fp, "glRasterPos4i\n");
    fflush(glw_state.log_fp);
    dllRasterPos4i(x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogRasterPos4iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glRasterPos4iv\n");
    fflush(glw_state.log_fp);
    dllRasterPos4iv(values);
}

void RENDERER_GL_API_CALL GL_LogRasterPos4s(
    int16_t x, int16_t y, int16_t z, int16_t w)
{
    fprintf(glw_state.log_fp, "glRasterPos4s\n");
    fflush(glw_state.log_fp);
    dllRasterPos4s(x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogRasterPos4sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glRasterPos4sv\n");
    fflush(glw_state.log_fp);
    dllRasterPos4sv(values);
}

void RENDERER_GL_API_CALL GL_LogReadBuffer(uint32_t mode)
{
    fprintf(glw_state.log_fp, "glReadBuffer\n");
    fflush(glw_state.log_fp);
    dllReadBuffer(mode);
}

void RENDERER_GL_API_CALL GL_LogReadPixels(
    int32_t x, int32_t y, int32_t width, int32_t height,
    uint32_t format, uint32_t type, void *pixels)
{
    fprintf(glw_state.log_fp, "glReadPixels\n");
    fflush(glw_state.log_fp);
    dllReadPixels(x, y, width, height, format, type, pixels);
}

void RENDERER_GL_API_CALL GL_LogRectd(
    double x1, double y1, double x2, double y2)
{
    fprintf(glw_state.log_fp, "glRectd\n");
    fflush(glw_state.log_fp);
    dllRectd(x1, y1, x2, y2);
}

/* Source: CoDUOMP.exe 0x004ceef0..0x004cf495. Core fixed-function QGL
 * logging wrappers from glRectdv through glTexCoord2fv. Each wrapper writes
 * its exact .rdata operation name, flushes glw_state.log_fp, and invokes the
 * corresponding driver entry. GL_LogRenderMode preserves the driver's GLint
 * return value. Scalar double calls are materialized through x87 stack slots
 * by the original i386 compiler; the typed calls preserve their values and
 * ordering without encoding a platform-specific stack layout. */
void RENDERER_GL_API_CALL GL_LogRectdv(
    const double *vertex1, const double *vertex2)
{
    fprintf(glw_state.log_fp, "glRectdv\n");
    fflush(glw_state.log_fp);
    dllRectdv(vertex1, vertex2);
}

void RENDERER_GL_API_CALL GL_LogRectf(
    float x1, float y1, float x2, float y2)
{
    fprintf(glw_state.log_fp, "glRectf\n");
    fflush(glw_state.log_fp);
    dllRectf(x1, y1, x2, y2);
}

void RENDERER_GL_API_CALL GL_LogRectfv(
    const float *vertex1, const float *vertex2)
{
    fprintf(glw_state.log_fp, "glRectfv\n");
    fflush(glw_state.log_fp);
    dllRectfv(vertex1, vertex2);
}

void RENDERER_GL_API_CALL GL_LogRecti(
    int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    fprintf(glw_state.log_fp, "glRecti\n");
    fflush(glw_state.log_fp);
    dllRecti(x1, y1, x2, y2);
}

void RENDERER_GL_API_CALL GL_LogRectiv(
    const int32_t *vertex1, const int32_t *vertex2)
{
    fprintf(glw_state.log_fp, "glRectiv\n");
    fflush(glw_state.log_fp);
    dllRectiv(vertex1, vertex2);
}

void RENDERER_GL_API_CALL GL_LogRects(
    int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    fprintf(glw_state.log_fp, "glRects\n");
    fflush(glw_state.log_fp);
    dllRects(x1, y1, x2, y2);
}

void RENDERER_GL_API_CALL GL_LogRectsv(
    const int16_t *vertex1, const int16_t *vertex2)
{
    fprintf(glw_state.log_fp, "glRectsv\n");
    fflush(glw_state.log_fp);
    dllRectsv(vertex1, vertex2);
}

int32_t RENDERER_GL_API_CALL GL_LogRenderMode(uint32_t mode)
{
    fprintf(glw_state.log_fp, "glRenderMode\n");
    fflush(glw_state.log_fp);
    return dllRenderMode(mode);
}

void RENDERER_GL_API_CALL GL_LogRotated(
    double angle, double x, double y, double z)
{
    fprintf(glw_state.log_fp, "glRotated\n");
    fflush(glw_state.log_fp);
    dllRotated(angle, x, y, z);
}

void RENDERER_GL_API_CALL GL_LogRotatef(
    float angle, float x, float y, float z)
{
    fprintf(glw_state.log_fp, "glRotatef\n");
    fflush(glw_state.log_fp);
    dllRotatef(angle, x, y, z);
}

void RENDERER_GL_API_CALL GL_LogScaled(double x, double y, double z)
{
    fprintf(glw_state.log_fp, "glScaled\n");
    fflush(glw_state.log_fp);
    dllScaled(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogScalef(float x, float y, float z)
{
    fprintf(glw_state.log_fp, "glScalef\n");
    fflush(glw_state.log_fp);
    dllScalef(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogSelectBuffer(int32_t size, uint32_t *buffer)
{
    fprintf(glw_state.log_fp, "glSelectBuffer\n");
    fflush(glw_state.log_fp);
    dllSelectBuffer(size, buffer);
}

void RENDERER_GL_API_CALL GL_LogShadeModel(uint32_t mode)
{
    fprintf(glw_state.log_fp, "glShadeModel\n");
    fflush(glw_state.log_fp);
    dllShadeModel(mode);
}

void RENDERER_GL_API_CALL GL_LogStencilFunc(
    uint32_t func, int32_t reference, uint32_t mask)
{
    fprintf(glw_state.log_fp, "glStencilFunc\n");
    fflush(glw_state.log_fp);
    dllStencilFunc(func, reference, mask);
}

void RENDERER_GL_API_CALL GL_LogStencilMask(uint32_t mask)
{
    fprintf(glw_state.log_fp, "glStencilMask\n");
    fflush(glw_state.log_fp);
    dllStencilMask(mask);
}

void RENDERER_GL_API_CALL GL_LogStencilOp(
    uint32_t stencilFail, uint32_t depthFail, uint32_t depthPass)
{
    fprintf(glw_state.log_fp, "glStencilOp\n");
    fflush(glw_state.log_fp);
    dllStencilOp(stencilFail, depthFail, depthPass);
}

void RENDERER_GL_API_CALL GL_LogTexCoord1d(double s)
{
    fprintf(glw_state.log_fp, "glTexCoord1d\n");
    fflush(glw_state.log_fp);
    dllTexCoord1d(s);
}

void RENDERER_GL_API_CALL GL_LogTexCoord1dv(const double *values)
{
    fprintf(glw_state.log_fp, "glTexCoord1dv\n");
    fflush(glw_state.log_fp);
    dllTexCoord1dv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord1f(float s)
{
    fprintf(glw_state.log_fp, "glTexCoord1f\n");
    fflush(glw_state.log_fp);
    dllTexCoord1f(s);
}

void RENDERER_GL_API_CALL GL_LogTexCoord1fv(const float *values)
{
    fprintf(glw_state.log_fp, "glTexCoord1fv\n");
    fflush(glw_state.log_fp);
    dllTexCoord1fv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord1i(int32_t s)
{
    fprintf(glw_state.log_fp, "glTexCoord1i\n");
    fflush(glw_state.log_fp);
    dllTexCoord1i(s);
}

void RENDERER_GL_API_CALL GL_LogTexCoord1iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glTexCoord1iv\n");
    fflush(glw_state.log_fp);
    dllTexCoord1iv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord1s(int16_t s)
{
    fprintf(glw_state.log_fp, "glTexCoord1s\n");
    fflush(glw_state.log_fp);
    dllTexCoord1s(s);
}

void RENDERER_GL_API_CALL GL_LogTexCoord1sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glTexCoord1sv\n");
    fflush(glw_state.log_fp);
    dllTexCoord1sv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord2d(double s, double t)
{
    fprintf(glw_state.log_fp, "glTexCoord2d\n");
    fflush(glw_state.log_fp);
    dllTexCoord2d(s, t);
}

void RENDERER_GL_API_CALL GL_LogTexCoord2dv(const double *values)
{
    fprintf(glw_state.log_fp, "glTexCoord2dv\n");
    fflush(glw_state.log_fp);
    dllTexCoord2dv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord2f(float s, float t)
{
    fprintf(glw_state.log_fp, "glTexCoord2f\n");
    fflush(glw_state.log_fp);
    dllTexCoord2f(s, t);
}

void RENDERER_GL_API_CALL GL_LogTexCoord2fv(const float *values)
{
    fprintf(glw_state.log_fp, "glTexCoord2fv\n");
    fflush(glw_state.log_fp);
    dllTexCoord2fv(values);
}

/* Source: CoDUOMP.exe 0x004cf4a0..0x004cfa45. Core fixed-function QGL
 * logging wrappers from glTexCoord2i through glTexImage1D. Each wrapper writes
 * its exact .rdata operation name, flushes glw_state.log_fp, and invokes the
 * corresponding driver entry. Scalar double calls are materialized through
 * x87 stack slots by the original i386 compiler; the typed calls preserve the
 * values and source-level argument ordering. */
void RENDERER_GL_API_CALL GL_LogTexCoord2i(int32_t s, int32_t t)
{
    fprintf(glw_state.log_fp, "glTexCoord2i\n");
    fflush(glw_state.log_fp);
    dllTexCoord2i(s, t);
}

void RENDERER_GL_API_CALL GL_LogTexCoord2iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glTexCoord2iv\n");
    fflush(glw_state.log_fp);
    dllTexCoord2iv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord2s(int16_t s, int16_t t)
{
    fprintf(glw_state.log_fp, "glTexCoord2s\n");
    fflush(glw_state.log_fp);
    dllTexCoord2s(s, t);
}

void RENDERER_GL_API_CALL GL_LogTexCoord2sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glTexCoord2sv\n");
    fflush(glw_state.log_fp);
    dllTexCoord2sv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord3d(double s, double t, double r)
{
    fprintf(glw_state.log_fp, "glTexCoord3d\n");
    fflush(glw_state.log_fp);
    dllTexCoord3d(s, t, r);
}

void RENDERER_GL_API_CALL GL_LogTexCoord3dv(const double *values)
{
    fprintf(glw_state.log_fp, "glTexCoord3dv\n");
    fflush(glw_state.log_fp);
    dllTexCoord3dv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord3f(float s, float t, float r)
{
    fprintf(glw_state.log_fp, "glTexCoord3f\n");
    fflush(glw_state.log_fp);
    dllTexCoord3f(s, t, r);
}

void RENDERER_GL_API_CALL GL_LogTexCoord3fv(const float *values)
{
    fprintf(glw_state.log_fp, "glTexCoord3fv\n");
    fflush(glw_state.log_fp);
    dllTexCoord3fv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord3i(int32_t s, int32_t t, int32_t r)
{
    fprintf(glw_state.log_fp, "glTexCoord3i\n");
    fflush(glw_state.log_fp);
    dllTexCoord3i(s, t, r);
}

void RENDERER_GL_API_CALL GL_LogTexCoord3iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glTexCoord3iv\n");
    fflush(glw_state.log_fp);
    dllTexCoord3iv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord3s(int16_t s, int16_t t, int16_t r)
{
    fprintf(glw_state.log_fp, "glTexCoord3s\n");
    fflush(glw_state.log_fp);
    dllTexCoord3s(s, t, r);
}

void RENDERER_GL_API_CALL GL_LogTexCoord3sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glTexCoord3sv\n");
    fflush(glw_state.log_fp);
    dllTexCoord3sv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord4d(
    double s, double t, double r, double q)
{
    fprintf(glw_state.log_fp, "glTexCoord4d\n");
    fflush(glw_state.log_fp);
    dllTexCoord4d(s, t, r, q);
}

void RENDERER_GL_API_CALL GL_LogTexCoord4dv(const double *values)
{
    fprintf(glw_state.log_fp, "glTexCoord4dv\n");
    fflush(glw_state.log_fp);
    dllTexCoord4dv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord4f(
    float s, float t, float r, float q)
{
    fprintf(glw_state.log_fp, "glTexCoord4f\n");
    fflush(glw_state.log_fp);
    dllTexCoord4f(s, t, r, q);
}

void RENDERER_GL_API_CALL GL_LogTexCoord4fv(const float *values)
{
    fprintf(glw_state.log_fp, "glTexCoord4fv\n");
    fflush(glw_state.log_fp);
    dllTexCoord4fv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord4i(
    int32_t s, int32_t t, int32_t r, int32_t q)
{
    fprintf(glw_state.log_fp, "glTexCoord4i\n");
    fflush(glw_state.log_fp);
    dllTexCoord4i(s, t, r, q);
}

void RENDERER_GL_API_CALL GL_LogTexCoord4iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glTexCoord4iv\n");
    fflush(glw_state.log_fp);
    dllTexCoord4iv(values);
}

void RENDERER_GL_API_CALL GL_LogTexCoord4s(
    int16_t s, int16_t t, int16_t r, int16_t q)
{
    fprintf(glw_state.log_fp, "glTexCoord4s\n");
    fflush(glw_state.log_fp);
    dllTexCoord4s(s, t, r, q);
}

void RENDERER_GL_API_CALL GL_LogTexCoord4sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glTexCoord4sv\n");
    fflush(glw_state.log_fp);
    dllTexCoord4sv(values);
}

void RENDERER_GL_API_CALL GL_LogTexEnvfv(
    uint32_t target, uint32_t parameter, const float *values)
{
    fprintf(glw_state.log_fp, "glTexEnvfv\n");
    fflush(glw_state.log_fp);
    dllTexEnvfv(target, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogTexEnviv(
    uint32_t target, uint32_t parameter, const int32_t *values)
{
    fprintf(glw_state.log_fp, "glTexEnviv\n");
    fflush(glw_state.log_fp);
    dllTexEnviv(target, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogTexGend(
    uint32_t coordinate, uint32_t parameter, double value)
{
    fprintf(glw_state.log_fp, "glTexGend\n");
    fflush(glw_state.log_fp);
    dllTexGend(coordinate, parameter, value);
}

void RENDERER_GL_API_CALL GL_LogTexGendv(
    uint32_t coordinate, uint32_t parameter, const double *values)
{
    fprintf(glw_state.log_fp, "glTexGendv\n");
    fflush(glw_state.log_fp);
    dllTexGendv(coordinate, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogTexGenf(
    uint32_t coordinate, uint32_t parameter, float value)
{
    fprintf(glw_state.log_fp, "glTexGenf\n");
    fflush(glw_state.log_fp);
    dllTexGenf(coordinate, parameter, value);
}

void RENDERER_GL_API_CALL GL_LogTexGenfv(
    uint32_t coordinate, uint32_t parameter, const float *values)
{
    fprintf(glw_state.log_fp, "glTexGenfv\n");
    fflush(glw_state.log_fp);
    dllTexGenfv(coordinate, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogTexGeni(
    uint32_t coordinate, uint32_t parameter, int32_t value)
{
    fprintf(glw_state.log_fp, "glTexGeni\n");
    fflush(glw_state.log_fp);
    dllTexGeni(coordinate, parameter, value);
}

void RENDERER_GL_API_CALL GL_LogTexGeniv(
    uint32_t coordinate, uint32_t parameter, const int32_t *values)
{
    fprintf(glw_state.log_fp, "glTexGeniv\n");
    fflush(glw_state.log_fp);
    dllTexGeniv(coordinate, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogTexImage1D(
    uint32_t target, int32_t level, int32_t internalFormat, int32_t width,
    int32_t border, uint32_t format, uint32_t type, const void *pixels)
{
    fprintf(glw_state.log_fp, "glTexImage1D\n");
    fflush(glw_state.log_fp);
    dllTexImage1D(
        target, level, internalFormat, width, border, format, type, pixels);
}

/* Source: CoDUOMP.exe 0x004cfa50..0x004d0065. Core fixed-function QGL
 * logging wrappers from glTexImage2D through glVertex4sv. Each wrapper writes
 * its exact .rdata operation name, flushes glw_state.log_fp, and invokes the
 * corresponding driver entry. The scalar double wrappers explicitly copy
 * their arguments through x87 stack slots in the original i386 code. */
void RENDERER_GL_API_CALL GL_LogTexImage2D(
    uint32_t target, int32_t level, int32_t internalFormat, int32_t width,
    int32_t height, int32_t border, uint32_t format, uint32_t type,
    const void *pixels)
{
    fprintf(glw_state.log_fp, "glTexImage2D\n");
    fflush(glw_state.log_fp);
    dllTexImage2D(
        target, level, internalFormat, width, height, border, format, type,
        pixels);
}

void RENDERER_GL_API_CALL GL_LogTexParameterfv(
    uint32_t target, uint32_t parameter, const float *values)
{
    fprintf(glw_state.log_fp, "glTexParameterfv\n");
    fflush(glw_state.log_fp);
    dllTexParameterfv(target, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogTexParameteriv(
    uint32_t target, uint32_t parameter, const int32_t *values)
{
    fprintf(glw_state.log_fp, "glTexParameteriv\n");
    fflush(glw_state.log_fp);
    dllTexParameteriv(target, parameter, values);
}

void RENDERER_GL_API_CALL GL_LogTexSubImage1D(
    uint32_t target, int32_t level, int32_t xOffset, int32_t width,
    uint32_t format, uint32_t type, const void *pixels)
{
    fprintf(glw_state.log_fp, "glTexSubImage1D\n");
    fflush(glw_state.log_fp);
    dllTexSubImage1D(
        target, level, xOffset, width, format, type, pixels);
}

void RENDERER_GL_API_CALL GL_LogTexSubImage2D(
    uint32_t target, int32_t level, int32_t xOffset, int32_t yOffset,
    int32_t width, int32_t height, uint32_t format, uint32_t type,
    const void *pixels)
{
    fprintf(glw_state.log_fp, "glTexSubImage2D\n");
    fflush(glw_state.log_fp);
    dllTexSubImage2D(
        target, level, xOffset, yOffset, width, height, format, type, pixels);
}

void RENDERER_GL_API_CALL GL_LogTranslated(double x, double y, double z)
{
    fprintf(glw_state.log_fp, "glTranslated\n");
    fflush(glw_state.log_fp);
    dllTranslated(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogTranslatef(float x, float y, float z)
{
    fprintf(glw_state.log_fp, "glTranslatef\n");
    fflush(glw_state.log_fp);
    dllTranslatef(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogVertex2d(double x, double y)
{
    fprintf(glw_state.log_fp, "glVertex2d\n");
    fflush(glw_state.log_fp);
    dllVertex2d(x, y);
}

void RENDERER_GL_API_CALL GL_LogVertex2dv(const double *values)
{
    fprintf(glw_state.log_fp, "glVertex2dv\n");
    fflush(glw_state.log_fp);
    dllVertex2dv(values);
}

void RENDERER_GL_API_CALL GL_LogVertex2f(float x, float y)
{
    fprintf(glw_state.log_fp, "glVertex2f\n");
    fflush(glw_state.log_fp);
    dllVertex2f(x, y);
}

void RENDERER_GL_API_CALL GL_LogVertex2fv(const float *values)
{
    fprintf(glw_state.log_fp, "glVertex2fv\n");
    fflush(glw_state.log_fp);
    dllVertex2fv(values);
}

void RENDERER_GL_API_CALL GL_LogVertex2i(int32_t x, int32_t y)
{
    fprintf(glw_state.log_fp, "glVertex2i\n");
    fflush(glw_state.log_fp);
    dllVertex2i(x, y);
}

void RENDERER_GL_API_CALL GL_LogVertex2iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glVertex2iv\n");
    fflush(glw_state.log_fp);
    dllVertex2iv(values);
}

void RENDERER_GL_API_CALL GL_LogVertex2s(int16_t x, int16_t y)
{
    fprintf(glw_state.log_fp, "glVertex2s\n");
    fflush(glw_state.log_fp);
    dllVertex2s(x, y);
}

void RENDERER_GL_API_CALL GL_LogVertex2sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glVertex2sv\n");
    fflush(glw_state.log_fp);
    dllVertex2sv(values);
}

void RENDERER_GL_API_CALL GL_LogVertex3d(double x, double y, double z)
{
    fprintf(glw_state.log_fp, "glVertex3d\n");
    fflush(glw_state.log_fp);
    dllVertex3d(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogVertex3dv(const double *values)
{
    fprintf(glw_state.log_fp, "glVertex3dv\n");
    fflush(glw_state.log_fp);
    dllVertex3dv(values);
}

void RENDERER_GL_API_CALL GL_LogVertex3f(float x, float y, float z)
{
    fprintf(glw_state.log_fp, "glVertex3f\n");
    fflush(glw_state.log_fp);
    dllVertex3f(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogVertex3fv(const float *values)
{
    fprintf(glw_state.log_fp, "glVertex3fv\n");
    fflush(glw_state.log_fp);
    dllVertex3fv(values);
}

void RENDERER_GL_API_CALL GL_LogVertex3i(int32_t x, int32_t y, int32_t z)
{
    fprintf(glw_state.log_fp, "glVertex3i\n");
    fflush(glw_state.log_fp);
    dllVertex3i(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogVertex3iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glVertex3iv\n");
    fflush(glw_state.log_fp);
    dllVertex3iv(values);
}

void RENDERER_GL_API_CALL GL_LogVertex3s(
    int16_t x, int16_t y, int16_t z)
{
    fprintf(glw_state.log_fp, "glVertex3s\n");
    fflush(glw_state.log_fp);
    dllVertex3s(x, y, z);
}

void RENDERER_GL_API_CALL GL_LogVertex3sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glVertex3sv\n");
    fflush(glw_state.log_fp);
    dllVertex3sv(values);
}

void RENDERER_GL_API_CALL GL_LogVertex4d(
    double x, double y, double z, double w)
{
    fprintf(glw_state.log_fp, "glVertex4d\n");
    fflush(glw_state.log_fp);
    dllVertex4d(x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogVertex4dv(const double *values)
{
    fprintf(glw_state.log_fp, "glVertex4dv\n");
    fflush(glw_state.log_fp);
    dllVertex4dv(values);
}

void RENDERER_GL_API_CALL GL_LogVertex4f(
    float x, float y, float z, float w)
{
    fprintf(glw_state.log_fp, "glVertex4f\n");
    fflush(glw_state.log_fp);
    dllVertex4f(x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogVertex4fv(const float *values)
{
    fprintf(glw_state.log_fp, "glVertex4fv\n");
    fflush(glw_state.log_fp);
    dllVertex4fv(values);
}

void RENDERER_GL_API_CALL GL_LogVertex4i(
    int32_t x, int32_t y, int32_t z, int32_t w)
{
    fprintf(glw_state.log_fp, "glVertex4i\n");
    fflush(glw_state.log_fp);
    dllVertex4i(x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogVertex4iv(const int32_t *values)
{
    fprintf(glw_state.log_fp, "glVertex4iv\n");
    fflush(glw_state.log_fp);
    dllVertex4iv(values);
}

void RENDERER_GL_API_CALL GL_LogVertex4s(
    int16_t x, int16_t y, int16_t z, int16_t w)
{
    fprintf(glw_state.log_fp, "glVertex4s\n");
    fflush(glw_state.log_fp);
    dllVertex4s(x, y, z, w);
}

void RENDERER_GL_API_CALL GL_LogVertex4sv(const int16_t *values)
{
    fprintf(glw_state.log_fp, "glVertex4sv\n");
    fflush(glw_state.log_fp);
    dllVertex4sv(values);
}
#endif

#if !defined(GL_DEBUG_WRAPPERS_C_PIECE) || GL_DEBUG_WRAPPERS_C_PIECE == 3
/* Source: CoDUOMP.exe 0x004f70d0..0x004f70e8.
 * Name and argument: exact same-module Mac symbol GLimp_LogComment. */
void GLimp_LogComment(const char *comment)
{
    if (glw_state.log_fp != NULL)
        fprintf(glw_state.log_fp, "%s", comment);
}
#endif
