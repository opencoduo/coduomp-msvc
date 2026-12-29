#include "reference_static_assert.h"
#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"

#include "../client/debug_lines.h"
#include "../math/vector_math.h"
#include "../system_fatal.h"
#include "qcommon/q_memory.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* The shared id colours these debug paths address (colorGreen 0x0058fbb8,
 * colorWhite 0x0058fc68, ...) are defined with the full colour table in the
 * q_shared unit. */
extern const vec4_t colorGreen;
extern const vec4_t colorWhite;
extern const vec4_t colorRed;
extern const vec4_t colorBlue;
extern const vec4_t colorYellow;
extern const vec4_t colorLtGrey;
extern const vec4_t colorOrange;

#define R_SCALED_DEBUG_VIEW_DOT_BIAS \
    0.99500000476837158203125f /* 0x3f7eb852 */

#define R_PLUME_SWAY_RADIANS_PER_MILLISECOND \
    0.012566370889544487f /* 0x3c4de32e: 2*pi/500 ms */
#define R_PLUME_SWAY_DISTANCE \
    4.0f /* 0x40800000 */
#define R_PLUME_RISE_UNITS_PER_MILLISECOND \
    0.06400000303983688f /* 0x3d83126f: approximately 64 units/s */

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_debug, __LINE__, sizeof(renderer_debug_string_t) == 0x80,
               "renderer debug-string payload size changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_debug, __LINE__, sizeof(client_debug_string_t) ==
                   sizeof(renderer_debug_string_t),
               "client/renderer debug-string layouts diverged");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_debug, __LINE__, sizeof(client_debug_line_t) == sizeof(renderer_debug_line_t),
               "client/renderer debug-line layouts diverged");

/* Source: CoDUOMP.exe 0x004e74a0..0x004e751e.
 * Name and parameter roles: same-module Mac symbol R_AddDebugBox. The edge
 * pairs are the exact 24 dwords at CoDUOMP.exe 0x00590f08..0x00590f67. */
/* The edge pairs at CoDUOMP.exe 0x00590f08 (.rdata). External so the
 * comparator can name the table. */
const int32_t r_debugBoxEdges[12][2] = {
    {0, 1}, {0, 2}, {0, 4}, {1, 3}, {1, 5}, {2, 3},
    {2, 6}, {3, 7}, {4, 5}, {4, 6}, {5, 7}, {6, 7}
};

/* Source: CoDUOMP.exe 0x004e6830..0x004e6aea.
 * Name: exact same-module Mac symbol RB_DrawDebugPolys. Each polygon is first
 * drawn as an alpha-blended filled primitive, then redrawn as an opaque
 * wireframe at depth zero. The optional EXT lock brackets the one shared
 * vertex array exactly as in the Windows renderer. */
void RB_DrawDebugPolys(void)
{
    enum {
        R_DEBUG_POLYGON_FILL_STATE =
            GLS_DEPTHMASK_TRUE |
            GLS_SRCBLEND_SRC_ALPHA |
            GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA,
        R_DEBUG_POLYGON_WIREFRAME_STATE =
            GLS_DEPTHMASK_TRUE | GLS_POLYMODE_LINE
    };
    int32_t polygonIndex;

    if (tr.debugState.polygonCount == 0)
        return;

    RB_SelectStorage(R_STATIC_VERTEX_MEMORY_HUNK);
    GL_Bind(tr.whiteImage);
    GL_ClientState(GLS_CLIENT_VERTEX_ARRAY);
    qglVertexPointer(3, GL_FLOAT, 0,
                     tr.debugState.polygonVertices);

    qglLoadMatrixf(tr.viewParms.world.modelMatrix);
    qglMatrixMode(GL_PROJECTION);
    qglLoadMatrixf(tr.viewParms.projectionMatrix);
    qglMatrixMode(GL_MODELVIEW);

    R_FogOff();
    if (qglLockArraysEXT != NULL) {
        qglLockArraysEXT(0, tr.debugState.polygonVertexCount);
    }
    GL_Cull(CT_TWO_SIDED);

    for (polygonIndex = 0;
         polygonIndex < tr.debugState.polygonCount;
         ++polygonIndex) {
        /* 0x004e69aa..0x004e6a4a reload tr.debugState.polygons after
         * every GL call: no element pointer is kept. */
        GL_State(R_DEBUG_POLYGON_FILL_STATE);
        qglColor4fv(tr.debugState.polygons[polygonIndex].color);
        qglDrawArrays(GL_POLYGON,
                      tr.debugState.polygons[polygonIndex].firstVertex,
                      tr.debugState.polygons[polygonIndex].vertexCount);

        GL_State(R_DEBUG_POLYGON_WIREFRAME_STATE);
        qglDepthRange(0.0, 0.0);
        qglColor3fv(tr.debugState.polygons[polygonIndex].color);
        qglDrawArrays(GL_POLYGON,
                      tr.debugState.polygons[polygonIndex].firstVertex,
                      tr.debugState.polygons[polygonIndex].vertexCount);
        qglDepthRange(0.0, 1.0);
    }

    tr.debugState.polygonCount = 0;
    tr.debugState.polygonVertexCount = 0;
    if (qglUnlockArraysEXT != NULL)
        qglUnlockArraysEXT();
    R_FogOn();
}

