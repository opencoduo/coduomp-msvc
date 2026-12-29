/* Retail cgame q_math translation unit: the module units in retail address order. */
/* Shared math and qcommon files include their retail-order pieces in place
 * unless the unit includes them itself. */
#define Q_UNIT_PIECES
#include "math/cg_sincos.c"
#pragma optimize("p", on)
#include "math/q_random.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "bg/bg_gunrandom.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/q_log2.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/q_math.c"
#pragma optimize("", on)
/* Source: uo_cgame_mp_x86.dll .rdata 0x30071f64..0x30072093, directly after
 * vec3_origin: the q_math colour table, as in game (movement.c) and ui
 * (common/q_math.c). Only red, green, yellow, magenta, cyan, medium cyan
 * (BG_CheckProneValid) and white (0x30072034, seven pushes) are referenced;
 * the rest are retained unreferenced, as in retail. Defined in the q_math unit
 * after vec3_origin, as Quake 3 q_math.c. */
const vec4_t colorBlack = { 0.0f, 0.0f, 0.0f, 1.0f };
const vec4_t colorRed = { 1.0f, 0.0f, 0.0f, 1.0f };
const vec4_t colorGreen = { 0.0f, 1.0f, 0.0f, 1.0f };
const vec4_t colorLtGreen = { 0.0f, 0.7f, 0.0f, 1.0f };
const vec4_t colorBlue = { 0.0f, 0.0f, 1.0f, 1.0f };
const vec4_t colorYellow = { 1.0f, 1.0f, 0.0f, 1.0f };
const vec4_t colorLtYellow = { 0.75f, 0.75f, 0.0f, 1.0f };
const vec4_t colorMdYellow = { 0.5f, 0.5f, 0.0f, 1.0f };
const vec4_t colorMagenta = { 1.0f, 0.0f, 1.0f, 1.0f };
const vec4_t colorCyan = { 0.0f, 1.0f, 1.0f, 1.0f };
const vec4_t colorLtCyan = { 0.0f, 0.75f, 0.75f, 1.0f };
const vec4_t colorMdCyan = { 0.0f, 0.5f, 0.5f, 1.0f };
const vec4_t colorDkCyan = { 0.0f, 0.25f, 0.25f, 1.0f };
const vec4_t colorWhite = { 1.0f, 1.0f, 1.0f, 1.0f };
const vec4_t colorLtGrey = { 0.75f, 0.75f, 0.75f, 1.0f };
const vec4_t colorMdGrey = { 0.5f, 0.5f, 0.5f, 1.0f };
const vec4_t colorDkGrey = { 0.25f, 0.25f, 0.25f, 1.0f };
const vec4_t colorOrange = { 1.0f, 0.7f, 0.0f, 1.0f };
const vec4_t colorLtOrange = { 0.75f, 0.525f, 0.0f, 1.0f };
#pragma optimize("p", on)
#include "math/clamp_char.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/byte_directions.c"
#pragma optimize("", on)
#include "client/cgame/common/parse_string_leaves.c"
#pragma optimize("p", on)
#include "math/dot_product.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_subtract.c"
#pragma optimize("", on)
#include "math/vector_copy.c"
#pragma optimize("p", on)
#include "math/vector_scale.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#define VECTOR_COMPARE_EPSILON_POOLED
#include "math/vector_compare_epsilon.c"
#undef VECTOR_COMPARE_EPSILON_POOLED
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_length.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_distance.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/cross_product.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_projection.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_normalize.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_normalization_geometry.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_normalize4d.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_inverse.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_max.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_rotation.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/make_normal_vectors.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_yaw.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/direction_angles.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/angle_vectors_2.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/angle_vectors.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/perpendicular_vector.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/get_perpendicular_view_vector.c"
#pragma optimize("", on)
#include "math/matrix_multiply.c"
#include "math/matrix_multiply34.c"
#include "math/matrix_multiply43.c"
#include "math/dobj_skel_matrix.c"
#pragma optimize("p", on)
#include "math/matrix_transpose.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/matrix_inverse.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/matrix_transform_vector.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/matrix_inverse44.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/matrix_transform_vector_2.c"
#pragma optimize("", on)
#include "math/matrix_transpose_transform_vector.c"
#include "math/matrix_transform_vector43.c"
#include "math/dobj_skel_matrix_transform_vector43.c"
#pragma optimize("p", on)
#include "math/matrix_transform_vector43_equals.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_angle_multiply.c"
#pragma optimize("", on)
#include "math/quat_multiply.c"
#pragma optimize("p", on)
#include "math/quat_inverse.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/convert_quat_to_mat.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/quaternion_trace.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/axis_quaternion.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/color_math.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/angle_mod.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/lerp_angle.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/angle_subtract.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/angle_normalization.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/angle_normalize180.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/angle_normalize360_accurate.c"
#pragma optimize("", on)
#include "math/angle_delta.c"
#pragma optimize("p", on)
#include "math/radius_from_bounds.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/clear_bounds.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/angles_to_axis.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/yaw_to_axis.c"
#pragma optimize("", on)
#define AXIS_ANGLE_POOLED_LITERALS
#pragma optimize("p", on)
#include "math/axis_to_angles.c"
#pragma optimize("", on)
#undef AXIS_ANGLE_POOLED_LITERALS
#pragma optimize("p", on)
#include "math/plane_from_points.c"
#pragma optimize("", on)
#include "math/set_plane_signbits.c"
#include "math/box_on_plane_side.c"
#pragma optimize("p", on)
#include "math/box_distance.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/normal_to_latlong.c"
#pragma optimize("", on)
#include "math/vector_lane_ops.c"
#pragma optimize("p", on)
#include "math/q_rint.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/color_normalize.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_rotate_angles.c"
#pragma optimize("", on)
#include "math/vector_polar.c"
#include "math/vector_snap.c"
#include "math/vector5_add.c"
#pragma optimize("p", on)
#include "math/round_float.c"
#pragma optimize("", on)
#include "math/pitch_for_yaw_on_normal.c"
#pragma optimize("p", on)
#include "math/q_shared_random.c"
#pragma optimize("", on)
