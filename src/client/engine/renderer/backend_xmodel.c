#ifndef BACKEND_XMODEL_C_DECLS
#define BACKEND_XMODEL_C_DECLS
#include "backend.h"

#include "../animation/dobj.h"
#include "gl_api.h"

#include <string.h>

/* RB_SurfaceXModelRigidARB/NV reserve four texture-coordinate pointers
 * (0x005206e8, 0x00520e08 frames). */
#define RB_XMODEL_TEXCOORD_POINTERS 4
#endif /* BACKEND_XMODEL_C_DECLS */

#if !defined(BACKEND_XMODEL_C_PIECE) || BACKEND_XMODEL_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0051f6f0..0x0051f789.
 * The Windows optimizer uses EAX/ECX/EDI/ESI plus one stack argument: the
 * matrix, normal and position pointers (both callers pass the vertex record's
 * own fields, retail 0x00520563 and 0x00521134) and the two outputs.
 * The (position, normal, matrix) parameter order fixes the x87 operand
 * order of each sum; the association below follows the x87 stack exactly;
 * each coordinate stays wide until its final binary32 output store. */
static void RB_TransformRigidVertex(
    const float *position, const float *normal, const DObjSkelMat *matrix,
    vec3_t outPosition, vec3_t outNormal)
{
    outPosition[0] = position[1] * matrix->axis[1][0] + position[0] * matrix->axis[0][0] + position[2] * matrix->axis[2][0] + matrix->origin[0];
    outPosition[1] = position[1] * matrix->axis[1][1] + position[2] * matrix->axis[2][1] + position[0] * matrix->axis[0][1] + matrix->origin[1];
    outPosition[2] = position[1] * matrix->axis[1][2] + position[2] * matrix->axis[2][2] + position[0] * matrix->axis[0][2] + matrix->origin[2];

    outNormal[0] = normal[1] * matrix->axis[1][0] + normal[0] * matrix->axis[0][0] + normal[2] * matrix->axis[2][0];
    outNormal[1] = normal[0] * matrix->axis[0][1] + normal[2] * matrix->axis[2][1] + normal[1] * matrix->axis[1][1];
    outNormal[2] = normal[0] * matrix->axis[0][2] + normal[2] * matrix->axis[2][2] + normal[1] * matrix->axis[1][2];
}

/* Source: CoDUOMP.exe 0x0051f790..0x0051f7f3. Unreferenced weighted-vertex
 * accumulation: adds one bone's weighted transform of a position (ECX) by a
 * DObjSkelMat (EAX) into the output (EDX); RB_SurfaceXModelWeight inlines
 * the same operation for its additive weights. The (float) cast on the
 * second product blocks MSVC's reassociation and gives retail's y,z,x fold
 * (no store at /O2). No direct code/data xrefs and no named Mac counterpart,
 * so its source identity remains unresolved. */
void FUN_0051f790(const float *position, const DObjSkelMat *matrix, vec3_t out, float weight)
{
    out[0] += (position[0] * matrix->axis[0][0] + (float)(position[1] * matrix->axis[1][0]) + position[2] * matrix->axis[2][0] + matrix->origin[0]) * weight;
    out[1] += (position[0] * matrix->axis[0][1] + (float)(position[1] * matrix->axis[1][1]) + position[2] * matrix->axis[2][1] + matrix->origin[1]) * weight;
    out[2] += (position[0] * matrix->axis[0][2] + (float)(position[1] * matrix->axis[1][2]) + position[2] * matrix->axis[2][2] + matrix->origin[2]) * weight;
}
#endif

