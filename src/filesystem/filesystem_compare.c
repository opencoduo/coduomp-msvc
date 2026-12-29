#ifndef FILESYSTEM_COMPARE_C_DECLS
#define FILESYSTEM_COMPARE_C_DECLS
#include "filesystem.h"

#include "filesystem_services.h"
#include "qcommon/q_string.h"

#include <stdlib.h>
#include <string.h>

enum {
    FS_CASE_COMPARE_LIMIT = 99999
};

#endif /* FILESYSTEM_COMPARE_C_DECLS */

#if !defined(FILESYSTEM_COMPARE_C_PIECE) || FILESYSTEM_COMPARE_C_PIECE == 1
/* Source: CoDUOMP.exe 0x0042d440..0x0042d491.
 * Name: exact same-module Mac symbol FS_FilenameCompare. ASCII case is
 * ignored, and slash, backslash, and colon are equivalent path separators. The
 * case test calls Q_islower as the Mac body does (inlined; same code). */
int32_t FS_FilenameCompare(const char *left, const char *right)
{
    for (;;) {
        int32_t leftCharacter = (int8_t)*left++;
        int32_t rightCharacter = (int8_t)*right++;

        if (Q_islower(leftCharacter))
            leftCharacter -= 'a' - 'A';
        if (Q_islower(rightCharacter))
            rightCharacter -= 'a' - 'A';

        if (leftCharacter == '\\' || leftCharacter == ':')
            leftCharacter = '/';
        if (rightCharacter == '\\' || rightCharacter == ':')
            rightCharacter = '/';

        if (leftCharacter != rightCharacter)
            return -1;
        if (leftCharacter == '\0')
            return 0;
    }
}

/* Source: CoDUOMP.exe 0x0042d4a0..0x0042d63d.
 * Evidence: repaired executable-gap record.
 * Role name: exact diagnostic strings identify FS_FileCompare. */
qboolean FS_FileCompare(const char *s1, const char *s2)
{
    FILE *f1, *f2;
    int len1, len2, pos;
    unsigned char *b1, *b2, *p1, *p2;

    f1 = fopen(s1, "rb");
    if (!f1) {
        Com_Error(ERR_FATAL, "\x15" "FS_FileCompare: %s does not exist\n", s1);
    }

    f2 = fopen(s2, "rb");
    if (!f2) {
        fclose(f1);
        return qfalse;
    }

    pos = ftell(f1);
    fseek(f1, 0, SEEK_END);
    len1 = ftell(f1);
    fseek(f1, pos, SEEK_SET);

    pos = ftell(f2);
    fseek(f2, 0, SEEK_END);
    len2 = ftell(f2);
    fseek(f2, pos, SEEK_SET);

    if (len1 != len2) {
        fclose(f1);
        fclose(f2);
        return qfalse;
    }

    b1 = Z_MallocInternal(len1);
    if (fread(b1, 1, len1, f1) != len1) {
        Com_Error(ERR_FATAL, "\x15" "Short read in FS_FileCompare()\n");
    }
    fclose(f1);

    b2 = Z_MallocInternal(len2);
    if (fread(b2, 1, len2, f2) != len2) {
        Com_Error(ERR_FATAL, "\x15" "Short read in FS_FileCompare()\n");
    }
    fclose(f2);

    /* coduo_lnxded 0x0806189c walks two byte cursors beside the count. */
    p1 = b1;
    p2 = b2;
    for (pos = 0; pos < len1; pos++, p1++, p2++) {
        if (*p1 != *p2) {
            free(b1);
            free(b2);
            return qfalse;
        }
    }
    free(b1);
    free(b2);
    return qtrue;
}

/* Source: CoDUOMP.exe 0x0042d640..0x0042d6ac.
 * Name: exact same-module Mac symbol FS_ShiftedStrStr. */
const char *FS_ShiftedStrStr(const char *string, const char *substring,
                             int shift)
{
    char buf[MAX_OSPATH];
    int i;

    for (i = 0; substring[i]; i++) {
        buf[i] = substring[i] + shift;
    }
    buf[i] = '\0';
    return strstr(string, buf);
}

/* Source: CoDUOMP.exe 0x0042d6b0..0x0042d6e1.
 * Name: exact same-module Mac symbol FS_GetExtensionSubString. */
const char *FS_GetExtensionSubString(const char *path)
{
    const char *extension = "";

    for (; *path != '\0'; ++path) {
        if (*path == '.')
            extension = path + 1;
        else if (*path == '/' || *path == '\\')
            extension = "";
    }

    return extension;
}

/* Source: CoDUOMP.exe 0x0042d6f0..0x0042d758.
 * Name: exact same-module Mac symbol FS_PureIgnoresExtension. */
qboolean FS_PureIgnoresExtension(const char *extension)
{
    if (*extension == '.')
        ++extension;

    if (stricmp(extension, "cfg") == 0)
        return qtrue;
    if (Q_stricmp(extension, "menu") == 0)
        return qtrue;
    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (Q_stricmp(extension, ".dm_NETWORK_PROTOCOL_VERSION") == 0)
        return qtrue;
    if (Q_stricmp(extension, "dat") == 0)
        return qtrue;
    return qfalse;
}
#endif

#if !defined(FILESYSTEM_COMPARE_C_PIECE) || FILESYSTEM_COMPARE_C_PIECE == 2
/* Retained original bodies:
 *   CoDUOMP.exe  0x0043f8d0..0x0043f923
 *   coduo_lnxded 0x08075080..0x080750d6
 * and direct
 * Linux disassembly. Name and signature: exact same-module Mac symbol
 * FS_ShiftStr. Both bodies call strlen once, add the low byte of shift to each
 * source byte, terminate the shared static result, and return it. The Linux
 * destination is 0x0826bd40; the next separately referenced BSS object begins
 * at 0x0826c240, disproving the former recovery's unsupported 256-byte bound
 * and accommodating the retained 1024-byte allocation. The original performs
 * no bounds check; callers must keep text within that result buffer. */
const char *FS_ShiftStr(const char *text, int32_t shift)
{
    /* Quake 3 FS_ShiftStr's static result buffer: files_tail region 1 at 0x0099afa0; the next separately
     * referenced object begins at 0x0099b3a0, so it spans 1024 bytes. */
    static char buf[MAX_STRING_CHARS];
    const int32_t length = (int32_t)strlen(text);
    int32_t index;

    for (index = 0; index < length; ++index)
        buf[index] = (char)(text[index] + shift);

    buf[index] = '\0';
    return buf;
}
#endif
