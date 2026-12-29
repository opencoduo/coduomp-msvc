/* Retail cgame cg_main translation unit: the module units in retail address order. */
#include "client/cgame/globals.h"
/* Source: uo_cgame_mp_x86.dll 0x30134d00 (.data).
 * CG_TranslateMessage XOR-toggles this index before selecting a result buffer. */
int32_t cg_translateMessageBufferIndex = 0;
#include "client/cgame/client_recovered.h"
/* Source: uo_cgame_mp_x86.dll 0x30413580 (.data); refs=32 width=4; first=0x30005a76.
 * cg_weapons[128]: the cgame per-weapon record table (cgWeaponInfo_t, stride
 * 0x1c4, name cached at +0x64). Element count 128 is proven by the byte extent to
 * the next table base 0x30421788 ((0x30421788-0x30413580)/0x1c4 = 128), matching
 * the 128-weapon MAX_WEAPONS bitset noted in client_recovered.h. The mechanical
 * export split this single array into many interior symbols (0x30413630, ...) and
 * mislabeled the base owner=g_freevehicle (a first-touch label), rejected.
 * Example: 30005a76   81 c7 80 35 41 30   ADD EDI,0x30413580
 */
cgWeaponInfo_t cg_weapons[MAX_WEAPONS];
/* 0x30421f60 .data: the static displayContextDef_t instance that DC points at,
 * filled in and published by CG_LoadHudMenu (0x3002da90). */
displayContextDef_t cgDC;
/* Source: uo_cgame_mp_x86.dll 0x30440a00..0x30447a04 (.data).
 * The DLL passes this base to trap 79. The symbolized Mac engine CL_GetGameState
 * copies 0xe00 eight-byte pairs plus one final dword: exactly 0x7004 bytes.
 * Windows consumers place stringData at +0x2000, proving the complete layout in
 * gameState_t and the exact +0x7000 dataCount field. */
/* 0x30440a00..0x3044f180: the client static state object (globals.h cgs_t). */
cgs_t cgs;
/* Source: uo_cgame_mp_x86.dll 0x304531a0 (.data); refs=8 width=4; first=0x3001e6cc.
 * cg_items[] — cgame per-item registered-visuals cache (itemInfo_t, stride 0x24).
 *
 * Example: 3001e6cc   8b 04 b5 a0 31 45 30         MOV EAX,dword ptr [ESI*0x4 + 0x304531a0] | 3001e6d6   8d 34 b5 a0 31 45 30         LEA ESI,[ESI*0x4 + 0x304531a0] | 30022d56   8d 04 85 a0 31 45 30         LEA EAX,[EAX*0x4 + 0x304531a0]
 */
/* 0x304531a0: storage sized 256 (0x100): CG_RegisterGraphics clears 0x2400 bytes
 * == 256 * sizeof(itemInfo_t). Only indices 1..133 (bg_numItems 0x86) are populated. */
itemInfo_t cg_items[256];
/* 0x30459140: cg.clientFrame. Incremented once by CG_DrawActiveFrame; flame
 * emitter records use it as a last-touched frame stamp. */
/* 0x30459140..0x3048c007: the client game state object (globals.h cg_t). */
cg_t cg;
/* Source: uo_cgame_mp_x86.dll 0x3048c6e0 (.data).
 * cg_entities — MAX_GENTITIES records, stride 0x288. The typed element layout and
 * stride are proven in client_recovered.h; machine-code users index this base with
 * IMUL index,0x288 before accessing centity fields. */
centity_t cg_entities[MAX_GENTITIES];
/* The cgame registration table at 0x300851f0 proves each address below is the
 * base of a complete zero-initialized vmCvar_t, even where no direct Windows
 * instruction references the object. */
/* Source: uo_cgame_mp_x86.dll 0x304572e0 (.data); cg_cvarTable[0]. */
vmCvar_t cg_ignore;
/* cg_cvarTable-proven vmCvar_t objects consolidated from field-only globals. */
/* Source: uo_cgame_mp_x86.dll 0x30452780 (.data); cg_cvarTable[1] "cg_drawGun". */
vmCvar_t cg_drawGun;
/* Source: uo_cgame_mp_x86.dll 0x305301e0 (.data); cg_cvarTable[2] "cg_cursorHints". */
vmCvar_t cg_cursorHints;
/* Source: uo_cgame_mp_x86.dll 0x3052fc40 (.data); cg_cvarTable[3] "cg_hintFadeTime". */
vmCvar_t cg_hintFadeTime;
/* Source: uo_cgame_mp_x86.dll 0x3052f7c0 (.data); cg_cvarTable[4] "cg_fov". */
vmCvar_t cg_fov;
/* Source: uo_cgame_mp_x86.dll 0x3052edac (.data); refs=2 width=4; first=0x3003a2da; owner=playercmd_cloneplayer.
 * Example: 3003a2da   a1 ac ed 52 30               MOV EAX,[0x3052edac] | 3003adc1   a1 ac ed 52 30               MOV EAX,[0x3052edac]
 */
