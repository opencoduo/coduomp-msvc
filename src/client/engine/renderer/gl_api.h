#ifndef CODUOMP_RENDERER_GL_API_H
#define CODUOMP_RENDERER_GL_API_H

#include <stddef.h>
#include <stdint.h>

#include "../q_shared.h"
#include "gl_dispatch_types.h"

/* SDK declarations for the legacy OpenGL entry points used by recovered
 * renderer source. The platform loader owns the actual dispatch. */

#ifdef __cplusplus
extern "C" {
#endif

/* Declaration order is Quake 3 qgl.h's with CoD's driver pointers: each extension's public slot is declared with
 * its dll<Name> driver pointer, the OpenGL 1.1 and core WGL public slots follow, and the OpenGL 1.1 and core WGL
 * driver pointers come last. The win_qgl common group lays equal-key names out in reverse declaration order, and
 * all 493 retail equal-key orders fit only this arrangement (extension pairs before the 1.1 public slots, those
 * before the core qwgl slots, all public 1.1/core slots before their driver pointers). */
#define QGL_EXTENSION_GL_ENTRY(type_, name_) extern type_ qgl##name_; extern type_ dll##name_;
#define QGL_EXTENSION_GL_WGL_NAMED_ENTRY(type_, name_) extern type_ qwgl##name_; extern type_ dll##name_;
#include "qgl_extension_gl_entries.h"
#undef QGL_EXTENSION_GL_ENTRY
#undef QGL_EXTENSION_GL_WGL_NAMED_ENTRY

#define QGL_CORE_GL_ENTRY(type_, name_) extern type_ qgl##name_;
#define QGL_CORE_WGL_ENTRY(type_, name_) extern type_ qwgl##name_;
#include "qgl_core_entries.h"
#undef QGL_CORE_GL_ENTRY
#undef QGL_CORE_WGL_ENTRY

#define QGL_WGL_ENTRY(type_, name_)
#define QGL_WGL_EXTENSION_ENTRY(type_, name_) extern type_ qwgl##name_; extern type_ dll##name_;
#include "qgl_wgl_entries.h"
#undef QGL_WGL_ENTRY
#undef QGL_WGL_EXTENSION_ENTRY

#define QGL_CORE_GL_ENTRY(type_, name_) extern type_ dll##name_;
#define QGL_CORE_WGL_ENTRY(type_, name_) extern type_ dll##name_;
#include "qgl_core_entries.h"
#undef QGL_CORE_GL_ENTRY
#undef QGL_CORE_WGL_ENTRY

void QGL_Shutdown(void);
qboolean QGL_Init(const char *dllName);
void QGL_EnableErrorChecking(qboolean enable);
void QGL_EnableLogging(int32_t logLevel);
void QGL_EnableDrawProfiling(qboolean enable);

const char *GL_BooleanToString(uint8_t value);
const char *GL_DepthFuncToString(uint32_t depthFunc);
const char *PrimToString(uint32_t primitiveMode);
const char *CapToString(uint32_t value);
const char *GL_TypeToString(uint32_t type);
const char *GL_MemoryPointerToString(const void *pointerOrOffset);
void GL_BlendFactorToString(char *buffer, uint32_t factor);

#ifdef __cplusplus
}
#endif

#endif
