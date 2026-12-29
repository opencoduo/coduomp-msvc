#include "bg_pmove.h"



#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#define PM_COMMAND_FULL_SCALE 127.0f
#define PM_NOCLIP_SPEED_MULTIPLIER 3.0f
#define PM_UFO_SPEED_MULTIPLIER 6.0f

/*
 * The Windows cgame/game PM_CmdScale bodies are instruction-identical apart
 * from relocations (0x30008690 and 0x20008440).  They keep the complete scale
 * in x87 through the stance and free-move multipliers.  All five callers in
 * each DLL immediately store ST0 as binary32, so float is the common observable
 * interface despite the Windows callee's excess precision.
 *
 * Linux game RVA 0x00023905 has the same integer inputs and branch decisions,
 * but calls glibc sqrt through a binary64 argument and stores the length, base
 * scale, and each subsequent multiplier result as binary32.  The whole bodies
 * below preserve those proven spill graphs; see the discrepancy record.
 */

float PM_CmdScale(const usercmd_t *command)
{
    const playerState_t *ps;

    int32_t maximum = abs(command->forwardmove);
    float total;
    float scale;

    if (abs(command->rightmove) > maximum) {
        maximum = abs(command->rightmove);
    }
    if (abs(command->upmove) > maximum) {
        maximum = abs(command->upmove);
    }

    if (maximum == 0) {
        return 0.0f;
    }

    total = (float)sqrt((double)(float)(command->forwardmove * command->forwardmove + command->rightmove * command->rightmove + command->upmove * command->upmove));
    ps = pm->ps;
    scale = (float)ps->speed * maximum / (PM_COMMAND_FULL_SCALE * total);

    if ((ps->playerStateFlags & PMF_WALKING) != 0 || ps->leanFraction != 0.0f) {
        scale *= ps->walkSpeedScale;
    } else if ((ps->playerStateFlags & PMF_SPRINTING) != 0) {
        scale *= ps->sprintSpeedScale;
    } else {
        scale *= ps->runSpeedScale;
    }

    if (ps->pmType == PM_TYPE_NOCLIP) {
        scale *= PM_NOCLIP_SPEED_MULTIPLIER;
    }
    if (ps->pmType == PM_TYPE_UFO) {
        scale *= PM_UFO_SPEED_MULTIPLIER;
    }
    return scale;
}
