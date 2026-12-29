#ifndef DEMO_RECORDING_C_DECLS
#define DEMO_RECORDING_C_DECLS
#include "cgame.h"
#include "console.h"

#include "../platform/crt_boundary.h"
#include "qcommon/q_string.h"
#include "../renderer/renderer_api.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum {
    CL_DEMO_BASE_NAME_CAPACITY = 64,
    CL_DEMO_FILENAME_CAPACITY = 256,
    CL_DEMO_EXTENSION_CAPACITY = 32,
    CL_DEMO_COMMAND_CAPACITY = 1024,
    CL_DEMO_MESSAGE_CAPACITY = 32768,
    CL_DEMO_MAX_AUTONAME_NUMBER = 9999,
    CL_DEMO_NUMBER_BASE = 10,
    CL_DEMO_HUNDREDS_DIVISOR = 100,
    CL_DEMO_THOUSANDS_DIVISOR = 1000,
    CL_DEMO_STREAM_END = -1,
    CL_DEMO_PROTOCOL_VERSION = 3,
    CL_DEMO_SVC_GAMESTATE = 2,
    CL_DEMO_SVC_CONFIGSTRING = 3,
    CL_DEMO_SVC_BASELINE = 4,
    CL_DEMO_SVC_EOF = 8
};

/* Source: CoDUOMP.exe 0x00419a60..0x00419b5e.
 * Name and no-argument signature: exact same-module Mac symbol
 * SCR_DrawDemoRecording. The Windows optimizer inlines FS_FTell. */
#define SCR_DEMO_TEXT_SCALE 0.33333334f /* 0x3eaaaaab */
#endif /* DEMO_RECORDING_C_DECLS */

#if !defined(DEMO_RECORDING_C_PIECE) || DEMO_RECORDING_C_PIECE == 1
/* Original temporary base-name storage at 0x008ce960. It is only used while
 * CL_Record_f chooses and opens a demo, then copied into clc.demoName. */
static char demoName[CL_DEMO_BASE_NAME_CAPACITY]; /* Quake 3 name */

/* Source: CoDUOMP.exe 0x0040fa10..0x0040fa61.
 * Name and signature: exact same-module Mac symbol CL_WriteDemoMessage (Mac lwbrx at both LittleLong
 * header words; the cl_main unit's LittleLong static is retail 0x0040f910). The
 * Windows whole-program optimizer passes message in EBX and headerBytes in
 * EDI; the direct caller at 0x00413382 proves both source arguments. */
void CL_WriteDemoMessage(const msg_t *message, int32_t headerBytes)
{
    int32_t len, swlen;

    /* write the packet sequence */
    len = clc.serverMessageSequence;
    swlen = LittleLong(len);
    FS_Write(&swlen, sizeof(swlen), clc.demoFile);

    /* skip the packet sequencing information */
    len = message->cursize - headerBytes;
    swlen = LittleLong(len);
    FS_Write(&swlen, sizeof(swlen), clc.demoFile);
    FS_Write(message->data + headerBytes, len, clc.demoFile);
}

/* Source: CoDUOMP.exe 0x0040fa70..0x0040fae4.
 * Name and signature: exact same-module Mac symbol CL_StopRecord_f. */
void CL_StopRecord_f(void)
{
    int32_t endMarker;

    if (clc.demoRecording == qfalse) {
        Com_Printf("Not recording a demo.\n");
        return;
    }

    endMarker = CL_DEMO_STREAM_END;
    (void)FS_Write(&endMarker, sizeof(endMarker), clc.demoFile);
    (void)FS_Write(&endMarker, sizeof(endMarker), clc.demoFile);
    FS_FCloseFile(clc.demoFile);

    clc.demoFile = 0;
    clc.demoRecording = qfalse;
    Com_Printf("Stopped demo.\n");
}

/* Source: CoDUOMP.exe 0x0040faf0..0x0040fb7a.
 * Name and signature: exact same-module Mac symbol CL_DemoFilename. The
 * Windows whole-program optimizer passes number in ECX and fileName in EAX. */
