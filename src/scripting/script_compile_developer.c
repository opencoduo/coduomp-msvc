#include "script_runtime_host.h"

#include "script_compile_developer.h"
#include "script_value.h"
#include "script_string.h"
#include "script_code_emit.h"
#include "script_compile_expr.h"
#include "script_compile_load.h"
#include "script_compile_statements.h"
#include "script_source_positions.h"
#include "script_variable.h"

#include <stdint.h>
#include <string.h>

#ifndef SCRIPT_CODEGEN_MODE_INTERN_STRINGS
#define SCRIPT_CODEGEN_MODE_INTERN_STRINGS 0
#endif
#ifndef SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS
#define SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS 1
#endif
#ifndef SCRIPT_CODEGEN_MODE_RELEASE_STRINGS
#define SCRIPT_CODEGEN_MODE_RELEASE_STRINGS 2
#endif
#ifndef SCRIPT_OPCODE_FUNCTION_PARAMETERS_DONE
#define SCRIPT_OPCODE_FUNCTION_PARAMETERS_DONE 0x1f
#endif
#ifndef SCRIPT_OPCODE_DEVELOPER_COMMAND
#define SCRIPT_OPCODE_DEVELOPER_COMMAND 0x57
#endif
enum {
    SCRIPT_OPCODE_DEFERRED_DEVELOPER_CHECK = 0x58,
    SCRIPT_DEVELOPER_OP_BUFFER_SIZE = 1048576,
    SCRIPT_DEVELOPER_OPCODE_PATCH_INITIAL_CAPACITY = 65536
};

/* CoDUOMP.exe 0x0047ee40..0x0047ee63 and coduo_lnxded
 * 0x080a1140..0x080a1177 perform the same list walk.  The name/signature is
 * also the exact same-module Mac symbol. */
void EmitStatementList(sval_u val)
{
    sval_u *node;

    for (node = val.node->node[1].node; node; node = node[1].node) {
        EmitStatement(*node);
    }
}

/* CoDUOMP.exe 0x0047ee70..0x0047eedc and coduo_lnxded
 * 0x080a1178..0x080a11eb copy the same temporary byte range into the
 * developer buffer. */
void Scr_TransferToDeveloperBuffer(void)
{
    uint8_t *tempEnd = TempMalloc(0);
    int32_t byteCount = (int32_t)((uintptr_t)tempEnd -
                                  (uintptr_t)script_codeTransferBase);
    int32_t usedBytes = (int32_t)(
        (uintptr_t)script_codeTransferEnd -
        (uintptr_t)script_developerOpBuffer);

    if (SCRIPT_DEVELOPER_OP_BUFFER_SIZE < usedBytes + byteCount) {
        Com_Error(
            ERR_DROP,
            "max developer script size exceeded - increase DEV_OP_BUF_SIZE");
    }

    Com_Memcpy(script_codeTransferEnd, script_codeTransferBase,
               (size_t)byteCount);
    script_codeTransferEnd += byteCount;
}

/* CoDUOMP.exe 0x0047eee0..0x0047efcf and coduo_lnxded
 * 0x080a11ec..0x080a12fe emit the same deferred-check opcode, grow the same
 * patch table, transfer the pending statement bytes, and rewind temp memory.
 * The client reconstruction formerly had these two transfer names reversed;
 * the identities here follow the exact Mac symbols. */
void Scr_TransferStatementListToDeveloperBuffer(void)
{
    uint32_t savedChecksum;
    int32_t codeOffset;
    int32_t newCapacity;
    uint8_t **newTable;

    savedChecksum = script_codeChecksum;
    EmitOpcode(SCRIPT_OPCODE_DEFERRED_DEVELOPER_CHECK, 0, 0);
    codeOffset = script_codeTransferBase - script_codeBase;
    script_codeChecksum = savedChecksum;
    if (codeOffset >= script_developerOpcodePatchCapacity) {
        newCapacity = 2 * script_developerOpcodePatchCapacity;
        if (newCapacity <= codeOffset) {
            newCapacity = 2 * codeOffset;
        }

        newTable = (uint8_t **)Z_MallocInternal(newCapacity * sizeof(newTable[0]));
        Com_Memcpy(newTable, script_developerOpcodePatchTable, script_developerOpcodePatchCapacity * sizeof(newTable[0]));
        Com_Memset(&newTable[script_developerOpcodePatchCapacity], 0, (newCapacity - script_developerOpcodePatchCapacity) * sizeof(newTable[0]));
        script_developerOpcodePatchCapacity = newCapacity;
        Z_FreeInternal(script_developerOpcodePatchTable);
        script_developerOpcodePatchTable = newTable;
    }

    script_developerOpcodePatchTable[codeOffset] = script_codeTransferEnd;
    Scr_TransferToDeveloperBuffer();
    TempMemorySetPos(script_codeTransferBase);
}

/* CoDUOMP.exe 0x0047efd0..0x0047f0fd and coduo_lnxded
 * 0x080a12fe..0x080a13c2 agree on both developer-enabled paths. */
