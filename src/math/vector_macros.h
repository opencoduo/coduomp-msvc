#ifndef CODUO_VECTOR_MACROS_H
#define CODUO_VECTOR_MACROS_H

#define VectorSet(v, x, y, z) ((v)[0] = (x), (v)[1] = (y), (v)[2] = (z))
#define VectorCopy(a, b) VectorSet(b, (a)[0], (a)[1], (a)[2])

#endif
