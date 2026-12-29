#include "sound/alias/sound_alias.h"

#include "filesystem/filesystem.h"
#include "qcommon/hunk.h"
#include "../q_shared.h"

#include <stdio.h>
#include <string.h>

/* Source: CoDUOMP.exe 0x00439690..0x00439878. Name: same-module Mac symbol
 * Com_WriteLocalizedSoundAliasFiles. The editable source-data StringEd file
 * is copied into the virtual filesystem, updated once per sound-alias CSV,
 * then copied back only after every CSV has been processed. */
void Com_WriteLocalizedSoundAliasFiles(void)
{
    char sourceStringEdOSPath[MAX_OSPATH];
    char localStringEdOSPath[MAX_OSPATH];
    char aliasPath[MAX_OSPATH];
    FILE *writableProbe;
    int32_t fileCount;
    char **files;
    int32_t fileIndex;

    FS_BuildOSPath(
        fs_homepath->string, "../source_data/string_resources/subtitle.st", "",
        sourceStringEdOSPath);
    sourceStringEdOSPath[
        strlen(sourceStringEdOSPath) - 1] = '\0';

    writableProbe =
        fopen(sourceStringEdOSPath, "r+");
    if (writableProbe == NULL) {
        Com_Printf(
            "WARNING: Can not write to StringEd file %s\n",
            sourceStringEdOSPath);
        return;
    }
    (void)fclose(writableProbe);

    FS_BuildOSPath(
        fs_basepath->string, fs_gamedir,
        "soundaliases/subtitle.st", localStringEdOSPath);
    FS_CopyFile(sourceStringEdOSPath, localStringEdOSPath);
    if (FS_FileExists("soundaliases/subtitle.st") == qfalse) {
        Com_Printf(
            "WARNING: Could not make local copy of StringEd file %s\n",
            "soundaliases/subtitle.st");
        return;
    }

    Com_Printf("Localizing sound alias subtitle text...\n");
    Com_Printf("Writing to StringEd file %s\n",
               sourceStringEdOSPath);

    files = FS_ListFilteredFiles(
        "soundaliases", "csv", NULL, &fileCount);
    if (fileCount == 0) {
        Com_Printf(
            "WARNING: can't find any sound alias files "
            "(soundaliases/*.csv)\n");
        return;
    }

    for (fileIndex = 0;
         fileIndex < fileCount;
         ++fileIndex) {
        Hunk_SetMarkTemp();
        Com_sprintf(
            aliasPath, (int32_t)sizeof(aliasPath),
            "soundaliases/%s", files[fileIndex]);
        Com_ProcessSoundAliasFileLocalization(aliasPath, NULL);
        Hunk_ClearToMarkTemp();
    }

    FS_FreeFileList(files);
    COM_WriteFinalStringEdFile(
        localStringEdOSPath, sourceStringEdOSPath);
    (void)remove(localStringEdOSPath);
    Com_Printf("done\n");
}
