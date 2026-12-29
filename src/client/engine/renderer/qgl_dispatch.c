#ifndef QGL_DISPATCH_C_DECLS
#define QGL_DISPATCH_C_DECLS
#include "gl_debug.h"
#include "gl_state.h"
#include "wgl_debug.h"


#include <windows.h>

#include <string.h>

/* The original linker placed the 508 underlying driver pointers and the 508
 * public QGL/WGL dispatch pointers in one contiguous PE data range at
 * 0x04898c98..0x04899c74. Their source declarations remain individually
 * typed; the entry inventories keep definition, shutdown, and later loading
 * coverage synchronized without treating function pointers as object data.
 * The driver pointers carry Quake 3 win_qgl.c's dll<Name> spelling (WGL ones
 * too, without the wgl prefix): the original common group is ordered by the c1
 * name key, and only these names reproduce it. */
#define QGL_GL_ENTRY(type_, name_) \
    type_ dll##name_; \
    type_ qgl##name_;
#define QGL_GL_WGL_NAMED_ENTRY(type_, name_) \
    type_ dll##name_; \
    type_ qwgl##name_;
#include "qgl_gl_entries.h"
#undef QGL_GL_ENTRY
#undef QGL_GL_WGL_NAMED_ENTRY

#define QGL_WGL_ENTRY(type_, name_) \
    type_ dll##name_; \
    type_ qwgl##name_;
#include "qgl_wgl_entries.h"
#undef QGL_WGL_ENTRY
#endif /* QGL_DISPATCH_C_DECLS */

#if !defined(QGL_DISPATCH_C_PIECE) || QGL_DISPATCH_C_PIECE == 1
/* Source: CoDUOMP.exe 0x004d7000..0x004d880e.
 * The Windows routine explicitly nulls each of the 1,016 typed dispatch
 * globals after releasing opengl32.dll. The inventories expand to those same
 * assignments while retaining native function-pointer types on every host. */
void QGL_Shutdown(void)
{
    ri.Printf(R_PRINT_ALL, "...shutting down QGL\n");

    if (glw_state.hinstOpenGL != NULL) {
        ri.Printf(R_PRINT_ALL, "...unloading OpenGL DLL\n");
        FreeLibrary(glw_state.hinstOpenGL);
    }
    glw_state.hinstOpenGL = NULL;

#define QGL_GL_ENTRY(type_, name_) \
    dll##name_ = NULL; \
    qgl##name_ = NULL;
#define QGL_GL_WGL_NAMED_ENTRY(type_, name_) \
    dll##name_ = NULL; \
    qwgl##name_ = NULL;
#include "qgl_gl_entries.h"
#undef QGL_GL_ENTRY
#undef QGL_GL_WGL_NAMED_ENTRY

#define QGL_WGL_ENTRY(type_, name_) \
    dll##name_ = NULL; \
    qwgl##name_ = NULL;
#include "qgl_wgl_entries.h"
#undef QGL_WGL_ENTRY
}

/* Source: CoDUOMP.exe 0x004d8810..0x004db12e.
 * QGL_Init resolves exactly 336 OpenGL 1.1 and 16 core WGL names through
 * GetProcAddress (0x004d8fca onward). Each result is stored in both the
 * underlying driver slot and its public dispatch slot. Before those loads it
 * nulls the 143 non-core GL pairs; after them it nulls the 13 non-core WGL
 * pairs (0x004db04f..0x004db0e5). The literal strstr("dllname", ".dll") is an
 * original source quirk visible in the executable and intentionally retained.
 * Retail uses 1024-byte path buffers and calls GetSystemDirectoryA and
 * LoadLibraryA directly. */
