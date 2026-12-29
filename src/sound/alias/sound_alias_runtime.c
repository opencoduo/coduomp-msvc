/* Built with /GS: retail Com_LoadSoundAliases 0x00437f40 loads the security cookie. */
#include "sound_alias_private.h"

#include "sound_alias_runtime_services.h"

#include <string.h>

enum {
    SOUND_ALIAS_MAP_PREFIX_LENGTH = 5,
    SOUND_ALIAS_MAP_PATH_SKIP = 8,
    SOUND_ALIAS_BSP_EXTENSION_LENGTH = 4
};

/*
 * Complete common alias-bank load core.  The authoritative bodies agree on
 * source normalization, list ownership, temporary-hunk lifetime, table
 * construction, bank sharing, and activation:
 *
 *   CoDUOMP.exe   0x00437f40..0x0043823e
 *   coduo_lnxded  0x0806e35a..0x0806e5c1
 *
 * The Windows client additionally registers snd_list and loads client audio;
 * those operations remain in its target service boundary around the common
 * activation store.
 */
void Com_LoadSoundAliases(const char *sourceName, sndAliasBank_t bank)
{
    char **aliasFiles;
    int32_t fileCount;
    char loadSpecPath[SND_ALIAS_SOURCE_NAME_CAPACITY];
    char normalizedSource[SND_ALIAS_SOURCE_NAME_CAPACITY];
    char *extension;
    int32_t aliasCount;
    int32_t fileIndex;

    /* Retail copies and concatenates the source name with unbounded strcpy
     * and strcat and no length tests (0x00437fd0, 0x00438098, 0x004381c1). */
    aliasCount = 0;
    /* The shared-bank copy is the else arm with its own bank test (Mac
     * 0xe0b74 retests the bank); the cgame dispatcher's inlined copy lays it
     * out after the load path (CoDUOMP.exe 0x00402ae3 -> 0x00402cae). */
    if (bank != SND_ALIAS_BANK_CGAME || stricmp(com_soundAliasGlob.localizedSource, sourceName)) {
        if (!strnicmp(sourceName, "maps/", SOUND_ALIAS_MAP_PREFIX_LENGTH)) {
            strcpy(normalizedSource, sourceName + SOUND_ALIAS_MAP_PATH_SKIP);
            extension = &normalizedSource[strlen(normalizedSource) - SOUND_ALIAS_BSP_EXTENSION_LENGTH];
            if (!stricmp(extension, ".bsp"))
                *extension = 0;
        } else {
            strcpy(normalizedSource, sourceName);
        }
        strlwr(normalizedSource);

        if (bank == SND_ALIAS_BANK_CGAME || bank == SND_ALIAS_BANK_GAME) {
            strcpy(loadSpecPath, "soundloadspecs/mp/");
            strcat(loadSpecPath, normalizedSource);
            strcat(loadSpecPath, ".csv");
            aliasFiles = Com_ParseLoadSpecFile(loadSpecPath, &fileCount);
        } else {
            aliasFiles = FS_ListFiles("soundaliases", "csv", &fileCount);
        }

        if (!fileCount) {
            Com_Printf("WARNING: can't find any sound alias files (soundaliases/*.csv)\n");
            return;
        }

        Hunk_SetMarkTemp();
        for (fileIndex = 0; fileIndex < fileCount; fileIndex++) {
            com_soundAliasGlob.currentFile = aliasFiles[fileIndex];
            aliasCount = Com_LoadSoundAliasFile(normalizedSource, va("soundaliases/%s", com_soundAliasGlob.currentFile),
                                                aliasCount, (qboolean)bank);
        }
        if (aliasCount)
            Com_MakeSoundAliasesPermanent(aliasCount, bank);
        Hunk_ClearToMarkTemp();

        if (bank == SND_ALIAS_BANK_CGAME || bank == SND_ALIAS_BANK_GAME)
            Com_FreeFileList(aliasFiles);
        else
            FS_FreeFileList(aliasFiles);

        if (bank == SND_ALIAS_BANK_GAME)
            strcpy(com_soundAliasGlob.localizedSource, sourceName);
    } else if (bank == SND_ALIAS_BANK_CGAME) {
        com_soundAliasGlob.aliases[SND_ALIAS_BANK_CGAME] = com_soundAliasGlob.aliases[SND_ALIAS_BANK_GAME];
        com_soundAliasGlob.count[SND_ALIAS_BANK_CGAME] = com_soundAliasGlob.count[SND_ALIAS_BANK_GAME];
        Com_Memcpy(com_soundAliasGlob.hash[SND_ALIAS_BANK_CGAME], com_soundAliasGlob.hash[SND_ALIAS_BANK_GAME],
                   sizeof(com_soundAliasGlob.hash[SND_ALIAS_BANK_CGAME]));
    }

    /* The client registers snd_list with the first client-audio bank and
     * loads that bank's sounds after activation (0x00438202..0x004381e3). */
    if ((bank == SND_ALIAS_BANK_CGAME || bank == SND_ALIAS_BANK_COMMON) &&
        !com_soundAliasGlob.bankActive[SND_ALIAS_BANK_CGAME] && !com_soundAliasGlob.bankActive[SND_ALIAS_BANK_COMMON])
        Cmd_AddCommand("snd_list", Com_SoundList_f);
    com_soundAliasGlob.bankActive[bank] = 1;
    if (bank == SND_ALIAS_BANK_COMMON || bank == SND_ALIAS_BANK_CGAME)
        Com_LoadSoundAliasSounds(bank);
}

/*
 * Complete common alias-bank teardown core.  CoDUOMP.exe
 * 0x00438240..0x004382d7 and coduo_lnxded 0x0806e5c2..0x0806e662 agree on
 * table ownership, hash clearing, and activation state.  Client audio unload
 * and command removal remain in the target boundary around those operations.
 */
void Com_UnloadSoundAliases(sndAliasBank_t bank)
{
    if (!com_soundAliasGlob.bankActive[bank])
        return;

    if (bank == SND_ALIAS_BANK_GAME)
        com_soundAliasGlob.localizedSource[0] = 0;
    else
        Com_UnloadSoundAliasSounds(bank);

    if (com_soundAliasGlob.aliases[bank]) {
        if (bank != SND_ALIAS_BANK_CGAME || !com_soundAliasGlob.aliases[SND_ALIAS_BANK_GAME])
            Z_FreeInternal(com_soundAliasGlob.aliases[bank]);
        com_soundAliasGlob.aliases[bank] = NULL;
        com_soundAliasGlob.count[bank] = 0;
        memset(com_soundAliasGlob.hash[bank], 0, sizeof(com_soundAliasGlob.hash[bank]));
    }

    /* The client removes snd_list with its last client-audio bank
     * (0x004382aa..0x004382d3). */
    com_soundAliasGlob.bankActive[bank] = 0;
    if ((bank == SND_ALIAS_BANK_CGAME || bank == SND_ALIAS_BANK_COMMON) &&
        !com_soundAliasGlob.bankActive[SND_ALIAS_BANK_CGAME] && !com_soundAliasGlob.bankActive[SND_ALIAS_BANK_COMMON])
        Cmd_RemoveCommand("snd_list");
}
