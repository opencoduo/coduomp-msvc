/* Item_SetupKeywordHash: retail cgame ui_shared (split from ui_keyword_dispatch.c). */
#include "ui_parse.h"

#include "qcommon/q_string.h"
#include "ui_memory.h"
#include "ui_menu_globals.h"
#include "ui_runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/*
 * Complete shared keyword-table setup and parser-dispatch cluster. The cgame
 * and UI PE32 bodies make the same decisions and invoke the same ordered
 * handlers. Their instruction shapes differ where the UI compiler inlines
 * KeywordHash_Key/Q_stricmpn and where cgame retains calls; these are not
 * behavioral differences. Mac traceback symbols retain the canonical names.
 *
 *                                  cgame       UI
 * Item_SetupKeywordHash            0x3005a300  0x4001be70
 * Item_Parse                       0x3005a350  0x4001bf00
 * MenuParse_itemDef                0x3005aa40  0x4001c650
 * Menu_SetupKeywordHash            0x3005aba0  0x4001c7f0
 * Menu_Parse                       0x3005abf0  0x4001c880
 * Menu_New                         0x3005ad40  0x4001ca60
 */

keywordHash_t itemParseKeywords[] = {
    {"name", ItemParse_name, NULL},
    {"text", ItemParse_text, NULL},
    {"textfile", ItemParse_textfile, NULL},
    {"group", ItemParse_group, NULL},
    {"asset_model", ItemParse_asset_model, NULL},
    {"asset_shader", ItemParse_asset_shader, NULL},
    {"model_origin", ItemParse_model_origin, NULL},
    {"model_fovx", ItemParse_model_fovx, NULL},
    {"model_fovy", ItemParse_model_fovy, NULL},
    {"model_rotation", ItemParse_model_rotation, NULL},
    {"model_angle", ItemParse_model_angle, NULL},
    {"model_animplay", ItemParse_model_animplay, NULL},
    {"rect", ItemParse_rect, NULL},
    {"origin", ItemParse_origin, NULL},
    {"style", ItemParse_style, NULL},
    {"decoration", ItemParse_decoration, NULL},
    {"notselectable", ItemParse_notselectable, NULL},
    {"wrapped", ItemParse_wrapped, NULL},
    {"autowrapped", ItemParse_autowrapped, NULL},
    {"horizontalscroll", ItemParse_horizontalscroll, NULL},
    {"type", ItemParse_type, NULL},
    {"elementwidth", ItemParse_elementwidth, NULL},
    {"elementheight", ItemParse_elementheight, NULL},
    {"feeder", ItemParse_feeder, NULL},
    {"elementtype", ItemParse_elementtype, NULL},
    {"columns", ItemParse_columns, NULL},
    {"border", ItemParse_border, NULL},
    {"bordersize", ItemParse_bordersize, NULL},
    {"visible", ItemParse_visible, NULL},
    {"ownerdraw", ItemParse_ownerdraw, NULL},
    {"align", ItemParse_align, NULL},
    {"textalign", ItemParse_textalign, NULL},
    {"textalignx", ItemParse_textalignx, NULL},
    {"textaligny", ItemParse_textaligny, NULL},
    {"textscale", ItemParse_textscale, NULL},
    {"textstyle", ItemParse_textstyle, NULL},
    {"textfont", ItemParse_textfont, NULL},
    {"backcolor", ItemParse_backcolor, NULL},
    {"forecolor", ItemParse_forecolor, NULL},
    {"bordercolor", ItemParse_bordercolor, NULL},
    {"outlinecolor", ItemParse_outlinecolor, NULL},
    {"background", ItemParse_background, NULL},
    {"onFocus", ItemParse_onFocus, NULL},
    {"leaveFocus", ItemParse_leaveFocus, NULL},
    {"mouseEnter", ItemParse_mouseEnter, NULL},
    {"mouseExit", ItemParse_mouseExit, NULL},
    {"mouseEnterText", ItemParse_mouseEnterText, NULL},
    {"mouseExitText", ItemParse_mouseExitText, NULL},
    {"action", ItemParse_action, NULL},
    {"accept", ItemParse_accept, NULL},
    {"special", ItemParse_special, NULL},
    {"cvar", ItemParse_cvar, NULL},
    {"maxChars", ItemParse_maxChars, NULL},
    {"maxCharsGotoNext", Item_Parse_maxCharsGotoNext, NULL},
    {"maxPaintChars", ItemParse_maxPaintChars, NULL},
    {"focusSound", ItemParse_focusSound, NULL},
    {"cvarFloat", ItemParse_cvarFloat, NULL},
    {"cvarStrList", ItemParse_cvarStrList, NULL},
    {"cvarFloatList", ItemParse_cvarFloatList, NULL},
    {"addColorRange", ItemParse_addColorRange, NULL},
    {"addColorRangeRel", ItemParse_addColorRangeRel, NULL},
    {"ownerdrawFlag", ItemParse_ownerdrawFlag, NULL},
    {"enableCvar", ItemParse_enableCvar, NULL},
    {"cvarTest", ItemParse_cvarTest, NULL},
    {"disableCvar", ItemParse_disableCvar, NULL},
    {"showCvar", ItemParse_showCvar, NULL},
    {"hideCvar", ItemParse_hideCvar, NULL},
    {"cinematic", ItemParse_cinematic, NULL},
    {"doubleclick", ItemParse_doubleClick, NULL},
    {NULL, NULL, NULL}
};

void Item_SetupKeywordHash(void)
{
    int i;

    memset(itemParseKeywordHash, 0, sizeof(itemParseKeywordHash));
    for (i = 0; itemParseKeywords[i].keyword; i++) {
        KeywordHash_Add(itemParseKeywordHash, &itemParseKeywords[i]);
    }
}

qboolean Item_Parse(int handle, itemDef_t *item)
{
    pc_token_t token;
    keywordHash_t *key;

    if (!trap_PC_ReadToken(handle, &token))
        return qfalse;
    if (*token.string != '{') {
        return qfalse;
    }
    while (1) {
        if (!trap_PC_ReadToken(handle, &token)) {
            PC_SourceError(handle, "end of file inside menu item\n");
            return qfalse;
        }

        if (*token.string == '}') {
            return qtrue;
        }

        key = KeywordHash_Find(itemParseKeywordHash, token.string);
        if (!key) {
            PC_SourceError(handle, "unknown menu item keyword %s", token.string);
            continue;
        }
        if (!key->func(item, handle)) {
            PC_SourceError(handle, "couldn't parse menu item keyword %s", token.string);
            return qfalse;
        }
    }
    return qfalse;
}
