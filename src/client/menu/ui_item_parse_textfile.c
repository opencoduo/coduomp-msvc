// Source: uo_cgame_mp_x86.dll 0x30058f70..0x30058fee;
//         uo_ui_mp_x86.dll    0x4001aae0..0x4001ab5e.
// The transformation is identical; the original inlined parser trap uses the
// owning module's command number (cgame 99, UI 76), now isolated behind the
// canonical trap_PC_ReadToken boundary.

#include "ui_parse.h"
#include "ui_memory.h"

qboolean ItemParse_textfile(itemDef_t *item, int handle)
{
    pc_token_t token;

    if (!trap_PC_ReadToken(handle, &token))
        return qfalse;
    item->text = String_Alloc(DC->resolveTextToken(token.string));
    return qtrue;
}
