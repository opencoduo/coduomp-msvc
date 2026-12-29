#ifndef SYSTEM_PLATFORM_C_DECLS
#define SYSTEM_PLATFORM_C_DECLS
#include "reference_static_assert.h"
#include "system_platform.h"

#include "reference_client_crt.h"
#include "client/cgame.h"
#include "filesystem/filesystem.h"
#include "qcommon/game_module_abi_types.h"
#include "qcommon/q_memory.h"
#include "networking/net_address.h"
#include "renderer/backend.h"
#include "renderer/renderer_api.h"
#include "system_console.h"
#include "system_event.h"
#include "system_fatal.h"
#include "system_info.h"
#include "system_input.h"
#include "system_localization.h"
#include "system_process_lock.h"
#include "ui/ui_module_loader.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>

enum {
    SYS_FUNCTION_SCAN_LIMIT = 1024,
    SYS_FUNCTION_RET = 0xc3,
    SYS_FUNCTION_NOP = 0x90,
    SYS_FUNCTION_JMP = 0xe9,
    SYS_FUNCTION_CALL = 0xe8,
    SYS_ERROR_TEXT_CAPACITY = 4096,
    SYS_CONSOLE_VISIBLE = 1,
    SYS_MONKEY_COMMAND_CAPACITY = 512,
    SYS_USER_NAME_CAPACITY = 1024,
    SYS_PROCESSOR_X86 = 1,
    SYS_WINDOWS_98_FIRST_BUILD = 1998,
    SYS_WINDOWS_95_OSR2_FIRST_BUILD = 1111
};
/* Declarations for objects defined in a later piece of this file. */
extern char *sys_monkeyMarker;

#endif /* SYSTEM_PLATFORM_C_DECLS */

#if !defined(SYSTEM_PLATFORM_C_PIECE) || SYSTEM_PLATFORM_C_PIECE == 1

/* Source: CoDUOMP.exe 0x0043f930..0x0043fa22.
 * Provisional role name: compares a virtual-filesystem file against a native
 * OS file. Sys_LoadDll uses it to prove that the extracted module selected
 * from a pack has exactly the packaged bytes. */
qboolean Sys_FilesMatch(const char *virtualPath, const char *osPath)
{
    void *buf;
    int len;
    FILE *f;
    int size;
    byte *mem;
    int i;
    qboolean differ;

    len = FS_ReadFile(virtualPath, &buf);
    if (len == -1)
        return qfalse;

    /* Retail ignores the fread count and compares byte by byte
     * (0x0043f9a7, 0x0043f9c1). */
    f = fopen(osPath, "rb");
    differ = qtrue;
    if (f) {
        fseek(f, 0, SEEK_END);
        size = ftell(f);
        fseek(f, 0, SEEK_SET);
        if (size > 0) {
            mem = Z_MallocInternal(size);
            fread(mem, 1, size, f);
            if (size == len) {
                for (i = 0; i < size; i++) {
                    if (mem[i] != ((byte *)buf)[i])
                        break;
                }
                if (i == size)
                    differ = qfalse;
            }
            free(mem);
        }
        fclose(f);
    }

    if (differ) {
        FS_FreeFile(buf);
        return qfalse;
    }
    FS_FreeFile(buf);
    return qtrue;
}
#endif

#if !defined(SYSTEM_PLATFORM_C_PIECE) || SYSTEM_PLATFORM_C_PIECE == 2
/* win_main's region-1 .bss is ordered by c1 name key: sys_checksum (Quake 3
 * win_main.c's executable checksum, 0x009ceda8) and the crash/rerun flag read only through
 * Sys_CheckCrashOrRerun (0x009cf2e8; nothing in the shipped image writes it). The flag's original name is
 * unknown: sys_checkCrashOrRerun is chosen after its getter and gives retail's key order. */
static int sys_checksum;
static qboolean sys_checkCrashOrRerun;

/* Source: CoDUOMP.exe 0x0046acf0..0x0046ad16.
 * Provisional role name: creates the hidden "crash" sentinel if it does not
 * already exist. The original ignores both creation and close errors. */
void Sys_CreateCrashMarker(void)
{
    HANDLE marker = CreateFileA(
        "crash", GENERIC_WRITE, 0, NULL, CREATE_NEW,
        FILE_ATTRIBUTE_HIDDEN, NULL);
    if (marker != INVALID_HANDLE_VALUE)
        CloseHandle(marker);
}

/* Source: CoDUOMP.exe 0x0046ad20..0x0046ae1f.
 * Provisional role name: compares two x86 function bodies after resolving an
 * initial near-JMP thunk. Relative near calls compare by resolved target so
 * relocation alone does not make otherwise matching code unequal. */
