#include "vector_math.h"

#include "reference_client_crt.h"

#include <stdint.h>
#include <stdlib.h>

enum {
    COM_NOISE_TABLE_SIZE = 256,
    COM_NOISE_TABLE_MASK = COM_NOISE_TABLE_SIZE - 1,
    COM_NOISE_RANDOM_SEED = 1001,
    COM_NOISE_CRT_RANDOM_MAX = 32767
};

/* Original Windows storage: 0x0388c038 and 0x0388c438. Only Com_NoiseInit
 * writes these tables and only GetNoiseValue reads them. Their relative order
 * differs in the same-module Mac executable, so source ownership is more
 * accurate than preserving either linker's address order. */
/* Quake 3 tr_noise.c file statics (region 1: s_noise_perm 0x0388c038, s_noise_table 0x0388c438; the Quake 3
 * names give retail's key order). */
static int32_t s_noise_perm[COM_NOISE_TABLE_SIZE];
static float s_noise_table[COM_NOISE_TABLE_SIZE];

/* Source: CoDUOMP.exe 0x0050e780..0x0050e7c3.
 * Name: exact same-module Mac symbol GetNoiseValue. Windows retains this
 * standalone body and also inlines all eight calls into Com_NoiseGet4f. Both
 * forms prove the t/z/y/x permutation nesting and a 255 mask at every access. */
static float GetNoiseValue(int32_t x, int32_t y, int32_t z, int32_t t)
{
    const int32_t tHash =
        s_noise_perm[t & COM_NOISE_TABLE_MASK];
    const int32_t zHash =
        s_noise_perm[(z + tHash) & COM_NOISE_TABLE_MASK];
    const int32_t yHash =
        s_noise_perm[(y + zHash) & COM_NOISE_TABLE_MASK];
    const int32_t valueIndex =
        s_noise_perm[(x + yHash) & COM_NOISE_TABLE_MASK];

    return s_noise_table[valueIndex];
}

/* Source: CoDUOMP.exe 0x0050e7d0..0x0050e82c.
 * Name: exact same-module Mac symbol Com_NoiseInit. The routine seeds the
 * Windows-domain provider with 1001 and consumes exactly two values per table
 * entry. The explicit random scale is the exact Windows float at
 * 0x005b9b90; mathematically it is 1.0f / 32767.0f. */
void Com_NoiseInit(void)
{
    const float randomScale = 3.0518509447574615e-05f;
    int32_t index;

    coduo_crt_srand(COM_NOISE_RANDOM_SEED);
    for (index = 0; index < COM_NOISE_TABLE_SIZE; ++index) {
        s_noise_table[index] = 2.0 * (coduo_crt_rand() * randomScale) - 1.0;
        s_noise_perm[index] = (uint8_t)(coduo_crt_rand() * COM_NOISE_TABLE_SIZE / (COM_NOISE_CRT_RANDOM_MAX + 1));
    }
}

/* Source: CoDUOMP.exe 0x0050e830..0x0050ead4.
 * Name and source-level GetNoiseValue calls: exact same-module Mac symbols.
 * Windows proves the same eight lattice samples per t slice and the x, then y,
 * then z, then t linear-interpolation order. FastFloor reproduces the exact
 * 0x3fdfffffff000000 x87 floor bias used for all four coordinates. The spatial
 * interpolation stays live until each time slice is stored at 0x0050eaa7;
 * the final time interpolation returns without a binary32 store, and both
 * renderer consumers continue arithmetic on that retained result. */
#define LERP(a, b, w) ((a) * (1.0f - (w)) + (b) * (w))

long double Com_NoiseGet4f(float x, float y, float z, float t)
{
    int i;
    int ix, iy, iz, it;
    float fx, fy, fz, ft;
    float front[4], back[4];
    float fvalue, bvalue, value[2], finalvalue;

    /* Quake 3 R_NoiseGet4f shape: retail keeps the four front samples on the
     * x87 stack, stores the four back samples (0x0050e9d7..0x0050ea32) and
     * stores each time slice (0x0050eaa7). */
    ix = FastFloor(x);
    fx = x - ix;
    iy = FastFloor(y);
    fy = y - iy;
    iz = FastFloor(z);
    fz = z - iz;
    it = FastFloor(t);
    ft = t - it;

    for (i = 0; i < 2; i++) {
        front[0] = GetNoiseValue(ix, iy, iz, it + i);
        front[1] = GetNoiseValue(ix + 1, iy, iz, it + i);
        front[2] = GetNoiseValue(ix, iy + 1, iz, it + i);
        front[3] = GetNoiseValue(ix + 1, iy + 1, iz, it + i);

        back[0] = GetNoiseValue(ix, iy, iz + 1, it + i);
        back[1] = GetNoiseValue(ix + 1, iy, iz + 1, it + i);
        back[2] = GetNoiseValue(ix, iy + 1, iz + 1, it + i);
        back[3] = GetNoiseValue(ix + 1, iy + 1, iz + 1, it + i);

        /* Mac 0xe4118..0xe4128 weights the y level as fy * lerp and
         * (1 - fy) * lerp; the x, z and t levels keep value * weight. */
        fvalue = (1.0f - fy) * LERP(front[0], front[1], fx) + fy * LERP(front[2], front[3], fx);
        bvalue = (1.0f - fy) * LERP(back[0], back[1], fx) + fy * LERP(back[2], back[3], fx);

        value[i] = LERP(fvalue, bvalue, fz);
    }

    finalvalue = LERP(value[0], value[1], ft);

    return finalvalue;
}