/* Source: CoDUOMP.exe 0x004e6af0..0x004e6c6f.
 * Name, argument roles, and source-level (lines, lineCount) order: exact
 * same-module Mac symbol RB_DrawDebugLines. The Windows optimizer inlines the
 * RB_gl* calls; the Mac call graph confirms their original boundaries. */
void RB_DrawDebugLines(const renderer_debug_line_t *lines,
                       int32_t lineCount)
{
    int32_t lineIndex;

    if (lineCount == 0)
        return;

    GL_Bind(tr.whiteImage);
    RB_BeginImmediateMode();
    qglLoadMatrixf(tr.viewParms.world.modelMatrix);
    qglMatrixMode(GL_PROJECTION);
    qglLoadMatrixf(tr.viewParms.projectionMatrix);
    qglMatrixMode(GL_MODELVIEW);

    for (lineIndex = 0; lineIndex < lineCount; ++lineIndex) {
        const renderer_debug_line_t *line = &lines[lineIndex];

        GL_State(line->depthTest
                     ? GLS_DEPTHMASK_TRUE
                     : GLS_DEPTHMASK_TRUE | GLS_DEPTHTEST_DISABLE);
        RB_glBegin(GL_LINES);
        RB_glColor4fv(line->color);
        RB_glVertex3fv(line->start);
        RB_glVertex3fv(line->end);
        RB_glEnd();
    }

    RB_EndImmediateMode();
}

/* Source: CoDUOMP.exe 0x004e6c70..0x004e70d6.
 * Name, source-level (strings, stringCount) order, and calls: exact same-module
 * Mac symbol RB_DrawDebugStrings and its calls to RE_RegisterFont,
 * RB_SelectStorage, RB_BeginSurface, RB_AddQuadStampExt, and RB_EndSurface.
 * Windows machine code remains authoritative for the glyph geometry, color
 * conversion, shader changes, and dedicated backEnd.debugEntity selection. */
