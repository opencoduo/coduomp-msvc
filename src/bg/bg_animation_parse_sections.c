/* bgAnimParseSectionStrings: retail-order piece of bg_animation_script_data.c; bg_animation_script_data.c includes it in place unless
 * BG_UNIT_PIECES is defined. Retail game defines it just before
 * BG_AnimParseAnimScript (its strings sit with that function's .rdata run),
 * the other script tables at the top of the unit. */
#include "bg_animation.h"

#ifndef BG_INDEXED
#define BG_ANIM_PARSE_SECTIONS_INDEXED_LOCAL
#define BG_INDEXED(name) { (name), BG_INDEXED_STRING_HASH_UNSET }
#define BG_INDEXED_END { NULL, BG_INDEXED_STRING_HASH_UNSET }
#endif

/* 0x300823f8 / 0x200833f8. */
bg_indexed_string_t bgAnimParseSectionStrings[] = {
    BG_INDEXED("defines"), BG_INDEXED("animations"),
    BG_INDEXED("canned_animations"), BG_INDEXED("statechanges"),
    BG_INDEXED("events"), BG_INDEXED_END
};

#ifdef BG_ANIM_PARSE_SECTIONS_INDEXED_LOCAL
#undef BG_ANIM_PARSE_SECTIONS_INDEXED_LOCAL
#undef BG_INDEXED_END
#undef BG_INDEXED
#endif
