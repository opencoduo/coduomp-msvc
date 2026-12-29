#include "q_command.h"

#include "q_checksum.h"
#include "q_memory.h"
#include "q_path.h"
#include "q_string.h"
#include "qcommon_limits.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>


enum {
    Q_COMMAND_PB_CONSOLE_OPCODE = 14,
    Q_COMMAND_PB_CONSOLE_CLIENT_NUM = -1
};

/* Host boundaries called by the original common command subsystem. */
void Com_Printf(const char *format, ...);
void Com_Error(errorParm_t code, const char *format, ...);
int32_t FS_ReadFile(const char *path, void **buffer);
void FS_FreeFile(void *buffer);
const char *Cvar_VariableString(const char *name);
qboolean Cvar_Command(void);
qboolean CL_GameCommand(void);
qboolean UI_GameCommand(void);
qboolean SV_GameCommand(void);
void CL_ForwardCommandToServer(const char *text);
extern cvar_t *com_cl_running;
extern cvar_t *com_sv_running;

cvar_t *Cvar_FindVar(const char *name);
void Sys_OutOfMemory(void);
#include "client/engine/platform/pbsdk.h"

#include "q_command_services.h"

/* Q3 file statics: retail's callers keep the inlined Cmd_Argc() load in EAX
 * and reuse it for the first inlined Cmd_Argv() check (SVC_Status 0x4613f6);
 * LTCG does that only for internal-linkage globals.  A static cmd_argv
 * likewise gives retail's Com_WriteConfig_f and CL_Ping_f bodies. */
static const char *cmd_argv[CMD_ARGUMENT_CAPACITY];  /* original 0x00964dc0 */
static int cmd_argc;                               /* original 0x009677c0 */
/* Quake 3 cmd.c file statics (cmd_args is 1024 bytes in retail: 0x009649b8..0x00964db8). */
static char cmd_args[MAX_STRING_CHARS];            /* original 0x009649b8 */
static cmd_function_t *cmd_functions;              /* original 0x00964db8 */
static char cmd_tokenized[CMD_TOKEN_BUFFER_CAPACITY]; /* original 0x009655c0 */
/* Quake 3 cmd.c `static char cmd_cmd[BIG_INFO_STRING];` (UO has no Cmd_Cmd): unreferenced, never emitted by MSVC.
 * Evidence: coduo_lnxded .bss 0x082364c0..0x082384c0, 8192 unreferenced bytes declared after cmd_args. Its c2 ordinal (+1 at cmd's end) is part of CM_LoadMap's numbering. */
static char cmd_cmd[BIG_INFO_STRING];
/* Quake 3 cmd.c's globals: retail keeps them in the cmd unit's common group (0x0493dd80 cmd_wait, 0x0493dda0
 * cmd_text_buf, 0x0494dda0 cmd_text), not in the common unit's. */
int32_t cmd_wait;
cbuf_t cmd_text;
char cmd_text_buf[CBUF_TEXT_CAPACITY];

/* Preserve this recovered boundary's validated input, state, and compatibility invariants. */

void Cmd_Wait_f(void)
{
    if (Cmd_Argc() == 2) {
        /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
        cmd_wait = atoi(Cmd_Argv(1));
    } else {
        cmd_wait = 1;
    }
}

void Cbuf_Init(void)
{
    cmd_text.data = cmd_text_buf;
    cmd_text.maxsize = (int32_t)sizeof(cmd_text_buf);
    cmd_text.cursize = 0;
}

/* Source: CoDUOMP.exe 0x0042bc10. Retail tests only the signed sum of the
 * current size and text length (0x0042bc2f). */
void Cbuf_AddText(const char *text)
{
    int32_t l;

    l = strlen(text);
    if (cmd_text.cursize + l >= cmd_text.maxsize) {
        Com_Printf("Cbuf_AddText: overflow\n");
        return;
    }
    memcpy(&cmd_text.data[cmd_text.cursize], text, l);
    cmd_text.cursize += l;
}

/* Source: CoDUOMP.exe 0x0042bc70..0x0042bceb. Retail tests only the signed
 * sum of the current size and text length plus newline (0x0042bc92). */
