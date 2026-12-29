#include "reference_client_crt.h"
#include "backend.h"

#include "../platform/crt_boundary.h"
#include "gl_api.h"
#include "gl_state.h"
#include "math/q_math.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

enum {
    R_WATER_FFT_TABLE_SIZE = 256,
    R_WATER_WAVE_TABLE_SIZE = 1024,
    R_WATER_WAVE_TABLE_MASK = R_WATER_WAVE_TABLE_SIZE - 1,
    R_WATER_MAX_MAPS = 16,
    R_WATER_IMAGE_TRACK = 8,
    R_WATER_MAX_TEXTURE_DIMENSION = 256,
    R_WATER_MAX_TEXELS =
        R_WATER_MAX_TEXTURE_DIMENSION * R_WATER_MAX_TEXTURE_DIMENSION,
    R_WATER_X86_SHIFT_COUNT_MASK = 31
};

#define R_WATER_TWO_PI_F 6.2831854820251465f /* 0x40c90fdb */
#define R_WATER_FFT_ANGLE_STEP_F \
    0.024543693289160728f /* 0x3cc90fdb: 2*pi/256 */
#define R_WATER_RANDOM_UNIT_F \
    0.000030517578125f /* 0x38000000: 1/32768 */
#define R_WATER_PHASE_SCALE_F \
    162.97465515136719f /* 0x4322f983: 1024/(2*pi) */
#define R_WATER_TIME_SCALE_F \
    0.0010000000474974513f /* 0x3a83126f: milliseconds to seconds */
#define R_WATER_NORMAL_SCALE_F 127.0f /* 0x42fe0000 */
#define R_WATER_NORMAL_PACK_Z_BIAS 0xff7f /* alpha 0xff, z bias 127 */
#define R_WATER_NORMAL_PACK_BIAS 127
#define R_WATER_EQ_DIRECTION_EPSILON 0.0000000001 /* 0x3ddb7cdfd9d7bdbb */
#define R_WATER_EQ_SCALAR_EPSILON 0.10000000000000001 /* 0x3fb999999999999a */
#define R_WATER_EQ_FINE_EPSILON \
    0.0010000000474974513 /* 0x3f50624de0000000 */

/* tr_water's region-1 file statics, in retail address order: rendererWaterMaps
 * 0x0389e790..0x0389eacf, rendererWaterFftTrig 0x0389ead0, rendererNumWaterMaps 0x0389f2d0 (name chosen for key
 * order; no source name known) and rendererWaterFftBitReverse 0x0389f2d8. R_InitWater clears the count;
 * R_GetWaterTexture owns insertion into the sixteen-record cache. FFT_Init fills both tables once during
 * renderer initialization. */
static shader_water_map_t rendererWaterMaps[R_WATER_MAX_MAPS];
static int32_t rendererNumWaterMaps;
static renderer_water_complex_t rendererWaterFftTrig[R_WATER_FFT_TABLE_SIZE];
static int32_t rendererWaterFftBitReverse[R_WATER_FFT_TABLE_SIZE];

/* Source: CoDUOMP.exe 0x0051be90..0x0051bf5c.
 * Name and source boundary: exact same-module Mac symbol FFT_Init. */
void FFT_Init(void)
{
    int32_t value;
    int32_t bit;

    /* 0x0051bea0..0x0051bf54: the bit-reversal entry is built in place and
     * the twiddle pair comes from one inlined BG_SinCos FSINCOS. */
    for (value = 0; value < R_WATER_FFT_TABLE_SIZE; ++value) {
        rendererWaterFftBitReverse[value] = 0;
        for (bit = 0; bit < 8; ++bit) {
            if ((value & (1 << bit)) != 0)
                rendererWaterFftBitReverse[value] |= 1 << (7 - bit);
        }
        BG_SinCos((float)value * R_WATER_FFT_ANGLE_STEP_F, &rendererWaterFftTrig[value].imaginary, &rendererWaterFftTrig[value].real);
    }
}