#if !defined(BACKEND_XMODEL_C_PIECE) || BACKEND_XMODEL_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00520290..0x00520490 (entity surface in EAX). */
void RB_SetModelMatrixForRigidSurface(
    const renderer_entity_surface_t *entitySurface)
{
    const XSurface *surface = entitySurface->surface;
    const DObjSkelMat *basePose = &entitySurface->obj->evaluationStorage->matrices[
        entitySurface->obj->modelPartBaseIndices[entitySurface->modelIndex]];
    /* 0x005202aa MOVSX preserves the signed 16-bit byte offset before
     * adding it to the model's base-pose span. */
    const DObjSkelMat *boneMatrix = (const DObjSkelMat *)(const void *)(
        (const uint8_t *)basePose + (int32_t)surface->boneIndex);
    const float *modelMatrix = backEnd.orientation.modelMatrix;
    float result[16];

    /* Retail 0x005202b7 is fully unrolled; each sum loads the model-matrix
     * term first and adds the terms in this order. */
    result[0] = modelMatrix[0] * boneMatrix->axis[0][0] + modelMatrix[8] * boneMatrix->axis[0][2] + modelMatrix[4] * boneMatrix->axis[0][1];
    result[1] = modelMatrix[1] * boneMatrix->axis[0][0] + modelMatrix[9] * boneMatrix->axis[0][2] + modelMatrix[5] * boneMatrix->axis[0][1];
    result[2] = modelMatrix[2] * boneMatrix->axis[0][0] + modelMatrix[10] * boneMatrix->axis[0][2] + modelMatrix[6] * boneMatrix->axis[0][1];
    result[3] = 0.0f;
    result[4] = modelMatrix[0] * boneMatrix->axis[1][0] + modelMatrix[4] * boneMatrix->axis[1][1] + modelMatrix[8] * boneMatrix->axis[1][2];
    result[5] = modelMatrix[1] * boneMatrix->axis[1][0] + modelMatrix[5] * boneMatrix->axis[1][1] + modelMatrix[9] * boneMatrix->axis[1][2];
    result[6] = modelMatrix[2] * boneMatrix->axis[1][0] + modelMatrix[6] * boneMatrix->axis[1][1] + modelMatrix[10] * boneMatrix->axis[1][2];
    result[7] = 0.0f;
    result[8] = modelMatrix[0] * boneMatrix->axis[2][0] + modelMatrix[4] * boneMatrix->axis[2][1] + modelMatrix[8] * boneMatrix->axis[2][2];
    result[9] = modelMatrix[1] * boneMatrix->axis[2][0] + modelMatrix[5] * boneMatrix->axis[2][1] + modelMatrix[9] * boneMatrix->axis[2][2];
    result[10] = modelMatrix[2] * boneMatrix->axis[2][0] + modelMatrix[6] * boneMatrix->axis[2][1] + modelMatrix[10] * boneMatrix->axis[2][2];
    result[11] = 0.0f;
    result[12] = modelMatrix[0] * boneMatrix->origin[0] + modelMatrix[4] * boneMatrix->origin[1] + modelMatrix[8] * boneMatrix->origin[2] + modelMatrix[12];
    result[13] = modelMatrix[1] * boneMatrix->origin[0] + modelMatrix[5] * boneMatrix->origin[1] + modelMatrix[9] * boneMatrix->origin[2] + modelMatrix[13];
    result[14] = modelMatrix[2] * boneMatrix->origin[0] + modelMatrix[6] * boneMatrix->origin[1] + modelMatrix[10] * boneMatrix->origin[2] + modelMatrix[14];
    result[15] = 1.0f;

    qglLoadMatrixf(result);
}

/* Source: CoDUOMP.exe 0x005204a0..0x00520582.
 * Name: same-module Mac symbol RB_SurfaceXModelRigid. Retail treats a
 * negative vertex count as a nonzero dword countdown and trusts the signed
 * bone-matrix byte offset; loader validation plus the sink guard below remove
 * that malformed input domain. */
