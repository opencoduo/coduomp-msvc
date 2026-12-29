#ifndef UI_LISTBOX_BINDING_H
#define UI_LISTBOX_BINDING_H

/* uo_ui_mp_x86.dll: Item_ListBox_HandleKey (0x14fe0) and Item_ListBox_Paint
 * (0x19230) resynchronize the server-browser selection through
 * UI_SyncServerListSelection (0xf140); the cgame copies of the shared listbox
 * code do not (default binding). */
void UI_SyncServerListSelection(itemDef_t *item);
#define MENU_LISTBOX_SYNC_SELECTION(item) UI_SyncServerListSelection(item)

#endif
