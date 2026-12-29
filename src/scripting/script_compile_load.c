#ifndef SCRIPT_COMPILE_LOAD_C_DECLS
#define SCRIPT_COMPILE_LOAD_C_DECLS
#include "script_runtime_host.h"

#include "script_code_emit.h"
#include "script_anim.h"
#include "script_compile_developer.h"
#include "script_compile_expr.h"
#include "script_compile_load.h"
#include "script_compile_statements.h"
#include "script_error_reporting.h"
#include "script_memory.h"
#include "script_source_positions.h"
#include "script_string.h"
#include "script_temp_memory.h"
#include "script_variable.h"

#include <ctype.h>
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
#ifndef SCRIPT_STRING_USAGE_RUNTIME
#define SCRIPT_STRING_USAGE_RUNTIME 1
#endif
#ifndef SCRIPT_STRING_USAGE_FUNCTION
#define SCRIPT_STRING_USAGE_FUNCTION 2
#endif
enum {
    SCRIPT_OPCODE_END = 0,
    SCRIPT_FUNCTION_LOCAL_SLOT_WIDTH = 32,
    SCRIPT_FUNCTION_OPERAND_STACK_SIZE = 2048,
    SCRIPT_PARSE_BUFFER_SIZE = 16384,
    SCRIPT_PARSE_TRAILING_NUL_COUNT = 2,
    SCRIPT_PARSE_INITIAL_START_STATE = 3
};

/* Built with /GS: retail char-buffer functions in this unit check __security_cookie. */
#endif /* SCRIPT_COMPILE_LOAD_C_DECLS */

#if !defined(SCRIPT_COMPILE_LOAD_C_PIECE) || SCRIPT_COMPILE_LOAD_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0047f3e0..0x0047f510.
 * Same-module Mac symbol EmitThreadInternal(sval_u, sval_u). Windows flushes
 * a pending deferred developer check before END (0x0047f482..0x0047f498);
 * Linux proceeds directly to END. */
void EmitThreadInternal(sval_u val, sval_u sourcePos)
{
    AddOpcodePos(sourcePos.sourcePosValue);
    script_codeDepth = 0;
    script_codeMaxStackDepth = 0;
    script_codeMaxLocalDepth = 0;
    CompileTransferRefToString(val.node[1].stringValue, SCRIPT_STRING_USAGE_FUNCTION);
    EmitFormalParameterListRef(val.node[2], sourcePos);
    EmitStatementList(val.node[3]);
    EmitOpcode(SCRIPT_OPCODE_END, 0, 0);
    if (script_codeMaxLocalDepth * SCRIPT_FUNCTION_LOCAL_SLOT_WIDTH + script_codeMaxStackDepth >= SCRIPT_FUNCTION_OPERAND_STACK_SIZE) {
        CompileError(sourcePos.sourcePosValue, "function exceeds operand stack size");
    }
}

/* Source: CoDUOMP.exe 0x0047f510..0x0047f589.
 * Same-module Mac symbol EmitNormalThread(sval_u, sval_u). */
void EmitNormalThread(sval_u val, sval_u sourcePos)
{
    uint16_t posId;

    posId = FindObject(FindVariable(script_currentFunctionRoot, val.node[1].stringValue));
    SetThreadPosition(posId, val.node[4]);
    EmitThreadInternal(val, sourcePos);
}

/* Source: CoDUOMP.exe 0x0047f590..0x0047f688.
 * Same-module Mac symbol EmitDeveloperThread(sval_u, sval_u). */
void EmitDeveloperThread(sval_u val, sval_u sourcePos)
{
    uint16_t posId;
    uint32_t savedChecksum;

    if (script_codegenState) {
        CompileError(sourcePos.sourcePosValue, "cannot recurse /#");
    }

    script_codeTransferBase = TempMalloc(0);
    savedChecksum = script_codeChecksum;
    if (!script_runtimeDeveloperScriptFlag) {
        script_codegenState = SCRIPT_CODEGEN_MODE_RELEASE_STRINGS;
        EmitThreadInternal(val, sourcePos);
    } else {
        script_codegenState = SCRIPT_CODEGEN_MODE_RECORD_STRING_FIXUPS;
        posId = FindObject(FindVariable(script_currentFunctionRoot, val.node[1].stringValue));
        SetDeveloperThreadPosition(posId, val.node[4]);
        EmitThreadInternal(val, sourcePos);
        Scr_TransferToDeveloperBuffer();
    }

    script_codegenState = SCRIPT_CODEGEN_MODE_INTERN_STRINGS;
    TempMemorySetPos(script_codeTransferBase);
    script_codeChecksum = savedChecksum;
}