/* Source: CoDUOMP.exe 0x0051bf60..0x0051c17d.
 * Name and source boundary: exact same-module Mac symbol FFT. The initial
 * radix-four pass and later radix-two stages preserve the DLL's operation
 * ordering; callers supply power-of-two counts no larger than 256. */
void FFT(renderer_water_complex_t *data, int32_t log2Count,
         int32_t stride)
{
    int32_t shift;
    int32_t count;
    int32_t span;
    int32_t index;

    /* 0x0051bf6a..0x0051bf84: one frame slot holds the bit-reverse shift and
     * later the twiddle-table shift. */
    count = 1 << log2Count;
    shift = 8 - log2Count;

    for (index = 0; index < count; ++index) {
        const int32_t reversed = rendererWaterFftBitReverse[index] >> shift;

        if (reversed < index) {
            renderer_water_complex_t *destination = &data[reversed * stride];
            const renderer_water_complex_t temporary = data[index * stride];

            data[index * stride] = *destination;
            *destination = temporary;
        }
    }

    /* 0x0051bfd7..0x0051c081: hand-written x87 radix-four pass. EDI and
     * ESI walk the first and second element of each group of four, EAX is
     * the byte stride, and ECX counts count / 4 groups. */
    __asm {
        mov eax, stride
        mov edi, data
        mov ecx, count
        lea eax, [eax*8]
        shr ecx, 2
        lea esi, [edi+eax]
    nextQuad:
        fld dword ptr [edi+4]
        fld dword ptr [edi+eax*2]
        fld dword ptr [edi+eax*2+4]
        fld dword ptr [edi]
        fld dword ptr [edi]
        fld dword ptr [edi+eax*2]
        fxch st(1)
        fadd dword ptr [esi]
        fxch st(1)
        fadd dword ptr [esi+eax*2]
        fld st(1)
        fld st(1)
        faddp st(1), st
        fxch st(2)
        fsubrp st(1), st
        fxch st(1)
        fstp dword ptr [edi]
        fstp dword ptr [edi+eax*2]
        fld dword ptr [edi+4]
        fld dword ptr [edi+eax*2+4]
        fxch st(1)
        fadd dword ptr [esi+4]
        fxch st(1)
        fadd dword ptr [esi+eax*2+4]
        fld st(1)
        fld st(1)
        faddp st(1), st
        fxch st(2)
        fsubrp st(1), st
        fxch st(1)
        fstp dword ptr [edi+4]
        fstp dword ptr [edi+eax*2+4]
        fsubr dword ptr [esi]
        fxch st(1)
        fsubr dword ptr [esi+eax*2+4]
        fld st(1)
        fld st(1)
        fsubp st(1), st
        fxch st(2)
        faddp st(1), st
        fxch st(1)
        fstp dword ptr [esi]
        fxch st(1)
        fsubr dword ptr [esi+eax*2]
        fxch st(1)
        fstp dword ptr [esi+eax*2]
        fxch st(1)
        fsubr dword ptr [esi+4]
        fld st(1)
        fld st(1)
        faddp st(1), st
        fxch st(2)
        fsubp st(1), st
        fxch st(1)
        fstp dword ptr [esi+4]
        fstp dword ptr [esi+eax*2+4]
        dec ecx
        lea edi, [edi+eax*4]
        lea esi, [esi+eax*4]
        jne nextQuad
    }

    span = 4;
    shift = 5;
    while (span < count) {
        const int32_t doubleSpan = span * 2;
        int32_t twiddleIndex;
        unsigned int offset;

        for (twiddleIndex = 0;
             twiddleIndex < span; ++twiddleIndex) {
            const renderer_water_complex_t twiddle =
                rendererWaterFftTrig[twiddleIndex << shift];

            for (offset = twiddleIndex * stride; offset < count * stride; offset += doubleSpan * stride) {
                renderer_water_complex_t *upper = &data[offset + span * stride];
                const float productReal = twiddle.real * upper->real - twiddle.imaginary * upper->imaginary;
                const float productImaginary = twiddle.imaginary * upper->real + twiddle.real * upper->imaginary;

                upper->real = data[offset].real - productReal;
                upper->imaginary = data[offset].imaginary - productImaginary;
                data[offset].real += productReal;
                data[offset].imaginary += productImaginary;
            }
        }

        span = doubleSpan;
        --shift;
    }
}

