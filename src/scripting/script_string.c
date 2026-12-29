#ifndef SCRIPT_STRING_C_DECLS
#define SCRIPT_STRING_C_DECLS
#include "reference_static_assert.h"
#include "compat/coduo_compiler.h"
#include "script_memory.h"
#include "script_runtime_host.h"
#include "script_string.h"

#include "qcommon/com_sprintf.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* The retained string interning subsystem corresponds to the common Windows
 * CoDUOMP.exe SL_* cluster and the coduo_lnxded cluster beginning at
 * 0x080a4430.  Its
 * table geometry, string-entry layout, hashing, ownership bits, reference
 * operations, and canonicalization agree; the few proven source-interface
 * distinctions are gated at the affected functions below. */

#ifndef SCRIPT_STRING_USAGE_RUNTIME
#define SCRIPT_STRING_USAGE_RUNTIME 1
#endif
enum {
    SCRIPT_STRING_HASH_SHORT_TEXT_LIMIT = 256,
    SCRIPT_STRING_HASH_MULTIPLIER = 31,
    SCRIPT_STRING_HASH_OCCUPIED = 0x8000,
    SCRIPT_STRING_HASH_CHAINED = 0x4000,
    SCRIPT_STRING_HASH_FLAGS_MASK = 0xc000,
    SCRIPT_STRING_HASH_LINK_MASK = 0x3fff,
    SCRIPT_STRING_CANONICAL_FILENAME_TYPE = 7,
    SCRIPT_STRING_DEFAULT_TYPE = 6,
    SCRIPT_STRING_RUNTIME_TYPE = 14,
    SCRIPT_STRING_USAGE_CANONICAL = 2,
    SCRIPT_STRING_FORMAT_BUFFER_SIZE = 128,
    SCRIPT_STRING_HANDLE_UNIT_SIZE = 8,
    SCRIPT_STRING_TEMP_HASH_ENTRY_COUNT = 65536
};

/* This type describes the original header fields and layout. String storage
 * uses the whole allocator array's character representation, never a header
 * structure overlaid on an allocator block. */
typedef struct script_string_header_s {
    uint16_t refCount;
    unsigned char byteCount;
    unsigned char flags;
} script_string_header_t;

enum {
    SCRIPT_STRING_MAX_BYTE_COUNT = SCRIPT_MEMORY_MAX_ALLOCATION_SIZE - sizeof(script_string_header_t) - 1
};

REFERENCE_STATIC_ASSERT_MSG(scripting_script_string, __LINE__, sizeof(script_string_header_t) == 4 &&
                   __alignof(script_string_header_t) == 2 &&
                   offsetof(script_string_header_t, refCount) == 0 &&
                   offsetof(script_string_header_t, byteCount) == 2 &&
                   offsetof(script_string_header_t, flags) == 3,
               "original i386 script-string header layout changed");

/* Original string entry view: the header followed by the interned bytes. */
typedef struct RefString {
    uint16_t refCount;
    unsigned char byteLen;
    unsigned char user;
    char str[1];
} RefString;

/* Built with /GS: retail char-buffer functions in this unit check __security_cookie. */
#endif /* SCRIPT_STRING_C_DECLS */

#if !defined(SCRIPT_STRING_C_PIECE) || SCRIPT_STRING_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0047ff30..0x0047ff57. */
void SL_BeginLoadScripts(void)
{
    Hunk_SetHighTempMark();
    script_canonicalStrMap =
        (uint16_t *)SCRIPT_HUNK_ALLOC(SCRIPT_STRING_TEMP_HASH_ENTRY_COUNT *
                          sizeof(script_canonicalStrMap[0]));
    script_stringCanonicalCount = 0;
}

/* Source: CoDUOMP.exe 0x0047ff60..0x0047ff9b. */
void SL_EndLoadScripts(void)
{
    Hunk_ClearToHighTempMark();
}

/* Source: CoDUOMP.exe 0x0047ffa0..0x0047ffe2. */
uint16_t SL_TransferToCanonicalString(uint16_t stringValue)
{
    SL_TransferRefToString(stringValue, SCRIPT_STRING_USAGE_CANONICAL);
    if (script_canonicalStrMap[stringValue]) {
        return script_canonicalStrMap[stringValue];
    }
    script_canonicalStrMap[stringValue] = ++script_stringCanonicalCount;
    return script_stringCanonicalCount;
}

