// Source: uo_cgame_mp_x86.dll syscall adapters installed by
// CG_LoadHudMenu (0x3002da90).

#include "../client_recovered.h"
#include "qcommon/qtime_types.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <stdio.h>
#include <string.h>
#define CG_WEAPON_DOBJ_MODEL_COUNT 2

/*
 * The remaining Q3 cg_syscalls.c veneers, in engine-dispatch order. Retail keeps
 * every body (0x3003d480..0x3003f390) although LTCG inlines the calls; those
 * without an address taken get register arguments. The former header
 * definitions of traps with inlined callers live here so each has one body.
 */

int PASSFLOAT(float x)                                  /* 0x3003d480 */
{
    float floatTemp;

    floatTemp = x;
    return *(int *)&floatTemp;
}

void trap_Print(const char *fmt)                        /* 0x3003d490 */
{
    cgame_syscall(CG_PRINT, fmt);
}

void trap_Error(const char *fmt)                        /* 0x3003d4a0 */
{
    cgame_syscall(CG_ERROR, fmt);
}

void trap_GameMessage(const char *message, int lineWidth)          /* 0x3003d4b0 */
{
    cgame_syscall(CG_GAME_MESSAGE, message, lineWidth);
}

void trap_BoldGameMessage(const char *message, int lineWidth)      /* 0x3003d4c0 */
{
    cgame_syscall(CG_BOLD_GAME_MESSAGE, message, lineWidth);
}

/* 0x3003d4d0: the icon width and scale pass through PASSFLOAT. */
void trap_DeathMessage(const char *attackerName, const float *attackerColor, const char *targetName,
                       const float *targetColor, const char *killIcon, float iconWidth, float iconScale,
                       const float *iconColor)
{
    cgame_syscall(CG_DEATH_MESSAGE, attackerName, attackerColor, targetName, targetColor, killIcon,
                  PASSFLOAT(iconWidth), PASSFLOAT(iconScale), iconColor);
}

void trap_Subtitle(const char *reference, int duration, int lineWidth)   /* 0x3003d510 */
{
    cgame_syscall(CG_SUBTITLE, reference, duration, lineWidth);
}

/* Retained trap wrappers (cg_syscalls.c in Q3); LTCG inlines every call. */
int trap_Milliseconds(void)                     /* 0x3003d520 */
{
    return cgame_syscall(CG_MILLISECONDS);
}

/*
 * trap_DateTimeStamp — no-argument cgame trap wrapper for syscall id 0xf9 (249).
 *
 * Body (0x3003d530..0x3003d53f):
 *   PUSH 0xf9              ; cgame_syscall command = 0xf9 (249)
 *   CALL [0x30085e9c]      ; EAX = engine-owned timestamp-string pointer
 *   ADD ESP,0x4           ; caller-cleans the single pushed id dword (cdecl)
 *   RET                   ; return the syscall's pointer bits in EAX
 *
 * No user arguments are pushed; the sole stack push is the trap id itself, which
 * the wrapper cleans with ADD ESP,4 before a plain RET. Both direct consumers push
 * EAX as the `%s` timestamp argument to va, proving that the return carrier is a
 * string pointer rather than an integer. Preserve the native engine pointer on
 * 64-bit hosts while retaining the exact 32-bit EAX carrier on the retail target.
 *
 * The engine service behind trap 0xf9 is not proven (no cgame syscall-id table was
 * recovered), so it keeps its proven trap-id name CG_DATE_TIME_STAMP / trap_DateTimeStamp.
 *
 * The proven role is a no-arg cgame trap
 * wrapper, matching the corpus CG_TrapNN family, so it is named trap_DateTimeStamp.
 */
const char *trap_DateTimeStamp(void)
{
    return (const char *)(uintptr_t)cgame_syscall(CG_DATE_TIME_STAMP);
}

void trap_Cvar_Register(vmCvar_t *vmCvar, const char *name, const char *defaultValue, int flags)  /* 0x3003d540 */
{
    cgame_syscall(CG_CVAR_REGISTER, vmCvar, name, defaultValue, flags);
}

void trap_Cvar_Update(vmCvar_t *vmCvar)                 /* 0x3003d560 */
{
    cgame_syscall(CG_CVAR_UPDATE, vmCvar);
}

// Source: uo_cgame_mp_x86.dll 0x3003d570..0x3003d586
//
// trap_Cvar_Set — the out-of-line cgame trap-9 wrapper. The DLL body loads its
// two cdecl stack arguments, pushes them (value first, then name) ahead of the
// command id 9, and forwards to the cgame system-call trap:
//
//   3003d570  MOV EAX,[ESP+8]        ; EAX = arg2 = value
//   3003d574  MOV ECX,[ESP+4]        ; ECX = arg1 = name
//   3003d578  PUSH EAX               ; push value  (3rd/last cgame_syscall arg)
//   3003d579  PUSH ECX               ; push name   (2nd cgame_syscall arg)
//   3003d57a  PUSH 0x9               ; push id 9   (1st cgame_syscall arg)
//   3003d57c  CALL [0x30085e9c]      ; cgame_syscall(9, name, value)
//   3003d582  ADD ESP,0xc            ; clean 3 dwords (caller-cleaned cdecl)
//   3003d585  RET
//
// Push order proves the argument shape: the trap reads [ESP]=id=9,
// [ESP+4]=name, [ESP+8]=value, so the first user parameter (arg1 = [ESP+4]) is
// the cvar NAME and the second (arg2 = [ESP+8]) is the VALUE string. Trap id 9
// is CG_CVAR_SET, the id-Tech trap_Cvar_Set (every id-9 call site across the DLL
// passes a cvar-name pointer and a value string). The wrapper never interprets
// the pointers, so they are forwarded bit-exact.

void trap_Cvar_Set(const char *name, const char *value)
{
    cgame_syscall(CG_CVAR_SET, (intptr_t)name, (intptr_t)value);
}

void trap_Cvar_SetVar(vmCvar_t *cvar, const char *value)          /* 0x3003d590 */
{
    cgame_syscall(CG_CVAR_SET_VALUE, cvar, value);
}

/* 0x3003d5a0: displayContextDef_t::getCVarString, so cdecl. */
void trap_Cvar_VariableStringBuffer(const char *name, char *buffer, int size)
{
    cgame_syscall(CG_CVAR_VARIABLE_STRING_BUFFER, name, buffer, size);
}

int trap_Argc(void)                                     /* 0x3003d5c0 */
{
    return cgame_syscall(CG_ARGC);
}

void trap_Argv(int n, char *buffer, int bufferLength)   /* 0x3003d5d0 */
{
    cgame_syscall(CG_ARGV, n, buffer, bufferLength);
}

void trap_Args(char *buffer, int bufferLength)          /* 0x3003d5e0 */
{
    cgame_syscall(CG_ARGS, buffer, bufferLength);
}

int trap_FS_FOpenFile(const char *qpath, int *f, fsMode_t mode)    /* 0x3003d5f0 */
{
    return cgame_syscall(CG_FS_FOPEN_FILE, qpath, f, mode);
}

int trap_FS_Read(void *buffer, int len, int f)          /* 0x3003d600 */
{
    return cgame_syscall(CG_FS_READ, buffer, len, f);
}

int trap_FS_Write(const void *buffer, int len, int f)   /* 0x3003d610 */
{
    return cgame_syscall(CG_FS_WRITE, buffer, len, f);
}

void trap_FS_FCloseFile(int f)                          /* 0x3003d620 */
{
    cgame_syscall(CG_FS_FCLOSE_FILE, f);
}

int trap_FS_GetFileList(const char *path, const char *extension, char *listbuf, int bufsize)  /* 0x3003d630 */
{
    return cgame_syscall(CG_FS_GETFILELIST, path, extension, listbuf, bufsize);
}

int trap_Com_SaveCvarsToBuffer(const char **cvarNames, int numCvars, char *buffer, int bufferSize)  /* 0x3003d650 */
{
    return cgame_syscall(CG_COM_SAVE_CVARS_TO_BUFFER, cvarNames, numCvars, buffer, bufferSize);
}

int trap_Com_LoadCvarsFromBuffer(const char **cvarNames, int numCvars, char *buffer, const char *secondaryBuffer)  /* 0x3003d670 */
{
    return cgame_syscall(CG_COM_LOAD_CVARS_FROM_BUFFER, cvarNames, numCvars, buffer, secondaryBuffer);
}

void trap_SendConsoleCommand(const char *text)          /* 0x3003d690 */
{
    cgame_syscall(CG_SEND_CONSOLE_COMMAND, text);
}

void trap_AddCommand(const char *cmdName)               /* 0x3003d6a0 */
{
    cgame_syscall(CG_ADD_COMMAND, cmdName);
}

void trap_SendClientCommand(const char *s)      /* 0x3003d6b0 */
{
    cgame_syscall(CG_SEND_CLIENT_COMMAND, s);
}

void trap_UpdateScreen(void)                    /* 0x3003d6c0 */
{
    cgame_syscall(CG_UPDATE_SCREEN);
}
/*
 * Screen-position draw traps 0x1a..0x1d. Each takes integer screen
 * coordinates and an alpha that passes through PASSFLOAT; all but 0x1c also
 * take a trailing mode word. Their single callers (CG_DrawGameMessages,
 * CG_DrawBoldGameMessages, CG_DrawMiniConsole,
 * CG_DrawSubtitles) inline them; LTCG gives the retained bodies
 * register arguments (mode in ECX; trap 0x1c's y in EDX).
 */

void trap_DrawNotifyLines(int32_t x, int32_t y, float alpha, int32_t mode) /* 0x3003d6d0 */
{
    cgame_syscall(CG_DRAW_SLIDING_FADE_ELEMENT, x, y, PASSFLOAT(alpha), mode);
}

void trap_DrawBoldMessages(int32_t x, int32_t y, float alpha, int32_t mode) /* 0x3003d700 */
{
    cgame_syscall(CG_DRAW_SCOREBOARD_FADE_ELEMENT, x, y, PASSFLOAT(alpha), mode);
}

void trap_DrawMiniConsole(int32_t x, int32_t y, float alpha) /* 0x3003d730 */
{
    cgame_syscall(CG_DRAW_DEBUG_FADE_ELEMENT, x, y, PASSFLOAT(alpha));
}

void trap_DrawSubtitles(int32_t x, int32_t y, float alpha, int32_t mode) /* 0x3003d750 */
{
    cgame_syscall(CG_DRAW_FIXED_FADE_ELEMENT, x, y, PASSFLOAT(alpha), mode);
}