qboolean Sys_FunctionsMatch(const uint8_t *leftFunction,
                            const uint8_t *rightFunction)
{
    int32_t i, j, l;
    uint8_t func_end[32] = {SYS_FUNCTION_RET, SYS_FUNCTION_NOP, SYS_FUNCTION_NOP, 0};
    const uint8_t *ptr, *ptr2;
    const uint8_t *f1_ptr, *f2_ptr;

    ptr = leftFunction;
    if (*ptr == SYS_FUNCTION_JMP)
        f1_ptr = leftFunction + *(int32_t *)(ptr + 1) + 5;
    else
        f1_ptr = ptr;

    ptr = rightFunction;
    if (*ptr == SYS_FUNCTION_JMP)
        f2_ptr = rightFunction + *(int32_t *)(ptr + 1) + 5;
    else
        f2_ptr = ptr;

    for (i = 0; i < SYS_FUNCTION_SCAN_LIMIT; i++) {
        for (j = 0; func_end[j]; j++) {
            if (f1_ptr[i + j] != func_end[j])
                break;
        }
        if (!func_end[j])
            break;
    }
    l = i + 2;

    for (i = 0; i < l; i++) {
        /* check for a potential function call */
        if (f1_ptr[i] == SYS_FUNCTION_CALL) {
            ptr = &f1_ptr[i + 1] + *(int32_t *)&f1_ptr[i + 1] + 4;
            ptr2 = &f2_ptr[i + 1] + *(int32_t *)&f2_ptr[i + 1] + 4;
            if (ptr == ptr2) {
                i += 4;
                continue;
            }
        }
        if (f1_ptr[i] != f2_ptr[i])
            return qfalse;
    }
    return qtrue;
}

/* Source: CoDUOMP.exe 0x0046ae20..0x0046aebe.
 * Provisional role name: hashes the same x86 function-body range understood
 * by Sys_FunctionsMatch. */
uint32_t Sys_FunctionChecksum(const uint8_t *function)
{
    int32_t i, j, l;
    uint8_t func_end[32] = {SYS_FUNCTION_RET, SYS_FUNCTION_NOP, SYS_FUNCTION_NOP, 0};
    const uint8_t *ptr;
    const uint8_t *f1_ptr;

    ptr = function;
    if (*ptr == SYS_FUNCTION_JMP)
        f1_ptr = function + *(int32_t *)(ptr + 1) + 5;
    else
        f1_ptr = ptr;

    for (i = 0; i < SYS_FUNCTION_SCAN_LIMIT; i++) {
        for (j = 0; func_end[j]; j++) {
            if (f1_ptr[i + j] != func_end[j])
                break;
        }
        if (!func_end[j])
            break;
    }
    l = i + 2;
    return Com_BlockChecksum(f1_ptr, l);
}

/* Source: CoDUOMP.exe 0x0046aec0..0x0046aec5.
 * Name and result: exact same-module Mac symbol Sys_CheckCrashOrRerun. The
 * Windows compiler inlines the same global read in Com_Frame. */
qboolean Sys_CheckCrashOrRerun(void)
{
    return sys_checkCrashOrRerun;
}

/* Source: CoDUOMP.exe 0x0046aed0..0x0046af40.
 * Name: exact same-module Mac symbol Sys_Shutdown. The platform window
 * teardown and WinMM timer-period release are Windows-only; game, input,
 * renderer, and stat-monitor teardown are common source behavior. */
void Sys_Shutdown(void)
{
    /* The Windows compiler inlines Sys_DestroySplashWindow here. */
    Sys_DestroySplashWindow();
    timeEndPeriod(1);

    IN_Shutdown();
    CL_ShutdownCGame();
    CL_ShutdownUI();

    CL_ShutdownRef();
}
#endif

#if !defined(SYSTEM_PLATFORM_C_PIECE) || SYSTEM_PLATFORM_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0046af90..0x0046afaa.
 * Name and behavior: exact same-module Mac symbol
 * Sys_UnableToLoadDLLError. */
void Sys_UnableToLoadDLLError(void)
{
    Com_Error(ERR_FATAL, "%s\n",
              Sys_LocalizeString("WIN_UNABLE_LOAD_DLL_BODY"));
}

/* Source: CoDUOMP.exe 0x0046afb0..0x0046afeb.
 * Provisional role name: validates the in-memory PE header and checksums the
 * first section's mapped bytes using SizeOfRawData, producing the executable
 * checksum archived by Sys_ArchiveInfo. */
uint32_t Sys_GetExecutableChecksum(const void *imageBase)
{
    const uint8_t *const image = (const uint8_t *)imageBase;
    const IMAGE_DOS_HEADER *const dosHeader =
        (const IMAGE_DOS_HEADER *)image;
    const IMAGE_NT_HEADERS *const ntHeaders =
        (const IMAGE_NT_HEADERS *)(image + dosHeader->e_lfanew);
    const IMAGE_SECTION_HEADER *section;

    if (IsBadReadPtr(ntHeaders, sizeof(*ntHeaders)) != FALSE ||
        ntHeaders->Signature != IMAGE_NT_SIGNATURE) {
        return 0;
    }

    section =
        (const IMAGE_SECTION_HEADER *)
            ((const uint8_t *)ntHeaders + sizeof(*ntHeaders));
    return Com_BlockChecksum(
        image + section->VirtualAddress,
        (int32_t)section->SizeOfRawData);
}

