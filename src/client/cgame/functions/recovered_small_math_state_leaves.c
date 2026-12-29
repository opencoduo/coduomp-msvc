// Small complete leaf routines recovered from uo_cgame_mp_x86.dll.
// Functions
// whose original symbol is not proven retain an address-shaped name.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

// Source RVA: 0x3005b100
void Menu_Reset(void)
{
    menuCount = 0;
}

// Source RVA: 0x3005b110
displayContextDef_t *Display_GetContext(void)
{
    return DC;
}
