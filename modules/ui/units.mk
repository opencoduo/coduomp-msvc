# Per-unit compiler settings for uo_ui_mp_x86.dll.
# Each assignment is a setting that produces matching output, with the reason;
# it is not a claim about the original build configuration.
# After changing an assignment, invalidate the unit with `make MODULE=ui -W src/path.c`.

# /GS is module-wide (config/cl.rsp): retail compiled every unit
# with /GS. Comments below that mention a cookie record the retail fact.
# Units included by src/client/ui/units/*.c (the retail translation units,
# in retail address order) take their /Op, /Ob1 and /Os assignments below as
# `#pragma optimize("p", on)`, `#pragma auto_inline(off)` and
# `#pragma optimize("s", on)` around the include.

# Shared units take their cgame settings (cgame rule: the same source
# compiled for another module). RVAs in this block's comments are cgame's.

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

# AnglesToAxis (0x4c200) keeps its subtraction from the 0.0f literal (as in
# game), including where LTCG inlines it into CG_GetEffectOriginAxis.
$(BUILD_DIR)/src/math/angle_vectors.obj $(BUILD_DIR)/src/math/angles_to_axis.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_vectors.obj $(BUILD_DIR)/src/math/angles_to_axis.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Axis-quaternion arguments retain their binary32 homes when inlined into
# CG_DObjSetLocalTagInternal (0x1fbb0), as in game.
$(BUILD_DIR)/src/math/axis_quaternion.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/axis_quaternion.obj: $(MODULE_DIR)/config/consistent-float.rsp

# The menu parser unit checks the /GS cookie around every pc_token_t reader
# (PC_Float_Parse 0x50270, PC_Int_Parse 0x50450, PC_String_Parse 0x506a0) and
# the source-error buffers.

# Item_RunScript (0x526e0), Script_OpenForGameType (0x51b50),
# Script_ExecOnCvarStringValue (0x52320), Controls_GetKeyAssignment (0x566f0)
# and Item_Multi_FindCvarByValue/Setting (0x53af0/0x53c00) check the /GS cookie around their key/script/cvar buffers.

# Item_EnableShowViaCvar (0x527e0) and the textfile, cvarStrList and
# cvarFloatList item keywords check the /GS cookie around their 1024-byte
# script/cvar buffers and pc_token_t locals.

# Item_Parse (0x5a350) and Menu_Parse (0x5abf0) check the cookie around their
# pc_token_t buffers.

# AngleNormalize360 (0x4be30) stores its packed conversion to binary32, as in
# game, and stays a call from CG_PredictPlayerState (0x36070).
$(BUILD_DIR)/src/math/angle_normalization.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_normalization.obj: $(MODULE_DIR)/config/consistent-float.rsp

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

# Item_Model_Paint (0x57240) checks the /GS cookie around its refdef and
# refEntity_t, and stores each int-to-float conversion and its half-height.
$(BUILD_DIR)/src/client/menu/ui_item_model.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/menu/ui_item_model.obj: $(MODULE_DIR)/config/consistent-float.rsp

# As in game: VectorAngleMultiply (0x4b6b0) stores the rotated X lane before
# computing Y (CG_PlayerTurretPositionAndBlend 0x33b70 calls it).
$(BUILD_DIR)/src/math/vector_angle_multiply.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/vector_angle_multiply.obj: $(MODULE_DIR)/config/consistent-float.rsp

# As in game: vectoangles (0x4a000) calls the CRT atan2 entry, keeps binary32
# locals and takes its vectors in ESI/EDI (CG_FakeTrajectoryEffects 0x45550).
$(BUILD_DIR)/src/math/direction_angles.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/direction_angles.obj: $(MODULE_DIR)/config/consistent-float.rsp

# As in game: AngleSubtract (0x4bd70) stores its accumulator to
# binary32 on every pass.
$(BUILD_DIR)/src/math/angle_subtract.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_subtract.obj: $(MODULE_DIR)/config/consistent-float.rsp

