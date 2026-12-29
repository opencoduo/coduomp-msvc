#include "sound/alias/sound_alias.h"

#include "filesystem/filesystem.h"
#include "client/engine/sound/sound_system.h"

/* Source: CoDUOMP.exe 0x00437a70..0x00437c66.
 * Name and source-level structure: same-module Mac symbol
 * Com_LoadSoundAliasSounds. Permanent-table construction canonicalizes
 * duplicate filenames to one pointer, which this routine uses to share the
 * loaded record or streamed-file result. Every alias that is not loaded is
 * treated as streamed. */
void Com_LoadSoundAliasSounds(sndAliasBank_t bank)
{
    snd_alias_t *aliases;
    int32_t missingSoundCount;
    int32_t aliasIndex;
    int32_t priorIndex;
    qboolean warnedTypeMismatch;
    int32_t fileHandle;
    qboolean fileExists;

    missingSoundCount = 0;
    aliases = com_soundAliasGlob.aliases[bank];
    for (aliasIndex = 0; aliasIndex < com_soundAliasGlob.count[bank]; ++aliasIndex) {
        warnedTypeMismatch = qfalse;
        if (aliases[aliasIndex].type == SND_ALIAS_TYPE_LOADED) {
            for (priorIndex = 0; priorIndex < aliasIndex; ++priorIndex) {
                if (aliases[priorIndex].soundFile != aliases[aliasIndex].soundFile)
                    continue;
                if (aliases[priorIndex].type == SND_ALIAS_TYPE_LOADED) {
                    aliases[aliasIndex].soundFileInfo = aliases[priorIndex].soundFileInfo;
                    goto nextAlias;
                }
                if (!warnedTypeMismatch && stricmp(aliases[aliasIndex].soundFile, "temp.wav")) {
                    warnedTypeMismatch = qtrue;
                    Com_Printf("WARNING: sound file '%s' used as streamed in alias '%s' and loaded in alias '%s'\n",
                               aliases[aliasIndex].soundFile, aliases[priorIndex].aliasName,
                               aliases[aliasIndex].aliasName);
                }
            }
            aliases[aliasIndex].soundFileInfo = MSS_LoadSoundFile(aliases[aliasIndex].soundFile);
            if (!aliases[aliasIndex].soundFileInfo) {
                Com_Printf("WARNING: loaded sound file 'sound/%s' couldn't be read\n",
                           aliases[aliasIndex].soundFile);
                ++missingSoundCount;
            }
        } else {
            for (priorIndex = 0; priorIndex < aliasIndex; ++priorIndex) {
                if (aliases[priorIndex].soundFile != aliases[aliasIndex].soundFile)
                    continue;
                if (aliases[priorIndex].type == SND_ALIAS_TYPE_STREAMED) {
                    aliases[aliasIndex].streamedFileExists = aliases[priorIndex].streamedFileExists;
                    goto nextAlias;
                }
                if (!warnedTypeMismatch && stricmp(aliases[aliasIndex].soundFile, "temp.wav")) {
                    warnedTypeMismatch = qtrue;
                    Com_Printf("WARNING: sound file '%s' used as streamed in alias '%s' and loaded in alias '%s'\n",
                               aliases[aliasIndex].soundFile, aliases[aliasIndex].aliasName,
                               aliases[priorIndex].aliasName);
                }
            }
            FS_FOpenFileRead(va("sound/%s", aliases[aliasIndex].soundFile), &fileHandle, qfalse);
            if (!fileHandle) {
                fileExists = qfalse;
            } else {
                FS_FCloseFile(fileHandle);
                fileExists = qtrue;
            }
            aliases[aliasIndex].streamedFileExists = fileExists;
            /* Retail tests the stored byte field (0x00437beb). */
            if (!aliases[aliasIndex].streamedFileExists) {
                Com_Printf("^1WARNING: streamed sound 'sound/%s' not found\n",
                           aliases[aliasIndex].soundFile);
                ++missingSoundCount;
            }
        }
        /* A shared earlier record jumps straight to the next alias
         * (0x00437b2e). */
nextAlias:
        ;
    }

    if (missingSoundCount && mss_errorOnMissing->integer) {
        Com_Error(bank != SND_ALIAS_BANK_COMMON ? ERR_DROP : ERR_FATAL,
                  va("\x15%i sound file(s) are missing or in a bad format\n", missingSoundCount));
    }
}

/* Source: CoDUOMP.exe 0x00437c70..0x00437cd8.
 * Name: same-module Mac symbol Com_UnloadSoundAliasSounds. */
void Com_UnloadSoundAliasSounds(sndAliasBank_t bank)
{
    snd_alias_t *aliases;
    int32_t aliasIndex;
    int32_t priorIndex;

    MSS_StopSounds(MSS_STOP_ALL_SOUNDS);

    aliases = com_soundAliasGlob.aliases[bank];
    for (aliasIndex = 0; aliasIndex < com_soundAliasGlob.count[bank]; ++aliasIndex) {
        if (aliases[aliasIndex].type != SND_ALIAS_TYPE_LOADED)
            continue;

        for (priorIndex = 0; priorIndex < aliasIndex; ++priorIndex) {
            if (aliases[priorIndex].soundFile == aliases[aliasIndex].soundFile &&
                aliases[priorIndex].type == SND_ALIAS_TYPE_LOADED)
                break;
        }
        if (priorIndex == aliasIndex)
            MSS_UnloadSoundFile(aliases[aliasIndex].soundFileInfo);
        aliases[aliasIndex].soundFileInfo = NULL;
    }
}
