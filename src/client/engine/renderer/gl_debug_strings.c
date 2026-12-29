#ifndef GL_DEBUG_STRINGS_C_DECLS
#define GL_DEBUG_STRINGS_C_DECLS
#include "gl_api.h"

#include "backend.h"
#include "gl_state.h"
#include "renderer_vbo.h"

#include <stdio.h>
#include <string.h>
#endif /* GL_DEBUG_STRINGS_C_DECLS */

#if !defined(GL_DEBUG_STRINGS_C_PIECE) || GL_DEBUG_STRINGS_C_PIECE == 1
/* Source: CoDUOMP.exe 0x004c9140..0x004c9159.
 * Provisional name by exact role. The Windows LTCG body receives its byte
 * argument in AL and has no retained direct callers, while the same selection
 * is inlined into the debug qglIsEnabled wrapper at 0x004ca2a0. */
const char *GL_BooleanToString(uint8_t value)
{
    if (value == 0)
        return "GL_FALSE";
    if (value == 1)
        return "GL_TRUE";
    return "OUT OF RANGE FOR BOOLEAN";
}

/* Source: CoDUOMP.exe 0x004c9160..0x004c91a7.
 * Evidence: its switch
 * table at 0x004c91a8..0x004c91c8. Provisional name by exact role. */
const char *GL_DepthFuncToString(uint32_t depthFunc)
{
    switch (depthFunc) {
    case GL_ALWAYS:
        return "GL_ALWAYS";
    case GL_NEVER:
        return "GL_NEVER";
    case GL_LEQUAL:
        return "GL_LEQUAL";
    case GL_LESS:
        return "GL_LESS";
    case GL_EQUAL:
        return "GL_EQUAL";
    case GL_GREATER:
        return "GL_GREATER";
    case GL_GEQUAL:
        return "GL_GEQUAL";
    case GL_NOTEQUAL:
        return "GL_NOTEQUAL";
    default:
        return "!!! UNKNOWN !!!";
    }
}

/* Source: CoDUOMP.exe 0x004c91d0..0x004c940e.
 * and direct
 * callers in the debug glBegin/glDrawArrays/glDrawElements wrappers.
 * Name: Quake 3 win_qgl.c PrimToString (its `static char prim[1024]` result buffer). The shared result buffer
 * and hexadecimal fallback are both observable original behavior. */
const char *PrimToString(uint32_t primitiveMode)
{
    /* Region 1 0x00f92fc8..0x00f933c7: 1024 bytes as in Quake 3 (was 18). */
    static char prim[1024];

    /* Retail tests the modes in this order (0x004c91d0..0x004c93bf). */
    if (primitiveMode == GL_TRIANGLES) {
        strcpy(prim, "GL_TRIANGLES");
        return prim;
    }
    if (primitiveMode == GL_TRIANGLE_STRIP) {
        strcpy(prim, "GL_TRIANGLE_STRIP");
        return prim;
    }
    if (primitiveMode == GL_TRIANGLE_FAN) {
        strcpy(prim, "GL_TRIANGLE_FAN");
        return prim;
    }
    if (primitiveMode == GL_QUADS) {
        strcpy(prim, "GL_QUADS");
        return prim;
    }
    if (primitiveMode == GL_QUAD_STRIP) {
        strcpy(prim, "GL_QUAD_STRIP");
        return prim;
    }
    if (primitiveMode == GL_POLYGON) {
        strcpy(prim, "GL_POLYGON");
        return prim;
    }
    if (primitiveMode == GL_POINTS) {
        strcpy(prim, "GL_POINTS");
        return prim;
    }
    if (primitiveMode == GL_LINES) {
        strcpy(prim, "GL_LINES");
        return prim;
    }
    if (primitiveMode == GL_LINE_STRIP) {
        strcpy(prim, "GL_LINE_STRIP");
        return prim;
    }
    if (primitiveMode == GL_LINE_LOOP) {
        strcpy(prim, "GL_LINE_LOOP");
        return prim;
    }
    sprintf(prim, "0x%x", primitiveMode);
    return prim;
}