/* Source: CoDUOMP.exe 0x0051c180..0x0051c20a.
 * Name and source boundary: exact same-module Mac symbol GaussianRandom. */
void GaussianRandom(float *real, float *imaginary)
{
    float x;
    float y;
    float radiusSquared;
    float scale;

    do {
        x = 2.0f * (coduo_crt_rand() * R_WATER_RANDOM_UNIT_F) - 1.0f;
        y = 2.0f * (coduo_crt_rand() * R_WATER_RANDOM_UNIT_F) - 1.0f;
        radiusSquared = y * y + x * x;
    } while (radiusSquared > 1.0f);

    scale = sqrt(-2 * log(radiusSquared) / radiusSquared);
    *real = x * scale;
    *imaginary = y * scale;
}

/* Source: CoDUOMP.exe 0x0051c210..0x0051c3cc.
 * Name and source boundary: exact same-module Mac symbol
 * PickWaterFrequencies. The spectrum chain retains its x87 intermediates;
 * only the proved wave-step, length-scale, wave-number, angular-frequency,
 * and output stores round to binary32. An unordered wind dot follows the
 * original spectrum-producing branch. */
void PickWaterFrequencies(shader_water_map_t *waterMap)
{
    float windVelocitySquared;
    float windLengthScaleSquared;
    float rowWaveStep;
    float columnWaveStep;
    float rowWaveNumber;
    float columnWaveNumber;
    float waveNumberSquared;
    float angularFrequencySquared;
    float windDotWave;
    float spectrum;
    float scale;
    /* 0x0051c210: the 8-byte random pair is the frame's only 8-byte
     * object; retail aligns the frame to 8 for it. */
    renderer_water_complex_t gaussian;
    int row;
    int column;
    int frequencyIndex;

    /* 0x0051c210..0x0051c3cc: every loop bound is re-read from the map; the
     * wave number, spectrum and scale stay on the x87 stack. */
    windVelocitySquared = waterMap->windVelocity * waterMap->windVelocity;
    windLengthScaleSquared = windVelocitySquared / waterMap->gravity * windVelocitySquared;
    rowWaveStep = R_WATER_TWO_PI_F / (waterMap->textureHeight * waterMap->horizontalWorldLength);
    columnWaveStep = R_WATER_TWO_PI_F / (waterMap->textureWidth * waterMap->verticalWorldLength);
    frequencyIndex = 0;

    for (row = -waterMap->textureHeight / 2; row < waterMap->textureHeight / 2; row++) {
        rowWaveNumber = row * rowWaveStep;

        for (column = -waterMap->textureWidth / 2; column < waterMap->textureWidth / 2; column++) {
            columnWaveNumber = column * columnWaveStep;
            GaussianRandom(&gaussian.real, &gaussian.imaginary);

            waveNumberSquared = columnWaveNumber * columnWaveNumber + rowWaveNumber * rowWaveNumber;
            angularFrequencySquared = sqrt(waveNumberSquared) * waterMap->gravity;
            windDotWave = columnWaveNumber * waterMap->windDirection[1] + rowWaveNumber * waterMap->windDirection[0];

            if (windDotWave <= 0.0f) {
                waterMap->initialFrequencies[frequencyIndex].real = 0.0f;
                waterMap->initialFrequencies[frequencyIndex].imaginary = 0.0f;
                waterMap->angularFrequencies[frequencyIndex] = 0.0f;
            } else {
                spectrum = waterMap->amplitude * exp(-1.0f / (waveNumberSquared * windLengthScaleSquared)) / (waveNumberSquared * waveNumberSquared * waveNumberSquared) * (windDotWave * windDotWave);
                scale = sqrt(0.5f * spectrum) * waterMap->amplitude;
                waterMap->initialFrequencies[frequencyIndex].real = gaussian.real * scale;
                waterMap->initialFrequencies[frequencyIndex].imaginary = gaussian.imaginary * scale;
                waterMap->angularFrequencies[frequencyIndex] = sqrt(angularFrequencySquared);
            }
            frequencyIndex++;
        }
    }
}

