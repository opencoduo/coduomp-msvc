// Source: uo_cgame_mp_x86.dll 0x30044b90..0x30044c0d
//
// CG_RegisterItems — register the visuals for every item present on the current
// map, from the CS_ITEMS config string's item-present bitfield.
//
// Function identity is established by the config-string lookup, the fixed item
// domain, and the call to CG_RegisterItemVisuals for each present item.

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

// The config string buffer occupies 260 bytes of the retail frame below the
// /GS cookie.
enum { CG_ITEMS_CONFIGSTRING_BUFSIZE = 260 };

// Item indices 1..133 are registered; the machine code compares i against the
// fixed literal 0x86 (134). Exact source symbol for the bound is unproven.
enum { CG_REGISTER_ITEMS_COUNT = 134 };

void CG_RegisterItems(void)
{
    char items[CG_ITEMS_CONFIGSTRING_BUFSIZE];
    int i;
    int bits;

    // The CS_ITEMS config string packs four item-present bits per hex digit,
    // low bit first.
    strcpy(items, CG_ConfigString(CS_ITEMS));
    for (i = 1; i < CG_REGISTER_ITEMS_COUNT; i++) {
        bits = items[i / 4];
        if (bits <= '9') {
            bits -= '0';
        } else {
            bits -= 'a' - 10;
        }
        if (bits & (1 << (i % 4))) {
            CG_RegisterItemVisuals(i);
        }
    }
}
