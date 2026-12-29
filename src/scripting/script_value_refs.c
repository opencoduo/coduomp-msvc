#include "script_value.h"

#include "script_memory.h"
#include "script_runtime_host.h"
#include "script_string.h"
#include "script_variable.h"

#include <string.h>

/* Source: CoDUOMP.exe 0x00482f30..0x00482f3c. Exact Mac overload:
 * AddRefToValue(VariableValue *). */
void AddRefToValue(const VariableValue *value)
{
    AddRefToValueOfType(value->type, value->u);
}

/* Source: CoDUOMP.exe 0x00482f40..0x00482f67. Exact Mac overload:
 * RemoveRefToValue(VariableValue *). */
void RemoveRefToValue(VariableValue *value)
{
    RemoveRefToValueOfType(value->type, value->u);
}

