#include "gl_debug.h"
#include "gl_state.h"
#include "wgl_debug.h"

#include <time.h>

/* Source: CoDUOMP.exe 0x004df020..0x004e2dd0.
 * The controller installs exactly 508 same-signature logging wrappers when
 * logging transitions from off to on, and restores those 508 public entries
 * from their driver slots when it transitions back off. For every entry, the
 * original wrapper's indirect driver call uses the same driver slot restored
 * by this function. The original stack-cookie prologue/epilogue is compiler
 * machinery generated for the 1024-byte path buffer.
 *
 * While already active, each nonzero call decrements r_logFile and leaves the
 * wrappers installed until the cvar reaches zero. Stream creation preserves
 * the original time/localtime/asctime sequence and its extra blank line. */
void QGL_EnableLogging(int32_t enable)
{
    /* Quake 3 `static qboolean isEnabled;` (region 1 0x00f92fc0). The value records the
     * nonzero r_logFile countdown present when logging is first enabled; subsequent calls only distinguish
     * zero from nonzero. */
    static int32_t isEnabled;
    char logPath[1024];

    /* Q3 shape (0x004df02b..0x004df096): an active logger counts r_logFile
     * down and stays installed until it reaches zero. Retail opens the log
     * without a NULL check and formats into a 1024-byte buffer. */
    if (isEnabled && enable) {
        ri.Cvar_Set("r_logFile", va("%d", r_logFile->integer - 1));
        if (r_logFile->integer)
            return;
        enable = 0;
    }

    if (!enable && !isEnabled)
        return;

    isEnabled = enable;
    if (enable) {
        if (!glw_state.log_fp) {
            time_t timestamp;
            struct tm *localTime;
            cvar_t *basePath;

            time(&timestamp);
            localTime = localtime(&timestamp);
            asctime(localTime);

            basePath = ri.Cvar_Get("fs_basepath", "", CVAR_NONE);
            Com_sprintf(logPath, sizeof(logPath), "%s/gl.log", basePath->string);
            glw_state.log_fp = fopen(logPath, "wt");
            fprintf(glw_state.log_fp, "%s\n", asctime(localTime));
            fflush(glw_state.log_fp);
        }

#define QGL_GL_ENTRY(type_, name_) \
        if (qgl##name_ != NULL) \
            qgl##name_ = GL_Log##name_;
#define QGL_GL_WGL_NAMED_ENTRY(type_, name_) \
        if (qwgl##name_ != NULL) \
            qwgl##name_ = GL_Log##name_;
#include "qgl_gl_entries.h"
#undef QGL_GL_ENTRY
#undef QGL_GL_WGL_NAMED_ENTRY

#define QGL_WGL_ENTRY(type_, name_) \
        if (qwgl##name_ != NULL) \
            qwgl##name_ = WGL_Log##name_;
#include "qgl_wgl_entries.h"
#undef QGL_WGL_ENTRY
    } else {
        if (glw_state.log_fp != NULL) {
            fprintf(glw_state.log_fp, "*** CLOSING LOG ***\n");
            fclose(glw_state.log_fp);
            glw_state.log_fp = NULL;
        }

#define QGL_GL_ENTRY(type_, name_) \
        qgl##name_ = dll##name_;
#define QGL_GL_WGL_NAMED_ENTRY(type_, name_) \
        qwgl##name_ = dll##name_;
#include "qgl_gl_entries.h"
#undef QGL_GL_ENTRY
#undef QGL_GL_WGL_NAMED_ENTRY

#define QGL_WGL_ENTRY(type_, name_) \
        qwgl##name_ = dll##name_;
#include "qgl_wgl_entries.h"
#undef QGL_WGL_ENTRY
    }
}
