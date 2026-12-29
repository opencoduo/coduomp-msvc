#include "script_value.h"
#include "script_runtime_host.h"
#include "script_string.h"
#include "script_variable.h"

enum {
    SCRIPT_IMPORT_ERROR_PARAMETER_CONTAINER = 1,
    SCRIPT_ARRAY_TYPE_MASK = 31,
    SCRIPT_ARRAY_NAME_SHIFT = 8
};

/* Source: CoDUOMP.exe 0x00485630..0x004858ec.
 * Name and signature: same-module Mac symbol
 * FindArrayVariableByValue(unsigned short, VariableValue *). The second value slot is
 * scratch storage used only while resolving an engine-backed key/value
 * carrier; values[0] remains the requested array index. Retail places this
 * body directly before EvalArrayRef and keeps RemoveRefToObject out of line in
 * the inlined value release (0x004856b3). */
uint16_t FindArrayVariableByValue(uint16_t handle, VariableValue values[2])
{
    /* Locals follow coduo_lnxded 0x080a8506: the container value is a
     * VariableValue copy released through RemoveRefToValue, and the array
     * node is addressed before its type test. */
    script_variable_node_t *node;
    script_variable_node_t *entryValue;
    VariableValue value;
    uint16_t id;
    uint16_t indirection;

    node = &script_varNodes[handle];
    value.type = (script_variable_type_t)(node->packedTypeIndex & SCRIPT_ARRAY_TYPE_MASK);
    value.payload = node->payload.valuePayload;

    while (value.type != SCRIPT_VAR_OBJECT) {
        if (value.type != SCRIPT_VAR_KEY_VALUE) {
            scrVmPubPost.errorParameterIndex = SCRIPT_IMPORT_ERROR_PARAMETER_CONTAINER;
            Scr_Error(va("%s is not an array", script_variableTypeNames[value.type]));
            break;
        }

        ScriptRuntime_GetObjectFieldValue((int32_t)(node->packedTypeIndex >> SCRIPT_ARRAY_NAME_SHIFT), node->payload.halves.valueOrRefCount, node->payload.halves.parentHandle, &values[1]);
        value = values[1];
        RemoveRefToValue(&value);
    }

    id = value.u.halves.valueOrRefCount;
    entryValue = &script_varNodes[id];
    if ((entryValue->packedTypeIndex & SCRIPT_ARRAY_TYPE_MASK) != SCRIPT_VAR_ARRAY) {
        scrVmPubPost.errorParameterIndex = SCRIPT_IMPORT_ERROR_PARAMETER_CONTAINER;
        Scr_Error(va("%s is not an array", script_variableTypeNames[entryValue->packedTypeIndex & SCRIPT_ARRAY_TYPE_MASK]));
    }

    if (values[0].type == SCRIPT_VAR_INT) {
        if (IsValidArrayIndex((uint32_t)values[0].payload)) {
            indirection = FindArrayVariableIndex(value.u.halves.valueOrRefCount, (uint32_t)values[0].payload);
            if (indirection != 0) {
                return script_variableIndirections[indirection].valueIndex;
            }
        } else {
            Scr_Error(va("array index %d out of range", (int32_t)values[0].payload));
        }
    } else if (values[0].type == SCRIPT_VAR_STRING) {
        indirection = FindVariableIndexInternal(value.u.halves.valueOrRefCount, values[0].u.halves.valueOrRefCount);
        if (indirection != 0) {
            SL_RemoveRefToString(values[0].u.halves.valueOrRefCount);
            return script_variableIndirections[indirection].valueIndex;
        }
    } else {
        Scr_Error(va("%s is not an array index", script_variableTypeNames[values[0].type]));
    }

    Scr_Error("array index does not exist");
    return 0;
}

/* Source: CoDUOMP.exe 0x00485910..0x00485c77.
 * Retail relies on Scr_Error not returning: the string and vector container
 * errors fall through to the generic one and then into the array test, and
 * the index-range error falls into the string-index test. The copied
 * container value stays in [esp+0x10]/[esp+0x14]; a new array replaces its
 * low word before the node payload is stored from the copy. */
