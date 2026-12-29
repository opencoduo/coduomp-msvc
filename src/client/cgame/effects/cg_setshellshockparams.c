// Source: uo_cgame_mp_x86.dll 0x3003ba10..0x3003c0e7
// CG_SetShellShockParmsFromCvars — resolve the cg_shock_* vmCvars into one runtime block.
//
// Retail reads each cvar object directly (not through cg_shockParamTargets),
// in cvar-table order. The windef-style max/min macros evaluate their
// arguments twice, so each millisecond field rounds twice and each unit clamp
// reloads its cvar; Script_RoundToNearestInt (0xe810) is inlined.

#include "../client_recovered.h"
#include "../globals.h"
#include "../recovered_initializers/cg_cvar_object_decls.inc"

#include <string.h>

#define SHOCK_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define SHOCK_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define SHOCK_MSEC(cvar) Script_RoundToNearestInt((cvar).value * 1000.0f)
#define SHOCK_UNIT(cvar) SHOCK_MIN(1.0f, SHOCK_MAX(0.0f, (cvar).value))

#define SHOCK_BLUR_DIVISOR 3000
#define SHOCK_MIN_KICK_PERIOD 0.001f

void CG_SetShellShockParmsFromCvars(shellshock_t *out)
{
    out->screenBlendFadeTime = SHOCK_MAX(1, SHOCK_MSEC(cg_shock_screenBlendFadeTime));
    out->screenBlendTime = SHOCK_MAX(1, SHOCK_MSEC(cg_shock_screenBlendTime));
    out->blurDivisor = SHOCK_BLUR_DIVISOR;
    out->blurRate = 0.001f / SHOCK_MAX(SHOCK_MIN_KICK_PERIOD, cg_shock_viewKickPeriod.value);
    out->blurScale = cg_shock_viewKickRadius.value;
    out->soundEnabled = cg_shock_sound.integer != 0;
    out->soundFadeInTime = SHOCK_MAX(1, SHOCK_MSEC(cg_shock_soundFadeInTime));
    out->soundFadeOutTime = SHOCK_MAX(1, SHOCK_MSEC(cg_shock_soundFadeOutTime));
    out->soundLoopFadeTime = SHOCK_MAX(1, SHOCK_MSEC(cg_shock_soundLoopFadeTime));
    out->soundLoopEndDelay = SHOCK_MSEC(cg_shock_soundLoopEndDelay);
    strncpy(out->soundRoomType, cg_shock_soundRoomType.string, sizeof(out->soundRoomType) - 1);
    out->soundRoomType[sizeof(out->soundRoomType) - 1] = 0;
    out->soundWetLevel = SHOCK_UNIT(cg_shock_soundWetLevel);
    out->soundModEndDelay = SHOCK_MSEC(cg_shock_soundModEndDelay);
    out->soundVolume[0] = SHOCK_UNIT(cg_shock_volume_auto);
    out->soundVolume[1] = SHOCK_UNIT(cg_shock_volume_menu);
    out->soundVolume[4] = SHOCK_UNIT(cg_shock_volume_weapon);
    out->soundVolume[5] = SHOCK_UNIT(cg_shock_volume_voice);
    out->soundVolume[3] = SHOCK_UNIT(cg_shock_volume_item);
    out->soundVolume[2] = SHOCK_UNIT(cg_shock_volume_body);
    out->soundVolume[6] = SHOCK_UNIT(cg_shock_volume_local);
    out->soundVolume[7] = SHOCK_UNIT(cg_shock_volume_music);
    out->soundVolume[8] = SHOCK_UNIT(cg_shock_volume_announcer);
    out->soundVolume[9] = SHOCK_UNIT(cg_shock_volume_shellshock);
    out->mouseEnabled = cg_shock_mouse.integer != 0;
    out->mouseFadeTime = SHOCK_MAX(1, SHOCK_MSEC(cg_shock_mouse_fadeTime));
    out->mouseMaxPitchSpeed = cg_shock_mouse_maxpitchspeed.value;
    out->mouseMaxYawSpeed = cg_shock_mouse_maxyawspeed.value;
    out->mouseSensitivityScale = cg_shock_mouse_sensitivityscale.value;
}
