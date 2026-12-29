# Per-unit compiler settings for uo_game_mp_x86.dll.
# Each assignment is a setting that produces matching output, with the reason;
# it is not a claim about the original build configuration.
# After changing an assignment, invalidate the unit with `make -W src/path.c`.

# /GS is module-wide (config/cl.rsp): retail compiled every unit
# with /GS. Comments below that mention a cookie record the retail fact.
# Units included by src/server/game/units/*.c (the retail translation units,
# in retail address order) take their /Op, /Ob1 and /Os assignments below as
# `#pragma optimize("p", on)`, `#pragma auto_inline(off)` and
# `#pragma optimize("s", on)` around the include.


# The script parser retains the string-buffer helper as a call.
# this /Ob1 boundary is retired; the module builds the same bytes without it.

# Candidate boundaries for helpers retained as calls by the ladder bodies.
# Isolate the setting so their neighboring functions retain normal inlining.
# this /Ob1 boundary is retired; the module builds the same bytes without it.
$(BUILD_DIR)/src/math/vector_yaw.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/vector_yaw.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Vehicle and ladder arithmetic retain this call. Extrapolation and view-angle
# search express their original inline normalization directly at the use sites.
$(BUILD_DIR)/src/math/angle_normalize180.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp @$(MODULE_DIR)/config/call-boundaries.rsp
$(BUILD_DIR)/src/math/angle_normalize180.obj: $(MODULE_DIR)/config/consistent-float.rsp $(MODULE_DIR)/config/call-boundaries.rsp

# Ladder movement stores its float locals before their next uses. Contact
# probes in bg_check_ladder.c retain ordinary evaluation in their own unit.
$(BUILD_DIR)/src/bg/bg_ladder.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_ladder.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Normalization's binary32 assignment boundaries require /Op. Other units
# retain their existing settings; in particular PmoveSingle does not use /Op.
$(BUILD_DIR)/src/math/vector_normalization_geometry.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/vector_normalization_geometry.obj: $(MODULE_DIR)/config/consistent-float.rsp

# The direction conversions use the CRT x87 intrinsic entries and binary32 locals.
$(BUILD_DIR)/src/math/direction_angles.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/direction_angles.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Orthogonal inversion retains subtraction from zero and binary32 translated locals.
$(BUILD_DIR)/src/math/matrix_transform_vector.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/matrix_transform_vector.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Matrix inversion stores its reused minors, determinant and reciprocal as floats.
$(BUILD_DIR)/src/math/matrix_inverse.obj $(BUILD_DIR)/src/math/matrix_inverse44.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/matrix_inverse.obj $(BUILD_DIR)/src/math/matrix_inverse44.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Rotation preserves the cross-product stores and divides by binary32 180.
# Its C frontend trial preserves the complete linked .text byte-for-byte.
$(BUILD_DIR)/src/math/vector_rotation.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp /TC
$(BUILD_DIR)/src/math/vector_rotation.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Compile the weapon position and recoil candidates with the C frontend.
$(BUILD_DIR)/src/bg/bg_weapon_position_base.obj $(BUILD_DIR)/src/bg/bg_weapon_recoil.obj: UNIT_CL_FLAGS := /TC

# The bg_pmove unit is C. It was /TP for the C++ float sqrt
# overload; Friction and WalkMove spell the root in C, and the /TP
# unit numbered every <math.h> C++ overload.

