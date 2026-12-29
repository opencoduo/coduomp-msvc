#ifndef SCRIPT_SERIALIZATION_C_DECLS
#define SCRIPT_SERIALIZATION_C_DECLS
#include "reference_static_assert.h"
#include "script_memory.h"
#include "script_runtime_host.h"
#include "script_serialization.h"
#include "script_temp_memory.h"
#include "script_string.h"
#include "script_value.h"
#include "script_variable.h"



#include <string.h>

enum {
    SCRIPT_SERIALIZATION_FULL_OBJECT_ID_MAP_BYTES = 131072,
    SCRIPT_SERIALIZATION_VALUE_TYPE_MASK = 31,
    SCRIPT_SERIALIZATION_PERSISTENT_TYPE_MASK = 159,
    SCRIPT_SERIALIZATION_NAME_SHIFT = 8,
    SCRIPT_SERIALIZATION_SHORT_NAME_LIMIT = 65535,
    SCRIPT_SERIALIZATION_OBJECT_NAME_LIMIT = 131071,
    SCRIPT_SERIALIZATION_SHORT_NAME_END = 65536,
    SCRIPT_SERIALIZATION_OBJECT_NAME_END = 131072,
    SCRIPT_SERIALIZATION_OBJECT_NAME_BASE = 65536,
    SCRIPT_SERIALIZATION_STRING_TYPE = 14,
    SCRIPT_SERIALIZATION_MT_PERMANENT = 1
};


typedef enum script_serialization_child_name_type_e {
    SCRIPT_CHILD_NAME_SHORT = 0,
    SCRIPT_CHILD_NAME_INT = 1,
    SCRIPT_CHILD_NAME_STRING = 2,
    SCRIPT_CHILD_NAME_OBJECT = 3
} script_serialization_child_name_type_t;

REFERENCE_STATIC_ASSERT_MSG(scripting_script_serialization, __LINE__, offsetof(VariableStackBuffer, pos) == 4,
               "i386 saved-stack pos offset changed");
REFERENCE_STATIC_ASSERT_MSG(scripting_script_serialization, __LINE__, offsetof(VariableStackBuffer, size) == 8,
               "i386 saved-stack size offset changed");
REFERENCE_STATIC_ASSERT_MSG(scripting_script_serialization, __LINE__, offsetof(VariableStackBuffer, entries) == 12,
               "i386 saved-stack header size changed");

void AddSaveStack(VariableStackBuffer *stackValue);

/* Retail region 1 of scr_variable (C++ external definitions), 0x00a66b48..0x00b66b67 in c1-key order: scrVarGlob
 * (0x14 bytes through the import field buffer at 0x00a66b58), the save/load id map and cursor at
 * 0x00a66b5c/0x00a66b60, the indirection table and the variable nodes. script_idMap and script_varNodes are recovery
 * names chosen for key order. The id map and cursor are separate globals, not fields of scrVarGlob:
 * c2 reloads struct fields newest-first, and only two globals give Scr_LoadPre's cursor-first back-edge reload
 * (0x00487b45). */
scrVarGlob_t scrVarGlob;
uint16_t *script_idMap;
uint8_t *script_serializationCursor;
Variable script_variableIndirections[SCRIPT_VARIABLE_NODE_COUNT];
script_variable_node_t script_varNodes[SCRIPT_VARIABLE_NODE_COUNT];

/* Retail region 2 of scr_variable (explicit zero, declaration order), 0x0389fe3c..0x0389fe4f. */
scrClassMapRoots_t scrClassMapRoots = {0};
uint32_t script_codeChecksum = 0;
scrVarPub_t scrVarPub = {0};
#endif /* SCRIPT_SERIALIZATION_C_DECLS */

#if !defined(SCRIPT_SERIALIZATION_C_PIECE) || SCRIPT_SERIALIZATION_C_PIECE == 1
/* Source: CoDUOMP.exe 0x004861d0..0x004861f0. */
void WriteByte(uint8_t value)
{
    *TempMalloc(sizeof(value)) = value;
}

