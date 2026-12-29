#include "reference_static_assert.h"
#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"
#include "platform_gamma.h"
#include "../math/vector_math.h"
#include "qcommon/com_sprintf.h"

#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jpeg/jpeglib.h"

/* Q3 vector macros (q_shared.h shape); DotProduct folds z, y, x as retail. */
#define DotProduct(x, y) ((x)[0] * (y)[0] + ((x)[1] * (y)[1] + (x)[2] * (y)[2]))
#define VectorAdd(a, b, c) ((c)[0] = (a)[0] + (b)[0], (c)[1] = (a)[1] + (b)[1], (c)[2] = (a)[2] + (b)[2])
#define VectorScale(v, s, o) ((o)[0] = (v)[0] * (s), (o)[1] = (v)[1] * (s), (o)[2] = (v)[2] * (s))
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

/* Cubemap TGA pixel depth and water color ceiling (0x005b9c00 = 2.0f). */
#define R_CUBEMAP_PIXEL_DEPTH 32
#define R_CUBEMAP_WATER_MAX_COLOR 2.0f


enum {
    R_SCREENSHOT_PATH_SIZE = 256,
    R_MAX_SCREENSHOT_NUMBER = 9999,
    R_SCREENSHOT_NUMBER_LIMIT = R_MAX_SCREENSHOT_NUMBER + 1,
    TGA_HEADER_SIZE = 18,
    TGA_HEADER_IMAGE_TYPE_OFFSET = 2,
    TGA_HEADER_WIDTH_LOW_OFFSET = 12,
    TGA_HEADER_WIDTH_HIGH_OFFSET = 13,
    TGA_HEADER_HEIGHT_LOW_OFFSET = 14,
    TGA_HEADER_HEIGHT_HIGH_OFFSET = 15,
    TGA_HEADER_PIXEL_DEPTH_OFFSET = 16,
    TGA_IMAGE_TYPE_UNCOMPRESSED_TRUECOLOR = 2,
    TGA_TRUECOLOR_PIXEL_DEPTH = 24,
    TGA_BYTES_PER_PIXEL = 3,
    JPEG_BYTES_PER_PIXEL = 4,
    JPEG_SCREENSHOT_QUALITY = 95,
    JPEG_PATH_PRIME_BYTES = 1,
    R_LEVELSHOT_SOURCE_WIDTH = 512,
    R_LEVELSHOT_SOURCE_HEIGHT = 384,
    R_LEVELSHOT_WIDTH = 128,
    R_LEVELSHOT_HEIGHT = 128,
    R_DOWNSAMPLE_BLOCK_WIDTH = 4,
    R_DOWNSAMPLE_BLOCK_HEIGHT = 3,
    R_DOWNSAMPLE_BLOCK_SAMPLES =
        R_DOWNSAMPLE_BLOCK_WIDTH * R_DOWNSAMPLE_BLOCK_HEIGHT,
    R_LEVELSHOT_PIXEL_BYTES =
        R_LEVELSHOT_WIDTH * R_LEVELSHOT_HEIGHT * TGA_BYTES_PER_PIXEL,
    R_LEVELSHOT_FILE_BYTES = TGA_HEADER_SIZE + R_LEVELSHOT_PIXEL_BYTES,
    R_SAVEGAME_SOURCE_WIDTH = 2048,
    R_SAVEGAME_SOURCE_HEIGHT = 1536,
    R_SAVEGAME_WIDTH = 512,
    R_SAVEGAME_HEIGHT = 512,
    R_SAVEGAME_BYTES_PER_PIXEL = 4,
    R_SAVEGAME_PIXEL_BYTES =
        R_SAVEGAME_WIDTH * R_SAVEGAME_HEIGHT * R_SAVEGAME_BYTES_PER_PIXEL,
    R_SAVEGAME_JPEG_QUALITY = 90,
    R_CUBEMAP_FIRST_FACE = 1,
    R_CUBEMAP_FACE_COUNT = 6,
    R_CUBEMAP_BYTES_PER_SOURCE_PIXEL = 3,
    R_CUBEMAP_BYTES_PER_OUTPUT_PIXEL = 4
};


