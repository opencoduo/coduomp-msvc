/* Retail engine dobj translation unit (0x093820..0x095a30), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * compiled as C++ (/TP, units.mk) like the neighbouring XAnim/XModel units; the Mac build
 * mangles the file's statics (DObjCreateDuplicateParts__FP6DObj_s, DObjGetBoneIndexInternal__FP6DObj_sUs). */
#include "scripting/script_cpp_compat.h"
#define Q_UNIT_PIECES
#define DOBJ_CORE_C_PIECE 1
#include "animation/dobj_core.c"
#undef DOBJ_CORE_C_PIECE
#define DOBJ_MATRIX_CORE_C_PIECE 1
#include "math/dobj_matrix_core.c"
#undef DOBJ_MATRIX_CORE_C_PIECE
#define ANIMATION_DIAGNOSTICS_C_PIECE 1
#include "animation/animation_diagnostics.c"
#undef ANIMATION_DIAGNOSTICS_C_PIECE
#define DOBJ_ACCESSORS_C_PIECE 1
#include "animation/dobj_accessors.c"
#undef DOBJ_ACCESSORS_C_PIECE
#define DOBJ_MATRIX_CORE_C_PIECE 2
#include "math/dobj_matrix_core.c"
#undef DOBJ_MATRIX_CORE_C_PIECE
#define DOBJ_ACCESSORS_C_PIECE 2
#include "animation/dobj_accessors.c"
#undef DOBJ_ACCESSORS_C_PIECE
#define DOBJ_CORE_C_PIECE 2
#include "animation/dobj_core.c"
#undef DOBJ_CORE_C_PIECE
#define DOBJ_ACCESSORS_C_PIECE 3
#include "animation/dobj_accessors.c"
#undef DOBJ_ACCESSORS_C_PIECE
#define DOBJ_CORE_C_PIECE 3
#include "animation/dobj_core.c"
#undef DOBJ_CORE_C_PIECE
#define DOBJ_MODEL_QUERIES_C_PIECE 1
#include "animation/dobj_model_queries.c"
#undef DOBJ_MODEL_QUERIES_C_PIECE
#define DOBJ_CORE_C_PIECE 4
#include "animation/dobj_core.c"
#undef DOBJ_CORE_C_PIECE
#define DOBJ_ACCESSORS_C_PIECE 4
#include "animation/dobj_accessors.c"
#undef DOBJ_ACCESSORS_C_PIECE
#define DOBJ_MODEL_QUERIES_C_PIECE 2
#include "animation/dobj_model_queries.c"
#undef DOBJ_MODEL_QUERIES_C_PIECE
#define DOBJ_ACCESSORS_C_PIECE 5
#include "animation/dobj_accessors.c"
#undef DOBJ_ACCESSORS_C_PIECE
#include "animation/dobj_surfaces.c"
#define DOBJ_ACCESSORS_C_PIECE 6
#include "animation/dobj_accessors.c"
#undef DOBJ_ACCESSORS_C_PIECE
#define DOBJ_MODEL_QUERIES_C_PIECE 3
#include "animation/dobj_model_queries.c"
#undef DOBJ_MODEL_QUERIES_C_PIECE
#define DOBJ_ACCESSORS_C_PIECE 7
#include "animation/dobj_accessors.c"
#undef DOBJ_ACCESSORS_C_PIECE
#define DOBJ_MATRIX_CORE_C_PIECE 3
#include "math/dobj_matrix_core.c"
#undef DOBJ_MATRIX_CORE_C_PIECE
#define DOBJ_CORE_C_PIECE 5
#include "animation/dobj_core.c"
#undef DOBJ_CORE_C_PIECE
#define DOBJ_ACCESSORS_C_PIECE 8
#include "animation/dobj_accessors.c"
#undef DOBJ_ACCESSORS_C_PIECE