/* Source: CoDUOMP.exe 0x004c9410..0x004c983c.
 * and its
 * compiler lookup tables at 0x004c983c..0x004c9a34. This helper is called by
 * the debug OpenGL wrappers for capability, array, combiner, buffer, and
 * related GLenum arguments. Provisional name by exact role. */
const char *CapToString(uint32_t value)
{
    /* Region 1 0x027933d0..0x027937cf: 1024 bytes as in Quake 3 (was 11). */
    static char buffer[1024];

    /* Case order: the reverse of retail's literal run (0x005ae708 "GL_TEXTURE_2D" down to 0x005ae13c
     * "GL_READ_WRITE_ARB"); the switch code does not depend on it. */
    switch (value) {
    case GL_TEXTURE_2D: return "GL_TEXTURE_2D";
    case GL_TEXTURE_CUBE_MAP_ARB: return "GL_TEXTURE_CUBE_MAP_ARB";
    case GL_BLEND: return "GL_BLEND";
    case GL_DEPTH_TEST: return "GL_DEPTH_TEST";
    case GL_CULL_FACE: return "GL_CULL_FACE";
    case GL_CLIP_PLANE0: return "GL_CLIP_PLANE0";
    case GL_COLOR_ARRAY: return "GL_COLOR_ARRAY";
    case GL_TEXTURE_COORD_ARRAY: return "GL_TEXTURE_COORD_ARRAY";
    case GL_VERTEX_ARRAY: return "GL_VERTEX_ARRAY";
    case GL_NORMAL_ARRAY: return "GL_NORMAL_ARRAY";
    case GL_ALPHA_TEST: return "GL_ALPHA_TEST";
    case GL_STENCIL_TEST: return "GL_STENCIL_TEST";
    case GL_VERTEX_ARRAY_RANGE_NV: return "GL_VERTEX_ARRAY_RANGE_NV";
    case GL_VERTEX_ARRAY_RANGE_WITHOUT_FLUSH_NV:
        return "GL_VERTEX_ARRAY_RANGE_WITHOUT_FLUSH_NV";
    case GL_LIGHTING: return "GL_LIGHTING";
    case GL_LIGHT0: return "GL_LIGHT0";
    case GL_LIGHT1: return "GL_LIGHT1";
    case GL_LIGHT2: return "GL_LIGHT2";
    case GL_LIGHT3: return "GL_LIGHT3";
    case GL_LIGHT4: return "GL_LIGHT4";
    case GL_LIGHT5: return "GL_LIGHT5";
    case GL_LIGHT6: return "GL_LIGHT6";
    case GL_LIGHT7: return "GL_LIGHT7";
    case GL_POLYGON_OFFSET_FILL: return "GL_POLYGON_OFFSET_FILL";
    case GL_FOG: return "GL_FOG";
    case GL_TEXTURE_ENV: return "GL_TEXTURE_ENV";
    case GL_TEXTURE_ENV_MODE: return "GL_TEXTURE_ENV_MODE";
    case GL_COMBINE_ARB: return "GL_COMBINE_ARB";
    case GL_COMBINE_RGB_ARB: return "GL_COMBINE_RGB_ARB";
    case GL_RGB_SCALE_ARB: return "GL_RGB_SCALE_ARB";
    case GL_SOURCE0_RGB_ARB: return "GL_SOURCE0_RGB_ARB";
    case GL_SOURCE1_RGB_ARB: return "GL_SOURCE1_RGB_ARB";
    case GL_SOURCE2_RGB_ARB: return "GL_SOURCE2_RGB_ARB";
    case GL_OPERAND0_RGB_ARB: return "GL_OPERAND0_RGB_ARB";
    case GL_OPERAND1_RGB_ARB: return "GL_OPERAND1_RGB_ARB";
    case GL_OPERAND2_RGB_ARB: return "GL_OPERAND2_RGB_ARB";
    case GL_COMBINE_ALPHA_ARB: return "GL_COMBINE_ALPHA_ARB";
    case GL_ALPHA_SCALE: return "GL_ALPHA_SCALE";
    case GL_SOURCE0_ALPHA_ARB: return "GL_SOURCE0_ALPHA_ARB";
    case GL_SOURCE1_ALPHA_ARB: return "GL_SOURCE1_ALPHA_ARB";
    case GL_SOURCE2_ALPHA_ARB: return "GL_SOURCE2_ALPHA_ARB";
    case GL_OPERAND0_ALPHA_ARB: return "GL_OPERAND0_ALPHA_ARB";
    case GL_OPERAND1_ALPHA_ARB: return "GL_OPERAND1_ALPHA_ARB";
    case GL_OPERAND2_ALPHA_ARB: return "GL_OPERAND2_ALPHA_ARB";
    case GL_TEXTURE: return "GL_TEXTURE";
    case GL_CONSTANT_EXT: return "GL_CONSTANT_EXT";
    case GL_PRIMARY_COLOR_EXT: return "GL_PRIMARY_COLOR_EXT";
    case GL_PREVIOUS_EXT: return "GL_PREVIOUS_EXT";
    case GL_SRC_COLOR: return "GL_SRC_COLOR";
    case GL_ONE_MINUS_SRC_COLOR: return "GL_ONE_MINUS_SRC_COLOR";
    case GL_SRC_ALPHA: return "GL_SRC_ALPHA";
    case GL_ONE_MINUS_SRC_ALPHA: return "GL_ONE_MINUS_SRC_ALPHA";
    case GL_REPLACE: return "GL_REPLACE";
    case GL_MODULATE: return "GL_MODULATE";
    case GL_ADD: return "GL_ADD";
    case GL_ADD_SIGNED_EXT: return "GL_ADD_SIGNED_EXT";
    case GL_INTERPOLATE_EXT: return "GL_INTERPOLATE_EXT";
    case GL_DOT3_RGB_ARB: return "GL_DOT3_RGB_ARB";
    case GL_DOT3_RGBA_ARB: return "GL_DOT3_RGBA_ARB";
    case GL_FRONT_AND_BACK: return "GL_FRONT_AND_BACK";
    case GL_FRONT: return "GL_FRONT";
    case GL_POINT: return "GL_POINT";
    case GL_LINE: return "GL_LINE";
    case GL_FILL: return "GL_FILL";
    case GL_NORMALIZE: return "GL_NORMALIZE";
    case GL_RESCALE_NORMAL_EXT: return "GL_RESCALE_NORMAL_EXT";
    case GL_VERTEX_PROGRAM_ARB: return "GL_VERTEX_PROGRAM_ARB";
    case GL_FRAGMENT_SHADER_ATI: return "GL_FRAGMENT_SHADER_ATI";
    case GL_ARRAY_BUFFER_ARB: return "GL_ARRAY_BUFFER_ARB";
    case GL_ELEMENT_ARRAY_BUFFER_ARB: return "GL_ELEMENT_ARRAY_BUFFER_ARB";
    case GL_STREAM_DRAW_ARB: return "GL_STREAM_DRAW_ARB";
    case GL_STREAM_READ_ARB: return "GL_STREAM_READ_ARB";
    case GL_STREAM_COPY_ARB: return "GL_STREAM_COPY_ARB";
    case GL_STATIC_DRAW_ARB: return "GL_STATIC_DRAW_ARB";
    case GL_STATIC_READ_ARB: return "GL_STATIC_READ_ARB";
    case GL_STATIC_COPY_ARB: return "GL_STATIC_COPY_ARB";
    case GL_DYNAMIC_DRAW_ARB: return "GL_DYNAMIC_DRAW_ARB";
    case GL_DYNAMIC_READ_ARB: return "GL_DYNAMIC_READ_ARB";
    case GL_DYNAMIC_COPY_ARB: return "GL_DYNAMIC_COPY_ARB";
    case GL_READ_ONLY_ARB: return "GL_READ_ONLY_ARB";
    case GL_WRITE_ONLY_ARB: return "GL_WRITE_ONLY_ARB";
    case GL_READ_WRITE_ARB: return "GL_READ_WRITE_ARB";
    case GL_BACK: return "GL_BACK";
    default:
        sprintf(buffer, "0x%x", value);
        return buffer;
    }
}

