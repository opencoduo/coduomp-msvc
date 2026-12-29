/* Retail cgame cg_shellshock translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
/*
 * Source: uo_cgame_mp_x86.dll 0x30085dc0 / 0x30085e30 (.data) — the shellshock
 * parameter definition tables (see globals.h). 27 entries each, proven by
 * CG_LoadShellShockCvars (0x3003b950): CG_COM_LOAD_CVARS_FROM_BUFFER count 0x1b over the name table and
 * the loop limit 0x6c (27*4) over the target table. The mechanical export had
 * captured only each table's first dword; the full arrays are restored here from
 * the .data image (name strings from .rdata, target pointers into cgame vmCvar
 * BSS). cg_shockParamNames[i] is the cg_shock_* cvar name; cg_shockParamTargets[i]
 * points at the matching scattered vmCvar_t object.
 */
const char *cg_shockParamNames[CG_SHOCK_PARAM_COUNT] = {
    "cg_shock_screenBlendTime",       /* 0x30078bc8 */
    "cg_shock_screenBlendFadeTime",   /* 0x30078ba8 */
    "cg_shock_viewKickPeriod",        /* 0x30078b90 */
    "cg_shock_viewKickRadius",        /* 0x30078b74 */
    "cg_shock_sound",                 /* 0x30078b60 */
    "cg_shock_soundFadeInTime",       /* 0x30078b44 */
    "cg_shock_soundFadeOutTime",      /* 0x30078b20 */
    "cg_shock_soundLoopFadeTime",     /* 0x30078b00 */
    "cg_shock_soundLoopEndDelay",     /* 0x30078ae0 */
    "cg_shock_soundRoomType",         /* 0x30078ac0 */
    "cg_shock_soundWetLevel",         /* 0x30078a9c */
    "cg_shock_soundModEndDelay",      /* 0x30078a7c */
    "cg_shock_volume_auto",           /* 0x30078a64 */
    "cg_shock_volume_menu",           /* 0x30078a48 */
    "cg_shock_volume_weapon",         /* 0x30078a30 */
    "cg_shock_volume_voice",          /* 0x30078a18 */
    "cg_shock_volume_item",           /* 0x300789fc */
    "cg_shock_volume_body",           /* 0x300789e4 */
    "cg_shock_volume_local",          /* 0x300789cc */
    "cg_shock_volume_music",          /* 0x300789b4 */
    "cg_shock_volume_announcer",      /* 0x30078998 */
    "cg_shock_volume_shellshock",     /* 0x3007897c */
    "cg_shock_mouse",                 /* 0x3007896c */
    "cg_shock_mouse_maxpitchspeed",   /* 0x3007894c */
    "cg_shock_mouse_maxyawspeed",     /* 0x3007892c */
    "cg_shock_mouse_sensitivityscale",/* 0x3007890c */
    "cg_shock_mouse_fadeTime",        /* 0x300788f4 */
};
/* The 27 scattered target vmCvar_t objects (defined with the cvars). */
extern vmCvar_t cg_shock_screenBlendTime;
extern vmCvar_t cg_shock_screenBlendFadeTime;
extern vmCvar_t cg_shock_viewKickPeriod;
extern vmCvar_t cg_shock_viewKickRadius;
extern vmCvar_t cg_shock_sound;
extern vmCvar_t cg_shock_soundFadeInTime;
extern vmCvar_t cg_shock_soundFadeOutTime;
extern vmCvar_t cg_shock_soundLoopFadeTime;
extern vmCvar_t cg_shock_soundLoopEndDelay;
extern vmCvar_t cg_shock_soundRoomType;
extern vmCvar_t cg_shock_soundWetLevel;
extern vmCvar_t cg_shock_soundModEndDelay;
extern vmCvar_t cg_shock_volume_auto;
extern vmCvar_t cg_shock_volume_menu;
extern vmCvar_t cg_shock_volume_weapon;
extern vmCvar_t cg_shock_volume_voice;
extern vmCvar_t cg_shock_volume_item;
extern vmCvar_t cg_shock_volume_body;
extern vmCvar_t cg_shock_volume_local;
extern vmCvar_t cg_shock_volume_music;
extern vmCvar_t cg_shock_volume_announcer;
extern vmCvar_t cg_shock_volume_shellshock;
extern vmCvar_t cg_shock_mouse;
extern vmCvar_t cg_shock_mouse_maxpitchspeed;
extern vmCvar_t cg_shock_mouse_maxyawspeed;
extern vmCvar_t cg_shock_mouse_sensitivityscale;
extern vmCvar_t cg_shock_mouse_fadeTime;
/* Source: uo_cgame_mp_x86.dll 0x30085e30 (.data): 27 relocated pointers,
 * exactly the values listed above, in cg_shockParamNames order. */
