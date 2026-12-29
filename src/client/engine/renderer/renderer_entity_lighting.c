#include "backend.h"

#include "../math/vector_math.h"
#include "math/q_math.h"
#include "gl_state.h"

#include <math.h>
#include <stdint.h>

#define R_LIGHT_PRIORITY_SENTINEL \
    9999999980506447872.0f /* 0x5f0ac723 */
#define R_MERGE_LIGHT_DIRECTIONAL_DIFFUSE_SCALE \
    0.800000011920928955078125f /* 0x3f4ccccd */
#define R_MERGE_LIGHT_AMBIENT_SPLIT 0.5f /* 0x3f000000 */
#define R_MERGED_LIGHT_SPOT_CUTOFF 180.0f /* 0x43340000 */

enum {
    R_LIGHT_GRID_CORNER_COUNT = 8,
    R_LIGHT_GRID_XY_SHIFT = 5,
    R_LIGHT_GRID_Z_SHIFT = 6,
    R_LIGHT_GRID_XY_BIAS = 4096,
    R_LIGHT_GRID_Z_BIAS = 2048,
    R_LIGHT_GRID_XY_SIZE_INT = 32,
    R_LIGHT_GRID_Z_SIZE_INT = 64
};

#define R_LIGHT_GRID_WORLD_MIN -131072.0f /* 0xc8000000 */
#define R_LIGHT_GRID_WORLD_OFFSET 131072.0f /* 0x48000000 */
#define R_LIGHT_GRID_XY_SIZE 32.0f /* 0x42000000 */
#define R_LIGHT_GRID_Z_SIZE 64.0f /* 0x42800000 */
#define R_LIGHT_GRID_XY_SCALE 0.03125f /* 0x3d000000 */
#define R_LIGHT_GRID_Z_SCALE 0.015625f /* 0x3c800000 */
#define R_LIGHT_GRID_INTERPOLATION_MINIMUM \
    0.980000019073486328125f /* 0x3f7ae148 */
#define R_LIGHT_GRID_DEBUG_HALF_SIZE 1.0f /* 0x3f800000 */
#define R_LIGHT_GRID_DIRECTION_LENGTH 32768.0f /* 0x47000000 */
#define R_DIFFUSE_SUN_MINIMUM_CONTRIBUTION 0.25f /* 0x3e800000 */
#define R_SHOW_LEAF_LIGHT_VIEW_DOT_MINIMUM \
    0.949999988079071044921875f /* 0x3f733333 */
#define R_DYNAMIC_LIGHT_RADIUS_SQUARED_SCALE 4.0f /* 0x40800000 */
#define R_DIFFUSE_SUN_AMBIENT_HIGH 0.75f /* 0x3f400000 */
#define R_DIFFUSE_SUN_AMBIENT_LOW 0.25f /* 0x3e800000 */
#define R_DIFFUSE_SUN_OPPOSING_SCALE -0.25f /* 0xbe800000 */
#define R_DIFFUSE_SUN_FALLBACK_SCALE 0.5f /* 0x3f000000 */
#define R_LIGHT_DIRECTION_UP 1.0f
#define R_LIGHT_DIRECTION_DOWN -1.0f

/* R_PickFinalLights' ranked-intensity scratch: retail's 0x108-byte frame
 * holds nine scalar slots, eight selected indexes and 49 floats, one fewer
 * than the 50 candidates the callers can pass (0x004c7054, 0x004c75e6). */
#define R_PICK_LIGHT_INTENSITY_COUNT 49

/* Shared renderer debug colors (renderer_debug.c). */
extern const vec4_t colorRed;
extern const vec4_t colorGreen;
extern const vec4_t colorBlue;
extern const vec4_t colorYellow;

/* Source: CoDUOMP.exe 0x004c63d0..0x004c6474.
 * Name and parameter roles: same-module Mac symbol R_MaxLightIntensity.
 * Windows proves the overbright scale, directional-light shortcut, squared
 * point distance, and constant/linear/quadratic attenuation denominator.
 * Declared __inline: LTCG keeps the single call out of line, and its caller
 * is generated without this body's register-kill information (retail
 * R_PickFinalLights spills the light across the call, 0x004c7622). */
__inline float R_MaxLightIntensity(const vec3_t point,
                                   const renderer_light_t *light)
{
    float maximumIntensity = light->intensity;
    float attenuation;

    if (tr.overbrightBits != 0)
        maximumIntensity *= (float)(1 << tr.overbrightBits);

    if (light->position[3] == 0.0f)
        return maximumIntensity;

    /* 0x004c63fd loads the constant term before either attenuation test. */
    attenuation = light->constantAttenuation;
    if (light->linearAttenuation != 0.0f ||
        light->quadraticAttenuation != 0.0f) {
        const float differenceX = light->position[0] - point[0];
        const float differenceY = light->position[1] - point[1];
        const float differenceZ = light->position[2] - point[2];
        const float distanceSquared =
            differenceZ * differenceZ +
            differenceY * differenceY +
            differenceX * differenceX;

        attenuation += distanceSquared * light->quadraticAttenuation;
        if (light->linearAttenuation != 0.0f) {
            attenuation +=
                sqrtf(distanceSquared) * light->linearAttenuation;
        }
    }

    return maximumIntensity / attenuation;
}

