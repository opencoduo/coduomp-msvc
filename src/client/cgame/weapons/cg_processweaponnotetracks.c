// Source: uo_cgame_mp_x86.dll 0x30042c40..0x30042d2f
//
// CG_ProcessWeaponNoteTracks — play the local player's per-weapon
// "noteTrackSound{A..D}" sounds for whichever notetracks fired on the currently
// bound animation this frame.
//
// It is REJECTED: this body issues the cgame notetrack trap (0x99), Q_stricmps the
// literal notetrack names "noteTrackSoundA/B/C/D", and plays weapon sounds via
// CG_PlaySoundAliasByName — a cgame weapon/sound emitter, not a mover-spawn routine.
// The Mac CG_ProcessWeaponNoteTracks walks the same notetrack/sound path, resolving
// the source name.
//
// Machine-code notes:
//  - 0x30042c41  MOV EAX,[cg.predictedPlayerState.currentWeapon] (0x3048329c); JZ ret
//                when 0 (no weapon equipped). EDI (playedHandle) pre-zeroed.
//  - 0x30042c51  IMUL EAX,EAX,0x1c4 ; ADD EAX,0x30413580  ->  &cg_weapons[w].
//  - 0x30042c5f  push &list ; push 0x99 ; call [0x30085e9c] ; add esp,8
//                == trap_DObjGetClientNotifyList(&list) -> count (EAX). JLE ret.
//  - per notetrack (ESI steps by 0xc): read name = *(char**)(list + ESI) (+0x00),
//                Q_stricmp against "noteTrackSoundA".."noteTrackSoundD" in order;
//                first match loads the matching weapon handle (+0x118..+0x124) into
//                EDI and breaks the compare chain. Note the +0x04 kind word is NOT
//                read here (it is in the sibling CG_ProcessClientNoteTracks).
//  - 0x30042d02  if (playedHandle != 0): LEA ECX,[cg.snap+0x20]
//                (&cg.snap->ps.psOrigin, the ECX/this arg); EAX = playedHandle
//                (soundName); push cg.snap->ps.psClientNum (+0xe0, entityNum);
//                call CG_PlaySoundAliasByName (0x3002ca80); add esp,4.
//  - loop DEC EBP (count) / JNZ back to top.

#include "client/cgame/globals.h"
#include "client/cgame/client_recovered.h"

/* Original behavior: the alias is cleared once (0x30042c47), so a track that
 * matches none of the four names replays the previous track's alias. Public
 * stock carries the recorded per-track reset. */
void CG_ProcessWeaponNoteTracks(void)
{
    const char *alias;
    cgWeaponInfo_t *weapon;
    xanim_deferred_notify_t *list;
    int count;
    int i;

    alias = NULL;
    if (cg.predictedPlayerState.currentWeapon) {
    weapon = &cg_weapons[cg.predictedPlayerState.currentWeapon];
    count = trap_DObjGetClientNotifyList(&list);
    for (i = 0; i < count; i++) {
        if (!stricmp(list[i].name, "noteTrackSoundA")) {
            alias = weapon->noteTrackSoundA;
        } else if (!stricmp(list[i].name, "noteTrackSoundB")) {
            alias = weapon->noteTrackSoundB;
        } else if (!stricmp(list[i].name, "noteTrackSoundC")) {
            alias = weapon->noteTrackSoundC;
        } else if (!stricmp(list[i].name, "noteTrackSoundD")) {
            alias = weapon->noteTrackSoundD;
        }
        if (alias) {
            CG_PlayClientSoundAliasByName(alias);
        }
    }
    }
}