/* Source: CoDUOMP.exe 0x00486200..0x0048620f. */
uint8_t ReadByte(void)
{
    return *script_serializationCursor++;
}

/* Source: CoDUOMP.exe 0x00486210..0x00486234. */
void WriteShort(uint16_t value)
{
    *(uint16_t *)TempMalloc(sizeof(value)) = value;
}

/* Source: CoDUOMP.exe 0x00486240..0x00486252. */
uint16_t ReadShort(void)
{
    uint16_t value;

    memcpy(&value, script_serializationCursor, sizeof(value));
    script_serializationCursor += sizeof(value);
    return value;
}

/* Source: CoDUOMP.exe 0x00486260..0x004862b3. */
void WriteString(uint16_t stringValue)
{
    const char *s = SL_ConvertToString(stringValue);

    strcpy((char *)TempMalloc(strlen(s) + 1), s);
}

/* Source: CoDUOMP.exe 0x004862c0..0x004862ed.
 * Evidence: repaired function record. */
void SafeWriteString(uint16_t string)
{
    if (!string) {
        WriteByte(0);
    } else {
        WriteByte(1);
        WriteString(string);
    }
}

/* Source: CoDUOMP.exe 0x004862f0..0x00486329. */
uint16_t ReadString(void)
{
    const char *text = (const char *)script_serializationCursor;
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    size_t size = strlen(text) + 1;
    uint16_t string = SL_GetStringOfLen(
        text, 0, size, SCRIPT_SERIALIZATION_STRING_TYPE);

    script_serializationCursor += size;
    return string;
}

/* Source: CoDUOMP.exe 0x00486330..0x0048637c. */
uint16_t SafeReadString(void)
{
    uint16_t string;

    /* 0x00486330 inlines ReadByte (cursor in ECX, byte in AL); the empty
     * result is a separate dword zero at 0x0048637a. */
    if (ReadByte()) {
        string = ReadString();
    } else {
        string = 0;
    }
    return string;
}

/* Source: CoDUOMP.exe 0x00486380..0x004863a2. */
void WriteFloat(float value)
{
    *(float *)TempMalloc(sizeof(value)) = value;
}

/* Source: CoDUOMP.exe 0x004863b0..0x004863bf. */
float ReadFloat(void)
{
    float value = *(const float *)script_serializationCursor;

    script_serializationCursor += sizeof(value);
    return value;
}

/* Source: CoDUOMP.exe 0x004863c0..0x0048642e. */
void WriteVector(const vec3_t vector)
{
    WriteFloat(vector[0]);
    WriteFloat(vector[1]);
    WriteFloat(vector[2]);
}

/* Source: CoDUOMP.exe 0x00486430..0x00486486. */
uintptr_t ReadVector(void)
{
    vec3_t vector;

    /* CoDUOMP.exe 0x00486430 copies all three dwords without entering the x87
     * domain, preserving every serialized binary32 bit pattern verbatim; the
     * vector stays in its frame across the inlined AllocVectorCopy. */
    vector[0] = ReadFloat();
    vector[1] = ReadFloat();
    vector[2] = ReadFloat();
    return (uintptr_t)AllocVectorCopy(vector);
}

/* Source: CoDUOMP.exe 0x00486490..0x004864b2. */
void WriteInt(int32_t value)
{
    *(int32_t *)TempMalloc(sizeof(value)) = value;
}

/* Source: CoDUOMP.exe 0x004864c0..0x004864d1. */
int32_t ReadInt(void)
{
    int32_t value;

    memcpy(&value, script_serializationCursor, sizeof(value));
    script_serializationCursor += sizeof(value);
    return value;
}

/* Source: CoDUOMP.exe 0x004864e0..0x00486511. */
void WriteCodepos(const uint8_t *codePos)
{
    WriteInt(codePos ? codePos - script_codeBase : -1);
}

