#include "client/engine/scripting/script_compile.h"

#include <stddef.h>

/* Source: CoDUOMP.exe 0x00481c60..0x00481c60.
 * Same-module Mac identity: node1_. The retained Windows body is a bare RET:
 * all parser uses are inlined, and their proved action is the dword identity
 * expressed here. */
sval_u node1_(int val1)
{
    sval_u result;

    result.intValue = val1;
    return result;
}

/* Source: CoDUOMP.exe 0x00481c70..0x00481c70.
 * Same-module Mac identity: node_pos. Its inlined parser uses prove the
 * identical source-position dword operation. */
sval_u node_pos(unsigned int pos)
{
    sval_u result;

    result.sourcePosValue = pos;
    return result;
}

/* Source: CoDUOMP.exe 0x00481c80..0x00481cd2. */
sval_u node0(int type)
{
    sval_u result;

    result.node = Hunk_AllocateTempMemoryHighInternal(sizeof(sval_u));
    result.node[0].type = type;
    return result;
}

/* Source: CoDUOMP.exe 0x00481ce0..0x00481d39. */
sval_u node1(int type, sval_u val1)
{
    sval_u result;

    result.node = Hunk_AllocateTempMemoryHighInternal(2 * sizeof(sval_u));
    result.node[0].type = type;
    result.node[1] = val1;
    return result;
}

/* Source: CoDUOMP.exe 0x00481d40..0x00481da0. */
sval_u node2(int type, sval_u val1, sval_u val2)
{
    sval_u result;

    result.node = Hunk_AllocateTempMemoryHighInternal(3 * sizeof(sval_u));
    result.node[0].type = type;
    result.node[1] = val1;
    result.node[2] = val2;
    return result;
}

/* Source: CoDUOMP.exe 0x00481db0..0x00481e09.
 * Two-word record without a kind word: an expression and its source
 * position in the grammar's positioned-expression lists. */
sval_u node2_(sval_u val1, sval_u val2)
{
    sval_u result;

    result.node = Hunk_AllocateTempMemoryHighInternal(2 * sizeof(sval_u));
    result.node[0] = val1;
    result.node[1] = val2;
    return result;
}

/* Source: CoDUOMP.exe 0x00481e10..0x00481e77. */
sval_u node3(int type, sval_u val1, sval_u val2, sval_u val3)
{
    sval_u result;

    result.node = Hunk_AllocateTempMemoryHighInternal(4 * sizeof(sval_u));
    result.node[0].type = type;
    result.node[1] = val1;
    result.node[2] = val2;
    result.node[3] = val3;
    return result;
}

/* Source: CoDUOMP.exe 0x00481e80..0x00481ee0.
 * The `node3_` identity follows the proved `node2_` raw-record overload and
 * the node0..node6 constructor family. The same-module Mac linker discarded
 * this unused overload. */
sval_u node3_(sval_u val1, sval_u val2, sval_u val3)
{
    sval_u result;

    result.node = Hunk_AllocateTempMemoryHighInternal(3 * sizeof(sval_u));
    result.node[0] = val1;
    result.node[1] = val2;
    result.node[2] = val3;
    return result;
}

/* Source: CoDUOMP.exe 0x00481ef0..0x00481f5e. */
sval_u node4(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4)
{
    sval_u result;

    result.node = Hunk_AllocateTempMemoryHighInternal(5 * sizeof(sval_u));
    result.node[0].type = type;
    result.node[1] = val1;
    result.node[2] = val2;
    result.node[3] = val3;
    result.node[4] = val4;
    return result;
}

/* Source: CoDUOMP.exe 0x00481f60..0x00481fc7.
 * Four-word counterpart to node3_. The Windows linker kept
 * this unused out-of-line body even though all live parser uses were inlined. */
sval_u node4_(sval_u val1, sval_u val2, sval_u val3, sval_u val4)
{
    sval_u result;

    result.node = Hunk_AllocateTempMemoryHighInternal(4 * sizeof(sval_u));
    result.node[0] = val1;
    result.node[1] = val2;
    result.node[2] = val3;
    result.node[3] = val4;
    return result;
}

/* Source: CoDUOMP.exe 0x00481fd0..0x00482045. */
sval_u node5(int type, sval_u val1, sval_u val2, sval_u val3, sval_u val4, sval_u val5)
{
    sval_u result;

    result.node = Hunk_AllocateTempMemoryHighInternal(6 * sizeof(sval_u));
    result.node[0].type = type;
    result.node[1] = val1;
    result.node[2] = val2;
    result.node[3] = val3;
    result.node[4] = val4;
    result.node[5] = val5;
    return result;
}