/* Source: CoDUOMP.exe 0x0051c3d0..0x0051c4c0.
 * Name and source boundary: exact same-module Mac symbol
 * WaterFrequenciesAtTime. The +255 phase offset is the exact DLL operation,
 * not a conventional quarter-wave value inferred from the table size. */
void WaterFrequenciesAtTime(renderer_water_complex_t *frequencies,
                            const shader_water_map_t *waterMap,
                            float timeSeconds)
{
    int32_t index = 0;
    int32_t row;
    int32_t column;
    int32_t phase;

    /* 0x0051c3d0..0x0051c4bc: both loop bounds are re-read every pass and
     * the phase is rounded through the shared myftol slot. Retail reloads
     * textureHeight for the first outer test (0x0051c3de) instead of
     * sharing the init's load, and pushes EBP only inside the loop
     * (0x0051c3f6); the volatile init read reproduces both. */
    for (row = -((const volatile shader_water_map_t *)waterMap)->textureHeight / 2; row < waterMap->textureHeight / 2; ++row) {
        for (column = -waterMap->textureWidth / 2; column < waterMap->textureWidth / 2; ++column) {
            if (waterMap->angularFrequencies[index] == 0.0f) {
                frequencies[index].real = 0.0f;
                frequencies[index].imaginary = 0.0f;
            } else {
                phase = RB_X87RoundFloatToInt(timeSeconds * waterMap->angularFrequencies[index] * R_WATER_PHASE_SCALE_F) & R_WATER_WAVE_TABLE_MASK;
                frequencies[index].real = waterMap->initialFrequencies[index].real * tr.sinTable[(phase + 255) & R_WATER_WAVE_TABLE_MASK];
                frequencies[index].imaginary = waterMap->initialFrequencies[index].imaginary * tr.sinTable[phase];
            }
            ++index;
        }
    }
}

/* Source: CoDUOMP.exe 0x0051c4d0..0x0051c55a.
 * Name and source boundary: exact same-module Mac symbol
 * WaterAmplitudesFromFrequencies. */
void WaterAmplitudesFromFrequencies(
    renderer_water_complex_t *amplitudes,
    const shader_water_map_t *waterMap)
{
    int rowLog2;
    int columnLog2;
    int row;
    int column;

    rowLog2 = 0;
    while (waterMap->textureHeight != 1 << rowLog2)
        rowLog2++;
    columnLog2 = 0;
    while (waterMap->textureWidth != 1 << columnLog2)
        columnLog2++;

    for (row = 0; row < waterMap->textureHeight; ++row)
        FFT(&amplitudes[row * waterMap->textureWidth], columnLog2, 1);
    for (column = 0; column < waterMap->textureWidth; ++column)
        FFT(&amplitudes[column], rowLog2, waterMap->textureWidth);
}

/* Source: CoDUOMP.exe 0x0051c560..0x0051c69e.
 * Name and source boundary: exact same-module Mac symbol
 * WaterNormalsFromAmplitudes. The wrapped neighbors and the 32-bit squared
 * texel count reproduce the original flattened power-of-two addressing. The
 * nested row/column traversal and shift/add packing preserve the PE's exact
 * control flow and carry behavior. */
