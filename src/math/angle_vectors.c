#include "q_math.h"


#include <stddef.h>
#include <stdint.h>
#include <string.h>


/*
 * YawVectors immediately follows AngleVectors in all six images.  The four
 * Windows bodies are byte-identical apart from the relocated pi/180 constant:
 *
 *   CoDUOMP.exe                 0x00432200
 *   uo_cgame_mp_x86.dll        0x3004a360
 *   uo_ui_mp_x86.dll           0x40002330
 *   uo_game_mp_x86.dll         0x200173b0
 *
 * The cgame/UI reconstruction's YawToPerpVectors name and output-first source
 * signature were artifacts of recovering the compiler's register allocation;
 * the Linux YawVectors symbol and the engine/game source identity establish
 * the canonical source contract.  Linux coduo_lnxded 0x0806763f and
 * game.mp.uo.i386.so RVA 0x0003b201 use a binary64 pi/180 constant and toggle
 * the stored cosine sign bit with integer XOR.  Windows uses the binary32
 * constant and x87 FCHS.  The complete platform bodies retain those genuine
 * source-level differences.
 */
void YawVectors(float yaw, vec3_t forward, vec3_t right)
{
    float radians;
    float sine;
    float cosine;

    radians = yaw * 0.017453292f;
    BG_SinCos(radians, &sine, &cosine);

    if (forward != NULL) {
        forward[0] = cosine;
        forward[1] = sine;
        forward[2] = 0.0f;
    }
    if (right != NULL) {
        right[0] = sine;
        right[1] = -cosine;
        right[2] = 0.0f;
    }
}
#ifndef Q_UNIT_PIECES
#include "math/yaw_to_axis.c"
#endif

#ifndef Q_UNIT_PIECES
#include "math/angle_vectors_2.c"
#endif

