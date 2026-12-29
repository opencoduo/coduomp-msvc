#ifndef BACKEND_2D_C_DECLS
#define BACKEND_2D_C_DECLS
#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"

#include <math.h>
#include <string.h>

/* All four RGBA bytes 255, written as one 32-bit store. */
#define R_RGBA_OPAQUE_WHITE (-1)
#endif /* BACKEND_2D_C_DECLS */

#if !defined(BACKEND_2D_C_PIECE) || BACKEND_2D_C_PIECE == 1
/* Source: CoDUOMP.exe 0x00590e9c..0x00590ebc (.rdata). These are the
 * RGBA byte sequences selected by inline color escapes ^0 through ^7. */
const renderer_rgba8_t rendererBaseColorCodes[8] = {
    {0, 0, 0, 255},
    {255, 0, 0, 255},
    {0, 255, 0, 255},
    {255, 255, 0, 255},
    {0, 0, 255, 255},
    {0, 255, 255, 255},
    {255, 0, 255, 255},
    {255, 255, 255, 255}
};

/* Source: CoDUOMP.exe 0x004bf220..0x004bf335.
 * Name: same-module Mac symbol RB_SetGL2D. */
void RB_SetGL2D(void)
{
    enum {
        GLS_2D = GLS_DEPTHTEST_DISABLE |
                 GLS_SRCBLEND_SRC_ALPHA |
                 GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA
    };

    backEnd.projection2D = qtrue;
    RB_EndMultitexture();

    qglViewport(0, 0, glConfig.vidWidth, glConfig.vidHeight);
    qglScissor(0, 0, glConfig.vidWidth, glConfig.vidHeight);

    qglMatrixMode(GL_PROJECTION);
    qglLoadIdentity();
    qglOrtho(0.0, (double)glConfig.vidWidth,
             (double)glConfig.vidHeight, 0.0, 0.0, 1.0);
    qglMatrixMode(GL_MODELVIEW);
    qglLoadIdentity();

    GL_State(GLS_2D);
    if ((glState.glStateBits & GLS_FOG) != 0) {
        qglDisable(GL_FOG);
        glState.glStateBits &= ~GLS_FOG;
    }
    if (glState.faceCulling != CT_TWO_SIDED) {
        qglDisable(GL_CULL_FACE);
        glState.faceCulling = CT_TWO_SIDED;
    }
    qglDisable(GL_CLIP_PLANE0);

    backEnd.refdef.time = ri.Milliseconds();
    /* Exact float32 at 0x005b9b44; semantically milliseconds / 1000. */
    backEnd.refdef.floatTime =
        (float)backEnd.refdef.time * 0.0010000000474974513f;
}
#endif

#if !defined(BACKEND_2D_C_PIECE) || BACKEND_2D_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004bf930..0x004bf93d.
 * Name: same-module Mac symbol RB_SetColor. */
const void *RB_SetColor(const setColorCommand_t *command)
{
    backEnd.color2D = command->color;
    return command + 1;
}

/* Source: CoDUOMP.exe 0x004bf940..0x004bfb34.
 * Name: same-module Mac symbol RB_DrawStretchPic. */