/* Original 0x005ca520, win_main's .data between win_input's joyDirectionKeys and win32VirtualKeyMap; its
 * literal follows "monkey" in win_main's run (0x0059f3fc), so the definition sits here.
 * The pointed-to retail bytes are "q3monkeyid" and six zero bytes up to the next literal (0x0059f40c); nothing
 * references 0x0059f407..0x0059f40b in CoD 1 MP/SP or UO MP/SP, so the marker literal carries the zero tail
 * (16-byte item; data-extent reading, the statement boundary is not visible in retail). */
char *sys_monkeyMarker = "q3monkeyid\0\0\0\0\0";

/* Source: CoDUOMP.exe 0x0046aff0..0x0046b29a.
 * the
 * "monkey"/"q3monkeyid" strings at 0x0059f3f4/0x0059f3fc, and the exact
 * same-module Mac symbol Sys_MonkeyShouldBeSpanked. The normal process copies
 * itself to a delete-on-close temporary executable and launches that copy.
 * The temporary process waits for the original, replaces the ten-byte marker
 * in the original image with the executable checksum in big-endian order,
 * and exits. No instruction in the shipped PE calls or takes the address of
 * this retained platform routine. The command line serializes the inherited
 * process HANDLE through `%d`/atoi. Retail returns nothing: its failure
 * exits leave EAX unspecified (0x0046b1fa), and the launcher arm is the
 * fall-through of the inlined Q_stricmp test (0x0046b024). */
void Sys_MonkeyShouldBeSpanked(void)
{
    char tempName[MAX_PATH];
    char exeName[MAX_PATH];
    char commandLine[SYS_MONKEY_COMMAND_CAPACITY];
    STARTUPINFOA startupInfo;
    PROCESS_INFORMATION processInfo;
    HANDLE tempFile;
    HANDLE process;
    FILE *file;
    int32_t fileSize;
    uint8_t *image;
    int32_t readCount;
    int32_t markerLength;
    /* Named at the top (dead zero store): LTCG then emits retail's
     * `lea edx,[edi+esi]` image+offset order at 0x0046b1e7. */
    int32_t markerOffset = 0;
    int32_t writeCount;

    if (Q_stricmp(__argv[1], "monkey")) {
        GetModuleFileNameA(NULL, exeName, sizeof(exeName));
        GetTempPathA(sizeof(tempName), tempName);
        GetTempFileNameA(tempName, "Del", 0, tempName);
        CopyFileA(exeName, tempName, FALSE);

        tempFile = CreateFileA(tempName, 0, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_DELETE_ON_CLOSE, NULL);
        process = OpenProcess(SYNCHRONIZE, TRUE, GetCurrentProcessId());

        /* Retail formats with the unbounded USER32 wsprintfA (0x0046b0cd). */
        wsprintfA(commandLine, "%s monkey %d %d \"%s\"", tempName, sys_checksum, process, exeName);

        memset(&startupInfo, 0, sizeof(startupInfo));
        startupInfo.cb = sizeof(startupInfo);
        CreateProcessA(NULL, commandLine, NULL, NULL, TRUE, 0, NULL, NULL, &startupInfo, &processInfo);
        CloseHandle(process);
        CloseHandle(tempFile);
    } else {
        sys_checksum = coduo_crt_atoi(__argv[2]);
        process = (HANDLE)coduo_crt_atoi(__argv[3]);
        WaitForSingleObject(process, INFINITE);
        CloseHandle(process);

        file = fopen(__argv[4], "rb");
        if (file == NULL)
            return;

        fseek(file, 0, SEEK_END);
        fileSize = ftell(file);
        fseek(file, 0, SEEK_SET);

        image = malloc(fileSize);
        if (image == NULL)
            Sys_OutOfMemory();

        Com_Memset(image, 0, fileSize);
        readCount = fread(image, fileSize, 1, file);
        if (readCount != 1)
            return;
        fclose(file);

        markerLength = strlen(sys_monkeyMarker);
        for (markerOffset = 0; markerOffset < fileSize; markerOffset++) {
            if (!Q_strncmp((const char *)image + markerOffset, sys_monkeyMarker, markerLength))
                break;
        }
        if (markerOffset >= fileSize)
            return;

        /* The checksum is a signed int: byte 2 comes from an arithmetic shift
         * (0x0046b22f), and the six trailing marker bytes are cleared one at a
         * time from the end (0x0046b23a..0x0046b253). */
        image[markerOffset] = sys_checksum >> 24;
        image[markerOffset + 1] = sys_checksum >> 16;
        image[markerOffset + 2] = sys_checksum >> 8;
        image[markerOffset + 3] = sys_checksum;
        image[markerOffset + 9] = 0;
        image[markerOffset + 8] = 0;
        image[markerOffset + 7] = 0;
        image[markerOffset + 6] = 0;
        image[markerOffset + 5] = 0;
        image[markerOffset + 4] = 0;

        file = fopen(__argv[4], "wb");
        if (file == NULL)
            return;
        writeCount = fwrite(image, fileSize, 1, file);
        if (writeCount != 1)
            return;

        fclose(file);
        free(image);
    }

    exit(EXIT_SUCCESS);
}

