// Source: uo_cgame_mp_x86.dll 0x30027840..0x300279c7
// Writes a generated bank of numbered flame-sprite shader definitions
// (RTCW cg_flamethrower.c CG_GenerateShaders shape).

#include <stdint.h>
#include <string.h>

#include "client/cgame/client_recovered.h"

void CG_WriteFlameShaderFile(const char *fileName, const char *shaderPrefix,
                             const char *spriteName, int32_t frameCount,
                             const char *sourceBlend, const char *destBlend,
                             const char *extraStageText, qboolean compressed,
                             qboolean noMipMaps)
{
    int32_t fileHandle;
    int b, c, d, lastNumber;
    char str[512];
    int i;

    trap_FS_FOpenFile(fileName, &fileHandle, FS_WRITE);
    for (i = 0; i < frameCount; i++) {
        lastNumber = i;
        b = lastNumber / 100;
        lastNumber -= b * 100;
        c = lastNumber / 10;
        lastNumber -= c * 10;
        d = lastNumber;

        if (compressed) {
            Com_sprintf(str, sizeof(str),
                        "%s%i\n{\n\tnofog%s\n\tallowCompress\n\tcull none\n\t{\n"
                        "\t\tmapcomp gfx/sprites/%s_lg/spr%i%i%i.tga\n"
                        "\t\tmapnocomp sprites/%s/spr%i%i%i.tga\n"
                        "\t\tblendFunc %s %s\n%s\t}\n}\n",
                        shaderPrefix, i + 1, noMipMaps ? "\n\tnomipmaps" : "", spriteName, b, c, d, spriteName, b,
                        c, d, sourceBlend, destBlend, extraStageText);
        } else {
            Com_sprintf(str, sizeof(str),
                        "%s%i\n{\n\tnofog%s\n\tallowCompress\n\tcull none\n\t{\n"
                        "\t\tmap gfx/sprites/%s/spr%i%i%i.tga\n"
                        "\t\tblendFunc %s %s\n%s\t}\n}\n",
                        shaderPrefix, i + 1, noMipMaps ? "\n\tnomipmap" : "", spriteName, b, c, d, sourceBlend,
                        destBlend, extraStageText);
        }
        trap_FS_Write(str, strlen(str), fileHandle);
    }
    trap_FS_FCloseFile(fileHandle);
}
