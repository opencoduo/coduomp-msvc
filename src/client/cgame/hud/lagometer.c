// Source: uo_cgame_mp_x86.dll 0x30018bc0..0x30019043
//
// CG_DrawLagometer -- Q3 cg_draw.c: the frame interpolate/extrapolate graph,
// the snapshot latency/drop graph, the synchronous-client label and the
// connection-interrupted warning. Graph colours come from the client colour
// table (trap 95) by colour-code digit.

#include "../client_recovered.h"
#include "../globals.h"

#define MAX_LAGOMETER_PING 900
#define MAX_LAGOMETER_RANGE 300

#define SNAPFLAG_RATE_DELAYED 1

#define COLOR_RED '1'
#define COLOR_GREEN '2'
#define COLOR_YELLOW '3'
#define COLOR_BLUE '4'

void CG_DrawLagometer(void)
{
    int a, x, y, i;
    float v;
    float ax, ay, aw, ah, mid, range;
    int color;
    float vscale;
    vec4_t lagColor;

    if (cg_lagometer.integer && !cgs.localServer) {
        x = 640 - 55;
        y = 480 - 200;

        trap_R_SetColor(NULL);
        CG_DrawPic(x, y, 48, 48, cgs.media.lagometerShader);

        ax = x;
        ay = y;
        aw = 48;
        ah = 48;
        CG_AdjustFrom640(&ax, &ay, &aw, &ah);

        color = -1;
        range = ah / 3;
        mid = ay + range;

        vscale = range / MAX_LAGOMETER_RANGE;

        // draw the frame interpolate / extrapolate graph
        for (a = 0; a < aw; a++) {
            i = (lagometer.frameCount - 1 - a) & (LAG_SAMPLES - 1);
            v = lagometer.frameSamples[i];
            v *= vscale;
            if (v > 0) {
                if (color != 1) {
                    color = 1;
                    trap_CL_LookupColor(COLOR_YELLOW, lagColor);
                    trap_R_SetColor(lagColor);
                }
                if (v > range) {
                    v = range;
                }
                trap_R_DrawStretchPic(ax + aw - a, mid - v, 1, v, 0, 0, 0, 0, cgs.media.whiteShader);
            } else if (v < 0) {
                if (color != 2) {
                    color = 2;
                    trap_CL_LookupColor(COLOR_BLUE, lagColor);
                    trap_R_SetColor(lagColor);
                }
                v = -v;
                if (v > range) {
                    v = range;
                }
                trap_R_DrawStretchPic(ax + aw - a, mid, 1, v, 0, 0, 0, 0, cgs.media.whiteShader);
            }
        }

        // draw the snapshot latency / drop graph
        range = ah / 2;
        vscale = range / MAX_LAGOMETER_PING;

        for (a = 0; a < aw; a++) {
            i = (lagometer.snapshotCount - 1 - a) & (LAG_SAMPLES - 1);
            v = lagometer.snapshotSamples[i];
            if (v > 0) {
                if (lagometer.snapshotFlags[i].word & SNAPFLAG_RATE_DELAYED) {
                    if (color != 5) {
                        color = 5; // YELLOW for rate delay
                        trap_CL_LookupColor(COLOR_YELLOW, lagColor);
                        trap_R_SetColor(lagColor);
                    }
                } else {
                    if (color != 3) {
                        color = 3;
                        trap_CL_LookupColor(COLOR_GREEN, lagColor);
                        trap_R_SetColor(lagColor);
                    }
                }
                v = v * vscale;
                if (v > range) {
                    v = range;
                }
                trap_R_DrawStretchPic(ax + aw - a, ay + ah - v, 1, v, 0, 0, 0, 0, cgs.media.whiteShader);
            } else if (v < 0) {
                if (color != 4) {
                    color = 4; // RED for dropped snapshots
                    trap_CL_LookupColor(COLOR_RED, lagColor);
                    trap_R_SetColor(lagColor);
                }
                trap_R_DrawStretchPic(ax + aw - a, ay + ah - range, 1, range, 0, 0, 0, 0, cgs.media.whiteShader);
            }
        }

        trap_R_SetColor(NULL);

        if (cg_nopredict.integer || cg_synchronousClients.integer) {
            CG_DrawBigString((int)ax, (int)ay, "snc", 1.0f);
        }
    }

    CG_DrawDisconnect();
}
