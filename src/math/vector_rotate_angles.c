#include "q_math.h"


#include <stdint.h>


/*
 * The four Windows VectorRotateAngles bodies are instruction-identical apart
 * from relocated constants and the sin/cos target:
 *
 *   CoDUOMP.exe                 0x00434c30
 *   uo_cgame_mp_x86.dll        0x3004cd90
 *   uo_ui_mp_x86.dll           0x40004da0
 *   uo_game_mp_x86.dll         0x20019de0
 *
 * Linux coduo_lnxded 0x0806af24 and game.mp.uo.i386.so RVA 0x0003ee0e
 * retain the same lane table, branch behavior, sin/cos call, binary32 stores,
 * and output.  There is one genuine source-level difference: Windows
 * multiplies by binary32 pi before dividing by binary64 180, whereas Linux
 * multiplies by binary64 pi. This reference retains the Windows calculation.
 */
void VectorRotateAngles(const vec3_t input, const vec3_t angles,
                        vec3_t output)
{
    vec3_t previous;
    vec3_t rotated;

    previous[0] = input[0];
    previous[1] = input[1];
    previous[2] = input[2];
    rotated[0] = previous[0];
    rotated[1] = previous[1];
    rotated[2] = previous[2];

    {
        int32_t componentPairs[3][2] = {
            {1, 2},
            {2, 0},
            {0, 1}
        };

        {
            int32_t axis = 0;
            for (; axis < 3; ++axis) {
                if (angles[axis] != 0.0f) {
                    double radians;
                    double cosine;
                    double sine;

                    radians = angles[axis] * 3.1415927410125732f / 180.0;
                    CG_SinCos(radians, &sine, &cosine);

                    {
                        const float *first = &previous[componentPairs[axis][0]];
                        const float *second = &previous[componentPairs[axis][1]];
                        rotated[componentPairs[axis][0]] = *first * cosine - *second * sine;
                        rotated[componentPairs[axis][1]] = *second * cosine + *first * sine;
                    }
                }

                previous[0] = rotated[0];
                previous[1] = rotated[1];
                previous[2] = rotated[2];
            }
        }

        output[0] = rotated[0];
        output[1] = rotated[1];
        output[2] = rotated[2];
    }
}

/*
 * The four Windows bodies are byte-identical and the two Linux bodies retain
 * the same three binary32 subtractions, call, and binary32 additions:
 * CoDUOMP.exe 0x00434d50, cgame 0x3004ceb0, UI 0x40004ec0, game
 * 0x20019f00, coduo_lnxded 0x0806b08c, and game-module RVA 0x0003ef8d.
 */
void VectorRotateAnglesAroundPoint(const vec3_t point,
                                   const vec3_t angles,
                                   const vec3_t origin,
                                   vec3_t output)
{
    vec3_t relative;
    vec3_t rotated;

    relative[0] = point[0] - origin[0];
    relative[1] = point[1] - origin[1];
    relative[2] = point[2] - origin[2];
    VectorRotateAngles(relative, angles, rotated);
    output[0] = rotated[0] + origin[0];
    output[1] = rotated[1] + origin[1];
    output[2] = rotated[2] + origin[2];
}
