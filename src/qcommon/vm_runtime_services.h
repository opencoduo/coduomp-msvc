#ifndef QCOMMON_VM_RUNTIME_SERVICES_H
#define QCOMMON_VM_RUNTIME_SERVICES_H

#include "q_shared_types.h"
#include "vm_types.h"

typedef intptr_t (VM_CDECL *vmDllSyscall_t)(intptr_t command, ...);

#endif