/* Source: CoDUOMP.exe 0x0046b2a0..0x0046b380.
 * Name and signature: exact same-module Mac symbol Sys_StartProcess. */
void Sys_StartProcess(const char *executableName, qboolean doExit)
{
    char *systemMessage;
    PROCESS_INFORMATION processInfo;
    STARTUPINFOA startupInfo;
    char workingDirectory[MAX_PATH];
    DWORD errorCode;

    memset(&startupInfo, 0, sizeof(startupInfo));
    startupInfo.cb = sizeof(startupInfo);
    GetCurrentDirectoryA(sizeof(workingDirectory), workingDirectory);

    if (!CreateProcessA(NULL, va("\"%s\\%s\"", workingDirectory, executableName),
            NULL, NULL, FALSE, 0, NULL, NULL, &startupInfo, &processInfo)) {
        errorCode = GetLastError();
        FormatMessageA(
            FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            NULL, errorCode, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
            (char *)&systemMessage, 0, NULL);
        /* The original formats with va and passes the result as the
         * Com_Error format string (0x0046b343..0x0046b350). */
        Com_Error(ERR_FATAL, va("EXE_ERR_COULDNT_START_PROCESS\x15'%s\\%s'\n%s\n%08x",
                                workingDirectory, executableName, systemMessage, errorCode));
    }

    if (doExit)
        Cbuf_AddText("quit\n");
}

/* Source: CoDUOMP.exe 0x0046b390..0x0046b3e3.
 * Name and signature: exact same-module Mac symbol Sys_OpenURL. */
void Sys_OpenURL(const char *url, qboolean doExit)
{
    HWND foregroundWindow;

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    if (ShellExecuteA(NULL, "open", url, NULL, NULL, SW_RESTORE) == NULL) {
        Com_Error(ERR_DROP, va("EXE_ERR_COULDNT_OPEN_URL\x15%s", url));
    }

    foregroundWindow = GetForegroundWindow();
    if (foregroundWindow != NULL)
        ShowWindow(foregroundWindow, SW_MAXIMIZE);

    if (doExit != qfalse)
        Cbuf_AddText("quit\n");
}

/* Source: CoDUOMP.exe 0x0046b3f0, recovered from an exporter gap; empty and uncalled. Name: Quake 3 win_main.c's
 * empty Sys_BeginProfiling ("this is just used on the mac build"), which sits directly before Sys_Error there as
 * here. Mac's Sys_LoadingKeepAlive is an empty blr placed before Mac Sys_Error, but its nine call sites are retail
 * 0x0046bb20's, so this uncalled body is not that hook. */
void Sys_BeginProfiling(void)
{
}

/* Source: CoDUOMP.exe 0x0046b400. */
void Sys_Error(const char *format, ...)
{
    char errorText[SYS_ERROR_TEXT_CAPACITY];
    va_list arguments;
    MSG message;

    va_start(arguments, format);
    /* Retail formats with an unbounded vsprintf (0x0046b42c). */
    vsprintf(errorText, format, arguments);
    va_end(arguments);

    Sys_Shutdown();
    RestoreSystemGammas();
    Sys_Print(errorText);
    Sys_Print("\n");

    Sys_SetErrorText(errorText);
    Sys_ShowConsole(SYS_CONSOLE_VISIBLE, qtrue);

    while (GetMessageA(&message, NULL, 0, 0) != FALSE) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }

    Com_Quit_f();
}

/* Source: CoDUOMP.exe 0x0046b4f0..0x0046b570.
 * Name and no-argument signature: exact same-module Mac symbol Sys_Quit. */
__declspec(noreturn) void Sys_Quit(void)
{
    timeEndPeriod(1);
    IN_Shutdown();

    Sys_DestroyConsole();
    Sys_DeleteProcessLockFile();

    Sys_ShutdownLocalization();
    Cvar_Shutdown();
    Cmd_Shutdown();
    Com_InitPushEvent();
    Sys_ClearEventQueue();
    Key_Shutdown();
    exit(EXIT_SUCCESS);
}

/* Source: CoDUOMP.exe 0x0046b580..0x0046b584.
 * Name: Quake 3 win_main.c Sys_Print, which follows Sys_Quit and forwards to win_syscon's
 * Conbuf_AppendText; the body is a tail jump, and every caller inlines it (they call
 * 0x0046f760 directly). The Mac Sys_Warning at the same position is a 0xc0-byte formatted
 * routine with no Windows body. */
void Sys_Print(const char *msg)
{
    Conbuf_AppendText(msg);
}