void RB_DrawDebugStrings(const renderer_debug_string_t *strings,
                         int32_t stringCount)
{
    enum {
        R_DEBUG_FONT_POINT_SIZE = 16,
        R_DEBUG_FONT_LOAD_MODE = 1,
        R_DEBUG_STRING_VERTEX_COMPONENT_COUNT = 3,
        R_INVALID_SHADER_HANDLE = -1
    };
    const uint8_t shadowColor[4] = {0, 0, 0, UINT8_MAX};
    const renderer_debug_string_t *debugString;
    int32_t currentShaderHandle;
    int32_t stringIndex;

    if (stringCount == 0)
        return;

    if (tr.debugState.font == NULL) {
        tr.debugState.font =
            Z_MallocInternal(sizeof(*tr.debugState.font));
        RE_RegisterFont("fonts/normalFont", R_DEBUG_FONT_POINT_SIZE,
                        tr.debugState.font, R_DEBUG_FONT_LOAD_MODE);
    }

    qglLoadMatrixf(tr.viewParms.world.modelMatrix);
    qglMatrixMode(GL_PROJECTION);
    qglLoadMatrixf(tr.viewParms.projectionMatrix);
    qglMatrixMode(GL_MODELVIEW);
    qglDepthRange(0.0, 0.0);

    currentShaderHandle = R_INVALID_SHADER_HANDLE;
    /* 0x004e6d32..0x004e70a8: each pass takes &strings[stringIndex] (EBX,
     * spilled to the frame) and reads the text by character index, re-reading
     * the byte at the loop test; glyph shaders come from tr.shaders by handle
     * (0x004e6efa), and the half scale is an unnamed product the last up
     * component consumes (0x004e6e00). */
    for (stringIndex = 0; stringIndex < stringCount; ++stringIndex) {
        int32_t charIndex;
        uint8_t color[4];
        vec3_t stringOrigin;
        vec3_t right;
        vec3_t up;
        vec3_t diagonalOffset;
        int32_t colorIndex;

        debugString = &strings[stringIndex];
        /* 0x004e6d45..0x004e6d88: the CRT clamp macros, with the inner
         * __min expanded twice. */
        for (colorIndex = 0; colorIndex < 4; ++colorIndex) {
            color[colorIndex] = (uint8_t)(int32_t)(
                __max(0.0f, __min(1.0f, debugString->color[colorIndex])) *
                255.0f);
        }

        stringOrigin[0] = debugString->origin[0];
        stringOrigin[1] = debugString->origin[1];
        stringOrigin[2] = debugString->origin[2];

        right[0] = backEnd.refdef.viewaxis[1][0] * (debugString->scale * 0.5f);
        right[1] = backEnd.refdef.viewaxis[1][1] * (debugString->scale * 0.5f);
        right[2] = backEnd.refdef.viewaxis[1][2] * (debugString->scale * 0.5f);
        up[0] = backEnd.refdef.viewaxis[2][0] * (debugString->scale * 0.5f);
        up[1] = backEnd.refdef.viewaxis[2][1] * (debugString->scale * 0.5f);
        up[2] = backEnd.refdef.viewaxis[2][2] * (debugString->scale * 0.5f);

        /* 0x004e6e0a..0x004e6e44: all three sums are formed before the
         * scale. */
        diagonalOffset[0] = up[0] + right[0];
        diagonalOffset[1] = up[1] + right[1];
        diagonalOffset[2] = up[2] + right[2];
        diagonalOffset[0] *= -2.0f;
        diagonalOffset[1] *= -2.0f;
        diagonalOffset[2] *= -2.0f;

        for (charIndex = 0; debugString->text[charIndex] != '\0'; ++charIndex) {
            glyphInfo_t *glyph =
                &tr.debugState.font->glyphs[(unsigned char)debugString->text[charIndex]];
            vec3_t widthOffset;
            vec3_t heightOffset;
            vec3_t glyphOrigin;
            float advance;

            if (currentShaderHandle != glyph->glyph) {
                currentShaderHandle = glyph->glyph;
                backEnd.currentEntity = &backEnd.debugEntity;
                RB_SelectStorage(tr.defaultStorageMode);
                RB_BeginSurface(
                    tr.shaders[currentShaderHandle],
                    R_DEBUG_STRING_VERTEX_COMPONENT_COUNT);
            }

            widthOffset[0] = (float)glyph->imageWidth * right[0];
            widthOffset[1] = (float)glyph->imageWidth * right[1];
            widthOffset[2] = (float)glyph->imageWidth * right[2];
            heightOffset[0] = (float)glyph->imageHeight * up[0];
            heightOffset[1] = (float)glyph->imageHeight * up[1];
            heightOffset[2] = (float)glyph->imageHeight * up[2];

            glyphOrigin[0] =
                stringOrigin[0] - (float)glyph->imageWidth * right[0];
            glyphOrigin[1] =
                stringOrigin[1] - (float)glyph->imageWidth * right[1];
            glyphOrigin[2] =
                stringOrigin[2] - (float)glyph->imageWidth * right[2];
            glyphOrigin[0] +=
                (glyph->top + glyph->top - (float)glyph->imageHeight) * up[0];
            glyphOrigin[1] +=
                (glyph->top + glyph->top - (float)glyph->imageHeight) * up[1];
            glyphOrigin[2] +=
                (glyph->top + glyph->top - (float)glyph->imageHeight) * up[2];
            glyphOrigin[0] += diagonalOffset[0];
            glyphOrigin[1] += diagonalOffset[1];
            glyphOrigin[2] += diagonalOffset[2];

            RB_AddQuadStampExt(glyphOrigin, widthOffset, heightOffset,
                               shadowColor,
                               glyph->s, glyph->t, glyph->s2, glyph->t2);
            glyphOrigin[0] -= diagonalOffset[0];
            glyphOrigin[1] -= diagonalOffset[1];
            glyphOrigin[2] -= diagonalOffset[2];
            RB_AddQuadStampExt(glyphOrigin, widthOffset, heightOffset, color,
                               glyph->s, glyph->t, glyph->s2, glyph->t2);

            advance = glyph->xSkip * -2.0f;
            stringOrigin[0] += right[0] * advance;
            stringOrigin[1] += right[1] * advance;
            stringOrigin[2] += right[2] * advance;
        }
    }

    RB_EndSurface();
    qglDepthRange(0.0, 1.0);
}

