/*
 * Game-only data of the retail bg_pmove translation unit, included first
 * by src/server/game/units/bg_pmove.c, in retail .rdata order (0x2006f5a4..;
 * pm_friction 0x2006f5d4). Each is declared extern first (here or in
 * bg/bg_pmove.h), so the /TP unit keeps their external linkage.
 */
#include <stdint.h>
#include "recovered_game.h"
#include "bg/bg_pmove.h"

/* Retail game keeps the CoD bg_pmove.c movement constants as one block at the
 * top of the unit (.rdata 0x2006f5a4..0x2006f5f3, definition order; Linux
 * .rodata keeps pm_flyaccelerate at 0x0009b4d0 and the fatigue values at
 * 0x0009b4e8..). Literal reads of 9, 5 and 0.4 resolve to these objects, as
 * retail. The pieces skip their own definitions under this macro. */
#define BG_PMOVE_UNIT_CONSTANTS
extern const float pm_waterSwimScale;
extern const float pm_waterWadeScale;
extern const float pm_prone_accelerate;
extern const float pm_ducked_accelerate;
extern const float pm_accelerate;
extern const float pm_airaccelerate;
extern const float pm_wateraccelerate;
extern const float pm_flyaccelerate;
extern const float pm_waterfriction;
extern const float pm_shellshockScale;
extern const float pm_sprintFatigue;
extern const float pm_fatigueRegen;
extern const int32_t pm_fatigueRegenDelay;

const float pm_stopspeed = 100.0f;
const float pm_waterSwimScale = 0.5f;
const float pm_ladderPushOff = 128.0f;
const int32_t pm_ladderJumpTime = 300;
const float pm_ladderScale = 0.5f;
const float pm_waterWadeScale = 0.7f;
const float pm_prone_accelerate = 19.0f;
const float pm_ducked_accelerate = 12.0f;
const float pm_accelerate = 9.0f;
const float pm_airaccelerate = 1.0f;
const float pm_wateraccelerate = 4.0f;
const float pm_flyaccelerate = 8.0f;
const float pm_friction = 5.5f;
const float pm_waterfriction = 1.0f;
const float pm_ladderfriction = 16.0f;
const float pm_spectatorfriction = 5.0f;
const float pm_shellshockScale = 0.4f;
const float pm_sprintFatigue = 0.33333334f;
const float pm_fatigueRegen = 0.14285715f;
const int32_t pm_fatigueRegenDelay = 1000;
