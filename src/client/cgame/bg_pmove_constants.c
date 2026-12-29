/* Named constants that retail cgame keeps in .rdata with the bg_pmove block
 * (0x300715e8..0x3007163b), the same CoD bg_pmove.c block as game
 * (src/server/game/bg_pmove_constants.c). Most readers use pooled
 * literals or fold the value; literal reads of an equal value resolve to these
 * objects. Included first by the /TP bg_pmove unit, so each object is
 * declared extern before its definition to keep external linkage (pm_stopspeed
 * and pm_friction through bg_pmove.h). The pieces skip their own definitions
 * under BG_PMOVE_UNIT_CONSTANTS. */
#include <stdint.h>
#include "bg/bg_pmove.h"

#define BG_PMOVE_UNIT_CONSTANTS
extern const int bg_numItems;
extern const float pm_waterSwimScale;
extern const float pm_waterWadeScale;
extern const float pm_prone_accelerate;
extern const float pm_ducked_accelerate;
extern const float pm_accelerate;
extern const float pm_airaccelerate;
extern const float pm_wateraccelerate;
extern const float pm_flyaccelerate;
extern const float pm_waterfriction;
extern const float pm_spectatorfriction;
extern const float pm_shellshockScale;
extern const float pm_sprintFatigue;
extern const float pm_fatigueRegen;
extern const int32_t pm_fatigueRegenDelay;

/* .rdata 0x300715e8 (134): bg_itemlist's 135 slots less the sentinel. */
const int bg_numItems = 134;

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
