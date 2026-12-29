#ifndef SHARED_SCRIPT_COMPILE_DEVELOPER_H
#define SHARED_SCRIPT_COMPILE_DEVELOPER_H

#include "script_compile_types.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern int32_t script_developerOpcodePatchCapacity;
extern uint8_t **script_developerOpcodePatchTable;

void EmitStatementList(sval_u val);
void Scr_TransferToDeveloperBuffer(void);
void Scr_TransferStatementListToDeveloperBuffer(void);
void EmitDeveloperStatementList(sval_u val, sval_u sourcePos);
void Scr_InitDeveloperOpcodes(void);
void Scr_InsertDeveloperOpcodes(void);
void Scr_ShutdownDeveloperOpcodes(void);

#ifdef __cplusplus
}
#endif

#endif
