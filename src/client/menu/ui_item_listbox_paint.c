// Sources: uo_cgame_mp_x86.dll 0x300576d0..0x30057e19 and
//          uo_ui_mp_x86.dll    0x40019230..0x40019989.
// The operation graphs agree after instruction scheduling, alignment, and
// rebasing. UI additionally calls UI_SyncServerListSelection on the vertical
// path; the target adapter preserves that original module-specific edge.
//
// Item_ListBox_Paint — Q3 ui_shared.c shape: paint a listbox's scrollbar and
// visible rows. UO uses integer count/index, the Item_GetListBoxDef accessor,
// clamps the vertical start position to the visible row count, and draws column
// images and text at its own offsets. The vertical path sets x and y once before
// the element-style test: retail then hoists the image loop's x bits into EBX and
// reloads count (0x30057aee); per-arm assignments keep count in EBX instead.
// The vertical image loop keeps Q3's
// elementWidth subtraction against an elementHeight test.
// Item arrives in EAX.

#include "ui_runtime.h"

#include "ui_menu_globals.h"
#include "ui_listbox_binding.h"

#include <stdint.h>

extern displayContextDef_t *DC;

void Item_ListBox_Paint(itemDef_t *item)
{
    float x, y, size, thumb;
    int count, i;
    qhandle_t image;
    qhandle_t optionalImage;
    listBoxDef_t *listPtr = Item_GetListBoxDef(item);

    if (!listPtr) {
        return;
    }

    // the listbox is horizontal or vertical and has a fixed size scroll bar going either direction
    // elements are enumerated from the DC and either text or image handles are acquired from the DC as well
    // textscale is used to size the text, textalignx and textaligny are used to size image elements
    // there is no clipping available so only the last completely visible item is painted
    count = DC->feederCount(item->special);
    // default is vertical if horizontal flag is not here
    if (item->window.flags & WINDOW_HORIZONTAL) {
        // draw scrollbar in bottom of the window
        // bar
        x = item->window.rect.x + 1;
        y = item->window.rect.y + item->window.rect.h - SCROLLBAR_SIZE - 1;
        DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->scrollBarArrowLeft);
        x += SCROLLBAR_SIZE - 1;
        size = item->window.rect.w - (SCROLLBAR_SIZE * 2);
        DC->drawHandlePic(x, y, size + 1, SCROLLBAR_SIZE, DC->scrollBar);
        x += size - 1;
        DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->scrollBarArrowRight);
        // thumb
        thumb = Item_ListBox_ThumbDrawPosition(item);
        if (thumb > x - SCROLLBAR_SIZE - 1) {
            thumb = x - SCROLLBAR_SIZE - 1;
        }
        DC->drawHandlePic(thumb, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->scrollBarThumb);
        //
        listPtr->endPos = listPtr->startPos;
        size = item->window.rect.w - 2;
        // items
        // size contains max available space
        if (listPtr->elementStyle == LISTBOX_ELEMENT_IMAGE) {
            x = item->window.rect.x + 1;
            y = item->window.rect.y + 1;
            for (i = listPtr->startPos; i < count; i++) {
                // always draw at least one
                // which may overdraw the box if it is too small for the element
                image = DC->feederItemImage(item->special, i);
                if (image) {
                    DC->drawHandlePic(x + 1, y + 1, listPtr->elementWidth - 2, listPtr->elementHeight - 2, image);
                }

                if (i == item->cursorPos) {
                    DC->drawRect(x, y, listPtr->elementWidth - 1, listPtr->elementHeight - 1,
                                 item->window.borderSize, item->window.borderColor);
                }

                size -= listPtr->elementWidth;
                if (size < listPtr->elementWidth) {
                    listPtr->drawPadding = size;
                    break;
                }
                x += listPtr->elementWidth;
                listPtr->endPos++;
            }
        }
    } else {
        MENU_LISTBOX_SYNC_SELECTION(item);
        // draw scrollbar to right side of the window
        x = item->window.rect.x + item->window.rect.w - SCROLLBAR_SIZE - 1;
        y = item->window.rect.y + 1;
        DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->scrollBarArrowUp);
        y += SCROLLBAR_SIZE - 1;

        listPtr->endPos = listPtr->startPos;
        size = item->window.rect.h - (SCROLLBAR_SIZE * 2);
        DC->drawHandlePic(x, y, SCROLLBAR_SIZE, size + 1, DC->scrollBar);
        y += size - 1;
        DC->drawHandlePic(x, y, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->scrollBarArrowDown);
        // thumb
        thumb = Item_ListBox_ThumbDrawPosition(item);
        if (thumb > y - SCROLLBAR_SIZE - 1) {
            thumb = y - SCROLLBAR_SIZE - 1;
        }
        DC->drawHandlePic(x, thumb, SCROLLBAR_SIZE, SCROLLBAR_SIZE, DC->scrollBarThumb);

        // adjust size for item painting
        size = item->window.rect.h - 2;
        x = item->window.rect.x + 1;
        y = item->window.rect.y + 1;
        if (listPtr->elementStyle == LISTBOX_ELEMENT_IMAGE) {
            if (count) {
                int visible = size / listPtr->elementHeight;

                if (listPtr->startPos > count - visible + 1) {
                    listPtr->startPos = count - visible + 1;
                }
            }
            if (listPtr->startPos < 0) {
                listPtr->startPos = 0;
            }
            for (i = listPtr->startPos; i < count; i++) {
                // always draw at least one
                // which may overdraw the box if it is too small for the element
                image = DC->feederItemImage(item->special, i);
                if (image) {
                    DC->drawHandlePic(x + 1, y + 1, listPtr->elementWidth - 2, listPtr->elementHeight - 2, image);
                }

                if (i == item->cursorPos) {
                    DC->drawRect(x, y, listPtr->elementWidth - 1, listPtr->elementHeight - 1,
                                 item->window.borderSize, item->window.borderColor);
                }

                listPtr->endPos++;
                size -= listPtr->elementWidth;
                if (size < listPtr->elementHeight) {
                    listPtr->drawPadding = listPtr->elementHeight - size;
                    break;
                }
                y += listPtr->elementHeight;
            }
        } else {
            if (count) {
                int visible = size / listPtr->elementHeight;

                if (listPtr->startPos > count - visible + 1) {
                    listPtr->startPos = count - visible + 1;
                }
            }
            if (listPtr->startPos < 0) {
                listPtr->startPos = 0;
            }
            for (i = listPtr->startPos; i < count; i++) {
                const char *text;
                // always draw at least one
                // which may overdraw the box if it is too small for the element

                if (listPtr->numColumns > 0) {
                    int j;

                    for (j = 0; j < listPtr->numColumns; j++) {
                        text = DC->feederItemText(item->special, i, j, &optionalImage);
                        if (optionalImage >= 0) {
                            DC->drawHandlePic(listPtr->columnInfo[j].pos + x + 2, y + 3,
                                              listPtr->columnInfo[j].width, listPtr->columnInfo[j].width,
                                              optionalImage);
                        } else if (text) {
                            DC->drawText(listPtr->columnInfo[j].pos + item->textalignx + x + 4,
                                         item->textaligny + listPtr->elementHeight + y, item->font,
                                         item->textscale, item->window.foreColor, text, 0,
                                         listPtr->columnInfo[j].maxChars, item->textStyle);
                        }
                    }
                } else {
                    text = DC->feederItemText(item->special, i, 0, &optionalImage);
                    if (optionalImage >= 0) {
                        //DC->drawHandlePic(x + 4 + listPtr->elementHeight, y, listPtr->columnInfo[j].width, listPtr->columnInfo[j].width, optionalImage);
                    } else if (text) {
                        DC->drawText(x + 4, y + listPtr->elementHeight, item->font, item->textscale,
                                     item->window.foreColor, text, 0, 0, item->textStyle);
                    }
                }

                if (i == item->cursorPos) {
                    DC->fillRect(x + 2, y + 2, item->window.rect.w - SCROLLBAR_SIZE - 4, listPtr->elementHeight,
                                 item->window.outlineColor);
                }

                size -= listPtr->elementHeight;
                if (size < listPtr->elementHeight) {
                    listPtr->drawPadding = listPtr->elementHeight - size;
                    break;
                }
                listPtr->endPos++;
                y += listPtr->elementHeight;
            }
        }
    }
}
