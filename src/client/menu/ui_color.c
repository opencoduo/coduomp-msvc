#include "ui_runtime.h"

/*
 * Q3 ui_shared.c LerpColor body: c = a + t * (b - a), clamped to
 * [0, 1]. The original Windows bodies are instruction-identical:
 * uo_cgame_mp_x86.dll 0x30050110 and uo_ui_mp_x86.dll 0x40011c30. Each lane
 * compares the live x87 sum after its binary32 store.
 */
void LerpColor(vec4_t a, vec4_t b, vec4_t c, float t)
{
    int i;

    // lerp and clamp each component
    for (i = 0; i < 4; i++) {
        c[i] = a[i] + t * (b[i] - a[i]);
        if (c[i] < 0) {
            c[i] = 0;
        } else if (c[i] > 1.0) {
            c[i] = 1.0;
        }
    }
}
