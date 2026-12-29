/* Retail cgame cg_view translation unit: the module units in retail address order. */
/* Source: uo_cgame_mp_x86.dll 0x3007bcf8 (.rdata); refs=66 width=8; first=0x3000640a; owner=pm_weapon_startfiring.
 * Example: 3000640a   dc 1d f8 bc 07 30            FCOMP double ptr [0x3007bcf8] | 3000a32e   dd 05 f8 bc 07 30            FLD double ptr [0x3007bcf8] | 3000a5bb   dd 05 f8 bc 07 30            FLD double ptr [0x3007bcf8]
 */
#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"
/* Source: uo_cgame_mp_x86.dll 0x30134d08 (.data): set after the skybox fog
 * service is configured so later no-fog frames do not submit redundant clears. */
qboolean cg_skyboxFogConfigured = qfalse;
/* Source: uo_cgame_mp_x86.dll 0x300dc9b0 (.data).
 * Example: 3004109d   89 15 b0 c9 0d 30            MOV dword ptr [0x300dc9b0],cg.time
 */
static int32_t cg_vehicleViewSwayPrevTime;
/* Source: uo_cgame_mp_x86.dll 0x300dc9b4/b8/bc (.data); owner=CG_CalcVehicleViewPos.
 * The smoothed vehicle-view aim origin; three consecutive floats (consolidated from the
 * mechanical per-dword pm_slidemove symbols).
 * Example: 30041097 FSTP [0x300dc9b4] | 30041190 FSTP [0x300dc9b8] | 300411a4 MOV EAX,[0x300dc9b4]
 */
#define cg_vehicleViewSwayOrigin cg_vehicleViewSwayOrigin4
static vec3_t cg_vehicleViewSwayOrigin4;
/* Source: uo_cgame_mp_x86.dll 0x300dc9c0 (.data); previous view angles passed
 * on the stack to BG_CalculateWeaponPosition_Sway at 0x30041796.
 * Example: 30041796   68 c0 c9 0d 30               PUSH 0x300dc9c0
 */
#define cg_turretViewSwayPreviousViewAngles s_cg_turretViewSwayPreviousViewAngles
static vec3_t s_cg_turretViewSwayPreviousViewAngles;
/* Source: uo_cgame_mp_x86.dll 0x300dc9cc (.data); refs=1 width=imm; first=0x3004179b; owner=g_moverpush.
 * Example: 3004179b   bf cc c9 0d 30               MOV EDI,0x300dc9cc
 */
#define cg_turretViewSwayViewAngles s_cg_turretViewSwayViewAngles
static vec3_t s_cg_turretViewSwayViewAngles;
/* Source: uo_cgame_mp_x86.dll 0x300dc9d8 (.data); refs=4 width=4; first=0x300400f6; owner=bg_parseweaponinfospecificfieldtyp.
 * Example: 300400f6   39 35 d8 c9 0d 30            CMP dword ptr [0x300dc9d8],ESI | 30040120   89 35 d8 c9 0d 30            MOV dword ptr [0x300dc9d8],ESI | 30040200   a1 d8 c9 0d 30               MOV EAX,[0x300dc9d8]
 */
#define cg_fovLastVehiclePosition g_cg_fovLastVehiclePosition
static int32_t g_cg_fovLastVehiclePosition;
/* Source: uo_cgame_mp_x86.dll 0x300dc9dc/e0/e4 (.data); owner=CG_CalcVehicleViewPos.
 * BG_CalculateWeaponPosition_Sway positional output (EAX at 0x30040977); read back as float
 * scalars in the thompson-sway blend arm. Consolidated from the per-dword pm_slidemove symbols.
 * Example: 30040977 MOV EAX,0x300dc9dc | 30040b2a FMUL [0x300dc9dc] | 30040be7 FLD [0x300dc9e4]
 */
