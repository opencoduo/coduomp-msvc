#include "netchan.h"
#include "net_profile_services.h"


#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum {
    NET_SHOWPROFILE_PACKETS = 2,
    NET_PROFILE_SAMPLE_WINDOW_MILLISECONDS = 1000,
    NET_PROFILE_RATE_UPDATE_MILLISECONDS = 100,
    NET_PROFILE_EMPTY_MIN_BYTES = 9999
};

#define net_profileMillisecondsToSeconds 0.001f

void Com_Printf(const char *format, ...);
void Sys_OutOfMemory(void);
int Sys_Milliseconds(void);

extern cvar_t *com_cl_running;
extern cvar_t *com_sv_running;

/* This original string table is consumed by both the transport and profile
 * subsystems.  CoDUOMP.exe stores it at 0x005c5cd0; coduo_lnxded stores it at
 * 0x080f0940. Defined first in the net_chan unit: retail emits "server" and
 * "client" as the first-appearing net_chan literals. */
const char *net_profileSocketNames[NET_PROFILE_SOCKET_NAME_COUNT] = {
    "client", "server"
};

/* NetProf_PrepProfiling's active-mode slot: explicit zero in this unit's region 2 (0x0389fd64, after msg's
 * msgInit). */
netProfileMode_t net_profileActiveMode = NET_PROFILE_OFF;

/*
 * Complete shared network-profiling core:
 *
 *                              Windows client       Linux dedicated
 * NetProf_PrepProfiling        0x0044cff0           0x08083884
 * NetProf_AddPacket            0x0044d0b0           0x08083973
 * NetProf_NewSendPacket        0x0044d110           0x080839f9
 * NetProf_NewRecievePacket     0x0044d160           0x08083a7a
 * NetProf_UpdateStatistics     0x0044d1c0           0x08083b00
 *
 * The retained binaries agree on allocation ownership, ring transitions,
 * sample aging, display strings, update timing, and byte-rate formula.  The
 * final rate expression remains live in x87 through its integer conversion.
 * The Windows contract uses PC=53 and the low dword of `_ftol2`'s signed-qword
 * result. Native wide arithmetic retains the expression until conversion.
 */

void NetProf_PrepProfiling(netProfileInfo_t **profile)
{
    if (net_profile->integer != 0) {
        if (net_profileActiveMode == NET_PROFILE_OFF) {
            if (com_sv_running->integer == 0 ||
                (com_cl_running->integer != 0 &&
                 net_profile->integer == NET_PROFILE_SERVER)) {
                net_profileActiveMode = NET_PROFILE_CLIENT;
            } else {
                net_profileActiveMode = NET_PROFILE_SERVER;
            }

            Com_Printf(
                "Net Profiling turned on: %s\n",
                net_profileSocketNames[
                    net_profileActiveMode - NET_PROFILE_CLIENT]);
        }

        if (*profile == NULL) {
            /* Retail clears the allocation without a NULL test (0x0044d056). */
            *profile = malloc(sizeof(**profile));
            memset(*profile, 0, sizeof(**profile));
        }
        return;
    }

    if (net_profileActiveMode != NET_PROFILE_OFF) {
        net_profileActiveMode = NET_PROFILE_OFF;
        Com_Printf("Net Profiling turned off\n");
    }
    if (*profile != NULL) {
        free(*profile);
        *profile = NULL;
    }
}

void NetProf_AddPacket(netProfileStream_t *profile, int32_t length,
                       qboolean fragmented)
{
    netProfileSample_t *sample;
    profile->ringIndex =
        (profile->ringIndex + 1) % NET_PROFILE_SAMPLE_COUNT;
    sample = &profile->samples[profile->ringIndex];
    sample->time = (int32_t)Sys_Milliseconds();
    sample->bytes = length;
    sample->fragmented = fragmented;
}

void NetProf_NewSendPacket(netchan_t *channel, int32_t length,
                           qboolean fragmented)
{
    if (net_profileActiveMode == NET_PROFILE_OFF) {
        return;
    }

    NetProf_AddPacket(&channel->profile->send, length, fragmented);
    if ((net_showprofile->integer & NET_SHOWPROFILE_PACKETS) != 0) {
        Com_Printf("%s send%s: %i\n",
                   net_profileSocketNames[channel->sock],
                   fragmented ? " fragment" : "", length);
    }
}

