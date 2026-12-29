#include "bg_animation.h"

#include <string.h>

/*
 * Original Windows bodies: cgame 0x300014a0, game 0x20001490. Linux game RVA
 * 0x00019e29 agrees, including its strict `used + strlen + 1 < bufferSize`
 * test. Keep the original 32-bit unsigned addition on wider hosts.
 */
char *BG_CopyStringIntoBuffer(const char *text, char *buffer,
                              uint32_t bufferSize, int32_t *used)
{
    const uint32_t textLength = (uint32_t)strlen(text);
    const uint32_t nextUsed = (uint32_t)*used + textLength + UINT32_C(1);
    uint32_t copiedBytes;
    char *out;

    if (nextUsed >= bufferSize) {
        BG_AnimParseError("BG_CopyStringIntoBuffer: out of buffer space");
    }

    out = &buffer[*used];
    strcpy(out, text);
    copiedBytes = (uint32_t)strlen(text) + UINT32_C(1);
    *used = (int32_t)((uint32_t)*used + copiedBytes);
    return out;
}
