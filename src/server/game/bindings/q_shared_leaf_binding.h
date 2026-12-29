#ifndef GAME_Q_SHARED_LEAF_BINDING_H
#define GAME_Q_SHARED_LEAF_BINDING_H

/* Retail game has no FloatAsInt body and nothing in the module calls it. Q_fabs stays: game callers inline it, and its one retail body is the
 * PM_FloatAbs twin at 0x7fe0 (an open duplicate). */
#define Q_SHARED_LEAF_Q_FABS 1
#define Q_SHARED_LEAF_FLOAT_AS_INT 0

#endif
