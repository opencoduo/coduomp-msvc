/*
 * Game-only data of the retail bg_misc translation unit, included first
 * by src/server/game/units/bg_misc.c: retail .data 0x20083428 eventnames,
 * 0x20083774 pEventNamesList.
 */
#include <stddef.h>
#include <stdint.h>

#include "game_globals.h"

/* Stock event-name string table recovered from 4d2391c1 .rodata string order. */
const char *eventnames[EV_MAX_EVENTS] = {
#include "qcommon/entity_event_names.inc"
};
const char **pEventNamesList = eventnames;