/* Source: CoDUOMP.exe 0x0047f690..0x0047f728.
 * Same-module Mac symbol EmitThread(sval_u, sval_u). */
void EmitThread(sval_u val, sval_u sourcePos)
{
    switch (val.node[0].type) {
    case SCR_AST_KIND_DEVELOPER_FUNCTION_DEFINITION:
        EmitDeveloperThread(val, sourcePos);
        break;
    case SCR_AST_KIND_FUNCTION_DEFINITION:
        EmitNormalThread(val, sourcePos);
        break;
    case SCR_AST_KIND_USING_ANIMTREE:
        Scr_UsingTree(SL_ConvertToString(val.node[1].stringValue), val.node[2].sourcePosValue);
        CompileRemoveRefToString(val.node[1].stringValue);
        break;
    }
}

/* Source: CoDUOMP.exe 0x0047f730..0x0047f77b.
 * Same-module Mac symbol EmitThreadList(sval_u). */
void EmitThreadList(sval_u val)
{
    sval_u *node;

    for (node = val.node->node[1].node; node; node = node[1].node) {
        SpecifyThread(node->node[0]);
    }

    for (node = val.node->node[1].node; node; node = node[1].node) {
        EmitThread(node->node[0], node->node[1]);
    }
}

/* Source: CoDUOMP.exe 0x0047f780..0x0047f94c.
 * Same-module Mac symbol ScriptCompile. */
void ScriptCompile(sval_u val, uint16_t fileId)
{
    int i;
    int count;
    scr_script_load_record_t *entries;

    script_currentFunctionRoot = fileId;
    script_codeEmitPos = TempMalloc(0);
    script_codeAddStringRefs = qfalse;
    script_activeAnimTreeHandle = 0;
    script_codegenState = SCRIPT_CODEGEN_MODE_INTERN_STRINGS;
    script_codeNeedsDeferredCheck = qfalse;
    if (script_pendingLoadCount) {
        entries = (scr_script_load_record_t *)SCRIPT_HOST_ALLOCA(script_pendingLoadCount * sizeof(*entries));
    } else {
        entries = NULL;
    }
    script_precacheScriptList = entries;
    EmitOpcode(SCRIPT_OPCODE_END, 0, 0);
    EmitThreadList(val.node[1]);
    script_codeSize = TempMalloc(0) - script_codeBase;
    AdjustFunctionAddresses();
    SCRIPT_HUNK_COMMIT_TEMP();
    SCRIPT_HUNK_CLEAR_TEMP_HIGH();
    count = script_pendingLoadCount;
    for (i = 0; i < count; ++i) {
        if (!Scr_LoadScript(SL_ConvertToString(entries[i].filenameHandle))) {
            CompileError(entries[i].sourcePos, "Could not find script '%s'", SL_ConvertToString(entries[i].filenameHandle));
        }
        SL_RemoveRefToString(entries[i].filenameHandle);
    }
}
#endif

#if !defined(SCRIPT_COMPILE_LOAD_C_PIECE) || SCRIPT_COMPILE_LOAD_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0047fe10..0x0047fe45. */
unsigned char Scr_IsIdentifier(const char *token)
{
    while (*token) {
        if (!isalnum(*token) && *token != '_') {
            return 0;
        }
        ++token;
    }

    return 1;
}