/* Source: CoDUOMP.exe 0x0046b590..0x0046b6a9.
 * PE import
 * 0x0058620c = GetDriveTypeA, and original strings at 0x0059f34c..0x0059f37b.
 * Name: Quake 3 win_main.c Sys_ScanForCD (scans C: through Z: for the CD), with its static `cddir`
 * (0x009cf1e8, win_main region 1; the local-static key ?cddir@?1??Sys_ScanForCD@@9@9 sorts between
 * sys_info and the crash flag as retail does). Quake 3 compiles its WinMain call out (#if 0): neither
 * this function nor cddir has an xref in the shipped PE. */
qboolean Sys_ScanForCD(void)
{
    static char cddir[MAX_OSPATH];
    char drive[4];
    FILE *f;
    char test[MAX_OSPATH];

    drive[0] = 'c';
    drive[1] = ':';
    drive[2] = '\\';
    drive[3] = 0;

    for (drive[0] = 'c'; drive[0] <= 'z'; drive[0]++) {
        if (GetDriveTypeA(drive) != DRIVE_CDROM)
            continue;

        sprintf(cddir, "%s%s", drive, "");
        sprintf(test, "%s\\%s", cddir, "setup\\setup.exe");
        f = fopen(test, "r");
        if (f) {
            fclose(f);
            return qtrue;
        } else {
            sprintf(cddir, "%s%s", drive, "bin\\x86\\glibc-2.1");
            sprintf(test, "%s\\%s", cddir, "setup\\setup");
            f = fopen(test, "r");
            if (f) {
                fclose(f);
                return qtrue;
            }
        }
    }

    return qfalse;
}

/* Source: CoDUOMP.exe 0x0046b6b0..0x0046b6b5.
 * Name: exact same-module Mac symbol Sys_GetProcessorId. The retained Windows
 * implementation returns the fixed x86 platform identifier 1. */
int32_t Sys_GetProcessorId(void)
{
    return SYS_PROCESSOR_X86;
}

/* Source: CoDUOMP.exe 0x0046b6c0..0x0046b73a.
 * Name and signature: exact same-module Mac symbol Sys_GetClipboardData.
 * The Windows implementation deliberately truncates at the first newline,
 * carriage return, or backspace by calling strtok and ignoring its result. */
char *Sys_GetClipboardData(void)
{
    char *data = NULL;
    char *cliptext;

    if (OpenClipboard(NULL) != 0) {
        HANDLE hClipboardData;

        if ((hClipboardData = GetClipboardData(CF_TEXT)) != 0) {
            if ((cliptext = GlobalLock(hClipboardData)) != 0) {
                data = Z_MallocInternal(GlobalSize(hClipboardData) + 1);
                Q_strncpyz(data, cliptext, GlobalSize(hClipboardData));
                GlobalUnlock(hClipboardData);

                strtok(data, "\n\r\b");
            }
        }
        CloseClipboard();
    }
    return data;
}

/* Source: CoDUOMP.exe 0x0046b740..0x0046b75d.
 * Name and signature: exact same-module Mac symbol Sys_UnloadDll. */
void Sys_UnloadDll(void *libraryHandle)
{
    if (!libraryHandle)
        return;
    if (!FreeLibrary((HMODULE)libraryHandle))
        Com_Error(ERR_FATAL, "\x15"
                  "Sys_UnloadDll FreeLibrary failed");
}

/* Source: CoDUOMP.exe 0x0046b760..0x0046ba0e.
 * Name and signature: exact same-module Mac symbol Sys_LoadDll. For cgame and
 * UI modules, the Windows loader verifies that a pack-owned DLL and its
 * extracted disk copy match before LoadLibrary. It then tries the active game,
 * base game, main, and finally the bare DLL name in that order. The pure-check
 * failure passes a va() result as Com_Error's format (0x0046b8d2). */
