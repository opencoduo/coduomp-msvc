/* String_Report: retail cgame ui_shared (split from math_pool_helpers.c). */

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/* 0x3004ff30: no retail caller (Q3 String_Report). */
void String_Report(void)
{
    float f;

    Com_Printf("Memory/String Pool Info\n");
    Com_Printf("----------------\n");
    f = strPoolIndex;
    f /= UI_STRING_POOL_CAPACITY;
    f *= 100;
    Com_Printf("String Pool is %.1f%% full, %i bytes out of %i used.\n", f, strPoolIndex, UI_STRING_POOL_CAPACITY);
    f = allocPoint;
    f /= UI_MEMORY_POOL_CAPACITY;
    f *= 100;
    Com_Printf("Memory Pool is %.1f%% full, %i bytes out of %i used.\n", f, allocPoint, UI_MEMORY_POOL_CAPACITY);
}
