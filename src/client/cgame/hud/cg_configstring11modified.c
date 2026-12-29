// Source: uo_cgame_mp_x86.dll 0x3001d380..0x3001d39b
//
// CG_NorthDirectionChanged — the cgame "config string 11 changed" handler.
// Config string 11 (0x30440a2c == &cgs.gameState.stringOffsets[11], i.e.
// stringOffsets[11]) is read as the byte offset of that config string into the
// packed character heap cgs.gameState.stringData (0x30442a00); the resulting C
// string is atof'd and the float stored into cg.hudSpinBaseTime (0x3048b5c8),
// the base time consumed by CG_UpdateCompassOrientation (0x3001d3a0) via FSUB.
// It was a
// pure size match (win size 0x1b == matched size 0x1b) and the 27-byte body does
// no weapon-name-table lookup: it loads one config-string offset, forms the
// config string pointer, calls atof, and FSTPs the float result. Named by proven
// role from its call graph — the sole caller CG_ConfigStringModified (0x30038e70)
// invokes it only when the changed config-string index (ESI) equals 11.
//
// Instruction evidence (every behavior-affecting statement):
//
//   3001d380  MOV EAX,[0x30440a2c]              ; EAX = cgs.gameState.stringOffsets[11]
//   3001d385  LEA EAX,[EAX + 0x30442a00]        ; EAX = &cgs.gameState.stringData[off]
//   3001d38b  PUSH EAX                          ; atof arg = config string 11
//   3001d38c  CALL 0x3005b969                   ; ST(0) = atof(configString)
//   3001d391  FSTP float ptr [0x3048b5c8]       ; cg.hudSpinBaseTime = (float)ST(0)
//   3001d397  ADD ESP,4                         ; caller-clean the 1 dword arg
//   3001d39a  RET
//
// The FSTP of
// a DWORD narrows the double return to a 32-bit float — cg.hudSpinBaseTime is a
// float, matching the FSUB float ptr consumer at 0x3001d3aa.

#include "client/cgame/globals.h"
#include <stdlib.h>
#include "client/cgame/client_recovered.h"

void CG_NorthDirectionChanged(void)
{
    /* CG_ConfigString(11) is inlined; its constant index folds the bounds
     * check away. atof returns ST(0); FSTP DWORD narrows to the float. */
    const char *str;

    str = CG_ConfigString(11);
    cg.hudSpinBaseTime = atof(str);
}