void *Sys_LoadDll(const char *moduleName, char *loadedPath,
                  vmMain_t *vmMain,
                  coduo_module_syscall_t moduleSyscall)
{
    HINSTANCE libraryHandle;
    coduo_dll_entry_t dllEntry;
    const char *basePath;
    const char *cdPath;
    const char *baseGame;
    const char *game;
    pack_t *pack;
    int32_t fileHandle;
    qboolean packagedCopyDiffers;
    char dllName[MAX_QPATH];
    char dllPath[MAX_OSPATH];

    *loadedPath = 0;
    Com_sprintf(dllName, sizeof(dllName), "uo_%s_mp_x86.dll", moduleName);

    /* Retail inlines four Cvar_VariableString calls; the cdpath result is
     * unused (0x0046b7b1). */
    basePath = Cvar_VariableString("fs_basepath");
    cdPath = Cvar_VariableString("fs_cdpath");
    baseGame = Cvar_VariableString("fs_basegame");
    game = Cvar_VariableString("fs_game");

    FS_BuildOSPath_Internal(basePath, game, dllName, dllPath, qfalse);

    /* NOT_FROM_ORIGINAL_SOURCE scaffolding: retail inlines Q_strncmp here with two pointer
     * IVs and the entry copies in count, literal, pointer order
     * (0x0046b808..0x0046b81b). Written out in place: s1 is numbered first
     * (dead initializer) but assigned last, so c2's basic-IV merge
     * (0x1079a700) keeps s1 and aborts on s2's use after s1's increment, and
     * the copies stay in assignment order. A static helper with this body
     * does the same but is emitted and re-rolls XAnimDisplay. */
    {
        const char *s1 = NULL, *s2;
        int c1, c2, count, result;

        count = 4;
        s2 = "game";
        s1 = moduleName;
        do {
            c1 = *s1++;
            c2 = *s2++;
            if (!count--) {
                result = 0;
                goto compared;
            }
            if (c1 != c2) {
                result = c1 < c2 ? -1 : 1;
                goto compared;
            }
        } while (c1);
        result = 0;
compared:
        ;
    if (result) {
        fs_fileAccess = qtrue;
        packagedCopyDiffers = qtrue;
        if (FS_FOpenFileRead(dllName, &fileHandle, qfalse) >= 0) {
            pack = fs_handleFiles[fileHandle].zipArchive;
            FS_FCloseFile(fileHandle);
            if (pack) {
                /* Retail keeps one game-directory variable: the mismatch
                 * fallback below rebuilds from the pack's directory
                 * (0x0046b897, 0x0046b8f2). */
                game = pack->pakGamename;
                FS_BuildOSPath_Internal(basePath, game, dllName, dllPath, qfalse);
                packagedCopyDiffers = !Sys_FilesMatch(dllName, dllPath);
            }
        }
        if (packagedCopyDiffers) {
            if (cl_connectedToPureServer)
                Com_Error(ERR_DROP, va("EXE_ERR_GAME_FAILED_PURE_CHECK\x15%s", dllName));
            FS_BuildOSPath_Internal(basePath, game, dllName, dllPath, qfalse);
        }
    }
    } /* end of the open-coded compare block */

    libraryHandle = LoadLibraryA(dllPath);
    if (!libraryHandle) {
        FS_BuildOSPath_Internal(basePath, baseGame, dllName, dllPath, qfalse);
        libraryHandle = LoadLibraryA(dllPath);
        if (!libraryHandle) {
            FS_BuildOSPath_Internal(basePath, "main", dllName, dllPath, qfalse);
            libraryHandle = LoadLibraryA(dllPath);
            if (!libraryHandle) {
                libraryHandle = LoadLibraryA(dllName);
                if (!libraryHandle)
                    return NULL;
                Q_strncpyz(loadedPath, dllName, MAX_QPATH);
            } else {
                Q_strncpyz(loadedPath, dllPath, MAX_QPATH);
            }
        } else {
            Q_strncpyz(loadedPath, dllPath, MAX_QPATH);
        }
    } else {
        Q_strncpyz(loadedPath, dllPath, MAX_QPATH);
    }

    dllEntry = (coduo_dll_entry_t)GetProcAddress(libraryHandle, "dllEntry");
    *vmMain = (vmMain_t)GetProcAddress(libraryHandle, "vmMain");
    if (!*vmMain || !dllEntry) {
        FreeLibrary(libraryHandle);
        return NULL;
    }

    dllEntry(moduleSyscall);
    return libraryHandle;
}
#endif

#if !defined(SYSTEM_PLATFORM_C_PIECE) || SYSTEM_PLATFORM_C_PIECE == 4
/* Source: CoDUOMP.exe 0x0046be00..0x0046be09 (NET_Restart inlined).
 * Name: Quake 3 win_main.c Sys_Net_Restart_f, the address Sys_Init
 * registers for net_restart. */
void Sys_Net_Restart_f(void)
{
    NET_Restart_f();
}

/* Source: CoDUOMP.exe 0x0046be10..0x0046c26a.
 * the exact
 * strings at 0x0059efdc..0x0059f2bf, and the imported Win32 calls.
 * Name: exact same-module Mac symbol Sys_Init. */
