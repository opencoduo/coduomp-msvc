// Source: uo_cgame_mp_x86.dll at the RVAs noted below.
// Evidence: corresponding records.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

/* Mac BG_GetXModel: register category 7 and resolve the handle to its XModel. */
XModel *BG_GetXModel(const char *name) /* 0x30004d60 */
{
    enum { DOBJ_MODEL_CATEGORY = 7 };
    qhandle_t handle = trap_R_RegisterModel(name, DOBJ_MODEL_CATEGORY);
    return (XModel *)cgame_syscall(CG_DOBJ_WRAP_MODEL, handle);
}