void trap_DrawSay(int value)                /* 0x3003d780 */
{
    cgame_syscall(CG_NOTIFY_PLAYER_SPAWNED, value);
}

void trap_CM_LoadMap(const char *mapname)               /* 0x3003d790 */
{
    cgame_syscall(CG_CM_LOAD_MAP, mapname);
}

int trap_CM_NumInlineModels(void)                       /* 0x3003d7a0 */
{
    return cgame_syscall(CG_CM_NUM_INLINE_MODELS);
}

int trap_CM_InlineModel(int index)                      /* 0x3003d7b0 */
{
    return cgame_syscall(CG_CM_INLINE_MODEL, index);
}

int trap_CM_TempBoxModel(const vec3_t mins, const vec3_t maxs, int contents)       /* 0x3003d7c0 */
{
    return cgame_syscall(CG_CM_TEMP_BOX_MODEL, mins, maxs, contents);
}

int trap_CM_TempCapsuleModel(const vec3_t mins, const vec3_t maxs, int contents)   /* 0x3003d7d0 */
{
    return cgame_syscall(CG_CM_TEMP_CAPSULE_MODEL, mins, maxs, contents);
}

int trap_CM_PointContents(const vec3_t p, int model)    /* 0x3003d7e0 */
{
    return cgame_syscall(CG_CM_POINT_CONTENTS, p, model);
}

int trap_CM_TransformedPointContents(const vec3_t p, int model, const vec3_t origin, const vec3_t angles)  /* 0x3003d7f0 */
{
    return cgame_syscall(CG_CM_TRANSFORMED_POINT_CONTENTS, p, model, origin, angles);
}

void trap_CM_BoxTrace(trace_t *results, const vec3_t start, const vec3_t end, const vec3_t mins,
                      const vec3_t maxs, int model, int brushmask)                  /* 0x3003d810 */
{
    cgame_syscall(CG_CM_BOX_TRACE, results, start, end, mins, maxs, model, brushmask);
}

void trap_CM_TransformedBoxTrace(trace_t *results, const vec3_t start, const vec3_t end, const vec3_t mins,
                                 const vec3_t maxs, int model, int brushmask, const vec3_t origin,
                                 const vec3_t angles)                              /* 0x3003d840 */
{
    cgame_syscall(CG_CM_TRANSFORMED_BOX_TRACE, results, start, end, mins, maxs, model, brushmask, origin, angles);
}

void trap_CM_CapsuleTrace(trace_t *results, const vec3_t start, const vec3_t end, const vec3_t mins,
                          const vec3_t maxs, int model, int brushmask)              /* 0x3003d870 */
{
    cgame_syscall(CG_CM_CAPSULE_TRACE, results, start, end, mins, maxs, model, brushmask);
}

void trap_CM_TransformedCapsuleTrace(trace_t *results, const vec3_t start, const vec3_t end, const vec3_t mins,
                                     const vec3_t maxs, int model, int brushmask, const vec3_t origin,
                                     const vec3_t angles)                          /* 0x3003d8a0 */
{
    cgame_syscall(CG_CM_TRANSFORMED_CAPSULE_TRACE, results, start, end, mins, maxs, model, brushmask, origin, angles);
}

/* 0x3003d8d0: the fifth argument, the mark radius, passes through PASSFLOAT. */
int trap_R_MarkFragments(int numPoints, const vec3_t *points, const vec3_t origin, const vec3_t *axis,
                          float radius, int maxPoints, polyVert_t *pointBuffer, int maxFragments,
                          markFragment_t *fragmentBuffer, qhandle_t markShader)
{
    return cgame_syscall(CG_CM_MARKFRAGMENTS, numPoints, points, origin, axis, PASSFLOAT(radius), maxPoints,
                         pointBuffer, maxFragments, fragmentBuffer, markShader);
}

void trap_R_LoadWorldMap(const char *mapname)           /* 0x3003d910 */
{
    cgame_syscall(CG_R_LOAD_WORLD_MAP, mapname);
}

void trap_R_FinishLoadingModels(void)                   /* 0x3003d920 */
{
    cgame_syscall(CG_R_FINISH_LOADING_MODELS);
}

void trap_R_SetIgnorePrecacheErrors(int ignore)         /* 0x3003d930 */
{
    cgame_syscall(CG_R_SET_IGNORE_PRECACHE_ERRORS, ignore);
}

qhandle_t trap_R_RegisterModel(const char *name, int category)
{
    CG_DrawInformation(qfalse);
    return (qhandle_t)cgame_syscall(CG_R_REGISTER_MODEL, (intptr_t)name, category);
}

qhandle_t trap_R_GetShaderFromModel(qhandle_t model, int surfaceIndex)  /* 0x3003db60 */
{
    return cgame_syscall(CG_R_GET_SHADER_FROM_MODEL, model, surfaceIndex);
}

/* trap_R_GetXModelByHandle (0x3003db70): retained trap 0x32 wrapper (handle in EAX) with
 * no incoming call; LTCG inlines it here. Calling it, rather than the syscall,
 * stores each models[].modelIndex word before the MOVSX/PUSH (0x30043afe,
 * 0x30043b45). Name as the game module's trap 0x32 wrapper. Moving it to its
 * own unit changed CG_PredictPlayerState_Internal's LTCG schedule (0x3578c), so
 * it stays in this unit. */
XModel *trap_R_GetXModelByHandle(int handle)
{
    return (XModel *)cgame_syscall(CG_DOBJ_WRAP_MODEL, handle);
}

qhandle_t trap_R_RegisterShader(const char *name, int param)
{
    CG_DrawInformation(qfalse);
    return (qhandle_t)cgame_syscall(CG_REGISTER_MATERIAL, (intptr_t)name, param);
}

int32_t trap_R_RegisterShaderNoMip(const char *name, int32_t loadMode)
{
    /* 0x3003dda2: loading-HUD pump before registering the asset. */
    CG_DrawInformation(0);

    /* 0x3003ddb1: cgame_syscall(CG_R_REGISTERSHADER, name, loadMode) — returns the
     * registered shader's qhandle_t (int32_t). */
    return (int32_t)((uint32_t)cgame_syscall(CG_R_REGISTERSHADER, name, loadMode));
}

/*
 * trap_R_RegisterFont — cgame trap-51 wrapper installed into
 * displayContextDef_t::registerFont by CG_LoadHudMenu.
 *
 * The original body forwards its four incoming dwords unchanged, in order, after
 * command 51.  The native source uses the corresponding host pointers while the
 * asset load mode remains an integer word at the engine syscall boundary.
 */
void trap_R_RegisterFont(const char *name, int32_t pointSize,
                         fontInfo_t *font, intptr_t loadMode)
{
    (void)cgame_syscall(CG_R_REGISTER_FONT, (intptr_t)name, pointSize,
                        (intptr_t)font, loadMode);
}
/*
 * trap_R_Text_Width — cgame trap 52 (CG_R_TEXT_WIDTH). Its address is the
 * display context textWidth slot, so it keeps the cdecl stack convention. The
 * scale argument passes through Q3 PASSFLOAT: MSVC rewrites the incoming scale
 * slot with the copied bits (MOV [ESP+0x14],EAX at 0x3003ddf0) before pushing it.
 * PASSFLOAT (not CG_FloatBits) also gives the inlined callers retail's store
 * schedule (CG_DrawPlayerWeaponName 0x3002ec10, CG_DrawDisconnect 0x30018a90).
 */
int32_t trap_R_Text_Width(const char *text, int32_t font, float scale,
                          int32_t limit)
{
    return (int32_t)cgame_syscall(CG_R_TEXT_WIDTH, (intptr_t)text, font,
                                  PASSFLOAT(scale), limit);
}

/*
 * trap_R_Text_Height — cgame trap 53 (CG_R_TEXT_HEIGHT), the display context
 * textHeight slot (cdecl). scale passes through Q3 PASSFLOAT (slot rewrite at
 * 0x3003de1e), as trap_R_Text_Width does.
 */
int32_t trap_R_Text_Height(int32_t font, float scale)
{
    return (int32_t)cgame_syscall(CG_R_TEXT_HEIGHT, font, PASSFLOAT(scale));
}

/*
 * trap_R_Text_Paint — cgame trap 54 (CG_R_TEXT_PAINT), the display context
 * drawText slot (cdecl). x, y, scale and adjust pass through Q3 PASSFLOAT;
 * their incoming slots are rewritten before the pushes. PASSFLOAT (not the
 * force-inlined CG_FloatBits) also gives the inlined callers retail's store
 * schedule (CG_DrawBigString 0x3001cf10, CG_DrawSmallString 0x3001cff0).
 */
void trap_R_Text_Paint(float x, float y, int32_t font, float scale,
                       const vec4_t color, const char *text, float adjust,
                       int32_t limit, int32_t style)
{
    cgame_syscall(CG_R_TEXT_PAINT, PASSFLOAT(x), PASSFLOAT(y), font,
                  PASSFLOAT(scale), (intptr_t)color, (intptr_t)text,
                  PASSFLOAT(adjust), limit, style);
}

/*
 * trap_R_Text_PaintWithCursor — cgame trap 55 (CG_R_TEXT_PAINT_WITH_CURSOR), the
 * display context drawTextWithCursor slot (cdecl). x, y and scale pass through
 * PASSFLOAT; the cursor character is promoted from its signed byte (MOVSX at
 * 0x3003deba).
 */
void trap_R_Text_PaintWithCursor(float x, float y, int32_t font, float scale,
                                 const vec4_t color, const char *text,
                                 int32_t cursorPos, int8_t cursor,
                                 int32_t limit, int32_t style)
{
    cgame_syscall(CG_R_TEXT_PAINT_WITH_CURSOR, PASSFLOAT(x), PASSFLOAT(y),
                  font, PASSFLOAT(scale), (intptr_t)color, (intptr_t)text,
                  cursorPos, cursor, limit, style);
}

const char *trap_SE_TranslateReference(const char *reference)
{
    return (const char *)cgame_syscall(CG_SE_TRANSLATE_REFERENCE,
                                       (intptr_t)reference);
}

/* 0x3003df10: cgame trap 57 (CG_SE_LOCALIZE_MESSAGE); inlined by its callers,
 * retained in the image with register arguments (message ECX, reference EAX). */
const char *trap_SE_LocalizeMessage(const char *message, const char *reference)
{
    return (const char *)cgame_syscall(CG_SE_LOCALIZE_MESSAGE, (intptr_t)message, (intptr_t)reference);
}

int trap_SE_PrintStrlen(const char *string)             /* 0x3003df20 */
{
    return cgame_syscall(CG_SE_PRINT_STRLEN, string);
}

