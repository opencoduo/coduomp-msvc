#ifndef SHARED_SCRIPT_COMPILE_LOAD_H
#define SHARED_SCRIPT_COMPILE_LOAD_H

#include "script_compile_types.h"
#include "qcommon/script_runtime_types.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern uint16_t script_currentFunctionRoot;
extern int32_t script_pendingLoadCount;
extern scr_script_load_record_t *script_precacheScriptList;

unsigned char Scr_IsIdentifier(const char *token);
uint32_t Scr_GetFunctionHandle(const char *scriptName,
                               const char *functionName);
void Scr_BeginLoadScripts(void);
void Scr_BeginLoadAnimTrees(void);
void ScriptImport_ParseSource(char *source, sval_u *parseData);
qboolean Scr_LoadScript(const char *filename);
void Scr_EndLoadScripts(void);
void Scr_PrecacheAnimTrees(script_anim_tree_alloc_t allocCallback);
void Scr_EndLoadAnimTrees(void);
void Scr_FreeScripts(void);

void EmitThreadInternal(sval_u val, sval_u sourcePos);
void EmitNormalThread(sval_u val, sval_u sourcePos);
void EmitDeveloperThread(sval_u val, sval_u sourcePos);
void EmitThread(sval_u val, sval_u sourcePos);
void EmitThreadList(sval_u val);
void ScriptCompile(sval_u val, uint16_t fileId);
int32_t yyparse(void);

#ifdef __cplusplus
}
#endif

#endif
