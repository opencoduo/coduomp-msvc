/*
 * Retail game g_hudelem translation unit (0x20026d60..0x200283e0): functions in
 * retail address order.
 */
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "recovered_game.h"
#include "game_globals.h"
#include "scr_vm.h"
#include "qcommon/com_sprintf.h"
#include "qcommon/q_string.h"
#include "bg/bg_pmove.h"

/* ---- declarations of the former hudelem.c ---- */
typedef struct hudelem_field_s hudelem_field_t;
typedef void (*hudelem_field_callback_t)(game_hudElem_t *elem,
                                          int fieldIndex);
typedef void (*hudelem_method_callback_t)(int elemIndex);

struct hudelem_field_s {
    const char *name;
    size_t offset;
    int32_t type;
    hudelem_field_callback_t setter;
    hudelem_field_callback_t getter;
};

typedef struct hudelem_method_s {
    const char *name;
    hudelem_method_callback_t callback;
} hudelem_method_t;

#define HUDELEM_COUNT 2048
#define HUDELEM_GLOBAL_CLIENT ENTITYNUM_NONE
#define HUDELEM_UPDATE_ARCHIVED 1u
#define HUDELEM_UPDATE_CURRENT 2u
#define HUDELEM_CLIENT_SLOT_LIMIT 64
#define HUDELEM_WORDS 34
#define HUDELEM_BYTES (HUDELEM_WORDS * (int)sizeof(uint32_t))
#define HUDELEM_FIELD_ERROR_BUFFER_SIZE 2048
#define HUDELEM_SECONDS_TO_MILLISECONDS 1000.0f
#define HUDELEM_MILLISECONDS_TO_SECONDS 0.001f
#define HUDELEM_CLAMP_COLOR(value) \
    (0.0f > (1.0f < (value) ? 1.0f : (value)) ? 0.0f : (1.0f < (value) ? 1.0f : (value)))

int G_LocalizedStringIndex(const char *value);
int G_ShaderIndex(const char *name);

void HudElem_SetFontScale(game_hudElem_t *elem, int fieldIndex); /* 0x520ed */
void HudElem_SetFont(game_hudElem_t *elem, int fieldIndex);      /* 0x5214c */
void HudElem_GetFont(game_hudElem_t *elem, int fieldIndex);      /* 0x5219e */
void HudElem_SetAlignX(game_hudElem_t *elem, int fieldIndex);    /* 0x521f0 */
void HudElem_GetAlignX(game_hudElem_t *elem, int fieldIndex);    /* 0x52242 */
void HudElem_SetAlignY(game_hudElem_t *elem, int fieldIndex);    /* 0x52294 */
void HudElem_GetAlignY(game_hudElem_t *elem, int fieldIndex);    /* 0x522e6 */
void HudElem_SetColor(game_hudElem_t *elem, int fieldIndex);     /* 0x51e2f */
void HudElem_GetColor(game_hudElem_t *elem, int fieldIndex);     /* 0x51fad */
void HudElem_SetAlpha(game_hudElem_t *elem, int fieldIndex);     /* 0x5201e */
void HudElem_GetAlpha(game_hudElem_t *elem, int fieldIndex);     /* 0x520b6 */
void HudElem_SetLocalizedString(game_hudElem_t *elem, int fieldIndex);     /* 0x51d81 */
void HudElem_SetBoolean(game_hudElem_t *elem, int fieldIndex);  /* 0x51ddc */


game_hudElem_t g_hudelems[HUDELEM_COUNT];

/* The field table precedes the enum name tables: its names end the unit's
 * retail .rdata run (0x20076a90..). */
