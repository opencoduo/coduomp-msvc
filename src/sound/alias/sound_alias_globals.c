#include "sound_alias.h"

/* Each engine binary links one private copy of the original sound-alias
 * runtime state. The Windows client and Linux dedicated server agree on the
 * three bank slots and 256 hash buckets; the fourth byte after the active
 * flags is alignment padding, not another bank.
 *
 * The state is file-static to the retail com_soundalias unit: it lies in the
 * per-unit uninitialized .bss region (0x009678a0..0x00968610, between the hunk
 * unit's data and the next unit's), where this C unit's non-static tentative
 * definitions would have been COMMON. With external linkage the stores through
 * the alias parse nodes in Com_MakeSoundAliasesPermanent may alias the build
 * list head, so c2 cannot keep it the way retail does (0x004377bd). The unit
 * includes this file first so the definition precedes every user. The current
 * file, localized source and per-bank checksums are members (see
 * soundAliasGlob_t); the checksum's two retail uses are Com_MakeSoundAliasesPermanent
 * 0x00437a23 and Com_SoundAliasChecksum 0x004385b0. */
static soundAliasGlob_t com_soundAliasGlob;                   /* 0x009678a0 */

/* The two name tables open the unit, field names first: retail
 * .data 0x005c5158 then 0x005c51a4, and their literals are the first-appearing
 * strings of the com_soundalias run (0x00597db4..0x00597ea4, above the
 * Com_SoundList_f literals). */
/* Original Windows 19-entry field-name table at 0x005c5158, shared by CSV
 * loading and the developer localization rewrite path. */
const char *soundAliasFieldNames
    [SND_ALIAS_FIELD_COUNT] = {
        NULL,         "name",        "sequence", "file",
        "subtitle",  "vol_min",     "vol_max",  "pitch_min",
        "pitch_max", "dist_min",    "dist_max", "channel",
        "type",      "loop",        "probability",
        "loadspec",  "masterslave", "lod_min",  "lod_max"
};

/* Original Windows pointer table 0x005c51a4. */
/* Retail keeps this table in writable .data at 0x005c51a4. */
const char *soundAliasChannelNames[SND_ALIAS_CHANNEL_COUNT] = {
        "auto",      "menu",  "weapon",    "voice",      "item",
        "body",      "local", "music",     "announcer",  "shellshock"
};
