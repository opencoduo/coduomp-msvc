#include "backend.h"

#include "renderer_cvars.h"

#include <math.h>
#include <stdint.h>

#define R_COLOR_MAPPING_INV_255_F 0.003921568859368563f /* 0x3b808081 */

/* Source: CoDUOMP.exe 0x0050a650..0x0050a851.
 * Name and source boundary: exact same-module Mac symbol
 * R_SetColorMappings. The four tables consumed by R_LightScaleTexture are
 * kept distinct because hardware gamma changes which overbright operation
 * must be performed in software. */
void R_SetColorMappings(void)
{
    int32_t i;
    int32_t j;
    int32_t inf;
    int32_t shift;
    float g;

    tr.overbrightBits = 0;
    if (glConfig.deviceSupportsGamma && glConfig.isFullscreen &&
        r_overBrightBits->integer != 0) {
        tr.overbrightBits = 1;
    }

    tr.identityLight = 1.0f / (1 << tr.overbrightBits);
    tr.identityLightByte = (uint8_t)(255 * tr.identityLight);

    if (r_intensity->value <= 1)
        ri.Cvar_Set("r_intensity", "1");
    if (r_gamma->value < 0.5f)
        ri.Cvar_Set("r_gamma", "0.5");
    else if (r_gamma->value > 3.0f)
        ri.Cvar_Set("r_gamma", "3.0");

    g = r_gamma->value;
    shift = tr.overbrightBits;
    for (i = 0; i < 256; i++) {
        if (g == 1) {
            inf = i;
        } else {
            inf = 255 * pow(i * R_COLOR_MAPPING_INV_255_F, 1.0f / g) + 0.5;
        }
        if (inf < 0)
            inf = 0;
        else if (inf > 255)
            inf = 255;
        s_gammatable[i] = inf;

        j = i << shift;
        if (j < 0)
            j = 0;
        else if (j > 255)
            j = 255;
        s_overbrighttable[i] = j;
        s_inverseoverbrighttable[i] = i >> shift;

        inf <<= shift;
        if (inf < 0)
            inf = 0;
        else if (inf > 255)
            inf = 255;
        s_gammaOverbrightTable[i] = inf;
    }

    for (i = 0; i < 256; i++) {
        j = i * r_intensity->value;
        if (j > 255)
            j = 255;
        s_intensitytable[i] = j;
    }

    if (glConfig.deviceSupportsGamma) {
        GLimp_SetGamma(s_gammaOverbrightTable,
                       s_gammaOverbrightTable,
                       s_gammaOverbrightTable);
    }
}
