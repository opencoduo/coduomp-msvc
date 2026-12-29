// Machine-code-proven empty callbacks from uo_cgame_mp_x86.dll. Each listed
// function is exactly one bare RET; arguments, where known from the installing
// callback table, are intentionally ignored. Names and parameters follow the Mac
// vmMain calls (CG_KeyEvent(arg0, arg1), CG_MouseEvent(arg0, arg1),
// CG_EventHandling(arg0)) and the Quake 3 prototypes.

#include "client/cgame/client_recovered.h"

// Source RVA: 0x30032750
void CG_MouseEvent(int x, int y) {}
// Source RVA: 0x30032760
void CG_EventHandling(int type) {}
// Source RVA: 0x30032770
void CG_KeyEvent(int key, int down) {}
