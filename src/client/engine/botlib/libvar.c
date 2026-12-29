#include "libvar.h"

#include "memory.h"
#include "qcommon/q_string.h"

#include <string.h>

enum {
    LIBVAR_DECIMAL_RADIX = 10
};

/* Original list head at 0x04927e94 (external so the comparator can name it). */
libvar_t *libvarList;

/* Source: CoDUOMP.exe 0x004421d0..0x0044224f.
 * Role name: the botlib LibVar decimal-string converter. The first byte after
 * a decimal point is consumed immediately, matching the original control
 * flow even when that byte is not a digit. */
float LibVarStringValue(const char *string)
{
    int32_t dotfound = 0;
    float value = 0;

    while (*string) {
        if (*string < '0' || *string > '9') {
            if (dotfound || *string != '.') {
                return 0;
            } else {
                dotfound = LIBVAR_DECIMAL_RADIX;
                string++;
            }
        }
        if (dotfound) {
            value = value + (float)(*string - '0') / (float)dotfound;
            dotfound *= LIBVAR_DECIMAL_RADIX;
        } else {
            value = value * (double)LIBVAR_DECIMAL_RADIX + (float)(*string - '0');
        }
        string++;
    }
    return value;
}

/* Source: CoDUOMP.exe 0x00442250..0x004422ca.
 * Evidence: repaired executable-gap record.
 * Role name: private LibVar record allocator. */
static libvar_t *LibVarAlloc(const char *name)
{
    libvar_t *v;

    v = GetMemory(sizeof(libvar_t) + strlen(name) + 1);
    memset(v, 0, sizeof(libvar_t));
    v->name = (char *)v + sizeof(libvar_t);
    strcpy(v->name, name);
    v->next = libvarList;
    libvarList = v;
    return v;
}

/* Source: CoDUOMP.exe 0x004422d0..0x00442303.
 * Evidence: repaired executable-gap record.
 * Role name: private LibVar record destructor. Invalid allocation markers are
 * deliberately ignored instead of being passed to free. */
static void LibVarDeAlloc(libvar_t *variable)
{
    if (variable->string != NULL)
        FreeMemory(variable->string);
    FreeMemory(variable);
}

/* Source: CoDUOMP.exe 0x00442310..0x00442372.
 * Evidence: repaired executable-gap record. */
void LibVarDeAllocAll(void)
{
    while (libvarList != NULL) {
        libvar_t *variable = libvarList;
        libvarList = variable->next;
        LibVarDeAlloc(variable);
    }
    libvarList = NULL;
}

/* Source: CoDUOMP.exe 0x00442380..0x004423b8.
 * Evidence: repaired executable-gap record.
 * Role name and comparison semantics: botlib LibVarGet. */
libvar_t *LibVarGet(const char *name)
{
    libvar_t *variable;

    for (variable = libvarList; variable != NULL;
         variable = variable->next) {
        if (!Q_stricmp(variable->name, name))
            return variable;
    }
    return NULL;
}

/* Source: CoDUOMP.exe 0x004423c0..0x004423d2.
 * Evidence: repaired executable-gap record. */
const char *LibVarGetString(const char *name)
{
    libvar_t *variable = LibVarGet(name);
    return variable != NULL ? variable->string : "";
}

/* Source: CoDUOMP.exe 0x004423e0..0x004423f3.
 * Evidence: repaired executable-gap record. */
float LibVarGetValue(const char *name)
{
    libvar_t *variable = LibVarGet(name);
    return variable != NULL ? variable->value : 0.0f;
}

/* Source: CoDUOMP.exe 0x00442400..0x00442482.
 * Evidence: repaired executable-gap record.
 * Role name: register a LibVar with a default value, preserving an existing
 * record unchanged when the name is already present. */
libvar_t *LibVar(const char *name, const char *defaultValue)
{
    libvar_t *variable = LibVarGet(name);
    if (variable != NULL)
        return variable;

    variable = LibVarAlloc(name);
    variable->string = GetMemory(strlen(defaultValue) + 1);
    strcpy(variable->string, defaultValue);
    variable->value = LibVarStringValue(variable->string);
    variable->modified = qtrue;
    return variable;
}

/* Source: CoDUOMP.exe 0x00442490..0x004424a0.
 * Evidence: repaired executable-gap record. */
const char *LibVarString(const char *name, const char *defaultValue)
{
    return LibVar(name, defaultValue)->string;
}

/* Source: CoDUOMP.exe 0x004424b0..0x004424c0.
 * Evidence: repaired executable-gap record. */
float LibVarValue(const char *name, const char *defaultValue)
{
    return LibVar(name, defaultValue)->value;
}

/* Source: CoDUOMP.exe 0x004424d0..0x00442570.
 * Evidence: repaired executable-gap record. */
void LibVarSet(const char *name, const char *value)
{
    libvar_t *variable = LibVarGet(name);
    if (variable != NULL)
        FreeMemory(variable->string);
    else
        variable = LibVarAlloc(name);

    variable->string = GetMemory(strlen(value) + 1);
    strcpy(variable->string, value);
    variable->value = LibVarStringValue(variable->string);
    variable->modified = qtrue;
}

/* Source: CoDUOMP.exe 0x00442580..0x0044258f.
 * Evidence: repaired executable-gap record. */
qboolean LibVarChanged(const char *name)
{
    libvar_t *variable = LibVarGet(name);
    return variable != NULL ? variable->modified : qfalse;
}

/* Source: CoDUOMP.exe 0x00442590..0x004425a0.
 * Evidence: repaired executable-gap record. */
void LibVarSetNotModified(const char *name)
{
    libvar_t *variable = LibVarGet(name);
    if (variable != NULL)
        variable->modified = qfalse;
}
