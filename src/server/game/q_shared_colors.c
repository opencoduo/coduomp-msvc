/*
 * Game-only data of the retail q_shared translation unit, included first
 * by src/server/game/units/q_shared.c (retail .rdata colorRed 0x200701a8, after
 * the g_* named tables). The engine q_shared unit includes it first as well
 * (CoDUOMP.exe .rdata 0x0058fb98..0x0058fcc7).
 */
#include "qcommon/q_vector_types.h"

extern const vec4_t colorBlack = {0.0f, 0.0f, 0.0f, 1.0f};
extern const vec4_t colorRed = {1.0f, 0.0f, 0.0f, 1.0f};
extern const vec4_t colorGreen = {0.0f, 1.0f, 0.0f, 1.0f};
extern const vec4_t colorLtGreen = {0.0f, 0.7f, 0.0f, 1.0f};
extern const vec4_t colorBlue = {0.0f, 0.0f, 1.0f, 1.0f};
extern const vec4_t colorYellow = {1.0f, 1.0f, 0.0f, 1.0f};
extern const vec4_t colorLtYellow = {0.75f, 0.75f, 0.0f, 1.0f};
extern const vec4_t colorMdYellow = {0.5f, 0.5f, 0.0f, 1.0f};
extern const vec4_t colorMagenta = {1.0f, 0.0f, 1.0f, 1.0f};
extern const vec4_t colorCyan = {0.0f, 1.0f, 1.0f, 1.0f};
extern const vec4_t colorLtCyan = {0.0f, 0.75f, 0.75f, 1.0f};
extern const vec4_t colorMdCyan = {0.0f, 0.5f, 0.5f, 1.0f};
extern const vec4_t colorDkCyan = {0.0f, 0.25f, 0.25f, 1.0f};
extern const vec4_t colorWhite = {1.0f, 1.0f, 1.0f, 1.0f};
extern const vec4_t colorLtGrey = {0.75f, 0.75f, 0.75f, 1.0f};
extern const vec4_t colorMdGrey = {0.5f, 0.5f, 0.5f, 1.0f};
extern const vec4_t colorDkGrey = {0.25f, 0.25f, 0.25f, 1.0f};
extern const vec4_t colorOrange = {1.0f, 0.7f, 0.0f, 1.0f};
extern const vec4_t colorLtOrange = {0.75f, 0.525f, 0.0f, 1.0f};