void WaterNormalsFromAmplitudes(uint32_t *normalPixels,
                                renderer_water_complex_t *amplitudes,
                                const shader_water_map_t *waterMap)
{
    int index;
    int width;
    int texelCount;
    int texelMask;
    float normalZSquared;
    float normalScale;
    int currentIndex;
    int previousColumnIndex;
    int previousRowIndex;
    int row;
    int packedComponent;

    texelCount = waterMap->textureWidth * waterMap->textureHeight;
    normalZSquared = (float)(texelCount * texelCount);
    width = waterMap->textureWidth;
    normalScale = R_WATER_NORMAL_SCALE_F;

    for (index = 0; index < texelCount; index++)
        amplitudes[index].real = sqrt(amplitudes[index].imaginary * amplitudes[index].imaginary + amplitudes[index].real * amplitudes[index].real);

    texelMask = texelCount - 1;
    currentIndex = 0;
    previousColumnIndex = waterMap->textureWidth - 1;
    previousRowIndex = texelCount - waterMap->textureWidth;

    for (row = 0; row < waterMap->textureHeight; row++) {
        /* 0x0051c5e5..0x0051c663: hand-written x87 row loop (DC C8 squares,
         * three FISTP conversions in the active rounding mode packed as
         * ((0xff7f + z) << 8 + 127 + y) << 8 + 127 + x); it advances
         * normalPixels in place. */
        __asm {
            mov esi, amplitudes
            mov ebx, previousColumnIndex
            mov edx, previousRowIndex
            mov eax, currentIndex
            mov ecx, width
            mov edi, normalPixels
            lea ebx, [esi+ebx*8]
            lea edx, [esi+edx*8]
            lea esi, [esi+eax*8]
        nextTexel:
            fld dword ptr [ebx]
            fld dword ptr [edx]
            fxch st(1)
            fsub dword ptr [esi]
            fxch st(1)
            fsub dword ptr [esi]
            fld st(1)
            fmul st(0), st
            fld st(1)
            fmul st(0), st
            fxch st(1)
            fadd normalZSquared
            faddp st(1), st
            fsqrt
            fld normalScale
            fdivrp st(1), st
            mov ebx, esi
            add edx, 8
            add esi, 8
            fild texelCount
            mov eax, R_WATER_NORMAL_PACK_Z_BIAS
            fmul st, st(1)
            fistp packedComponent
            add eax, packedComponent
            fxch st(1)
            shl eax, 8
            fmul st, st(1)
            add eax, R_WATER_NORMAL_PACK_BIAS
            fistp packedComponent
            add eax, packedComponent
            fmulp st(1), st
            shl eax, 8
            fistp packedComponent
            add eax, R_WATER_NORMAL_PACK_BIAS
            add eax, packedComponent
            mov [edi], eax
            add edi, 4
            dec ecx
            jnz nextTexel
            mov normalPixels, edi
        }

        currentIndex += waterMap->textureWidth;
        previousColumnIndex += waterMap->textureWidth;
        previousRowIndex = (currentIndex - waterMap->textureWidth + texelCount) & texelMask;
    }
}

/* Source: CoDUOMP.exe 0x0051c6a0..0x0051c786.
 * Name and source boundary: exact same-module Mac symbol WatersEquivalent. */
qboolean WatersEquivalent(const shader_water_map_t *first,
                          const shader_water_map_t *second)
{
    float directionDot;

    long double secondLengthSquared;

    long double firstLengthSquared;

    float directionScale;

    if (first->textureWidth != second->textureWidth ||
        first->textureHeight != second->textureHeight ||
        first->horizontalWorldLength != second->horizontalWorldLength ||
        first->verticalWorldLength != second->verticalWorldLength ||
        fabsl((long double)first->amplitude - second->amplitude) >
            R_WATER_EQ_FINE_EPSILON ||
        fabsl((long double)first->gravity - second->gravity) >
            R_WATER_EQ_SCALAR_EPSILON ||
        fabsl((long double)first->windVelocity - second->windVelocity) >
            R_WATER_EQ_SCALAR_EPSILON) {
        return qfalse;
    }

    firstLengthSquared =
        (long double)first->windDirection[0] * first->windDirection[0] +
        (long double)first->windDirection[1] * first->windDirection[1];
    secondLengthSquared =
        (long double)second->windDirection[0] * second->windDirection[0] +
        (long double)second->windDirection[1] * second->windDirection[1];
    directionDot =
        first->windDirection[0] * second->windDirection[0] +
        first->windDirection[1] * second->windDirection[1];
    directionScale = sqrtl(firstLengthSquared * secondLengthSquared) +
        R_WATER_EQ_DIRECTION_EPSILON;
    if (fabs(directionDot / directionScale - 1.0f) > R_WATER_EQ_FINE_EPSILON)
        return qfalse;
    return qtrue;
}

