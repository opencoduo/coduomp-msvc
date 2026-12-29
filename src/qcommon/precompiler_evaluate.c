#include "reference_static_assert.h"
#include "precompiler.h"

#include "precompiler_float.h"

#include <stddef.h>
#include <string.h>

enum {
    PC_EVAL_MAX_VALUES = 64,
    PC_EVAL_MAX_OPERATORS = 64
};


#if defined(__cplusplus)
#define PC_EVAL_ALIGNAS_EIGHT alignas(8)
#else
#define PC_EVAL_ALIGNAS_EIGHT __declspec(align(8))
#endif

typedef struct value_s value_t;
typedef struct operator_s operator_t;


struct value_s {
    int32_t intValue;
    /* Windows aligns this binary64 slot to +0x08; Linux places it at +0x04.
     * coduo_lnxded 0x0807a9d1..0x0807a9e8 proves the 0x18 Linux stride, and
     * 0x0807ab96..0x0807abbd proves the TBYTE-load/QWORD-store boundary. */
    PC_EVAL_ALIGNAS_EIGHT double floatValue;
    int32_t parentheses;
    value_t *prev;
    value_t *next;
};


struct operator_s {
    int32_t operator;
    int32_t priority;
    int32_t parentheses;
    operator_t *prev;
    operator_t *next;
};

#undef PC_EVAL_ALIGNAS_EIGHT