/* Source: CoDUOMP.exe 0x00486520..0x00486540. */
uint8_t *ReadCodepos(void)
{
    int32_t offset = ReadInt();

    return offset >= 0 ? script_codeBase + offset : NULL;
}

/* Source: CoDUOMP.exe 0x00486550..0x0048657e. */
void WriteId(uint16_t object)
{
    WriteShort(scrVarGlob.variableToObjectId[object]);
}

/* Source: CoDUOMP.exe 0x00486580..0x004865ab. */
uint16_t ReadId(void)
{
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    uint16_t object =
        script_idMap[ReadShort()];

    AddRefToObject(object);
    return object;
}

/* Source: CoDUOMP.exe 0x004865b0..0x004865da. */
void WriteBuffer(char *data, int size)
{
    Com_Memcpy(TempMalloc(size), data, size);
}

/* Source: CoDUOMP.exe 0x004865e0..0x004865fb. */
void ReadBuffer(char *data, int size)
{
    Com_Memcpy(data, script_serializationCursor, size);
    script_serializationCursor += size;
}

/* Source: CoDUOMP.exe 0x00486600..0x00486626. */
uint16_t Scr_ConvertThreadToSave(uint16_t thread)
{
    if (thread == 0) {
        return 0;
    }

    AddSaveObject(thread);
    return scrVarGlob.variableToObjectId[thread];
}

/* Source: CoDUOMP.exe 0x00486630..0x00486655. */
uint16_t Scr_ConvertThreadFromLoad(uint16_t handle)
{
    if (handle == 0) {
        return 0;
    }

    handle = script_idMap[handle];
    AddRefToObject(handle);
    return handle;
}

/* Source: CoDUOMP.exe 0x00486660..0x00486723. */
void WriteStack(VariableStackBuffer *stackBuf)
{
    unsigned short size;
    const unsigned char *buf;
    unsigned char type;
    VariableUnion u;

    size = stackBuf->size;
    WriteShort(size);
    WriteInt(stackBuf->time);
    WriteCodepos(stackBuf->pos);
    WriteId(stackBuf->localId);
    buf = (const unsigned char *)stackBuf->entries;
    while (size) {
        type = *buf++;
        u = *(const VariableUnion *)buf;
        buf += sizeof(VariableUnion);
        DoSaveEntryInternal(type, u);
        --size;
    }
}

/* Source: CoDUOMP.exe 0x00486730..0x004867e9. */
VariableStackBuffer *ReadStack(void)
{
    uint16_t entryCount = ReadShort();
    size_t frameSize = offsetof(VariableStackBuffer, entries) +
                       (size_t)entryCount * sizeof(VariableStackBufferEntry);
    VariableStackBuffer *frame = (VariableStackBuffer *)MT_Alloc(frameSize, MT_TYPE_STACK);
    uint16_t count;
    unsigned char *buf;
    VariableValue value;

    frame->size = entryCount;
    frame->time = (uint32_t)ReadInt();
    frame->pos = ReadCodepos();
    frame->localId = ReadId();

    buf = (unsigned char *)frame->entries;
    for (count = entryCount; count != 0; --count) {
        DoLoadEntryInternal(&value);
        *buf++ = (unsigned char)value.type;
        *(VariableUnion *)buf = value.u;
        buf += sizeof(VariableUnion);
    }
    return frame;
}

/* Source: CoDUOMP.exe 0x004867f0..0x0048683b.  The saved stack is a packed
 * byte stream of one type byte and one four-byte value per entry. */
void AddSaveStack(VariableStackBuffer *stackValue)
{
    const unsigned char *buf;
    unsigned short size;
    unsigned char type;
    VariableUnion u;

    AddSaveObject(stackValue->localId);
    size = stackValue->size;
    buf = (const unsigned char *)stackValue->entries;
    while (size) {
        type = *buf++;
        u = *(const VariableUnion *)buf;
        buf += sizeof(VariableUnion);
        ScriptSave_PrepareValue(type, u);
        --size;
    }
}