void HudElem_SetLocalizedString(game_hudElem_t *elem, int fieldIndex);
void HudElem_SetBoolean(game_hudElem_t *elem, int fieldIndex);
void HudElem_SetColor(game_hudElem_t *elem, int fieldIndex);
void HudElem_GetColor(game_hudElem_t *elem, int fieldIndex);
void HudElem_SetAlpha(game_hudElem_t *elem, int fieldIndex);
void HudElem_GetAlpha(game_hudElem_t *elem, int fieldIndex);
void HudElem_SetFontScale(game_hudElem_t *elem, int fieldIndex);
void HudElem_SetFont(game_hudElem_t *elem, int fieldIndex);
void HudElem_GetFont(game_hudElem_t *elem, int fieldIndex);
void HudElem_SetAlignX(game_hudElem_t *elem, int fieldIndex);
void HudElem_GetAlignX(game_hudElem_t *elem, int fieldIndex);
void HudElem_SetAlignY(game_hudElem_t *elem, int fieldIndex);
void HudElem_GetAlignY(game_hudElem_t *elem, int fieldIndex);
static const hudelem_field_t hudelemFields[] = {
    {"x", offsetof(game_hudElem_t, client.x), SCRIPT_SPAWN_FIELD_INT, 0, 0},
    {"y", offsetof(game_hudElem_t, client.y), SCRIPT_SPAWN_FIELD_INT, 0, 0},
    {"fontscale", offsetof(game_hudElem_t, client.fontScale), SCRIPT_SPAWN_FIELD_FLOAT,
     HudElem_SetFontScale, 0},
    {"font", offsetof(game_hudElem_t, client.font), SCRIPT_SPAWN_FIELD_INT,
     HudElem_SetFont, HudElem_GetFont},
    {"alignx", offsetof(game_hudElem_t, client.alignX), SCRIPT_SPAWN_FIELD_INT,
     HudElem_SetAlignX, HudElem_GetAlignX},
    {"aligny", offsetof(game_hudElem_t, client.alignY), SCRIPT_SPAWN_FIELD_INT,
     HudElem_SetAlignY, HudElem_GetAlignY},
    {"color", offsetof(game_hudElem_t, client.color), SCRIPT_SPAWN_FIELD_INT,
     HudElem_SetColor, HudElem_GetColor},
    {"alpha", offsetof(game_hudElem_t, client.color), SCRIPT_SPAWN_FIELD_INT,
     HudElem_SetAlpha, HudElem_GetAlpha},
    {"label", offsetof(game_hudElem_t, client.label), SCRIPT_SPAWN_FIELD_INT,
     HudElem_SetLocalizedString, 0},
    {"sort", offsetof(game_hudElem_t, client.sortKey), SCRIPT_SPAWN_FIELD_FLOAT, 0, 0},
    {"archived", offsetof(game_hudElem_t, archived), SCRIPT_SPAWN_FIELD_INT,
     HudElem_SetBoolean, 0},
    {0, 0, 0, 0, 0},
};

static const char *hudelemFontNames[] = {
    "default",
    "bigfixed",
    "smallfixed",
};

static const char *hudelemHorizontalAlignNames[] = {
    "left",
    "center",
    "right",
};

static const char *hudelemVerticalAlignNames[] = {
    "top",
    "middle",
    "bottom",
};

/* File-local ceil helper of the timer/clock methods (original name unknown): Linux
 * game 0x53373 is its own static function, `(int)ceil(value)`, called only from the
 * three HECmd_SetTimer_Internal/HECmd_SetClock_Internal sites (0x52956, 0x52a3b,
 * 0x52a93); Mac and Windows inline it. */
static int HudElem_CeilToInt(float value)
{
    /* Win32 0x27ae3..0x27af5 adds binary64 (0.5 - 2^-30) and uses
     * nearest-mode FISTP m32. Linux's corresponding helper uses ceil(). */
    const double bias = 0.4999999990686774;
    int result;
    __asm {
        fld value
        fadd bias
        fistp result
    }
    return result;
}

void HudElem_ClearTypeSettings(game_hudElem_t *elem)
{
    elem->client.width = 0;
    elem->client.height = 0;
    elem->client.materialIndex = 0;
    elem->client.scaleFromWidth = 0;
    elem->client.scaleFromHeight = 0;
    elem->client.scaleStartTime = 0;
    elem->client.scaleTime = 0;
    elem->client.timerValue = 0;
    elem->client.rotationPeriodMs = 0;
    elem->client.value = 0;
    elem->client.text = 0;
}

