#ifndef RENDERER_FOG_C_DECLS
#define RENDERER_FOG_C_DECLS
#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"

#include <string.h>
/* Declarations for objects defined in a later piece of this file. */
extern renderer_fog_t glfogsettings[R_FOG_SLOT_COUNT];
extern int32_t glfogNum;

#endif /* RENDERER_FOG_C_DECLS */

#if !defined(RENDERER_FOG_C_PIECE) || RENDERER_FOG_C_PIECE == 1
/* Original storage: nine 0x40-byte fog records at 0x04884de0 and the
 * selected fog index at 0x0389feac. RE_SaveFogState's 0x240-byte copy proves
 * that the storage is nine complete fog records; index 8 is interpreted
 * specially by R_SetFog rather than populated normally. RTCW names (glfog_t
 * slots FOG_NONE..FOG_CMD_SWITCHFOG match renderer_fog_slot_e). Retail keeps
 * glfogNum in the explicit-zero `.bss` run (0x0389feac, RTCW `= FOG_NONE`)
 * and glfogsettings first in the tr_main common group, ahead of tr and ri
 * (c1 symbol-hash order). skyboxportal is tr_scene's. */
/* Quake III tr_main.c data: retail allocates tr (0x04885020) and ri (0x04898c00) with these fog commons, between
 * the tr_scene and win_qgl common groups. */
trGlobals_t tr;
refimport_t ri;
renderer_fog_t glfogsettings[R_FOG_SLOT_COUNT];
int32_t glfogNum = 0;

/* Source: CoDUOMP.exe 0x004e2dd0..0x004e2f4e.
 * Name: same-module Mac symbol R_Fog. The Windows LTCG body receives fog in
 * ESI; this maintained signature restores its ordinary source-level argument. */
void R_Fog(renderer_fog_t *fog)
{
    float end;

    if (r_fog->integer == 0) {
        R_FogOff();
        return;
    }
    if (fog->registered == qfalse) {
        R_FogOff();
        return;
    }

    if (fog->density == 0.0f)
        fog->density = 1.0f;
    if (fog->hint == 0)
        fog->hint = GL_DONT_CARE;
    if (fog->mode == 0)
        fog->mode = GL_LINEAR;

    R_FogOn();

    if (fog->mode != glState.fogMode) {
        qglFogi(GL_FOG_MODE, fog->mode);
        glState.fogMode = fog->mode;
    }

    glState.fogColor[0] = fog->color[0];
    glState.fogColor[1] = fog->color[1];
    glState.fogColor[2] = fog->color[2];
    glState.fogColor[3] = fog->color[3];
    R_SetFogColor();

    if (fog->density != glState.fogDensity) {
        qglFogf(GL_FOG_DENSITY, fog->density);
        glState.fogDensity = fog->density;
    }
    if (glState.fogHint != fog->hint) {
        qglHint(GL_FOG_HINT, fog->hint);
        glState.fogHint = fog->hint;
    }
    if (glState.fogStart != fog->start) {
        qglFogf(GL_FOG_START, fog->start);
        glState.fogStart = fog->start;
    }

    if (r_zfar->value != 0.0f)
        end = r_zfar->value;
    else
        end = fog->end;
    if (end != glState.fogEnd) {
        qglFogf(GL_FOG_END, end);
        glState.fogEnd = end;
    }
}

/* Source: CoDUOMP.exe 0x004e2f50..0x004e2f72.
 * Name: same-module Mac symbol R_FogOff. */
void R_FogOff(void)
{
    if ((glState.glStateBits & GLS_FOG) == 0)
        return;

    qglDisable(GL_FOG);
    glState.glStateBits &= ~GLS_FOG;
}

/* Source: CoDUOMP.exe 0x004e2f80..0x004e2fce.
 * Name: same-module Mac symbol R_FogOn. */
void R_FogOn(void)
{
    if (backEnd.projection2D != qfalse ||
        (glState.glStateBits & GLS_FOG) != 0 || r_fog->integer == 0) {
        return;
    }

    if ((backEnd.refdef.rdflags & RDF_SKYBOX_PORTAL) != 0) {
        if (glfogsettings[R_FOG_PORTAL_VIEW].registered == qfalse)
            return;
    } else if (glfogNum == 0) {
        return;
    }

    qglEnable(GL_FOG);
    glState.glStateBits |= GLS_FOG;
}

/* Source: CoDUOMP.exe 0x004e2fd0..0x004e304c.
 * Name: same-module Mac symbol R_SetFogColor. */
