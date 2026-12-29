/* Retail engine win_files translation unit (0x0688f0..0x068f50), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#include "client/engine/system_files.c"
#include "filesystem/filesystem_directory.c"
#include "filesystem/filesystem_stream.c"