/* 0x3052edac; repaired mechanical name */
/* Source: uo_cgame_mp_x86.dll 0x3052eec0..0x3052efd0 (.data); the "cg_viewsize"
 * vmCvar_t mirror. base 0x3052eec0 pushed as the vmCvar handle by CG_CalcVrect
 * (3003f538/3003f55b PUSH 0x3052eec0); its .integer field at +0xc == 0x3052eecc
 * is read there (3003f528 MOV ESI,[0x3052eecc]) as the clamp input. The two former
 * mechanical symbols _3052eec0 and _3052eecc were the same struct split across two
 * addresses; merged into one vmCvar_t. Zero-initialized in the image (the engine
 * fills it at trap_Cvar_Register). See globals.h for the resolved name/rationale.
 */
vmCvar_t cg_viewsize;
/* Source: uo_cgame_mp_x86.dll 0x304567a0 (.data); cg_cvarTable[6] "cg_letterbox". */
vmCvar_t cg_letterbox;
/* Source: uo_cgame_mp_x86.dll 0x304570a0 (.data); cg_cvarTable[7] "cg_stereoSeparation_vmCvar.value". */
vmCvar_t cg_stereoSeparation;
/* Source: uo_cgame_mp_x86.dll 0x3044fde0 (.data); cg_cvarTable[8] "cg_shadows". */
vmCvar_t cg_shadows;
/* Source: uo_cgame_mp_x86.dll 0x304520c0 (.data); cg_cvarTable[9] "cg_draw2D". */
vmCvar_t cg_draw2D;
/* Source: uo_cgame_mp_x86.dll 0x30450a40 (.data); cg_cvarTable[10] "cg_drawStatus". */
vmCvar_t cg_drawStatus;
/* Source: uo_cgame_mp_x86.dll 0x3044f180 (.data); cg_cvarTable[11] "cg_drawFPS". */
vmCvar_t cg_drawFPS;
/* Source: uo_cgame_mp_x86.dll 0x30456b00 (.data); cg_cvarTable[12] "cg_drawSoundOverlay". */
vmCvar_t cg_drawSoundOverlay;
/* Source: uo_cgame_mp_x86.dll 0x304571c0 (.data); cg_cvarTable[13] "cg_drawScriptUsage". */
vmCvar_t cg_drawScriptUsage;
/* Source: uo_cgame_mp_x86.dll 0x30459020 (.data); cg_cvarTable[14] "cg_drawShader". */
vmCvar_t cg_drawShader;
/* Source: uo_cgame_mp_x86.dll 0x30450b60 (.data); cg_cvarTable[15] "cg_drawSnapshot_vmCvar.integer". */
vmCvar_t cg_drawSnapshot;
/* Source: uo_cgame_mp_x86.dll 0x3044fa80 (.data); cg_cvarTable[16] "cg_drawCrosshair". */
vmCvar_t cg_drawCrosshair;
/* Source: uo_cgame_mp_x86.dll 0x30457880 (.data); cg_cvarTable[17] "cg_drawCrosshairNames_vmCvar.integer". */
vmCvar_t cg_drawCrosshairNames;
/* Source: uo_cgame_mp_x86.dll 0x304584e0 (.data); cg_cvarTable[18]. */
vmCvar_t cg_drawCrosshairPickups;
/* Source: uo_cgame_mp_x86.dll 0x30421e40 (.data); cg_cvarTable[19] "sv_night". */
vmCvar_t cg_night;
/* Source: uo_cgame_mp_x86.dll 0x304406a0 (.data); cg_cvarTable[20]. */
vmCvar_t cg_drawRewards;
/* Source: uo_cgame_mp_x86.dll 0x304583c0 (.data); cg_cvarTable[21] "cg_hudAlpha". */
vmCvar_t cg_hudAlpha;
/* Source: uo_cgame_mp_x86.dll 0x3048c4a0 (.data); cg_cvarTable[22] "cg_hudCompassSize". */
vmCvar_t cg_hudCompassSize;
/* Source: uo_cgame_mp_x86.dll 0x304219c0 (.data); cg_cvarTable[23] "cg_hudCompassMaxRange". */
vmCvar_t cg_hudCompassMaxRange;
/* Source: uo_cgame_mp_x86.dll 0x30452540 (.data); cg_cvarTable[24] "cg_hudCompassMinRange". */
vmCvar_t cg_hudCompassMinRange;
/* Source: uo_cgame_mp_x86.dll 0x30456560 (.data); cg_cvarTable[25] "cg_hudCompassMinRadius". */
vmCvar_t cg_hudCompassMinRadius;
/* Source: uo_cgame_mp_x86.dll 0x30450fe0 (.data); cg_cvarTable[26] "cg_hudCompassSpringyPointers". */
vmCvar_t cg_hudCompassSpringyPointers;
/* Source: uo_cgame_mp_x86.dll 0x3044fba0 (.data); cg_cvarTable[27] "cg_hudObjectiveMinHeight". */
vmCvar_t cg_hudObjectiveMinHeight;
/* Source: uo_cgame_mp_x86.dll 0x30456440 (.data); cg_cvarTable[28] "cg_hudObjectiveMaxHeight". */
vmCvar_t cg_hudObjectiveMaxHeight;
/* Source: uo_cgame_mp_x86.dll 0x304517c0 (.data); cg_cvarTable[29] "cg_hudObjectiveMaxRange". */
vmCvar_t cg_hudObjectiveMaxRange;
/* Source: uo_cgame_mp_x86.dll 0x3044fcc0 (.data); cg_cvarTable[30] "cg_hudObjectiveMinAlpha". */
vmCvar_t cg_hudObjectiveMinAlpha;
/* Source: uo_cgame_mp_x86.dll 0x304529c0 (.data); cg_cvarTable[31]. */
vmCvar_t cg_hudStanceFlash_r;
/* Source: uo_cgame_mp_x86.dll 0x3052eb60 (.data); cg_cvarTable[32]. */
vmCvar_t cg_hudStanceFlash_g;
/* Source: uo_cgame_mp_x86.dll 0x30455ea0 (.data); cg_cvarTable[33]. */
vmCvar_t cg_hudStanceFlash_b;
/* Source: uo_cgame_mp_x86.dll 0x304518e0 (.data); cg_cvarTable[34] "cg_hudStanceHintPrints". */
vmCvar_t cg_hudStanceHintPrints;
/* Source: uo_cgame_mp_x86.dll 0x30451c40 (.data); cg_cvarTable[35] "cg_hudDamageIconWidth". */
vmCvar_t cg_hudDamageIconWidth;
/* Source: uo_cgame_mp_x86.dll 0x30450920 (.data); cg_cvarTable[36] "cg_hudDamageIconHeight". */
vmCvar_t cg_hudDamageIconHeight;
/* Source: uo_cgame_mp_x86.dll 0x30450380 (.data); cg_cvarTable[37] "cg_hudDamageIconOffset". */
vmCvar_t cg_hudDamageIconOffset;
/* Source: uo_cgame_mp_x86.dll 0x3052ea40 (.data); cg_cvarTable[38] "cg_hudDamageIconTime". */
vmCvar_t cg_hudDamageIconTime;
/* Source: uo_cgame_mp_x86.dll 0x30457760 (.data); cg_cvarTable[39] "cg_hudDamageIconInScope". */
vmCvar_t cg_hudDamageIconInScope;
/* Source: uo_cgame_mp_x86.dll 0x30456680 (.data); cg_cvarTable[40]. */
vmCvar_t cg_weaponCycleDelay;
/* Source: uo_cgame_mp_x86.dll 0x30440340 (.data); cg_cvarTable[41] "cg_weaponSelect". */
vmCvar_t cg_weaponSelect;
/* Source: uo_cgame_mp_x86.dll 0x30452420 (.data); cg_cvarTable[42] "cg_crosshairAlpha". */
vmCvar_t cg_crosshairAlpha;
/* Source: uo_cgame_mp_x86.dll 0x30455fc0 (.data); cg_cvarTable[43] "cg_crosshairAlphaMin". */
vmCvar_t cg_crosshairAlphaMin;
/* Source: uo_cgame_mp_x86.dll 0x30457640 (.data); cg_cvarTable[44] "cg_crosshairDynamic". */
vmCvar_t cg_crosshairDynamic;
/* Remaining cg_cvarTable objects with consolidated field fragments. */
/* Source: uo_cgame_mp_x86.dll 0x3048c020 (.data); cg_cvarTable[45] "cg_crosshairNoGun". */
vmCvar_t cg_crosshairNoGun;
/* Source: uo_cgame_mp_x86.dll 0x3044f3c0 (.data); cg_cvarTable[46] "cg_brass". */
vmCvar_t cg_brass;
/* Source: uo_cgame_mp_x86.dll 0x30412ec0 (.data); cg_cvarTable[47] "cg_marks". */
vmCvar_t cg_marks;
/* Source: uo_cgame_mp_x86.dll 0x30458de0 (.data); cg_cvarTable[48] "cg_lagometer". */
vmCvar_t cg_lagometer;
/* Source: uo_cgame_mp_x86.dll 0x30451460 (.data); cg_cvarTable[49] "cg_railTrailTime_vmCvar.integer". */
vmCvar_t cg_railTrailTime;
/* Source: uo_cgame_mp_x86.dll 0x304521e0 (.data); cg_cvarTable[50] "cg_gunX_vmCvar.value". */
vmCvar_t cg_gun_x;
/* Source: uo_cgame_mp_x86.dll 0x30421ae0 (.data); cg_cvarTable[51] "cg_gunY_vmCvar.value". */
vmCvar_t cg_gun_y;
/* Source: uo_cgame_mp_x86.dll 0x30450260 (.data); cg_cvarTable[52] "cg_gunZ_vmCvar.value". */
vmCvar_t cg_gun_z;
/* Source: uo_cgame_mp_x86.dll 0x30457f40 (.data); cg_cvarTable[53] "cg_gun_move_f". */
vmCvar_t cg_gun_move_f;
/* Source: uo_cgame_mp_x86.dll 0x30457be0 (.data); cg_cvarTable[54] "cg_gun_move_r". */
vmCvar_t cg_gun_move_r;
/* Source: uo_cgame_mp_x86.dll 0x3052fb20 (.data); cg_cvarTable[55] "cg_gun_move_u". */
vmCvar_t cg_gun_move_u;
/* Source: uo_cgame_mp_x86.dll 0x30530420 (.data); cg_cvarTable[56] "cg_gun_ofs_f". */
vmCvar_t cg_gun_ofs_f;
/* Source: uo_cgame_mp_x86.dll 0x30456d40 (.data); cg_cvarTable[57] "cg_gun_ofs_r". */
vmCvar_t cg_gun_ofs_r;
/* Source: uo_cgame_mp_x86.dll 0x30451340 (.data); cg_cvarTable[58] "cg_gun_ofs_u". */
vmCvar_t cg_gun_ofs_u;
/* Source: uo_cgame_mp_x86.dll 0x304555a0 (.data); cg_cvarTable[59] "cg_gun_move_rate". */
vmCvar_t cg_gun_move_rate;
/* Source: uo_cgame_mp_x86.dll 0x30451100 (.data); cg_cvarTable[60] "cg_gun_move_minspeed". */
vmCvar_t cg_gun_move_minspeed;
/* Source: uo_cgame_mp_x86.dll 0x30452c00 (.data); cg_cvarTable[61] "cg_centertime". */
vmCvar_t cg_centertime;
/* Source: uo_cgame_mp_x86.dll 0x30451e80 (.data); cg_cvarTable[62] "cg_skybox". */
vmCvar_t cg_skybox;
/* Source: uo_cgame_mp_x86.dll 0x304579a0 (.data). The cg_cvarTable entry at
 * 0x300855e0 binds this vmCvar_t to "cg_debugProneCheck"; the direct target
 * reads are of .integer at 0x304579ac. */
