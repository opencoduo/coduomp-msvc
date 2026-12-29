#ifndef SCRIPT_SERIALIZATION_H
#define SCRIPT_SERIALIZATION_H

#include "script_value.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif


/* Variable whose value is the script language's special `anim` array. */

void WriteByte(uint8_t value);
uint8_t ReadByte(void);
void WriteShort(uint16_t value);
uint16_t ReadShort(void);
void WriteString(uint16_t stringValue);
uint16_t ReadString(void);
void WriteFloat(float value);
float ReadFloat(void);

void SafeWriteString(uint16_t string);
uint16_t SafeReadString(void);
void WriteVector(const vec3_t vector);
uintptr_t ReadVector(void);
void WriteInt(int32_t value);
int32_t ReadInt(void);
void WriteCodepos(const uint8_t *codePos);
script_codepos_t ReadCodepos(void);
void WriteId(uint16_t object);
uint16_t ReadId(void);
/* Mac WriteBuffer__FPci / ReadBuffer__FPci. */
void WriteBuffer(char *data, int size);
void ReadBuffer(char *data, int size);
void WriteStack(VariableStackBuffer *stackBuf);
VariableStackBuffer *ReadStack(void);

void AddSaveStack(VariableStackBuffer *stackValue);
void ScriptSave_PrepareValue(unsigned char type, VariableUnion u);
void ScriptSave_PrepareValueObjectRefs(VariableValue *value);
void DoSaveEntryInternal(unsigned char type, VariableUnion u);
/* C++-only declaration: the Mac __F name gives `bool` parameters; C units never call it. */
#ifdef __cplusplus
void DoSaveEntry(const VariableValue *value, uint32_t name, bool bArray);
#endif
void DoLoadEntryInternal(VariableValue *value);
uint32_t DoLoadEntry(VariableValue *value);
void AddSaveObject(uint16_t object);
void DoSaveObjectInfo(uint16_t object);
void DoLoadObjectInfo(uint16_t object);
void WriteGameEntry(void);
void ReadGameEntry(void);

void Scr_SavePre(void *file);
void Scr_SavePost(void);
void Scr_SaveShutdown(void);
void Scr_LoadPre(void);
void Scr_LoadShutdown(void);
uint16_t Scr_ConvertThreadToSave(uint16_t thread);
uint16_t Scr_ConvertThreadFromLoad(uint16_t objectId);
void *CODUO_SCRIPT_CDECL Scr_LoadRead(uint32_t size);

#ifdef __cplusplus
}
#endif

#endif