vmCvar_t *cg_shockParamTargets[CG_SHOCK_PARAM_COUNT] = {
    &cg_shock_screenBlendTime, &cg_shock_screenBlendFadeTime,
    &cg_shock_viewKickPeriod, &cg_shock_viewKickRadius, &cg_shock_sound,
    &cg_shock_soundFadeInTime, &cg_shock_soundFadeOutTime,
    &cg_shock_soundLoopFadeTime, &cg_shock_soundLoopEndDelay,
    &cg_shock_soundRoomType, &cg_shock_soundWetLevel, &cg_shock_soundModEndDelay,
    &cg_shock_volume_auto, &cg_shock_volume_menu, &cg_shock_volume_weapon,
    &cg_shock_volume_voice, &cg_shock_volume_item, &cg_shock_volume_body,
    &cg_shock_volume_local, &cg_shock_volume_music, &cg_shock_volume_announcer,
    &cg_shock_volume_shellshock, &cg_shock_mouse, &cg_shock_mouse_maxpitchspeed,
    &cg_shock_mouse_maxyawspeed, &cg_shock_mouse_sensitivityscale,
    &cg_shock_mouse_fadeTime,
};
/* Source: uo_cgame_mp_x86.dll 0x30071b18 (.rdata); refs=2; first=0x30036352.
 * cg_shellshockRandomTable: precomputed 2-D noise/direction table of (x,y) float
 * pairs driving the shellshock screen-blur displacement. Consumed by the per-frame
 * screen-blur update (0x3003c630), which cubic-interpolates a 4-pair window; ref
 * 0x30036352 only CMPs against the base address. 131 pairs = 128 unique + 3
 * duplicated guard rows (0x30071f18 repeats 0x30071b18). Repaired in place from the
 * mechanical single-uint32 g_const_float_neg_0_56355101 (wrong type). Exact source
 * symbol name unresolved; named by proven role. */
