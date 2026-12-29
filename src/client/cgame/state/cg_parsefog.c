// Source: uo_cgame_mp_x86.dll 0x300384c0..0x3003878b

#include "../client_recovered.h"
#include "reference_client_crt.h"
#include "../globals.h"

/* Renderer fog commands and fog types passed to trap_R_SetFog (RTCW
 * glfogType_t usage; the retail values are the pushed immediates). */
#define CG_FOG_TYPE_NONE 3
#define CG_FOG_TYPE_MAP 4
#define CG_FOG_CMD_SWITCHFOG 8

/*
 * CG_ParseFog — parse CS_FOGVARS (RTCW cg_servercmds.c shape): near, far,
 * density, r, g, b and a transition time. An empty far token switches the map
 * fog off with the near value as the switch time; otherwise the map fog is set
 * and then switched to over the parsed time. Both conversions are plain _ftol2
 * truncations.
 */
void CG_ParseFog(void)
{
    char *info;
    char *token;
    float ne, fa, r, g, b, density;
    int time;

    info = (char *)CG_ConfigString(CS_FOGVARS);

    token = Com_Parse(&info);
    ne = atof(token);
    token = Com_Parse(&info);
    if (!token || !token[0]) {
        trap_R_SetFog(CG_FOG_CMD_SWITCHFOG, CG_FOG_TYPE_NONE, (int)ne, 0, 0, 0, 0);
        return;
    }
    fa = atof(token);
    token = Com_Parse(&info);
    density = atof(token);
    token = Com_Parse(&info);
    r = atof(token);
    token = Com_Parse(&info);
    g = atof(token);
    token = Com_Parse(&info);
    b = atof(token);
    token = Com_Parse(&info);
    time = atoi(token);

    trap_R_SetFog(CG_FOG_TYPE_MAP, (int)ne, (int)fa, r, g, b, density);
    trap_R_SetFog(CG_FOG_CMD_SWITCHFOG, CG_FOG_TYPE_MAP, time, 0, 0, 0, 0);
}