vmCvar_t cg_debugProneCheck;
/* Source: uo_cgame_mp_x86.dll 0x30452e40 (.data). The cg_cvarTable entry at
 * 0x300855f0 binds this vmCvar_t to "cg_debugProneCheckDepthCheck"; the direct
 * target reads are of .integer at 0x30452e4c. */
vmCvar_t cg_debugProneCheckDepthCheck;
/* Source: uo_cgame_mp_x86.dll 0x30452660 (.data); cg_cvarTable[65] "cg_debugposition". */
vmCvar_t cg_debugPosition;
/* Source: uo_cgame_mp_x86.dll 0x30456f80 (.data); cg_cvarTable[66] "cg_debugevents". */
vmCvar_t cg_debugEvents;
/* Source: uo_cgame_mp_x86.dll 0x30458f00 (.data); cg_cvarTable[67] "cg_errordecay". */
vmCvar_t cg_errorDecay;
/* Source: uo_cgame_mp_x86.dll 0x30458600 (.data); cg_cvarTable[68] "cg_nopredict". */
vmCvar_t cg_nopredict;
/* Source: uo_cgame_mp_x86.dll 0x3052f220 (.data); cg_cvarTable[69]. */
vmCvar_t cg_noPlayerAnims;
/* Source: uo_cgame_mp_x86.dll 0x3052f100 (.data); cg_cvarTable[70] "cg_showmiss". */
vmCvar_t cg_showmiss;
/* Source: uo_cgame_mp_x86.dll 0x30457d00 (.data); cg_cvarTable[71] "cg_footsteps". */
vmCvar_t cg_footsteps;
/* Source: uo_cgame_mp_x86.dll 0x30456200 (.data); cg_cvarTable[72] "cg_tracerchance". */
vmCvar_t cg_tracerChance;
/* Source: uo_cgame_mp_x86.dll 0x30455900 (.data); cg_cvarTable[73] "cg_tracerchancelmg". */
vmCvar_t cg_tracerChanceLMG;
/* Source: uo_cgame_mp_x86.dll 0x304556c0 (.data); cg_cvarTable[74] "cg_tracerSpeed". */
vmCvar_t cg_tracerSpeed;
/* Source: uo_cgame_mp_x86.dll 0x30530660 (.data); cg_cvarTable[75] "cg_tracerlength". */
vmCvar_t cg_tracerLength;
/* Source: uo_cgame_mp_x86.dll 0x3048c260 (.data); cg_cvarTable[76] "cg_tracerwidth". */
vmCvar_t cg_tracerWidth;
/* Source: uo_cgame_mp_x86.dll 0x304506e0 (.data); cg_cvarTable[77] "cg_tracerlengthlmg". */
vmCvar_t cg_tracerLengthLMG;
/* Source: uo_cgame_mp_x86.dll 0x304407c0 (.data); cg_cvarTable[78] "cg_tracerwidthlmg". */
vmCvar_t cg_tracerwidthLmg;
/* Source: uo_cgame_mp_x86.dll 0x3048c380 (.data); cg_cvarTable[79] "cg_tracernightscale". */
vmCvar_t cg_tracerNightScale;
/* Source: uo_cgame_mp_x86.dll 0x304569e0 (.data); cg_cvarTable[80] "cg_thirdPersonRange_vmCvar.value". */
vmCvar_t cg_thirdPersonRange;
/* Source: uo_cgame_mp_x86.dll 0x30530300 (.data); cg_cvarTable[81] "cg_thirdPersonAngle_vmCvar.value". */
vmCvar_t cg_thirdPersonAngle;
/* Source: uo_cgame_mp_x86.dll 0x3044f2a0 (.data); cg_cvarTable[82] "cg_thirdPerson". */
vmCvar_t cg_thirdPerson;
/* Source: uo_cgame_mp_x86.dll 0x3052e800 (.data); cg_cvarTable[83] "cg_chatTime". */
vmCvar_t cg_chatTime;
/* Source: uo_cgame_mp_x86.dll 0x30452d20 (.data); cg_cvarTable[84] "cg_chatHeight". */
vmCvar_t cg_chatHeight;
/* Source: uo_cgame_mp_x86.dll 0x3052f340 (.data); cg_cvarTable[85] "cg_predictItems_vmCvar.integer". */
vmCvar_t cg_predictItems;
/* Source: uo_cgame_mp_x86.dll 0x304218a0 (.data); cg_cvarTable[86]. */
vmCvar_t cg_drawTeamOverlay;
/* Source: uo_cgame_mp_x86.dll 0x30440460 (.data); cg_cvarTable[87] "cg_stats". */
vmCvar_t cg_stats;
/* Source: uo_cgame_mp_x86.dll 0x30450140 (.data); cg_cvarTable[88] "timescale". */
vmCvar_t cg_timescale;
/* Source: uo_cgame_mp_x86.dll 0x3052e6e0 (.data); cg_cvarTable[89] "pmove_fixed_vmCvar.integer". */
vmCvar_t pmove_fixed;
/* Source: uo_cgame_mp_x86.dll 0x30450388 (.data); refs=2 width=4; first=0x3001aa35; owner=cg_ejectweaponbrass.
 * Example: 3001aa35   d9 05 88 03 45 30            FLD float ptr [0x30450388] | 3001aa49   d8 05 88 03 45 30            FADD float ptr [0x30450388]
 */