void RB_SurfaceXModelRigid(renderer_surface_t *surfaceData)
{
    const renderer_entity_surface_t *entitySurface = (const renderer_entity_surface_t *)surfaceData;
    const DObj *obj;
    const XSurface *surface;
    const XSurfaceRigidVert *v;
    const DObjSkelMat *boneMatrix;
    vec3_t *xyz;
    vec3_t *normal;
    int vertCount;
    int indexCount;
    int firstVertex;
    uint16_t vertexIndex;

    obj = entitySurface->obj;
    surface = entitySurface->surface;
    vertCount = XSurfaceGetNumVerts(surface);
    indexCount = XSurfaceGetNumTris(surface) * 3;
    RB_CheckOverflow(vertCount, indexCount);

    firstVertex = tess.vertexCount;
    tess.vertexCount += vertCount;
    vertexIndex = firstVertex;
    XSurfaceGetTris(surface, (XSurfaceTriangle *)&tess.indexes[tess.indexCount], vertexIndex);
    tess.indexCount += indexCount;

    xyz = (vec3_t *)&tess.xyz[vertexIndex * 3];
    normal = &tess.stageNormals[vertexIndex];
    v = surface->vertexData.rigidVertices;
    Com_Memcpy(tess.texCoords[R_TESS_BASE_TEXCOORD_SET][vertexIndex], XSurfaceGetTexCoordArray(surface), vertCount * sizeof(XSurfaceTexCoord));

    /* XSurfaceGetBoneIndex is a byte offset into the model's base pose */
    boneMatrix = (const DObjSkelMat *)((const uint8_t *)DObjGetMatrixArray(obj, entitySurface->modelIndex) + XSurfaceGetBoneIndex(surface));
    for (; vertCount; vertCount--, v++, xyz++, normal++)
        RB_TransformRigidVertex(v->position, v->normal, boneMatrix, *xyz, *normal);
}

/* Source: CoDUOMP.exe 0x00520590..0x005206df.
 * Name: same-module Mac symbol RB_SurfaceXModelRigidSSE. The vertex loop is
 * hand-written SSE (0x0052064c..0x005206d7): four-lane stores that overlap
 * the next vertex, and a DEC/JNE countdown with no zero-count test, so a
 * zero or negative count walks the streams until the counter wraps. */
void RB_SurfaceXModelRigidSSE(renderer_surface_t *surfaceData)
{
    const renderer_entity_surface_t *entitySurface = (const renderer_entity_surface_t *)surfaceData;
    const DObj *obj;
    const XSurface *surface;
    const XSurfaceRigidVert *v;
    const DObjSkelMat *boneMatrix;
    vec3_t *xyz;
    vec3_t *normal;
    int vertCount;
    int indexCount;
    int firstVertex;
    uint16_t vertexIndex;

    obj = entitySurface->obj;
    surface = entitySurface->surface;
    vertCount = surface->vertexCount;
    indexCount = surface->triangleCount * 3;
    RB_CheckOverflow(vertCount, indexCount);

    firstVertex = tess.vertexCount;
    tess.vertexCount += vertCount;
    XSurfaceGetTris(surface, (XSurfaceTriangle *)&tess.indexes[tess.indexCount], firstVertex);
    tess.indexCount += indexCount;

    vertexIndex = firstVertex;
    xyz = (vec3_t *)&tess.xyz[vertexIndex * 3];
    normal = &tess.stageNormals[vertexIndex];
    v = surface->vertexData.rigidVertices;
    Com_Memcpy(tess.texCoords[R_TESS_BASE_TEXCOORD_SET][vertexIndex], surface->texCoords, vertCount * sizeof(XSurfaceTexCoord));

    /* surface->boneIndex is a byte offset into the model's base pose */
    boneMatrix = (const DObjSkelMat *)((const uint8_t *)&obj->evaluationStorage->matrices[obj->modelPartBaseIndices[entitySurface->modelIndex]] + surface->boneIndex);

    __asm {
        mov     eax, boneMatrix
        movaps  xmm4, [eax]
        movaps  xmm5, [eax+10h]
        movaps  xmm6, [eax+20h]
        movaps  xmm7, [eax+30h]
        mov     esi, xyz
        mov     edi, normal
        mov     ecx, vertCount
        mov     edx, v
vertLoop:
        prefetchnta [edx+80h]
        movss   xmm0, [edx+0Ch]
        movss   xmm1, [edx]
        shufps  xmm0, xmm0, 0
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm4
        mulps   xmm1, xmm4
        movss   xmm2, [edx+10h]
        movss   xmm3, [edx+4]
        shufps  xmm2, xmm2, 0
        shufps  xmm3, xmm3, 0
        mulps   xmm2, xmm5
        mulps   xmm3, xmm5
        addps   xmm0, xmm2
        addps   xmm1, xmm3
        movss   xmm2, [edx+14h]
        movss   xmm3, [edx+8]
        add     edx, 18h
        shufps  xmm2, xmm2, 0
        shufps  xmm3, xmm3, 0
        mulps   xmm2, xmm6
        mulps   xmm3, xmm6
        addps   xmm0, xmm2
        addps   xmm1, xmm3
        movups  [edi], xmm1
        add     edi, 0Ch
        addps   xmm0, xmm7
        movups  [esi], xmm0
        add     esi, 0Ch
        dec     ecx
        jne     vertLoop
    }
}

