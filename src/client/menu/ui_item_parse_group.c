/* ItemParse_group: retail cgame ui_shared (split from ui_parse_direct_handlers.c). */
#include "ui_parse.h"
#include "ui_runtime.h"

#include <string.h>

#define PARSE_ITEM_STRING(fn, field) \
    qboolean fn(itemDef_t *item, int handle) { return PC_String_Parse(handle, &item->field) != 0; }
#define PARSE_ITEM_SCRIPT(fn, field) \
    qboolean fn(itemDef_t *item, int handle) { return PC_Script_Parse(handle, &item->field) != 0; }
#define PARSE_ITEM_INT(fn, field) \
    qboolean fn(itemDef_t *item, int handle) { return PC_Int_Parse(handle, &item->field) != 0; }
#define PARSE_ITEM_FLOAT(fn, field) \
    qboolean fn(itemDef_t *item, int handle) { return PC_Float_Parse(handle, &item->field) != 0; }
#define PARSE_MENU_STRING(fn, field) \
    qboolean fn(menuDef_t *menu, int handle) { return PC_String_Parse(handle, &menu->field) != 0; }
#define PARSE_MENU_SCRIPT(fn, field) \
    qboolean fn(menuDef_t *menu, int handle) { return PC_Script_Parse(handle, &menu->field) != 0; }
#define PARSE_MENU_INT(fn, field) \
    qboolean fn(menuDef_t *menu, int handle) { return PC_Int_Parse(handle, &menu->field) != 0; }
#define PARSE_MENU_FLOAT(fn, field) \
    qboolean fn(menuDef_t *menu, int handle) { return PC_Float_Parse(handle, &menu->field) != 0; }

// Source RVA: 0x30058ff0
PARSE_ITEM_STRING(ItemParse_group, window.group)

// Source RVA: 0x30059010
qboolean ItemParse_asset_model(itemDef_t *item, int handle)
{
    const char *temp;

    Item_ValidateTypeData(item, handle);
    if (!PC_String_Parse(handle, &temp)) {
        return qfalse;
    }
    if (!item->asset) {
        item->asset = DC->registerModel(temp, item->loadMode);
    }
    return qtrue;
}

// Source RVA: 0x30059070
qboolean ItemParse_asset_shader(itemDef_t *item, int handle)
{
    const char *temp;

    if (!PC_String_Parse(handle, &temp)) {
        return qfalse;
    }
    item->asset = DC->registerShaderNoMip(temp, item->loadMode);
    return qtrue;
}

// Source RVA: 0x300590b0
qboolean ItemParse_model_origin(itemDef_t *item, int handle)
{
    modelDef_t *modelPtr;

    Item_ValidateTypeData(item, handle);
    modelPtr = Item_GetModelDef(item);
    if (!modelPtr) {
        return qfalse;
    }
    if (PC_Float_Parse(handle, &modelPtr->origin[0])) {
        if (PC_Float_Parse(handle, &modelPtr->origin[1])) {
            if (PC_Float_Parse(handle, &modelPtr->origin[2])) {
                return qtrue;
            }
        }
    }
    return qfalse;
}

// Source RVA: 0x30059130
qboolean ItemParse_model_fovx(itemDef_t *item, int handle)
{
    modelDef_t *modelPtr;

    Item_ValidateTypeData(item, handle);
    modelPtr = Item_GetModelDef(item);
    if (!modelPtr) {
        return qfalse;
    }
    return PC_Float_Parse(handle, &modelPtr->fovX) != 0;
}

// Source RVA: 0x30059190
qboolean ItemParse_model_fovy(itemDef_t *item, int handle)
{
    modelDef_t *modelPtr;

    Item_ValidateTypeData(item, handle);
    modelPtr = Item_GetModelDef(item);
    if (!modelPtr) {
        return qfalse;
    }
    return PC_Float_Parse(handle, &modelPtr->fovY) != 0;
}

// Source RVA: 0x300591f0
qboolean ItemParse_model_rotation(itemDef_t *item, int handle)
{
    modelDef_t *modelPtr;

    Item_ValidateTypeData(item, handle);
    modelPtr = Item_GetModelDef(item);
    if (!modelPtr) {
        return qfalse;
    }
    return PC_Int_Parse(handle, &modelPtr->rotationSpeed) != 0;
}

// Source RVA: 0x30059250
qboolean ItemParse_model_angle(itemDef_t *item, int handle)
{
    modelDef_t *modelPtr;

    Item_ValidateTypeData(item, handle);
    modelPtr = Item_GetModelDef(item);
    if (!modelPtr) {
        return qfalse;
    }
    return PC_Int_Parse(handle, &modelPtr->angle) != 0;
}

#undef PARSE_ITEM_STRING
#undef PARSE_ITEM_SCRIPT
#undef PARSE_ITEM_INT
#undef PARSE_ITEM_FLOAT
#undef PARSE_MENU_STRING
#undef PARSE_MENU_SCRIPT
#undef PARSE_MENU_INT
#undef PARSE_MENU_FLOAT
