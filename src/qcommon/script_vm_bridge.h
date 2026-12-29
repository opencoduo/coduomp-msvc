#ifndef QCOMMON_SCRIPT_VM_BRIDGE_H
#define QCOMMON_SCRIPT_VM_BRIDGE_H

#include <stddef.h>
#include <stdint.h>

#include "qcommon/script_types.h"

/*
 * Module-neutral interface of the script VM import wrappers. The game
 * (uo_game_mp_x86.dll 0x58ed0..0x59560) and cgame (uo_cgame_mp_x86.dll
 * 0x4f6b0..0x4fd4e) link the same 98 one-call wrappers, in the same order and
 * slots, followed by Scr_FarHook. Each module supplies its own five export
 * callbacks (Scr_GetFunction .. Scr_LoadRead).
 */

/* The import array and the returned five-entry export array are separate. */
extern script_vm_callback_slot_t scriptVmCallbacks[SCRIPT_IMPORT_CALLBACK_COUNT];
extern script_vm_callback_slot_t scriptVmExports[SCRIPT_EXPORT_CALLBACK_COUNT];

/* Parameters */
qboolean Scr_GetBool(uint32_t index);
int Scr_GetInt(uint32_t index);
scr_anim_t Scr_GetAnim(uint32_t index, XAnimTree *runtimeTree);
XAnim *Scr_GetAnimTree(uint32_t index);
float Scr_GetFloat(uint32_t index);
const char *Scr_GetString(uint32_t index);
uint16_t Scr_GetConstString(uint32_t index);
const char *Scr_GetDebugString(uint32_t index);
const char *Scr_GetIString(uint32_t index);
uint16_t Scr_GetConstIString(uint32_t index);
void Scr_GetVector(uint32_t index, float *value);
uint32_t Scr_GetFunc(uint32_t index);
script_variable_type_t Scr_GetType(uint32_t index);
script_variable_type_t Scr_GetPointerType(uint32_t index);
uint32_t Scr_GetEntityNum(uint32_t index, int *classnum);
uint32_t Scr_GetNumParam(void);

/* Return values */
void Scr_AddBool(qboolean value);
void Scr_AddInt(int value);
void Scr_AddFloat(float value);
void Scr_AddAnim(scr_anim_t anim);
void Scr_AddUndefined(void);
void Scr_AddEntityNum(int entityNum, int classnum);
void Scr_AddStruct(void);
void Scr_AddString(const char *value);
void Scr_AddIString(const char *value);
void Scr_AddConstString(uint16_t value);
void Scr_AddVector(const float *value);
void Scr_AddObject(uint16_t objectId);
void Scr_AddArray(void);
void Scr_AddArrayStringIndexed(uint16_t key);
void Scr_MakeArray(void);

/* Loading */
void Scr_BeginLoadScripts(void);
void Scr_BeginLoadAnimTrees(void);
void Scr_EndLoadScripts(void);
void Scr_EndLoadAnimTrees(void);
void Scr_PrecacheAnimTrees(script_anim_tree_alloc_t alloc);
void Scr_FreeScripts(uint8_t mode);
void Scr_FreeGameVariable(qboolean freeAll);
void Scr_ShutdownSystem(uint8_t mode);
qboolean Scr_IsSystemActive(uint8_t system);

/* Threads */
void Scr_AddExecThread(uint32_t handle, uint32_t paramCount);
void Scr_AddExecEntThreadNum(int32_t entityNum, int32_t classnum, uint32_t handle, uint32_t paramCount);
uint16_t Scr_ExecThread(uint32_t handle, uint32_t paramCount);
uint16_t Scr_ExecEntThreadNum(int32_t entityNum, int32_t classnum, uint32_t handle, uint32_t paramCount);
qboolean Scr_IsThreadAlive(uint16_t threadId);

/* Errors */
void Scr_Error(const char *message);
void Scr_ErrorWithDialogMessage(const char *message, const char *dialogMessage);
void Scr_ParamError(int32_t index, const char *message);
void Scr_ObjectError(const char *message);

