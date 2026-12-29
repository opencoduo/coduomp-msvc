#include "../client_recovered.h"
#include "../globals.h"

#include <stdint.h>

// Source: uo_cgame_mp_x86.dll 0x30018770..0x30018a0a
//
// CG_DrawChatMessages: draw the team-chat scroll ring at the top-left of the HUD.
// Each still-visible ring line (teamChatMsgs[]) is drawn as a dim, fading
// full-width hudColorBar background strip with the wrapped chat text over it.
// This is the id-Tech CG_DrawChatMessages, drawn every visible frame by
// CG_Draw2D (0x3001bfe0, calls at 0x3001c047 and 0x3001c074).
// The prior caller-observed
// name CG_DrawWarmup is likewise wrong. The identity is proven by the exclusive
// team-chat state it touches: cg_chatHeight.integer (clamp), teamChatPos /
// teamChatLastPos (the scroll ring cursors), teamChatMsgTimes[] (per-line
// timestamps), cg_chatTime.integer / cg_chatTime.value (the fade window),
// teamChatMsgs[] (the 8x271-byte line ring), and the cgs.media hudColorBar
// shader (0x3044b6c0) used for the background strip.
//
// Constants (dumped via objdump -s -j .rdata):
//   0x3007bce0 = 1.0f   0x3007bcec = 0.0f    0x3007bda4 = 10.0f (row height)
//   0x3007be0c = 0.6f (bar alpha scale)      0x3007be58 = 0.25f (bar color dim)
//   0x3007bf40 = 0x3ba3d70a = 0.005f (fade ramp, 1/200)
//   0x3007bf44 = 0x43480000 = 200.0f (fade knee)
//   immediates: 0x3e555555 = 0.20833333f = 1/4.8 (text scale),
//               0x41000000 = 8.0f (text x-origin / glyph size)
//
// Traps issued directly through the VM syscall pointer *0x30085e9c:
//   0x5f  CG_CL_LOOKUP_COLOR  : resolve a "^N" color-code digit -> RGBA vector (out ptr)
//   0x34  CG_R_TEXT_WIDTH  : R_TextWidth-style text metric (used to size the strip)
//   0x48  CG_R_SETCOLOR (72): set the 2D draw color for the following draws
//   0x36  CG_R_TEXT_PAINT  : the 2D text/string draw
//   plus CG_R_DRAWSTRETCHPIC via trap_R_DrawStretchPic (0x3003e0f0) for the strip.
//
// Every screen coordinate is scaled from the 480x640 virtual space to real
// pixels via cgs.screenXScale / cgs.screenYScale, exactly like CG_DrawPic.
//
// The dense per-line ESP-relative stack shuffling was resolved by tracking the
// frame pointer through the loop body; the slot roles below are base-relative
// (base = the loop-top ESP), not the raw [ESP+X] literals.
void CG_DrawChatMessages(void)
{
    int chatHeight;
    int i;
    float alpha;
    float fade;
    float y;
    float w;
    char *msg;
    vec4_t hcolor;

    if (cg_chatHeight.integer < TEAMCHAT_HEIGHT) {
        chatHeight = cg_chatHeight.integer;
    } else {
        chatHeight = TEAMCHAT_HEIGHT;
    }
    if (chatHeight <= 0) {
        return;
    }

    if (cgs.teamLastChatPos != cgs.teamChatPos) {
        if (cg.time - cgs.teamChatMsgTimes[cgs.teamLastChatPos % chatHeight] > cg_chatTime.integer) {
            cgs.teamLastChatPos++;
        }

        for (i = cgs.teamChatPos - 1; i >= cgs.teamLastChatPos; i--) {
            fade = cg_chatTime.value - (cg.time - cgs.teamChatMsgTimes[i % chatHeight]);
            if (fade > 200.0f) {
                alpha = 1.0f;
            } else {
                alpha = fade * 0.005f;
                if (alpha <= 0.0f) {
                    continue;
                }
            }

            msg = cgs.teamChatMsgs[i % chatHeight];
            if (msg && msg[0] == '^' && msg[1] && msg[1] != '^' && msg[1] >= '0' && msg[1] <= '9') {
                trap_CL_LookupColor((unsigned char)msg[1], hcolor);
            } else {
                hcolor[0] = 1.0f;
                hcolor[1] = 1.0f;
                hcolor[2] = 1.0f;
            }

            hcolor[0] *= 0.25f;
            hcolor[1] *= 0.25f;
            hcolor[2] *= 0.25f;
            hcolor[3] = alpha * 0.6f;
            y = (i - cgs.teamChatPos) * 10 + 84;
            w = trap_R_Text_Width(msg, 0, 0.20833333f, 0) + 24;
            trap_R_SetColor(hcolor);
            CG_DrawPic(0, y, w, 10, cgs.media.hudColorBar);

            hcolor[0] = 1.0f;
            hcolor[1] = 1.0f;
            hcolor[2] = 1.0f;
            hcolor[3] = alpha;
            trap_R_Text_Paint(8, (i - cgs.teamChatPos) * 10 + 93, 0, 0.20833333f, hcolor, msg, 0, 0, 3);
        }
        trap_R_SetColor(NULL);
    }
}

