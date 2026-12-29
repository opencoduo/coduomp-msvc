#ifndef RENDERER_FONT_C_DECLS
#define RENDERER_FONT_C_DECLS
#include "backend.h"

#include "gl_state.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    R_ASIAN_FONT_ATLAS_SIZE = 1024,
    R_ASIAN_FONT_MAX_PAGES = 4,
    R_FONT_CACHE_COUNT = 8,
    R_FONT_GLYPH_COUNT = 256,
    R_FONT_GLYPH_SHADER_COUNT = 255,
    R_FONT_PATH_SIZE = 1024,
    R_LOCALIZED_FONT_PATH_SIZE = 256
};
/* Quake III little-endian byte view of a font-file float. */
typedef union {
    uint8_t fred[4];
    float ffred;
}
poor;
#endif /* RENDERER_FONT_C_DECLS */

#if !defined(RENDERER_FONT_C_PIECE) || RENDERER_FONT_C_PIECE == 1
/* Quake 3 `static int registeredFontCount = 0;` and the Asian-page loaded flag: explicit zero, region 2
 * 0x0389feb0/0x0389feb4 in declaration order. RE_RegisterFont owns the count; R_LoadAsianFont
 * and R_Init own the flag. */
static int32_t registeredFontCount = 0;
static qboolean asianFontLoaded = qfalse;

/* Original 0x005ce95c is initialized to -1 in the PE and compared with the
 * active cl_language before an already-loaded atlas may be reused. No direct
 * writer survives in the Windows image. */
int32_t rendererAsianFontLoadedLanguage = -1;

/* Region-1 file statics of tr_font. Quake 3 names (registeredFont, fdFile, fdOffset) and
 * the Asian-font names, chosen for key order where no source name is known, reproduce retail's order:
 * asianLastPageHalf 0x038537d8, registeredFont 0x038537e0..0x0387b9ff, asianPageShaders 0x0387ba20,
 * asianPagesLoaded 0x0387ba30, asianGlyph 0x0387ba38, fdFile 0x0387ba88, consoleTextBuffer (renderer_text.c)
 * 0x0387ba90, asianPageDimension 0x0387be90, fdOffset 0x0387be94.
 * R_LoadAsianFont initializes the page handles and the shared glyph record; R_GetCharacterGlyph rewrites only
 * the glyph's atlas coordinates and selected page handle. The page dimension is 32 or 64 glyphs; the last page
 * uses half the ordinary row count for the proved encodings. */
static int32_t asianPageShaders[R_ASIAN_FONT_MAX_PAGES];
static int32_t asianPagesLoaded;
static glyphInfo_t asianGlyph;
static int32_t asianPageDimension;
static qboolean asianLastPageHalf;
static fontInfo_t registeredFont[R_FONT_CACHE_COUNT];
static int32_t fdOffset;
static uint8_t *fdFile;

/* Source: CoDUOMP.exe 0x004e8850..0x004e89b1.
 * Name: exact same-module Mac symbol R_LoadAsianFont. The Windows LTCG body
 * inlines Language_IsAsian and SEH_GetCurrentLanguage, then registers the
 * language atlas pages through RE_RegisterShaderNoMip. */
void R_LoadAsianFont(int32_t loadMode)
{
    const char *languagePrefix;
    int32_t glyphCellSize;
    int32_t pageIndex;

    if (Language_IsAsian() == qfalse) {
        asianFontLoaded = qfalse;
        return;
    }

    if (asianFontLoaded != qfalse &&
        rendererAsianFontLoadedLanguage == cl_language->integer) {
        return;
    }

    switch (cl_language->integer) {
    case LANGUAGE_KOREAN:
        asianPageDimension = 32;
        asianPagesLoaded = 3;
        languagePrefix = "kor";
        break;
    case LANGUAGE_TAIWANESE:
        asianPageDimension = 64;
        asianPagesLoaded = 4;
        languagePrefix = "tai";
        break;
    case LANGUAGE_JAPANESE:
        asianPageDimension = 64;
        asianPagesLoaded = 3;
        languagePrefix = "jap";
        break;
    case LANGUAGE_CHINESE:
        asianPageDimension = 64;
        asianPagesLoaded = 3;
        languagePrefix = "chi";
        break;
    default:
        asianFontLoaded = qfalse;
        return;
    }

    for (pageIndex = 0;
         pageIndex < asianPagesLoaded;
         ++pageIndex) {
        char shaderName[MAX_QPATH];

        Com_sprintf(shaderName, sizeof(shaderName),
                    "font/%s_%d_1024_%d.tga", languagePrefix,
                    R_ASIAN_FONT_ATLAS_SIZE / asianPageDimension,
                    pageIndex);
        asianPageShaders[pageIndex] =
            RE_RegisterShaderNoMip(shaderName, loadMode);
    }

    glyphCellSize =
        R_ASIAN_FONT_ATLAS_SIZE / asianPageDimension;
    asianLastPageHalf = qtrue;
    asianGlyph.height = glyphCellSize;
    asianGlyph.width = glyphCellSize;
    asianGlyph.top = (float)glyphCellSize;
    asianGlyph.left = 0.0f;
    asianGlyph.xSkip = (float)glyphCellSize;
    asianGlyph.imageWidth = glyphCellSize;
    asianGlyph.imageHeight = glyphCellSize;
    asianFontLoaded = qtrue;
}