int trap_SE_ReadCharFromString(const char **text, int unused)  /* 0x3003df30 */
{
    return cgame_syscall(CG_SE_READ_CHAR_FROM_STRING, text, unused);
}

void trap_R_ClearScene(void)
{
    (void)cgame_syscall(CG_R_CLEAR_SCENE);
}

/* 0x3003df50: displayContextDef_t::addRefEntityToScene, so cdecl. */
void trap_R_AddRefEntityToScene(const refEntity_t *re)
{
    cgame_syscall(CG_R_ADD_REF_ENTITY_TO_SCENE, re);
}

void trap_R_AddPolyToScene(qhandle_t hShader, int numVerts, const polyVert_t *verts)   /* 0x3003df70 */
{
    cgame_syscall(CG_R_ADDPOLYTOSCENE, hShader, numVerts, verts);
}

void trap_R_AddPolysToScene(qhandle_t hShader, int numVerts, const polyVert_t *verts, int numPolys)  /* 0x3003df80 */
{
    cgame_syscall(CG_R_ADD_POLYS_TO_SCENE, hShader, numVerts, verts, numPolys);
}
// Source: uo_cgame_mp_x86.dll 0x3003dfa0..0x3003dfe5
//
// trap_R_AddLightToScene: the cgame trap-0x42 wrapper for the engine's
// "add a dynamic light to the current scene" service. It forwards its five
// 32-bit stack arguments unchanged to cgame_syscall with command id
// CG_R_ADD_LIGHT_TO_SCENE (0x42), then cleans six dwords (id + 5 args) via
// ADD ESP,0x18 and returns.
//
// The trap-id-to-service binding is proven from the sole reconstructed caller,
// CG_EntityEffects (0x3001e7f0): it unpacks currentState.constantLight
// (0xAABBGGRR) into intensity = (light>>24)*4 and r/g/b = (channel byte)/255,
// then pushes (id=0x42, &cent lerpOrigin, intensity, r, g, b) and cleans 0x18
// bytes — i.e. this exact wrapper's ABI. The classic Q3/CoD signature is
// trap_R_AddLightToScene(const vec3_t org, float intensity, float r, float g,
// float b). The same-module PPC bank lists trap_R_AddLightToScene; adopted as
// the role name (no cgame syscall-id table was recovered to bind 0x42 to the
// engine name absolutely).
//
// Machine-code note on the argument shuffle (0x3003dfa0..0x3003dfd9): the body
// performs a long chain of MOV [ESP+k] <-> reg moves interleaved with the five
// PUSHes. Tracing it slot-by-slot (accounting for each PUSH lowering ESP by 4),
// the net effect is a straight bit-exact forward of the five incoming dwords in
// their original order: the call stack becomes (0x42, org, intensity, r, g, b)
// with the first user argument deepest after the id. It is register-allocation
// noise, not a reordering. The floats/pointer are opaque 32-bit words to the
// wrapper, so they are forwarded through PASSFLOAT to reproduce the exact
// dwords the i386 code pushes (org, a pointer, is already a 32-bit word).
//
// Caller-cleaned cdecl (ADD ESP,0x18 after the call, RET with no imm). The
// service returns void in practice; cgame_syscall's declared int32_t result is
// simply not consumed here.

void trap_R_AddLightToScene(const vec3_t org, float intensity,
                            float r, float g, float b)
{
    cgame_syscall(CG_R_ADD_LIGHT_TO_SCENE,
                  (intptr_t)org,
                  PASSFLOAT(intensity),
                  PASSFLOAT(r),
                  PASSFLOAT(g),
                  PASSFLOAT(b));
}

/* 0x3003dff0: RTCW trap_R_AddCoronaToScene; the colour and scale pass through PASSFLOAT. */
void trap_R_AddCoronaToScene(const vec3_t org, float r, float g, float b, float scale, int id, qboolean visible)
{
    cgame_syscall(CG_R_ADD_CORONA_TO_SCENE, org, PASSFLOAT(r), PASSFLOAT(g), PASSFLOAT(b), PASSFLOAT(scale),
                  id, visible);
}
/* Q3 cg_syscalls.c PASSFLOAT: the inlined copies in CG_ParseFog (0x300384c0)
 * store each constant float argument to its own frame slot and reload it. */
/*
 * trap_R_SetFog — cgame trap 68 (CG_R_SET_FOG). The three integer fog words are
 * forwarded as-is; the r, g, b and density floats pass through PASSFLOAT.
 */
void trap_R_SetFog(int32_t fogvar, int32_t var1, int32_t var2, float r,
                   float g, float b, float density)
{
    cgame_syscall(CG_R_SET_FOG, fogvar, var1, var2, PASSFLOAT(r),
                  PASSFLOAT(g), PASSFLOAT(b), PASSFLOAT(density));
}

void trap_R_RenderScene(const refdef_t *refdef)
{
    (void)cgame_syscall(CG_R_RENDER_SCENE, (intptr_t)refdef);
}

void trap_R_SaveScreen(void)                            /* 0x3003e0b0 */
{
    cgame_syscall(CG_R_SAVE_SCREEN);
}

void trap_R_BlendSavedScreen(int level)                 /* 0x3003e0c0 */
{
    cgame_syscall(CG_R_BLEND_SAVED_SCREEN, level);
}

// Source: uo_cgame_mp_x86.dll 0x3003e0d0..0x3003e0e1
//
// trap_R_SetColor: the cgame trap-72 wrapper for the engine's "set 2D draw color"
// service. It forwards its single 32-bit stack argument (a pointer to a float[4]
// r,g,b,a, or NULL to reset the color to opaque white) unchanged to cgame_syscall
// with command id CG_R_SETCOLOR (72 = 0x48). The service has no source-level
// result; EAX merely remains untouched after the syscall call.
// The
// same-module PPC bank lists cgame_mp!trap_R_SetColor with this one-pointer shape.
// This is the wrapper whose caller-observed provisional decl in client_recovered.h
// was awaiting reconstruction.
//
// Machine-code proof (args ESP-relative; no frame pointer). Let E be entry ESP,
// so [E+4] = rgba (the single 32-bit argument):
//   MOV EAX,[E+4]                 ; rgba
//   PUSH EAX                      ; syscall arg
//   PUSH 0x48                     ; command CG_R_SETCOLOR (72)
//   CALL [cgame_syscall]          ; *0x30085e9c
//   ADD ESP,8                     ; caller-cleaned the two pushed dwords (cdecl)
//   RET                           ; EAX remains the syscall result, but is unused
//
// The argument is forwarded as an opaque 32-bit word: the wrapper never
// dereferences it, so NULL and a float[4] pointer both pass through unchanged.

void trap_R_SetColor(const float *rgba)
{
    cgame_syscall(CG_R_SETCOLOR, (intptr_t)rgba);
}
/*
 * trap_R_DrawStretchPic — cgame trap 73 (CG_R_DRAWSTRETCHPIC), the display
 * context drawStretchPic slot (cdecl). All eight coordinates pass through Q3
 * PASSFLOAT, which gives the inlined CG_DrawPerformanceWarnings (0x3001b170)
 * retail's store schedule.
 */
void trap_R_DrawStretchPic(float x, float y, float w, float h, float s1,
                           float t1, float s2, float t2, qhandle_t hShader)
{
    cgame_syscall(CG_R_DRAWSTRETCHPIC, PASSFLOAT(x), PASSFLOAT(y),
                  PASSFLOAT(w), PASSFLOAT(h), PASSFLOAT(s1),
                  PASSFLOAT(t1), PASSFLOAT(s2), PASSFLOAT(t2),
                  hShader);
}

/*
 * trap_R_DrawStretchPicGradient (0x3003e170) — cgame trap 74
 * (CG_R_DRAW_STRETCH_PIC_ROTATE), cdecl. The eight coordinates pass through
 * PASSFLOAT; the shader and the two trailing words are forwarded unchanged.
 * The engine dispatches this trap to the renderer's gradient stretch-pic, whose
 * tenth argument is a color pointer and eleventh a gradient mode.
 */
void trap_R_DrawStretchPicGradient(float x, float y, float w, float h, float s1,
                                 float t1, float s2, float t2, qhandle_t hShader,
                                 int32_t rotation, int32_t pivot)
{
    cgame_syscall(CG_R_DRAW_STRETCH_PIC_ROTATE, PASSFLOAT(x), PASSFLOAT(y),
                  PASSFLOAT(w), PASSFLOAT(h), PASSFLOAT(s1),
                  PASSFLOAT(t1), PASSFLOAT(s2), PASSFLOAT(t2),
                  hShader, rotation, pivot);
}

/*
 * trap_R_DrawStretchPicRotate — cgame trap 75 (CG_R_DRAW_QUAD_PIC). The stretch-pic
 * rectangle and texture coordinates plus a rotation angle, all passed through
 * PASSFLOAT, then the shader handle. Sole caller: the crosshair draw.
 */
void trap_R_DrawStretchPicRotate(float x, float y, float w, float h, float s1,
                        float t1, float s2, float t2, float angle,
                        qhandle_t hShader)
{
    cgame_syscall(CG_R_DRAW_QUAD_PIC, PASSFLOAT(x), PASSFLOAT(y),
                  PASSFLOAT(w), PASSFLOAT(h), PASSFLOAT(s1),
                  PASSFLOAT(t1), PASSFLOAT(s2), PASSFLOAT(t2),
                  PASSFLOAT(angle), hShader);
}

/*
 * trap_R_DrawQuadPic (0x3003e290) — cgame trap 76 (CG_R_DRAW_ROTATED_QUAD):
 * four screen-space {x,y} vertices, their shader parameters and the shader.
 * LTCG inlines it into CG_DrawRotatedQuadPic (0x3001ccf0); the retained copy
 * takes verts/params/shader in EDX/ECX/EAX.
 */
void trap_R_DrawQuadPic(const float *verts, const float *shaderParams, qhandle_t hShader)
{
    cgame_syscall(CG_R_DRAW_ROTATED_QUAD, verts, shaderParams, hShader);
}

void trap_R_ModelBounds(int32_t model, vec3_t mins, vec3_t maxs)
{
    (void)cgame_syscall(CG_R_MODEL_BOUNDS, model,
                        (intptr_t)mins, (intptr_t)maxs);
}

void trap_R_TrackStatistics(renderer_frame_statistics_t *stats)  /* 0x3003e2c0 */
{
    cgame_syscall(CG_R_TRACK_STATISTICS, stats);
}