/* Source: CoDUOMP.exe 0x004c1800..0x004c191e.
 * Name, five-argument source signature, and R_GammaCorrect helper boundary:
 * same-module Mac R_TakeScreenshot symbol, call graph, and caller. Windows
 * MSVC carries width in EAX, inlines the 18-byte memset and R_GammaCorrect,
 * and leaves a six-byte alignment NOP at 0x004c18ea..0x004c18ef. */
void R_TakeScreenshot(int32_t x, int32_t y,
                      int32_t width, int32_t height,
                      const char *fileName)
{
    uint8_t *buffer;
    int i;
    int c;
    byte temp; /* retail 0x004c18b1 swaps through AL */

    buffer = ri.Hunk_AllocateTempMemory(
        glConfig.vidWidth * glConfig.vidHeight * TGA_BYTES_PER_PIXEL +
        TGA_HEADER_SIZE);
    memset(buffer, 0, TGA_HEADER_SIZE);
    buffer[TGA_HEADER_IMAGE_TYPE_OFFSET] = TGA_IMAGE_TYPE_UNCOMPRESSED_TRUECOLOR;
    buffer[TGA_HEADER_WIDTH_LOW_OFFSET] = width & 255;
    buffer[TGA_HEADER_WIDTH_HIGH_OFFSET] = width >> 8;
    buffer[TGA_HEADER_HEIGHT_LOW_OFFSET] = height & 255;
    buffer[TGA_HEADER_HEIGHT_HIGH_OFFSET] = height >> 8;
    buffer[TGA_HEADER_PIXEL_DEPTH_OFFSET] = TGA_TRUECOLOR_PIXEL_DEPTH;

    qglReadBuffer(GL_FRONT);
    qglReadPixels(x, y, width, height, GL_RGB, GL_UNSIGNED_BYTE,
                  buffer + TGA_HEADER_SIZE);
    qglReadBuffer(GL_BACK);

    /* swap rgb to bgr */
    c = TGA_HEADER_SIZE + width * height * TGA_BYTES_PER_PIXEL;
    for (i = TGA_HEADER_SIZE; i < c; i += TGA_BYTES_PER_PIXEL) {
        temp = buffer[i];
        buffer[i] = buffer[i + 2];
        buffer[i + 2] = temp;
    }

    if (tr.overbrightBits > 0 && glConfig.deviceSupportsGamma) {
        R_GammaCorrect(buffer + TGA_HEADER_SIZE,
                       glConfig.vidWidth * glConfig.vidHeight * TGA_BYTES_PER_PIXEL);
    }

    ri.FS_WriteFile(fileName, buffer, c);
    ri.Hunk_FreeTempMemory(buffer);
}

/* Source: CoDUOMP.exe 0x004c1920..0x004c19d0.
 * Name and five-argument source signature: exact same-module Mac symbol
 * R_TakeScreenshotJPEG and its caller. Windows MSVC carries fileName in EBX,
 * inlines the R_GammaCorrect condition, and passes imageWidth to SaveJPG in
 * ECX. The one-byte FS_WriteFile call is present on both architectures before
 * SaveJPG and is therefore retained as original behavior. */
void R_TakeScreenshotJPEG(int32_t x, int32_t y,
                          int32_t width, int32_t height,
                          const char *fileName)
{
    uint8_t *buffer;

    buffer = ri.Hunk_AllocateTempMemory(
        glConfig.vidWidth * glConfig.vidHeight * JPEG_BYTES_PER_PIXEL);

    qglReadBuffer(GL_FRONT);
    qglReadPixels(x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, buffer);
    qglReadBuffer(GL_BACK);

    if (tr.overbrightBits > 0 && glConfig.deviceSupportsGamma) {
        R_GammaCorrect(buffer,
                       glConfig.vidWidth * glConfig.vidHeight * JPEG_BYTES_PER_PIXEL);
    }

    ri.FS_WriteFile(fileName, buffer, JPEG_PATH_PRIME_BYTES);
    SaveJPG(fileName, JPEG_SCREENSHOT_QUALITY,
            glConfig.vidWidth, glConfig.vidHeight, qtrue, buffer);
    ri.Hunk_FreeTempMemory(buffer);
}

/* Source: CoDUOMP.exe 0x004c19d0..0x004c1a0a.
 * Name and two-argument source signature:
 * exact same-module Mac R_ScreenshotFilename symbol and its caller. */