const float cg_shellshockRandomTable[CG_SHELLSHOCK_RANDOM_TABLE_ROWS][2] = {
    { -0.563551f, -0.00443f },
    { -0.282062f, -0.757933f },
    { 0.413047f, 0.244246f },
    { 0.527895f, -0.723897f },
    { -0.329777f, 0.6698f },
    { -0.394248f, -0.76309f },
    { 0.126207f, 0.497769f },
    { 0.004986f, -0.01413f },
    { 0.559913f, 0.112825f },
    { -0.333089f, -0.573283f },
    { 0.335404f, -0.107176f },
    { -0.56906f, -0.213141f },
    { -0.166676f, 0.785084f },
    { 0.299592f, 0.037593f },
    { -0.516867f, 0.510759f },
    { 0.138009f, 0.034823f },
    { -0.156167f, 0.829048f },
    { -0.999458f, 0.020317f },
    { 0.300029f, 0.252944f },
    { 0.030215f, -0.295732f },
    { -0.917362f, -0.050711f },
    { 0.044177f, -0.269289f },
    { 0.588424f, 0.362577f },
    { -0.379913f, 0.619214f },
    { 0.204432f, -0.019423f },
    { 0.018499f, 0.468079f },
    { 0.916187f, -0.247878f },
    { 0.003799f, 0.10821f },
    { 0.057363f, 0.60624f },
    { 0.324595f, 0.158733f },
    { -0.130529f, -0.183388f },
    { 0.715672f, -0.363858f },
    { 0.984258f, 0.106096f },
    { -0.003313f, 0.345535f },
    { -0.320351f, -0.573936f },
    { 0.063455f, -0.003239f },
    { -0.570173f, -0.759313f },
    { 0.106456f, 0.283726f },
    { -0.668163f, 0.142388f },
    { -0.501119f, -0.720006f },
    { -0.253281f, 0.524032f },
    { -0.064084f, -0.165943f },
    { -0.194672f, 0.43355f },
    { -0.2818f, -0.417744f },
    { 0.045786f, 0.402986f },
    { 0.105064f, -0.558937f },
    { 0.312244f, 0.688318f },
    { -0.263294f, -0.256811f },
    { 0.659186f, 0.070672f },
    { 0.093625f, -0.046812f },
    { -0.87502f, 0.288509f },
    { 0.329359f, 0.105941f },
    { -0.181309f, 0.259865f },
    { 0.261597f, -0.07407f },
    { -0.296082f, 0.031858f },
    { 0.038584f, 0.565947f },
    { -0.253445f, -0.717865f },
    { -0.211836f, 0.336521f },
    { 0.890123f, 0.00495f },
    { -0.979825f, -0.17079f },
    { 0.045346f, 0.02224f },
    { -0.345796f, 0.522712f },
    { 0.108525f, 0.165424f },
    { -0.572796f, -0.473399f },
    { 0.368605f, -0.865844f },
    { 0.075571f, -0.327703f },
    { -0.466353f, -0.565594f },
    { -0.358837f, 0.610302f },
    { 0.603884f, 0.440023f },
    { 0.002465f, -0.144449f },
    { -0.294915f, 0.79997f },
    { -0.028347f, -0.112071f },
    { -0.009472f, 0.686061f },
    { 0.07115f, 0.01991f },
    { 0.96269f, 0.024926f },
    { 0.309208f, 0.871549f },
    { -0.123782f, -0.312301f },
    { -0.433055f, -0.895981f },
    { 0.962495f, -0.263777f },
    { -0.51146f, -0.359478f },
    { -0.044013f, 0.02021f },
    { -0.10934f, -0.76123f },
    { 0.171003f, -0.107461f },
    { 0.418912f, 0.435294f },
    { 0.44494f, -0.139643f },
    { 0.518574f, 0.365965f },
    { -0.506997f, 0.655597f },
    { 0.510525f, 0.508961f },
    { -0.296173f, -0.675837f },
    { 0.851332f, 0.307192f },
    { -0.008474f, -0.188744f },
    { 0.552703f, 0.427086f },
    { 0.080334f, -0.002805f },
    { 0.035656f, 0.610991f },
    { 0.770593f, 0.398874f },
    { -0.522137f, 0.324362f },
    { 0.006045f, 0.042788f },
    { 0.482456f, 0.848994f },
    { 0.226058f, -0.522367f },
    { -0.674606f, -0.547814f },
    { -0.441998f, 0.59884f },
    { -0.183957f, -0.270234f },
    { 0.51885f, 0.634946f },
    { 0.430386f, 0.125257f },
    { -0.185496f, -0.264459f },
    { 0.02369f, 0.312978f },
    { -0.444287f, 0.849928f },
    { 0.291978f, -0.897679f },
    { -0.045826f, -0.047128f },
    { -0.114246f, 0.511975f },
    { 0.738133f, 0.607667f },
    { -0.786889f, -0.384057f },
    { 0.182993f, 0.265086f },
    { -0.39945f, -0.309031f },
    { -0.482895f, 0.265662f },
    { 0.059671f, 0.09776f },
    { 0.793174f, -0.015972f },
    { 0.201658f, 0.492445f },
    { -0.707371f, -0.02619f },
    { -0.320882f, 0.37228f },
    { 0.572813f, -0.537255f },
    { 0.337619f, 0.116293f },
    { -0.606537f, 0.173373f },
    { -0.166593f, -0.335112f },
    { -0.583993f, 0.182916f },
    { -0.573519f, -0.623348f },
    { -0.392707f, 0.449474f },
    { 0.151474f, 0.840401f },
    { -0.563551f, -0.00443f },
    { -0.282062f, -0.757933f },
    { 0.413047f, 0.244246f },
};
/* Source: uo_cgame_mp_x86.dll 0x30071f30..0x30071f57 (.rdata); refs=1;
 * first=0x3003c0f3. Ten consecutive 1.0f values restore every alias-channel
 * volume through trap 220 / MSS_FadeSelectSounds. The following address
 * 0x30071f58 begins vec3_origin and is not part of this table. */
