#include "bg_animation.h"

#include "math/q_math.h"

#include <stdint.h>


/*
 * The Windows cgame/game bodies are instruction-identical after relocated
 * constants are normalized:
 *
 *   BG_LerpAngles  0x300055b0 / 0x200053e0
 *   BG_LerpOffset  0x30005670 / 0x200054a0
 *
 * Supporting Mac cgame/game retain both canonical names with equal sizes and
 * call graphs. Linux game retains BG_LerpAngles at RVA 0x0001f107 and
 * BG_LerpOffset at RVA 0x0001f1e7. The latter contains a genuine malformed
 * Q_rsqrt call/return ABI, so BG_LerpOffset has whole-function platform bodies.
 */

void BG_LerpAngles(const vec3_t target, float maxStep, vec3_t current)
{
    int32_t lane;

    for (lane = 0; lane < 3; ++lane) {
        const float delta = target[lane] - current[lane];

        if (delta > maxStep) {
            current[lane] += maxStep;
        } else if (delta < -maxStep) {
            current[lane] -= maxStep;
        } else {
            current[lane] = target[lane];
        }
    }
}

void BG_LerpOffset(const vec3_t target, float scale, vec3_t current)
{
    vec3_t delta;
    float lengthSquared;
    float factor;

    delta[0] = target[0] - current[0];
    delta[1] = target[1] - current[1];
    delta[2] = target[2] - current[2];
    lengthSquared = delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2];
    if (lengthSquared == 0.0f) {
        return;
    }

    factor = Q_rsqrt(lengthSquared) * scale;
    if (factor < 1.0f) {
        current[0] += delta[0] * factor;
        current[1] += delta[1] * factor;
        current[2] += delta[2] * factor;
    } else {
        current[0] = target[0];
        current[1] = target[1];
        current[2] = target[2];
    }
}