void HudElem_SetDefaults(game_hudElem_t *elem)
{
    elem->client.type = HE_TYPE_TEXT;
    elem->client.x = 0;
    elem->client.y = 0;
    elem->client.fontScale = 1.0f;
    elem->client.font = 0;
    elem->client.alignX = 0;
    elem->client.alignY = 0;
    elem->client.color.rgba = UINT32_MAX;
    elem->client.fromColor.rgba = 0;
    elem->client.fadeStartTime = 0;
    elem->client.fadeTime = 0;
    elem->client.label = 0;
    elem->client.sortKey = 0;
    elem->archived = qtrue;
    HudElem_ClearTypeSettings(elem);
}

game_hudElem_t *HudElem_Alloc(int clientNum, team_t team)
{
    {
        uint32_t index = 0;
        for (; index < HUDELEM_COUNT; index++) {
            if (g_hudelems[index].client.type == HE_TYPE_NONE) {
                HudElem_SetDefaults(&g_hudelems[index]);
                g_hudelems[index].clientNum = clientNum;
                g_hudelems[index].team = team;
                return &g_hudelems[index];
            }
        }
    }
    return 0;
}

void HudElem_Free(game_hudElem_t *elem)
{
    Scr_FreeHudElem(elem);
    elem->client.type = HE_TYPE_NONE;
}

void HudElem_ClientDisconnect(const gentity_t *ent)
{
    {
        uint32_t index = 0;
        for (; index < HUDELEM_COUNT; index++) {
            if (g_hudelems[index].client.type != HE_TYPE_NONE &&
                g_hudelems[index].clientNum == ent->s.number) {
                HudElem_Free(&g_hudelems[index]);
            }
        }
    }
}

void HudElem_DestroyAll(void)
{
    {
        uint32_t index = 0;
        for (; index < HUDELEM_COUNT; index++) {
            if (g_hudelems[index].client.type != HE_TYPE_NONE) {
                HudElem_Free(&g_hudelems[index]);
            }
        }
    }

    memset(g_hudelems, 0, sizeof(g_hudelems));
}

void HudElem_SetEnumString(game_hudElem_t *elem, const hudelem_field_t *field,
                           const char *const *values, int valueCount)
{
    char message[HUDELEM_FIELD_ERROR_BUFFER_SIZE];

    const char *value = Scr_GetString(0);

    {
        int index = 0;
        for (; index < valueCount; index++) {
            if (Q_stricmp(value, values[index]) == 0) {
                *(int32_t *)(void *)&((uint8_t *)elem)[field->offset] = index;
                return;
            }
        }
    }



    sprintf(message, "\"%s\" is not a valid value for hudelem field "
                "\"%s\"\nShould be one of:",
                value, field->name);
    {
        int index = 0;
        for (; index < valueCount; index++) {
            strncat(message, va(" %s", values[index]), sizeof(message));
            message[sizeof(message) - 1] = '\0';
        }
    }

    Scr_Error(message);
}

void HudElem_GetEnumString(game_hudElem_t *elem, const hudelem_field_t *field,
                           const char *const *values)
{
    Scr_AddString(values[*(int32_t *)(void *)&((uint8_t *)elem)[field->offset]]);
}

/* Forward declarations for the table below. */

void HudElem_SetLocalizedString(game_hudElem_t *elem, int fieldIndex)
{
    const hudelem_field_t *field = &hudelemFields[fieldIndex];
    const char *value = Scr_GetIString(0);
    int localizedStringIndex = G_LocalizedStringIndex(value);

    *(int32_t *)(void *)&((uint8_t *)elem)[field->offset] =
        localizedStringIndex;
}

void HudElem_SetBoolean(game_hudElem_t *elem, int fieldIndex)
{
    qboolean archived = Scr_GetBool(0);

    *(qboolean *)(void *)&((uint8_t *)elem)[hudelemFields[fieldIndex].offset] =
        archived;
}