void Cbuf_InsertText(const char *text)
{
    int32_t len;
    int32_t i;

    len = strlen(text) + 1;
    if (len + cmd_text.cursize > cmd_text.maxsize) {
        Com_Printf("Cbuf_InsertText overflowed\n");
        return;
    }

    for (i = cmd_text.cursize - 1; i >= 0; i--)
        cmd_text.data[i + len] = cmd_text.data[i];

    memcpy(cmd_text.data, text, len - 1);
    cmd_text.data[len - 1] = '\n';
    cmd_text.cursize += len;
}

void Cbuf_ExecuteText(cbufExec_t executionMode, const char *text)
{
    switch (executionMode) {
    case EXEC_NOW:
        if (text && strlen(text) > 0) {
            Cmd_ExecuteString(text);
        } else {
            Cbuf_Execute();
        }
        break;
    case EXEC_INSERT:
        Cbuf_InsertText(text);
        break;
    case EXEC_APPEND:
        Cbuf_AddText(text);
        break;
    default:
        /* The leading control byte is present at CoDUOMP.exe 0x00596410 and
         * coduo_lnxded 0x080dcb00. */
        Com_Error(ERR_FATAL, "\x15" "Cbuf_ExecuteText: bad exec_when");
    }
}

void Cbuf_Execute(void)
{
    int32_t i;
    char *text;
    char line[CBUF_COMMAND_CAPACITY];
    int32_t quotes;

    while (cmd_text.cursize) {
        if (cmd_wait) {
            /* skip out while text still remains in buffer, leaving it
             * for next frame */
            cmd_wait--;
            break;
        }

        /* find a \n or ; line break */
        text = (char *)cmd_text.data;

        quotes = 0;
        for (i = 0; i < cmd_text.cursize; i++) {
            if (text[i] == '"')
                quotes++;
            if (!(quotes & 1) && text[i] == ';')
                break; /* don't break if inside a quoted string */
            if (text[i] == '\n' || text[i] == '\r')
                break;
        }

        if (i >= (CBUF_COMMAND_CAPACITY - 1))
            i = CBUF_COMMAND_CAPACITY - 1;

        memcpy(line, text, i);
        line[i] = 0;

        /* delete the text from the command buffer and move remaining
         * commands down; this is necessary because commands (exec) can
         * insert data at the beginning of the text buffer */
        if (i == cmd_text.cursize) {
            cmd_text.cursize = 0;
        } else {
            i++;
            cmd_text.cursize -= i;
            memmove(text, text + i, cmd_text.cursize);
        }

        /* execute the command line */
        Cmd_ExecuteString(line);
    }
}

void Cmd_Exec_f(void)
{
    char filename[MAX_QPATH];
    void *fileBuffer;
    int32_t fileLength;
    const cvar_t *consoleLockout;

    if (Cmd_Argc() != 2) {
        Com_Printf("exec <filename> : execute a script file\n");
        return;
    }

    Q_strncpyz(filename, Cmd_Argv(1), (int32_t)sizeof(filename));
    Com_DefaultExtension(filename, (int32_t)sizeof(filename), ".cfg");
    fileLength = FS_ReadFile(filename, &fileBuffer);

    if (fileBuffer == NULL) {
        Com_Printf("couldn't exec %s\n", Cmd_Argv(1));
        return;
    }

    Com_Printf("execing %s\n", Cmd_Argv(1));
    consoleLockout =
        Cvar_FindVar("sv_console_lockout");
    if (consoleLockout != NULL && consoleLockout->integer != 0) {
        const int32_t checksum =
            (int32_t)Com_BlockChecksum(fileBuffer, fileLength);
        Cbuf_InsertText(
            va("say Server exec: %s, size: %i, checksum: %i",
               filename, fileLength, checksum));
    }

    Cbuf_InsertText((const char *)fileBuffer);
    FS_FreeFile(fileBuffer);
}

void Cmd_ShowChecksum_f(void)
{
    char filename[MAX_QPATH];
    void *fileBuffer;
    int32_t fileLength;
    int32_t checksum;

    if (Cmd_Argc() != 2) {
        Com_Printf(
            "showchecksum <filename> : prints size and checksum of a file\n");
        return;
    }

    Q_strncpyz(filename, Cmd_Argv(1), (int32_t)sizeof(filename));
    Com_DefaultExtension(filename, (int32_t)sizeof(filename), ".cfg");
    fileLength = FS_ReadFile(filename, &fileBuffer);

    if (fileBuffer == NULL) {
        Com_Printf("couldn't find %s\n", Cmd_Argv(1));
        return;
    }

    checksum =
        (int32_t)Com_BlockChecksum(fileBuffer, fileLength);
    Com_Printf("ShowChecksum: %s, size: %i, checksum: %i",
               filename, fileLength, checksum);
    FS_FreeFile(fileBuffer);
}