/* 0x30450388; damage-direction arrow icon top Y. See globals.h. */
/* Source: uo_cgame_mp_x86.dll 0x304504a0 (.data); refs=1 width=imm; first=0x30035a6e; owner=pmovesingle.
 * Example: 30035a6e   68 a0 04 45 30               PUSH 0x304504a0
 */
vmCvar_t pmove_msec;
/* Source: uo_cgame_mp_x86.dll 0x30455c60 (.data); cg_cvarTable[91]. */
vmCvar_t cg_hudFiles;
/* Source: uo_cgame_mp_x86.dll 0x30413100 (.data); cg_cvarTable[92] "cl_stance". */
vmCvar_t cl_stance;
/* Source: uo_cgame_mp_x86.dll 0x3044f960 (.data); cg_cvarTable[93] "cl_stanceTemp". */
vmCvar_t cl_stanceTemp;
/* Source: uo_cgame_mp_x86.dll 0x30421c00 (.data); cg_cvarTable[94] "cg_noTaunt". */
vmCvar_t cg_noTaunt;
/* Source: uo_cgame_mp_x86.dll 0x30450da0 (.data); cg_cvarTable[95] "cg_voiceSpriteTime". */
vmCvar_t cg_voiceSpriteTime;
/* Source: uo_cgame_mp_x86.dll 0x3052eda0 (.data); cg_cvarTable[96] "cg_teamChatsOnly_vmCvar.integer". */
vmCvar_t cg_teamChatsOnly;
/* Source: uo_cgame_mp_x86.dll 0x30458180 (.data); cg_cvarTable[97] "cg_noVoiceChats". */
vmCvar_t cg_noVoiceChats;
/* Source: uo_cgame_mp_x86.dll 0x304505c0 (.data); cg_cvarTable[98] "cg_noVoiceText". */
vmCvar_t cg_noVoiceText;
/* Source: uo_cgame_mp_x86.dll 0x305300c0 (.data); cg_cvarTable[99] "cl_paused". */
vmCvar_t cg_paused;
/* Source: uo_cgame_mp_x86.dll 0x30458ba0 (.data); cg_cvarTable[100] "g_synchronousClients". */
vmCvar_t cg_synchronousClients;
/* Source: uo_cgame_mp_x86.dll 0x3044f600 (.data); cg_cvarTable[101] "cg_currentSelectedPlayer". */
vmCvar_t cg_currentSelectedPlayer;
/* Source: uo_cgame_mp_x86.dll 0x30530540 (.data); cg_cvarTable[102]. */
vmCvar_t cg_currentSelectedPlayerName;
/* Source: uo_cgame_mp_x86.dll 0x30413340 (.data); cg_cvarTable[103]. */
vmCvar_t cg_deadbodyque;
/* Source: uo_cgame_mp_x86.dll 0x30451580 (.data); cg_cvarTable[104]. */
vmCvar_t cg_gameType;
/* Source: uo_cgame_mp_x86.dll 0x30456320 (.data); cg_cvarTable[105] "cg_norender_vmCvar.integer". */
vmCvar_t cg_norender;
/* Source: uo_cgame_mp_x86.dll 0x30451fa0 (.data); cg_cvarTable[106]. */
vmCvar_t cg_animState;
/* Source: uo_cgame_mp_x86.dll 0x30450ec0 (.data); cg_cvarTable[107]. */
vmCvar_t cg_waitForFire;
/* Source: uo_cgame_mp_x86.dll 0x30458cc0 (.data); cg_cvarTable[108] "cg_dumpAnims". */
vmCvar_t cg_dumpAnims;
/* Source: uo_cgame_mp_x86.dll 0x30457ac0 (.data); cg_cvarTable[109]. */
vmCvar_t cg_autoscreenshot;
/* Source: uo_cgame_mp_x86.dll 0x3052fa00 (.data); cg_cvarTable[110]. */
vmCvar_t cg_autodemo;
/* Source: uo_cgame_mp_x86.dll 0x30451220 (.data); cg_cvarTable[111]. */
vmCvar_t cg_showdemoname;
/* Source: uo_cgame_mp_x86.dll 0x3052f8e0 (.data); cg_cvarTable[112] "developer". */
vmCvar_t cg_developer;
/* Source: uo_cgame_mp_x86.dll 0x30452f60 (.data); cg_cvarTable[113] "con_minicon". */
vmCvar_t cg_minicon;
/* Source: uo_cgame_mp_x86.dll 0x30458720 (.data); cg_cvarTable[114]. */
vmCvar_t cg_version;
/* Source: uo_cgame_mp_x86.dll 0x304516a0 (.data); cg_cvarTable[115] "cg_subtitles". */
vmCvar_t cg_subtitles;
/* Source: uo_cgame_mp_x86.dll 0x3052ffa0 (.data); cg_cvarTable[116] "cg_subtitleMinTime". */
vmCvar_t cg_subtitleMinTime;
/* Source: uo_cgame_mp_x86.dll 0x3048c5c0 (.data); cg_cvarTable[117] "cg_subtitleWidth". */
vmCvar_t cg_subtitleWidth;
/* Source: uo_cgame_mp_x86.dll 0x304568c0 (.data); cg_cvarTable[118] "cg_gameMessageWidth". */
vmCvar_t cg_gameMessageWidth;
/* Source: uo_cgame_mp_x86.dll 0x3048c140 (.data); cg_cvarTable[119] "cg_gameBoldMessageWidth". */
vmCvar_t cg_gameBoldMessageWidth;
/* Source: uo_cgame_mp_x86.dll 0x30452ae0 (.data); cg_cvarTable[120] "cl_languagewarnings". */
vmCvar_t cg_languagewarnings;
/* Source: uo_cgame_mp_x86.dll 0x30451b20 (.data); cg_cvarTable[121] "cl_languagewarningsaserrors". */
vmCvar_t cg_languagewarningsaserrors;
/* Source: uo_cgame_mp_x86.dll 0x30452300 (.data), string field +0x10 at
 * 0x30452310. cg_cvarTable[122] identifies the object as cg_objectiveText. */
