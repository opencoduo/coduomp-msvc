#include "ui_parse.h"

#include "qcommon/q_string.h"
#include "ui_memory.h"
#include "ui_menu_globals.h"
#include "ui_runtime.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    UI_FULLSCREEN_WIDTH = 640,
    UI_FULLSCREEN_HEIGHT = 480
};

menuKeywordHash_t menuParseKeywords[] = {
    {"font", MenuParse_font, NULL},
    {"name", MenuParse_name, NULL},
    {"fullscreen", MenuParse_fullscreen, NULL},
    {"rect", MenuParse_rect, NULL},
    {"style", MenuParse_style, NULL},
    {"visible", MenuParse_visible, NULL},
    {"onOpen", MenuParse_onOpen, NULL},
    {"onClose", MenuParse_onClose, NULL},
    {"onESC", MenuParse_onESC, NULL},
    {"onAnyKey", MenuParse_onAnyKey, NULL},
    {"border", MenuParse_border, NULL},
    {"borderSize", MenuParse_borderSize, NULL},
    {"backcolor", MenuParse_backcolor, NULL},
    {"forecolor", MenuParse_forecolor, NULL},
    {"bordercolor", MenuParse_bordercolor, NULL},
    {"focuscolor", MenuParse_focuscolor, NULL},
    {"disablecolor", MenuParse_disablecolor, NULL},
    {"outlinecolor", MenuParse_outlinecolor, NULL},
    {"background", MenuParse_background, NULL},
    {"ownerdraw", MenuParse_ownerdraw, NULL},
    {"ownerdrawFlag", MenuParse_ownerdrawFlag, NULL},
    {"outOfBoundsClick", MenuParse_outOfBounds, NULL},
    {"soundLoop", MenuParse_soundLoop, NULL},
    {"itemDef", MenuParse_itemDef, NULL},
    {"cinematic", MenuParse_cinematic, NULL},
    {"popup", MenuParse_popup, NULL},
    {"fadeClamp", MenuParse_fadeClamp, NULL},
    {"fadeCycle", MenuParse_fadeCycle, NULL},
    {"fadeAmount", MenuParse_fadeAmount, NULL},
    {"fadeInAmount", MenuParse_fadeInAmount, NULL},
    {"execKey", MenuParse_execKey, NULL},
    {"execKeyInt", MenuParse_execKeyInt, NULL},
    {NULL, NULL, NULL}
};

/* The menu table is the layout-identical menuKeywordHash_t record; the shared
 * hash primitives take it through the item record type. */
void Menu_SetupKeywordHash(void)
{
    int i;

    memset(menuParseKeywordHash, 0, sizeof(menuParseKeywordHash));
    for (i = 0; menuParseKeywords[i].keyword; i++) {
        KeywordHash_Add((keywordHash_t **)menuParseKeywordHash, (keywordHash_t *)&menuParseKeywords[i]);
    }
}

qboolean Menu_Parse(int handle, menuDef_t *menu)
{
    pc_token_t token;
    menuKeywordHash_t *key;

    if (!trap_PC_ReadToken(handle, &token))
        return qfalse;
    if (*token.string != '{') {
        return qfalse;
    }

    while (1) {
        memset(&token, 0, sizeof(pc_token_t));
        if (!trap_PC_ReadToken(handle, &token)) {
            PC_SourceError(handle, "end of file inside menu\n");
            return qfalse;
        }

        if (*token.string == '}') {
            return qtrue;
        }

        key = (menuKeywordHash_t *)KeywordHash_Find((keywordHash_t **)menuParseKeywordHash, token.string);
        if (!key) {
            PC_SourceError(handle, "unknown menu keyword %s", token.string);
            continue;
        }
        if (!key->func(menu, handle)) {
            PC_SourceError(handle, "couldn't parse menu keyword %s", token.string);
            return qfalse;
        }
    }
    return qfalse;
}

void Menu_New(int32_t sourceHandle, int32_t loadMode)
{
    menuDef_t *menu = &Menus[menuCount];

    if (menuCount < MAX_MENUS) {
        Menu_Init(menu, loadMode);
        if (Menu_Parse(sourceHandle, menu)) {
            Menu_PostParse(menu);
            menuCount++;
        }
    }
}
