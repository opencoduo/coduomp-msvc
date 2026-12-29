#ifndef Q_CVAR_C_DECLS
#define Q_CVAR_C_DECLS
#include "q_cvar.h"
#include "q_cvar_services.h"

#include "reference_client_crt.h"
#include "reference_client_crt.h"
#include "reference_client_crt.h"
#include "com_parse.h"
#include "com_sprintf.h"
#include "info.h"
#include "q_command.h"
#include "q_string.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    CVAR_INFO_STRING_SIZE = 1024,
    CVAR_BIG_INFO_STRING_SIZE = 8192,
    CVAR_WRITE_BUFFER_SIZE = 1024,
    CVAR_SET_VALUE_BUFFER_SIZE = 4096,
    PB_CVAR_VALIDATE_OUTPUT_CAPACITY = 256,
    CVAR_NAME_COMPARE_LIMIT = 99999,
    COM_CVAR_BUFFER_TRACKED_COUNT = 65536,
    CVAR_SET_PRINT_CHANNEL_DEVELOPER = 4,
    CVAR_LIST_SERVERINFO_FLAGS =
        CVAR_SERVERINFO | CVAR_SCRIPT_SETCVAR_SERVERINFO,
    CVAR_WRITE_DEFAULTS_EXCLUDED_FLAGS =
        CVAR_ROM | CVAR_USER_CREATED |
        CVAR_CHEAT | CVAR_SCRIPT_SETCVAR
};

/* Source: CoDUOMP.exe 0x0043d860..0x0043d8ad.
 * Name and algorithm: same-family recovered Linux engine
 * generateHashValue. This cvar-local hash is distinct from the renderer's
 * same-named, translation-unit-local image-path hash. */
/* An enumerator, as id's literal (i + 119): retail's const .rdata block holds
 * no 119 object from the common or cvar units (0x0058ec58..0x0058ec68 runs
 * from vec3_origin straight to msg_defaultEntityNetFields).
 * The former static const object was a symbol-count stand-in. */
enum { CVAR_HASH_CHARACTER_BASE_INDEX = 119 };
/* Declarations for objects defined in a later piece of this file. */
extern int32_t cvar_numIndexes;
extern cvar_t *cvarExportCursor;
extern cvar_t *cvar_vars;
extern uint32_t cvar_modifiedFlags;

#endif /* Q_CVAR_C_DECLS */

#if !defined(Q_CVAR_C_PIECE) || Q_CVAR_C_PIECE == 1

/* Each requested cvar is written as one quoted assignment line and a missing
 * cvar supplies an empty value. The authoritative bodies differ at the
 * platform formatter boundary: the Windows legacy bounded formatter returns
 * negative on truncation, while Linux C99 snprintf returns the required
 * length.
 * cvar-save-buffer-truncation.md. */
/* Source: CoDUOMP.exe 0x0043d4b0..0x0043d521.
 * Name: exact same-module Mac symbol Com_SaveCvarsToBuffer. */
