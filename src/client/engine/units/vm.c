/* Retail engine vm translation unit (0x068580..0x0688f0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects.
 * vm.c starts at VM_Init (0x00468580), as Quake 3 vm.c and the Mac VM run (VM_Init emitted last)
 * show; the move leaves every function body byte-identical (replay a3). */
#define Q_UNIT_PIECES
#include "qcommon/vm_runtime.c"
