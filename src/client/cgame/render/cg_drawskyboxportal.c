// Source: uo_cgame_mp_x86.dll 0x30041e20..0x3004210b
//
// CG_DrawSkyBoxPortal — temporarily replace the current refdef with the skybox
// portal origin/fog state from config string 10, submit that scene, then restore the
// caller's complete 80-byte refdef prefix.
// The diagnostic strings identify the exact same-module
// PPC symbol CG_DrawSkyBoxPortal.

#include "../client_recovered.h"
#include "reference_client_crt.h"
#include "../globals.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum {
    CS_SKYBOX_PORTAL = 10,
    CG_SKYBOX_FOG_MODE = 2
};

/* RTCW/ET CG_DrawSkyBoxPortal without the zoom handling; CoD calls CG_GetViewFov. */
void CG_DrawSkyBoxPortal(void)
{
    refdef_t backuprefdef;
    float fov_x;
    float x;
    char *cstr;
    char *token;
    vec4_t fogColor;
    int fogStart;
    int fogEnd;

    cstr = (char *)CG_ConfigString(CS_SKYBOX_PORTAL);
    if (!cstr || !strlen(cstr)) {
        /* no skybox in this map */
        return;
    }

    backuprefdef = cg.refdef;

    if (cg_skybox.integer) {
        token = Com_ParseOnLine(&cstr);
        if (!token || !token[0]) {
            CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring\n");
        }
        cg.refdef.vieworg[0] = atof(token);

        token = Com_ParseOnLine(&cstr);
        if (!token || !token[0]) {
            CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring\n");
        }
        cg.refdef.vieworg[1] = atof(token);

        token = Com_ParseOnLine(&cstr);
        if (!token || !token[0]) {
            CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring\n");
        }
        cg.refdef.vieworg[2] = atof(token);

        token = Com_ParseOnLine(&cstr);
        if (!token || !token[0]) {
            CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring\n");
        }
        atoi(token);

        /* setup fog the first time, ignore this part of the configstring after that */
        token = Com_ParseOnLine(&cstr);
        if (!token || !token[0]) {
            CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring.  No fog state\n");
        } else {
            if (atoi(token)) {
                /* this camera has fog */
                token = Com_ParseOnLine(&cstr);
                if (!token || !token[0]) {
                    CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring.  No fog[0]\n");
                }
                fogColor[0] = atof(token);

                token = Com_ParseOnLine(&cstr);
                if (!token || !token[0]) {
                    CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring.  No fog[1]\n");
                }
                fogColor[1] = atof(token);

                token = Com_ParseOnLine(&cstr);
                if (!token || !token[0]) {
                    CG_Error("CG_DrawSkyBoxPortal: error parsing skybox configstring.  No fog[2]\n");
                }
                fogColor[2] = atof(token);

                token = Com_ParseOnLine(&cstr);
                if (!token || !token[0]) {
                    fogStart = 0;
                } else {
                    fogStart = atoi(token);
                }

                token = Com_ParseOnLine(&cstr);
                if (!token || !token[0]) {
                    fogEnd = 0;
                } else {
                    fogEnd = atoi(token);
                }

                trap_R_SetFog(CG_SKYBOX_FOG_MODE, fogStart, fogEnd, fogColor[0], fogColor[1], fogColor[2], 1.1f);
                cg_skyboxFogConfigured = qtrue;
            } else {
                if (!cg_skyboxFogConfigured) {
                    /* init to null */
                    trap_R_SetFog(CG_SKYBOX_FOG_MODE, 0, 0, 0, 0, 0, 0);
                    cg_skyboxFogConfigured = qtrue;
                }
            }
        }

        fov_x = CG_GetViewFov();
        cg.refdef.fov_x = fov_x;
        x = cg.refdef.width / tan(fov_x * 0.0087266462f); /* pi / 360 */
        cg.refdef.fov_y = (float)atan2(cg.refdef.height, x) * HALF_RAD_TO_DEG;
        cg.refdef.rdflags |= RDF_SKYBOX_PORTAL | RDF_SKYBOX_PORTAL_ACTIVE;
    } else {
        cg.refdef.rdflags &= ~RDF_SKYBOX_PORTAL_ACTIVE;
        cg.refdef.rdflags |= RDF_SKYBOX_PORTAL;
    }

    cg.refdef.time = cg.time;

    /* draw the skybox */
    trap_R_RenderScene(&cg.refdef);

    cg.refdef = backuprefdef;
}
