/* Retail engine scr_animtree translation unit (0x078460..0x079ac0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * compiled as C++ (/TP, units.mk) like retail: Scr_GetAnimsIndex 0x00479010 and Scr_GetAnims
 * sit between ConnectScriptToAnim and Scr_CreateAnimationTree, the unit's uninitialized globals referenced
 * from other units (0x009d5fbc, 0x009d61c8) are .bss definitions, not COMMON, and the same-version Mac
 * build names the file scr_animtree.cpp (__sinit_/scr_animtree_cpp) with mangled statics. */
#include "scripting/script_cpp_compat.h"
#define Q_UNIT_PIECES
#define SCRIPT_ANIM_RUNTIME_C_PIECE 1
#include "scripting/script_anim_runtime.c"
#undef SCRIPT_ANIM_RUNTIME_C_PIECE
#define SCRIPT_VALUE_C_PIECE 1
#include "scripting/script_value.c"
#undef SCRIPT_VALUE_C_PIECE
#define SCRIPT_ANIM_RUNTIME_C_PIECE 2
#include "scripting/script_anim_runtime.c"
#undef SCRIPT_ANIM_RUNTIME_C_PIECE