# Preserve float stores when cross products inline into their callers.
$(BUILD_DIR)/src/math/cross_product.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/cross_product.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Projection stores the reused dot product as binary32 before scaling each lane.
$(BUILD_DIR)/src/math/vector_projection.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/vector_projection.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Random scaling retains its float conversion; normal encoding retains CRT
# intrinsic calls and the three separate double scaling operations.
$(BUILD_DIR)/src/math/q_random.obj $(BUILD_DIR)/src/math/normal_to_latlong.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/q_random.obj $(BUILD_DIR)/src/math/normal_to_latlong.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Planar rotation and quaternion conversion retain their binary32 locals.
$(BUILD_DIR)/src/math/vector_angle_multiply.obj $(BUILD_DIR)/src/math/convert_quat_to_mat.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/vector_angle_multiply.obj $(BUILD_DIR)/src/math/convert_quat_to_mat.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Direction encoding compares the binary32 candidate dot, after its local store.
$(BUILD_DIR)/src/math/byte_directions.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/byte_directions.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Candidate angle-math setting: retain the original intermediate binary32
# products and subtraction from zero. These bodies are compared independently.
$(BUILD_DIR)/src/math/angle_vectors.obj $(BUILD_DIR)/src/math/angles_to_axis.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_vectors.obj $(BUILD_DIR)/src/math/angles_to_axis.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Candidate slide setting: the original gravity conversion and fraction
# comparison require consistent-evaluation lowering. Step movement retains
# ordinary evaluation for its live x87 values and FSQRT. Both bodies remain open.
# The rounding helper stays in its own ordinary-evaluation unit: inheriting
# /Op changes its frame and the arithmetic in callers that inline it.
$(BUILD_DIR)/src/bg/bg_slide_move.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_slide_move.obj: $(MODULE_DIR)/config/consistent-float.rsp

# CheckDuck retains float-vector copies and the stored pitch-delta result.
$(BUILD_DIR)/src/bg/bg_check_duck.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_check_duck.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Prone turning and pitch updates retain binary32 locals and intrinsic fabs.
$(BUILD_DIR)/src/bg/bg_prone_movement.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_prone_movement.obj: $(MODULE_DIR)/config/consistent-float.rsp

# View-angle clamps retain their float locals before integer conversions.
$(BUILD_DIR)/src/bg/bg_update_view_angles.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_update_view_angles.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Movement direction stores its yaw and length locals before use.
$(BUILD_DIR)/src/bg/bg_set_movement_dir.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_set_movement_dir.obj: $(MODULE_DIR)/config/consistent-float.rsp

# UFO movement retains the speed, friction and wish-velocity float assignments.
$(BUILD_DIR)/src/bg/bg_ufo_move.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_ufo_move.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Random disk sampling stores each rand conversion and float assignment.
# Endpoint geometry keeps its tangent and lateral products live instead.
$(BUILD_DIR)/src/bg/bg_gunrandom.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_gunrandom.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Extrapolated player export stores both integer conversions and their quotient
# as binary32. Normal player export retains the quotient for its first compare.
$(BUILD_DIR)/src/bg/bg_player_state_to_entity_state_extrapolate.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_player_state_to_entity_state_extrapolate.obj: $(MODULE_DIR)/config/consistent-float.rsp

# The original parser diagnostic protects its local message buffer with /GS.

# The original condition-bit and top-level parsers carry stack-security cookies.

# Retain the shared scan calls without changing small-wrapper inlining.
# this /Ob1 boundary is retired; the module builds the same bytes without it.

# The cvar string and setter buffers carry the original /GS cookies.

# Hint-string lookup and construction protect their local character buffers.

# Both original parser diagnostic buffers carry /GS cookies.

# The original info-string functions protect their stack buffers with /GS.

# Default-extension construction protects its local path buffer with /GS.

# The HUD enum diagnostic protects its local message buffer with /GS.

# The original command argument and client-name buffers carry /GS cookies.

# g_scr_mover is C. It was /TP for the C++ float sqrt overload in
# ScriptMover_SetupMoveSpeed; the root is spelled in C.

# Retail places VP_DebugPathSegment's three uninitialized function-local
# statics after every explicit-zero object (0x2010ed50, reverse declaration
# order), as only the C++ front end does; the unit's other bodies are unchanged.
$(BUILD_DIR)/src/server/game/g_vehicle_path.obj: UNIT_CL_FLAGS := /TP

# The player cvar and chat callbacks protect their local character buffers.

# The original connect and spawn bodies protect their local copies with /GS.

# C: explicit (float)sqrt((double)(float)x) and (float)fabs((double)x)
# in g_active.c reproduce StuckInClient as the C++ float overloads did.

# The original userinfo body protects its two local name buffers.

# The original frame loop protects its local notification-marker array.

