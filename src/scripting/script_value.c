#ifndef SCRIPT_VALUE_C_DECLS
#define SCRIPT_VALUE_C_DECLS
/* C++ in CoDUOMP.exe: the error paths inline ScriptRuntime_RaiseError's
 * throw of ScriptErrorClass (_CxxThrowException 0x00580193, throw info
 * 0x005bde14; Scr_Error 0x00490a76). */
#include "script_cpp_compat.h"
#include "compat/coduo_compiler.h"
#include "script_value.h"
#include "script_runtime_host.h"
#include "script_memory.h"
#include "script_string.h"
#include "script_variable.h"
#include "script_error_reporting.h"
#include "reference_client_crt.h"
#include "reference_client_crt.h"
#include "math/q_math.h"

#include <math.h>

#include <stdlib.h>
#include <string.h>



#ifndef SCRIPT_VARIABLE_TYPE_MASK
#define SCRIPT_VARIABLE_TYPE_MASK 31
#endif
enum {
    SCRIPT_TIME_MASK = 0x00ffffff,
    SCRIPT_FLOAT_ABS_MASK = 0x7fffffff,
    SCRIPT_STRING_RUNTIME_TYPE = 14,
    SCRIPT_VECTOR_COMPONENT_COUNT = 3,
    SCRIPT_SINGLE_CHAR_STRING_SIZE = 2
};

#define SCRIPT_FLOAT_EQUALITY_EPSILON 0.000001f /* 0x358637bd */
#endif /* SCRIPT_VALUE_C_DECLS */

#if !defined(SCRIPT_VALUE_C_PIECE) || SCRIPT_VALUE_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00479010..0x00479038. */
uint32_t CODUO_SCRIPT_CDECL Scr_GetAnimsIndex(XAnim *tree)
{
    int32_t index;
    XAnim **anims;

    anims = script_animTrees[xanim_poolPayloadSlot];
    index = script_animTreeCounts[xanim_poolPayloadSlot];
    for (; index; --index) {
        if (anims[index] == tree) {
            break;
        }
    }
    return index;
}

/* Source: CoDUOMP.exe 0x00479040..0x00479055. */
XAnim *Scr_GetAnims(uint32_t treeIndex)
{
    return script_animTrees[xanim_poolPayloadSlot][treeIndex];
}
#endif

#if !defined(SCRIPT_VALUE_C_PIECE) || SCRIPT_VALUE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00484b90..0x00484c35. */
void GetSizeValue(VariableValue *value)
{
    if (value->type == SCRIPT_VAR_OBJECT) {
        uint16_t object = (uint16_t)value->payload;
        script_variable_node_t *entryValue = &script_varNodes[object];

        value->type = SCRIPT_VAR_INT;
        /* One store of the selected size (0x00484bc0/0x00484bd2). */
        value->payload = (entryValue->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK) == SCRIPT_VAR_ARRAY
                             ? entryValue->payload.halves.parentHandle
                             : 1;
        RemoveRefToObject(object);
        return;
    }

    if (value->type == SCRIPT_VAR_STRING) {
        uint16_t string = (uint16_t)value->payload;

        value->type = SCRIPT_VAR_INT;
        value->payload = strlen(SL_ConvertToString(string));
        SL_RemoveRefToString(string);
        return;
    }

    Scr_Error(va("size cannot be applied to %s",
                 script_variableTypeNames[value->type]));
}
#endif

#if !defined(SCRIPT_VALUE_C_PIECE) || SCRIPT_VALUE_C_PIECE == 3
/* Source: CoDUOMP.exe 0x00484da0..0x00484e60. */
uint16_t CastFieldObject(VariableValue *value)
{
    if (value->type == SCRIPT_VAR_OBJECT) {
        /* 0x00484dc5 tests the object type with a signed compare (JGE) and
         * reuses it for the error message; the temporary value stores only
         * the 16-bit handle (0x00484ddb). */
        script_variable_type_t objectType = (script_variable_type_t)GetVarType(value->u.halves.valueOrRefCount);

        if (objectType < SCRIPT_VAR_ARRAY) {
            VariableValue objectValue;

            objectValue.type = SCRIPT_VAR_OBJECT;
            objectValue.u.halves.valueOrRefCount = value->u.halves.valueOrRefCount;
            SetVariableValue(scrVarPub.tempValueHandle, &objectValue);
            return objectValue.u.halves.valueOrRefCount;
        }

        Scr_Error(va("%s is not an object", script_variableTypeNames[objectType]));
    }

    Scr_Error(va("%s is not an object",
                 script_variableTypeNames[value->type]));
    return 0;
}
#endif

