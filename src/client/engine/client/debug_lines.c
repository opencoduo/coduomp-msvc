#include "debug_lines.h"

#include "cgame.h"
#include "../renderer/renderer_api.h"
#include "../scripting/script_runtime.h"

#include <string.h>

enum {
    CLIENT_DEBUG_STRING_LIMIT = 256,
    CLIENT_DEBUG_LINE_LIMIT = 4096
};

/* Source: CoDUOMP.exe 0x00417000..0x004170ce.
 * Name and argument roles: same-module Mac symbol/call graph
 * CL_AddDebugString. The Windows optimizer carries origin and color in EBX
 * and EDI; scale, text, and fromServer remain stack arguments. */
void CL_AddDebugString(const vec3_t origin, const vec4_t color,
                       float scale, const char *text,
                       qboolean fromServer)
{
    client_debug_string_t *debugString;

    if (cls.rendererStarted == qfalse) {
        return;
    }

    cls.debug.stringCapacity = CLIENT_DEBUG_STRING_LIMIT;
    if (cls.debug.stringCount + 1 > cls.debug.stringCapacity) {
        return;
    }

    if (cls.debug.strings == NULL) {
        cls.debug.strings = Z_MallocInternal(
            CLIENT_DEBUG_STRING_LIMIT * sizeof(cls.debug.strings[0]));
        cls.debug.stringFromServer = Z_MallocInternal(
            (size_t)cls.debug.stringCapacity *
            sizeof(cls.debug.stringFromServer[0]));
        cls.debug.stringCount = 0;
    }

    debugString =
        &cls.debug.strings[cls.debug.stringCount];
    debugString->origin[0] = origin[0];
    debugString->origin[1] = origin[1];
    debugString->origin[2] = origin[2];
    debugString->color[0] = color[0];
    debugString->color[1] = color[1];
    debugString->color[2] = color[2];
    debugString->color[3] = color[3];
    debugString->scale = scale;
    /* Retail 0x0041709b terminates through the record pointer after an
     * inline strncpy rather than calling Q_strncpyz. */
    strncpy(debugString->text, text, sizeof(debugString->text) - 1);
    debugString->text[sizeof(debugString->text) - 1] = '\0';
    cls.debug.stringFromServer[cls.debug.stringCount] =
        (uint8_t)fromServer;
    ++cls.debug.stringCount;
}

/* Source: CoDUOMP.exe 0x004170d0..0x004171ba.
 * Name and argument roles: same-module Mac symbol/call graph
 * CL_AddDebugLine and the Windows update consumer at 0x004171c0. The Windows
 * optimizer carries start/end/color in EBX/EDI/ESI and the final three
 * arguments on the stack; this source signature restores the ordinary C
 * boundary. */
void CL_AddDebugLine(const vec3_t start, const vec3_t end,
                     const vec4_t color, qboolean depthTest,
                     int32_t duration, qboolean fromServer)
{
    client_debug_line_t *line;

    if (cls.rendererStarted == qfalse) {
        return;
    }

    cls.debug.lineCapacity = CLIENT_DEBUG_LINE_LIMIT;
    if (cls.debug.lineCount + 1 > cls.debug.lineCapacity) {
        return;
    }

    if (cls.debug.lines == NULL) {
        cls.debug.lines = Z_MallocInternal(
            CLIENT_DEBUG_LINE_LIMIT * sizeof(cls.debug.lines[0]));
        cls.debug.lineFromServer = Z_MallocInternal(
            (size_t)cls.debug.lineCapacity *
            sizeof(cls.debug.lineFromServer[0]));
        cls.debug.lineDurations = Z_MallocInternal(
            (size_t)cls.debug.lineCapacity *
            sizeof(cls.debug.lineDurations[0]));
        cls.debug.lineCount = 0;
    }

    line = &cls.debug.lines[cls.debug.lineCount];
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
    line->depthTest = depthTest;
    cls.debug.lineFromServer[cls.debug.lineCount] = (uint8_t)fromServer;
    cls.debug.lineDurations[cls.debug.lineCount] = duration;
    ++cls.debug.lineCount;
}

/* Source: CoDUOMP.exe 0x004171c0..0x004172fc.
 * Name and fromServer argument: exact same-module Mac symbol
 * CL_FlushDebugData. Strings from the selected source are removed each call;
 * selected lines instead count down their duration and are removed at zero. */
void CL_FlushDebugData(qboolean fromServer)
{
    int32_t index;

    if (cls.rendererStarted == qfalse)
        return;

    if (cls.debug.strings != NULL) {
        index = 0;
        while (index < cls.debug.stringCount) {
            if (cls.debug.stringFromServer[index] == fromServer) {
                --cls.debug.stringCount;
                cls.debug.stringFromServer[index] =
                    cls.debug.stringFromServer[cls.debug.stringCount];
                cls.debug.strings[index] =
                    cls.debug.strings[cls.debug.stringCount];
            } else {
                ++index;
            }
        }
        re.LocateDebugStrings(cls.debug.strings, cls.debug.stringCount);
    }

    if (cls.debug.lines != NULL) {
        index = 0;
        while (index < cls.debug.lineCount) {
            if (cls.debug.lineFromServer[index] == fromServer &&
                --cls.debug.lineDurations[index] <= 0) {
                --cls.debug.lineCount;
                cls.debug.lineFromServer[index] =
                    cls.debug.lineFromServer[cls.debug.lineCount];
                cls.debug.lineDurations[index] =
                    cls.debug.lineDurations[cls.debug.lineCount];
                cls.debug.lines[index] =
                    cls.debug.lines[cls.debug.lineCount];
            } else {
                ++index;
            }
        }
        re.LocateDebugLines(cls.debug.lines, cls.debug.lineCount);
    }
}

/* Source: CoDUOMP.exe 0x00417300..0x0041733d.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_UpdateDebugData. The same operation is also inlined into the Windows
 * RB_SwapBuffers body at 0x004c0e02..0x004c0e3d. */
void CL_UpdateDebugData(void)
{
    if (cls.rendererStarted == qfalse)
        return;

    if (cls.debug.strings != NULL)
        re.LocateDebugStrings(cls.debug.strings, cls.debug.stringCount);
    if (cls.debug.lines != NULL)
        re.LocateDebugLines(cls.debug.lines, cls.debug.lineCount);
}

/* Source: CoDUOMP.exe 0x00417340..0x004173eb.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_ShutdownDebugData. The free order follows the original machine code:
 * the three line allocations precede the two string allocations. */
void CL_ShutdownDebugData(void)
{
    if (cls.debug.lines != NULL) {
        Z_FreeInternal(cls.debug.lines);
        cls.debug.lines = NULL;
    }
    if (cls.debug.lineFromServer != NULL) {
        Z_FreeInternal(cls.debug.lineFromServer);
        cls.debug.lineFromServer = NULL;
    }
    if (cls.debug.lineDurations != NULL) {
        Z_FreeInternal(cls.debug.lineDurations);
        cls.debug.lineDurations = NULL;
    }
    if (cls.debug.strings != NULL) {
        Z_FreeInternal(cls.debug.strings);
        cls.debug.strings = NULL;
    }
    if (cls.debug.stringFromServer != NULL) {
        Z_FreeInternal(cls.debug.stringFromServer);
        cls.debug.stringFromServer = NULL;
    }

    memset(&cls.debug, 0, sizeof(cls.debug));
}
