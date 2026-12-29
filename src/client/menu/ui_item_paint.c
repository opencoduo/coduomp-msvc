// Sources: uo_cgame_mp_x86.dll 0x30058250..0x30058702 and
//          uo_ui_mp_x86.dll    0x40019dc0..0x4001a272.

#include "ui_runtime.h"

#include "math/q_math.h"
#include "ui_menu_globals.h"

extern displayContextDef_t *DC;

/* three degrees per orbit step (retail stores 0x3d567750); a double
 * 3 * M_PI / 180 expression gives the frame an 8-byte-aligned slot that
 * retail lacks (frame 0x440 for 0x438) */
#define ITEM_ORBIT_STEP 0.05235988f

void Item_Paint(itemDef_t *item)
{
    menuDef_t *parent = item->parent;

    if (DC->setFont) {
        DC->setFont(item->font);
    }

    if (item->window.flags & WINDOW_ORBITING) {
        if (DC->realTime > item->window.nextTime) {
            float rx, ry, a, c, s, w, h;

            item->window.nextTime = DC->realTime + item->window.offsetTime;
            // translate
            w = item->window.rectClient.w / 2;
            h = item->window.rectClient.h / 2;
            rx = item->window.rectClient.x + w - item->window.rectEffects.x;
            ry = item->window.rectClient.y + h - item->window.rectEffects.y;
            a = ITEM_ORBIT_STEP;
            BG_SinCos(a, &s, &c);
            item->window.rectClient.x = (c * rx - s * ry) + item->window.rectEffects.x - w;
            item->window.rectClient.y = (c * ry + s * rx) + item->window.rectEffects.y - h;
            Item_UpdatePosition(item);
        }
    }

    if (item->window.flags & WINDOW_INTRANSITION) {
        if (DC->realTime > item->window.nextTime) {
            int done = 0;

            item->window.nextTime = DC->realTime + item->window.offsetTime;
            // transition the x,y
            if (item->window.rectClient.x == item->window.rectEffects.x) {
                done++;
            } else {
                if (item->window.rectClient.x < item->window.rectEffects.x) {
                    item->window.rectClient.x += item->window.rectEffects2.x;
                    if (item->window.rectClient.x > item->window.rectEffects.x) {
                        item->window.rectClient.x = item->window.rectEffects.x;
                        done++;
                    }
                } else {
                    item->window.rectClient.x -= item->window.rectEffects2.x;
                    if (item->window.rectClient.x < item->window.rectEffects.x) {
                        item->window.rectClient.x = item->window.rectEffects.x;
                        done++;
                    }
                }
            }
            if (item->window.rectClient.y == item->window.rectEffects.y) {
                done++;
            } else {
                if (item->window.rectClient.y < item->window.rectEffects.y) {
                    item->window.rectClient.y += item->window.rectEffects2.y;
                    if (item->window.rectClient.y > item->window.rectEffects.y) {
                        item->window.rectClient.y = item->window.rectEffects.y;
                        done++;
                    }
                } else {
                    item->window.rectClient.y -= item->window.rectEffects2.y;
                    if (item->window.rectClient.y < item->window.rectEffects.y) {
                        item->window.rectClient.y = item->window.rectEffects.y;
                        done++;
                    }
                }
            }
            if (item->window.rectClient.w == item->window.rectEffects.w) {
                done++;
            } else {
                if (item->window.rectClient.w < item->window.rectEffects.w) {
                    item->window.rectClient.w += item->window.rectEffects2.w;
                    if (item->window.rectClient.w > item->window.rectEffects.w) {
                        item->window.rectClient.w = item->window.rectEffects.w;
                        done++;
                    }
                } else {
                    item->window.rectClient.w -= item->window.rectEffects2.w;
                    if (item->window.rectClient.w < item->window.rectEffects.w) {
                        item->window.rectClient.w = item->window.rectEffects.w;
                        done++;
                    }
                }
            }
            if (item->window.rectClient.h == item->window.rectEffects.h) {
                done++;
            } else {
                if (item->window.rectClient.h < item->window.rectEffects.h) {
                    item->window.rectClient.h += item->window.rectEffects2.h;
                    if (item->window.rectClient.h > item->window.rectEffects.h) {
                        item->window.rectClient.h = item->window.rectEffects.h;
                        done++;
                    }
                } else {
                    item->window.rectClient.h -= item->window.rectEffects2.h;
                    if (item->window.rectClient.h < item->window.rectEffects.h) {
                        item->window.rectClient.h = item->window.rectEffects.h;
                        done++;
                    }
                }
            }

            Item_UpdatePosition(item);

            if (done == 4) {
                item->window.flags &= ~WINDOW_INTRANSITION;
            }
        }
    }

    if (item->window.ownerDrawFlags && DC->ownerDrawVisible) {
        if (!DC->ownerDrawVisible(item->window.ownerDrawFlags)) {
            item->window.flags &= ~WINDOW_VISIBLE;
        } else {
            item->window.flags |= WINDOW_VISIBLE;
        }
    }

    if (item->cvarFlags & (ITEM_CVAR_SHOW | ITEM_CVAR_HIDE)) {
        if (!Item_EnableShowViaCvar(item, ITEM_CVAR_SHOW)) {
            return;
        }
    }

    if (!(item->window.flags & WINDOW_VISIBLE)) {
        return;
    }

    // the item's cvar names the background shader
    if (item->window.style == WINDOW_STYLE_SHADER_NO_TINT) {
        char shaderName[1024];

        DC->getCVarString(item->cvar, shaderName, sizeof(shaderName));
        item->window.background = DC->registerShaderNoMip(shaderName, item->loadMode);
    }

    // paint the rect first..
    Window_Paint(&item->window, parent->fadeAmount, parent->fadeInAmount, parent->fadeClamp, parent->fadeCycle);

    if (debugMode) {
        vec4_t color;
        rectDef_t *r = Item_CorrectedTextRect(item);
        color[1] = color[3] = 1;
        color[0] = color[2] = 0;
        DC->drawRect(r->x, r->y, r->w, r->h, 1, color);
    }

    if (item->window.style == WINDOW_STYLE_SHADER_NO_TINT) {
        return;
    }

    switch (item->type) {
    case ITEM_TYPE_OWNERDRAW:
        Item_OwnerDraw_Paint(item);
        break;
    case ITEM_TYPE_TEXT:
    case ITEM_TYPE_BUTTON:
        Item_Text_Paint(item);
        break;
    case ITEM_TYPE_EDITFIELD:
    case ITEM_TYPE_NUMERICFIELD:
    case ITEM_TYPE_UPREDITFIELD:
        Item_TextField_Paint(item);
        break;
    case ITEM_TYPE_LISTBOX:
        Item_ListBox_Paint(item);
        break;
    case ITEM_TYPE_MODEL:
    case ITEM_TYPE_MENUMODEL:
        Item_Model_Paint(item);
        break;
    case ITEM_TYPE_YESNO:
        Item_YesNo_Paint(item);
        break;
    case ITEM_TYPE_MULTI:
        Item_Multi_Paint(item);
        break;
    case ITEM_TYPE_BIND:
        Item_Bind_Paint(item);
        break;
    case ITEM_TYPE_SLIDER:
        Item_Slider_Paint(item);
        break;
    default:
        break;
    }
}
