#include "sound_alias_private.h"

#include "sound_alias_runtime_services.h"
#include "reference_client_crt.h"


#define SOUND_ALIAS_REPICK_THRESHOLD 2
#define SOUND_ALIAS_RANDOM_SCALE 32768.0f
#define SOUND_ALIAS_STRING_ONLY_DISTANCE -1.0f

/*
 * CoDUOMP.exe 0x00438300..0x00438552.  The origin arrives in ECX; the name and
 * bank are stack arguments.  A zero origin selects by name only (-1); any
 * other origin selects by listener distance, read through the inlined
 * MSS_GetListener, so the listener copy is skipped while no Miles driver is
 * open (0x00438349).  The whole body runs in /Op mode: the distance is narrowed
 * to a temporary before the assignment (0x004383a8, `volatile` keeps that
 * second store) and every rand()
 * conversion is stored before its multiply (0x0043847a, 0x00438514).
 * The repick walk decrements its cursor after the last record as well, which
 * forms a one-before-array address that is never dereferenced (0x0043853b).
 * coduo_lnxded 0x0806e6a2 gives the statement shape: the lookup result is the
 * walk cursor, saved as `first` before `pick`, and the repick walk steps the
 * cursor before the count; that keeps the cursor in ESI with the lookup
 * result (0x004383c8) and the maximum sequence in EBP (0x004383f3).
 */
#pragma optimize("p", on)
snd_alias_t *Com_PickSoundAlias(const char *name, sndAliasBank_t bank, const vec3_t origin)
{
    vec3_t listenerOrigin;
    vec3_t delta;
    volatile float length;
    float dist;
    snd_alias_t *first;
    snd_alias_t *alias;
    snd_alias_t *pick;
    float totalWeight;
    int count;
    int maxSequence;

    if (origin[0] == 0 && origin[1] == 0 && origin[2] == 0) {
        dist = SOUND_ALIAS_STRING_ONLY_DISTANCE;
    } else {
        MSS_GetListener(NULL, listenerOrigin, NULL);
        delta[0] = listenerOrigin[0] - origin[0];
        delta[1] = listenerOrigin[1] - origin[1];
        delta[2] = listenerOrigin[2] - origin[2];
        length = sqrt(delta[0] * delta[0] + (delta[1] * delta[1] + delta[2] * delta[2]));
        dist = length;
    }

    alias = Com_FindSoundAlias(name, bank, dist);
    if (!alias)
        return NULL;

    first = alias;
    pick = alias;
    totalWeight = alias->selectionWeight;
    count = 1;
    maxSequence = alias->pickSequence;
    while (alias != com_soundAliasGlob.aliases[bank]) {
        --alias;
        if (alias->aliasName != pick->aliasName)
            break;
        if (!Com_ValidateSoundAliasLOD(alias, dist))
            continue;
        ++count;
        totalWeight += alias->selectionWeight;
        if ((float)rand() * totalWeight < alias->selectionWeight * SOUND_ALIAS_RANDOM_SCALE)
            pick = alias;
        if (maxSequence < alias->pickSequence)
            maxSequence = alias->pickSequence;
    }

    if (count > SOUND_ALIAS_REPICK_THRESHOLD && maxSequence == pick->pickSequence) {
        totalWeight = 0;
        for (alias = first; count; alias--, count--) {
            if (!Com_ValidateSoundAliasLOD(alias, dist)) {
                count++;
                continue;
            }
            if (maxSequence == alias->pickSequence)
                continue;
            totalWeight += alias->selectionWeight;
            if ((float)rand() * totalWeight < alias->selectionWeight * SOUND_ALIAS_RANDOM_SCALE)
                pick = alias;
        }
    }

    pick->pickSequence = maxSequence + 1;
    return pick;
}
#pragma optimize("", on)
