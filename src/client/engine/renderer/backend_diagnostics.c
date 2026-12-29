#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"
#include "renderer_cvars.h"

#include <stdint.h>

enum {
    RB_DIAGNOSTIC_LINE_BATCH_VERTICES = 256
};

#define RB_DIAGNOSTIC_DEPTH_NEAR 0.0
#define RB_DIAGNOSTIC_DEPTH_FAR 1.0
#define RB_DIAGNOSTIC_TRIS_DEPTH_FAR \
    0.10000000149011612 /* original double 0x3fb99999a0000000 */
#define RB_DIAGNOSTIC_NORMAL_DEPTH_FAR \
    0.9990000128746033 /* original double 0x3feff7cee0000000 */

/* Source: CoDUOMP.exe 0x004eb2b0..0x004eb36d.
 * Name and source-level argument: exact same-module Mac symbol DrawTris.
 * The function temporarily installs the dedicated show-tris shader state;
 * the Windows body intentionally contains only the state/depth operations
 * below and then restores the caller's tessellation fields. */
void DrawTris(shaderCommands_t *input)
{
    int32_t savedStageCount;
    shader_t *savedShader;
    shaderStage_t **savedStages;

    /* Retail 0x004eb2bc reads only the entity through the argument and
     * compares it with backEnd.entity2D (0x0489a5c4) and backEnd.debugEntity
     * (0x0489a87c); the shader swap below writes the global tess
     * (0x04844d70, 0x04884d9c, 0x04884da4). */
    if (r_showtris->integer <= 2 &&
        (input->entity == &backEnd.entity2D ||
         input->entity == &backEnd.debugEntity)) {
        return;
    }

    savedShader = tess.shader;
    savedStages = tess.activeStages;
    savedStageCount = tess.activeStageCount;

    tess.shader = tr.showTrisShader;
    tess.activeStages = tr.showTrisShader->stages;
    tess.activeStageCount = tr.showTrisShader->numUnfoggedPasses;

    if ((r_showtris->integer & 1) != 0) {
        qglDepthRange(RB_DIAGNOSTIC_DEPTH_NEAR,
                      RB_DIAGNOSTIC_TRIS_DEPTH_FAR);
    }
    /* Retail 0x004eb334 pushes 0 and calls tr.stageIteratorFunc
     * (0x04898b74, cdecl: its argument slot is reused by the following
     * sub esp,0xc). */
    tr.stageIteratorFunc(qfalse);
    qglDepthRange(RB_DIAGNOSTIC_DEPTH_NEAR, RB_DIAGNOSTIC_DEPTH_FAR);

    tess.activeStages = savedStages;
    tess.shader = savedShader;
    tess.activeStageCount = savedStageCount;
}

/* Source: CoDUOMP.exe 0x004eb370..0x004eb68c.
 * Name and source-level argument: exact same-module Mac symbol DrawNormals.
 * Both binaries prove the tangent/bitangent/normal colors, two-unit line
 * length, and the 256-vertex flush cadence. */