/* Source: CoDUOMP.exe 0x0051c790..0x0051c79e.
 * Name and source boundary: exact same-module Mac symbol R_InitWater. The
 * Windows compiler also emits these two operations inline at
 * 0x004c505d..0x004c5068. */
void R_InitWater(void)
{
    rendererNumWaterMaps = 0;
    FFT_Init();
}

/* Source: CoDUOMP.exe 0x0051c7a0..0x0051c8fd.
 * Name and source boundary: exact same-module Mac symbol R_GetWaterTexture.
 * The PE inlines R_CreateImage into its allocation/create/free sequence; the
 * maintained call restores that independently proved source-level boundary.
 * Its generated image suffix is the 52-byte i386 map-record offset, not the
 * logical map index. */
shader_water_map_t *R_GetWaterTexture(const shader_water_map_t *water)
{
    int i;
    int size;
    uint8_t *pixels;

    for (i = 0; i < rendererNumWaterMaps; i++) {
        if (WatersEquivalent(&rendererWaterMaps[i], water))
            return &rendererWaterMaps[i];
    }

    if (i == R_WATER_MAX_MAPS)
        ri.Error(ERR_DROP, "\x15map uses more than %i waterMap textures", i);

    size = water->textureWidth * water->textureHeight;

    /* ORIGINAL_BINARY_BEHAVIOR: 0x0051c814..0x0051c81b copies all thirteen
     * dwords (0x34 bytes) from the partially initialized parser temporary.
     * The image and two frequency pointers are replaced below, but the +0x04
     * uploadFrame word is not. RB_UploadWaterTexture subsequently compares
     * that copied stack value with tr.frameCount. Do not zero-initialize this
     * record: doing so would remove an original-machine-code behavior. */
    rendererWaterMaps[i] = *water;
    rendererWaterMaps[i].initialFrequencies = ri.Hunk_Alloc(size * (sizeof(renderer_water_complex_t) + sizeof(float)));
    rendererWaterMaps[i].angularFrequencies = (float *)&rendererWaterMaps[i].initialFrequencies[size];
    PickWaterFrequencies(&rendererWaterMaps[i]);

    pixels = ri.Hunk_AllocateTempMemory(water->textureWidth * water->textureHeight * 4);
    memset(pixels, 0xff, water->textureWidth * water->textureHeight * 4);
    /* 0x0051c853: the image is named by the map index. */
    rendererWaterMaps[i].image = R_CreateImage(va("*water%i", i), pixels, water->textureWidth, water->textureHeight, GL_RGBA, 0, R_WATER_IMAGE_TRACK, NULL);
    ri.Hunk_FreeTempMemory(pixels);

    if (rendererWaterMaps[i].image == NULL)
        return NULL;

    rendererNumWaterMaps++;
    return &rendererWaterMaps[i];
}

/* Source: CoDUOMP.exe 0x0051c900..0x0051c9f1.
 * Name and source boundary: exact same-module Mac symbol
 * RB_UploadWaterTexture. The two fixed-size arrays reproduce the DLL's
 * maximum 256x256 temporary stack workspace. */
void RB_UploadWaterTexture(shader_water_map_t *waterMap,
                           int32_t time, int32_t textureUnit)
{
    renderer_water_complex_t amplitudes[R_WATER_MAX_TEXELS];
    /* A byte buffer: retail protects this frame with the /GS cookie
     * (0x0051c90a), which MSVC 7.1 emits only for character arrays. */
    uint8_t normalPixels[R_WATER_MAX_TEXELS * 4];

    if (waterMap->uploadFrame == tr.frameCount)
        return;

    waterMap->uploadFrame = tr.frameCount;
    WaterFrequenciesAtTime(amplitudes, waterMap,
                           (float)time * R_WATER_TIME_SCALE_F);
    WaterAmplitudesFromFrequencies(amplitudes, waterMap);
    WaterNormalsFromAmplitudes((uint32_t *)normalPixels, amplitudes, waterMap);
    GL_SelectTexture(textureUnit);
    GL_Bind(waterMap->image);
    qglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0,
                     waterMap->image->width, waterMap->image->height,
                     GL_RGBA, GL_UNSIGNED_BYTE, normalPixels);
}