/* Source: CoDUOMP.exe 0x00486840..0x00486852.  The type arrives as a byte
 * and the value union stays on the stack for both tail calls. */
void ScriptSave_PrepareValue(unsigned char type, VariableUnion u)
{
    switch (type) {
    case SCRIPT_VAR_OBJECT:
        AddSaveObject((uint16_t)u.payload);
        break;
    case SCRIPT_VAR_STACK:
        AddSaveStack((VariableStackBuffer *)u.payload);
        break;
    }
}

/* Source: CoDUOMP.exe 0x00486860..0x00486880. */
void ScriptSave_PrepareValueObjectRefs(VariableValue *value)
{
    ScriptSave_PrepareValue(value->type & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK, value->u);
}
#endif

#if !defined(SCRIPT_SERIALIZATION_C_PIECE) || SCRIPT_SERIALIZATION_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00486900..0x0048699d. */
void DoSaveEntryInternal(unsigned char type, VariableUnion u)
{
    WriteByte(type);
    switch (type & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) {
    case SCRIPT_VAR_STRING:
    case SCRIPT_VAR_LOCALIZED_STRING:
        WriteString((uint16_t)u.payload);
        break;
    case SCRIPT_VAR_VECTOR:
        WriteVector((const float *)u.payload);
        break;
    case SCRIPT_VAR_FLOAT:
        WriteFloat(*(float *)&u);
        break;
    case SCRIPT_VAR_INT:
        WriteInt(u.payload);
        break;
    case SCRIPT_VAR_ANIMATION:
        WriteInt(u.payload);
        break;
    case SCRIPT_VAR_CODEPOS:
    case SCRIPT_VAR_FUNCTION:
        WriteCodepos((const uint8_t *)u.payload);
        break;
    case SCRIPT_VAR_OBJECT:
        WriteId((uint16_t)u.payload);
        break;
    case SCRIPT_VAR_STACK:
        WriteStack((VariableStackBuffer *)u.payload);
        break;
    }
}

/* Source: CoDUOMP.exe 0x004869d0..0x00486a7d. */
void DoSaveEntry(const VariableValue *value, uint32_t name, bool bArray)
{
    DoSaveEntryInternal(value->type, value->u);

    if (bArray && name < SCRIPT_SERIALIZATION_OBJECT_NAME_END) {
        if (name < SCRIPT_SERIALIZATION_SHORT_NAME_END) {
            WriteByte(SCRIPT_CHILD_NAME_STRING);
            WriteString((uint16_t)name);
        } else {
            WriteByte(SCRIPT_CHILD_NAME_OBJECT);
            WriteId((uint16_t)name);
        }
    } else if (name < SCRIPT_SERIALIZATION_SHORT_NAME_END) {
        WriteByte(SCRIPT_CHILD_NAME_SHORT);
        WriteShort((uint16_t)name);
    } else {
        WriteByte(SCRIPT_CHILD_NAME_INT);
        WriteInt((int32_t)name);
    }
}