void EmitDeveloperStatementList(sval_u val, sval_u sourcePos)
{
    uint32_t savedChecksum;
    if (script_codegenState != SCRIPT_CODEGEN_MODE_INTERN_STRINGS) {
        CompileError(sourcePos.sourcePosValue, "cannot recurse /#");
    }

    savedChecksum = script_codeChecksum;
    if (script_runtimeDeveloperScriptFlag == qfalse) {
        uint8_t *tempMark = TempMalloc(0);
        script_codegenState = SCRIPT_CODEGEN_MODE_RELEASE_STRINGS;
        EmitStatementList(val);
        TempMemorySetPos(tempMark);
    } else {
        if (script_codeNeedsDeferredCheck == qfalse) {
            EmitOpcode(SCRIPT_OPCODE_DEVELOPER_COMMAND, 0, 0);
            script_codeTransferBase = script_codeEmitPos;
        }
        script_codegenState = SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS;
        EmitStatementList(val);
        script_codeNeedsDeferredCheck = qtrue;
    }

    script_codegenState = SCRIPT_CODEGEN_MODE_INTERN_STRINGS;
    script_codeChecksum = savedChecksum;
}

/* CoDUOMP.exe 0x0047f100..0x0047f1a5 and coduo_lnxded
 * 0x080a13c2..0x080a144e allocate and initialize identical storage. */
void Scr_InitDeveloperOpcodes(void)
{
    if (script_runtimeDeveloperScriptFlag == qfalse) {
        return;
    }

    script_developerOpBuffer = (uint8_t *)Z_MallocInternal(SCRIPT_DEVELOPER_OP_BUFFER_SIZE);
    script_developerOpcodePatchCapacity =
        SCRIPT_DEVELOPER_OPCODE_PATCH_INITIAL_CAPACITY;
    script_developerOpcodePatchTable = (uint8_t **)Z_MallocInternal(SCRIPT_DEVELOPER_OPCODE_PATCH_INITIAL_CAPACITY * sizeof(script_developerOpcodePatchTable[0]));
    Com_Memset(script_developerOpcodePatchTable, 0, SCRIPT_DEVELOPER_OPCODE_PATCH_INITIAL_CAPACITY * sizeof(script_developerOpcodePatchTable[0]));
    script_codeTransferEnd = script_developerOpBuffer;
    Com_Memset(script_vmFrameBackup, 0,
               sizeof(script_vmFrameBackup));
    script_codeStringFixups = NULL;
}

/* CoDUOMP.exe 0x0047f1b0..0x0047f26e and coduo_lnxded
 * 0x080a144e..0x080a1512 agree on opcode replacement and string fixups. */
void Scr_InsertDeveloperOpcodes(void)
{
    int32_t codeOffset;
    if (script_runtimeDeveloperScriptFlag == qfalse) {
        return;
    }

    for (codeOffset = 0;
         codeOffset < script_developerOpcodePatchCapacity; ++codeOffset) {
        uint8_t *patch = script_developerOpcodePatchTable[codeOffset];
        if (patch != NULL) {
            *patch = script_codeBase[codeOffset];
            script_codeBase[codeOffset] = SCRIPT_OPCODE_DEVELOPER_COMMAND;
        }
    }

    while (script_codeStringFixups != NULL) {
        script_code_string_fixup_t *fixup = script_codeStringFixups;
        script_code_string_fixup_t *next;
        uint16_t string;
        memcpy(&string, fixup->codePos, sizeof(string));
        if (string != 0) {
            string = SL_TransferToCanonicalString(string);
            memcpy(fixup->codePos, &string, sizeof(string));
        }
        /* Retail 0x0047f252..0x0047f262 frees the record before storing the
         * saved next pointer back to the list head. */
        next = fixup->next;
        Z_FreeInternal(fixup);
        script_codeStringFixups = next;
    }
}

/* CoDUOMP.exe 0x0047f270..0x0047f2b2 and coduo_lnxded
 * 0x080a1512..0x080a1566 have the same guarded frees and null stores. */
void Scr_ShutdownDeveloperOpcodes(void)
{
    if (script_runtimeDeveloperScriptFlag == qfalse) {
        return;
    }

    if (script_developerOpBuffer != NULL) {
        Z_FreeInternal(script_developerOpBuffer);
        script_developerOpBuffer = NULL;
    }
    if (script_developerOpcodePatchTable != NULL) {
        Z_FreeInternal(script_developerOpcodePatchTable);
        script_developerOpcodePatchTable = NULL;
    }
}

/* Source: CoDUOMP.exe 0x0047f2c0..0x0047f35e.
 * Same-module Mac symbol EmitFormalParameterListRef(sval_u, sval_u). */
void EmitFormalParameterListRef(sval_u exprlist, sval_u sourcePos)
{
    EmitFormalParameterListRefInternal(exprlist.node->node);
    EmitOpcode(SCRIPT_OPCODE_FUNCTION_PARAMETERS_DONE, 0, 0);
    AddOpcodePos(sourcePos.sourcePosValue);
}

/* Source: CoDUOMP.exe 0x0047f360..0x0047f3dc.
 * Same-module Mac symbol SpecifyThread(sval_u). */
void SpecifyThread(sval_u val)
{
    switch (val.node[0].type) {
    case SCR_AST_KIND_DEVELOPER_FUNCTION_DEFINITION:
        SpecifyDeveloperThreadPosition(GetObject(GetVariable(script_currentFunctionRoot, val.node[1].stringValue)), val.node[4]);
        break;
    case SCR_AST_KIND_FUNCTION_DEFINITION:
        SpecifyThreadPosition(GetObject(GetVariable(script_currentFunctionRoot, val.node[1].stringValue)), val.node[4]);
        break;
    }
}
