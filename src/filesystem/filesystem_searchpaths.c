#include "filesystem.h"
#include "filesystem_path_security.h"
#include "filesystem_services.h"

#include "qcommon/com_sprintf.h"
#include "reference_client_crt.h"
#include "qcommon/q_string.h"

#include <stdlib.h>
#include <string.h>

enum {
    FS_MAX_PAKFILES_PER_DIRECTORY = 1024,
    FS_LOCALIZED_PREFIX_LENGTH = 10,
    FS_LOCALIZED_GAME_NAME_SIZE = 64
};

/* The language table defined in seh_text.c (0x005ca678), read by the
 * open-coded SEH_GetLanguageIndexForName below. */
extern struct seh_language_info_s {
    const char *name;
    qboolean hasAssets;
} sehLanguages[SEH_LANGUAGE_COUNT];

/* Source: CoDUOMP.exe 0x0042f970..0x0042fd47 and coduo_lnxded
 * 0x080645a4..0x0806490d. Name and argument roles: exact same-module Mac
 * symbol FS_AddPakFilesForGameDirectory. Localized pak prefixes are
 * temporarily replaced with spaces so paksort can group them, then restored
 * before each archive is validated and loaded. Both targets use the original
 * Windows language table. */
void FS_AddPakFilesForGameDirectory(const char *base, const char *game)
{
    int32_t index;
    int32_t language;
    int32_t languageIndex;
    int32_t numPakFiles;
    qboolean localized;
    char osPath[MAX_OSPATH];
    char *sortedPakFiles[FS_MAX_PAKFILES_PER_DIRECTORY];
    char **pakFiles;
    const char *languageName;
    searchpath_t *searchpath;
    pack_t *pack;

    FS_BuildOSPath(base, game, "", osPath);
    osPath[strlen(osPath) - 1] = '\0';

    pakFiles = Sys_ListFiles(osPath, ".pk3", NULL, &numPakFiles, qfalse);
    if (numPakFiles > FS_MAX_PAKFILES_PER_DIRECTORY) {
        /* The retail format really prints "%1/%1" (original typo). */
        Com_Printf(
            "WARNING: Exceeded max number of pak files in %s/%s "
            "(%1/%1)\n",
            base, game, numPakFiles,
            FS_MAX_PAKFILES_PER_DIRECTORY);
        numPakFiles = FS_MAX_PAKFILES_PER_DIRECTORY;
    }

    index = 0;
    while (index < numPakFiles) {
        sortedPakFiles[index] = pakFiles[index];
        if (Q_strncmp(sortedPakFiles[index], "localized_",
                      FS_LOCALIZED_PREFIX_LENGTH) == 0) {
            memcpy(sortedPakFiles[index], "          ",
                   FS_LOCALIZED_PREFIX_LENGTH);
        }
        ++index;
    }

    coduo_qsort(sortedPakFiles, (size_t)numPakFiles,
                sizeof(sortedPakFiles[0]), paksort);

    for (index = 0; index < numPakFiles; ++index) {
        if (Q_strncmp(sortedPakFiles[index], "          ",
                      FS_LOCALIZED_PREFIX_LENGTH) == 0) {
            memcpy(sortedPakFiles[index], "localized_",
                   FS_LOCALIZED_PREFIX_LENGTH);
            localized = qtrue;

            languageName = PakFileLanguage(sortedPakFiles[index]);
            if (languageName[0] == '\0') {
                Com_Printf(
                    "WARNING: Localized assets pak file %s/%s/%s has "
                    "invalid name (no language specified). Proper naming "
                    "convention is: localized_[language]_pak#.pk3\n",
                    base, game, sortedPakFiles[index]);
                continue;
            }

            /* NOT_FROM_ORIGINAL_SOURCE scaffolding: retail inlines SEH_GetLanguageIndexForName
             * here (0x0042fb7c..0x0042fb9f, language index in EDI, the match
             * stored to EBX) but c2's frequency estimate keeps it a call (site
             * f 1.25e8, needs >= 3e8). Its body written in place gives retail's
             * code; the failure store of 0 is dead (continue) as in retail. */
            {
                int32_t i;
                for (i = 0; i < SEH_LANGUAGE_COUNT; i++) {
                    if (!Q_stricmp(languageName, sehLanguages[i].name)) {
                        language = i;
                        goto languageFound;
                    }
                }
                language = 0;
            }
            {
                Com_Printf(
                    "WARNING: Localized assets pak file %s/%s/%s has invalid name "
                    "(bad language name specified). Proper naming convention is: "
                    "localized_[language]_pak#.pk3\n",
                    base, game, sortedPakFiles[index]);
                if (!fs_printedSupportedLanguages) {
                    Com_Printf("Supported languages are:\n");
                    for (languageIndex = 0; languageIndex < SEH_LANGUAGE_COUNT; ++languageIndex)
                        Com_Printf("    %s\n", SEH_GetLanguageName(languageIndex));
                    fs_printedSupportedLanguages = qtrue;
                }
                continue;
            }
languageFound:
            ;
        } else {
            localized = qfalse;
            language = 0;
        }

        FS_BuildOSPath(base, game, sortedPakFiles[index], osPath);
        pack = FS_LoadZipFile(osPath, sortedPakFiles[index]);
        if (pack == NULL)
            continue;

        strcpy(pack->pakGamename, game);
        searchpath = Z_MallocInternal(sizeof(*searchpath));
        searchpath->pack = pack;
        searchpath->localized = localized;
        searchpath->language = language;
        FS_AddSearchPath(searchpath);
    }

    Sys_FreeFileList(pakFiles);
}

