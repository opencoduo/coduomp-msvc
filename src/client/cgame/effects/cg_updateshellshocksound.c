// Source: uo_cgame_mp_x86.dll 0x3003c230..0x3003c524
//
// CG_UpdateShellShockSound — advance the sound/reverb part of one active
// shellshock.  It fades the ten sound-category levels, applies the room/wet mix,
// crossfades the loop and silent-loop aliases, and schedules the end sound.
//
// ABI: LTCG passes params in EAX; elapsed and duration are stack arguments.
// The environment and blended-alias traps are the inlined wrappers 0x3f070 and
// 0x3e500; the fade ramps are FILD/FIDIV quotients.

#include "../client_recovered.h"
#include "../globals.h"

void CG_UpdateShellShockSound(shellshock_t *params, int32_t elapsed, int32_t duration)
{
    int32_t time;
    float fade;
    float volumes[SND_ALIAS_CHANNEL_COUNT];
    int32_t i;
    snd_alias_t *loopAlias;
    snd_alias_t *silentAlias;
    float loopVolume;
    int32_t endTime;

    if (!params->soundEnabled) {
        CG_EndShellShockSound();
        return;
    }

    time = params->soundModEndDelay - elapsed + params->soundFadeOutTime + duration;
    if (time < params->soundFadeOutTime) {
        fade = (float)time / params->soundFadeOutTime;
    } else if (elapsed < params->soundFadeInTime) {
        fade = (float)elapsed / params->soundFadeInTime;
    } else {
        fade = 1.0f;
    }
    if (fade < 0.0f) {
        fade = 0.0f;
    }

    for (i = 0; i < SND_ALIAS_CHANNEL_COUNT; i++) {
        volumes[i] = (params->soundVolume[i] - 1.0f) * fade + 1.0f;
    }
    trap_MSS_FadeSelectSounds(volumes, 0);

    if (fade != 0.0f) {
        trap_MSS_SetEnvironmentEffects(params->soundRoomType, fade * params->soundWetLevel, 0);
    } else {
        trap_MSS_SetEnvironmentEffects(cg_genericShellshockAliasName, 0.0f, 0);
    }

    time = params->soundLoopEndDelay - elapsed + duration + params->soundLoopFadeTime;
    if (time > 0) {
        loopAlias = trap_Com_PickSoundAlias(cg_shellshockLoopAliasName, vec3_origin);
        silentAlias = trap_Com_PickSoundAlias(cg_shellshockSilentLoopAliasName, vec3_origin);
        if (params->soundLoopFadeTime) {
            loopVolume = 1.0f - (float)time / params->soundLoopFadeTime;
            if (loopVolume < 0.0f) {
                loopVolume = 0.0f;
            }
        } else {
            loopVolume = fade;
        }
        trap_MSS_PlayBlendedSoundAliases(loopAlias, silentAlias, loopVolume, ENTITYNUM_NONE, vec3_origin, 0);
    }

    endTime = params->soundLoopEndDelay - elapsed + cg.time + duration;
    if (cg.time < endTime) {
        if (cg.shellshockSoundEndTime) {
            cg.shellshockSoundEndTime = 0;
            trap_MSS_PlaySoundAlias(trap_Com_PickSoundAlias(cg_shellshockEndAbortAliasName, vec3_origin),
                                    ENTITYNUM_NONE, vec3_origin, 0);
        }
    } else if (endTime != cg.shellshockSoundEndTime) {
        cg.shellshockSoundEndTime = endTime;
        trap_MSS_PlaySoundAlias(trap_Com_PickSoundAlias(cg_shellshockEndAliasName, vec3_origin),
                                ENTITYNUM_NONE, vec3_origin, cg.time - endTime);
    }
}