void R_ScreenshotFilename(int32_t screenshotNumber, char *fileName)
{
    if (screenshotNumber < 0 ||
        screenshotNumber > R_MAX_SCREENSHOT_NUMBER) {
        Com_sprintf(fileName, R_SCREENSHOT_PATH_SIZE,
                    "screenshots/shot9999.tga");
        return;
    }

    Com_sprintf(fileName, R_SCREENSHOT_PATH_SIZE,
                "screenshots/shot%04i.tga", screenshotNumber);
}

/* Source: CoDUOMP.exe 0x004c1a10..0x004c1a4a.
 * This second complete gap function is the JPEG counterpart, proved by its
 * two embedded path strings and exact Mac R_ScreenshotFilenameJPEG symbol. */
void R_ScreenshotFilenameJPEG(int32_t screenshotNumber, char *fileName)
{
    if (screenshotNumber < 0 ||
        screenshotNumber > R_MAX_SCREENSHOT_NUMBER) {
        Com_sprintf(fileName, R_SCREENSHOT_PATH_SIZE,
                    "screenshots/shot9999.jpg");
        return;
    }

    Com_sprintf(fileName, R_SCREENSHOT_PATH_SIZE,
                "screenshots/shot%04i.jpg", screenshotNumber);
}

/* Source: CoDUOMP.exe 0x004c1a50..0x004c1d15.
 * Name and source-level R_GammaCorrect boundary: exact same-module Mac
 * R_LevelShot symbol and call graph. Windows MSVC inlines the 49,152-byte
 * gamma-table pass and uses its static float-to-int helper for the two positive
 * scaled sample coordinates; ordinary C casts preserve that truncation. */
void R_LevelShot(void)
{
    char checkname[R_SCREENSHOT_PATH_SIZE];
    byte *buffer;
    byte *source;
    byte *src;
    byte *dst;
    int x;
    int y;
    int r;
    int g;
    int b;
    float xScale;
    float yScale;
    int xx;
    int yy;

    sprintf(checkname, "levelshots/%s.tga", tr.world->baseName);

    source = ri.Hunk_AllocateTempMemory(glConfig.vidWidth * glConfig.vidHeight * TGA_BYTES_PER_PIXEL);

    buffer = ri.Hunk_AllocateTempMemory(R_LEVELSHOT_FILE_BYTES);
    memset(buffer, 0, TGA_HEADER_SIZE);
    buffer[TGA_HEADER_IMAGE_TYPE_OFFSET] = TGA_IMAGE_TYPE_UNCOMPRESSED_TRUECOLOR;
    buffer[TGA_HEADER_WIDTH_LOW_OFFSET] = R_LEVELSHOT_WIDTH;
    buffer[TGA_HEADER_HEIGHT_LOW_OFFSET] = R_LEVELSHOT_HEIGHT;
    buffer[TGA_HEADER_PIXEL_DEPTH_OFFSET] = TGA_TRUECOLOR_PIXEL_DEPTH;

    qglReadBuffer(GL_FRONT);
    qglReadPixels(0, 0, glConfig.vidWidth, glConfig.vidHeight, GL_RGB, GL_UNSIGNED_BYTE, source);
    qglReadBuffer(GL_BACK);

    /* resample from source */
    xScale = glConfig.vidWidth * (1.0f / R_LEVELSHOT_SOURCE_WIDTH);
    yScale = glConfig.vidHeight * (1.0f / R_LEVELSHOT_SOURCE_HEIGHT);
    for (y = 0; y < R_LEVELSHOT_HEIGHT; y++) {
        for (x = 0; x < R_LEVELSHOT_WIDTH; x++) {
            r = g = b = 0;
            for (yy = 0; yy < R_DOWNSAMPLE_BLOCK_HEIGHT; yy++) {
                for (xx = 0; xx < R_DOWNSAMPLE_BLOCK_WIDTH; xx++) {
                    src = source + TGA_BYTES_PER_PIXEL *
                        (glConfig.vidWidth * (int)((y * R_DOWNSAMPLE_BLOCK_HEIGHT + yy) * yScale) +
                         (int)((x * R_DOWNSAMPLE_BLOCK_WIDTH + xx) * xScale));
                    r += src[0];
                    g += src[1];
                    b += src[2];
                }
            }
            dst = buffer + TGA_HEADER_SIZE + TGA_BYTES_PER_PIXEL * (y * R_LEVELSHOT_WIDTH + x);
            dst[0] = b / R_DOWNSAMPLE_BLOCK_SAMPLES;
            dst[1] = g / R_DOWNSAMPLE_BLOCK_SAMPLES;
            dst[2] = r / R_DOWNSAMPLE_BLOCK_SAMPLES;
        }
    }

    /* gamma correct */
    if (tr.overbrightBits > 0 && glConfig.deviceSupportsGamma)
        R_GammaCorrect(buffer + TGA_HEADER_SIZE, R_LEVELSHOT_PIXEL_BYTES);

    ri.FS_WriteFile(checkname, buffer, R_LEVELSHOT_FILE_BYTES);

    ri.Hunk_FreeTempMemory(buffer);
    ri.Hunk_FreeTempMemory(source);

    ri.Printf(R_PRINT_ALL, "Wrote %s\n", checkname);
}

