#include "gl_state.h"

#include "backend.h"
#include "gl_api.h"
#include "../surface_types.h"

/* Quake III tr_backend.c data: retail allocates backEndData and backEnd as the last renderer common
 * group, after tr_init's glState and glConfig. The Quake 3 name `backEndData` (key 180) puts
 * the pointer before backEnd (634) as retail does (0x0489a0e0, 0x0489a100); it is one pointer here, never
 * indexed. */
backEndData_t *backEndData;
backEndState_t backEnd;

/* Quake 3 tr_backend.c's s_flipMatrix: retail keeps this unreferenced copy as tr_backend's first .data
 * (0x005ce3a8..0x005ce3e7, before overdrawColors); R_RotateForViewer uses tr_main's rendererFlipMatrix. */
static float s_flipMatrix[16] = {
    0.0f, 0.0f, -1.0f, 0.0f,
    -1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f
};

/* The tr_backend unit opens with its writable tables: retail .data holds
 * overdrawColors, overdrawStencilReferences and surfaceParms in that order (0x005ce3e8,
 * 0x005ce490, 0x005ce4c8), and the surfaceParms names are the last tr_backend string
 * literals (0x005a3264..0x005a3457, after GL_Bind's), so the table precedes every function. */
/* Writable (.data) overdraw tables, colors at original 0x005ce3e8 followed
 * by the stencil references at 0x005ce490. */
vec3_t overdrawColors[] = {
    {0.0f, 0.0f, 0.0f},
    {0.0f, 1.0f, 0.0f},
    {0.0f, 1.0f, 1.0f},
    {0.0f, 0.0f, 1.0f},
    {1.0f, 1.0f, 0.0f},
    {1.0f, 0.699999988079071f, 0.0f},
    {1.0f, 0.0f, 0.0f},
    {1.0f, 0.30000001192092896f, 0.30000001192092896f},
    {1.0f, 0.5f, 0.5f},
    {1.0f, 0.0f, 0.699999988079071f},
    {1.0f, 0.0f, 1.0f},
    {0.5199999809265137f, 0.4099999964237213f, 0.30000001192092896f},
    {1.0f, 1.0f, 1.0f},
    {0.5f, 0.5f, 0.5f}
};
int overdrawStencilReferences[] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 20, 40, 80, 200
};

#define SURFACE_TYPE_INFO(type_, name_, hasContents_, contents_) \
    {                                                            \
        (name_), (hasContents_),                                  \
        (uint32_t)(type_) << SURFACE_TYPE_SHIFT, (contents_)      \
    }

/* Original Win32 0x005ce4c8..0x005ce837. This is one sentinel-terminated
 * infoParms table: the 22 material surface-type rows are followed immediately
 * by the 32 general surface-parm rows. ParseSurfaceParm walks the complete
 * table, while surface-type conversion and RE_PickShader use their respective
 * proven subranges. The second field is set precisely for rows that clear the
 * default solid contents classification, but no CoDUOMP.exe table consumer
 * reads that column. */