#define cg_vehicleViewSwayOffset cg_vehicleViewSwayOffsetData
static vec3_t cg_vehicleViewSwayOffsetData;
/* Source: uo_cgame_mp_x86.dll 0x300dc9e8/ec/f0 (.data); owner=CG_CalcVehicleViewPos.
 * Previous view angles passed on the stack to BG_CalculateWeaponPosition_Sway
 * (address at 0x3004096d).
 * Example: 3004096d   68 e8 c9 0d 30               PUSH 0x300dc9e8
 */
#define cg_vehicleViewSwayPreviousViewAngles cg_vehicleViewSwayPreviousViewAngles4
static vec3_t cg_vehicleViewSwayPreviousViewAngles4;
/* Source: uo_cgame_mp_x86.dll 0x300dc9f4 (.data); refs=5 width=4; first=0x300400ea; owner=bg_parseweaponinfospecificfieldtyp.
 * Example: 300400ea   89 15 f4 c9 0d 30            MOV dword ptr [0x300dc9f4],EDX | 30040113   89 15 f4 c9 0d 30            MOV dword ptr [0x300dc9f4],EDX | 30040234   89 15 f4 c9 0d 30            MOV dword ptr [0x300dc9f4],EDX
 */
#define cg_fovTransitionTime cg_fovTransitionTimeState
static int32_t cg_fovTransitionTimeState;
/* Source: uo_cgame_mp_x86.dll 0x300dc9f8/fc (.data); owner=CG_CalcVehicleViewPos.
 * BG_CalculateWeaponPosition_Sway out_angles vec2 output buffer (address at 0x30040972).
 * Example: 30040972   bf f8 c9 0d 30               MOV EDI,0x300dc9f8
 */
#define cg_vehicleViewSwayViewAngles g_cg_vehicleViewSwayViewAngles
static vec3_t g_cg_vehicleViewSwayViewAngles;
/* Source: uo_cgame_mp_x86.dll 0x300dca04 (.data); positional sway output passed
 * in EAX to BG_CalculateWeaponPosition_Sway at 0x300417a0.
 * Example: 300417a0   b8 04 ca 0d 30               MOV EAX,0x300dca04 | 300418ab   d8 0d 04 ca 0d 30            FMUL float ptr [0x300dca04] | 300418bd   d8 0d 04 ca 0d 30            FMUL float ptr [0x300dca04]
 */
#define cg_turretViewSwayOffset cg_turretViewSwayOffset2
static vec3_t cg_turretViewSwayOffset2;
/* Source: uo_cgame_mp_x86.dll 0x300dca08 (.data); refs=3 width=4; first=0x300418e1; owner=g_moverpush.
 * Example: 300418e1   d8 0d 08 ca 0d 30            FMUL float ptr [0x300dca08] | 300418f3   d8 0d 08 ca 0d 30            FMUL float ptr [0x300dca08] | 30041905   d8 0d 08 ca 0d 30            FMUL float ptr [0x300dca08]
 */
/* Source: uo_cgame_mp_x86.dll 0x300dca0c (.data); refs=1 width=4; first=0x30041913; owner=g_moverpush.
 * Example: 30041913   d9 05 0c ca 0d 30            FLD float ptr [0x300dca0c]
 */
/* Source: uo_cgame_mp_x86.dll 0x300dca10 (.data); refs=3 width=4; first=0x300400ae; owner=bg_parseweaponinfospecificfieldtyp.
 * Example: 300400ae   8b 04 bd 10 ca 0d 30         MOV EAX,dword ptr [EDI*0x4 + 0x300dca10] | 300400e3   89 14 bd 10 ca 0d 30         MOV dword ptr [EDI*0x4 + 0x300dca10],EDX | 30040119   89 14 bd 10 ca 0d 30         MOV dword ptr [EDI*0x4 + 0x300dca10],EDX
 */
