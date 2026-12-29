#ifndef SCRIPT_ANIM_RUNTIME_C_DECLS
#define SCRIPT_ANIM_RUNTIME_C_DECLS
#include "script_runtime_host.h"

#include "qcommon/file_data.h"
#include "script_anim.h"
#include "script_compile_load.h"
#include "script_error_reporting.h"
#include "script_memory.h"
#include "script_source_positions.h"
#include "script_string.h"
#include "script_variable.h"
#include "animation/xanim.h"
#include "animation/xanim_asset_load.h"
#include "qcommon/com_sprintf.h"

#include <stdio.h>
#include <string.h>

enum {
    SCRIPT_ANIM_TREE_ROOT_NODE_INDEX = 0,
    SCRIPT_ANIM_TREE_FIRST_CHILD_NODE_INDEX = 1,
    SCRIPT_ANIM_TREE_FIRST_TABLE_INDEX = 1,
    SCRIPT_ANIM_STRING_USER_NONE = 0,
    SCRIPT_ANIM_TREE_STRING_USER = 2,
    SCRIPT_ANIM_NAME_TYPE = 4,
    SCRIPT_ANIM_SOURCE_NONE = 0,
    SCRIPT_ANIM_HASH_MULTIPLIER = 31
};

/* Original pointer table 0x005ca6e8. */
const char *script_animPropertyNames[] = {
    "loopsync",
    "nonloopsync",
    "complete"
};

/* Retail region 1 of scr_animtree (a C++ unit: external definitions, not COMMON), 0x009d5fb4..0x009d65cd in c1-key
 * order; the arrays of 64 bytes or more are 8-aligned (4-byte pad after the tree counts). script_animParsePos takes
 * the later scrAnimGlob_t member name `pos`; the other names are recovery names whose keys already fit. */
const char *script_animParseStart;
char *script_animParsePos;
int32_t script_animTreeCounts[SCRIPT_ANIM_SLOT_COUNT];
uint16_t script_animTreeHandles[SCRIPT_ANIM_SLOT_COUNT][SCRIPT_ANIM_TREE_SLOT_COUNT];
XAnim *script_animTrees[SCRIPT_ANIM_SLOT_COUNT][SCRIPT_ANIM_TREE_SLOT_COUNT];
int32_t script_activeAnimTreeHandle;
uint16_t script_animCurrentTreeRoot;
/* Retail region 2 of scr_animtree (explicit zero) 0x0389fdec. */
int32_t script_animCheckEnabled = 0;
#endif /* SCRIPT_ANIM_RUNTIME_C_DECLS */

#if !defined(SCRIPT_ANIM_RUNTIME_C_PIECE) || SCRIPT_ANIM_RUNTIME_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00478460..0x00478465.
 * Name and signature: exact same-module Mac symbol SetAnimCheck. */
void SetAnimCheck(int32_t enabled)
{
    script_animCheckEnabled = enabled;
}

/* Source: CoDUOMP.exe 0x00478470..0x004784c6.
 * Name: exact same-module Mac symbol AnimTreeCompileError.  The Windows compiler
 * inlines Com_GetLastTokenPos and Com_EndParseSession before reporting the
 * offset relative to script_animParseStart. */
void AnimTreeCompileError(const char *message)
{
    const char *errorPos = Com_GetLastTokenPos();
    Com_EndParseSession();
    CompileError((uint32_t)(errorPos - script_animParseStart),
                          "%s", message);
}

/* Source: CoDUOMP.exe 0x004784d0..0x004785d3.
 * Name: exact same-module Mac symbol GetAnimTreeParseProperties. */