# The original hit-location parser protects its local file buffer with /GS.

# The client-field icon getters protect their local configstring buffers.

# The original item configstring and game diagnostic buffers carry /GS cookies.

# Both retained display cleanup bodies have original stack cookies.

# The original weapon loader retains both allocation calls.
# this /Ob1 boundary is retired; the module builds the same bytes without it.

# The original vehicle file loader protects its local buffers with /GS.

# The original use-trigger initializer protects its hintstring buffer with /GS.

# The former server_main.c, vehicle_slide_move.c and script_getangledelta.c
# /Op units are `#pragma optimize("p", on)` around their functions in g_main.c,
# g_syscalls.c, g_scr_vehicle.c and g_scr_main.c (inlined player-size
# assignments, vehicle slide locals, script angle result).

# The distance helpers retain their binary32 local stores when LTCG inlines them.
$(BUILD_DIR)/src/math/q_math.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/q_math.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp

# The box-distance body stores its deltas, squares and accumulated sum as floats.
$(BUILD_DIR)/src/math/box_distance.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/box_distance.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp

# These rounding and rotation bodies retain their declared float/double stores.
$(BUILD_DIR)/src/math/q_rint.obj $(BUILD_DIR)/src/math/round_float.obj $(BUILD_DIR)/src/math/vector_rotate_angles.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/q_rint.obj $(BUILD_DIR)/src/math/round_float.obj $(BUILD_DIR)/src/math/vector_rotate_angles.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp

# Bounds, colors and epsilon comparisons retain their assigned float values.
$(BUILD_DIR)/src/math/radius_from_bounds.obj $(BUILD_DIR)/src/math/color_math.obj $(BUILD_DIR)/src/math/vector_compare_epsilon.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/radius_from_bounds.obj $(BUILD_DIR)/src/math/color_math.obj $(BUILD_DIR)/src/math/vector_compare_epsilon.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp

# Quaternion trace/yaw retains binary32 locals and uses CRT trigonometric intrinsics.
$(BUILD_DIR)/src/math/quaternion_trace.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/quaternion_trace.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp

# Axis-quaternion arguments retain their binary32 homes when inlined into DObj updates.
$(BUILD_DIR)/src/math/axis_quaternion.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/axis_quaternion.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp

# The angle-subtraction loops round their accumulator to binary32 each pass.
$(BUILD_DIR)/src/math/angle_subtract.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_subtract.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp

# The path-update body retains all three calls to the float angle interpolator.
# Keep this candidate call boundary separate from the inlined three-lane wrapper.
$(BUILD_DIR)/src/math/lerp_angle.obj: $(MODULE_DIR)/config/consistent-float.rsp $(MODULE_DIR)/config/call-boundaries.rsp
$(BUILD_DIR)/src/math/lerp_angle.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp @$(MODULE_DIR)/config/call-boundaries.rsp

# The random-range helper stores both its scaled integer and final float result.
$(BUILD_DIR)/src/math/q_shared_random.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/q_shared_random.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp

# The angle conversion and wrap functions preserve binary32 assignment boundaries.
$(BUILD_DIR)/src/math/angle_normalization.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_normalization.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp

# Player-angle locals and BAMS integer conversions retain their binary32 stores.
$(BUILD_DIR)/src/bg/bg_player_angles.obj $(BUILD_DIR)/src/math/angle_mod.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_player_angles.obj $(BUILD_DIR)/src/math/angle_mod.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp

# Candidate controller setting: retain target locals as binary32.
$(BUILD_DIR)/src/bg/bg_player_controllers.obj: $(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/bg/bg_player_controllers.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp

# The compact inverse transform stores its translation differences as binary32
# and remains a call in VEH_UpdateClient.
$(BUILD_DIR)/src/math/matrix_transform_vector43_equals.obj: $(MODULE_DIR)/config/consistent-float.rsp $(MODULE_DIR)/config/call-boundaries.rsp
$(BUILD_DIR)/src/math/matrix_transform_vector43_equals.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp @$(MODULE_DIR)/config/call-boundaries.rsp