/* Source: CoDUOMP.exe 0x004c1d20..0x004c1f7f.
 * Name, one-argument source signature, and R_GammaCorrect/SaveJPG boundaries:
 * exact same-module Mac R_SaveGameShot symbol and call graph. The Windows body
 * inlines the complete 1,048,576-byte gamma pass and uses the static float-to-
 * int helper for positive sample coordinates. */
void R_SaveGameShot(const char *name)
{
    char fileName[R_SCREENSHOT_PATH_SIZE];
    byte *source;
    byte *output;
    byte *dst;
    const byte *src;
    float xScale;
    float yScale;
    int x;
    int y;
    int xx;
    int yy;
    int r;
    int g;
    int b;

    /* Retail 0x004c1d45 formats with sprintf and no length check. */
    sprintf(fileName, "%s.jpg", name);

    source = ri.Hunk_AllocateTempMemory(glConfig.vidWidth * glConfig.vidHeight * R_SAVEGAME_BYTES_PER_PIXEL);
    qglReadBuffer(GL_FRONT);
    qglReadPixels(0, 0, glConfig.vidWidth, glConfig.vidHeight, GL_RGBA, GL_UNSIGNED_BYTE, source);
    qglReadBuffer(GL_BACK);

    output = ri.Hunk_AllocateTempMemory(R_SAVEGAME_PIXEL_BYTES);
    xScale = glConfig.vidWidth * (1.0f / R_SAVEGAME_SOURCE_WIDTH);
    yScale = glConfig.vidHeight * (1.0f / R_SAVEGAME_SOURCE_HEIGHT);

    for (y = 0; y < R_SAVEGAME_HEIGHT; y++) {
        for (x = 0; x < R_SAVEGAME_WIDTH; x++) {
            r = g = b = 0;
            for (yy = 0; yy < R_DOWNSAMPLE_BLOCK_HEIGHT; yy++) {
                for (xx = 0; xx < R_DOWNSAMPLE_BLOCK_WIDTH; xx++) {
                    src = source + R_SAVEGAME_BYTES_PER_PIXEL *
                        (glConfig.vidWidth * (int)((y * R_DOWNSAMPLE_BLOCK_HEIGHT + yy) * yScale) +
                         (int)((x * R_DOWNSAMPLE_BLOCK_WIDTH + xx) * xScale));
                    r += src[0];
                    g += src[1];
                    b += src[2];
                }
            }
            dst = output + R_SAVEGAME_BYTES_PER_PIXEL * (y * R_SAVEGAME_WIDTH + x);
            dst[0] = r / R_DOWNSAMPLE_BLOCK_SAMPLES;
            dst[1] = g / R_DOWNSAMPLE_BLOCK_SAMPLES;
            dst[2] = b / R_DOWNSAMPLE_BLOCK_SAMPLES;
            dst[3] = 0;
        }
    }

    /* Retail 0x004c1f20..0x004c1f37 keeps the inlined gamma loop rolled and
     * reloads output each pass: the byte count is the finished row loop's
     * exit value (y == R_SAVEGAME_HEIGHT), known only after loop optimization. */
    if (tr.overbrightBits > 0 && glConfig.deviceSupportsGamma)
        R_GammaCorrect(output, R_SAVEGAME_WIDTH * y * R_SAVEGAME_BYTES_PER_PIXEL);

    SaveJPG(fileName, R_SAVEGAME_JPEG_QUALITY, R_SAVEGAME_WIDTH, R_SAVEGAME_HEIGHT, qtrue, output);
    ri.Hunk_FreeTempMemory(output);
    ri.Hunk_FreeTempMemory(source);
}

