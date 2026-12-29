/*
 * Retail game g_syscalls translation unit (0x2004f240..0x20050110): functions in
 * retail address order.
 */
#include <stdint.h>
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "recovered_game.h"
#include "g_public.h"
#include "game_globals.h"
#include "g_syscalls.h"
#include "game_functions.h"
#include "scr_vm.h"
#include "level_locals.h"

/* ---- declarations of the former server_main.c ---- */
/*
 * Global syscall function pointer.
 * Set by dllEntry during module initialization.
 * Used by all trap_* functions to call into the engine.
 */
#define GAME_SYSCALL_UNINITIALIZED ((game_syscall_t)-1)


/* ------------------------------------------------------------------ */
/*  Forward declarations for vmMain targets not in headers             */
/* ------------------------------------------------------------------ */

#define ENTITY_TEAM_SLAVE_FLAG 0x00000004u
#define FUNC_TRAMCAR_TEAMMASTER_SPAWNFLAG 0x00000008u
#define CVAR_NOTIFY_UNRELIABLE 0
#define UI_CVAR_BUFFER_SIZE 256
#define GAMETYPE_DEFAULT "dm"
#define GAME_LOG_DISPLAY_NAME "CoD:United Offensive"
#define GAME_LOG_DISPLAY_DATE "Dec 21 2004"
/* rodata 0xa1100: "e \"GAME_SERVER\x15: %s \x14GAME_CHANGEDTO\x15 %s\"" -
 * the marker before GAME_CHANGEDTO is 0x14, not 0x15. */
#define CVAR_CHANGE_COMMAND "e \"GAME_SERVER\x15: %s \x14GAME_CHANGEDTO\x15 %s\""
#define INITIAL_WINNER_CONFIGSTRING_VALUE "0"
#define CG_ATMOS_DEFAULT "-1"

enum {
    SERVERINFO_BUFFER_SIZE = 1024,
    INITIAL_RESERVED_ENTITY_COUNT =
        PLAYER_CLONE_ENTITYNUM_BASE + PLAYER_CLONE_COUNT
};

/* ---- declarations of the former syscall_veneers.c ---- */
#define TRAP_SAVE_EBX() ((void)0)
#define TRAP_RESTORE_EBX() ((void)0)

/*
 * The Linux engine syscall callback does not provide a useful C prototype to
 * this module and has been observed clobbering i386 PIC's GOT base register.
 * Preserve ebx around the callback so recovered Linux PIC code can safely
 * touch globals, string literals, and PLT entries after any trap. Win32 uses
 * its normal callee-saved ebx convention; pushing here would overlap GCC's
 * outgoing syscall-argument area.
 */
#define TrapCall g_syscall



game_syscall_t g_syscall = GAME_SYSCALL_UNINITIALIZED;  /* DAT_000be908 */
#pragma optimize("p", on)

/* ------------------------------------------------------------------ */
/*  0x7389c  dllEntry                                                 */
/* ------------------------------------------------------------------ */

/*
 * Module entry point called by the engine during initialization.
 * Stores the syscall function pointer for later use by trap_* functions.
 */
void dllEntry(game_syscall_t syscallPtr)
{
    g_syscall = syscallPtr;
}
#pragma optimize("", on)

/* Maintained helper name; the original bit-conversion body is at RVA 0x4f250. */
static float game_compat_trap_return_float(intptr_t value)
{
    union { float floating; uint32_t integer; } bits;
    bits.integer = (uint32_t)value;
    return bits.floating;
}

