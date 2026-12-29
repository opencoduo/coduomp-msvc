#include "system_info.h"

#include "system_localization.h"

#include <windows.h>

#ifndef SYS_DIALOG_RESULT_YES
#define SYS_DIALOG_RESULT_YES 6
#endif
enum {
    SYS_INFO_CVAR_FLAGS = 65,
    SYS_INFO_MEMORY_TOLERANCE_MB = 32,
    SYS_INFO_VIDEO_MEMORY_TOLERANCE_MB = 16,
    SYS_RECONFIGURE_DIALOG_FLAGS = 68
};

#define SYS_INFO_CPU_RATIO_MAXIMUM 1.1f
#define SYS_INFO_CPU_RATIO_MINIMUM 0.9f

/* win_main region-1 statics, laid out by c1 name key. sys_info (0x009cf1d8..0x009cf1e7)
 * holds a double, so it is 8-aligned; Sys_GetInfo copies it as one record. */
static cvar_t *sys_cpuMHz; /* original 0x009cf2ec */
static cvar_t *sys_sysMB;  /* original 0x009cf1d0 */
static cvar_t *sys_vidMB;  /* original 0x009cf2f0 */
static sys_info_t sys_info;

/* Source: CoDUOMP.exe 0x0046a960..0x0046a983. The same-version Mac
 * Sys_GetInfo at code+0x00003be0 independently stores the double at +0x00 and
 * the two memory dwords at +0x08/+0x0c. */
void Sys_GetInfo(sys_info_t *info)
{
    *info = sys_info;
}

/* Source: CoDUOMP.exe 0x0046a990..0x0046a9be.
 * Name: exact same-module Mac symbol Sys_UpdateForConfigChange. */
qboolean Sys_UpdateForConfigChange(void)
{
    return MessageBoxA(NULL, Sys_LocalizeString("WIN_CONFIGURE_UPDATED_BODY"),
                       Sys_LocalizeString("WIN_CONFIGURE_UPDATED_TITLE"),
                       SYS_RECONFIGURE_DIALOG_FLAGS) == SYS_DIALOG_RESULT_YES;
}

/* Source: CoDUOMP.exe 0x0046a9c0..0x0046aa3e.
 * Name: exact same-module Mac symbol Sys_ConfigureChecksumChanged. The
 * original compiler carries checksum in EBX. */
qboolean Sys_ConfigureChecksumChanged(int32_t checksum)
{
    qboolean reconfigure = qfalse;
    cvar_t *const archivedChecksum =
        Cvar_Get("sys_configSum", "0", SYS_INFO_CVAR_FLAGS);

    if (archivedChecksum->integer != 0 &&
        archivedChecksum->integer != checksum) {
        reconfigure = Sys_UpdateForConfigChange();
    }

    if (archivedChecksum->integer == 0 ||
        archivedChecksum->integer != checksum) {
        Cvar_Set("sys_configSum", va("%i", checksum));
    }

    return reconfigure;
}

/* Source: CoDUOMP.exe 0x0046aa40..0x0046aa85.
 * Name: exact same-module Mac symbol Sys_RegisterInfoCvars. */
void Sys_RegisterInfoCvars(void)
{
    sys_cpuMHz = Cvar_Get("sys_cpuMHz", "0", SYS_INFO_CVAR_FLAGS);
    sys_sysMB = Cvar_Get("sys_sysMB", "0", SYS_INFO_CVAR_FLAGS);
    sys_vidMB = Cvar_Get("sys_vidMB", "0", SYS_INFO_CVAR_FLAGS);
}

/* Source: CoDUOMP.exe 0x0046aa90..0x0046aabb.
 * Role name: gathers the four platform hardware values later consumed by
 * Sys_GetInfo, Sys_InfoChanged, and renderer setup. */
void Sys_InitHardwareInfo(void)
{
    sys_info.cpuFrequencyMHz = Sys_GetCpuFrequencyMHz();
    sys_info.physicalMemoryMB = Sys_GetPhysicalMemoryMB();
    sys_info.videoMemoryMB = Sys_GetVideoMemoryMB();
    sysSseSupported = Sys_DetectSSESupport();
}

/* Source: CoDUOMP.exe 0x0046aac0..0x0046aaf8.
 * Name: exact same-module Mac symbol Sys_UpdateForInfoChange. */
qboolean Sys_UpdateForInfoChange(void)
{
    Sys_ArchiveInfo(0);
    return MessageBoxA(NULL, Sys_LocalizeString("WIN_COMPUTER_CHANGE_BODY"),
                       Sys_LocalizeString("WIN_COMPUTER_CHANGE_TITLE"),
                       SYS_RECONFIGURE_DIALOG_FLAGS) == SYS_DIALOG_RESULT_YES;
}

/* Source: CoDUOMP.exe 0x0046ab00..0x0046abf3.
 * Name: exact same-module Mac symbol Sys_InfoChanged. */
qboolean Sys_InfoChanged(void)
{
    Sys_RegisterInfoCvars();

    /* The float ratios widen to the double constants at 0x005b9ea0 (1.1f)
     * and 0x005b9e98 (0.9f). Named double locals here would make LTCG track
     * this function's stack alignment under WinMain and save ESI in the
     * prolog; retail saves it only around the memory bound (0x0046ab8c). */
    if ((double)sys_cpuMHz->value >
            sys_info.cpuFrequencyMHz * SYS_INFO_CPU_RATIO_MAXIMUM ||
        (double)sys_cpuMHz->value <
            sys_info.cpuFrequencyMHz * SYS_INFO_CPU_RATIO_MINIMUM) {
        return Sys_UpdateForInfoChange();
    }

    if (sys_sysMB->integer >
            sys_info.physicalMemoryMB + SYS_INFO_MEMORY_TOLERANCE_MB ||
        sys_sysMB->integer <
            sys_info.physicalMemoryMB - SYS_INFO_MEMORY_TOLERANCE_MB) {
        return Sys_UpdateForInfoChange();
    }

    if (sys_vidMB->integer >
            sys_info.videoMemoryMB + SYS_INFO_VIDEO_MEMORY_TOLERANCE_MB ||
        sys_vidMB->integer <
            sys_info.videoMemoryMB - SYS_INFO_VIDEO_MEMORY_TOLERANCE_MB) {
        return Sys_UpdateForInfoChange();
    }

    return qfalse;
}

/* Source: CoDUOMP.exe 0x0046ac00..0x0046acc2.
 * Name: exact same-module Mac symbol Sys_ArchiveInfo. */
void Sys_ArchiveInfo(int32_t checksum)
{
    Sys_RegisterInfoCvars();
    Cvar_Set("sys_cpuMHz", va("%lg", sys_info.cpuFrequencyMHz));
    Cvar_Set("sys_sysMB", va("%i", sys_info.physicalMemoryMB));
    Cvar_Set("sys_vidMB", va("%i", sys_info.videoMemoryMB));
    Cvar_Set("sys_configSum", va("%i", checksum));
}
