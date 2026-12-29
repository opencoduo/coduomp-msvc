#include "backend.h"

#include <stdint.h>

#include "gl_api.h"
#include "gl_state.h"

/* The renderer's luminance weights (renderer_init.c). */
extern const vec3_t rendererLuminanceWeights;

/* Source: CoDUOMP.exe 0x004be8f0..0x004bea2a.
 * Name: same-module Mac symbol RB_SetupLight. The Windows optimizer carries
 * the light pointer and slot index in registers; maintained source uses a
 * normal portable signature. */
void RB_SetupLight(const renderer_light_t *light, int32_t lightIndex,
                   float scale)
{
    const uint32_t glLight = GL_LIGHT0 + (uint32_t)lightIndex;
    vec4_t ambient;
    vec4_t diffuse;

    /* Retail 0x004be96a and 0x004be981 issue the ambient call in each arm. */
    if (scale != 1.0f) {
        ambient[0] = light->ambient[0] * scale;
        ambient[1] = light->ambient[1] * scale;
        ambient[2] = light->ambient[2] * scale;
        ambient[3] = 1.0f;
        diffuse[0] = light->diffuse[0] * scale;
        diffuse[1] = light->diffuse[1] * scale;
        diffuse[2] = light->diffuse[2] * scale;
        diffuse[3] = 1.0f;
        qglLightfv(glLight, GL_AMBIENT, ambient);
        qglLightfv(glLight, GL_DIFFUSE, diffuse);
    } else {
        qglLightfv(glLight, GL_AMBIENT, light->ambient);
        qglLightfv(glLight, GL_DIFFUSE, light->diffuse);
    }
    qglLightfv(glLight, GL_SPECULAR, light->specular);
    qglLightfv(glLight, GL_POSITION, light->position);
    qglLightfv(glLight, GL_SPOT_DIRECTION, light->spotDirection);
    qglLightf(glLight, GL_SPOT_EXPONENT, light->spotExponent);
    qglLightf(glLight, GL_SPOT_CUTOFF, light->spotCutoff);
    qglLightf(glLight, GL_CONSTANT_ATTENUATION,
              light->constantAttenuation);
    qglLightf(glLight, GL_LINEAR_ATTENUATION, light->linearAttenuation);
    qglLightf(glLight, GL_QUADRATIC_ATTENUATION,
              light->quadraticAttenuation);

    if (lightIndex >= glState.enabledLightCount)
        qglEnable(glLight);
}

/* Source: CoDUOMP.exe 0x004bea30..0x004bec61.
 * Name: same-module Mac symbol RB_EnableHWLights. The ambient color is a
 * three-float local (0x004bea90..0x004beabc) passed to the four-float
 * GL_LIGHT_MODEL_AMBIENT query, so its alpha is the stack word that holds
 * sortedLights[0] (0x004bebc3). */
qboolean RB_EnableHWLights(void)
{
    renderer_entity_light_t *sortedLights[R_MAX_ENTITY_LIGHTS];
    vec3_t ambient;
    qboolean loadedLightMatrix;
    renderer_entity_light_t *entry;
    int i, j;

    if (glState.currentLightingEntity == backEnd.currentEntity &&
        glState.currentLightingFlags == (tess.shader->lightingFlags & SHADER_LIGHTING_ENTITY_MASK)) {
        return qfalse;
    }

    glState.currentLightingEntity = backEnd.currentEntity;
    glState.currentLightingFlags = tess.shader->lightingFlags & SHADER_LIGHTING_ENTITY_MASK;
    loadedLightMatrix = qfalse;

    ambient[0] = tr.world->entityAmbientBase[0] + tr.world->entityAmbientScale[0] * backEnd.currentEntity->diffuseSunContribution;
    ambient[1] = tr.world->entityAmbientBase[1] + tr.world->entityAmbientScale[1] * backEnd.currentEntity->diffuseSunContribution;
    ambient[2] = tr.world->entityAmbientBase[2] + tr.world->entityAmbientScale[2] * backEnd.currentEntity->diffuseSunContribution;
    if (backEnd.currentEntity->e.renderfx & RENDERER_ENTITY_FORCE_MIN_LIGHT) {
        const float luminance = ambient[0] * rendererLuminanceWeights[0] + (ambient[1] * rendererLuminanceWeights[1] + ambient[2] * rendererLuminanceWeights[2]);
        const float minimumLight = tr.identityLight * r_entMinLight->value;

        if (luminance == 0.0f) {
            ambient[0] = minimumLight;
            ambient[1] = minimumLight;
            ambient[2] = minimumLight;
        } else if (luminance < minimumLight) {
            const float scale = minimumLight / luminance;
            ambient[0] *= scale;
            ambient[1] *= scale;
            ambient[2] *= scale;
        }
    }

    qglLightModelfv(GL_LIGHT_MODEL_AMBIENT, ambient);

    for (i = 0; i < backEnd.currentEntity->lightCount; i++) {
        entry = &backEnd.currentEntity->lights[i];
        for (j = i; j > 0; j--) {
            /* The second comparison is the original raw light address
             * ordering. */
            if (entry->light->type > sortedLights[j - 1]->light->type || entry->light > sortedLights[j - 1]->light)
                break;
            sortedLights[j] = sortedLights[j - 1];
        }
        sortedLights[j] = entry;
    }

    if (backEnd.currentEntity->lightCount) {
        qglLoadMatrixf(tr.viewParms.world.modelMatrix);
        loadedLightMatrix = qtrue;
    }

    for (i = 0; i < backEnd.currentEntity->lightCount; i++)
        RB_SetupLight(sortedLights[i]->light, i, sortedLights[i]->scale);

    for (; i < glState.enabledLightCount; i++)
        qglDisable(GL_LIGHT0 + i);

    glState.enabledLightCount = backEnd.currentEntity->lightCount;
    return loadedLightMatrix;
}