/* Source: CoDUOMP.exe 0x0047fe50..0x0047ff24. */
uint32_t Scr_GetFunctionHandle(const char *scriptName,
                               const char *functionName)
{
    uint16_t canonicalScript = Scr_CreateCanonicalFilename(scriptName);
    uint16_t scriptHandle =
        FindVariable(script_scriptHandles,
                                 canonicalScript);
    uint16_t functionRoot;
    uint16_t functionNameHandle;
    uint16_t functionHandle;
    uint8_t *codePos;
    SL_RemoveRefToString(canonicalScript);

    if (scriptHandle == 0) {
        return 0;
    }

    functionRoot = FindObject(scriptHandle);
    functionNameHandle = SL_FindLowercaseString(functionName);
    if (functionNameHandle == 0) {
        return 0;
    }

    functionHandle = FindVariable(functionRoot, functionNameHandle);
    if (functionHandle == 0) {
        return 0;
    }

    codePos = (uint8_t *)GetVariableValueAddress(functionHandle)->payload;
    if (!ScriptCode_IsLoadedCodePos(codePos)) {
        return 0;
    }

    return codePos - script_codeBase;
}
#endif

#if !defined(SCRIPT_COMPILE_LOAD_C_PIECE) || SCRIPT_COMPILE_LOAD_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00480020..0x004800e4. */
void Scr_BeginLoadScripts(void)
{
    script_scriptsLoading = qtrue;
    InitOpcodeLookup();
    Scr_InitDeveloperOpcodes();
    script_scriptHandles = Scr_AllocArray();
    script_codeObject = Scr_AllocArray();
    script_codeBase = (uint8_t *)SCRIPT_HUNK_ALLOC_LOW(0);
    script_codeSize = 0;
    script_codeEnd = NULL;
    SL_BeginLoadScripts();
    scrVarGlob.importFieldBuffer = NULL;
    Scr_BeginLoadAnimTrees();
}

/* Source: CoDUOMP.exe 0x004800f0..0x00480147. */
void CODUO_SCRIPT_CDECL Scr_BeginLoadAnimTrees(void)
{
    int32_t slot = xanim_poolPayloadSlot;

    script_loadingAnimTree = qtrue;
    script_animTreeCounts[slot] = 0;
    script_animTrees[slot][0] = NULL;
    script_animTreeRoot = Scr_AllocArray();
    script_animCurrentTreeRoot = 0;
}