/* Source: CoDUOMP.exe 0x0042fd50..0x0042ffcf and coduo_lnxded
 * 0x0806490e..0x08064b5a. Name and logical four-argument signature: exact
 * same-module Mac symbol FS_AddGameDirectory. The Windows null test of base
 * (0x0042fdd4) is the inlined Q_stricmp argument check. */
void FS_AddGameDirectory(const char *base, const char *game,
                         qboolean localized, int32_t language)
{
    char gameName[FS_LOCALIZED_GAME_NAME_SIZE];
    searchpath_t *search;
    searchpath_t *searchpath;
    if (localized != qfalse) {
        Com_sprintf(gameName, sizeof(gameName), "%s_%s", game,
                    SEH_GetLanguageName(language));
    } else {
        Q_strncpyz(gameName, game, sizeof(gameName));
    }

    search = fs_searchpaths;
    while (search != NULL) {
        directory_t *const directory = search->dir;
        if (directory == NULL ||
            Q_stricmp(directory->path, base) != 0 ||
            Q_stricmp(directory->gamedir, gameName) != 0) {
            search = search->next;
            continue;
        }

        if (search->localized != localized) {
            const char *const existingFolderType =
                search->localized != qfalse
                    ? "localized"
                    : "non-localized";
            Com_Printf(
                "WARNING: game folder %s/%s added as both localized & "
                "non-localized. Using folder as %s\n",
                base, gameName, existingFolderType);
        }

        if (search->localized == qfalse ||
            search->language == language) {
            return;
        }

        /* Retail 0x0042fea8 passes only the format string; the two %s
         * conversions read missing variadic arguments. */
        Com_Printf(
            "WARNING: game golder %s/%s re-added as localized folder "
            "with different language\n");
        return;
    }

    if (localized != qfalse) {
        char osPath[MAX_OSPATH];

        FS_BuildOSPath(base, gameName, "", osPath);
        osPath[strlen(osPath) - 1] = '\0';
        if (FS_DirectoryHasNonDotEntries(osPath) == qfalse)
            return;
    } else {
        Q_strncpyz(fs_gamedir, gameName,
                   sizeof(fs_gamedir));
    }

    searchpath = Z_MallocInternal(sizeof(*searchpath));
    searchpath->dir = Z_MallocInternal(sizeof(*searchpath->dir));
    Q_strncpyz(searchpath->dir->path, base, sizeof(searchpath->dir->path));
    Q_strncpyz(searchpath->dir->gamedir, gameName,
               sizeof(searchpath->dir->gamedir));

    searchpath->localized = localized;
    searchpath->language = language;
    FS_AddSearchPath(searchpath);
    FS_AddPakFilesForGameDirectory(base, gameName);
}

/* Source: CoDUOMP.exe 0x0042ffd0..0x0042fff7 and coduo_lnxded
 * 0x08064b5b..0x08064b8d. Name and two-argument signature: exact same-module
 * Mac symbol FS_AddLocalizedGameDirectory. Both targets preserve the Windows
 * descending 13..0 language-directory walk. */
void FS_AddLocalizedGameDirectory(const char *base, const char *game)
{
    int32_t language;

    for (language = SEH_LANGUAGE_COUNT - 1; language >= 0; --language) {
        FS_AddGameDirectory(base, game, qtrue, language);
    }
    FS_AddGameDirectory(base, game, qfalse, 0);
}
