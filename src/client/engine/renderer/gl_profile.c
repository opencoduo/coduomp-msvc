#include "gl_debug.h"

#include "backend.h"
#include "gl_state.h"
#include "renderer_cvars.h"

#include <string.h>

enum {
    R_DRAW_PROFILE_MIN_MODE = 2,
    R_DRAW_PROFILE_REPEAT_MODE_MAX = 32,
    R_DRAW_PROFILE_INDEX_CAPACITY =
        R_MAX_TESS_INDEXES * R_DRAW_PROFILE_REPEAT_MODE_MAX,
    R_DRAW_PROFILE_CALLS_PER_FRAME = 350,
    R_TRIANGLE_INDEX_COUNT = 3
};

/* win_qgl region-1 file statics (names chosen for key order where no source name is
 * known): the profiling flag 0x00f933cc and the scratch index buffer 0x00f933d0. The buffer's source carrier
 * uses the exact 0x00c00000 upper bound checked by the wrapper, which equals R_MAX_TESS_INDEXES * 32. */
static qboolean rendererDrawProfilingEnabled;
static uint16_t rendererProfileIndexes[R_DRAW_PROFILE_INDEX_CAPACITY];

/* Explicit zero: region 2 0x0389fea4 and 0x0389fea8 in declaration order. */
static int32_t rendererDrawProfileFrame = 0;
static int32_t rendererDrawProfileCallCount = 0;

/* Source: CoDUOMP.exe 0x004db130..0x004db30d.
 * Provisional name by exact dispatch role. For repeat modes 2..32 the complete
 * source index list is repeated N times. Larger accepted values mean an
 * absolute triangle target: the original list is repeated or truncated to
 * mode*3 indices. At most 350 profiled calls are submitted per renderer frame;
 * backEnd.pc.drawnIndexCount is corrected to the count actually submitted. */
static void RENDERER_GL_API_CALL QGL_ProfileDrawElements(
    uint32_t mode, int32_t count, uint32_t type, const void *indexes)
{
    int32_t profileMode;

    if (backEnd.projection2D != qfalse) {
        dllDrawElements(mode, count, type, indexes);
        return;
    }

    /* 0x004db15a: retail accepts any mode up to the buffer's index count,
     * although the absolute-triangle path below writes mode * 3 indices. */
    profileMode = r_profileDrawElements->integer;
    if (profileMode < R_DRAW_PROFILE_MIN_MODE ||
        profileMode > R_DRAW_PROFILE_INDEX_CAPACITY) {
        dllDrawElements(mode, R_TRIANGLE_INDEX_COUNT, type,
                                     indexes);
        backEnd.pc.drawnIndexCount += R_TRIANGLE_INDEX_COUNT - count;
        return;
    }

    if (rendererDrawProfileFrame != tr.frameCount) {
        rendererDrawProfileCallCount = 0;
        rendererDrawProfileFrame = tr.frameCount;
    }
    if (++rendererDrawProfileCallCount > R_DRAW_PROFILE_CALLS_PER_FRAME) {
        backEnd.pc.drawnIndexCount -= count;
        return;
    }

    /* 0x004db1a8: the absolute-triangle arm is the fall-through. */
    if (profileMode > R_DRAW_PROFILE_REPEAT_MODE_MAX) {
        int32_t remainingCount = profileMode * R_TRIANGLE_INDEX_COUNT;
        int32_t destinationIndex = 0;

        while (count <= remainingCount) {
            memcpy(&rendererProfileIndexes[destinationIndex], indexes,
                   count * sizeof(uint16_t));
            remainingCount -= count;
            destinationIndex += count;
        }
        if (remainingCount != 0) {
            memcpy(&rendererProfileIndexes[destinationIndex], indexes,
                   remainingCount * sizeof(uint16_t));
        }
        dllDrawElements(
            mode, r_profileDrawElements->integer * R_TRIANGLE_INDEX_COUNT,
            type, rendererProfileIndexes);
        backEnd.pc.drawnIndexCount +=
            r_profileDrawElements->integer * R_TRIANGLE_INDEX_COUNT - count;
    } else {
        int32_t repeatIndex;

        for (repeatIndex = 0; repeatIndex < r_profileDrawElements->integer;
             ++repeatIndex) {
            memcpy(&rendererProfileIndexes[repeatIndex * count], indexes,
                   count * sizeof(uint16_t));
        }
        dllDrawElements(mode,
                                     r_profileDrawElements->integer * count,
                                     type, rendererProfileIndexes);
        backEnd.pc.drawnIndexCount +=
            (r_profileDrawElements->integer - 1) * count;
    }
}

/* Source: CoDUOMP.exe 0x004db310..0x004db367.
 * Provisional name by exact dispatch role. In the normal profiling modes the
 * core draw-elements path owns the synthetic draw, so this ATI submission is
 * suppressed and removed from the submitted-index counter. The fallback mode
 * submits exactly one triangle, matching the core wrapper above. */
static void RENDERER_GL_API_CALL QGL_ProfileDrawElementArrayATI(
    uint32_t mode, int32_t count)
{
    if (backEnd.projection2D != qfalse) {
        dllDrawElementArrayATI(mode, count);
        return;
    }

    if (r_profileDrawElements->integer >= R_DRAW_PROFILE_MIN_MODE) {
        /* SUB at 0x004db335 wraps the signed counter in 32 bits. */
        backEnd.pc.drawnIndexCount = (int32_t)(
            (uint32_t)backEnd.pc.drawnIndexCount - (uint32_t)count);
        return;
    }

    dllDrawElementArrayATI(mode, R_TRIANGLE_INDEX_COUNT);
    /* SUB/ADD at 0x004db35b..0x004db35d both wrap in 32 bits. */
    backEnd.pc.drawnIndexCount = (int32_t)(
        (uint32_t)backEnd.pc.drawnIndexCount +
        (uint32_t)R_TRIANGLE_INDEX_COUNT - (uint32_t)count);
}

/* Source: CoDUOMP.exe 0x004db370..0x004db3b9.
 * Installs/removes the two profiling wrappers without disturbing the
 * underlying driver entries. The Windows compiler passes enable in EAX at its
 * internal call sites; the maintained source uses the normal C ABI. */
void QGL_EnableDrawProfiling(qboolean enable)
{
    /* Retail compares the two states as booleans (0x004db376..0x004db382). */
    if (rendererDrawProfilingEnabled) {
        if (enable)
            return;
    } else {
        if (!enable)
            return;
    }

    rendererDrawProfilingEnabled = enable;
    if (enable != qfalse) {
        qglDrawElements = QGL_ProfileDrawElements;
        qglDrawElementArrayATI = QGL_ProfileDrawElementArrayATI;
    } else {
        qglDrawElements = dllDrawElements;
        qglDrawElementArrayATI = dllDrawElementArrayATI;
    }
}