/* Source: CoDUOMP.exe 0x004c1f80..0x004c25e8.
 * Name and five-argument boundary: exact same-module Mac RE_CubemapShot
 * symbol and CL_CubemapShot_f call sites. The Windows caller's suffix table
 * proves face values 1..6 are up, down, left, right, front, and back.
 * 0x004c24a2..0x004c2573: intrinsic FSIN/FPTAN with CRT acos/asin, the
 * reflectance clamped as a float, and inlined FastRound (bias hoisted to
 * the frame-top double). */
void RE_CubemapShot(const char *fileName, int32_t faceSize,
                    cubemap_face_t face,
                    float fresnelN0, float fresnelN1)
{
    /* The automatic initializer contains an unused zero entry because the
     * public cubemap face indices begin at one. */
    vec3_t faceAxes[R_CUBEMAP_FACE_COUNT + R_CUBEMAP_FIRST_FACE][3] = {
        {
            { 0.0f,  0.0f,  0.0f},
            { 0.0f,  0.0f,  0.0f},
            { 0.0f,  0.0f,  0.0f}
        },
        {
            { 0.0f,  0.0f,  1.0f},
            { 0.0f,  1.0f,  0.0f},
            {-1.0f,  0.0f,  0.0f}
        },
        {
            { 0.0f,  0.0f, -1.0f},
            { 0.0f,  1.0f,  0.0f},
            { 1.0f,  0.0f,  0.0f}
        },
        {
            {-1.0f,  0.0f,  0.0f},
            { 0.0f, -1.0f,  0.0f},
            { 0.0f,  0.0f,  1.0f}
        },
        {
            { 1.0f,  0.0f,  0.0f},
            { 0.0f,  1.0f,  0.0f},
            { 0.0f,  0.0f,  1.0f}
        },
        {
            { 0.0f, -1.0f,  0.0f},
            { 1.0f,  0.0f,  0.0f},
            { 0.0f,  0.0f,  1.0f}
        },
        {
            { 0.0f,  1.0f,  0.0f},
            {-1.0f,  0.0f,  0.0f},
            { 0.0f,  0.0f,  1.0f}
        }
    };
    byte *source;
    byte *buffer;
    int pixelIndex;
    int sourceSize;
    int bufferSize;
    int x;
    int y;
    vec3_t dir;
    double incident;
    double refracted;
    double sum;
    double diff;
    double s;
    double t;
    float reflection;

    sourceSize = faceSize * faceSize * R_CUBEMAP_BYTES_PER_SOURCE_PIXEL;
    source = ri.Hunk_AllocateTempMemory(sourceSize);
    bufferSize = faceSize * faceSize * R_CUBEMAP_BYTES_PER_OUTPUT_PIXEL + TGA_HEADER_SIZE;
    buffer = ri.Hunk_AllocateTempMemory(bufferSize);

    memset(buffer, 0, TGA_HEADER_SIZE);
    buffer[TGA_HEADER_IMAGE_TYPE_OFFSET] = TGA_IMAGE_TYPE_UNCOMPRESSED_TRUECOLOR;
    buffer[TGA_HEADER_WIDTH_LOW_OFFSET] = faceSize & 255;
    buffer[TGA_HEADER_WIDTH_HIGH_OFFSET] = faceSize >> 8;
    buffer[TGA_HEADER_HEIGHT_LOW_OFFSET] = faceSize & 255;
    buffer[TGA_HEADER_HEIGHT_HIGH_OFFSET] = faceSize >> 8;
    buffer[TGA_HEADER_PIXEL_DEPTH_OFFSET] = R_CUBEMAP_PIXEL_DEPTH;

    qglFinish();
    qglReadPixels(1, glConfig.vidHeight - faceSize - 1, faceSize, faceSize, GL_RGB, GL_UNSIGNED_BYTE, source);

    if (tr.overbrightBits > 0 && glConfig.deviceSupportsGamma)
        R_GammaCorrect(source, sourceSize);

    /* Mac 0x74f10/0x74ad0: one pixel counter runs across all rows; retail
     * advances the next row's base at the row top (0x004c2371, 0x004c29cf). */
    pixelIndex = 0;
    for (y = 0; y < faceSize; y++) {
        for (x = 0; x < faceSize; x++) {
            VectorScale(faceAxes[face][0], faceSize / 2 - 0.5f, dir);
            VectorMA(dir, x - faceSize / 2 + 0.5f, faceAxes[face][1], dir);
            VectorMA(dir, y - faceSize / 2 + 0.5f, faceAxes[face][2], dir);
            VectorNormalize(dir);

            if (dir[2] > 0.0f) {
                incident = acos(dir[2]);
                refracted = asin(fresnelN0 / fresnelN1 * sin(incident));
            } else {
                incident = acos(-dir[2]);
                refracted = asin(fresnelN1 / fresnelN0 * sin(incident));
            }

            sum = incident + refracted;
            diff = incident - refracted;
            s = sin(diff) / sin(sum);
            t = tan(diff) / tan(sum);
            /* Retail 0x004c2516: the explicit narrowing pops the dead s/t
             * pair as `fxch st(2); fxch st(1); fstp st(0); fstp st(0)`. */
            reflection = (float)(0.5 * (s * s + t * t));
            if (reflection < 0.0f)
                reflection = 0.0f;
            else if (reflection > 1.0f)
                reflection = 1.0f;

            buffer[TGA_HEADER_SIZE + pixelIndex * R_CUBEMAP_BYTES_PER_OUTPUT_PIXEL + 0] = source[pixelIndex * R_CUBEMAP_BYTES_PER_SOURCE_PIXEL + 2];
            buffer[TGA_HEADER_SIZE + pixelIndex * R_CUBEMAP_BYTES_PER_OUTPUT_PIXEL + 1] = source[pixelIndex * R_CUBEMAP_BYTES_PER_SOURCE_PIXEL + 1];
            buffer[TGA_HEADER_SIZE + pixelIndex * R_CUBEMAP_BYTES_PER_OUTPUT_PIXEL + 2] = source[pixelIndex * R_CUBEMAP_BYTES_PER_SOURCE_PIXEL + 0];
            buffer[TGA_HEADER_SIZE + pixelIndex * R_CUBEMAP_BYTES_PER_OUTPUT_PIXEL + 3] = FastRound(reflection * 255.0f);
            pixelIndex++;
        }
    }

    ri.FS_WriteFile(fileName, buffer, bufferSize);
    ri.Hunk_FreeTempMemory(buffer);
    ri.Hunk_FreeTempMemory(source);
}

