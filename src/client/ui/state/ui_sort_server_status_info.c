#include <stdlib.h>
#include <string.h>

#include "../module/ui_functions.h"



// Source: uo_ui_mp_x86.dll 0x4000ded0..0x4000e041 (Q3 shape).
void UI_SortServerStatusInfo(uiServerStatusInfo_t *info)
{
    int i, j, index;
    const char *tmp1, *tmp2;

    index = 0;
    for (i = 0; serverStatusCvars[i].name; i++) {
        for (j = 0; j < info->numLines; j++) {
            if (!info->lines[j].column[1] || info->lines[j].column[1][0]) {
                continue;
            }
            if (!Q_stricmp(serverStatusCvars[i].name, info->lines[j].column[0])) {
                // swap lines
                tmp1 = info->lines[index].column[0];
                tmp2 = info->lines[index].column[3];
                info->lines[index].column[0] = info->lines[j].column[0];
                info->lines[index].column[3] = info->lines[j].column[3];
                info->lines[j].column[0] = tmp1;
                info->lines[j].column[3] = tmp2;
                //
                if (strlen(serverStatusCvars[i].altName)) {
                    info->lines[index].column[0] = serverStatusCvars[i].altName;
                }
                if (serverStatusCvars[i].type == UI_STATUS_VALUE_BOOLEAN) {
                    if (atoi(info->lines[index].column[3])) {
                        info->lines[index].column[3] = "@EXE_YES";
                    } else {
                        info->lines[index].column[3] = "@EXE_NO";
                    }
                }
                if (serverStatusCvars[i].type == UI_STATUS_VALUE_FRIENDLY_FIRE) {
                    switch (atoi(info->lines[index].column[3])) {
                    /* Literal order follows these cases (retail .rdata); the
                     * blocks are emitted by descending value. */
                    case 1:
                        info->lines[index].column[3] = "@MENU_ON";
                        break;
                    case 2:
                        info->lines[index].column[3] = "@MENU_REFLECT";
                        break;
                    case 0:
                        info->lines[index].column[3] = "@MENU_SHARED";
                        break;
                    default:
                        info->lines[index].column[3] = "@MENU_OFF";
                        break;
                    }
                }
                index++;
            }
        }
    }
}