/* Source: CoDUOMP.exe 0x004e70e0..0x004e7211.
 * Name: exact same-module Mac symbol RB_AddPlumeStrings. Active plumes sway
 * four units along the view-right axis, rise at approximately 64 units per
 * second, and fade through the second half of their lifetime. */
void RB_AddPlumeStrings(void)
{
    int32_t plumeIndex = 0;
    int32_t elapsed;
    float sway;
    vec3_t labelOrigin;

    /* 0x004e70e0: the plume clock and view axis come from tr.refdef. */
    while (plumeIndex < tr.debugState.plumeCount) {
        elapsed = tr.refdef.time -
                  tr.debugState.plumes[plumeIndex].startTime;
        if (elapsed < 0 ||
            elapsed > tr.debugState.plumes[plumeIndex].duration) {
            --tr.debugState.plumeCount;
            tr.debugState.plumes[plumeIndex] =
                tr.debugState.plumes[tr.debugState.plumeCount];
            continue;
        }

        tr.debugState.plumes[plumeIndex].color[3] = 1.0f;
        if (elapsed * 2 > tr.debugState.plumes[plumeIndex].duration) {
            tr.debugState.plumes[plumeIndex].color[3] =
                2.0f - elapsed * 2.0f /
                           tr.debugState.plumes[plumeIndex].duration;
        }

        sway = (float)sin(elapsed * R_PLUME_SWAY_RADIANS_PER_MILLISECOND +
                   plumeIndex) *
               R_PLUME_SWAY_DISTANCE;
        labelOrigin[0] = tr.refdef.viewaxis[1][0] * sway +
                         tr.debugState.plumes[plumeIndex].origin[0];
        labelOrigin[1] = tr.refdef.viewaxis[1][1] * sway +
                         tr.debugState.plumes[plumeIndex].origin[1];
        labelOrigin[2] = tr.refdef.viewaxis[1][2] * sway +
                         tr.debugState.plumes[plumeIndex].origin[2] +
                         elapsed * R_PLUME_RISE_UNITS_PER_MILLISECOND;

        R_AddDebugString(labelOrigin,
                         tr.debugState.plumes[plumeIndex].color, 0.5f,
                         va("%i", tr.debugState.plumes[plumeIndex].labelValue));
        ++plumeIndex;
    }
}

/* Source: CoDUOMP.exe 0x004e7220..0x004e7283.
 * Name: exact same-module Mac symbol RB_DrawDebug. Located client records are
 * the same 44-byte line and 128-byte string layouts as the renderer stores. */