void HudElem_SetColor(game_hudElem_t *elem, int fieldIndex)
{
    vec3_t color;

    (void)fieldIndex;

    Scr_GetVector(0, color);
    elem->client.color.components.red = (uint8_t)Script_RoundToNearestInt(HUDELEM_CLAMP_COLOR(color[0]) * 255.0f);
    elem->client.color.components.green = (uint8_t)Script_RoundToNearestInt(HUDELEM_CLAMP_COLOR(color[1]) * 255.0f);
    elem->client.color.components.blue = (uint8_t)Script_RoundToNearestInt(HUDELEM_CLAMP_COLOR(color[2]) * 255.0f);
}

void HudElem_GetColor(game_hudElem_t *elem, int fieldIndex)
{
    const uint8_t *packedColor =
        (const uint8_t *)(const void *)&elem->client.color;
    vec3_t color;

    (void)fieldIndex;

    /* 0x51fc7/0x51fe1/0x51ffb: bare fild of the color bytes, no float32
     * rounding of the ints. */
    color[0] = packedColor[0] * (1.0f / 255.0f);
    color[1] = packedColor[1] * (1.0f / 255.0f);
    color[2] = packedColor[2] * (1.0f / 255.0f);
    Scr_AddVector(color);
}

void HudElem_SetAlpha(game_hudElem_t *elem, int fieldIndex)
{
    float alpha;

    (void)fieldIndex;

    alpha = Scr_GetFloat(0);
    elem->client.color.components.alpha = (uint8_t)Script_RoundToNearestInt(HUDELEM_CLAMP_COLOR(alpha) * 255.0f);
}

void HudElem_GetAlpha(game_hudElem_t *elem, int fieldIndex)
{
    const uint8_t *packedColor =
        (const uint8_t *)(const void *)&elem->client.color;

    (void)fieldIndex;

    /* 0x520d0: bare fild of the alpha byte, no float32 rounding. */
    Scr_AddFloat(packedColor[3] * (1.0f / 255.0f));
}

void HudElem_SetFontScale(game_hudElem_t *elem, int fieldIndex)
{
    float fontScale = Scr_GetFloat(0);

    (void)fieldIndex;

    if (fontScale <= 0.0f) {
        Scr_Error(va("font scale was %g; should be > 0", (double)fontScale));
    }

    elem->client.fontScale = fontScale;
}

void HudElem_SetFont(game_hudElem_t *elem, int fieldIndex)
{
    HudElem_SetEnumString(elem, &hudelemFields[fieldIndex], hudelemFontNames, 3);
}

void HudElem_GetFont(game_hudElem_t *elem, int fieldIndex)
{
    HudElem_GetEnumString(elem, &hudelemFields[fieldIndex], hudelemFontNames);
}

void HudElem_SetAlignX(game_hudElem_t *elem, int fieldIndex)
{
    HudElem_SetEnumString(elem, &hudelemFields[fieldIndex], hudelemHorizontalAlignNames,
                          3);
}

void HudElem_GetAlignX(game_hudElem_t *elem, int fieldIndex)
{
    HudElem_GetEnumString(elem, &hudelemFields[fieldIndex], hudelemHorizontalAlignNames);
}

void HudElem_SetAlignY(game_hudElem_t *elem, int fieldIndex)
{
    HudElem_SetEnumString(elem, &hudelemFields[fieldIndex], hudelemVerticalAlignNames, 3);
}

void HudElem_GetAlignY(game_hudElem_t *elem, int fieldIndex)
{
    HudElem_GetEnumString(elem, &hudelemFields[fieldIndex], hudelemVerticalAlignNames);
}

void Scr_GetHudElemField(int elemIndex, int fieldIndex)
{
    game_hudElem_t *elem = &g_hudelems[elemIndex];
    const hudelem_field_t *field = &hudelemFields[fieldIndex];

    if (field->getter != 0) {
        field->getter(elem, fieldIndex);
    } else {
        Scr_GetGenericField(elem, field->type, field->offset);
    }
}