void RB_DrawStretchPic(shader_t *shader,
                       float x, float y, float width, float height,
                       float s1, float t1, float s2, float t2,
                       const renderer_rgba8_t *color)
{
    uint16_t numVerts;
    int32_t numIndexes;
    float *xyz;
    float *st;

    if (!backEnd.projection2D)
        RB_SetGL2D();

    if (shader != tess.shader) {
        if (tess.indexCount)
            RB_EndSurface();

        backEnd.currentEntity = &backEnd.entity2D;
        RB_SelectStorage(tr.defaultStorageMode);
        RB_BeginSurface(shader, 3);
    }

    if (tess.vertexCount + 4 >= R_MAX_TESS_VERTICES ||
        tess.indexCount + 6 >= R_MAX_TESS_INDEXES) {
        RB_CheckOverflow(4, 6);
    }

    /* Q3 RB_StretchPic order. The vertex base is a 16-bit index (0x004bfa43
     * MOVZX) and the twelve positions and eight coordinates are written
     * through walking pointers from the scaled base (0x004bfa6a), so the
     * corners are three floats apart whatever the component count. */
    numVerts = tess.vertexCount;
    numIndexes = tess.indexCount;

    tess.vertexCount += 4;
    tess.indexCount += 6;

    tess.indexes[numIndexes] = numVerts + 3;
    tess.indexes[numIndexes + 1] = numVerts + 0;
    tess.indexes[numIndexes + 2] = numVerts + 2;
    tess.indexes[numIndexes + 3] = numVerts + 2;
    tess.indexes[numIndexes + 4] = numVerts + 0;
    tess.indexes[numIndexes + 5] = numVerts + 1;

    tess.vertexColors[numVerts] = tess.vertexColors[numVerts + 1] = tess.vertexColors[numVerts + 2] = tess.vertexColors[numVerts + 3] = *(const uint32_t *)color;

    xyz = &tess.xyz[numVerts * tess.vertexComponentCount];
    st = tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts];

    *xyz++ = x;
    *xyz++ = y;
    *xyz++ = 0.0f;
    *st++ = s1;
    *st++ = t1;

    *xyz++ = x + width;
    *xyz++ = y;
    *xyz++ = 0.0f;
    *st++ = s2;
    *st++ = t1;

    *xyz++ = x + width;
    *xyz++ = y + height;
    *xyz++ = 0.0f;
    *st++ = s2;
    *st++ = t2;

    *xyz++ = x;
    *xyz++ = y + height;
    *xyz = 0.0f;
    *st++ = s1;
    *st = t2;
}

/* Source: CoDUOMP.exe 0x004bfb40..0x004bfb76.
 * Name and command layout: same-module Mac symbol RB_StretchPic plus the
 * Windows render-command dispatcher at 0x004c1110. */
const void *RB_StretchPic(const stretchPicCommand_t *command)
{
    RB_DrawStretchPic(command->shader,
                      command->x, command->y,
                      command->w, command->h,
                      command->s1, command->t1,
                      command->s2, command->t2,
                      &backEnd.color2D);
    return command + 1;
}

/* Source: CoDUOMP.exe 0x004bfb80..0x004bfd80.
 * Name: same-module Mac symbol RB_StretchPicGradient. */
const void *RB_StretchPicGradient(
    const stretch_pic_gradient_command_t *command)
{
    shader_t *shader;
    uint16_t numVerts;
    int32_t numIndexes;
    float *xyz;
    float *st;

    if (!backEnd.projection2D)
        RB_SetGL2D();

    shader = command->shader;
    if (shader != tess.shader) {
        if (tess.indexCount)
            RB_EndSurface();

        backEnd.currentEntity = &backEnd.entity2D;
        RB_SelectStorage(tr.defaultStorageMode);
        RB_BeginSurface(shader, 3);
    }

    if (tess.vertexCount + 4 >= R_MAX_TESS_VERTICES ||
        tess.indexCount + 6 >= R_MAX_TESS_INDEXES) {
        RB_CheckOverflow(4, 6);
    }

    /* Same Q3 RB_StretchPic layout as RB_DrawStretchPic; the right edge is
     * formed as width + x (0x004bfcee) and every command field is reread. */
    numVerts = tess.vertexCount;
    numIndexes = tess.indexCount;

    tess.vertexCount += 4;
    tess.indexCount += 6;

    tess.indexes[numIndexes] = numVerts + 3;
    tess.indexes[numIndexes + 1] = numVerts + 0;
    tess.indexes[numIndexes + 2] = numVerts + 2;
    tess.indexes[numIndexes + 3] = numVerts + 2;
    tess.indexes[numIndexes + 4] = numVerts + 0;
    tess.indexes[numIndexes + 5] = numVerts + 1;

    tess.vertexColors[numVerts] = tess.vertexColors[numVerts + 1] = *(const uint32_t *)backEnd.color2D.components;
    tess.vertexColors[numVerts + 2] = tess.vertexColors[numVerts + 3] = *(const uint32_t *)command->gradientColor.components;

    xyz = &tess.xyz[numVerts * tess.vertexComponentCount];
    st = tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts];

    *xyz++ = command->x;
    *xyz++ = command->y;
    *xyz++ = 0.0f;
    *st++ = command->s1;
    *st++ = command->t1;

    *xyz++ = command->width + command->x;
    *xyz++ = command->y;
    *xyz++ = 0.0f;
    *st++ = command->s2;
    *st++ = command->t1;

    *xyz++ = command->width + command->x;
    *xyz++ = command->y + command->height;
    *xyz++ = 0.0f;
    *st++ = command->s2;
    *st++ = command->t2;

    *xyz++ = command->x;
    *xyz++ = command->y + command->height;
    *xyz = 0.0f;
    *st++ = command->s1;
    *st = command->t2;

    return command + 1;
}

