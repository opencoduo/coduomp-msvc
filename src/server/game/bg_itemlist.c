/*
 * Game-only data unit after the retail bg_misc unit (its own LTCG unit,
 * Rich LTCG 37 as retail): bg_itemlist (retail .data 0x200837a0) follows the
 * bg_vehicle offsets; bg_numItems follows iSingleClientEvents in .rdata. As a
 * separate unit its strings follow bg_misc's function literals and event
 * names in .rdata while its .data stays last, as retail; inside one unit the
 * two orders conflict.
 */
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "math/vector_macros.h"
#include "recovered_game.h"
#include "bg/bg_pmove.h"
#include "game_globals.h"
#include "level_locals.h"
#include "scr_vm.h"
#include "g_syscalls.h"
#include "game_functions.h"
#include "qcommon/info.h"
#include "reference_crt.h"

/* Original item records are initialized data; weapon definitions fill the
 * reserved weapon rows during setup. Keep the final null sentinel. */
#define BG_EMPTY_WEAPON_ITEM(name) { name, "", "", "", "", "", "", 0, IT_BAD, 0, 0, 0 }



const int bg_numItems = 134;

gitem_t bg_itemlist[BG_ITEMLIST_SLOT_COUNT] = {
    { 0 },
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w01\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w02\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w03\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w04\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w05\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w06\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w07\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w08\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w09\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w10\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w11\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w12\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w13\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w14\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w15\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w16\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w17\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w18\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w19\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w20\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w21\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w22\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w23\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w24\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w25\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w26\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w27\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w28\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w29\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w30\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w31\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w32\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w33\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w34\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w35\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w36\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w37\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w38\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w39\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w40\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w41\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w42\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w43\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w44\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w45\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w46\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w47\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w48\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w49\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w50\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w51\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w52\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w53\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w54\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w55\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w56\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w57\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w58\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w59\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w60\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w61\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w62\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w63\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w64\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w65\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w66\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w67\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w68\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w69\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w70\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w71\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w72\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w73\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w74\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w75\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w76\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w77\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w78\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w79\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w80\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w81\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w82\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w83\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w84\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w85\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w86\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w87\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w88\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w89\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w90\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w91\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w92\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w93\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w94\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w95\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w96\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w97\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w98\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w99\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w100\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w101\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w102\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w103\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w104\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w105\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w106\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w107\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w108\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w109\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w110\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w111\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w112\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w113\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w114\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w115\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w116\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w117\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w118\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w119\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w120\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w121\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w122\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w123\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w124\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w125\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w126\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w127\""),
    BG_EMPTY_WEAPON_ITEM("emptyitem_\"w128\""),
    { "item_ammo_stielhandgranate_open", "grenade_pickup",
        "xmodel/ammo_stielhandgranate1", NULL,
        "gfx/icons/hud@steilhandgrenate", "gfx/icons/hud@steilhandgrenate",
        "Stielhandgranate_mp Ammo Open", 10, IT_AMMO, -1, -1, -1 },
    { "item_ammo_stielhandgranate_closed", "grenade_pickup",
        "xmodel/ammo_stielhandgranate2", NULL,
        "gfx/icons/hud@steilhandgrenate", "gfx/icons/hud@steilhandgrenate",
        "Stielhandgranate_mp Ammo Closed", 10, IT_AMMO, -1, -1, -1 },
    { "item_health_small", "health_pickup_small", "xmodel/health_small", NULL,
        "icons/iconh_small", NULL, "Small Health", 10, IT_HEALTH, 0, 0,
        0 },
    { "item_health", "health_pickup_medium", "xmodel/health_medium", NULL,
        "icons/iconh_med", NULL, "Med Health", 25, IT_HEALTH, 0, 0,
        0 },
    { "item_health_large", "health_pickup_large", "xmodel/health_large",
        NULL, "icons/iconh_large", NULL, "Large Health", 50,
        IT_HEALTH, 0, 0, 0 },
    { 0 }
};

/* bg_moduleTag (.data 0x200850f0) is units/bg_pmove.c's first object. */