void Scr_SetHudElemField(int elemIndex, int fieldIndex)
{
    const hudelem_field_t *field = &hudelemFields[fieldIndex];
    game_hudElem_t *elem = &g_hudelems[elemIndex];
    void (*setter)(game_hudElem_t *, int) = field->setter;

    if (setter != 0) {
        setter(elem, fieldIndex);
    } else {
        Scr_SetGenericField(elem, field->type, field->offset);
    }
}

void Scr_FreeHudElemConstStrings(game_hudElem_t *elem)
{
    {
        const hudelem_field_t *field = hudelemFields;
        for (; field->name; field++) {
            if (field->type == SCRIPT_SPAWN_FIELD_STRING) {
                Scr_SetString((uint16_t *)(void *)&((uint8_t *)elem)[field->offset], 0);
            }
        }
    }
}

void GScr_NewHudElem(void)
{
    game_hudElem_t *elem = HudElem_Alloc(HUDELEM_GLOBAL_CLIENT, TEAM_FREE);

    if (elem == 0) {
        Scr_Error("out of hudelems");
    }

    Scr_AddHudElem(elem);
}

void GScr_NewClientHudElem(void)
{
    gentity_t *ent = Scr_GetEntity(0);
    game_hudElem_t *elem;

    if (ent->client == 0) {
        Scr_ParamError(0, "not a client");
    }

    elem = HudElem_Alloc(ent->s.number, TEAM_FREE);
    if (elem == 0) {
        Scr_Error("out of hudelems");
    }

    Scr_AddHudElem(elem);
}

void GScr_NewTeamHudElem(void)
{
    uint16_t teamName = Scr_GetConstString(0);
    team_t team;
    game_hudElem_t *elem;

    if (teamName == scr_const_allies) {
        team = TEAM_ALLIES;
    } else if (teamName == scr_const_axis) {
        team = TEAM_AXIS;
    } else if (teamName == scr_const_spectator) {
        team = TEAM_SPECTATOR;
    } else {
        Scr_ParamError(0,
                       va("team \"%s\" should be \"allies\", \"axis\", or \"spectator\"",
                          Scr_GetString(0)));
        team = TEAM_FREE;
    }

    elem = HudElem_Alloc(HUDELEM_GLOBAL_CLIENT, team);
    if (elem == 0) {
        Scr_Error("out of hudelems");
    }

    Scr_AddHudElem(elem);
}

void GScr_AddFieldsForHudElems(void)
{
    uint16_t classnum = g_scr_data.classMap[SCRIPT_OBJECT_HUDELEM].classnum;
    {
        const hudelem_field_t *field = hudelemFields;
        for (; field->name; field++) {
            switch (field->type) {
            case 0:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 10:
            case 11:
                Scr_AddClassField(
                    classnum,
                    field->name, (uint16_t)(field - hudelemFields));
                break;
            default:
                break;
            }
        }
    }
}

void HECmd_SetText(int elemIndex)
{
    const char *value = Scr_GetIString(0);

    HudElem_ClearTypeSettings(&g_hudelems[elemIndex]);
    g_hudelems[elemIndex].client.type = HE_TYPE_TEXT;
    g_hudelems[elemIndex].client.text = G_LocalizedStringIndex(value);
}

