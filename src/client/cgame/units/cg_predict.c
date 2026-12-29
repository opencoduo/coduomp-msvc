/* Retail cgame cg_predict translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
/* Source: uo_cgame_mp_x86.dll 0x300dbc88 (.data); 256-entry trigger-entity list
 * built by CG_BuildSolidList and consumed by CG_TouchTriggerPrediction.
 * Example: 3003508a   89 04 9d 88 bc 0d 30         MOV dword ptr [EBX*0x4 + 0x300dbc88],EAX | 30035750   8b 3c b5 88 bc 0d 30         MOV EDI,dword ptr [ESI*0x4 + 0x300dbc88]
 */
static centity_t *cg_triggerEntities[256];
/* Source: uo_cgame_mp_x86.dll 0x300dc088 (.data); refs=4 width=4; first=0x3003504e; owner=concussive_fx.
 * Valid-pointer count for cg_triggerEntities[].
 * Example: 3003504e   89 1d 88 c0 0d 30            MOV dword ptr [0x300dc088],EBX | 300350b7   89 1d 88 c0 0d 30            MOV dword ptr [0x300dc088],EBX | 3003573d   a1 88 c0 0d 30               MOV EAX,[0x300dc088]
 */
static int32_t cg_numTriggerEntities;
/* Source: uo_cgame_mp_x86.dll 0x300dc08c (.data); refs=6 width=4; first=0x30035048.
 * Valid-pointer count for cg_solidEntities[].
 * Example: 30035048   89 2d 8c c0 0d 30   MOV [0x300dc08c],EBP | 300350d3 a1 8c c0 0d 30 MOV EAX,[0x300dc08c] */
static int32_t cg_numSolidEntities;
/* Source: uo_cgame_mp_x86.dll 0x300dc090 (.data); refs=3 width=4; first=0x30035098.
 * Per-frame 256-entry solid-entity collision list.
 * Example: 30035098 89 04 ad 90 c0 0d 30 MOV [EBP*4 + 0x300dc090],EAX | 30035443 8b 34 bd 90 c0 0d 30 MOV ESI,[EDI*4 + 0x300dc090] */
static centity_t *cg_solidEntities[256];
/* Source: uo_cgame_mp_x86.dll 0x300dc490 (.data); refs=11 width=4; first=0x30035865; owner=pmovesingle.
 * Example: 30035865   c7 05 90 c4 0d 30 c4 31 48 30 MOV dword ptr [0x300dc490],0x304831c4 | 30035898   8b 15 90 c4 0d 30            MOV EDX,dword ptr [0x300dc490] | 3003595f   a1 90 c4 0d 30               MOV EAX,[0x300dc490]
 */
static pmove_t cg_pmove;
#include "client/cgame/prediction/cg_buildsolidlist.c"
#include "client/cgame/prediction/cg_clipmovetoentities.c"
#include "client/cgame/prediction/cg_trace.c"
#include "client/cgame/prediction/cg_tracecapsule.c"
#include "client/cgame/prediction/cg_pointcontents.c"
#include "client/cgame/prediction/cg_interpolateplayerstate.c"
#include "client/cgame/prediction/cg_touchitem.c"
#include "client/cgame/prediction/cg_touchtriggerprediction.c"
#include "client/cgame/prediction/cg_predictplayerstate_internal.c"
#include "client/cgame/prediction/cg_predictplayerstate.c"
