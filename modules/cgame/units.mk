# Per-unit compiler settings for uo_cgame_mp_x86.dll.
# Each assignment is a setting that produces matching output, with the reason;
# it is not a claim about the original build configuration.
# After changing an assignment, invalidate the unit with `make MODULE=cgame -W src/path.c`.

# /GS is module-wide (config/cl.rsp): retail compiled every unit
# with /GS. Comments below that mention a cookie record the retail fact.
# Units included by src/client/cgame/units/*.c (the retail translation units,
# in retail address order) take their /Op, /Ob1 and /Os assignments below as
# `#pragma optimize("p", on)`, `#pragma auto_inline(off)` and
# `#pragma optimize("s", on)` around the include.

# vectoyaw (0x49de0) stores its yaw to binary32 before the wrap test and is
# called, not inlined, at all nine retail sites (CG_DrawPlayerCompassPointers
# 0x2fe70 and the compass friendly/tank draws), as in game.
# this /Ob1 (or /Os) boundary is retired; the module builds the same bytes without it.
$(BUILD_DIR)/src/math/vector_yaw.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/vector_yaw.obj: $(MODULE_DIR)/config/consistent-float.rsp

# VectorNormalize2 (0x49920) stores its length and reciprocal as binary32 and
# takes its vectors in EDI/ESI; that callee boundary sets the trajectory
# register (EBX) in BG_EvaluateTrajectory and its item and trace callers.
$(BUILD_DIR)/src/math/vector_normalization_geometry.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/vector_normalization_geometry.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Q_SwayRand (0x4d200) divides by 1000.0, calls _CIsin/_CIcos and stores its
# binary32 result, as in game; CG_FireFlameChunks (0x24050) calls it.
$(BUILD_DIR)/src/math/q_shared_random.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/q_shared_random.obj: $(MODULE_DIR)/config/consistent-float.rsp

# VectorDistance (0x495b0) stores its deltas and result as binary32, as in game;
# CG_EvaluateCameraShakeSource (0x1b390) calls it rather than inlining it.
$(BUILD_DIR)/src/math/q_math.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/q_math.obj: $(MODULE_DIR)/config/consistent-float.rsp