void Sys_Init(void)
{
    sysCpuClass_t cpuClass;
    WNDPROC windowProcedure;
    uintptr_t windowProcedureAddress;
    REFERENCE_STATIC_ASSERT_MSG(client_engine_system_platform, __LINE__, sizeof(windowProcedureAddress) >= sizeof(windowProcedure),
                   "WNDPROC must fit in uintptr_t");

    timeBeginPeriod(1);

    Cmd_AddCommand("in_restart", IN_Restart);
    Cmd_AddCommand("net_restart", Sys_Net_Restart_f);

    g_wv.osversion.dwOSVersionInfoSize = sizeof(g_wv.osversion);
    if (GetVersionExA(&g_wv.osversion) == FALSE)
        Sys_Error("Couldn't get OS info");
    if (g_wv.osversion.dwMajorVersion < 4) {
        Sys_Error("CoD:United Offensive Multiplayer requires Windows "
                  "version 4 or greater");
    }

    if (g_wv.osversion.dwPlatformId == VER_PLATFORM_WIN32s)
        Sys_Error("CoD:United Offensive Multiplayer doesn't run on Win32s");

    if (g_wv.osversion.dwPlatformId == VER_PLATFORM_WIN32_NT) {
        Cvar_Set2("arch", "winnt", qtrue);
    } else if (g_wv.osversion.dwPlatformId == VER_PLATFORM_WIN32_WINDOWS) {
        if (LOWORD(g_wv.osversion.dwBuildNumber) >= SYS_WINDOWS_98_FIRST_BUILD)
            Cvar_Set2("arch", "win98", qtrue);
        else if (LOWORD(g_wv.osversion.dwBuildNumber) >= SYS_WINDOWS_95_OSR2_FIRST_BUILD)
            Cvar_Set2("arch", "win95 osr2.x", qtrue);
        else
            Cvar_Set2("arch", "win95", qtrue);
    } else {
        Cvar_Set2("arch", "unknown Windows variant", qtrue);
    }

    (void)Cvar_Get(
        "win_hinstance",
        va("%i", (int)g_wv.hInstance),
        CVAR_ROM);

    windowProcedure = MainWndProc;
    windowProcedureAddress = 0;
    memcpy(&windowProcedureAddress, &windowProcedure,
           sizeof(windowProcedure));
    (void)Cvar_Get(
        "win_wndproc", va("%i", (int32_t)windowProcedureAddress),
        CVAR_ROM);

    (void)Cvar_Get("sys_cpustring", "detect", 0);
    if (!Q_stricmp(Cvar_VariableString("sys_cpustring"), "detect")) {
        Com_Printf("...detecting CPU, found ");
        cpuClass = Sys_DetectCpuClass();
        switch (cpuClass) {
        case CPUID_GENERIC:
            (void)Cvar_Set2("sys_cpustring", "generic", qtrue);
            break;
        case CPUID_INTEL_UNSUPPORTED:
            (void)Cvar_Set2(
                "sys_cpustring", "x86 (pre-Pentium)", qtrue);
            break;
        case CPUID_INTEL_PENTIUM:
            (void)Cvar_Set2(
                "sys_cpustring", "x86 (P5/PPro, non-MMX)", qtrue);
            break;
        case CPUID_INTEL_MMX:
            (void)Cvar_Set2(
                "sys_cpustring", "x86 (P5/Pentium2, MMX)", qtrue);
            break;
        case CPUID_INTEL_KATMAI:
            (void)Cvar_Set2(
                "sys_cpustring", "Intel Pentium III", qtrue);
            break;
        case CPUID_AMD_3DNOW:
            (void)Cvar_Set2("sys_cpustring", "AMD w/ 3DNow!", qtrue);
            break;
        case CPUID_AXP:
            (void)Cvar_Set2("sys_cpustring", "Alpha AXP", qtrue);
            break;
        default:
            Com_Error(
                ERR_FATAL, "\x15Unknown cpu type %d\n", cpuClass);
            break;
        }
    } else {
        Com_Printf("...forcing CPU type to ");
        if (!Q_stricmp(Cvar_VariableString("sys_cpustring"), "generic")) {
            cpuClass = CPUID_GENERIC;
        } else if (!Q_stricmp(Cvar_VariableString("sys_cpustring"), "x87")) {
            cpuClass = CPUID_INTEL_PENTIUM;
        } else if (!Q_stricmp(Cvar_VariableString("sys_cpustring"), "mmx")) {
            cpuClass = CPUID_INTEL_MMX;
        } else if (!Q_stricmp(Cvar_VariableString("sys_cpustring"), "3dnow")) {
            cpuClass = CPUID_AMD_3DNOW;
        } else if (!Q_stricmp(Cvar_VariableString("sys_cpustring"), "PentiumIII")) {
            cpuClass = CPUID_INTEL_KATMAI;
        } else if (!Q_stricmp(Cvar_VariableString("sys_cpustring"), "axp")) {
            cpuClass = CPUID_AXP;
        } else {
            Com_Printf("WARNING: unknown sys_cpustring '%s'\n", Cvar_VariableString("sys_cpustring"));
            cpuClass = CPUID_GENERIC;
        }
    }

    Cvar_SetValue("sys_cpuid", (float)cpuClass);
    Com_Printf("%s\n", Cvar_VariableString("sys_cpustring"));
    Com_Printf(
        "Measured CPU speed is %.2lf GHz\n",
        sys_info.cpuFrequencyMHz * 0.001);
    Com_Printf(
        "System memory is %i MB (capped at 1 GB)\n",
        sys_info.physicalMemoryMB);
    Com_Printf("Video card memory is %i MB\n", sys_info.videoMemoryMB);
    Com_Printf(
        "Streaming SIMD Extensions (SSE) %ssupported\n",
        sysSseSupported != qfalse ? "" : "not ");
    Com_Printf("\n");
    Cvar_Set("username", Sys_GetCurrentUser());
    IN_Init();
}
#endif

#if !defined(SYSTEM_PLATFORM_C_PIECE) || SYSTEM_PLATFORM_C_PIECE == 5
/* Source: CoDUOMP.exe 0x0046e270..0x0046e2d4.
 * and the
 * GetUserNameA import. Role name: established id system helper
 * Sys_GetCurrentUser. The original falls back to "player" both when the
 * platform query fails and when it succeeds with an empty string. */