void CL_DemoFilename(int32_t number, char *fileName)
{
    int32_t thousands;
    int32_t hundreds;
    int32_t tens;
    int32_t ones;

    if (number < 0 || number > CL_DEMO_MAX_AUTONAME_NUMBER) {
        Com_sprintf(fileName, CL_DEMO_FILENAME_CAPACITY, "demo9999.tga");
        return;
    }

    thousands = number / CL_DEMO_THOUSANDS_DIVISOR;
    number -= thousands * CL_DEMO_THOUSANDS_DIVISOR;
    hundreds = number / CL_DEMO_HUNDREDS_DIVISOR;
    number -= hundreds * CL_DEMO_HUNDREDS_DIVISOR;
    tens = number / CL_DEMO_NUMBER_BASE;
    ones = number - tens * CL_DEMO_NUMBER_BASE;

    Com_sprintf(fileName, CL_DEMO_FILENAME_CAPACITY, "demo%i%i%i%i",
                thousands, hundreds, tens, ones);
}

/* Source: CoDUOMP.exe 0x0040fb80..0x0040ffa6.
 * Name and signature: exact same-module Mac symbol CL_Record_f. The message
 * helper calls below are the source-level operations that MSVC inlined into
 * the original function. */
void CL_Record_f(void)
{
    char path[CL_DEMO_FILENAME_CAPACITY];
    uint8_t messageData[CL_DEMO_MESSAGE_CAPACITY];
    uint8_t compressedData[CL_DEMO_MESSAGE_CAPACITY];
    entityState_t nullEntity;
    msg_t message;
    int32_t index;
    int32_t compressedSize;
    int32_t len;

    if (Cmd_Argc() > 2) {
        Com_Printf("record <demoname>\n");
        return;
    }
    if (clc.demoRecording != qfalse) {
        Com_Printf("Already recording.\n");
        return;
    }
    if (cls.state != CA_ACTIVE) {
        Com_Printf("You must be in a level to record.\n");
        return;
    }

    if (Cmd_Argc() == 2) {
        Q_strncpyz(demoName, Cmd_Argv(1),
                   sizeof(demoName));
        Com_sprintf(path, sizeof(path), "demos/%s.dm_%d",
                    demoName, CL_DEMO_PROTOCOL_VERSION);
    } else {
        int32_t number;

        /* scan for a free demo name */
        for (number = 0; number <= CL_DEMO_MAX_AUTONAME_NUMBER; number++) {
            CL_DemoFilename(number, demoName);
            Com_sprintf(path, sizeof(path), "demos/%s.dm_%d",
                        demoName, CL_DEMO_PROTOCOL_VERSION);
            if (FS_FileExists(path) == qfalse)
                break; /* file doesn't exist */
        }
    }

    Com_Printf("recording to %s.\n", path);
    clc.demoFile = FS_FOpenFileWrite(path);
    if (clc.demoFile == 0) {
        Com_Printf("ERROR: couldn't open.\n");
        return;
    }

    clc.demoRecording = qtrue;
    Q_strncpyz(clc.demoName, demoName, sizeof(clc.demoName));
    clc.demoWaiting = qtrue;

    MSG_Init(&message, messageData, sizeof(messageData));
    MSG_WriteLong(&message, clc.reliableSequence);
    MSG_WriteByte(&message, CL_DEMO_SVC_GAMESTATE);
    MSG_WriteLong(&message, clc.serverCommandSequence);

    for (index = 0; index < MAX_CONFIGSTRINGS; ++index) {
        const char *configString;

        if (cl.gameState.stringOffsets[index] == 0)
            continue;

        /* Retail 0x0040fdcb forms the string address before the svc byte. */
        configString = cl.gameState.stringData + cl.gameState.stringOffsets[index];
        MSG_WriteByte(&message, CL_DEMO_SVC_CONFIGSTRING);
        MSG_WriteShort(&message, index);
        MSG_WriteBigString(&message, configString);
    }

    memset(&nullEntity, 0, sizeof(nullEntity));
    for (index = 0; index < MAX_GENTITIES; ++index) {
        const entityState_t *const baseline = &cl.entityBaselines[index];
        if (baseline->number == 0)
            continue;

        MSG_WriteByte(&message, CL_DEMO_SVC_BASELINE);
        MSG_WriteDeltaEntity(&message, &nullEntity, baseline, qtrue);
    }

    MSG_WriteByte(&message, CL_DEMO_SVC_EOF);
    MSG_WriteLong(&message, clc.clientNum);
    MSG_WriteLong(&message, clc.checksumFeed);
    MSG_WriteByte(&message, CL_DEMO_SVC_EOF);


    /* Retail 0x0040ff25 reads the uncompressed header through message.data. */
    memcpy(compressedData, message.data, sizeof(int32_t));
    compressedSize =
        MSG_WriteBitsCompress(
            message.data + sizeof(int32_t),
            compressedData + sizeof(int32_t),
            message.cursize - (int32_t)sizeof(int32_t)) +
        (int32_t)sizeof(int32_t);

    /* Retail 0x0040ff5c writes both header words through one local. */
    len = LittleLong(clc.serverMessageSequence);
    (void)FS_Write(&len, sizeof(len), clc.demoFile);
    len = LittleLong(compressedSize);
    (void)FS_Write(&len, sizeof(len), clc.demoFile);
    (void)FS_Write(compressedData, compressedSize, clc.demoFile);
}