/* Mac calls RB_SetupStage at both stage sites of the rigid surface functions; retail inlines
 * it (0x004eb260 has no caller). */
/* Source: CoDUOMP.exe 0x005206e0..0x00520971.
 * Name: exact same-module Mac symbol RB_SurfaceXModelRigidARB. Retail
 * reserves four texture-coordinate pointers (0x005206e8) and initializes
 * only the first (0x005207ad); RB_SetupMultitexture reads the others for
 * each enabled unit up to glConfig.maxActiveTextures. */
void RB_SurfaceXModelRigidARB(renderer_surface_t *surfaceData)
{
    renderer_entity_surface_t *entitySurface = (renderer_entity_surface_t *)surfaceData;
    const XSurface *surface;
    const XSurfaceOptimizedDataARB *optimized;
    const void *texCoords[RB_XMODEL_TEXCOORD_POINTERS];
    shaderStage_t *stage;
    int passIndex;

    if (r_logFile->integer)
        GLimp_LogComment(va("--- RB_SurfaceXModelRigidARB( %s ), model: %s ---\n", tess.shader->name, DObjGetModel(entitySurface->obj, entitySurface->modelIndex)->name));

    RB_SetModelMatrixForRigidSurface(entitySurface);
    surface = entitySurface->surface;
    optimized = surface->optimizedDataARB;
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);
    GL_ClientState(GLS_CLIENT_TEXCOORD0_ARRAY | GLS_CLIENT_NORMAL_ARRAY | GLS_CLIENT_VERTEX_ARRAY);
    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, optimized->vertexBuffer);
    qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB, optimized->indexBuffer);
    qglNormalPointer(GL_FLOAT, sizeof(XSurfaceARBVert), (const void *)offsetof(XSurfaceARBVert, rigidVertex.normal));
    qglVertexPointer(3, GL_FLOAT, sizeof(XSurfaceARBVert), (const void *)offsetof(XSurfaceARBVert, rigidVertex.position));
    /* buffer offset of the texture coordinates */
    texCoords[0] = NULL;

    for (passIndex = 0; passIndex < tess.shader->numUnfoggedPasses; passIndex++) {
        stage = tess.activeStages[passIndex];
        RB_SetupStage(stage, texCoords, sizeof(XSurfaceARBVert));
        GL_DrawElements(GL_TRIANGLES, surface->triangleCount * 3, GL_UNSIGNED_SHORT, NULL);
    }

    if (r_showtris->integer) {
        if (r_showtris->integer & 1)
            qglDepthRange(0.0, 0.10000000149011612);
        stage = tr.showTrisShader->stages[0];
        RB_SetupStage(stage, texCoords, sizeof(XSurfaceARBVert));
        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(surface->triangleCount * 3);
        } else {
            qglColor3f(tr.identityLight, 0.0f, tr.identityLight);
        }
        GL_DrawElements(GL_TRIANGLES, surface->triangleCount * 3, GL_UNSIGNED_SHORT, NULL);
        qglDepthRange(0.0, 1.0);
    }

    qglBindBufferARB(GL_ELEMENT_ARRAY_BUFFER_ARB, 0);
    qglBindBufferARB(GL_ARRAY_BUFFER_ARB, 0);
    qglLoadMatrixf(backEnd.orientation.modelMatrix);
    GLimp_LogComment("----------\n");
    backEnd.pc.indexCount += surface->triangleCount * 3;
    backEnd.pc.vertexCount += surface->vertexCount;
}

/* Source: CoDUOMP.exe 0x00520980..0x00520df8.
 * Name: exact same-module Mac symbol RB_SurfaceXModelRigidATI. */