/* Source: CoDUOMP.exe 0x004e89d0..0x004e8a08.
 * Name and language-specific callees: exact same-module Mac symbols
 * R_GetAsianCode and the four Collapse*Code routines. */
int32_t R_GetAsianCode(int32_t character)
{
    /* 0x004e89d6 zeroes the result before testing the loaded flag. */
    int32_t asianCode = 0;

    if (asianFontLoaded != qfalse) {
        switch ((language_t)cl_language->integer) {
        case LANGUAGE_KOREAN:
            asianCode = Korean_CollapseKSC5601HangulCode(character);
            break;
        case LANGUAGE_TAIWANESE:
            asianCode = Taiwanese_CollapseBig5Code(character);
            break;
        case LANGUAGE_JAPANESE:
            asianCode = Japanese_CollapseShiftJISCode(character);
            break;
        case LANGUAGE_CHINESE:
            asianCode = Chinese_CollapseGBCode(character);
            break;
        }
    }

    return asianCode;
}

/* Source: CoDUOMP.exe 0x004e8a20..0x004e8c0d.
 * Name: exact same-module Mac symbol R_GetCharacterGlyph. */
glyphInfo_t *R_GetCharacterGlyph(int32_t character,
                                    fontInfo_t *font)
{
    int32_t asianCode;

    /* 0x004e8a27 tests the loaded flag before calling R_GetAsianCode, which
     * tests it again. */
    if (asianFontLoaded != qfalse &&
        (asianCode = R_GetAsianCode(character)) != 0) {
        int32_t pageIndex;
        int32_t column;
        int32_t row;
        int32_t pageRowCount;

        /* 0x004e8a45..0x004e8a72: the page area is formed once in ECX for
         * the divide and reused for the in-place subtraction; the code
         * itself becomes the page offset. */
        pageIndex = asianCode / (asianPageDimension * asianPageDimension);
        if (pageIndex > asianPagesLoaded)
            pageIndex = 0;

        asianCode -= pageIndex * (asianPageDimension * asianPageDimension);
        column = asianCode % asianPageDimension;
        row = asianCode / asianPageDimension;
        /* 0x004e8a7c..0x004e8a9f: an if/else whose arms both feed the
         * stored row count. */
        if (pageIndex == asianPagesLoaded - 1 &&
            asianLastPageHalf != qfalse) {
            pageRowCount = asianPageDimension / 2;
        } else {
            pageRowCount = asianPageDimension;
        }

        /* 0x004e8a9e..0x004e8bdd: s uses the page dimension's cell size,
         * t the page row count's (half height on a half last page). */
        switch (cl_language->integer) {
        case LANGUAGE_JAPANESE:
        case LANGUAGE_CHINESE:
            asianGlyph.s =
                (R_ASIAN_FONT_ATLAS_SIZE / asianPageDimension * column) * 0.0009765625f;
            asianGlyph.t =
                (R_ASIAN_FONT_ATLAS_SIZE / pageRowCount * row) * 0.0009765625f;
            asianGlyph.s2 =
                (R_ASIAN_FONT_ATLAS_SIZE / asianPageDimension * (column + 1) - 1) * 0.0009765625f;
            asianGlyph.t2 =
                (R_ASIAN_FONT_ATLAS_SIZE / pageRowCount * (row + 1) - 1) * 0.0009765625f;
            break;
        default:
            asianGlyph.s =
                (float)column / asianPageDimension;
            asianGlyph.t = (float)row / pageRowCount;
            asianGlyph.s2 =
                (float)(column + 1) / asianPageDimension;
            asianGlyph.t2 = (float)(row + 1) / pageRowCount;
            break;
        case LANGUAGE_TAIWANESE:
            asianGlyph.s =
                (R_ASIAN_FONT_ATLAS_SIZE / asianPageDimension * column + 1) * 0.0009765625f;
            asianGlyph.t =
                (R_ASIAN_FONT_ATLAS_SIZE / pageRowCount * row + 1) * 0.0009765625f;
            asianGlyph.s2 =
                (R_ASIAN_FONT_ATLAS_SIZE / asianPageDimension * (column + 1)) * 0.0009765625f;
            asianGlyph.t2 =
                (R_ASIAN_FONT_ATLAS_SIZE / pageRowCount * (row + 1)) * 0.0009765625f;
            break;
        }

        asianGlyph.glyph =
            asianPageShaders[pageIndex];
        return &asianGlyph;
    }

    /* 0x004e8bfa masks the full character with AND 0xff. */
    return &font->glyphs[character & 0xff];
}

