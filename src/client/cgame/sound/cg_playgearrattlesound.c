// Source: uo_cgame_mp_x86.dll 0x300226c0..0x30022709
//
// No retail callers.  Register ABI: EAX = entityNum, ECX = sprinting, stack =
// running.  The sprint sound has its own tail call; MSVC merges the run and
// walk calls into one tail call that selects the alias.

#include "../client_recovered.h"

void CG_EquipmentSound(int entityNum, qboolean sprinting, qboolean running)
{
    if (sprinting)
        CG_PlayEntitySoundAliasByName(entityNum, cgs.media.soundGearRattleSprint);
    else if (running)
        CG_PlayEntitySoundAliasByName(entityNum, cgs.media.soundGearRattleRun);
    else
        CG_PlayEntitySoundAliasByName(entityNum, cgs.media.soundGearRattleWalk);
}
