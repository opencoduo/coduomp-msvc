// Source: uo_cgame_mp_x86.dll 0x3002af00..0x3002b148

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "client/cgame/abi/cgame_module_abi.h"

#include <stddef.h>
#include <stdint.h>

int CG_SaveState(void)
{
    return 0;
}

/* CG_DrawActiveFrame and CG_Init are declared centrally from their recovered
 * bodies. The remaining dispatch targets are also declared in the shared
 * header; vmMain proves the six frame-command argument slots and their order. */

/* 0x3002aef0 and 0x3002aee0, Mac symbols CG_RestoreState and CG_SaveState:
 * retained bodies with no retail caller (vmMain returns 0 for both commands). */
int CG_RestoreState(void)
{
    return 0;
}

/*
 * Exported cgame dispatcher (Quake 3 vmMain shape): one result local, an
 * unsigned-range jump table over commands 0..20 and the unknown-command error
 * in the default arm. Case order follows the retail block layout.
 */
CGAME_EXPORT intptr_t CGAME_ABI_CDECL vmMain(
    int32_t command, intptr_t arg0, intptr_t arg1, intptr_t arg2,
    intptr_t arg3, intptr_t arg4, intptr_t arg5, intptr_t arg6,
    intptr_t arg7, intptr_t arg8, intptr_t arg9, intptr_t arg10,
    intptr_t arg11)
{
    int result = 0;

    switch (command) {
    case CGVM_GET_API_VERSION:
        return CGVM_API_VERSION;
    case CGVM_DRAW_ACTIVE_FRAME:
        CG_DrawActiveFrame(arg0, arg1, arg2, arg3, arg4, arg5);
        break;
    case CGVM_INIT:
        CG_Init(arg0, arg1, arg2);
        break;
    case CGVM_SHUTDOWN:
        CG_Shutdown();
        break;
    case CGVM_CONSOLE_COMMAND:
        result = CG_ConsoleCommand();
        break;
    case CGVM_DRAW_SCALED:
        CG_DrawStringExt(NULL, arg3, 1, arg0, arg1, (void *)arg2, arg4, arg5, arg6);
        break;
    case CGVM_CROSSHAIR_PLAYER:
        result = CG_CrosshairPlayer();
        break;
    case CGVM_LAST_ATTACKER:
        /* Mac vmMain calls the empty CG_KeyEvent here; LTCG inlines it away. */
        CG_KeyEvent(arg0, arg1);
        break;
    case CGVM_KEY_EVENT:
        result = CG_KeyInterceptEvent(arg0, arg1);
        break;
    case CGVM_MOUSE_EVENT:
        cgDC.cursorx = cgs.cursorX;
        cgDC.cursory = cgs.cursorY;
        CG_MouseEvent(arg0, arg1);
        break;
    case CGVM_EVENT_HANDLING:
        CG_EventHandling(arg0);
        break;
    case CGVM_GET_MODEL_HANDLE:
        result = cgs.gameModels[arg0];
        break;
    case CGVM_DOBJ_CALC_POSE:
        CG_DObjCalcPose((centity_t *)arg0, (struct DObj_s *)arg1, (uint32_t *)arg2);
        break;
    case CGVM_DOBJ_CALC_BONE_GENERIC:
        CG_DObjCalcBoneGeneric(arg0, arg1);
        break;
    case CGVM_GET_ENTITY_ORIGIN_AXIS:
        CG_GetDObjOrientation(arg0, (float *)arg1, (float (*)[3])arg2);
        break;
    case CGVM_GET_EFFECT_ORIGIN_AXIS:
        CG_GetEntityOrientation(arg0, (float *)arg1, (float (*)[3])arg2);
        break;
    case CGVM_IMPACT_MARK:
        CG_ImpactMark(arg0, (const float *)arg1, (const float *)arg2, *(float *)&arg3, *(float *)&arg4,
                      *(float *)&arg5, *(float *)&arg6, *(float *)&arg7, arg8, *(float *)&arg9, arg10, arg11);
        break;
    case CGVM_ADD_CAMERA_SHAKE:
        CG_StartShakeCamera(*(float *)arg0, arg1, (const float *)arg2, arg3);
        break;
    case CGVM_SCRIPT_FAR_HOOK:
        result = (int)Scr_FarHook((script_callback_fn_t *)arg0);
        break;
    case CGVM_SAVE_STATE:
        result = CG_SaveState();
        break;
    case CGVM_RESTORE_STATE:
        result = CG_RestoreState();
        break;
    default:
        CG_Error("vmMain: unknown command %i", command);
        result = -1;
        break;
    }
    return result;
}

