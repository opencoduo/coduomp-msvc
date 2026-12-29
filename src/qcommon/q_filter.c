#include "q_string.h"


#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>


enum {
    COM_FILTER_CHUNK_SIZE = 1024
};

/*
 * Complete common wildcard-filter subsystem.  The Windows client and Linux
 * dedicated server retain the same control flow and byte-width operations:
 *
 *                            CoDUOMP.exe          coduo_lnxded
 * Com_StringContains         0x004350f0           0x0806b538
 * Com_Filter                 0x004351b0           0x0806b606
 * Com_FilterPath             0x004353d0           0x0806b926
 *
 * Com_StringContains passes the sign-extended byte straight to the CRT
 * toupper (0x00435154).  Com_FilterPath uses two 64-byte buffers, normalizes
 * '\\' and ':' to '/', and truncates both inputs at MAX_QPATH - 1.  Com_Filter
 * and Com_FilterPath carry a /GS cookie (units.mk).
 */

const char *Com_StringContains(const char *haystack, const char *needle,
                               qboolean caseSensitive)
{
    const int32_t maximumOffset =
        (int32_t)strlen(haystack) - (int32_t)strlen(needle);
    int32_t offset;

    for (offset = 0; offset <= maximumOffset;
         ++offset, ++haystack) {
        int32_t index;

        for (index = 0; needle[index] != '\0'; ++index) {
            if (caseSensitive != qfalse) {
                if (haystack[index] != needle[index]) {
                    break;
                }
            } else if (toupper(haystack[index]) != toupper(needle[index])) {
                break;
            }
        }
        if (needle[index] == '\0') {
            return haystack;
        }
    }

    return NULL;
}

qboolean Com_Filter(const char *filter, const char *name,
                    qboolean caseSensitive)
{
    char buf[COM_FILTER_CHUNK_SIZE];
    const char *ptr;
    int32_t i;
    qboolean found;

    while (*filter) {
        if (*filter == '*') {
            filter++;
            for (i = 0; *filter; i++) {
                if (*filter == '*' || *filter == '?')
                    break;
                buf[i] = *filter;
                filter++;
            }
            buf[i] = '\0';
            if (strlen(buf)) {
                ptr = Com_StringContains(name, buf, caseSensitive);
                if (!ptr)
                    return qfalse;
                name = ptr + strlen(buf);
            }
        } else if (*filter == '?') {
            filter++;
            name++;
        } else if (*filter == '[' && *(filter + 1) == '[') {
            filter++;
        } else if (*filter == '[') {
            filter++;
            found = qfalse;
            while (*filter && !found) {
                if (*filter == ']' && *(filter + 1) != ']')
                    break;
                if (*(filter + 1) == '-' && *(filter + 2) && (*(filter + 2) != ']' || *(filter + 3) == ']')) {
                    if (caseSensitive) {
                        if (*name >= *filter && *name <= *(filter + 2))
                            found = qtrue;
                    } else {
                        if (toupper(*name) >= toupper(*filter) &&
                            toupper(*name) <= toupper(*(filter + 2)))
                            found = qtrue;
                    }
                    filter += 3;
                } else {
                    if (caseSensitive) {
                        if (*filter == *name)
                            found = qtrue;
                    } else {
                        if (toupper(*filter) == toupper(*name))
                            found = qtrue;
                    }
                    filter++;
                }
            }
            if (!found)
                return qfalse;
            while (*filter) {
                if (*filter == ']' && *(filter + 1) != ']')
                    break;
                filter++;
            }
            filter++;
            name++;
        } else {
            if (caseSensitive) {
                if (*filter != *name)
                    return qfalse;
            } else {
                if (toupper(*filter) != toupper(*name))
                    return qfalse;
            }
            filter++;
            name++;
        }
    }
    return qtrue;
}

qboolean Com_FilterPath(const char *filter, const char *name,
                        qboolean caseSensitive)
{
    int i;
    char new_filter[MAX_QPATH];
    char new_name[MAX_QPATH];

    for (i = 0; i < MAX_QPATH - 1 && filter[i]; i++) {
        if (filter[i] == '\\' || filter[i] == ':')
            new_filter[i] = '/';
        else
            new_filter[i] = filter[i];
    }
    new_filter[i] = '\0';
    for (i = 0; i < MAX_QPATH - 1 && name[i]; i++) {
        if (name[i] == '\\' || name[i] == ':')
            new_name[i] = '/';
        else
            new_name[i] = name[i];
    }
    new_name[i] = '\0';
    return Com_Filter(new_filter, new_name, caseSensitive);
}
