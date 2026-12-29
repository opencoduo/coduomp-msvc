/* Retail engine sv_world translation unit (0x066f50..0x068580), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * VM_Init (0x00468580) is compiled in the vm unit (Quake 3 vm.c; Mac emits it last in the VM run). */
#define Q_UNIT_PIECES
#define COLLISION_SERVER_ENTITY_C_PIECE 3
#include "collision/collision_server_entity.c"
#undef COLLISION_SERVER_ENTITY_C_PIECE
#define COLLISION_SERVER_TRACE_CALLBACKS_C_PIECE 1
#include "collision/collision_server_trace_callbacks.c"
#undef COLLISION_SERVER_TRACE_CALLBACKS_C_PIECE
#include "collision/collision_server_trace.c"
#define COLLISION_SERVER_TRACE_CALLBACKS_C_PIECE 2
#include "collision/collision_server_trace_callbacks.c"
#undef COLLISION_SERVER_TRACE_CALLBACKS_C_PIECE
#include "client/engine/server/sv_world.c"
