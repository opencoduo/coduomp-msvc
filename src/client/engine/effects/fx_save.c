// Filename:-	fx_save.c
//
// NOT_FROM_ORIGINAL_SOURCE: intentionally empty placeholder unit.  FX_Save and
// FX_Load (0x004afb60..0x004affd7) are built in fx_util.cpp, where retail lays
// them out between FX_ActiveFx and FX_Add.  This object only keeps the link's
// module sequence: dropping it re-rolls the whole-program global numbering and
// costs R_AddAABBTreeSurfaces_r (replay g1 vs cycle 1).  As an
// empty C object it numbers 2 globals (_TEXT, $$SYMBOLS); the former empty /TP
// form numbered 92 (the forced-include C++ <math.h> inline block), and only
// ParseStage's constant-candidate walk separates the two (the
// C form gives ParseStage's tr_shader literal run the retail buckets).
