// LTCG C++ in CoDUOMP.exe: ScriptRuntime_RaiseError throws with
// _CxxThrowException (0x00580193), which C cannot express.

#include "script_value.h"

extern "C" void Com_Error( errorParm_t code, const char *format, ... );

/* Source: CoDUOMP.exe 0x00488490..0x004884c9. Inside a script call the
 * error unwinds to the VM; otherwise it is a drop error. Retail copies the
 * thrown object from scrVmPubHead.errorObject (0x00b6ac88). */
extern "C" void ScriptRuntime_RaiseError(void)
{
    if (scrVmPub.callStackDepth)
    {
        throw scrVmPubHead.errorObject;
    }

    Com_Error(ERR_DROP, "\x15%s", scrVmPub.errorMessage);
}
