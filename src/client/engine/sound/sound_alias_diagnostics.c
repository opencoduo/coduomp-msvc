#include "sound/alias/sound_alias.h"

#include "sound_system.h"

/* Source: CoDUOMP.exe 0x00436430..0x00436512.
 * Name: same-module Mac symbol Com_LoadedSoundList. The alias count is reread
 * from the bank table on every iteration. A duplicate jumps past the print
 * to the reload of the inner-loop base (0x004364db). */
void Com_LoadedSoundList(sndAliasBank_t bank)
{
    int32_t totalBytes;
    snd_alias_t *aliases;
    int32_t aliasIndex;
    int32_t previousIndex;
    int32_t soundBytes;

    if (!com_soundAliasGlob.bankActive[bank])
        return;

    totalBytes = 0;
    aliases = com_soundAliasGlob.aliases[bank];
    for (aliasIndex = 0; aliasIndex < com_soundAliasGlob.count[bank]; ++aliasIndex) {
        if (aliases[aliasIndex].type != SND_ALIAS_TYPE_LOADED)
            continue;

        for (previousIndex = 0; previousIndex < aliasIndex; ++previousIndex) {
            if (aliases[previousIndex].type == SND_ALIAS_TYPE_LOADED &&
                aliases[previousIndex].soundFile == aliases[aliasIndex].soundFile)
                goto nextAlias;
        }

        if (aliases[aliasIndex].soundFileInfo) {
            soundBytes = MSS_GetSoundFileSize(aliases[aliasIndex].soundFileInfo);
            totalBytes += soundBytes;
            Com_Printf("%-64s %7.1f KB\n", aliases[aliasIndex].soundFile, soundBytes / 1024.0f);
        } else {
            Com_Printf("%-64s FAILED TO LOAD\n", aliases[aliasIndex].soundFile);
        }
nextAlias:
        ;
    }

    Com_Printf("\ntotal usage %7.3f MB\n", totalBytes / (1024.0f * 1024.0f));
}

/* Source: CoDUOMP.exe 0x00436520..0x004365a7.
 * Name: same-module Mac symbol Com_StreamedSoundList. */
void Com_StreamedSoundList(sndAliasBank_t bank)
{
    snd_alias_t *aliases;
    int32_t aliasIndex;
    int32_t previousIndex;

    if (!com_soundAliasGlob.bankActive[bank])
        return;

    aliases = com_soundAliasGlob.aliases[bank];
    for (aliasIndex = 0; aliasIndex < com_soundAliasGlob.count[bank]; ++aliasIndex) {
        if (aliases[aliasIndex].type != SND_ALIAS_TYPE_STREAMED)
            continue;

        for (previousIndex = 0; previousIndex < aliasIndex; ++previousIndex) {
            if (aliases[previousIndex].type == SND_ALIAS_TYPE_STREAMED &&
                aliases[previousIndex].soundFile == aliases[aliasIndex].soundFile)
                goto nextAlias;
        }

        if (aliases[aliasIndex].streamedFileExists)
            Com_Printf("%-64s\n", aliases[aliasIndex].soundFile);
        else
            Com_Printf("%-64s FILE NOT FOUND\n", aliases[aliasIndex].soundFile);
nextAlias:
        ;
    }
}

/* Source: CoDUOMP.exe 0x004365b0..0x00436607.
 * Name: same-module Mac symbol Com_SoundList_f. */
void Com_SoundList_f(void)
{
    Com_Printf("\n________________________________________\n"
               "currently streamed menu sounds:\n");
    Com_StreamedSoundList(SND_ALIAS_BANK_COMMON);

    Com_Printf("\n________________________________________\n"
               "currently streamed in-game sounds:\n");
    Com_StreamedSoundList(SND_ALIAS_BANK_CGAME);

    Com_Printf("________________________________________\n"
               "currently loaded menu sounds:\n");
    Com_LoadedSoundList(SND_ALIAS_BANK_COMMON);

    Com_Printf("\n________________________________________\n"
               "currently loaded in-game sounds:\n");
    Com_LoadedSoundList(SND_ALIAS_BANK_CGAME);

    Com_Printf("\n");
}