/* Source: CoDUOMP.exe 0x004c6480..0x004c6835.
 * Name and parameter roles: same-module Mac symbol R_MergeLights. Windows
 * proves the intensity cutoff walk, all eight entity-light slots, weighted
 * direction merge, ambient/diffuse split, generated-light fields, and final
 * replacement entry. The test of mergedLight->type in the diffuse gate is
 * also present in the Mac build; it is preserved even though testing the
 * current source light there would look more conventional. */
void R_MergeLights(const vec3_t point, trRefEntity_t *entity,
                   float *intensities,
                   const int32_t *sortedIndices)
{
    renderer_light_t *mergedLight;
    vec3_t lightDirections[R_MAX_ENTITY_LIGHTS];
    vec3_t mergedDirection;
    int32_t mergeIndex;
    float cutoffContribution;
    int32_t lightIndex;

    if (entity->lightCount <= tr.maxEntityLights)
        return;

    /* 0x004c64c2..0x004c64dd: one index (EDI) selects the cutoff light and
     * then starts the scan one past it. */
    mergeIndex =
        intensities[sortedIndices[0]] ==
                R_LIGHT_PRIORITY_SENTINEL
            ? 1
            : 0;
    cutoffContribution =
        intensities[sortedIndices[mergeIndex]] *
        r_entLightCutoff->value;
    ++mergeIndex;

    while (mergeIndex < tr.maxEntityLights - 1) {
        /* A NaN continues the original x87 scan rather than satisfying the
         * less-than-or-equal break condition. */
        if (intensities[sortedIndices[mergeIndex]] <=
            cutoffContribution) {
            break;
        }
        ++mergeIndex;
    }

    /* 0x004c6576..0x004c6586: cleared after the scan, z first. */
    mergedDirection[0] = mergedDirection[1] = mergedDirection[2] = 0.0f;

    for (lightIndex = mergeIndex;
         lightIndex < entity->lightCount;
         ++lightIndex) {
        const renderer_light_t *light = entity->lights[lightIndex].light;
        float contribution;

        if (light->position[3] == 0.0f) {
            lightDirections[lightIndex][0] = light->position[0];
            lightDirections[lightIndex][1] = light->position[1];
            lightDirections[lightIndex][2] = light->position[2];

            if (light->type == R_LIGHT_TYPE_SUN ||
                light->type == R_LIGHT_TYPE_DIFFUSE_SUN) {
                intensities[sortedIndices[lightIndex]] -=
                    (float)(1 << tr.overbrightBits) *
                    tr.world->entitySunLightIntensity *
                    entity->diffuseSunContribution;
            }
        } else {
            lightDirections[lightIndex][0] = light->position[0] - point[0];
            lightDirections[lightIndex][1] = light->position[1] - point[1];
            lightDirections[lightIndex][2] = light->position[2] - point[2];
            (void)VectorNormalize(lightDirections[lightIndex]);
        }

        contribution = intensities[sortedIndices[lightIndex]];
        mergedDirection[0] += contribution * lightDirections[lightIndex][0];
        mergedDirection[1] += contribution * lightDirections[lightIndex][1];
        mergedDirection[2] += contribution * lightDirections[lightIndex][2];
    }
    (void)VectorNormalize(mergedDirection);

    mergedLight = &entity->generatedLights[0];
    /* 0x004c66b1..0x004c66cf: each color is cleared z first. */
    mergedLight->ambient[0] = mergedLight->ambient[1] = mergedLight->ambient[2] = 0.0f;
    mergedLight->diffuse[0] = mergedLight->diffuse[1] = mergedLight->diffuse[2] = 0.0f;
    mergedLight->specular[0] = mergedLight->specular[1] = mergedLight->specular[2] = 0.0f;

    /* 0x004c66d2..0x004c67e2: the light pointer and its intensity are
     * reread through entity and sortedIndices at every use. */
    for (lightIndex = mergeIndex; lightIndex < entity->lightCount; ++lightIndex) {
        float directionDot =
            mergedDirection[0] * lightDirections[lightIndex][0] +
            mergedDirection[2] * lightDirections[lightIndex][2] +
            mergedDirection[1] * lightDirections[lightIndex][1];
        float ambientFactor;

        if (directionDot <= 0.0f) {
            ambientFactor = R_MERGE_LIGHT_AMBIENT_SPLIT;
        } else {
            float diffuseContribution;

            if (entity->lights[lightIndex].light->type != R_LIGHT_TYPE_SUN &&
                mergedLight->type != R_LIGHT_TYPE_DIFFUSE_SUN) {
                directionDot *= R_MERGE_LIGHT_DIRECTIONAL_DIFFUSE_SCALE;
            }
            diffuseContribution = tr.identityLight * intensities[sortedIndices[lightIndex]] * directionDot;
            mergedLight->diffuse[0] += diffuseContribution * entity->lights[lightIndex].light->color[0];
            mergedLight->diffuse[1] += diffuseContribution * entity->lights[lightIndex].light->color[1];
            mergedLight->diffuse[2] += diffuseContribution * entity->lights[lightIndex].light->color[2];
            ambientFactor = (1.0f - directionDot) * R_MERGE_LIGHT_AMBIENT_SPLIT;
        }

        {
            const float ambientContribution = tr.identityLight * intensities[sortedIndices[lightIndex]] * ambientFactor;

            mergedLight->ambient[0] += ambientContribution * entity->lights[lightIndex].light->color[0];
            mergedLight->ambient[1] += ambientContribution * entity->lights[lightIndex].light->color[1];
            mergedLight->ambient[2] += ambientContribution * entity->lights[lightIndex].light->color[2];
        }
    }

    /* 0x004c67e2..0x004c6810: the direction copy (through ESI) is
     * scheduled among the constant stores. */
    mergedLight->ambient[3] = 1.0f;
    mergedLight->diffuse[3] = 1.0f;
    mergedLight->specular[3] = 1.0f;
    mergedLight->position[0] = mergedDirection[0];
    mergedLight->position[1] = mergedDirection[1];
    mergedLight->position[2] = mergedDirection[2];
    mergedLight->constantAttenuation = 1.0f;
    mergedLight->linearAttenuation = 0.0f;
    mergedLight->quadraticAttenuation = 0.0f;
    mergedLight->spotCutoff = R_MERGED_LIGHT_SPOT_CUTOFF;

    entity->lightCount = mergeIndex + 1;
    entity->lights[mergeIndex].light = mergedLight;
    entity->lights[mergeIndex].scale = 1.0f;
}

