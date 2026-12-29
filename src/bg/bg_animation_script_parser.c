// Source: uo_cgame_mp_x86.dll 0x30002470..0x30002ecc
//
// BG_AnimParseAnimScript(bg_static_animation_table_t *table,
//                        bg_runtime_animation_t *runtimeArr,
//                        int32_t *runtimeCount)
//
// Top-level player animation-script parser of the CoD BG animation system. It
// loads "mp/playeranim.script" (bgPlayerAnimScriptPath) once into a static text
// buffer, then drives the Com script tokenizer over it, filling the per-anim-tree
// script/statechange/event/command tables. Every diagnostic it emits is prefixed
// "BG_AnimParseAnimScript: ..." (e.g. 0x30072470 "expected condition type string",
// 0x30072434 "can not make a define of type '%s'", 0x30072350 "expected 'state'",
// 0x300722fc "expected '{'", 0x30072210 "expected 'statechange', got '%s'"), which
// proves the name.
//
// The five script sections are dispatched by a jump table at 0x30002ecc keyed on a
// keyword index resolved from the section-name table 0x300823f8, in this order:
//   0 "defines"  1 "animations"  2 "canned_animations"  3 "statechanges"  4 "events"
// Within each section body a brace-nesting sub-state machine (state in EBX, 0..3)
// tracks depth; at the deepest level BG_ParseConditions fills a 0x10c-byte command
// scratch that is appended to the anim-tree's global command pool and linked into
// the current script slot, or BG_ParseCommands parses a full command body.
//
// NAMING NOTE: the globals.h notes attribute the runtime-animation state setup
// (0x300a7820/0x300a5108) to "CGScr_InitAnimTreeParse"; that is this function's
// script-loading caller path (0x30016360 CGScr_LoadAnimTrees passes a non-NULL
// runtime array/count), while the other caller (0x300018f7) passes NULLs to parse
// the static player script. The diagnostic strings make BG_AnimParseAnimScript the
// authoritative name for THIS body.
//
// ABI: standard cdecl, three stack args at [EBP+0x8]/[EBP+0xc]/[EBP+0x10]. The
// i386 /GS stack-cookie prologue/epilogue (MOV EAX,[__security_cookie]; ...;
// __security_check_cookie at 0x30061639) and the callee-saved EBX/ESI/EDI pushes
// are calling-convention/codegen detail expressed here as ordinary C.
//
// Frame map (post-prologue ESP), proven from the [ESP+X] accesses:
//   +0x0c data_p (char* parse cursor)   +0x10 state (EBX, brace depth)
//   +0x14 currentSlot (bg_anim_script_list_t* script slot base)
//   +0x18..+0x20 idx[3] (per-depth parsed index; idx[state], -1 = unset)
//   +0x24 lastCommandBlock (init 0/NULL at 0x30002492; the append tail at
//         0x30002dfb saves the just-appended global block pointer here, and both
//         BG_ParseCommands call sites 0x30002b10/0x30002e58 pass this slot)
//   +0x2c currentSection (ANIM_SECTION_*)   +0x30.. block[0x10c] command scratch

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "bg_animation.h"
#include "bg_animation_services.h"
#include "qcommon/com_parse.h"
#include "qcommon/q_string.h"

/* The parsed regions (animations/canned/statechanges/events/globalItems) and the
 * globalItemCount are now named fields/arrays of bg_static_animation_table_t
 * (bg_animation_types.h); the parser indexes those arrays directly instead of adding
 * the old proven byte offsets (0xb804 / 0x14924 / 0x1da44 / 0x1fa84 / 0x21ac4 /
 * 0xa7ac4) to a char* base. Each script-list region is one bg_anim_script_list_t
 * (0x204 on i386); each global command block is one bg_anim_script_t (0x10c). */

enum {
    ANIM_SCRIPT_TEXT_MAX = 0x1869f /* file size cap / Q_stricmpn limit */
};

/* The animation-state fan-out (slot = idx[0]*18 + animState, LEA x9, x2) is now the
 * animations[4][18] / canned[4][18] array shape: the 18-wide inner dimension is the
 * multiplier, so indexing region[idx[0]][animState] encodes it directly. */

/* bg_anim_script_t (the 0x10c-byte i386 parsed command block, bulk-cleared and
 * bulk-copied as a unit) and bg_anim_script_list_t are defined in the shared BG
 * animation-type boundary. The table's globalItems[] pool stores the blocks. */

