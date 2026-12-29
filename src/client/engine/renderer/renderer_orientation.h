#ifndef CODUOMP_RENDERER_ORIENTATION_H
#define CODUOMP_RENDERER_ORIENTATION_H

#include "reference_static_assert.h"
#include <stddef.h>
#include <stdint.h>

#include "../q_shared.h"

/* Quake III's renderer-local orientationr_t is retained unchanged: the CoD
 * clients use the same origin/axis/viewOrigin/modelMatrix roles and extent. */
typedef struct orientationr_s {
    vec3_t origin;                          /* original +0x00 */
    vec3_t axis[3];                         /* original +0x0c */
    vec3_t viewOrigin;                      /* original +0x30 */
    float modelMatrix[16];                  /* original +0x3c */
} orientationr_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_orientation_h, __LINE__, __alignof(orientationr_t) == 4,
               "i386 renderer orientation alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_orientation_h, __LINE__, offsetof(orientationr_t, origin) == 0x00,
               "original renderer orientation origin offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_orientation_h, __LINE__, sizeof(((orientationr_t *)0)->origin) == 0x0c,
               "original renderer orientation origin extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_orientation_h, __LINE__, offsetof(orientationr_t, axis) == 0x0c,
               "original renderer orientation axis offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_orientation_h, __LINE__, sizeof(((orientationr_t *)0)->axis) == 0x24,
               "original renderer orientation axis extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_orientation_h, __LINE__, offsetof(orientationr_t, viewOrigin) == 0x30,
               "original renderer local-view-origin offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_orientation_h, __LINE__, sizeof(((orientationr_t *)0)->viewOrigin) == 0x0c,
               "original renderer local-view-origin extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_orientation_h, __LINE__, offsetof(orientationr_t, modelMatrix) == 0x3c,
               "original renderer model-matrix offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_orientation_h, __LINE__, sizeof(((orientationr_t *)0)->modelMatrix) == 0x40,
               "original renderer model-matrix extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_orientation_h, __LINE__, sizeof(orientationr_t) == 0x7c,
               "original renderer orientation extent");

#endif