uint32_t GetAnimTreeParseProperties(void)
{
    uint32_t flags = 0;
    for (;;) {
        const char *token = Com_ParseOnLine(&script_animParsePos);
        unsigned int propertyIndex;
        if (token[0] == '\0')
            return flags;

        propertyIndex = 0;
        while (propertyIndex < SCRIPT_ANIM_PROPERTY_NAME_COUNT &&
               SCRIPT_STRICMP(
                   token, script_animPropertyNames[propertyIndex]) != 0) {
            ++propertyIndex;
        }

        switch (propertyIndex) {
        case 0:
            flags |= SCRIPT_ANIM_PROPERTY_LOOPSYNC;
            break;
        case 1:
            flags |= SCRIPT_ANIM_PROPERTY_NONLOOPSYNC;
            break;
        case 2:
            flags |= SCRIPT_ANIM_PROPERTY_COMPLETE;
            break;
        default:
            AnimTreeCompileError("unknown anim property");
            break;
        }
    }
}

/* Source: CoDUOMP.exe 0x004785e0..0x00478676.
 * Name/signature: exact same-module Mac symbol
 * Scr_EmitAnimationInternal(char *, unsigned short, unsigned short,
 * unsigned int).  Windows and Mac each issue one four-byte store through this
 * byte-addressed output (0x00478664, 0x00478670). */
void Scr_EmitAnimationInternal(char *animRef, uint16_t animHandle,
                               uint16_t treeHandle, uint32_t sourcePos)
{
    uint16_t existing;
    VariableValue *storedValue;
    /* Retail 0x004785e0 tests the compiler's developer-statement mode
     * (0x009d65d8), the object the emitters read: no separate anim flag. */
    if (script_codegenState != 0) {
        CompileError(
            sourcePos,
            "cannot reference animation from /# ... #/ comment");
        return;
    }

    existing = FindVariable(treeHandle, animHandle);
    if (existing == 0) {
        VariableValue value;

        existing = GetVariable(treeHandle, animHandle);
        *(char **)animRef = NULL;
        value.type = SCRIPT_VAR_CODEPOS;
        value.payload = (uintptr_t)animRef;
        SetVariableValue(existing, &value);
        return;
    }

    storedValue = GetVariableValueAddress(existing);
    *(char **)animRef = (char *)storedValue->payload;
    storedValue->payload = (uintptr_t)animRef;
}

/* Source: CoDUOMP.exe 0x00478680..0x004786ab.
 * Name and signature: exact same-module Mac symbol
 * Scr_EmitAnimation(char *, unsigned short, unsigned int). The output pointer
 * addresses the four-byte animation reference emitted into script code. */
void Scr_EmitAnimation(char *animRef, uint16_t animHandle,
                       uint32_t sourcePos)
{
    /* 0x00478681 and the inlined copy at 0x0047b00b both load the currently
     * selected #using_animtree object at 0x009d67a0, not the registry root. */
    if (script_currentTreeIndex == 0) {
        CompileError(
            sourcePos, "#using_animtree was not specified");
        return;
    }

    Scr_EmitAnimationInternal(
        animRef, animHandle, script_currentTreeIndex, sourcePos);
}

/* Source: CoDUOMP.exe 0x004786b0..0x00478e1a.
 * Name/signature: same-module Mac symbol
 * AnimTreeParseInternal(unsigned short, unsigned short, bool, bool, bool).
 * The recovered Linux engine independently proves the same source structure;
 * every condition and mutation below is also matched to the Windows body. */
