#include <stdint.h>
#include <string.h>
#include "sound_alias_private.h"

enum {
    SOUND_ALIAS_CHECKSUM_MULTIPLIER = 31337
};

/* CoDUOMP.exe 0x00437780..0x00437a62 and coduo_lnxded
 * 0x0806dcf2..0x0806e081; canonical name confirmed by the supporting Mac
 * engine symbol.  Locals follow coduo_lnxded: one `len`, a `size` for the
 * allocation, and the record index reused for the checksum walk. */
void Com_MakeSoundAliasesPermanent(int32_t count,
                                   sndAliasBank_t bank)
{
    char *currentName;
    char *file;
    char *subtitle;
    snd_alias_parse_node_t *node;
    snd_alias_parse_node_t *scan;
    char *stringBase;
    char *stringCursor;
    snd_alias_t *table;
    int i;
    int len;
    int stringBytes;
    int sharedBytes;
    int size;

    com_soundAliasGlob.buildList = Com_SortTempSoundAliases_r(com_soundAliasGlob.buildList, &count);

    stringBytes = 0;
    sharedBytes = 0;
    currentName = NULL;
    for (node = com_soundAliasGlob.buildList; node; node = node->next) {
        len = strlen(node->aliasName) + 1;
        if (!currentName || Q_stricmp(currentName, node->aliasName)) {
            stringBytes += len;
            currentName = node->aliasName;
        } else {
            sharedBytes += len;
        }

        if (node->subtitle[0])
            stringBytes += strlen(node->subtitle) + 1;

        len = strlen(node->soundFile) + 1;
        for (scan = com_soundAliasGlob.buildList; scan != node; scan = scan->next) {
            if (!Q_stricmp(scan->soundFile, node->soundFile)) {
                sharedBytes += len;
                node->duplicateFileNode = scan;
                goto next_node;
            }
        }
        node->duplicateFileNode = NULL;
        stringBytes += len;
next_node:
        ;
    }

    /* Retail scales each FILD count by the float 1/1024 at 0x005b9d54
     * (0x00437896, 0x004378a4). */
    Com_DPrintf("Sound alias strings use %.1f KB; %.1f KB saved by string sharing\n",
                stringBytes / 1024.0f, sharedBytes / 1024.0f);

    size = count * sizeof(*table) + stringBytes;
    table = Z_MallocInternal(size);
    stringCursor = (char *)&table[count];
    stringBase = stringCursor;
    currentName = NULL;
    i = 0;

    for (node = com_soundAliasGlob.buildList; node; node = node->next) {
        if (!currentName || Q_stricmp(currentName, node->aliasName)) {
            currentName = stringCursor;
            strcpy(currentName, node->aliasName);
            stringCursor += strlen(currentName) + 1;
        }

        /* Retail lays out the copy arm first and the shared-file arm
         * first (0x0043796e, 0x0043799e). */
        if (node->subtitle[0]) {
            subtitle = stringCursor;
            strcpy(subtitle, node->subtitle);
            stringCursor += strlen(subtitle) + 1;
        } else {
            subtitle = NULL;
        }

        if (node->duplicateFileNode) {
            file = (char *)node->duplicateFileNode->permanentSoundFile;
        } else {
            file = stringCursor;
            strcpy(file, node->soundFile);
            stringCursor += strlen(file) + 1;
        }
        node->permanentSoundFile = file;

        Com_AddSoundAlias(node, &table[i], currentName, file, subtitle, bank);
        i++;
    }

    com_soundAliasGlob.aliases[bank] = table;
    com_soundAliasGlob.count[bank] = count;
    /* Retail stores the product and then the sum back to the table on each
     * byte (0x00437a40..0x00437a57). */
    com_soundAliasGlob.checksum[bank] = count * stringBytes;
    for (i = 0; i < stringBytes; i++) {
        com_soundAliasGlob.checksum[bank] *= SOUND_ALIAS_CHECKSUM_MULTIPLIER;
        com_soundAliasGlob.checksum[bank] += stringBase[i];
    }
}
