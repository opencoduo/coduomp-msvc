#include "../client_recovered.h"
#include "../globals.h"

// Source: uo_cgame_mp_x86.dll 0x30018a90..0x30018bbe
//
// CG_DrawDisconnect — Q3 cg_draw.c shape: when the oldest buffered usercmd is
// newer than the snapshot's command time (and not ahead of cg.time), draws the
// centered localized CGAME_CONNECTIONINTERRUPTED text and, blinking on cg.time
// bit 9, the gfx/2d/net.tga icon. The width passes through a float before the
// integer centering (FILD/_ftol2).

#define CMD_BACKUP 128
#define CG_DISCONNECT_SCALE (1.0f / 3)
#define CG_DISCONNECT_TEXT_Y 100
#define CG_DISCONNECT_FONT 0
#define CG_DISCONNECT_STYLE 3
#define CG_DISCONNECT_ICON_SIZE 48
#define CG_DISCONNECT_ICON_X 296
#define CG_DISCONNECT_ICON_Y 416

void CG_DrawDisconnect(void)
{
    vec4_t color;
    int cmdNum;
    usercmd_t cmd;
    const char *s;
    float x, w;

    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = 1.0f;

    cmdNum = trap_GetCurrentCmdNumber() - CMD_BACKUP + 1;
    trap_GetUserCmd(cmdNum, &cmd);
    if (cmd.commandTime <= cg.snap->ps.commandTime || cmd.commandTime > cg.time) {
        return;
    }

    s = CG_SafeTranslateString("CGAME_CONNECTIONINTERRUPTED");
    w = trap_R_Text_Width(s, CG_DISCONNECT_FONT, CG_DISCONNECT_SCALE, 0);
    x = (640 - (int)w) / 2;
    trap_R_Text_Paint(x, CG_DISCONNECT_TEXT_Y, CG_DISCONNECT_FONT, CG_DISCONNECT_SCALE, color, s, 0, 0,
                      CG_DISCONNECT_STYLE);

    if ((cg.time >> 9) & 1) {
        return;
    }

    CG_DrawPic(CG_DISCONNECT_ICON_X, CG_DISCONNECT_ICON_Y, CG_DISCONNECT_ICON_SIZE, CG_DISCONNECT_ICON_SIZE,
               trap_R_RegisterShader("gfx/2d/net.tga", R_IMAGE_TRACK_HUD));
}