/* Mac name and id 110: the caller (CG_DrawShader, Mac CG_DrawShader) tests the result. */
int trap_R_PickShader(const vec3_t origin, const vec3_t forward, char *materialName, char *surfaceFlags, char *contents, int bufferSize)  /* 0x3003e2d0 */
{
    return cgame_syscall(CG_GET_VIEW_INFO, origin, forward, materialName, surfaceFlags, contents, bufferSize);
}

void trap_GetGlconfig(glconfig_t *glconfig)             /* 0x3003e2f0 */
{
    cgame_syscall(CG_GET_GLCONFIG, glconfig);
}

void trap_GetGameState(gameState_t *gamestate)          /* 0x3003e300 */
{
    cgame_syscall(CG_GET_GAME_STATE, gamestate);
}

void trap_GetCurrentSnapshotNumber(int *snapshotNumber, int *serverTime)  /* 0x3003e310 */
{
    cgame_syscall(CG_GET_CURRENT_SNAPSHOT_NUMBER, snapshotNumber, serverTime);
}

qboolean trap_GetSnapshot(int snapshotNumber, snapshot_t *snapshot)       /* 0x3003e320 */
{
    return cgame_syscall(CG_GET_SNAPSHOT, snapshotNumber, snapshot);
}

qboolean trap_GetServerCommand(int serverCommandNumber)                  /* 0x3003e330 */
{
    return cgame_syscall(CG_GET_SERVER_COMMAND, serverCommandNumber);
}

int trap_GetCurrentCmdNumber(void)                      /* 0x3003e340 */
{
    return cgame_syscall(CG_GET_CURRENT_CMD_NUMBER);
}

qboolean trap_GetUserCmd(int cmdNumber, usercmd_t *ucmd)  /* 0x3003e350 */
{
    return cgame_syscall(CG_GET_USER_CMD, cmdNumber, ucmd);
}

void trap_SetUserCmdAimValues(const vec3_t angles)      /* 0x3003e360 */
{
    cgame_syscall(CG_SET_USER_CMD_AIM_VALUES, angles);
}

void trap_SetUserCmdInShellshock(int blur)             /* 0x3003e370 */
{
    cgame_syscall(CG_SET_SHELLSHOCK_SCREEN_BLUR, blur);
}

void trap_SetUserCmdFlameDamage(int damage)             /* 0x3003e380 */
{
    cgame_syscall(CG_SET_USER_CMD_FLAME_DAMAGE, damage);
}

void trap_TestPrintInt(const char *string, int value)   /* 0x3003e390 */
{
    cgame_syscall(CG_TEST_PRINT_INT, string, value);
}

void trap_TestPrintFloat(const char *string, float value)  /* 0x3003e3a0 */
{
    cgame_syscall(CG_TEST_PRINT_FLOAT, string, PASSFLOAT(value));
}

int trap_MemoryRemaining(void)                          /* 0x3003e3c0 */
{
    return cgame_syscall(CG_MEMORY_REMAINING);
}

qboolean trap_Key_IsDown(int keynum)                    /* 0x3003e3d0 */
{
    return cgame_syscall(CG_KEY_IS_DOWN, keynum);
}

int trap_Key_GetCatcher(void)                           /* 0x3003e3e0 */
{
    return cgame_syscall(CG_KEY_GET_CATCHER);
}

void trap_Key_SetCatcher(int catcher)                   /* 0x3003e3f0 */
{
    cgame_syscall(CG_KEY_SET_CATCHER, catcher);
}

int trap_Key_GetKey(const char *binding)                /* 0x3003e400 */
{
    return cgame_syscall(CG_KEY_GET_KEY, binding);
}

void trap_CL_LookupColor(unsigned char c, vec4_t color) /* 0x3003e410 */
{
    cgame_syscall(CG_CL_LOOKUP_COLOR, c, color);
}

int trap_PC_AddGlobalDefine(char *define)               /* 0x3003e430 */
{
    return cgame_syscall(CG_PC_ADD_GLOBAL_DEFINE, define);
}

/* Exact Mac cgame symbols at 0x1004d720, 0x1004d6c0, 0x1004d660, and
 * 0x1004d5e0.  The Windows compiler inlines the same veneers into the
 * ui_shared parser callers. */
int32_t trap_PC_LoadSource(const char *filename)
{
    return (int32_t)cgame_syscall(CG_PC_LOAD_SOURCE, (intptr_t)filename);
}

void trap_PC_FreeSource(int32_t sourceHandle)
{
    (void)cgame_syscall(CG_PC_FREE_SOURCE, sourceHandle);
}

qboolean trap_PC_ReadToken(int32_t sourceHandle, pc_token_t *token)
{
    return (qboolean)cgame_syscall(CG_PC_READ_TOKEN, sourceHandle,
                                   (intptr_t)token);
}

void trap_PC_SourceFileAndLine(int32_t sourceHandle, char *filename,
                               int32_t *line)
{
    (void)cgame_syscall(CG_PC_SOURCE_FILE_AND_LINE, sourceHandle,
                        (intptr_t)filename, (intptr_t)line);
}

void trap_Com_LoadSoundAliases(const char *loadspec)    /* 0x3003e480 */
{
    cgame_syscall(CG_COM_LOAD_SOUND_ALIASES, loadspec);
}

/*
 * trap_Com_SoundAliasString — thin cdecl cgame trap wrapper for syscall id 0xc3.
 *
 * Forwards its single stack argument to cgame_syscall (the VM trap pointer at
 * .data 0x30085e9c) and returns the syscall's int32 result in EAX.
 *
 * Body (0x3003e490..0x3003e4a4):
 *   MOV EAX,[ESP+4]        ; arg0 = the single incoming stack argument
 *   PUSH EAX               ; cgame_syscall arg1 = arg0
 *   PUSH 0xc3              ; cgame_syscall command = 0xc3 (195)
 *   CALL [0x30085e9c]      ; EAX = cgame_syscall(0xc3, arg0)
 *   ADD ESP,0x8            ; drop the 2 pushed dwords (this frame's own pushes)
 *   RET                    ; plain RET -> the one incoming arg is caller-cleaned (cdecl)
 *
 * The named Mac cgame wrapper and engine Com_SoundAliasString establish the
 * source name and result type. The engine finds the alias list and returns the
 * canonical alias-name pointer stored at snd_alias_t +0x00; it does not allocate
 * or return an integer sound handle.
 *
 * It is retained in
 * substance (the trap id is proven); the original Mac symbol supplies the exact
 * trap_Com_SoundAliasString spelling.
 */
const char *trap_Com_SoundAliasString(const char *name)
{
    return (const char *)(uintptr_t)cgame_syscall(CG_COM_SOUND_ALIAS_STRING,
                                                   (intptr_t)name);
}

/* The original i386 wrapper receives name in ECX and origin in EAX.  PUSH EAX,
 * PUSH ECX, PUSH 0xc4 therefore presents (command, name, origin) to the syscall.
 * The named Mac wrapper and engine dispatcher prove that the result is an
 * engine-owned snd_alias_t, not an integer handle. */
snd_alias_t *trap_Com_PickSoundAlias(const char *name, const vec3_t origin)
{
    return (snd_alias_t *)(uintptr_t)cgame_syscall(
        CG_COM_PICK_SOUND_ALIAS, (intptr_t)name, (intptr_t)origin);
}

snd_alias_t *trap_Com_GetSoundAlias(const char *name)   /* 0x3003e4d0 */
{
    return (snd_alias_t *)cgame_syscall(CG_COM_GET_SOUND_ALIAS, name);
}

/* The original i386 wrapper receives alias on the stack, entityNum in EDX,
 * origin in ECX, and timeShift in EAX. Mac MSS_PlaySoundAlias and its sample and
 * stream callees prove that the result is playback duration in milliseconds. */
int32_t trap_MSS_PlaySoundAlias(snd_alias_t *alias, int32_t entityNum,
                                const void *soundPosition,
                                int32_t timeShift)
{
    return (int32_t)cgame_syscall(CG_MSS_PLAY_SOUND_ALIAS,
                                  (intptr_t)alias, entityNum,
                                  (intptr_t)soundPosition, timeShift);
}

/*
 * trap_MSS_PlayBlendedSoundAliases — wrapper for syscall 0xc7 (199).
 *
 * The i386 entry receives alias0, alias1, blend, and entityNum on the stack,
 * with origin in EDX and timeShift in ECX. Its initial PUSH ECX / PUSH EDX
 * preserve those last two arguments below the four stack arguments before the
 * syscall, producing six user arguments in total. The prior reconstruction
 * incorrectly classified the register values as scratch saves. The named Mac
 * wrapper and CL_CgameSystemCalls independently prove the same six-slot contract.
 */
void trap_MSS_PlayBlendedSoundAliases(snd_alias_t *alias0,
                                      snd_alias_t *alias1,
                                      float blend,
                                      int32_t entityNum,
                                      const vec3_t origin,
                                      int32_t timeShift)
{
    cgame_syscall(CG_MSS_PLAY_BLENDED_SOUND_ALIASES,
                  (intptr_t)alias0, (intptr_t)alias1, PASSFLOAT(blend),
                  entityNum, (intptr_t)origin, timeShift);
}

int trap_SurfaceTypeFromName(const char *name)          /* 0x3003e530 */
{
    return cgame_syscall(CG_SURFACE_TYPE_FROM_NAME, name);
}

const char *trap_SurfaceTypeToName(int surfaceType)     /* 0x3003e540 */
{
    return (const char *)cgame_syscall(CG_SURFACE_TYPE_TO_NAME, surfaceType);
}

int trap_RealTime(qtime_t *qtime)                       /* 0x3003e550 */
{
    return cgame_syscall(CG_REAL_TIME, qtime);
}

void trap_SnapVector(const vec3_t velocity)      /* 0x3003e560 */
{
    cgame_syscall(CG_PM_NOTIFY_VELOCITY, velocity);
}

int trap_CIN_PlayCinematic(const char *arg0, int xpos, int ypos, int width, int height, int bits)  /* 0x3003e570 */
{
    return cgame_syscall(CG_CIN_PLAY_CINEMATIC, arg0, xpos, ypos, width, height, bits);
}

int trap_CIN_StopCinematic(int handle)                  /* 0x3003e590 */
{
    return cgame_syscall(CG_CIN_STOP_CINEMATIC, handle);
}

int trap_CIN_RunCinematic(int handle)                   /* 0x3003e5a0 */
{
    return cgame_syscall(CG_CIN_RUN_CINEMATIC, handle);
}

void trap_CIN_DrawCinematic(int handle)                 /* 0x3003e5b0 */
{
    cgame_syscall(CG_CIN_DRAW_CINEMATIC, handle);
}

void trap_CIN_SetExtents(int handle, int x, int y, int w, int h)  /* 0x3003e5c0 */
{
    cgame_syscall(CG_CIN_SET_EXTENTS, handle, x, y, w, h);
}