/* Source: CoDUOMP.exe 0x004c9a40..0x004c9a87.
 * and its
 * compiler switch table at 0x004c9a88..0x004c9ab4. The debug OpenGL wrappers
 * call this helper for vertex and index element types. Values GL_2_BYTES,
 * GL_3_BYTES, and GL_4_BYTES deliberately take the same unknown path as every
 * value outside the recognized scalar types. Provisional name by exact role. */
const char *GL_TypeToString(uint32_t type)
{
    switch (type) {
    case GL_BYTE: return "GL_BYTE";
    case GL_UNSIGNED_BYTE: return "GL_UNSIGNED_BYTE";
    case GL_SHORT: return "GL_SHORT";
    case GL_UNSIGNED_SHORT: return "GL_UNSIGNED_SHORT";
    case GL_INT: return "GL_INT";
    case GL_UNSIGNED_INT: return "GL_UNSIGNED_INT";
    case GL_FLOAT: return "GL_FLOAT";
    case GL_DOUBLE: return "GL_DOUBLE";
    default: return "!!! UNKNOWN !!!";
    }
}

/* Source: CoDUOMP.exe 0x004c9ac0..0x004c9b3b.
 * The debug
 * OpenGL pointer wrappers call this with either a CPU address or the scalar
 * byte offset convention used while an ARB vertex buffer is bound. Converting
 * to uintptr_t is therefore confined to this genuine pointer-or-offset API
 * boundary. Provisional name by exact role. */