#if !defined(SCRIPT_VALUE_C_PIECE) || SCRIPT_VALUE_C_PIECE == 4
/* Source: CoDUOMP.exe 0x004853c0..0x00485624. */
void EvalArray(VariableValue *index,
                               VariableValue *container)
{
    uint32_t component;
    const char *string;
    uint16_t stringHandle;
    script_variable_node_t *entryValue;
    uint16_t child;

    /* Retail 0x004853c0 relies on Scr_Error not returning: each error falls
     * into the next case, as in the original switch. */
    switch (container->type) {
    case SCRIPT_VAR_STRING:
        /* coduo_lnxded 0x080a81b4: the index is read from the value, not
         * held in a local. */
        if (index->type == SCRIPT_VAR_INT) {
            if ((int32_t)index->payload >= 0) {
                stringHandle = container->u.halves.valueOrRefCount;
                string = SL_ConvertToString(stringHandle);
                if ((size_t)index->payload < strlen(string)) {
                    char singleChar[SCRIPT_SINGLE_CHAR_STRING_SIZE];

                    index->type = SCRIPT_VAR_STRING;
                    singleChar[0] = string[index->payload];
                    singleChar[1] = '\0';
                    index->u.halves.valueOrRefCount = SL_GetStringOfLen(
                        singleChar, 0, sizeof(singleChar),
                        SCRIPT_STRING_RUNTIME_TYPE);
                    SL_RemoveRefToString(stringHandle);
                    return;
                }
            }
            Scr_Error(va("string index %d out of range", (int32_t)index->payload));
        }
        Scr_Error(va("%s is not a string index",
                     script_variableTypeNames[index->type]));
    case SCRIPT_VAR_VECTOR:
        if (index->type == SCRIPT_VAR_INT) {
            component = (uint32_t)index->payload;
            if (component < SCRIPT_VECTOR_COMPONENT_COUNT) {
                const float *vector = (const float *)container->payload;

                index->type = SCRIPT_VAR_FLOAT;
                memcpy(&index->payload, &vector[component], sizeof(float));
                RemoveRefToVector(vector);
                return;
            }
            Scr_Error(va("vector index %d out of range", (int32_t)component));
        }
        Scr_Error(va("%s is not a vector index",
                     script_variableTypeNames[index->type]));
    case SCRIPT_VAR_OBJECT:
        /* coduo_lnxded 0x080a8356: the container node pointer is formed
         * before its type is tested. */
        entryValue = &script_varNodes[container->u.halves.valueOrRefCount];
        if ((entryValue->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK) != SCRIPT_VAR_ARRAY) {
            scrVmPubPost.errorParameterIndex = 1;
            Scr_Error(va("%s is not an array",
                         script_variableTypeNames[entryValue->packedTypeIndex & SCRIPT_VARIABLE_TYPE_MASK]));
        }

        switch (index->type) {
        case SCRIPT_VAR_INT:
            if (IsValidArrayIndex((int32_t)index->payload)) {
                child = FindArrayVariable(container->u.halves.valueOrRefCount,
                                          (int32_t)index->payload);
                break;
            }
            Scr_Error(va("array index %d out of range", (int32_t)index->payload));
        case SCRIPT_VAR_STRING:
            child = FindVariable(container->u.halves.valueOrRefCount, index->u.halves.valueOrRefCount);
            SL_RemoveRefToString(index->u.halves.valueOrRefCount);
            break;
        default:
            Scr_Error(va("%s is not an array index",
                         script_variableTypeNames[index->type]));
            return;
        }

        if (child != 0) {
            GetVariableValue(child, index);
            AddRefToValue(index);
            RemoveRefToObject(container->u.halves.valueOrRefCount);
            return;
        }

        RemoveRefToObject(container->u.halves.valueOrRefCount);
        index->type = SCRIPT_VAR_UNDEFINED;
        return;
    default:
        scrVmPubPost.errorParameterIndex = 1;
        Scr_Error(va("%s is not an array, string, or vector",
                     script_variableTypeNames[container->type]));
        return;
    }
}
#endif

#if !defined(SCRIPT_VALUE_C_PIECE) || SCRIPT_VALUE_C_PIECE == 5
/* Source: CoDUOMP.exe 0x004884e0..0x00488514. */
unsigned char ScriptRuntime_StringStartsWithZeroLiteral(const char *s)
{
    while (*s <= ' ') {
        if (*s == '\0') {
            return 0;
        }
        s++;
    }

    if (*s == '-' || *s == '+') {
        s++;
    }
    if (*s == '0') {
        return 1;
    }
    /* 0x00488509: the '.' test branches back to the shared zero return; the
     * final byte test is a SETE in AL. */
    if (*s != '.') {
        return 0;
    }
    if (s[1] == '0') {
        return 1;
    }
    return 0;
}