void HECmd_SetShader(int elemIndex)
{
    game_hudElem_t *elem;

    int paramCount;
    int materialIndex;
    int width;
    int height;
    float bottomTexCoord = 1.0f;
    float rightTexCoord = 1.0f;

    paramCount = Scr_GetNumParam();
    if (paramCount != 1 && paramCount != 3 && paramCount != 5) {
        Scr_Error(
            "USAGE: <hudelem> setShader(\"shadername\"[, optional_width, optional_height,optional_right_texcoord,optional_bottom_texcoord]);");
    }

    elem = &g_hudelems[elemIndex];
    materialIndex = G_ShaderIndex(Scr_GetString(0));
    if (paramCount == 1) {
        width = 0;
        height = 0;
    } else {
        width = Scr_GetInt(1);
        if (width < 0) {
            Scr_ParamError(1, va("width %i < 0", width));
        }

        height = Scr_GetInt(2);
        if (height < 0) {
            Scr_ParamError(2, va("height %i < 0", height));
        }

        if (paramCount == 5) {
            rightTexCoord = Scr_GetFloat(3);
            bottomTexCoord = Scr_GetFloat(4);
        }
    }

    HudElem_ClearTypeSettings(elem);
    elem->client.type = HE_TYPE_SHADER;
    elem->client.materialIndex = materialIndex;
    elem->client.width = width;
    elem->client.height = height;
    elem->client.shaderRightTexcoord = rightTexCoord;
    elem->client.shaderBottomTexcoord = bottomTexCoord;
}

static void HECmd_SetTimer_Internal(int elemIndex, int elemType, const char *methodName)
{
    game_hudElem_t *elem;

    int paramCount = Scr_GetNumParam();
    int targetTime;

    if (paramCount != 1) {
        Scr_Error(va("USAGE: <hudelem> %s(time_in_seconds);\n", methodName));
    }

    elem = &g_hudelems[elemIndex];
    targetTime =
        HudElem_CeilToInt(Scr_GetFloat(0) *
                                 HUDELEM_SECONDS_TO_MILLISECONDS);
    if (targetTime <= 0 && elemType != HE_TYPE_TIMER_UP) {
        Scr_ParamError(
            0,
            va("time %g should be > 0",
               /* 0x5296a: bare fild of targetTime, no float32 rounding. */
               (double)(targetTime * HUDELEM_MILLISECONDS_TO_SECONDS)));
    }

    HudElem_ClearTypeSettings(elem);
    elem->client.type = (hudElemType_t)elemType;
    elem->client.timerValue = targetTime + level.time;
}

static void HECmd_SetClock_Internal(int elemIndex, int elemType, const char *methodName)
{
    game_hudElem_t *elem;

    int paramCount = Scr_GetNumParam();
    int targetTime;
    int duration;
    int materialIndex;
    int width;
    int height;

    if (paramCount != 3 && paramCount != 5) {
        Scr_Error(va(
            "USAGE: <hudelem> %s(time_in_seconds, total_clock_time_in_seconds, shadername[, width, height]);\n",
            methodName));
    }

    elem = &g_hudelems[elemIndex];
    targetTime =
        HudElem_CeilToInt(Scr_GetFloat(0) *
                                 HUDELEM_SECONDS_TO_MILLISECONDS);
    if (targetTime <= 0 && elemType != HE_TYPE_CLOCK_UP) {
        Scr_ParamError(
            0,
            va("time %g should be > 0",
               /* 0x52a4f: bare fild of targetTime, no float32 rounding. */
               (double)(targetTime * HUDELEM_MILLISECONDS_TO_SECONDS)));
    }

    duration =
        HudElem_CeilToInt(Scr_GetFloat(1) *
                                 HUDELEM_SECONDS_TO_MILLISECONDS);
    if (duration <= 0) {
        Scr_ParamError(
            1,
            va("duration %g should be > 0",
               /* 0x52aa1: bare fild of duration, no float32 rounding. */
               (double)(duration * HUDELEM_MILLISECONDS_TO_SECONDS)));
    }

    materialIndex = G_ShaderIndex(Scr_GetString(2));
    if (paramCount == 3) {
        width = 0;
        height = 0;
    } else {
        width = Scr_GetInt(3);
        if (width < 0) {
            Scr_ParamError(3, va("width %i < 0", width));
        }

        height = Scr_GetInt(4);
        if (height < 0) {
            Scr_ParamError(4, va("height %i < 0", height));
        }
    }

    HudElem_ClearTypeSettings(elem);
    elem->client.type = (hudElemType_t)elemType;
    elem->client.timerValue = targetTime + level.time;
    elem->client.rotationPeriodMs = duration;
    elem->client.materialIndex = materialIndex;
    elem->client.width = width;
    elem->client.height = height;
}

