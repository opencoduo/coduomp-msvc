#include "q_math.h"


/*
 * Complete axis-to-Euler conversion bank.  The three Windows instruction
 * streams are identical across all four authoritative images after accounting
 * only for relocated calls and constants:
 *
 *                         AxisToAngles  Axis4ToAngles AxisToSignedAngles
 *   CoDUOMP.exe           0x00434140    0x00434290    0x004343e0
 *   uo_cgame_mp_x86.dll  0x3004c2a0    0x3004c3f0    0x3004c540
 *   uo_ui_mp_x86.dll     0x400042b0    0x40004400    0x40004550
 *   uo_game_mp_x86.dll   0x200192f0    0x20019440    0x20019590
 *
 * The former cgame/UI CG_ProjectTagToScreen2D and
 * CG_ProjectTagToScreen2D_Raw reconstructions were naming artifacts: their
 * complete bodies and adjoining bank positions prove that they are
 * Axis4ToAngles and AxisToSignedAngles respectively.
 *
 * Linux game exports the same bank at RVAs 0x0003e350, 0x0003e4c8, and
 * 0x0003e640.  The engine retains the same data dependencies at 0x0806a544,
 * 0x0806a6a4, and 0x0806a804.  Windows loads binary32 pi and 180; Linux loads
 * binary64 pi and 180.  That constant-width difference is the sole
 * source-level platform variant here.  Reordered commutative add operands,
 * FCHS versus a sign-bit XOR, and memory-zero versus FLDZ comparisons are
 * compiler realizations of the same source operations and do not require
 * separate function bodies.
 */


/* Retain the two binary32 divisor reads, the returned pitch's float store,
 * and the selected adjustment's float home under ordinary optimization.
 * These accesses constrain the reference output; the original declarations
 * and constant-unit boundary remain unproven. */
#ifdef AXIS_ANGLE_POOLED_LITERALS
/* A module whose retail Axis4ToAngles reads pooled literals (ui: fmul
 * [__real@40490fdb], fdiv [__real@43340000]) and carries no named axis
 * constants defines this. */
#define AXIS_ANGLE_PI 3.14159265358979323846f
#define AXIS_ANGLE_HALF_CIRCLE 180.0f
#else
extern const float axisAnglePi;
extern const float axisAngleHalfCircle;
#define AXIS_ANGLE_PI axisAnglePi
#define AXIS_ANGLE_HALF_CIRCLE (*(const volatile float *)&axisAngleHalfCircle)
#endif

void AxisToAngles(const axis_t axis, vec3_t angles)
{
    float sine, cosine;
    float planar, roll, angle;
    vec3_t right;

    vectoangles(axis[0], angles);
    right[0] = axis[1][0];
    right[1] = axis[1][1];
    right[2] = axis[1][2];
    angle = (-angles[1]) * AXIS_ANGLE_PI / AXIS_ANGLE_HALF_CIRCLE;
    BG_SinCos(angle, &sine, &cosine);
    planar = cosine * right[0] - sine * right[1];
    right[1] = cosine * right[1] + sine * right[0];
    angle = (-angles[0]) * AXIS_ANGLE_PI / AXIS_ANGLE_HALF_CIRCLE;
    BG_SinCos(angle, &sine, &cosine);
    right[0] = planar * cosine + sine * right[2];
    right[2] = cosine * right[2] - planar * sine;
    *(volatile float *)&roll = vectosignedpitch(right);

    if (right[1] < 0.0f) {
        volatile float adjustment = 180.0f;
        if (!(roll < 0.0f)) adjustment = -180.0f;
        angles[2] = adjustment + roll;
    } else {
        angles[2] = -roll;
    }
}

void Axis4ToAngles(const DObjSkelMat *matrix, vec3_t angles)
{
    float sine, cosine;
    float planar, roll, angle;
    vec3_t right;

    vectoangles(matrix->axis[0], angles);
    right[0] = matrix->axis[1][0];
    right[1] = matrix->axis[1][1];
    right[2] = matrix->axis[1][2];
    angle = (-angles[1]) * AXIS_ANGLE_PI / AXIS_ANGLE_HALF_CIRCLE;
    BG_SinCos(angle, &sine, &cosine);
    planar = cosine * right[0] - sine * right[1];
    right[1] = cosine * right[1] + sine * right[0];
    angle = (-angles[0]) * AXIS_ANGLE_PI / AXIS_ANGLE_HALF_CIRCLE;
    BG_SinCos(angle, &sine, &cosine);
    right[0] = planar * cosine + sine * right[2];
    right[2] = cosine * right[2] - planar * sine;
    *(volatile float *)&roll = vectosignedpitch(right);

    if (right[1] < 0.0f) {
        volatile float adjustment = 180.0f;
        if (!(roll < 0.0f)) adjustment = -180.0f;
        angles[2] = adjustment + roll;
    } else {
        angles[2] = -roll;
    }
}

void AxisToSignedAngles(const axis_t axis, vec3_t angles)
{
    float sine, cosine;
    float planar, roll, angle;
    vec3_t right;

    vectosignedangles(axis[0], angles);
    right[0] = axis[1][0];
    right[1] = axis[1][1];
    right[2] = axis[1][2];
    angle = (-angles[1]) * AXIS_ANGLE_PI / AXIS_ANGLE_HALF_CIRCLE;
    BG_SinCos(angle, &sine, &cosine);
    planar = cosine * right[0] - sine * right[1];
    right[1] = cosine * right[1] + sine * right[0];
    angle = (-angles[0]) * AXIS_ANGLE_PI / AXIS_ANGLE_HALF_CIRCLE;
    BG_SinCos(angle, &sine, &cosine);
    right[0] = planar * cosine + sine * right[2];
    right[2] = cosine * right[2] - planar * sine;
    *(volatile float *)&roll = vectosignedpitch(right);

    if (right[1] < 0.0f) {
        volatile float adjustment = 180.0f;
        if (!(roll < 0.0f)) adjustment = -180.0f;
        angles[2] = adjustment + roll;
    } else {
        angles[2] = -roll;
    }
}
