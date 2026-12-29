// Source: uo_cgame_mp_x86.dll 0x300063e0..0x3000654f
//
// ConstrainVectorTowardForward (role name; exact CoD symbol unresolved). LTCG
// passes forwardDir in EDI, reference in ECX and out in EBX. Uses (0,0,1) as the
// forward axis unless forwardDir has length >= 1 (double 1.0 compare), starts from
// the normalized negated reference, and steps it by half the forward axis,
// renormalizing, until its dot with the forward axis reaches 0.3 (0.7 when
// forwardDir points more than 0.8 up).

#include "client/cgame/client_recovered.h"
#include "math/vector_macros.h"

#include <math.h>

#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

void ConstrainVectorTowardForward(const vec3_t forwardDir,
                                  const vec3_t reference,
                                  vec3_t out)
{
    vec3_t v;
    vec3_t forward;
    float minDot;
    float length;

    minDot = 0.3f;
    length = sqrt(forwardDir[0] * forwardDir[0] + forwardDir[1] * forwardDir[1] + forwardDir[2] * forwardDir[2]);
    if (length < 1.0)
        VectorSet(forward, 0.0f, 0.0f, 1.0f);
    else
        VectorCopy(forwardDir, forward);

    v[0] = -reference[0];
    v[1] = -reference[1];
    v[2] = -reference[2];
    VectorNormalize(v);

    if (forwardDir[2] > 0.8f)
        minDot = 0.7f;

    while (v[0] * forward[0] + v[1] * forward[1] + v[2] * forward[2] < minDot) {
        VectorMA(v, 0.5f, forward, v);
        VectorNormalize(v);
    }

    VectorCopy(v, out);
}