const float cg_soundChannelFullVolumes[SND_ALIAS_CHANNEL_COUNT] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f
};
/* Source: uo_cgame_mp_x86.dll 0x30071f58 (.rdata); refs=32; first=0x300057b2.
 * A shared read-only zero vec3 {0,0,0}. The .rdata bytes are three consecutive
 * 0x00000000 dwords (0x30071f58/5c/60), NOT 1.0f: objdump -s -j .rdata around
 * this address shows 0x30071f50/54 = 00 00 80 3f (the two genuine 1.0f dwords,
 * the tail of the run at 0x30071f30..) and 0x30071f58.. = 00 00 00 00 x3.
 *
 * All 32 references only TAKE ITS ADDRESS (PUSH/MOV imm 0x30071f58) and pass it
 * where a const vec3_t* / const float* is expected; no site ever does
 * `flds 0x30071f58` (there are zero scalar loads of the value in the binary), so
 * it is never read as a 1.0f scalar. Two proofs it is a 3-float vector, not a
 * scalar:
 *   - The callee at 0x3001fbb0 (reached from the wheel-effects/DObj sites, e.g.
 *     0x30020b7e) copies THREE consecutive dwords out of the pointer:
 *       mov 0x0(%ebp),%ecx -> 0x14(%esi)   ; x
 *       mov 0x4(%ebp),%edx -> 0x18(%esi)   ; y
 *       mov 0x8(%ebp),%eax -> 0x1c(%esi)   ; z
 *     i.e. it treats 0x30071f58 as a source vec3 = {0,0,0}.
 *   - CG_Vehicle_DoControllers (FUN_30020540) passes &0x30071f58 as a vec3
 *     origin {0,0,0}; the config-string-3 handler at 0x3002c9db and the
 *     shellshock path at 0x3003c14f pass it as the const-pointer arg to cgame
 *     traps 0xc4/0xc6 (a "no offset / at origin" vector).
 *
 * This is the canonical Quake vec3_origin, now defined by src/math. The
 * mechanical export had truncated the run to a single 0x00000000 u32 and
 * mislabeled it; the three-dword read pattern above proves the shared type. */
#include "client/math/client_rounding.c"
#include "client/cgame/functions/cg_cubicinterpolate.c"
#pragma optimize("p", on)
#include "client/cgame/effects/cg_poissondisksample.c"
#pragma optimize("", on)
#include "client/cgame/effects/cg_printpoissondisksamples.c"
#include "client/cgame/effects/cg_updateshellshockcamera.c"
#include "client/cgame/effects/cg_updatefadeoverlay.c"
#include "client/cgame/effects/cg_shellshocksave.c"
#include "client/cgame/effects/cg_shellshockload.c"
#include "client/cgame/effects/cg_setshellshockparams.c"
#include "client/cgame/effects/cg_endshellshocksound.c"
#include "client/cgame/effects/cg_endshellshockmouse.c"
#include "client/cgame/functions/clearshellshockblur.c"
#include "client/cgame/effects/cg_endshellshock.c"
#include "client/cgame/effects/cg_updateshellshocksound.c"
#include "client/cgame/effects/cg_updateshellshockmouse.c"
#include "client/cgame/effects/cg_shellshockcalcvibrate.c"
#include "client/cgame/effects/cg_updateshellshock.c"
#include "client/cgame/functions/setshellshockstate.c"