void HECmd_SetTimer(int elemIndex)
{
    HECmd_SetTimer_Internal(elemIndex, HE_TYPE_TIMER, "setTimer");
}

void HECmd_SetTimerUp(int elemIndex)
{
    HECmd_SetTimer_Internal(elemIndex, HE_TYPE_TIMER_UP, "setTimerUp");
}

void HECmd_SetTenthsTimer(int elemIndex)
{
    HECmd_SetTimer_Internal(elemIndex, HE_TYPE_TENTHS_TIMER,
                         "setTenthsTimer");
}

void HECmd_SetTenthsTimerUp(int elemIndex)
{
    HECmd_SetTimer_Internal(elemIndex, HE_TYPE_TENTHS_TIMER_UP,
                         "setTenthsTimerUp");
}

void HECmd_SetClock(int elemIndex)
{
    HECmd_SetClock_Internal(elemIndex, HE_TYPE_CLOCK, "setClock");
}

void HECmd_SetClockUp(int elemIndex)
{
    HECmd_SetClock_Internal(elemIndex, HE_TYPE_CLOCK_UP, "setClockUp");
}

void HECmd_SetValue(int elemIndex)
{
    float value = Scr_GetFloat(0);

    HudElem_ClearTypeSettings(&g_hudelems[elemIndex]);
    g_hudelems[elemIndex].client.type = HE_TYPE_VALUE;
    g_hudelems[elemIndex].client.value = value;
}

void HECmd_FadeOverTime(int elemIndex)
{
    game_hudElem_t *elem = &g_hudelems[elemIndex];
    float fadeTimeSeconds = Scr_GetFloat(0);

    if (fadeTimeSeconds <= 0.0f) {
        Scr_ParamError(0, va("fade time %g <= 0", (double)fadeTimeSeconds));
    } else if (fadeTimeSeconds > 60.0f) {
        Scr_ParamError(0, va("fade time %g > 60", (double)fadeTimeSeconds));
    }
    elem->client.fadeStartTime = level.time;
    elem->client.fadeTime =
        Script_RoundToNearestInt(fadeTimeSeconds *
                                  HUDELEM_SECONDS_TO_MILLISECONDS);
    elem->client.fromColor = elem->client.color;
}

void HECmd_ScaleOverTime(int elemIndex)
{
    game_hudElem_t *elem = &g_hudelems[elemIndex];
    int paramCount = Scr_GetNumParam();
    float scaleTimeSeconds;
    int width;
    int height;

    if (paramCount != 3) {
        Scr_Error("hudelem scaleOverTime(time_in_seconds, new_width, new_height)");
    }

    scaleTimeSeconds = Scr_GetFloat(0);
    if (scaleTimeSeconds <= 0.0f) {
        Scr_ParamError(0, va("scale time %g <= 0", (double)scaleTimeSeconds));
    } else if (scaleTimeSeconds > 60.0f) {
        Scr_ParamError(0, va("scale time %g > 60", (double)scaleTimeSeconds));
    }
    width = Scr_GetInt(1);
    height = Scr_GetInt(2);

    elem->client.scaleStartTime = level.time;
    elem->client.scaleTime =
        Script_RoundToNearestInt(scaleTimeSeconds *
                                  HUDELEM_SECONDS_TO_MILLISECONDS);
    elem->client.scaleFromWidth = elem->client.width;
    elem->client.scaleFromHeight = elem->client.height;
    elem->client.width = width;
    elem->client.height = height;
}