void R_SetFogColor(void)
{
    vec4_t color;

    if (glfogNum == 0)
        return;

    if ((glState.glStateBits & GLS_DSTBLEND_BITS) == GLS_DSTBLEND_ONE) {
        color[0] = color[1] = color[2] = 0.0f;
    } else {
        color[0] = glState.fogColor[0] * tr.identityLight;
        color[1] = glState.fogColor[1] * tr.identityLight;
        color[2] = glState.fogColor[2] * tr.identityLight;
    }
    color[3] = glState.fogColor[3];
    qglFogfv(GL_FOG_COLOR, color);
}

/* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
void R_SetFog(int32_t fogIndex, int32_t fogStart, int32_t fogEnd,
              float red, float green, float blue, float density)
{
    /* Retail 0x004e3050 indexes glfogsettings[] directly at every access
     * rather than through a record pointer. */
    if (fogIndex != R_FOG_SWITCH_COMMAND) {
        if (fogStart == 0 && fogEnd == 0) {
            glfogsettings[fogIndex].registered = qfalse;
            return;
        }

        glfogsettings[fogIndex].start = (float)fogStart;
        glfogsettings[fogIndex].end = (float)fogEnd;
        glfogsettings[fogIndex].color[0] = red;
        glfogsettings[fogIndex].color[1] = green;
        glfogsettings[fogIndex].color[2] = blue;
        glfogsettings[fogIndex].color[3] = 1.0f;
        glfogsettings[fogIndex].clearScreen = qfalse;
        glfogsettings[fogIndex].drawSky = qtrue;

        /* Retail 0x004e30be..0x004e30da: fcomp 1.0 and a C0 test, so
         * unordered values also select exponential fog. */
        if (density >= 1.0f) {
            glfogsettings[fogIndex].mode = GL_LINEAR;
            glfogsettings[fogIndex].density = 1.0f;
        } else {
            glfogsettings[fogIndex].mode = GL_EXP;
            glfogsettings[fogIndex].density = density;
        }

        glfogsettings[fogIndex].registered = qtrue;
        glfogsettings[fogIndex].hint = GL_DONT_CARE;
        return;
    }

    if (fogStart == R_FOG_RESET_SLOT) {
        if (glfogsettings[R_FOG_WORLD_VIEW].registered != qfalse) {
            glfogsettings[R_FOG_TRANSITION_FROM] =
                glfogsettings[R_FOG_WORLD_VIEW];
        }
        memset(&glfogsettings[R_FOG_RESET_SLOT], 0,
               sizeof(glfogsettings[R_FOG_RESET_SLOT]));
        memset(&glfogsettings[R_FOG_TRANSITION_TO], 0,
               sizeof(glfogsettings[R_FOG_TRANSITION_TO]));
        glfogNum = 0;
        return;
    }

    if (glfogsettings[fogStart].registered != qtrue)
        return;

    glfogNum = fogStart;
    if (glfogsettings[R_FOG_WORLD_VIEW].registered != qfalse) {
        glfogsettings[R_FOG_TRANSITION_FROM] =
            glfogsettings[R_FOG_WORLD_VIEW];
    } else {
        glfogsettings[R_FOG_TRANSITION_FROM] = glfogsettings[fogStart];
    }
    glfogsettings[R_FOG_TRANSITION_TO] = glfogsettings[fogStart];

    if (fogEnd == 0) {
        glfogsettings[R_FOG_TRANSITION_TO].dirty = qtrue;
        glfogsettings[R_FOG_WORLD_VIEW].dirty = qtrue;
        glfogsettings[R_FOG_TRANSITION_TO].startTime = 0;
        glfogsettings[R_FOG_TRANSITION_TO].finishTime = 0;
    } else {
        glfogsettings[R_FOG_TRANSITION_TO].startTime =
            tr.refdef.time;
        glfogsettings[R_FOG_TRANSITION_TO].finishTime =
            tr.refdef.time + fogEnd;
    }
}

/* Source: CoDUOMP.exe 0x004e31f0..0x004e3239.
 * Name: same-module Mac symbol RE_SaveFogState. */
int32_t RE_SaveFogState(void *buffer, uint32_t bufferSize)
{
    renderer_fog_saved_state_t *state = buffer;

    if (bufferSize < sizeof(*state)) {
        ri.Error(ERR_DROP,
                 "couldn't save fog settings (%i bytes available, %i bytes needed)\n",
                 (int32_t)bufferSize, (int32_t)sizeof(*state));
    }

    memcpy(state->fogs, glfogsettings, sizeof(state->fogs));
    state->currentFogIndex = glfogNum;
    return (int32_t)sizeof(*state);
}

/* Source: CoDUOMP.exe 0x004e3240..0x004e3281.
 * Name: same-module Mac symbol RE_RestoreFogState. */