/* Source: CoDUOMP.exe 0x0047fff0..0x00480018. */
uint16_t SL_FindCanonicalString(const char *text)
{
    uint16_t hash = SL_FindString(text);

    return script_canonicalStrMap[hash];
}
#endif

#if !defined(SCRIPT_STRING_C_PIECE) || SCRIPT_STRING_C_PIECE == 2
/* Retail region 1 of scr_stringlist (C++ external definitions), 0x00a56b40..0x00a66b47 in c1-key order
 * (script_stringFreeHashSlot chosen for key order). */
script_string_hash_slot_t *script_stringFreeHashSlot;
script_string_hash_slot_t script_stringHashSlots[16384];

/* Source: CoDUOMP.exe 0x00482270..0x0048227c.
 * Same-module Mac identity: GetRefString(unsigned short). The returned pointer
 * is the header of the string-pool entry selected by the 16-bit arena handle. */
static unsigned char *GetRefStringByHandle(uint16_t string)
{
    return script_stringPoolBase + (size_t)string * SCRIPT_STRING_HANDLE_UNIT_SIZE;
}

/* Source: CoDUOMP.exe 0x00482280..0x00482283.
 * Same-module Mac identity: GetRefString(const char *). This overload reverses
 * the fixed header displacement used by SL_ConvertToString. */
static const unsigned char *GetRefStringByText(const char *text)
{
    return (const unsigned char *)text - sizeof(script_string_header_t);
}

/* Source: CoDUOMP.exe 0x00482290..0x004822aa.
 * String handles are allocator-unit indexes, so byte addressing is intrinsic
 * to this arena boundary rather than a recovered struct-array access. */
const char *SL_ConvertToString(uint16_t stringValue)
{
    return stringValue ? ((RefString *)GetRefStringByHandle(stringValue))->str : NULL;
}

/* Source: CoDUOMP.exe 0x004822b0..0x004822c2.
 * Name and argument: exact same-module Mac symbol SL_ConvertFromString. */
uint16_t SL_ConvertFromString(const char *text)
{
    return (uint16_t)((GetRefStringByText(text) - script_stringPoolBase) / SCRIPT_STRING_HANDLE_UNIT_SIZE);
}

/* Source: CoDUOMP.exe 0x004822d0..0x0048230b.
 * The hash is returned as a 16-bit value (it is at most 0x3fff): the body is
 * unchanged, and SL_FreeString's caller-side narrowing then disappears, which
 * places the MT_FreeIndex argument copy right after this call as retail does
 * (`mov ecx,edi` at 0x00482a2e). */
uint16_t GetHashCode(const char *str, unsigned int len)
{
    unsigned int i;

    if (len < SCRIPT_STRING_HASH_SHORT_TEXT_LIMIT) {
        for (i = 0; len; --len) {
            i = SCRIPT_STRING_HASH_MULTIPLIER * i + *str++;
        }
        return i % SCRIPT_STRING_HASH_LINK_MASK + 1;
    }
    return (len >> 2) % SCRIPT_STRING_HASH_LINK_MASK + 1;
}

/* Source: CoDUOMP.exe 0x00482310..0x00482387. */
void SL_Init(void)
{
    unsigned int hash;
    script_string_hash_slot_t *entry;
    uint16_t prev;

    MT_Init();
    script_stringHashSlots[0].linkAndFlags = 0;
    prev = 0;
    for (hash = 1; hash < SCRIPT_STRING_HASH_SLOT_COUNT; ++hash) {
        entry = &script_stringHashSlots[hash];
        entry->linkAndFlags = 0;
        script_stringHashSlots[prev].linkAndFlags |= hash;
        entry->stringHandle = prev;
        prev = hash;
    }
    script_stringHashSlots[0].stringHandle = prev;
}

/* Source: CoDUOMP.exe 0x00482390..0x004824d7.  A match found in a chain is
 * moved to the hash head. */