# As in game: the controller, swing and player-angle bodies keep their
# binary32 locals (BG_Player_DoControllersInternal 0x4da0, BG_SwingAngles
# 0x4330, BG_PlayerAngles 0x4550; AngleMod as in game).
$(BUILD_DIR)/src/math/angle_mod.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_mod.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Shared bg/math/qcommon units: the retail cgame bodies are byte-identical to
# their game twins, so these units take the game module settings (C2).
# q_string_scans.c keeps the module defaults here: retail cgame inlines one
# Q_strncmp in each of Menu_ItemsMatchingGroup (0x51180) and
# Menu_GetMatchingItemByNumber (0x512a0); the game's /Ob1 kept both calls.
$(BUILD_DIR)/src/math/box_distance.obj $(BUILD_DIR)/src/math/byte_directions.obj $(BUILD_DIR)/src/math/color_math.obj $(BUILD_DIR)/src/math/convert_quat_to_mat.obj $(BUILD_DIR)/src/math/cross_product.obj $(BUILD_DIR)/src/math/matrix_inverse.obj $(BUILD_DIR)/src/math/matrix_inverse44.obj $(BUILD_DIR)/src/math/matrix_transform_vector.obj $(BUILD_DIR)/src/math/normal_to_latlong.obj $(BUILD_DIR)/src/math/q_random.obj $(BUILD_DIR)/src/math/q_rint.obj $(BUILD_DIR)/src/math/quaternion_trace.obj $(BUILD_DIR)/src/math/radius_from_bounds.obj $(BUILD_DIR)/src/math/round_float.obj $(BUILD_DIR)/src/math/vector_compare_epsilon.obj $(BUILD_DIR)/src/math/vector_projection.obj $(BUILD_DIR)/src/math/vector_rotate_angles.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/box_distance.obj $(BUILD_DIR)/src/math/byte_directions.obj $(BUILD_DIR)/src/math/color_math.obj $(BUILD_DIR)/src/math/convert_quat_to_mat.obj $(BUILD_DIR)/src/math/cross_product.obj $(BUILD_DIR)/src/math/matrix_inverse.obj $(BUILD_DIR)/src/math/matrix_inverse44.obj $(BUILD_DIR)/src/math/matrix_transform_vector.obj $(BUILD_DIR)/src/math/normal_to_latlong.obj $(BUILD_DIR)/src/math/q_random.obj $(BUILD_DIR)/src/math/q_rint.obj $(BUILD_DIR)/src/math/quaternion_trace.obj $(BUILD_DIR)/src/math/radius_from_bounds.obj $(BUILD_DIR)/src/math/round_float.obj $(BUILD_DIR)/src/math/vector_compare_epsilon.obj $(BUILD_DIR)/src/math/vector_projection.obj $(BUILD_DIR)/src/math/vector_rotate_angles.obj: $(MODULE_DIR)/config/consistent-float.rsp
# matrix_transform_vector43_equals.c drops its /Ob1 boundary (same bytes).
$(BUILD_DIR)/src/math/matrix_transform_vector43_equals.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/matrix_transform_vector43_equals.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/vector_rotation.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp /TC
$(BUILD_DIR)/src/math/vector_rotation.obj: $(MODULE_DIR)/config/consistent-float.rsp

# RestoreGammaWindowState (0x1000) and RestoreSystemGammas (0x10b0) keep their
# 1024/1536-byte frames behind the security cookie, as in game.

# /GS (stack-protection.rsp): retail loads __security_cookie (0x3a3a0) and calls
# __security_check_cookie (0x228ba) in these units' char-buffer bodies.
# Com_DPrintf (0x76e0) checks the cookie around its message buffer.
# Com_Error (0x7760) and Com_Printf (0x77c0) check the cookie around their message buffers.
# UI_ParseInfos (0x7e70).
# UI_LoadArenasFromFile (0x80e0).
# UI_LoadArenas (0x81f0).
# UI_ShowPostGame (0x89d0).
# Asset_Parse (0x8ce0).
# UI_ParseMenu (0x9300).
# Load_ScriptMenu (0x9400).
# Load_Menu (0x9580).
# UI_LoadMenus (0x9750).
# UI_Load (0x98e0).
# UI_BuildPlayerList (0xa3f0).
# UI_DrawServerRefreshDate (0xa4d0).
# UI_DrawGLInfo (0xa890).
# UI_LoadMods (0xb720).
# UI_LoadMovies (0xb860).
# UI_LoadDemos (0xb950).
# UI_VerifyLanguage (0xbef0).
# UI_RunMenuScript (0xc1b0).
# UI_SelectCurrentGameType (0xd580).
# UI_SelectCurrentMap (0xd690).
# UI_BuildServerDisplayList (0xd8e0).
# UI_BuildFindPlayerList (0xe3e0).
# UI_GetGameTypesList (0xf530).
# UI_SetActiveMenu (0xff40).
# UI_DisplayDownloadInfo (0x10700).
# UI_DrawConnectScreen (0x10e30).

# gunrandom (0x1240) is the shared bg_gunrandom.c body (byte-identical to cgame
# 0x49270), with its /Op setting.
$(BUILD_DIR)/src/bg/bg_gunrandom.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_gunrandom.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Retail keeps unreferenced vectoyaw (0x1db0), MatrixMultiply34 (0x2770),
# LerpAngle (0x3cd0), AngleNormalize180 (0x3e30) and the Vec10Copy/_Vector5Add/
# _Vector5Scale lane ops (0x4ca0..0x5040), byte-identical to cgame's bodies;
# their units take the cgame settings.
# this /Ob1 (or /Os) boundary is retired; the module builds the same bytes without it.
$(BUILD_DIR)/src/math/vector_yaw.obj $(BUILD_DIR)/src/math/lerp_angle.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/vector_yaw.obj $(BUILD_DIR)/src/math/lerp_angle.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_normalize180.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_normalize180.obj: $(MODULE_DIR)/config/consistent-float.rsp

# AngleDelta 0x3f90 (inlined AngleNormalize180) stores its converted and scaled
# values to binary32 like the /Op angle_normalization.c bodies.
$(BUILD_DIR)/src/client/ui/common/q_math.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/client/ui/common/q_math.obj: $(MODULE_DIR)/config/consistent-float.rsp