vmCvar_t cg_objectiveText;
/* Source: uo_cgame_mp_x86.dll 0x30421d20 (.data); cg_cvarTable[123] "cg_scoreboardScrollStep_vmCvar.integer". */
vmCvar_t cg_scoreboardScrollStep;
/* Source: uo_cgame_mp_x86.dll 0x3052f6a0 (.data); cg_cvarTable[124] "cg_descriptiveText". */
vmCvar_t cg_descriptiveText;
/* Source: uo_cgame_mp_x86.dll 0x30455d80 (.data); cg_cvarTable[125]. */
vmCvar_t r_optimize;
/* Source: uo_cgame_mp_x86.dll 0x3044f840 (.data); cg_cvarTable[126]. */
vmCvar_t r_optimizeXModels;
/* The 27 target-table entries at 0x30085e30 are scattered vmCvar_t objects,
 * not one contiguous array. Each address below is the corresponding original
 * pointer-table value; the initializer audit proves each complete 0x110-byte
 * object is zero-filled in the PE image. */
/* Source: uo_cgame_mp_x86.dll 0x30456e60 (.data). */
vmCvar_t cg_shock_screenBlendTime;
/* Source: uo_cgame_mp_x86.dll 0x304557e0 (.data). */
vmCvar_t cg_shock_screenBlendFadeTime;
/* Source: uo_cgame_mp_x86.dll 0x30455a20 (.data). */
vmCvar_t cg_shock_viewKickPeriod;
/* Source: uo_cgame_mp_x86.dll 0x30458a80 (.data). */
vmCvar_t cg_shock_viewKickRadius;
/* Source: uo_cgame_mp_x86.dll 0x30451a00 (.data). */
vmCvar_t cg_shock_sound;
/* Source: uo_cgame_mp_x86.dll 0x3044f720 (.data). */
vmCvar_t cg_shock_soundFadeInTime;
/* Source: uo_cgame_mp_x86.dll 0x3052fd60 (.data). */
vmCvar_t cg_shock_soundFadeOutTime;
/* Source: uo_cgame_mp_x86.dll 0x30457400 (.data). */
vmCvar_t cg_shock_soundLoopFadeTime;
/* Source: uo_cgame_mp_x86.dll 0x30456c20 (.data). */
vmCvar_t cg_shock_soundLoopEndDelay;
/* Source: uo_cgame_mp_x86.dll 0x3052f460 (.data). */
vmCvar_t cg_shock_soundRoomType;
/* Source: uo_cgame_mp_x86.dll 0x30450c80 (.data). */
vmCvar_t cg_shock_soundWetLevel;
/* Source: uo_cgame_mp_x86.dll 0x304528a0 (.data). */
vmCvar_t cg_shock_soundModEndDelay;
/* Source: uo_cgame_mp_x86.dll 0x3044f4e0 (.data). */
vmCvar_t cg_shock_volume_auto;
/* Source: uo_cgame_mp_x86.dll 0x30457e20 (.data). */
vmCvar_t cg_shock_volume_menu;
/* Source: uo_cgame_mp_x86.dll 0x30413220 (.data). */
vmCvar_t cg_shock_volume_weapon;
/* Source: uo_cgame_mp_x86.dll 0x30421780 (.data). */
vmCvar_t cg_shock_volume_voice;
/* Source: uo_cgame_mp_x86.dll 0x3052e920 (.data). */
vmCvar_t cg_shock_volume_item;
/* Source: uo_cgame_mp_x86.dll 0x304560e0 (.data). */
vmCvar_t cg_shock_volume_body;
/* Source: uo_cgame_mp_x86.dll 0x30455b40 (.data). */
vmCvar_t cg_shock_volume_local;
/* Source: uo_cgame_mp_x86.dll 0x30457520 (.data). */
vmCvar_t cg_shock_volume_music;
/* Source: uo_cgame_mp_x86.dll 0x304408e0 (.data). */
vmCvar_t cg_shock_volume_announcer;
/* Source: uo_cgame_mp_x86.dll 0x30440580 (.data). */
vmCvar_t cg_shock_volume_shellshock;
/* Source: uo_cgame_mp_x86.dll 0x3052f580 (.data). */
vmCvar_t cg_shock_mouse;
/* Source: uo_cgame_mp_x86.dll 0x30458060 (.data). */
vmCvar_t cg_shock_mouse_maxpitchspeed;
/* Source: uo_cgame_mp_x86.dll 0x30412fe0 (.data). */
vmCvar_t cg_shock_mouse_maxyawspeed;
/* Source: uo_cgame_mp_x86.dll 0x3052fe80 (.data). */
vmCvar_t cg_shock_mouse_sensitivityscale;
/* Source: uo_cgame_mp_x86.dll 0x30450800 (.data). */
vmCvar_t cg_shock_mouse_fadeTime;
/* Source: uo_cgame_mp_x86.dll 0x3052efe0 (.data); cg_cvarTable[174] "cg_debuganim". */
vmCvar_t cg_debuganims;
/* Source: uo_cgame_mp_x86.dll 0x3044ff00 (.data); cg_cvarTable[175] "bg_swingSpeed". */
vmCvar_t bg_swingSpeed;
/* Source: uo_cgame_mp_x86.dll 0x3052ec80 (.data); cg_cvarTable[176] "cg_blood_vmCvar.integer". */
vmCvar_t cg_blood;
/* Source: uo_cgame_mp_x86.dll 0x30450020 (.data). cg_cvarTable[177] identifies
 * this vmCvar_t as cl_serverloadmap; consumers read .string at +0x10. */