/* Source: CoDUOMP.exe 0x004bfd80..0x004c0047.
 * Name: same-module Mac symbol RB_StretchPicRotate. */
const void *RB_StretchPicRotate(const stretch_pic_rotate_command_t *command)
{
    shader_t *shader;
    uint16_t numVerts;
    int32_t numIndexes;
    float *xyz;
    vec2_t halfSize;
    vec2_t center;
    float radians;
    float sine;
    float cosine;
    float cosineWidth;
    float sineWidth;
    /* Retail 0x004bff86/0x004bff92: the two height terms are one 8-byte
     * pair ([esp+0x1c]/[esp+0x20]) that shares the radians slot. */
    vec2_t heightOffset;
    float leftX;
    float lowerY;

    if (!backEnd.projection2D)
        RB_SetGL2D();

    shader = command->shader;
    if (shader != tess.shader) {
        if (tess.indexCount)
            RB_EndSurface();

        backEnd.currentEntity = &backEnd.entity2D;
        RB_SelectStorage(tr.defaultStorageMode);
        RB_BeginSurface(shader, 3);
    }

    if (tess.vertexCount + 4 >= R_MAX_TESS_VERTICES ||
        tess.indexCount + 6 >= R_MAX_TESS_INDEXES) {
        RB_CheckOverflow(4, 6);
    }

    /* Same quad layout as RB_StretchPicGradient (0x004bfe26). */
    numVerts = tess.vertexCount;
    numIndexes = tess.indexCount;

    tess.vertexCount += 4;
    tess.indexCount += 6;

    tess.indexes[numIndexes] = numVerts + 3;
    tess.indexes[numIndexes + 1] = numVerts + 0;
    tess.indexes[numIndexes + 2] = numVerts + 2;
    tess.indexes[numIndexes + 3] = numVerts + 2;
    tess.indexes[numIndexes + 4] = numVerts + 0;
    tess.indexes[numIndexes + 5] = numVerts + 1;

    tess.vertexColors[numVerts] = tess.vertexColors[numVerts + 1] = tess.vertexColors[numVerts + 2] = tess.vertexColors[numVerts + 3] = *(const uint32_t *)backEnd.color2D.components;

    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts][0] = command->s1;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts][1] = command->t1;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts + 1][0] = command->s2;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts + 1][1] = command->t1;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts + 2][0] = command->s2;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts + 2][1] = command->t2;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts + 3][0] = command->s1;
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts + 3][1] = command->t2;

    halfSize[0] = command->width * 0.5f;
    halfSize[1] = command->height * 0.5f;
    center[0] = halfSize[0] + command->x;
    center[1] = halfSize[1] + command->y;
    /* Exact float32 constants at 0x005b9ca8 and 0x005b9da8. The original
     * performs both multiplications before FSINCOS. The `* 1.0f` emits no
     * instruction; its extra float conversion node gives retail's schedule
     * (imul after the first fld at 0x004bff62, first xyz store before the
     * first cursor add at 0x004bffa4). */
    radians = (float)((command->angleDegrees * 3.1415927410125732f) *
                      0.0055555556900799274f * 1.0f);
    BG_SinCos(radians, &sine, &cosine);

    /* 0x004bff5e: the width products stay on the x87 stack; the height
     * products and the left/lower edges are stored as floats. The x terms use
     * cos*halfWidth and sin*halfHeight, the y terms sin*halfWidth and
     * cos*halfHeight. */
    cosineWidth = cosine * halfSize[0];
    sineWidth = sine * halfSize[0];
    heightOffset[0] = -(sine * halfSize[1]);
    heightOffset[1] = cosine * halfSize[1];

    xyz = &tess.xyz[numVerts * tess.vertexComponentCount];
    leftX = center[0] - cosineWidth;
    *xyz++ = leftX - heightOffset[0];
    lowerY = center[1] - sineWidth;
    *xyz++ = lowerY - heightOffset[1];
    *xyz++ = 0.0f;

    *xyz++ = cosineWidth + center[0] - heightOffset[0];
    *xyz++ = center[1] + sineWidth - heightOffset[1];
    *xyz++ = 0.0f;

    *xyz++ = heightOffset[0] + cosineWidth + center[0];
    *xyz++ = heightOffset[1] + sineWidth + center[1];
    *xyz++ = 0.0f;

    *xyz++ = leftX + heightOffset[0];
    *xyz++ = lowerY + heightOffset[1];
    *xyz = 0.0f;

    return command + 1;
}