surfaceParm_t surfaceParms[] = {
    SURFACE_TYPE_INFO(SURFACE_TYPE_BARK, "bark", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_BRICK, "brick", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_CARPET, "carpet", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_CLOTH, "cloth", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_CONCRETE, "concrete", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_DIRT, "dirt", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_FLESH, "flesh", qfalse, 0),
    SURFACE_TYPE_INFO(
        SURFACE_TYPE_FOLIAGE, "foliage", qtrue,
        CONTENTS_FOLIAGE),
    SURFACE_TYPE_INFO(
        SURFACE_TYPE_GLASS, "glass", qtrue,
        CONTENTS_GLASS),
    SURFACE_TYPE_INFO(SURFACE_TYPE_GRASS, "grass", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_GRAVEL, "gravel", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_ICE, "ice", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_METAL, "metal", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_MUD, "mud", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_PAPER, "paper", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_PLASTER, "plaster", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_ROCK, "rock", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_SAND, "sand", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_SNOW, "snow", qfalse, 0),
    SURFACE_TYPE_INFO(
        SURFACE_TYPE_WATER, "water", qtrue,
        CONTENTS_WATER),
    SURFACE_TYPE_INFO(SURFACE_TYPE_WOOD, "wood", qfalse, 0),
    SURFACE_TYPE_INFO(SURFACE_TYPE_ASPHALT, "asphalt", qfalse, 0),
    /* These general surface-parm names are source data rather than synthesized
     * diagnostic labels: RE_PickShader reports a row whenever its corresponding
     * surfaceFlags or contents mask is present in the collision trace. */
    {"opaqueglass", qfalse,
     (uint32_t)SURFACE_TYPE_GLASS << SURFACE_TYPE_SHIFT, 0},
    {"clipmissile", qtrue, 0, CONTENTS_CLIPMISSILE},
    {"ai_nosight", qtrue, 0, CONTENTS_AI_NOSIGHT},
    {"clipshot", qtrue, 0, CONTENTS_CLIPSHOT},
    {"playerclip", qtrue, 0, CONTENTS_PLAYERCLIP},
    {"monsterclip", qtrue, 0, CONTENTS_MONSTERCLIP},
    {"vehicleclip", qtrue, 0, CONTENTS_VEHICLECLIP},
    {"itemclip", qtrue, 0, CONTENTS_ITEMCLIP},
    {"nodrop", qtrue, 0, CONTENTS_NODROP},
    {"nonsolid", qtrue, SURF_NONSOLID, 0},
    {"origin", qtrue, 0, CONTENTS_ORIGIN},
    {"detail", qfalse, 0, CONTENTS_DETAIL},
    {"structural", qfalse, 0, CONTENTS_STRUCTURAL},
    {"portal", qtrue, SURF_PORTAL, 0},
    {"canshootclip", qfalse, 0, CONTENTS_CANSHOOTCLIP},
    {"sky", qfalse, SURF_SKY, CONTENTS_SKY},
    {"lightfilter", qfalse, SURF_LIGHTFILTER, 0},
    {"alphashadow", qfalse, SURF_ALPHASHADOW, 0},
    {"castshadow", qfalse, SURF_CASTSHADOW, 0},
    {"hint", qfalse, SURF_HINT, 0},
    {"slick", qfalse, SURF_SLICK, 0},
    {"noimpact", qfalse, SURF_NOIMPACT, 0},
    {"nomarks", qfalse, SURF_NOMARKS, 0},
    {"ladder", qfalse, SURF_LADDER, 0},
    {"nodamage", qfalse, SURF_NODAMAGE, 0},
    {"nosteps", qfalse, SURF_NOSTEPS, 0},
    {"nodraw", qfalse, SURF_NODRAW, 0},
    {"pointlight", qfalse, SURF_POINTLIGHT, 0},
    {"nolightmap", qfalse, SURF_NOLIGHTMAP, 0},
    {"nodlight", qfalse, SURF_NODLIGHT, 0},
    {"hmgstanding", qtrue, 0, CONTENTS_HMG_STANDING},
    {"hmgcrouching", qtrue, 0, CONTENTS_HMG_CROUCHING},
    {NULL, qfalse, 0, 0}
};

#undef SURFACE_TYPE_INFO

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_gl_state, __LINE__, sizeof(surfaceParms) ==
                   55 * sizeof(surfaceParms[0]),
               "surface-parm table row count changed");


/* Source: CoDUOMP.exe 0x004bd990..0x004bda33.
 * Name: same-module Mac symbol GL_Bind. */
void GL_Bind(image_t *image)
{
    uint32_t texnum;

    /* Retail keeps the NULL image pointer after substituting the default
     * texnum, so the target and frameUsed accesses below dereference it. */
    if (image == NULL) {
        ri.Printf(R_PRINT_WARNING, "GL_Bind: NULL image\n");
        texnum = tr.defaultImage->texnum;
    } else {
        texnum = image->texnum;
    }

    if (r_nobind->integer != 0 && tr.dlightImage != NULL)
        texnum = tr.dlightImage->texnum;

    if (glState.currentTextureTargets[glState.currenttmu] != image->target) {
        if (glState.currentTextureTargets[glState.currenttmu] != 0)
            qglDisable(glState.currentTextureTargets[glState.currenttmu]);
        qglEnable(image->target);
        glState.currentTextureTargets[glState.currenttmu] = image->target;
    }

    if (glState.currenttextures[glState.currenttmu] != texnum) {
        image->frameUsed = tr.frameCount;
        glState.currenttextures[glState.currenttmu] = texnum;
        qglBindTexture(image->target, texnum);
    }
}

/* Source: CoDUOMP.exe 0x004bda40..0x004bda73.
 * Provisional name: role proved by the per-TMU target cache and matching
 * qglDisable/qglEnable calls; no same-module Mac symbol survives for this
 * Windows helper. */