#define PC_ASSERT_I386_EVAL_FIELD(type, member, offset, extent)                \
    REFERENCE_STATIC_ASSERT_MSG(qcommon_precompiler_evaluate, __LINE__, offsetof(type, member) == (offset),                        \
                   "i386 evaluator field " #type "." #member " moved");      \
    REFERENCE_STATIC_ASSERT_MSG(qcommon_precompiler_evaluate, __LINE__, sizeof(((type *)0)->member) == (extent),                   \
                   "i386 evaluator field " #type "." #member                \
                   " extent changed")
REFERENCE_STATIC_ASSERT_MSG(qcommon_precompiler_evaluate, __LINE__, __alignof(value_t) == 0x08,
               "original Windows evaluator-value alignment changed");
PC_ASSERT_I386_EVAL_FIELD(value_t, intValue, 0x00, 0x04);
PC_ASSERT_I386_EVAL_FIELD(value_t, floatValue, 0x08, 0x08);
PC_ASSERT_I386_EVAL_FIELD(value_t, parentheses, 0x10, 0x04);
PC_ASSERT_I386_EVAL_FIELD(value_t, prev, 0x14, 0x04);
PC_ASSERT_I386_EVAL_FIELD(value_t, next, 0x18, 0x04);
REFERENCE_STATIC_ASSERT_MSG(qcommon_precompiler_evaluate, __LINE__, sizeof(value_t) == 0x20,
               "original Windows evaluator value stride is 0x20");
REFERENCE_STATIC_ASSERT_MSG(qcommon_precompiler_evaluate, __LINE__, __alignof(operator_t) == 0x04,
               "original evaluator-operator alignment changed");
PC_ASSERT_I386_EVAL_FIELD(operator_t, operator, 0x00, 0x04);
PC_ASSERT_I386_EVAL_FIELD(operator_t, priority, 0x04, 0x04);
PC_ASSERT_I386_EVAL_FIELD(operator_t, parentheses, 0x08, 0x04);
PC_ASSERT_I386_EVAL_FIELD(operator_t, prev, 0x0c, 0x04);
PC_ASSERT_I386_EVAL_FIELD(operator_t, next, 0x10, 0x04);
REFERENCE_STATIC_ASSERT_MSG(qcommon_precompiler_evaluate, __LINE__, sizeof(operator_t) == 0x14,
               "original evaluator operator stride is 0x14");
#undef PC_ASSERT_I386_EVAL_FIELD

/* Source: CoDUOMP.exe 0x00444a90..0x00444af0.
 * and its
 * compiler-emitted jump/selector tables at 0x00444af4..0x00444b4f.
 * Name: exact same-module Mac symbol PC_OperatorPriority. */
int32_t PC_OperatorPriority(int32_t operatorSubtype)
{
    switch (operatorSubtype) {
    case PC_OPERATOR_MULTIPLY:
    case PC_OPERATOR_DIVIDE:
    case PC_OPERATOR_MODULO:
        return PC_OPERATOR_PRIORITY_MULTIPLICATIVE;
    case PC_OPERATOR_ADD:
    case PC_OPERATOR_SUBTRACT:
        return PC_OPERATOR_PRIORITY_ADDITIVE;
    case PC_OPERATOR_LOGICAL_AND:
        return PC_OPERATOR_PRIORITY_LOGICAL_AND;
    case PC_OPERATOR_LOGICAL_OR:
        return PC_OPERATOR_PRIORITY_LOGICAL_OR;
    case PC_OPERATOR_EQUAL:
    case PC_OPERATOR_NOT_EQUAL:
        return PC_OPERATOR_PRIORITY_EQUALITY;
    case PC_OPERATOR_GREATER_OR_EQUAL:
    case PC_OPERATOR_LESS_OR_EQUAL:
    case PC_OPERATOR_GREATER:
    case PC_OPERATOR_LESS:
        return PC_OPERATOR_PRIORITY_RELATIONAL;
    case PC_OPERATOR_SHIFT_RIGHT:
    case PC_OPERATOR_SHIFT_LEFT:
        return PC_OPERATOR_PRIORITY_SHIFT;
    case PC_OPERATOR_BITWISE_AND:
        return PC_OPERATOR_PRIORITY_BITWISE_AND;
    case PC_OPERATOR_BITWISE_OR:
        return PC_OPERATOR_PRIORITY_BITWISE_OR;
    case PC_OPERATOR_BITWISE_XOR:
        return PC_OPERATOR_PRIORITY_BITWISE_XOR;
    case PC_OPERATOR_BITWISE_NOT:
    case PC_OPERATOR_LOGICAL_NOT:
        return PC_OPERATOR_PRIORITY_UNARY;
    case PC_OPERATOR_TERNARY_COLON:
    case PC_OPERATOR_TERNARY_QUESTION:
        return PC_OPERATOR_PRIORITY_TERNARY;
    default:
        return PC_OPERATOR_PRIORITY_NONE;
    }
}

#define AllocValue(val)                                     \
    if (numvalues >= PC_EVAL_MAX_VALUES) {                  \
        SourceError(source, "out of value space\n");        \
        error = 1;                                          \
        break;                                              \
    }                                                       \
    else                                                    \
        val = &value_heap[numvalues++];
#define FreeValue(val)

#define AllocOperator(op)                                   \
    if (numoperators >= PC_EVAL_MAX_OPERATORS) {            \
        SourceError(source, "out of operator space\n");     \
        error = 1;                                          \
        break;                                              \
    }                                                       \
    else                                                    \
        op = &operator_heap[numoperators++];
#define FreeOperator(op)

/* Source: CoDUOMP.exe 0x00444b50..0x004454a9.
 * Evidence: the two
 * compiler-emitted dispatch-table pairs at 0x004454ac..0x0044556b.
 * The Linux body at 0x0807a7db..0x0807b789 retains the same evaluator and
 * differs only at the proved local-row layout and token-float load boundary.
 * Shape: Quake III l_precomp.c PC_EvaluateTokens; retail keeps its token
 * switch, P_SUB fallthrough, priority walk and ?: handling unchanged.
 * Name: exact same-module Mac symbol PC_EvaluateTokens. */
qboolean PC_EvaluateTokens(source_t *source, token_t *tokens, int32_t *intvalue, long double *floatvalue, qboolean integer)
{
    operator_t *o, *firstoperator, *lastoperator;
    value_t *v, *firstvalue, *lastvalue, *v1, *v2;
    token_t *t;
    int brace = 0;
    int parentheses = 0;
    int error = 0;
    int lastwasvalue = 0;
    int negativevalue = 0;
    int questmarkintvalue = 0;
    double questmarkfloatvalue = 0;
    int gotquestmarkvalue = qfalse;
    int lastoperatortype = 0;
    operator_t operator_heap[PC_EVAL_MAX_OPERATORS];
    int numoperators = 0;
    value_t value_heap[PC_EVAL_MAX_VALUES];
    int numvalues = 0;

    firstoperator = lastoperator = NULL;
    firstvalue = lastvalue = NULL;
    if (intvalue) *intvalue = 0;
    if (floatvalue) *floatvalue = 0;
    for (t = tokens; t; t = t->next)
    {
        switch (t->type)
        {
            case PC_TOKEN_TYPE_NAME:
            {
                if (lastwasvalue || negativevalue)
                {
                    SourceError(source, "syntax error in #if/#elif");
                    error = 1;
                    break;
                }
                if (strcmp(t->string, "defined"))
                {
                    SourceError(source, "undefined name %s in #if/#elif", t->string);
                    error = 1;
                    break;
                }
                /* Retail compares the next token without a NULL test (0x00444d51). */
                t = t->next;
                if (!strcmp(t->string, "("))
                {
                    brace = qtrue;
                    t = t->next;
                }
                if (!t || t->type != PC_TOKEN_TYPE_NAME)
                {
                    SourceError(source, "defined without name in #if/#elif");
                    error = 1;
                    break;
                }
                AllocValue(v);
                if (PC_FindHashedDefine(source->defineHash, t->string))
                {
                    v->intValue = 1;
                    v->floatValue = 1;
                }
                else
                {
                    v->intValue = 0;
                    v->floatValue = 0;
                }
                v->parentheses = parentheses;
                v->next = NULL;
                v->prev = lastvalue;
                if (lastvalue) lastvalue->next = v;
                else firstvalue = v;
                lastvalue = v;
                if (brace)
                {
                    t = t->next;
                    if (!t || strcmp(t->string, ")"))
                    {
                        SourceError(source, "defined without ) in #if/#elif");
                        error = 1;
                        break;
                    }
                }
                brace = qfalse;
                /* defined() creates a value */
                lastwasvalue = 1;
                break;
            }
            case PC_TOKEN_TYPE_NUMBER:
            {
                if (lastwasvalue)
                {
                    SourceError(source, "syntax error in #if/#elif");
                    error = 1;
                    break;
                }
                AllocValue(v);
                if (negativevalue)
                {
                    v->intValue = -t->intValue;
                    v->floatValue = -t->floatValue;
                }
                else
                {
                    v->intValue = t->intValue;
                    v->floatValue = t->floatValue;
                }
                v->parentheses = parentheses;
                v->next = NULL;
                v->prev = lastvalue;
                if (lastvalue) lastvalue->next = v;
                else firstvalue = v;
                lastvalue = v;
                /* last token was a value */
                lastwasvalue = 1;
                negativevalue = 0;
                break;
            }
            case PC_TOKEN_TYPE_PUNCTUATION:
            {
                if (negativevalue)
                {
                    SourceError(source, "misplaced minus sign in #if/#elif");
                    error = 1;
                    break;
                }
                if (t->subtype == PC_OPERATOR_OPEN_PARENTHESIS)
                {
                    parentheses++;
                    break;
                }
                else if (t->subtype == PC_OPERATOR_CLOSE_PARENTHESIS)
                {
                    parentheses--;
                    if (parentheses < 0)
                    {
                        SourceError(source, "too many ) in #if/#elsif");
                        error = 1;
                    }
                    break;
                }
                /* check for invalid operators on floating point values */
                if (!integer)
                {
                    if (t->subtype == PC_OPERATOR_BITWISE_NOT || t->subtype == PC_OPERATOR_MODULO ||
                        t->subtype == PC_OPERATOR_SHIFT_RIGHT || t->subtype == PC_OPERATOR_SHIFT_LEFT ||
                        t->subtype == PC_OPERATOR_BITWISE_AND || t->subtype == PC_OPERATOR_BITWISE_OR ||
                        t->subtype == PC_OPERATOR_BITWISE_XOR)
                    {
                        SourceError(source, "illigal operator %s on floating point operands\n", t->string);
                        error = 1;
                        break;
                    }
                }
                switch (t->subtype)
                {
                    case PC_OPERATOR_LOGICAL_NOT:
                    case PC_OPERATOR_BITWISE_NOT:
                    {
                        if (lastwasvalue)
                        {
                            SourceError(source, "! or ~ after value in #if/#elif");
                            error = 1;
                            break;
                        }
                        break;
                    }
                    case PC_OPERATOR_INCREMENT:
                    case PC_OPERATOR_DECREMENT:
                    {
                        /* Retail reports and still records the operator (0x00444c92). */
                        SourceError(source, "++ or -- used in #if/#elif");
                        break;
                    }
                    case PC_OPERATOR_SUBTRACT:
                    {
                        if (!lastwasvalue)
                        {
                            negativevalue = 1;
                            break;
                        }
                    }
                    /* fall through: a binary minus after a value */
                    case PC_OPERATOR_MULTIPLY:
                    case PC_OPERATOR_DIVIDE:
                    case PC_OPERATOR_MODULO:
                    case PC_OPERATOR_ADD:

                    case PC_OPERATOR_LOGICAL_AND:
                    case PC_OPERATOR_LOGICAL_OR:
                    case PC_OPERATOR_GREATER_OR_EQUAL:
                    case PC_OPERATOR_LESS_OR_EQUAL:
                    case PC_OPERATOR_EQUAL:
                    case PC_OPERATOR_NOT_EQUAL:

                    case PC_OPERATOR_GREATER:
                    case PC_OPERATOR_LESS:

                    case PC_OPERATOR_SHIFT_RIGHT:
                    case PC_OPERATOR_SHIFT_LEFT:

                    case PC_OPERATOR_BITWISE_AND:
                    case PC_OPERATOR_BITWISE_OR:
                    case PC_OPERATOR_BITWISE_XOR:

                    case PC_OPERATOR_TERNARY_COLON:
                    case PC_OPERATOR_TERNARY_QUESTION:
                    {
                        if (!lastwasvalue)
                        {
                            SourceError(source, "operator %s after operator in #if/#elif", t->string);
                            error = 1;
                            break;
                        }
                        break;
                    }
                    default:
                    {
                        SourceError(source, "invalid operator %s in #if/#elif", t->string);
                        error = 1;
                        break;
                    }
                }
                if (!error && !negativevalue)
                {
                    AllocOperator(o);
                    o->operator = t->subtype;
                    o->priority = PC_OperatorPriority(t->subtype);
                    o->parentheses = parentheses;
                    o->next = NULL;
                    o->prev = lastoperator;
                    if (lastoperator) lastoperator->next = o;
                    else firstoperator = o;
                    lastoperator = o;
                    lastwasvalue = 0;
                }
                break;
            }
            default:
            {
                SourceError(source, "unknown %s in #if/#elif", t->string);
                error = 1;
                break;
            }
        }
        if (error) break;
    }
    if (!error)
    {
        if (!lastwasvalue)
        {
            SourceError(source, "trailing operator in #if/#elif");
            error = 1;
        }
        else if (parentheses)
        {
            SourceError(source, "too many ( in #if/#elif");
            error = 1;
        }
    }
    gotquestmarkvalue = qfalse;
    questmarkintvalue = 0;
    questmarkfloatvalue = 0;
    /* while there are operators */
    while (!error && firstoperator)
    {
        v = firstvalue;
        for (o = firstoperator; o->next; o = o->next)
        {
            /* the current operator is nested deeper than the next one */
            if (o->parentheses > o->next->parentheses) break;
            /* equally nested: stop at an equal or higher priority */
            if (o->parentheses == o->next->parentheses)
            {
                if (o->priority >= o->next->priority) break;
            }
            /* step past this operator's left operand unless it is unary */
            if (o->operator != PC_OPERATOR_LOGICAL_NOT
                    && o->operator != PC_OPERATOR_BITWISE_NOT) v = v->next;
            if (!v)
            {
                SourceError(source, "mising values in #if/#elif");
                error = 1;
                break;
            }
        }
        if (error) break;
        v1 = v;
        /* Retail reads the second value without a NULL test (0x00445016). */
        v2 = v->next;
        switch (o->operator)
        {
            case PC_OPERATOR_LOGICAL_NOT:       v1->intValue = !v1->intValue;
                                                v1->floatValue = !v1->floatValue; break;
            case PC_OPERATOR_BITWISE_NOT:       v1->intValue = ~v1->intValue;
                                                break;
            case PC_OPERATOR_MULTIPLY:          v1->intValue *= v2->intValue;
                                                v1->floatValue *= v2->floatValue; break;
            case PC_OPERATOR_DIVIDE:            if (!v2->intValue || !v2->floatValue)
                                                {
                                                    SourceError(source, "divide by zero in #if/#elif\n");
                                                    error = 1;
                                                    break;
                                                }
                                                v1->intValue /= v2->intValue;
                                                v1->floatValue /= v2->floatValue; break;
            case PC_OPERATOR_MODULO:            if (!v2->intValue)
                                                {
                                                    SourceError(source, "divide by zero in #if/#elif\n");
                                                    error = 1;
                                                    break;
                                                }
                                                v1->intValue %= v2->intValue; break;
            case PC_OPERATOR_ADD:               v1->intValue += v2->intValue;
                                                v1->floatValue += v2->floatValue; break;
            case PC_OPERATOR_SUBTRACT:          v1->intValue -= v2->intValue;
                                                v1->floatValue -= v2->floatValue; break;
            case PC_OPERATOR_LOGICAL_AND:       v1->intValue = v1->intValue && v2->intValue;
                                                v1->floatValue = v1->floatValue && v2->floatValue; break;
            case PC_OPERATOR_LOGICAL_OR:        v1->intValue = v1->intValue || v2->intValue;
                                                v1->floatValue = v1->floatValue || v2->floatValue; break;
            case PC_OPERATOR_GREATER_OR_EQUAL:  v1->intValue = v1->intValue >= v2->intValue;
                                                v1->floatValue = v1->floatValue >= v2->floatValue; break;
            case PC_OPERATOR_LESS_OR_EQUAL:     v1->intValue = v1->intValue <= v2->intValue;
                                                v1->floatValue = v1->floatValue <= v2->floatValue; break;
            case PC_OPERATOR_EQUAL:             v1->intValue = v1->intValue == v2->intValue;
                                                v1->floatValue = v1->floatValue == v2->floatValue; break;
            case PC_OPERATOR_NOT_EQUAL:         v1->intValue = v1->intValue != v2->intValue;
                                                v1->floatValue = v1->floatValue != v2->floatValue; break;
            case PC_OPERATOR_GREATER:           v1->intValue = v1->intValue > v2->intValue;
                                                v1->floatValue = v1->floatValue > v2->floatValue; break;
            case PC_OPERATOR_LESS:              v1->intValue = v1->intValue < v2->intValue;
                                                v1->floatValue = v1->floatValue < v2->floatValue; break;
            case PC_OPERATOR_SHIFT_RIGHT:       v1->intValue >>= v2->intValue;
                                                break;
            case PC_OPERATOR_SHIFT_LEFT:        v1->intValue <<= v2->intValue;
                                                break;
            case PC_OPERATOR_BITWISE_AND:       v1->intValue &= v2->intValue;
                                                break;
            case PC_OPERATOR_BITWISE_OR:        v1->intValue |= v2->intValue;
                                                break;
            case PC_OPERATOR_BITWISE_XOR:       v1->intValue ^= v2->intValue;
                                                break;
            case PC_OPERATOR_TERNARY_COLON:
            {
                if (!gotquestmarkvalue)
                {
                    SourceError(source, ": without ? in #if/#elif");
                    error = 1;
                    break;
                }
                if (integer)
                {
                    if (!questmarkintvalue) v1->intValue = v2->intValue;
                }
                else
                {
                    if (!questmarkfloatvalue) v1->floatValue = v2->floatValue;
                }
                gotquestmarkvalue = qfalse;
                break;
            }
            case PC_OPERATOR_TERNARY_QUESTION:
            {
                if (gotquestmarkvalue)
                {
                    SourceError(source, "? after ? in #if/#elif");
                    error = 1;
                    break;
                }
                questmarkintvalue = v1->intValue;
                questmarkfloatvalue = v1->floatValue;
                gotquestmarkvalue = qtrue;
                break;
            }
        }
        if (error) break;
        lastoperatortype = o->operator;
        /* if not an operator with arity 1 */
        if (o->operator != PC_OPERATOR_LOGICAL_NOT
                && o->operator != PC_OPERATOR_BITWISE_NOT)
        {
            /* remove the second value if not question mark operator */
            if (o->operator != PC_OPERATOR_TERNARY_QUESTION) v = v->next;
            if (v->prev) v->prev->next = v->next;
            else firstvalue = v->next;
            if (v->next) v->next->prev = v->prev;
            else lastvalue = v->prev;
            FreeValue(v);
        }
        /* remove the operator */
        if (o->prev) o->prev->next = o->next;
        else firstoperator = o->next;
        if (o->next) o->next->prev = o->prev;
        else lastoperator = o->prev;
        FreeOperator(o);
    }
    if (firstvalue)
    {
        if (intvalue) *intvalue = firstvalue->intValue;
        if (floatvalue) *floatvalue = firstvalue->floatValue;
    }
    for (o = firstoperator; o; o = lastoperator)
    {
        lastoperator = o->next;
        FreeOperator(o);
    }
    for (v = firstvalue; v; v = lastvalue)
    {
        lastvalue = v->next;
        FreeValue(v);
    }
    if (!error) return qtrue;
    if (intvalue) *intvalue = 0;
    if (floatvalue) *floatvalue = 0;
    return qfalse;
}

/* Source: CoDUOMP.exe 0x00445570..0x004457bb.
 * Name: exact same-module Mac symbol PC_Evaluate. */
qboolean PC_Evaluate(source_t *source, int32_t *intvalue,
                     long double *floatvalue, qboolean integer)
{
    token_t token, *firsttoken, *lasttoken;
    token_t *t, *nexttoken;
    define_t *define;
    qboolean defined = qfalse;

    if (intvalue)
        *intvalue = 0;
    if (floatvalue)
        *floatvalue = 0;
    if (!PC_ReadLine(source, &token)) {
        SourceError(source, "no value after #if/#elif");
        return qfalse;
    }
    firsttoken = NULL;
    lasttoken = NULL;
    do {
        if (token.type == PC_TOKEN_TYPE_NAME) {
            if (defined) {
                defined = qfalse;
                t = PC_CopyToken(&token);
                t->next = NULL;
                if (lasttoken)
                    lasttoken->next = t;
                else
                    firsttoken = t;
                lasttoken = t;
            } else if (!strcmp(token.string, "defined")) {
                defined = qtrue;
                t = PC_CopyToken(&token);
                t->next = NULL;
                if (lasttoken)
                    lasttoken->next = t;
                else
                    firsttoken = t;
                lasttoken = t;
            } else {
                /* then it must be a define */
                define = PC_FindHashedDefine(source->defineHash, token.string);
                if (!define) {
                    SourceError(source, "can't evaluate %s, not defined", token.string);
                    return qfalse;
                }
                if (!PC_ExpandDefineIntoSource(source, &token, define))
                    return qfalse;
            }
        } else if (token.type == PC_TOKEN_TYPE_NUMBER || token.type == PC_TOKEN_TYPE_PUNCTUATION) {
            t = PC_CopyToken(&token);
            t->next = NULL;
            if (lasttoken)
                lasttoken->next = t;
            else
                firsttoken = t;
            lasttoken = t;
        } else {
            SourceError(source, "can't evaluate %s", token.string);
            return qfalse;
        }
    } while (PC_ReadLine(source, &token));
    if (!PC_EvaluateTokens(source, firsttoken, intvalue, floatvalue, integer))
        return qfalse;
    for (t = firsttoken; t; t = nexttoken) {
        nexttoken = t->next;
        PC_FreeToken(t);
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x004457c0..0x00445a57.
 * Name: exact same-module Mac symbol PC_DollarEvaluate. */
qboolean PC_DollarEvaluate(source_t *source, int32_t *intvalue,
                           long double *floatvalue, qboolean integer)
{
    int32_t indent;
    qboolean defined = qfalse;
    token_t token, *firsttoken, *lasttoken;
    token_t *t, *nexttoken;
    define_t *define;

    if (intvalue)
        *intvalue = 0;
    if (floatvalue)
        *floatvalue = 0;
    if (!PC_ReadSourceToken(source, &token)) {
        SourceError(source, "no leading ( after $evalint/$evalfloat");
        return qfalse;
    }
    if (!PC_ReadSourceToken(source, &token)) {
        SourceError(source, "nothing to evaluate");
        return qfalse;
    }
    indent = 1;
    firsttoken = NULL;
    lasttoken = NULL;
    do {
        if (token.type == PC_TOKEN_TYPE_NAME) {
            if (defined) {
                defined = qfalse;
                t = PC_CopyToken(&token);
                t->next = NULL;
                if (lasttoken)
                    lasttoken->next = t;
                else
                    firsttoken = t;
                lasttoken = t;
            } else if (!strcmp(token.string, "defined")) {
                defined = qtrue;
                t = PC_CopyToken(&token);
                t->next = NULL;
                if (lasttoken)
                    lasttoken->next = t;
                else
                    firsttoken = t;
                lasttoken = t;
            } else {
                /* then it must be a define */
                define = PC_FindHashedDefine(source->defineHash, token.string);
                if (!define) {
                    SourceError(source, "can't evaluate %s, not defined", token.string);
                    return qfalse;
                }
                if (!PC_ExpandDefineIntoSource(source, &token, define))
                    return qfalse;
            }
        } else if (token.type == PC_TOKEN_TYPE_NUMBER || token.type == PC_TOKEN_TYPE_PUNCTUATION) {
            if (*token.string == '(')
                indent++;
            else if (*token.string == ')')
                indent--;
            if (indent <= 0)
                break;
            t = PC_CopyToken(&token);
            t->next = NULL;
            if (lasttoken)
                lasttoken->next = t;
            else
                firsttoken = t;
            lasttoken = t;
        } else {
            SourceError(source, "can't evaluate %s", token.string);
            return qfalse;
        }
    } while (PC_ReadSourceToken(source, &token));
    if (!PC_EvaluateTokens(source, firsttoken, intvalue, floatvalue, integer))
        return qfalse;
    for (t = firsttoken; t; t = nexttoken) {
        nexttoken = t->next;
        PC_FreeToken(t);
    }
    return qtrue;
}