/* Source: CoDUOMP.exe 0x004e8c10..0x004e8c55.
 * Name: exact same-module Mac symbol R_GetGlyphHorizAdvance. Windows also
 * inlines this decision tree into RE_Text_Width at 0x004e967f..0x004e96f5. */
float R_GetGlyphHorizAdvance(fontInfo_t *font, int32_t character)
{
    if (R_GetAsianCode(character) != 0)
        return asianGlyph.xSkip;

    /* AND ESI,0xff at 0x004e8c2c masks the full character value. */
    if (font->glyphs[character & 0xff].xSkip != 0.0f)
        return font->glyphs[character & 0xff].xSkip;

    return font->glyphs['.'].xSkip;
}

/* Source: CoDUOMP.exe 0x004e8c60..0x004e8cd7.
 * Name: exact same-module Mac symbol R_GetAsianScale. The apparently unused
 * AdjustFrom640 result is intentional: the Windows body performs the import
 * call, then returns the independently retained scale value. */
float R_GetAsianScale(fontInfo_t *font, float scale)
{
    float asianScale;
    float adjustedHeight;

    asianScale =
        48.0f / font->glyphScale / (float)asianGlyph.height;

    if (scale > 0.25f) {
        asianScale *=
            ((scale - 0.25f) * 0.40000000596046448f + 0.25f) / scale;
    }

    adjustedHeight =
        (float)asianGlyph.imageHeight * asianScale * scale *
        font->glyphScale;
    ri.AdjustFrom640(NULL, NULL, NULL, &adjustedHeight);
    return asianScale;
}

/* Source: CoDUOMP.exe 0x004e8ce0..0x004e8ce7.
 * Name: exact same-module Mac symbol R_GetAsianGlyphHeight. */
float R_GetAsianGlyphHeight(void)
{
    return (float)asianGlyph.height;
}

/* Source: CoDUOMP.exe 0x004e8cf0..0x004e8d29.
 * Name and no-argument cursor contract: exact same-module Mac symbol
 * readInt. */
int32_t readInt(void)
{
    int32_t i = fdFile[fdOffset] + (fdFile[fdOffset + 1] << 8) +
                (fdFile[fdOffset + 2] << 16) + (fdFile[fdOffset + 3] << 24);

    fdOffset += 4;
    return i;
}

/* Source: CoDUOMP.exe 0x004e8d30..0x004e8d66.
 * Name: exact same-module Mac symbol readFloat. */
float readFloat(void)
{
    poor me;

    me.fred[0] = fdFile[fdOffset + 0];
    me.fred[1] = fdFile[fdOffset + 1];
    me.fred[2] = fdFile[fdOffset + 2];
    me.fred[3] = fdFile[fdOffset + 3];
    fdOffset += 4;
    return me.ffred;
}

/* Source: CoDUOMP.exe 0x004e8d70..0x004e8e07.
 * Name: exact same-module Mac symbol RE_GetFontLanguageDAT. The Windows LTCG
 * body inlines SEH_GetCurrentLanguage, SEH_GetLanguageName and Com_SkipPath
 * and calls Com_StripFilename with register arguments. */
const char *RE_GetFontLanguageDAT(const char *fontDataName)
{
    const int32_t language = SEH_GetCurrentLanguage();
    char directory[R_LOCALIZED_FONT_PATH_SIZE];
    const char *localizedName;

    if (language != 0) {
        Com_StripFilename(fontDataName, directory);
        localizedName = va("%s%s/%s", directory,
                           SEH_GetLanguageName(language),
                           Com_SkipPath((char *)fontDataName));
        if (ri.FS_ReadFile(localizedName, NULL) >= 0)
            return localizedName;
    }
    return fontDataName;
}

/* Source: CoDUOMP.exe 0x004e8e10..0x004e8f3d.
 * Name: exact same-module Mac symbol RE_GetFontLanguageTGA. The localized
 * lookup tries the original TGA extension first, then DDS, before falling
 * back to the caller's name. Retail copies the base name into the 256-byte
 * local through an inlined Com_StripExtension with no length bound
 * (0x4e8e70..0x4e8e7d). */