/* Source: CoDUOMP.exe 0x00486a80..0x00486af2. */
void DoLoadEntryInternal(VariableValue *value)
{
    /* Mac DoLoadEntryInternal 0xbe7d0 calls ReadByte for the type and ReadInt
     * from separate INT and ANIMATION arms (retail merges them, 0x00486ac9);
     * that call shape gives retail's `mov cl,[eax]; movzx ecx,cl` (0x00486a85). */
    value->type = (script_variable_type_t)ReadByte();
    switch (value->type & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) {
    case SCRIPT_VAR_STRING:
    case SCRIPT_VAR_LOCALIZED_STRING:
        /* 0x00486aad stores only the low word. */
        value->u.halves.valueOrRefCount = ReadString();
        break;
    case SCRIPT_VAR_VECTOR:
        value->payload = ReadVector();
        break;
    case SCRIPT_VAR_FLOAT: {
        /* Reconstruction transcription fix: CoDUOMP.exe
         * 0x00486abb..0x00486ac8 and coduo_lnxded
         * 0x080a95f0..0x080a95fa both load/store one binary32 value and exit
         * this switch arm. The former Windows branch omitted that exit and
         * incorrectly fell through to the integer reader. */
        float floatValue = ReadFloat();

        value->payload = 0;
        memcpy(&value->payload, &floatValue, sizeof(floatValue));
        break;
    }
    case SCRIPT_VAR_INT:
        value->payload = (uint32_t)ReadInt();
        break;
    case SCRIPT_VAR_ANIMATION:
        value->payload = (uint32_t)ReadInt();
        break;
    case SCRIPT_VAR_CODEPOS:
    case SCRIPT_VAR_FUNCTION:
        value->payload = (uintptr_t)ReadCodepos();
        break;
    case SCRIPT_VAR_OBJECT:
        value->u.halves.valueOrRefCount = ReadId();
        break;
    case SCRIPT_VAR_STACK:
        value->payload = (uintptr_t)ReadStack();
        break;
    default:
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        break;
    }
}

/* Source: CoDUOMP.exe 0x00486b20..0x00486b7c. */
uint32_t DoLoadEntry(VariableValue *value)
{
    script_serialization_child_name_type_t nameType;
    DoLoadEntryInternal(value);

    nameType = (script_serialization_child_name_type_t)ReadByte();
    switch (nameType) {
    case SCRIPT_CHILD_NAME_SHORT:
        return ReadShort();
    case SCRIPT_CHILD_NAME_INT:
        return (uint32_t)ReadInt();
    case SCRIPT_CHILD_NAME_STRING:
        return ReadString();
    case SCRIPT_CHILD_NAME_OBJECT:
        return SCRIPT_SERIALIZATION_OBJECT_NAME_BASE +
               ReadId();
    default:
        return 0;
    }
}

/* Source: CoDUOMP.exe 0x00486b90..0x00486cc0. */
void AddSaveObject(uint16_t object)
{
    uint16_t child;
    script_variable_node_t *objectNode;
    uint32_t packedTypeIndex;
    unsigned char parentIsArray;
    if (scrVarGlob.variableToObjectId[object] != 0) {
        return;
    }

    scrVarGlob.savedObjectCount++;
    scrVarGlob.variableToObjectId[object] = scrVarGlob.savedObjectCount;
    script_idMap[scrVarGlob.savedObjectCount] = object;

    objectNode = &script_varNodes[object];
    packedTypeIndex = objectNode->packedTypeIndex;
    /* 0x00486bf7 keeps the array test as a byte (sete bl). */
    parentIsArray = (packedTypeIndex & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) == SCRIPT_VAR_ARRAY;

    for (child = FindNextSibling(object);
         child != 0; child = FindNextSibling(child)) {
        script_variable_node_t *childNode =
            &script_varNodes[child];

        if (parentIsArray) {
            uint32_t name = childNode->packedTypeIndex >>
                            SCRIPT_SERIALIZATION_NAME_SHIFT;
            if (name >= SCRIPT_SERIALIZATION_OBJECT_NAME_BASE &&
                name < SCRIPT_SERIALIZATION_OBJECT_NAME_END) {
                AddSaveObject((uint16_t)name);
            }
        }

        /* 0x00486c4d reads the child's type byte and value directly. */
        ScriptSave_PrepareValue((unsigned char)(childNode->packedTypeIndex & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK),
                                childNode->payload);
    }

    if ((packedTypeIndex & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) ==
        SCRIPT_VAR_THREAD) {
        AddSaveObject(
            objectNode->payload.halves.parentHandle);
    }
}
#endif

