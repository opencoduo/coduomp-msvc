/*
 * Source reconstruction for player state to entity state conversion.
 *
 * Binary SHA-256:
 * 4d2391c10e234559ace294fb69d96741cad522653c361f13f626f4dc1891acb7
 */

#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include "recovered_game.h"
#include "g_public.h"
#include "game_globals.h"
#include "game_functions.h"
#include "reference_crt.h"

#define MARK_DIR_NORMAL_MIN_LENGTH 1.0
#define MARK_DIR_DEFAULT_DOT 0.3f
#define MARK_DIR_STEEP_NORMAL_Z 0.8f
#define MARK_DIR_STEEP_DOT 0.7f
#define MARK_DIR_NORMAL_BLEND 0.5f

/* ------------------------------------------------------------------ */
/*  0x20869  BG_GetMarkDir                                            */
/* ------------------------------------------------------------------ */

/* Windows game RVA 0x6150: the length comparison uses binary64 1.0; the
 * threshold and hoisted half-normal products occupy binary32 storage. */
void BG_GetMarkDir(const float *dir, const float *normal, float *out)
{
    float minDot = MARK_DIR_DEFAULT_DOT;
    vec3_t safeNormal;
    vec3_t markDir;
    float normalLength;

    normalLength = (float)sqrt((double)(
        normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]));
    if (normalLength < MARK_DIR_NORMAL_MIN_LENGTH) {
        safeNormal[0] = 0.0f;
        safeNormal[1] = 0.0f;
        safeNormal[2] = 1.0f;
    } else {
        safeNormal[0] = normal[0];
        safeNormal[1] = normal[1];
        safeNormal[2] = normal[2];
    }

    markDir[0] = -dir[0];
    markDir[1] = -dir[1];
    markDir[2] = -dir[2];
    VectorNormalize(markDir);

    if (normal[2] > MARK_DIR_STEEP_NORMAL_Z) {
        minDot = MARK_DIR_STEEP_DOT;
    }

    while (markDir[0] * safeNormal[0] + markDir[1] * safeNormal[1] + markDir[2] * safeNormal[2] < minDot) {
        markDir[0] = markDir[0] + safeNormal[0] * MARK_DIR_NORMAL_BLEND;
        markDir[1] = markDir[1] + safeNormal[1] * MARK_DIR_NORMAL_BLEND;
        markDir[2] = markDir[2] + safeNormal[2] * MARK_DIR_NORMAL_BLEND;
        VectorNormalize(markDir);
    }

    out[0] = markDir[0];
    out[1] = markDir[1];
    out[2] = markDir[2];
}

/* BG_GetVehiclePosTag follows BG_CheckProne in retail order:
 * bg_vehicle_pos_tag.c. */