/* BG_ParseConditions (0x30001cd0), Com_ParseExt (0x3004d6b0), Com_ParseOnLine
 * (0x3004da60), Com_Parse (0x3004da20) and the animation-script scratch
 * globals (bgAnimScriptFileBuffer/bgAnimScriptLoaded/
 * bgAnimConditionAliasStringUsed/bgAnimConditionAliasStringBuffer/
 * bgAnimConditionAliasCounts) are declared in bg_animation.h. */

/* Exact .rdata literals. Source addresses are retained in comments, but runtime
 * source uses native string objects rather than original-image absolute pointers. */
#define STR_SET             "set" /* 0x300724a8 */
#define STR_STATE           "state" /* 0x3007237c */
#define STR_STATECHANGE     "statechange" /* 0x3007224c */
#define STR_OPEN_BRACE      "{" /* 0x30072384 */
#define STR_CLOSE_BRACE     "}" /* 0x30072764 */
#define STR_EQUALS          "=" /* 0x300723bc */
#define STR_SESSION_NAME    "BG_AnimParseAnimScript" /* 0x30072508 */
#define STR_COULDNT_LOAD    "\x15" "Couldn't load player animation script %s\n" /* 0x30072520 */
#define STR_UNEXPECTED      "BG_AnimParseAnimScript: unexpected '%s'" /* 0x300724ac */
#define STR_END_OF_FILE     "BG_AnimParseAnimScript: unexpected end of file: %s" /* 0x300724d4 */
#define STR_COND_TYPE       "BG_AnimParseAnimScript: expected condition type string" /* 0x30072470 */
#define STR_MAKE_DEFINE     "BG_AnimParseAnimScript: can not make a define of type '%s'" /* 0x30072434 */
#define STR_COND_DEFINE     "BG_AnimParseAnimScript: expected condition define string" /* 0x300723f8 */
#define STR_EQ_EOL          "BG_AnimParseAnimScript: expected '=', found end of line" /* 0x300723c0 */
#define STR_EQ_FOUND        "BG_AnimParseAnimScript: expected '=', found '%s'" /* 0x30072388 */
#define STR_EXPECT_STATE    "BG_AnimParseAnimScript: expected 'state'" /* 0x30072350 */
#define STR_STATE_TYPE      "BG_AnimParseAnimScript: expected state type" /* 0x30072324 */
#define STR_EXPECT_OPEN     "BG_AnimParseAnimScript: expected '{'" /* 0x300722fc */
#define STR_INTERNAL        "BG_AnimParseAnimScript: internal error" /* 0x300722d4 */
#define STR_MAX_ITEMS       "BG_AnimParseAnimScript: exceeded maximum items per script (%i)" /* 0x30072294 */
#define STR_MAX_GLOBAL      "BG_AnimParseAnimScript: exceeded maximum global items (%i)" /* 0x30072258 */
#define STR_EXPECT_SCHANGE  "BG_AnimParseAnimScript: expected 'statechange', got '%s'" /* 0x30072210 */
#define STR_STATE_TYPE2     "BG_AnimParseAnimScript: expected <state type>" /* 0x300721e0 */

/* section-keyword and sub-keyword indexed-string tables. */
#define ANIM_SECTION_TABLE   bgAnimParseSectionStrings
#define ANIM_STATETYPE_TABLE animStateStr
#define ANIM_ANIMSTATE_TABLE bgAnimGroupStrings
#define ANIM_EVENTTYPE_TABLE bgAnimEventStrings

/* Rewind data_p back over the just-parsed token so it is re-read by the condition/
 * command parser, then verify the rewound cursor still spells the token (else
 * "internal error"). Mirrors the two strlen scans + Q_strncmp at 0x30002a00. */
