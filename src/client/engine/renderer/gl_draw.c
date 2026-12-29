#include "gl_state.h"

#include "backend.h"
#include "gl_api.h"

/* Source: CoDUOMP.exe 0x004be1c0..0x004be497.
 * Name: same-module Mac symbol GL_ClientState. */
/* Retail 0x004be1c0..0x004be3dc repeats this block for each of the eight
 * texture units, with the unit as a constant. */
#define GL_CLIENT_TEXCOORD_STATE(unit) \
    if (diff & (1 << (unit))) { \
        if (glState.currentClientTmu != (unit)) \
            qglClientActiveTextureARB(GL_TEXTURE0_ARB + (unit)); \
        if (stateBits & (1 << (unit))) \
            qglEnableClientState(GL_TEXTURE_COORD_ARRAY); \
        else \
            qglDisableClientState(GL_TEXTURE_COORD_ARRAY); \
        if (glState.currentClientTmu != (unit)) \
            qglClientActiveTextureARB(GL_TEXTURE0_ARB + glState.currentClientTmu); \
    }

void GL_ClientState(uint32_t stateBits)
{
    uint32_t diff = stateBits ^ glState.clientStateBits;

    if (!diff)
        return;

    GL_CLIENT_TEXCOORD_STATE(0)
    GL_CLIENT_TEXCOORD_STATE(1)
    GL_CLIENT_TEXCOORD_STATE(2)
    GL_CLIENT_TEXCOORD_STATE(3)
    GL_CLIENT_TEXCOORD_STATE(4)
    GL_CLIENT_TEXCOORD_STATE(5)
    GL_CLIENT_TEXCOORD_STATE(6)
    GL_CLIENT_TEXCOORD_STATE(7)

    if (diff & GLS_CLIENT_COLOR_ARRAY) {
        if (stateBits & GLS_CLIENT_COLOR_ARRAY)
            qglEnableClientState(GL_COLOR_ARRAY);
        else
            qglDisableClientState(GL_COLOR_ARRAY);
    }

    if (diff & GLS_CLIENT_NORMAL_ARRAY) {
        if (stateBits & GLS_CLIENT_NORMAL_ARRAY)
            qglEnableClientState(GL_NORMAL_ARRAY);
        else
            qglDisableClientState(GL_NORMAL_ARRAY);
    }

    if (diff & GLS_CLIENT_VERTEX_ARRAY) {
        if (stateBits & GLS_CLIENT_VERTEX_ARRAY)
            qglEnableClientState(GL_VERTEX_ARRAY);
        else
            qglDisableClientState(GL_VERTEX_ARRAY);
    }

    glState.clientStateBits = stateBits;
}

/* Source: CoDUOMP.exe 0x004be4a0..0x004be4d1.
 * Name: same-module Mac symbol GL_DrawElements. The Windows optimizer carries
 * count in EAX; the maintained source uses a normal portable signature. */
void GL_DrawElements(uint32_t mode, int32_t count, uint32_t type,
                     const void *indices)
{
    /* The original ADD/INC counters wrap in 32 bits. */
    backEnd.pc.drawnIndexCount = (int32_t)(
        (uint32_t)backEnd.pc.drawnIndexCount + (uint32_t)count);
    backEnd.pc.drawCallCount = (int32_t)(
        (uint32_t)backEnd.pc.drawCallCount + 1u);
    qglDrawElements(mode, count, type, indices);
}

/* Source: CoDUOMP.exe 0x004be4e0..0x004be545.
 * Name: same-module Mac symbol GL_DrawRangeElements. */
void GL_DrawRangeElements(uint32_t mode, uint32_t start, uint32_t end,
                          int32_t count, uint32_t type, const void *indices)
{
    /* Retail 0x004be4fa..0x004be512 passes `end` through unchanged and
     * updates the counters inside each arm, between the argument pushes. */
    if (qglDrawRangeElementsEXT && end) {
        backEnd.pc.drawnIndexCount += count;
        backEnd.pc.drawCallCount++;
        qglDrawRangeElementsEXT(mode, start, end, count, type, indices);
    } else {
        backEnd.pc.drawnIndexCount += count;
        backEnd.pc.drawCallCount++;
        qglDrawElements(mode, count, type, indices);
    }
}

/* Source: CoDUOMP.exe 0x004be550..0x004be577.
 * Name: same-module Mac symbol GL_DrawElementArrayATI. */
void GL_DrawElementArrayATI(uint32_t mode, int32_t count)
{
    /* The original ADD/INC counters wrap in 32 bits. */
    backEnd.pc.drawnIndexCount = (int32_t)(
        (uint32_t)backEnd.pc.drawnIndexCount + (uint32_t)count);
    backEnd.pc.drawCallCount = (int32_t)(
        (uint32_t)backEnd.pc.drawCallCount + 1u);
    qglDrawElementArrayATI(mode, count);
}