vmCvar_t cl_serverloadmap;
/* Source: uo_cgame_mp_x86.dll 0x30458960 (.data). cg_cvarTable[178] identifies
 * this vmCvar_t as cg_serverloadgametype; consumers read .string at +0x10. */
vmCvar_t cg_serverloadgametype;
/* Source: uo_cgame_mp_x86.dll 0x30413460 (.data). cg_cvarTable[179] identifies
 * this vmCvar_t as cg_serverloadwaiting; consumers test .integer at +0x0c. */
vmCvar_t cg_serverloadwaiting;
/* Source: uo_cgame_mp_x86.dll 0x30453080 (.data); cg_cvarTable[180]. */
vmCvar_t cg_atmos;
/* Source: uo_cgame_mp_x86.dll 0x30451d60 (.data); cg_cvarTable[181]. */
vmCvar_t cg_atmosDense;
/* Source: uo_cgame_mp_x86.dll 0x30458840 (.data); cg_cvarTable[182] "cg_announcerSounds". */
vmCvar_t cg_announcerSounds;
/* Source: uo_cgame_mp_x86.dll 0x304582a0 (.data); cg_cvarTable[183] "cg_vehicletrails". */
vmCvar_t cg_vehicletrails;
/* Source: uo_cgame_mp_x86.dll 0x300d9888 (.data); the 1024-byte static result
 * buffer of CG_SafeTranslateString_Internal (0x3002d6e0) — 0x300d9c88 is the next .data symbol.
 * The mechanical export split it into five owner=script_method_scriptbuiltin_sethin
 * dword/byte symbols (…888/…88c/…890/…894/…898) that were merely the offsets 0..0x10
 * written by the inlined 17-byte prefix strcpy; collapsed here to the real array.
 * Example: 3002d741   a3 88 98 0d 30               MOV [0x300d9888],EAX | 3002d777   bf 88 98 0d 30               MOV EDI,0x300d9888 | 3002d798   bf 88 98 0d 30               MOV EDI,0x300d9888
 */
