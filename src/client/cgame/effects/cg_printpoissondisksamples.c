#include "../client_recovered.h"

// Source: uo_cgame_mp_x86.dll 0x3003b5f0..0x3003b66f

enum {
    POISSON_SAMPLE_TABLE_COUNT = 128
};

/*
 * The helper at 0x3003b510 receives the previous pair in EDI, the output pair
 * in ESI, and a stack float with bits 0x3f000000. Its CG_PoissonDiskSample
 * declaration is centralized in client_recovered.h. The starting pair is the
 * first two components of vec3_origin, and the print format is the source
 * literal at 0x3007a418.
 */

void CG_PrintPoissonDiskSamples(void)
{
    vec2_t table[POISSON_SAMPLE_TABLE_COUNT];
    int i;

    CG_PoissonDiskSample(vec3_origin, table[0], 0.5f);

    for (i = 1; i < POISSON_SAMPLE_TABLE_COUNT; i++) {
        CG_PoissonDiskSample(table[i - 1], table[i], 0.5f);
    }

    for (i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
        Com_Printf("\t{%f, %f},\n", (double)table[i][0], (double)table[i][1]);
    }
}