/* Maintained helper name; the original bit-conversion body is at RVA 0x4f260. */
static uint32_t game_compat_trap_pass_float(float value)
{
    union { float floating; uint32_t integer; } bits;
    bits.floating = value;
    return bits.integer;
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_Printf(const char *message)
{
    TrapCall(SYSCALL_PRINTF, message);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_Error(const char *message)
{
    TrapCall(SYSCALL_ERROR, message);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_Error_Localized(const char *message)
{
    TrapCall(SYSCALL_ERROR_LOCALIZED, message);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_Milliseconds(void)
{
    return (int)TrapCall(SYSCALL_MILLISECONDS);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_Argc(void)
{
    return (int)TrapCall(SYSCALL_ARGC);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_Argv(int arg, char *buffer, int bufferLength)
{
    TrapCall(SYSCALL_ARGV, arg, buffer, bufferLength);
}

/* Original trap veneer; host callback adaptation is documented above. */
void *trap_Hunk_AllocInternal(size_t size)
{
    return (void *)TrapCall(SYSCALL_HUNK_ALLOC, size);
}

/* Original trap veneer; host callback adaptation is documented above. */
void *trap_Hunk_AllocLowInternal(size_t size)
{
    return (void *)TrapCall(SYSCALL_HUNK_ALLOC_LOW, size);
}

/* Original trap veneer; host callback adaptation is documented above. */
void *trap_Hunk_AllocAlignInternal(size_t size, int alignment)
{
    return (void *)TrapCall(SYSCALL_HUNK_ALLOC_ALIGN, size,
                                            alignment);
}

/* Original trap veneer; host callback adaptation is documented above. */
void *trap_Hunk_AllocLowAlignInternal(size_t size, int alignment)
{
    return (void *)TrapCall(SYSCALL_HUNK_ALLOC_LOW_ALIGN,
                                            size, alignment);
}

/* Original trap veneer; host callback adaptation is documented above. */
void *trap_Hunk_AllocateTempMemoryInternal(size_t size)
{
    return (void *)TrapCall(SYSCALL_HUNK_ALLOC_TEMP, size);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_Hunk_FreeTempMemoryInternal(void *ptr)
{
    TrapCall(SYSCALL_HUNK_FREE_TEMP, ptr);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_FS_FOpenFile(const char *path, int *handle, fsMode_t mode)
{
    return (int)TrapCall(SYSCALL_FS_FOPEN_FILE, path, handle, mode);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_FS_Read(void *buffer, int length, int handle)
{
    TrapCall(SYSCALL_FS_READ, buffer, length, handle);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_FS_Write(const void *buffer, int length, int handle)
{
    TrapCall(SYSCALL_FS_WRITE, buffer, length, handle);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_FS_Rename(const char *from, const char *to)
{
    TrapCall(SYSCALL_FS_RENAME, from, to);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_FS_FCloseFile(int handle)
{
    TrapCall(SYSCALL_FS_FCLOSE_FILE, handle);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_FS_GetFileList(const char *path, const char *extension,
                        char *listBuffer, int bufferSize)
{
    return (int)TrapCall(SYSCALL_FS_GET_FILE_LIST, path, extension,
                              listBuffer, bufferSize);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_MapExists(const char *mapName)
{
    return (int)TrapCall(SYSCALL_MAP_EXISTS, mapName);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_SendConsoleCommand(int executionTime, const char *text)
{
    TrapCall(SYSCALL_SEND_CONSOLE_COMMAND, executionTime, text);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_Cvar_Register(vmCvar_t *cvar, const char *name, const char *value,
                        int flags)
{
    TrapCall(SYSCALL_CVAR_REGISTER, cvar, name, value, flags);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_Cvar_Update(vmCvar_t *cvar)
{
    TrapCall(SYSCALL_CVAR_UPDATE, cvar);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_Cvar_Set(const char *name, const char *value)
{
    TrapCall(SYSCALL_CVAR_SET, name, value);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_Cvar_VariableIntegerValue(const char *name)
{
    return (int)TrapCall(SYSCALL_CVAR_VARIABLE_INTEGER_VALUE, name);
}

/* Original trap veneer; host callback adaptation is documented above. */
float trap_Cvar_VariableValue(const char *name)
{
    float value;

    TrapCall(SYSCALL_CVAR_VARIABLE_VALUE, name, &value);
    return value;
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_Cvar_VariableStringBuffer(const char *name, char *buffer, int size)
{
    TrapCall(SYSCALL_CVAR_VARIABLE_STRING_BUFFER, name, buffer, size);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_LocateGameData(gentity_t *gEnts, int numGEntities,
                         int sizeofGEntity, playerState_t *clients,
                         int sizeofClient)
{
    TrapCall(SYSCALL_LOCATE_GAME_DATA, gEnts, numGEntities,
                  sizeofGEntity, clients, sizeofClient);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_GetGuid(int clientNum)
{
    return (int)TrapCall(SYSCALL_GET_GUID, clientNum);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_DropClient(int clientNum, const char *reason)
{
    TrapCall(SYSCALL_DROP_CLIENT, clientNum, reason);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_SendServerCommand(int clientNum, int reliable, const char *command)
{
    TrapCall(SYSCALL_SEND_SERVER_COMMAND, clientNum, reliable, command);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_SetConfigstring(int index, const char *value)
{
    TrapCall(SYSCALL_SET_CONFIGSTRING, index, value);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_GetConfigstring(int index, char *buffer, int bufferLength)
{
    TrapCall(SYSCALL_GET_CONFIGSTRING, index, buffer, bufferLength);
}

/* Original trap veneer; host callback adaptation is documented above. */
const char *trap_GetConfigstringConst(int index)
{
    return (const char *)TrapCall(
        SYSCALL_GET_CONFIGSTRING_CONST, index);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_IsLocalClient(int clientNum)
{
    return (int)TrapCall(SYSCALL_IS_LOCAL_CLIENT, clientNum);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_GetClientPing(int clientNum)
{
    return (int)TrapCall(SYSCALL_GET_CLIENT_PING, clientNum);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_GetUserinfo(int clientNum, char *buffer, int bufferSize)
{
    TrapCall(SYSCALL_GET_USERINFO, clientNum, buffer, bufferSize);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_SetUserinfo(int clientNum, const char *info)
{
    TrapCall(SYSCALL_SET_USERINFO, clientNum, info);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_GetServerinfo(char *buffer, int bufferSize)
{
    TrapCall(SYSCALL_GET_SERVERINFO, buffer, bufferSize);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_SetBrushModel(gentity_t *ent)
{
    TrapCall(SYSCALL_SET_BRUSH_MODEL, ent);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_Trace(trace_t *trace, const float *start, const float *mins,
                const float *maxs, const float *end, int passEntityNum,
                int contentMask)
{
    TrapCall(SYSCALL_TRACE, trace, start, mins, maxs, end,
                  passEntityNum, contentMask);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_TraceCapsule(trace_t *trace, const float *start, const float *mins,
                       const float *maxs, const float *end, int passEntityNum,
                       int contentMask)
{
    TrapCall(SYSCALL_TRACE_CAPSULE, trace, start, mins, maxs, end,
                  passEntityNum, contentMask);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_SightTrace(int32_t *traceResult, const float *start, const float *mins,
                     const float *maxs, const float *end, int passEntityNum,
                     int passOwnerNum, int contentMask)
{
    TrapCall(SYSCALL_SIGHT_TRACE, traceResult, start, mins, maxs, end,
             passEntityNum, passOwnerNum, contentMask);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_SightTraceCapsule(int32_t *traceResult, const float *start, const float *mins,
                            const float *maxs, const float *end,
                            int passEntityNum, int passOwnerNum, int contentMask)
{
    TrapCall(SYSCALL_SIGHT_TRACE_CAPSULE, traceResult, start, mins, maxs, end,
             passEntityNum, passOwnerNum, contentMask);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_SightTraceToEntity(const float *start, const float *mins,
                            const float *maxs, const float *end, int entityNum,
                            int contentMask)
{
    return (int)TrapCall(SYSCALL_SIGHT_TRACE_TO_ENTITY, start, mins,
                         maxs, end, entityNum, contentMask);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_CM_BoxTrace(trace_t *trace, const float *start, const float *end,
                      const float *mins, const float *maxs, int model,
                      int brushMask)
{
    TrapCall(SYSCALL_CM_BOX_TRACE, trace, start, end, mins, maxs, model,
                  brushMask);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_CM_CapsuleTrace(trace_t *trace, const float *start, const float *end,
                          const float *mins, const float *maxs, int model,
                          int brushMask)
{
    TrapCall(SYSCALL_CM_CAPSULE_TRACE, trace, start, end, mins, maxs,
                  model, brushMask);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_CM_BoxSightTrace(const float *start, const float *end,
                          const float *mins, const float *maxs, int model,
                          int brushMask)
{
    return (int)TrapCall(SYSCALL_CM_BOX_SIGHT_TRACE, start, end, mins,
                              maxs, model, brushMask);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_CM_CapsuleSightTrace(const float *start, const float *end,
                              const float *mins, const float *maxs, int model,
                              int brushMask)
{
    return (int)TrapCall(SYSCALL_CM_CAPSULE_SIGHT_TRACE, start, end,
                              mins, maxs, model, brushMask);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_LocationalTrace(trace_t *trace, const float *start, const float *end,
                          int passEntityNum, int contentMask,
                          const void *priorityMap)
{
    TrapCall(SYSCALL_LOCATIONAL_TRACE, trace, start, end,
                  passEntityNum, contentMask, priorityMap);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_PointContents(const float *point, int passEntityNum, int contentMask)
{
    return (int)TrapCall(SYSCALL_POINT_CONTENTS, point, passEntityNum,
                              contentMask);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_InPVS(const float *p1, const float *p2)
{
    return (qboolean)TrapCall(SYSCALL_IN_PVS, p1, p2);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_InPVSIgnorePortals(const float *p1, const float *p2)
{
    return (qboolean)TrapCall(SYSCALL_IN_PVS_IGNORE_PORTALS, p1, p2);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_InSnapshot(const float *origin, int entityNum)
{
    return (int)TrapCall(SYSCALL_IN_SNAPSHOT, origin, entityNum);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_AdjustAreaPortalState(gentity_t *ent, qboolean open)
{
    TrapCall(SYSCALL_ADJUST_AREA_PORTAL_STATE, ent, (int)open);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_AreasConnected(int area1, int area2)
{
    return (qboolean)TrapCall(SYSCALL_AREAS_CONNECTED, area1, area2);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_LinkEntity(gentity_t *ent)
{
    TrapCall(SYSCALL_LINK_ENTITY, ent);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_UnlinkEntity(gentity_t *ent)
{
    TrapCall(SYSCALL_UNLINK_ENTITY, ent);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_EntitiesInBox(const float *mins, const float *maxs, int *entityList,
                       int maxcount, int contentMask)
{
    return (int)TrapCall(SYSCALL_ENTITIES_IN_BOX, mins, maxs,
                              entityList, maxcount, contentMask);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_EntityContact(const float *mins, const float *maxs, gentity_t *ent)
{
    return (qboolean)TrapCall(SYSCALL_ENTITY_CONTACT, mins, maxs, ent);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_EntityContactCapsule(const float *mins, const float *maxs,
                                   gentity_t *ent)
{
    return (qboolean)TrapCall(SYSCALL_ENTITY_CONTACT_CAPSULE, mins,
                                   maxs, ent);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_GetUsercmd(int clientNum, usercmd_t *command)
{
    TrapCall(SYSCALL_GET_USERCMD, clientNum, command);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_GetEntityToken(char *buffer, int bufferSize)
{
    return (qboolean)TrapCall(SYSCALL_GET_ENTITY_TOKEN, buffer,
                                   bufferSize);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_AddDebugString(const float *origin, const float *color, float scale,
                         const char *text)
{
    TrapCall(SYSCALL_ADD_DEBUG_STRING, origin, color,
                  game_compat_trap_pass_float(scale), text);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_AddDebugLine(const float *start, const float *end,
                       const float *color, int depthTest, int duration)
{
    TrapCall(SYSCALL_ADD_DEBUG_LINE, start, end, color, depthTest,
                  duration);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_SetArchive(qboolean enabled)
{
    TrapCall(SYSCALL_SET_ARCHIVE, (int)enabled);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_RealTime(qtime_t *qtime)
{
    TrapCall(SYSCALL_REAL_TIME, qtime);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_SnapVector(float *vec)
{
    TrapCall(SYSCALL_SNAP_VECTOR, vec);
}

/* Original trap veneer; host callback adaptation is documented above. */
const char *trap_Com_SoundAliasString(const char *name)
{
    return (const char *)TrapCall(
        SYSCALL_COM_SOUND_ALIAS_STRING, name);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_Com_PickSoundAlias(const char *name, void *alias)
{
    TrapCall(SYSCALL_COM_PICK_SOUND_ALIAS, name, alias);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_Com_SoundAliasIndex(const snd_alias_t *alias)
{
    return (int)TrapCall(SYSCALL_COM_SOUND_ALIAS_INDEX, alias);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_SurfaceTypeFromName(const char *name)
{
    return (int)TrapCall(SYSCALL_SURFACE_TYPE_FROM_NAME, name);
}

/* Original trap veneer; host callback adaptation is documented above. */
const char *trap_SurfaceTypeToName(int surfaceType)
{
    return (const char *)TrapCall(
        SYSCALL_SURFACE_TYPE_TO_NAME, surfaceType);
}

/* Original trap veneer; host callback adaptation is documented above. */
void *trap_Z_MallocInternal(size_t size)
{
    return (void *)TrapCall(SYSCALL_Z_MALLOC, size);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_Z_FreeInternal(void *ptr)
{
    TrapCall(SYSCALL_Z_FREE, ptr);
}

/* Original trap veneer; host callback adaptation is documented above. */
gentity_t *trap_AddTestClient(void)
{
    const int entityNum = (int)TrapCall(SYSCALL_ADD_TEST_CLIENT);

    if (entityNum >= 0) {
        return &level.gentities[entityNum];
    }

    return NULL;
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_GetArchivedClientInfo(int clientNum, int32_t *archiveTime,
                               playerState_t *playerState,
                               clientState_t *meta)
{
    return (int)TrapCall(SYSCALL_GET_ARCHIVED_CLIENT_INFO, clientNum,
                         archiveTime, playerState, meta);
}

/* Original trap veneer; host callback adaptation is documented above. */
XAnimTree *trap_XAnimCreateTree(XAnim *anims)
{
    return (XAnimTree *)TrapCall(SYSCALL_XANIM_CREATE_TREE, anims);
}

/* Original trap veneer; host callback adaptation is documented above. */
XAnimTree *trap_XAnimCreateSmallTree(XAnim *anims)
{
    return (XAnimTree *)TrapCall(SYSCALL_XANIM_CREATE_SMALL_TREE, anims);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimFreeSmallTree(XAnimTree *tree)
{
    TrapCall(SYSCALL_XANIM_FREE_SMALL_TREE, tree);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_XModelExists(const char *modelName)
{
    return (qboolean)TrapCall(SYSCALL_XMODEL_EXISTS, modelName);
}

/* Original trap veneer; host callback adaptation is documented above. */
XModel *trap_XModelGet(const char *modelName)
{
    return (XModel *)TrapCall(SYSCALL_XMODEL_GET,
                                                      modelName);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_DObjCreate(DObjModel *models, uint16_t modelCount, XAnimTree *tree,
                     int entityNum, uint16_t gameId)
{
    TrapCall(SYSCALL_DOBJ_CREATE, models, (unsigned int)modelCount, tree,
             entityNum, (unsigned int)gameId);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_SafeDObjFree(int entityNum, qboolean freeAll)
{
    TrapCall(SYSCALL_SAFE_DOBJ_FREE, entityNum, (int)freeAll);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_DObjExists(gentity_t *ent)
{
    return (qboolean)TrapCall(SYSCALL_DOBJ_EXISTS,
                                   ent->s.number);
}

/* Original trap veneer; host callback adaptation is documented above. */
/* Native64 support: this is a runtime-tree pointer in the recovered engine; i386 carried the same value in one 32-bit slot. */
XAnim *trap_XAnimGetAnims(XAnimTree *tree)
{
    return (XAnim *)TrapCall(SYSCALL_XANIM_GET_ANIMS, tree);
}

/* Original trap veneer; host callback adaptation is documented above. */
/* Windows returns the four-byte scr_anim_t in EAX; Linux uses a hidden result pointer. */
scr_anim_t trap_XAnimGetRoot(XAnimTree *tree)
{
    scr_anim_t anim;
    anim.animIndex = 0;
    anim.treeIndex = Scr_GetAnimsIndex(trap_XAnimGetAnims(tree));
    return anim;
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimClearTreeGoalWeights(XAnimTree *tree, scr_anim_t anim,
                                    float blendTime)
{
    TrapCall(SYSCALL_XANIM_CLEAR_TREE_GOAL_WEIGHTS, tree,
                  anim.animIndex, game_compat_trap_pass_float(blendTime));
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimClearGoalWeight(XAnimTree *tree, scr_anim_t anim, float blendTime)
{
    TrapCall(SYSCALL_XANIM_CLEAR_GOAL_WEIGHT, tree, anim.animIndex,
                  game_compat_trap_pass_float(blendTime));
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimClearTreeGoalWeightsStrict(XAnimTree *tree, scr_anim_t anim,
                                          float blendTime)
{
    TrapCall(SYSCALL_XANIM_CLEAR_TREE_GOAL_WEIGHTS_STRICT, tree,
                  anim.animIndex, game_compat_trap_pass_float(blendTime));
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimSetCompleteGoalWeightKnob(XAnimTree *tree, scr_anim_t anim,
                                         float weight, float blendTime,
                                         float rate, uint16_t notifyName,
                                         qboolean restart)
{
    TrapCall(SYSCALL_XANIM_SET_COMPLETE_GOAL_WEIGHT_KNOB, tree,
                  anim.animIndex, game_compat_trap_pass_float(weight),
                  game_compat_trap_pass_float(blendTime), game_compat_trap_pass_float(rate), notifyName,
                  (int)restart);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimSetCompleteGoalWeightKnobAll(XAnimTree *tree, scr_anim_t anim,
                                            scr_anim_t knob, float weight,
                                            float blendTime, float rate,
                                            uint16_t notifyName,
                                            qboolean restart)
{
    TrapCall(SYSCALL_XANIM_SET_COMPLETE_GOAL_WEIGHT_KNOB_ALL, tree,
                  anim.animIndex, knob.animIndex,
                  game_compat_trap_pass_float(weight), game_compat_trap_pass_float(blendTime),
                  game_compat_trap_pass_float(rate), notifyName, (int)restart);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimSetAnimRate(XAnimTree *tree, scr_anim_t anim, float rate)
{
    TrapCall(SYSCALL_XANIM_SET_ANIM_RATE, tree, anim.animIndex,
                  game_compat_trap_pass_float(rate));
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimSetTime(XAnimTree *tree, scr_anim_t anim, float time)
{
    TrapCall(SYSCALL_XANIM_SET_TIME, tree, anim.animIndex,
                  game_compat_trap_pass_float(time));
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimSetGoalWeightKnob(XAnimTree *tree, scr_anim_t anim, float weight,
                                 float blendTime, float rate,
                                 uint16_t notifyName, qboolean restart)
{
    TrapCall(SYSCALL_XANIM_SET_GOAL_WEIGHT_KNOB, tree,
                  anim.animIndex, game_compat_trap_pass_float(weight),
                  game_compat_trap_pass_float(blendTime), game_compat_trap_pass_float(rate), notifyName,
                  (int)restart);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimClearTree(XAnimTree *tree)
{
    TrapCall(SYSCALL_XANIM_CLEAR_TREE, tree);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_XAnimHasTime(scr_anim_t anim)
{
    return (qboolean)TrapCall(SYSCALL_XANIM_HAS_TIME,
                                   anim.treeIndex, anim.animIndex);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_XAnimIsPrimitive(scr_anim_t anim)
{
    return (qboolean)TrapCall(SYSCALL_XANIM_IS_PRIMITIVE,
                                   anim.treeIndex, anim.animIndex);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_XAnimGetLength(XAnim *anims, uint16_t animIndex)
{
    return (int)TrapCall(SYSCALL_XANIM_GET_LENGTH, anims, animIndex);
}

/* Original trap veneer; host callback adaptation is documented above. */
float trap_XAnimGetLengthSeconds(scr_anim_t anim)
{
    return game_compat_trap_return_float(TrapCall(SYSCALL_XANIM_GET_LENGTH_SECONDS,
                                         anim.treeIndex, anim.animIndex));
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimSetCompleteGoalWeight(XAnimTree *tree, scr_anim_t anim,
                                     float weight,
                                     float blendTime, float rate,
                                     uint16_t notifyName, qboolean restart)
{
    TrapCall(SYSCALL_XANIM_SET_COMPLETE_GOAL_WEIGHT, tree,
                  anim.animIndex, game_compat_trap_pass_float(weight),
                  game_compat_trap_pass_float(blendTime), game_compat_trap_pass_float(rate), notifyName,
                  (int)restart);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimSetGoalWeight(XAnimTree *tree, scr_anim_t anim, float weight,
                             float blendTime, float rate, uint16_t notifyName,
                             qboolean restart)
{
    TrapCall(SYSCALL_XANIM_SET_GOAL_WEIGHT, tree, anim.animIndex,
                  game_compat_trap_pass_float(weight), game_compat_trap_pass_float(blendTime),
                  game_compat_trap_pass_float(rate), notifyName, (int)restart);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimCalcAbsDelta(XAnimTree *tree, scr_anim_t anim,
                            float *rotationDelta,
                            float *moveDelta)
{
    TrapCall(SYSCALL_XANIM_CALC_ABS_DELTA, tree, anim.animIndex,
                  rotationDelta, moveDelta);
}

/* Original trap veneer; host callback adaptation is documented above. */
/* Native64 support: the fifth syscall slot is consumed by the recovered engine as an int32 selector, not a host pointer. */
void trap_XAnimCalcDelta(XAnimTree *tree, scr_anim_t anim, float *rotationDelta,
                         float *moveDelta, int weightSelector)
{
    TrapCall(SYSCALL_XANIM_CALC_DELTA, tree, anim.animIndex,
                  rotationDelta, moveDelta, weightSelector);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimGetRelDelta(scr_anim_t anim, float *rotationDelta,
                           float *moveDelta, float startTime, float endTime)
{
    TrapCall(SYSCALL_XANIM_GET_REL_DELTA, anim.treeIndex,
                  anim.animIndex, rotationDelta, moveDelta,
                  game_compat_trap_pass_float(startTime), game_compat_trap_pass_float(endTime));
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimGetAbsDelta(scr_anim_t anim, float *rotationDelta,
                           float *moveDelta, float time)
{
    TrapCall(SYSCALL_XANIM_GET_ABS_DELTA, anim.treeIndex,
                  anim.animIndex, rotationDelta, moveDelta,
                  game_compat_trap_pass_float(time));
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_XAnimIsLooped(scr_anim_t anim)
{
    return (qboolean)TrapCall(SYSCALL_XANIM_IS_LOOPED,
                                   anim.treeIndex, anim.animIndex);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_XAnimNotetrackExists(scr_anim_t anim, uint16_t notetrack)
{
    return (qboolean)TrapCall(SYSCALL_XANIM_NOTETRACK_EXISTS,
                                   anim.treeIndex, anim.animIndex,
                                   notetrack);
}

/* Original trap veneer; host callback adaptation is documented above. */
float trap_XAnimGetTime(XAnimTree *tree, scr_anim_t anim)
{
    return game_compat_trap_return_float(TrapCall(SYSCALL_XANIM_GET_TIME, tree,
                                         anim.animIndex));
}

/* Original trap veneer; host callback adaptation is documented above. */
float trap_XAnimGetWeight(XAnimTree *tree, scr_anim_t anim)
{
    return game_compat_trap_return_float(TrapCall(SYSCALL_XANIM_GET_WEIGHT, tree,
                                         anim.animIndex));
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_DObjDumpInfo(gentity_t *ent)
{
    TrapCall(SYSCALL_DOBJ_DUMP_INFO, ent->s.number);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_DObjCreateSkelForBone(gentity_t *ent, int boneIndex)
{
    return (qboolean)TrapCall(SYSCALL_DOBJ_CREATE_SKEL_FOR_BONE,
                                   ent->s.number, boneIndex);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_DObjCreateSkelForBones(gentity_t *ent, uint32_t *partBits)
{
    return (qboolean)TrapCall(SYSCALL_DOBJ_CREATE_SKEL_FOR_BONES,
                                   ent->s.number, partBits);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_DObjUpdateServerTime(gentity_t *ent, float serverTime, qboolean notify)
{
    return (int)TrapCall(SYSCALL_DOBJ_UPDATE_SERVER_TIME,
                         ent->s.number,
                         game_compat_trap_pass_float(serverTime),
                         (int)notify);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_DObjInitServerTime(gentity_t *ent, float serverTime)
{
    TrapCall(SYSCALL_DOBJ_INIT_SERVER_TIME, ent->s.number,
                  game_compat_trap_pass_float(serverTime));
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_DObjGetHierarchyBits(gentity_t *ent, int boneIndex,
                               uint32_t *partBits)
{
    TrapCall(SYSCALL_DOBJ_GET_HIERARCHY_BITS, ent->s.number,
                  boneIndex, partBits);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_DObjCalcAnim(gentity_t *ent, uint32_t *partBits)
{
    TrapCall(SYSCALL_DOBJ_CALC_ANIM, ent->s.number, partBits);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_DObjCalcSkel(gentity_t *ent, uint32_t *partBits)
{
    TrapCall(SYSCALL_DOBJ_CALC_SKEL, ent->s.number, partBits);
}

/* Original trap veneer; host callback adaptation is documented above. */
/* Native64 support: this is a runtime-tree pointer, not the packed 16:16 XAnim ref used by anim arguments. */
void trap_XAnimLoadAnimTree(XAnimTree *tree)
{
    TrapCall(SYSCALL_XANIM_LOAD_ANIM_TREE, tree);
}

/* Original trap veneer; host callback adaptation is documented above. */
/* Native64 support: this is a runtime-tree pointer, not the packed 16:16 XAnim ref used by anim arguments. */
void trap_XAnimSaveAnimTree(XAnimTree *tree)
{
    TrapCall(SYSCALL_XANIM_SAVE_ANIM_TREE, tree);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XAnimCloneAnimTree(XAnimTree *fromTree, XAnimTree *toTree)
{
    TrapCall(SYSCALL_XANIM_CLONE_ANIM_TREE, fromTree, toTree);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_DObjNumBones(gentity_t *ent)
{
    return (int)TrapCall(SYSCALL_DOBJ_NUM_BONES,
                              ent->s.number);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_DObjGetBoneIndex(gentity_t *ent, const char *tagName)
{
    return (int)TrapCall(SYSCALL_DOBJ_GET_BONE_INDEX,
                              ent->s.number, tagName);
}

/* Original trap veneer; host callback adaptation is documented above. */
float *trap_DObjGetMatrixArray(gentity_t *ent)
{
    return (float *)TrapCall(
        SYSCALL_DOBJ_GET_MATRIX_ARRAY, ent->s.number);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_DObjDisplayAnim(gentity_t *ent)
{
    TrapCall(SYSCALL_DOBJ_DISPLAY_ANIM, ent->s.number);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_XAnimHasFinished(XAnimTree *tree, scr_anim_t anim)
{
    return (qboolean)TrapCall(SYSCALL_XANIM_HAS_FINISHED, tree,
                                   anim.animIndex);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_XAnimGetNumChildren(scr_anim_t anim)
{
    return (int)TrapCall(SYSCALL_XANIM_GET_NUM_CHILDREN,
                              anim.treeIndex, anim.animIndex);
}

/* Original trap veneer; host callback adaptation is documented above. */
/* Windows returns the four-byte scr_anim_t in EAX; Linux uses a hidden result pointer. */
scr_anim_t trap_XAnimGetChildAt(scr_anim_t anim, int childIndex)
{
    anim.animIndex = (uint16_t)TrapCall(SYSCALL_XANIM_GET_CHILD_AT,
                                      anim.treeIndex, anim.animIndex, childIndex);
    return anim;
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_XModelNumBones(XModel *model)
{
    return (int)TrapCall(SYSCALL_XMODEL_NUM_BONES, model);
}

/* Original trap veneer; host callback adaptation is documented above. */
const uint16_t *trap_XModelGetBoneNames(XModel *model)
{
    return (const uint16_t *)TrapCall(
        SYSCALL_XMODEL_GET_BONE_NAMES, model);
}

/* Original trap veneer; host callback adaptation is documented above. */
DObjAnimMat *trap_DObjGetRotTransArray(gentity_t *ent)
{
    return (DObjAnimMat *)TrapCall(
        SYSCALL_DOBJ_GET_ROT_TRANS_ARRAY, ent->s.number);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_DObjSetRotTransIndex(gentity_t *ent, uint32_t *partBits,
                                   int boneIndex)
{
    return (qboolean)TrapCall(SYSCALL_DOBJ_SET_ROT_TRANS_INDEX,
                                   ent->s.number, partBits,
                                   boneIndex);
}

/* Original trap veneer; host callback adaptation is documented above. */
qboolean trap_DObjSetControlRotTransIndex(gentity_t *ent, uint32_t *partBits,
                                          int boneIndex)
{
    return (qboolean)TrapCall(SYSCALL_DOBJ_SET_CONTROL_ROT_TRANS_INDEX,
                                   ent->s.number, partBits,
                                   boneIndex);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_DObjGetBounds(gentity_t *ent, vec3_t mins, vec3_t maxs)
{
    TrapCall(SYSCALL_DOBJ_GET_BOUNDS, ent->s.number, mins,
                  maxs);
}

/* Original trap veneer; host callback adaptation is documented above. */
const char *trap_XAnimGetAnimName(scr_anim_t anim)
{
    return (const char *)TrapCall(
        SYSCALL_XANIM_GET_ANIM_NAME, anim.treeIndex, anim.animIndex);
}

/* Original trap veneer; host callback adaptation is documented above. */
XAnimTree *trap_DObjGetTree(gentity_t *ent)
{
    return (XAnimTree *)TrapCall(SYSCALL_DOBJ_GET_TREE,
                                 ent->s.number);
}

/* Original trap veneer; host callback adaptation is documented above. */
int trap_XAnimGetAnimTreeSize(XAnim *anims)
{
    return (int)TrapCall(SYSCALL_XANIM_GET_ANIM_TREE_SIZE, anims);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_XModelDebugBoxes(gentity_t *ent)
{
    TrapCall(SYSCALL_XMODEL_DEBUG_BOXES, ent->s.number);
}

/* Original trap veneer; host callback adaptation is documented above. */
weaponInfo_t **trap_GetWeaponInfoMemory(int bytes, int *alreadyLoaded)
{
    return (weaponInfo_t **)TrapCall(
        SYSCALL_GET_WEAPON_INFO_MEMORY, bytes, alreadyLoaded);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_FreeWeaponInfoMemory(int mode)
{
    TrapCall(SYSCALL_FREE_WEAPON_INFO_MEMORY, mode);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_FreeClientScriptPers(void)
{
    TrapCall(SYSCALL_FREE_CLIENT_SCRIPT_PERS);
}

/* Original trap veneer; host callback adaptation is documented above. */
void trap_ResetEntityParsePoint(void)
{
    TrapCall(SYSCALL_RESET_ENTITY_PARSE_POINT);
}
