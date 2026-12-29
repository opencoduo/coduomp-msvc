#ifndef SCRIPT_VALUE_H
#define SCRIPT_VALUE_H

#include "qcommon/q_vector_types.h"
#include "qcommon/script_runtime_types.h"
#include "qcommon/script_types.h"

#include <stdint.h>

#ifdef __cplusplus
#include "script_error_exception.hpp"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* VM state run: retail 0x00b6ac80..0x00b6acdb, five objects: scrVmPubHead,
 * script_levelObject 0x00b6ac8c, scrVmPub, script_animObject 0x00b6accc
 * and scrVmPubPost.  The two handles are standalone globals (see below).  The
 * 16-bit pause-array id is read with dword loads (VM_Terminate 0x0048ddca,
 * KillThread, VM_Notify); an animArrayHandle store is reloaded as a dword
 * (Scr_AllocGameVariable 0x004882cd..0x004882d3).  The value stack,
 * gameHandle 0x00b6ab70, the
 * memset frame-backup table 0x00b6ab78, the parameter count 0x00b6abf8 and
 * the call-stack code positions 0x00b6ac00 stay separate objects: stores
 * through value-stack pointers never force a reload of valueStackTop
 * (Scr_AddInt 0x00490670), and an indexed store into the code-position
 * array keeps callStackDepth in a register (VM_ExecuteThread
 * 0x0048f22b..0x0048f238, VM_Resume 0x0048ecac..0x0048ecf3). */
/* 0x00b6ac80..0x00b6ac8b; script_levelObject follows at 0x00b6ac8c. */
typedef struct scrVmPubHead_s {
    const char *errorSource;                              /* 0x00 */
    script_variable_type_t coerceLeftType;                /* 0x04 */
#ifdef __cplusplus
    ScriptErrorClass errorObject;                         /* 0x08: the thrown object */
#else
    uint8_t errorObject;                                  /* 0x08: thrown ScriptErrorClass byte */
#endif
    uint8_t field_09[3];
} scrVmPubHead_t;

/* 0x00b6ac90..0x00b6accb; script_animObject follows at 0x00b6accc. */
typedef struct scrVmPub_s {
    VariableValue *valueStackTop;                         /* 0x00 (0x00b6ac90) */
    const char *errorMessage;                             /* 0x04 */
    uint16_t pauseArrayHandle;                            /* 0x08 */
    uint16_t field_0a;
    uint8_t frameBackupOpcode[SCRIPT_CALL_STACK_COUNT];   /* 0x0c */
    uint8_t forceErrorReport;                             /* 0x2c */
    uint8_t field_2d[3];
    script_variable_type_t coerceRightType;               /* 0x30 */
    uint32_t loopWatchdogTick;                            /* 0x34 */
    int32_t callStackDepth;                               /* 0x38 */
} scrVmPub_t;

/* 0x00b6acd0..0x00b6acdb. */
typedef struct scrVmPubTail_s {
    int32_t loopWatchdogWarningFlag;                      /* 0x00 (0x00b6acd0) */
    uint32_t valueStackDepth;                             /* 0x04 */
    int32_t errorParameterIndex;                          /* 0x08 */
} scrVmPubTail_t;

/* Script variable state object: retail 0x0389fe48..0x0389fe4f.  Its 16-bit
 * handles are read with dword loads (VM_SetTime 0x0048f690 timeArrayHandle,
 * GetVariableField 0x00484455 tempValueHandle).  The neighbouring checksum
 * 0x0389fe44 and class-map roots 0x0389fe3c/0x0389fe40 show the same dword
 * reads and probably belong to this object as well; they stay separate here
 * until their compiler/usage users move with them. */
typedef struct scrVarPub_s {
    uint16_t timeArrayHandle;                             /* 0x00 */
    uint16_t field_02;
    uint16_t tempValueHandle;                             /* 0x04 */
    uint8_t runtimeActive;                                /* 0x06 */
    uint8_t field_07;
} scrVarPub_t;

extern scrVarPub_t scrVarPub;

/* Script variable globals: retail 0x00a66b48..0x00a66b5b, directly after the
 * string hash table.  The 16-bit saved-object count is read with a dword load
 * (Scr_SavePost 0x004875e7), so it opens a larger object; the save id map,
 * entity class-map records and import field buffer fill the rest of the run
 * (Scr_LoadPre 0x004878e6/0x004878f2, Scr_SetClassMap 0x00484f55/0x00484f65,
 * Scr_AddFields 0x00488044).  The load object map 0x00a66b5c and the load
 * cursor 0x00a66b60 are separate globals (script_serialization.c). */
typedef struct scrVarGlob_s {
    uint16_t savedObjectCount;                            /* 0x00 */
    uint16_t field_02;
    uint16_t *variableToObjectId;                         /* 0x04 */
    uint32_t entityTypeUsageCount;                        /* 0x08 */
    script_class_map_entry_t *entityTypeUsageRecords;     /* 0x0c */
    uint8_t *importFieldBuffer;                           /* 0x10 */
} scrVarGlob_t;