/* Source: CoDUOMP.exe 0x004c6840..0x004c7043.
 * Name and parameter roles: same-module Mac symbol
 * R_GetStaticLightContributions. Windows proves the leaf light list, all
 * eight cache-corner coordinates and weights, visibility-bit accumulation,
 * diffuse-sun byte scaling, incomplete-cell normalization, sun-light special
 * handling, and every developer debug primitive below. */
int32_t R_GetStaticLightContributions(
    const vec3_t point, float *contributions,
    float *diffuseSunContribution, renderer_light_t **lights)
{
    mnode_t *leaf;
    int32_t lightCount;
    int32_t baseX;
    int32_t baseY;
    int32_t baseZ;
    float gridWeights[3][2];
    float totalWeight;
    int32_t leafLightIndex;
    int32_t corner;
    int32_t lightIndex;
    int32_t showMode;

    *diffuseSunContribution = 0.0f;
    if (tr.world->nodes == NULL)
        return 0;

    leaf = R_PointInLeaf(point);
    if (leaf->data.leaf.cluster < 0) {
        if (tr.world->sunLight == NULL)
            return 0;

        lights[0] = tr.world->sunLight;
        contributions[0] = 1.0f;
        *diffuseSunContribution = 1.0f;
        return 1;
    }

    if (leaf->data.leaf.lightCount == 0 &&
        leaf->data.leaf.hasSunLight == qfalse) {
        return 0;
    }

    /* 0x004c68d4/0x004c6b44: both accumulators are cleared only after the
     * early returns. */
    lightCount = 0;
    for (leafLightIndex = 0;
         leafLightIndex < leaf->data.leaf.lightCount;
         ++leafLightIndex) {
        const int32_t worldLightIndex = tr.world->lightIndexes[
            leaf->data.leaf.firstLightIndex + leafLightIndex];

        lights[lightCount] = &tr.world->lights[worldLightIndex];
        contributions[lightCount] = 0.0f;
        ++lightCount;
    }

    /* 0x004c6940..0x004c6a4e: each axis floors its base cell and derives
     * both weights before the next axis; the bases are separate scalars. */
    baseX = FastFloor(point[0] - R_LIGHT_GRID_WORLD_MIN) >> R_LIGHT_GRID_XY_SHIFT;
    gridWeights[0][1] = (point[0] - R_LIGHT_GRID_WORLD_MIN) * R_LIGHT_GRID_XY_SCALE - (float)baseX;
    gridWeights[0][0] = 1.0f - gridWeights[0][1];
    baseY = FastFloor(point[1] - R_LIGHT_GRID_WORLD_MIN) >> R_LIGHT_GRID_XY_SHIFT;
    gridWeights[1][1] = (point[1] - R_LIGHT_GRID_WORLD_MIN) * R_LIGHT_GRID_XY_SCALE - (float)baseY;
    gridWeights[1][0] = 1.0f - gridWeights[1][1];
    baseZ = FastFloor(point[2] - R_LIGHT_GRID_WORLD_MIN) >> R_LIGHT_GRID_Z_SHIFT;
    gridWeights[2][1] = (point[2] - R_LIGHT_GRID_WORLD_MIN) * R_LIGHT_GRID_Z_SCALE - (float)baseZ;
    gridWeights[2][0] = 1.0f - gridWeights[2][1];

    /* 0x004c6a26..0x004c6b3d: the view-cone rejection branches past the
     * enclosing-cell box; no draw flag is kept. */
    showMode = r_showLeafLights->integer;
    if (showMode == R_SHOW_LEAF_LIGHTS_GRID || showMode == R_SHOW_LEAF_LIGHTS_VIEW_CONE || showMode < 0) {
        vec3_t viewDirection;
        vec3_t gridMins;
        vec3_t gridMaxs;

        if (showMode == R_SHOW_LEAF_LIGHTS_VIEW_CONE) {
            viewDirection[0] = point[0] - tr.refdef.vieworg[0];
            viewDirection[1] = point[1] - tr.refdef.vieworg[1];
            viewDirection[2] = point[2] - tr.refdef.vieworg[2];
            VectorNormalizeFast(viewDirection);
            if (tr.refdef.viewaxis[0][2] * viewDirection[2] + tr.refdef.viewaxis[0][1] * viewDirection[1] + tr.refdef.viewaxis[0][0] * viewDirection[0] < R_SHOW_LEAF_LIGHT_VIEW_DOT_MINIMUM)
                goto skipGridCell;
        }

        gridMins[0] = (float)((baseX - R_LIGHT_GRID_XY_BIAS) * R_LIGHT_GRID_XY_SIZE_INT);
        gridMins[1] = (float)((baseY - R_LIGHT_GRID_XY_BIAS) * R_LIGHT_GRID_XY_SIZE_INT);
        gridMins[2] = (float)((baseZ - R_LIGHT_GRID_Z_BIAS) * R_LIGHT_GRID_Z_SIZE_INT);
        gridMaxs[0] = gridMins[0] + R_LIGHT_GRID_XY_SIZE;
        gridMaxs[1] = gridMins[1] + R_LIGHT_GRID_XY_SIZE;
        gridMaxs[2] = gridMins[2] + R_LIGHT_GRID_Z_SIZE;
        R_AddDebugBox(gridMins, gridMaxs, colorWhite);
    }
skipGridCell:

    totalWeight = 0.0f;
    for (corner = 0; corner < R_LIGHT_GRID_CORNER_COUNT; ++corner) {
        int32_t visibleLightBits;
        uint8_t diffuseSunVisibility;
        float cornerWeight;
        vec3_t samplePoint;
        vec3_t debugMins;
        vec3_t debugMaxs;

        /* 0x004c6b60..0x004c6ba5: the corner coordinates are written in the
         * call. */
        visibleLightBits = R_GetCachedVisibility(baseX + (corner & 1), baseY + ((corner >> 1) & 1), baseZ + ((corner >> 2) & 1), leaf->data.leaf.cluster, lightCount, lights, point, &diffuseSunVisibility);

        if (r_showLeafLights->integer < 0) {
            /* Unlike the enclosing-cell box above, the DLL converts each
             * multiplied grid coordinate to float before subtracting the
             * world offset (0x004c6bc7..0x004c6c14). The y and z corner
             * offsets are scaled from the masked corner bits, so only x
             * reuses the call's coordinate (EBP). */
            samplePoint[0] = (float)(baseX * R_LIGHT_GRID_XY_SIZE_INT + (corner & 1) * R_LIGHT_GRID_XY_SIZE_INT) - R_LIGHT_GRID_WORLD_OFFSET;
            samplePoint[1] = (float)(baseY * R_LIGHT_GRID_XY_SIZE_INT + (corner & 2) * (R_LIGHT_GRID_XY_SIZE_INT / 2)) - R_LIGHT_GRID_WORLD_OFFSET;
            samplePoint[2] = (float)(baseZ * R_LIGHT_GRID_Z_SIZE_INT + (corner & 4) * (R_LIGHT_GRID_Z_SIZE_INT / 4)) - R_LIGHT_GRID_WORLD_OFFSET;
            debugMins[0] = samplePoint[0] - R_LIGHT_GRID_DEBUG_HALF_SIZE;
            debugMins[1] = samplePoint[1] - R_LIGHT_GRID_DEBUG_HALF_SIZE;
            debugMins[2] = samplePoint[2] - R_LIGHT_GRID_DEBUG_HALF_SIZE;
            debugMaxs[0] = samplePoint[0] + R_LIGHT_GRID_DEBUG_HALF_SIZE;
            debugMaxs[1] = samplePoint[1] + R_LIGHT_GRID_DEBUG_HALF_SIZE;
            debugMaxs[2] = samplePoint[2] + R_LIGHT_GRID_DEBUG_HALF_SIZE;
        }

        /* 0x004c6c72: a blocked sample is any negative result. */
        if (visibleLightBits < 0) {
            if (r_showLeafLights->integer < 0)
                R_AddDebugBox(debugMins, debugMaxs, colorRed);
            continue;
        }

        /* 0x004c6c97..0x004c6cc1: the stored weight's x87 value is added to
         * totalWeight. */
        cornerWeight = gridWeights[1][(corner >> 1) & 1] * gridWeights[2][(corner >> 2) & 1] * gridWeights[0][corner & 1];
        totalWeight += cornerWeight;
        *diffuseSunContribution += (float)diffuseSunVisibility * cornerWeight * tr.diffuseSunSampleScale;

        if (visibleLightBits == 0) {
            if (r_showLeafLights->integer < 0)
                R_AddDebugBox(debugMins, debugMaxs, colorBlue);
            continue;
        }

        for (lightIndex = 0; lightIndex < lightCount; ++lightIndex) {
            if ((visibleLightBits & (1 << lightIndex)) == 0)
                continue;

            contributions[lightIndex] += cornerWeight;
            if (r_showLeafLights->integer < 0) {
                /* 0x004c6d6d: the point-light line is the fall-through arm. */
                if (lights[lightIndex]->position[3] != 0.0f) {
                    R_AddDebugLine(samplePoint, lights[lightIndex]->position, colorGreen);
                } else {
                    vec3_t lineEnd;

                    lineEnd[0] = samplePoint[0] + lights[lightIndex]->position[0] * R_LIGHT_GRID_DIRECTION_LENGTH;
                    lineEnd[1] = samplePoint[1] + lights[lightIndex]->position[1] * R_LIGHT_GRID_DIRECTION_LENGTH;
                    lineEnd[2] = samplePoint[2] + lights[lightIndex]->position[2] * R_LIGHT_GRID_DIRECTION_LENGTH;
                    R_AddDebugLine(samplePoint, lineEnd, colorYellow);
                }
            }
        }
    }

    if (totalWeight < R_LIGHT_GRID_INTERPOLATION_MINIMUM) {
        if (totalWeight == 0.0f) {
            if (leaf->data.leaf.cluster < 0) {
                for (lightIndex = 0;
                     lightIndex < lightCount;
                     ++lightIndex) {
                    contributions[lightIndex] = 1.0f;
                }
                *diffuseSunContribution = 1.0f;
            }
        } else {
            const float inverseWeight = 1.0f / totalWeight;

            if (*diffuseSunContribution != 0.0f)
                *diffuseSunContribution *= inverseWeight;

            for (lightIndex = 0;
                 lightIndex < lightCount;
                 ++lightIndex) {
                if (contributions[lightIndex] == 0.0f)
                    continue;

                if (lights[lightIndex] == tr.world->sunLight) {
                    contributions[lightIndex] += 1.0f - totalWeight;
                } else {
                    contributions[lightIndex] *= inverseWeight;
                }
            }
        }
    }

    if (leaf->data.leaf.hasSunLight != qfalse &&
        *diffuseSunContribution < R_DIFFUSE_SUN_MINIMUM_CONTRIBUTION) {
        *diffuseSunContribution = R_DIFFUSE_SUN_MINIMUM_CONTRIBUTION;
    }
    return lightCount;
}