#if !defined(SCRIPT_SERIALIZATION_C_PIECE) || SCRIPT_SERIALIZATION_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00486f70..0x004871b2. */
void DoSaveObjectInfo(uint16_t object)
{
    script_variable_node_t *objectNode = &script_varNodes[object];
    unsigned char type;
    uint16_t child;
    bool parentIsArray;
    uint16_t childCount;

    /* 0x00486f85..0x00486f9c: one type byte is written; each kind test
     * masks it (Mac DoSaveObjectInfo__FUs 0xbe234). Under LTCG c2 masks
     * the dead type register in place (`and bl,0x1f`); an in-place `type &=`
     * raises type's priority above the loop-head child zero-extension and
     * restarts colouring before it. */
    type = (unsigned char)(objectNode->packedTypeIndex & SCRIPT_SERIALIZATION_PERSISTENT_TYPE_MASK);
    WriteByte(type);

    if ((type & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) == SCRIPT_VAR_THREAD) {
        WriteId(
            objectNode->payload.halves.parentHandle);
        SafeWriteString(
            (uint16_t)(objectNode->packedTypeIndex >>
                       SCRIPT_SERIALIZATION_NAME_SHIFT));
    } else if ((type & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) == SCRIPT_VAR_ENTITY ||
               (type & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) == SCRIPT_VAR_DEAD_ENTITY) {
        WriteShort(
            objectNode->payload.halves.parentHandle);
        WriteShort(
            (uint16_t)(objectNode->packedTypeIndex >>
                       SCRIPT_SERIALIZATION_NAME_SHIFT));
    }

    /* 0x0048704a re-reads the object's type for the array test.  parentIsArray is a bool like DoSaveEntry's Mac
     * parameter; an unsigned char local would add the bool normalisation at the call. */
    parentIsArray = (objectNode->packedTypeIndex & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) == SCRIPT_VAR_ARRAY;
    childCount = 0;
    for (child = FindNextSibling(object);
         child != 0; child = FindNextSibling(child)) {
        ++childCount;
    }
    WriteShort(childCount);

    for (child = FindNextSibling(object);
         child != 0; child = FindNextSibling(child)) {
        script_variable_node_t *childNode =
            &script_varNodes[child];
        VariableValue value;

        /* 0x0048715e reads the type as a byte (`xor ecx,ecx; mov cl`). */
        value.type = (script_variable_type_t)(
            (unsigned char)childNode->packedTypeIndex &
            SCRIPT_SERIALIZATION_PERSISTENT_TYPE_MASK);
        value.payload = childNode->payload.valuePayload;
        DoSaveEntry(
            &value,
            childNode->packedTypeIndex >>
                SCRIPT_SERIALIZATION_NAME_SHIFT,
            parentIsArray);
    }
}

/* Source: CoDUOMP.exe 0x004871c0..0x0048737a. */
void DoLoadObjectInfo(uint16_t object)
{
    /* Statement shape follows coduo_lnxded 0x080a9b6e: the saved type byte
     * replaces the low type bits, each object kind tests `type & 31`, and the
     * child node is addressed through one indirection expression. */
    script_variable_node_t *objectNode;
    unsigned char type;
    unsigned char parentIsArray;
    uint16_t childCount;
    int index;
    uint32_t name;
    script_variable_node_t *childNode;
    VariableValue value;

    objectNode = &script_varNodes[object];
    type = ReadByte();
    objectNode->packedTypeIndex &= ~SCRIPT_SERIALIZATION_VALUE_TYPE_MASK;
    objectNode->packedTypeIndex |= type;

    if ((type & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) == SCRIPT_VAR_THREAD) {
        objectNode->payload.halves.parentHandle = ReadId();
        objectNode->packedTypeIndex |= SafeReadString() << SCRIPT_SERIALIZATION_NAME_SHIFT;
    } else if ((type & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) == SCRIPT_VAR_ENTITY || (type & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) == SCRIPT_VAR_DEAD_ENTITY) {
        objectNode->payload.halves.parentHandle = ReadShort();
        objectNode->packedTypeIndex |= ReadShort() << SCRIPT_SERIALIZATION_NAME_SHIFT;
    } else if ((type & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) == SCRIPT_VAR_ARRAY) {
        objectNode->payload.halves.parentHandle = 0;
    }

    parentIsArray = (type & SCRIPT_SERIALIZATION_VALUE_TYPE_MASK) == SCRIPT_VAR_ARRAY;
    childCount = ReadShort();

    for (index = 0; index < childCount; ++index) {
        name = DoLoadEntry(&value);
        childNode = &script_varNodes[script_variableIndirections[GetVariableIndexInternal(object, name)].valueIndex];

        if (parentIsArray) {
            if (name < SCRIPT_SERIALIZATION_SHORT_NAME_END) {
                SL_RemoveRefToString((uint16_t)name);
            } else if (name < SCRIPT_SERIALIZATION_OBJECT_NAME_END) {
                RemoveRefToObject((uint16_t)name);
            }
        }

        childNode->packedTypeIndex |= value.type;
        childNode->payload.valuePayload = value.payload;
    }
}

