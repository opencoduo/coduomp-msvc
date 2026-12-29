#include "ui_parse.h"
#include "reference_client_crt.h"

#include "qcommon/com_parse.h"
#include "qcommon/precompiler_types.h"
#include "qcommon/q_string.h"
#include "ui_memory.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void Com_Error(errorParm_t level, const char *format, ...);

qboolean Float_Parse(char **handle, float *destination)
{
    char *token;

    token = Com_ParseOnLine(handle);
    if (token == NULL || token[0] == '\0')
        return qfalse;

    *destination = (float)coduo_compat_atof(token);
    return qtrue;
}

qboolean PC_Float_Parse(int32_t sourceHandle, float *destination)
{
    pc_token_t token;
    qboolean negative = qfalse;

    if (!trap_PC_ReadToken(sourceHandle, &token))
        return qfalse;
    if (token.string[0] == '-') {
        if (!trap_PC_ReadToken(sourceHandle, &token))
            return qfalse;
        negative = qtrue;
    }
    if (token.type != PC_TOKEN_TYPE_NUMBER) {
        PC_SourceError(sourceHandle, "expected float but found %s\n",
                       token.string);
        return qfalse;
    }

    if (negative) {
        *destination = (float)(-(long double)token.floatValue);
    } else {
        memcpy(destination, &token.floatValue, sizeof(*destination));
    }
    return qtrue;
}

qboolean Color_Parse(char **handle, vec4_t destination)
{
    int32_t component;

    for (component = 0; component < PC_COLOR_COMPONENT_COUNT; ++component) {
        if (!Float_Parse(handle, &destination[component]))
            return qfalse;
    }
    return qtrue;
}

qboolean PC_Color_Parse(int32_t sourceHandle, vec4_t destination)
{
    int32_t component;

    for (component = 0; component < PC_COLOR_COMPONENT_COUNT; ++component) {
        float value;

        if (!PC_Float_Parse(sourceHandle, &value))
            return qfalse;
        /* Retail performs an x87 load/store rather than a raw dword copy. */
        destination[component] = (float)(long double)value;
    }
    return qtrue;
}

qboolean Int_Parse(char **handle, int32_t *destination)
{
    char *token;

    token = Com_ParseOnLine(handle);
    if (token == NULL || token[0] == '\0')
        return qfalse;

    *destination = coduo_crt_atoi(token);
    return qtrue;
}

qboolean PC_Int_Parse(int32_t sourceHandle, int32_t *destination)
{
    pc_token_t token;
    qboolean negative = qfalse;

    if (!trap_PC_ReadToken(sourceHandle, &token))
        return qfalse;
    if (token.string[0] == '-') {
        if (!trap_PC_ReadToken(sourceHandle, &token))
            return qfalse;
        negative = qtrue;
    }
    if (token.type != PC_TOKEN_TYPE_NUMBER) {
        PC_SourceError(sourceHandle, "expected integer but found %s\n",
                       token.string);
        return qfalse;
    }

    *destination = token.intValue;
    if (negative)
        *destination = -*destination;
    return qtrue;
}

qboolean Rect_Parse(char **handle, rectDef_t *destination)
{
    return Float_Parse(handle, &destination->x) &&
           Float_Parse(handle, &destination->y) &&
           Float_Parse(handle, &destination->w) &&
           Float_Parse(handle, &destination->h);
}

qboolean PC_Rect_Parse(int32_t sourceHandle, rectDef_t *destination)
{
    return PC_Float_Parse(sourceHandle, &destination->x) &&
           PC_Float_Parse(sourceHandle, &destination->y) &&
           PC_Float_Parse(sourceHandle, &destination->w) &&
           PC_Float_Parse(sourceHandle, &destination->h);
}

qboolean String_Parse(char **handle, const char **destination)
{
    char *token;

    token = Com_ParseOnLine(handle);
    if (token == NULL || token[0] == '\0')
        return qfalse;

    if (token[0] == '@') {
        const char *translated = DC->translateString(token + 1);

        if (translated != NULL) {
            *destination = String_Alloc(translated);
            return qtrue;
        }
        if (DC->getCVarValue("cl_languagewarnings") != 0.0f) {
            if (DC->getCVarValue("cl_languagewarningsaserrors") != 0.0f) {
                Com_Error(ERR_LOCALIZATION,
                          "Could not translate menu string reference %s",
                          token);
            } else {
                Com_Printf("^3WARNING: Could not translate menu string "
                           "reference %s\n", token);
            }
        }
    }

    *destination = String_Alloc(token);
    return qtrue;
}

qboolean PC_String_Parse(int32_t sourceHandle, const char **destination)
{
    pc_token_t token;

    if (!trap_PC_ReadToken(sourceHandle, &token))
        return qfalse;

    if (token.string[0] == '@') {
        const char *translated = DC->translateString(token.string + 1);

        if (translated) {
            *destination = String_Alloc(translated);
            return qtrue;
        }
        if (DC->getCVarValue("cl_languagewarnings") != 0.0f) {
            if (DC->getCVarValue("cl_languagewarningsaserrors") != 0.0f) {
                Com_Error(ERR_LOCALIZATION,
                          "Could not translate menu string reference %s",
                          token.string);
            } else {
                Com_Printf("^3WARNING: Could not translate menu string "
                           "reference %s\n", token.string);
            }
        }
    }

    *destination = String_Alloc(token.string);
    return qtrue;
}

qboolean PC_Char_Parse(int32_t sourceHandle, char *destination)
{
    pc_token_t token;

    if (!trap_PC_ReadToken(sourceHandle, &token))
        return qfalse;
    *destination = token.string[0];
    return qtrue;
}

qboolean PC_Script_Parse(int32_t sourceHandle, const char **destination)
{
    char script[MAX_STRING_CHARS];
    pc_token_t token;

    /* Retail clears the complete 1024-byte stack accumulator. */
    memset(script, 0, sizeof(script));
    if (!trap_PC_ReadToken(sourceHandle, &token) ||
        Q_stricmp(token.string, "{") != 0) {
        return qfalse;
    }

    for (;;) {
        if (!trap_PC_ReadToken(sourceHandle, &token))
            return qfalse;
        if (Q_stricmp(token.string, "}") == 0) {
            *destination = String_Alloc(script);
            return qtrue;
        }

        if (token.string[1] != '\0') {
            Q_strcat(script, sizeof(script), va("\"%s\"", token.string));
        } else {
            Q_strcat(script, sizeof(script), token.string);
        }
        Q_strcat(script, sizeof(script), " ");
    }
}

void Init_Display(displayContextDef_t *displayContext)
{
    DC = displayContext;
}