/* Source: CoDUOMP.exe 0x004c25f0..0x004c2d5c.
 * Name and five-argument boundary: exact same-module Mac
 * RE_CubemapWaterShot symbol and the Windows CL_CubemapShot_f call through
 * renderer export slot 0x04958164. The command's r0/g0/b0 and r90/g90/b90
 * vectors are the horizon and zenith colors selected by direction.z.
 * 0x004c2a99..0x004c2cf1: the zero floors and the 2.0 ceiling re-evaluate
 * their operands as the CRT __max/__min macros do; each channel uses its own
 * inlined FastRound copy. */
void RE_CubemapWaterShot(const char *fileName, int32_t faceSize,
                         cubemap_face_t face,
                         const vec3_t horizonColor,
                         const vec3_t zenithColor)
{
    /* Like RE_CubemapShot, the automatic initializer includes the unused
     * face-zero entry. */
    vec3_t faceAxes[R_CUBEMAP_FACE_COUNT + R_CUBEMAP_FIRST_FACE][3] = {
        {
            { 0.0f,  0.0f,  0.0f},
            { 0.0f,  0.0f,  0.0f},
            { 0.0f,  0.0f,  0.0f}
        },
        {
            { 0.0f,  0.0f,  1.0f},
            { 0.0f,  1.0f,  0.0f},
            {-1.0f,  0.0f,  0.0f}
        },
        {
            { 0.0f,  0.0f, -1.0f},
            { 0.0f,  1.0f,  0.0f},
            { 1.0f,  0.0f,  0.0f}
        },
        {
            {-1.0f,  0.0f,  0.0f},
            { 0.0f, -1.0f,  0.0f},
            { 0.0f,  0.0f,  1.0f}
        },
        {
            { 1.0f,  0.0f,  0.0f},
            { 0.0f,  1.0f,  0.0f},
            { 0.0f,  0.0f,  1.0f}
        },
        {
            { 0.0f, -1.0f,  0.0f},
            { 1.0f,  0.0f,  0.0f},
            { 0.0f,  0.0f,  1.0f}
        },
        {
            { 0.0f,  1.0f,  0.0f},
            {-1.0f,  0.0f,  0.0f},
            { 0.0f,  0.0f,  1.0f}
        }
    };
    byte *buffer;
    int pixelIndex;
    int bufferSize;
    int x;
    int y;
    vec3_t dir;
    vec3_t color;
    vec3_t light;
    float height;
    float sunAmount;

    /* Naming buffer before bufferSize gives retail's frame homes (buffer
     * 0x50, bufferSize 0x58; 0x004c28c1, 0x004c28d6). */
    buffer = NULL;
    bufferSize = (faceSize * faceSize + TGA_HEADER_SIZE / TGA_BYTES_PER_PIXEL) * TGA_BYTES_PER_PIXEL;
    buffer = ri.Hunk_AllocateTempMemory(bufferSize);

    memset(buffer, 0, TGA_HEADER_SIZE);
    buffer[TGA_HEADER_IMAGE_TYPE_OFFSET] = TGA_IMAGE_TYPE_UNCOMPRESSED_TRUECOLOR;
    buffer[TGA_HEADER_WIDTH_LOW_OFFSET] = faceSize & 255;
    buffer[TGA_HEADER_WIDTH_HIGH_OFFSET] = faceSize >> 8;
    buffer[TGA_HEADER_HEIGHT_LOW_OFFSET] = faceSize & 255;
    buffer[TGA_HEADER_HEIGHT_HIGH_OFFSET] = faceSize >> 8;
    buffer[TGA_HEADER_PIXEL_DEPTH_OFFSET] = TGA_TRUECOLOR_PIXEL_DEPTH;

    /* Mac 0x74f10/0x74ad0: one pixel counter runs across all rows; retail
     * advances the next row's base at the row top (0x004c2371, 0x004c29cf). */
    pixelIndex = 0;
    for (y = 0; y < faceSize; y++) {
        for (x = 0; x < faceSize; x++) {
            VectorScale(faceAxes[face][0], faceSize / 2 - 0.5f, dir);
            VectorMA(dir, x - faceSize / 2 + 0.5f, faceAxes[face][1], dir);
            VectorMA(dir, y - faceSize / 2 + 0.5f, faceAxes[face][2], dir);
            VectorNormalize(dir);

            height = __max(0.0f, dir[2]);
            VectorScale(horizonColor, 1.0f - height, color);
            VectorMA(color, height, zenithColor, color);

            if (tr.world->sunLight) {
                sunAmount = __max(0.0f, DotProduct(dir, tr.world->sunLight->position));
                VectorAdd(tr.world->sunLight->ambient, tr.world->sunLight->diffuse, light);
                VectorMA(light, sunAmount, tr.world->sunLight->diffuse, light);
                color[0] = light[0] * color[0];
                color[1] = light[1] * color[1];
                color[2] = light[2] * color[2];
            }

            color[0] = __max(0.0f, __min(R_CUBEMAP_WATER_MAX_COLOR, color[0]));
            color[1] = __max(0.0f, __min(R_CUBEMAP_WATER_MAX_COLOR, color[1]));
            color[2] = __max(0.0f, __min(R_CUBEMAP_WATER_MAX_COLOR, color[2]));

            buffer[TGA_HEADER_SIZE + pixelIndex * TGA_BYTES_PER_PIXEL + 0] = FastRound(color[2] * 255.0f);
            buffer[TGA_HEADER_SIZE + pixelIndex * TGA_BYTES_PER_PIXEL + 1] = FastRound(color[1] * 255.0f);
            buffer[TGA_HEADER_SIZE + pixelIndex * TGA_BYTES_PER_PIXEL + 2] = FastRound(color[0] * 255.0f);
            pixelIndex++;
        }
    }

    ri.FS_WriteFile(fileName, buffer, bufferSize);
    ri.Hunk_FreeTempMemory(buffer);
}

