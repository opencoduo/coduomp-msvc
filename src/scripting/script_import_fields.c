#include "script_import_fields.h"
#include "script_runtime_host.h"
#include "script_string.h"
#include "script_temp_memory.h"
#include "qcommon/com_sprintf.h"

#include <stdio.h>
#include <ctype.h>
#include <string.h>

enum {
    SCRIPT_FIELD_TYPE_STRING = 1,
    SCRIPT_FIELD_TYPE_FLOAT = 4,
    SCRIPT_FIELD_TYPE_INT = 5,
    SCRIPT_FIELD_OFFSET_SIZE = sizeof(uint16_t),
    SCRIPT_FIELD_TYPE_SIZE = sizeof(int8_t),
    SCRIPT_FIELD_VALUE_SIZE =
        SCRIPT_FIELD_OFFSET_SIZE + SCRIPT_FIELD_TYPE_SIZE,
    SCRIPT_FIELD_NOT_FOUND = 0,
    SCRIPT_FIELD_QPATH_SIZE = MAX_QPATH,
    SCRIPT_FIELD_STREAM_TERMINATOR_SIZE = 1
};

/* Source: CoDUOMP.exe 0x00487cc0..0x00487d19 and coduo_lnxded
 * 0x080aa19a..0x080aa221.  The original lookup is case-insensitive on both
 * targets.  Field records are a packed byte stream: a NUL-terminated
 * lowercase name, an unaligned uint16_t field offset, and a signed byte field
 * type. */
uint16_t Scr_FindField(const char *name, int32_t *type)
{
    const char *pos;
    int len;
    uint16_t offset;

    for (pos = (const char *)scrVarGlob.importFieldBuffer; *pos; pos += len + SCRIPT_FIELD_VALUE_SIZE) {
        len = strlen(pos) + 1;
        if (!SCRIPT_STRICMP(name, pos)) {
            pos += len;
            offset = *(const uint16_t *)pos;
            *type = pos[SCRIPT_FIELD_OFFSET_SIZE];
            return offset;
        }
    }

    return SCRIPT_FIELD_NOT_FOUND;
}

/* Source: CoDUOMP.exe 0x00487d20..0x00487ffb and coduo_lnxded
 * 0x080aa222..0x080aa499. Each record is allocated without its stream
 * terminator; the terminator byte written after it is overwritten by the next
 * record and finally by Scr_AddFields. Errors are formatted with va() and
 * passed as the Com_Error format (retail form). */
static void Scr_AddFieldsForFile(const char *filename)
{
    int f;
    int len;
    char *sourceBuffer;
    char *data_p;
    char *token;
    int type;
    int i;
    uint16_t canonicalStr;
    char *pos;
    int tempType;

    len = FS_FOpenFileByMode(filename, &f, FS_READ);
    if (len < 0) {
        Com_Error(ERR_DROP, va("\x15" "cannot find '%s'", filename));
    }

    sourceBuffer = (char *)Hunk_AllocateTempMemoryHighInternal(len + 1);
    FS_Read(sourceBuffer, len, f);
    sourceBuffer[len] = 0;
    FS_FCloseFile(f);
    data_p = sourceBuffer;
    Com_BeginParseSession("Scr_AddFields");
    for (;;) {
        token = Com_Parse(&data_p);
        if (!data_p) {
            break;
        }

        if (!strcmp(token, "float")) {
            type = SCRIPT_FIELD_TYPE_FLOAT;
        } else if (!strcmp(token, "int")) {
            type = SCRIPT_FIELD_TYPE_INT;
        } else if (!strcmp(token, "string")) {
            type = SCRIPT_FIELD_TYPE_STRING;
        } else {
            Com_Error(ERR_DROP, va("\x15" "unknown type '%s' in '%s'", token, filename));
            return;
        }

        token = Com_Parse(&data_p);
        if (!data_p) {
            Com_Error(ERR_DROP, va("\x15" "missing field name in '%s'", filename));
        }

        /* coduo_lnxded 0x080aa39c: the length includes the terminator and
         * the lowercase loop starts at len - 1. */
        len = strlen(token) + 1;
        for (i = len - 1; i >= 0; --i) {
            token[i] = tolower(token[i]);
        }

        canonicalStr = SL_FindCanonicalString(token);
        if (!canonicalStr) {
            continue;
        }

        if (Scr_FindField(token, &tempType)) {
            Com_Error(ERR_DROP, "\x15" "duplicate key '%s' in '%s'", token, filename);
        }

        pos = (char *)TempMalloc(len + SCRIPT_FIELD_VALUE_SIZE);
        strcpy(pos, token);
        pos += len;
        *(uint16_t *)pos = canonicalStr;
        pos += SCRIPT_FIELD_OFFSET_SIZE;
        *pos = type;
        ++pos;
        *pos = 0;
    }

    Com_EndParseSession();
    Hunk_ClearTempMemoryHigh();
}

/* Source: CoDUOMP.exe 0x00488000..0x00488115 and coduo_lnxded
 * 0x080aa49a..0x080aa557. Retail formats each path with sprintf into the
 * MAX_QPATH buffer. */
void Scr_AddFields(const char *path, const char *extension)
{
    char **files;
    int numFiles;
    int i;
    char s[SCRIPT_FIELD_QPATH_SIZE];

    files = FS_ListFiles(path, extension, &numFiles);
    TempMemoryReset();
    scrVarGlob.importFieldBuffer = (uint8_t *)SCRIPT_HUNK_ALLOC_LOW(0);
    *scrVarGlob.importFieldBuffer = 0;
    for (i = 0; i < numFiles; ++i) {
        sprintf(s, "%s/%s", path, files[i]);
        Scr_AddFieldsForFile(s);
    }

    if (files) {
        FS_FreeFileList(files);
    }

    *(char *)TempMalloc(SCRIPT_FIELD_STREAM_TERMINATOR_SIZE) = 0;
    SCRIPT_HUNK_COMMIT_TEMP();
}

/* Built with /GS: retail char-buffer functions in this unit check __security_cookie. */
