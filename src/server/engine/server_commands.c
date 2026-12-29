#ifndef SERVER_COMMANDS_C_DECLS
#define SERVER_COMMANDS_C_DECLS
#include "server_commands.h"

#include "qcommon/msg_delta.h"
#include "qcommon/net_text.h"
#include "qcommon/qcommon_runtime_types.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

enum {
    SERVER_COMMAND_RING_MASK = MAX_RELIABLE_COMMANDS - 1,
    SERVER_COMMAND_UNRELIABLE_BACKLOG_LIMIT = 32,
    SERVER_COMMAND_OVERFLOW_BACKLOG = MAX_RELIABLE_COMMANDS + 1,
    SERVER_COMMAND_FORMAT_BUFFER_SIZE = 32768,
    SERVER_EXPANDED_NEWLINES_SIZE = 1024
};

extern serverStatic_t svs;
extern cvar_t *dedicated;
extern cvar_t *sv_maxclients;

void Com_Printf(const char *format, ...);
#endif /* SERVER_COMMANDS_C_DECLS */

#if !defined(SERVER_COMMANDS_C_PIECE) || SERVER_COMMANDS_C_PIECE == 1
/* Retail 0x009cd530; external so the comparator can name it. */

/*
 * Complete server reliable-command subsystem shared by both engines.
 * Windows CoDUOMP.exe retains the first six bodies at
 * 0x00460a60..0x00460f3d and the three snapshot-delivery bodies at
 * 0x00464580..0x00464745.  Linux coduo_lnxded retains them at
 * 0x08092980..0x0809308e and 0x08096937..0x08096b4a.  The algorithms,
 * field widths, signed sequence comparisons, constants, strings, and
 * side effects agree.  Linux calls its standalone
 * SV_SetClientDeferredDropReason at 0x0808bbff where Windows inlines the
 * same two guards and assignment; the common source keeps that body inline.
 */

char *SV_ExpandNewlines(const char *input)
{
    static char string[SERVER_EXPANDED_NEWLINES_SIZE]; /* Quake 3 name; sv_main region 1 at 0x009cd530 */
    int32_t l;

    /* Retail 0x00460a68: unsigned compare against sizeof - 3. */
    l = 0;
    while (*input && l < sizeof(string) - 3) {
        if (*input == '\n') {
            string[l++] = '\\';
            string[l++] = 'n';
        } else if (*input != '\x14' && *input != '\x15') {
            string[l++] = *input;
        }
        input++;
    }
    string[l] = '\0';
    return string;
}

qboolean SV_IsFirstTokenEqual(const char *str1, const char *str2)
{
    while (*str1 != '\0' && *str2 != '\0' &&
           *str1 != ' ' && *str2 != ' ') {
        if (*str1 != *str2) {
            return qfalse;
        }
        ++str1;
        ++str2;
    }

    if (*str1 != '\0' && *str1 != ' ') {
        return qfalse;
    }
    return (*str2 == '\0' || *str2 == ' ') ? qtrue : qfalse;
}

int32_t SV_CanReplaceServerCommand(client_t *client,
                                   const char *command)
{
    int32_t sequence;
    int32_t index;

    for (sequence = client->reliableSent + 1;
         sequence <= client->reliableSequence;
         ++sequence) {
        index = sequence & SERVER_COMMAND_RING_MASK;
        if (!client->reliableCommands[index].reliable) {
            continue;
        }
        if (command[0] != client->reliableCommands[index].commandText[0]) {
            continue;
        }
        if (command[0] >= 'x' && command[0] <= 'z') {
            continue;
        }

        if (!strcmp(command + 1, client->reliableCommands[index].commandText + 1)) {
            return sequence;
        }

        switch (command[0]) {
        case 'a':
        case 'b':
        case 'o':
        case 'p':
        case 'q':
        case 'r':
        case 't':
            return sequence;
        case 'd':
        case 'v':
            if (SV_IsFirstTokenEqual(command + 2, client->reliableCommands[index].commandText + 2)) {
                return sequence;
            }
            break;
        default:
            break;
        }
    }

    return -1;
}

void SV_CullIgnorableServerCommands(client_t *client)
{
    int32_t to;
    int32_t from;
    int32_t toIndex;
    int32_t fromIndex;

    to = client->reliableSent + 1;
    for (from = to; from <= client->reliableSequence; from++) {
        fromIndex = from & SERVER_COMMAND_RING_MASK;
        if (!client->reliableCommands[fromIndex].reliable) {
            continue;
        }
        toIndex = to & SERVER_COMMAND_RING_MASK;
        if (toIndex != fromIndex) {
            client->reliableCommands[toIndex] = client->reliableCommands[fromIndex];
        }
        to++;
    }
    client->reliableSequence = to - 1;
}