void RB_DrawDebug(void)
{
    RB_AddPlumeStrings();
    RB_DrawDebugPolys();
    RB_DrawDebugLines(tr.debugState.lines,
                      tr.debugState.lineCount);
    RB_DrawDebugLines(
        (const renderer_debug_line_t *)tr.debugState.locatedLines,
        tr.debugState.locatedLineCount);
    tr.debugState.lineCount = 0;
    RB_DrawDebugStrings(tr.debugState.strings,
                        tr.debugState.stringCount);
    RB_DrawDebugStrings(
        (const renderer_debug_string_t *)tr.debugState.locatedStrings,
        tr.debugState.locatedStringCount);
    tr.debugState.stringCount = 0;
}

/* Source: CoDUOMP.exe 0x004e7290..0x004e73e3.
 * Name and parameter roles: same-module Mac symbol R_AddDebugPolygon. The
 * Windows body maintains a 512-record table over a separate 4096-vertex
 * vec3 array and allocates both stores together on first use. */
void R_AddDebugPolygon(const vec4_t color, int32_t pointCount,
                       const vec3_t *points)
{
    if (tr.debugState.polygonVertexCount + pointCount >
        tr.debugState.polygonVertexCapacity)
        return;
    if (tr.debugState.polygonCount + 1 >
        tr.debugState.polygonCapacity)
        return;

    if (tr.debugState.polygons == NULL ||
        tr.debugState.polygonVertices == NULL) {
        tr.debugState.polygons = Z_MallocInternal(
            tr.debugState.polygonCapacity *
            sizeof(*tr.debugState.polygons));
        tr.debugState.polygonVertices = Z_MallocInternal(
            tr.debugState.polygonVertexCapacity *
            sizeof(*tr.debugState.polygonVertices));
    }

    tr.debugState.polygons[tr.debugState.polygonCount].firstVertex =
        tr.debugState.polygonVertexCount;
    tr.debugState.polygons[tr.debugState.polygonCount].vertexCount =
        pointCount;
    tr.debugState.polygons[tr.debugState.polygonCount].color[0] = color[0];
    tr.debugState.polygons[tr.debugState.polygonCount].color[1] = color[1];
    tr.debugState.polygons[tr.debugState.polygonCount].color[2] = color[2];
    tr.debugState.polygons[tr.debugState.polygonCount].color[3] = color[3];
    tr.debugState.polygonCount++;

    memcpy(&tr.debugState
                .polygonVertices[tr.debugState.polygonVertexCount],
           points, pointCount * sizeof(*points));
    tr.debugState.polygonVertexCount += pointCount;
}

/* Source: CoDUOMP.exe 0x004e73f0..0x004e7494.
 * Name and parameter roles: same-module Mac symbol R_AddDebugLine. */
void R_AddDebugLine(const vec3_t start, const vec3_t end,
                    const vec4_t color)
{
    renderer_debug_line_t *line;

    if (tr.debugState.lineCount + 1 > tr.debugState.lineCapacity)
        return;

    if (tr.debugState.lines == NULL) {
        tr.debugState.lines = Z_MallocInternal(
            tr.debugState.lineCapacity *
            sizeof(*tr.debugState.lines));
    }

    line = &tr.debugState.lines[tr.debugState.lineCount];
    line->start[0] = start[0];
    line->start[1] = start[1];
    line->start[2] = start[2];
    line->end[0] = end[0];
    line->end[1] = end[1];
    line->end[2] = end[2];
    line->color[0] = color[0];
    line->color[1] = color[1];
    line->color[2] = color[2];
    line->color[3] = color[3];
    line->depthTest = qfalse;
    ++tr.debugState.lineCount;
}

void R_AddDebugBox(const vec3_t mins, const vec3_t maxs,
                   const vec4_t color)
{
    vec3_t corners[8];
    int32_t i;
    int32_t j;

    /* 0x004e74b1: the corner loop stays rolled with the axis loop expanded
     * into `test al,1/2/4` selects of float loads. */
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 3; j++)
            corners[i][j] = (i & (1 << j)) ? maxs[j] : mins[j];
    }

    /* 0x004e750f..0x004e7515: byte-offset walk with an unsigned bound. */
    for (i = 0; i < sizeof(r_debugBoxEdges) / sizeof(r_debugBoxEdges[0]); i++)
        R_AddDebugLine(corners[r_debugBoxEdges[i][0]], corners[r_debugBoxEdges[i][1]], color);
}