void HECmd_MoveOverTime(int elemIndex)
{
    game_hudElem_t *elem = &g_hudelems[elemIndex];
    float moveTimeSeconds = Scr_GetFloat(0);

    if (moveTimeSeconds <= 0.0f) {
        Scr_ParamError(0, va("move time %g <= 0", (double)moveTimeSeconds));
    } else if (moveTimeSeconds > 60.0f) {
        Scr_ParamError(0, va("move time %g > 60", (double)moveTimeSeconds));
    }
    elem->client.moveStartTime = level.time;
    elem->client.moveTime =
        Script_RoundToNearestInt(moveTimeSeconds *
                                  HUDELEM_SECONDS_TO_MILLISECONDS);
    elem->client.moveFromX = elem->client.x;
    elem->client.moveFromY = elem->client.y;
}

void HECmd_Reset(int elemIndex)
{
    HudElem_SetDefaults(&g_hudelems[elemIndex]);
}

void HECmd_Destroy(int elemIndex)
{
    game_hudElem_t *elem = &g_hudelems[elemIndex];

    if (elem->client.type == HE_TYPE_NONE) {
        Scr_Error("tried to free invalid hud element\n");
    } else {
        HudElem_Free(elem);
    }
}

static const hudelem_method_t hudelemMethods[] = {
    {"settext", HECmd_SetText},
    {"setshader", HECmd_SetShader},
    {"settimer", HECmd_SetTimer},
    {"settimerup", HECmd_SetTimerUp},
    {"settenthstimer", HECmd_SetTenthsTimer},
    {"settenthstimerup", HECmd_SetTenthsTimerUp},
    {"setclock", HECmd_SetClock},
    {"setclockup", HECmd_SetClockUp},
    {"setvalue", HECmd_SetValue},
    {"fadeovertime", HECmd_FadeOverTime},
    {"scaleovertime", HECmd_ScaleOverTime},
    {"moveovertime", HECmd_MoveOverTime},
    {"reset", HECmd_Reset},
    {"destroy", HECmd_Destroy},
};

hudelem_method_callback_t HudElem_GetMethod(const char **name)
{
    {
        uint32_t index = 0;
        for (; index < sizeof(hudelemMethods) / sizeof(hudelemMethods[0]);
             index++) {
            if (strcmp(*name, hudelemMethods[index].name) == 0) {
                *name = hudelemMethods[index].name;
                return hudelemMethods[index].callback;
            }
        }
    }

    return 0;
}

void HudElem_UpdateClient(gclient_t *client, int clientNum, uint32_t updateFlags)
{
    int archivedCount;
    int currentCount;
    const game_hudElem_t *elem;

    if ((updateFlags & HUDELEM_UPDATE_ARCHIVED) != 0) {
        memset(client->ps.hudArchival, 0, sizeof(client->ps.hudArchival));
    }
    if ((updateFlags & HUDELEM_UPDATE_CURRENT) != 0) {
        memset(client->ps.hudCurrent, 0, sizeof(client->ps.hudCurrent));
    }

    archivedCount = 0;
    currentCount = 0;
    elem = g_hudelems;
    {
        uint32_t index = 0;
        for (; index < HUDELEM_COUNT; index++, elem++) {
            hudElem_t *dest;
            if (elem->client.type == HE_TYPE_NONE) {
                continue;
            }
            if (elem->team != TEAM_FREE && elem->team != client->sessionTeam) {
                continue;
            }
            if (elem->clientNum != HUDELEM_GLOBAL_CLIENT && elem->clientNum != clientNum) {
                continue;
            }

            if (elem->archived) {
                if ((updateFlags & HUDELEM_UPDATE_ARCHIVED) == 0) {
                    continue;
                }
                dest = &client->ps.hudArchival[archivedCount++];
                if (archivedCount > HUDELEM_CLIENT_SLOT_LIMIT - 1) {
                    continue;
                }
            } else {
                if ((updateFlags & HUDELEM_UPDATE_CURRENT) == 0) {
                    continue;
                }
                dest = &client->ps.hudCurrent[currentCount++];
                if (currentCount > HUDELEM_CLIENT_SLOT_LIMIT - 1) {
                    continue;
                }
            }
            *dest = elem->client;
        }
    }
}
