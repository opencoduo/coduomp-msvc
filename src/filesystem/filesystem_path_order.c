#ifndef FILESYSTEM_PATH_ORDER_C_DECLS
#define FILESYSTEM_PATH_ORDER_C_DECLS
#include "filesystem.h"
#include "filesystem_services.h"

#include "qcommon/q_string.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

enum {
    FS_LOCALIZED_PAK_PREFIX_LENGTH = 10,
    FS_LANGUAGE_NAME_SIZE = 64
};
#endif /* FILESYSTEM_PATH_ORDER_C_DECLS */

#if !defined(FILESYSTEM_PATH_ORDER_C_PIECE) || FILESYSTEM_PATH_ORDER_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0042cb00..0x0042cb1c.
 * Name: exact same-module Mac symbol FS_ReplaceSeparators. This converts an
 * assembled host path to the separator native to the target filesystem. */
void FS_ReplaceSeparators(char *path)
{
    for (; *path != '\0'; ++path) {
        if (*path == '/' || *path == '\\')
            *path = FS_HOST_PATH_SEPARATOR;
    }
}
#endif

#if !defined(FILESYSTEM_PATH_ORDER_C_PIECE) || FILESYSTEM_PATH_ORDER_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0042f470..0x0042f48c.
 * Evidence: repaired executable-gap boundary; exact same-module Mac symbol
 * FS_ConvertPath. This distinct helper canonicalizes Quake paths to '/'. */
void FS_ConvertPath(char *path)
{
    for (; *path != '\0'; ++path) {
        if (*path == '\\' || *path == ':')
            *path = '/';
    }
}

/* The authoritative clients and Linux dedicated server fold the same signed
 * byte domain and normalize backslash/colon identically, but return opposite
 * ordering polarity. Their callers compensate by reversing argument order;
 * retain complete target bodies so the public contracts do not drift. The case
 * test calls Q_islower as the Mac FS_PathCmp does (inlined; same code). */
int32_t FS_PathCmp(const char *left, const char *right)
{
    for (;;) {
        int32_t rightCharacter = (int8_t)*right++;
        int32_t leftCharacter = (int8_t)*left++;

        if (Q_islower(rightCharacter))
            rightCharacter -= 'a' - 'A';
        if (Q_islower(leftCharacter))
            leftCharacter -= 'a' - 'A';
        if (rightCharacter == '\\' || rightCharacter == ':')
            rightCharacter = '/';
        if (leftCharacter == '\\' || leftCharacter == ':')
            leftCharacter = '/';

        if (rightCharacter < leftCharacter)
            return -1;
        if (rightCharacter > leftCharacter)
            return 1;
        if (rightCharacter == '\0')
            return 0;
    }
}

/* Source: CoDUOMP.exe 0x0042f4f0..0x0042f599.
 * Name and signature: exact same-module Mac symbol FS_SortFileList. Both
 * targets perform the same stable insertion sort; only the call order needed
 * to consume their opposite FS_PathCmp contracts differs. */
void FS_SortFileList(char **list, int32_t count)
{
    int32_t sortedCount;
    int32_t inputIndex;
    char **const sortedList =
        Z_MallocInternal(((size_t)count + 1u) * sizeof(*sortedList));
    sortedList[0] = NULL;

    sortedCount = 0;
    for (inputIndex = 0; inputIndex < count; ++inputIndex) {
        int32_t insertIndex = 0;
        int32_t shiftIndex;
        while (insertIndex < sortedCount &&
               FS_PathCmp(sortedList[insertIndex],
                          list[inputIndex]) >= 0) {
            ++insertIndex;
        }
        for (shiftIndex = sortedCount;
             shiftIndex > insertIndex; --shiftIndex) {
            sortedList[shiftIndex] = sortedList[shiftIndex - 1];
        }
        sortedList[insertIndex] = list[inputIndex];
        ++sortedCount;
    }

    Com_Memcpy(list, sortedList, (size_t)count * sizeof(*list));
    Z_FreeInternal(sortedList);
}
#endif

#if !defined(FILESYSTEM_PATH_ORDER_C_PIECE) || FILESYSTEM_PATH_ORDER_C_PIECE == 3
/* Source: CoDUOMP.exe 0x009677c8..0x00967847, the files unit's region-1 static.
 * PakFileLanguage alternates between these two 64-byte return buffers so the
 * pak comparator can retain both language-name results at once. */
static char fs_languageNameBuffers[2][FS_LANGUAGE_NAME_SIZE];

/* Source: CoDUOMP.exe 0x0042f780..0x0042f812.
 * Name and alternating-buffer contract: exact same-module Mac symbol
 * PakFileLanguage. */
char *PakFileLanguage(const char *text)
{
    int32_t index;
    fs_languageNameBufferIndex ^= 1;

    if (strlen(text) < FS_LOCALIZED_PAK_PREFIX_LENGTH) {
        fs_languageNameBuffers[fs_languageNameBufferIndex][0] = '\0';
    } else {
        memset(fs_languageNameBuffers[fs_languageNameBufferIndex], 0, FS_LANGUAGE_NAME_SIZE);
        index = FS_LOCALIZED_PAK_PREFIX_LENGTH;
        while (index < FS_LANGUAGE_NAME_SIZE &&
               text[index] != '\0' &&
               isalpha(text[index])) {
            fs_languageNameBuffers[fs_languageNameBufferIndex][index - FS_LOCALIZED_PAK_PREFIX_LENGTH] = text[index];
            ++index;
        }
    }
    return fs_languageNameBuffers[fs_languageNameBufferIndex];
}

/* Source: CoDUOMP.exe 0x0042f820..0x0042f927.
 * Name and qsort signature: exact same-module Mac symbol paksort. English
 * localized archives precede other languages; the final call order consumes
 * the target-specific FS_PathCmp polarity. */
int32_t paksort(const void *leftEntry, const void *rightEntry)
{
    char *const leftPath = *(char *const *)leftEntry;
    char *const rightPath = *(char *const *)rightEntry;

    if (Q_strncmp(leftPath, "          ", FS_LOCALIZED_PAK_PREFIX_LENGTH) == 0 &&
        Q_strncmp(rightPath, "          ", FS_LOCALIZED_PAK_PREFIX_LENGTH) == 0) {
        const char *const leftLanguage = PakFileLanguage(leftPath);
        const char *const rightLanguage = PakFileLanguage(rightPath);

        if (Q_stricmp(leftLanguage, "english") == 0) {
            if (Q_stricmp(rightLanguage, "english") != 0)
                return -1;
        } else if (Q_stricmp(rightLanguage, "english") == 0) {
            return 1;
        }
    }

    return FS_PathCmp(rightPath, leftPath);
}
#endif
