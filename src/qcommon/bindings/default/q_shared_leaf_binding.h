#ifndef QCOMMON_Q_SHARED_LEAF_BINDING_H
#define QCOMMON_Q_SHARED_LEAF_BINDING_H

/* Shared leaf bodies a module retains out of line. The engine keeps Q_fabs
 * (q_float_primitives.c) and FloatAsInt (q_bits.c); a module binding that
 * clears a flag omits that body because its retail image has none. */
#define Q_SHARED_LEAF_Q_FABS 1
#ifndef Q_SHARED_LEAF_FLOAT_AS_INT
#define Q_SHARED_LEAF_FLOAT_AS_INT 1
#endif

#endif
