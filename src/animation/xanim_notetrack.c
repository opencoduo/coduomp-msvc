#include "xanim.h"

/*
 * The authoritative Windows and Linux bodies perform the same notetrack
 * search and return the selected eight-byte row index as an unsigned word:
 *
 *   CoDUOMP.exe   0x00498450..0x004984af
 *   coduo_lnxded  0x080bba7e..0x080bbb04
 *
 * Linux 0x080bbaff and Mac PEF 0x000eee48 explicitly zero-extend the low
 * 16 bits. All seven Windows callers consume only AX, so the upper EAX bits
 * left by the Win32 body are outside the return contract.
 */
uint16_t XAnimGetNextNotifyTime(XAnimEntry *entry, XAnimInfo *node,
                                float time)
{
    xanim_notetrack_t *best;
    xanim_notetrack_t *cursor;
    float bestTime;
    float notifyTime;

    (void)node;

    /* Retail 0x49845e keeps the table base in ESI and best in EDX: the base
     * is read again in the return expression rather than held in a local. */
    best = NULL;
    bestTime = 2.0f;
    for (cursor = entry->payload.leafAsset->data.xanimParts->noteTracks; cursor->nameHandle; ++cursor) {
        notifyTime = cursor->time;
        if (notifyTime < time) {
            continue;
        }
        if (notifyTime < bestTime) {
            best = cursor;
            bestTime = notifyTime;
        }
    }

    /* 0x004984a4: retail forms the index without a NULL test; with no
     * later notetrack the subtraction starts from a NULL pointer. */
    return (uint16_t)(best - entry->payload.leafAsset->data.xanimParts->noteTracks);
}