uint16_t SL_FindStringOfLen(const char *str, unsigned int len)
{
    uint16_t hash;
    script_string_hash_slot_t *entry;
    RefString *refStr;
    uint16_t prev;
    uint16_t newIndex;
    script_string_hash_slot_t *newEntry;
    uint16_t stringValue;

    hash = GetHashCode(str, len);
    entry = &script_stringHashSlots[hash];
    if ((entry->linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK) == SCRIPT_STRING_HASH_OCCUPIED) {
        refStr = (RefString *)GetRefStringByHandle(entry->stringHandle);
        if (refStr->byteLen == (unsigned char)len && !memcmp(refStr->str, str, len)) {
            return entry->stringHandle;
        }

        prev = hash;
        newIndex = entry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
        for (newEntry = &script_stringHashSlots[newIndex]; newEntry != entry; newEntry = &script_stringHashSlots[newIndex]) {
            refStr = (RefString *)GetRefStringByHandle(newEntry->stringHandle);
            if (refStr->byteLen == (unsigned char)len && !memcmp(refStr->str, str, len)) {
                script_stringHashSlots[prev].linkAndFlags = script_stringHashSlots[prev].linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK | newEntry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
                newEntry->linkAndFlags = newEntry->linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK | entry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
                entry->linkAndFlags = entry->linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK | newIndex;
                stringValue = newEntry->stringHandle;
                newEntry->stringHandle = entry->stringHandle;
                entry->stringHandle = stringValue;
                return stringValue;
            }
            prev = newIndex;
            newIndex = newEntry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
        }
    }
    return 0;
}

/* Source: CoDUOMP.exe 0x004824e0..0x004824fb.
 * Name and role: exact same-module Mac symbol SL_FindString. The Windows
 * optimizer passes text in EDX and emits strlen(text) + 1 inline. */
uint16_t SL_FindString(const char *str)
{
    return SL_FindStringOfLen(str, strlen(str) + 1);
}

/* Source: CoDUOMP.exe 0x00482500..0x0048256f. */
uint16_t SL_FindLowercaseString(const char *str)
{
    char *stra;
    int len;
    int i;

    len = strlen(str) + 1;
    stra = (char *)CODUO_ALLOCA(len);
    for (i = len - 1; i >= 0; --i) {
        stra[i] = tolower(str[i]);
    }
    return SL_FindStringOfLen(stra, len);
}

/* Source: CoDUOMP.exe 0x00482570..0x004828a7.  The type argument is only
 * forwarded to MT_AllocIndex, which never reads it; forwarding keeps it a
 * pushed fourth argument at every retail call site. */