void RB_SurfaceXModelRigidATI(renderer_surface_t *surfaceData)
{
    renderer_entity_surface_t *entitySurface = (renderer_entity_surface_t *)surfaceData;
    const XSurface *surface;
    const XSurfaceOptimizedDataATI *optimized;

    if (r_logFile->integer)
        GLimp_LogComment(va("--- RB_SurfaceXModelRigidATI( %s ), model: %s ---\n", tess.shader->name, DObjGetModel(entitySurface->obj, entitySurface->modelIndex)->name));

    RB_EndMultitexture();
    RB_SetModelMatrixForRigidSurface(entitySurface);
    surface = entitySurface->surface;
    optimized = surface->optimizedDataATI;
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);
    GL_ClientState(GLS_CLIENT_TEXCOORD0_ARRAY | GLS_CLIENT_NORMAL_ARRAY | GLS_CLIENT_VERTEX_ARRAY);

    qglArrayObjectATI(GL_TEXTURE_COORD_ARRAY, 2, GL_FLOAT, sizeof(XSurfaceARBVert), optimized->objectBuffer, optimized->vertexOffset);
    qglArrayObjectATI(GL_NORMAL_ARRAY, 3, GL_FLOAT, sizeof(XSurfaceARBVert), optimized->objectBuffer, optimized->vertexOffset + offsetof(XSurfaceARBVert, rigidVertex.normal));
    qglArrayObjectATI(GL_VERTEX_ARRAY, 3, GL_FLOAT, sizeof(XSurfaceARBVert), optimized->objectBuffer, optimized->vertexOffset + offsetof(XSurfaceARBVert, rigidVertex.position));

    if (glConfig.elementArrayATIAvailable) {
        qglEnableClientState(GL_ELEMENT_ARRAY_ATI);
        {
            int passIndex;

            for (passIndex = 0; passIndex < tess.shader->numUnfoggedPasses; passIndex++) {
                GL_State(tess.shader->stages[passIndex]->stateBits);
                RB_BindAnimatedImage(&tess.shader->stages[passIndex]->bundle[0]);
                qglArrayObjectATI(GL_ELEMENT_ARRAY_ATI, 1, GL_UNSIGNED_SHORT, 0, optimized->objectBuffer, optimized->indexOffset);
                GL_DrawElementArrayATI(GL_TRIANGLES, surface->triangleCount * 3);
            }
        }
        if (r_showtris->integer) {
            if (r_showtris->integer & 1)
                qglDepthRange(0.0, 0.10000000149011612);
            GL_State(tr.showTrisShader->stages[0]->stateBits);
            RB_BindAnimatedImage(&tr.showTrisShader->stages[0]->bundle[0]);
            if (r_showtris->integer >= 5) {
                RB_SetSurfaceCountColor(surface->triangleCount * 3);
            } else {
                qglColor3f(tr.identityLight, 0.0f, tr.identityLight);
            }
            GL_DrawElements(GL_TRIANGLES, surface->triangleCount * 3, GL_UNSIGNED_SHORT, surface->triangles);
            qglDepthRange(0.0, 1.0);
        }
        qglDisableClientState(GL_ELEMENT_ARRAY_ATI);
    } else {
        {
            int passIndex;

            for (passIndex = 0; passIndex < tess.shader->numUnfoggedPasses; passIndex++) {
                GL_State(tess.shader->stages[passIndex]->stateBits);
                RB_BindAnimatedImage(&tess.shader->stages[passIndex]->bundle[0]);
                GL_DrawElements(GL_TRIANGLES, surface->triangleCount * 3, GL_UNSIGNED_SHORT, surface->triangles);
            }
        }
        if (r_showtris->integer) {
            if (r_showtris->integer & 1)
                qglDepthRange(0.0, 0.10000000149011612);
            GL_State(tr.showTrisShader->stages[0]->stateBits);
            RB_BindAnimatedImage(&tr.showTrisShader->stages[0]->bundle[0]);
            if (r_showtris->integer >= 5) {
                RB_SetSurfaceCountColor(surface->triangleCount * 3);
            } else {
                qglColor3f(tr.identityLight, 0.0f, tr.identityLight);
            }
            GL_DrawElements(GL_TRIANGLES, surface->triangleCount * 3, GL_UNSIGNED_SHORT, surface->triangles);
            qglDepthRange(0.0, 1.0);
        }
    }

    qglLoadMatrixf(backEnd.orientation.modelMatrix);
    GLimp_LogComment("----------\n");
    backEnd.pc.indexCount += surface->triangleCount * 3;
    backEnd.pc.vertexCount += surface->vertexCount;
}