unsigned char AnimTreeParseInternal(uint16_t parentHandle,
                                    uint16_t treeHandle,
                                    bool addEmptyVoid,
                                    bool addLoopingVoid,
                                    bool forceLoadedChildren)
{
    const char *token;
    uint16_t animNameHandle;
    uint16_t animNodeHandle;
    uint16_t childNodeHandle;
    uint16_t propertyHandle;
    uint32_t propertyFlags;
    unsigned char missingFromTree;
    unsigned char hitEndOfFile;
    VariableValue value;

    /* Retail 0x004786b9 stores the property value's type once at entry. */
    value.type = SCRIPT_VAR_INT;
    animNameHandle = 0;
    propertyFlags = 0;
    animNodeHandle = 0;
    missingFromTree = qfalse;

    for (;;) {
        token = Com_Parse(&script_animParsePos);
        if (!script_animParsePos) {
            hitEndOfFile = qtrue;
            break;
        }

        if (Scr_IsIdentifier(token)) {
            if (missingFromTree)
                RemoveVariable(parentHandle, animNameHandle);

            animNameHandle = SL_GetLowercaseString_(token, SCRIPT_ANIM_TREE_STRING_USER, SCRIPT_ANIM_NAME_TYPE);
            if (FindVariable(parentHandle, animNameHandle))
                AnimTreeCompileError("duplicate animation");
            animNodeHandle = GetVariable(parentHandle, animNameHandle);

            missingFromTree = !forceLoadedChildren && !FindVariable(treeHandle, animNameHandle) && !script_animCheckEnabled;

            propertyFlags = 0;
            token = Com_ParseOnLine(&script_animParsePos);
            if (!token[0])
                continue;

            if (Scr_IsIdentifier(token))
                AnimTreeCompileError("FIXME: aliases not yet implemented");
            if (token[0] != ':' || token[1])
                AnimTreeCompileError("bad token");

            propertyFlags = GetAnimTreeParseProperties();
            token = Com_Parse(&script_animParsePos);
            if (token[0] != '{' || token[1])
                AnimTreeCompileError("properties cannot be applied to primitive animations");
        }

        if (token[0] == '{') {
            if (token[1])
                AnimTreeCompileError("bad token");

            token = Com_ParseOnLine(&script_animParsePos);
            if (token[0])
                AnimTreeCompileError("token not allowed after '{'");
            if (!animNodeHandle)
                AnimTreeCompileError("no animation specified for this block");

            childNodeHandle = GetArray(animNodeHandle);
            if (AnimTreeParseInternal(childNodeHandle, treeHandle, !missingFromTree,
                                      (propertyFlags & SCRIPT_ANIM_PROPERTY_LOOPSYNC) != 0,
                                      forceLoadedChildren || ((propertyFlags & SCRIPT_ANIM_PROPERTY_COMPLETE) && !missingFromTree)))
                AnimTreeCompileError("unexpected end of file");

            if (GetArraySize(childNodeHandle)) {
                value.payload = propertyFlags;
                propertyHandle = GetArrayVariable(childNodeHandle, SCRIPT_ANIM_TREE_ROOT_NODE_INDEX);
                SetVariableValue(propertyHandle, &value);
            } else {
                RemoveVariable(parentHandle, animNameHandle);
            }

            animNodeHandle = 0;
            missingFromTree = qfalse;
            continue;
        }

        if (token[0] == '}') {
            if (token[1])
                AnimTreeCompileError("bad token");
            token = Com_ParseOnLine(&script_animParsePos);
            if (token[0])
                AnimTreeCompileError("token not allowed after '}'");
            hitEndOfFile = qfalse;
            break;
        }

        AnimTreeCompileError("bad token");
    }

    if (missingFromTree)
        RemoveVariable(parentHandle, animNameHandle);

    if (addEmptyVoid && !GetArraySize(parentHandle)) {
        animNameHandle = SL_GetString_(addLoopingVoid ? "void_loop" : "void", SCRIPT_ANIM_STRING_USER_NONE, SCRIPT_ANIM_NAME_TYPE);
        GetVariable(parentHandle, animNameHandle);
        SL_RemoveRefToString(animNameHandle);
    }

    return hitEndOfFile;
}

/* Source: CoDUOMP.exe 0x00478e20..0x00478e92.
 * Name/signature: same-module Mac symbol
 * Scr_AnimTreeParse(const char *, unsigned short, unsigned short). */
