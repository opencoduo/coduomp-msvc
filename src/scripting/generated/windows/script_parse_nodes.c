#include "client/engine/scripting/script_compile.h"

#include <stddef.h>

/* Source: CoDUOMP.exe 0x00482050..0x004820cc. */
sval_u node6(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5, sval_u val6)
{
    sval_u result;

    result.node = Hunk_AllocateTempMemoryHighInternal(7 * sizeof(sval_u));
    result.node[0].type = type;
    result.node[1] = val1;
    result.node[2] = val2;
    result.node[3] = val3;
    result.node[4] = val4;
    result.node[5] = val5;
    result.node[6] = val6;
    return result;
}

/* Source: CoDUOMP.exe 0x004820d0..0x0048217a. A list is a two-word header
 * {first item, last item}; an item is {value, next}. */
sval_u linked_list_end(sval_u val1)
{
    sval_u *node;
    sval_u result;

    node = Hunk_AllocateTempMemoryHighInternal(2 * sizeof(sval_u));
    node[0] = val1;
    node[1].node = NULL;

    result.node = Hunk_AllocateTempMemoryHighInternal(2 * sizeof(sval_u));
    result.node[0].node = node;
    result.node[1].node = node;
    return result;
}

/* Source: CoDUOMP.exe 0x00482180..0x004821dc. */
sval_u prepend_node(sval_u val1, sval_u val2)
{
    sval_u *node;

    node = Hunk_AllocateTempMemoryHighInternal(2 * sizeof(sval_u));
    node[0] = val1;
    node[1] = val2.node[0];
    val2.node[0].node = node;
    return val2;
}

/* Source: CoDUOMP.exe 0x004821e0..0x00482245. */
sval_u append_node(sval_u val1, sval_u val2)
{
    sval_u *node;

    node = Hunk_AllocateTempMemoryHighInternal(2 * sizeof(sval_u));
    node[0] = val2;
    node[1].node = NULL;
    val1.node[1].node[1].node = node;
    val1.node[1].node = node;
    return val1;
}

/* Source: CoDUOMP.exe 0x00482250..0x00482268.
 * The same-module Mac build does not retain this helper, so the exact original
 * source name is unavailable; ScriptParse_ConcatLists describes its proven
 * operation: the second list's items follow the first list's last item.
 * Retail keeps it cdecl although no retail code calls it: LTCG does not
 * pass by-value sval_u unions in registers. */
sval_u ScriptParse_ConcatLists(sval_u val1, sval_u val2)
{
    val1.node[1].node[1] = val2.node[0];
    val1.node[1] = val2.node[1];
    return val1;
}
