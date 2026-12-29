/* Retail engine xmodel translation unit (0x09cce0..0x09f570), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * compiled as C++ (/TP, units.mk) like retail: 0x00b8d3bc, referenced from dobj and the
 * renderer, is a .bss definition, not COMMON; the Mac build names the file xmodel.cpp (__sinit_/xmodel_cpp). */
#include "scripting/script_cpp_compat.h"
#define Q_UNIT_PIECES
#define XMODEL_ASSETS_C_PIECE 1
#include "animation/xmodel_assets.c"
#undef XMODEL_ASSETS_C_PIECE
#define XANIM_ASSET_LOAD_C_PIECE 3
#include "animation/xanim_asset_load.c"
#undef XANIM_ASSET_LOAD_C_PIECE
#include "animation/xmodel_quaternion.c"
#include "animation/xmodel_lifecycle.c"
#define XMODEL_ASSETS_C_PIECE 2
#include "animation/xmodel_assets.c"
#undef XMODEL_ASSETS_C_PIECE
#define XMODEL_ACCESSORS_C_PIECE 1
#include "animation/xmodel_accessors.c"
#undef XMODEL_ACCESSORS_C_PIECE
#define XMODEL_ASSETS_C_PIECE 3
#include "animation/xmodel_assets.c"
#undef XMODEL_ASSETS_C_PIECE
#include "math/xsurface_matrix.c"
#define XMODEL_ASSETS_C_PIECE 4
#include "animation/xmodel_assets.c"
#undef XMODEL_ASSETS_C_PIECE
#define XMODEL_ACCESSORS_C_PIECE 2
#include "animation/xmodel_accessors.c"
#undef XMODEL_ACCESSORS_C_PIECE
#define XMODEL_ASSETS_C_PIECE 5
#include "animation/xmodel_assets.c"
#undef XMODEL_ASSETS_C_PIECE