void SV_AddServerCommand(client_t *client, qboolean reliable,
                         const char *command)
{
    int32_t sequence;
    int32_t index;

    if (client->isTestClient != qfalse) {
        return;
    }

    if (client->reliableSequence - client->reliableAcknowledge >=
            SERVER_COMMAND_UNRELIABLE_BACKLOG_LIMIT ||
        client->state != CS_ACTIVE) {
        SV_CullIgnorableServerCommands(client);
        if (reliable == qfalse) {
            return;
        }
    }

    /* Retail 0x460cd0 lays out the replacement shift as the fallthrough. */
    sequence = SV_CanReplaceServerCommand(client, command);
    if (sequence >= 0) {
        int32_t nextSequence;

        for (nextSequence = sequence + 1;
             nextSequence <= client->reliableSequence;
             ++nextSequence, ++sequence) {
            client->reliableCommands[
                sequence & SERVER_COMMAND_RING_MASK] =
                client->reliableCommands[
                    nextSequence & SERVER_COMMAND_RING_MASK];
        }
    } else {
        ++client->reliableSequence;
    }

    if (client->reliableSequence - client->reliableAcknowledge ==
        SERVER_COMMAND_OVERFLOW_BACKLOG) {
        Com_Printf("===== pending server commands =====\n");
        for (sequence = client->reliableAcknowledge + 1;
             sequence <= client->reliableSequence;
             ++sequence) {
            Com_Printf("cmd %5d: %8d: %s\n", sequence,
                       client->reliableCommands[sequence & SERVER_COMMAND_RING_MASK].enqueueTime,
                       client->reliableCommands[sequence & SERVER_COMMAND_RING_MASK].commandText);
        }
        Com_Printf("cmd %5d: %8d: %s\n", sequence,
                   svs.realTime, command);
        NET_OutOfBandPrint(NS_SERVER, client->netchan.remoteAddress,
                           "disconnect");
        if (client->state != CS_ZOMBIE &&
            client->deferredDropReason == NULL) {
            client->deferredDropReason = "EXE_SERVERCOMMANDOVERFLOW";
        }
        reliable = qtrue;
        command = "w \"EXE_SERVERCOMMANDOVERFLOW\"";
    }

    index = client->reliableSequence & SERVER_COMMAND_RING_MASK;
    MSG_WriteReliableCommandToBuffer(command, client->reliableCommands[index].commandText,
                                     sizeof(client->reliableCommands[index].commandText));
    client->reliableCommands[index].enqueueTime = svs.realTime;
    client->reliableCommands[index].reliable = reliable;
}

void SV_SendServerCommand(client_t *client, qboolean reliable,
                          const char *format, ...)
{
    char command[SERVER_COMMAND_FORMAT_BUFFER_SIZE];
    va_list arguments;
    int32_t clientNum;
    client_t *broadcastClient;

    va_start(arguments, format);
    vsprintf(command, format, arguments);
    va_end(arguments);

    if (client != NULL) {
        SV_AddServerCommand(client, reliable, command);
        return;
    }

    /* hack to echo broadcast prints to console */
    if (dedicated->integer && !strncmp(command, "print", 5))
        Com_Printf("broadcast: %s\n", SV_ExpandNewlines(command));

    /* send the data to all relevant clients */
    for (clientNum = 0, broadcastClient = svs.clients; clientNum < sv_maxclients->integer; clientNum++, broadcastClient++) {
        if (broadcastClient->state < CS_PRIMED)
            continue;
        SV_AddServerCommand(broadcastClient, reliable, command);
    }
}
#endif

#if !defined(SERVER_COMMANDS_C_PIECE) || SERVER_COMMANDS_C_PIECE == 2
void SV_UpdateServerCommandsToClient(client_t *client,
                                     msg_t *message)
{
    int32_t sequence;

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    for (sequence = client->reliableAcknowledge + 1;
         sequence <= client->reliableSequence;
         ++sequence) {
        MSG_WriteByte(message, SERVER_SVC_SERVER_COMMAND);
        MSG_WriteLong(message, sequence);
        MSG_WriteString(
            message,
            client->reliableCommands[
                sequence & SERVER_COMMAND_RING_MASK].commandText);
    }

    client->reliableSent = client->reliableSequence;
}

void SV_UpdateServerCommandsToClient_PreventOverflow(
    client_t *client, msg_t *message, int32_t maxBytes)
{
    int32_t sequence = client->reliableAcknowledge + 1;

    /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
    while (sequence <= client->reliableSequence) {
        const char *const command =
            client->reliableCommands[
                sequence & SERVER_COMMAND_RING_MASK].commandText;
        const int32_t commandBytes = (int32_t)strlen(command) + 6;

        if (message->cursize + commandBytes >= maxBytes) {
            break;
        }

        MSG_WriteByte(message, SERVER_SVC_SERVER_COMMAND);
        MSG_WriteLong(message, sequence);
        MSG_WriteString(message, command);
        ++sequence;
    }

    --sequence;
    if (sequence > client->reliableSent) {
        client->reliableSent = sequence;
    }
}

void SV_PrintServerCommandsForClient(client_t *client)
{
    int32_t sequence;

    Com_Printf(
        "-- Unacknowledged Server Commands for client %i:%s --\n",
        (int32_t)(client - svs.clients), client->name);

    for (sequence = client->reliableAcknowledge + 1;
         sequence <= client->reliableSequence;
         ++sequence) {
        Com_Printf("cmd %5d: %8d: %s\n", sequence,
                   client->reliableCommands[sequence & SERVER_COMMAND_RING_MASK].enqueueTime,
                   client->reliableCommands[sequence & SERVER_COMMAND_RING_MASK].commandText);
    }

    Com_Printf("----------");
}
#endif