uint16_t SL_GetStringOfLen(const char *str, unsigned char user, unsigned int len, int type)
{
    /* Locals and statement order follow coduo_lnxded 0x080a4884: the byte
     * length is narrowed once up front, each match arm updates the user
     * bits itself, and each unlinking arm reads its own link fields. */
    uint16_t hash;
    script_string_hash_slot_t *entry;
    unsigned char byteLen;
    /* Dead initializers: they number refStr..newEntry ahead of hash and entry, so newEntry
     * is symbol 8 and the found-arm xor/and/xor merge loads the previous slot first (0x004826d3). */
    RefString *refStr = NULL;
    uint16_t prev = 0;
    uint16_t newIndex = 0;
    script_string_hash_slot_t *newEntry = NULL;
    uint16_t stringValue;
    uint16_t newNext;
    uint16_t freeNext;

    hash = GetHashCode(str, len);
    entry = &script_stringHashSlots[hash];
    byteLen = (unsigned char)len;
    if ((entry->linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK) == SCRIPT_STRING_HASH_OCCUPIED) {
        refStr = (RefString *)GetRefStringByHandle(entry->stringHandle);
        if (refStr->byteLen == byteLen && !memcmp(refStr->str, str, len)) {
            if (!(refStr->user & user)) {
                refStr->user |= user;
                ++refStr->refCount;
            }
            return entry->stringHandle;
        }

        prev = hash;
        newIndex = entry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
        for (newEntry = &script_stringHashSlots[newIndex]; newEntry != entry; newEntry = &script_stringHashSlots[newIndex]) {
            refStr = (RefString *)GetRefStringByHandle(newEntry->stringHandle);
            if (refStr->byteLen == byteLen && !memcmp(refStr->str, str, len)) {
                /* 0x004826cc..0x004826e4: the merge loads the previous
                 * link before the found entry's link. */
                script_stringHashSlots[prev].linkAndFlags = newEntry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK | script_stringHashSlots[prev].linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK;
                newEntry->linkAndFlags = newEntry->linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK | entry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
                entry->linkAndFlags = entry->linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK | newIndex;
                stringValue = newEntry->stringHandle;
                newEntry->stringHandle = entry->stringHandle;
                entry->stringHandle = stringValue;
                if (!(refStr->user & user)) {
                    refStr->user |= user;
                    ++refStr->refCount;
                }
                return entry->stringHandle;
            }
            prev = newIndex;
            newIndex = newEntry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
        }

        newIndex = script_stringHashSlots[0].linkAndFlags;
        if (!newIndex) {
            Scr_DumpScriptThreads();
            Scr_DumpScriptVariables();
            Com_Error(ERR_DROP, "\x15" "exceeded maximum number of script strings\n");
        }
        newEntry = &script_stringHashSlots[newIndex];
        freeNext = newEntry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
        script_stringHashSlots[0].linkAndFlags = freeNext;
        script_stringHashSlots[freeNext].stringHandle = 0;
        newEntry->linkAndFlags = entry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK | SCRIPT_STRING_HASH_CHAINED;
        /* 0x004826ad merges the link bits with xor/and/xor: newIndex is masked. */
        entry->linkAndFlags = entry->linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK | newIndex & SCRIPT_STRING_HASH_LINK_MASK;
        newEntry->stringHandle = entry->stringHandle;
    } else {
        if (!(entry->linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK)) {
            prev = entry->stringHandle;
            newNext = entry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
            script_stringHashSlots[prev].linkAndFlags = script_stringHashSlots[prev].linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK | newNext;
            script_stringHashSlots[newNext].stringHandle = prev;
        } else {
            newNext = entry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
            prev = newNext;
            while ((script_stringHashSlots[prev].linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK) != hash) {
                prev = script_stringHashSlots[prev].linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
            }

            newIndex = script_stringHashSlots[0].linkAndFlags;
            if (!newIndex) {
                Scr_DumpScriptThreads();
                Scr_DumpScriptVariables();
                Com_Error(ERR_DROP, "\x15" "exceeded maximum number of script strings\n");
            }
            newEntry = &script_stringHashSlots[newIndex];
            freeNext = newEntry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
            script_stringHashSlots[0].linkAndFlags = freeNext;
            script_stringHashSlots[freeNext].stringHandle = 0;
            script_stringHashSlots[prev].linkAndFlags = script_stringHashSlots[prev].linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK | newIndex;
            newEntry->linkAndFlags = newNext | SCRIPT_STRING_HASH_CHAINED;
            newEntry->stringHandle = entry->stringHandle;
        }
        entry->linkAndFlags = hash | SCRIPT_STRING_HASH_OCCUPIED;
    }

    entry->stringHandle = MT_AllocIndex(len + sizeof(script_string_header_t), type);
    refStr = (RefString *)GetRefStringByHandle(entry->stringHandle);
    Com_Memcpy(refStr->str, str, len);
    refStr->user = user;
    refStr->refCount = 0;
    refStr->byteLen = byteLen;
    return entry->stringHandle;
}

/* Windows source: CoDUOMP.exe 0x004828b0..0x004828d5.
 * Linux source: coduo_lnxded 0x080a4d5c..0x080a4d98.
 * Linux narrows user to a byte at entry; Windows forwards its complete dword
 * and SL_GetStringOfLen consumes its low byte. */
uint16_t SL_GetString_(const char *text, int32_t user, int32_t type)
{
    return SL_GetStringOfLen(
        text, (uint8_t)user, (uint32_t)strlen(text) + 1u, type);
}

/* Windows source: CoDUOMP.exe 0x004828e0..0x0048290c.
 * Linux source: coduo_lnxded 0x080a4d9a..0x080a4dc5. */
uint16_t SL_GetString(const char *text, int32_t user)
{
    return SL_GetString_(text, user, SCRIPT_STRING_DEFAULT_TYPE);
}

/* Source: CoDUOMP.exe 0x00482910..0x00482977. */
uint16_t SL_GetLowercaseStringOfLen(const char *str, unsigned char user, int len, int type)
{
    char *stra;
    int i;

    stra = (char *)CODUO_ALLOCA(len);
    for (i = len - 1; i >= 0; --i) {
        stra[i] = tolower(str[i]);
    }
    return SL_GetStringOfLen(stra, user, len, type);
}