const char *GL_MemoryPointerToString(const void *pointerOrOffset)
{
    const uint8_t *pointer = pointerOrOffset;

    if (pointer >= (const uint8_t *)&tess && pointer < (const uint8_t *)(&tess + 1))
        return "TESS";

    if (glConfig.vertexBufferObjectAvailable) {
        /* A buffer-object offset arrives in the pointer argument. */
        if ((uint32_t)pointerOrOffset < 1024 * 1024)
            return va("VBO_OFFSET(%i)", pointerOrOffset);
        /* "MEM" is used before "AGP_MEM"/"VID_MEM": retail's run is VID_MEM, AGP_MEM, MEM, VBO_OFFSET(%i), TESS
         * (0x005ae0a4..0x005ae0c8). */
        return "MEM";
    }
    if (glConfig.vertexArrayRangeMode) {
        if (pointer >= tr.staticVertexMemorySecondary.base.address && pointer < tr.staticVertexMemorySecondary.base.address + tr.staticVertexMemorySecondary.limit)
            return "AGP_MEM";
        if (pointer >= tr.staticVertexMemoryPrimary.base.address && pointer < tr.staticVertexMemoryPrimary.base.address + tr.staticVertexMemoryPrimary.limit)
            return "VID_MEM";
    }

    return "MEM";
}
#endif

#if !defined(GL_DEBUG_STRINGS_C_PIECE) || GL_DEBUG_STRINGS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004c9e10..0x004c9f16.
 * The helper
 * copies a known blend-factor name into caller storage and formats every
 * other GLenum as lowercase hexadecimal. Provisional name by exact role. */
void GL_BlendFactorToString(char *buffer, uint32_t factor)
{
    /* Quake III NameToSrcBlendMode order; retail's run after "glBlendFunc( %s, %s )\n" is its reverse
     * (GL_DST_ALPHA .. GL_ONE at 0x005adf10..0x005adf50). */
    switch (factor) {
    case GL_ONE:
        strcpy(buffer, "GL_ONE");
        break;
    case GL_ZERO:
        strcpy(buffer, "GL_ZERO");
        break;
    case GL_DST_COLOR:
        strcpy(buffer, "GL_DST_COLOR");
        break;
    case GL_ONE_MINUS_DST_COLOR:
        strcpy(buffer, "GL_ONE_MINUS_DST_COLOR");
        break;
    case GL_SRC_ALPHA:
        strcpy(buffer, "GL_SRC_ALPHA");
        break;
    case GL_ONE_MINUS_SRC_ALPHA:
        strcpy(buffer, "GL_ONE_MINUS_SRC_ALPHA");
        break;
    case GL_DST_ALPHA:
        strcpy(buffer, "GL_DST_ALPHA");
        break;
    default:
        sprintf(buffer, "0x%x", factor);
        break;
    }
}
#endif
