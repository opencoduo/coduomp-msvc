#ifndef CODUOMP_SOUND_ALIAS_RUNTIME_SERVICES_H
#define CODUOMP_SOUND_ALIAS_RUNTIME_SERVICES_H

#include "qcommon/q_command.h"
#include "math/q_math.h"
#include "client/engine/sound/sound_system.h"
#include "sound/alias/sound_alias.h"

/* The engine's uncalled NOT_FROM_ORIGINAL_SOURCE boundary
 * helpers are gone (sound_alias_runtime.c and sound_alias_picker.c spell the
 * client work in place). Their "snd_list" literals were parsed at this
 * header's first include, ahead of Com_LoadSoundAliases' literals; retail
 * emits snd_list after "soundaliases/%s" (0x0059758c). */

#endif
