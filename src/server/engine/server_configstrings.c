#include "server_configstrings.h"

#include "qcommon/fx_types.h"
#include "qcommon/game_state_types.h"
#include "qcommon/q_memory.h"
#include "qcommon/q_string.h"
#include "qcommon/qcommon_runtime_types.h"
#include "server_commands.h"
#include "qcommon/server_runtime_types.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    SERVER_CONFIGSTRING_CHUNK_COPY_SIZE = 1000,
    SERVER_CONFIGSTRING_CHUNK_PAYLOAD_SIZE =
        SERVER_CONFIGSTRING_CHUNK_COPY_SIZE - 1
};

extern server_t sv;
extern serverStatic_t svs;
extern cvar_t *sv_maxclients;

void Com_Error(errorParm_t code, const char *format, ...);

/*
 * Complete server configstring subsystem shared by both engines:
 *
 *                                  Windows client       Linux dedicated
 * SV_SetConfigstring               0x0045ecf0           0x08090da8
 * SV_GetConfigstring               0x0045eee0           0x08090f8c
 * SV_GetConfigstringConst          0x0045ef40           0x08091016
 * SV_GetConfigValueForKey          0x0045ef60           0x08091042
 * SV_SetConfigValueForKey          0x0045efc0           0x080910b8
 *
 * The bodies agree on validation, storage ownership, chunking, wire commands,
 * table traversal, and error behavior.  In SV_SetConfigstring, Linux compares
 * the client state against CS_CONNECTED and takes the send path when greater;
 * that is the same CS_PRIMED-or-later test emitted by Windows.  The former
 * recovered Linux `state <= CS_PRIMED` condition was a transcription error.
 * The original key lookups call their platform CRT case-insensitive compare;
 * (_stricmp 0x0057e52f, called directly).
 */

void SV_SetConfigstring(int32_t index, const char *value)
{
    int32_t i;
    int32_t len;
    int32_t sent;
    int32_t remaining;
    const char *cmd;
    client_t *client;
    char buf[MAX_STRING_CHARS];

    if (index < 0 || index >= MAX_CONFIGSTRINGS) {
        Com_Error(ERR_DROP, "\x15" "SV_SetConfigstring: bad index %i\n", index);
    }

    if (!value) {
        value = "";
    }
    if (!strcmp(value, sv.configstrings[index])) {
        return;
    }

    Z_FreeInternal(sv.configstrings[index]);
    sv.configstrings[index] = CopyStringInternal(value);

    if (sv.state != SS_GAME && !sv.restarting) {
        return;
    }

    for (i = 0, client = svs.clients; i < sv_maxclients->integer; i++, client++) {
        if (client->state < CS_PRIMED) {
            continue;
        }
        len = strlen(value);
        if (len >= SERVER_CONFIGSTRING_CHUNK_COPY_SIZE) {
            sent = 0;
            remaining = len;
            while (remaining > 0) {
                if (sent == 0) {
                    cmd = "x";
                } else if (remaining < SERVER_CONFIGSTRING_CHUNK_COPY_SIZE) {
                    cmd = "z";
                } else {
                    cmd = "y";
                }
                Q_strncpyz(buf, &value[sent], SERVER_CONFIGSTRING_CHUNK_COPY_SIZE);
                SV_SendServerCommand(client, qtrue, "%s %i %s", cmd, index, buf);
                sent += SERVER_CONFIGSTRING_CHUNK_PAYLOAD_SIZE;
                remaining -= SERVER_CONFIGSTRING_CHUNK_PAYLOAD_SIZE;
            }
        } else {
            SV_SendServerCommand(client, qtrue, "d %i %s", index, value);
        }
    }
}

void SV_GetConfigstring(int32_t index, char *buffer, int32_t bufferSize)
{
    if (bufferSize < 1) {
        Com_Error(ERR_DROP,
                  "\x15" "SV_GetConfigstring: bufferSize == %i",
                  bufferSize);
    }
    if (index < 0 || index >= MAX_CONFIGSTRINGS) {
        Com_Error(ERR_DROP,
                  "\x15" "SV_GetConfigstring: bad index %i\n", index);
    }

    if (sv.configstrings[index] == NULL) {
        buffer[0] = '\0';
    } else {
        Q_strncpyz(buffer, sv.configstrings[index], bufferSize);
    }
}

const char *SV_GetConfigstringConst(int32_t index)
{
    const char *value;

    value = sv.configstrings[index];
    return value != NULL ? value : "";
}

const char *SV_GetConfigValueForKey(int32_t base, int32_t count,
                                    const char *key)
{
    int32_t slot;

    for (slot = 0; slot < count; ++slot) {
        const char *const storedKey = sv.configstrings[base + slot];
        if (storedKey[0] == '\0') {
            break;
        }
        if (!stricmp(key, storedKey)) {
            return sv.configstrings[base + count + slot];
        }
    }
    return "";
}

void SV_SetConfigValueForKey(int32_t base, int32_t count,
                             const char *key, const char *value)
{
    int32_t slot;
    for (slot = 0; slot < count; ++slot) {
        const char *const storedKey = sv.configstrings[base + slot];
        if (storedKey[0] == '\0') {
            SV_SetConfigstring(base + slot, key);
            break;
        }
        if (!stricmp(key, storedKey)) {
            break;
        }
    }

    if (slot == count) {
        Com_Error(ERR_DROP,
                  "\x15" "SV_SetConfigValueForKey: overflow");
    }
    SV_SetConfigstring(base + count + slot, value);
}