/* Source: CoDUOMP.exe 0x0040ffb0..0x0041005b.
 * Name and signature: exact same-module Mac symbol CL_DemoCompleted. The
 * original constants are the exact doubles 1000.0
 * (0x408f400000000000) and 0.001 (0x3f50624dd2f1a9fc). */
void CL_DemoCompleted(void)
{
    if (cl_timedemo && cl_timedemo->integer) {
        int32_t time;

        time = Sys_Milliseconds() - clc.timeDemoStartTime;
        if (time > 0) {
            Com_Printf("%i frames, %3.1f seconds: %3.1f fps\n", clc.timeDemoFrameCount, time * 0.001,
                       clc.timeDemoFrameCount * 1000.0 / time);
        }
    }

    if (clc.timeDemoLogFile != 0) {
        FS_FCloseFile(clc.timeDemoLogFile);
        clc.timeDemoLogFile = 0;
    }

    CL_Disconnect(qtrue);
    CL_NextDemo();
}

/* Source: CoDUOMP.exe 0x00410060..0x004101c2.
 * Name and signature: exact same-module Mac symbol CL_ReadDemoMessage. */
void CL_ReadDemoMessage(void)
{
    uint8_t messageData[CL_DEMO_MESSAGE_CAPACITY];
    msg_t message;
    int32_t sequence;

    if (clc.demoFile == 0 ||
        FS_Read(&sequence, sizeof(sequence), clc.demoFile) !=
            (int32_t)sizeof(sequence)) {
        CL_DemoCompleted();
        return;
    }

    clc.serverMessageSequence = LittleLong(sequence);
    MSG_Init(&message, messageData, sizeof(messageData));
    if (FS_Read(&message.cursize, sizeof(message.cursize), clc.demoFile) !=
            (int32_t)sizeof(message.cursize)) {
        CL_DemoCompleted();
        return;
    }
    /* Mac converts the length with lwbrx before the end-marker test (0x11e3f4). */
    message.cursize = LittleLong(message.cursize);
    if (message.cursize == CL_DEMO_STREAM_END) {
        CL_DemoCompleted();
        return;
    }

    if (message.cursize > message.maxsize) {
        Com_Error(ERR_DROP, "\x15" "CL_ReadDemoMessage: demoMsglen > MAX_MSGLEN");
    }

    if (FS_Read(message.data, message.cursize, clc.demoFile) !=
        message.cursize) {
        Com_Printf("Demo file was truncated.\n");
        CL_DemoCompleted();
        return;
    }

    clc.lastPacketTime = cls.realTime;
    /* Retail 0x0041016b clears readcount (msg + 0x10), as in Q3. */
    message.readcount = 0;
    clc.reliableAcknowledge = MSG_ReadLong(&message);
    if (clc.reliableAcknowledge <
        clc.reliableSequence - CODUO_RELIABLE_COMMAND_COUNT) {
        clc.reliableAcknowledge = clc.reliableSequence;
        return;
    }

    CL_ParseServerMessage(&message);
}

