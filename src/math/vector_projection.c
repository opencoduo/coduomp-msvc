#include "q_math.h"


#include <stdint.h>
#include <string.h>


/*
 * The six CrossProductUp bodies implement the same ordered mapping:
 *
 *   CoDUOMP.exe                 0x00431580
 *   uo_cgame_mp_x86.dll        0x300496e0
 *   uo_ui_mp_x86.dll           0x400016b0
 *   uo_game_mp_x86.dll         0x20016730
 *   coduo_lnxded               0x08066725
 *   game.mp.uo.i386.so         0x0003a193
 *
 * The Linux game symbol supplies the canonical name.  The former
 * PerpendicularVector2D spelling described the same operation under an
 * unproved local name.  Dword copies preserve the first read before output
 * overlap and retain the input payload bits for the copied lane.
 */
void CrossProductUp(const vec3_t input, vec3_t output)
{
    uint32_t component;

    memcpy(&component, &input[1], sizeof(component));
    memcpy(&output[0], &component, sizeof(component));
    output[1] = -input[0];
    component = 0;
    memcpy(&output[2], &component, sizeof(component));
}
#ifndef Q_UNIT_PIECES
#include "math/get_perpendicular_view_vector.c"
#endif

