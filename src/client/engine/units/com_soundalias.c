/* Retail engine com_soundalias translation unit (0x036430..0x039880), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
/* The file-static sound-alias state is defined before its first user. */
#include "sound/alias/sound_alias_globals.c"
#include "client/engine/sound/sound_alias_diagnostics.c"
#define SOUND_ALIAS_SUBTITLE_REFS_C_PIECE 1
#include "sound/alias/sound_alias_subtitle_refs.c"
#undef SOUND_ALIAS_SUBTITLE_REFS_C_PIECE
#define SOUND_ALIAS_LOOKUP_C_PIECE 1
#include "sound/alias/sound_alias_lookup.c"
#undef SOUND_ALIAS_LOOKUP_C_PIECE
#include "sound/alias/sound_alias_parse.c"
#include "sound/alias/sound_alias_build.c"
#include "sound/alias/sound_alias_csv.c"
#include "sound/alias/sound_alias_permanent.c"
#include "client/engine/sound/sound_alias_runtime.c"
#include "sound/alias/sound_alias_loadspec.c"
#include "sound/alias/sound_alias_runtime.c"
#define SOUND_ALIAS_LOOKUP_C_PIECE 2
#include "sound/alias/sound_alias_lookup.c"
#undef SOUND_ALIAS_LOOKUP_C_PIECE
#include "sound/alias/sound_alias_picker.c"
#define SOUND_ALIAS_LOOKUP_C_PIECE 3
#include "sound/alias/sound_alias_lookup.c"
#undef SOUND_ALIAS_LOOKUP_C_PIECE
#define SOUND_ALIAS_SUBTITLE_REFS_C_PIECE 2
#include "sound/alias/sound_alias_subtitle_refs.c"
#undef SOUND_ALIAS_SUBTITLE_REFS_C_PIECE
#include "sound/alias/sound_alias_localize.c"
#include "client/engine/sound/sound_alias_localize_command.c"