/* Source: CoDUOMP.exe 0x004c7050..0x004c78ef.
 * Name, parameter order, and source-level calling convention: same-module
 * Mac symbol R_PickFinalLights. The Windows whole-program optimizer carries
 * entity and contribution pointers in EDI/EBX, while both callers prove the
 * ordinary eight-parameter interface below. Windows proves the dynamic-light
 * radius test, generated diffuse-sun lights, intensity calculation, stable
 * eight-entry insertion, final light scaling, debug draw, and optional merge. */
/* 0x004c7050..0x004c78ef: float-consistent code generation (stored
 * radius, intensity product and int-to-float conversion). */
#pragma optimize("p", on)
void R_PickFinalLights(const trRefdef_t *refdef,
                       const vec3_t point, trRefEntity_t *entity,
                       int32_t lightCount, float *contributions,
                       float diffuseSunContribution,
                       renderer_light_t **lights, qboolean mergeLights)
{
    int32_t selectedIndices[R_MAX_ENTITY_LIGHTS];
    float candidateIntensities[R_PICK_LIGHT_INTENSITY_COUNT];
    int32_t selectedCount;
    /* One index for the dynamic, candidate and selected loops: retail homes
     * the dynamic and candidate counters in one frame slot ([esp+0x10],
     * 0x004c7073 and 0x004c75d1); separate locals give the radius copy that
     * slot and move the dynamic counter to [esp+0x14]. */
    int32_t lightIndex;

    entity->hasDynamicLights = 0;
    /* No separate count guard: retail 0x004c706d compares the count with
     * the zero register as the loop's first test. */
    if (refdef != NULL) {
        for (lightIndex = 0;
             lightIndex < refdef->entityDlightCount;
             ++lightIndex) {
            renderer_light_t *light = &refdef->dlights[lightIndex];

            /* 0x004c70b4..0x004c7109: the /Op q_math distance is inlined
             * (stored difference, z, y, x squares); an unordered distance
             * keeps the light. */
            if (VectorDistanceSquared(light->position, point) >
                light->radius * light->radius * R_DYNAMIC_LIGHT_RADIUS_SQUARED_SCALE) {
                continue;
            }

            lights[lightCount] = light;
            contributions[lightCount] = 1.0f;
            ++lightCount;
            entity->hasDynamicLights = 1;
        }
    }

    if (diffuseSunContribution != 0.0f &&
        tr.world->entitySunLightIntensity != 0.0f &&
        tr.diffuseSunQuality != 0) {
        /* 0x004c743e (one light) and the fallthrough two-light arm each write
         * the complete upper light; they share the final store at 0x004c75ad;
         * only the two-light arm adds the opposing lower light. Each arm
         * clears diffuseSunContribution itself (Mac: one fmr per arm); with one
         * clear after the if/else the zero piece outranks lightCount for
         * ESI and every register in the function shifts. */
        if (tr.diffuseSunQuality == 1 ||
            lightCount > tr.maxEntityLights) {
            entity->generatedLights[1].type = R_LIGHT_TYPE_DIFFUSE_SUN;
            entity->generatedLights[1].color[0] = tr.world->entityAmbientScale[0];
            entity->generatedLights[1].color[1] = tr.world->entityAmbientScale[1];
            entity->generatedLights[1].color[2] = tr.world->entityAmbientScale[2];
            /* 0x004c7204/0x004c7490 store the fourth scale word over the
             * intensity before the real intensity: a four-float copy into
             * the three-float color. */
            entity->generatedLights[1].intensity = tr.world->entityAmbientScale[3];
            entity->generatedLights[1].intensity = tr.world->entitySunLightIntensity;
            entity->generatedLights[1].ambient[0] = tr.world->entityAmbientScale[0] * R_DIFFUSE_SUN_FALLBACK_SCALE;
            entity->generatedLights[1].ambient[1] = tr.world->entityAmbientScale[1] * R_DIFFUSE_SUN_FALLBACK_SCALE;
            entity->generatedLights[1].ambient[2] = tr.world->entityAmbientScale[2] * R_DIFFUSE_SUN_FALLBACK_SCALE;
            entity->generatedLights[1].ambient[3] = tr.world->entityAmbientScale[3] * R_DIFFUSE_SUN_FALLBACK_SCALE;
            entity->generatedLights[1].diffuse[0] = tr.world->entityAmbientScale[0] * R_DIFFUSE_SUN_FALLBACK_SCALE;
            entity->generatedLights[1].diffuse[1] = tr.world->entityAmbientScale[1] * R_DIFFUSE_SUN_FALLBACK_SCALE;
            entity->generatedLights[1].diffuse[2] = tr.world->entityAmbientScale[2] * R_DIFFUSE_SUN_FALLBACK_SCALE;
            entity->generatedLights[1].diffuse[3] = tr.world->entityAmbientScale[3] * R_DIFFUSE_SUN_FALLBACK_SCALE;
            entity->generatedLights[1].specular[0] = 0.0f;
            entity->generatedLights[1].specular[1] = 0.0f;
            entity->generatedLights[1].specular[2] = 0.0f;
            entity->generatedLights[1].specular[3] = 0.0f;
            entity->generatedLights[1].position[0] = 0.0f;
            entity->generatedLights[1].position[1] = 0.0f;
            entity->generatedLights[1].position[2] = R_LIGHT_DIRECTION_UP;
            entity->generatedLights[1].position[3] = 0.0f;
            entity->generatedLights[1].spotCutoff = R_MERGED_LIGHT_SPOT_CUTOFF;
            contributions[lightCount] = diffuseSunContribution;
            lights[lightCount] = &entity->generatedLights[1];
            ++lightCount;
            diffuseSunContribution = 0.0f;
        } else {
            entity->generatedLights[1].type = R_LIGHT_TYPE_DIFFUSE_SUN;
            entity->generatedLights[1].color[0] = tr.world->entityAmbientScale[0];
            entity->generatedLights[1].color[1] = tr.world->entityAmbientScale[1];
            entity->generatedLights[1].color[2] = tr.world->entityAmbientScale[2];
            /* 0x004c7204/0x004c7490 store the fourth scale word over the
             * intensity before the real intensity: a four-float copy into
             * the three-float color. */
            entity->generatedLights[1].intensity = tr.world->entityAmbientScale[3];
            entity->generatedLights[1].intensity = tr.world->entitySunLightIntensity;
            entity->generatedLights[1].ambient[0] = tr.world->entityAmbientScale[0] * R_DIFFUSE_SUN_AMBIENT_HIGH;
            entity->generatedLights[1].ambient[1] = tr.world->entityAmbientScale[1] * R_DIFFUSE_SUN_AMBIENT_HIGH;
            entity->generatedLights[1].ambient[2] = tr.world->entityAmbientScale[2] * R_DIFFUSE_SUN_AMBIENT_HIGH;
            entity->generatedLights[1].ambient[3] = tr.world->entityAmbientScale[3] * R_DIFFUSE_SUN_AMBIENT_HIGH;
            entity->generatedLights[1].diffuse[0] = tr.world->entityAmbientScale[0] * R_DIFFUSE_SUN_AMBIENT_LOW;
            entity->generatedLights[1].diffuse[1] = tr.world->entityAmbientScale[1] * R_DIFFUSE_SUN_AMBIENT_LOW;
            entity->generatedLights[1].diffuse[2] = tr.world->entityAmbientScale[2] * R_DIFFUSE_SUN_AMBIENT_LOW;
            entity->generatedLights[1].diffuse[3] = tr.world->entityAmbientScale[3] * R_DIFFUSE_SUN_AMBIENT_LOW;
            entity->generatedLights[1].specular[0] = 0.0f;
            entity->generatedLights[1].specular[1] = 0.0f;
            entity->generatedLights[1].specular[2] = 0.0f;
            entity->generatedLights[1].specular[3] = 0.0f;
            entity->generatedLights[1].position[0] = 0.0f;
            entity->generatedLights[1].position[1] = 0.0f;
            entity->generatedLights[1].position[2] = R_LIGHT_DIRECTION_UP;
            entity->generatedLights[1].position[3] = 0.0f;
            entity->generatedLights[1].spotCutoff = R_MERGED_LIGHT_SPOT_CUTOFF;
            contributions[lightCount] = diffuseSunContribution;
            lights[lightCount] = &entity->generatedLights[1];
            ++lightCount;

            entity->generatedLights[2].type = R_LIGHT_TYPE_DIFFUSE_SUN;
            entity->generatedLights[2].color[0] = entity->generatedLights[1].color[0];
            entity->generatedLights[2].color[1] = entity->generatedLights[1].color[1];
            entity->generatedLights[2].color[2] = entity->generatedLights[1].color[2];
            entity->generatedLights[2].intensity =
                tr.world->entitySunLightIntensity * R_DIFFUSE_SUN_OPPOSING_SCALE;
            entity->generatedLights[2].ambient[0] = 0.0f;
            entity->generatedLights[2].ambient[1] = 0.0f;
            entity->generatedLights[2].ambient[2] = 0.0f;
            entity->generatedLights[2].ambient[3] = 0.0f;
            entity->generatedLights[2].diffuse[0] = tr.world->entityAmbientScale[0] * R_DIFFUSE_SUN_OPPOSING_SCALE;
            entity->generatedLights[2].diffuse[1] = tr.world->entityAmbientScale[1] * R_DIFFUSE_SUN_OPPOSING_SCALE;
            entity->generatedLights[2].diffuse[2] = tr.world->entityAmbientScale[2] * R_DIFFUSE_SUN_OPPOSING_SCALE;
            entity->generatedLights[2].diffuse[3] = tr.world->entityAmbientScale[3] * R_DIFFUSE_SUN_OPPOSING_SCALE;
            entity->generatedLights[2].specular[0] = 0.0f;
            entity->generatedLights[2].specular[1] = 0.0f;
            entity->generatedLights[2].specular[2] = 0.0f;
            entity->generatedLights[2].specular[3] = 0.0f;
            entity->generatedLights[2].position[0] = 0.0f;
            entity->generatedLights[2].position[1] = 0.0f;
            entity->generatedLights[2].position[2] = R_LIGHT_DIRECTION_DOWN;
            entity->generatedLights[2].position[3] = 0.0f;
            entity->generatedLights[2].spotCutoff = R_MERGED_LIGHT_SPOT_CUTOFF;
            contributions[lightCount] = diffuseSunContribution;
            lights[lightCount] = &entity->generatedLights[2];
            ++lightCount;
            diffuseSunContribution = 0.0f;
        }
    }

    selectedCount = 0;
    for (lightIndex = 0;
         lightIndex < lightCount;
         ++lightIndex) {
        int32_t insertionIndex;
        int32_t moveIndex;

        if (contributions[lightIndex] == 0.0f)
            continue;

        /* 0x004c761f..0x004c76c6: the ranked intensity is written in place
         * and compared from the array; float-consistent code stores the
         * product and the overbright conversion before using them. The
         * candidate light is reread through lights[] (a spilled CSE value,
         * 0x004c7622/0x004c7653), not held in a named local. */
        if (lights[lightIndex]->intensity >= 0.0f) {
            candidateIntensities[lightIndex] =
                contributions[lightIndex] * R_MaxLightIntensity(point, lights[lightIndex]);
            if (lights[lightIndex]->type == R_LIGHT_TYPE_SUN ||
                lights[lightIndex]->type == R_LIGHT_TYPE_DIFFUSE_SUN) {
                candidateIntensities[lightIndex] +=
                    (float)(1 << tr.overbrightBits) *
                    tr.world->entitySunLightIntensity * diffuseSunContribution;
            }

            if (candidateIntensities[lightIndex] <
                r_minEntLightIntensity->value)
                continue;
        } else {
            candidateIntensities[lightIndex] = R_LIGHT_PRIORITY_SENTINEL;
        }

        insertionIndex = 0;
        while (insertionIndex < selectedCount &&
               candidateIntensities[selectedIndices[insertionIndex]] >
                   candidateIntensities[lightIndex]) {
            ++insertionIndex;
        }

        if (insertionIndex >= R_MAX_ENTITY_LIGHTS)
            continue;
        if (selectedCount == R_MAX_ENTITY_LIGHTS)
            selectedCount = R_MAX_ENTITY_LIGHTS - 1;
        for (moveIndex = selectedCount;
             moveIndex > insertionIndex;
             --moveIndex) {
            selectedIndices[moveIndex] = selectedIndices[moveIndex - 1];
        }
        selectedIndices[insertionIndex] = lightIndex;
        ++selectedCount;
    }

    entity->lightCount = selectedCount;
    for (lightIndex = 0;
         lightIndex < selectedCount;
         ++lightIndex) {
        /* 0x004c77fe..0x004c7810: the scale is stored before the light;
         * the selected index is scaled once (shl 2) for both arrays. */
        entity->lights[lightIndex].scale =
            contributions[selectedIndices[lightIndex]] * r_LightScale->value;
        entity->lights[lightIndex].light = lights[selectedIndices[lightIndex]];
    }
    entity->diffuseSunContribution = diffuseSunContribution;

    if (r_showLeafLights->integer > 0)
        R_ShowLeafLights(point, entity);
    /* Merge weights are the ranked intensities. Keep the merge's in-place
     * sun adjustment in this per-call scratch array. */
    if (mergeLights != qfalse)
        R_MergeLights(point, entity, candidateIntensities, selectedIndices);
}