/* Source: CoDUOMP.exe 0x004c0050..0x004c0245.
 * Name: same-module Mac symbol RB_DrawQuadPic. */
const void *RB_DrawQuadPic(const draw_quad_pic_command_t *command)
{
    shader_t *shader;
    uint16_t numVerts;
    int32_t numIndexes;
    float *xyz;

    if (!backEnd.projection2D)
        RB_SetGL2D();

    shader = command->shader;
    if (shader != tess.shader) {
        if (tess.indexCount)
            RB_EndSurface();

        backEnd.currentEntity = &backEnd.entity2D;
        RB_SelectStorage(tr.defaultStorageMode);
        RB_BeginSurface(shader, 3);
    }

    if (tess.vertexCount + 4 >= R_MAX_TESS_VERTICES ||
        tess.indexCount + 6 >= R_MAX_TESS_INDEXES) {
        RB_CheckOverflow(4, 6);
    }

    /* Q3 RB_StretchPic layout with the command's four corners: indexed
     * texture coordinates (0x004c0175) and a walking position pointer from
     * the scaled base (0x004c01c5), three floats per corner. */
    numVerts = tess.vertexCount;
    numIndexes = tess.indexCount;

    tess.vertexCount += 4;
    tess.indexCount += 6;

    tess.indexes[numIndexes] = numVerts + 3;
    tess.indexes[numIndexes + 1] = numVerts + 0;
    tess.indexes[numIndexes + 2] = numVerts + 2;
    tess.indexes[numIndexes + 3] = numVerts + 2;
    tess.indexes[numIndexes + 4] = numVerts + 0;
    tess.indexes[numIndexes + 5] = numVerts + 1;

    tess.vertexColors[numVerts] = tess.vertexColors[numVerts + 1] = tess.vertexColors[numVerts + 2] = tess.vertexColors[numVerts + 3] = *(const uint32_t *)backEnd.color2D.components;

    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts][0] = command->texCoords[0][0];
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts][1] = command->texCoords[0][1];
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts + 1][0] = command->texCoords[1][0];
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts + 1][1] = command->texCoords[1][1];
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts + 2][0] = command->texCoords[2][0];
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts + 2][1] = command->texCoords[2][1];
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts + 3][0] = command->texCoords[3][0];
    tess.texCoords[R_TESS_BASE_TEXCOORD_SET][numVerts + 3][1] = command->texCoords[3][1];

    xyz = &tess.xyz[numVerts * tess.vertexComponentCount];
    *xyz++ = command->positions[0][0];
    *xyz++ = command->positions[0][1];
    *xyz++ = 0.0f;
    *xyz++ = command->positions[1][0];
    *xyz++ = command->positions[1][1];
    *xyz++ = 0.0f;
    *xyz++ = command->positions[2][0];
    *xyz++ = command->positions[2][1];
    *xyz++ = 0.0f;
    *xyz++ = command->positions[3][0];
    *xyz++ = command->positions[3][1];
    *xyz = 0.0f;

    return command + 1;
}

/* Source: CoDUOMP.exe 0x004c0250..0x004c02ef.
 * Name: same-module Mac symbol RB_Text_PaintChar. The Windows compiler keeps
 * shaderHandle in EAX and the remaining arguments on the stack; the maintained
 * source expresses the same logical call with a normal C prototype. */