/* Windows source: CoDUOMP.exe 0x00482980..0x004829a5.
 * Linux source: coduo_lnxded 0x080a4e42..0x080a4e7e. */
uint16_t SL_GetLowercaseString_(const char *text, int32_t user,
                               int32_t type)
{
    return SL_GetLowercaseStringOfLen(
        text, (uint8_t)user, (uint32_t)strlen(text) + 1u, type);
}

/* Windows source: CoDUOMP.exe 0x004829b0..0x004829dc.
 * Linux source immediately follows SL_GetLowercaseString_. */
uint16_t SL_GetLowercaseString(const char *text, int32_t user)
{
    return SL_GetLowercaseString_(text, user,
                                  SCRIPT_STRING_DEFAULT_TYPE);
}

/* Source: CoDUOMP.exe 0x004829e0..0x004829fc.
 * Name: exact same-module Mac symbol SL_TransferRefToString. A usage bit owns
 * one reference: if another transfer already installed that owner, discard
 * the redundant reference; otherwise transfer it by setting the owner bit. */
void SL_TransferRefToString(uint16_t stringValue, unsigned char user)
{
    RefString *refStr = (RefString *)GetRefStringByHandle(stringValue);
    unsigned char data = refStr->user;

    if (data & user) {
        --refStr->refCount;
    } else {
        refStr->user = data | user;
    }
}

/* Source: CoDUOMP.exe 0x00482a00..0x00482a10.
 * Name: exact same-module Mac symbol SL_AddRefToString. */
void SL_AddRefToString(uint16_t stringValue)
{
    ++((RefString *)GetRefStringByHandle(stringValue))->refCount;
}

/* Source: CoDUOMP.exe 0x00482a20..0x00482af6.
 * Parameter order from the Mac symbol SL_FreeString__FUsPCcUi (handle, text,
 * length); the image is identical for either order. */
void SL_FreeString(uint16_t stringValue, const char *str, unsigned int len)
{
    uint16_t hash;
    script_string_hash_slot_t *entry;
    uint16_t index;
    script_string_hash_slot_t *newEntry;
    uint16_t prev;
    uint16_t head;

    hash = GetHashCode(str, len);
    entry = &script_stringHashSlots[hash];
    MT_FreeIndex(stringValue, len + sizeof(script_string_header_t));

    index = entry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
    newEntry = &script_stringHashSlots[index];
    if (entry->stringHandle == stringValue) {
        /* 0x00482a60 keeps the relinking arm in line and branches out to
         * the arm that selects the head entry itself. */
        if (newEntry != entry) {
            entry->linkAndFlags = newEntry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK | SCRIPT_STRING_HASH_OCCUPIED;
            script_stringFreeHashSlot = entry;
            entry->stringHandle = newEntry->stringHandle;
        } else {
            newEntry = entry;
            index = hash;
        }
    } else {
        prev = hash;
        while (newEntry->stringHandle != stringValue) {
            prev = index;
            index = newEntry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
            newEntry = &script_stringHashSlots[index];
        }
        script_stringHashSlots[prev].linkAndFlags = script_stringHashSlots[prev].linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK | newEntry->linkAndFlags & SCRIPT_STRING_HASH_LINK_MASK;
    }

    /* 0x00482ad0..0x00482ad9: one load of the free-list head serves both
     * reads (the link store goes through SI, the index through DX). */
    head = script_stringHashSlots[0].linkAndFlags;
    newEntry->linkAndFlags = script_stringHashSlots[0].linkAndFlags;
    newEntry->stringHandle = 0;
    script_stringHashSlots[head].stringHandle = index;
    script_stringHashSlots[0].linkAndFlags = index;
}

/* Source: CoDUOMP.exe 0x00482b00..0x00482b3d. */
void SL_RemoveRefToString(uint16_t stringValue)
{
    RefString *refStr = (RefString *)GetRefStringByHandle(stringValue);

    if (refStr->refCount) {
        --refStr->refCount;
    } else {
        SL_FreeString(stringValue, refStr->str, strlen(refStr->str) + 1);
    }
}