qboolean trap_GetEntityToken(char *buffer, int bufferSize)  /* 0x3003e5e0 */
{
    return cgame_syscall(CG_R_GET_ENTITY_TOKEN, buffer, bufferSize);
}

int trap_hunkUsed(void)                        /* 0x3003e5f0 */
{
    return cgame_syscall(CG_HUNK_USED);
}

int trap_UI_LoadMenu(const char *menuFile)           /* 0x3003e600 */
{
    return cgame_syscall(CG_R_REGISTERMENU, menuFile);
}

int trap_UI_Popup(const char *menuName)             /* 0x3003e610 */
{
    return cgame_syscall(CG_UI_IS_MENU_OPEN, menuName);
}

void trap_UI_ClosePopup(const char *menuName)             /* 0x3003e620 */
{
    cgame_syscall(CG_UI_CLOSE_POPUP, menuName);
}

void trap_UI_CloseAllMenus(void)         /* 0x3003e630 */
{
    cgame_syscall(CG_MAP_RESTART_RESET_RENDERER);
}

const char *trap_UI_GetMapDisplayName(const char *mapName)        /* 0x3003e640 */
{
    return (const char *)cgame_syscall(CG_UI_GET_MAP_DISPLAY_NAME, mapName);
}

const char *trap_UI_GetGameTypeDisplayName(const char *gameType)  /* 0x3003e650 */
{
    return (const char *)cgame_syscall(CG_UI_GET_GAMETYPE_DISPLAY_NAME, gameType);
}

const char *trap_CL_GetServerIPAddress(void)     /* 0x3003e660 */
{
    return (const char *)cgame_syscall(CG_CL_GET_SERVER_IP_ADDRESS);
}

int trap_CL_IsInMatchTimeout(void)                         /* 0x3003e670 */
{
    return cgame_syscall(CG_IS_IN_MATCH_TIMEOUT);
}

void trap_XAnimPrecache(const char *name)               /* 0x3003e680 */
{
    cgame_syscall(CG_XANIM_PRECACHE, name);
}

XAnim *trap_XAnimCreateAnims(const char *debugName, int size)  /* 0x3003e690 */
{
    return (XAnim *)cgame_syscall(CG_XANIM_CREATE_ANIMS, debugName, size);
}

void trap_XAnimCreate(XAnim *anims, unsigned short animIndex, const char *name)  /* 0x3003e6b0 */
{
    cgame_syscall(CG_XANIM_CREATE, anims, animIndex, name);
}

XAnimTree *trap_XAnimCreateTree(XAnim *animTree)        /* 0x3003e6d0 */
{
    return (XAnimTree *)cgame_syscall(CG_XANIM_CREATE_TREE, animTree);
}

void trap_XAnimBlend(XAnim *anims, unsigned short animIndex, const char *name, unsigned short children,
                     unsigned short num, unsigned short flags)                       /* 0x3003e6e0 */
{
    cgame_syscall(CG_XANIM_BLEND, anims, animIndex, name, children, num, flags);
}

void trap_DObjDestroy(XAnimTree *tree)                  /* 0x3003e710 */
{
    cgame_syscall(CG_DOBJ_DESTROY, tree);
}

void trap_XAnimClearGoalWeight(XAnimTree *tree, scr_anim_t anim, float blendTime)  /* 0x3003e720 */
{
    cgame_syscall(CG_XANIM_CLEAR_GOAL_WEIGHT, tree, anim.animIndex, PASSFLOAT(blendTime));
}

/*
 * trap_XAnimClearTreeGoalWeights (0x3003e750) — cgame trap wrapper for syscall
 * id 0x8a (138), the non-strict sibling of the wrapper below. Same body shape:
 * (0x8a, tree, (uint16_t)anim, blendTime bits). Its callers inline it
 * (CG_ResetPlayerEntity 0x30034880).
 */
void trap_XAnimClearTreeGoalWeights(XAnimTree *tree, scr_anim_t anim, float blendTime)
{
    cgame_syscall(CG_XANIM_CLEAR_TREE_GOAL_WEIGHTS, (intptr_t)tree, anim.animIndex, PASSFLOAT(blendTime));
}

/*
 * trap_XAnimClearTreeGoalWeightsStrict — cgame trap wrapper for syscall id 0x8b (139).
 *
 * It forwards three stack arguments to cgame_syscall (the VM trap pointer at
 * .data 0x30085e9c, distinct from the KERNEL32/USER32/GDI32 IAT at
 * 0x3006f000..0x3006f168) and leaves the syscall's int32 result in EAX.
 *
 * Calling convention (all args cdecl on the stack; the wrapper issues a plain RET
 * at 0x3003e7a4, so the THREE incoming args are caller-cleaned; the ADD ESP,0x10
 * at 0x3003e7a1 only balances the 4 dwords this function pushed for the CALL):
 *   [ESP+0x04]=arg0  [ESP+0x08]=arg1  [ESP+0x0c]=arg2
 *
 * Dataflow (offsets shown before the first push):
 *   0x3003e780  MOV   EAX,[ESP+0xc]           ; EAX = arg2
 *   0x3003e784  MOVZX EDX,word ptr [ESP+0x8]  ; EDX = (uint16_t)arg1
 *   0x3003e789  MOV   ECX,EAX                 ; ECX = arg2
 *   0x3003e78b  PUSH  ECX                     ; push arg2
 *   0x3003e78c  MOV   [ESP+0x10],EAX          ; dead store back into caller's arg2
 *                                             ;   slot (compiler register-shuffle
 *                                             ;   artifact; no source effect)
 *   0x3003e790  MOV   EAX,[ESP+0x8]           ; EAX = arg0 (slot after 1 push)
 *   0x3003e794  PUSH  EDX                     ; push (uint16_t)arg1
 *   0x3003e795  PUSH  EAX                     ; push arg0
 *   0x3003e796  PUSH  0x8b                     ; push command id 139
 *   0x3003e79b  CALL  [cgame_syscall]
 *   0x3003e7a1  ADD   ESP,0x10                ; balance the 4 pushes
 * Because the stack grows downward, cgame_syscall receives the args in ascending
 * order as (0x8b, arg0, (uint16_t)arg1, arg2). arg1 is narrowed to its low 16 bits
 * (zero-extended, MOVZX word); arg0 and arg2 pass full 32 bits.
 *
 * The original engine dispatcher maps command 139 to
 * XAnimClearTreeGoalWeightsStrict, and the same-module PPC binary supplies the
 * exact wrapper name trap_XAnimClearTreeGoalWeightsStrict. This wrapper sits in
 * the same XAnim/DObj trap-wrapper cluster as the adjacent goal-weight wrappers.
 *
 * That is rejected — size matching is disallowed
 * and the body is a pure trap forwarder to the cgame VM syscall pointer, not an
 * angle-difference computation.
 */
void trap_XAnimClearTreeGoalWeightsStrict(XAnimTree *tree, scr_anim_t anim,
                                          float blendTime)
{
    cgame_syscall(CG_XANIM_CLEAR_TREE_GOAL_WEIGHTS_STRICT,
                  (intptr_t)tree, anim.animIndex,
                  PASSFLOAT(blendTime));
}

int trap_XAnimSetCompleteGoalWeightKnob(XAnimTree *tree, scr_anim_t anim, float weight, float blendTime,
                                        float rate, unsigned short notifyName, qboolean restart)  /* 0x3003e7b0 */
{
    return cgame_syscall(CG_XANIM_SET_COMPLETE_GOAL_WEIGHT_KNOB, tree, anim.animIndex, PASSFLOAT(weight),
                         PASSFLOAT(blendTime), PASSFLOAT(rate), notifyName, restart);
}

// Source: uo_cgame_mp_x86.dll 0x3003e800..0x3003e852
//
// trap_XAnimSetCompleteGoalWeightKnobAll: cgame system-call wrapper for trap id
// 0x8d (141). It forwards an XAnimTree pointer, animation and knob indices,
// three raw float payloads, a notify name, and the restart flag. The Windows
// wrapper zero-extends the low words of anim, knob, and notifyName before the
// call; the other five payloads remain full dwords. The recovered engine
// dispatcher independently proves this exact service and argument order.

int32_t trap_XAnimSetCompleteGoalWeightKnobAll(XAnimTree *tree, scr_anim_t anim, scr_anim_t knob, float weight,
                                               float blendTime, float rate, uint16_t notifyName, qboolean restart)
{
    return (int32_t)cgame_syscall(CG_XANIM_SET_COMPLETE_GOAL_WEIGHT_KNOB_ALL,
                                   (intptr_t)tree,
                                   anim.animIndex,
                                   knob.animIndex,
                                   PASSFLOAT(weight),
                                   PASSFLOAT(blendTime),
                                   PASSFLOAT(rate),
                                   notifyName,
                                   restart);
}

void trap_XAnimClearChildGoalWeights(XAnimTree *tree, scr_anim_t anim, float blendTime)  /* 0x3003e860 */
{
    cgame_syscall(CG_XANIM_CLEAR_CHILD_GOAL_WEIGHTS, tree, anim.animIndex, PASSFLOAT(blendTime));
}