qboolean QGL_Init(const char *dllName)
{
    char displayPath[1024];
    char systemDirectory[1024];
    int32_t logLevel;

    GetSystemDirectory(systemDirectory, sizeof(systemDirectory));
    ri.Printf(R_PRINT_ALL, "...initializing QGL\n");

    if (dllName[0] != '!' && strstr("dllname", ".dll") == NULL) {
        Com_sprintf(displayPath, sizeof(displayPath), "%s\\%s", systemDirectory, dllName);
    } else {
        strncpy(displayPath, dllName, sizeof(displayPath) - 1);
        displayPath[sizeof(displayPath) - 1] = '\0';
    }

    ri.Printf(R_PRINT_ALL, "...calling LoadLibrary( '%s.dll' ): ", displayPath);
    if ((glw_state.hinstOpenGL = LoadLibrary(dllName)) == NULL) {
        ri.Printf(R_PRINT_ALL, "failed\n");
        return qfalse;
    }
    ri.Printf(R_PRINT_ALL, "succeeded\n");

#define QGL_EXTENSION_GL_ENTRY(type_, name_) \
    dll##name_ = NULL; \
    qgl##name_ = NULL;
#define QGL_EXTENSION_GL_WGL_NAMED_ENTRY(type_, name_) \
    dll##name_ = NULL; \
    qwgl##name_ = NULL;
#include "qgl_extension_gl_entries.h"
#undef QGL_EXTENSION_GL_ENTRY
#undef QGL_EXTENSION_GL_WGL_NAMED_ENTRY

#define QGL_CORE_GL_ENTRY(type_, name_) \
    qgl##name_ = dll##name_ = (type_)GetProcAddress(glw_state.hinstOpenGL, "gl" #name_);
#define QGL_CORE_WGL_ENTRY(type_, name_) \
    qwgl##name_ = dll##name_ = (type_)GetProcAddress(glw_state.hinstOpenGL, "wgl" #name_);
#include "qgl_core_entries.h"
#undef QGL_CORE_WGL_ENTRY
#undef QGL_CORE_GL_ENTRY

    qwglGetExtensionsStringEXT = dllGetExtensionsStringEXT = NULL;
    qwglSwapIntervalEXT = dllSwapIntervalEXT = NULL;
    qwglGetPixelFormatAttribivARB = dllGetPixelFormatAttribivARB = NULL;
    qwglGetPixelFormatAttribfvARB = dllGetPixelFormatAttribfvARB = NULL;
    qwglChoosePixelFormatARB = dllChoosePixelFormatARB = NULL;
    qwglCreatePbufferARB = dllCreatePbufferARB = NULL;
    qwglGetPbufferDCARB = dllGetPbufferDCARB = NULL;
    qwglReleasePbufferDCARB = dllReleasePbufferDCARB = NULL;
    qwglDestroyPbufferARB = dllDestroyPbufferARB = NULL;
    qwglQueryPbufferARB = dllQueryPbufferARB = NULL;
    qwglBindTexImageARB = dllBindTexImageARB = NULL;
    qwglReleaseTexImageARB = dllReleaseTexImageARB = NULL;
    qwglSetPbufferAttribARB = dllSetPbufferAttribARB = NULL;

    logLevel = r_logFile->integer;
    QGL_EnableErrorChecking(logLevel == 0 &&
                            r_debugGLErrors->integer != 0);
    QGL_EnableLogging(logLevel);
    return qtrue;
}
#endif

#if !defined(QGL_DISPATCH_C_PIECE) || QGL_DISPATCH_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004f4e00..0x004f5316.
 * Role name: GLimp_Extensions calls this after accepting
 * GL_ARB_vertex_program. The original resolves these 62 entry points in the
 * exact inventory order and installs each result in both the driver and
 * public dispatch slots. */
void QGL_LoadARBVertexProgramFunctions(void)
{
#define QGL_ARB_VERTEX_PROGRAM_ENTRY(type_, name_) \
    CODUOMP_WGL_LOAD_SYMBOL(dll##name_, "gl" #name_); \
    qgl##name_ = dll##name_;
#include "qgl_arb_vertex_program_entries.h"
#undef QGL_ARB_VERTEX_PROGRAM_ENTRY
}
#endif