void BG_AnimParseAnimScript(bg_static_animation_table_t *table,
                            bg_runtime_animation_t *runtimeArr,
                            int32_t *runtimeCount)
{
    char *data_p, *token;
    int32_t currentSection;
    bg_anim_script_list_t *currentSlot;
    /* [ESP+0x24]: NULL-initialized (0x30002492); tracks the most recently
     * appended global command block, which the command-body parses target. */
    bg_anim_script_t *lastCommandBlock = NULL;
    bg_anim_script_t block; /* [ESP+0x30]: command scratch */
    int32_t idx[3], state;
    int32_t toState, s, i, condType;
    int32_t fileHandle, fileLen;

    /* ---- one-time load of the animation script file ---- */
    if (bgAnimScriptLoaded == 0) {
        fileLen = bg_compat_anim_script_open(bgPlayerAnimScriptPath,
                                             &fileHandle);
        if (fileLen <= 0) {
            Com_Error(ERR_DROP, STR_COULDNT_LOAD, bgPlayerAnimScriptPath);
        }
        if ((uint32_t)fileLen >= (uint32_t)ANIM_SCRIPT_TEXT_MAX) {
            Com_Error(ERR_DROP, STR_COULDNT_LOAD, bgPlayerAnimScriptPath);
        }
        bg_compat_anim_script_read(bgAnimScriptFileBuffer, fileLen, fileHandle);
        bgAnimScriptFileBuffer[fileLen] = 0;
        bg_compat_anim_script_close(fileHandle);
        bgAnimScriptLoaded = 1;
    }

    /* ---- publish runtime-animation state and reset the condition tables ---- */
    bgAnimStaticTable = table;
    bgRuntimeAnimations = runtimeArr;
    bgRuntimeAnimationCount = runtimeCount;
    currentSection = 0;

    BG_InitWeaponStrings();

    memset(bgAnimConditionAliases, 0, sizeof(bgAnimConditionAliases));
    memset(bgAnimConditionAliasStringBuffer, 0,
           sizeof(bgAnimConditionAliasStringBuffer));
    memset(bgAnimConditionAliasCounts, 0,
           sizeof(bgAnimConditionAliasCounts));
    bgAnimConditionAliasStringUsed = 0;

    for (i = 0; i < 3; ++i) {
        idx[i] = -1;
    }
    state = 0;
    currentSlot = NULL;
    data_p = bgAnimScriptFileBuffer;
    Com_BeginParseSession(STR_SESSION_NAME);

    /* ---- main parse loop (0x300025a3) ---- */
    for (;;) {
        token = Com_Parse(&data_p); /* main-loop unget-restore + Com_ParseExt(,1) */
        if (token == NULL || token[0] == 0) {
            if (state != 0) {
                /* The original Win32 call supplies only the format at RVA 0x2e54. */
                BG_AnimParseError(STR_END_OF_FILE);
            }
            break; /* end of file (0x30002e70) */
        }

        s = BG_IndexForString(token, ANIM_SECTION_TABLE, qtrue);
        if (s >= 0) {
            /* a section keyword: only valid at brace depth 0 */
            if (state != 0) {
                BG_AnimParseError(STR_UNEXPECTED, token);
            }
            currentSection = s;
            bgAnimParseCurrentAnimGroup = ANIM_MT_UNUSED;
            bgAnimParseCurrentEvent = ANIM_EVENT_NONE;
            continue;
        }

        switch (currentSection) {
        case ANIM_SECTION_DEFINES: {
            /* ---- 0x3000264a: "set <condtype> = <bits>" ---- */
            int32_t base;

            if (Q_stricmp(token, STR_SET) != 0) {
                continue; /* ignore non-"set" lines */
            }
            token = Com_ParseOnLine(&data_p);
            if (token == NULL || token[0] == 0) {
                BG_AnimParseError(STR_COND_TYPE);
            }
            condType = BG_IndexForString(token, bgAnimConditionTypeStrings, qfalse);
            if (bgAnimConditionTypes[condType].mode != 0) {
                BG_AnimParseError(STR_MAKE_DEFINE, token);
            }
            token = Com_ParseOnLine(&data_p);
            if (token == NULL || token[0] == 0) {
                BG_AnimParseError(STR_COND_DEFINE);
            }
            {
                uint32_t valueHash;

                const char *copiedName = BG_CopyStringIntoBuffer(
                    token, bgAnimConditionAliasStringBuffer,
                    BG_ANIM_CONDITION_ALIAS_STRING_BUFFER_SIZE,
                    &bgAnimConditionAliasStringUsed);

                base = bgAnimConditionAliasCounts[condType] + condType * BG_ANIM_CONDITION_VALUE_COUNT;
                bgAnimConditionAliases[base].name = copiedName;
                valueHash = BG_StringHashValue(copiedName);

                /* Retail reloads the live count after the hash call instead of
                 * retaining the name-store index from above. */
                base = bgAnimConditionAliasCounts[condType] + condType * BG_ANIM_CONDITION_VALUE_COUNT;
                bgAnimConditionAliases[base].hash = valueHash;
            }

            token = Com_ParseOnLine(&data_p);
            if (token == NULL) {
                BG_AnimParseError(STR_EQ_EOL);
            }
            if (Q_stricmp(token, STR_EQUALS) != 0) {
                BG_AnimParseError(STR_EQ_FOUND, token);
            }
            /* stringTable arg is bgAnimConditionTypes[condType].values (0x3008238c[c]),
             * not the value-names window; result is &bgAnimConditionAliasBits[base]. */
            base = bgAnimConditionAliasCounts[condType] + condType * BG_ANIM_CONDITION_VALUE_COUNT;
            BG_ParseConditionBits(&data_p,
                                  bgAnimConditionTypes[condType].values,
                                  condType, &bgAnimConditionAliasBits[base]);
            ++bgAnimConditionAliasCounts[condType];
            continue;
        }

        case ANIM_SECTION_ANIMATIONS:
        case ANIM_SECTION_CANNED_ANIMATIONS:
            /* ---- 0x3000284f ---- */
            if (Q_stricmp(token, STR_OPEN_BRACE) == 0) {
                /* shared open-brace handler (0x30002b50): descend one level. */
                if (state >= 3) {
                    BG_AnimParseError(STR_UNEXPECTED, token);
                }
                if (idx[state] < 0) {
                    BG_AnimParseError(STR_UNEXPECTED, token);
                }
                ++state;
            } else if (Q_stricmp(token, STR_CLOSE_BRACE) == 0) {
                --state;
                if (state < 0) {
                    BG_AnimParseError(STR_UNEXPECTED, token);
                }
                if (state == 1) {
                    currentSlot = NULL;
                }
                idx[state] = -1;
            } else if (state == 0 && idx[state] < 0) {
                if (Q_stricmp(token, STR_STATE) != 0) {
                    BG_AnimParseError(STR_EXPECT_STATE);
                }
                token = Com_ParseOnLine(&data_p);
                if (token == NULL) {
                    BG_AnimParseError(STR_STATE_TYPE);
                }
                idx[state] = BG_IndexForString(token, ANIM_STATETYPE_TABLE, qfalse);
                token = Com_Parse(&data_p);
                if (token == NULL
                    || Q_stricmp(token, STR_OPEN_BRACE) != 0) {
                    BG_AnimParseError(STR_EXPECT_OPEN);
                }
                ++state;
            } else if (state == 1 && idx[state] < 0) {

                /* 0x3000295e: a body part naming while idx[1] is already set
                 * (no braces in between) is an error, mirroring the
                 * statechanges/events guard at 0x30002d0b. */
                idx[state] = BG_IndexForString(token, ANIM_ANIMSTATE_TABLE, qfalse);
                /* slot = (idx[0]*18 + animState)*0x204 into the animations/canned
                 * region == region[idx[0]][idx[1]] (LEA x9, x2 fan-out). */
                if (currentSection == ANIM_SECTION_ANIMATIONS) {
                    currentSlot = &table->animations[idx[0]][idx[1]];
                    bgAnimParseCurrentAnimGroup =
                        (bg_anim_move_type_t)idx[1]; /* only "animations" sets this */
                } else if (currentSection == ANIM_SECTION_CANNED_ANIMATIONS) { /* ANIM_SECTION_CANNED_ANIMATIONS */
                    currentSlot = &table->canned[idx[0]][idx[1]];
                }
                memset(currentSlot, 0, sizeof(*currentSlot));
            } else if (state == 2 && idx[state] < 0) {
                data_p -= strlen(token);
                if (Q_strncmp(data_p, token, strlen(token)) != 0) {
                    BG_AnimParseError(STR_INTERNAL);
                }
                memset(&block, 0, sizeof(block));
                idx[state] = BG_ParseConditions(&data_p, &block); /* returns qtrue */
                if (currentSlot->count >= BG_ANIM_MAX_LIST_ITEMS) {
                    BG_AnimParseError(STR_MAX_ITEMS, BG_ANIM_MAX_LIST_ITEMS);
                }
                if (table->globalItemCount >= BG_ANIM_MAX_GLOBAL_SCRIPTS) {
                    BG_AnimParseError(STR_MAX_GLOBAL, BG_ANIM_MAX_GLOBAL_SCRIPTS);
                }
                currentSlot->scripts[currentSlot->count] = &table->globalItems[table->globalItemCount];
                ++table->globalItemCount;
                lastCommandBlock = currentSlot->scripts[currentSlot->count];
                ++currentSlot->count;
                memcpy(lastCommandBlock, &block, sizeof(block));
            }
            /* state == 3: command body (no idx guard at 0x30002ac5). 0x30002b10
             * passes the [ESP+0x24] slot — the LAST APPENDED command block the
             * conditions pass just linked — not currentSlot. */
            else if (state == 3) {
                data_p -= strlen(token);
                if (Q_strncmp(data_p, token, strlen(token)) != 0) {
                    BG_AnimParseError(STR_INTERNAL);
                }
                BG_ParseCommands(&data_p, lastCommandBlock, (bg_static_animation_t *)table);
            } else {
                BG_AnimParseError(STR_UNEXPECTED, token);
            }
            break;

        case ANIM_SECTION_STATECHANGES:
        case ANIM_SECTION_EVENTS:
            /* ---- 0x30002b3b ---- */
            if (Q_stricmp(token, STR_OPEN_BRACE) == 0) {
                if (state >= 3) {
                    BG_AnimParseError(STR_UNEXPECTED, token);
                }
                if (idx[state] < 0) {
                    BG_AnimParseError(STR_UNEXPECTED, token);
                }
                ++state;
            } else if (Q_stricmp(token, STR_CLOSE_BRACE) == 0) {
                --state;
                if (state < 0) {
                    BG_AnimParseError(STR_UNEXPECTED, token);
                }
                if (state == 0) {
                    currentSlot = NULL;
                }
                idx[state] = -1;
            } else if (state == 0 && idx[state] < 0) {
                if (currentSection == ANIM_SECTION_STATECHANGES) {
                    if (Q_stricmp(token, STR_STATECHANGE) != 0) {
                        BG_AnimParseError(STR_EXPECT_SCHANGE, token);
                    }
                    token = Com_ParseOnLine(&data_p);
                    if (token == NULL) {
                        BG_AnimParseError(STR_STATE_TYPE2);
                    }
                    toState = BG_IndexForString(token, ANIM_STATETYPE_TABLE, qfalse);
                    token = Com_ParseOnLine(&data_p);
                    if (token == NULL) {
                        BG_AnimParseError(STR_STATE_TYPE2);
                    }
                    idx[state] = BG_IndexForString(
                        token, ANIM_STATETYPE_TABLE, qfalse);
                    /* 0x30002c57..0x30002c67 computes
                     * (toState * 4 + fromState) * 0x204. Linux retail
                     * 0x1bb39..0x1bb68 proves the same token order and layout. */
                    currentSlot = &table->statechanges[toState][idx[state]];
                    token = Com_Parse(&data_p);
                    if (token == NULL
                        || Q_stricmp(token, STR_OPEN_BRACE) != 0) {
                        BG_AnimParseError(STR_EXPECT_OPEN);
                    }
                    ++state;
                } else { /* events */
                    idx[state] = BG_IndexForString(token, ANIM_EVENTTYPE_TABLE, qfalse);
                    /* eventType*0x204 into the events region == events[idx[0]]. */
                    currentSlot =
                        &table->events[idx[0]];
                    bgAnimParseCurrentEvent = (bg_anim_event_t)idx[state];
                }
                memset(currentSlot, 0, sizeof(*currentSlot));
            } else if (state == 1 && idx[state] < 0) {
                data_p -= strlen(token);
                if (Q_strncmp(data_p, token, strlen(token)) != 0) {
                    BG_AnimParseError(STR_INTERNAL);
                }
                memset(&block, 0, sizeof(block));
                idx[state] = BG_ParseConditions(&data_p, &block);
                if (currentSlot->count >= BG_ANIM_MAX_LIST_ITEMS) {
                    BG_AnimParseError(STR_MAX_ITEMS, BG_ANIM_MAX_LIST_ITEMS);
                }
                if (table->globalItemCount >= BG_ANIM_MAX_GLOBAL_SCRIPTS) {
                    BG_AnimParseError(STR_MAX_GLOBAL, BG_ANIM_MAX_GLOBAL_SCRIPTS);
                }
                currentSlot->scripts[currentSlot->count] = &table->globalItems[table->globalItemCount];
                ++table->globalItemCount;
                lastCommandBlock = currentSlot->scripts[currentSlot->count];
                ++currentSlot->count;
                memcpy(lastCommandBlock, &block, sizeof(block));
            }
            /* 0x30002e06: only state == 2 reaches the command body; state == 3
             * (structurally unreachable here, idx[2] is set only in the
             * animations section) errors out. */
            else if (state == 2) {
                /* 0x30002e58 passes the last appended command block ([ESP+0x24]),
                 * not currentSlot. */
                data_p -= strlen(token);
                if (Q_strncmp(data_p, token, strlen(token)) != 0) {
                    BG_AnimParseError(STR_INTERNAL);
                }
                BG_ParseCommands(&data_p, lastCommandBlock, (bg_static_animation_t *)table);
            } else {
                BG_AnimParseError(STR_UNEXPECTED, token);
            }
            break;

        default:
            continue;
        }
    }

    /* ---- end of file (0x30002e70) ---- */
    bgPlayerAnimScriptPath = NULL;
    Com_EndParseSession();
    /* i386 /GS __security_check_cookie + register-restore epilogue omitted. */
}
