#include "../q_shared.h"

#include "cgame.h"
#include "debug_lines.h"
#include "../renderer/renderer_api.h"
#include "../effects/fx_api.h"

#include <string.h>

enum {
    STATMON_SHADER_LOAD_MODE = 1
};

/* statmon's region-1 .bss: the entry array at 0x009cd328 and the count at 0x009cd528.
 * Every reference is in this unit (other units reach them through inlined StatMon calls). The original names
 * are unknown; `stats`/`numStats` (after Mac StatMon_GetStatsArray) give retail's name-hashed order. */
static statmon_entry_t stats[STATMON_ENTRY_CAPACITY];
static int32_t numStats;

/* Source: CoDUOMP.exe 0x00457300..0x0045739f.
 * Name and source structure: exact same-module Mac symbol StatMon_Warning.
 * The Windows compiler inlines Sys_Milliseconds and the internal
 * StatMon_UpdateEntry body whose invalid-index diagnostic survives here. */
void StatMon_Warning(int32_t entryIndex, int32_t durationMsec,
                     const char *shaderName)
{
    if (!com_statmon->integer)
        return;

    if (entryIndex < 0 || entryIndex >= sizeof(stats) / sizeof(stats[0]))
        Com_Error(ERR_DROP, "\x15" "StatMon_UpdateEntry: invalid entry '%i'\n", entryIndex);

    stats[entryIndex].expireTime = Sys_Milliseconds() + durationMsec;
    /* Retail calls renderer export slot 5 (0x0045737d). */
    if (!stats[entryIndex].shaderHandle && cls.rendererStarted)
        stats[entryIndex].shaderHandle = re.RegisterShaderNoMip(shaderName, STATMON_SHADER_LOAD_MODE);

    if (entryIndex >= numStats)
        numStats = entryIndex + 1;
}

/* Source: CoDUOMP.exe 0x004573a0..0x004573af. Name and outputs: exact same-module Mac
 * symbol StatMon_GetStatsArray. */
void StatMon_GetStatsArray(statmon_entry_t **entries, int32_t *entryCount)
{
    *entries = stats;
    *entryCount = numStats;
}

/* Source: CoDUOMP.exe 0x004573b0..0x004573c6. Name and 512-byte clear: exact same-module Mac symbol
 * StatMon_Reset. */
void StatMon_Reset(void)
{
    memset(stats, 0, sizeof(stats));
    numStats = 0;
}