void DrawNormals(shaderCommands_t *tessellation)
{
    int32_t vertexIndex;
    const float *xyz;
    vec3_t endpoint;

    if (tessellation->requiresVertexBasis == qfalse)
        return;

    RB_BeginImmediateMode();
    qglDepthRange(RB_DIAGNOSTIC_DEPTH_NEAR,
                  RB_DIAGNOSTIC_NORMAL_DEPTH_FAR);
    GL_Bind(tr.whiteImage);
    RB_glColor3f(1.0f, 1.0f, 1.0f);

    /* Retail 0x004eb3d2 tests the bitangent flag (+0x2c) first. */
    if (tessellation->stageBitangentsValid == qfalse ||
        tessellation->stageTangentsValid == qfalse) {
        RB_CalcTangentSpace();
    }

    if (r_shownormals->integer == 1) {
        qglDepthRange(RB_DIAGNOSTIC_DEPTH_NEAR,
                      RB_DIAGNOSTIC_DEPTH_NEAR);
    }

    GL_State(GLS_DEPTHMASK_TRUE | GLS_POLYMODE_LINE);
    RB_glBegin(GL_LINES);

    /* Retail 0x004eb43b walks the global tess.xyz with the global
     * vertexComponentCount stride (0x004eb5cb). */
    xyz = tess.xyz;
    for (vertexIndex = 0; vertexIndex < tessellation->vertexCount;
         ++vertexIndex) {
        if (tessellation->stageTangentsValid != qfalse &&
            tessellation->stageBitangentsValid != qfalse) {
            RB_glColor3f(1.0f, 0.5f, 0.5f);
            RB_glVertex3fv(xyz);
            endpoint[0] = (tessellation->stageTangents[vertexIndex][0] + tessellation->stageTangents[vertexIndex][0]) + xyz[0];
            endpoint[1] = (tessellation->stageTangents[vertexIndex][1] + tessellation->stageTangents[vertexIndex][1]) + xyz[1];
            endpoint[2] = (tessellation->stageTangents[vertexIndex][2] + tessellation->stageTangents[vertexIndex][2]) + xyz[2];
            RB_glVertex3fv(endpoint);

            RB_glColor3f(0.5f, 1.0f, 0.5f);
            RB_glVertex3fv(xyz);
            endpoint[0] = (tessellation->stageBitangents[vertexIndex][0] + tessellation->stageBitangents[vertexIndex][0]) + xyz[0];
            endpoint[1] = (tessellation->stageBitangents[vertexIndex][1] + tessellation->stageBitangents[vertexIndex][1]) + xyz[1];
            endpoint[2] = (tessellation->stageBitangents[vertexIndex][2] + tessellation->stageBitangents[vertexIndex][2]) + xyz[2];
            RB_glVertex3fv(endpoint);

            RB_glColor3f(0.5f, 0.5f, 1.0f);
        }

        RB_glVertex3fv(xyz);
        endpoint[0] =
            (tessellation->stageNormals[vertexIndex][0] +
             tessellation->stageNormals[vertexIndex][0]) + xyz[0];
        endpoint[1] =
            (tessellation->stageNormals[vertexIndex][1] +
             tessellation->stageNormals[vertexIndex][1]) + xyz[1];
        endpoint[2] =
            (tessellation->stageNormals[vertexIndex][2] +
             tessellation->stageNormals[vertexIndex][2]) + xyz[2];
        RB_glVertex3fv(endpoint);

        if ((vertexIndex & (RB_DIAGNOSTIC_LINE_BATCH_VERTICES - 1)) ==
            RB_DIAGNOSTIC_LINE_BATCH_VERTICES - 1) {
            RB_glEnd();
            RB_glBegin(GL_LINES);
        }
        xyz += tess.vertexComponentCount;
    }

    RB_glEnd();
    qglDepthRange(RB_DIAGNOSTIC_DEPTH_NEAR, RB_DIAGNOSTIC_DEPTH_FAR);
    RB_EndImmediateMode();
}

/* Source: CoDUOMP.exe 0x004eb690..0x004eb85e.
 * Name and source-level argument: exact same-module Mac symbol
 * DrawColoredNormals. The unusual color lookup is not a transcription fix:
 * both Windows x87 and Mac PPC bodies use the X components of normals i,
 * i+1, and i+2 as RGB, while the line direction uses normal i's XYZ. */
void DrawColoredNormals(shaderCommands_t *tessellation)
{
    int32_t vertexIndex;
    const float *xyz;
    vec3_t endpoint;

    RB_BeginImmediateMode();
    GL_Bind(tr.whiteImage);
    RB_glColor3f(1.0f, 1.0f, 1.0f);
    GL_State(GLS_DEPTHMASK_TRUE | GLS_POLYMODE_LINE);
    RB_glBegin(GL_LINES);

    /* Retail 0x004eb6e0 walks the global tess.xyz with the global
     * vertexComponentCount stride (0x004eb79a) and reads normals i+1 and
     * i+2 unclamped (0x004eb6f1, 0x004eb700). */
    xyz = tess.xyz;
    for (vertexIndex = 0; vertexIndex < tessellation->vertexCount; ++vertexIndex) {
        RB_glColor3f((tessellation->stageNormals[vertexIndex][0] + 1.0f) * 0.5f,
                     (tessellation->stageNormals[vertexIndex + 1][0] + 1.0f) * 0.5f,
                     (tessellation->stageNormals[vertexIndex + 2][0] + 1.0f) * 0.5f);
        RB_glVertex3fv(xyz);
        endpoint[0] = (tessellation->stageNormals[vertexIndex][0] + tessellation->stageNormals[vertexIndex][0]) + xyz[0];
        endpoint[1] = (tessellation->stageNormals[vertexIndex][1] + tessellation->stageNormals[vertexIndex][1]) + xyz[1];
        endpoint[2] = (tessellation->stageNormals[vertexIndex][2] + tessellation->stageNormals[vertexIndex][2]) + xyz[2];
        RB_glVertex3fv(endpoint);
        xyz += tess.vertexComponentCount;
    }

    RB_glEnd();
    qglDepthRange(RB_DIAGNOSTIC_DEPTH_NEAR, RB_DIAGNOSTIC_DEPTH_FAR);
    RB_EndImmediateMode();
}

#undef RB_DIAGNOSTIC_DEPTH_NEAR
#undef RB_DIAGNOSTIC_DEPTH_FAR
#undef RB_DIAGNOSTIC_TRIS_DEPTH_FAR
#undef RB_DIAGNOSTIC_NORMAL_DEPTH_FAR