/* Source: CoDUOMP.exe 0x00520e00..0x0052106a.
 * Name: exact same-module Mac symbol RB_SurfaceXModelRigidNV. Like the ARB
 * path, only the first of the four texture-coordinate pointers is set
 * (0x00520ebc). */
void RB_SurfaceXModelRigidNV(renderer_surface_t *surfaceData)
{
    renderer_entity_surface_t *entitySurface = (renderer_entity_surface_t *)surfaceData;
    const XSurface *surface;
    const XSurfaceOptimizedDataNV *optimized;
    const void *texCoords[RB_XMODEL_TEXCOORD_POINTERS];
    shaderStage_t *stage;
    int passIndex;

    if (r_logFile->integer)
        GLimp_LogComment(va("--- RB_SurfaceXModelRigidNV( %s ), model: %s ---\n", tess.shader->name, DObjGetModel(entitySurface->obj, entitySurface->modelIndex)->name));

    RB_SetModelMatrixForRigidSurface(entitySurface);
    surface = entitySurface->surface;
    optimized = surface->optimizedDataNV;
    RB_SetIteratorFog();
    GL_Cull(tess.shader->cullType);
    GL_ClientState(GLS_CLIENT_TEXCOORD0_ARRAY | GLS_CLIENT_NORMAL_ARRAY | GLS_CLIENT_VERTEX_ARRAY);
    qglNormalPointer(GL_FLOAT, sizeof(XSurfaceARBVert), optimized->interleavedVertices + offsetof(XSurfaceARBVert, rigidVertex.normal));
    qglVertexPointer(3, GL_FLOAT, sizeof(XSurfaceARBVert), optimized->interleavedVertices + offsetof(XSurfaceARBVert, rigidVertex.position));
    texCoords[0] = optimized->interleavedVertices;

    for (passIndex = 0; passIndex < tess.shader->numUnfoggedPasses; passIndex++) {
        stage = tess.activeStages[passIndex];
        RB_SetupStage(stage, texCoords, sizeof(XSurfaceARBVert));
        GL_DrawElements(GL_TRIANGLES, surface->triangleCount * 3, GL_UNSIGNED_SHORT, surface->triangles);
    }

    if (r_showtris->integer) {
        if (r_showtris->integer & 1)
            qglDepthRange(0.0, 0.10000000149011612);
        stage = tr.showTrisShader->stages[0];
        RB_SetupStage(stage, texCoords, sizeof(XSurfaceARBVert));
        if (r_showtris->integer >= 5) {
            RB_SetSurfaceCountColor(surface->triangleCount * 3);
        } else {
            qglColor3f(tr.identityLight, 0.0f, tr.identityLight);
        }
        GL_DrawElements(GL_TRIANGLES, surface->triangleCount * 3, GL_UNSIGNED_SHORT, surface->triangles);
        qglDepthRange(0.0, 1.0);
    }

    qglLoadMatrixf(backEnd.orientation.modelMatrix);
    GLimp_LogComment("----------\n");
    backEnd.pc.indexCount += surface->triangleCount * 3;
    backEnd.pc.vertexCount += surface->vertexCount;
}

/* Source: CoDUOMP.exe 0x00521070..0x005211f2.
 * Name: same-module Mac symbol RB_SurfaceXModelWeight. Retail tests only a
 * zero vertex count (0x0052110f) and a zero additive count (0x00521140), then
 * counts both loops down to zero, and trusts the stream's matrix offsets. */
