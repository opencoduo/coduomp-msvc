/* Retail engine scr_vm translation unit (0x088350..0x090f30), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * compiled as C++ (/TP, units.mk) like retail; the compatibility header comes first.
 * ScriptRuntime_RaiseError 0x00488490, the script_value.c pieces and VM_Execute 0x00488e70
 * sit at their retail positions inside this unit; /EHs (units.mk) for VM_Execute's try/catch. */
#include "scripting/script_cpp_compat.h"
#define Q_UNIT_PIECES
#include "qcommon/q_cpu.c"
#define SCRIPT_RUNTIME_STATE_C_PIECE 2
#include "scripting/script_runtime_state.c"
#undef SCRIPT_RUNTIME_STATE_C_PIECE
#include "scripting/script_error_exception.cpp"
#define SCRIPT_VARIABLE_CLIENT_C_PIECE 2
#include "client/engine/scripting/script_variable_client.c"
#undef SCRIPT_VARIABLE_CLIENT_C_PIECE
#define SCRIPT_VALUE_C_PIECE 5
#include "scripting/script_value.c"
#undef SCRIPT_VALUE_C_PIECE
#include "scripting/script_vm.cpp"
#define SCRIPT_NOTIFY_C_PIECE 1
#include "scripting/script_notify.c"
#undef SCRIPT_NOTIFY_C_PIECE
#define SCRIPT_THREAD_C_PIECE 1
#include "scripting/script_thread.c"
#undef SCRIPT_THREAD_C_PIECE
#define SCRIPT_NOTIFY_C_PIECE 2
#include "scripting/script_notify.c"
#undef SCRIPT_NOTIFY_C_PIECE
#define SCRIPT_VALUE_C_PIECE 6
#include "scripting/script_value.c"
#undef SCRIPT_VALUE_C_PIECE
#define SCRIPT_THREAD_C_PIECE 2
#include "scripting/script_thread.c"
#undef SCRIPT_THREAD_C_PIECE
#define SCRIPT_NOTIFY_C_PIECE 3
#include "scripting/script_notify.c"
#undef SCRIPT_NOTIFY_C_PIECE
#define SCRIPT_VALUE_C_PIECE 7
#include "scripting/script_value.c"
#undef SCRIPT_VALUE_C_PIECE
#define SCRIPT_RUNTIME_STATE_C_PIECE 3
#include "scripting/script_runtime_state.c"
#undef SCRIPT_RUNTIME_STATE_C_PIECE
#define SCRIPT_VALUE_C_PIECE 8
#include "scripting/script_value.c"
#undef SCRIPT_VALUE_C_PIECE