int32_t RE_RestoreFogState(const void *buffer, uint32_t bufferSize)
{
    const renderer_fog_saved_state_t *state = buffer;

    if (bufferSize < sizeof(*state)) {
        ri.Error(ERR_DROP,
                 "couldn't restore fog settings (savegame is probably corrupt or an old version)\n");
    }

    memcpy(glfogsettings, state->fogs, sizeof(state->fogs));
    glfogNum = state->currentFogIndex;
    return (int32_t)sizeof(*state);
}
#endif

#if !defined(RENDERER_FOG_C_PIECE) || RENDERER_FOG_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004e4200..0x004e4460.
 * Name: same-module Mac symbol R_SetFrameFog. Fog slots 6 and 7 are the
 * transition endpoints and slot 5 is the per-frame result. Mode changes
 * between exponential and linear fog are applied without interpolating their
 * incompatible parameterizations. */
void R_SetFrameFog(void)
{
    if (r_speeds->integer == 5) {
        if (!glfogsettings[R_FOG_TRANSITION_TO].registered) {
            ri.Printf(R_PRINT_ALL, "no fog - calc zFar: %0.1f\n",
                      tr.viewParms.zFar);
            return;
        }
    }

    /* still fading */
    if (glfogsettings[R_FOG_TRANSITION_TO].finishTime && glfogsettings[R_FOG_TRANSITION_TO].finishTime >= tr.refdef.time) {
        float lerpPos;
        int32_t fadeTime;

        /* RTCW shape: the two identical mode-change arms are tail-merged
         * at 0x004e4281/0x004e4291. */
        if (glfogsettings[R_FOG_TRANSITION_FROM].mode == GL_EXP && glfogsettings[R_FOG_TRANSITION_TO].mode == GL_LINEAR) {
            /* density to distance: no interpolation between dissimilar fogs */
            memcpy(&glfogsettings[R_FOG_WORLD_VIEW], &glfogsettings[R_FOG_TRANSITION_TO], sizeof(renderer_fog_t));
            glfogsettings[R_FOG_TRANSITION_TO].finishTime = 0;
        } else if (glfogsettings[R_FOG_TRANSITION_FROM].mode == GL_LINEAR && glfogsettings[R_FOG_TRANSITION_TO].mode == GL_EXP) {
            /* distance to density */
            memcpy(&glfogsettings[R_FOG_WORLD_VIEW], &glfogsettings[R_FOG_TRANSITION_TO], sizeof(renderer_fog_t));
            glfogsettings[R_FOG_TRANSITION_TO].finishTime = 0;
        } else {
            fadeTime = glfogsettings[R_FOG_TRANSITION_TO].finishTime - glfogsettings[R_FOG_TRANSITION_TO].startTime;
            if (fadeTime <= 0)
                fadeTime = 1;
            /* 0x004e42cf..0x004e42d3: FILD then FIDIV by the int time. */
            lerpPos = (float)(tr.refdef.time - glfogsettings[R_FOG_TRANSITION_TO].startTime) / fadeTime;
            if (lerpPos > 1)
                lerpPos = 1;

            glfogsettings[R_FOG_WORLD_VIEW].mode = glfogsettings[R_FOG_TRANSITION_TO].mode;
            glfogsettings[R_FOG_WORLD_VIEW].registered = qtrue;

            glfogsettings[R_FOG_WORLD_VIEW].start = glfogsettings[R_FOG_TRANSITION_FROM].start + (glfogsettings[R_FOG_TRANSITION_TO].start - glfogsettings[R_FOG_TRANSITION_FROM].start) * lerpPos;
            glfogsettings[R_FOG_WORLD_VIEW].end = glfogsettings[R_FOG_TRANSITION_FROM].end + (glfogsettings[R_FOG_TRANSITION_TO].end - glfogsettings[R_FOG_TRANSITION_FROM].end) * lerpPos;
            glfogsettings[R_FOG_WORLD_VIEW].density = glfogsettings[R_FOG_TRANSITION_FROM].density + (glfogsettings[R_FOG_TRANSITION_TO].density - glfogsettings[R_FOG_TRANSITION_FROM].density) * lerpPos;
            glfogsettings[R_FOG_WORLD_VIEW].color[0] = glfogsettings[R_FOG_TRANSITION_FROM].color[0] + (glfogsettings[R_FOG_TRANSITION_TO].color[0] - glfogsettings[R_FOG_TRANSITION_FROM].color[0]) * lerpPos;
            glfogsettings[R_FOG_WORLD_VIEW].color[1] = glfogsettings[R_FOG_TRANSITION_FROM].color[1] + (glfogsettings[R_FOG_TRANSITION_TO].color[1] - glfogsettings[R_FOG_TRANSITION_FROM].color[1]) * lerpPos;
            glfogsettings[R_FOG_WORLD_VIEW].color[2] = glfogsettings[R_FOG_TRANSITION_FROM].color[2] + (glfogsettings[R_FOG_TRANSITION_TO].color[2] - glfogsettings[R_FOG_TRANSITION_FROM].color[2]) * lerpPos;

            glfogsettings[R_FOG_WORLD_VIEW].clearScreen = (glfogsettings[R_FOG_TRANSITION_TO].clearScreen || glfogsettings[R_FOG_TRANSITION_FROM].clearScreen);
            glfogsettings[R_FOG_WORLD_VIEW].dirty = 1;
        }

        glfogsettings[R_FOG_WORLD_VIEW].dirty = 1;
    } else {
        memcpy(&glfogsettings[R_FOG_WORLD_VIEW], &glfogsettings[R_FOG_TRANSITION_TO], sizeof(renderer_fog_t));
        glfogsettings[R_FOG_WORLD_VIEW].dirty = 0;
    }

    /* shorten the far clip if the fog opaque distance is closer */
    if (glfogsettings[R_FOG_WORLD_VIEW].mode == GL_LINEAR) {
        if (glfogsettings[R_FOG_WORLD_VIEW].end < tr.viewParms.zFar)
            tr.viewParms.zFar = glfogsettings[R_FOG_WORLD_VIEW].end;
    }

    if (r_speeds->integer == 5) {
        if (glfogsettings[R_FOG_WORLD_VIEW].mode == GL_LINEAR) {
            ri.Printf(R_PRINT_ALL, "farclip fog - den: %0.1f  calc zFar: %0.1f  fog zfar: %0.1f\n",
                      glfogsettings[R_FOG_WORLD_VIEW].density, tr.viewParms.zFar, glfogsettings[R_FOG_WORLD_VIEW].end);
        } else {
            ri.Printf(R_PRINT_ALL, "density fog - den: %0.6f  calc zFar: %0.1f  fog zFar: %0.1f\n",
                      glfogsettings[R_FOG_WORLD_VIEW].density, tr.viewParms.zFar, glfogsettings[R_FOG_WORLD_VIEW].end);
        }
    }
}