void GL_SetTextureTarget(uint32_t target)
{
    if (glState.currentTextureTargets[glState.currenttmu] == target)
        return;

    if (glState.currentTextureTargets[glState.currenttmu] != 0)
        qglDisable(glState.currentTextureTargets[glState.currenttmu]);
    if (target != 0)
        qglEnable(target);
    glState.currentTextureTargets[glState.currenttmu] = target;
}

/* Source: CoDUOMP.exe 0x004bda80..0x004bdab6.
 * Name: same-module Mac symbol GL_SelectTexture. */
void GL_SelectTexture(int32_t textureUnit)
{
    if (glState.currenttmu != textureUnit) {
        qglActiveTextureARB(GL_TEXTURE0_ARB + textureUnit);
        glState.currenttmu = textureUnit;
    }
    if (glState.currentClientTmu != textureUnit) {
        qglClientActiveTextureARB(GL_TEXTURE0_ARB + textureUnit);
        glState.currentClientTmu = textureUnit;
    }
}

/* Source: CoDUOMP.exe 0x004bdac0..0x004bdbae.
 * Provisional name: the Windows-only helper binds image1 on TMU 1 followed by
 * image0 on TMU 0 and leaves both server/client selectors on TMU 0. */
void GL_BindMultitexture(image_t *image0, image_t *image1)
{
    uint32_t texnum1 = image1->texnum;
    uint32_t texnum0 = image0->texnum;

    /* 0x4bdad7 r_nobind override (same as GL_Bind): when r_nobind && dlightImage,
     * BOTH texture-unit bind texnums become dlightImage->texnum (0x4bdae7
     * ESI=dlight->texnum; 0x4bdaea EDI=ESI), while frameUsed is still written to the
     * real image0/image1. A prior pass omitted this override entirely. */
    if (r_nobind->integer != 0 && tr.dlightImage != NULL) {
        texnum1 = tr.dlightImage->texnum;
        texnum0 = tr.dlightImage->texnum;
    }

    if (glState.currenttextures[1] != texnum1) {
        GL_SelectTexture(1);
        image1->frameUsed = tr.frameCount;
        glState.currenttextures[1] = texnum1;
        qglBindTexture(GL_TEXTURE_2D, texnum1);
    }

    if (glState.currenttextures[0] != texnum0) {
        GL_SelectTexture(0);
        image0->frameUsed = tr.frameCount;
        glState.currenttextures[0] = texnum0;
        qglBindTexture(GL_TEXTURE_2D, texnum0);
    }
}

/* Source: CoDUOMP.exe 0x004bdbb0..0x004bdc15.
 * Name and enum roles: same-module Mac symbol GL_Cull plus the proved
 * GL_CULL_FACE/GL_FRONT/GL_BACK calls. */
void GL_Cull(cullType_t cullType)
{
    if (glState.faceCulling == cullType)
        return;

    if (cullType == CT_TWO_SIDED) {
        qglDisable(GL_CULL_FACE);
    } else {
        if (glState.faceCulling == CT_TWO_SIDED)
            qglEnable(GL_CULL_FACE);

        if (cullType == CT_BACK_SIDED) {
            if (backEnd.viewParms.isMirror)
                qglCullFace(GL_FRONT);
            else
                qglCullFace(GL_BACK);
        } else {
            if (backEnd.viewParms.isMirror)
                qglCullFace(GL_BACK);
            else
                qglCullFace(GL_FRONT);
        }
    }

    glState.faceCulling = cullType;
}

/* Source: CoDUOMP.exe 0x004bdc20..0x004bdcbd.
 * Name: same-module Mac symbol GL_TexEnv. */
void GL_TexEnv(int32_t environment)
{
    if (environment == glState.texEnv[glState.currenttmu])
        return;

    glState.texEnv[glState.currenttmu] = environment;
    switch (environment) {
    case GL_REPLACE:
        qglTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        break;
    case GL_ADD:
        qglTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_ADD);
        break;
    case GL_MODULATE:
        qglTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        break;
    case GL_DECAL:
        qglTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL);
        break;
    default:
        ri.Error(ERR_DROP, "\x15GL_TexEnv: invalid env '%x' passed\n",
                 environment);
        break;
    }
}

/* Source: CoDUOMP.exe 0x004bdcc0..0x004bdce5.
 * Name: same-module Mac symbol GL_Normalize. The argument is the exact GL
 * normalize/rescale capability, or zero to leave both disabled. */
void GL_Normalize(uint32_t target)
{
    if (target == glState.normalizeTarget)
        return;

    if (glState.normalizeTarget != 0)
        qglDisable(glState.normalizeTarget);
    glState.normalizeTarget = target;
    if (target != 0)
        qglEnable(target);
}