/*
 * trap_XAnimSetGoalWeight — thin cdecl cgame trap wrapper for syscall id 0x8f (143).
 *
 * It forwards its seven stack arguments to cgame_syscall (the VM trap pointer at
 * .data 0x30085e9c, distinct from the KERNEL32/USER32/GDI32 IAT) and returns the
 * syscall's int32 result in EAX. This is the exact structural sibling of trap_XAnimSetCompleteGoalWeight
 * (0x3003e8e0, trap 0x90): same interleaved [ESP+0x14]-scratch push sequence, same
 * two 16-bit narrowings.
 *
 * Calling convention (all args cdecl on the stack; the wrapper issues a plain RET,
 * so the SEVEN incoming args are caller-cleaned; the ADD ESP,0x20 at 0x3003e8d8
 * only balances the 8 dwords this function pushed for the CALL). Incoming slots:
 *   [ESP+0x04]=arg0 [ESP+0x08]=arg1 [ESP+0x0c]=arg2 [ESP+0x10]=arg3
 *   [ESP+0x14]=arg4 [ESP+0x18]=arg5 [ESP+0x1c]=arg6
 * Confirmed at the call site 0x30033277: caller pushes 7 dwords then ADD ESP,0x1c
 * (7 dwords) after the call — caller-cleaned cdecl. There arg4 = 0x3f800000 (1.0f
 * float bits) and arg5 = arg6 = 0, matching the CG_XANIM_SET_GOAL_WEIGHT per-slot weapon-HUD /
 * overlay update semantics also emitted directly by CG_StartWeaponAnim
 * (0x30042ac0).
 *
 * The body interleaves reloads through the [ESP+0x14] scratch slot with the pushes,
 * but the dataflow reduces to pushing (in this order) arg6, (uint16_t)arg5, arg4,
 * arg3, arg2, (uint16_t)arg1, arg0, then the command 0x8f. Because the stack grows
 * downward, cgame_syscall receives them in ascending order as
 *   (0x8f, arg0, (uint16_t)arg1, arg2, arg3, arg4, (uint16_t)arg5, arg6).
 *
 * Two args are narrowed to their low 16 bits, zero-extended, before the push:
 *   0x3003e8a9  MOVZX ECX,word ptr [ESP+0x1c]  ; -> (uint16_t)arg5  (a5 slot after 1 push)
 *   0x3003e8c0  MOVZX EDX,word ptr [ESP+0x14]  ; -> (uint16_t)arg1  (a1 slot after 3 pushes)
 * The remaining five args (arg0, arg2, arg3, arg4, arg6) pass full 32 bits.
 *
 * That is rejected — Q_strncpyz is a bounded
 * string copy (dest/src pointers + length, strncpy + NUL terminate), whereas this
 * body touches no string, copies no bytes, and is a pure 7-arg forwarder to the
 * cgame VM syscall pointer. Size matching is disallowed and the body contradicts
 * the guess, so the function is named trap_XAnimSetGoalWeight. The recovered
 * engine dispatcher independently maps command 0x8f to XAnimSetGoalWeight.
 */
int32_t trap_XAnimSetGoalWeight(XAnimTree *tree, scr_anim_t anim, float weight,
                                float blendTime, float rate,
                                uint16_t notifyName, qboolean restart)
{
    return (int32_t)cgame_syscall(CG_XANIM_SET_GOAL_WEIGHT,
                         (intptr_t)tree,
                         anim.animIndex,
                         PASSFLOAT(weight),
                         PASSFLOAT(blendTime),
                         PASSFLOAT(rate),
                         notifyName,
                         restart);
}

/*
 * trap_XAnimSetCompleteGoalWeight — thin cdecl cgame trap wrapper for syscall id 0x90 (144).
 *
 * It forwards its seven stack arguments to cgame_syscall (the VM trap pointer at
 * .data 0x30085e9c, distinct from the KERNEL32/USER32/GDI32 IAT which lives at
 * 0x3006f000..0x3006f168) and returns the syscall's int32 result in EAX.
 *
 * Calling convention (all args cdecl on the stack; the wrapper issues a plain RET,
 * so the SEVEN incoming args are caller-cleaned; the ADD ESP,0x20 at 0x3003e928
 * only balances the 8 dwords this function pushed for the CALL):
 *   [ESP+0x04]=arg0 [ESP+0x08]=arg1 [ESP+0x0c]=arg2 [ESP+0x10]=arg3
 *   [ESP+0x14]=arg4 [ESP+0x18]=arg5 [ESP+0x1c]=arg6
 *
 * The body interleaves reloads through the [ESP+0x14] scratch slot with the pushes,
 * but the dataflow reduces to pushing (in this order) arg6, (uint16_t)arg5, arg4,
 * arg3, arg2, (uint16_t)arg1, arg0, then the command 0x90. Because the stack grows
 * downward, cgame_syscall receives them in ascending order as
 *   (0x90, arg0, (uint16_t)arg1, arg2, arg3, arg4, (uint16_t)arg5, arg6).
 *
 * Two args are narrowed to their low 16 bits, zero-extended, before the push:
 *   0x3003e8f9  MOVZX ECX,word ptr [ESP+0x1c]  ; -> (uint16_t)arg5  (a5 slot after 1 push)
 *   0x3003e910  MOVZX EDX,word ptr [ESP+0x14]  ; -> (uint16_t)arg1  (a1 slot after 3 pushes)
 * The remaining five args (arg0, arg2, arg3, arg4, arg6) pass full 32 bits.
 *
 * That is rejected — KeywordHash_Add is a
 * two-pointer hash-bucket linked-list insert, whereas this body computes no hash,
 * touches no struct, and is a pure 7-arg forwarder to the cgame VM syscall pointer.
 * Size matching is disallowed and the body contradicts the guess, so the function
 * is named trap_XAnimSetCompleteGoalWeight. The recovered engine dispatcher
 * independently maps command 0x90 to XAnimSetCompleteGoalWeight.
 */
void trap_XAnimSetCompleteGoalWeight(XAnimTree *tree, uint32_t anim,
                                     float weight, float blendTime, float rate,
                                     uint16_t notifyName, qboolean restart)
{
    cgame_syscall(CG_XANIM_SET_COMPLETE_GOAL_WEIGHT,
                  (intptr_t)tree,
                  (uint16_t)anim,
                  PASSFLOAT(weight),
                  PASSFLOAT(blendTime),
                  PASSFLOAT(rate),
                  notifyName,
                  restart);
}

void trap_XAnimSetAnimRate(XAnimTree *tree, scr_anim_t anim, float rate)  /* 0x3003e930 */
{
    cgame_syscall(CG_XANIM_SET_ANIM_RATE, tree, anim.animIndex, PASSFLOAT(rate));
}

/*
 * trap_XAnimIsLooped — cgame trap 0x92. The scr_anim_t record stays a stack
 * argument; its tree word (SHR of the whole dword) and anim word (MOVZX) are
 * forwarded as the trap's two arguments.
 */
qboolean trap_XAnimIsLooped(scr_anim_t anim)
{
    return (qboolean)cgame_syscall(CG_XANIM_IS_LOOPED_BY_TREE_INDEX,
                                   anim.treeIndex, anim.animIndex);
}

qboolean trap_XAnimIsLooping(XAnim *anims, scr_anim_t anim)  /* 0x3003e980 */
{
    return cgame_syscall(CG_XANIM_IS_LOOPING, anims, anim.animIndex);
}

void trap_XAnimSetTime(XAnimTree *tree, scr_anim_t anim, float time)  /* 0x3003e9a0 */
{
    cgame_syscall(CG_XANIM_SET_TIME, tree, anim.animIndex, PASSFLOAT(time));
}

/*
 * trap_XAnimGetTime — cgame trap 149 (0x95). The tree arrives in ECX (LTCG) and
 * the scr_anim_t record on the stack. The int result's bits are returned as the
 * float (Q3 idiom): MSVC stores EAX over the dead record slot, pops the
 * pushed arguments, then FLDs it.
 */
float trap_XAnimGetTime(XAnimTree *tree, scr_anim_t anim)
{
    int32_t temp;

    temp = (int32_t)cgame_syscall(CG_XANIM_GET_TIME, (intptr_t)tree, anim.animIndex);
    return *(float *)&temp;
}

/*
 * trap_XAnimGetWeight — cgame trap 150 (0x96), the twin of trap_XAnimGetTime:
 * tree in ECX, scr_anim_t on the stack, result bits returned as a float.
 */
float trap_XAnimGetWeight(XAnimTree *tree, scr_anim_t anim)
{
    int32_t temp;

    temp = (int32_t)cgame_syscall(CG_XANIM_GET_WEIGHT, (intptr_t)tree, anim.animIndex);
    return *(float *)&temp;
}

void trap_DObjInvalidateSkels(void)                     /* 0x3003ea10 */
{
    cgame_syscall(CG_DOBJ_INVALIDATE_SKELS);
}

void trap_DObjUpdateInfo(DObj *obj, float dtime) /* 0x3003ea20 */
{
    cgame_syscall(CG_DOBJ_ADVANCE_SERVER_TIME, obj, PASSFLOAT(dtime));
}

int trap_DObjGetClientNotifyList(xanim_deferred_notify_t **outList)  /* 0x3003ea40 */
{
    return cgame_syscall(CG_DOBJ_GET_CLIENT_NOTIFY_LIST, outList);
}

void trap_DObjCalcAnim(DObj *obj, int *partBits)        /* 0x3003ea50 */
{
    cgame_syscall(CG_DOBJ_CALC_ANIM, obj, partBits);
}

void trap_DObjDisplayAnim(DObj *obj)                    /* 0x3003ea70 */
{
    cgame_syscall(CG_DOBJ_DISPLAY_ANIM, obj);
}

void trap_XAnimCalcDelta(XAnimTree *tree, scr_anim_t anim, float *rot, float *trans, qboolean bUseGoalWeight)  /* 0x3003ea80 */
{
    cgame_syscall(CG_XANIM_CALC_DELTA, tree, anim.animIndex, rot, trans, bUseGoalWeight);
}

void trap_XAnimCalcAbsDelta(XAnimTree *tree, scr_anim_t anim, float *rot, float *trans)  /* 0x3003eaa0 */
{
    cgame_syscall(CG_XANIM_CALC_ABS_DELTA, tree, anim.animIndex, rot, trans);
}

void trap_XAnimGetRelDelta(scr_anim_t anim, float *rot, float *trans, float time1, float time2)  /* 0x3003eac0 */
{
    cgame_syscall(CG_XANIM_GET_REL_DELTA, anim.treeIndex, anim.animIndex, rot, trans, PASSFLOAT(time1),
                  PASSFLOAT(time2));
}

void trap_XAnimGetAbsDelta(scr_anim_t anim, float *rot, float *trans, float time)  /* 0x3003eb00 */
{
    cgame_syscall(CG_XANIM_GET_ABS_DELTA, anim.treeIndex, anim.animIndex, rot, trans, PASSFLOAT(time));
}

DObjSkelMat *trap_DObjGetMatrixArray(const DObj *obj)  /* 0x3003eb30 */
{
    return (DObjSkelMat *)cgame_syscall(CG_DOBJ_GET_BONE_MATRICES, obj, 0);
}

DObjAnimMat *trap_DObjGetRotTransArray(const DObj *obj)  /* 0x3003eb50 */
{
    return (DObjAnimMat *)cgame_syscall(CG_DOBJ_GET_ROT_TRANS_ARRAY, obj);
}

/* Both return the engine result in EAX; CG_mg42_DoControllers 0x3001e9f0 and
 * CG_Vehicle_DoControllers test it. */
qboolean trap_DObjSetRotTransIndex(DObj *obj, const uint32_t *partBits, int boneIndex)  /* 0x3003eb60 */
{
    return cgame_syscall(CG_DOBJ_SET_ROT_TRANS_INDEX, obj, partBits, boneIndex);
}