qboolean Com_SaveCvarsToBuffer(const char *const *cvarNames,
                               int32_t cvarCount, char *buffer,
                               size_t bufferSize)
{
    int32_t index;
    int32_t written;

    for (index = 0; index < cvarCount; ++index) {
        written = _snprintf(buffer, bufferSize, "%s \"%s\"\n",
                            cvarNames[index],
                            Cvar_VariableString(cvarNames[index]));
        if (written < 0)
            return qfalse;

        buffer += written;
        bufferSize -= written;
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x0043d530..0x0043d757.
 * Name: exact same-module Mac symbol Com_LoadCvarsFromBuffer. MSVC inlines
 * Com_Parse, Com_ParseOnLine, Com_SkipRestOfLine, and Com_EndParseSession
 * around their surviving Com_ParseExt calls. The byte array is the original
 * fixed 65536-entry stack allocation used to report omitted requested cvars. */
qboolean Com_LoadCvarsFromBuffer(const char *const *cvarNames,
                                 int32_t cvarCount, char *buffer,
                                 const char *fileName)
{
    uint8_t found[COM_CVAR_BUFFER_TRACKED_COUNT];
    int32_t foundCount = 0;
    int32_t index;

    memset(found, 0, cvarCount);
    Com_BeginParseSession(fileName);

    for (;;) {
        const char *const name = Com_Parse(&buffer);
        int32_t index;
        const char *value;
        if (name[0] == '\0')
            break;

        /* Retail calls the CRT _stricmp here (0x0043d5d5), not Q_stricmp,
         * and skips the rest of the line after both the warning and the
         * assignment (0x0043d5f8, 0x0043d698, 0x0043d6a5 -> 0x0043d5fb). */
        for (index = 0; index < cvarCount; ++index) {
            if (stricmp(name, cvarNames[index]) == 0) {
                value = Com_ParseOnLine(&buffer);
                Cvar_Set(cvarNames[index], value);
                if (!found[index]) {
                    found[index] = 1;
                    ++foundCount;
                }
                goto nextLine;
            }
        }
        Com_Printf("^3WARNING: unknown cvar '%s' in file '%s'\n", name, fileName);
nextLine:
        Com_SkipRestOfLine(&buffer);
    }

    Com_EndParseSession();
    if (foundCount == cvarCount)
        return qtrue;

    Com_Printf(
        "^1ERROR: the following cvars were not specified in file '%s'\n",
        fileName);
    for (index = 0; index < cvarCount; ++index) {
        if (found[index] == 0)
            Com_Printf("^1  %s\n", cvarNames[index]);
    }
    return qfalse;
}
#endif

#if !defined(Q_CVAR_C_PIECE) || Q_CVAR_C_PIECE == 2
/* Quake 3 cvar.c's globals: retail keeps them in the cvar unit's common group (0x04927e98 cvar_vars,
 * 0x04927e9c cvar_modifiedFlags, 0x04927ea0 cvar_numIndexes), not in the common unit's. */
cvar_t *cvar_vars;
uint32_t cvar_modifiedFlags;
int32_t cvar_numIndexes;

/* Region-1 statics of the cvar unit, in name-hash order: Quake 3's
 * cvar_cheats, cvar_indexes and hashTable, and CoD's sv_console_lockout. */
static cvar_t *sv_console_lockout;                 /* original 0x00982794 */
static cvar_t *cvar_cheats;                        /* original 0x00982798 */
static cvar_t cvar_indexes[CVAR_MAX_COUNT];        /* original 0x009827a0 */
static cvar_t *hashTable[CVAR_HASH_BUCKET_COUNT];  /* original 0x009987a0 */

static long generateHashValue(const char *fname)
{
    int i;
    long hash;

    if (!fname)
        Com_Error(ERR_DROP, "\x15null name in generateHashValue");

    /* 0x0043d887: retail passes the sign-extended char straight to tolower
     * and multiplies the int result without narrowing it. */
    hash = 0;
    i = 0;
    while (fname[i] != '\0') {
        hash += tolower(fname[i]) * (i + CVAR_HASH_CHARACTER_BASE_INDEX);
        i++;
    }
    hash &= (CVAR_HASH_BUCKET_COUNT - 1);
    return hash;
}

/* Source: CoDUOMP.exe 0x0043d8b0..0x0043d8e5.
 * Name: exact same-module Mac symbol Cvar_ValidateString. */
qboolean Cvar_ValidateString(const char *name)
{
    if (name == NULL)
        return qfalse;
    if (strchr(name, '\\'))
        return qfalse;
    if (strchr(name, '"'))
        return qfalse;
    if (strchr(name, ';'))
        return qfalse;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x0043d8f0..0x0043d932.
 * Name: exact same-module Mac symbol Cvar_FindVar. */
cvar_t *Cvar_FindVar(const char *name)
{
    const uint32_t hash = generateHashValue(name);
    cvar_t *cvar;

    for (cvar = hashTable[hash];
         cvar != NULL;
         cvar = cvar->hashNext) {
        if (Q_stricmp(name, cvar->name) == 0)
            return cvar;
    }

    return NULL;
}

/* Source: CoDUOMP.exe 0x0043d940..0x0043d9df.
 * Name and field ownership: same-family recovered Linux engine symbol
 * Cvar_Shutdown; all four freed pointer offsets and hashNext are independently
 * proved by the Windows body. */
void Cvar_Shutdown(void)
{
    unsigned int bucket;
    for (bucket = 0; bucket < CVAR_HASH_BUCKET_COUNT; ++bucket) {
        cvar_t *cvar;
        for (cvar = hashTable[bucket];
             cvar != NULL;
             cvar = cvar->hashNext) {
            if (cvar->latchedString != NULL) {
                Z_FreeInternal(cvar->latchedString);
                cvar->latchedString = NULL;
            }
            if (cvar->string != NULL) {
                Z_FreeInternal(cvar->string);
                cvar->string = NULL;
            }
            if (cvar->resetString != NULL) {
                Z_FreeInternal(cvar->resetString);
                cvar->resetString = NULL;
            }
            Z_FreeInternal(cvar->name);
            cvar->name = NULL;
        }
        hashTable[bucket] = NULL;
    }

    cvar_numIndexes = 0;
    cvar_vars = NULL;
    /* Retail clears cvar_cheats (0x00982798) first (0x0043d9ca). */
    cvar_cheats = NULL;
    sv_console_lockout = NULL;
    cvar_modifiedFlags = 0;
}

/* Source: CoDUOMP.exe 0x0043d9e0..0x0043dc44.
 * Name: exact same-module Mac symbol Cvar_Get. The fixed cvar table, sorted
 * next chain, hash chain, placeholder replacement, and reset/latched value
 * ownership are all independently visible in the Windows instructions. */
cvar_t *Cvar_Get(const char *name, const char *defaultValue,
                 uint32_t flags)
{
    cvar_t *cvar;
    cvar_t **sortedLink;
    uint32_t hash;
    if (name == NULL || defaultValue == NULL)
        Com_Error(ERR_FATAL, "\x15" "Cvar_Get: NULL parameter");

    /* Retail formats the name with va() and passes the result as the
     * Com_Error format (0x0043da34, 0x0043dca3). */
    if (Cvar_ValidateString(name) == qfalse)
        Com_Error(ERR_FATAL, va("invalid cvar name string: %s", name));

    cvar = Cvar_FindVar(name);
    if (cvar != NULL) {
        if ((cvar->flags & CVAR_PLACEHOLDER_CREATED_MASK) != 0 &&
            (flags & CVAR_PLACEHOLDER_CREATED_MASK) == 0 &&
            (defaultValue[0] != '\0' ||
             (flags & CVAR_CHEAT) != 0)) {
            cvar->flags &= ~CVAR_PLACEHOLDER_CREATED_MASK;
            Z_FreeInternal(cvar->resetString);
            cvar->resetString = CopyStringInternal(defaultValue);
            cvar_modifiedFlags |= flags;
        }

        cvar->flags |= flags;
        if (cvar->resetString[0] == '\0') {
            Z_FreeInternal(cvar->resetString);
            cvar->resetString = CopyStringInternal(defaultValue);
        } else if (defaultValue[0] != '\0' &&
                   strcmp(cvar->resetString, defaultValue) != 0) {
            Com_DPrintf(
                "Warning: cvar \"%s\" given initial values: \"%s\" and \"%s\"\n",
                name, cvar->resetString, defaultValue);
        }

        if (cvar->latchedString != NULL) {
            char *const latchedValue = cvar->latchedString;
            cvar->latchedString = NULL;
            (void)Cvar_Set2(name, latchedValue, qtrue);
            Z_FreeInternal(latchedValue);
        }

        if ((cvar->flags & CVAR_CHEAT) != 0 &&
            cvar_cheats != NULL && cvar_cheats->integer == 0) {
            (void)Cvar_Set2(name, defaultValue, qtrue);
        }
        return cvar;
    }

    if (cvar_numIndexes >= CVAR_MAX_COUNT)
        Com_Error(ERR_FATAL, "MAX_CVARS");

    cvar = &cvar_indexes[cvar_numIndexes++];
    cvar->name = CopyStringInternal(name);
    cvar->string = CopyStringInternal(defaultValue);
    cvar->modified = qtrue;
    cvar->modificationCount = 1;
    cvar->value = (float)coduo_compat_atof(cvar->string);
    cvar->integer = coduo_compat_atoi(cvar->string);
    cvar->resetString = CopyStringInternal(defaultValue);

    /* The sorted insert calls the CRT stricmp (0x0043dbfe). */
    sortedLink = &cvar_vars;
    while (*sortedLink != NULL &&
           stricmp(cvar->name, (*sortedLink)->name) >= 0) {
        sortedLink = &(*sortedLink)->next;
    }
    cvar->next = *sortedLink;
    *sortedLink = cvar;

    cvar->flags = flags;
    hash = generateHashValue(name);
    cvar->hashNext = hashTable[hash];
    hashTable[hash] = cvar;
    return cvar;
}

/* Source: CoDUOMP.exe 0x0043dc50..0x0043df47.
 * Name: exact same-module Mac symbol Cvar_Set2. The original force path
 * bypasses write/cheat/console-lockout gates and clears any latched value;
 * the ordinary path preserves the restart latch behavior. */
cvar_t *Cvar_Set2(const char *name, const char *value, qboolean force)
{
    cvar_t *cvar;
    Com_PrintMessage(
        CVAR_SET_PRINT_CHANNEL_DEVELOPER,
        va("      cvar set %s %s\n", name, value));

    /* Retail formats the name with va() and passes the result as the
     * Com_Error format (0x0043da34, 0x0043dca3). */
    if (Cvar_ValidateString(name) == qfalse)
        Com_Error(ERR_FATAL, va("invalid cvar name string: %s", name));

    cvar = Cvar_FindVar(name);
    if (cvar == NULL) {
        if (value == NULL)
            return NULL;
        if (!force)
            return Cvar_Get(name, value, CVAR_USER_CREATED);
        else
            return Cvar_Get(name, value, 0);
    }

    if (value == NULL)
        value = cvar->resetString;

    if (strcmp(value, cvar->string) == 0) {
        if ((cvar->flags & CVAR_LATCH) != 0 &&
            cvar->latchedString != NULL) {
            Z_FreeInternal(cvar->latchedString);
            cvar->latchedString = NULL;
        }
        return cvar;
    }

    cvar_modifiedFlags |= cvar->flags;
    if (force == qfalse) {
        if ((cvar->flags & CVAR_ROM) != 0) {
            Com_Printf("%s is read only.\n", name);
            return cvar;
        }
        if ((cvar->flags & CVAR_INIT) != 0) {
            Com_Printf("%s is write protected.\n", name);
            return cvar;
        }
        if ((cvar->flags & CVAR_CHEAT) != 0 &&
            cvar_cheats->integer == 0) {
            Com_Printf("%s is cheat protected.\n", name);
            return cvar;
        }
        if (sv_console_lockout->integer != 0 &&
            com_sv_running->integer != 0) {
            Com_Printf(
                "Consol is locked out, cannot change cvars.\n");
            return cvar;
        }
        if ((cvar->flags & CVAR_LATCH) != 0) {
            if (cvar->latchedString != NULL) {
                if (strcmp(value, cvar->latchedString) == 0)
                    return cvar;
                Z_FreeInternal(cvar->latchedString);
            } else if (strcmp(value, cvar->string) == 0) {
                return cvar;
            }

            Com_Printf(
                "%s will be changed upon restarting.\n", name);
            cvar->latchedString = CopyStringInternal(value);
            cvar->modified = qtrue;
            return cvar;
        }
    } else if (cvar->latchedString != NULL) {
        Z_FreeInternal(cvar->latchedString);
        cvar->latchedString = NULL;
    }

    if (strcmp(value, cvar->string) != 0) {
        cvar->modified = qtrue;
        ++cvar->modificationCount;
        Z_FreeInternal(cvar->string);
        cvar->string = CopyStringInternal(value);
        cvar->value = (float)coduo_compat_atof(cvar->string);
        cvar->integer = coduo_compat_atoi(cvar->string);
    }
    return cvar;
}

/*
 * The Windows client and Linux dedicated bodies are the same forced-set
 * wrapper:
 *
 *   CoDUOMP.exe 0x0043df50
 *   coduo_lnxded 0x08073798
 *
 * The Linux EAX value after the call is merely the Cvar_Set2 result left in
 * the return register.  No Linux caller consumes it, and the Windows import
 * boundary plus the supporting Mac Cvar_Set symbol retain the canonical void
 * interface.
 */
void Cvar_Set(const char *name, const char *value)
{
    (void)Cvar_Set2(name, value, qtrue);
}

/* Source: CoDUOMP.exe 0x0043df70..0x0043df90.
 * Name and signature: same-family recovered Linux engine Cvar_VMSet. */
void Cvar_VMSet(vmCvar_t *vmCvar, const char *value)
{
    Cvar_Set(cvar_indexes[vmCvar->handle].name, value);
    Cvar_Update(vmCvar);
}

/* Source: CoDUOMP.exe 0x0043dfa0..0x0043dfac, recovered from an exporter
 * function-boundary gap.
 * Name: exact same-module Mac symbol Cvar_SetLatched. The original wrapper
 * forwards name and value unchanged with force set to false. */
void Cvar_SetLatched(const char *name, const char *value)
{
    (void)Cvar_Set2(name, value, qfalse);
}

/* Source: CoDUOMP.exe 0x0043dfb0..0x0043e030 and coduo_lnxded
 * 0x0807380c..0x080738a1. Integral floats use the integer spelling; other
 * values retain the original "%f" formatting. The Linux body performs the
 * conversion twice on its integer arm and compares the first integer in the
 * live x87 domain. Windows converts once through _ftol2 and narrows the
 * integer back to binary32 for its comparison. Every binary32 input produces
 * the same output text; the Linux port's redundant conversion and floating-
 * point status effects are compiler artifacts, so the main-platform Windows
 * source behavior is canonical. */
void Cvar_SetValue(const char *name, float value)
{
    char text[32];

    if (value == (int32_t)value)
        Com_sprintf(text, sizeof(text), "%i", (int32_t)value);
    else
        Com_sprintf(text, sizeof(text), "%f", value);

    Cvar_Set(name, text);
}

/* Source: CoDUOMP.exe 0x0043e040..0x0043e04d, recovered from an exporter
 * function-boundary gap.
 * Name: exact same-module Mac symbol Cvar_Reset. A NULL value selects the
 * cvar's resetString inside Cvar_Set2; force remains false. */
void Cvar_Reset(const char *name)
{
    (void)Cvar_Set2(name, NULL, qfalse);
}

/* Source: CoDUOMP.exe 0x0043e050..0x0043e08b.
 * Name: exact same-module Mac symbol Cvar_Register. */
void Cvar_Register(vmCvar_t *vmCvar, const char *name,
                   const char *defaultValue, uint32_t flags)
{
    cvar_t *const cvar = Cvar_Get(name, defaultValue, flags);

    if (vmCvar != NULL) {
        vmCvar->handle = (int32_t)(cvar - cvar_indexes);
        vmCvar->modificationCount = -1;
        Cvar_Update(vmCvar);
    }
}

/* Source: CoDUOMP.exe 0x0043e090..0x0043e131.
 * Name: exact same-module Mac symbol Cvar_Update. */
void Cvar_Update(vmCvar_t *vmCvar)
{
    const cvar_t *cvar;
    if ((unsigned)vmCvar->handle >= (unsigned)cvar_numIndexes) {
        Com_Error(ERR_DROP,
                  "\x15" "Cvar_Update: handle out of range");
    }

    cvar = &cvar_indexes[vmCvar->handle];
    if (cvar->modificationCount == vmCvar->modificationCount)
        return;
    if (cvar->string == NULL)
        return;

    vmCvar->modificationCount = cvar->modificationCount;
    if (strlen(cvar->string) + 1 > sizeof(vmCvar->string)) {
        Com_Error(
            ERR_DROP,
            "\x15" "Cvar_Update: src %s length %d exceeds "
            "MAX_CVAR_VALUE_STRING",
            cvar->string, strlen(cvar->string),
            sizeof(vmCvar->string));
    }

    Q_strncpyz(vmCvar->string, cvar->string,
               (int32_t)sizeof(vmCvar->string));
    vmCvar->value = cvar->value;
    vmCvar->integer = cvar->integer;
}

/*
 * Sources: CoDUOMP.exe 0x0043e140..0x0043e173 and coduo_lnxded's
 * corresponding Cvar initialization body.  Both register the same two cvars
 * with the same flags, then install the cvar commands.  The former Linux
 * `Cvar_ResetScriptInfo` name was a reconstruction-only mismatch; the Mac
 * symbol and Windows client identify the canonical original name Cvar_Init.
 */
void Cvar_Init(void)
{
    cvar_cheats = Cvar_Get("sv_cheats", "0", CVAR_ROM | CVAR_SYSTEMINFO);
    sv_console_lockout = Cvar_Get(
        "sv_console_lockout", "0", CVAR_ROM | CVAR_SYSTEMINFO);
    Cvar_AddCommands();
}

/* Source: CoDUOMP.exe 0x0043e180..0x0043e19a. Name and flag role: same-family recovered Linux engine
 * Cvar_ClearScriptSetServerinfoFlags. */
void Cvar_ClearScriptSetServerinfoFlags(void)
{
    cvar_t *cvar;
    for (cvar = cvar_vars;
         cvar != NULL;
         cvar = cvar->next) {
        cvar->flags &= ~CVAR_SCRIPT_SETCVAR_SERVERINFO;
    }
}
#endif

/* The cvar code is two source files in the original: Mac emits
 * Cvar_VariableValue..Cvar_AddCommands as one file (0x47540..0x48a80, reverse source
 * order) apart from generateHashValue..Cvar_ResetScriptInfo (0xdec60..0xdf900), and
 * retail's cvar literal run holds [Cvar_Update..generateHashValue] before
 * [Cvar_AddCommands..Cvar_Command], one run per object in link order. */
#if !defined(Q_CVAR_C_PIECE) || Q_CVAR_C_PIECE == 3
/* Cvar_NextExport's cursor: explicit zero, region 2 0x0389fd48 after the common unit's. */
cvar_t *cvarExportCursor = NULL;

/* Source: CoDUOMP.exe 0x0043e1a0..0x0043e1b7.
 * Name: exact same-module Mac symbol Cvar_VariableValue. */
float Cvar_VariableValue(const char *name)
{
    const cvar_t *const cvar = Cvar_FindVar(name);
    if (cvar == NULL)
        return 0.0f;
    return cvar->value;
}

/* Source: CoDUOMP.exe 0x0043e1c0..0x0043e1d1.
 * Name: exact same-module Mac symbol Cvar_VariableIntegerValue. */
int32_t Cvar_VariableIntegerValue(const char *name)
{
    const cvar_t *const cvar = Cvar_FindVar(name);
    if (cvar == NULL)
        return 0;
    return cvar->integer;
}

/* Source: CoDUOMP.exe 0x0043e1e0..0x0043e1f6.
 * Name and behavior: established id-engine cvar interface. The original
 * returns the shared empty string when the named cvar does not exist. */
const char *Cvar_VariableString(const char *name)
{
    const cvar_t *const cvar = Cvar_FindVar(name);
    if (cvar == NULL)
        return "";
    return cvar->string;
}

/* Source: CoDUOMP.exe 0x0043e200..0x0043e226.
 * Name: exact same-module Mac symbol Cvar_VariableStringBuffer. */
void Cvar_VariableStringBuffer(const char *name, char *buffer,
                               int32_t bufferLength)
{
    const cvar_t *const cvar = Cvar_FindVar(name);

    if (cvar == NULL) {
        buffer[0] = '\0';
        return;
    }

    Q_strncpyz(buffer, cvar->string, bufferLength);
}

/* Source: CoDUOMP.exe 0x0043e230..0x0043e250 and coduo_lnxded
 * Cvar_CommandCompletion. Both enumerate the sorted cvar chain. */
void Cvar_CommandCompletion(void (*callback)(const char *name))
{
    cvar_t *cvar;
    for (cvar = cvar_vars; cvar != NULL; cvar = cvar->next)
        callback(cvar->name);
}

/* Source: CoDUOMP.exe 0x0043e260..0x0043e2c5.
 * Name: exact same-module Mac symbol Cvar_SetCheatState. Cheat-protected
 * cvars whose current values differ are restored to their reset strings. */
void Cvar_SetCheatState(void)
{
    cvar_t *cvar;
    for (cvar = cvar_vars;
         cvar != NULL;
         cvar = cvar->next) {
        if ((cvar->flags & CVAR_CHEAT) != 0 &&
            strcmp(cvar->resetString, cvar->string) != 0) {
            (void)Cvar_Set(cvar->name, cvar->resetString);
        }
    }
}

/* Source: CoDUOMP.exe 0x0043e2d0..0x0043e353.
 * Name and behavior: exact same-module Mac symbol Cvar_Command. */
qboolean Cvar_Command(void)
{
    cvar_t *const cvar = Cvar_FindVar(Cmd_Argv(0));
    if (cvar == NULL)
        return qfalse;

    if (Cmd_Argc() == 1) {
        Com_Printf("\"%s\" is:\"%s^7\" default:\"%s^7\"\n",
                   cvar->name, cvar->string, cvar->resetString);
        if (cvar->latchedString != NULL)
            Com_Printf("latched: \"%s\"\n", cvar->latchedString);
    } else {
        (void)Cvar_Set2(cvar->name, Cmd_Argv(1), qfalse);
    }

    return qtrue;
}

/* Source: CoDUOMP.exe 0x0043e360..0x0043e4cd.
 * Name: exact same-module Mac symbol Cvar_Toggle_f. */
void Cvar_Toggle_f(void)
{
    int i;
    int v;
    const char *curval;

    if (Cmd_Argc() < 2) {
        Com_Printf("usage: toggle <variable> <optional value sequence>\n");
        return;
    }

    if (Cmd_Argc() == 2) {
        v = Cvar_VariableValue(Cmd_Argv(1));
        v = !v;
        Cvar_Set2(Cmd_Argv(1), va("%i", v), qfalse);
        return;
    }

    /* Retail rereads the argument count after Cvar_VariableString
     * (0x0043e409); the last argument does not cycle. */
    curval = Cvar_VariableString(Cmd_Argv(1));
    for (i = 2; i < Cmd_Argc() - 1; i++) {
        if (!strcmp(curval, Cmd_Argv(i))) {
            Cvar_Set2(Cmd_Argv(1), Cmd_Argv(i + 1), qfalse);
            return;
        }
    }
    Cvar_Set2(Cmd_Argv(1), Cmd_Argv(2), qfalse);
}

/* Source: CoDUOMP.exe 0x0043e4d0. Quake 3 body, including its
 * strlen(Cmd_Argv(i) + 1) length accounting (0x0043e540) and the
 * MAX_STRING_TOKENS - 2 bound (cmp 0xffe at 0x0043e550). */
void Cvar_Set_f(void)
{
    int32_t i, l, len;
    char combined[CVAR_SET_VALUE_BUFFER_SIZE];

    if (Cmd_Argc() < 3) {
        Com_Printf("usage: set <variable> <value>\n");
        return;
    }

    combined[0] = 0;
    l = 0;
    for (i = 2; i < Cmd_Argc(); i++) {
        len = strlen(Cmd_Argv(i) + 1);
        if (l + len >= CVAR_SET_VALUE_BUFFER_SIZE - 2)
            break;
        strcat(combined, Cmd_Argv(i));
        if (i != Cmd_Argc() - 1)
            strcat(combined, " ");
        l += len;
    }
    Cvar_Set2(Cmd_Argv(1), combined, qfalse);
}

/* Source: CoDUOMP.exe 0x0043e610..0x0043e650, recovered from an executable
 * gap. Name: exact same-module Mac symbol Cvar_SetU_f. */
void Cvar_SetU_f(void)
{
    cvar_t *cvar;
    if (Cmd_Argc() != 3) {
        Com_Printf("usage: setu <variable> <value>\n");
        return;
    }

    Cvar_Set_f();
    cvar = Cvar_FindVar(Cmd_Argv(1));
    if (cvar != NULL)
        cvar->flags |= CVAR_USERINFO;
}

/* Source: CoDUOMP.exe 0x0043e660..0x0043e6a0, recovered from an executable
 * gap. Name: exact same-module Mac symbol Cvar_SetS_f. */
void Cvar_SetS_f(void)
{
    cvar_t *cvar;
    if (Cmd_Argc() != 3) {
        Com_Printf("usage: sets <variable> <value>\n");
        return;
    }

    Cvar_Set_f();
    cvar = Cvar_FindVar(Cmd_Argv(1));
    if (cvar != NULL)
        cvar->flags |= CVAR_SERVERINFO;
}

/* Source: CoDUOMP.exe 0x0043e6b0..0x0043e6f0, recovered from an executable
 * gap. Name: exact same-module Mac symbol Cvar_SetA_f. */
void Cvar_SetA_f(void)
{
    cvar_t *cvar;
    if (Cmd_Argc() != 3) {
        Com_Printf("usage: seta <variable> <value>\n");
        return;
    }

    Cvar_Set_f();
    cvar = Cvar_FindVar(Cmd_Argv(1));
    if (cvar != NULL)
        cvar->flags |= CVAR_ARCHIVE;
}

/* Source: CoDUOMP.exe 0x0043e700..0x0043e753, recovered from an executable
 * gap. Name: exact same-module Mac symbol Cvar_SetFromCvar_f. */
void Cvar_SetFromCvar_f(void)
{
    if (Cmd_Argc() != 3) {
        Com_Printf(
            "usage: setfromcvar <variable> <variablein>\n");
        return;
    }

    Cvar_Set2(Cmd_Argv(1), Cvar_VariableString(Cmd_Argv(2)), qfalse);
}

/* Source: CoDUOMP.exe 0x0043e760..0x0043e789, recovered from an executable
 * gap. Name: exact same-module Mac symbol Cvar_Reset_f. */
void Cvar_Reset_f(void)
{
    if (Cmd_Argc() != 2) {
        Com_Printf("usage: reset <variable>\n");
        return;
    }

    (void)Cvar_Set2(Cmd_Argv(1), NULL, qfalse);
}

/* Source: CoDUOMP.exe 0x0043e790..0x0043e82a.
 * Name: exact same-module Mac symbol Cvar_WriteVariables. The active latched
 * value is written when present, and cl_cdkey is deliberately excluded. */
void Cvar_WriteVariables(int32_t fileHandle)
{
    char line[CVAR_WRITE_BUFFER_SIZE];
    cvar_t *cvar;

    for (cvar = cvar_vars;
         cvar != NULL;
         cvar = cvar->next) {
        if (Q_stricmp(cvar->name, "cl_cdkey") == 0)
            continue;
        if (cvar->flags & CVAR_ARCHIVE) {
            if (cvar->latchedString)
                Com_sprintf(line, sizeof(line), "seta %s \"%s\"\n", cvar->name, cvar->latchedString);
            else
                Com_sprintf(line, sizeof(line), "seta %s \"%s\"\n", cvar->name, cvar->string);
            FS_Printf(fileHandle, "%s", line);
        }
    }
}

/* Source: CoDUOMP.exe 0x0043e830..0x0043e8c1.
 * Name: exact same-module Mac symbol Cvar_WriteDefaults. Read-only,
 * user-created, cheat, and script-set cvars are not written as defaults. */
void Cvar_WriteDefaults(int32_t fileHandle)
{
    char line[CVAR_WRITE_BUFFER_SIZE];
    cvar_t *cvar;

    for (cvar = cvar_vars;
         cvar != NULL;
         cvar = cvar->next) {
        if (Q_stricmp(cvar->name, "cl_cdkey") == 0)
            continue;
        if (cvar->flags & CVAR_WRITE_DEFAULTS_EXCLUDED_FLAGS)
            continue;

        Com_sprintf(line, sizeof(line),
                    "set %s \"%s\"\n",
                    cvar->name, cvar->resetString);
        FS_Printf(fileHandle, "%s", line);
    }
}

/* Source: CoDUOMP.exe 0x0043e8d0..0x0043ea1c.
 * Name: exact same-module Mac symbol Cvar_List_f. */
void Cvar_List_f(void)
{
    cvar_t *var;
    int i;
    const char *match;

    if (Cmd_Argc() > 1)
        match = Cmd_Argv(1);
    else
        match = NULL;

    i = 0;
    for (var = cvar_vars; var; var = var->next, i++) {
        if (match && !Com_Filter(match, var->name, qfalse))
            continue;

        if (var->flags & CVAR_LIST_SERVERINFO_FLAGS)
            Com_Printf("S");
        else
            Com_Printf(" ");
        if (var->flags & CVAR_USERINFO)
            Com_Printf("U");
        else
            Com_Printf(" ");
        if (var->flags & CVAR_ROM)
            Com_Printf("R");
        else
            Com_Printf(" ");
        if (var->flags & CVAR_INIT)
            Com_Printf("I");
        else
            Com_Printf(" ");
        if (var->flags & CVAR_ARCHIVE)
            Com_Printf("A");
        else
            Com_Printf(" ");
        if (var->flags & CVAR_LATCH)
            Com_Printf("L");
        else
            Com_Printf(" ");
        if (var->flags & CVAR_CHEAT)
            Com_Printf("C");
        else
            Com_Printf(" ");

        Com_Printf(" %s \"%s\"\n", var->name, var->string);
    }

    Com_Printf("\n%i total cvars\n", i);
    Com_Printf("%i cvar indexes\n", cvar_numIndexes);
}

/* Source: CoDUOMP.exe 0x0043ea20..0x0043ea28.
 * Name and call target: same-family recovered Linux engine Cvar_Dump_f. */
void Cvar_Dump_f(void)
{
    Cvar_DumpToChannel(0);
}

/* Source: CoDUOMP.exe 0x0043ea30..0x0043eb72.
 * Name: same-family recovered Linux engine Cvar_DumpToChannel. A zero-channel
 * dump is suppressed unless logfile is active; an optional command argument
 * filters printed names without changing the reported total count. */
void Cvar_DumpToChannel(int32_t channel)
{
    const char *const match =
        Cmd_Argc() > 1 ? Cmd_Argv(1) : NULL;
    cvar_t *cvar;
    char line[CVAR_BIG_INFO_STRING_SIZE];
    int32_t count;

    if (channel == 0 &&
        (com_logfile == NULL || com_logfile->integer == 0)) {
        return;
    }

    /* Retail clears the count before the header print (0x0043ea9c). */
    count = 0;
    Com_PrintMessage(
        channel,
        "=============================== CVAR DUMP "
        "========================================\n");

    for (cvar = cvar_vars;
         cvar != NULL;
         cvar = cvar->next) {
        if (match == NULL ||
            Com_Filter(match, cvar->name, qfalse) != qfalse) {
            if (cvar->latchedString != NULL) {
                Com_sprintf(
                    line, sizeof(line),
                    "      %s \"%s\" -- latched \"%s\"\n",
                    cvar->name, cvar->string,
                    cvar->latchedString);
            } else {
                Com_sprintf(
                    line, sizeof(line),
                    "      %s \"%s\"\n",
                    cvar->name, cvar->string);
            }
            Com_PrintMessage(channel, line);
        }
        ++count;
    }

    Com_sprintf(
        line, sizeof(line),
        "\n%i total cvars\n%i cvar indexes\n",
        count, cvar_numIndexes);
    Com_PrintMessage(channel, line);
    Com_PrintMessage(
        channel,
        "=============================== END CVAR DUMP "
        "=====================================\n");
}

/* Source: CoDUOMP.exe 0x0043eb80..0x0043ebac.
 * Name and behavior: same-family recovered Linux engine Cvar_SetExisting.
 * Existing latch cvars use the ordinary Set2 path so their values remain
 * pending until restart; other existing cvars are changed immediately
 * through the force path. */
void Cvar_SetExisting(const char *name, const char *value)
{
    cvar_t *const cvar = Cvar_FindVar(name);
    if (cvar == NULL)
        return;

    if (cvar->flags & CVAR_LATCH)
        Cvar_Set2(name, value, qfalse);
    else
        Cvar_Set2(name, value, qtrue);
}

/* Source: CoDUOMP.exe 0x0043ebb0..0x0043ebf1.
 * Name and output roles: same-family recovered Linux engine
 * Cvar_NextExport. This is the engine side of the PunkBuster cvar enumerator,
 * not part of PunkBuster's statically linked implementation. */
qboolean Cvar_NextExport(const char **name, const char **string,
                         uint32_t *flags, const char **resetString)
{
    if (cvarExportCursor == NULL)
        cvarExportCursor = cvar_vars;
    else
        cvarExportCursor = cvarExportCursor->next;

    if (cvarExportCursor == NULL)
        return qfalse;

    *name = cvarExportCursor->name;
    *string = cvarExportCursor->string;
    *flags = cvarExportCursor->flags;
    *resetString = cvarExportCursor->resetString;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x0043ec00..0x0043ec5e.
 * Name: same-family recovered Linux engine PbCvarValidate. PunkBuster calls
 * this engine-owned consistency check through its host interface. */
char *PbCvarValidate(char *buffer)
{
    cvar_t *cvar = cvar_vars;

    buffer[0] = '\0';
    for (; cvar != NULL; cvar = cvar->next) {
        const float parsedValue = atof(cvar->string);
        const int32_t parsedInteger = atoi(cvar->string);
        if (parsedValue != cvar->value || parsedInteger != cvar->integer) {
            strcpy(buffer, cvar->name);
            break;
        }
    }
    return buffer;
}

/* Source: CoDUOMP.exe 0x0043ec60..0x0043ece7.
 * Name: exact same-module Mac symbol Cvar_Restart_f. */
void Cvar_Restart_f(void)
{
    cvar_t *var;
    cvar_t **prev;

    prev = &cvar_vars;
    while (1) {
        var = *prev;
        if (!var)
            break;

        /* don't mess with rom values, or some inter-module communication
         * will get broken */
        if (var->flags & CVAR_RESTART_PRESERVE_MASK) {
            prev = &var->next;
            continue;
        }

        /* throw out any variables the user created */
        if (var->flags & CVAR_USER_CREATED) {
            *prev = var->next;
            if (var->name)
                Z_FreeInternal(var->name);
            if (var->string)
                Z_FreeInternal(var->string);
            if (var->latchedString)
                Z_FreeInternal(var->latchedString);
            if (var->resetString)
                Z_FreeInternal(var->resetString);
            /* Apparent original-source bug kept by retail 0x0043ecc3: the
             * clear covers sizeof(var), the pointer, so only the name field
             * is zeroed and the hash chain keeps the freed record. */
            memset(var, 0, sizeof(var));
            continue;
        }

        Cvar_Set(var->name, var->resetString);

        prev = &var->next;
    }
}

/* Source: CoDUOMP.exe 0x0043ecf0..0x0043ed22.
 * Name and argument roles: same-family Linux server symbol
 * Cvar_SetConfigstringValues. */
void Cvar_SetConfigstringValues(int32_t base, int32_t count,
                                uint32_t flags)
{
    cvar_t *cvar;
    for (cvar = cvar_vars;
         cvar != NULL;
         cvar = cvar->next) {
        if ((cvar->flags & flags) != 0) {
            SV_SetConfigValueForKey(base, count,
                                    cvar->name, cvar->string);
        }
    }
}

/* Source: CoDUOMP.exe 0x0043ed30..0x0043ed67.
 * Name: exact same-module Mac symbol Cvar_InfoString. */
const char *Cvar_InfoString(uint32_t flags)
{
    /* Region-1 static 0x00998ba0; the name is a choice that reproduces its name-hash slot. */
    static char dst[CVAR_INFO_STRING_SIZE];
    cvar_t *cvar;
    dst[0] = '\0';
    for (cvar = cvar_vars;
         cvar != NULL;
         cvar = cvar->next) {
        if ((cvar->flags & flags) != 0) {
            Info_SetValueForKey(
                dst, cvar->name, cvar->string);
        }
    }
    return dst;
}

/* Source: CoDUOMP.exe 0x0043ed70..0x0043eda7.
 * Name: exact same-module Mac symbol Cvar_InfoString_Big. */
const char *Cvar_InfoString_Big(uint32_t flags)
{
    /* Region-1 static 0x00998fa0; the name is a choice that reproduces its name-hash slot. */
    static char dst[CVAR_BIG_INFO_STRING_SIZE];
    cvar_t *cvar;
    dst[0] = '\0';
    for (cvar = cvar_vars;
         cvar != NULL;
         cvar = cvar->next) {
        if ((cvar->flags & flags) != 0) {
            Info_SetValueForKey_Big(
                dst, cvar->name, cvar->string);
        }
    }
    return dst;
}

/* Source: CoDUOMP.exe 0x0043edb0..0x0043edc8.
 * Name: exact same-module Mac symbol Cvar_InfoStringBuffer. */
void Cvar_InfoStringBuffer(uint32_t flags, char *buffer,
                           int32_t bufferLength)
{
    Q_strncpyz(buffer, Cvar_InfoString(flags), bufferLength);
}

/* Source: CoDUOMP.exe 0x0043edd0..0x0043ee6c.
 * Name: exact same-module Mac symbol Cvar_AddCommands. */
void Cvar_AddCommands(void)
{
    Cmd_AddCommand("toggle", Cvar_Toggle_f);
    Cmd_AddCommand("set", Cvar_Set_f);
    Cmd_AddCommand("sets", Cvar_SetS_f);
    Cmd_AddCommand("setu", Cvar_SetU_f);
    Cmd_AddCommand("seta", Cvar_SetA_f);
    Cmd_AddCommand("setfromcvar", Cvar_SetFromCvar_f);
    Cmd_AddCommand("reset", Cvar_Reset_f);
    Cmd_AddCommand("cvarlist", Cvar_List_f);
    Cmd_AddCommand("cvardump", Cvar_Dump_f);
    Cmd_AddCommand("cvar_restart", Cvar_Restart_f);
}
#endif