void NetProf_NewRecievePacket(netchan_t *channel, int32_t length,
                              qboolean fragmented)
{
    if (net_profileActiveMode == NET_PROFILE_OFF) {
        return;
    }

    NetProf_AddPacket(&channel->profile->receive, length, fragmented);
    if ((net_showprofile->integer & NET_SHOWPROFILE_PACKETS) != 0) {
        Com_Printf("%s recieve%s: %i\n",
                   net_profileSocketNames[channel->sock],
                   fragmented ? " fragment" : "", length);
    }
}

/* CoDUOMP.exe 0x0044d1c0: an elapsed time below one millisecond or no
 * remaining sample clears the rate without restamping lastRateCalcTime;
 * only the computed (or zero-byte) rate path restamps it. */
void NetProf_UpdateStatistics(netProfileStream_t *profile)
{
    int sampleCount = 0;
    int fragmentSampleCount = 0;
    int oldestSampleIndex = -1;
    int oldestSampleTime = (int)Sys_Milliseconds();
    int totalBytes = 0;
    int minBytes = NET_PROFILE_EMPTY_MIN_BYTES;
    int maxBytes = 0;
    int elapsedMilliseconds;
    int index;
    netProfileSample_t *sample;

    for (index = 0; index < NET_PROFILE_SAMPLE_COUNT; index++) {
        sample = &profile->samples[index];
        if (!sample->time)
            continue;
        if ((int)Sys_Milliseconds() > sample->time + NET_PROFILE_SAMPLE_WINDOW_MILLISECONDS)
            continue;

        sampleCount++;
        if (sample->fragmented)
            fragmentSampleCount++;
        if (sample->time < oldestSampleTime) {
            oldestSampleIndex = index;
            oldestSampleTime = sample->time;
        }
        totalBytes += sample->bytes;
        if (sample->bytes < minBytes)
            minBytes = sample->bytes;
        if (sample->bytes > maxBytes)
            maxBytes = sample->bytes;
    }

    if (!sampleCount) {
        profile->bytesPerSecond = 0;
        profile->lastRateCalcTime = 0;
        profile->sampleCount = 0;
        profile->fragmentSampleCount = 0;
        profile->fragmentPercent = 0;
        profile->maxBytes = 0;
        profile->minBytes = 0;
        return;
    }

    if (fragmentSampleCount)
        profile->fragmentPercent = fragmentSampleCount * 100 / sampleCount;
    else
        profile->fragmentPercent = 0;
    profile->maxBytes = maxBytes;
    profile->minBytes = minBytes;

    if (profile->lastRateCalcTime + NET_PROFILE_RATE_UPDATE_MILLISECONDS < (int)Sys_Milliseconds()) {
        elapsedMilliseconds = (int)Sys_Milliseconds() - oldestSampleTime;
        if (oldestSampleIndex != -1) {
            sample = &profile->samples[oldestSampleIndex];
            totalBytes -= sample->bytes;
            sampleCount--;
            if (sample->fragmented)
                fragmentSampleCount--;
        }

        if (elapsedMilliseconds >= 1 && sampleCount) {
            if (!totalBytes)
                profile->bytesPerSecond = 0;
            else
                profile->bytesPerSecond = (int)(totalBytes / (elapsedMilliseconds * net_profileMillisecondsToSeconds));
            profile->lastRateCalcTime = (int)Sys_Milliseconds();
        } else {
            profile->bytesPerSecond = 0;
        }
    }

    profile->sampleCount = sampleCount;
    profile->fragmentSampleCount = fragmentSampleCount;
}

/*
 * The command body is the final common member of the profiling subsystem.
 * CoDUOMP.exe 0x0044d420 selects CL_Netchan_PrintProfileStats when the active
 * mode is client and SV_Netchan_PrintProfileStats otherwise.  The dedicated
 * body at coduo_lnxded 0x08083e34 has no client mode and directly selects the
 * server printer.  NET_PROFILE_DUMP_STATS keeps that target ownership at the
 * engine boundary without duplicating the command's common state/error path.
 */
void Net_DumpProfile_f(void)
{
    if (net_profileActiveMode == NET_PROFILE_OFF) {
        Com_Printf(
            "Network profiling is not on. Set net_profile to turn on network profiling\n");
        return;
    }

    NET_PROFILE_DUMP_STATS();
}