/* Source: CoDUOMP.exe 0x004e4460..0x004e44d1.
 * Name: same-module Mac symbol SetFarClip. The no-world-model view uses 2048;
 * an explicit nonzero r_zfar wins otherwise, and the normal scene starts from
 * 524288 before the current linear fog may pull the clip plane inward. */
void SetFarClip(void)
{
    if ((tr.refdef.rdflags & RDF_NOWORLDMODEL) != 0) {
        tr.viewParms.zFar = 2048.0f;
        return;
    }

    if (r_zfar->value != 0.0f) {
        tr.viewParms.zFar = r_zfar->value;
        R_SetFrameFog();
        if (r_speeds->integer == 5) {
            ri.Printf(R_PRINT_ALL, "r_zfar value forcing farclip at: %f\n",
                      tr.viewParms.zFar);
        }
        return;
    }

    tr.viewParms.zFar = 524288.0f;
    R_SetFrameFog();
}
#endif

#if !defined(RENDERER_FOG_C_PIECE) || RENDERER_FOG_C_PIECE == 3
/* Source: CoDUOMP.exe 0x004ecb60..0x004ecc05.
 * Name: exact same-module Mac symbol RB_SetIteratorFog.  The function gives
 * the active skybox and portal views their dedicated fog slots, otherwise it
 * applies the current world fog. */
void RB_SetIteratorFog(void)
{
    renderer_fog_t *fog;

    if ((backEnd.refdef.rdflags & RDF_NOWORLDMODEL) != 0) {
        R_FogOff();
        return;
    }

    if ((backEnd.refdef.rdflags & RDF_DRAWING_SKYBOX) != 0) {
        fog = &glfogsettings[R_FOG_SKYBOX_VIEW];
        if (fog->registered != qfalse)
            R_Fog(fog);
        else
            R_FogOff();
        return;
    }

    if (skyboxportal != 0 &&
        (backEnd.refdef.rdflags & RDF_SKYBOX_PORTAL) != 0) {
        fog = &glfogsettings[R_FOG_PORTAL_VIEW];
        if (fog->registered != qfalse)
            R_Fog(fog);
        else
            R_FogOff();
        return;
    }

    if (glfogNum > 0)
        R_Fog(&glfogsettings[R_FOG_WORLD_VIEW]);
    else
        R_FogOff();
}
#endif