/* Entities, classes and fields */
void Scr_SetDynamicEntityField(int entityNum, int classnum, uint16_t fieldName);
void Scr_FreeEntityNum(int entityNum, int classnum);
uint16_t Scr_GetEntityId(int entityNum, int classnum);
void Scr_SetClassMap(script_class_map_entry_t *classMap, uint32_t classCount);
void Scr_RemoveClassMap(void);
void Scr_AddClassField(uint16_t classnum, const char *name, uint16_t fieldIndex);
void Scr_AddFields(const char *path, const char *extension);
uint16_t Scr_FindField(const char *name, int *type);
uint32_t Scr_GetOffset(uint16_t classnum, const char *name);
void Scr_CopyEntityNum(int sourceEntityNum, int destEntityNum, int classnum);

/* System */
void Scr_Init(int32_t debugReport, int32_t developerScript, int32_t developer);
void Scr_Shutdown(void);
void Scr_Abort(void);
void Scr_SetLoading(int loading);
void Scr_InitSystem(uint32_t system, uint32_t time);
void Scr_AllocGameVariable(void);

/* Save and load */
void Scr_GetChecksum(uint32_t checksum[3]);
qboolean Scr_HasSourceFiles(void);
void Scr_SaveSource(script_source_io_fn_t writeData);
void Scr_LoadSource(script_source_io_fn_t readData);
void Scr_SkipSource(script_source_io_fn_t readData);
void Scr_SavePre(void *file);
void Scr_SavePost(void *file);
void Scr_SaveShutdown(void);
void Scr_LoadPre(void *file, int scriptRunning);
void Scr_LoadShutdown(void);
qboolean Scr_LoadScript(const char *scriptName);

/* Animation */
XAnim *Scr_FindAnimTree(const char *treeName);
void Scr_FindAnim(const char *treeName, const char *animName, scr_anim_t *outAnim);
uint32_t Scr_GetFunctionHandle(const char *scriptName, const char *labelName);

/* Threads and strings */
void Scr_FreeThread(uint16_t threadId);
uint16_t Scr_ConvertThreadToSave(uint16_t threadId);
uint16_t Scr_ConvertThreadFromLoad(uint16_t threadId);
void Scr_SetString(uint16_t *slot, uint16_t value);
uint16_t Scr_AllocString(const char *value, int user);
void Scr_NotifyNum(int32_t entityNum, int32_t classnum, uint16_t event, uint32_t paramCount);
void Scr_NotifyId(uint16_t objectId, uint16_t event, uint32_t paramCount);
const char *SL_ConvertToString(uint16_t stringId);
uint16_t SL_GetString(const char *value, uint8_t user);
uint16_t SL_GetLowercaseString(const char *value, uint8_t user);
uint16_t SL_FindLowercaseString(const char *value);
uint16_t Scr_CreateCanonicalFilename(const char *filename);
void Scr_SetTime(uint32_t time);
void Scr_RunCurrentThreads(void);
void Scr_ResetTimeout(void);
uint32_t Scr_GetAnimsIndex(XAnim *anims);
XAnim *Scr_GetAnims(uint32_t animsIndex);
void *MT_Alloc(size_t size, int tag);
void MT_Free(void *ptr, size_t size);

/* Module handshake: copies the engine imports, publishes the module exports. */
script_callback_fn_t *Scr_FarHook(script_callback_fn_t *engineCallbacks);

/* The five export callbacks each module publishes through Scr_FarHook. */
script_function_callback_t Scr_GetFunction(const char **name, int *developerOnly);
script_method_callback_t Scr_GetMethod(const char **name, int *developerOnly);
void Scr_SetObjectField(int classnum, int objectNum, int fieldIndex);
void Scr_GetObjectField(int classnum, int objectNum, int fieldIndex);
void *Scr_LoadRead(uint32_t size);

#endif
