#include "gl_error_wrappers.h"

#include "gl_debug.h"
#include <windows.h>
#include "client/engine/q_shared.h"

enum {
    RENDERER_PLATFORM_NO_ERROR = 0
};

/* Source: CoDUOMP.exe 0x004d05e0..0x004d071b. These extension dispatch
 * wrappers call the real GL entry, query glGetError exactly once afterward,
 * and print the operation-specific diagnostic only for a nonzero result.
 * Provisional Checked names distinguish this layer from the separate
 * GL_Log* stream wrappers at 0x004cab50..0x004cae95. */
void RENDERER_GL_API_CALL GL_CheckedMultiTexCoord2fARB(
    uint32_t target, float s, float t)
{
    uint32_t error;

    dllMultiTexCoord2fARB(target, s, t);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMultiTexCoord2fARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedActiveTextureARB(uint32_t texture)
{
    uint32_t error;

    dllActiveTextureARB(texture);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glActiveTextureARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedClientActiveTextureARB(uint32_t texture)
{
    uint32_t error;

    dllClientActiveTextureARB(texture);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glClientActiveTextureARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLockArraysEXT(
    int32_t first, int32_t count)
{
    uint32_t error;

    dllLockArraysEXT(first, count);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLockArraysEXT: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedUnlockArraysEXT(void)
{
    uint32_t error;

    dllUnlockArraysEXT();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glUnlockArraysEXT: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPNTrianglesiATI(
    uint32_t parameter, int32_t value)
{
    uint32_t error;

    dllPNTrianglesiATI(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPNTrianglesiATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPNTrianglesfATI(
    uint32_t parameter, float value)
{
    uint32_t error;

    dllPNTrianglesfATI(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPNTrianglesfATI: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d0720..0x004d097d. Checked dispatch for the draw-
 * range and ARB compressed-texture entry points. Argument order and widths are
 * proven by the explicit right-to-left stack copies before each driver call. */
void RENDERER_GL_API_CALL GL_CheckedDrawRangeElementsEXT(
    uint32_t mode, uint32_t start, uint32_t end, int32_t count,
    uint32_t type, const void *indices)
{
    uint32_t error;

    dllDrawRangeElementsEXT(
        mode, start, end, count, type, indices);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDrawRangeElementsEXT: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedCompressedTexImage3DARB(
    uint32_t target, int32_t level, uint32_t internalFormat, int32_t width,
    int32_t height, int32_t depth, int32_t border, int32_t imageSize,
    const void *data)
{
    uint32_t error;

    dllCompressedTexImage3DARB(
        target, level, internalFormat, width, height, depth, border, imageSize,
        data);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCompressedTexImage3DARB: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedCompressedTexImage2DARB(
    uint32_t target, int32_t level, uint32_t internalFormat, int32_t width,
    int32_t height, int32_t border, int32_t imageSize, const void *data)
{
    uint32_t error;

    dllCompressedTexImage2DARB(
        target, level, internalFormat, width, height, border, imageSize, data);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCompressedTexImage2DARB: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedCompressedTexImage1DARB(
    uint32_t target, int32_t level, uint32_t internalFormat, int32_t width,
    int32_t border, int32_t imageSize, const void *data)
{
    uint32_t error;

    dllCompressedTexImage1DARB(
        target, level, internalFormat, width, border, imageSize, data);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCompressedTexImage1DARB: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedCompressedTexSubImage3DARB(
    uint32_t target, int32_t level, int32_t xOffset, int32_t yOffset,
    int32_t zOffset, int32_t width, int32_t height, int32_t depth,
    uint32_t format, int32_t imageSize, const void *data)
{
    uint32_t error;

    dllCompressedTexSubImage3DARB(
        target, level, xOffset, yOffset, zOffset, width, height, depth, format,
        imageSize, data);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glCompressedTexSubImage3DARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedCompressedTexSubImage2DARB(
    uint32_t target, int32_t level, int32_t xOffset, int32_t yOffset,
    int32_t width, int32_t height, uint32_t format, int32_t imageSize,
    const void *data)
{
    uint32_t error;

    dllCompressedTexSubImage2DARB(
        target, level, xOffset, yOffset, width, height, format, imageSize,
        data);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glCompressedTexSubImage2DARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedCompressedTexSubImage1DARB(
    uint32_t target, int32_t level, int32_t xOffset, int32_t width,
    uint32_t format, int32_t imageSize, const void *data)
{
    uint32_t error;

    dllCompressedTexSubImage1DARB(
        target, level, xOffset, width, format, imageSize, data);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glCompressedTexSubImage1DARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedGetCompressedTexImageARB(
    uint32_t target, int32_t level, void *image)
{
    uint32_t error;

    dllGetCompressedTexImageARB(target, level, image);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetCompressedTexImageARB: glGetError() = 0x%04x\n",
                   error);
}

/* Source: CoDUOMP.exe 0x004d0980..0x004d0bcd. Checked ARB buffer-object
 * dispatch. glIsBufferARB and glUnmapBufferARB save AL across glGetError;
 * glMapBufferARB saves the complete returned pointer in ESI. */
void RENDERER_GL_API_CALL GL_CheckedBindBufferARB(
    uint32_t target, uint32_t buffer)
{
    uint32_t error;

    dllBindBufferARB(target, buffer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glBindBufferARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDeleteBuffersARB(
    int32_t count, const uint32_t *buffers)
{
    uint32_t error;

    dllDeleteBuffersARB(count, buffers);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDeleteBuffersARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGenBuffersARB(
    int32_t count, uint32_t *buffers)
{
    uint32_t error;

    dllGenBuffersARB(count, buffers);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGenBuffersARB: glGetError() = 0x%04x\n", error);
}

uint8_t RENDERER_GL_API_CALL GL_CheckedIsBufferARB(uint32_t buffer)
{
    uint8_t result;
    uint32_t error;

    result = dllIsBufferARB(buffer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIsBufferARB: glGetError() = 0x%04x\n", error);
    return result;
}

void RENDERER_GL_API_CALL GL_CheckedBufferDataARB(
    uint32_t target, GLsizeiptrARB size, const void *data, uint32_t usage)
{
    uint32_t error;

    dllBufferDataARB(target, size, data, usage);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glBufferDataARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedBufferSubDataARB(
    uint32_t target, GLintptrARB offset, GLsizeiptrARB size, const void *data)
{
    uint32_t error;

    dllBufferSubDataARB(target, offset, size, data);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glBufferSubDataARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetBufferSubDataARB(
    uint32_t target, GLintptrARB offset, GLsizeiptrARB size, void *data)
{
    uint32_t error;

    dllGetBufferSubDataARB(target, offset, size, data);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetBufferSubDataARB: glGetError() = 0x%04x\n", error);
}

void *RENDERER_GL_API_CALL GL_CheckedMapBufferARB(
    uint32_t target, uint32_t access)
{
    void *result;
    uint32_t error;

    result = dllMapBufferARB(target, access);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMapBufferARB: glGetError() = 0x%04x\n", error);
    return result;
}

uint8_t RENDERER_GL_API_CALL GL_CheckedUnmapBufferARB(uint32_t target)
{
    uint8_t result;
    uint32_t error;

    result = dllUnmapBufferARB(target);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glUnmapBufferARB: glGetError() = 0x%04x\n", error);
    return result;
}

void RENDERER_GL_API_CALL GL_CheckedGetBufferParameterivARB(
    uint32_t target, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetBufferParameterivARB(target, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetBufferParameterivARB: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedGetBufferPointervARB(
    uint32_t target, uint32_t parameter, void **pointer)
{
    uint32_t error;

    dllGetBufferPointervARB(target, parameter, pointer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetBufferPointervARB: glGetError() = 0x%04x\n",
                   error);
}

/* Source: CoDUOMP.exe 0x004d0bd0..0x004d0e7b. Checked ATI object-buffer and
 * array-object dispatch. glNewObjectBufferATI saves the returned object name
 * in ESI and glIsObjectBufferATI saves AL while each wrapper checks the error. */
uint32_t RENDERER_GL_API_CALL GL_CheckedNewObjectBufferATI(
    int32_t size, const void *data, uint32_t usage)
{
    uint32_t result;
    uint32_t error;

    result = dllNewObjectBufferATI(size, data, usage);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNewObjectBufferATI: glGetError() = 0x%04x\n", error);
    return result;
}

uint8_t RENDERER_GL_API_CALL GL_CheckedIsObjectBufferATI(uint32_t buffer)
{
    uint8_t result;
    uint32_t error;

    result = dllIsObjectBufferATI(buffer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIsObjectBufferATI: glGetError() = 0x%04x\n", error);
    return result;
}

void RENDERER_GL_API_CALL GL_CheckedUpdateObjectBufferATI(
    uint32_t buffer, uint32_t offset, int32_t size, const void *data,
    uint32_t preserveMode)
{
    uint32_t error;

    dllUpdateObjectBufferATI(
        buffer, offset, size, data, preserveMode);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glUpdateObjectBufferATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetObjectBufferfvATI(
    uint32_t buffer, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetObjectBufferfvATI(buffer, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetObjectBufferfvATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetObjectBufferivATI(
    uint32_t buffer, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetObjectBufferivATI(buffer, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetObjectBufferivATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedFreeObjectBufferATI(uint32_t buffer)
{
    uint32_t error;

    dllFreeObjectBufferATI(buffer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glFreeObjectBufferATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedArrayObjectATI(
    uint32_t array, int32_t size, uint32_t type, int32_t stride,
    uint32_t buffer, uint32_t offset)
{
    uint32_t error;

    dllArrayObjectATI(array, size, type, stride, buffer, offset);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glArrayObjectATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetArrayObjectfvATI(
    uint32_t array, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetArrayObjectfvATI(array, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetArrayObjectfvATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetArrayObjectivATI(
    uint32_t array, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetArrayObjectivATI(array, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetArrayObjectivATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVariantArrayObjectATI(
    uint32_t id, uint32_t type, int32_t stride, uint32_t buffer,
    uint32_t offset)
{
    uint32_t error;

    dllVariantArrayObjectATI(id, type, stride, buffer, offset);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVariantArrayObjectATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetVariantArrayObjectfvATI(
    uint32_t id, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetVariantArrayObjectfvATI(id, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetVariantArrayObjectfvATI: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedGetVariantArrayObjectivATI(
    uint32_t id, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetVariantArrayObjectivATI(id, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetVariantArrayObjectivATI: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedElementPointerATI(
    uint32_t type, const void *pointer)
{
    uint32_t error;

    dllElementPointerATI(type, pointer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glElementPointerATI: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d0e80..0x004d10fb. Checked ATI element-array and
 * NV vertex-array/fence dispatch. The WGL allocator preserves its native
 * pointer result across GetLastError; the two fence predicates preserve AL
 * across glGetError. */
void RENDERER_GL_API_CALL GL_CheckedDrawElementArrayATI(
    uint32_t mode, int32_t count)
{
    uint32_t error;

    dllDrawElementArrayATI(mode, count);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDrawElementArrayATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDrawRangeElementArrayATI(
    uint32_t mode, uint32_t start, uint32_t end, int32_t count)
{
    uint32_t error;

    dllDrawRangeElementArrayATI(mode, start, end, count);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glDrawRangeElementArrayATI: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedFlushVertexArrayRangeNV(void)
{
    uint32_t error;

    dllFlushVertexArrayRangeNV();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glFlushVertexArrayRangeNV: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexArrayRangeNV(
    int32_t length, const void *pointer)
{
    uint32_t error;

    dllVertexArrayRangeNV(length, pointer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexArrayRangeNV: glGetError() = 0x%04x\n", error);
}

void *RENDERER_GL_API_CALL GL_CheckedAllocateMemoryNV(
    int32_t size, float readFrequency, float writeFrequency, float priority)
{
    void *result;
    uint32_t error;

    result = dllAllocateMemoryNV(
        size, readFrequency, writeFrequency, priority);
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    error = GetLastError();
    if (error != RENDERER_PLATFORM_NO_ERROR)
        Com_Printf("^3wglAllocateMemoryNV: GetLastError() = 0x%04x\n", error);
    return result;
}

void RENDERER_GL_API_CALL GL_CheckedFreeMemoryNV(void *memory)
{
    uint32_t error;

    dllFreeMemoryNV(memory);
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    error = GetLastError();
    if (error != RENDERER_PLATFORM_NO_ERROR)
        Com_Printf("^3wglFreeMemoryNV: GetLastError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDeleteFencesNV(
    int32_t count, const uint32_t *fences)
{
    uint32_t error;

    dllDeleteFencesNV(count, fences);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDeleteFencesNV: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGenFencesNV(
    int32_t count, uint32_t *fences)
{
    uint32_t error;

    dllGenFencesNV(count, fences);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGenFencesNV: glGetError() = 0x%04x\n", error);
}

uint8_t RENDERER_GL_API_CALL GL_CheckedIsFenceNV(uint32_t fence)
{
    uint8_t result;
    uint32_t error;

    result = dllIsFenceNV(fence);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIsFenceNV: glGetError() = 0x%04x\n", error);
    return result;
}

uint8_t RENDERER_GL_API_CALL GL_CheckedTestFenceNV(uint32_t fence)
{
    uint8_t result;
    uint32_t error;

    result = dllTestFenceNV(fence);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTestFenceNV: glGetError() = 0x%04x\n", error);
    return result;
}

void RENDERER_GL_API_CALL GL_CheckedGetFenceivNV(
    uint32_t fence, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetFenceivNV(fence, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetFenceivNV: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedFinishFenceNV(uint32_t fence)
{
    uint32_t error;

    dllFinishFenceNV(fence);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glFinishFenceNV: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedSetFenceNV(
    uint32_t fence, uint32_t condition)
{
    uint32_t error;

    dllSetFenceNV(fence, condition);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glSetFenceNV: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d1100..0x004d1460. Checked NV register-combiner
 * setters and queries. Argument order and the three GLboolean output controls
 * match the corresponding extension driver signatures. */
void RENDERER_GL_API_CALL GL_CheckedCombinerParameterfvNV(
    uint32_t parameter, const float *values)
{
    uint32_t error;

    dllCombinerParameterfvNV(parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCombinerParameterfvNV: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedCombinerParameterfNV(
    uint32_t parameter, float value)
{
    uint32_t error;

    dllCombinerParameterfNV(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCombinerParameterfNV: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedCombinerParameterivNV(
    uint32_t parameter, const int32_t *values)
{
    uint32_t error;

    dllCombinerParameterivNV(parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCombinerParameterivNV: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedCombinerParameteriNV(
    uint32_t parameter, int32_t value)
{
    uint32_t error;

    dllCombinerParameteriNV(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCombinerParameteriNV: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedCombinerInputNV(
    uint32_t stage, uint32_t portion, uint32_t variable, uint32_t input,
    uint32_t mapping, uint32_t componentUsage)
{
    uint32_t error;

    dllCombinerInputNV(
        stage, portion, variable, input, mapping, componentUsage);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCombinerInputNV: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedCombinerOutputNV(
    uint32_t stage, uint32_t portion, uint32_t abOutput, uint32_t cdOutput,
    uint32_t sumOutput, uint32_t scale, uint32_t bias,
    uint8_t abDotProduct, uint8_t cdDotProduct, uint8_t muxSum)
{
    uint32_t error;

    dllCombinerOutputNV(
        stage, portion, abOutput, cdOutput, sumOutput, scale, bias,
        abDotProduct, cdDotProduct, muxSum);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCombinerOutputNV: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedFinalCombinerInputNV(
    uint32_t variable, uint32_t input, uint32_t mapping,
    uint32_t componentUsage)
{
    uint32_t error;

    dllFinalCombinerInputNV(
        variable, input, mapping, componentUsage);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glFinalCombinerInputNV: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedGetCombinerInputParameterfvNV(
    uint32_t stage, uint32_t portion, uint32_t variable, uint32_t parameter,
    float *values)
{
    uint32_t error;

    dllGetCombinerInputParameterfvNV(
        stage, portion, variable, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetCombinerInputParameterfvNV: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedGetCombinerInputParameterivNV(
    uint32_t stage, uint32_t portion, uint32_t variable, uint32_t parameter,
    int32_t *values)
{
    uint32_t error;

    dllGetCombinerInputParameterivNV(
        stage, portion, variable, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetCombinerInputParameterivNV: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedGetCombinerOutputParameterfvNV(
    uint32_t stage, uint32_t portion, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetCombinerOutputParameterfvNV(
        stage, portion, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetCombinerOutputParameterfvNV: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedGetCombinerOutputParameterivNV(
    uint32_t stage, uint32_t portion, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetCombinerOutputParameterivNV(
        stage, portion, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetCombinerOutputParameterivNV: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedGetFinalCombinerInputParameterfvNV(
    uint32_t variable, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetFinalCombinerInputParameterfvNV(
        variable, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetFinalCombinerInputParameterfvNV: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedGetFinalCombinerInputParameterivNV(
    uint32_t variable, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetFinalCombinerInputParameterivNV(
        variable, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetFinalCombinerInputParameterivNV: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedCombinerStageParameterfvNV(
    uint32_t stage, uint32_t parameter, const float *values)
{
    uint32_t error;

    dllCombinerStageParameterfvNV(stage, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCombinerStageParameterfvNV: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedGetCombinerStageParameterfvNV(
    uint32_t stage, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetCombinerStageParameterfvNV(stage, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetCombinerStageParameterfvNV: glGetError() = 0x%04x\n",
            error);
}

/* Source: CoDUOMP.exe 0x004d1460..0x004d17cb. Checked ATI fragment-shader
 * lifecycle, instruction emission, and constant upload. The generator saves
 * its returned shader-name base in ESI across glGetError. */
uint32_t RENDERER_GL_API_CALL GL_CheckedGenFragmentShadersATI(uint32_t range)
{
    uint32_t result;
    uint32_t error;

    result = dllGenFragmentShadersATI(range);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGenFragmentShadersATI: glGetError() = 0x%04x\n",
                   error);
    return result;
}

void RENDERER_GL_API_CALL GL_CheckedBindFragmentShaderATI(uint32_t shader)
{
    uint32_t error;

    dllBindFragmentShaderATI(shader);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glBindFragmentShaderATI: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedDeleteFragmentShaderATI(uint32_t shader)
{
    uint32_t error;

    dllDeleteFragmentShaderATI(shader);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDeleteFragmentShaderATI: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedBeginFragmentShaderATI(void)
{
    uint32_t error;

    dllBeginFragmentShaderATI();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glBeginFragmentShaderATI: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedEndFragmentShaderATI(void)
{
    uint32_t error;

    dllEndFragmentShaderATI();
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEndFragmentShaderATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPassTexCoordATI(
    uint32_t destination, uint32_t coordinate, uint32_t swizzle)
{
    uint32_t error;

    dllPassTexCoordATI(destination, coordinate, swizzle);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPassTexCoordATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedSampleMapATI(
    uint32_t destination, uint32_t interpolation, uint32_t swizzle)
{
    uint32_t error;

    dllSampleMapATI(destination, interpolation, swizzle);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glSampleMapATI: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColorFragmentOp1ATI(
    uint32_t operation, uint32_t destination, uint32_t destinationMask,
    uint32_t destinationModifier, uint32_t argument1,
    uint32_t argument1Replication, uint32_t argument1Modifier)
{
    uint32_t error;

    dllColorFragmentOp1ATI(
        operation, destination, destinationMask, destinationModifier,
        argument1, argument1Replication, argument1Modifier);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColorFragmentOp1ATI: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedColorFragmentOp2ATI(
    uint32_t operation, uint32_t destination, uint32_t destinationMask,
    uint32_t destinationModifier, uint32_t argument1,
    uint32_t argument1Replication, uint32_t argument1Modifier,
    uint32_t argument2, uint32_t argument2Replication,
    uint32_t argument2Modifier)
{
    uint32_t error;

    dllColorFragmentOp2ATI(
        operation, destination, destinationMask, destinationModifier,
        argument1, argument1Replication, argument1Modifier, argument2,
        argument2Replication, argument2Modifier);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColorFragmentOp2ATI: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedColorFragmentOp3ATI(
    uint32_t operation, uint32_t destination, uint32_t destinationMask,
    uint32_t destinationModifier, uint32_t argument1,
    uint32_t argument1Replication, uint32_t argument1Modifier,
    uint32_t argument2, uint32_t argument2Replication,
    uint32_t argument2Modifier, uint32_t argument3,
    uint32_t argument3Replication, uint32_t argument3Modifier)
{
    uint32_t error;

    dllColorFragmentOp3ATI(
        operation, destination, destinationMask, destinationModifier,
        argument1, argument1Replication, argument1Modifier, argument2,
        argument2Replication, argument2Modifier, argument3,
        argument3Replication, argument3Modifier);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColorFragmentOp3ATI: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedAlphaFragmentOp1ATI(
    uint32_t operation, uint32_t destination, uint32_t destinationModifier,
    uint32_t argument1, uint32_t argument1Replication,
    uint32_t argument1Modifier)
{
    uint32_t error;

    dllAlphaFragmentOp1ATI(
        operation, destination, destinationModifier, argument1,
        argument1Replication, argument1Modifier);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glAlphaFragmentOp1ATI: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedAlphaFragmentOp2ATI(
    uint32_t operation, uint32_t destination, uint32_t destinationModifier,
    uint32_t argument1, uint32_t argument1Replication,
    uint32_t argument1Modifier, uint32_t argument2,
    uint32_t argument2Replication, uint32_t argument2Modifier)
{
    uint32_t error;

    dllAlphaFragmentOp2ATI(
        operation, destination, destinationModifier, argument1,
        argument1Replication, argument1Modifier, argument2,
        argument2Replication, argument2Modifier);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glAlphaFragmentOp2ATI: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedAlphaFragmentOp3ATI(
    uint32_t operation, uint32_t destination, uint32_t destinationModifier,
    uint32_t argument1, uint32_t argument1Replication,
    uint32_t argument1Modifier, uint32_t argument2,
    uint32_t argument2Replication, uint32_t argument2Modifier,
    uint32_t argument3, uint32_t argument3Replication,
    uint32_t argument3Modifier)
{
    uint32_t error;

    dllAlphaFragmentOp3ATI(
        operation, destination, destinationModifier, argument1,
        argument1Replication, argument1Modifier, argument2,
        argument2Replication, argument2Modifier, argument3,
        argument3Replication, argument3Modifier);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glAlphaFragmentOp3ATI: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedSetFragmentShaderConstantATI(
    uint32_t destination, const float *value)
{
    uint32_t error;

    dllSetFragmentShaderConstantATI(destination, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glSetFragmentShaderConstantATI: glGetError() = 0x%04x\n",
            error);
}

/* Source: CoDUOMP.exe 0x004d17d0..0x004d1aca. Checked scalar ARB vertex
 * attributes. Typed parameters preserve the original signed-short, float,
 * double, and normalized-unsigned-byte API widths without i386 stack math. */
void RENDERER_GL_API_CALL GL_CheckedVertexAttrib1sARB(
    uint32_t index, int16_t x)
{
    uint32_t error;

    dllVertexAttrib1sARB(index, x);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib1sARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib1fARB(
    uint32_t index, float x)
{
    uint32_t error;

    dllVertexAttrib1fARB(index, x);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib1fARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib1dARB(
    uint32_t index, double x)
{
    uint32_t error;

    dllVertexAttrib1dARB(index, x);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib1dARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib2sARB(
    uint32_t index, int16_t x, int16_t y)
{
    uint32_t error;

    dllVertexAttrib2sARB(index, x, y);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib2sARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib2fARB(
    uint32_t index, float x, float y)
{
    uint32_t error;

    dllVertexAttrib2fARB(index, x, y);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib2fARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib2dARB(
    uint32_t index, double x, double y)
{
    uint32_t error;

    dllVertexAttrib2dARB(index, x, y);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib2dARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib3sARB(
    uint32_t index, int16_t x, int16_t y, int16_t z)
{
    uint32_t error;

    dllVertexAttrib3sARB(index, x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib3sARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib3fARB(
    uint32_t index, float x, float y, float z)
{
    uint32_t error;

    dllVertexAttrib3fARB(index, x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib3fARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib3dARB(
    uint32_t index, double x, double y, double z)
{
    uint32_t error;

    dllVertexAttrib3dARB(index, x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib3dARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4sARB(
    uint32_t index, int16_t x, int16_t y, int16_t z, int16_t w)
{
    uint32_t error;

    dllVertexAttrib4sARB(index, x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4sARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4fARB(
    uint32_t index, float x, float y, float z, float w)
{
    uint32_t error;

    dllVertexAttrib4fARB(index, x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4fARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4dARB(
    uint32_t index, double x, double y, double z, double w)
{
    uint32_t error;

    dllVertexAttrib4dARB(index, x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4dARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4NubARB(
    uint32_t index, uint8_t x, uint8_t y, uint8_t z, uint8_t w)
{
    uint32_t error;

    dllVertexAttrib4NubARB(index, x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4NubARB: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d1ad0..0x004d1f1b. Checked ARB vector attribute
 * entry points. Each function retains its exact signedness, element width,
 * normalization variant, and const-qualified vector pointer. */
void RENDERER_GL_API_CALL GL_CheckedVertexAttrib1svARB(
    uint32_t index, const int16_t *values)
{
    uint32_t error;

    dllVertexAttrib1svARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib1svARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib1fvARB(
    uint32_t index, const float *values)
{
    uint32_t error;

    dllVertexAttrib1fvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib1fvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib1dvARB(
    uint32_t index, const double *values)
{
    uint32_t error;

    dllVertexAttrib1dvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib1dvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib2svARB(
    uint32_t index, const int16_t *values)
{
    uint32_t error;

    dllVertexAttrib2svARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib2svARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib2fvARB(
    uint32_t index, const float *values)
{
    uint32_t error;

    dllVertexAttrib2fvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib2fvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib2dvARB(
    uint32_t index, const double *values)
{
    uint32_t error;

    dllVertexAttrib2dvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib2dvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib3svARB(
    uint32_t index, const int16_t *values)
{
    uint32_t error;

    dllVertexAttrib3svARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib3svARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib3fvARB(
    uint32_t index, const float *values)
{
    uint32_t error;

    dllVertexAttrib3fvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib3fvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib3dvARB(
    uint32_t index, const double *values)
{
    uint32_t error;

    dllVertexAttrib3dvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib3dvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4bvARB(
    uint32_t index, const int8_t *values)
{
    uint32_t error;

    dllVertexAttrib4bvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4bvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4svARB(
    uint32_t index, const int16_t *values)
{
    uint32_t error;

    dllVertexAttrib4svARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4svARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4ivARB(
    uint32_t index, const int32_t *values)
{
    uint32_t error;

    dllVertexAttrib4ivARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4ivARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4ubvARB(
    uint32_t index, const uint8_t *values)
{
    uint32_t error;

    dllVertexAttrib4ubvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4ubvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4usvARB(
    uint32_t index, const uint16_t *values)
{
    uint32_t error;

    dllVertexAttrib4usvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4usvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4uivARB(
    uint32_t index, const uint32_t *values)
{
    uint32_t error;

    dllVertexAttrib4uivARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4uivARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4fvARB(
    uint32_t index, const float *values)
{
    uint32_t error;

    dllVertexAttrib4fvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4fvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4dvARB(
    uint32_t index, const double *values)
{
    uint32_t error;

    dllVertexAttrib4dvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4dvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4NbvARB(
    uint32_t index, const int8_t *values)
{
    uint32_t error;

    dllVertexAttrib4NbvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4NbvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4NsvARB(
    uint32_t index, const int16_t *values)
{
    uint32_t error;

    dllVertexAttrib4NsvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4NsvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4NivARB(
    uint32_t index, const int32_t *values)
{
    uint32_t error;

    dllVertexAttrib4NivARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4NivARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4NubvARB(
    uint32_t index, const uint8_t *values)
{
    uint32_t error;

    dllVertexAttrib4NubvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4NubvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4NusvARB(
    uint32_t index, const uint16_t *values)
{
    uint32_t error;

    dllVertexAttrib4NusvARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4NusvARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexAttrib4NuivARB(
    uint32_t index, const uint32_t *values)
{
    uint32_t error;

    dllVertexAttrib4NuivARB(index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttrib4NuivARB: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d1f20..0x004d208b. Checked ARB generic-attribute
 * array setup and initial program-object lifecycle calls. The vertex pointer
 * remains a native host pointer; only the API's normalized flag is byte-wide. */
void RENDERER_GL_API_CALL GL_CheckedVertexAttribPointerARB(
    uint32_t index, int32_t size, uint32_t type, uint8_t normalized,
    int32_t stride, const void *pointer)
{
    uint32_t error;

    dllVertexAttribPointerARB(
        index, size, type, normalized, stride, pointer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexAttribPointerARB: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedEnableVertexAttribArrayARB(uint32_t index)
{
    uint32_t error;

    dllEnableVertexAttribArrayARB(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glEnableVertexAttribArrayARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedDisableVertexAttribArrayARB(uint32_t index)
{
    uint32_t error;

    dllDisableVertexAttribArrayARB(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glDisableVertexAttribArrayARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedProgramStringARB(
    uint32_t target, uint32_t format, int32_t length, const void *string)
{
    uint32_t error;

    dllProgramStringARB(target, format, length, string);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glProgramStringARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedBindProgramARB(
    uint32_t target, uint32_t program)
{
    uint32_t error;

    dllBindProgramARB(target, program);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glBindProgramARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDeleteProgramsARB(
    int32_t count, const uint32_t *programs)
{
    uint32_t error;

    dllDeleteProgramsARB(count, programs);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDeleteProgramsARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGenProgramsARB(
    int32_t count, uint32_t *programs)
{
    uint32_t error;

    dllGenProgramsARB(count, programs);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGenProgramsARB: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d2090..0x004d226d. Checked ARB program
 * environment/local-parameter setters. The scalar-double wrappers preserve
 * all four 64-bit arguments; the vector wrappers pass the original arrays. */
void RENDERER_GL_API_CALL GL_CheckedProgramEnvParameter4fARB(
    uint32_t target, uint32_t index, float x, float y, float z, float w)
{
    uint32_t error;

    dllProgramEnvParameter4fARB(target, index, x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glProgramEnvParameter4fARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedProgramEnvParameter4dARB(
    uint32_t target, uint32_t index,
    double x, double y, double z, double w)
{
    uint32_t error;

    dllProgramEnvParameter4dARB(target, index, x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glProgramEnvParameter4dARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedProgramEnvParameter4fvARB(
    uint32_t target, uint32_t index, const float *values)
{
    uint32_t error;

    dllProgramEnvParameter4fvARB(target, index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glProgramEnvParameter4fvARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedProgramEnvParameter4dvARB(
    uint32_t target, uint32_t index, const double *values)
{
    uint32_t error;

    dllProgramEnvParameter4dvARB(target, index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glProgramEnvParameter4dvARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedProgramLocalParameter4fARB(
    uint32_t target, uint32_t index, float x, float y, float z, float w)
{
    uint32_t error;

    dllProgramLocalParameter4fARB(target, index, x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glProgramLocalParameter4fARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedProgramLocalParameter4dARB(
    uint32_t target, uint32_t index,
    double x, double y, double z, double w)
{
    uint32_t error;

    dllProgramLocalParameter4dARB(target, index, x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glProgramLocalParameter4dARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedProgramLocalParameter4fvARB(
    uint32_t target, uint32_t index, const float *values)
{
    uint32_t error;

    dllProgramLocalParameter4fvARB(target, index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glProgramLocalParameter4fvARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedProgramLocalParameter4dvARB(
    uint32_t target, uint32_t index, const double *values)
{
    uint32_t error;

    dllProgramLocalParameter4dvARB(target, index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glProgramLocalParameter4dvARB: glGetError() = 0x%04x\n",
            error);
}

/* Source: CoDUOMP.exe 0x004d2270..0x004d247c. Checked ARB program and
 * generic-attribute queries. GL_CheckedIsProgramARB preserves the driver's
 * byte-wide result across the subsequent glGetError call. */
void RENDERER_GL_API_CALL GL_CheckedGetProgramEnvParameterfvARB(
    uint32_t target, uint32_t index, float *values)
{
    uint32_t error;

    dllGetProgramEnvParameterfvARB(target, index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetProgramEnvParameterfvARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedGetProgramEnvParameterdvARB(
    uint32_t target, uint32_t index, double *values)
{
    uint32_t error;

    dllGetProgramEnvParameterdvARB(target, index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetProgramEnvParameterdvARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedGetProgramLocalParameterfvARB(
    uint32_t target, uint32_t index, float *values)
{
    uint32_t error;

    dllGetProgramLocalParameterfvARB(target, index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetProgramLocalParameterfvARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedGetProgramLocalParameterdvARB(
    uint32_t target, uint32_t index, double *values)
{
    uint32_t error;

    dllGetProgramLocalParameterdvARB(target, index, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetProgramLocalParameterdvARB: glGetError() = 0x%04x\n",
            error);
}

void RENDERER_GL_API_CALL GL_CheckedGetProgramivARB(
    uint32_t target, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetProgramivARB(target, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetProgramivARB: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetProgramStringARB(
    uint32_t target, uint32_t parameter, void *string)
{
    uint32_t error;

    dllGetProgramStringARB(target, parameter, string);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetProgramStringARB: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedGetVertexAttribdvARB(
    uint32_t index, uint32_t parameter, double *values)
{
    uint32_t error;

    dllGetVertexAttribdvARB(index, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetVertexAttribdvARB: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedGetVertexAttribfvARB(
    uint32_t index, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetVertexAttribfvARB(index, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetVertexAttribfvARB: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedGetVertexAttribivARB(
    uint32_t index, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetVertexAttribivARB(index, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetVertexAttribivARB: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedGetVertexAttribPointervARB(
    uint32_t index, uint32_t parameter, void **pointer)
{
    uint32_t error;

    dllGetVertexAttribPointervARB(index, parameter, pointer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetVertexAttribPointervARB: glGetError() = 0x%04x\n",
            error);
}

uint8_t RENDERER_GL_API_CALL GL_CheckedIsProgramARB(uint32_t program)
{
    uint8_t result;
    uint32_t error;

    result = dllIsProgramARB(program);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIsProgramARB: glGetError() = 0x%04x\n", error);
    return result;
}

/* Source: CoDUOMP.exe 0x004d2480..0x004d25f4. First checked core-OpenGL
 * wrapper group. GL_CheckedAreTexturesResident preserves the driver's
 * byte-wide aggregate result while the residence array is filled in place. */
void RENDERER_GL_API_CALL GL_CheckedAccum(uint32_t operation, float value)
{
    uint32_t error;

    dllAccum(operation, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glAccum: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedAlphaFunc(
    uint32_t function, float reference)
{
    uint32_t error;

    dllAlphaFunc(function, reference);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glAlphaFunc: glGetError() = 0x%04x\n", error);
}

uint8_t RENDERER_GL_API_CALL GL_CheckedAreTexturesResident(
    int32_t count, const uint32_t *textures, uint8_t *residences)
{
    uint8_t result;
    uint32_t error;

    result = dllAreTexturesResident(count, textures, residences);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glAreTexturesResident: glGetError() = 0x%04x\n",
                   error);
    return result;
}

void RENDERER_GL_API_CALL GL_CheckedArrayElement(int32_t index)
{
    uint32_t error;

    dllArrayElement(index);
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glArrayElement: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedBegin(uint32_t mode)
{
    uint32_t error;

    dllBegin(mode);
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glBegin: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedBindTexture(
    uint32_t target, uint32_t texture)
{
    uint32_t error;

    dllBindTexture(target, texture);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glBindTexture: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedBitmap(
    int32_t width, int32_t height, float xOrigin, float yOrigin,
    float xMove, float yMove, const uint8_t *bitmap)
{
    uint32_t error;

    dllBitmap(
        width, height, xOrigin, yOrigin, xMove, yMove, bitmap);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glBitmap: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d2600..0x004d27c6. Checked blend, display-list,
 * and clear-state wrappers. ClearDepth is the original double-precision API;
 * the remaining scalar and component arguments retain their native GL widths. */
void RENDERER_GL_API_CALL GL_CheckedBlendFunc(
    uint32_t sourceFactor, uint32_t destinationFactor)
{
    uint32_t error;

    dllBlendFunc(sourceFactor, destinationFactor);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glBlendFunc: glGetError() = 0x%04x\n", error);
}

/* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
void RENDERER_GL_API_CALL GL_CheckedCallList(uint32_t list)
{
    uint32_t error;

    dllCallList(list);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCallList: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedCallLists(
    int32_t count, uint32_t type, const void *lists)
{
    uint32_t error;

    dllCallLists(count, type, lists);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCallLists: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedClear(uint32_t mask)
{
    uint32_t error;

    dllClear(mask);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glClear: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedClearAccum(
    float red, float green, float blue, float alpha)
{
    uint32_t error;

    dllClearAccum(red, green, blue, alpha);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glClearAccum: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedClearColor(
    float red, float green, float blue, float alpha)
{
    uint32_t error;

    dllClearColor(red, green, blue, alpha);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glClearColor: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedClearDepth(double depth)
{
    uint32_t error;

    dllClearDepth(depth);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glClearDepth: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedClearIndex(float index)
{
    uint32_t error;

    dllClearIndex(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glClearIndex: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedClearStencil(int32_t stencil)
{
    uint32_t error;

    dllClearStencil(stencil);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glClearStencil: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d27d0..0x004d2b06. Checked clip-plane and
 * complete Color3 family. Scalar signedness and width follow the individual
 * OpenGL entry points; vector forms forward their typed source arrays. */
void RENDERER_GL_API_CALL GL_CheckedClipPlane(
    uint32_t plane, const double *equation)
{
    uint32_t error;

    dllClipPlane(plane, equation);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glClipPlane: glGetError() = 0x%04x\n", error);
}

/* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
void RENDERER_GL_API_CALL GL_CheckedColor3b(
    int8_t red, int8_t green, int8_t blue)
{
    uint32_t error;

    dllColor3b(red, green, blue);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3b: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3bv(const int8_t *values)
{
    uint32_t error;

    dllColor3bv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3bv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3d(
    double red, double green, double blue)
{
    uint32_t error;

    dllColor3d(red, green, blue);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3dv(const double *values)
{
    uint32_t error;

    dllColor3dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3f(
    float red, float green, float blue)
{
    uint32_t error;

    dllColor3f(red, green, blue);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3fv(const float *values)
{
    uint32_t error;

    dllColor3fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3i(
    int32_t red, int32_t green, int32_t blue)
{
    uint32_t error;

    dllColor3i(red, green, blue);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3iv(const int32_t *values)
{
    uint32_t error;

    dllColor3iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3s(
    int16_t red, int16_t green, int16_t blue)
{
    uint32_t error;

    dllColor3s(red, green, blue);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3sv(const int16_t *values)
{
    uint32_t error;

    dllColor3sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3sv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3ub(
    uint8_t red, uint8_t green, uint8_t blue)
{
    uint32_t error;

    dllColor3ub(red, green, blue);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3ub: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3ubv(const uint8_t *values)
{
    uint32_t error;

    dllColor3ubv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3ubv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3ui(
    uint32_t red, uint32_t green, uint32_t blue)
{
    uint32_t error;

    dllColor3ui(red, green, blue);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3ui: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3uiv(const uint32_t *values)
{
    uint32_t error;

    dllColor3uiv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3uiv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3us(
    uint16_t red, uint16_t green, uint16_t blue)
{
    uint32_t error;

    dllColor3us(red, green, blue);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3us: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor3usv(const uint16_t *values)
{
    uint32_t error;

    dllColor3usv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor3usv: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d2b10..0x004d2e96. Complete checked Color4
 * family. Each scalar variant retains the original component signedness and
 * width; each vector variant forwards the corresponding typed array. */
void RENDERER_GL_API_CALL GL_CheckedColor4b(
    int8_t red, int8_t green, int8_t blue, int8_t alpha)
{
    uint32_t error;

    dllColor4b(red, green, blue, alpha);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4b: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4bv(const int8_t *values)
{
    uint32_t error;

    dllColor4bv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4bv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4d(
    double red, double green, double blue, double alpha)
{
    uint32_t error;

    dllColor4d(red, green, blue, alpha);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4dv(const double *values)
{
    uint32_t error;

    dllColor4dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4f(
    float red, float green, float blue, float alpha)
{
    uint32_t error;

    dllColor4f(red, green, blue, alpha);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4fv(const float *values)
{
    uint32_t error;

    dllColor4fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4i(
    int32_t red, int32_t green, int32_t blue, int32_t alpha)
{
    uint32_t error;

    dllColor4i(red, green, blue, alpha);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4iv(const int32_t *values)
{
    uint32_t error;

    dllColor4iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4s(
    int16_t red, int16_t green, int16_t blue, int16_t alpha)
{
    uint32_t error;

    dllColor4s(red, green, blue, alpha);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4sv(const int16_t *values)
{
    uint32_t error;

    dllColor4sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4sv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4ub(
    uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    uint32_t error;

    dllColor4ub(red, green, blue, alpha);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4ub: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4ubv(const uint8_t *values)
{
    uint32_t error;

    dllColor4ubv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4ubv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4ui(
    uint32_t red, uint32_t green, uint32_t blue, uint32_t alpha)
{
    uint32_t error;

    dllColor4ui(red, green, blue, alpha);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4ui: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4uiv(const uint32_t *values)
{
    uint32_t error;

    dllColor4uiv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4uiv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4us(
    uint16_t red, uint16_t green, uint16_t blue, uint16_t alpha)
{
    uint32_t error;

    dllColor4us(red, green, blue, alpha);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4us: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColor4usv(const uint16_t *values)
{
    uint32_t error;

    dllColor4usv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColor4usv: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d2ea0..0x004d30e6. Checked color-array state,
 * framebuffer-to-framebuffer/texture copies, and face culling. Native host
 * pointers are retained for ColorPointer; copy dimensions remain signed GL
 * sizes/coordinates while targets and formats remain enum-width values. */
void RENDERER_GL_API_CALL GL_CheckedColorMask(
    uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    uint32_t error;

    dllColorMask(red, green, blue, alpha);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColorMask: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColorMaterial(
    uint32_t face, uint32_t mode)
{
    uint32_t error;

    dllColorMaterial(face, mode);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColorMaterial: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedColorPointer(
    int32_t size, uint32_t type, int32_t stride, const void *pointer)
{
    uint32_t error;

    dllColorPointer(size, type, stride, pointer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glColorPointer: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedCopyPixels(
    int32_t x, int32_t y, int32_t width, int32_t height, uint32_t type)
{
    uint32_t error;

    dllCopyPixels(x, y, width, height, type);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCopyPixels: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedCopyTexImage1D(
    uint32_t target, int32_t level, uint32_t internalFormat,
    int32_t x, int32_t y, int32_t width, int32_t border)
{
    uint32_t error;

    dllCopyTexImage1D(
        target, level, internalFormat, x, y, width, border);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCopyTexImage1D: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedCopyTexImage2D(
    uint32_t target, int32_t level, uint32_t internalFormat,
    int32_t x, int32_t y, int32_t width, int32_t height, int32_t border)
{
    uint32_t error;

    dllCopyTexImage2D(
        target, level, internalFormat, x, y, width, height, border);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCopyTexImage2D: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedCopyTexSubImage1D(
    uint32_t target, int32_t level, int32_t xOffset,
    int32_t x, int32_t y, int32_t width)
{
    uint32_t error;

    dllCopyTexSubImage1D(target, level, xOffset, x, y, width);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCopyTexSubImage1D: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedCopyTexSubImage2D(
    uint32_t target, int32_t level, int32_t xOffset, int32_t yOffset,
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    uint32_t error;

    dllCopyTexSubImage2D(
        target, level, xOffset, yOffset, x, y, width, height);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCopyTexSubImage2D: glGetError() = 0x%04x\n",
                   error);
}

void RENDERER_GL_API_CALL GL_CheckedCullFace(uint32_t mode)
{
    uint32_t error;

    dllCullFace(mode);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glCullFace: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d30f0..0x004d34b6. Checked fixed-function state,
 * drawing, edge-flag, display-list, and evaluator dispatch. The original
 * wrappers forward each argument to the driver slot, query glGetError once,
 * and print only when that query returns a nonzero error. */
void RENDERER_GL_API_CALL GL_CheckedDeleteLists(
    uint32_t list, int32_t range)
{
    uint32_t error;

    dllDeleteLists(list, range);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDeleteLists: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDeleteTextures(
    int32_t count, const uint32_t *textures)
{
    uint32_t error;

    dllDeleteTextures(count, textures);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDeleteTextures: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDepthFunc(uint32_t function)
{
    uint32_t error;

    dllDepthFunc(function);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDepthFunc: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDepthMask(uint8_t enabled)
{
    uint32_t error;

    dllDepthMask(enabled);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDepthMask: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDepthRange(
    double nearValue, double farValue)
{
    uint32_t error;

    dllDepthRange(nearValue, farValue);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDepthRange: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDisable(uint32_t capability)
{
    uint32_t error;

    dllDisable(capability);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDisable: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDisableClientState(uint32_t array)
{
    uint32_t error;

    dllDisableClientState(array);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDisableClientState: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDrawArrays(
    uint32_t mode, int32_t first, int32_t count)
{
    uint32_t error;

    dllDrawArrays(mode, first, count);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDrawArrays: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDrawBuffer(uint32_t buffer)
{
    uint32_t error;

    dllDrawBuffer(buffer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDrawBuffer: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDrawElements(
    uint32_t mode, int32_t count, uint32_t type, const void *indices)
{
    uint32_t error;

    dllDrawElements(mode, count, type, indices);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDrawElements: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedDrawPixels(
    int32_t width, int32_t height, uint32_t format, uint32_t type,
    const void *pixels)
{
    uint32_t error;

    dllDrawPixels(width, height, format, type, pixels);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glDrawPixels: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEdgeFlag(uint8_t flag)
{
    uint32_t error;

    dllEdgeFlag(flag);
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEdgeFlag: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEdgeFlagPointer(
    int32_t stride, const void *pointer)
{
    uint32_t error;

    dllEdgeFlagPointer(stride, pointer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEdgeFlagPointer: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEdgeFlagv(const uint8_t *flag)
{
    uint32_t error;

    dllEdgeFlagv(flag);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEdgeFlagv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEnable(uint32_t capability)
{
    uint32_t error;

    dllEnable(capability);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEnable: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEnableClientState(uint32_t array)
{
    uint32_t error;

    dllEnableClientState(array);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEnableClientState: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEnd(void)
{
    uint32_t error;

    dllEnd();
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEnd: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEndList(void)
{
    uint32_t error;

    dllEndList();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEndList: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEvalCoord1d(double u)
{
    uint32_t error;

    dllEvalCoord1d(u);
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEvalCoord1d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEvalCoord1dv(const double *u)
{
    uint32_t error;

    dllEvalCoord1dv(u);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEvalCoord1dv: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d34c0..0x004d396b. Checked evaluator completion,
 * feedback, pipeline completion, fog, projection, object generation, and
 * initial state-query dispatch. GL_CheckedGenLists preserves the driver's
 * return value across the error check exactly as the original wrapper does. */
void RENDERER_GL_API_CALL GL_CheckedEvalCoord1f(float u)
{
    uint32_t error;

    dllEvalCoord1f(u);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEvalCoord1f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEvalCoord1fv(const float *u)
{
    uint32_t error;

    dllEvalCoord1fv(u);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEvalCoord1fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEvalCoord2d(double u, double v)
{
    uint32_t error;

    dllEvalCoord2d(u, v);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEvalCoord2d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEvalCoord2dv(const double *values)
{
    uint32_t error;

    dllEvalCoord2dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEvalCoord2dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEvalCoord2f(float u, float v)
{
    uint32_t error;

    dllEvalCoord2f(u, v);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEvalCoord2f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEvalCoord2fv(const float *values)
{
    uint32_t error;

    dllEvalCoord2fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEvalCoord2fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEvalMesh1(
    uint32_t mode, int32_t i1, int32_t i2)
{
    uint32_t error;

    dllEvalMesh1(mode, i1, i2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEvalMesh1: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEvalMesh2(
    uint32_t mode, int32_t i1, int32_t i2, int32_t j1, int32_t j2)
{
    uint32_t error;

    dllEvalMesh2(mode, i1, i2, j1, j2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEvalMesh2: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEvalPoint1(int32_t i)
{
    uint32_t error;

    dllEvalPoint1(i);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEvalPoint1: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedEvalPoint2(int32_t i, int32_t j)
{
    uint32_t error;

    dllEvalPoint2(i, j);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glEvalPoint2: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedFeedbackBuffer(
    int32_t size, uint32_t type, float *buffer)
{
    uint32_t error;

    dllFeedbackBuffer(size, type, buffer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glFeedbackBuffer: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedFinish(void)
{
    uint32_t error;

    dllFinish();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glFinish: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedFlush(void)
{
    uint32_t error;

    dllFlush();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glFlush: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedFogf(uint32_t parameter, float value)
{
    uint32_t error;

    dllFogf(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glFogf: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedFogfv(
    uint32_t parameter, const float *values)
{
    uint32_t error;

    dllFogfv(parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glFogfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedFogi(uint32_t parameter, int32_t value)
{
    uint32_t error;

    dllFogi(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glFogi: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedFogiv(
    uint32_t parameter, const int32_t *values)
{
    uint32_t error;

    dllFogiv(parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glFogiv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedFrontFace(uint32_t mode)
{
    uint32_t error;

    dllFrontFace(mode);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glFrontFace: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedFrustum(
    double left, double right, double bottom, double top,
    double nearValue, double farValue)
{
    uint32_t error;

    dllFrustum(left, right, bottom, top, nearValue, farValue);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glFrustum: glGetError() = 0x%04x\n", error);
}

uint32_t RENDERER_GL_API_CALL GL_CheckedGenLists(int32_t range)
{
    uint32_t result;
    uint32_t error;

    result = dllGenLists(range);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGenLists: glGetError() = 0x%04x\n", error);
    return result;
}

void RENDERER_GL_API_CALL GL_CheckedGenTextures(
    int32_t count, uint32_t *textures)
{
    uint32_t error;

    dllGenTextures(count, textures);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGenTextures: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetBooleanv(
    uint32_t parameter, uint8_t *values)
{
    uint32_t error;

    dllGetBooleanv(parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetBooleanv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetClipPlane(
    uint32_t plane, double *equation)
{
    uint32_t error;

    dllGetClipPlane(plane, equation);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetClipPlane: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetDoublev(
    uint32_t parameter, double *values)
{
    uint32_t error;

    dllGetDoublev(parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetDoublev: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d3970..0x004d3eab. Checked state-query family and
 * glHint. GetError and GetString preserve the first driver's scalar/pointer
 * result across the separate diagnostic error query. All output parameters
 * remain native pointers with the element width proved by their GL entry. */
uint32_t RENDERER_GL_API_CALL GL_CheckedGetError(void)
{
    uint32_t result;
    uint32_t diagnosticError;

    result = dllGetError();
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    diagnosticError = dllGetError();
    if (diagnosticError != GL_NO_ERROR)
        Com_Printf("^3glGetError: glGetError() = 0x%04x\n",
                   diagnosticError);
    return result;
}

void RENDERER_GL_API_CALL GL_CheckedGetFloatv(
    uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetFloatv(parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetFloatv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetIntegerv(
    uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetIntegerv(parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetIntegerv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetLightfv(
    uint32_t light, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetLightfv(light, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetLightfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetLightiv(
    uint32_t light, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetLightiv(light, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetLightiv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetMapdv(
    uint32_t target, uint32_t query, double *values)
{
    uint32_t error;

    dllGetMapdv(target, query, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetMapdv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetMapfv(
    uint32_t target, uint32_t query, float *values)
{
    uint32_t error;

    dllGetMapfv(target, query, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetMapfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetMapiv(
    uint32_t target, uint32_t query, int32_t *values)
{
    uint32_t error;

    dllGetMapiv(target, query, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetMapiv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetMaterialfv(
    uint32_t face, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetMaterialfv(face, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetMaterialfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetMaterialiv(
    uint32_t face, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetMaterialiv(face, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetMaterialiv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetPixelMapfv(
    uint32_t map, float *values)
{
    uint32_t error;

    dllGetPixelMapfv(map, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetPixelMapfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetPixelMapuiv(
    uint32_t map, uint32_t *values)
{
    uint32_t error;

    dllGetPixelMapuiv(map, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetPixelMapuiv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetPixelMapusv(
    uint32_t map, uint16_t *values)
{
    uint32_t error;

    dllGetPixelMapusv(map, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetPixelMapusv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetPointerv(
    uint32_t parameter, void **value)
{
    uint32_t error;

    dllGetPointerv(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetPointerv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetPolygonStipple(uint8_t *mask)
{
    uint32_t error;

    dllGetPolygonStipple(mask);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetPolygonStipple: glGetError() = 0x%04x\n", error);
}

const uint8_t *RENDERER_GL_API_CALL GL_CheckedGetString(uint32_t name)
{
    const uint8_t *result;
    uint32_t error;

    result = dllGetString(name);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetString: glGetError() = 0x%04x\n", error);
    return result;
}

void RENDERER_GL_API_CALL GL_CheckedGetTexEnvfv(
    uint32_t target, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetTexEnvfv(target, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetTexEnvfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetTexEnviv(
    uint32_t target, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetTexEnviv(target, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetTexEnviv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetTexGendv(
    uint32_t coordinate, uint32_t parameter, double *values)
{
    uint32_t error;

    dllGetTexGendv(coordinate, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetTexGendv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetTexGenfv(
    uint32_t coordinate, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetTexGenfv(coordinate, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetTexGenfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetTexGeniv(
    uint32_t coordinate, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetTexGeniv(coordinate, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetTexGeniv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetTexImage(
    uint32_t target, int32_t level, uint32_t format, uint32_t type,
    void *pixels)
{
    uint32_t error;

    dllGetTexImage(target, level, format, type, pixels);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetTexImage: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetTexLevelParameterfv(
    uint32_t target, int32_t level, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetTexLevelParameterfv(target, level, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetTexLevelParameterfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetTexLevelParameteriv(
    uint32_t target, int32_t level, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetTexLevelParameteriv(target, level, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf(
            "^3glGetTexLevelParameteriv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetTexParameterfv(
    uint32_t target, uint32_t parameter, float *values)
{
    uint32_t error;

    dllGetTexParameterfv(target, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetTexParameterfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedGetTexParameteriv(
    uint32_t target, uint32_t parameter, int32_t *values)
{
    uint32_t error;

    dllGetTexParameteriv(target, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glGetTexParameteriv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedHint(uint32_t target, uint32_t mode)
{
    uint32_t error;

    dllHint(target, mode);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glHint: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d3eb0..0x004d42bd. Checked color-index,
 * interleaved-array, object-query, and initial lighting dispatch. The Is*
 * wrappers preserve the driver's one-byte GLboolean result across the
 * diagnostic query; scalar index widths follow the corresponding GL entry. */
void RENDERER_GL_API_CALL GL_CheckedIndexMask(uint32_t mask)
{
    uint32_t error;

    dllIndexMask(mask);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIndexMask: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedIndexPointer(
    uint32_t type, int32_t stride, const void *pointer)
{
    uint32_t error;

    dllIndexPointer(type, stride, pointer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIndexPointer: glGetError() = 0x%04x\n", error);
}

/* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
void RENDERER_GL_API_CALL GL_CheckedIndexd(double index)
{
    uint32_t error;

    dllIndexd(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIndexd: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedIndexdv(const double *index)
{
    uint32_t error;

    dllIndexdv(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIndexdv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedIndexf(float index)
{
    uint32_t error;

    dllIndexf(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIndexf: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedIndexfv(const float *index)
{
    uint32_t error;

    dllIndexfv(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIndexfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedIndexi(int32_t index)
{
    uint32_t error;

    dllIndexi(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIndexi: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedIndexiv(const int32_t *index)
{
    uint32_t error;

    dllIndexiv(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIndexiv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedIndexs(int16_t index)
{
    uint32_t error;

    dllIndexs(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIndexs: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedIndexsv(const int16_t *index)
{
    uint32_t error;

    dllIndexsv(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIndexsv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedIndexub(uint8_t index)
{
    uint32_t error;

    dllIndexub(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIndexub: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedIndexubv(const uint8_t *index)
{
    uint32_t error;

    dllIndexubv(index);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIndexubv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedInitNames(void)
{
    uint32_t error;

    dllInitNames();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glInitNames: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedInterleavedArrays(
    uint32_t format, int32_t stride, const void *pointer)
{
    uint32_t error;

    dllInterleavedArrays(format, stride, pointer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glInterleavedArrays: glGetError() = 0x%04x\n", error);
}

uint8_t RENDERER_GL_API_CALL GL_CheckedIsEnabled(uint32_t capability)
{
    uint8_t result;
    uint32_t error;

    result = dllIsEnabled(capability);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIsEnabled: glGetError() = 0x%04x\n", error);
    return result;
}

uint8_t RENDERER_GL_API_CALL GL_CheckedIsList(uint32_t list)
{
    uint8_t result;
    uint32_t error;

    result = dllIsList(list);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIsList: glGetError() = 0x%04x\n", error);
    return result;
}

uint8_t RENDERER_GL_API_CALL GL_CheckedIsTexture(uint32_t texture)
{
    uint8_t result;
    uint32_t error;

    result = dllIsTexture(texture);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glIsTexture: glGetError() = 0x%04x\n", error);
    return result;
}

void RENDERER_GL_API_CALL GL_CheckedLightModelf(
    uint32_t parameter, float value)
{
    uint32_t error;

    dllLightModelf(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLightModelf: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLightModelfv(
    uint32_t parameter, const float *values)
{
    uint32_t error;

    dllLightModelfv(parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLightModelfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLightModeli(
    uint32_t parameter, int32_t value)
{
    uint32_t error;

    dllLightModeli(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLightModeli: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLightModeliv(
    uint32_t parameter, const int32_t *values)
{
    uint32_t error;

    dllLightModeliv(parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLightModeliv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLightf(
    uint32_t light, uint32_t parameter, float value)
{
    uint32_t error;

    dllLightf(light, parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLightf: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d42c0..0x004d44b6. Checked lighting completion,
 * line/list state, matrix loads, selection-name loading, and logic operation
 * dispatch. The line stipple pattern retains its GLushort width. */
void RENDERER_GL_API_CALL GL_CheckedLightfv(
    uint32_t light, uint32_t parameter, const float *values)
{
    uint32_t error;

    dllLightfv(light, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLightfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLighti(
    uint32_t light, uint32_t parameter, int32_t value)
{
    uint32_t error;

    dllLighti(light, parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLighti: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLightiv(
    uint32_t light, uint32_t parameter, const int32_t *values)
{
    uint32_t error;

    dllLightiv(light, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLightiv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLineStipple(
    int32_t factor, uint16_t pattern)
{
    uint32_t error;

    dllLineStipple(factor, pattern);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLineStipple: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLineWidth(float width)
{
    uint32_t error;

    dllLineWidth(width);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLineWidth: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedListBase(uint32_t base)
{
    uint32_t error;

    dllListBase(base);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glListBase: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLoadIdentity(void)
{
    uint32_t error;

    dllLoadIdentity();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLoadIdentity: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLoadMatrixd(const double *matrix)
{
    uint32_t error;

    dllLoadMatrixd(matrix);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLoadMatrixd: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLoadMatrixf(const float *matrix)
{
    uint32_t error;

    dllLoadMatrixf(matrix);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLoadMatrixf: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLoadName(uint32_t name)
{
    uint32_t error;

    dllLoadName(name);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLoadName: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedLogicOp(uint32_t operation)
{
    uint32_t error;

    dllLogicOp(operation);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glLogicOp: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d44c0..0x004d47e0. Checked evaluator-map,
 * evaluator-grid, and material-state dispatch. The x87 loads and stores prove
 * that every d-suffixed domain argument remains a double at the driver
 * boundary; the remaining scalar and pointer widths match the OpenGL 1.1
 * entry-point signatures. */
void RENDERER_GL_API_CALL GL_CheckedMap1d(
    uint32_t target, double u1, double u2, int32_t stride, int32_t order,
    const double *points)
{
    uint32_t error;

    dllMap1d(target, u1, u2, stride, order, points);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMap1d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMap1f(
    uint32_t target, float u1, float u2, int32_t stride, int32_t order,
    const float *points)
{
    uint32_t error;

    dllMap1f(target, u1, u2, stride, order, points);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMap1f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMap2d(
    uint32_t target, double u1, double u2, int32_t uStride, int32_t uOrder,
    double v1, double v2, int32_t vStride, int32_t vOrder,
    const double *points)
{
    uint32_t error;

    dllMap2d(
        target, u1, u2, uStride, uOrder, v1, v2, vStride, vOrder, points);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMap2d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMap2f(
    uint32_t target, float u1, float u2, int32_t uStride, int32_t uOrder,
    float v1, float v2, int32_t vStride, int32_t vOrder,
    const float *points)
{
    uint32_t error;

    dllMap2f(
        target, u1, u2, uStride, uOrder, v1, v2, vStride, vOrder, points);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMap2f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMapGrid1d(
    int32_t count, double u1, double u2)
{
    uint32_t error;

    dllMapGrid1d(count, u1, u2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMapGrid1d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMapGrid1f(
    int32_t count, float u1, float u2)
{
    uint32_t error;

    dllMapGrid1f(count, u1, u2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMapGrid1f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMapGrid2d(
    int32_t uCount, double u1, double u2,
    int32_t vCount, double v1, double v2)
{
    uint32_t error;

    dllMapGrid2d(uCount, u1, u2, vCount, v1, v2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMapGrid2d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMapGrid2f(
    int32_t uCount, float u1, float u2,
    int32_t vCount, float v1, float v2)
{
    uint32_t error;

    dllMapGrid2f(uCount, u1, u2, vCount, v1, v2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMapGrid2f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMaterialf(
    uint32_t face, uint32_t parameter, float value)
{
    uint32_t error;

    dllMaterialf(face, parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMaterialf: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMaterialfv(
    uint32_t face, uint32_t parameter, const float *values)
{
    uint32_t error;

    dllMaterialfv(face, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMaterialfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMateriali(
    uint32_t face, uint32_t parameter, int32_t value)
{
    uint32_t error;

    dllMateriali(face, parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMateriali: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMaterialiv(
    uint32_t face, uint32_t parameter, const int32_t *values)
{
    uint32_t error;

    dllMaterialiv(face, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMaterialiv: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d47e0..0x004d4c40. Checked matrix/list,
 * fixed-function normal, projection, feedback-token, pixel-map, and pixel-
 * store dispatch. The Normal3b/Normal3s scalar parameters retain their GLbyte
 * and GLshort source widths even though stdcall allocates one stack word per
 * argument; Ortho retains all six double-width arguments. */
void RENDERER_GL_API_CALL GL_CheckedMatrixMode(uint32_t mode)
{
    uint32_t error;

    dllMatrixMode(mode);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMatrixMode: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMultMatrixd(const double *matrix)
{
    uint32_t error;

    dllMultMatrixd(matrix);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMultMatrixd: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedMultMatrixf(const float *matrix)
{
    uint32_t error;

    dllMultMatrixf(matrix);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glMultMatrixf: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedNewList(uint32_t list, uint32_t mode)
{
    uint32_t error;

    dllNewList(list, mode);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNewList: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedNormal3b(int8_t x, int8_t y, int8_t z)
{
    uint32_t error;

    dllNormal3b(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNormal3b: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedNormal3bv(const int8_t *values)
{
    uint32_t error;

    dllNormal3bv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNormal3bv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedNormal3d(double x, double y, double z)
{
    uint32_t error;

    dllNormal3d(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNormal3d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedNormal3dv(const double *values)
{
    uint32_t error;

    dllNormal3dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNormal3dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedNormal3f(float x, float y, float z)
{
    uint32_t error;

    dllNormal3f(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNormal3f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedNormal3fv(const float *values)
{
    uint32_t error;

    dllNormal3fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNormal3fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedNormal3i(
    int32_t x, int32_t y, int32_t z)
{
    uint32_t error;

    dllNormal3i(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNormal3i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedNormal3iv(const int32_t *values)
{
    uint32_t error;

    dllNormal3iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNormal3iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedNormal3s(
    int16_t x, int16_t y, int16_t z)
{
    uint32_t error;

    dllNormal3s(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNormal3s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedNormal3sv(const int16_t *values)
{
    uint32_t error;

    dllNormal3sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNormal3sv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedNormalPointer(
    uint32_t type, int32_t stride, const void *pointer)
{
    uint32_t error;

    dllNormalPointer(type, stride, pointer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glNormalPointer: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedOrtho(
    double left, double right, double bottom, double top,
    double nearValue, double farValue)
{
    uint32_t error;

    dllOrtho(left, right, bottom, top, nearValue, farValue);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glOrtho: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPassThrough(float token)
{
    uint32_t error;

    dllPassThrough(token);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPassThrough: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPixelMapfv(
    uint32_t map, int32_t mapSize, const float *values)
{
    uint32_t error;

    dllPixelMapfv(map, mapSize, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPixelMapfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPixelMapuiv(
    uint32_t map, int32_t mapSize, const uint32_t *values)
{
    uint32_t error;

    dllPixelMapuiv(map, mapSize, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPixelMapuiv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPixelMapusv(
    uint32_t map, int32_t mapSize, const uint16_t *values)
{
    uint32_t error;

    dllPixelMapusv(map, mapSize, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPixelMapusv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPixelStoref(
    uint32_t parameter, float value)
{
    uint32_t error;

    dllPixelStoref(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPixelStoref: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPixelStorei(
    uint32_t parameter, int32_t value)
{
    uint32_t error;

    dllPixelStorei(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPixelStorei: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d4c40..0x004d4ef0. Checked pixel-transfer,
 * point/polygon, attribute-stack, matrix-stack, and selection-name dispatch.
 * PolygonMode is the two-enum OpenGL entry immediately between PointSize and
 * PolygonOffset; its operation string and driver slot independently identify
 * the function. */
void RENDERER_GL_API_CALL GL_CheckedPixelTransferf(
    uint32_t parameter, float value)
{
    uint32_t error;

    dllPixelTransferf(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPixelTransferf: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPixelTransferi(
    uint32_t parameter, int32_t value)
{
    uint32_t error;

    dllPixelTransferi(parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPixelTransferi: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPixelZoom(float xFactor, float yFactor)
{
    uint32_t error;

    dllPixelZoom(xFactor, yFactor);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPixelZoom: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPointSize(float size)
{
    uint32_t error;

    dllPointSize(size);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPointSize: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPolygonMode(
    uint32_t face, uint32_t mode)
{
    uint32_t error;

    dllPolygonMode(face, mode);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPolygonMode: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPolygonOffset(float factor, float units)
{
    uint32_t error;

    dllPolygonOffset(factor, units);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPolygonOffset: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPolygonStipple(const uint8_t *mask)
{
    uint32_t error;

    dllPolygonStipple(mask);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPolygonStipple: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPopAttrib(void)
{
    uint32_t error;

    dllPopAttrib();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPopAttrib: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPopClientAttrib(void)
{
    uint32_t error;

    dllPopClientAttrib();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPopClientAttrib: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPopMatrix(void)
{
    uint32_t error;

    dllPopMatrix();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPopMatrix: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPopName(void)
{
    uint32_t error;

    dllPopName();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPopName: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPrioritizeTextures(
    int32_t count, const uint32_t *textures, const float *priorities)
{
    uint32_t error;

    dllPrioritizeTextures(count, textures, priorities);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPrioritizeTextures: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPushAttrib(uint32_t mask)
{
    uint32_t error;

    dllPushAttrib(mask);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPushAttrib: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPushClientAttrib(uint32_t mask)
{
    uint32_t error;

    dllPushClientAttrib(mask);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPushClientAttrib: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPushMatrix(void)
{
    uint32_t error;

    dllPushMatrix();
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPushMatrix: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedPushName(uint32_t name)
{
    uint32_t error;

    dllPushName(name);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glPushName: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d4ef0..0x004d53e0. Complete checked RasterPos
 * family for dimensions 2, 3, and 4 and scalar/vector forms. The x87 copies
 * prove double-width scalar arguments; GLshort scalar arguments retain their
 * source widths even though stdcall reserves a dword for each argument. */
void RENDERER_GL_API_CALL GL_CheckedRasterPos2d(double x, double y)
{
    uint32_t error;
    dllRasterPos2d(x, y);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos2d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos2dv(const double *values)
{
    uint32_t error;
    dllRasterPos2dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos2dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos2f(float x, float y)
{
    uint32_t error;
    dllRasterPos2f(x, y);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos2f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos2fv(const float *values)
{
    uint32_t error;
    dllRasterPos2fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos2fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos2i(int32_t x, int32_t y)
{
    uint32_t error;
    dllRasterPos2i(x, y);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos2i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos2iv(const int32_t *values)
{
    uint32_t error;
    dllRasterPos2iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos2iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos2s(int16_t x, int16_t y)
{
    uint32_t error;
    dllRasterPos2s(x, y);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos2s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos2sv(const int16_t *values)
{
    uint32_t error;
    dllRasterPos2sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos2sv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos3d(
    double x, double y, double z)
{
    uint32_t error;
    dllRasterPos3d(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos3d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos3dv(const double *values)
{
    uint32_t error;
    dllRasterPos3dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos3dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos3f(float x, float y, float z)
{
    uint32_t error;
    dllRasterPos3f(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos3f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos3fv(const float *values)
{
    uint32_t error;
    dllRasterPos3fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos3fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos3i(
    int32_t x, int32_t y, int32_t z)
{
    uint32_t error;
    dllRasterPos3i(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos3i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos3iv(const int32_t *values)
{
    uint32_t error;
    dllRasterPos3iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos3iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos3s(
    int16_t x, int16_t y, int16_t z)
{
    uint32_t error;
    dllRasterPos3s(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos3s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos3sv(const int16_t *values)
{
    uint32_t error;
    dllRasterPos3sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos3sv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos4d(
    double x, double y, double z, double w)
{
    uint32_t error;
    dllRasterPos4d(x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos4d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos4dv(const double *values)
{
    uint32_t error;
    dllRasterPos4dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos4dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos4f(
    float x, float y, float z, float w)
{
    uint32_t error;
    dllRasterPos4f(x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos4f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos4fv(const float *values)
{
    uint32_t error;
    dllRasterPos4fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos4fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos4i(
    int32_t x, int32_t y, int32_t z, int32_t w)
{
    uint32_t error;
    dllRasterPos4i(x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos4i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos4iv(const int32_t *values)
{
    uint32_t error;
    dllRasterPos4iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos4iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos4s(
    int16_t x, int16_t y, int16_t z, int16_t w)
{
    uint32_t error;
    dllRasterPos4s(x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos4s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRasterPos4sv(const int16_t *values)
{
    uint32_t error;
    dllRasterPos4sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRasterPos4sv: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d53e0..0x004d5890. Checked framebuffer read,
 * rectangle, render-mode, transform, scissor, selection-buffer, shading, and
 * stencil dispatch. RenderMode preserves the signed driver result across the
 * separate glGetError call exactly as the original saves it in ESI. */
void RENDERER_GL_API_CALL GL_CheckedReadBuffer(uint32_t mode)
{
    uint32_t error;
    dllReadBuffer(mode);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glReadBuffer: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedReadPixels(
    int32_t x, int32_t y, int32_t width, int32_t height,
    uint32_t format, uint32_t type, void *pixels)
{
    uint32_t error;
    dllReadPixels(x, y, width, height, format, type, pixels);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glReadPixels: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRectd(
    double x1, double y1, double x2, double y2)
{
    uint32_t error;
    dllRectd(x1, y1, x2, y2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRectd: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRectdv(
    const double *vertex1, const double *vertex2)
{
    uint32_t error;
    dllRectdv(vertex1, vertex2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRectdv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRectf(
    float x1, float y1, float x2, float y2)
{
    uint32_t error;
    dllRectf(x1, y1, x2, y2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRectf: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRectfv(
    const float *vertex1, const float *vertex2)
{
    uint32_t error;
    dllRectfv(vertex1, vertex2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRectfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRecti(
    int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    uint32_t error;
    dllRecti(x1, y1, x2, y2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRecti: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRectiv(
    const int32_t *vertex1, const int32_t *vertex2)
{
    uint32_t error;
    dllRectiv(vertex1, vertex2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRectiv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRects(
    int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    uint32_t error;
    dllRects(x1, y1, x2, y2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRects: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRectsv(
    const int16_t *vertex1, const int16_t *vertex2)
{
    uint32_t error;
    dllRectsv(vertex1, vertex2);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRectsv: glGetError() = 0x%04x\n", error);
}

int32_t RENDERER_GL_API_CALL GL_CheckedRenderMode(uint32_t mode)
{
    int32_t result;
    uint32_t error;

    result = dllRenderMode(mode);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRenderMode: glGetError() = 0x%04x\n", error);
    return result;
}

void RENDERER_GL_API_CALL GL_CheckedRotated(
    double angle, double x, double y, double z)
{
    uint32_t error;
    dllRotated(angle, x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRotated: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedRotatef(
    float angle, float x, float y, float z)
{
    uint32_t error;
    dllRotatef(angle, x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glRotatef: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedScaled(double x, double y, double z)
{
    uint32_t error;
    dllScaled(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glScaled: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedScalef(float x, float y, float z)
{
    uint32_t error;
    dllScalef(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glScalef: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedScissor(
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    uint32_t error;
    dllScissor(x, y, width, height);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glScissor: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedSelectBuffer(
    int32_t size, uint32_t *buffer)
{
    uint32_t error;
    dllSelectBuffer(size, buffer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glSelectBuffer: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedShadeModel(uint32_t mode)
{
    uint32_t error;
    dllShadeModel(mode);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glShadeModel: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedStencilFunc(
    uint32_t function, int32_t reference, uint32_t mask)
{
    uint32_t error;
    dllStencilFunc(function, reference, mask);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glStencilFunc: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedStencilMask(uint32_t mask)
{
    uint32_t error;
    dllStencilMask(mask);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glStencilMask: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedStencilOp(
    uint32_t stencilFail, uint32_t depthFail, uint32_t depthPass)
{
    uint32_t error;
    dllStencilOp(stencilFail, depthFail, depthPass);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glStencilOp: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d5890..0x004d5ba0. Complete checked texture-
 * coordinate families for dimensions 1 and 2. Scalar double calls retain the
 * x87-proven width; GLshort scalar calls retain their OpenGL source type. */
void RENDERER_GL_API_CALL GL_CheckedTexCoord1d(double s)
{
    uint32_t error;
    dllTexCoord1d(s);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord1d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord1dv(const double *values)
{
    uint32_t error;
    dllTexCoord1dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord1dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord1f(float s)
{
    uint32_t error;
    dllTexCoord1f(s);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord1f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord1fv(const float *values)
{
    uint32_t error;
    dllTexCoord1fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord1fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord1i(int32_t s)
{
    uint32_t error;
    dllTexCoord1i(s);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord1i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord1iv(const int32_t *values)
{
    uint32_t error;
    dllTexCoord1iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord1iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord1s(int16_t s)
{
    uint32_t error;
    dllTexCoord1s(s);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord1s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord1sv(const int16_t *values)
{
    uint32_t error;
    dllTexCoord1sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord1sv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord2d(double s, double t)
{
    uint32_t error;
    dllTexCoord2d(s, t);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord2d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord2dv(const double *values)
{
    uint32_t error;
    dllTexCoord2dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord2dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord2f(float s, float t)
{
    uint32_t error;
    dllTexCoord2f(s, t);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord2f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord2fv(const float *values)
{
    uint32_t error;
    dllTexCoord2fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord2fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord2i(int32_t s, int32_t t)
{
    uint32_t error;
    dllTexCoord2i(s, t);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord2i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord2iv(const int32_t *values)
{
    uint32_t error;
    dllTexCoord2iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord2iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord2s(int16_t s, int16_t t)
{
    uint32_t error;
    dllTexCoord2s(s, t);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord2s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord2sv(const int16_t *values)
{
    uint32_t error;
    dllTexCoord2sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord2sv: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d5ba0..0x004d5f00. Complete checked texture-
 * coordinate families for dimensions 3 and 4. Scalar double calls retain the
 * x87-proven width; GLshort scalar calls retain their OpenGL source type. */
void RENDERER_GL_API_CALL GL_CheckedTexCoord3d(
    double s, double t, double r)
{
    uint32_t error;
    dllTexCoord3d(s, t, r);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord3d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord3dv(const double *values)
{
    uint32_t error;
    dllTexCoord3dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord3dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord3f(float s, float t, float r)
{
    uint32_t error;
    dllTexCoord3f(s, t, r);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord3f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord3fv(const float *values)
{
    uint32_t error;
    dllTexCoord3fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord3fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord3i(
    int32_t s, int32_t t, int32_t r)
{
    uint32_t error;
    dllTexCoord3i(s, t, r);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord3i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord3iv(const int32_t *values)
{
    uint32_t error;
    dllTexCoord3iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord3iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord3s(
    int16_t s, int16_t t, int16_t r)
{
    uint32_t error;
    dllTexCoord3s(s, t, r);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord3s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord3sv(const int16_t *values)
{
    uint32_t error;
    dllTexCoord3sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord3sv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord4d(
    double s, double t, double r, double q)
{
    uint32_t error;
    dllTexCoord4d(s, t, r, q);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord4d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord4dv(const double *values)
{
    uint32_t error;
    dllTexCoord4dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord4dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord4f(
    float s, float t, float r, float q)
{
    uint32_t error;
    dllTexCoord4f(s, t, r, q);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord4f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord4fv(const float *values)
{
    uint32_t error;
    dllTexCoord4fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord4fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord4i(
    int32_t s, int32_t t, int32_t r, int32_t q)
{
    uint32_t error;
    dllTexCoord4i(s, t, r, q);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord4i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord4iv(const int32_t *values)
{
    uint32_t error;
    dllTexCoord4iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord4iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord4s(
    int16_t s, int16_t t, int16_t r, int16_t q)
{
    uint32_t error;
    dllTexCoord4s(s, t, r, q);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord4s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexCoord4sv(const int16_t *values)
{
    uint32_t error;
    dllTexCoord4sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoord4sv: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d5f00..0x004d6130. Checked texture-coordinate
 * array, texture-environment, and texture-coordinate-generation entry points. */
void RENDERER_GL_API_CALL GL_CheckedTexCoordPointer(
    int32_t size, uint32_t type, int32_t stride, const void *pointer)
{
    uint32_t error;
    dllTexCoordPointer(size, type, stride, pointer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexCoordPointer: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexEnvf(
    uint32_t target, uint32_t parameter, float value)
{
    uint32_t error;
    dllTexEnvf(target, parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexEnvf: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexEnvfv(
    uint32_t target, uint32_t parameter, const float *values)
{
    uint32_t error;
    dllTexEnvfv(target, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexEnvfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexEnvi(
    uint32_t target, uint32_t parameter, int32_t value)
{
    uint32_t error;
    dllTexEnvi(target, parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexEnvi: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexEnviv(
    uint32_t target, uint32_t parameter, const int32_t *values)
{
    uint32_t error;
    dllTexEnviv(target, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexEnviv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexGend(
    uint32_t coordinate, uint32_t parameter, double value)
{
    uint32_t error;
    dllTexGend(coordinate, parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexGend: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexGendv(
    uint32_t coordinate, uint32_t parameter, const double *values)
{
    uint32_t error;
    dllTexGendv(coordinate, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexGendv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexGenf(
    uint32_t coordinate, uint32_t parameter, float value)
{
    uint32_t error;
    dllTexGenf(coordinate, parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexGenf: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexGenfv(
    uint32_t coordinate, uint32_t parameter, const float *values)
{
    uint32_t error;
    dllTexGenfv(coordinate, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexGenfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexGeni(
    uint32_t coordinate, uint32_t parameter, int32_t value)
{
    uint32_t error;
    dllTexGeni(coordinate, parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexGeni: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexGeniv(
    uint32_t coordinate, uint32_t parameter, const int32_t *values)
{
    uint32_t error;
    dllTexGeniv(coordinate, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexGeniv: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d6130..0x004d6330. Checked texture image upload,
 * texture-parameter, and texture sub-image upload entry points. */
void RENDERER_GL_API_CALL GL_CheckedTexImage1D(
    uint32_t target, int32_t level, int32_t internalFormat, int32_t width,
    int32_t border, uint32_t format, uint32_t type, const void *pixels)
{
    uint32_t error;
    dllTexImage1D(
        target, level, internalFormat, width, border, format, type, pixels);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexImage1D: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexImage2D(
    uint32_t target, int32_t level, int32_t internalFormat, int32_t width,
    int32_t height, int32_t border, uint32_t format, uint32_t type,
    const void *pixels)
{
    uint32_t error;
    dllTexImage2D(
        target, level, internalFormat, width, height, border, format, type,
        pixels);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexImage2D: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexParameterf(
    uint32_t target, uint32_t parameter, float value)
{
    uint32_t error;
    dllTexParameterf(target, parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexParameterf: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexParameterfv(
    uint32_t target, uint32_t parameter, const float *values)
{
    uint32_t error;
    dllTexParameterfv(target, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexParameterfv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexParameteri(
    uint32_t target, uint32_t parameter, int32_t value)
{
    uint32_t error;
    dllTexParameteri(target, parameter, value);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexParameteri: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexParameteriv(
    uint32_t target, uint32_t parameter, const int32_t *values)
{
    uint32_t error;
    dllTexParameteriv(target, parameter, values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexParameteriv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexSubImage1D(
    uint32_t target, int32_t level, int32_t xOffset, int32_t width,
    uint32_t format, uint32_t type, const void *pixels)
{
    uint32_t error;
    dllTexSubImage1D(
        target, level, xOffset, width, format, type, pixels);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexSubImage1D: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTexSubImage2D(
    uint32_t target, int32_t level, int32_t xOffset, int32_t yOffset,
    int32_t width, int32_t height, uint32_t format, uint32_t type,
    const void *pixels)
{
    uint32_t error;
    dllTexSubImage2D(
        target, level, xOffset, yOffset, width, height, format, type, pixels);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTexSubImage2D: glGetError() = 0x%04x\n", error);
}

/* Source: CoDUOMP.exe 0x004d6330..0x004d6910. Checked translation, vertex,
 * vertex-array pointer, and viewport entry points. Scalar double calls retain
 * the x87-proven width; GLshort scalar calls retain their OpenGL source type. */
void RENDERER_GL_API_CALL GL_CheckedTranslated(double x, double y, double z)
{
    uint32_t error;
    dllTranslated(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTranslated: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedTranslatef(float x, float y, float z)
{
    uint32_t error;
    dllTranslatef(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glTranslatef: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex2d(double x, double y)
{
    uint32_t error;
    dllVertex2d(x, y);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex2d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex2dv(const double *values)
{
    uint32_t error;
    dllVertex2dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex2dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex2f(float x, float y)
{
    uint32_t error;
    dllVertex2f(x, y);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex2f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex2fv(const float *values)
{
    uint32_t error;
    dllVertex2fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex2fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex2i(int32_t x, int32_t y)
{
    uint32_t error;
    dllVertex2i(x, y);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex2i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex2iv(const int32_t *values)
{
    uint32_t error;
    dllVertex2iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex2iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex2s(int16_t x, int16_t y)
{
    uint32_t error;
    dllVertex2s(x, y);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex2s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex2sv(const int16_t *values)
{
    uint32_t error;
    dllVertex2sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex2sv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex3d(double x, double y, double z)
{
    uint32_t error;
    dllVertex3d(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex3d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex3dv(const double *values)
{
    uint32_t error;
    dllVertex3dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex3dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex3f(float x, float y, float z)
{
    uint32_t error;
    dllVertex3f(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex3f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex3fv(const float *values)
{
    uint32_t error;
    dllVertex3fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex3fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex3i(int32_t x, int32_t y, int32_t z)
{
    uint32_t error;
    dllVertex3i(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex3i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex3iv(const int32_t *values)
{
    uint32_t error;
    dllVertex3iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex3iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex3s(
    int16_t x, int16_t y, int16_t z)
{
    uint32_t error;
    dllVertex3s(x, y, z);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex3s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex3sv(const int16_t *values)
{
    uint32_t error;
    dllVertex3sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex3sv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex4d(
    double x, double y, double z, double w)
{
    uint32_t error;
    dllVertex4d(x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex4d: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex4dv(const double *values)
{
    uint32_t error;
    dllVertex4dv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex4dv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex4f(
    float x, float y, float z, float w)
{
    uint32_t error;
    dllVertex4f(x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex4f: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex4fv(const float *values)
{
    uint32_t error;
    dllVertex4fv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex4fv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex4i(
    int32_t x, int32_t y, int32_t z, int32_t w)
{
    uint32_t error;
    dllVertex4i(x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex4i: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex4iv(const int32_t *values)
{
    uint32_t error;
    dllVertex4iv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex4iv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex4s(
    int16_t x, int16_t y, int16_t z, int16_t w)
{
    uint32_t error;
    dllVertex4s(x, y, z, w);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex4s: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertex4sv(const int16_t *values)
{
    uint32_t error;
    dllVertex4sv(values);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertex4sv: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedVertexPointer(
    int32_t size, uint32_t type, int32_t stride, const void *pointer)
{
    uint32_t error;
    dllVertexPointer(size, type, stride, pointer);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glVertexPointer: glGetError() = 0x%04x\n", error);
}

void RENDERER_GL_API_CALL GL_CheckedViewport(
    int32_t x, int32_t y, int32_t width, int32_t height)
{
    uint32_t error;
    dllViewport(x, y, width, height);
    error = dllGetError();
    if (error != GL_NO_ERROR)
        Com_Printf("^3glViewport: glGetError() = 0x%04x\n", error);
}