/* Source: CoDUOMP.exe 0x004c2d60..0x004c2f53.
 * Name and command-level structure: exact same-module Mac R_ScreenShot_f
 * symbol. Windows instructions prove all command-import calls, filename
 * limits, print conditions, and the TGA-specific last-number comparison. */
void R_ScreenShot_f(void)
{
    static int32_t lastNumber = -1;
    char fileName[R_SCREENSHOT_PATH_SIZE];
    qboolean silent;

    if (strcmp(ri.Cmd_Argv(1), "levelshot") == 0) {
        R_LevelShot();
        return;
    }

    if (strcmp(ri.Cmd_Argv(1), "savegame") == 0 &&
        ri.Cmd_Argc() == 3 && ri.Cmd_Argv(2)[0] != '\0') {
        R_SaveGameShot(ri.Cmd_Argv(2));
        return;
    }

    silent = strcmp(ri.Cmd_Argv(1), "silent") == 0;
    if (ri.Cmd_Argc() == 2 && silent == qfalse) {
        Com_sprintf(fileName, sizeof(fileName),
                    "screenshots/%s.tga", ri.Cmd_Argv(1));
    } else {
        if (lastNumber == -1)
            lastNumber = 0;

        while (lastNumber <= R_MAX_SCREENSHOT_NUMBER) {
            R_ScreenshotFilename(lastNumber, fileName);
            if (ri.FS_FileExists(fileName) == qfalse)
                break;
            ++lastNumber;
        }

        /* The Windows and Mac TGA bodies both use >= 9999 here, so the
         * automatic TGA sequence intentionally never writes shot9999.tga.
         * The adjacent JPEG handler has the distinct == 10000 check below. */
        if (lastNumber >= R_MAX_SCREENSHOT_NUMBER) {
            ri.Printf(R_PRINT_ALL,
                      "ScreenShot: Couldn't create a file\n");
            return;
        }
        ++lastNumber;
    }

    R_TakeScreenshot(0, 0, glConfig.vidWidth, glConfig.vidHeight, fileName);
    if (silent == qfalse)
        ri.Printf(R_PRINT_ALL, "Wrote %s\n", fileName);
}

