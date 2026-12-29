#ifndef CODUO_UI_MODULE_ABI_H
#define CODUO_UI_MODULE_ABI_H

#include <stdint.h>

#include "qcommon/filesystem_types.h"
#include "qcommon/precompiler_types.h"
#include "qcommon/q_renderer_types.h"
#include "qcommon/q_shared_types.h"
#include "qcommon/qtime_types.h"
#include "qcommon/ui_module_abi_types.h"

#define UI_EXPORT __declspec(dllexport)

#define UI_ABI_CDECL __cdecl

typedef intptr_t (UI_ABI_CDECL *ui_syscall_t)(intptr_t command, ...);

extern ui_syscall_t ui_syscall;

UI_EXPORT void UI_ABI_CDECL dllEntry(ui_syscall_t systemCall);
UI_EXPORT intptr_t UI_ABI_CDECL vmMain(
    int32_t command, intptr_t arg0, intptr_t arg1,
    intptr_t arg2, intptr_t arg3, intptr_t arg4,
    intptr_t arg5, intptr_t arg6, intptr_t arg7,
    intptr_t arg8, intptr_t arg9, intptr_t arg10,
    intptr_t arg11);
int32_t PASSFLOAT(float value);
void trap_Error(const char *message);
void trap_Print(const char *message);
const char *trap_GetLanguagename(int32_t languageIndex);
int32_t trap_VerifyLanguageSelection(int32_t languageIndex);
int32_t trap_Milliseconds(void);
void trap_Cvar_Register(vmCvar_t *vmCvar, const char *name,
                        const char *defaultValue, int32_t flags);
void trap_Cvar_Update(vmCvar_t *vmCvar);
void trap_Cvar_Set(const char *name, const char *value);
float trap_Cvar_VariableValue(const char *name);
void trap_Cvar_VariableStringBuffer(const char *name, char *buffer,
                                    int32_t bufferSize);
void trap_Cvar_SetValue(const char *name, float value);
void trap_Cmd_ExecuteText(cbufExec_t execWhen, const char *text);
int32_t trap_FS_FOpenFile(const char *filename, int32_t *handle,
                          fsMode_t mode);
void trap_FS_Read(void *buffer, int32_t length, int32_t handle);
void trap_FS_FCloseFile(int32_t handle);
int32_t trap_FS_GetFileList(const char *path, const char *extension,
                            char *buffer, int32_t bufferSize);
qhandle_t trap_R_RegisterShaderNoMip(const char *name, int32_t loadMode);
/* Despite its historical "sound handle" spelling, the Win32 word returned
 * here is the canonical sound-alias name pointer. */
const char *trap_S_RegisterSound(const char *name);
void trap_Key_ClearStates(void);
int32_t trap_Key_GetCatcher(void);
void trap_Key_SetCatcher(int32_t catcher);
void trap_R_RegisterFont(const char *name, int32_t pointSize,
                         fontInfo_t *fontStorage,
                         intptr_t context);
int32_t trap_R_Text_Width(const char *text, int32_t font, float scale,
                          int32_t limit);
void trap_R_Text_Paint(float x, float y, int32_t font, float scale,
                       const vec4_t color, const char *text,
                       float fixedAdvance, int32_t limit,
                       int32_t textStyle);
void trap_GetClientState(uiClientState_t *state);
void trap_GetGlconfig(glconfig_t *config);
qboolean trap_GetConfigString(int32_t index, char *buffer,
                              int32_t bufferSize);
qboolean trap_GetClientName(int32_t clientNum, char *buffer,
                            int32_t bufferSize);
void trap_MSS_PlayLocalSoundAlias(const char *aliasName);
int32_t trap_LAN_CompareServers(int32_t source, int32_t sortKey,
                                int32_t sortDirection, int32_t server1,
                                int32_t server2);
int32_t trap_CIN_PlayCinematic(const char *name, int32_t x, int32_t y,
                               int32_t width, int32_t height,
                               int32_t flags);
void trap_CIN_StopCinematic(int32_t handle);
void trap_CIN_RunCinematic(int32_t handle);
void trap_CIN_DrawCinematic(int32_t handle);
void trap_CIN_SetExtents(int32_t handle, int32_t x, int32_t y,
                         int32_t width, int32_t height);
void trap_R_SetColor(const vec4_t rgba);
void trap_R_DrawStretchPic(float x, float y, float width, float height,
                           float s0, float t0, float s1, float t1,
                           qhandle_t shader);
void trap_UpdateScreen(void);
int32_t trap_RealTime(qtime_t *time);
const char *trap_SE_TranslateReference(const char *reference);
const char *trap_SE_LocalizeMessage(const char *message,
                                    const char *context);
int32_t trap_LAN_GetServerCount(int32_t source);
void trap_LAN_GetServerInfo(int32_t source, int32_t server,
                                   char *buffer, int32_t bufferSize);
void trap_LAN_GetServerAddressString(int32_t source, int32_t server,
                                      char *buffer, int32_t bufferSize);
int32_t trap_LAN_AddServer(int32_t source, const char *name,
                           const char *address);
qboolean trap_LAN_WaitServerResponse(int32_t source);
qboolean trap_LAN_UpdateDirtyPings(int32_t source);
void trap_LAN_MarkServerDirty(int32_t source, int32_t server,
                              qboolean dirty);
int32_t trap_LAN_GetServerPing(int32_t source, int32_t server);
qboolean trap_LAN_ServerIsDirty(int32_t source, int32_t server);
void trap_LAN_ResetPings(int32_t source);
void trap_LAN_SaveCachedServers(void);
void trap_Argv(int32_t index, char *buffer, int32_t bufferSize);

#endif