/* Source: CoDUOMP.exe 0x00487380..0x00487527. */
void Scr_SavePre(void *file)
{
    uint32_t index;
    scrVarGlob.variableToObjectId = (uint16_t *)Hunk_AllocateTempMemoryHighInternal(
        SCRIPT_SERIALIZATION_FULL_OBJECT_ID_MAP_BYTES);
    script_idMap = (uint16_t *)Hunk_AllocateTempMemoryHighInternal(
        SCRIPT_SERIALIZATION_FULL_OBJECT_ID_MAP_BYTES);
    Com_Memset(scrVarGlob.variableToObjectId, 0,
               SCRIPT_SERIALIZATION_FULL_OBJECT_ID_MAP_BYTES);
    scrVarGlob.savedObjectCount = 0;

    AddSaveObject(script_levelObject);
    AddSaveObject(script_gameObject);
    AddSaveObject(scrVarPub.timeArrayHandle);
    AddSaveObject(scrVmPub.pauseArrayHandle);

    for (index = 0;
         index < scrVarGlob.entityTypeUsageCount; ++index) {
        uint16_t entityType = FindObject(
            FindVariable(scrClassMapRoots.entityTypeClassMapRoot,
                                     index));
        uint16_t classType;
        AddSaveObject(entityType);

        classType = FindObject(
            FindVariable(scrClassMapRoots.classMapRoot, index));
        AddSaveObject(classType);
    }

    /* 0x00487515/0x0048751e reuse the caller's argument slot for the two
     * tail calls, so the save callback keeps its unused file argument. */
    ScriptSave_PrepareValueObjectRefs(
        GetVariableValueAddress(script_animObject));
}

/* Source: CoDUOMP.exe 0x00487530..0x00487558.
 * Name: same-module Mac symbol WriteGameEntry() (Mac 0xbde50). MSVC retains
 * this root-value writer and also inlines it into Scr_SavePost. */
void WriteGameEntry(void)
{
    DoSaveEntryInternal(script_varNodes[script_animObject].packedTypeIndex & SCRIPT_SERIALIZATION_PERSISTENT_TYPE_MASK,
                        script_varNodes[script_animObject].payload);
}

/* Source: CoDUOMP.exe 0x00487560..0x004875b9. */
void ReadGameEntry(void)
{
    uint16_t valueHandle = AllocValue();
    VariableValue value;

    /* CoDUOMP.exe 0x00487560 inlines AllocValue as AllocVariable plus the
     * occupied flags. coduo_lnxded 0x080a9e6e calls AllocValue at 0x080a69fa;
     * the old Linux reconstruction incorrectly allocated an array object. */
    script_animObject = valueHandle;
    DoLoadEntryInternal(&value);
    /* 0x004875a6 indexes the node array directly (no node pointer). */
    script_varNodes[script_animObject].packedTypeIndex |= value.type;
    script_varNodes[script_animObject].payload.valuePayload = value.payload;
}

