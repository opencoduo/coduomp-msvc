#include "ui_runtime.h"

#include "qcommon/q_string.h"

#include <stddef.h>

/*
 * The three standalone keyword-hash primitives are instruction-identical
 * between the original Windows client modules, apart from image addresses:
 *
 *   uo_cgame_mp_x86.dll  0x30058e40, 0x30058e90, 0x30058eb0
 *   uo_ui_mp_x86.dll     0x4001a9b0, 0x4001aa00, 0x4001aa20
 *
 * Their canonical keywordHash_t interface belongs to the item parser.  Menu
 * setup and parsing use the layout-compatible menuKeywordHash_t record.
 */

/* Q3 ui_shared.c shape: an indexed loop whose weight is 119 + i, with the
 * case-folding and plain products in separate arms (0x30058e40 keeps an
 * IMUL in each arm), then the two signed 10-bit folds. */
int KeywordHash_Key(const char *keyword)
{
    int hash, i, c;

    hash = 0;
    for (i = 0; keyword[i] != '\0'; i++) {
        /* 0x30058e50 widens the character once and compares the int. */
        c = keyword[i];
        if (Q_isupper(c))
            hash += (c + ('a' - 'A')) * (119 + i);
        else
            hash += c * (119 + i);
    }
    hash = ((((hash >> 10) ^ hash) >> 10) ^ hash) & (KEYWORDHASH_SIZE - 1);
    return hash;
}

void KeywordHash_Add(keywordHash_t **table, keywordHash_t *key)
{
    int hash;

    hash = KeywordHash_Key(key->keyword);
    key->next = table[hash];
    table[hash] = key;
}

keywordHash_t *KeywordHash_Find(keywordHash_t *const *table, const char *keyword)
{
    keywordHash_t *key;
    int hash;

    hash = KeywordHash_Key(keyword);
    for (key = table[hash]; key; key = key->next) {
        if (!Q_stricmp(key->keyword, keyword))
            return key;
    }
    return NULL;
}
