#include "q_math.h"



/*
 * QuatMultiply uses the original CoD convention: product = second * first,
 * where each quaternion is stored as [x, y, z, w]. The four Windows bodies
 * are byte-identical (124-byte SHA-256
 * 4d5d04a993fbe5b908c4fa32f885b3842f78a5a36741d396135100012005424e):
 *
 *   CoDUOMP.exe                 0x004335c0
 *   uo_cgame_mp_x86.dll        0x3004b720
 *   uo_ui_mp_x86.dll           0x400036f0
 *   uo_game_mp_x86.dll         0x20018770
 *
 * The Windows register allocation is ECX=first, EAX=second, EDX=product. The
 * corresponding G_DObjSetLocalTagInternal calls prove that order: Linux passes
 * (pitch, yaw) at RVA 0x00078d63, while Windows places pitch in ECX and yaw in
 * EAX at 0x20052702. This corrects the former cgame/UI reconstruction, which
 * had named EAX as the first formal operand and consequently reversed both the
 * recovered function convention and its callers.
 *
 * Linux coduo_lnxded 0x0806960c and game.mp.uo.i386.so RVA 0x0003d25f
 * retain the same mathematical product but use a different unspilled x87
 * addition order. Windows evaluates under PC=53; Linux evaluates under PC=64.
 * Each lane is stored to binary32 before the next begins, so output aliasing
 * either input remains observable. The supporting PowerPC executable, cgame,
 * and game bodies are instruction-identical and also compute second * first.
 */
void QuatMultiply(const vec4_t first, const vec4_t second, vec4_t product)
{
    product[0] = second[3] * first[0] + second[1] * first[2] + first[3] * second[0] - second[2] * first[1];
    product[1] = second[3] * first[1] - second[0] * first[2] + second[2] * first[0] + first[3] * second[1];
    product[2] = first[1] * second[0] + second[3] * first[2] - first[0] * second[1] + first[3] * second[2];
    product[3] = second[3] * first[3] - first[0] * second[0] - first[1] * second[1] - second[2] * first[2];
}