char *Sys_GetCurrentUser(void)
{
    /* Quake 3 win_shared.c's static: win_shared region 1, 0x009d0518..0x009d0917. */
    static char s_userName[SYS_USER_NAME_CAPACITY];
    DWORD bufferBytes = sizeof(s_userName);

    if (GetUserNameA(s_userName, &bufferBytes) == FALSE)
        memcpy(s_userName, "player", sizeof("player"));

    if (s_userName[0] == '\0')
        memcpy(s_userName, "player", sizeof("player"));
    return s_userName;
}

#endif

#if !defined(SYSTEM_PLATFORM_C_PIECE) || SYSTEM_PLATFORM_C_PIECE == 6
/* win_splash's only region-1 object (0x009d0918). Other units reach it only through
 * the inlined splash helpers below (Sys_Shutdown, Com_Init, GLW_CreateWindow, GLimp_Shutdown). */
static void *sysSplashWindow;

/* Source: CoDUOMP.exe 0x0046e2e0..0x0046e474.
 * Evidence: the PE
 * imports at 0x00586284..0x00586300. The title, class, and bitmap strings prove
 * that 0x009d0918 owns the startup splash rather than the gameplay window. */
void Sys_CreateSplashWindow(void)
{
    enum {
        SYS_SPLASH_ICON_RESOURCE = 133,
        SYS_SPLASH_WIDTH = 320,
        SYS_SPLASH_HEIGHT = 100
    };
    WNDCLASSA wc;
    int sw;
    int sh;
    HBITMAP hBitmap;
    HWND hImage;
    RECT rect;
    int w;
    int h;

    /* Retail sets a window-colour background brush and leaves every failure
     * path without cleanup (0x0046e346, 0x0046e394..0x0046e416). */
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = DefWindowProcA;
    wc.hInstance = g_wv.hInstance;
    wc.hIcon = LoadIconA(g_wv.hInstance, MAKEINTRESOURCEA(SYS_SPLASH_ICON_RESOURCE));
    wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "CoD Splash Screen";
    if (!RegisterClassA(&wc))
        return;

    /* Retail centres on the full-screen client area (SM_CXFULLSCREEN and
     * SM_CYFULLSCREEN, 0x0046e36f/0x0046e373), not the whole screen. */
    sw = GetSystemMetrics(SM_CXFULLSCREEN);
    sh = GetSystemMetrics(SM_CYFULLSCREEN);

    hBitmap = (HBITMAP)LoadImageA(NULL, "coduo.bmp", IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);
    if (!hBitmap)
        return;

    sysSplashWindow = CreateWindowExA(WS_EX_APPWINDOW, "CoD Splash Screen", "CoD:United Offensive Multiplayer",
                                      WS_POPUP | WS_BORDER | WS_SYSMENU,
                                      (sw - SYS_SPLASH_WIDTH) / 2, (sh - SYS_SPLASH_HEIGHT) / 2,
                                      SYS_SPLASH_WIDTH, SYS_SPLASH_HEIGHT,
                                      NULL, NULL, g_wv.hInstance, NULL);
    if (!sysSplashWindow)
        return;

    hImage = CreateWindowExA(0, "Static", NULL, WS_CHILD | WS_VISIBLE | SS_BITMAP,
                             0, 0, SYS_SPLASH_WIDTH, SYS_SPLASH_HEIGHT,
                             (HWND)sysSplashWindow, NULL, g_wv.hInstance, NULL);
    if (!hImage)
        return;

    SendMessageA(hImage, STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)hBitmap);

    GetWindowRect(hImage, &rect);
    w = rect.right - rect.left;
    h = rect.bottom - rect.top;
    SetWindowPos((HWND)sysSplashWindow, NULL, (sw - w) / 2, (sh - h) / 2, w, h, SWP_NOZORDER);
}

/* Source: CoDUOMP.exe 0x0046e480..0x0046e4a8.
 * Name: exact same-module Mac symbol Sys_DestroySplashWindow. */
void Sys_DestroySplashWindow(void)
{
    if (sysSplashWindow) {
        ShowWindow((HWND)sysSplashWindow, SW_HIDE);
        DestroyWindow((HWND)sysSplashWindow);
        sysSplashWindow = NULL;
    }
}

/* Source: CoDUOMP.exe 0x0046e4b0..0x0046e4ce. Windows-only role name: shows and immediately paints the existing
 * startup splash window. */
void Sys_ShowSplashWindow(void)
{
    if (sysSplashWindow != NULL) {
        ShowWindow((HWND)sysSplashWindow, SW_SHOW);
        UpdateWindow((HWND)sysSplashWindow);
    }
}

/* Source: CoDUOMP.exe 0x0046e4d0..0x0046e4e2.
 * Name: exact same-module Mac symbol Sys_HideSplashWindow. */
void Sys_HideSplashWindow(void)
{
    if (sysSplashWindow != NULL)
        ShowWindow((HWND)sysSplashWindow, SW_HIDE);
}
#endif