/* Source: CoDUOMP.exe 0x004101d0..0x004103d0.
 * Name and no-argument signature: exact same-module Mac symbol
 * CL_PlayDemo_f. The executable accepts either a bare demo name or one already
 * ending in the current .dm_3 protocol suffix, opens the demo as a unique
 * filesystem handle, then consumes messages until the connection reaches the
 * primed state or demo completion disconnects it. */
void CL_PlayDemo_f(void)
{
    const char *arg;
    char extension[CL_DEMO_EXTENSION_CAPACITY];
    char name[CL_DEMO_FILENAME_CAPACITY];

    if (Cmd_Argc() != 2) {
        Com_Printf("playdemo <demoname>\n");
        return;
    }

    if (com_sv_running->integer != 0) {
        Com_Printf("listen server cannot play a demo.\n");
        return;
    }

    CL_Disconnect(qtrue);

    arg = Cmd_Argv(1);
    Com_sprintf(extension, sizeof(extension), ".dm_%d", CL_DEMO_PROTOCOL_VERSION);
    if (!Q_stricmp(arg + strlen(arg) - strlen(extension), extension)) {
        Com_sprintf(name, sizeof(name), "demos/%s", arg);
    } else {
        Com_sprintf(name, sizeof(name), "demos/%s.dm_%d", arg, CL_DEMO_PROTOCOL_VERSION);
    }

    FS_FOpenFileRead(name, &clc.demoFile, qtrue);
    if (!clc.demoFile) {
        Com_Error(ERR_DROP, va("EXE_ERR_NOT_FOUND\x15%s", name));
    }

    Q_strncpyz(clc.demoName, Cmd_Argv(1), sizeof(clc.demoName));
    Con_Close();

    clc.demoPlayback = qtrue;
    cls.state = CA_CONNECTED;
    Q_strncpyz(cls.serverName, Cmd_Argv(1), sizeof(cls.serverName));

    while (cls.state >= CA_CONNECTED && cls.state < CA_PRIMED) {
        CL_ReadDemoMessage();
    }

    clc.demoFirstFrameSkipped = qfalse;
}

/* Source: CoDUOMP.exe 0x004103e0..0x004103f4.
 * Name and signature: exact same-module Mac symbol CL_StartDemoLoop. */
void CL_StartDemoLoop(void)
{
    Cbuf_AddText("d1\n");
    cls.keyCatchers = 0;
}

/* Source: CoDUOMP.exe 0x00410400..0x0041049c.
 * Name and signature: exact same-module Mac symbol CL_NextDemo. */
void CL_NextDemo(void)
{
    char command[CL_DEMO_COMMAND_CAPACITY];

    Q_strncpyz(command, Cvar_VariableString("nextdemo"), sizeof(command));
    Com_DPrintf("CL_NextDemo: %s\n", command);
    if (command[0] == '\0')
        return;

    Cvar_Set("nextdemo", "");
    Cbuf_AddText(command);
    Cbuf_AddText("\n");
    Cbuf_Execute();
}
#endif

#if !defined(DEMO_RECORDING_C_PIECE) || DEMO_RECORDING_C_PIECE == 2
void SCR_DrawDemoRecording(void)
{
    enum {
        SCR_DEMO_TEXT_CAPACITY = 1024,
        SCR_DEMO_BYTES_PER_KILOBYTE = 1024,
        SCR_DEMO_FONT = 5,
        SCR_DEMO_TEXT_STYLE = 0
    };
    char string[SCR_DEMO_TEXT_CAPACITY];
    vec4_t color;
    int32_t pos;

    if (!clc.demoRecording)
        return;

    pos = FS_FTell(clc.demoFile);
    if (Cvar_FindVar("cg_showdemoname")->integer == 1)
        sprintf(string, "RECORDING %s: %ik", clc.demoName, pos / SCR_DEMO_BYTES_PER_KILOBYTE);
    else
        sprintf(string, "RECORDING: %ik", pos / SCR_DEMO_BYTES_PER_KILOBYTE);

    CL_LookupColor('7', color);
    re.TextPaint(5.0f, 479.0f, SCR_DEMO_FONT, SCR_DEMO_TEXT_SCALE, color, string, 8.0f, 0, SCR_DEMO_TEXT_STYLE);
}
#endif