extern scrVarGlob_t scrVarGlob;
extern uint16_t script_gameObject;
/* Level and anim-array handles: standalone 16-bit globals at retail 0x00b6ac8c
 * and 0x00b6accc, between the scrVmPub pieces.  Retail stores both only with
 * word stores, and loads them as dwords where only the low half is used
 * (VM_Execute GET_LEVEL 0x00489385 `mov ecx,dword [0xb6ac8c]`): c2 widens such
 * loads for a standalone global, as for script_gameObject 0x00b6ab70, but not
 * for a struct member. */
extern uint16_t script_levelObject;
extern uint16_t script_animObject;
extern script_codepos_t script_vmFrameBackup[SCRIPT_CALL_STACK_COUNT];

extern VariableValue *script_stackTop;
extern uint32_t script_currentTimeKey;
extern VariableValue script_valueStack[SCRIPT_VALUE_STACK_COUNT];
extern uint32_t script_vmParamNum;
extern script_codepos_t script_returnStack[SCRIPT_CALL_STACK_COUNT];
extern scrVmPubHead_t scrVmPubHead;
extern scrVmPub_t scrVmPub;
extern scrVmPubTail_t scrVmPubPost;

extern uint8_t *script_vectorPool;
extern uint8_t *script_codeBase;

float *AllocVector(void);
float *AllocVectorCopy(const vec3_t value);
void AddRefToVector(const float *vector);
void RemoveRefToVector(const float *vector);

void AddRefToValueOfType(script_variable_type_t type, VariableUnion value);
void AddRefToValue(const VariableValue *value);
void RemoveRefToValueOfType(script_variable_type_t type,
                            VariableUnion value);
void RemoveRefToValue(VariableValue *value);

uint16_t VM_ConcatenateStrings(const VariableValue values[2]);
void GetSizeValue(VariableValue *value);
uint16_t CastFieldObject(VariableValue *value);
void EvalArray(VariableValue *index, VariableValue *container);
uint16_t FindArrayVariableByValue(uint16_t handle,
                                  VariableValue values[2]);
uint16_t EvalArrayRef(uint16_t handle, VariableValue values[2]);
void ClearArray(uint16_t handle, VariableValue values[2]);

void CastVector2(VariableValue values[3]);
void ClearVector(VariableValue values[3]);
void UnmatchingTypesError(VariableValue *left,
                                        VariableValue *right);
unsigned char CastWeakerPair(VariableValue *left,
                                     VariableValue *right);
unsigned char CastWeakerPairValues(VariableValue values[2]);
unsigned char CheckEquality(VariableValue *left, VariableValue *right);
unsigned char ScriptRuntime_StringStartsWithZeroLiteral(const char *s);
unsigned char CastBool(VariableValue *value);
unsigned char CastInt(VariableValue *value);
unsigned char CastFloat(VariableValue *value);
unsigned char CastString(VariableValue *value);
unsigned char CastIString(VariableValue *value);
unsigned char CastVector(VariableValue *value);
unsigned char CastPointer(VariableValue *value);

qboolean Scr_GetBool(uint32_t index);
int32_t Scr_GetInt(uint32_t index);
float Scr_GetFloat(uint32_t index);
const char *Scr_GetString(uint32_t index);
uint16_t Scr_GetConstString(uint32_t index);
const char *Scr_GetDebugString(uint32_t index);
const char *Scr_GetIString(uint32_t index);
uint16_t Scr_GetConstIString(uint32_t index);
void Scr_GetVector(uint32_t index, vec3_t vector);
uint32_t Scr_GetFunc(uint32_t index);
uint32_t Scr_GetEntityNum(uint32_t index, int32_t *classNum);
script_variable_type_t Scr_GetType(uint32_t index);
script_variable_type_t Scr_GetPointerType(uint32_t index);

void IncInParam(void);
void Scr_AddBool(qboolean value);
void Scr_AddInt(int32_t value);
void Scr_AddFloat(float value);
void Scr_AddAnim(uint32_t value);
void Scr_AddUndefined(void);
void Scr_AddObject(uint16_t object);
void Scr_AddEntityNum(int32_t entityNum, int32_t classNum);
void Scr_AddStruct(void);
void Scr_AddString(const char *value);
void Scr_AddIString(const char *value);
void Scr_AddConstString(uint16_t value);
void Scr_AddVector(const vec3_t vector);
void Scr_MakeArray(void);
void Scr_AddArray(void);
void Scr_AddArrayStringIndexed(uint16_t name);

scr_anim_t Scr_GetAnim(uint32_t index, XAnimTree *runtimeTree);
XAnim *Scr_GetAnimTree(uint32_t index);
uint32_t CODUO_SCRIPT_CDECL Scr_GetAnimsIndex(XAnim *tree);
XAnim *Scr_GetAnims(uint32_t treeIndex);

void Scr_SetTime(uint32_t time);
void Scr_SetDynamicEntityField(int32_t entityNum, int32_t classNum,
                               uint16_t fieldName);
void Scr_Error(const char *message);
void Scr_TerminalError(const char *message);
void Scr_ErrorWithDialogMessage(const char *message, const char *source);
void Scr_ParamError(int32_t index, const char *message);
void Scr_ObjectError(const char *message);
qboolean Scr_IsSystemActive(qboolean unused);
uint32_t Scr_GetNumParam(void);
void Scr_RunCurrentThreads(void);
void Scr_ResetTimeout(void);

#ifdef __cplusplus
}
#endif

#endif
