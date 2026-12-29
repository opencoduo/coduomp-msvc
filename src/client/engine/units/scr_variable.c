/* Retail engine scr_variable translation unit (0x082f30..0x088350), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * compiled as C++ (/TP, units.mk) like retail; the compatibility header comes first.
 * script_value.c and script_usage.c pieces sit at their retail positions in this unit
 * (retail interleaves them: Scr_GetNumScriptVars 0x00483440, GetSizeValue 0x00484b90, Scr_GetEntryUsage
 * 0x00486890 inside the serialization run); they are no longer separate C++ objects. */
#include "scripting/script_cpp_compat.h"
#define Q_UNIT_PIECES
/* The variable type-name table opens the unit: see script_value.c piece 9. */
#define SCRIPT_VALUE_C_PIECE 9
#include "scripting/script_value.c"
#undef SCRIPT_VALUE_C_PIECE
#include "scripting/script_value_refs.c"
#define SCRIPT_USAGE_C_PIECE 1
#include "scripting/script_usage.c"
#undef SCRIPT_USAGE_C_PIECE
#define SCRIPT_VARIABLE_C_PIECE 1
#include "scripting/script_variable.c"
#undef SCRIPT_VARIABLE_C_PIECE
#define SCRIPT_USAGE_C_PIECE 2
#include "scripting/script_usage.c"
#undef SCRIPT_USAGE_C_PIECE
#define SCRIPT_VARIABLE_C_PIECE 2
#include "scripting/script_variable.c"
#undef SCRIPT_VARIABLE_C_PIECE
#define SCRIPT_VALUE_C_PIECE 2
#include "scripting/script_value.c"
#undef SCRIPT_VALUE_C_PIECE
#define SCRIPT_VARIABLE_C_PIECE 3
#include "scripting/script_variable.c"
#undef SCRIPT_VARIABLE_C_PIECE
#define SCRIPT_VALUE_C_PIECE 3
#include "scripting/script_value.c"
#undef SCRIPT_VALUE_C_PIECE
#define SCRIPT_VARIABLE_C_PIECE 4
#include "scripting/script_variable.c"
#undef SCRIPT_VARIABLE_C_PIECE
#define SCRIPT_VALUE_C_PIECE 4
#include "scripting/script_value.c"
#undef SCRIPT_VALUE_C_PIECE
#include "scripting/script_array.c"
#define SCRIPT_VARIABLE_C_PIECE 5
#include "scripting/script_variable.c"
#undef SCRIPT_VARIABLE_C_PIECE
#define SCRIPT_SERIALIZATION_C_PIECE 1
#include "scripting/script_serialization.c"
#undef SCRIPT_SERIALIZATION_C_PIECE
#define SCRIPT_USAGE_C_PIECE 3
#include "scripting/script_usage.c"
#undef SCRIPT_USAGE_C_PIECE
#define SCRIPT_SERIALIZATION_C_PIECE 2
#include "scripting/script_serialization.c"
#undef SCRIPT_SERIALIZATION_C_PIECE
#define SCRIPT_USAGE_C_PIECE 4
#include "scripting/script_usage.c"
#undef SCRIPT_USAGE_C_PIECE
#define SCRIPT_SERIALIZATION_C_PIECE 3
#include "scripting/script_serialization.c"
#undef SCRIPT_SERIALIZATION_C_PIECE
#include "scripting/script_import_fields.c"
#define SCRIPT_VARIABLE_CLIENT_C_PIECE 1
#include "client/engine/scripting/script_variable_client.c"
#undef SCRIPT_VARIABLE_CLIENT_C_PIECE
#define SCRIPT_RUNTIME_STATE_C_PIECE 1
#include "scripting/script_runtime_state.c"
#undef SCRIPT_RUNTIME_STATE_C_PIECE
