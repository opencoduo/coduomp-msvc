#ifndef CODUOMP_VM_RUNTIME_COMPAT_H
#define CODUOMP_VM_RUNTIME_COMPAT_H

#include "qcommon/vm_runtime.h"

/* NOT_FROM_ORIGINAL_SOURCE: native client-engine calls already provide twelve
 * explicit slots. Cast them before entering the common variadic VM_Call so
 * host default promotions cannot change their width. */

#endif
