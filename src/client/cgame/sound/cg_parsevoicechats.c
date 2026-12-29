// Source: uo_cgame_mp_x86.dll 0x300396f0..0x30039d25
//
// CG_ParseVoiceChats - load one .voice file into the fixed client voice-chat
// table. The former ClientSpawn label was a size-only server match.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "qcommon/com_parse.h"
#include "qcommon/com_sprintf.h"
#include "qcommon/q_string.h"

#include <stdint.h>
#include <string.h>

enum { CG_VOICE_FILE_BYTES = 0x4000, CG_VOICE_DEFAULT_ICON_SORT = 2 };

qboolean CG_ParseVoiceChats(const char *fileName, cgVoiceChatTable_t *table, int maxVoiceChats)
{
    int len, i, j;
    int f;
    char buf[CG_VOICE_FILE_BYTES];
    char **p, *ptr;
    char *token;
    cgVoiceChatEntry_t *voiceChats;

    len = trap_FS_FOpenFile(fileName, &f, FS_READ);
    if (!f) {
        trap_Print(va("^1voice chat file not found: %s\n", fileName));
        return qfalse;
    }
    if (len >= CG_VOICE_FILE_BYTES) {
        trap_Print(va("^1voice chat file too large: %s is %i, max allowed is %i", fileName, len, CG_VOICE_FILE_BYTES));
        trap_FS_FCloseFile(f);
        return qfalse;
    }

    trap_FS_Read(buf, len, f);
    buf[len] = 0;
    trap_FS_FCloseFile(f);

    ptr = buf;
    p = &ptr;

    Com_sprintf(table->fileName, sizeof(table->fileName), "%s", fileName);
    voiceChats = table->entries;
    for (i = 0; i < maxVoiceChats; i++)
        voiceChats[i].name[0] = 0;

    token = Com_Parse(p);
    if (!token || token[0] == 0)
        return qtrue;
    if (!Q_stricmp(token, "female")) {
        table->gender = CG_VOICE_GENDER_FEMALE;
    } else if (!Q_stricmp(token, "male")) {
        table->gender = CG_VOICE_GENDER_MALE;
    } else if (!Q_stricmp(token, "neuter")) {
        table->gender = CG_VOICE_GENDER_NEUTER;
    } else {
        trap_Print(va("^1expected gender not found in voice chat file: %s\n", fileName));
        return qfalse;
    }

    table->entryCount = 0;
    while (1) {
        token = Com_Parse(p);
        if (!token || token[0] == 0)
            return qtrue;
        Com_sprintf(voiceChats[table->entryCount].name, sizeof(voiceChats[table->entryCount].name), "%s", token);
        token = Com_Parse(p);
        /* Q3 form: the NULL test comes from the inlined Q_stricmp. The two
         * condition shapes here decide which Q_stricmpn sites LTCG inlines. */
        if (Q_stricmp(token, "{")) {
            trap_Print(va("^1expected { found %s in voice chat file: %s\n", token, fileName));
            return qfalse;
        }
        voiceChats[table->entryCount].variantCount = 0;
        j = voiceChats[table->entryCount].variantCount;
        while (1) {
            token = Com_Parse(p);
            if (!token || token[0] == 0)
                return qtrue;
            if (!Q_stricmp(token, "}"))
                break;
            voiceChats[table->entryCount].sounds[j] = trap_Com_SoundAliasString(token);
            token = Com_Parse(p);
            if (!token || token[0] == 0)
                return qtrue;
            Com_sprintf(voiceChats[table->entryCount].text[j], CG_VOICE_CHAT_TEXT, "%s", token);
            token = Com_ParseOnLine(p);
            if (!Q_stricmp(token, "}") || !token || !token[0]) {
                voiceChats[table->entryCount].icons[j] = trap_R_RegisterShader("headiconVoiceChat", CG_VOICE_DEFAULT_ICON_SORT);
                Com_UngetToken();
            } else {
                voiceChats[table->entryCount].icons[j] = trap_R_RegisterShader(token, CG_VOICE_DEFAULT_ICON_SORT);
                if (!voiceChats[table->entryCount].icons[j])
                    voiceChats[table->entryCount].icons[j] =
                        trap_R_RegisterShader("headiconVoiceChat", CG_VOICE_DEFAULT_ICON_SORT);
            }
            voiceChats[table->entryCount].variantCount++;
            j = voiceChats[table->entryCount].variantCount;
            if (j >= CG_MAX_VOICE_CHATS)
                break;
        }
        table->entryCount++;
        if (table->entryCount >= maxVoiceChats)
            break;
    }
    return qtrue;
}
