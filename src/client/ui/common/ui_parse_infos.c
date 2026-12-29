#include "../module/ui_functions.h"

#include <string.h>

enum {
    UI_INFO_BUFFER_SIZE = 1024,
    UI_INFO_MAX_NUMBER_RESERVE = 64
};

// Source: uo_ui_mp_x86.dll 0x40007e70..0x400080d3
// Role name: UI_ParseInfos; exact brace tokens, diagnostics, info-string setter,
// allocation reserve, and output-array behavior identify the shared UI parser.
int32_t UI_ParseInfos(char *buffer, int32_t maxInfos, char **infos)
{
    int32_t count = 0;

    for (;;) {
        char info[UI_INFO_BUFFER_SIZE];
        char key[UI_INFO_BUFFER_SIZE];
        char *token = Com_Parse(&buffer);

        if (*token == '\0') {
            break;
        }
        if (strcmp(token, "{") != 0) {
            Com_Printf("Missing { in info file\n");
            break;
        }
        if (count == maxInfos) {
            Com_Printf("Max infos exceeded\n");
            break;
        }

        info[0] = '\0';
        for (;;) {
            const char *value;

            token = Com_Parse(&buffer);
            if (*token == '\0') {
                Com_Printf("Unexpected end of info file\n");
                break;
            }
            if (strcmp(token, "}") == 0) {
                break;
            }
            Q_strncpyz(key, token, UI_INFO_BUFFER_SIZE);

            value = Com_ParseOnLine(&buffer);
            if (*value == '\0') {
                value = "<NULL>";
            }
            Info_SetValueForKey(info, key, value);
        }

        /* NOTE: extra space for the arena number (Q3 shape). */
        infos[count] = UI_Alloc(strlen(info) + strlen("\\num\\") + strlen(va("%d", UI_INFO_MAX_NUMBER_RESERVE)) + 1);
        if (infos[count]) {
            strcpy(infos[count], info);
            count++;
        }
    }

    return count;
}