/* Source: CoDUOMP.exe 0x004875c0..0x0048789e. */
void Scr_SavePost(void)
{
    uint32_t index;
    uint32_t objectId;
    WriteInt((int32_t)script_currentTimeKey);
    WriteShort(scrVarGlob.savedObjectCount);

    for (objectId = 1;
         objectId <= scrVarGlob.savedObjectCount; ++objectId) {
        /* A named object handle (one more caller symbol ahead of the inlined
         * entity-loop WriteId) gives retail's size-first temp-memory sum
         * `lea eax,[edi+esi]` at 0x00487834. */
        uint16_t objectVariable = script_idMap[objectId];

        DoSaveObjectInfo(objectVariable);
    }

    WriteGameEntry();
    WriteId(script_levelObject);
    WriteId(script_gameObject);
    WriteId(scrVarPub.timeArrayHandle);
    WriteId(scrVmPub.pauseArrayHandle);

    for (index = 0;
         index < scrVarGlob.entityTypeUsageCount; ++index) {
        uint16_t entityType = FindObject(
            FindVariable(scrClassMapRoots.entityTypeClassMapRoot,
                                     index));
        WriteId(entityType);
    }
}

/* Source: CoDUOMP.exe 0x004878a0..0x004878aa. */
void Scr_SaveShutdown(void)
{
    Hunk_ClearTempMemoryHigh();
}

/* Source: CoDUOMP.exe 0x004878b0..0x00487ba6. */
void Scr_LoadPre(void)
{
    uint32_t saveDataSize;
    uint32_t index;
    uint32_t objectId;
    VariableValue value;

    script_serializationCursor = (uint8_t *)Scr_LoadRead(sizeof(saveDataSize));
    memcpy(&saveDataSize, script_serializationCursor,
           sizeof(saveDataSize));
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    script_serializationCursor = (uint8_t *)Scr_LoadRead(saveDataSize);

    script_currentTimeKey = (uint32_t)ReadInt();
    scrVarGlob.savedObjectCount = ReadShort();
    scrVarGlob.variableToObjectId = (uint16_t *)Hunk_AllocateTempMemoryInternal(
        SCRIPT_SERIALIZATION_FULL_OBJECT_ID_MAP_BYTES);
    script_idMap = (uint16_t *)Hunk_AllocateTempMemoryInternal(
        ((size_t)scrVarGlob.savedObjectCount + 1) *
        sizeof(script_idMap[0]));

    for (objectId = 1;
         objectId <= scrVarGlob.savedObjectCount; ++objectId) {
        uint16_t object = AllocObject();

        script_idMap[objectId] = object;
        scrVarGlob.variableToObjectId[object] = (uint16_t)objectId;
    }

    for (objectId = 1;
         objectId <= scrVarGlob.savedObjectCount; ++objectId) {
        DoLoadObjectInfo(
            script_idMap[objectId]);
    }

    ReadGameEntry();
    script_levelObject = ReadId();
    script_gameObject = ReadId();
    scrVarPub.timeArrayHandle = ReadId();
    scrVmPub.pauseArrayHandle = ReadId();

    /* 0x00487b39: the type is stored once, ahead of the loop test. */
    value.type = SCRIPT_VAR_OBJECT;
    for (index = 0;
         index < scrVarGlob.entityTypeUsageCount; ++index) {
        uint16_t classEntry;

        /* 0x00487b76 stores only the low word of the payload. */
        value.u.halves.valueOrRefCount = ReadId();
        classEntry = FindVariable(
            scrClassMapRoots.entityTypeClassMapRoot, index);

        SetVariableValue(classEntry, &value);
    }
}

/* Source: CoDUOMP.exe 0x00487bb0..0x00487cb8. */
void Scr_LoadShutdown(void)
{
    uint32_t objectId;
    for (objectId = 1;
         objectId <= scrVarGlob.savedObjectCount; ++objectId) {
        RemoveRefToObject(script_idMap[objectId]);
    }

    Hunk_FreeTempMemory(script_idMap);
    Hunk_FreeTempMemory(scrVarGlob.variableToObjectId);
}
#endif