void Scr_AnimTreeParse(char *source, uint16_t parentHandle,
                       uint16_t treeHandle)
{
    Com_BeginParseSession("Scr_AnimTreeParse");
    script_animParsePos = source;
    script_animParseStart = source;
    if (AnimTreeParseInternal(parentHandle, treeHandle,
                              true, false, false) == qfalse) {
        AnimTreeCompileError("bad token");
    }
    Com_EndParseSession();
}

/* Source: CoDUOMP.exe 0x00478ea0..0x00478eae. Name: exact same-module Mac symbol Hunk_AllocXAnimPrecache.
 * The original alignment is 4 on i386; using the asset-entry alignment keeps
 * that layout there and satisfies the native pointer-bearing XAnim records. */
void *Hunk_AllocXAnimPrecache(size_t size)
{
    return SCRIPT_HUNK_ALLOC_ALIGN(size, __alignof(fileData_t));
}

/* Source: CoDUOMP.exe 0x00478eb0..0x00478f57.
 * Name/signature: same-module Mac symbol Scr_GetAnimTreeSize(unsigned short). */
int32_t Scr_GetAnimTreeSize(uint16_t handle)
{
    int32_t nodeCount = 0;
    uint16_t child;
    for (child = FindNextSibling(handle);
         child != 0; child = FindNextSibling(child)) {
        const uint32_t name = GetVariableName(child);
        if (name >= SCRIPT_VARIABLE_NODE_COUNT)
            continue;

        if (GetVarType(child) == SCRIPT_VAR_OBJECT) {
            nodeCount += Scr_GetAnimTreeSize(
                FindObject(child));
        } else {
            ++nodeCount;
        }
    }

    if (nodeCount != 0)
        ++nodeCount;
    return nodeCount;
}

/* Source: CoDUOMP.exe 0x00478f60..0x00479005.
 * Name/signature: exact same-module Mac symbol
 * ConnectScriptToAnim(unsigned short, int, unsigned short, unsigned short,
 * int).  The unresolved references form a temporary linked list until the
 * parser can replace each output slot with its packed tree/node index. */
void ConnectScriptToAnim(uint16_t unresolvedRoot,
                         int32_t nodeIndex,
                         uint16_t treeName,
                         uint16_t animName,
                         int32_t treeIndex)
{
    const uint16_t unresolvedHandle =
        FindVariable(unresolvedRoot, animName);
    VariableValue *storedValue;
    scr_anim_t anim;
    const char *codePos;
    const char *nextCodePos;
    if (unresolvedHandle == 0)
        return;

    storedValue = GetVariableValueAddress(unresolvedHandle);
    if (storedValue->payload == 0) {
        Com_Error(ERR_DROP,
                  "\x15" "duplicate animation '%s' in 'animtrees/%s.atr'",
                  SL_ConvertToString(animName),
                  SL_ConvertToString(treeName));
    }

    /* 0x00478fd8/0x00478fe2: the reference is built as a stack scr_anim_t
     * and copied over each pending code-position link. */
    anim.animIndex = (uint16_t)nodeIndex;
    anim.treeIndex = (uint16_t)treeIndex;
    for (codePos = (const char *)storedValue->payload; codePos; codePos = nextCodePos) {
        nextCodePos = *(const char **)codePos;
        *(scr_anim_t *)codePos = anim;
    }
    storedValue->payload = 0;
}
#endif

#if !defined(SCRIPT_ANIM_RUNTIME_C_PIECE) || SCRIPT_ANIM_RUNTIME_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00479060..0x004792dd.
 * Name/signature: exact same-module Mac symbol
 * Scr_CreateAnimationTree(unsigned short, unsigned short, XAnim_s *,
 * unsigned int, const char *, unsigned int, unsigned short, int).
 * The Windows body inlines XAnimSetParentNode and XAnimSetLeafNode; calling
 * their independently recovered source preserves the same writes. */