void RB_Text_PaintChar(int32_t shaderHandle,
                       float x, float y, float width, float height, float scale,
                       float s1, float t1, float s2, float t2,
                       const renderer_rgba8_t *color)
{
    shader_t *shader;
    float w;
    float h;

    /* Retail 0x004c025c..0x004c027b: the scaled extents are new locals that
     * MSVC places in the dead width and scale argument slots. */
    w = width * scale;
    h = height * scale;
    ri.AdjustFrom640(&x, &y, &w, &h);

    shader = R_GetShaderByHandle(shaderHandle);

    RB_DrawStretchPic(shader, x, y, w, h,
                      s1, t1, s2, t2, color);
}

/* Source: CoDUOMP.exe 0x004c02f0..0x004c033c.
 * Name: same-module Mac symbol RB_LookupColor. */
void RB_LookupColor(uint8_t colorCode, renderer_rgba8_t *outColor)
{
    /* Retail 0x004c02f0 inlines ColorIndex (0x0044f2d0), narrows its int
     * result to a byte and compares it as a 32-bit unsigned value against
     * the table bound (0x004c0303 CMP EAX,8 / JAE). */
    unsigned int tableIndex = (uint8_t)ColorIndex(colorCode);

    if (tableIndex < 8) {
        *outColor = rendererBaseColorCodes[tableIndex];
        return;
    }

    /* Retail 0x004c0312 dispatches the two custom codes through a switch. */
    switch (colorCode) {
    case '8':
        *outColor = backEnd.colorCode8;
        break;
    case '9':
        *outColor = backEnd.colorCode9;
        break;
    default:
        outColor->components[0] = 255;
        outColor->components[1] = 255;
        outColor->components[2] = 255;
        outColor->components[3] = 255;
        break;
    }
}

/* Source: CoDUOMP.exe 0x004c0340..0x004c0378.
 * Name: same-module Mac symbol RB_UpdateColorInternal. */
void RB_UpdateColorInternal(const float color[4], uint8_t outColor[4])
{
    int32_t component;

    /* Retail 0x004c0343 inlines FastRound with its double bias hoisted. */
    for (component = 0; component < 4; ++component)
        outColor[component] = FastRound(color[component] * 255.0f);
}

/* Source: CoDUOMP.exe 0x004c0380..0x004c039c.
 * Name and argument roles: exact same-module Mac symbol RB_UpdateColor. */
void RB_UpdateColor(const float color8[4], const float color9[4])
{
    RB_UpdateColorInternal(color8, backEnd.colorCode8.components);
    RB_UpdateColorInternal(color9, backEnd.colorCode9.components);
}

/* Source: CoDUOMP.exe 0x004c03a0..0x004c0900.
 * Name: same-module Mac symbol RB_Text_PaintWithCursor. Parameter order: the
 * Mac RB_Text_Paint call's argument registers and Windows stack order.
 * Retail moves x and y in their argument slots (0x004c05fa, 0x004c0602) and
 * keeps the start x in a local (0x004c044b). Both cursor glyphs are drawn at
 * x + xadj, with xadj zeroed before the loop (0x004c044f) and left over from
 * the last glyph after it (0x004c08da); the in-loop cursor passes useScale
 * as its scale argument (0x004c07db) but offsets y by the glyph's charScale
 * (0x004c07ef). The font lookup is the Mac R_GetFontInfo call (LTCG inlines
 * it); that reference pulls tr_font before tr_shade from the renderer library. */
