/* Retail engine vertex-buffer allocator translation unit (0x0c8820..0x0c9140): renderer_vbo.c
 * piece 2, R_CreateBufferARB..R_MemInfo_f. Its literals ("Video: %.2f / %.2f MB (%.1f%%)\n" .. "^3No AGP memory
 * available ...", R_MemInfo_f's first) sit between tr_lightvis's run and win_qgl's "*** CLOSING LOG ***" in retail
 * .rdata, so the pieces are a unit of their own linked between the two. */
#define Q_UNIT_PIECES
#define RENDERER_VBO_C_PIECE 2
#include "client/engine/renderer/renderer_vbo.c"
#undef RENDERER_VBO_C_PIECE
