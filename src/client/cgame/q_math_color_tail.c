#include "client/cgame/globals.h"

/* .rdata 0x30072094, directly after the colour table: an unreferenced 55, the
 * Quake 3 ui_shared.c binding count (`sizeof(g_bindings) / sizeof(bind_t)`;
 * the binding loops use the constant). Retail ui keeps the same value at
 * 0x4003265c; defining it in the shared ui_bindings.c moves ui's literal pool
 * (0x40035960) off its retail addresses while ui still carries the engine-shared
 * axisAnglePi/axisAngleHalfCircle duplicates, so it stays cgame-only. */
const int g_bindCount = 55;
