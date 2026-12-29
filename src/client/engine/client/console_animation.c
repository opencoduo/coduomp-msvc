#include "console.h"

#include "cgame.h"

/* Exact float stored at CoDUOMP.exe 0x005b9b44 (0x3a83126f), representing
 * the milliseconds-to-seconds scale 0.001f. */
#define CON_MSEC_TO_SECONDS 0.0010000000474974513f

/* Source: CoDUOMP.exe 0x0040b2a0..0x0040b33d.
 * Name and signature: exact same-module Mac symbol Con_DrawConsole. */
void Con_DrawConsole(void)
{
    Con_CheckResize();

    switch (cls.state) {
    case CA_DISCONNECTED:
        if (!(cls.keyCatchers & (KEYCATCH_UI | KEYCATCH_CGAME))) {
            Con_DrawSolidConsole(1.0f);
            return;
        }
        break;
    case CA_LOADING:
        if (con_debug->integer && !(cls.keyCatchers & KEYCATCH_UI))
            Con_DrawSolidConsole(1.0f);
        return;
    case CA_ACTIVE:
        if (con.displayFrac == 0.0f)
            return;
        if (con_debug->integer == 2) {
            Con_DrawSolidConsole(con.displayFrac * 2.0f);
            return;
        }
        break;
    }

    if (con.displayFrac != 0.0f)
        Con_DrawSolidConsole(con.displayFrac);
}

/* Source: CoDUOMP.exe 0x0040b340..0x0040b401.
 * Name and signature: exact same-module Mac symbol Con_RunConsole. */
void Con_RunConsole(void)
{
    con.finalFrac = (cls.keyCatchers & KEYCATCH_CONSOLE) != 0 ? 0.5f : 0.0f;

    if (con.finalFrac < con.displayFrac) {
        const float animationStep =
            (float)cls.realFrametime * con_conspeed->value *
            CON_MSEC_TO_SECONDS;
        con.displayFrac -= animationStep;
        if (con.finalFrac > con.displayFrac)
            con.displayFrac = con.finalFrac;
    } else if (con.finalFrac > con.displayFrac) {
        const float animationStep =
            (float)cls.realFrametime * con_conspeed->value *
            CON_MSEC_TO_SECONDS;
        con.displayFrac += animationStep;
        if (con.finalFrac < con.displayFrac)
            con.displayFrac = con.finalFrac;
    }
}
