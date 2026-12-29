#ifndef VM_RUNTIME_C_DECLS
#define VM_RUNTIME_C_DECLS
#include "vm_runtime.h"

#include "coduo_vm_native_varargs.h"
#include "game_module_abi_types.h"
#include "q_memory.h"
#include "q_string.h"

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

void Com_Error(errorParm_t errorCode, const char *format, ...);
void *Sys_LoadDll(const char *moduleName, char *loadedPath, vmMain_t *vmMain, vmDllSyscall_t moduleSyscall);
void Sys_UnloadDll(void *libraryHandle);
void Sys_UnableToLoadDLLError(void);

enum {
    VM_CALL_ARGUMENT_COUNT = 12,
    VM_SYSCALL_ARGUMENT_COUNT = 12
};
#endif /* VM_RUNTIME_C_DECLS */

/*
 * Complete native-VM lifecycle shared by the Windows client engine and Linux
 * dedicated engine:
 *
 *                         CoDUOMP.exe       coduo_lnxded
 * VM_Init                 0x00468580        0x0809bc50
 * VM_DllSyscall           0x004685a0        0x0809bc74
 * VM_Restart              0x004685c0        0x0809bc8b
 * VM_Create               0x00468640        0x0809bcdb
 * VM_Find                 0x00468750        0x0809be54
 * VM_Free                 0x004687b0        0x0809beed
 * VM_Clear                0x004687f0        0x0809bf2b
 * VM_Call                 0x00468890        0x0809bfb4
 *
 * Both i386 implementations own three 0x90-byte records, preserve the same
 * current-VM stack around vmMain, and forward twelve raw argument words.  The
 * dynamic-library search/error policy remains a target service.  Native64
 * argument materialization is explicitly marked compatibility code below;
 * it does not claim to be an original function.
 */

void VM_Init(void)
{
    /* Retail calls Com_Memset 0x004362a0 (0x0046858c). */
    Com_Memset(vmTable, 0, sizeof(vmTable));
}

/* Quake 3 vm.c's globals, in the vm unit: `vm_t *currentVM = NULL` is region 2 (0x0389fdc8) and vmTable is the
 * unit's common group (0x048a54c0..0x048a566f). */
vm_t *currentVM = NULL;
vm_t vmTable[VM_COUNT];

intptr_t VM_CDECL VM_DllSyscall(intptr_t command, ...)
{
    /* The command and varargs are adjacent cdecl dwords in both originals. */
    return currentVM->systemCall(&command);
}

vm_t *VM_Restart(vm_t *vm)
{
    const vmSystemCall_t systemCall = vm->systemCall;
    char moduleName[VM_NAME_SIZE];

    Q_strncpyz(moduleName, vm->name, (int32_t)sizeof(moduleName));
    VM_Free(vm);
    return VM_Create(moduleName, systemCall);
}

/* Source: CoDUOMP.exe 0x00468640..0x00468740. Retail's parameter and
 * free-slot errors call Com_Error and fall through (it does not return in
 * practice); the existing-VM lookup is Q_stricmp. */
vm_t *VM_Create(const char *moduleName, vmSystemCall_t systemCall)
{
    vm_t *vm;
    int32_t i;

    if (!moduleName || !moduleName[0] || !systemCall) {
        Com_Error(ERR_FATAL, "\x15" "VM_Create: bad parms");
    }

    for (i = 0; i < VM_COUNT; i++) {
        if (!Q_stricmp(vmTable[i].name, moduleName)) {
            vm = &vmTable[i];
            return vm;
        }
    }

    for (i = 0; i < VM_COUNT; i++) {
        if (!vmTable[i].name[0]) {
            break;
        }
    }
    if (i == VM_COUNT) {
        Com_Error(ERR_FATAL, "\x15" "VM_Create: no free vm_t");
    }

    vm = &vmTable[i];
    Q_strncpyz(vm->name, moduleName, sizeof(vm->name));
    vm->systemCall = systemCall;
    vm->libraryHandle = Sys_LoadDll(moduleName, vm->loadedPath, &vm->vmMain, VM_DllSyscall);
    if (vm->libraryHandle) {
        return vm;
    }
    /* Inlined in retail; "WIN_UNABLE_LOAD_DLL_BODY" is a win_main literal (0x0059f40c). */
    Sys_UnableToLoadDLLError();
    return NULL;
}

void *VM_Find(char *nameAndPathOut)
{
    int32_t slot;

    /* Retail 0x00468762 calls the CRT _stricmp directly. */
    for (slot = 0; slot < VM_COUNT; ++slot) {
        if (!stricmp(nameAndPathOut, vmTable[slot].name)) {
            Q_strncpyz(nameAndPathOut, vmTable[slot].loadedPath,
                       VM_FIND_PATH_SIZE);
            return vmTable[slot].libraryHandle;
        }
    }
    return NULL;
}

void VM_Free(vm_t *vm)
{
    Sys_UnloadDll(vm->libraryHandle);
    Com_Memset(vm, 0, sizeof(*vm));
    currentVM = NULL;
}

void VM_Clear(void)
{
    int32_t i;

    for (i = 0; i < VM_COUNT; i++) {
        if (vmTable[i].libraryHandle) {
            Sys_UnloadDll(vmTable[i].libraryHandle);
        }
        Com_Memset(&vmTable[i], 0, sizeof(vm_t));
    }
    currentVM = NULL;
}

intptr_t VM_Call(vm_t *vm, int32_t command, ...)
{
    vm_t *oldVM;
    intptr_t r;

    oldVM = currentVM;
    currentVM = vm;
    /* Quake 3's id386 form: forward the caller's raw argument words. */
    r = vm->vmMain((&command)[0], (&command)[1], (&command)[2], (&command)[3],
                   (&command)[4], (&command)[5], (&command)[6], (&command)[7],
                   (&command)[8], (&command)[9], (&command)[10], (&command)[11],
                   (&command)[12]);
    currentVM = oldVM;
    return r;
}