uint32_t Scr_CreateAnimationTree(uint16_t sourceHandle,
                                 uint16_t unresolvedRoot,
                                 XAnim *tree,
                                 uint32_t firstChildIndex,
                                 const char *nodeName,
                                 uint32_t nodeIndex,
                                 uint16_t treeName,
                                 int32_t treeIndex)
{
    int childCount;
    uint16_t propertyFlags;
    uint16_t child;
    uint16_t propertyHandle;
    uint32_t name;

    childCount = 0;
    for (child = FindNextSibling(sourceHandle); child; child = FindNextSibling(child)) {
        if (GetVariableName(child) < SCRIPT_VARIABLE_NODE_COUNT)
            ++childCount;
    }

    propertyHandle = FindArrayVariable(sourceHandle, SCRIPT_ANIM_TREE_ROOT_NODE_INDEX);
    if (propertyHandle)
        propertyFlags = (uint16_t)GetVariableValueAddress(propertyHandle)->payload;
    else
        propertyFlags = 0;

    script_codeChecksum = script_codeChecksum * SCRIPT_ANIM_HASH_MULTIPLIER + nodeIndex;
    script_codeChecksum = script_codeChecksum * SCRIPT_ANIM_HASH_MULTIPLIER + firstChildIndex;
    script_codeChecksum = script_codeChecksum * SCRIPT_ANIM_HASH_MULTIPLIER + childCount;
    script_codeChecksum = script_codeChecksum * SCRIPT_ANIM_HASH_MULTIPLIER + propertyFlags;

    XAnimSetParentNode(tree, (uint16_t)nodeIndex, nodeName, (uint16_t)firstChildIndex, (uint16_t)childCount, propertyFlags);

    /* Retail 0x479197 keeps the running child index in the nodeIndex slot
     * and the next free index in the firstChildIndex register. */
    nodeIndex = firstChildIndex;
    firstChildIndex += childCount;
    for (child = FindNextSibling(sourceHandle); child; child = FindNextSibling(child)) {
        name = GetVariableName(child);
        if (name < SCRIPT_VARIABLE_NODE_COUNT) {
            ConnectScriptToAnim(unresolvedRoot, nodeIndex, treeName, (uint16_t)name, treeIndex);
            if (GetVarType(child) == SCRIPT_VAR_OBJECT) {
                firstChildIndex = Scr_CreateAnimationTree(FindObject(child), unresolvedRoot, tree, firstChildIndex,
                                                          SL_ConvertToString((uint16_t)name), nodeIndex, treeName, treeIndex);
            } else {
                script_codeChecksum = script_codeChecksum * SCRIPT_ANIM_HASH_MULTIPLIER + nodeIndex;
                XAnimSetLeafNode(tree, (uint16_t)nodeIndex, SL_ConvertToString((uint16_t)name));
            }
            ++nodeIndex;
        }
    }

    return firstChildIndex;
}

/* Source: CoDUOMP.exe 0x004792e0..0x004793ea.
 * Name/signature: exact same-module Mac symbol
 * Scr_CheckAnimsDefined(unsigned short, unsigned short). */
void Scr_CheckAnimsDefined(uint16_t unresolvedRoot, uint16_t treeName)
{
    uint16_t child;
    for (child = FindNextSibling(unresolvedRoot);
         child != 0; child = FindNextSibling(child)) {
        const uint16_t animName =
            (uint16_t)GetVariableName(child);
        VariableValue *storedValue = GetVariableValueAddress(child);
        char *message;
        uint8_t *codePos;
        if (storedValue->payload == 0)
            continue;

        message = va(
            "animation '%s' not defined in anim tree '%s'",
            SL_ConvertToString(animName),
            SL_ConvertToString(treeName));
        codePos = (uint8_t *)storedValue->payload;
        /* 0x00479394..0x004793ab tests both ranges with short-circuit
         * branches. */
        if (!ScriptCode_IsLoadedCodePos(codePos) && !Scr_IsInDeveloperOpcodeMemory(codePos)) {
            Com_Error(ERR_DROP, "\x15" "%s", message);
        } else {
            CompileError2(codePos, "%s", message);
        }
    }
}