/* Source: CoDUOMP.exe 0x00480150..0x00480324. */
qboolean Scr_LoadScript(const char *filename)
{
    char scriptPath[MAX_QPATH];
    sval_u parseData;

    uint16_t canonicalFilename = Scr_CreateCanonicalFilename(filename);
    uint16_t scriptHandle =
        FindVariable(script_codeObject,
                                 canonicalFilename);
    const char *canonicalName;
    const char *savedSourcePos;
    char *source;
    const char *savedSourceFilename;
    uint16_t functionRoot;
    if (scriptHandle != 0) {
        SL_RemoveRefToString(canonicalFilename);
        return FindVariable(script_scriptHandles,
                                        canonicalFilename) != 0
                   ? qtrue
                   : qfalse;
    }

    GetVariable(script_codeObject, canonicalFilename);
    SL_RemoveRefToString(canonicalFilename);
    TempMemoryReset();
    /* Retail copies with strncpy and appends with strncat (CoDUOMP.exe
     * 0x00480257, 0x00480268); a canonical name of 64 or more characters
     * leaves the buffer unterminated. */
    canonicalName = SL_ConvertToString(canonicalFilename);
    strncpy(scriptPath, canonicalName, sizeof(scriptPath));
    strncat(scriptPath, ".gsc", sizeof(scriptPath));

    savedSourcePos = script_sourcePos;
    source = Scr_AddSourceBuffer(
        scriptPath, (uint8_t *)SCRIPT_HUNK_ALLOC_LOW(0), script_codeTransferEnd);
    if (source == NULL) {
        return qfalse;
    }

    /* 0x004802a8 reads the filename only on the success path. */
    savedSourceFilename = script_sourceFilename;

    /* Both original loaders reset the per-script using-tree handle here:
     * CoDUOMP.exe 0x004802b8 and coduo_lnxded 0x080a23a8. Its omission from
     * the former Linux recovery was a transcription error. */
    script_currentTreeIndex = 0;
    script_pendingLoadCount = 0;
    script_sourceFilename = scriptPath;
    ScriptImport_ParseSource(source, &parseData);

    functionRoot = GetObject(
        GetVariable(script_scriptHandles,
                                canonicalFilename));
    ScriptCompile(parseData, functionRoot);

    script_sourceFilename = savedSourceFilename;
    script_sourcePos = savedSourcePos;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00480330..0x004804a2. */
void Scr_EndLoadScripts(void)
{
    script_scriptsLoading = qfalse;
    SL_EndLoadScripts();
    ClearObject(script_codeObject);
    RemoveRefToObject(script_codeObject);
    script_codeObject = 0;
    ClearObject(script_scriptHandles);
    RemoveRefToObject(script_scriptHandles);
    script_scriptHandles = 0;
    Scr_InsertDeveloperOpcodes();
    SL_ShutdownSystem(SCRIPT_STRING_USAGE_FUNCTION);
}

/* Source: CoDUOMP.exe 0x004804b0..0x004804ee. */
void CODUO_SCRIPT_CDECL Scr_PrecacheAnimTrees(
    script_anim_tree_alloc_t allocCallback)
{
    int32_t treeIndex;
    for (treeIndex = 1;
         treeIndex <= script_animTreeCounts[xanim_poolPayloadSlot];
         ++treeIndex) {
        Scr_LoadAnimTreeAtIndex(treeIndex, allocCallback);
    }
}

/* Source: CoDUOMP.exe 0x004804f0..0x004805bc. */
void CODUO_SCRIPT_CDECL Scr_EndLoadAnimTrees(void)
{
    script_loadingAnimTree = qfalse;
    ClearObject(script_animTreeRoot);
    RemoveRefToObject(script_animTreeRoot);
    script_animTreeRoot = 0;

    /* The temporary parse tree owns a reference outside the registry;
     * the current #using_animtree selection only borrows its registry entry. */
    if (script_animCurrentTreeRoot != 0) {
        RemoveRefToObject(script_animCurrentTreeRoot);
    }

    SL_ShutdownSystem(SCRIPT_STRING_USAGE_FUNCTION);
    script_codeEnd = (uint8_t *)SCRIPT_HUNK_ALLOC_LOW(0);
}

/* Source: CoDUOMP.exe 0x004805c0..0x0048064a. */
void Scr_FreeScripts(void)
{
    if (script_scriptsLoading != qfalse) {
        Scr_EndLoadScripts();
    }
    if (script_loadingAnimTree != qfalse) {
        Scr_EndLoadAnimTrees();
    }

    script_codeBase = NULL;
    script_codeSize = 0;
    script_codeEnd = NULL;
    script_codeChecksum = 0;
    script_scriptsLoading = qfalse;
    SL_ShutdownSystem(SCRIPT_STRING_USAGE_RUNTIME);
    ShutdownOpcodeLookup();
    Scr_ShutdownDeveloperOpcodes();
}
#endif

#if !defined(SCRIPT_COMPILE_LOAD_C_PIECE) || SCRIPT_COMPILE_LOAD_C_PIECE == 4
/* Source: CoDUOMP.exe 0x00493760..0x00493802.
 *
 * The original uses a non-owning Flex buffer state with a 16384-byte scanner
 * capacity and room for both trailing NUL markers. Pointer fields remain native-width:
 * the buffer never crosses a serialized or mixed-bitness boundary. */
void ScriptImport_ParseSource(char *source, sval_u *parseData)
{
    script_yy_buffer_t buffer;
    char scannerBuffer[SCRIPT_PARSE_BUFFER_SIZE + SCRIPT_PARSE_TRAILING_NUL_COUNT];

    in_ptr = source;
    g_out_pos = 0;
    g_last_out_pos = 0;
    script_yyInit = qtrue;

    buffer.bufSize = SCRIPT_PARSE_BUFFER_SIZE;
    buffer.chBuf = scannerBuffer;
    buffer.isOurBuffer = qfalse;
    yy_init_buffer(&buffer, NULL);

    yy_current_buffer = &buffer;
    yy_start = SCRIPT_PARSE_INITIAL_START_STATE;
    yyparse();
    *parseData = yaccResult;
}
#endif
