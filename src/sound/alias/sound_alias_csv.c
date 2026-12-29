#include <stdint.h>
#include <string.h>

#include "sound_alias_private.h"

enum {
    SOUND_ALIAS_MAX_CSV_COLUMNS = 256
};

/* CoDUOMP.exe 0x00437220..0x004375c1 and coduo_lnxded
 * 0x0806d851..0x0806dae7; canonical name confirmed by the supporting Mac
 * engine symbol. The source name precedes the CSV path: coduo_lnxded reads
 * the path from its second argument (0x0806d861) and Windows evaluates the
 * path before pushing the source name (0x0043812c). Built with /GS (units.mk). */
int32_t
Com_LoadSoundAliasFile(const char *sourceName, const char *csvPath,
                       int32_t count, qboolean defaultLoadspec)
{
    void *fileBuffer;
    char *parseCursor;
    char *token;
    int32_t columnMap[SOUND_ALIAS_MAX_CSV_COLUMNS];
    uint8_t seenColumns[SND_ALIAS_FIELD_COUNT];
    snd_alias_parse_node_t parseNode;
    int32_t result;
    int columnCount;
    int column;
    qboolean hasNameColumn;
    qboolean hasFileColumn;

    if (FS_ReadFile(csvPath, &fileBuffer) < 0) {
        return count;
    }

    Com_BeginParseSession(csvPath);
    Com_SetCSV(qtrue);
    parseCursor = fileBuffer;
    columnCount = 0;

    while (1) {
        token = Com_Parse(&parseCursor);
        if (parseCursor == NULL) {
            Com_EndParseSession();
            result = count;
            return result;
        }

        if (token[0] != '\0' && token[0] != '#') {
            if (columnCount == 0) {
                hasNameColumn = qfalse;
                hasFileColumn = qfalse;

                do {
                    columnMap[columnCount] =
                        SND_ALIAS_FIELD_UNKNOWN;

                    for (column = SND_ALIAS_FIELD_NAME;
                         column < SND_ALIAS_FIELD_COUNT;
                         column++) {
                        if (Q_stricmp(soundAliasFieldNames[column],
                                      token) == 0) {
                            columnMap[columnCount] = column;
                            if (column == SND_ALIAS_FIELD_NAME) {
                                hasNameColumn = qtrue;
                            } else if (column ==
                                       SND_ALIAS_FIELD_FILE) {
                                hasFileColumn = qtrue;
                            }
                            break;
                        }
                    }

                    columnCount++;
                    if (columnCount == SOUND_ALIAS_MAX_CSV_COLUMNS ||
                        parseCursor == NULL || parseCursor[0] == '\n') {
                        break;
                    }

                    token = Com_ParseOnLine(&parseCursor);
                } while (1);

                if (!hasNameColumn || !hasFileColumn) {
                    Com_Error(ERR_DROP,
                              "\x15" "Sound alias file %s: missing 'name' "
                                     "and/or 'file' columns\n",
                              com_soundAliasGlob.currentFile);
                }
            } else {
                memset(seenColumns, 0, sizeof(seenColumns));
                Com_LoadSoundAliasDefaults(&parseNode, defaultLoadspec);

                column = 0;
                while (1) {
                    if (token[0] != '\0') {
                        Com_LoadSoundAliasField(sourceName, token,
                                                  columnMap[column], seenColumns,
                                                  &parseNode);
                    }

                    column++;
                    if (column == columnCount) {
                        break;
                    }

                    token = Com_ParseOnLine(&parseCursor);
                }

                if (seenColumns[SND_ALIAS_FIELD_NAME] == 0 ||
                    seenColumns[SND_ALIAS_FIELD_FILE] == 0) {
                    Com_Error(ERR_DROP,
                              "\x15" "Sound alias file %s: alias entry missing name "
                                     "and/or file\n",
                              com_soundAliasGlob.currentFile);
                }

                if (parseNode.matchesLoadSpecification != 0) {
                    Com_FinishBuildingSoundAlias(&parseNode);
                    Com_AddBuildSoundAlias(&parseNode);
                    count++;
                }
            }

            Com_SkipRestOfLine(&parseCursor);
        } else {
            Com_SkipRestOfLine(&parseCursor);
        }
    }
}

/* CoDUOMP.exe 0x004375d0..0x00437777 and coduo_lnxded
 * 0x0806dae7..0x0806dcf2; canonical name confirmed by the supporting Mac
 * engine symbol. The merge appends through a pointer to the last link and
 * reuses the head parameter as the merged list (0x00437640..0x0043764e).
 * coduo_lnxded keeps the split index and the comparison in one local
 * (ebp-0x18) and the right half and its sorted list in another (ebp-0x8). */
snd_alias_parse_node_t *
Com_SortTempSoundAliases_r(snd_alias_parse_node_t *head,
                            int32_t *count)
{
    int32_t leftCount;
    int32_t rightCount;
    int i;
    snd_alias_parse_node_t *left;
    snd_alias_parse_node_t *right;
    snd_alias_parse_node_t **tail;

    if (*count == 1) {
        head->next = 0;
        return head;
    }

    leftCount = *count / 2;
    rightCount = *count - leftCount;
    right = head;
    for (i = 0; i < leftCount; i++) {
        right = right->next;
    }

    left = Com_SortTempSoundAliases_r(head, &leftCount);
    right = Com_SortTempSoundAliases_r(right, &rightCount);
    *count = 0;
    head = 0;
    tail = &head;

    while (leftCount != 0 && rightCount != 0) {
        i = Q_stricmp(left->aliasName, right->aliasName);
        if (i == 0) {
            i = left->sequence - right->sequence;
            if (i == 0) {
                i = Q_stricmp(left->sourceFile, right->sourceFile);
                if (i == 0) {
                    Com_Error(ERR_DROP,
                              "\x15" "sound alias file %s: duplicate "
                                     "alias '%s'\n",
                              left->sourceFile, left->aliasName);
                } else {
                    if (i < 0) {
                        left = left->next;
                        leftCount--;
                    } else {
                        right = right->next;
                        rightCount--;
                    }
                    continue;
                }
            }
        }

        if (i < 0) {
            *tail = left;
            left = left->next;
            leftCount--;
        } else {
            *tail = right;
            right = right->next;
            rightCount--;
        }
        (*count)++;
        tail = &(*tail)->next;
    }

    if (leftCount != 0) {
        *tail = left;
        *count += leftCount;
    } else {
        *tail = right;
        *count += rightCount;
    }
    return head;
}