#define cg_fovAdsUpdateTime s_cg_fovAdsUpdateTime
static int32_t s_cg_fovAdsUpdateTime[2];
/* Source: uo_cgame_mp_x86.dll 0x30085ea0 (.data); refs=3 width=imm; first=0x3003f7bb; owner=CG_OffsetThirdPersonView.
 * Example: 3003f7bb   68 a0 5e 08 30               PUSH 0x30085ea0 | 3003f846   68 a0 5e 08 30               PUSH 0x30085ea0 | 3003f8b8   68 a0 5e 08 30               PUSH 0x30085ea0
 */
vec3_t cg_thirdPersonTraceMins = { -4.0f, -4.0f, -4.0f };
/* Source: uo_cgame_mp_x86.dll 0x30085eac (.data); refs=1 width=imm; first=0x3003f7df; owner=CG_OffsetThirdPersonView.
 * Example: 3003f7df   bb ac 5e 08 30               MOV EBX,0x30085eac
 */
vec3_t cg_thirdPersonTraceMaxs = { 4.0f, 4.0f, 4.0f };
/* Source: uo_cgame_mp_x86.dll 0x30085eb8 (.data); refs=1 width=imm; first=0x3003fd06; owner=CG_OffsetFirstPersonView.
 * Example: 3003fd06   68 b8 5e 08 30               PUSH 0x30085eb8
 */
vec3_t cg_firstPersonTraceMins = { -8.0f, -8.0f, -8.0f };
/* Source: uo_cgame_mp_x86.dll 0x30085ec4 (.data); refs=1 width=imm; first=0x3003fcc0; owner=CG_OffsetFirstPersonView.
 * Example: 3003fcc0   bb c4 5e 08 30               MOV EBX,0x30085ec4
 */
vec3_t cg_firstPersonTraceMaxs = { 8.0f, 8.0f, 8.0f };
/* Source: uo_cgame_mp_x86.dll 0x30085ed0 (.data). */
float cg_weaponChangeAngleLimit = 90.0f;
/* Source: uo_cgame_mp_x86.dll 0x30085ed4 (.data); refs=1 width=imm; first=0x30041d52; owner=CG_CalcViewValues.
 * Example: 30041d52   68 d4 5e 08 30               PUSH 0x30085ed4
 */
vec3_t cg_viewCollisionMins = { -8.0f, -8.0f, -8.0f };
/* Source: uo_cgame_mp_x86.dll 0x30085ee0 (.data); refs=1 width=imm; first=0x30041d72; owner=CG_CalcViewValues.
 * Example: 30041d72   bb e0 5e 08 30               MOV EBX,0x30085ee0
 */
vec3_t cg_viewCollisionMaxs = { 8.0f, 8.0f, 8.0f };
#include "client/cgame/effects/cg_fxsettestposition.c"
#include "client/cgame/effects/cg_fxrestart.c"
#include "client/cgame/effects/cg_fxtest.c"
#include "client/cgame/render/cg_calcvrect.c"
#include "client/cgame/render/cg_offsetthirdpersonview.c"
#include "client/cgame/render/cg_settlevieworiginz.c"
#include "client/cgame/render/cg_updateviewkick.c"
#include "client/cgame/render/cg_offsetfirstpersonview.c"
#include "client/cgame/render/cg_calcfov.c"
#include "client/cgame/render/cg_calcviewprojection.c"
#include "client/cgame/render/cg_buildlockedviewrefdef.c"
#include "client/cgame/vehicles/cg_calcvehicleviewvalues.c"
#include "client/cgame/vehicles/cg_getvehicleviewposorigintag.c"
#include "client/cgame/vehicles/cg_calcvehicleviewpos.c"
#pragma optimize("p", on)
#include "client/cgame/vehicles/cg_calcturretviewvalues.c"
#pragma optimize("", on)
#include "client/cgame/render/cg_calcviewvalues.c"
#include "client/cgame/render/cg_drawskyboxportal.c"
#include "client/cgame/effects/cg_updateperiodiceffect.c"
#include "client/cgame/render/cg_drawactiveframe.c"
#include "client/cgame/functions/cg_floatsign.c"