uint16_t EvalArrayRef(uint16_t handle, VariableValue index[2])
{
    script_variable_node_t *node;
    script_variable_node_t *objectNode;
    VariableValue value;
    uint16_t object;
    uint16_t child;

    node = &script_varNodes[handle];
    value.type = (script_variable_type_t)(node->packedTypeIndex & SCRIPT_ARRAY_TYPE_MASK);
    value.payload = node->payload.valuePayload;

    for (;;) {
        if (value.type == SCRIPT_VAR_UNDEFINED) {
            value.u.halves.valueOrRefCount = Scr_AllocArray();
            node->packedTypeIndex |= SCRIPT_VAR_OBJECT;
            /* 0x00485ab4 jumps to the copy path's payload store at
             * 0x00485b96. */
            goto storeArray;
        }

        if (value.type == SCRIPT_VAR_OBJECT) {
            break;
        }

        if (value.type != SCRIPT_VAR_KEY_VALUE) {
            scrVmPubPost.errorParameterIndex = SCRIPT_IMPORT_ERROR_PARAMETER_CONTAINER;
            switch (value.type) {
            case SCRIPT_VAR_STRING:
                Scr_Error("string characters cannot be individually changed");
            case SCRIPT_VAR_VECTOR:
                Scr_Error("vector components cannot be individually changed");
            default:
                Scr_Error(va("%s is not an array", script_variableTypeNames[value.type]));
            }
            break;
        }

        ScriptRuntime_GetObjectFieldValue((int32_t)(node->packedTypeIndex >> SCRIPT_ARRAY_NAME_SHIFT), node->payload.halves.valueOrRefCount, node->payload.halves.parentHandle, &index[1]);
        value = index[1];
        RemoveRefToValueOfType(value.type, value.u);
    }

    objectNode = &script_varNodes[value.u.halves.valueOrRefCount];
    if ((objectNode->packedTypeIndex & SCRIPT_ARRAY_TYPE_MASK) != SCRIPT_VAR_ARRAY) {
        scrVmPubPost.errorParameterIndex = SCRIPT_IMPORT_ERROR_PARAMETER_CONTAINER;
        Scr_Error(va("%s is not an array", script_variableTypeNames[objectNode->packedTypeIndex & SCRIPT_ARRAY_TYPE_MASK]));
    }

    if (objectNode->payload.halves.valueOrRefCount != 0) {
        object = value.u.halves.valueOrRefCount;
        RemoveRefToObject(object);
        value.u.halves.valueOrRefCount = Scr_AllocArray();
        CopyArray(object, value.u.halves.valueOrRefCount);
storeArray:
        node->payload.valuePayload = value.payload;
    }

    if (index->type == SCRIPT_VAR_INT) {
        if (IsValidArrayIndex((uint32_t)index->payload)) {
            return GetArrayVariable(value.u.halves.valueOrRefCount, (int32_t)index->payload);
        }
        Scr_Error(va("array index %d out of range", (int32_t)index->payload));
    }

    if (index->type == SCRIPT_VAR_STRING) {
        /* Open-coded GetVariable: retail reloads the string id between the
         * index widen and the table read (0x00485c00..0x00485c06); the
         * GetVariable call form schedules it after. */
        child = script_variableIndirections[GetVariableIndexInternal(value.u.halves.valueOrRefCount, index->u.halves.valueOrRefCount)].valueIndex;
        SL_RemoveRefToString(index->u.halves.valueOrRefCount);
        return child;
    }

    Scr_Error(va("%s is not an array index", script_variableTypeNames[index->type]));
    return 0;
}

/* Source: CoDUOMP.exe 0x00485ca0..0x00485fd2.
 * Retail relies on Scr_Error not returning: the container-type error falls
 * into the array test and the index-range error into the string-index test.
 * The node pointer stays in [esp+0x14] and the copied container payload in
 * [esp+0x18]; its reference is released from the copy. */
void ClearArray(uint16_t handle, VariableValue index[2])
{
    script_variable_node_t *node;
    script_variable_node_t *objectNode;
    VariableValue value;
    uint16_t object;

    node = &script_varNodes[handle];
    value.type = (script_variable_type_t)(node->packedTypeIndex & SCRIPT_ARRAY_TYPE_MASK);
    value.payload = node->payload.valuePayload;

    while (value.type != SCRIPT_VAR_OBJECT) {
        if (value.type != SCRIPT_VAR_KEY_VALUE) {
            scrVmPubPost.errorParameterIndex = SCRIPT_IMPORT_ERROR_PARAMETER_CONTAINER;
            Scr_Error(va("%s is not an array", script_variableTypeNames[value.type]));
            break;
        }

        ScriptRuntime_GetObjectFieldValue((int32_t)(node->packedTypeIndex >> SCRIPT_ARRAY_NAME_SHIFT), node->payload.halves.valueOrRefCount, node->payload.halves.parentHandle, &index[1]);
        value = index[1];
        RemoveRefToValueOfType(value.type, value.u);
    }

    objectNode = &script_varNodes[value.u.halves.valueOrRefCount];
    if ((objectNode->packedTypeIndex & SCRIPT_ARRAY_TYPE_MASK) != SCRIPT_VAR_ARRAY) {
        scrVmPubPost.errorParameterIndex = SCRIPT_IMPORT_ERROR_PARAMETER_CONTAINER;
        Scr_Error(va("%s is not an array", script_variableTypeNames[objectNode->packedTypeIndex & SCRIPT_ARRAY_TYPE_MASK]));
    }

    if (objectNode->payload.halves.valueOrRefCount != 0) {
        object = value.u.halves.valueOrRefCount;
        RemoveRefToObject(object);
        value.u.halves.valueOrRefCount = Scr_AllocArray();
        CopyArray(object, value.u.halves.valueOrRefCount);
        node->payload.valuePayload = value.payload;
    }

    if (index->type == SCRIPT_VAR_INT) {
        if (IsValidArrayIndex((uint32_t)index->payload)) {
            SafeRemoveArrayVariable(value.u.halves.valueOrRefCount, index->payload);
            return;
        }
        Scr_Error(va("array index %d out of range", (int32_t)index->payload));
    }

    if (index->type == SCRIPT_VAR_STRING) {
        SafeRemoveVariable(value.u.halves.valueOrRefCount, index->u.halves.valueOrRefCount);
        SL_RemoveRefToString(index->u.halves.valueOrRefCount);
        return;
    }

    Scr_Error(va("%s is not an array index", script_variableTypeNames[index->type]));
}
