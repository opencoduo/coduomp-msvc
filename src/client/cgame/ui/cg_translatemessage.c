// Source: uo_cgame_mp_x86.dll 0x3002d850..0x3002da84

#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <string.h>

/*
 * CG_TranslateMessage — localize text, then replace the first
 * "[{command}]" marker with "[bound keys]" in a two-slot result buffer.
 * The scan index runs on from the opening marker to the closing marker and
 * then to the end of the text; the three copies are inlined Q_strncpyz.
 */
const char *CG_TranslateMessage(const char *src, const char *keyOrFormat)
{
    char command[MAX_STRING_CHARS];
    const char *text;
    const char *open;
    const char *close;
    char *keys;
    int keyLength;
    char *buffer;
    int i;
    char c;
    char next;

    text = trap_SE_LocalizeMessage(src, keyOrFormat);

    /* Both scans repeat the loop's text[i] test first in the body, as the Mac
     * build does (0x383cc, 0x38454). c2 removes that test after its first loop
     * pass, so neither head keeps the alignment flag; retail pads neither
     * (0x3002d889, 0x3002d8fd). The lookahead byte stays in CL. */
    open = NULL;
    for (i = 0; text[i]; i++) {
        c = text[i];
        if (!c) {
            break;
        }
        next = text[i + 1];
        if (!next || !text[i + 2] || !text[i + 3] || !text[i + 4]) {
            break;
        }
        if (c == '[' && next == '{') {
            open = &text[i];
            break;
        }
    }
    if (!open) {
        return text;
    }

    close = NULL;
    for (; text[i]; i++) {
        c = text[i];
        if (!c || !text[i + 1]) {
            break;
        }
        if (c == '}' && text[i + 1] == ']') {
            close = &text[i];
            break;
        }
    }
    if (!close) {
        return text;
    }

    Q_strncpyz(command, open + 2, close - open - 1);
    Controls_GetConfig();
    if (!GetKeyBindingLocalizedString(command, &keys)) {
        return text;
    }

    keyLength = strlen(keys);
    buffer = cg_translateMessageBuffers[cg_translateMessageBufferIndex ^= 1];

    for (; text[i]; i++) {
    }
    /* The rebuilt text keeps '[' and ']' while dropping only "{command}". */
    if (keyLength + i - (close - open) >= MAX_STRING_CHARS) {
        Com_Printf("String too long to add key binding: %s\n", text);
        return text;
    }

    /* The copies advance buffer in place, as the Mac build does (0x38540..0x3858c);
     * the last size is measured back from the start of the toggled slot. */
    Q_strncpyz(buffer, text, open - text + 2);
    buffer += open - text + 1;
    Q_strncpyz(buffer, keys, keyLength + 1);
    buffer += keyLength;
    Q_strncpyz(buffer, close + 1, MAX_STRING_CHARS - (buffer - cg_translateMessageBuffers[cg_translateMessageBufferIndex]));
    return cg_translateMessageBuffers[cg_translateMessageBufferIndex];
}
