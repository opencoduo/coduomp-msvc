/* Built with /GS: retail LoadScriptFile 0x00448950 loads the security cookie. */
#include "precompiler.h"

#include "com_parse.h"
#include "com_sprintf.h"
#include "filesystem/filesystem.h"
#include "precompiler_services.h"

#include <string.h>

void *GetClearedMemory(size_t size);
void FreeMemory(void *memory);

enum {
    PC_SCRIPT_INITIAL_LINE = 1
};

/* Sources: CoDUOMP.exe 0x00448950..0x00448aa7 and coduo_lnxded
 * 0x0807f353..0x0807f4f1.
 * Name: exact same-module Mac symbol LoadScriptFile. */
script_t *LoadScriptFile(const char *filename)
{
    char path[MAX_QPATH];
    int32_t handle;
    int32_t fileLength;
    script_t *script;
    /* Retail copies the name with an unbounded strcpy and no length test. */

    if (strlen(basefolder) != 0) {
        Com_sprintf(path, sizeof(path), "%s/%s", basefolder, filename);
    } else {
        Com_sprintf(path, sizeof(path), "%s", filename);
    }

    fileLength = FS_FOpenFileByMode(
        path, &handle, FS_READ);
    if (handle == 0)
        return NULL;

    script = GetClearedMemory(
        sizeof(*script) + (size_t)fileLength + 1);
    memset(script, 0, sizeof(*script));
    strcpy(script->filename, filename);

    script->buffer = (char *)(script + 1);
    script->buffer[fileLength] = '\0';
    script->length = fileLength;
    script->scriptCursor = script->buffer;
    script->lastScriptCursor = script->buffer;
    script->endCursor = script->buffer + fileLength;
    script->tokenAvailable = qfalse;
    script->line = PC_SCRIPT_INITIAL_LINE;
    script->lastLine = PC_SCRIPT_INITIAL_LINE;
    PS_CreatePunctuationTable(script, NULL);

    FS_Read(script->buffer, fileLength, handle);
    FS_FCloseFile(handle);
    script->length = Com_Compress(script->buffer);
    return script;
}

/* Sources: CoDUOMP.exe 0x00448ab0..0x00448b9d and coduo_lnxded
 * 0x0807f4f1..0x0807f5d9.
 * Name: exact same-module Mac symbol LoadScriptMemory. */
script_t *LoadScriptMemory(const char *buffer, size_t length,
                              const char *name)
{
    script_t *script;
    /* Retail copies the name with an unbounded strcpy and no length test. */

    script = GetClearedMemory(sizeof(*script) + length + 1);
    memset(script, 0, sizeof(*script));
    strcpy(script->filename, name);

    script->buffer = (char *)(script + 1);
    script->buffer[length] = '\0';
    script->length = (int32_t)length;
    script->scriptCursor = script->buffer;
    script->lastScriptCursor = script->buffer;
    script->endCursor = script->buffer + length;
    script->tokenAvailable = qfalse;
    script->line = PC_SCRIPT_INITIAL_LINE;
    script->lastLine = PC_SCRIPT_INITIAL_LINE;
    PS_CreatePunctuationTable(script, NULL);

    memcpy(script->buffer, buffer, length);
    return script;
}

/* Sources: CoDUOMP.exe 0x00448ba0..0x00448bd7 and coduo_lnxded
 * 0x0807f5d9..0x0807f603.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol FreeScript. */
void FreeScript(script_t *script)
{
    if (script->punctuationTable != NULL) {
        FreeMemory(script->punctuationTable);
    }
    FreeMemory(script);
}

/* Sources: CoDUOMP.exe 0x00448be0..0x00448bf8 and coduo_lnxded
 * 0x0807f603..0x0807f626.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol PS_SetBaseFolder. The path is the format
 * argument in the original call, not a separate value for a "%s" format. */
void PS_SetBaseFolder(const char *path)
{
    Com_sprintf(basefolder, sizeof(basefolder), path);
}
