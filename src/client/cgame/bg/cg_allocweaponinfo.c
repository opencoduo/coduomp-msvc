// Source: uo_cgame_mp_x86.dll 0x3000fe00..0x3000fed1
//
// InitWeaponInfo — allocate and default-initialize a weaponInfo_t record during
// weapon-definition parsing.
// The
// machine code allocates a 0x4bc-byte weaponInfo_t, registers it in the bg_weaponInfos
// pointer array, and defaults its string fields — it is weapon-info allocation, not
// a script player-killed callback. Name is provisional-by-role (no cgame symbol
// table recovered); the "InitWeaponInfo" role is proven by:
//   - allocation size 0x4bc == sizeof(weaponInfo_t) (server weaponInfo_s extent);
//   - the result stored into bg_weaponInfos[index] (0x30134cd8) with weaponIndex
//     (+0x00) = index and name (+0x04) = CopyString("");
//   - the field descriptor table it walks (0x300843a8: "displayName"@0x08,
//     "gunModel"@0x10, "modeName"@0x78, ...) matching weaponInfo_t field offsets.
//
// Nonstandard calling convention (register + stack args, plain RET / caller-cleaned):
//   ECX = index, [ESP+arg0] = fields table pointer, EAX = fieldCount (the game
//   module's BG_AllocWeaponInfoDefaults 0x2000fbd0 has the same body and ABI).
// EBX/ESI/EDI/EBP are callee-saved (pushed at entry, popped at exit).
//
// Machine-code notes:
//   0x3000fe11 CALL [cgame_syscall]  cgame_syscall(206 /*0xce*/, 0x4bc)  -> weaponInfo_t*
//   0x3000fe1e MOV [bg_weaponInfos + index*4], weaponInfo
//   0x3000fe21 MOV [weaponInfo], index                 weaponInfo->weaponIndex = index
//   0x3000fe23 MOV AL,[g_str_empty]; TEST AL,AL        empty-string fast path test
//     if the source byte is 0: name = bg_weaponEmptyString (0x300a7e34, cached "").
//     else: buf = cgame_syscall(208 /*0xd0/, 1, 1); strcpy(buf, g_str_empty).
//   0x3000fe62 TEST EDI,EDI; JLE ...                   skip the field loop if count<=0
//   field loop (0x3000fe72..0x3000fec8): for each descriptor, only type-0 (string)
//     fields are defaulted; the field pointer is (char*)weaponInfo + offset, set to
//     either bg_weaponEmptyString or a fresh CopyString("").
//   0x3000fecd MOV EAX,EBX; RET                        returns the new weaponInfo_t.
//
// The empty-string fast path (byte at g_str_empty is 0) is always taken at runtime
// because g_str_empty is the read-only "" literal; the CopyString branch is a
// faithful translation of the emitted code, not observed to run for this source.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void *trap_Hunk_AllocLowInternal(int size);

weaponInfo_t *InitWeaponInfo(int index, const parseField_t *fields, int fieldCount)
{
    weaponInfo_t *weaponInfo;
    const parseField_t *field;
    int i;

    weaponInfo = (weaponInfo_t *)trap_Hunk_AllocLowInternal(sizeof(*weaponInfo));
    bg_weaponInfos[index] = weaponInfo;
    weaponInfo->weaponIndex = index;
    SetConfigString("", (char **)&weaponInfo->pickupName);

    for (i = 0, field = fields; i < fieldCount; i++, field++) {
        if (field->type == PARSE_FIELD_STRING_ALLOC)
            SetConfigString("", (char **)((char *)weaponInfo + field->offset));
    }

    return weaponInfo;
}
