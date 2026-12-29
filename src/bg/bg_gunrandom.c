#include "bg_bullet.h"
#include "reference_crt.h"
#include "math/q_math.h"

#define GUNRANDOM_SAMPLE_RANGE 32768.0f
#define GUNRANDOM_TURN_DEGREES 360.0f
#define GUNRANDOM_PI 3.1415927f
#define GUNRANDOM_HALF_TURN_DEGREES 180.0f

/* Windows game RVA 0x162c0: two rand samples, a float angle/radius,
 * inlined BG_SinCos and two float output products. */
void gunrandom(float *x, float *y)
{
    const float angleSample = (float)rand();
    float angleDegrees;
    float radiusSample;
    float radius;
    float sine;
    float cosine;

    angleDegrees = (angleSample / GUNRANDOM_SAMPLE_RANGE) * GUNRANDOM_TURN_DEGREES;
    radiusSample = (float)rand();
    radius = radiusSample / GUNRANDOM_SAMPLE_RANGE;
    BG_SinCos((angleDegrees * GUNRANDOM_PI) / GUNRANDOM_HALF_TURN_DEGREES, &sine, &cosine);
    *x = cosine * radius;
    *y = sine * radius;
}