void Cmd_Vstr_f(void)
{
    const char *v;

    if (Cmd_Argc() != 2) {
        Com_Printf("vstr <variablename> : execute a variable command\n");
        return;
    }

    v = Cvar_VariableString(Cmd_Argv(1));
    Cbuf_InsertText(va("%s\n", v));
}

void Cmd_Echo_f(void)
{
    int32_t argumentIndex;
    for (argumentIndex = 1;
         argumentIndex < Cmd_Argc();
         ++argumentIndex) {
        Com_Printf("%s ", Cmd_Argv(argumentIndex));
    }
    Com_Printf("\n");
}

int32_t Cmd_Argc(void)
{
    return cmd_argc;
}

const char *Cmd_Argv(int32_t argumentIndex)
{
    if ((unsigned)argumentIndex >= (unsigned)cmd_argc)
        return "";
    return cmd_argv[argumentIndex];
}

void Cmd_ArgvBuffer(int32_t argumentIndex, char *buffer,
                    int32_t bufferLength)
{
    Q_strncpyz(buffer, Cmd_Argv(argumentIndex), bufferLength);
}

/* Source: CoDUOMP.exe 0x0042c190..0x0042c216. Retail concatenates with
 * unbounded strcat (0x0042c1c7, 0x0042c1ec). */
char *Cmd_Args(int32_t firstArgument)
{
    int32_t i;

    cmd_args[0] = 0;
    for (i = firstArgument; i < cmd_argc; i++) {
        strcat(cmd_args, cmd_argv[i]);
        if (i != cmd_argc - 1)
            strcat(cmd_args, " ");
    }
    return cmd_args;
}

void Cmd_ArgsBuffer(char *buffer, int32_t bufferLength)
{
    Q_strncpyz(buffer, Cmd_Args(1), bufferLength);
}

void Cmd_TokenizeString2(const char *text, int32_t maxTokens)
{
    char *token;
    cmd_argc = 0;
    if (text == NULL) {
        return;
    }

    /* Retail tokenizes straight into the token buffer with no length test
     * (0x0042c258). */
    token = cmd_tokenized;
    while (cmd_argc != CMD_ARGUMENT_CAPACITY) {
        --maxTokens;
        if (maxTokens == 0) {
            if (*text == '\0') {
                return;
            }

            cmd_argv[cmd_argc++] = token;
            while (*text != '\0') {
                *token++ = *text++;
            }
            *token = '\0';
            return;
        }

        for (;;) {
            while (*text != '\0' && (int8_t)*text <= (int8_t)' ') {
                ++text;
            }

            if (*text == '\0') {
                return;
            }
            if (text[0] == '/' && text[1] == '/') {
                return;
            }
            if (text[0] != '/' || text[1] != '*') {
                break;
            }

            while (*text != '\0' &&
                   (text[0] != '*' || text[1] != '/')) {
                ++text;
            }
            if (*text == '\0') {
                return;
            }
            text += 2;
        }

        if (*text == '"') {
            cmd_argv[cmd_argc++] = token;
            ++text;
            while (*text != '\0' && *text != '"') {
                *token++ = *text++;
            }
            *token++ = '\0';

            if (*text == '\0') {
                return;
            }
            ++text;
            if (*text == '\0') {
                return;
            }
            if ((int8_t)*text <= (int8_t)' ') {
                ++text;
            }
        } else {
            cmd_argv[cmd_argc++] = token;
            while ((int8_t)*text > (int8_t)' ' &&
                   *text != '"' &&
                   (text[0] != '/' || text[1] != '/') &&
                   (text[0] != '/' || text[1] != '*')) {
                *token++ = *text++;
            }
            *token++ = '\0';

            if (*text == '\0') {
                return;
            }
            if ((int8_t)*text <= (int8_t)' ') {
                ++text;
            }
        }
    }
}

void Cmd_TokenizeString(const char *text)
{
    Cmd_TokenizeString2(text, 0);
}

