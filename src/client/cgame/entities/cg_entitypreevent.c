// Source: uo_cgame_mp_x86.dll 0x30023690..0x3002388f
//
// CG_EntityPreEvent -- the DObj / corpse-model analogue of CG_EntityEvent. It runs
// the client-side side effects for one event queued on the model sub-entity
// embedded in a centity (cent->corpseModelInfo, cent+0xf4). Called from
// CG_CheckPreEvents (0x300239e0). Named by its own debug strings
// "CG_EntityPreEvent:ZERO EVENT\n" (0x30077358) and
// "ent:%3i  preevent:%3i CG_EntityPreEvent:%s\n" (0x3007732c).
//
// Retail ABI: cent in EAX, (event, eventParm) as caller-cleaned stack args. The
// debug trace indexes the event-name table through the pointer at 0x30082774. The
// switch dispatches ids 0xA3..0xC9 through a byte index table (0x300238b8); case
// bodies are laid out in source order (bullet hit first, earthquake last).

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stdint.h>

/* The four weapon-effect modes the quad-barrel handlers pass as CG_FireWeapon's
 * last argument. Role-named (exact meaning unproven). */
enum {
    MODEL_WEAPON_EFFECT_MODE_0 = 0,
    MODEL_WEAPON_EFFECT_MODE_1 = 1,
    MODEL_WEAPON_EFFECT_MODE_2 = 2,
    MODEL_WEAPON_EFFECT_MODE_3 = 3
};

/* Flag bit CG_FireWeapon extracts from its flags word; EV_FIRE_WEAPON_MG42 sets it. */
#define MODEL_WEAPON_EFFECT_FLAG_ALT ((uint32_t)0x00000080)

/* EV_FIRE_WEAPON_MG42 camera shake (immediates 0x3d4ccccd / 0x64 / 0x42c80000). */
#define MODEL_SHAKE_AMPLITUDE 0.05f
enum { MODEL_SHAKE_DURATION = 100 };
#define MODEL_SHAKE_RADIUS    100.0f

void CG_EntityPreEvent(centity_t *cent, int32_t event, int32_t eventParm)
{
    entityState_t *es;
    vec3_t dir;
    vec3_t dir2;

    if (!event) {
        if (cg_debugEvents.integer) {
            CG_Printf("CG_EntityPreEvent:ZERO EVENT\n");
        }
        return;
    }

    es = &cent->corpseModelInfo;

    if (cg_debugEvents.integer) {
        CG_Printf("ent:%3i  preevent:%3i CG_EntityPreEvent:%s\n", es->numberBits, event,
                         cg_eventNamesPtr[event]);
    }

    switch (event) {
    case EV_BULLET_HIT:
        ByteToDir(es->eventParmBits, dir);
        ByteToDir(es->scaleBits, dir2);
        CG_BulletHitEvent(es->vehicleEntityNumBits, cent->lerpOrigin, dir, dir2, es->weaponIndex,
                          es->surfTypeBits, es->torsoAnimWord, es->legsAnimWord ? (es->legsAnimWord & 7) : 0);
        break;

    case EV_BULLET_HIT_CLIENT_SMALL:
    case EV_BULLET_HIT_CLIENT_LARGE:
        CG_BulletHitClientEvent(es->vehicleEntityNumBits, cent->lerpOrigin, es->surfTypeBits, event, es->weaponIndex);
        break;

    case EV_FIRE_QUADBARREL_1:
        CG_FireWeapon(cent, es, event, MODEL_WEAPON_EFFECT_MODE_0, 0);
        CG_FireWeapon(cent, es, event, MODEL_WEAPON_EFFECT_MODE_1, 0);
        break;

    case EV_FIRE_QUADBARREL_2:
        CG_FireWeapon(cent, es, event, MODEL_WEAPON_EFFECT_MODE_2, 0);
        CG_FireWeapon(cent, es, event, MODEL_WEAPON_EFFECT_MODE_3, 0);
        break;

    case EV_FIRE_WEAPON_MG42:
        CG_StartShakeCamera(MODEL_SHAKE_AMPLITUDE, MODEL_SHAKE_DURATION, cent->lerpOrigin, MODEL_SHAKE_RADIUS);
        CG_FireWeapon(cent, es, event, MODEL_WEAPON_EFFECT_MODE_0, MODEL_WEAPON_EFFECT_FLAG_ALT);
        break;

    case EV_FIRE_WEAPON:
    case EV_FIRE_WEAPONB:
    case EV_FIRE_WEAPONC:
    case EV_FIRE_WEAPON_LASTSHOT:
        CG_FireWeapon(cent, es, event, MODEL_WEAPON_EFFECT_MODE_0, eventParm);
        break;

    case EV_RECHAMBER_WEAPON:
        if (cg_weapons[es->weaponIndex].rechamberSound) {
            CG_PlayEntitySoundAliasByName(es->numberBits, cg_weapons[es->weaponIndex].rechamberSound);
        }
        break;

    case EV_EJECT_BRASS:
        CG_EjectWeaponBrass(es, event);
        break;

    case EV_EARTHQUAKE:
        CG_StartShakeCamera(es->earthquake.scale, es->earthquake.durationMs, cent->lerpOrigin, es->earthquake.radius);
        break;
    }
}