/* Source: CoDUOMP.exe 0x004793f0..0x004794b0.
 * Name/signature: exact same-module Mac symbol
 * Scr_PrecacheAnimationTree(unsigned short). */
void Scr_PrecacheAnimationTree(uint16_t sourceHandle)
{
    uint16_t child;
    for (child = FindNextSibling(sourceHandle);
         child != 0; child = FindNextSibling(child)) {
        const uint32_t name = GetVariableName(child);
        if (name >= SCRIPT_VARIABLE_NODE_COUNT)
            continue;

        if (GetVarType(child) == SCRIPT_VAR_OBJECT) {
            Scr_PrecacheAnimationTree(FindObject(child));
        } else {
            XAnimLoadFile(SL_ConvertToString((uint16_t)name),
                          Hunk_AllocXAnimPrecache);
        }
    }
}

/* Source: CoDUOMP.exe 0x004794b0..0x0047961e.
 * Name/signature: exact same-module Mac symbol
 * Scr_UsingTreeInternal(const char *, int *). */
uint16_t Scr_UsingTreeInternal(const char *filename, int32_t *treeIndex)
{
    uint16_t filenameHandle = Scr_CreateCanonicalFilename(filename);
    uint16_t treeSlot = FindVariable(
        script_animTreeRoot, filenameHandle);
    uint16_t tree;
    uint16_t root;

    /* 0x00479502/0x0047952c: each arm reads the active pool slot itself. */
    if (treeSlot == 0) {
        /* Retail 0x004794e2..0x00479524 has no registry capacity check. */
        treeSlot = GetVariable(script_animTreeRoot,
                                           filenameHandle);
        tree = GetObject(treeSlot);
        script_animTreeCounts[xanim_poolPayloadSlot]++;
        script_animTreeHandles[xanim_poolPayloadSlot][script_animTreeCounts[xanim_poolPayloadSlot]] =
            treeSlot;
        *treeIndex = script_animTreeCounts[xanim_poolPayloadSlot];
    } else {
        int32_t index;
        uint16_t *handles;
        tree = FindObject(treeSlot);
        *treeIndex = 0;

        /* 0x0047953d..0x00479560: the pool row is formed once and indexed
         * (`[ecx+esi*2]`), not strength-reduced to a walking pointer. */
        handles = script_animTreeHandles[xanim_poolPayloadSlot];
        for (index = SCRIPT_ANIM_TREE_FIRST_TABLE_INDEX;
             index <= script_animTreeCounts[xanim_poolPayloadSlot]; ++index) {
            if (handles[index] == treeSlot) {
                *treeIndex = index;
                break;
            }
        }
    }

    root = GetVariable(tree, SCRIPT_ANIM_TREE_ROOT_NODE_INDEX);
    root = GetArray(root);
    SL_RemoveRefToString(filenameHandle);
    return root;
}

/* Source: CoDUOMP.exe 0x00479620..0x00479650, recovered from an exporter
 * function-boundary gap.
 * Name and signature: exact same-module Mac symbol
 * Scr_UsingTree(const char *, unsigned int). The bad-name diagnostic and both
 * destination globals are independently matched by the recovered Linux
 * engine implementation. */
void Scr_UsingTree(const char *animTreeName, uint32_t sourcePos)
{
    if (Scr_IsIdentifier(animTreeName) == qfalse) {
        CompileError(sourcePos, "bad anim tree name");
        return;
    }

    script_currentTreeIndex =
        Scr_UsingTreeInternal(
            animTreeName, &script_activeAnimTreeHandle);
}

/* Source: CoDUOMP.exe 0x00479660..0x00479707.
 * Name/signature: exact same-module Mac symbol
 * Scr_LoadAnimTreeInternal(const char *, unsigned short, unsigned short).
 * The Windows compiler inlines the high-temporary-memory reset. */