const char *RE_GetFontLanguageTGA(const char *shaderName)
{
    const int32_t language = SEH_GetCurrentLanguage();
    char baseName[R_LOCALIZED_FONT_PATH_SIZE];
    char directory[R_LOCALIZED_FONT_PATH_SIZE];
    const char *localizedName;

    if (language != 0) {
        Com_StripFilename(shaderName, directory);
        Com_StripExtension(Com_SkipPath((char *)shaderName), baseName);

        localizedName = va("%s%s/%s%s", directory,
                           SEH_GetLanguageName(language), baseName, ".tga");
        if (ri.FS_ReadFile(localizedName, NULL) >= 0)
            return localizedName;

        localizedName = va("%s%s/%s%s", directory,
                           SEH_GetLanguageName(language), baseName, ".dds");
        if (ri.FS_ReadFile(localizedName, NULL) >= 0)
            return localizedName;
    }
    return shaderName;
}

/* Source: CoDUOMP.exe 0x004e8f40..0x004e9435.
 * Name: exact same-module Mac symbol RE_RegisterFont. The Windows body
 * inlines readInt/readFloat and RE_RegisterShaderNoMip while decoding the
 * fixed little-endian font record. Retail checks only the first read's
 * length (0x4e901c); the second read and the glyph shader names are used
 * unchecked, and the trailing 64-byte name copy leaves fdOffset unchanged. */
void RE_RegisterFont(const char *name, int32_t pointSize,
                     fontInfo_t *font, int32_t loadMode)
{
    void *faceData;
    int32_t i;
    char fontName[R_FONT_PATH_SIZE];

    if (pointSize <= 0)
        pointSize = 12;

    if (tr.registered)
        R_IssueRenderCommands(qfalse);
    R_LoadAsianFont(loadMode);

    if (registeredFontCount >= R_FONT_CACHE_COUNT) {
        ri.Printf(R_PRINT_ALL,
                  "RE_RegisterFont: Too many fonts registered already.\n");
        return;
    }

    Com_sprintf(fontName, sizeof(fontName), "fonts/fontImage_%i.dat",
                pointSize);
    for (i = 0; i < registeredFontCount; i++) {
        if (Q_stricmp(fontName, registeredFont[i].fontDataName) == 0) {
            *font = registeredFont[i];
            return;
        }
    }

    if (ri.FS_ReadFile(RE_GetFontLanguageDAT(fontName), NULL) == sizeof(fontInfo_t)) {
        ri.FS_ReadFile(RE_GetFontLanguageDAT(fontName), &faceData);
        fdOffset = 0;
        fdFile = faceData;
        for (i = 0; i < R_FONT_GLYPH_COUNT; i++) {
            font->glyphs[i].height = readInt();
            font->glyphs[i].width = readInt();
            font->glyphs[i].top = readFloat();
            font->glyphs[i].left = readFloat();
            font->glyphs[i].xSkip = readFloat();
            font->glyphs[i].imageWidth = readInt();
            font->glyphs[i].imageHeight = readInt();
            font->glyphs[i].s = readFloat();
            font->glyphs[i].t = readFloat();
            font->glyphs[i].s2 = readFloat();
            font->glyphs[i].t2 = readFloat();
            font->glyphs[i].glyph = readInt();
            memcpy(font->glyphs[i].shaderName, &fdFile[fdOffset], 32);
            fdOffset += 32;
        }
        font->glyphScale = readFloat();
        font->lineHeight = readFloat();
        memcpy(font->fontDataName, &fdFile[fdOffset], MAX_QPATH);

        Q_strncpyz(font->fontDataName, fontName, sizeof(font->fontDataName));
        for (i = 0; i < R_FONT_GLYPH_SHADER_COUNT; i++) {
            font->glyphs[i].glyph = RE_RegisterShaderNoMip(
                RE_GetFontLanguageTGA(font->glyphs[i].shaderName), loadMode);
        }

        /* Retail 0x004e93e4 stores the incremented count before the copy. */
        memcpy(&registeredFont[registeredFontCount++], font, sizeof(fontInfo_t));
        ri.FS_FreeFile(faceData);
        return;
    }

    ri.Printf(R_PRINT_ALL, "RE_RegisterFont: Unable to load font data %s\n", fontName);
}
#endif

#if !defined(RENDERER_FONT_C_PIECE) || RENDERER_FONT_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004e9460..0x004e946f.
 * Name: exact same-module Mac symbol R_GetFontInfo. */
fontInfo_t *R_GetFontInfo(int32_t fontHandle, float scale)
{
    return ri.CL_GetFontInfo(fontHandle, scale);
}
#endif
