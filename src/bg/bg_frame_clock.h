#ifndef BG_FRAME_CLOCK_H
#define BG_FRAME_CLOCK_H

#include <stdint.h>

/*
 * bg_t -- small 12-byte global timing state shared by the BG animation and
 * controller bodies. Game: `bg` at ELF RVA 0x136a60; G_InitGame memsets it to
 * zero and G_RunFrame writes all three fields. Cgame: `bg` at
 * uo_cgame_mp_x86.dll 0x3053a030..0x3053a03b.
 *
 * RECOVERED(UO-GAME-UNK-0142): field names are recovered.
 */
typedef struct bg_s {
    int32_t time;                        /* +0x00, set to levelTime */
    int32_t levelFrameTime;              /* +0x04, DAT_00146a64, set to levelTime */
    int32_t frameTime;                   /* +0x08, DAT_00146a68, frame delta msec */
} bg_t;

#endif
