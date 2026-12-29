#include "q_math.h"

#include <math.h>

#pragma intrinsic(atan2)

#define Q_DIRECTION_PI 3.1415927410125732
#define Q_DIRECTION_DEGREES(y, x, scale) (atan2((double)(y), (double)(x)) * (scale) / Q_DIRECTION_PI)
#define Q_DIRECTION_WRAP(value) ((value) + 360.0f)

/* Windows game RVA 0x16e30; the conversion bank is described in direction_angles.c. */
float vectoyaw(const vec3_t direction)
{
    float yaw;

    if (direction[1] == 0.0f && direction[0] == 0.0f) {
        yaw = 0.0f;
    } else {
        yaw = Q_DIRECTION_DEGREES(direction[1], direction[0], 180.0);
        if (yaw < 0.0f) {
            yaw = Q_DIRECTION_WRAP(yaw);
        }
    }
    return yaw;
}