qboolean trap_DObjSetControlRotTransIndex(DObj *obj, const uint32_t *partBits, int boneIndex)  /* 0x3003eb80 */
{
    return cgame_syscall(CG_DOBJ_SET_CONTROL_ROT_TRANS_INDEX, obj, partBits, boneIndex);
}

/*
 * trap_XAnimGetAnimName — cgame trap 0xa4, the twin of trap_XAnimIsLooped:
 * forwards the record's tree and anim words and returns the engine-owned name.
 */
const char *trap_XAnimGetAnimName(scr_anim_t anim)
{
    return (const char *)cgame_syscall(CG_XANIM_GET_ANIM_NAME,
                                       anim.treeIndex, anim.animIndex);
}

DObj *trap_GetDObj(int handle)                    /* 0x3003ebc0 */
{
    return (DObj *)cgame_syscall(CG_DOBJ_GET_HANDLE, handle);
}

void UnresolvedFunction_3003ebd0(void *models, unsigned short numModels, XAnimTree *tree, int handle)  /* 0x3003ebd0 */
{
    cgame_syscall(CG_DOBJ_CREATE, models, numModels, tree, handle);
}

void trap_DObjCreate(void *models, unsigned short numModels, XAnimTree *tree, int handle)  /* 0x3003ebf0 */
{
    cgame_syscall(CG_CLIENT_DOBJ_CREATE, models, numModels, tree, handle);
}

/*
 * trap_SafeDObjFree (0x3003ec10) — cgame trap 0xa8. LTCG passes both
 * arguments in registers; CG_SafeDObjFree inlines it.
 */
void trap_SafeDObjFree(int32_t entityNum, qboolean releaseRuntimeTree)
{
    cgame_syscall(CG_SAFE_CLIENT_DOBJ_FREE, entityNum, releaseRuntimeTree);
}

XAnim *trap_XAnimGetAnims(XAnimTree *tree)              /* 0x3003ec30 */
{
    return (XAnim *)cgame_syscall(CG_XANIM_GET_ANIMS, tree);
}

int trap_DObjGetAllocSkelSize(const DObj *obj)          /* 0x3003ec40 */
{
    return cgame_syscall(CG_DOBJ_GET_ALLOC_SKEL_SIZE, obj);
}

int trap_DObjCreateSkelForBone(DObj *obj, int boneIndex)  /* 0x3003ec50 */
{
    return cgame_syscall(CG_DOBJ_CREATE_SKEL_FOR_BONE, obj, boneIndex);
}

int trap_DObjCreateSkelForBones(DObj *obj, int *partBits)  /* 0x3003ec70 */
{
    return cgame_syscall(CG_DOBJ_CREATE_SKEL_FOR_BONES, obj, partBits);
}

void trap_DObjGetHierarchyBits(const DObj *obj, int boneIndex, int *partBits)  /* 0x3003ec90 */
{
    cgame_syscall(CG_DOBJ_GET_HIERARCHY_BITS, obj, boneIndex, partBits);
}

void trap_DObjCalcSkel(DObj *obj, int *partBits)        /* 0x3003ecb0 */
{
    cgame_syscall(CG_DOBJ_CALC_SKEL, obj, partBits);
}

qboolean trap_XModelExists(const char *name)            /* 0x3003ecd0 */
{
    return cgame_syscall(CG_XMODEL_EXISTS, name);
}

/* The engine fills basePose from DObjGetModel(obj, modelIndex). */
void trap_XModelGetBasePose(const DObj *obj, int modelIndex, DObjSkelMat *basePose)  /* 0x3003ece0 */
{
    cgame_syscall(CG_XMODEL_GET_BASE_POSE, obj, modelIndex, basePose);
}

int trap_DObjNumBones(const DObj *obj)                  /* 0x3003ed00 */
{
    return cgame_syscall(CG_DOBJ_NUM_BONES, obj);
}

int trap_DObjGetBoneIndex(const DObj *obj, const char *name)  /* 0x3003ed10 */
{
    return cgame_syscall(CG_DOBJ_GET_BONE_INDEX, obj, name);
}

const char *trap_DObjGetBoneName(const DObj *obj, int boneIndex)  /* 0x3003ed30 */
{
    return (const char *)cgame_syscall(CG_DOBJ_GET_BONE_NAME, obj, boneIndex);
}

void trap_DObjBuildPartCollisionTable(const DObj *obj, void *table)  /* 0x3003ed50 */
{
    cgame_syscall(CG_DOBJ_BUILD_PART_COLLISION_TABLE, obj, table);
}

XAnimTree *trap_DObjGetTree(const DObj *obj)            /* 0x3003ed70 */
{
    return (XAnimTree *)cgame_syscall(CG_DOBJ_GET_TREE, obj);
}

qboolean trap_XAnimIsPrimitive(scr_anim_t anim)         /* 0x3003ed80 */
{
    return cgame_syscall(CG_XANIM_IS_PRIMITIVE, anim.treeIndex, anim.animIndex);
}

int trap_XAnimGetLength(XAnim *anims, unsigned short animIndex)  /* 0x3003eda0 */
{
    return cgame_syscall(CG_XANIM_GET_LENGTH, anims, animIndex);
}

qboolean trap_XAnimHasFinished(XAnimTree *tree, scr_anim_t anim)  /* 0x3003edc0 */
{
    return cgame_syscall(CG_XANIM_HAS_FINISHED, tree, anim.animIndex);
}

/*
 * trap_XAnimGetNumChildren — cgame trap 0xb9: forwards the scr_anim_t record's
 * tree and anim words.
 */
int32_t trap_XAnimGetNumChildren(scr_anim_t anim)
{
    return (int32_t)cgame_syscall(CG_XANIM_GET_NUM_CHILDREN,
                                  anim.treeIndex, anim.animIndex);
}

/*
 * trap_XAnimGetChildAt — cgame trap 0xba. The scr_anim_t record is a stack
 * argument and childIndex arrives in EAX (LTCG). The trap's 16-bit result
 * replaces the record's anim word in place (MOV WORD [ESP+0x14],AX) and the
 * whole record is returned in EAX.
 */
scr_anim_t trap_XAnimGetChildAt(scr_anim_t anim, int32_t childIndex)
{
    anim.animIndex = (uint16_t)cgame_syscall(CG_XANIM_GET_CHILD_AT,
                                             anim.treeIndex, anim.animIndex,
                                             childIndex);
    return anim;
}

int trap_XAnimGetAnimTreeSize(XAnim *anims)             /* 0x3003ee30 */
{
    return cgame_syscall(CG_XANIM_GET_ANIM_TREE_SIZE, anims);
}

void trap_XAnimCloneAnimTree(const XAnimTree *from, XAnimTree *to)  /* 0x3003ee40 */
{
    cgame_syscall(CG_XANIM_CLONE_ANIM_TREE, from, to);
}

void trap_DObjDumpInfo(const DObj *obj)                 /* 0x3003ee60 */
{
    cgame_syscall(CG_DOBJ_DUMP_INFO, obj);
}

void trap_StatMon_Warning(int type, int duration, const char *material)  /* 0x3003ee70 */
{
    cgame_syscall(CG_STATMON_WARNING, type, duration, material);
}

void trap_GetStatsArray(void **list, int *count)  /* 0x3003ee90 */
{
    cgame_syscall(CG_GET_EXPIRING_ICON_LIST, list, count);
}

void *trap_Z_MallocInternal(int size)                   /* 0x3003eeb0 */
{
    return (void *)cgame_syscall(CG_Z_MALLOC_INTERNAL, size);
}

void trap_Z_FreeInternal(void *ptr)                     /* 0x3003eec0 */
{
    cgame_syscall(CG_Z_FREE_INTERNAL, ptr);
}

void trap_AddDebugLine(const vec3_t start, const vec3_t end, const vec4_t color, qboolean depthTest,
                       int duration)                    /* 0x3003eed0 */
{
    cgame_syscall(CG_ADD_DEBUG_LINE, start, end, color, depthTest, duration);
}

void *trap_GetWeaponInfoMemory(int size, int *alreadyAllocated)  /* 0x3003eef0 */
{
    return (void *)cgame_syscall(CG_GET_WEAPON_INFO_MEMORY, size, alreadyAllocated);
}

void trap_FreeWeaponInfoMemory(int source)              /* 0x3003ef10 */
{
    cgame_syscall(CG_FREE_WEAPON_INFO_MEMORY, source);
}

void *trap_Hunk_AllocInternal(int size)                 /* 0x3003ef20 */
{
    return (void *)cgame_syscall(CG_HUNK_ALLOC_ALIGN, size);
}

void *trap_Hunk_AllocLowInternal(int size)              /* 0x3003ef30 */
{
    return (void *)cgame_syscall(CG_HUNK_ALLOC_LOW_ALIGN, size);
}

void *trap_Hunk_AllocAlignInternal(int size, int alignment)  /* 0x3003ef40 */
{
    return (void *)cgame_syscall(CG_HUNK_ALLOC_ALIGN_EXPLICIT, size, alignment);
}

void *trap_Hunk_AllocLowAlignInternal(int size, int alignment)  /* 0x3003ef60 */
{
    return (void *)cgame_syscall(CG_HUNK_ALLOC_LOW_ALIGN_EXPLICIT, size, alignment);
}

int trap_GetNumScriptVars(void)                         /* 0x3003ef80 */
{
    return cgame_syscall(CG_GET_NUM_SCRIPT_VARS);
}

int trap_GetNumScriptThreads(void)                      /* 0x3003ef90 */
{
    return cgame_syscall(CG_GET_NUM_SCRIPT_THREADS);
}

int trap_GetStringUsage(void)                           /* 0x3003efa0 */
{
    return cgame_syscall(CG_GET_STRING_USAGE);
}

void trap_MSS_SetListener(int clientNum, const vec3_t origin, const vec3_t axis[3])  /* 0x3003efb0 */
{
    cgame_syscall(CG_MSS_SET_LISTENER, clientNum, origin, axis);
}

void trap_MSS_UpdateLoopingSounds(void)                 /* 0x3003efd0 */
{
    cgame_syscall(CG_MSS_UPDATE_LOOPING_SOUNDS);
}

void trap_MSS_StopSounds(int fadeTime)          /* 0x3003efe0 */
{
    cgame_syscall(CG_MSS_STOP_SOUNDS, fadeTime);
}

void trap_MSS_PlayMusicAlias(snd_alias_t *alias)        /* 0x3003eff0 */
{
    cgame_syscall(CG_MSS_PLAY_MUSIC_ALIAS, alias);
}

void trap_MSS_StopMusic(int fadeTime)                   /* 0x3003f000 */
{
    cgame_syscall(CG_MSS_STOP_MUSIC, fadeTime);
}