void Cmd_AddCommand(const char *name, xcommand_t function)
{
    cmd_function_t *cmd;

    /* fail if the command already exists; retail tests the list head before
     * the walk (0x0042c3b0..0x0042c3bf) */
    cmd = cmd_functions;
    if (cmd_functions) {
        do {
            if (!strcmp(name, cmd->name)) {
                /* allow completion-only commands to be silently doubled */
                if (function != NULL)
                    Com_Printf("Cmd_AddCommand: %s already defined\n", name);
                return;
            }
            cmd = cmd->next;
        } while (cmd);
    }

    cmd = Z_MallocInternal(sizeof(cmd_function_t));
    /* Retail has CopyStringInternal's body here (0x0042c439..0x0042c47b) with
     * the allocator's Com_Memset still called; LTCG does not inline the call
     * at this frequency, so the copy is written in place. */
    {
        char *copy = Z_MallocInternal(strlen(name) + 1);

        strcpy(copy, name);
        cmd->name = copy;
    }
    cmd->function = function;
    cmd->next = cmd_functions;
    cmd_functions = cmd;
}

void Cmd_RemoveCommand(const char *name)
{
    cmd_function_t *cmd, **back;

    back = &cmd_functions;
    while (1) {
        cmd = *back;
        if (!cmd) {
            /* command wasn't active */
            return;
        }
        if (!strcmp(name, cmd->name)) {
            *back = cmd->next;
            if (cmd->name)
                Z_FreeInternal(cmd->name);
            Z_FreeInternal(cmd);
            return;
        }
        back = &cmd->next;
    }
}

void Cmd_Shutdown(void)
{
    cmd_function_t *cmd;

    while (cmd_functions) {
        cmd = cmd_functions;
        cmd_functions = cmd_functions->next;
        Z_FreeInternal(cmd->name);
        Z_FreeInternal(cmd);
    }
}

void Cmd_CommandCompletion(name_completion_callback_t callback)
{
    cmd_function_t *command;
    for (command = cmd_functions;
         command != NULL;
         command = command->next) {
        callback(command->name);
    }
}

/* Quake 3 loop shape (break for a function-less match): LTCG then inlines
 * CL_GameCommand as retail does (VM_Call at 0x0042c75e) and keeps
 * SV_GameCommand and UI_GameCommand calls. */
void Cmd_ExecuteString(const char *text)
{
    cmd_function_t *cmd, **prev;
    if (PbTrapPreExecCmd(text)) {
        return;
    }
    Cmd_TokenizeString(text);
    if (cmd_argc == 0) {
        return;
    }
    for (prev = &cmd_functions; *prev; prev = &cmd->next) {
        cmd = *prev;
        if (Q_stricmp(cmd_argv[0], cmd->name) == 0) {
            *prev = cmd->next;
            cmd->next = cmd_functions;
            cmd_functions = cmd;
            if (!cmd->function) {
                break;
            } else {
                cmd->function();
            }
            return;
        }
    }
    if (Q_stricmpn(text, "pb_", 3) == 0) {
        if (Q_stricmpn(text + 3, "sv_", 3) == 0) {
            PbSvAddEvent(PB_EV_CMD, PB_ALL_CLIENTS, strlen(text) + 1, text);
        } else {
            PbClAddEvent(PB_EV_CMD, strlen(text) + 1, text);
        }
        return;
    }
    if (Cvar_Command()) {
        return;
    }
    if (com_cl_running && com_cl_running->integer && CL_GameCommand()) {
        return;
    }
    if (com_sv_running && com_sv_running->integer && SV_GameCommand()) {
        return;
    }
    if (com_cl_running && com_cl_running->integer && UI_GameCommand()) {
        return;
    }
    CL_ForwardCommandToServer(text);
}


void Cmd_List_f(void)
{
    const char *filter = Cmd_Argc() > 1 ? Cmd_Argv(1) : NULL;
    int32_t commandCount = 0;
    cmd_function_t *command;

    for (command = cmd_functions;
         command != NULL;
         command = command->next) {
        if (filter == NULL ||
            Com_Filter(filter, command->name, qfalse) != qfalse) {
            Com_Printf("%s\n", command->name);
            ++commandCount;
        }
    }

    Com_Printf("%i commands\n", commandCount);
}

void Cmd_Init(void)
{
    Cmd_AddCommand("cmdlist", Cmd_List_f);
    Cmd_AddCommand("exec", Cmd_Exec_f);
    Cmd_AddCommand("vstr", Cmd_Vstr_f);
    Cmd_AddCommand("echo", Cmd_Echo_f);
    Cmd_AddCommand("wait", Cmd_Wait_f);
    Cmd_AddCommand("showchecksum", Cmd_ShowChecksum_f);
}
