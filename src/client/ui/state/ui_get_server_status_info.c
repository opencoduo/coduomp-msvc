#include <string.h>

#include "../module/ui_functions.h"

// Source: uo_ui_mp_x86.dll 0x4000e050..0x4000e36e (Q3 UI_GetServerStatusInfo
// shape: line rows filled through info->numLines, player numbers in pings).
qboolean UI_GetServerStatusInfo(const char *serverAddress, uiServerStatusInfo_t *info)
{
    char *p, *score, *ping, *name;
    int i, len;

    if (!info) {
        trap_LAN_ServerStatus(serverAddress, NULL, 0);
        return qfalse;
    }
    memset(info, 0, sizeof(*info));
    if (trap_LAN_ServerStatus(serverAddress, info->text, sizeof(info->text))) {
        Q_strncpyz(info->address, serverAddress, sizeof(info->address));
            p = info->text;
        info->numLines = 0;
        info->lines[info->numLines].column[0] = "address";
        info->lines[info->numLines].column[1] = "";
        info->lines[info->numLines].column[2] = "";
        info->lines[info->numLines].column[3] = info->address;
        info->numLines++;
        // get the cvars
        while (p && *p) {
            p = strchr(p, '\\');
            if (!p) break;
            *p++ = '\0';
            if (*p == '\\')
                break;
            info->lines[info->numLines].column[0] = p;
            info->lines[info->numLines].column[1] = "";
            info->lines[info->numLines].column[2] = "";
            p = strchr(p, '\\');
            if (!p) break;
            *p++ = '\0';
            info->lines[info->numLines].column[3] = p;

            info->numLines++;
            if (info->numLines >= UI_SERVER_STATUS_MAX_LINES)
                break;
        }
        // get the player list
        if (info->numLines < UI_SERVER_STATUS_MAX_LINES - 3) {
            // empty line
            info->lines[info->numLines].column[0] = "";
            info->lines[info->numLines].column[1] = "";
            info->lines[info->numLines].column[2] = "";
            info->lines[info->numLines].column[3] = "";
            info->numLines++;
            // header
            info->lines[info->numLines].column[0] = "@EXE_SV_INFO_NUM";
            info->lines[info->numLines].column[1] = "@EXE_SV_INFO_SCORE";
            info->lines[info->numLines].column[2] = "@EXE_SV_INFO_PING";
            info->lines[info->numLines].column[3] = "@EXE_SV_INFO_NAME";
            info->numLines++;
            // parse players
            i = 0;
            len = 0;
            while (p && *p) {
                if (*p == '\\')
                    *p++ = '\0';
                if (!p)
                    break;
                score = p;
                p = strchr(p, ' ');
                if (!p)
                    break;
                *p++ = '\0';
                ping = p;
                p = strchr(p, ' ');
                if (!p)
                    break;
                *p++ = '\0';
                name = p;
                Com_sprintf(&info->pings[len], sizeof(info->pings) - len, "%d", i);
                info->lines[info->numLines].column[0] = &info->pings[len];
                len += strlen(&info->pings[len]) + 1;
                info->lines[info->numLines].column[1] = score;
                info->lines[info->numLines].column[2] = ping;
                info->lines[info->numLines].column[3] = name;
                info->numLines++;
                if (info->numLines >= UI_SERVER_STATUS_MAX_LINES)
                    break;
                p = strchr(p, '\\');
                if (!p)
                    break;
                *p++ = '\0';
                //
                i++;
            }
        }
        UI_SortServerStatusInfo(info);
        return qtrue;
    }
    return qfalse;
}