/* Source: CoDUOMP.exe 0x00482b40..0x00482b6c. */
void SL_RemoveRefToStringOfLen(uint16_t stringValue, unsigned int len)
{
    RefString *refStr = (RefString *)GetRefStringByHandle(stringValue);

    if (refStr->refCount) {
        --refStr->refCount;
    } else {
        SL_FreeString(stringValue, refStr->str, len);
    }
}

/* Source: CoDUOMP.exe 0x00482b70..0x00482bd5. */
void Scr_SetString(uint16_t *slot, uint16_t value)
{
    if (*slot != 0) {
        SL_RemoveRefToString(*slot);
    }
    if (value != 0) {
        SL_AddRefToString(value);
    }
    *slot = value;
}

/* Source: CoDUOMP.exe 0x00482be0..0x00482c09. */
uint16_t Scr_AllocString(const char *text)
{
    return SL_GetString(text, SCRIPT_STRING_USAGE_RUNTIME);
}

/* Source: CoDUOMP.exe 0x00482c10..0x00482c73. */
uint16_t SL_GetStringForFloat(float value)
{
    char text[SCRIPT_STRING_FORMAT_BUFFER_SIZE];

    sprintf(text, "%g", value);
    return SL_GetString_(text, 0, SCRIPT_STRING_RUNTIME_TYPE);
}

/* Source: CoDUOMP.exe 0x00482c80..0x00482cde. */
uint16_t SL_GetStringForInt(int32_t value)
{
    char text[SCRIPT_STRING_FORMAT_BUFFER_SIZE];

    sprintf(text, "%i", value);
    return SL_GetString_(text, 0, SCRIPT_STRING_RUNTIME_TYPE);
}

/* Source: CoDUOMP.exe 0x00482ce0..0x00482d53. */
uint16_t SL_GetStringForVector(const float *vector)
{
    char text[SCRIPT_STRING_FORMAT_BUFFER_SIZE];

    sprintf(text, "(%.2f, %.2f, %.2f)", vector[0], vector[1], vector[2]);
    return SL_GetString_(text, 0, SCRIPT_STRING_RUNTIME_TYPE);
}

/* Source: CoDUOMP.exe 0x00482d60..0x00482dfa. */
void SL_ShutdownSystem(uint8_t usage)
{
    unsigned int hash;
    script_string_hash_slot_t *entry;
    unsigned char *refStr;

    for (hash = 1; hash < SCRIPT_STRING_HASH_SLOT_COUNT; ++hash) {
        do {
            entry = &script_stringHashSlots[hash];
            if (!(entry->linkAndFlags & SCRIPT_STRING_HASH_FLAGS_MASK)) {
                break;
            }
            refStr = GetRefStringByHandle(entry->stringHandle);
            if (!(refStr[offsetof(script_string_header_t, flags)] & usage)) {
                break;
            }
            refStr[offsetof(script_string_header_t, flags)] &= ~usage;
            script_stringFreeHashSlot = NULL;
            SL_RemoveRefToString(entry->stringHandle);
        } while (script_stringFreeHashSlot);
    }
}

/* Source: CoDUOMP.exe 0x00482e00..0x00482e66. */
void CreateCanonicalFilename(char *dest, const char *source,
                             int32_t maxLength)
{
    unsigned char ch;

    do {
        do {
            do {
                ch = *source++;
            } while (ch == '\\');
        } while (ch == '/');

        while (ch >= ' ') {
            /* 0x00482e22 sign-extends BL before the retail CRT call. */
            *dest++ = tolower((char)ch);
            if (!--maxLength) {
                /* Report the advanced source cursor and exhausted remaining capacity. */
                Com_Error(ERR_DROP,
                          "\x15" "Filename '%s' exceeds maximum length of %d",
                          source, maxLength);
            }
            if (ch == '\\') {
                break;
            }

            ch = *source++;
            if (ch == '/') {
                ch = '\\';
            }
        }
    } while (ch);

    *dest = 0;
}

/* Source: CoDUOMP.exe 0x00482e70..0x00482ecc. */
uint16_t Scr_CreateCanonicalFilename(const char *filename)
{
    char canonical[MAX_STRING_CHARS];

    CreateCanonicalFilename(
        canonical, filename, MAX_STRING_CHARS);
    return SL_GetString_(canonical, 0,
                         SCRIPT_STRING_CANONICAL_FILENAME_TYPE);
}
#endif
