// Source: uo_cgame_mp_x86.dll 0x30027ad0..0x30027d0b
//
// CG_FlameDropDrip — spawn a fresh flame chunk
// derived from `parent`, clone the parent's render/physics state into it while
// preserving the new node's own list links, apply a small random jitter to the
// chunk's drift direction and renormalize it, then seed the new chunk's size,
// life span, and per-frame rate scalars from the two float parameters.
//
// The behavior proves cgame flame-chunk work: it calls
// CG_SpawnFlameChunk (0x30025600) to pop a pool node, clones a flameChunk_t
// (0x54 dwords == 336 bytes == sizeof(flameChunk_t)), VectorNormalize()s the
// chunk's drift direction (field_88..field_90), and calls CG_FlameGetSizeRate
// (0x30023b70). The Mac cgame symbol CG_FlameDropDrip has the identical three
// named direct callees, resolving the source name.
//
// ABI (cdecl, proven from the frame): plain SUB ESP frame + PUSHes, plain RET
// (no immediate), caller cleans. Three stack args at the original call frame:
//   parent  = [origEsp+4]   (loaded into EBP)
//   a       = [origEsp+8]   ([esp+0x170] after the prologue) — a float
//   b       = [origEsp+0xc] ([esp+0x174] after the prologue) — a float
// Returns the new flameChunk_t* in EAX (MOV EAX,EBX at 0x30027cd1), or NULL on
// the spawn-failure path (XOR EAX,EAX at 0x30027d01). The shared decl previously
// modeled this as `void`; the machine code proves a flameChunk_t* return.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"


#include <stdlib.h>

/* .rdata operands: 0x3007bcec 0.0f, 0x3007be0c 0.6f, 0x3007bec0 1/32768,
 * 0x3007bce0 1.0f, 0x3007be6c 0.05f, 0x3007bebc 290.0f, 0x3007bcf0 0.0
 * (double), 0x3007beb8 1.4f, 0x3007bdf8 3.0 (double), 0x3007beb0 1/3
 * (double), 0x3007bea8 25.0 (double). */
#define FLAME_DRIP_KIND 3
#define FLAME_DRIP_EMIT_COUNTER_RESET -1
#define FLAME_DRIP_SPEED_DECAY 0.6f
#define FLAME_DRIP_JITTER 0.05f
#define FLAME_DRIP_ALPHA 0.08f
#define FLAME_DRIP_SIZE_MAX 290
#define FLAME_DRIP_LIFE_BIAS 1.4f
#define FLAME_DRIP_MIN_SIZE 3.0
#define FLAME_DRIP_LIFE_SCALE 25.0
#define FLAME_DRIP_LIFE_DIVISOR 3.0
/* The drip's size target occupies the dual-role dword at +0x5c. */
#define CG_FLAME_SIZE_MAX(f) (*(float *)&(f)->startSpeedBits)

flameChunk_t *CG_FlameDropDrip(flameChunk_t *parent, float a, float b)
{
    flameChunk_t *chunk;
    flameChunk_t backup;

    chunk = CG_SpawnFlameChunk(NULL);
    if (chunk) {
        /* Clone the parent but keep the new node's own list links (statement
         * order as the Mac body stores them; it sets retail's store schedule). */
        backup = *chunk;
        *chunk = *parent;
        chunk->kind = FLAME_DRIP_KIND;
        chunk->emitCounter = FLAME_DRIP_EMIT_COUNTER_RESET;
        chunk->parent = backup.parent;
        chunk->next = backup.next;
        chunk->listNext = backup.listNext;
        chunk->prev = backup.prev;
        chunk->listPrev = backup.listPrev;

        if (b > 0) {
            chunk->driftSpeed *= FLAME_DRIP_SPEED_DECAY;
        } else {
            chunk->driftSpeed = 0;
        }

        chunk->driftDir[0] += (2.0f * ((float)rand() / 32768.0f) - 1.0f) * FLAME_DRIP_JITTER;
        chunk->driftDir[1] += (2.0f * ((float)rand() / 32768.0f) - 1.0f) * FLAME_DRIP_JITTER;
        chunk->driftDir[2] += (2.0f * ((float)rand() / 32768.0f) - 1.0f) * FLAME_DRIP_JITTER;
        VectorNormalize(chunk->driftDir);

        chunk->expansionRate = b;
        chunk->radius = a;
        chunk->alpha = FLAME_DRIP_ALPHA;
        CG_FLAME_SIZE_MAX(chunk) = a * 2 < FLAME_DRIP_SIZE_MAX ? a * 2 : FLAME_DRIP_SIZE_MAX;
        chunk->sizeRate = CG_FlameGetSizeRate(parent);
        chunk->lifeStartTime2 = 0;
        chunk->spawnTime = cg_flameTime;
        chunk->endTime = (2.0f * ((float)rand() / 32768.0f) + FLAME_DRIP_LIFE_BIAS) * (parent->endTime - parent->spawnTime) + chunk->spawnTime;
        chunk->lifeRate = FLAME_DRIP_LIFE_SCALE * ((a > FLAME_DRIP_MIN_SIZE ? a : FLAME_DRIP_MIN_SIZE) / FLAME_DRIP_LIFE_DIVISOR) / (chunk->endTime - chunk->spawnTime);
        chunk->lifeStartTime = (float)rand() / 32768.0f * (chunk->endTime - chunk->spawnTime) * chunk->lifeRate + cg_flameTime;
        return chunk;
    }
    return NULL;
}
