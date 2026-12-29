#ifndef RENDERER_DLIGHTS_C_DECLS
#define RENDERER_DLIGHTS_C_DECLS
#include "backend.h"

#include "gl_state.h"

/* Q3 vector macros: the flat dot product of R_TransformDlights gives retail's address temporaries and, in the
 * rotate arm's third row, the position-first product order on an equal operand rank (0x004c5fcb). */
#ifndef DotProduct
#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#endif
#ifndef VectorSubtract
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#endif
#endif /* RENDERER_DLIGHTS_C_DECLS */

#if !defined(RENDERER_DLIGHTS_C_PIECE) || RENDERER_DLIGHTS_C_PIECE == 1
/* Source: CoDUOMP.exe 0x004c5f20..0x004c5fe4.
 * Name and source parameter roles: same-module Mac symbol
 * R_TransformDlights. A directional light (position.w == 0) is rotated;
 * positional lights are translated by the orientation origin before the same
 * three dot products. Windows proves the 0x88 light stride and +0x78 output. */
void R_TransformDlights(int32_t lightCount, renderer_light_t *lights,
                        const orientationr_t *orientation)
{
    int32_t i;
    vec3_t temp;

    for (i = 0; i < lightCount; i++, lights++) {
        if (lights->position[3] != 0.0f) {
            VectorSubtract(lights->position, orientation->origin, temp);
            lights->transformedPosition[0] = DotProduct(temp, orientation->axis[0]);
            lights->transformedPosition[1] = DotProduct(temp, orientation->axis[1]);
            lights->transformedPosition[2] = DotProduct(temp, orientation->axis[2]);
        } else {
            lights->transformedPosition[0] = DotProduct(lights->position, orientation->axis[0]);
            lights->transformedPosition[1] = DotProduct(lights->position, orientation->axis[1]);
            lights->transformedPosition[2] = DotProduct(lights->position, orientation->axis[2]);
        }
    }
}

/* Source: CoDUOMP.exe 0x004c5ff0..0x004c60b2.
 * Name and bmodel parameter role: same-module Mac symbol R_DlightBmodel.
 * The Windows comparisons reject only a proved separation greater than the
 * radius, so unordered float comparisons remain non-rejecting. The resulting
 * mask is written both to tr.currentEntity and eligible surface payloads. */
void R_DlightBmodel(bmodel_t *bmodel)
{
    int32_t i;
    int32_t j;
    renderer_light_t *dl;
    uint32_t mask;
    msurface_t *surf;

    /* transform all the lights */
    R_TransformDlights(tr.refdef.num_dlights, tr.refdef.dlights,
                       &tr.orientation);

    mask = 0;
    for (i = 0; i < tr.refdef.num_dlights; i++) {
        dl = &tr.refdef.dlights[i];

        /* see if the point is close enough to the bounds to matter */
        for (j = 0; j < 3; j++) {
            if (dl->transformedPosition[j] - bmodel->bounds[1][j] > dl->radius)
                break;
            if (bmodel->bounds[0][j] - dl->transformedPosition[j] > dl->radius)
                break;
        }
        if (j < 3)
            continue;

        /* we need to check this light */
        mask |= 1 << i;
    }

    tr.currentEntity->dlightBits = mask;

    /* set the dlight bits in all the surfaces */
    for (i = 0; i < bmodel->numSurfaces; i++) {
        surf = bmodel->firstSurface + i;
        if (surf->data->surfaceType >= R_SURFACE_INDEXED_POSITION_FIRST)
            ((renderer_lit_surface_t *)surf->data)->dlightBits = mask;
    }
}
#endif

#if !defined(RENDERER_DLIGHTS_C_PIECE) || RENDERER_DLIGHTS_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0050eed0..0x0050ef5b.
 * Name and parameter order: same-module Mac symbol R_CullDlightsForBox. The
 * PE walks only bits present in the input mask and tests strict overlap with
 * the transformed light position and radius on all three axes. The x87
 * branches reject `high <= min` and `low >= max`; unordered comparisons take
 * neither rejection branch. */
uint32_t R_CullDlightsForBox(const vec3_t boundsMin,
                             const vec3_t boundsMax,
                             uint32_t dlightBits)
{
    uint32_t survivingBits = 0;
    uint32_t lightBit;
    renderer_light_t *light = tr.refdef.dlights;

    for (lightBit = 1; dlightBits != 0; lightBit *= 2, ++light) {
        if ((dlightBits & lightBit) == 0)
            continue;
        dlightBits &= ~lightBit;

        if (light->radius + light->transformedPosition[0] <= boundsMin[0])
            continue;
        if (light->transformedPosition[0] - light->radius >= boundsMax[0])
            continue;
        if (light->radius + light->transformedPosition[1] <= boundsMin[1])
            continue;
        if (light->transformedPosition[1] - light->radius >= boundsMax[1])
            continue;
        if (light->radius + light->transformedPosition[2] <= boundsMin[2])
            continue;
        if (light->transformedPosition[2] - light->radius >= boundsMax[2])
            continue;

        survivingBits |= lightBit;
    }

    return survivingBits;
}
#endif

#if !defined(RENDERER_DLIGHTS_C_PIECE) || RENDERER_DLIGHTS_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0051ca30..0x0051cd06.
 * Name: same-module Mac symbol R_DlightTris. LTCG unrolls the original loop
 * four lights at a time, followed by the one-light tail. The maintained loop
 * preserves its bounded light count, input-mask test, and unordered-float
 * behavior without retaining the generated unrolling. */
uint32_t R_DlightTris(renderer_lit_surface_t *surface,
                      uint32_t dlightBits)
{
    int32_t i;
    renderer_light_t *dl;
    uint32_t mask = 0;

    /* 0x0051ca36: the light pointer is loaded before the count test and
     * advances by one light per pass, unbiased. */
    dl = tr.refdef.dlights;
    for (i = 0; i < tr.refdef.num_dlights; i++, dl++) {
        if (!(dlightBits & (1 << i)))
            continue;
        if (surface->bounds[0][0] >= dl->transformedPosition[0] + dl->radius ||
            dl->transformedPosition[0] - dl->radius >= surface->bounds[1][0] ||
            surface->bounds[0][1] >= dl->transformedPosition[1] + dl->radius ||
            dl->transformedPosition[1] - dl->radius >= surface->bounds[1][1] ||
            dl->radius + dl->transformedPosition[2] <= surface->bounds[0][2] ||
            dl->transformedPosition[2] - dl->radius >= surface->bounds[1][2])
            continue;
        mask |= 1 << i;
    }

    return mask;
}

/* Source: CoDUOMP.exe 0x0051cd10..0x0051cd36.
 * Name: same-module Mac symbol R_DlightSurface. Surface kinds below the
 * indexed-position range cannot retain a light mask. For lit surfaces the
 * filtered mask is stored in the surface, while the return and performance
 * counter are driven by the original nonzero input mask exactly as the PE
 * tests EDI after R_DlightTris returns. */
uint32_t R_DlightSurface(msurface_t *worldSurface, uint32_t dlightBits)
{
    renderer_surface_t *surface = worldSurface->data;

    if (surface->surfaceType >= R_SURFACE_INDEXED_POSITION_FIRST) {
        ((renderer_lit_surface_t *)surface)->dlightBits =
            R_DlightTris((renderer_lit_surface_t *)surface, dlightBits);
    } else {
        dlightBits = 0;
    }

    if (dlightBits != 0)
        ++tr.pc.dlightSurfaceCount;

    /* 0x0051cd2f returns the input mask, not the filtered surface mask. */
    return dlightBits;
}
#endif