bool Scr_LoadAnimTreeInternal(const char *animTreeName,
                              uint16_t parentHandle,
                              uint16_t treeHandle)
{
    char filename[MAX_QPATH];
    const char *savedSourcePos;
    char *source;
    const char *savedSourceFilename;

    /* Retail 0x0047967c formats with an unbounded sprintf and returns a C++
     * bool (0x0047969c xor al,al; 0x004796de xor eax,eax / cmp [..],ax /
     * setne al: the bool conversion of the array size). */
    sprintf(filename, "animtrees/%s.atr", animTreeName);
    savedSourcePos = script_sourcePos;
    source = Scr_AddSourceBuffer(filename, NULL, NULL);
    if (source == NULL)
        return false;

    savedSourceFilename = script_sourceFilename;
    script_sourceFilename = filename;
    Scr_AnimTreeParse(source, parentHandle, treeHandle);
    SCRIPT_HUNK_CLEAR_TEMP_HIGH();
    script_sourceFilename = savedSourceFilename;
    script_sourcePos = savedSourcePos;
    /* 0x004796de: the bool result (XOR EAX / SETNE) is formed here and
     * scheduled ahead of the two restores. */
    return GetArraySize(parentHandle) != 0;
}

/* Source: CoDUOMP.exe 0x00479710..0x0047997f.
 * Name/signature: exact same-module Mac symbol
 * Scr_LoadAnimTreeAtIndex(int, void *(*)(int)).  The maintained allocation
 * callback uses size_t so the same source naturally widens on native builds. */
void Scr_LoadAnimTreeAtIndex(int32_t treeIndex,
                             script_anim_tree_alloc_t alloc)
{
    /* 0x00479713/0x0047981d/0x00479963 read the active pool slot at each
     * use. */
    const uint16_t treeRecord = script_animTreeHandles[xanim_poolPayloadSlot][treeIndex];
    const uint16_t treeName =
        (uint16_t)GetVariableName(treeRecord);
    const uint16_t treeData = FindObject(treeRecord);

    uint16_t loadedTreeHandle = FindVariable(
        treeData, SCRIPT_ANIM_TREE_FIRST_CHILD_NODE_INDEX);
    uint16_t sourceHandle;
    uint16_t unresolvedRoot;
    int32_t nodeCount;
    const char *treeNameString;
    fileData_t *asset;
    char *name;
    XAnim *tree;
    uint16_t rootName;
    VariableValue value;
    if (loadedTreeHandle != 0)
        return;

    sourceHandle = FindVariable(
        treeData, SCRIPT_ANIM_TREE_ROOT_NODE_INDEX);
    if (sourceHandle == 0) {
        script_animTrees[xanim_poolPayloadSlot][treeIndex] = NULL;
        return;
    }

    unresolvedRoot = FindObject(sourceHandle);
    script_animCurrentTreeRoot = Scr_AllocArray();
    if (Scr_LoadAnimTreeInternal(SL_ConvertToString(treeName),
                                 script_animCurrentTreeRoot,
                                 unresolvedRoot) == qfalse) {
        RemoveVariable(script_animTreeRoot, treeName);
        RemoveRefToObject(script_animCurrentTreeRoot);
        script_animCurrentTreeRoot = 0;
        script_animTrees[xanim_poolPayloadSlot][treeIndex] = NULL;
        return;
    }

    nodeCount = Scr_GetAnimTreeSize(script_animCurrentTreeRoot);
    treeNameString = SL_ConvertToString(treeName);
    asset = FS_GetDataForFile("animtrees", treeNameString, ".atr");
    name = asset != NULL ? asset->name : "(savegame)";
    tree = XAnimAllocTree(name, (uint32_t)nodeCount, alloc);
    rootName = SL_GetStringOfLen(
        "root", SCRIPT_ANIM_STRING_USER_NONE, sizeof("root"),
        SCRIPT_ANIM_NAME_TYPE);

    ConnectScriptToAnim(unresolvedRoot, SCRIPT_ANIM_TREE_ROOT_NODE_INDEX,
                        treeName, rootName, treeIndex);
    SL_RemoveRefToString(rootName);
    Scr_CreateAnimationTree(script_animCurrentTreeRoot, unresolvedRoot,
                            tree, SCRIPT_ANIM_TREE_FIRST_CHILD_NODE_INDEX,
                            "root", SCRIPT_ANIM_TREE_ROOT_NODE_INDEX,
                            treeName, treeIndex);
    Scr_CheckAnimsDefined(unresolvedRoot, treeName);
    Scr_PrecacheAnimationTree(script_animCurrentTreeRoot);
    RemoveVariable(treeData, SCRIPT_ANIM_TREE_ROOT_NODE_INDEX);
    RemoveRefToObject(script_animCurrentTreeRoot);
    script_animCurrentTreeRoot = 0;

    value.type = SCRIPT_VAR_CODEPOS;
    value.payload = (uintptr_t)tree;
    loadedTreeHandle = GetVariable(
        treeData, SCRIPT_ANIM_TREE_FIRST_CHILD_NODE_INDEX);
    SetVariableValue(loadedTreeHandle, &value);
    XAnimSetupSyncNodes(tree);
    script_animTrees[xanim_poolPayloadSlot][treeIndex] = tree;
}