/* Source: CoDUOMP.exe 0x00488520..0x0048860c. */
unsigned char CastBool(VariableValue *value)
{
    if (value->type == SCRIPT_VAR_FLOAT) {
        /* 0x00488528 reads the float in place. */
        value->type = SCRIPT_VAR_INT;
        value->payload = *(float *)&value->payload != 0.0f;
        return qtrue;
    }

    if (value->type == SCRIPT_VAR_STRING) {
        uint16_t string = (uint16_t)value->payload;
        const char *text = SL_ConvertToString(string);

        value->payload = coduo_compat_atoi(text) != 0 ? qtrue : qfalse;
        if (value->payload == qfalse &&
            ScriptRuntime_StringStartsWithZeroLiteral(
                SL_ConvertToString(string)) == qfalse) {
            scrVmPub.errorMessage =
                va("cannot cast \"%s\" to bool",
                   SL_ConvertToString(string));
            SL_RemoveRefToString(string);
            value->type = SCRIPT_VAR_UNDEFINED;
            return qfalse;
        }

        value->type = SCRIPT_VAR_INT;
        SL_RemoveRefToString(string);
        return qtrue;
    }

    scrVmPub.errorMessage =
        va("cannot cast %s to bool",
           script_variableTypeNames[value->type]);
    RemoveRefToValue(value);
    value->type = SCRIPT_VAR_UNDEFINED;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00488610..0x004886d9. */
unsigned char CastInt(VariableValue *value)
{
    if (value->type == SCRIPT_VAR_INT) {
        return qtrue;
    }

    if (value->type == SCRIPT_VAR_FLOAT) {
        /* 0x0048861d: FLD of the payload in place, then _ftol. */
        value->type = SCRIPT_VAR_INT;
        value->payload = (int32_t)*(float *)&value->payload;
        return qtrue;
    }

    if (value->type == SCRIPT_VAR_STRING) {
        uint16_t string = (uint16_t)value->payload;
        const char *text = SL_ConvertToString(string);
        int32_t intValue = coduo_compat_atoi(text);

        value->payload = (uint32_t)intValue;
        if (intValue == 0 &&
            ScriptRuntime_StringStartsWithZeroLiteral(
                SL_ConvertToString(string)) == qfalse) {
            scrVmPub.errorMessage =
                va("cannot cast \"%s\" to int",
                   SL_ConvertToString(string));
            SL_RemoveRefToString(string);
            value->type = SCRIPT_VAR_UNDEFINED;
            return qfalse;
        }

        value->type = SCRIPT_VAR_INT;
        SL_RemoveRefToString(string);
        return qtrue;
    }

    scrVmPub.errorMessage =
        va("cannot cast %s to int",
           script_variableTypeNames[value->type]);
    RemoveRefToValue(value);
    value->type = SCRIPT_VAR_UNDEFINED;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004886e0..0x004887b5. */
unsigned char CastFloat(VariableValue *value)
{
    if (value->type == SCRIPT_VAR_FLOAT) {
        return qtrue;
    }

    if (value->type == SCRIPT_VAR_INT) {
        /* 0x004886ed: FILD/FSTP in place. */
        value->type = SCRIPT_VAR_FLOAT;
        *(float *)&value->payload = (float)(int32_t)value->payload;
        return qtrue;
    }

    if (value->type == SCRIPT_VAR_STRING) {
        uint16_t string = (uint16_t)value->payload;
        /* atof returns a double; the original stores the float32-narrowed
         * value to the payload (FST) but performs the zero test against a
         * float 0.0 constant on the un-narrowed double still in ST(0)
         * (FUCOMPP at 0x00488731): MSVC keeps the stored value in ST(0).
         * Testing the narrowed float instead would reject sub-float-min
         * nonzero strings like "1e-300", which the DLL accepts as 0.0. */
        *(float *)&value->payload =
            (float)coduo_compat_atof(SL_ConvertToString(string));
        if (*(float *)&value->payload == 0.0f &&
            ScriptRuntime_StringStartsWithZeroLiteral(
                SL_ConvertToString(string)) == qfalse) {
            scrVmPub.errorMessage =
                va("cannot cast \"%s\" to float",
                   SL_ConvertToString(string));
            SL_RemoveRefToString(string);
            value->type = SCRIPT_VAR_UNDEFINED;
            return qfalse;
        }

        value->type = SCRIPT_VAR_FLOAT;
        SL_RemoveRefToString(string);
        return qtrue;
    }

    scrVmPub.errorMessage =
        va("cannot cast %s to float",
           script_variableTypeNames[value->type]);
    RemoveRefToValue(value);
    value->type = SCRIPT_VAR_UNDEFINED;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004887c0..0x00488852. */
unsigned char CastString(VariableValue *value)
{
    /* 0x004887c3: a compare chain in this order, storing the new string's
     * low word. */
    if (value->type == SCRIPT_VAR_STRING) {
        return qtrue;
    }
    if (value->type == SCRIPT_VAR_INT) {
        value->type = SCRIPT_VAR_STRING;
        value->u.halves.valueOrRefCount =
            SL_GetStringForInt((int32_t)value->payload);
        return qtrue;
    }
    if (value->type == SCRIPT_VAR_FLOAT) {
        value->type = SCRIPT_VAR_STRING;
        value->u.halves.valueOrRefCount =
            SL_GetStringForFloat(*(float *)&value->payload);
        return qtrue;
    }
    if (value->type == SCRIPT_VAR_VECTOR) {
        const float *vector = (const float *)value->payload;

        value->type = SCRIPT_VAR_STRING;
        value->u.halves.valueOrRefCount = SL_GetStringForVector(vector);
        RemoveRefToVector(vector);
        return qtrue;
    }

    scrVmPub.errorMessage =
        va("cannot cast %s to string",
           script_variableTypeNames[value->type]);
    RemoveRefToValue(value);
    value->type = SCRIPT_VAR_UNDEFINED;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00488860..0x00488895.
 * Name: exact same-module Mac symbol CastIString. The original operation is
 * a type assertion: it does not convert ordinary strings to localized
 * strings. */
unsigned char CastIString(VariableValue *value)
{
    if (value->type == SCRIPT_VAR_LOCALIZED_STRING)
        return qtrue;

    scrVmPub.errorMessage =
        va("cannot cast %s to istring",
           script_variableTypeNames[value->type]);
    RemoveRefToValue(value);
    value->type = SCRIPT_VAR_UNDEFINED;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004888a0..0x004888d5.
 * Name: exact same-module Mac symbol CastVector. */
unsigned char CastVector(VariableValue *value)
{
    if (value->type == SCRIPT_VAR_VECTOR)
        return qtrue;

    scrVmPub.errorMessage =
        va("cannot cast %s to vector",
           script_variableTypeNames[value->type]);
    RemoveRefToValue(value);
    value->type = SCRIPT_VAR_UNDEFINED;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x004888e0..0x00488915.
 * Name: exact same-module Mac symbol CastPointer. "Pointer" is the script
 * VM's object-handle value type, not a native host pointer. */
unsigned char CastPointer(VariableValue *value)
{
    if (value->type == SCRIPT_VAR_OBJECT)
        return qtrue;

    scrVmPub.errorMessage =
        va("cannot cast %s to object",
           script_variableTypeNames[value->type]);
    RemoveRefToValue(value);
    value->type = SCRIPT_VAR_UNDEFINED;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00488920..0x004889b5. */
void CastVector2(VariableValue values[3])
{
    vec3_t vector;
    int32_t index;

    for (index = 2; index >= 0; --index) {
        if (CastFloat(&values[index]) != qfalse) {
            memcpy(&vector[2 - index], &values[index].payload,
                   sizeof(vector[0]));
        } else {
            scrVmPubPost.errorParameterIndex = index;
            ScriptRuntime_RaiseError();
        }
    }

    /* 0x00488976: the type is stored before the inlined AllocVectorCopy. */
    values[0].type = SCRIPT_VAR_VECTOR;
    values[0].payload = (uintptr_t)AllocVectorCopy(vector);
}

/* Source: CoDUOMP.exe 0x004889d0..0x00488a8c. */
void ClearVector(VariableValue values[3])
{
    int32_t index;
    for (index = 2; index >= 0; --index) {
        RemoveRefToValue(&values[index]);
    }
    values[0].type = SCRIPT_VAR_UNDEFINED;
}

/* Source: CoDUOMP.exe 0x00488ab0..0x00488b4d. */
void UnmatchingTypesError(VariableValue *left,
                                        VariableValue *right)
{
    scrVmPub.errorMessage =
        va("pair has unmatching types '%s' and '%s'",
           script_variableTypeNames[scrVmPubHead.coerceLeftType],
           script_variableTypeNames[scrVmPub.coerceRightType]);
    RemoveRefToValue(left);
    left->type = SCRIPT_VAR_UNDEFINED;
    RemoveRefToValue(right);
    right->type = SCRIPT_VAR_UNDEFINED;
}

/* Source: CoDUOMP.exe 0x00488b90..0x00488cca.
 * Retail
 * dispatches both orders with switch dec-chains; a string side's unmatched
 * case falls into the float case's int test (0x00488bd4, 0x00488c5d), and
 * the result is a byte (`mov al,1` / `xor al,al`). */
unsigned char CastWeakerPair(VariableValue *left,
                                     VariableValue *right)
{
    scrVmPubHead.coerceLeftType = left->type;
    scrVmPub.coerceRightType = right->type;

    if (scrVmPubHead.coerceLeftType == scrVmPub.coerceRightType) {
        return qtrue;
    }

    if (scrVmPubHead.coerceLeftType < scrVmPub.coerceRightType) {
        switch (scrVmPubHead.coerceLeftType) {
        case SCRIPT_VAR_STRING:
            switch (scrVmPub.coerceRightType) {
            case SCRIPT_VAR_INT:
                right->type = SCRIPT_VAR_STRING;
                right->u.halves.valueOrRefCount =
                    SL_GetStringForInt((int32_t)right->payload);
                return qtrue;
            case SCRIPT_VAR_FLOAT:
                right->type = SCRIPT_VAR_STRING;
                right->u.halves.valueOrRefCount =
                    SL_GetStringForFloat(*(float *)&right->payload);
                return qtrue;
            case SCRIPT_VAR_VECTOR: {
                const float *vector = (const float *)right->payload;

                right->type = SCRIPT_VAR_STRING;
                right->u.halves.valueOrRefCount =
                    SL_GetStringForVector(vector);
                RemoveRefToVector(vector);
                return qtrue;
            }
            }
            /* fall through */
        case SCRIPT_VAR_FLOAT:
            if (scrVmPub.coerceRightType == SCRIPT_VAR_INT) {
                right->type = SCRIPT_VAR_FLOAT;
                *(float *)&right->payload = (float)(int32_t)right->payload;
                return qtrue;
            }
            break;
        }
    } else {
        switch (scrVmPub.coerceRightType) {
        case SCRIPT_VAR_STRING:
            switch (scrVmPubHead.coerceLeftType) {
            case SCRIPT_VAR_INT:
                left->type = SCRIPT_VAR_STRING;
                left->u.halves.valueOrRefCount =
                    SL_GetStringForInt((int32_t)left->payload);
                return qtrue;
            case SCRIPT_VAR_FLOAT:
                left->type = SCRIPT_VAR_STRING;
                left->u.halves.valueOrRefCount =
                    SL_GetStringForFloat(*(float *)&left->payload);
                return qtrue;
            case SCRIPT_VAR_VECTOR: {
                const float *vector = (const float *)left->payload;

                left->type = SCRIPT_VAR_STRING;
                left->u.halves.valueOrRefCount =
                    SL_GetStringForVector(vector);
                RemoveRefToVector(vector);
                return qtrue;
            }
            }
            /* fall through */
        case SCRIPT_VAR_FLOAT:
            if (scrVmPubHead.coerceLeftType == SCRIPT_VAR_INT) {
                left->type = SCRIPT_VAR_FLOAT;
                *(float *)&left->payload = (float)(int32_t)left->payload;
                return qtrue;
            }
            break;
        }
    }

    UnmatchingTypesError(left, right);
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00488cd0..0x00488cd7.
 * Name and source signature: same-module Mac overload
 * CastWeakerPair(VariableValue *). The retained Windows thunk forms the
 * address of values[1] and tail-calls the two-pointer implementation. */
unsigned char CastWeakerPairValues(VariableValue values[2])
{
    return CastWeakerPair(&values[0], &values[1]);
}

/* Source: CoDUOMP.exe 0x00488ce0..0x00488e38. */
unsigned char CheckEquality(VariableValue *left, VariableValue *right)
{
    int tempInt;

    if (!CastWeakerPair(left, right)) {
        return 0;
    }

    /* Case order follows coduo_lnxded 0x080ab30e; the separate animation
     * arm tail-merges into the integer compare (0x00488e12..0x00488e19).
     * Each reference arm stores the integer type before its compare and
     * releases both operands before the result store. */
    switch (left->type) {
    case SCRIPT_VAR_UNDEFINED:
        left->type = SCRIPT_VAR_INT;
        left->payload = 1;
        return 1;

    case SCRIPT_VAR_INT:
        left->payload = left->payload == right->payload;
        return 1;

    case SCRIPT_VAR_FLOAT:
        left->type = SCRIPT_VAR_INT;
        /* 0x00488d27..0x00488d39: inlined Q_fabs. */
        left->payload = Q_fabs(*(float *)&left->payload - *(float *)&right->payload) < SCRIPT_FLOAT_EQUALITY_EPSILON;
        return 1;

    case SCRIPT_VAR_STRING:
    case SCRIPT_VAR_LOCALIZED_STRING:
        left->type = SCRIPT_VAR_INT;
        tempInt = left->u.halves.valueOrRefCount == right->u.halves.valueOrRefCount;
        SL_RemoveRefToString(left->u.halves.valueOrRefCount);
        SL_RemoveRefToString(right->u.halves.valueOrRefCount);
        left->payload = tempInt;
        return 1;

    case SCRIPT_VAR_VECTOR:
        left->type = SCRIPT_VAR_INT;
        tempInt = ((const float *)left->payload)[0] == ((const float *)right->payload)[0] &&
                  ((const float *)left->payload)[1] == ((const float *)right->payload)[1] &&
                  ((const float *)left->payload)[2] == ((const float *)right->payload)[2];
        RemoveRefToVector((const float *)left->payload);
        RemoveRefToVector((const float *)right->payload);
        left->payload = tempInt;
        return 1;

    case SCRIPT_VAR_OBJECT:
        left->type = SCRIPT_VAR_INT;
        tempInt = left->u.halves.valueOrRefCount == right->u.halves.valueOrRefCount;
        RemoveRefToObject(left->u.halves.valueOrRefCount);
        RemoveRefToObject(right->u.halves.valueOrRefCount);
        left->payload = tempInt;
        return 1;

    case SCRIPT_VAR_ANIMATION:
        left->type = SCRIPT_VAR_INT;
        left->payload = left->payload == right->payload;
        return 1;

    default:
        UnmatchingTypesError(left, right);
        return 0;
    }
}
#endif

#if !defined(SCRIPT_VALUE_C_PIECE) || SCRIPT_VALUE_C_PIECE == 6
/* Source: CoDUOMP.exe 0x0048ef50..0x0048f08b.
 * The original inlines the type-specific release switch implemented by
 * RemoveRefToValue. */
void IncInParam(void)
{
    while (script_vmParamNum != 0) {
        RemoveRefToValue(scrVmPub.valueStackTop);
        --scrVmPub.valueStackTop;
        --script_vmParamNum;
    }

    ++scrVmPub.valueStackTop;
    ++scrVmPubPost.valueStackDepth;
    if (scrVmPub.valueStackTop > script_stackTop) {
        Com_Error(ERR_DROP,
                  "\x15Internal script stack overflow");
    }
}
#endif

#if !defined(SCRIPT_VALUE_C_PIECE) || SCRIPT_VALUE_C_PIECE == 7
qboolean Scr_IsSystemActive(qboolean unused)
{
    (void)unused;
    return scrVarPub.timeArrayHandle != 0 ? qtrue : qfalse;
}

/* Source: CoDUOMP.exe 0x0048fb50..0x0048fbf2. */
qboolean Scr_GetBool(uint32_t index)
{
    if (index < script_vmParamNum) {
        VariableValue *value = &scrVmPub.valueStackTop[-(int32_t)index];
        if (value->type == SCRIPT_VAR_INT) {
            return value->payload != 0 ? qtrue : qfalse;
        }
        /* 0x0048fb8b rereads valueStackTop after the cast and returns the
         * cast payload unnormalized. */
        if (CastBool(value) != qfalse) {
            return (qboolean)scrVmPub.valueStackTop[-(int32_t)index].payload;
        }

        scrVmPubPost.errorParameterIndex = (int32_t)index + 1;
        ScriptRuntime_RaiseError();
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
    return qfalse;
}

/* Source: CoDUOMP.exe 0x0048fc00..0x0048fc8e. */
int32_t Scr_GetInt(uint32_t index)
{
    if (index < script_vmParamNum) {
        /* 0x0048fc29 rereads valueStackTop after the cast. */
        if (CastInt(&scrVmPub.valueStackTop[-(int32_t)index]) != qfalse) {
            return (int32_t)(uint32_t)scrVmPub.valueStackTop[-(int32_t)index].payload;
        }

        scrVmPubPost.errorParameterIndex = (int32_t)index + 1;
        ScriptRuntime_RaiseError();
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
    return 0;
}

/* Source: CoDUOMP.exe 0x0048fc90..0x0048fdc8. */
scr_anim_t Scr_GetAnim(uint32_t index, XAnimTree *runtimeTree)
{
    scr_anim_t animRef;

    if (index < script_vmParamNum) {
        /* 0x0048fd3e/0x0048fd50 re-read the stack top for each use. */
        if (scrVmPub.valueStackTop[-(int32_t)index].type == SCRIPT_VAR_ANIMATION) {
            memcpy(&animRef, &scrVmPub.valueStackTop[-(int32_t)index].payload, sizeof(animRef));
            if (runtimeTree == NULL) {
                return animRef;
            }

            /* coduo_lnxded 0x080af762 re-evaluates the tree lookups for the
             * comparison and for each message argument. */
            if (Scr_GetAnims(animRef.treeIndex) == XAnimGetAnims(runtimeTree)) {
                return animRef;
            }

            scrVmPub.errorMessage =
                va("anim '%s' in animtree '%s' does not belong to the "
                   "entity's animtree '%s'",
                   XAnimGetAnimName(Scr_GetAnims(animRef.treeIndex), animRef.animIndex),
                   XAnimGetAnimTreeDebugName(Scr_GetAnims(animRef.treeIndex)),
                   XAnimGetAnimTreeDebugName(XAnimGetAnims(runtimeTree)));
        } else {
            scrVmPub.errorMessage =
                va("cannot cast %s to anim",
                   script_variableTypeNames[scrVmPub.valueStackTop[-(int32_t)index].type]);
        }

        RemoveRefToValue(&scrVmPub.valueStackTop[-(int32_t)index]);
        scrVmPub.valueStackTop[-(int32_t)index].type = SCRIPT_VAR_UNDEFINED;
        scrVmPubPost.errorParameterIndex = (int32_t)index + 1;
        ScriptRuntime_RaiseError();
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
    /* 0x0048fdb0: the zero result is stored only after the error call. */
    animRef.animIndex = 0;
    animRef.treeIndex = 0;
    return animRef;
}

/* Source: CoDUOMP.exe 0x0048fdd0..0x0048fefe. */
XAnim *Scr_GetAnimTree(uint32_t index)
{
    XAnim **anims;

    /* 0x0048fde3: every stack-slot access rereads valueStackTop. */
    if (index < script_vmParamNum) {
        if (scrVmPub.valueStackTop[-(int32_t)index].type == SCRIPT_VAR_INT) {
            if ((uint32_t)scrVmPub.valueStackTop[-(int32_t)index].payload <= (uint32_t)script_animTreeCounts[xanim_poolPayloadSlot]) {
                /* 0x0048fe0e tests the slot through its address and returns
                 * the reloaded element (the LEA at 0x0048fe17 stays live). */
                anims = &script_animTrees[xanim_poolPayloadSlot][scrVmPub.valueStackTop[-(int32_t)index].payload];
                if (*anims != NULL) {
                    return script_animTrees[xanim_poolPayloadSlot][scrVmPub.valueStackTop[-(int32_t)index].payload];
                }
            }
            scrVmPub.errorMessage = "bad anim tree";
        } else {
            scrVmPub.errorMessage =
                va("cannot cast %s to animtree",
                   script_variableTypeNames[scrVmPub.valueStackTop[-(int32_t)index].type]);
        }

        RemoveRefToValue(&scrVmPub.valueStackTop[-(int32_t)index]);
        scrVmPub.valueStackTop[-(int32_t)index].type = SCRIPT_VAR_UNDEFINED;
        scrVmPubPost.errorParameterIndex = (int32_t)index + 1;
        ScriptRuntime_RaiseError();
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
    return script_animTrees[xanim_poolPayloadSlot][0];
}

/* Source: CoDUOMP.exe 0x0048ff00..0x0048ff92. */
float Scr_GetFloat(uint32_t index)
{
    if (index < script_vmParamNum) {
        /* 0x0048ff29 rereads valueStackTop after the cast. */
        if (CastFloat(&scrVmPub.valueStackTop[-(int32_t)index]) != qfalse) {
            return *(float *)&scrVmPub.valueStackTop[-(int32_t)index].payload;
        }

        scrVmPubPost.errorParameterIndex = (int32_t)index + 1;
        ScriptRuntime_RaiseError();
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
    return 0.0f;
}

/* Source: CoDUOMP.exe 0x0048ffa0..0x00490030. */
uint16_t Scr_GetConstString(uint32_t index)
{
    if (index < script_vmParamNum) {
        /* 0x0048ffc9 rereads valueStackTop after the cast. */
        if (CastString(&scrVmPub.valueStackTop[-(int32_t)index]) != qfalse) {
            return (uint16_t)scrVmPub.valueStackTop[-(int32_t)index].payload;
        }

        scrVmPubPost.errorParameterIndex = (int32_t)index + 1;
        ScriptRuntime_RaiseError();
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
    return 0;
}

/* Source: CoDUOMP.exe 0x00490040..0x00490062. */
const char *Scr_GetString(uint32_t index)
{
    uint16_t string = Scr_GetConstString(index);

    return string != 0 ? SL_ConvertToString(string) : NULL;
}

/* Source: CoDUOMP.exe 0x00490070..0x004901b7. */
const char *Scr_GetDebugString(uint32_t index)
{
    if (index < script_vmParamNum) {
        script_variable_type_t originalType;
        script_variable_type_t debugType;
        const char *debugString;

        /* 0x00490012: the slot is addressed once before CastString and
         * reread from valueStackTop after it. */
        originalType = scrVmPub.valueStackTop[-(int32_t)index].type;
        /* 0x00490098: the plain type is the fall-through arm. */
        if (originalType != SCRIPT_VAR_OBJECT) {
            debugType = originalType;
        } else {
            debugType = (script_variable_type_t)GetVarType((uint16_t)scrVmPub.valueStackTop[-(int32_t)index].payload);
        }

        debugString = script_variableTypeNames[debugType];
        if (CastString(&scrVmPub.valueStackTop[-(int32_t)index]) != qfalse) {
            /* The original tests the coerced handle and returns NULL when it
             * is 0 (CMP AX,CX / JZ 0x004900e2) rather than resolving handle 0
             * to a non-NULL &stringTable[0] pointer. Matches the sibling
             * Scr_GetString. */
            uint16_t string = (uint16_t)scrVmPub.valueStackTop[-(int32_t)index].payload;
            return string != 0 ? SL_ConvertToString(string) : NULL;
        }

        scrVmPub.errorMessage = NULL;
        scrVmPubHead.errorSource = NULL;
        scrVmPubPost.errorParameterIndex = 0;

        if (originalType == SCRIPT_VAR_ANIMATION) {
            scr_anim_t animRef;

            memcpy(&animRef, &scrVmPub.valueStackTop[-(int32_t)index].payload, sizeof(animRef));
            return XAnimGetAnimName(Scr_GetAnims(animRef.treeIndex), animRef.animIndex);
        }
        if (originalType == SCRIPT_VAR_LOCALIZED_STRING) {
            /* 0x00490149..0x00490163: retail converts the localized string
             * only after CastString has failed, released the value's
             * reference and cleared its type; the payload word is still
             * read. */
            return SL_ConvertToString((uint16_t)scrVmPub.valueStackTop[-(int32_t)index].payload);
        }

        return debugString;
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
    return NULL;
}

/* Source: CoDUOMP.exe 0x004901c0..0x0049026d. */
uint16_t Scr_GetConstIString(uint32_t index)
{
    if (index < script_vmParamNum) {
        VariableValue *value = &scrVmPub.valueStackTop[-(int32_t)index];
        if (CastIString(value) != qfalse) {
            return (uint16_t)value->payload;
        }

        scrVmPubPost.errorParameterIndex = (int32_t)index + 1;
        ScriptRuntime_RaiseError();
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
    return 0;
}

/* Source: CoDUOMP.exe 0x00490270..0x00490292. */
const char *Scr_GetIString(uint32_t index)
{
    uint16_t string = Scr_GetConstIString(index);

    return string != 0 ? SL_ConvertToString(string) : NULL;
}

/* Source: CoDUOMP.exe 0x004902a0..0x00490361. */
void Scr_GetVector(uint32_t index, vec3_t vector)
{
    if (index < script_vmParamNum) {
        VariableValue *value = &scrVmPub.valueStackTop[-(int32_t)index];
        if (CastVector(value) != qfalse) {
            /* 0x00490332 rereads the payload pointer for each component. */
            vector[0] = ((const float *)value->payload)[0];
            vector[1] = ((const float *)value->payload)[1];
            vector[2] = ((const float *)value->payload)[2];
            return;
        }

        scrVmPubPost.errorParameterIndex = (int32_t)index + 1;
        ScriptRuntime_RaiseError();
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
}

/* Source: CoDUOMP.exe 0x00490370..0x004903fd. */
uint32_t Scr_GetFunc(uint32_t index)
{
    if (index < script_vmParamNum) {
        if (scrVmPub.valueStackTop[-(int32_t)index].type == SCRIPT_VAR_FUNCTION) {
            return (uint32_t)((const uint8_t *)scrVmPub.valueStackTop[-(int32_t)index].payload - script_codeBase);
        }

        scrVmPub.errorMessage = "not a function";
        scrVmPubPost.errorParameterIndex = (int32_t)index + 1;
        ScriptRuntime_RaiseError();
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
    return 0;
}

/* Source: CoDUOMP.exe 0x00490400..0x00490528.
 * 0x0049047b zero-extends the 16-bit entity field into EAX (dword result,
 * as the Linux game-import slot declares it). The type test indexes the node
 * array and the entity arm goes through a node pointer, so the packed word is
 * read twice (0x0049045d/0x0049046b). */
uint32_t
Scr_GetEntityNum(uint32_t index, int32_t *classNum)
{
    if (index < script_vmParamNum) {
        VariableValue *value = &scrVmPub.valueStackTop[-(int32_t)index];
        if (CastPointer(value) != qfalse) {
            uint16_t object = (uint16_t)value->payload;
            script_variable_type_t objectType =
                (script_variable_type_t)(script_varNodes[object].packedTypeIndex &
                                         SCRIPT_VARIABLE_TYPE_MASK);

            if (objectType == SCRIPT_VAR_ENTITY) {
                script_variable_node_t *entValue = &script_varNodes[object];

                *classNum = (int32_t)(entValue->packedTypeIndex >> 8);
                return entValue->payload.halves.parentHandle;
            }

            scrVmPub.errorMessage =
                va("cannot cast %s to entity",
                   script_variableTypeNames[objectType]);
        }

        scrVmPubPost.errorParameterIndex = (int32_t)index + 1;
        ScriptRuntime_RaiseError();
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
    return 0;
}

/* Source: CoDUOMP.exe 0x00490530..0x00490594. */
script_variable_type_t Scr_GetType(uint32_t index)
{
    if (index < script_vmParamNum) {
        return scrVmPub.valueStackTop[-(int32_t)index].type;
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
    return SCRIPT_VAR_UNDEFINED;
}

/* Source: CoDUOMP.exe 0x004905a0..0x00490635. */
script_variable_type_t Scr_GetPointerType(uint32_t index)
{
    if (index < script_vmParamNum) {
        if (scrVmPub.valueStackTop[-(int32_t)index].type == SCRIPT_VAR_OBJECT) {
            return (script_variable_type_t)GetVarType((uint16_t)scrVmPub.valueStackTop[-(int32_t)index].payload);
        }

        Scr_Error(va("parameter %d is not a pointer", index + 1));
    }

    Scr_Error(va("parameter %d does not exist", index + 1));
    return SCRIPT_VAR_UNDEFINED;
}

uint32_t Scr_GetNumParam(void)
{
    return script_vmParamNum;
}

/* Source: CoDUOMP.exe 0x00490650..0x00490667. */
void Scr_AddBool(qboolean value)
{
    IncInParam();
    scrVmPub.valueStackTop->type = SCRIPT_VAR_INT;
    scrVmPub.valueStackTop->payload = (uintptr_t)(uint32_t)value;
}

/* Source: CoDUOMP.exe 0x00490670..0x00490687. */
void Scr_AddInt(int32_t value)
{
    IncInParam();
    scrVmPub.valueStackTop->type = SCRIPT_VAR_INT;
    scrVmPub.valueStackTop->payload = (uintptr_t)(uint32_t)value;
}

/* Source: CoDUOMP.exe 0x00490690..0x004906a7. */
void Scr_AddFloat(float value)
{
    uint32_t payload;

    IncInParam();
    memcpy(&payload, &value, sizeof(payload));
    scrVmPub.valueStackTop->type = SCRIPT_VAR_FLOAT;
    scrVmPub.valueStackTop->payload = payload;
}

/* Source: CoDUOMP.exe 0x004906b0..0x004906c7. */
void Scr_AddAnim(uint32_t value)
{
    IncInParam();
    scrVmPub.valueStackTop->type = SCRIPT_VAR_ANIMATION;
    scrVmPub.valueStackTop->payload = value;
}

/* Source: CoDUOMP.exe 0x004906d0..0x004906e1. */
void Scr_AddUndefined(void)
{
    IncInParam();
    scrVmPub.valueStackTop->type = SCRIPT_VAR_UNDEFINED;
}

/* Source: CoDUOMP.exe 0x004906f0..0x00490717. */
void Scr_AddObject(uint16_t object)
{
    IncInParam();
    scrVmPub.valueStackTop->type = SCRIPT_VAR_OBJECT;
    /* 0x4906f0 stores only the low word of the value. */
    scrVmPub.valueStackTop->u.halves.valueOrRefCount = object;
    AddRefToObject(object);
}

/* Source: CoDUOMP.exe 0x00490720..0x00490758. */
void Scr_AddEntityNum(int32_t entityNum, int32_t classNum)
{
    uint16_t entId = Scr_GetEntityId(entityNum, classNum);

    /* 0x0049073f stores the low word of the value before the type. */
    IncInParam();
    scrVmPub.valueStackTop->u.halves.valueOrRefCount = entId;
    scrVmPub.valueStackTop->type = SCRIPT_VAR_OBJECT;
    AddRefToObject(entId);
}

/* Source: CoDUOMP.exe 0x00490760..0x004907e6. */
void Scr_AddStruct(void)
{
    uint16_t object = AllocObject();

    Scr_AddObject(object);
    RemoveRefToObject(object);
}

/* Source: CoDUOMP.exe 0x004907f0..0x00490832. */
void Scr_AddString(const char *value)
{
    IncInParam();
    scrVmPub.valueStackTop->type = SCRIPT_VAR_STRING;
    scrVmPub.valueStackTop->u.halves.valueOrRefCount = SL_GetString(value, 0);
}

/* Source: CoDUOMP.exe 0x00490840..0x00490882. */
void Scr_AddIString(const char *value)
{
    IncInParam();
    scrVmPub.valueStackTop->type = SCRIPT_VAR_LOCALIZED_STRING;
    scrVmPub.valueStackTop->u.halves.valueOrRefCount = SL_GetString(value, 0);
}

/* Source: CoDUOMP.exe 0x00490890..0x004908b9. */
void Scr_AddConstString(uint16_t value)
{
    VariableValue *top;

    IncInParam();
    /* 0x490895 loads the stack top into EAX before the value (CX); 0x49089f
     * stores only the low word of the value. Type before value in source:
     * the inlined copy in NotifyServerNotetrack (0x00499374) stores the type
     * first, and this body still schedules the value store first. */
    top = scrVmPub.valueStackTop;
    top->type = SCRIPT_VAR_STRING;
    top->u.halves.valueOrRefCount = value;
    SL_AddRefToString(value);
}

/* Source: CoDUOMP.exe 0x004908c0..0x00490907. */
void Scr_AddVector(const vec3_t vector)
{
    IncInParam();
    scrVmPub.valueStackTop->type = SCRIPT_VAR_VECTOR;
    scrVmPub.valueStackTop->payload = (uintptr_t)AllocVectorCopy(vector);
}

/* Source: CoDUOMP.exe 0x00490910..0x00490958. */
void Scr_MakeArray(void)
{
    IncInParam();
    scrVmPub.valueStackTop->type = SCRIPT_VAR_OBJECT;
    scrVmPub.valueStackTop->u.halves.valueOrRefCount = Scr_AllocArray();
}

/* Source: CoDUOMP.exe 0x00490960..0x004909d5. */
void Scr_AddArray(void)
{
    uint16_t array;
    uint16_t child;
    --scrVmPub.valueStackTop;
    --scrVmPubPost.valueStackDepth;

    array = (uint16_t)scrVmPub.valueStackTop->payload;
    child = GetArrayVariable(
        array,
        script_varNodes[array].payload.halves.parentHandle);
    SetNewVariableValue(child, &scrVmPub.valueStackTop[1]);
}

/* Source: CoDUOMP.exe 0x004909e0..0x00490a40. */
void Scr_AddArrayStringIndexed(uint16_t name)
{
    uint16_t array;
    uint16_t child;
    --scrVmPub.valueStackTop;
    --scrVmPubPost.valueStackDepth;

    array = (uint16_t)scrVmPub.valueStackTop->payload;
    child = GetVariable(array, name);
    SetNewVariableValue(child, &scrVmPub.valueStackTop[1]);
}

/* Source: CoDUOMP.exe 0x00490a50..0x00490a8b. */
void Scr_Error(const char *message)
{
    /* Mac Scr_Error 0xc4050 stores the message and calls Scr_Error()
     * (Scr_Error__Fv 0xca5d0, ours ScriptRuntime_RaiseError).  Retail inlines
     * that call here and at every VM_Execute site; the nested inline's walk
     * count sets VM_Execute's later decisions (RemoveRefToValue calls). */
    scrVmPub.errorMessage = message;
    ScriptRuntime_RaiseError();
}

/* Source: CoDUOMP.exe 0x00490a90..0x00490ad6. */
void Scr_ErrorWithDialogMessage(const char *message, const char *source)
{
    /* 0x00490a90: the inlined Scr_Error() throw; the thrown object takes the
     * message argument's slot (0x00490ab8). */
    scrVmPub.errorMessage = message;
    scrVmPubHead.errorSource = source;
    /* Mac 0xc3fd0 calls Scr_Error() (ours ScriptRuntime_RaiseError). */
    ScriptRuntime_RaiseError();
}

/* Source: CoDUOMP.exe 0x00490ae0..0x00490b25. */
/* Retail keeps this body out of line at its three engine call sites
 * (AllocVariable 0x00483e62, GetVariableIndexInternal 0x00483603/0x004836b5,
 * message in ESI) and inlines it into MT_Error 0x00480d20. */
void Scr_TerminalError(const char *message)
{
    Scr_DumpScriptThreads();
    /* Mac Scr_TerminalError 0xc3f50 calls the empty Scr_DumpScriptVariables. */
    Scr_DumpScriptVariables();
    scrVmPub.forceErrorReport = qtrue;
    Scr_Error(message);
}

/* Source: CoDUOMP.exe 0x00490b30..0x00490b76. */
void Scr_ParamError(int32_t index, const char *message)
{
    scrVmPubPost.errorParameterIndex = index + 1;
    /* Mac Scr_ParamError calls Scr_Error(message). */
    Scr_Error(message);
}

/* Source: CoDUOMP.exe 0x00490b80..0x00490bc5. */
void Scr_ObjectError(const char *message)
{
    scrVmPubPost.errorParameterIndex = -1;
    /* Mac Scr_ObjectError calls Scr_Error(message). */
    Scr_Error(message);
}
#endif

#if !defined(SCRIPT_VALUE_C_PIECE) || SCRIPT_VALUE_C_PIECE == 8
/* Source: CoDUOMP.exe 0x00490d20..0x00490d5a. */
void Scr_SetDynamicEntityField(int32_t entityNum, int32_t classNum,
                               uint16_t fieldName)
{
    uint16_t entity = Scr_GetEntityId(entityNum, classNum);
    uint16_t field =
        GetVariableField(entity, fieldName);

    SetVariableFieldValue(field, scrVmPub.valueStackTop);
    --scrVmPub.valueStackTop;
    scrVmPubPost.valueStackDepth = 0;
}

/* Source: CoDUOMP.exe 0x00490d60..0x00490e4a. */
void Scr_SetTime(uint32_t time)
{
    time &= SCRIPT_TIME_MASK;
    if ((int32_t)(time - script_currentTimeKey) > 0) {
        /* 0x00490e25: INC of the global, then a byte clear of its top. */
        do {
            VM_SetTime();
            ++script_currentTimeKey;
            script_currentTimeKey &= SCRIPT_TIME_MASK;
        } while (script_currentTimeKey != time);
    } else {
        script_currentTimeKey = time;
    }
}

void Scr_RunCurrentThreads(void)
{
    VM_SetTime();
}

void Scr_ResetTimeout(void)
{
    scrVmPub.loopWatchdogTick = (uint32_t)rdtsc();
}

/* Source: CoDUOMP.exe 0x00490e70..0x00490f24. */
uint16_t VM_ConcatenateStrings(const VariableValue values[2])
{
    const char *s1 = SL_ConvertToString((uint16_t)values[0].payload);
    const char *s2 = SL_ConvertToString((uint16_t)values[1].payload);
    unsigned int len1 = strlen(s1);
    unsigned int len = len1 + strlen(s2) + 1;
    char *str = (char *)CODUO_ALLOCA(len);

    strcpy(str, s1);
    strcpy(&str[len1], s2);
    return SL_GetStringOfLen(str, 0, len, SCRIPT_STRING_RUNTIME_TYPE);
}
#endif

#if !defined(SCRIPT_VALUE_C_PIECE) || SCRIPT_VALUE_C_PIECE == 9
/* Variable type names (.data 0x005ca6f8). Retail emits "dead object".."undefined"
 * (0x005a0f48..0x005a0ff8) at the end of the scr_variable literal run, holding
 * "int" and "float" (0x005a0fc8/0x005a0fcc) that Scr_AddFields also pushes
 * (0x00487dd8/0x00487df4): the table is defined at the top of the scr_variable
 * unit, before every function that shares those literals (had it at the end of scr_vm). */
const char *script_variableTypeNames[] = {
    "undefined",
    "string",
    "localized string",
    "vector",
    "float",
    "int",
    "codepos",
    "object",
    "key/value",
    "function",
    "stack",
    "animation",
    "thread",
    "entity",
    "struct",
    "array",
    "dead thread",
    "dead entity",
    "dead object",
};
#endif