/* Source: CoDUOMP.exe 0x004c2f60..0x004c3160.
 * Exact same-module Mac R_ScreenShotJPEG_f symbol corroborates the duplicated
 * command structure. Windows proves the separate JPEG counter, extension,
 * capture helper, and its equality-only 10000 exhaustion test. */
void R_ScreenShotJPEG_f(void)
{
    static int32_t lastNumber = -1;
    char fileName[R_SCREENSHOT_PATH_SIZE];
    qboolean silent;

    if (strcmp(ri.Cmd_Argv(1), "levelshot") == 0) {
        R_LevelShot();
        return;
    }

    if (strcmp(ri.Cmd_Argv(1), "savegame") == 0 &&
        ri.Cmd_Argc() == 3 && ri.Cmd_Argv(2)[0] != '\0') {
        R_SaveGameShot(ri.Cmd_Argv(2));
        return;
    }

    silent = strcmp(ri.Cmd_Argv(1), "silent") == 0;
    if (ri.Cmd_Argc() == 2 && silent == qfalse) {
        Com_sprintf(fileName, sizeof(fileName),
                    "screenshots/%s.jpg", ri.Cmd_Argv(1));
    } else {
        if (lastNumber == -1)
            lastNumber = 0;

        while (lastNumber <= R_MAX_SCREENSHOT_NUMBER) {
            R_ScreenshotFilenameJPEG(lastNumber, fileName);
            if (ri.FS_FileExists(fileName) == qfalse)
                break;
            ++lastNumber;
        }

        if (lastNumber == R_SCREENSHOT_NUMBER_LIMIT) {
            ri.Printf(R_PRINT_ALL,
                      "ScreenShot: Couldn't create a file\n");
            return;
        }
        ++lastNumber;
    }

    R_TakeScreenshotJPEG(0, 0, glConfig.vidWidth, glConfig.vidHeight,
                         fileName);
    if (silent == qfalse)
        ri.Printf(R_PRINT_ALL, "Wrote %s\n", fileName);
}