/* Source: CoDUOMP.exe 0x00479980..0x00479a28.
 *
 * The Linux body at 0x0809d1de..0x0809d28f performs the same lookup but its
 * source ABI returns the one-pointer script_anim_tree_ref_t aggregate through
 * a hidden destination pointer. Keep the complete ABI-specific functions
 * separate; the lookup and returned pointer value remain identical. */
script_anim_tree_ref_t CODUO_SCRIPT_CDECL Scr_FindAnimTree(const char *filename)
{
    uint16_t filenameHandle = Scr_CreateCanonicalFilename(filename);
    uint16_t treeSlot = FindVariable(
        script_animTreeRoot, filenameHandle);
    uint16_t tree;
    uint16_t rootChild;
    script_anim_tree_ref_t animTree;
    SL_RemoveRefToString(filenameHandle);

    /* 0x004799e3: the aggregate's NULL result is set once (ESI) before both
     * tests; the 4-byte aggregate returns in EAX. */
    animTree.tree = NULL;
    if (treeSlot == 0) {
        return animTree;
    }

    tree = FindObject(treeSlot);
    rootChild = FindVariable(
        tree, SCRIPT_ANIM_TREE_FIRST_CHILD_NODE_INDEX);
    if (rootChild == 0) {
        return animTree;
    }

    animTree.tree = (XAnim *)GetVariableValueAddress(rootChild)->payload;
    return animTree;
}

/* Source: CoDUOMP.exe 0x00479a30..0x00479ab6. */
void CODUO_SCRIPT_CDECL Scr_FindAnim(const char *treeName,
                                    const char *animName,
                                    scr_anim_t *animRef)
{
    uint16_t animHandle = SL_GetLowercaseString_(
        animName, SCRIPT_ANIM_STRING_USER_NONE, SCRIPT_ANIM_NAME_TYPE);
    int32_t treeIndex;

    /* 0x00479a49 pushes the source position before the tree lookup: the
     * lookup is an argument of the emit call. */
    Scr_EmitAnimationInternal((char *)animRef, animHandle,
                              Scr_UsingTreeInternal(treeName, &treeIndex),
                              SCRIPT_ANIM_SOURCE_NONE);
    SL_RemoveRefToString(animHandle);
}

/* Built with /GS: retail char-buffer functions in this unit check __security_cookie. */
#endif