#pragma optimize("", on)

/* Source: CoDUOMP.exe 0x004c78f0..0x004c7977.
 * Name and four-parameter interface: same-module Mac symbol R_PickLights.
 * Windows proves the fullbright/world gates. Both scratch arrays hold 49
 * entries (196 bytes): Mac R_PickLights places contributions at r1+68 and
 * lights at r1+264. The 8-aligned packer slots put them at Windows E-200 and
 * E-400 (0x004c7919..0x004c7923) as 50-entry arrays would, but a 200-byte
 * address-taken array would make c2 shift this aligned frame by 4 (0x19c);
 * retail's 0x194 frame proves neither array size is a multiple of 8. */
void R_PickLights(const trRefdef_t *refdef, const vec3_t point,
                  trRefEntity_t *entity, qboolean mergeLights)
{
    float contributions[R_MAX_ENTITY_LIGHT_CANDIDATES];
    renderer_light_t *lights[R_MAX_ENTITY_LIGHT_CANDIDATES];
    float diffuseSunContribution;
    int32_t lightCount;

    if (tr.world == NULL || tr.world->nodes == NULL ||
        r_entFullbright->integer != 0) {
        entity->lightCount = 0;
        return;
    }

    lightCount = R_GetStaticLightContributions(
        point, contributions, &diffuseSunContribution, lights);
    R_PickFinalLights(refdef, point, entity, lightCount, contributions,
                      diffuseSunContribution, lights, mergeLights);
}