void RB_SurfaceXModelWeight(renderer_surface_t *surfaceData)
{
    const renderer_entity_surface_t *entitySurface = (const renderer_entity_surface_t *)surfaceData;
    const DObj *obj;
    const XSurface *surface;
    const XSurfaceBlendVert *v;
    const XSurfaceWeightedPoint *w;
    const DObjSkelMat *basePose;
    const DObjSkelMat *m;
    vec3_t *xyz;
    vec3_t *normal;
    int vertCount;
    int indexCount;
    int firstVertex;
    int weightCount;
    uint16_t vertexIndex;
    float weight;

    obj = entitySurface->obj;
    surface = entitySurface->surface;
    vertCount = XSurfaceGetNumVerts(surface);
    indexCount = XSurfaceGetNumTris(surface) * 3;
    RB_CheckOverflow(vertCount, indexCount);

    /* Mac 0xad9f0 statement and accessor order: xyz and normal cursors before
     * the vertex stream and texcoord copy; with it the firstVertex and
     * weighted-point temporaries share the parameter home (0x005210b1,
     * 0x005210d8) and the frame is one `push ecx` slot. */
    firstVertex = tess.vertexCount;
    tess.vertexCount += vertCount;
    vertexIndex = firstVertex;
    XSurfaceGetTris(surface, (XSurfaceTriangle *)&tess.indexes[tess.indexCount], vertexIndex);
    tess.indexCount += indexCount;

    xyz = (vec3_t *)&tess.xyz[vertexIndex * 3];
    normal = &tess.stageNormals[vertexIndex];
    v = (const XSurfaceBlendVert *)XSurfaceGetVertexInfoArray(surface);
    Com_Memcpy(tess.texCoords[R_TESS_BASE_TEXCOORD_SET][vertexIndex], XSurfaceGetTexCoordArray(surface), vertCount * sizeof(XSurfaceTexCoord));
    m = DObjGetMatrixArray(obj, entitySurface->modelIndex);
    basePose = m;
    w = XSurfaceGetBlendInfoArray(surface);
    for (; vertCount; vertCount--, xyz++, normal++) {
        RB_TransformRigidVertex(v->blend.position, v->normal, (const DObjSkelMat *)((const uint8_t *)basePose + v->blend.boneMatrixOffset), *xyz, *normal);
        weightCount = v->additiveWeightCount;
        if (!weightCount) {
            v = (const XSurfaceBlendVert *)((const uint8_t *)v + sizeof(XSurfaceBlendVertNoWeight));
            continue;
        }

        (*xyz)[0] *= v->primaryWeight;
        (*xyz)[1] *= v->primaryWeight;
        (*xyz)[2] *= v->primaryWeight;
        do {
            m = (const DObjSkelMat *)((const uint8_t *)basePose + w->blend.boneMatrixOffset);
            weight = w->weight;
            (*xyz)[0] += (w->blend.position[0] * m->axis[0][0] + (m->axis[1][0] * w->blend.position[1] + m->axis[2][0] * w->blend.position[2]) + m->origin[0]) * weight;
            (*xyz)[1] += ((m->axis[0][1] * w->blend.position[0] + m->axis[1][1] * w->blend.position[1]) + m->axis[2][1] * w->blend.position[2] + m->origin[1]) * weight;
            (*xyz)[2] += ((m->axis[0][2] * w->blend.position[0] + m->axis[1][2] * w->blend.position[1]) + m->axis[2][2] * w->blend.position[2] + m->origin[2]) * weight;
            /* 0x00521178..0x0052117f: the count is decremented before the
             * cursor advance (Mac `addic.` then `addi`), then tested. */
            weightCount--;
            w++;
        } while (weightCount);
        v++;
    }
}

/* Source: CoDUOMP.exe 0x00521200..0x005213d7.
 * Name: same-module Mac symbol RB_SurfaceXModelWeightSSE. The vertex loop is
 * hand-written SSE (0x005212bc..0x005213cb). Its outer DEC/JNE countdown has
 * no zero-count test, so a zero or negative vertex count walks the streams
 * until the counter wraps; a nonzero additive count counts down to zero. */
