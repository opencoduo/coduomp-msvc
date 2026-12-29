#include "filesystem.h"


#include <ctype.h>

/* Source: CoDUOMP.exe 0x0042c990..0x0042c9e5.
 * Name and signature: exact same-module Mac symbol FS_HashFileName. The
 * original passes sign-extended name bytes to the locale-aware CRT tolower,
 * normalizes backslashes, and ignores the extension beginning at the first
 * period. The signed shifts reproduce the x86 SAR hash mixing. */
long FS_HashFileName(const char *fname, int hashSize)
{
    int i;
    long hash;
    int letter;

    hash = 0;
    i = 0;
    while (fname[i] != '\0') {
        letter = tolower(fname[i]);
        if (letter == '.')
            break;
        if (letter == '\\')
            letter = '/';
        hash += letter * (i + 119);
        i++;
    }
    hash = (((hash >> 10) ^ hash) >> 10) ^ hash;
    hash &= (hashSize - 1);
    return hash;
}
