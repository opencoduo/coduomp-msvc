// Source: uo_cgame_mp_x86.dll 0x30034ac0..0x30034d32
//
// CG_DamageFeedback(yaw, pitch, damage) — trigger the local player's damage
// feedback when a hit is registered: paint the red directional damage blend, kick
// the screen flash, and register a new damage-direction HUD arrow pointing back at
// the attacker. Called by CG_TransitionPlayerState (0x30034fe0) with the
// playerState_t damage fields: CG_DamageFeedback(ps->damageYaw, ps->damagePitch,
// ps->damageCount). The three arguments are 0..255-quantised BAMS angles (yaw,
// pitch) and the damage magnitude.
//
// This function is the canonical Quake3/CoD CG_DamageFeedback: it writes
// the cg.damageX / cg.damageValue blend pair, the cg.damageTime+500 flash timer, and
// the cg.damageDir[] indicator ring. The same-module PPC symbol is CG_DamageFeedback,
// and the sole caller (CG_TransitionPlayerState) proves the 3-arg (yaw,pitch,damage)
// shape (see FUN_30034fe0). Header decl already present.
//
// .rdata float constants (dumped via objdump -s -j .rdata):
//   0x3007bce8 = 0.5            (RAND jitter recentre)
//   0x3007bd10 = 32768.0        (rand() / 32768 -> [0,1))
//   0x3007bd54 = 360.0          (BAMS-in-255 -> degrees, numerator)
//   0x3007bd5c = 0.0054931640625 = 360/65536  (16-bit BAMS -> degrees)
//   0x3007bd60 = 182.0444...   = 65536/360    (degrees -> 16-bit BAMS)
//   0x3007bd64 = 255.0         (BAMS-in-255 -> degrees, denominator)
//   0x3007bd70 = 0.01745329238 = M_PI/180     (degrees -> radians)
//   0x3007bde0 = 5.0           (kick clamp minimum)
//   0x3007be04 = 20.0          (rand jitter span: (r-0.5)*20 -> +/-10 deg)
//   0x3007be10 = 0.2           (kick = damage * 0.2)
//   0x3007be8c = 90.0          (kick clamp maximum)
//
// Callees: 0x3005b879 = rand() (CRT, jitters the indicator arrow yaw);
//          0x3006be3c = _ftol2 (CRT, TRUNCATES float->int for the AngleMod wrap).
//
// The x87 FSINCOS pairs and the two DotProducts against cg.refdef.viewaxis[0] /
// cg.refdef.viewaxis[1] build the classic AngleVectors "forward" unit vector from the
// (pitch, yaw) damage direction and project it onto the view basis to get the
// screen-space {X, value} damage blend. The all-directions sentinel (yaw==255 &&
// pitch==255) skips the projection and paints a plain full-screen flash.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stdlib.h>

#define CG_DAMAGE_DEG2RAD 0.017453292f
#define CG_DAMAGE_ANGLE2SHORT(x) ((int)((x) * 182.04445f) & 65535)
#define CG_DAMAGE_SHORT2ANGLE(x) ((float)(x) * 0.0054931641f)
#define CG_DAMAGE_DOT(a, b) ((a)[0] * (b)[0] + (a)[1] * (b)[1] + (a)[2] * (b)[2])

enum {
    CG_DAMAGE_DIRECTION_ALL = 255,
    CG_DAMAGE_FLASH_DURATION_MS = 500
};

void CG_DamageFeedback(int32_t yawByte, int32_t pitchByte, int32_t damage)
{
    float kick;
    float pitch;
    float yaw;
    float jitteredYaw;
    vec3_t angles;
    vec3_t dir;
    int i;
    int best;

    cg.damageFeedbackTime = cg.time;

    kick = (float)damage * 0.2f;
    if (kick < 5.0f) {
        kick = 5.0f;
    } else if (kick > 90.0f) {
        kick = 90.0f;
    }

    if (yawByte == CG_DAMAGE_DIRECTION_ALL && pitchByte == CG_DAMAGE_DIRECTION_ALL) {
        cg.v_dmg_roll = 0.0f;
        cg.v_dmg_pitch = -kick;
    } else {
        pitch = (float)pitchByte / 255.0f * 360.0f;
        yaw = (float)yawByte / 255.0f * 360.0f;
        angles[0] = pitch;
        angles[1] = yaw;
        angles[2] = 0.0f;
        AngleVectors(angles, dir, NULL, NULL);
        cg.v_dmg_roll = -(CG_DAMAGE_DOT(dir, cg.refdef.viewaxis[1]) * kick);
        cg.v_dmg_pitch = CG_DAMAGE_DOT(dir, cg.refdef.viewaxis[0]) * kick;

        best = 0;
        for (i = 1; i < CG_DAMAGE_DIRECTION_SLOT_COUNT; i++) {
            if (cg.damageDirIndicators[i].serverTime < cg.damageDirIndicators[best].serverTime) {
                best = i;
            }
        }
        cg.damageDirIndicators[best].serverTime = cg.snap->serverTime;
        cg.damageDirIndicators[best].duration = cg_hudDamageIconTime.integer;
        jitteredYaw = ((float)rand() / 32768.0f - 0.5f) * 20.0f + yaw;
        cg.damageDirIndicators[best].yaw = AngleNormalize360(jitteredYaw);
    }

    cg.v_dmg_time = cg.time + CG_DAMAGE_FLASH_DURATION_MS;
    cg.damageDirLatestServerTime = cg.snap->serverTime;
}
