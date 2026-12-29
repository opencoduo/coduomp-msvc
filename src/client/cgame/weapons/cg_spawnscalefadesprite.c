// Source: uo_cgame_mp_x86.dll 0x30048050..0x300480e5

#include "../client_recovered.h"
#include "math/vector_macros.h"

void CG_SpawnScaleFadeSprite(const vec3_t origin, qhandle_t shader, int32_t radius, int32_t duration)
{
    localEntity_t *le;
    refEntity_t *re;

    le = CG_AllocLocalEntity();
    le->leType = LE_SCALE_FADE;
    le->leFlags = LEF_SCALE_FADE_NO_RADIUS;
    le->endTime = cg.time + duration;
    le->lifeRate = 1.0f / duration;

    /* Q3 CG_SmokePuff shape: the refEntity fields go through `re`, so their
     * stores keep source order against the le->color store. */
    re = &le->refEntity;
    VectorCopy(origin, re->origin);
    re->shaderTime = cg.time * 0.001f;
    re->reType = RT_SPLASH;
    re->spriteShaderHandle = shader;
    re->shaderRGBA[0] = 255;
    re->shaderRGBA[1] = 255;
    re->shaderRGBA[2] = 255;
    re->shaderRGBA[3] = 255;
    re->radius = radius;
    le->color[3] = 1.0f;
}