void trap_MSS_PlayAmbientAlias(snd_alias_t *alias, int fadeTime)  /* 0x3003f010 */
{
    cgame_syscall(CG_MSS_PLAY_AMBIENT_ALIAS, alias, fadeTime);
}
/*
 * trap_MSS_FadeAllSounds — thin cdecl wrapper for cgame syscall id 0xdb
 * (CG_MSS_FADE_ALL_SOUNDS). The Windows engine dispatcher proves that the
 * service it invokes is MSS_FadeAllSounds; the former FX-oriented recovery
 * name described neither the receiver nor the caller's sound-fade command.
 *
 * Body (0x3003f030..0x3003f04b):
 *   MOV  EAX,[ESP+0x4]      ; EAX = the single incoming stack argument (a float word)
 *   PUSH ECX                ; trap payload1 = incoming ECX duration
 *   MOV  EDX,EAX
 *   PUSH EDX                ; cgame_syscall payload0 = the float word (arg)
 *   PUSH 0xdb               ; command = CG_MSS_FADE_ALL_SOUNDS
 *   MOV  [ESP+0x10],EAX     ; spill the float back to the caller's own arg slot
 *                           ;   (compiler artifact of the float local; same value)
 *   CALL [0x30085e9c]       ; cgame_syscall(0xdb, floatBits, <ECX scratch>)
 *   ADD  ESP,0xc            ; drop the 3 pushed dwords (caller-cleaned cdecl)
 *   RET                     ; plain RET; caller cleans the single stack float arg
 *
 * Argument shape: the sole call site (0x3003b03b) does `FSTP DWORD [ESP]` immediately
 * before the CALL and `ADD ESP,4` after it, so it passes exactly one 4-byte float and
 * cleans one dword. This wrapper forwards that float (as its raw bit pattern) as the
 * trap's first payload dword. The trap's real 2-argument shape is
 * (float targetVolume, int durationMsec) — the
 * siblings CG_SetInitialSnapshot (0x3003c9d0), FUN_3003d2d0, and
 * CG_Shutdown (0x3002e390) all issue the same fade-all command
 * with (1.0f_bits, 0). This thin wrapper receives the duration in ECX: the
 * sole caller at 0x3003b039 explicitly does
 * `MOV ECX,ESI` immediately before the call. The wrapper therefore has a mixed ABI:
 * float on the stack and duration in ECX, modeled as two ordinary parameters.
 *
 * CoDUOMP.exe's syscall arm at 0x00402a2f passes the float and duration to
 * MSS_FadeAllSounds (0x004533d0), proving the service and wrapper roles. The
 * return value is unused.
 */
void trap_MSS_FadeAllSounds(float targetVolume, int32_t durationMsec)
{
    cgame_syscall(CG_MSS_FADE_ALL_SOUNDS, PASSFLOAT(targetVolume),
                  durationMsec);
}

void trap_MSS_FadeSelectSounds(const float *channelVolumes, int fadeTime)  /* 0x3003f050 */
{
    cgame_syscall(CG_MSS_FADE_SELECT_SOUNDS, channelVolumes, fadeTime);
}
/*
 * trap_MSS_SetEnvironmentEffects (0x3003f070) — cgame trap 0xdd. LTCG passes
 * fadeTime in ECX; the float reverb level passes through PASSFLOAT. When
 * CG_EndShellShockSound inlines it, the PASSFLOAT call is evaluated before the
 * argument pushes, so the float is stored to a caller slot and reloaded.
 */
void trap_MSS_SetEnvironmentEffects(const char *roomType, float reverbLevel,
                                    int32_t fadeTime)
{
    cgame_syscall(CG_MSS_SET_ENVIRONMENT_EFFECTS, (intptr_t)roomType,
                  PASSFLOAT(reverbLevel), fadeTime);
}

int trap_MSS_GetSoundOverlay(int mode, void *overlays, int maxOverlays, int *numOverlays)  /* 0x3003f090 */
{
    return cgame_syscall(CG_MSS_GET_SOUND_OVERLAY, mode, overlays, maxOverlays, numOverlays);
}

void trap_SetUserCmdValue(int stateValue, float sensitivityScale)  /* 0x3003f0b0 */
{
    cgame_syscall(CG_SET_USER_CMD_VALUE, stateValue, PASSFLOAT(sensitivityScale));
}

void trap_SetClientLerpOrigin(float x, float y, float z)  /* 0x3003f0d0 */
{
    cgame_syscall(CG_SET_CLIENT_LERP_ORIGIN, PASSFLOAT(x), PASSFLOAT(y), PASSFLOAT(z));
}

void trap_Key_GetBindingBuf(int32_t keynum, char *buffer,
                            int32_t bufferSize)
{
    (void)cgame_syscall(CG_KEY_GET_BINDING_BUF, keynum,
                        (intptr_t)buffer, bufferSize);
}

void trap_Key_SetBinding(int32_t keynum, const char *binding)
{
    (void)cgame_syscall(CG_KEY_SET_BINDING, keynum, (intptr_t)binding);
}

void trap_Key_KeynumToStringBuf(int32_t keynum, char *buffer,
                                int32_t bufferSize)
{
    (void)cgame_syscall(CG_KEY_KEYNUM_TO_STRING_BUF, keynum,
                        (intptr_t)buffer, bufferSize);
}

qhandle_t trap_FX_RegisterEffect(const char *name)      /* 0x3003f160 */
{
    return cgame_syscall(CG_FX_REGISTER_EFFECT, name);
}

int trap_FX_GetBoneIndex(int objId, const char *tagName)     /* 0x3003f170 */
{
    return cgame_syscall(CG_RESOLVE_TAG, objId, tagName);
}

void trap_FX_PlaySimpleEffect(qhandle_t effect, const vec3_t origin)  /* 0x3003f190 */
{
    cgame_syscall(CG_FX_PLAY_SIMPLE_EFFECT, effect, origin);
}

void trap_FX_PlayEffect(qhandle_t effect, const vec3_t origin, const vec3_t axis[3])  /* 0x3003f1b0 */
{
    cgame_syscall(CG_FX_PLAY_EFFECT, effect, origin, axis);
}

void trap_FX_PlayEntityEffect(qhandle_t effect, const vec3_t origin, const vec3_t axis[3], int entityNum)  /* 0x3003f1d0 */
{
    cgame_syscall(CG_FX_PLAY_ENTITY_EFFECT, effect, origin, axis, entityNum);
}

void trap_FX_PlaySimpleEffectID(qhandle_t effect, const vec3_t origin)  /* 0x3003f1f0 */
{
    cgame_syscall(CG_PLAY_EFFECT_ORIGIN, effect, origin);
}

void trap_FX_PlayEffectID(qhandle_t effect, const vec3_t origin, const vec3_t dir)  /* 0x3003f210 */
{
    cgame_syscall(CG_PLAY_EFFECT_ORIENTED, effect, origin, dir);
}

/* 0x3003f230: a second, one-argument wrapper for trap 232; no caller or
 * distinguishing evidence names it. */
void UnresolvedFunction_3003f230(qhandle_t effect)
{
    cgame_syscall(CG_PLAY_EFFECT_ORIENTED, effect);
}

void trap_FX_PlayEntityEffectID(qhandle_t effect, const vec3_t origin, const vec3_t axis[3], const void *tag)  /* 0x3003f240 */
{
    cgame_syscall(CG_PLAY_EFFECT_ON_TAG, effect, origin, axis, tag);
}

void trap_FX_AddScheduledEffects(void)                  /* 0x3003f260 */
{
    cgame_syscall(CG_FX_ADD_SCHEDULED_EFFECTS);
}

int trap_FX_InitSystem(void)                            /* 0x3003f270 */
{
    return cgame_syscall(CG_FX_INIT_SYSTEM);
}

int trap_FX_FreeSystem(void)                            /* 0x3003f280 */
{
    return cgame_syscall(CG_FX_FREE_ACTIVE);
}

int trap_FX_FreeActive(void)                            /* 0x3003f290 */
{
    return cgame_syscall(CG_FX_FREE_SYSTEM);
}

void trap_FX_AdjustTime(int time)                       /* 0x3003f2a0 */
{
    cgame_syscall(CG_FX_ADJUST_TIME, time);
}

void trap_FX_RewindTime(int time)                       /* 0x3003f2b0 */
{
    cgame_syscall(CG_FX_REWIND_TIME, time);
}

void trap_FX_AdjustCamera(const refdef_t *refdef)       /* 0x3003f2c0 */
{
    cgame_syscall(CG_FX_ADJUST_CAMERA, refdef);
}
/*
 * trap_FX_SetWind — cgame trap 0xf1. The sole caller (CG_ConfigStringModified)
 * passes the direction pointer in EDX (LTCG); intensity stays on the stack and
 * passes through PASSFLOAT.
 */
void trap_FX_SetWind(const vec3_t direction, float intensity)
{
    cgame_syscall(CG_FX_SET_WIND, (intptr_t)direction, PASSFLOAT(intensity));
}

/* 0x3003f2f0..0x3003f320: one-argument wrappers for ids the engine rejects. */
void UnresolvedFunction_3003f2f0(int arg)
{
    cgame_syscall(CG_RESERVED_242, arg);
}

void UnresolvedFunction_3003f300(int arg)
{
    cgame_syscall(CG_RESERVED_243, arg);
}

void UnresolvedFunction_3003f310(int arg)
{
    cgame_syscall(CG_RESERVED_244, arg);
}

void UnresolvedFunction_3003f320(int arg)
{
    cgame_syscall(CG_RESERVED_245, arg);
}
/*
 * trap_CapTurnRate (0x3003f330) — cgame trap 0xf6. Both maximum
 * mouse speeds pass through PASSFLOAT; the engine stores them as floats. The
 * shellshock callers inline it; both PASSFLOAT calls are evaluated before the
 * argument pushes (the __forceinline CG_FloatBits form interleaves them).
 */
void trap_CapTurnRate(float maxPitchSpeed, float maxYawSpeed)
{
    cgame_syscall(CG_SET_SHELLSHOCK_MOUSE_LIMITS, PASSFLOAT(maxPitchSpeed),
                  PASSFLOAT(maxYawSpeed));
}

void trap_SetViewAngles(vec3_t angles)              /* 0x3003f360 */
{
    cgame_syscall(CG_VEH_VIEW_ANGLE_DELTA, angles);
}

void trap_SyncTimes(void)                               /* 0x3003f370 */
{
    cgame_syscall(CG_SYNC_TIMES);
}

void trap_ExecuteString(const char *command)           /* 0x3003f380 */
{
    cgame_syscall(CG_EXECUTE_COMMAND, command);
}