/* Source: CoDUOMP.exe 0x004bdcf0..0x004be0fb.
 * Name: same-module Mac symbol GL_State. The Windows body proves the CoD/UO
 * extensions for fixed-function lighting/fog, three polygon-offset modes, and
 * the four optional vertex/fragment-program capabilities. */
void GL_State(uint32_t stateBits)
{
    uint32_t diff = stateBits ^ glState.glStateBits;
    uint32_t sourceFactor;
    uint32_t destinationFactor;

    if (diff == 0)
        return;

    if ((diff & GLS_DEPTH_BITS) != 0) {
        if ((diff & GLS_DEPTHTEST_DISABLE) != 0) {
            if ((stateBits & GLS_DEPTHTEST_DISABLE) != 0)
                qglDisable(GL_DEPTH_TEST);
            else
                qglEnable(GL_DEPTH_TEST);
        }

        if ((stateBits & GLS_DEPTHFUNC_EQUAL) != 0)
            qglDepthFunc(GL_EQUAL);
        else if ((stateBits & GLS_DEPTHFUNC_GREATER) != 0)
            /* 0x4bdd45 PUSH 0x207 = GL_ALWAYS, not GL_GEQUAL (0x206): this state bit
             * installs an always-pass depth test (siblings EQUAL->0x202, default
             * LEQUAL->0x203 confirm the exact reads). A prior pass used GL_GEQUAL. */
            qglDepthFunc(GL_ALWAYS);
        else
            qglDepthFunc(GL_LEQUAL);
    }

    if (diff & GLS_DEPTHMASK_TRUE) {
        if (stateBits & GLS_DEPTHMASK_TRUE)
            qglDepthMask(GL_TRUE);
        else
            qglDepthMask(GL_FALSE);
    }

    if (diff & GLS_POLYMODE_LINE) {
        if (stateBits & GLS_POLYMODE_LINE)
            qglPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        else
            qglPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    if ((diff & GLS_ATEST_BITS) != 0) {
        switch (stateBits & GLS_ATEST_BITS) {
        case 0:
            qglDisable(GL_ALPHA_TEST);
            break;
        case GLS_ATEST_GT_0:
            qglEnable(GL_ALPHA_TEST);
            qglAlphaFunc(GL_GREATER, 0.0f);
            break;
        case GLS_ATEST_LT_128:
            qglEnable(GL_ALPHA_TEST);
            qglAlphaFunc(GL_LESS, 0.5f);
            break;
        case GLS_ATEST_GE_128:
            qglEnable(GL_ALPHA_TEST);
            qglAlphaFunc(GL_GEQUAL, 0.5f);
            break;
        default:
            break;
        }
    }

    if ((diff & GLS_LIGHTING) != 0) {
        /* Retail 0x004bde23..0x004bde45 tests the world lights, then
         * r_fullbright, then the requested bit. */
        if (tr.world->lightIndexCount && !r_entFullbright->integer &&
            (stateBits & GLS_LIGHTING)) {
            qglEnable(GL_LIGHTING);
        } else {
            qglDisable(GL_LIGHTING);
            if ((stateBits & GLS_LIGHTING) != 0) {
                if ((glState.clientStateBits & GLS_CLIENT_COLOR_ARRAY) != 0) {
                    qglDisableClientState(GL_COLOR_ARRAY);
                    glState.clientStateBits &= ~GLS_CLIENT_COLOR_ARRAY;
                }
                qglColor3f(tr.identityLight, tr.identityLight,
                           tr.identityLight);
                stateBits &= ~GLS_LIGHTING;
            }
        }
    }

    if ((diff & GLS_FOG) != 0) {
        if ((stateBits & GLS_FOG) != 0) {
            R_FogOn();
        } else if ((glState.glStateBits & GLS_FOG) != 0) {
            qglDisable(GL_FOG);
            glState.glStateBits &= ~GLS_FOG;
        }
    }

    if ((diff & GLS_POLYGON_OFFSET_BITS) != 0) {
        if ((stateBits & GLS_POLYGON_OFFSET_BITS) != 0) {
            qglEnable(GL_POLYGON_OFFSET_FILL);
            if ((stateBits & GLS_POLYGON_OFFSET) != 0) {
                qglPolygonOffset(r_offsetFactor->value,
                                 r_offsetUnits->value);
            } else if ((stateBits & GLS_POLYGON_OFFSET_DOUBLE) != 0) {
                qglPolygonOffset(r_offsetFactor->value * 2.0f,
                                 r_offsetUnits->value * 2.0f);
            } else {
                qglPolygonOffset(0.0f, r_offsetUnits->value);
            }
        } else {
            qglDisable(GL_POLYGON_OFFSET_FILL);
        }
    }

    if ((diff & GLS_VERTEX_PROGRAM_ARB) != 0) {
        if ((stateBits & GLS_VERTEX_PROGRAM_ARB) != 0)
            qglEnable(GL_VERTEX_PROGRAM_ARB);
        else
            qglDisable(GL_VERTEX_PROGRAM_ARB);
    }
    if ((diff & GLS_TEXTURE_SHADER_NV) != 0) {
        if ((stateBits & GLS_TEXTURE_SHADER_NV) != 0)
            qglEnable(GL_TEXTURE_SHADER_NV);
        else
            qglDisable(GL_TEXTURE_SHADER_NV);
    }
    if ((diff & GLS_REGISTER_COMBINERS_NV) != 0) {
        if ((stateBits & GLS_REGISTER_COMBINERS_NV) != 0)
            qglEnable(GL_REGISTER_COMBINERS_NV);
        else
            qglDisable(GL_REGISTER_COMBINERS_NV);
    }
    if ((diff & GLS_FRAGMENT_SHADER_ATI) != 0) {
        if ((stateBits & GLS_FRAGMENT_SHADER_ATI) != 0)
            qglEnable(GL_FRAGMENT_SHADER_ATI);
        else
            qglDisable(GL_FRAGMENT_SHADER_ATI);
    }

    glState.glStateBits = stateBits;

    if (diff & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS)) {
        if (stateBits & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS)) {
            switch (stateBits & GLS_SRCBLEND_BITS) {
            case GLS_SRCBLEND_ZERO: sourceFactor = GL_ZERO; break;
            case GLS_SRCBLEND_ONE: sourceFactor = GL_ONE; break;
            case GLS_SRCBLEND_DST_COLOR: sourceFactor = GL_DST_COLOR; break;
            case GLS_SRCBLEND_ONE_MINUS_DST_COLOR:
                sourceFactor = GL_ONE_MINUS_DST_COLOR;
                break;
            case GLS_SRCBLEND_SRC_ALPHA: sourceFactor = GL_SRC_ALPHA; break;
            case GLS_SRCBLEND_ONE_MINUS_SRC_ALPHA:
                sourceFactor = GL_ONE_MINUS_SRC_ALPHA;
                break;
            case GLS_SRCBLEND_DST_ALPHA: sourceFactor = GL_DST_ALPHA; break;
            case GLS_SRCBLEND_ONE_MINUS_DST_ALPHA:
                sourceFactor = GL_ONE_MINUS_DST_ALPHA;
                break;
            case GLS_SRCBLEND_ALPHA_SATURATE:
                sourceFactor = GL_SRC_ALPHA_SATURATE;
                break;
            default:
                sourceFactor = GL_ONE;
                ri.Error(ERR_DROP,
                         "\x15GL_State: invalid src blend state bits\n");
                break;
            }

            switch (stateBits & GLS_DSTBLEND_BITS) {
            case GLS_DSTBLEND_ZERO: destinationFactor = GL_ZERO; break;
            case GLS_DSTBLEND_ONE: destinationFactor = GL_ONE; break;
            case GLS_DSTBLEND_SRC_COLOR: destinationFactor = GL_SRC_COLOR; break;
            case GLS_DSTBLEND_ONE_MINUS_SRC_COLOR:
                destinationFactor = GL_ONE_MINUS_SRC_COLOR;
                break;
            case GLS_DSTBLEND_SRC_ALPHA: destinationFactor = GL_SRC_ALPHA; break;
            case GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA:
                destinationFactor = GL_ONE_MINUS_SRC_ALPHA;
                break;
            case GLS_DSTBLEND_DST_ALPHA: destinationFactor = GL_DST_ALPHA; break;
            case GLS_DSTBLEND_ONE_MINUS_DST_ALPHA:
                destinationFactor = GL_ONE_MINUS_DST_ALPHA;
                break;
            default:
                destinationFactor = GL_ONE;
                ri.Error(ERR_DROP,
                         "\x15GL_State: invalid dst blend state bits\n");
                break;
            }

            /* Retail 0x004be0c5 enables blending after both factor
             * switches. */
            qglEnable(GL_BLEND);
            qglBlendFunc(sourceFactor, destinationFactor);
        } else {
            qglDisable(GL_BLEND);
        }
        R_SetFogColor();
    }
}
