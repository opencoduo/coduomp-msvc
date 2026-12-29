/* Retail engine FxArchive translation unit (0x09fc40..0x0a0340) and the effects data kept with it.
 * The other effects pieces moved to the C++ units that emit them in retail (FxExport,
 * FxPrimitives, FxScheduler, SFxHelper, FxUtil); originally assembled. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define FX_ARCHIVE_C_PIECE 1
#include "client/engine/effects/fx_archive.cpp"
#undef FX_ARCHIVE_C_PIECE
#define FX_RUNTIME_C_PIECE 1
#include "client/engine/effects/fx_runtime.c"
#undef FX_RUNTIME_C_PIECE
#define FX_MODEL_C_PIECE 3
#include "client/engine/effects/fx_model.c"
#undef FX_MODEL_C_PIECE