/* Source: CoDUOMP.exe 0x004c7980..0x004c7aab.
 * Name and parameter roles: same-module Mac symbol R_SetupEntityLighting.
 * The inverse-axis shadow direction is deliberately accumulated through the
 * entity field after each source-axis contribution, matching the DLL's float
 * stores and rounding at 0x004c79f3..0x004c7aa1. */
void R_SetupEntityLighting(const trRefdef_t *refdef,
                           trRefEntity_t *entity)
{
    vec3_t samplePoint;

    if (entity->lightingCalculated != 0)
        return;
    entity->lightingCalculated = 1;

    if (((uint32_t)entity->e.renderfx &
         RF_LIGHTING_ORIGIN) != 0U) {
        samplePoint[0] = entity->e.lightingOrigin[0];
        samplePoint[1] = entity->e.lightingOrigin[1];
        samplePoint[2] = entity->e.lightingOrigin[2];
    } else {
        samplePoint[0] = entity->e.origin[0];
        samplePoint[1] = entity->e.origin[1];
        samplePoint[2] = entity->e.origin[2];
    }
    R_PickLights(refdef, samplePoint, entity, qtrue);

    if (r_shadows->integer == 2) {
        axis_t inverseAxis;

        MatrixInverse(entity->e.axis, inverseAxis);
        entity->lightDir[0] =
            inverseAxis[0][0] * tr.sunDirection[0];
        entity->lightDir[1] =
            inverseAxis[0][1] * tr.sunDirection[0];
        entity->lightDir[2] =
            inverseAxis[0][2] * tr.sunDirection[0];
        entity->lightDir[0] +=
            inverseAxis[1][0] * tr.sunDirection[1];
        entity->lightDir[1] +=
            inverseAxis[1][1] * tr.sunDirection[1];
        entity->lightDir[2] +=
            inverseAxis[1][2] * tr.sunDirection[1];
        entity->lightDir[0] +=
            inverseAxis[2][0] * tr.sunDirection[2];
        entity->lightDir[1] +=
            inverseAxis[2][1] * tr.sunDirection[2];
        entity->lightDir[2] +=
            inverseAxis[2][2] * tr.sunDirection[2];
    }
}