void RB_SurfaceXModelWeightSSE(renderer_surface_t *surfaceData)
{
    const renderer_entity_surface_t *entitySurface = (const renderer_entity_surface_t *)surfaceData;
    const DObj *obj;
    const XSurface *surface;
    const uint8_t *v;
    const XSurfaceWeightedPoint *w;
    const DObjSkelMat *basePose;
    vec3_t *xyz;
    vec3_t *normal;
    int vertCount;
    int indexCount;
    int firstVertex;
    uint16_t vertexIndex;

    obj = entitySurface->obj;
    surface = entitySurface->surface;
    vertCount = surface->vertexCount;
    indexCount = surface->triangleCount * 3;
    RB_CheckOverflow(vertCount, indexCount);

    firstVertex = tess.vertexCount;
    tess.vertexCount += vertCount;
    XSurfaceGetTris(surface, (XSurfaceTriangle *)&tess.indexes[tess.indexCount], firstVertex);
    tess.indexCount += indexCount;

    vertexIndex = firstVertex;
    xyz = (vec3_t *)&tess.xyz[vertexIndex * 3];
    normal = &tess.stageNormals[vertexIndex];
    v = surface->vertexData.blendPrimaryStream;
    Com_Memcpy(tess.texCoords[R_TESS_BASE_TEXCOORD_SET][vertexIndex], surface->texCoords, vertCount * sizeof(XSurfaceTexCoord));

    basePose = &obj->evaluationStorage->matrices[obj->modelPartBaseIndices[entitySurface->modelIndex]];
    w = surface->weightedPoints;

    __asm {
        mov     edi, v
vertLoop:
        prefetchnta [edi+80h]
        mov     eax, [edi+1Ch]
        mov     edx, basePose
        lea     esi, [edi+10h]
        add     edx, eax
        movss   xmm0, [esi]
        movaps  xmm6, [edx]
        movss   xmm3, [edi]
        shufps  xmm0, xmm0, 0
        shufps  xmm3, xmm3, 0
        mulps   xmm0, xmm6
        movss   xmm1, [esi+4]
        mulps   xmm3, xmm6
        movss   xmm4, [edi+4]
        movaps  xmm7, [edx+10h]
        shufps  xmm1, xmm1, 0
        shufps  xmm4, xmm4, 0
        mulps   xmm1, xmm7
        movss   xmm2, [esi+8]
        mulps   xmm4, xmm7
        movss   xmm5, [edi+8]
        addps   xmm0, xmm1
        addps   xmm3, xmm4
        movaps  xmm6, [edx+20h]
        shufps  xmm2, xmm2, 0
        movaps  xmm7, [edx+30h]
        shufps  xmm5, xmm5, 0
        mulps   xmm2, xmm6
        addps   xmm0, xmm7
        mulps   xmm5, xmm6
        addps   xmm0, xmm2
        addps   xmm3, xmm5
        mov     esi, normal
        movups  [esi], xmm3
        add     esi, 0Ch
        mov     ecx, [edi+0Ch]
        mov     normal, esi
        test    ecx, ecx
        je      noWeights
        movss   xmm1, [edi+20h]
        mov     esi, w
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
weightLoop:
        movss   xmm3, [esi]
        mov     eax, [esi+0Ch]
        mov     edx, basePose
        movss   xmm4, [esi+4]
        add     edx, eax
        movaps  xmm6, [edx]
        shufps  xmm3, xmm3, 0
        movaps  xmm7, [edx+10h]
        shufps  xmm4, xmm4, 0
        mulps   xmm3, xmm6
        movss   xmm5, [esi+8]
        movaps  xmm6, [edx+20h]
        mulps   xmm4, xmm7
        shufps  xmm5, xmm5, 0
        movaps  xmm7, [edx+30h]
        mulps   xmm5, xmm6
        addps   xmm3, xmm4
        movss   xmm1, [esi+10h]
        addps   xmm3, xmm5
        addps   xmm3, xmm7
        shufps  xmm1, xmm1, 0
        mulps   xmm3, xmm1
        dec     ecx
        lea     esi, [esi+14h]
        addps   xmm0, xmm3
        jne     weightLoop
        mov     w, esi
        add     edi, 4
noWeights:
        mov     esi, xyz
        mov     eax, vertCount
        add     edi, 20h
        movups  [esi], xmm0
        add     esi, 0Ch
        dec     eax
        mov     xyz, esi
        mov     vertCount, eax
        jne     vertLoop
    }
}
#endif
