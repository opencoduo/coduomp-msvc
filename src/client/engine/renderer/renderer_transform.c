#include "backend.h"

#include <math.h>

#include "gl_state.h"

/* Source: CoDUOMP.exe 0x004e3aa0..0x004e3b03.
 * Evidence: original PE instructions promoted to.
 * Provisional name: this is the inverse-direction companion to
 * R_LocalNormalToWorld. The three outputs are the world vector dotted with
 * the three current-orientation axes. Each complete dot product remains in
 * x87 until its destination float store. */
void R_WorldNormalToLocal(const vec3_t world, vec3_t local)
{
    local[0] = world[0] * tr.orientation.axis[0][0] +
               world[1] * tr.orientation.axis[0][1] +
               world[2] * tr.orientation.axis[0][2];
    local[1] = world[0] * tr.orientation.axis[1][0] +
               world[1] * tr.orientation.axis[1][1] +
               world[2] * tr.orientation.axis[1][2];
    local[2] = world[0] * tr.orientation.axis[2][0] +
               world[1] * tr.orientation.axis[2][1] +
               world[2] * tr.orientation.axis[2][2];
}

/* Source: CoDUOMP.exe 0x004e3b10..0x004e3bff.
 * Name: same-module Mac symbol R_TransformModelToClip. The Windows caller at
 * 0x004e52a3 proves source/model/projection/eye/clip argument roles. Quake 3
 * loop form; MSVC's unrolled schedule gives retail's per-lane sum order. */
void R_TransformModelToClip(const vec3_t source,
                            const float modelMatrix[16],
                            const float projectionMatrix[16],
                            vec4_t eye, vec4_t clip)
{
    int32_t i;

    for (i = 0; i < 4; i++) {
        eye[i] = source[0] * modelMatrix[i + 0 * 4] +
                 source[1] * modelMatrix[i + 1 * 4] +
                 source[2] * modelMatrix[i + 2 * 4] +
                 1 * modelMatrix[i + 3 * 4];
    }

    for (i = 0; i < 4; i++) {
        clip[i] = eye[0] * projectionMatrix[i + 0 * 4] +
                  eye[1] * projectionMatrix[i + 1 * 4] +
                  eye[2] * projectionMatrix[i + 2 * 4] +
                  eye[3] * projectionMatrix[i + 3 * 4];
    }
}

/* Source: CoDUOMP.exe 0x004e3c00..0x004e3d03.
 * Name: same-module Mac symbol R_TransformHomogenousModelToClip. The caller at
 * 0x004eeec3 supplies a four-component source, unlike R_TransformModelToClip's
 * implicit homogeneous 1.0 component. */
void R_TransformHomogenousModelToClip(const vec4_t source,
                                      const float modelMatrix[16],
                                      const float projectionMatrix[16],
                                      vec4_t eye, vec4_t clip)
{
    int32_t i;

    for (i = 0; i < 4; i++) {
        eye[i] = source[0] * modelMatrix[i + 0 * 4] +
                 source[1] * modelMatrix[i + 1 * 4] +
                 source[2] * modelMatrix[i + 2 * 4] +
                 source[3] * modelMatrix[i + 3 * 4];
    }

    for (i = 0; i < 4; i++) {
        clip[i] = eye[0] * projectionMatrix[i + 0 * 4] +
                  eye[1] * projectionMatrix[i + 1 * 4] +
                  eye[2] * projectionMatrix[i + 2 * 4] +
                  eye[3] * projectionMatrix[i + 3 * 4];
    }
}

/* Source: CoDUOMP.exe 0x004e3d10..0x004e3d93.
 * Name: same-module Mac symbol R_TransformClipToWindow. The explicit float
 * stores before floor preserve the binary's sequence: calculate each window
 * coordinate as float, add the exact 0.5f constant, call double floor, then
 * store the result back as float. */
void R_TransformClipToWindow(const vec4_t clip,
                             const viewParms_t *viewParms,
                             vec4_t normalized, vec4_t window)
{
    normalized[0] = clip[0] / clip[3];
    normalized[1] = clip[1] / clip[3];
    normalized[2] = (clip[2] + clip[3]) / (clip[3] + clip[3]);

    window[0] = (normalized[0] + 1.0f) * viewParms->viewportWidth * 0.5f;
    window[1] = viewParms->viewportHeight * (normalized[1] + 1.0f) * 0.5f;
    window[2] = normalized[2];

    window[0] = (float)floor(window[0] + 0.5f);
    window[1] = (float)floor(window[1] + 0.5f);
}

/* Source: CoDUOMP.exe 0x004e3da0..0x004e3e41.
 * Name: same-module Mac symbol myGlMultMatrix. Each loop iteration consumes
 * one contiguous row from left and writes one row to product (Quake 3 form). */
void myGlMultMatrix(const float left[16], const float right[16],
                    float product[16])
{
    int32_t i;
    int32_t j;

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            product[i * 4 + j] = left[i * 4 + 0] * right[0 * 4 + j] +
                                 left[i * 4 + 1] * right[1 * 4 + j] +
                                 left[i * 4 + 2] * right[2 * 4 + j] +
                                 left[i * 4 + 3] * right[3 * 4 + j];
        }
    }
}