/* Source: CoDUOMP.exe 0x004c7ab0..0x004c7bed.
 * Name and parameter roles: same-module Mac symbol
 * R_SetupStaticModelLighting. The persistent model record supplies the
 * precomputed 49-entry contributions/light arrays at +0xc0/+0x184. */
void R_SetupStaticModelLighting(const trRefdef_t *refdef,
                                trRefEntity_t *entity)
{
    renderer_static_model_t *lighting;

    if (r_showLeafLights->integer < 0) {
        R_SetupEntityLighting(refdef, entity);
        return;
    }
    if (entity->lightingCalculated != 0)
        return;

    entity->lightingCalculated = 1;
    lighting = entity->staticModelLighting;
    R_PickFinalLights(refdef, entity->e.lightingOrigin, entity,
                      lighting->lightCount, lighting->contributions,
                      lighting->diffuseSunContribution, lighting->lights,
                      qtrue);

    if (r_shadows->integer == 2) {
        axis_t inverseAxis;

        MatrixInverse(entity->e.axis, inverseAxis);
        entity->lightDir[0] =
            inverseAxis[0][0] * tr.sunDirection[0];
        entity->lightDir[1] =
            inverseAxis[0][1] * tr.sunDirection[0];
        entity->lightDir[2] =
            inverseAxis[0][2] * tr.sunDirection[0];
        entity->lightDir[0] +=
            inverseAxis[1][0] * tr.sunDirection[1];
        entity->lightDir[1] +=
            inverseAxis[1][1] * tr.sunDirection[1];
        entity->lightDir[2] +=
            inverseAxis[1][2] * tr.sunDirection[1];
        entity->lightDir[0] +=
            inverseAxis[2][0] * tr.sunDirection[2];
        entity->lightDir[1] +=
            inverseAxis[2][1] * tr.sunDirection[2];
        entity->lightDir[2] +=
            inverseAxis[2][2] * tr.sunDirection[2];
    }
}