/* Source: CoDUOMP.exe 0x004e7520..0x004e75cd.
 * Name and argument roles: same-module Mac symbol R_AddDebugString and the
 * corresponding Mac call from R_ShowLightVisCachePoints. The Windows LTCG
 * body receives origin in EBX and color in EDI, then copies the final scale
 * and text arguments into one fixed 128-byte debug record. */
void R_AddDebugString(const vec3_t origin, const vec4_t color,
                      float scale, const char *text)
{
    renderer_debug_string_t *debugString;

    if (tr.debugState.stringCount + 1 >
        tr.debugState.stringCapacity)
        return;

    if (tr.debugState.strings == NULL) {
        tr.debugState.strings = Z_MallocInternal(
            tr.debugState.stringCapacity *
            sizeof(*tr.debugState.strings));
    }

    debugString = &tr.debugState.strings[tr.debugState.stringCount];
    debugString->origin[0] = origin[0];
    debugString->origin[1] = origin[1];
    debugString->origin[2] = origin[2];
    debugString->color[0] = color[0];
    debugString->color[1] = color[1];
    debugString->color[2] = color[2];
    debugString->color[3] = color[3];
    debugString->scale = scale;
    strncpy(debugString->text, text, sizeof(debugString->text) - 1);
    debugString->text[sizeof(debugString->text) - 1] = 0;
    ++tr.debugState.stringCount;
}

/* Source: CoDUOMP.exe 0x004e75d0..0x004e7666.
 * Name and three-argument interface: same-module Mac symbol
 * R_AddScaledDebugString. The scale grows only for points nearly collinear
 * with the view axis and is clamped to one exactly as in the x87 path. */
void R_AddScaledDebugString(const vec3_t origin, const vec4_t color,
                            const char *text)
{
    vec3_t viewDirection;
    float distance;
    float scale;

    viewDirection[0] = origin[0] - tr.viewParms.orientation.origin[0];
    viewDirection[1] = origin[1] - tr.viewParms.orientation.origin[1];
    viewDirection[2] = origin[2] - tr.viewParms.orientation.origin[2];
    distance = VectorNormalize(viewDirection);
    /* The x87 body accumulates Z, then Y, then X before subtracting the
     * collinearity bias, then scales by the distance. */
    scale = (tr.viewParms.orientation.axis[0][2] * viewDirection[2] +
             tr.viewParms.orientation.axis[0][1] * viewDirection[1] +
             tr.viewParms.orientation.axis[0][0] * viewDirection[0] -
             R_SCALED_DEBUG_VIEW_DOT_BIAS) *
            distance;
    if (scale < 1.0f)
        scale = 1.0f;

    R_AddDebugString(origin, color, scale, text);
}

/* Source: CoDUOMP.exe 0x004e7670..0x004e76f0.
 * Name: exact same-module Mac symbol R_InitDebug. The REP STOSD proves that
 * all fields below belong to one contiguous 128-byte state object. */
void R_InitDebug(void)
{
    memset(&tr.debugState, 0, sizeof(tr.debugState));
    tr.debugState.polygonVertexCapacity =
        R_DEBUG_POLYGON_VERTEX_CAPACITY;
    tr.debugState.stringCapacity = R_DEBUG_STRING_CAPACITY;
    tr.debugState.plumeCapacity = R_PLUME_CAPACITY;
    tr.debugState.polygonCapacity = R_DEBUG_POLYGON_CAPACITY;
    tr.debugState.lineCapacity = R_DEBUG_LINE_CAPACITY;
    tr.debugState.immediatePrimitiveMode = 0;
    tr.debugState.immediateLineWidth = 0.0f;
    tr.debugState.immediateTexCoord[0] = 0.0f;
    tr.debugState.immediateTexCoord[1] = 0.0f;
    tr.debugState.immediateColor[0] = 1;
    tr.debugState.immediateColor[1] = 1;
    tr.debugState.immediateColor[2] = 1;
    tr.debugState.immediateColor[3] = 1;
    tr.debugState.immediateVertexCapacity =
        RB_IMMEDIATE_VERTEX_CAPACITY;
}

