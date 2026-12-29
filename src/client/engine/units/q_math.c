/* Retail engine q_math translation unit (0x031020..0x0350f0), engine files and
 * file pieces in retail address order. Per-file units.mk /Op settings are pragmas here.
 * Shared math/qcommon files include their pieces in place unless Q_UNIT_PIECES is defined; a split
 * engine file compiles the piece its <FILE>_PIECE macro selects. */
#define Q_UNIT_PIECES
#define Q_SHARED_ENGINE_C_PIECE 1
#include "client/engine/q_shared_engine.c"
#undef Q_SHARED_ENGINE_C_PIECE
#include "math/bg_sincos.c"
#include "math/cg_sincos.c"
#pragma optimize("p", on)
#include "math/q_random.c"
#pragma optimize("", on)
#define VECTOR_MATH_C_PIECE 1
#include "client/engine/math/vector_math.c"
#undef VECTOR_MATH_C_PIECE
#pragma optimize("p", on)
#include "math/q_log2.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/q_math.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/clamp_char.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/byte_directions.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/dot_product.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_subtract.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/vector_copy.c"
#pragma optimize("", on)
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
#include "math/vector_rotation.c"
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
#pragma optimize("p", on)
#include "math/matrix_multiply34.c"
#pragma optimize("", on)
#include "math/matrix_multiply43.c"
#include "math/dobj_skel_matrix.c"
#pragma optimize("p", on)
#include "math/matrix_transpose.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/matrix_inverse.c"
#pragma optimize("", on)
#include "math/matrix_transform_vector.c"
#pragma optimize("p", on)
#include "math/matrix_inverse44.c"
#pragma optimize("", on)
#include "math/matrix_transform_vector_2.c"
#include "math/matrix_transpose_transform_vector.c"
#include "math/matrix_transform_vector43.c"
#pragma optimize("p", on)
#include "math/dobj_skel_matrix_transform_vector43.c"
#pragma optimize("", on)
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
#include "math/axis_quaternion.c"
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
#define Q_SHARED_ENGINE_C_PIECE 2
#include "client/engine/q_shared_engine.c"
#undef Q_SHARED_ENGINE_C_PIECE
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
/* Retail engine AxisToAngles/Axis4ToAngles/AxisToSignedAngles read pooled pi
 * and 180 (fmul [0x005b9ca8], fdiv [0x005b9c70]); the const .rdata block
 * holds no named axis constants after vec3_origin (0x0058ec58..0x0058ec68),
 * as game, cgame and ui. */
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
#include "math/box_distance.c"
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
#pragma optimize("p", on)
#include "math/pitch_for_yaw_on_normal.c"
#pragma optimize("", on)
#pragma optimize("p", on)
#include "math/q_shared_random.c"
#pragma optimize("", on)
