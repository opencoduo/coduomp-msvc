#ifndef CODUO_COLLISION_GEOMETRY_H
#define CODUO_COLLISION_GEOMETRY_H

#include "qcommon/q_vector_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void CM_ProjectPointOntoLine(const vec3_t point, const vec3_t linePoint,
                             const vec3_t lineDirection, vec3_t projected);
float CM_DistanceSquaredPointToSegment(const vec3_t point,
                                             const vec3_t start,
                                             const vec3_t end,
                                             const vec3_t direction);
long double CM_DistanceSquared(const vec3_t start, const vec3_t end);
float CM_FastSqrt(float number);
void CreateRotationMatrix(const vec3_t angles, vec3_t matrix[3]);
void RotatePoint(vec3_t point, vec3_t matrix[3]);
void TransposeMatrix(vec3_t matrix[3], vec3_t transpose[3]);

#ifdef __cplusplus
}
#endif

#endif