static char cg_translatedString[MAX_STRING_CHARS];
/* Source: uo_cgame_mp_x86.dll 0x300d9c88..0x300da487 (.data).
 * CG_TranslateMessage selects one 1024-byte half with toggle<<10. */
static char cg_translateMessageBuffers[2][MAX_STRING_CHARS];
/* Source: uo_cgame_mp_x86.dll 0x300da488 (.data); refs=60. A shared 1024-byte text
 * scratch buffer, superseding the mechanical single-byte capture (width=1). Sized
 * from CG_ConsoleCommand's trap_Argv(0, buf, 0x400) at 0x300178c1/0x300178c6, then
 * read as a C string by Q_stricmpn; many other sites (e.g. 0x3002b4d5) reuse it as
 * a formatting/argv workspace. owner=script_func_vectordot is the wrong first-toucher label.
 */
#define g_textScratchBuffer s_g_textScratchBuffer
static char s_g_textScratchBuffer[MAX_STRING_CHARS];
/* Source: uo_cgame_mp_x86.dll 0x300da888..0x300db888 (.data); 4096-byte text buffer.
 * cg_menuListText — the buffer CG_LoadMenus (0x3002d2d0) reads a "loadmenu { ... }"
 * menu-list file into (CG_FS_READ), NUL-terminates, Com_Compress()es, and parses in
 * place with Com_Parse. Size 4096 = the file-length guard (0x1000) and the stride to
 * the next distinct global at 0x300db888. */