/* Source: CoDUOMP.exe 0x004e7700..0x004e77ac.
 * Name: exact same-module Mac symbol R_ShutdownDebug. The Windows body frees
 * these seven lazily allocated stores in this exact order and nulls only the
 * corresponding pointers. */
void R_ShutdownDebug(void)
{
    if (tr.debugState.polygons != NULL) {
        free(tr.debugState.polygons);
        tr.debugState.polygons = NULL;
    }
    if (tr.debugState.polygonVertices != NULL) {
        free(tr.debugState.polygonVertices);
        tr.debugState.polygonVertices = NULL;
    }
    if (tr.debugState.strings != NULL) {
        free(tr.debugState.strings);
        tr.debugState.strings = NULL;
    }
    if (tr.debugState.lines != NULL) {
        free(tr.debugState.lines);
        tr.debugState.lines = NULL;
    }
    if (tr.debugState.immediateVertices != NULL) {
        free(tr.debugState.immediateVertices);
        tr.debugState.immediateVertices = NULL;
    }
    if (tr.debugState.plumes != NULL) {
        free(tr.debugState.plumes);
        tr.debugState.plumes = NULL;
    }
    if (tr.debugState.font != NULL) {
        free(tr.debugState.font);
        tr.debugState.font = NULL;
    }
}

/* Source: CoDUOMP.exe 0x004e77b0..0x004e77c3. Name and two-argument ABI: same-module Mac symbol
 * RE_LocateDebugStrings and GetRefAPI export slot 50. */
void RE_LocateDebugStrings(const client_debug_string_t *strings,
                           int32_t stringCount)
{
    tr.debugState.locatedStrings = strings;
    tr.debugState.locatedStringCount = stringCount;
}

/* Source: CoDUOMP.exe 0x004e77d0..0x004e77e3. Name and two-argument ABI: same-module Mac symbol
 * RE_LocateDebugLines and GetRefAPI export slot 51. */
void RE_LocateDebugLines(const client_debug_line_t *lines,
                         int32_t lineCount)
{
    tr.debugState.locatedLines = lines;
    tr.debugState.locatedLineCount = lineCount;
}

/* Source: CoDUOMP.exe 0x004e77f0..0x004e790d. Name and argument order: exact same-module Mac symbol RE_AddPlume and
 * GetRefAPI export slot 52. The only producer supplies totalSpawnCount as the
 * integer label. The original 40-byte record initially leaves alpha +0x18
 * zero; RB_AddPlumeStrings owns that lane while the plume is live. */
void RE_AddPlume(const vec3_t origin, int32_t labelValue,
                 const vec3_t color, int32_t duration)
{
    if (tr.debugState.plumes == NULL) {
        tr.debugState.plumes = Z_MallocInternal(
            tr.debugState.plumeCapacity *
            sizeof(*tr.debugState.plumes));
        tr.debugState.plumeCount = 0;
    }

    if (tr.debugState.plumeCount == tr.debugState.plumeCapacity)
        return;

    tr.debugState.plumes[tr.debugState.plumeCount].origin[0] = origin[0];
    tr.debugState.plumes[tr.debugState.plumeCount].origin[1] = origin[1];
    tr.debugState.plumes[tr.debugState.plumeCount].origin[2] = origin[2];
    tr.debugState.plumes[tr.debugState.plumeCount].color[0] = color[0];
    tr.debugState.plumes[tr.debugState.plumeCount].color[1] = color[1];
    tr.debugState.plumes[tr.debugState.plumeCount].color[2] = color[2];
    tr.debugState.plumes[tr.debugState.plumeCount].labelValue = labelValue;
    tr.debugState.plumes[tr.debugState.plumeCount].startTime = tr.refdef.time;
    tr.debugState.plumes[tr.debugState.plumeCount].duration = duration;
    tr.debugState.plumeCount++;
}
