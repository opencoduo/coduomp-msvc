#include "backend.h"
#include "gl_api.h"
#include "renderer_api.h"

/* Source: CoDUOMP.exe 0x00503d50..0x00503d8b.
 * Name and shader-handle argument: exact same-module Mac symbol
 * RE_GetShaderName. Invalid and default-shader handles deliberately expose
 * the empty string rather than the renderer's internal default-shader name. */
const char *RE_GetShaderName(int32_t shaderHandle)
{
    /* LTCG inlines R_GetShaderByHandle; its default-shader result folds
     * into the empty-string return (0x00503d71). */
    shader_t *shader = R_GetShaderByHandle(shaderHandle);

    if (shader == tr.defaultShader)
        return "";
    return shader->name;
}

/* Source: CoDUOMP.exe 0x00503d90..0x00503dba.
 * Name and shader-handle argument: exact same-module Mac symbol
 * R_GetShaderByHandle. */
shader_t *R_GetShaderByHandle(int32_t shaderHandle)
{
    if (shaderHandle < 0) {
        ri.Printf(R_PRINT_WARNING,
                  "R_GetShaderByHandle: out of range hShader '%d'\n",
                  shaderHandle);
        return tr.defaultShader;
    }
    if (shaderHandle >= tr.numShaders) {
        ri.Printf(R_PRINT_WARNING,
                  "R_GetShaderByHandle: out of range hShader '%d'\n",
                  shaderHandle);
        return tr.defaultShader;
    }

    return tr.shaders[shaderHandle];
}

/* Source: CoDUOMP.exe 0x00503dc0..0x00503f20.
 * Name and no-argument signature: exact same-module Mac symbol
 * R_ShaderList_f. A second command argument selects the sorted shader table;
 * the ordinary command order is registration order. */
void R_ShaderList_f(void)
{
    int32_t listedShaderCount;
    int32_t shaderIndex;

    ri.Printf(R_PRINT_ALL, "-----------------------\n");

    listedShaderCount = 0;

    for (shaderIndex = 0;
         shaderIndex < tr.numShaders;
         ++shaderIndex) {
        shader_t *const shader =
            ri.Cmd_Argc() > 1
                ? tr.sortedShaders[shaderIndex]
                : tr.shaders[shaderIndex];

        ri.Printf(R_PRINT_ALL, "%i ", shader->numUnfoggedPasses);

        /* 0x00503e19..0x00503f0b: Quake III if/else chains, one Printf per
         * arm. */
        if (shader->lightmapIndex >= 0)
            ri.Printf(R_PRINT_ALL, "L ");
        else
            ri.Printf(R_PRINT_ALL, "  ");

        /* Null-stage test outermost: retail emits "      " after "MT(d) ". */
        if (shader->stages[0] != NULL) {
            if (shader->stages[0]->bundle[1].textureEnvMode == GL_ADD)
                ri.Printf(R_PRINT_ALL, "MT(a) ");
            else if (shader->stages[0]->bundle[1].textureEnvMode == GL_MODULATE)
                ri.Printf(R_PRINT_ALL, "MT(m) ");
            else if (shader->stages[0]->bundle[1].textureEnvMode == GL_DECAL)
                ri.Printf(R_PRINT_ALL, "MT(d) ");
            else
                ri.Printf(R_PRINT_ALL, "      ");
        } else {
            ri.Printf(R_PRINT_ALL, "      ");
        }

        if ((shader->flags & SHADER_FLAG_EXPLICITLY_DEFINED) != 0)
            ri.Printf(R_PRINT_ALL, "E ");
        else
            ri.Printf(R_PRINT_ALL, "  ");

        if (shader->optimalStageIteratorFunc == tr.stageIteratorFunc) {
            ri.Printf(R_PRINT_ALL, "gen ");
        } else if (shader->optimalStageIteratorFunc == RB_StageIteratorSky) {
            ri.Printf(R_PRINT_ALL, "sky ");
        } else {
            ri.Printf(R_PRINT_ALL, "    ");
        }

        if ((shader->flags & SHADER_FLAG_DEFAULTED) != 0)
            ri.Printf(R_PRINT_ALL, ": %s (DEFAULTED)\n", shader->name);
        else
            ri.Printf(R_PRINT_ALL, ": %s\n", shader->name);
        ++listedShaderCount;
    }

    ri.Printf(R_PRINT_ALL, "%i total shaders\n", listedShaderCount);
    ri.Printf(R_PRINT_ALL, "------------------\n");
}