#define cg_menuListText cg_menuListText2
static char cg_menuListText2[MAX_MENULIST_FILE];
/* Source: uo_cgame_mp_x86.dll 0x300851f0..0x30085d70 (.data).
 * Complete 184-entry cgame cvar registration table, recovered from its four
 * initialized dwords per entry. Pointer targets, strings, defaults, flags, count,
 * and 0x10 stride are all checked against the PE image. */
#include "client/cgame/recovered_initializers/cg_cvar_object_decls.inc"
cvarTable_t cg_cvarTable[CG_CVAR_TABLE_COUNT] = {
#include "client/cgame/recovered_initializers/cg_cvar_table.inc"
};
#include "client/cgame/module/cg_getentityoriginaxis.c"
#include "client/cgame/module/cg_geteffectoriginaxis.c"
#include "client/cgame/module/cgame_vm_main.c"
#include "client/cgame/module/cg_registercvars.c"
#include "client/cgame/functions/recovered_small_dispatch_helpers.c"
#include "client/cgame/module/cg_crosshairplayer.c"
#include "client/cgame/module/com_printmessage.c"
#include "client/cgame/module/com_errormessage.c"
#include "client/cgame/module/cg_gamemessage.c"
#include "client/cgame/module/cg_boldgamemessage.c"
#include "client/cgame/module/com_error.c"
#include "client/cgame/module/com_printf.c"
#include "client/cgame/module/com_dprintf.c"
#include "client/cgame/module/cg_argv.c"
#include "client/cgame/render/cg_registersurfacetypesounds.c"
#include "client/cgame/sound/cg_registersounds.c"
/* Source: uo_cgame_mp_x86.dll 0x30085d70..0x30085d9b (.data); 11 initialized string pointers.
 * cg_numberShaderNames[11] — HUD bitmap-number shader names; see globals.h. The mechanical
 * export captured only element 0 (the "zero_32b" pointer at 0x300784b8); superseded here as
 * the full initialized table (pointer values verified via objdump of 0x30085d70). */
const char *cg_numberShaderNames[11] = {
    "gfx/2d/numbers/zero_32b",  "gfx/2d/numbers/one_32b",
    "gfx/2d/numbers/two_32b",   "gfx/2d/numbers/three_32b",
    "gfx/2d/numbers/four_32b",  "gfx/2d/numbers/five_32b",
    "gfx/2d/numbers/six_32b",   "gfx/2d/numbers/seven_32b",
    "gfx/2d/numbers/eight_32b", "gfx/2d/numbers/nine_32b",
    "gfx/2d/numbers/minus_32b"
};
#include "client/cgame/render/cg_registergraphics.c"
#include "client/cgame/state/cg_configstring.c"
#include "client/cgame/state/cg_configstring3modified.c"
#include "client/cgame/sound/cg_playclientsoundaliasbyname.c"
#include "client/cgame/sound/cg_playentitysoundaliasbyname.c"
#include "client/cgame/sound/cg_playsoundaliasbyname.c"
#include "client/cgame/ui/cg_asset_parse.c"
#include "client/cgame/ui/cg_parsemenu.c"
#include "client/cgame/ui/cg_load_menu.c"
#include "client/cgame/ui/cg_loadmenus.c"
#include "client/cgame/functions/cg_ownerdrawhandlekey.c"
#include "client/cgame/ui/cg_feedercount.c"
#include "client/cgame/functions/cg_feederitemtext.c"
#include "client/cgame/functions/cg_feederselection.c"
#include "client/cgame/ui/cgame_service_callbacks.c"
#include "client/cgame/ui/cg_safetranslatestring_internal.c"
#include "client/cgame/functions/cg_safetranslatestring.c"
#include "client/cgame/ui/cg_safetranslatehudelemstring.c"
#include "client/cgame/ui/cg_translatemessage.c"
#include "client/cgame/ui/cg_uidisplaycontextinit.c"
#include "client/cgame/ui/cg_registermenuassets.c"
#include "client/cgame/ui/cg_buildvotehudstrings.c"
#include "client/cgame/ui/cg_buildtimeouthudstrings.c"
#include "client/cgame/module/cg_init.c"
#include "client/cgame/module/cg_shutdowneffectsandhud.c"