int32_t RB_Text_PaintWithCursor(float x, float y, int32_t fontHandle,
                                float scale, const renderer_rgba8_t *color,
                                const char *text, int32_t cursorPosition,
                                uint8_t cursorCharacter,
                                float fixedAdvance, int32_t textStyle)
{
    enum renderer_text_style_e {
        R_TEXT_STYLE_SHADOWED = 3,
        R_TEXT_STYLE_SHADOWED_MORE = 6,
        R_CURSOR_BLINK_INTERVAL_MSEC = 256,
        R_TEXT_COLOR_WHITE = '7'
    };
    fontInfo_t *font;
    float useScale;
    float asianScale;
    float asianAdj;
    renderer_rgba8_t newColor;
    renderer_rgba8_t shadowColor;
    const char *s;
    int32_t len;
    float startX;
    float xadj;
    float yadj;
    float charScale;
    int32_t count;
    uint32_t letter;
    glyphInfo_t *glyph;

    font = R_GetFontInfo(fontHandle, scale);
    useScale = scale * font->glyphScale;
    asianScale = 1.0f;
    asianAdj = 0.0f;
    if (Language_IsAsian()) {
        asianScale = R_GetAsianScale(font, scale);
        asianAdj = (R_GetAsianGlyphHeight() * asianScale * scale - scale * font->lineHeight) * 0.125f;
    }

    s = text;
    newColor = *color;
    memset(&shadowColor, 0, sizeof(shadowColor));
    shadowColor.components[3] = newColor.components[3];
    len = strlen(text);
    startX = x;
    xadj = 0.0f;
    count = 0;

    while (s && *s && count < len) {
        letter = SEH_ReadCharFromString(&s, NULL);
        /* Retail compares the digit unsigned (0x004c059d JB, 0x004c05a6 JA)
         * and the colour indices as bytes (0x004c05b7 CMP AL,7). */
        if (letter == '^' && s && *s != '^' && (unsigned char)*s >= '0' && (unsigned char)*s <= '9') {
            if ((char)ColorIndex(*s) == (char)ColorIndex(R_TEXT_COLOR_WHITE)) {
                newColor = *color;
            } else {
                RB_LookupColor(*s, &newColor);
                newColor.components[3] = color->components[3];
            }
            s++;
            continue;
        }

        if (letter == '\n') {
            x = startX;
            y += scale * font->lineHeight;
            if (Language_IsAsian())
                y += 4.0f;
            continue;
        }

        if (letter == '\r') {
            x = startX;
            continue;
        }

        glyph = R_GetCharacterGlyph(letter, font);
        charScale = useScale;
        if (letter > 255)
            charScale = asianScale * useScale;
        yadj = charScale * glyph->top;
        xadj = charScale * glyph->left;
        if (letter > 255)
            yadj += asianAdj;
        if (fixedAdvance != 0.0f)
            xadj += (fixedAdvance - charScale * glyph->xSkip) * 0.5f;

        if (textStyle == R_TEXT_STYLE_SHADOWED || textStyle == R_TEXT_STYLE_SHADOWED_MORE) {
            int32_t ofs = textStyle == R_TEXT_STYLE_SHADOWED ? 1 : 2;

            RB_Text_PaintChar(glyph->glyph, x + xadj + ofs, y - yadj + ofs,
                              glyph->imageWidth, glyph->imageHeight, charScale,
                              glyph->s, glyph->t, glyph->s2, glyph->t2, &shadowColor);
        }

        RB_Text_PaintChar(glyph->glyph, x + xadj, y - yadj,
                          glyph->imageWidth, glyph->imageHeight, charScale,
                          glyph->s, glyph->t, glyph->s2, glyph->t2, &newColor);

        if (count == cursorPosition && ((Sys_Milliseconds() / R_CURSOR_BLINK_INTERVAL_MSEC) & 1)) {
            glyphInfo_t *glyph2 = &font->glyphs[cursorCharacter];

            RB_Text_PaintChar(glyph2->glyph, x + xadj, y - charScale * glyph2->top,
                              glyph2->imageWidth, glyph2->imageHeight, useScale,
                              glyph2->s, glyph2->t, glyph2->s2, glyph2->t2, &newColor);
        }

        if (fixedAdvance != 0.0f)
            x += fixedAdvance;
        else
            x += charScale * glyph->xSkip;
        count++;
    }

    if (cursorPosition == len && ((Sys_Milliseconds() / R_CURSOR_BLINK_INTERVAL_MSEC) & 1)) {
        glyph = &font->glyphs[cursorCharacter];
        RB_Text_PaintChar(glyph->glyph, x + xadj, y - useScale * glyph->top,
                          glyph->imageWidth, glyph->imageHeight, useScale,
                          glyph->s, glyph->t, glyph->s2, glyph->t2, &newColor);
    }

    /* 0x004c08f1 resets the 2D colour with one 32-bit store. */
    *(int32_t *)backEnd.color2D.components = R_RGBA_OPAQUE_WHITE;
    return len;
}
#endif