# The Poisson disk sampler stores each (float)rand() conversion, keeps its
# divides by 32768 as FDIV and uses NaN-aware loop compares.
$(BUILD_DIR)/src/client/cgame/effects/cg_poissondisksample.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/effects/cg_poissondisksample.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_AddFlameChunks (0x27d10) stores every float assignment and conversion and
# calls _CIpow/_CIsqrt; the unit selects the intrinsics with #pragma intrinsic.
$(BUILD_DIR)/src/client/cgame/effects/cg_fireflamechunks.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/effects/cg_fireflamechunks.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_FlameDamage (0x265c0) stores and reloads every float assignment (radius,
# the clamped point, the closest-point delta and the distance) and calls the
# CRT sqrt entry _CIsqrt (0x6bee0) instead of emitting FSQRT.
$(BUILD_DIR)/src/client/cgame/effects/cg_flamedamage.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/effects/cg_flamedamage.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_AddFlameToScene (0x272b0) stores its int-to-double conversions and float
# assignments, inlines VectorDistance with its stored result, and calls _CIsqrt.
$(BUILD_DIR)/src/client/cgame/effects/cg_addflamechunks.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/effects/cg_addflamechunks.obj: $(MODULE_DIR)/config/consistent-float.rsp

# AnglesToAxis (0x4c200) keeps its subtraction from the 0.0f literal (as in
# game), including where LTCG inlines it into CG_GetEffectOriginAxis.
$(BUILD_DIR)/src/math/angle_vectors.obj $(BUILD_DIR)/src/math/angles_to_axis.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_vectors.obj $(BUILD_DIR)/src/math/angles_to_axis.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Axis-quaternion arguments retain their binary32 homes when inlined into
# CG_DObjSetLocalTagInternal (0x1fbb0), as in game.
$(BUILD_DIR)/src/math/axis_quaternion.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/axis_quaternion.obj: $(MODULE_DIR)/config/consistent-float.rsp

# LerpAngle (0x4bd00) has 25 retail call sites (CG_InterpolateEntityPosition
# 0x21bb0 calls it three times plus twice for the lean scalars); as in game it
# keeps its binary32 target and is not inlined.
# this /Ob1 (or /Os) boundary is retired; the module builds the same bytes without it.
$(BUILD_DIR)/src/math/lerp_angle.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/lerp_angle.obj: $(MODULE_DIR)/config/consistent-float.rsp

# The weapon DObj refresh loads and checks the /GS cookie around its two path buffers.

# CG_RegisterItems loads and checks the /GS cookie around its CS_ITEMS copy.

# InitWeaponInfo (0x10df0) loads and checks the /GS cookie around its CS_WEAPONS copy.

# CGScr_LoadAnimTrees (0x16360) checks the /GS cookie above its runtime-animation array.

# CG_RegisterSurfaceTypeSounds (0x2b4f0) checks the /GS cookie around its alias-name buffer.

# CG_CopyString (0xfd90) and CG_AllocWeaponInfo (0xfe00) take /GS like their
# game-module twins (items.c, bg_weapon_alloc.c). Without /Ob1 on its own unit
# CopyString is inlined into AllocWeaponInfo and BG_ParseWeaponInfoFiles
# (0xfee0) as in retail; /Ob1 on cg_allocweaponinfo.c keeps AllocWeaponInfo a
# call from the loader with index in ECX and fieldCount in EAX.
# this /Ob1 (or /Os) boundary is retired; the module builds the same bytes without it.

# CG_SelectFirstWeaponNotInSlot keeps its call to BG_GetStackSlotForWeapon
# (0x11590), which /Ob2 LTCG otherwise inlines.
# this /Ob1 (or /Os) boundary is retired; the module builds the same bytes without it.

# The scoreboard team-color parser carries the original /GS cookie on its cvar
# buffer; the cookie frame also keeps its team selector a stack argument, as the
# retail CG_DrawScoreboard_ScoresList caller pushes it.

# The HUD shader-element name buffer and the selected-player health text carry
# the original /GS cookie; its EAX use moves their first register argument to
# ECX under LTCG.

# CG_DrawCenterString's 1024-byte line buffer carries the original /GS cookie.

# The scoreboard banner-cvar buffer, the hud-clock shader name and the HUD
# number text carry the original /GS cookie
# (0x30037e96, 0x3002a003, 0x30031303). The clock also needs /Op: retail
# rounds the timer and period conversions through memory (0x3002a0aa..0x3002a0e0).
$(BUILD_DIR)/src/client/cgame/hud/cg_drawhudelemclock.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/hud/cg_drawhudelemclock.obj: $(MODULE_DIR)/config/consistent-float.rsp

# The five variadic print/error forwarders load and check the /GS cookie
# around their 1024-byte vsprintf buffers.

# CG_DrawInformation (0x2a530) checks the /GS cookie around its map-name and
# hunk-usage buffers. CG_RegisterModel and CG_RegisterMaterial inline its
# force=0 path; the cookie appears there only when their own units use /GS.

# The shellshock and voice-chat console handlers load and check the /GS cookie
# around their argv token buffers.
# the remaining console handlers (CG_LoadHud_f keeps the cookie of an
# unused buffer), CG_DrawSingleHudElem, CG_RegisterCvars and CG_Cvar_Get load
# and check the cookie, as do CG_DrawFieldWidth, CG_DrawField and the
# hud-menu loader CG_UIDisplayContextInit, CG_DrawVote, CG_DrawCursorhint and
# CG_Vehicle_DoControllers.
# CG_Vehicle_DoControllers also rounds its int->float conversions and
# float locals through memory (0x30020583, 0x30020df1), as /Op does.
$(BUILD_DIR)/src/client/cgame/vehicles/cg_vehicle_docontrollers.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/vehicles/cg_vehicle_docontrollers.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_ShellShockSave (0x3b880) checks the /GS cookie around its 64 KiB cvar text buffer.

# CG_RegisterImpactEffects (0x1dfb0) loads and checks the /GS cookie around its
# file-list, name and definition-table buffers.

# CG_ImpactMark (0x2e520) loads and checks the /GS cookie around its
# fragment and projected-vertex buffers, and stores its common corner
# subexpressions as binary32 temporaries (/Op).
$(BUILD_DIR)/src/client/cgame/effects/cg_impactmark.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/effects/cg_impactmark.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_AddFlameSpriteToScene (0x268e0) loads and checks the /GS cookie.

# CG_DrawSoundOverlay (0x1acc0) and CG_DrawViewInfoOverlay (0x1b2b0) load and
# check the /GS cookie around their stack buffers; CG_DrawInfoScreens
# (0x1b360) tail-jumps to both.

# The menu parser unit checks the /GS cookie around every pc_token_t reader
# (PC_Float_Parse 0x50270, PC_Int_Parse 0x50450, PC_String_Parse 0x506a0) and
# the source-error buffers.

# Item_RunScript (0x526e0), Script_OpenForGameType (0x51b50),
# Script_ExecOnCvarStringValue (0x52320), Controls_GetKeyAssignment (0x566f0)
# and Item_Multi_FindCvarByValue/Setting (0x53af0/0x53c00) check the /GS cookie around their key/script/cvar buffers.

# Item_EnableShowViaCvar (0x527e0) and the textfile, cvarStrList and
# cvarFloatList item keywords check the /GS cookie around their 1024-byte
# script/cvar buffers and pc_token_t locals.

# CG_ProcessSnapshots (0x3d2d0) calls its single-call-site helper
# CG_SetFrameInterpolation (0x1f710) instead of inlining it. Under LTCG the
# callee unit's /Ob1 keeps the call (a caller /Ob1 does not).
# this /Ob1 (or /Os) boundary is retired; the module builds the same bytes without it.

# CG_FindVoiceChatFileIndex (0x39d80), CG_VoiceChat (0x3a250) and
# CG_ParseMenu (0x2d110) load and check the /GS cookie around their file,
# voice-chat message and pc_token_t buffers.

# Item_Parse (0x5a350) and Menu_Parse (0x5abf0) check the cookie around their
# pc_token_t buffers.

# The entity render-entity builders CG_General (0x1e430), CG_AddCEntity_ET11
# (0x1eca0), CG_Mover (0x1f120), CG_ScriptMover (0x1f260), CG_AddLightningBeam
# (0x1f3c0) and CG_Portal (0x1f470) load and check the /GS cookie around their
# refEntity_t. CG_AddLightningBeam and CG_Portal also need /Op: retail keeps the
# inlined AxisClear/ByteToDir constants in registers (EAX=0/ECX=1.0f, EBX=0),
# keeps CG_Portal's 0.0f - axis[1][i] as FLD/FSUB (not FCHS) and reloads each
# stored component for the cross product.
# CG_Item (0x1e680), CG_PlayerFloatSprite (0x32910) and CG_AddPlayerCorpseEntity
# (0x346c0) also check the cookie around their refEntity_t.
$(BUILD_DIR)/src/client/cgame/entities/cg_addlightningbeam.obj $(BUILD_DIR)/src/client/cgame/entities/cg_portal.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/entities/cg_addlightningbeam.obj $(BUILD_DIR)/src/client/cgame/entities/cg_portal.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_DrawRedScore (0x31510), CG_DrawBlueScore (0x315e0) and
# CG_ObjectiveIcon (0x2fd90) load and check the /GS cookie around
# their char buffers.

# CG_InitFlameChunks (0x279d0) and CG_DrawMovingTracerPoly (0x48460) load and
# check the /GS cookie around their name buffer and vertex array.

# CG_DebugCircle (0x1d9f0) stores its index conversion, angle and scaled
# sine/cosine as binary32; CG_SpawnRailCoreSegment (0x430a0) stores both
# int-to-float conversions before dividing and keeps the inlined AxisClear
# constants in ECX/ESI.
$(BUILD_DIR)/src/client/cgame/effects/cg_debugcircle.obj $(BUILD_DIR)/src/client/cgame/weapons/cg_spawnrailcoresegment.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/effects/cg_debugcircle.obj $(BUILD_DIR)/src/client/cgame/weapons/cg_spawnrailcoresegment.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_SpawnTracer (0x48260) stores and reloads each float assignment, keeps
# its multiply-before-divide order and calls _CIsqrt for the segment length.
$(BUILD_DIR)/src/client/cgame/weapons/cg_spawntracerline.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/weapons/cg_spawntracerline.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_AddPlayerWeapon (0x45ca0) loads and checks the /GS cookie around its refEntity.

# CG_AddViewWeapon (0x46570) loads and checks the /GS cookie around its view-weapon refEntity.

# CG_AddHudHeadIconSprite (0x213c0) checks the /GS cookie around its refEntity_t.

# CG_AddCEntity_Vehicle (0x21660) checks the /GS cookie around its refEntity_t.

# AngleNormalize360 (0x4be30) stores its packed conversion to binary32, as in
# game, and stays a call from CG_PredictPlayerState (0x36070).
$(BUILD_DIR)/src/math/angle_normalization.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_normalization.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_TranslateMessage (0x2d850), CG_OpenScriptMenu (0x3a5b0) and
# CG_WriteFlameShaderFile (0x27840) load and check the /GS cookie around their
# command, cvar and shader-text buffers.

# Item_Text_Paint (0x55fc0) loads and checks the /GS cookie around its text
# buffer; without it LTCG passes the item in EAX instead of ECX
# (Item_Bind_Paint 0x56e10 calls it).

# Window_Paint (0x50ad0) calls GradientBar_Paint (0x509f0) at all
# three sites; /Ob1 on their unit keeps the first call (Menu_Paint, which
# Menu_PaintAll inlines, lives in ui_menu_paint_all.c).
# this /Ob1 (or /Os) boundary is retired; the module builds the same bytes without it.

# Item_SetTextExtents (0x55630), Item_Paint (0x58250),
# Item_TextField_HandleKey (0x53ea0), Item_Text_AutoWrapped_Paint (0x55ad0),
# Item_Text_Wrapped_Paint (0x55d50) and Item_TextField_Paint (0x56120) check
# the /GS cookie around their string buffers.

# CG_DrawActive (0x1c120), CG_DrawScoreboard_ListBanner (0x37090) and
# CG_Obituary (0x22270) check the /GS cookie around their string buffers.

# Item_Model_Paint (0x57240) checks the /GS cookie around its refdef and
# refEntity_t, and stores each int-to-float conversion and its half-height.
$(BUILD_DIR)/src/client/menu/ui_item_model.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/menu/ui_item_model.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_UpdateHudSpinAngle (0x1d3a0) stores each conversion and reloads its spring
# velocity after every update; retail AngleNormalize180 (0x4be60) has the game
# module's /Op body.
$(BUILD_DIR)/src/client/cgame/hud/cg_updatehudspinangle.obj $(BUILD_DIR)/src/math/angle_normalize180.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/hud/cg_updatehudspinangle.obj $(BUILD_DIR)/src/math/angle_normalize180.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_PlayerSplash (0x32da0), CG_Player (0x343e0), CG_Missile
# (0x1edb0), CG_ConfigStringModified (0x38e70), CG_ParseVoiceChats (0x396f0),
# CG_Asset_Parse (0x2cb40) and BG_ParseWeaponInfoFiles (0xfee0) load and check
# the /GS cookie around their polygon, refEntity, token and file buffers.

# CG_AddPacketEntities (0x1f810) stores each int-to-float conversion before its
# multiply or divide, divides by the float constants and keeps zero in EBP.
$(BUILD_DIR)/src/client/cgame/entities/cg_addpacketentities.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/entities/cg_addpacketentities.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_FakeTrajectoryEffects (0x45550) stores each rand() conversion to
# float before dividing by 32768.0f.
$(BUILD_DIR)/src/client/cgame/weapons/cg_faketrajectoryeffects.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/weapons/cg_faketrajectoryeffects.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_CalcVehicleViewPos (0x40810) loads __security_cookie and calls
# __security_check_cookie around its playerState_t copy.

# As in game: VectorAngleMultiply (0x4b6b0) stores the rotated X lane before
# computing Y (CG_PlayerTurretPositionAndBlend 0x33b70 calls it).
$(BUILD_DIR)/src/math/vector_angle_multiply.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/vector_angle_multiply.obj: $(MODULE_DIR)/config/consistent-float.rsp

# As in game: vectoangles (0x4a000) calls the CRT atan2 entry, keeps binary32
# locals and takes its vectors in ESI/EDI (CG_FakeTrajectoryEffects 0x45550).
$(BUILD_DIR)/src/math/direction_angles.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/direction_angles.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_WeaponInfoSetString (0xfde0) keeps its call to CG_CopyString only under
# /Os (size-favoring inlining); with /O2 alone LTCG inlines the copy.
# this /Ob1 (or /Os) boundary is retired; the module builds the same bytes without it.

# CG_DrawObjectiveInfo (0x36900) checks the /GS cookie; it inlines
# CG_DrawInformation (0x2a530) through its trap_R_RegisterShaderNoMip call.
# CG_DrawScoreboard_Backdrop (0x361d0) checks it around its map-name buffer.

# CG_DrawCompassTanks (0x16c00) and CG_DrawCompassFriendlies (0x16570)
# store their explicit (float) casts (short-angle round trips, packed yaw byte)
# and call _CIsqrt.
$(BUILD_DIR)/src/client/cgame/hud/cg_drawcompasstanks.obj $(BUILD_DIR)/src/client/cgame/hud/cg_drawcompassfriendlies.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/hud/cg_drawcompasstanks.obj $(BUILD_DIR)/src/client/cgame/hud/cg_drawcompassfriendlies.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_DrawActiveFrame (0x42160) loads and checks the /GS cookie around
# the hunk-usage buffer of its two inlined CG_DrawInformation(qfalse) copies;
# CG_PredictPlayerState_Internal (0x35800) checks it around its frame.

# As in game: AngleSubtract (0x4bd70) stores its accumulator to
# binary32 on every pass.
$(BUILD_DIR)/src/math/angle_subtract.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_subtract.obj: $(MODULE_DIR)/config/consistent-float.rsp

# As in game: the controller, swing and player-angle bodies keep their
# binary32 locals (BG_Player_DoControllersInternal 0x4da0, BG_SwingAngles
# 0x4330, BG_PlayerAngles 0x4550; AngleMod as in game).
$(BUILD_DIR)/src/bg/bg_player_controllers.obj $(BUILD_DIR)/src/bg/bg_player_angles.obj $(BUILD_DIR)/src/math/angle_mod.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_player_controllers.obj $(BUILD_DIR)/src/bg/bg_player_angles.obj $(BUILD_DIR)/src/math/angle_mod.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_RegisterGraphics (0x2ba50) and CG_RegisterWeapon (0x435d0) load
# and check the /GS cookie around the hunk-usage buffer of their inlined
# trap_R_RegisterShaderNoMip/CG_DrawInformation(qfalse) copies.

# Shared bg/math/qcommon units: the retail cgame bodies are byte-identical to
# their game twins, so these units take the game module settings (C2).
$(BUILD_DIR)/src/bg/bg_check_duck.obj $(BUILD_DIR)/src/bg/bg_gunrandom.obj $(BUILD_DIR)/src/bg/bg_ladder.obj $(BUILD_DIR)/src/bg/bg_player_state_to_entity_state_extrapolate.obj $(BUILD_DIR)/src/bg/bg_prone_movement.obj $(BUILD_DIR)/src/bg/bg_set_movement_dir.obj $(BUILD_DIR)/src/bg/bg_slide_move.obj $(BUILD_DIR)/src/bg/bg_ufo_move.obj $(BUILD_DIR)/src/bg/bg_update_view_angles.obj $(BUILD_DIR)/src/math/box_distance.obj $(BUILD_DIR)/src/math/byte_directions.obj $(BUILD_DIR)/src/math/color_math.obj $(BUILD_DIR)/src/math/convert_quat_to_mat.obj $(BUILD_DIR)/src/math/cross_product.obj $(BUILD_DIR)/src/math/matrix_inverse.obj $(BUILD_DIR)/src/math/matrix_inverse44.obj $(BUILD_DIR)/src/math/matrix_transform_vector.obj $(BUILD_DIR)/src/math/normal_to_latlong.obj $(BUILD_DIR)/src/math/q_random.obj $(BUILD_DIR)/src/math/q_rint.obj $(BUILD_DIR)/src/math/quaternion_trace.obj $(BUILD_DIR)/src/math/radius_from_bounds.obj $(BUILD_DIR)/src/math/round_float.obj $(BUILD_DIR)/src/math/vector_compare_epsilon.obj $(BUILD_DIR)/src/math/vector_projection.obj $(BUILD_DIR)/src/math/vector_rotate_angles.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_check_duck.obj $(BUILD_DIR)/src/bg/bg_gunrandom.obj $(BUILD_DIR)/src/bg/bg_ladder.obj $(BUILD_DIR)/src/bg/bg_player_state_to_entity_state_extrapolate.obj $(BUILD_DIR)/src/bg/bg_prone_movement.obj $(BUILD_DIR)/src/bg/bg_set_movement_dir.obj $(BUILD_DIR)/src/bg/bg_slide_move.obj $(BUILD_DIR)/src/bg/bg_ufo_move.obj $(BUILD_DIR)/src/bg/bg_update_view_angles.obj $(BUILD_DIR)/src/math/box_distance.obj $(BUILD_DIR)/src/math/byte_directions.obj $(BUILD_DIR)/src/math/color_math.obj $(BUILD_DIR)/src/math/convert_quat_to_mat.obj $(BUILD_DIR)/src/math/cross_product.obj $(BUILD_DIR)/src/math/matrix_inverse.obj $(BUILD_DIR)/src/math/matrix_inverse44.obj $(BUILD_DIR)/src/math/matrix_transform_vector.obj $(BUILD_DIR)/src/math/normal_to_latlong.obj $(BUILD_DIR)/src/math/q_random.obj $(BUILD_DIR)/src/math/q_rint.obj $(BUILD_DIR)/src/math/quaternion_trace.obj $(BUILD_DIR)/src/math/radius_from_bounds.obj $(BUILD_DIR)/src/math/round_float.obj $(BUILD_DIR)/src/math/vector_compare_epsilon.obj $(BUILD_DIR)/src/math/vector_projection.obj $(BUILD_DIR)/src/math/vector_rotate_angles.obj: $(MODULE_DIR)/config/consistent-float.rsp
# q_string_scans.c keeps the module defaults here: retail cgame inlines one
# Q_strncmp in each of Menu_ItemsMatchingGroup (0x51180) and
# Menu_GetMatchingItemByNumber (0x512a0); the game's /Ob1 kept both calls.
# this /Ob1 (or /Os) boundary is retired; the module builds the same bytes without it.
# The bg_pmove unit is C. It was /TP for the C++ float sqrt
# overload; PM_Friction and PM_WalkMove spell the root in C, and the
# /TP unit numbered every <math.h> C++ overload (about 100 IL ordinals).
$(BUILD_DIR)/src/bg/bg_weapon_position_base.obj $(BUILD_DIR)/src/bg/bg_weapon_recoil.obj: UNIT_CL_FLAGS := /TC
# matrix_transform_vector43_equals.c drops its /Ob1 boundary (same bytes).
$(BUILD_DIR)/src/math/matrix_transform_vector43_equals.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/matrix_transform_vector43_equals.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/vector_rotation.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp /TC
$(BUILD_DIR)/src/math/vector_rotation.obj: $(MODULE_DIR)/config/consistent-float.rsp

# RestoreGammaWindowState (0x1000) and RestoreSystemGammas (0x10b0) keep their
# 1024/1536-byte frames behind the security cookie, as in game.

# CG_CheckOpenWaitingScriptMenu (0x3a810) has the security cookie
# around its 1024-byte cvar buffer.

# CG_CalcTurretViewValues (0x41550) has the security cookie of
# its 0x4584-byte frame. it also stores every float assignment and
# int-to-float conversion (the delta_angles, phase and rand() conversions and
# the zero-initialized sway offset), so the unit takes /Op.
$(BUILD_DIR)/src/client/cgame/vehicles/cg_calcturretviewvalues.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/cgame/vehicles/cg_calcturretviewvalues.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CG_SetConfigValues (0x38830) has the security
# cookie of its two inlined CG_DrawInformation(qfalse) copies.

# CG_ServerCommand (0x3ac90) guards its 150-byte name buffer
# with the security cookie.
