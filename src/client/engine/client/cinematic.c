#include "cinematic.h"

#include "cgame.h"
#include "console.h"
#include "qcommon/q_memory.h"
#include "qcommon/q_string.h"
#include "../renderer/gl_state.h"
#include "../renderer/renderer_api.h"

#include <stdlib.h>
#include <string.h>

/* cl_cin's ten uninitialized tables are statics with Quake 3 cl_cin.c's names (cin, vq2/vq4/vq8, ROQ_*_tab,
 * cinTable): retail's per-unit name-hashed static region holds them in that name order.
 * Source: CoDUOMP.exe 0x008cb4f8..0x008cd1f8 (.bss). Sixteen RoQ playback
 * records with an original i386 stride of 0x1d0 bytes. */
static cinematic_t cinTable[MAX_VIDEO_HANDLES];

/* Retail places the RoQ V-to-red table directly after cinTable
 * (0x008cd1f8); its loops' end pointer &cinTable[MAX_VIDEO_HANDLES] lands
 * there. */
static int32_t ROQ_VR_tab[256];

/* colorBlack (.rdata 0x0058fb98) is defined with the shared colour table in
 * the q_shared unit. */


/* Source: CoDUOMP.exe .bss. These five 256-entry conversion tables keep
 * Quake 3's RoQ component names. ROQ_GenYUVTables is their only producer;
 * the codebook decoder and the two pixel packers consume them. */
static int32_t ROQ_UG_tab[256]; /* 0x00842cf8 */
static int32_t ROQ_VG_tab[256]; /* 0x008430f8 */
static int32_t ROQ_YY_tab[256]; /* 0x008cd5f8 */
static int32_t ROQ_UB_tab[256]; /* 0x008cd9f8 */

enum {
    ROQ_CODEBOOK_ENTRY_COUNT = 256,
    ROQ_CODEBOOK_RECORD_BYTES = 6,
    ROQ_CODEBOOK_LUMA_COUNT = 4,
    ROQ_CODEBOOK_INDEX_COUNT = 4,
    ROQ_CODEBOOK_VQ2_COUNT_SHIFT = 8,
    ROQ_CODEBOOK_COUNT_MASK = 255,
    ROQ_VQ_SCALE = 2,
    ROQ_VQ2_NORMAL_WIDTH = 2,
    ROQ_VQ2_NORMAL_HEIGHT = 2,
    ROQ_VQ2_HALF_WIDTH = 1,
    ROQ_VQ2_SMOOTHED_HEIGHT = 4,
    ROQ_VQ2_SMOOTHED_PIXEL_COUNT = 8,
    ROQ_PIXEL_BYTES_LUMA = 1,
    ROQ_PIXEL_BYTES_RGB565 = 2,
    ROQ_PIXEL_BYTES_RGBA32 = 4
};

/* Quake 3 cl_cin.c declares the banks as unsigned short vq2[256*16*4], vq4[256*64*4] and vq8[256*256*4]; retail's
 * region-1 gaps (vq4 0x00822cf8 is 0x20000 before ROQ_UG_tab, vq8 0x80000 before vq2, vq2 0x8000 before cinTable)
 * prove those full extents. */
#define ROQ_VQ2_STORAGE_WORDS (256 * 16 * 4)
#define ROQ_VQ4_STORAGE_WORDS (256 * 64 * 4)
#define ROQ_VQ8_STORAGE_WORDS (256 * 256 * 4)

/* NOT_FROM_ORIGINAL_SOURCE: typed views of three original .bss storage banks.
 * CoDUOMP.exe and the PowerPC Mac client prove the byte-addressed decoder view
 * and the normal RGBA32 blitter view, but not retail C union declarations. */
typedef union roq_vq2_storage_u {
    unsigned short words[ROQ_VQ2_STORAGE_WORDS];
    uint8_t bytes[ROQ_CODEBOOK_ENTRY_COUNT * ROQ_VQ2_SMOOTHED_HEIGHT *
                  ROQ_VQ2_NORMAL_WIDTH * sizeof(uint32_t)];
    uint32_t normalRgba32[ROQ_CODEBOOK_ENTRY_COUNT]
                         [ROQ_VQ2_NORMAL_HEIGHT][ROQ_VQ2_NORMAL_WIDTH];
} roq_vq2_storage_t;

typedef union roq_vq4_storage_u {
    unsigned short words[ROQ_VQ4_STORAGE_WORDS];
    uint8_t bytes[ROQ_CODEBOOK_ENTRY_COUNT *
                  (ROQ_VQ2_SMOOTHED_HEIGHT * ROQ_VQ_SCALE) *
                  (ROQ_VQ2_NORMAL_WIDTH * ROQ_VQ_SCALE) *
                  sizeof(uint32_t)];
    uint32_t normalRgba32[ROQ_CODEBOOK_ENTRY_COUNT]
                         [ROQ_VQ2_NORMAL_HEIGHT * ROQ_VQ_SCALE]
                         [ROQ_VQ2_NORMAL_WIDTH * ROQ_VQ_SCALE];
} roq_vq4_storage_t;

typedef union roq_vq8_storage_u {
    unsigned short words[ROQ_VQ8_STORAGE_WORDS];
    uint8_t bytes[ROQ_CODEBOOK_ENTRY_COUNT *
                  (ROQ_VQ2_SMOOTHED_HEIGHT * ROQ_VQ_SCALE * ROQ_VQ_SCALE) *
                  (ROQ_VQ2_NORMAL_WIDTH * ROQ_VQ_SCALE * ROQ_VQ_SCALE) *
                  sizeof(uint32_t)];
    uint32_t normalRgba32[ROQ_CODEBOOK_ENTRY_COUNT]
                         [ROQ_VQ2_NORMAL_HEIGHT * ROQ_VQ_SCALE * ROQ_VQ_SCALE]
                         [ROQ_VQ2_NORMAL_WIDTH * ROQ_VQ_SCALE * ROQ_VQ_SCALE];
} roq_vq8_storage_t;

static roq_vq2_storage_t vq2; /* 0x008c34f8 */
static roq_vq4_storage_t vq4; /* 0x00822cf8 */
static roq_vq8_storage_t vq8; /* 0x008434f8 */


/* Source: CoDUOMP.exe 0x005c3d50 (.data). Static in Q3; external so the
 * comparator can name it. Index of the cinematic whose decoder
 * state is active. This is process-local state, not a serialized handle. */
int32_t currentCinematicHandle = -1;

/* Source: CoDUOMP.exe 0x005c3d54 (.data). Handle used by the client-level
 * full-screen cinematic path; distinct from the decoder's current handle. */
int32_t clientCinematicHandle = -1;


enum {
    ROQ_FRAME_BUFFER_BYTES = 2097152,
    ROQ_FILE_BUFFER_BYTES = 65536,
    ROQ_CHUNK_HEADER_BYTES = 8,
    ROQ_MAX_CHUNK_SIZE = 65536,
    ROQ_QUAD_POINTER_CAPACITY = 32768,
    ROQ_QUAD_TERMINATOR_COUNT = 64,
    ROQ_ROOT_QUAD_SIZE = 16,
    ROQ_MIN_QUAD_SIZE = 4,
    ROQ_MAX_STORED_QUAD_SIZE = 8,
    ROQ_MOTION_DIMENSION = 16,
    ROQ_LEGACY_MAX_DIMENSION = 256,
    ROQ_DEFAULT_DIMENSION = 512,
    ROQ_FILE_HEADER_BYTES = 16,
    ROQ_STREAM_READ_AHEAD_BYTES = 65536,
    ROQ_AUDIO_SAMPLE_RATE = 22050,
    ROQ_AUDIO_SAMPLE_WIDTH_BYTES = 2,
    ROQ_AUDIO_MONO_CHANNELS = 1,
    ROQ_AUDIO_STEREO_CHANNELS = 2
};




/* Source: CoDUOMP.exe 0x005d26e0..0x00822cf4 (.bss). Q3 cinematics_t: one
 * object, cleared by a single Com_Memset of 0x250614 bytes in
 * CIN_PlayCinematic (0x004084b1..0x0040850f).
 *   linbuf   0x005d26e0  two-megabyte decoded frame store
 *   file     0x007d26e0  file/chunk staging buffer (RoQReset header, chunks)
 *   sqrTable 0x007e26e0  RLL byte deltas: 0..127 = +n^2, 128..255 = -n^2
 *   mcomp    0x007e28e0  motion-compensation source offsets
 *   qStatus  0x007e2ce0  terminated destination lists for both frame regions
 *   oldXOff..oldxsize 0x00822ce0  setupQuad cache of its four inputs
 *   currentHandle 0x00822cf0  decoder context; a mismatch restarts a stream */
typedef struct cinematics_s {
    uint8_t linbuf[ROQ_FRAME_BUFFER_BYTES];
    uint8_t file[ROQ_FILE_BUFFER_BYTES];
    int16_t sqrTable[256];
    /* Unsigned elements: RoQPrepMcomp's int -> unsigned store keeps
     * base - (temp2 + temp) out of c2's IV fusion (0x004078a0 loop).
     * Negative displacements wrap to the same 32-bit addresses. */
    uint32_t mcomp[256];
    uint32_t *qStatus[2][ROQ_QUAD_POINTER_CAPACITY];
    int32_t oldXOff, oldYOff, oldysize, oldxsize;
    int32_t currentHandle;
} cinematics_t;

static cinematics_t cin;

enum {
    ROQ_COPY_ALIGNMENT_BYTES = 8,
    ROQ_BLOCK_2 = 2,
    ROQ_BLOCK_4 = 4,
    ROQ_BLOCK_8 = 8,
    ROQ_VQ_SKIP = 0x0000,
    ROQ_VQ_MOTION = 0x4000,
    ROQ_VQ_VECTOR = 0x8000,
    ROQ_VQ_SUBDIVIDE = 0xc000
};

typedef enum roq_chunk_id_e {
    ROQ_QUAD_INFO = 0x1001,
    ROQ_CODEBOOK = 0x1002,
    ROQ_QUAD_VQ = 0x1011,
    ROQ_QUAD_JPEG = 0x1012,
    ROQ_QUAD_HANG = 0x1013,
    ROQ_SOUND_MONO = 0x1020,
    ROQ_SOUND_STEREO = 0x1021,
    ROQ_PACKET = 0x1030,
    ROQ_FILE = 0x1084
} roq_chunk_id_t;

/* NOT_FROM_ORIGINAL_SOURCE: typed view of four-byte RGBA pixels used only to
 * express the original byte-lane scaling loops in CIN_DrawCinematic. */
typedef struct roq_rgba_pixel_s {
    uint8_t rgba[ROQ_PIXEL_BYTES_RGBA32];
} roq_rgba_pixel_t;

#define CIN_LETTERBOX_HEIGHT_FRACTION 0.21875f /* 0x3e600000 = 7 / 32 */

enum {
    CIN_VIRTUAL_SCREEN_WIDTH = 640,
    CIN_VIRTUAL_SCREEN_HEIGHT = 480,
    CIN_LETTERBOX_SCREEN_Y = 105,
    CIN_LETTERBOX_SCREEN_HEIGHT = 270,
    CIN_COMMAND_NAME_ARGUMENT = 1,
    CIN_COMMAND_OPTION_ARGUMENT = 2,
    CIN_OPTION_HOLD = '1',
    CIN_OPTION_LOOP = '2',
    CIN_OPTION_LETTERBOX = '3',
    CIN_AUDIO_FADE_MSEC = 1
};

#define VQ2TO4(a, b, c, d) { \
    *c++ = a[0]; \
    *d++ = a[0]; \
    *d++ = a[0]; \
    *c++ = a[1]; \
    *d++ = a[1]; \
    *d++ = a[1]; \
    *c++ = b[0]; \
    *d++ = b[0]; \
    *d++ = b[0]; \
    *c++ = b[1]; \
    *d++ = b[1]; \
    *d++ = b[1]; \
    *d++ = a[0]; \
    *d++ = a[0]; \
    *d++ = a[1]; \
    *d++ = a[1]; \
    *d++ = b[0]; \
    *d++ = b[0]; \
    *d++ = b[1]; \
    *d++ = b[1]; \
    a += 2; b += 2; }
#define VQ2TO2(a, b, c, d) { \
    *c++ = *a; \
    *d++ = *a; \
    *d++ = *a; \
    *c++ = *b; \
    *d++ = *b; \
    *d++ = *b; \
    *d++ = *a; \
    *d++ = *a; \
    *d++ = *b; \
    *d++ = *b; \
    a++; b++; }

/* Source: CoDUOMP.exe 0x00405d10..0x00405d3d.
 * Name: exact same-module Mac symbol CIN_CloseAllVideos. */
void CIN_CloseAllVideos(void)
{
    int32_t handle;

    for (handle = 0; handle < MAX_VIDEO_HANDLES; ++handle) {
        if (cinTable[handle].fileName[0] != '\0')
            (void)CIN_StopCinematic(handle);
    }
}

/* Source: CoDUOMP.exe 0x00405d40..0x00405d6c.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol CIN_HandleForVideo. */
int32_t CIN_HandleForVideo(void)
{
    int32_t handle;

    for (handle = 0; handle < MAX_VIDEO_HANDLES; ++handle) {
        if (cinTable[handle].fileName[0] == '\0')
            return handle;
    }

    Com_Error(1, "\x15" "CIN_HandleForVideo: none free");
    return 0;
}

/* Source: CoDUOMP.exe 0x00405d70..0x00405ddb.
 * Name: exact same-module Mac symbol RllSetupTable. */
void RllSetupTable(void)
{
    int32_t z;

    for (z = 0; z < 128; z++) {
        cin.sqrTable[z] = (int16_t)(z * z);
        cin.sqrTable[z + 128] = (int16_t)(-cin.sqrTable[z]);
    }
}

/* Source: CoDUOMP.exe 0x00405de0..0x00405e1b.
 * Evidence: repaired function record.
 * Role name: the Windows-only mono-input/mono-output counterpart of the named
 * Mac RLL decoder variants. */
int32_t RllDecodeMonoToMono(const uint8_t *input, int16_t *output,
                            uint32_t sampleCount, char signedOutput,
                            uint16_t initialSample)
{
    uint32_t z;
    int16_t prev;

    if (signedOutput)
        prev = initialSample - 0x8000;
    else
        prev = initialSample;

    for (z = 0; z < sampleCount; z++)
        prev = output[z] = (int16_t)(prev + cin.sqrTable[input[z]]);
    return sampleCount;
}

/* Source: CoDUOMP.exe 0x00405e20..0x00405e5c.
 * Evidence: repaired function record.
 * Name: exact same-module Mac symbol RllDecodeMonoToStereo. Mac stores LittleShort(prev) (lhbrx, 0x10ea84);
 * the unit's LittleShort static is retail 0x00405d00. */
int32_t RllDecodeMonoToStereo(const uint8_t *input, int16_t *output,
                              uint32_t sampleCount, char signedOutput,
                              uint16_t initialSample)
{
    uint32_t z;
    int16_t prev;

    if (signedOutput)
        prev = initialSample - 0x8000;
    else
        prev = initialSample;

    for (z = 0; z < sampleCount; z++) {
        prev = (int16_t)(prev + cin.sqrTable[input[z]]);
        output[z * 2 + 0] = output[z * 2 + 1] = LittleShort(prev);
    }
    return sampleCount;
}

/* Source: CoDUOMP.exe 0x00405e60..0x00405ee1.
 * Name and argument order: same-module Mac symbol
 * RllDecodeStereoToStereo and PowerPC r3..r7 entry state. */
int32_t RllDecodeStereoToStereo(const uint8_t *input, int16_t *output,
                                uint32_t encodedByteCount,
                                char signedOutput,
                                uint16_t initialSamples)
{
    uint32_t z;
    const uint8_t *zz = input;
    int16_t prevL, prevR;

    if (signedOutput) {
        prevL = (initialSamples & 0xff00) - 0x8000;
        prevR = ((initialSamples & 0x00ff) << 8) - 0x8000;
    } else {
        prevL = initialSamples & 0xff00;
        prevR = (initialSamples & 0x00ff) << 8;
    }

    for (z = 0; z < encodedByteCount; z += 2) {
        prevL = (int16_t)(prevL + cin.sqrTable[*zz++]);
        prevR = (int16_t)(prevR + cin.sqrTable[*zz++]);
        output[z + 0] = LittleShort(prevL);
        output[z + 1] = LittleShort(prevR);
    }
    return encodedByteCount >> 1;
}

/* Source: CoDUOMP.exe 0x00405ef0..0x00405f89.
 * Role name: the Windows-only stereo-input/mono-output counterpart of the
 * named Mac RLL decoder variants. */
int32_t RllDecodeStereoToMono(const uint8_t *input, int16_t *output,
                              uint32_t sampleFrameCount,
                              char signedOutput,
                              uint16_t initialSamples)
{
    uint32_t z;
    int16_t prevL, prevR;

    if (signedOutput) {
        prevL = (initialSamples & 0xff00) - 0x8000;
        prevR = ((initialSamples & 0x00ff) << 8) - 0x8000;
    } else {
        prevL = initialSamples & 0xff00;
        prevR = (initialSamples & 0x00ff) << 8;
    }

    for (z = 0; z < sampleFrameCount; z++) {
        prevL = (int16_t)(prevL + cin.sqrTable[input[z * 2]]);
        prevR = (int16_t)(prevR + cin.sqrTable[input[z * 2 + 1]]);
        output[z] = (int16_t)((prevL + prevR) / 2);
    }
    return sampleFrameCount;
}

/* Source: CoDUOMP.exe 0x00405f90..0x00406062.
 * Name and argument roles: exact same-module Mac symbol move8_32 and its
 * PowerPC entry registers. Both images copy an 8-by-8 block between surfaces
 * having the same positive row stride. The original rounds that stride down
 * to an eight-byte boundary before copying. */
void move8_32(const uint32_t *source, uint32_t *destination, int32_t rowStrideBytes)
{
    const double *dsrc;
    double *ddst;
    int32_t dspl;

    dsrc = (const double *)source;
    ddst = (double *)destination;
    dspl = rowStrideBytes >> 3;

    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += dspl; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += dspl; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += dspl; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += dspl; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += dspl; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += dspl; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += dspl; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
}

/* Source: CoDUOMP.exe 0x00406070..0x004060af.
 * Evidence: repaired function record.
 * Name and argument roles: exact same-module Mac symbol move4_32 and its
 * PowerPC entry registers. */
void move4_32(const uint32_t *source, uint32_t *destination, int32_t rowStrideBytes)
{
    const double *dsrc;
    double *ddst;
    int32_t dspl;

    dsrc = (const double *)source;
    ddst = (double *)destination;
    dspl = rowStrideBytes >> 3;

    ddst[0] = dsrc[0]; ddst[1] = dsrc[1];
    dsrc += dspl; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1];
    dsrc += dspl; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1];
    dsrc += dspl; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1];
}

/* Source: CoDUOMP.exe 0x004060b0..0x004061a4.
 * Name and argument roles: exact same-module Mac symbol blit8_32 and its
 * PowerPC entry registers. The input block is tightly packed; only the output
 * uses the aligned surface row stride. */
void blit8_32(const uint32_t *source, uint32_t *destination, int32_t rowStrideBytes)
{
    const double *dsrc;
    double *ddst;
    int32_t dspl;

    dsrc = (const double *)source;
    ddst = (double *)destination;
    dspl = rowStrideBytes >> 3;

    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += 4; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += 4; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += 4; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += 4; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += 4; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += 4; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
    dsrc += 4; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1]; ddst[2] = dsrc[2]; ddst[3] = dsrc[3];
}

/* Source: CoDUOMP.exe 0x004061b0..0x004061f6.
 * Evidence: repaired function record.
 * Name and argument roles: exact same-module Mac symbol blit4_32 and its
 * PowerPC entry registers. */
void blit4_32(const uint32_t *source, uint32_t *destination, int32_t rowStrideBytes)
{
    const double *dsrc;
    double *ddst;
    int32_t dspl;

    dsrc = (const double *)source;
    ddst = (double *)destination;
    dspl = rowStrideBytes >> 3;

    ddst[0] = dsrc[0]; ddst[1] = dsrc[1];
    dsrc += 2; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1];
    dsrc += 2; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1];
    dsrc += 2; ddst += dspl;
    ddst[0] = dsrc[0]; ddst[1] = dsrc[1];
}

/* Source: CoDUOMP.exe 0x00406200..0x0040620d.
 * Evidence: repaired function record.
 * Name and argument roles: exact same-module Mac symbol blit2_32 and its
 * PowerPC entry registers. */
void blit2_32(const uint32_t *source, uint32_t *destination, int32_t rowStrideBytes)
{
    const double *dsrc;
    double *ddst;
    int32_t dspl;

    dsrc = (const double *)source;
    ddst = (double *)destination;
    dspl = rowStrideBytes >> 3;

    ddst[0] = dsrc[0];
    ddst[dspl] = dsrc[1];
}

/* Source: CoDUOMP.exe 0x00406210..0x00406481.
 * Name and argument order: exact same-module Mac symbol blitVQQuad32fs and
 * its PowerPC entry registers. Each little-endian command word supplies eight
 * two-bit commands from its most-significant end. A top-level subdivide command
 * consumes four child entries from the terminated quad-destination list. */
void blitVQQuad32fs(uint32_t *const *status, const uint8_t *data)
{
    unsigned short newd, celdata, code;
    unsigned int index, i;
    int spl;

    newd = 0;
    celdata = 0;
    index = 0;

    spl = cinTable[currentCinematicHandle].samplesPerLine;

    do {
        if (!newd) {
            newd = 7;
            celdata = data[0] + data[1] * 256;
            data += 2;
        } else {
            newd--;
        }

        code = (unsigned short)(celdata & ROQ_VQ_SUBDIVIDE);
        celdata <<= 2;

        switch (code) {
        case ROQ_VQ_VECTOR:
            blit8_32(&vq8.normalRgba32[*data][0][0], status[index], spl);
            data++;
            index += 5;
            break;
        case ROQ_VQ_SUBDIVIDE:
            index++;
            for (i = 0; i < 4; i++) {
                if (!newd) {
                    newd = 7;
                    celdata = data[0] + data[1] * 256;
                    data += 2;
                } else {
                    newd--;
                }

                code = (unsigned short)(celdata & ROQ_VQ_SUBDIVIDE);
                celdata <<= 2;

                switch (code) {
                case ROQ_VQ_VECTOR:
                    blit4_32(&vq4.normalRgba32[*data][0][0], status[index], spl);
                    data++;
                    break;
                case ROQ_VQ_SUBDIVIDE:
                    blit2_32(&vq2.normalRgba32[*data][0][0], status[index], spl);
                    data++;
                    blit2_32(&vq2.normalRgba32[*data][0][0], status[index] + 2, spl);
                    data++;
                    blit2_32(&vq2.normalRgba32[*data][0][0],
                             (uint32_t *)((uint8_t *)status[index] + spl * 2), spl);
                    data++;
                    blit2_32(&vq2.normalRgba32[*data][0][0],
                             (uint32_t *)((uint8_t *)status[index] + spl * 2 + 8), spl);
                    data++;
                    break;
                case ROQ_VQ_MOTION:
                    move4_32((const uint32_t *)((const uint8_t *)status[index] + cin.mcomp[*data]),
                             status[index], spl);
                    data++;
                    break;
                }
                index++;
            }
            break;
        case ROQ_VQ_MOTION:
            move8_32((const uint32_t *)((const uint8_t *)status[index] + cin.mcomp[*data]),
                     status[index], spl);
            data++;
            index += 5;
            break;
        case ROQ_VQ_SKIP:
            index += 5;
            break;
        }
    } while (status[index] != NULL);
}

/* Source: CoDUOMP.exe 0x00406490..0x0040652e.
 * Name: exact same-module Mac symbol ROQ_GenYUVTables. The four decimal
 * coefficients reproduce the exact float bit patterns stored by the Windows
 * image; their roles are the U/V contributions to blue, red, and green. */
void ROQ_GenYUVTables(void)
{
    /* Q3's (1.772/2)*64+0.5 etc., folded to these float bit patterns. */
    const float t_ub = 57.203998565673828125f;    /* 0x4264d0e5 */
    const float t_vr = 45.3639984130859375f;      /* 0x423574bc */
    const float t_ug = 11.5124797821044921875f;   /* 0x4138331e */
    const float t_vg = 23.3524799346923828125f;   /* 0x41bad1e1 */
    int32_t i;

    for (i = 0; i < 256; i++) {
        const float x = (float)(2 * i - 255);

        ROQ_UB_tab[i] = (int32_t)((t_ub * x) + (1 << 5));
        ROQ_VR_tab[i] = (int32_t)((t_vr * x) + (1 << 5));
        ROQ_UG_tab[i] = (int32_t)((-t_ug * x));
        ROQ_VG_tab[i] = (int32_t)((-t_vg * x) + (1 << 5));
        ROQ_YY_tab[i] = (i << 6) | (i >> 2);
    }
}

/* Source: CoDUOMP.exe 0x00406530..0x004065a2.
 * Name and y/u/v argument order: exact same-module Mac symbol yuv_to_rgb and
 * its PowerPC entry registers. Returns a packed RGB565 pixel. */
uint16_t yuv_to_rgb(int32_t y, int32_t u, int32_t v)
{
    int32_t red = (ROQ_YY_tab[y] + ROQ_VR_tab[v]) >> 9;
    int32_t green =
        (ROQ_YY_tab[y] + ROQ_UG_tab[u] + ROQ_VG_tab[v]) >> 8;
    int32_t blue = (ROQ_YY_tab[y] + ROQ_UB_tab[u]) >> 9;

    if (red < 0)
        red = 0;
    if (green < 0)
        green = 0;
    if (blue < 0)
        blue = 0;
    if (red > 31)
        red = 31;
    if (green > 63)
        green = 63;
    if (blue > 31)
        blue = 31;

    return (uint16_t)((red << 11) + (green << 5) + blue);
}

/* Source: CoDUOMP.exe 0x004065b0..0x0040662f.
 * Role name: Windows 32-bit-pixel counterpart of yuv_to_rgb. The returned
 * 0xffBBGGRR word yields RGBA byte order in little-endian destination memory. */
uint32_t yuv_to_rgba32(int32_t y, int32_t u, int32_t v)
{
    int32_t red = (ROQ_YY_tab[y] + ROQ_VR_tab[v]) >> 6;
    int32_t green =
        (ROQ_YY_tab[y] + ROQ_UG_tab[u] + ROQ_VG_tab[v]) >> 6;
    int32_t blue = (ROQ_YY_tab[y] + ROQ_UB_tab[u]) >> 6;

    if (red < 0)
        red = 0;
    if (green < 0)
        green = 0;
    if (blue < 0)
        blue = 0;
    if (red > 255)
        red = 255;
    if (green > 255)
        green = 255;
    if (blue > 255)
        blue = 255;

    return UINT32_C(0xff000000) |
           ((uint32_t)blue << 16) |
           ((uint32_t)green << 8) |
           (uint32_t)red;
}

/* Source: CoDUOMP.exe 0x00406630..0x004074c8.
 * Name: exact same-module Mac symbol decodeCodeBook. Quake III shape: nine
 * paths for normal, smoothed double-height and quarter-screen geometry with
 * 2-, 4- and 1-byte pixels (retail tests the pixel sizes in that order, and
 * 2, 1, 4 for the quarter-screen geometry). */
void decodeCodeBook(const uint8_t *input, uint16_t roq_flags)
{
    long i, j, two, four;
    unsigned short *aptr, *bptr, *cptr, *dptr;
    long y0, y1, y2, y3, cr, cb;
    uint8_t *bbptr, *baptr, *bcptr, *bdptr;
    unsigned int *iaptr, *ibptr, *icptr, *idptr;

    if (!roq_flags) {
        two = four = 256;
    } else {
        two = roq_flags >> 8;
        if (!two)
            two = 256;
        four = roq_flags & 0xff;
    }

    four *= 2;

    bptr = (unsigned short *)vq2.bytes;

    if (!cinTable[currentCinematicHandle].half) {
        if (!cinTable[currentCinematicHandle].smoothedDouble) {
            //
            // normal height
            //
            if (cinTable[currentCinematicHandle].samplesPerPixel == 2) {
                for (i = 0; i < two; i++) {
                    y0 = (long)*input++;
                    y1 = (long)*input++;
                    y2 = (long)*input++;
                    y3 = (long)*input++;
                    cr = (long)*input++;
                    cb = (long)*input++;
                    *bptr++ = yuv_to_rgb(y0, cr, cb);
                    *bptr++ = yuv_to_rgb(y1, cr, cb);
                    *bptr++ = yuv_to_rgb(y2, cr, cb);
                    *bptr++ = yuv_to_rgb(y3, cr, cb);
                }

                cptr = (unsigned short *)vq4.bytes;
                dptr = (unsigned short *)vq8.bytes;

                for (i = 0; i < four; i++) {
                    aptr = (unsigned short *)vq2.bytes + (*input++) * 4;
                    bptr = (unsigned short *)vq2.bytes + (*input++) * 4;
                    for (j = 0; j < 2; j++)
                        VQ2TO4(aptr, bptr, cptr, dptr);
                }
            } else if (cinTable[currentCinematicHandle].samplesPerPixel == 4) {
                ibptr = (unsigned int *)bptr;
                for (i = 0; i < two; i++) {
                    y0 = (long)*input++;
                    y1 = (long)*input++;
                    y2 = (long)*input++;
                    y3 = (long)*input++;
                    cr = (long)*input++;
                    cb = (long)*input++;
                    *ibptr++ = yuv_to_rgba32(y0, cr, cb);
                    *ibptr++ = yuv_to_rgba32(y1, cr, cb);
                    *ibptr++ = yuv_to_rgba32(y2, cr, cb);
                    *ibptr++ = yuv_to_rgba32(y3, cr, cb);
                }

                icptr = (unsigned int *)vq4.bytes;
                idptr = (unsigned int *)vq8.bytes;

                for (i = 0; i < four; i++) {
                    iaptr = (unsigned int *)vq2.bytes + (*input++) * 4;
                    ibptr = (unsigned int *)vq2.bytes + (*input++) * 4;
                    for (j = 0; j < 2; j++)
                        VQ2TO4(iaptr, ibptr, icptr, idptr);
                }
            } else if (cinTable[currentCinematicHandle].samplesPerPixel == 1) {
                bbptr = (uint8_t *)bptr;
                for (i = 0; i < two; i++) {
                    *bbptr++ = cinTable[currentCinematicHandle].lumaTable[*input++];
                    *bbptr++ = cinTable[currentCinematicHandle].lumaTable[*input++];
                    *bbptr++ = cinTable[currentCinematicHandle].lumaTable[*input++];
                    *bbptr++ = cinTable[currentCinematicHandle].lumaTable[*input];
                    input += 3;
                }

                bcptr = vq4.bytes;
                bdptr = vq8.bytes;

                for (i = 0; i < four; i++) {
                    baptr = vq2.bytes + (*input++) * 4;
                    bbptr = vq2.bytes + (*input++) * 4;
                    for (j = 0; j < 2; j++)
                        VQ2TO4(baptr, bbptr, bcptr, bdptr);
                }
            }
        } else {
            //
            // double height, smoothed
            //
            if (cinTable[currentCinematicHandle].samplesPerPixel == 2) {
                for (i = 0; i < two; i++) {
                    y0 = (long)*input++;
                    y1 = (long)*input++;
                    y2 = (long)*input++;
                    y3 = (long)*input++;
                    cr = (long)*input++;
                    cb = (long)*input++;
                    *bptr++ = yuv_to_rgb(y0, cr, cb);
                    *bptr++ = yuv_to_rgb(y1, cr, cb);
                    *bptr++ = yuv_to_rgb(((y0 * 3) + y2) / 4, cr, cb);
                    *bptr++ = yuv_to_rgb(((y1 * 3) + y3) / 4, cr, cb);
                    *bptr++ = yuv_to_rgb((y0 + (y2 * 3)) / 4, cr, cb);
                    *bptr++ = yuv_to_rgb((y1 + (y3 * 3)) / 4, cr, cb);
                    *bptr++ = yuv_to_rgb(y2, cr, cb);
                    *bptr++ = yuv_to_rgb(y3, cr, cb);
                }

                cptr = (unsigned short *)vq4.bytes;
                dptr = (unsigned short *)vq8.bytes;

                for (i = 0; i < four; i++) {
                    aptr = (unsigned short *)vq2.bytes + (*input++) * 8;
                    bptr = (unsigned short *)vq2.bytes + (*input++) * 8;
                    for (j = 0; j < 2; j++) {
                        VQ2TO4(aptr, bptr, cptr, dptr);
                        VQ2TO4(aptr, bptr, cptr, dptr);
                    }
                }
            } else if (cinTable[currentCinematicHandle].samplesPerPixel == 4) {
                ibptr = (unsigned int *)bptr;
                for (i = 0; i < two; i++) {
                    y0 = (long)*input++;
                    y1 = (long)*input++;
                    y2 = (long)*input++;
                    y3 = (long)*input++;
                    cr = (long)*input++;
                    cb = (long)*input++;
                    *ibptr++ = yuv_to_rgba32(y0, cr, cb);
                    *ibptr++ = yuv_to_rgba32(y1, cr, cb);
                    *ibptr++ = yuv_to_rgba32(((y0 * 3) + y2) / 4, cr, cb);
                    *ibptr++ = yuv_to_rgba32(((y1 * 3) + y3) / 4, cr, cb);
                    *ibptr++ = yuv_to_rgba32((y0 + (y2 * 3)) / 4, cr, cb);
                    *ibptr++ = yuv_to_rgba32((y1 + (y3 * 3)) / 4, cr, cb);
                    *ibptr++ = yuv_to_rgba32(y2, cr, cb);
                    *ibptr++ = yuv_to_rgba32(y3, cr, cb);
                }

                icptr = (unsigned int *)vq4.bytes;
                idptr = (unsigned int *)vq8.bytes;

                for (i = 0; i < four; i++) {
                    iaptr = (unsigned int *)vq2.bytes + (*input++) * 8;
                    ibptr = (unsigned int *)vq2.bytes + (*input++) * 8;
                    for (j = 0; j < 2; j++) {
                        VQ2TO4(iaptr, ibptr, icptr, idptr);
                        VQ2TO4(iaptr, ibptr, icptr, idptr);
                    }
                }
            } else if (cinTable[currentCinematicHandle].samplesPerPixel == 1) {
                bbptr = (uint8_t *)bptr;
                for (i = 0; i < two; i++) {
                    y0 = (long)*input++;
                    y1 = (long)*input++;
                    y2 = (long)*input++;
                    y3 = (long)*input;
                    input += 3;
                    *bbptr++ = cinTable[currentCinematicHandle].lumaTable[y0];
                    *bbptr++ = cinTable[currentCinematicHandle].lumaTable[y1];
                    *bbptr++ = cinTable[currentCinematicHandle].lumaTable[((y0 * 3) + y2) / 4];
                    *bbptr++ = cinTable[currentCinematicHandle].lumaTable[((y1 * 3) + y3) / 4];
                    *bbptr++ = cinTable[currentCinematicHandle].lumaTable[(y0 + (y2 * 3)) / 4];
                    *bbptr++ = cinTable[currentCinematicHandle].lumaTable[(y1 + (y3 * 3)) / 4];
                    *bbptr++ = cinTable[currentCinematicHandle].lumaTable[y2];
                    *bbptr++ = cinTable[currentCinematicHandle].lumaTable[y3];
                }

                bcptr = vq4.bytes;
                bdptr = vq8.bytes;

                for (i = 0; i < four; i++) {
                    baptr = vq2.bytes + (*input++) * 8;
                    bbptr = vq2.bytes + (*input++) * 8;
                    for (j = 0; j < 2; j++) {
                        VQ2TO4(baptr, bbptr, bcptr, bdptr);
                        VQ2TO4(baptr, bbptr, bcptr, bdptr);
                    }
                }
            }
        }
    } else {
        //
        // 1/4 screen
        //
        if (cinTable[currentCinematicHandle].samplesPerPixel == 2) {
            for (i = 0; i < two; i++) {
                y0 = (long)*input;
                input += 2;
                y2 = (long)*input;
                input += 2;
                cr = (long)*input++;
                cb = (long)*input++;
                *bptr++ = yuv_to_rgb(y0, cr, cb);
                *bptr++ = yuv_to_rgb(y2, cr, cb);
            }

            cptr = (unsigned short *)vq4.bytes;
            dptr = (unsigned short *)vq8.bytes;

            for (i = 0; i < four; i++) {
                aptr = (unsigned short *)vq2.bytes + (*input++) * 2;
                bptr = (unsigned short *)vq2.bytes + (*input++) * 2;
                for (j = 0; j < 2; j++)
                    VQ2TO2(aptr, bptr, cptr, dptr);
            }
        } else if (cinTable[currentCinematicHandle].samplesPerPixel == 1) {
            bbptr = (uint8_t *)bptr;

            for (i = 0; i < two; i++) {
                *bbptr++ = cinTable[currentCinematicHandle].lumaTable[*input];
                input += 2;
                *bbptr++ = cinTable[currentCinematicHandle].lumaTable[*input];
                input += 4;
            }

            bcptr = vq4.bytes;
            bdptr = vq8.bytes;

            for (i = 0; i < four; i++) {
                baptr = vq2.bytes + (*input++) * 2;
                bbptr = vq2.bytes + (*input++) * 2;
                for (j = 0; j < 2; j++)
                    VQ2TO2(baptr, bbptr, bcptr, bdptr);
            }
        } else if (cinTable[currentCinematicHandle].samplesPerPixel == 4) {
            ibptr = (unsigned int *)bptr;
            for (i = 0; i < two; i++) {
                y0 = (long)*input;
                input += 2;
                y2 = (long)*input;
                input += 2;
                cr = (long)*input++;
                cb = (long)*input++;
                *ibptr++ = yuv_to_rgba32(y0, cr, cb);
                *ibptr++ = yuv_to_rgba32(y2, cr, cb);
            }

            icptr = (unsigned int *)vq4.bytes;
            idptr = (unsigned int *)vq8.bytes;

            for (i = 0; i < four; i++) {
                iaptr = (unsigned int *)vq2.bytes + (*input++) * 2;
                ibptr = (unsigned int *)vq2.bytes + (*input++) * 2;
                for (j = 0; j < 2; j++)
                    VQ2TO2(iaptr, ibptr, icptr, idptr);
            }
        }
    }
}

/* Source: CoDUOMP.exe 0x004074d0..0x004075cf.
 * Name and arguments: exact same-module Mac symbol recurseQuad and its
 * PowerPC entry registers. The root 16-by-16 tile is structural; stored
 * destinations are its 8-by-8 children and their 4-by-4 children. */
void recurseQuad(int32_t startX, int32_t startY, int32_t quadSize,
                 int32_t xOffset, int32_t yOffset)
{
    uint8_t *scroff;
    int32_t bigx, bigy, lowx, lowy, useY;
    int32_t offset;

    offset = cinTable[currentCinematicHandle].frameSize;

    lowx = lowy = 0;
    bigx = cinTable[currentCinematicHandle].roqWidth;
    bigy = cinTable[currentCinematicHandle].roqHeight;

    if (bigx > cinTable[currentCinematicHandle].width)
        bigx = cinTable[currentCinematicHandle].width;
    if (bigy > cinTable[currentCinematicHandle].height)
        bigy = cinTable[currentCinematicHandle].height;

    if (startX >= lowx && startX + quadSize <= bigx && startY + quadSize <= bigy && startY >= lowy &&
        quadSize <= ROQ_MAX_STORED_QUAD_SIZE) {
        useY = startY;
        scroff = cin.linbuf +
                 (useY + ((cinTable[currentCinematicHandle].height - bigy) >> 1) + yOffset) *
                     cinTable[currentCinematicHandle].samplesPerLine +
                 (startX + xOffset) * cinTable[currentCinematicHandle].samplesPerPixel;
        cin.qStatus[0][cinTable[currentCinematicHandle].quadCount] = (uint32_t *)scroff;
        cin.qStatus[1][cinTable[currentCinematicHandle].quadCount++] =
            (uint32_t *)(scroff + offset);
    }

    if (quadSize != ROQ_MIN_QUAD_SIZE) {
        quadSize >>= 1;
        recurseQuad(startX, startY, quadSize, xOffset, yOffset);
        recurseQuad(startX + quadSize, startY, quadSize, xOffset, yOffset);
        recurseQuad(startX, startY + quadSize, quadSize, xOffset, yOffset);
        recurseQuad(startX + quadSize, startY + quadSize, quadSize, xOffset, yOffset);
    }
}

/* Source: CoDUOMP.exe 0x004075d0..0x004076d7.
 * Name and arguments: exact same-module Mac symbol setupQuad and its PowerPC
 * entry registers. Sixty-four null entries terminate and guard each rebuilt
 * list exactly as in the executable. */
void setupQuad(int32_t xOffset, int32_t yOffset)
{
    int32_t numQuadCels, i, x, y;
    uint32_t *temp;

    if (xOffset == cin.oldXOff && yOffset == cin.oldYOff &&
        cinTable[currentCinematicHandle].roqHeight == cin.oldysize &&
        cinTable[currentCinematicHandle].roqWidth == cin.oldxsize) {
        return;
    }

    cin.oldXOff = xOffset;
    cin.oldYOff = yOffset;
    cin.oldysize = cinTable[currentCinematicHandle].roqHeight;
    cin.oldxsize = cinTable[currentCinematicHandle].roqWidth;

    numQuadCels = (cinTable[currentCinematicHandle].roqWidth * cinTable[currentCinematicHandle].roqHeight) / 16;
    numQuadCels += numQuadCels / 4;
    numQuadCels += ROQ_QUAD_TERMINATOR_COUNT; /* for overflow */

    cinTable[currentCinematicHandle].quadCount = 0;

    for (y = 0; y < (int32_t)cinTable[currentCinematicHandle].roqHeight; y += ROQ_ROOT_QUAD_SIZE)
        for (x = 0; x < (int32_t)cinTable[currentCinematicHandle].roqWidth; x += ROQ_ROOT_QUAD_SIZE)
            recurseQuad(x, y, ROQ_ROOT_QUAD_SIZE, xOffset, yOffset);

    temp = NULL;

    for (i = numQuadCels - ROQ_QUAD_TERMINATOR_COUNT; i < numQuadCels; i++) {
        cin.qStatus[0][i] = temp; /* eoq */
        cin.qStatus[1][i] = temp; /* eoq */
    }
}

/* Source: CoDUOMP.exe 0x004076e0..0x0040781a.
 * Name and data layout: exact same-module Mac symbol readQuadInfo. The eight
 * input bytes are four little-endian RoQ stream dimensions/limits. */
void readQuadInfo(const uint8_t *qData)
{
    if (currentCinematicHandle < 0)
        return;

    cinTable[currentCinematicHandle].roqWidth = qData[0] + qData[1] * 256;
    cinTable[currentCinematicHandle].roqHeight = qData[2] + qData[3] * 256;
    cinTable[currentCinematicHandle].roqMaxSize = qData[4] + qData[5] * 256;
    cinTable[currentCinematicHandle].roqMinSize = qData[6] + qData[7] * 256;

    cinTable[currentCinematicHandle].height = cinTable[currentCinematicHandle].roqHeight;
    cinTable[currentCinematicHandle].width = cinTable[currentCinematicHandle].roqWidth;

    cinTable[currentCinematicHandle].samplesPerLine =
        cinTable[currentCinematicHandle].width * cinTable[currentCinematicHandle].samplesPerPixel;
    cinTable[currentCinematicHandle].frameSize =
        cinTable[currentCinematicHandle].height * cinTable[currentCinematicHandle].samplesPerLine;

    cinTable[currentCinematicHandle].half = qfalse;
    cinTable[currentCinematicHandle].smoothedDouble = qfalse;

    cinTable[currentCinematicHandle].frameBlitters[0] = cinTable[currentCinematicHandle].configuredFrameBlitters[0];
    cinTable[currentCinematicHandle].frameBlitters[1] = cinTable[currentCinematicHandle].configuredFrameBlitters[1];

    cinTable[currentCinematicHandle].frameOffsets[0] = cinTable[currentCinematicHandle].frameSize;
    cinTable[currentCinematicHandle].frameOffsets[1] = -cinTable[currentCinematicHandle].frameSize;

    cinTable[currentCinematicHandle].displayWidth = cinTable[currentCinematicHandle].width;
    cinTable[currentCinematicHandle].displayHeight = cinTable[currentCinematicHandle].height;

    /* rage pro is very slow at 512 wide textures, voodoo can't do it at all */
    if (glConfig.maxTextureSize <= ROQ_LEGACY_MAX_DIMENSION) {
        if (cinTable[currentCinematicHandle].displayWidth > ROQ_LEGACY_MAX_DIMENSION)
            cinTable[currentCinematicHandle].displayWidth = ROQ_LEGACY_MAX_DIMENSION;
        if (cinTable[currentCinematicHandle].displayHeight > ROQ_LEGACY_MAX_DIMENSION)
            cinTable[currentCinematicHandle].displayHeight = ROQ_LEGACY_MAX_DIMENSION;
        if (cinTable[currentCinematicHandle].width != ROQ_LEGACY_MAX_DIMENSION ||
            cinTable[currentCinematicHandle].height != ROQ_LEGACY_MAX_DIMENSION) {
            Com_Printf("HACK: approxmimating cinematic for Rage Pro or Voodoo\n");
        }
    }
}

/* Source: CoDUOMP.exe 0x00407820..0x004078ca.
 * Name and argument order: exact same-module Mac symbol RoQPrepMcomp and its
 * PowerPC entry registers. Motion entries remain signed byte displacements,
 * because blitVQQuad32fs applies them to decoded-frame addresses. */
void RoQPrepMcomp(int32_t xOffset, int32_t yOffset)
{
    int32_t i, j, x, y, temp, temp2;

    /* Retail 0x00407823 indexes cinTable[currentCinematicHandle] directly
     * for every field. */
    i = cinTable[currentCinematicHandle].samplesPerLine;
    j = cinTable[currentCinematicHandle].samplesPerPixel;
    if (cinTable[currentCinematicHandle].roqWidth == cinTable[currentCinematicHandle].roqHeight * 4 &&
        !cinTable[currentCinematicHandle].half) {
        j = j + j;
        i = i + i;
    }

    for (y = 0; y < ROQ_MOTION_DIMENSION; y++) {
        temp2 = (y + yOffset - 8) * i;
        for (x = 0; x < ROQ_MOTION_DIMENSION; x++) {
            temp = (x + xOffset - 8) * j;
            cin.mcomp[x * ROQ_MOTION_DIMENSION + y] = cinTable[currentCinematicHandle].motionBaseOffset - (temp2 + temp);
        }
    }
}

/* Source: CoDUOMP.exe 0x004078d0..0x00407904, recovered from an exporter
 * function-boundary gap.
 * Name: exact same-module Mac symbol initRoQ. The Windows optimizer also
 * emits this initialization inline in CIN_PlayCinematic. */
void initRoQ(void)
{
    if (currentCinematicHandle < 0)
        return;

    cinTable[currentCinematicHandle].configuredFrameBlitters[0] = blitVQQuad32fs;
    cinTable[currentCinematicHandle].configuredFrameBlitters[1] = blitVQQuad32fs;
    cinTable[currentCinematicHandle].samplesPerPixel = ROQ_PIXEL_BYTES_RGBA32;
    ROQ_GenYUVTables();
    RllSetupTable();
}

/* Source: CoDUOMP.exe 0x00407910..0x00407998.
 * Name: exact same-module Mac symbol RoQReset. The original closes and reopens
 * the same file, reloads its 16-byte header, reinitializes stream state, and
 * returns the cinematic to playing status. */
void RoQReset(void)
{
    if (currentCinematicHandle < 0)
        return;

    /* Quake 3 form, Mac call set (Sys_EndStreamedFile, Sys_BeginStreamedFile, Sys_StreamedRead). */
    Sys_EndStreamedFile(cinTable[currentCinematicHandle].fileHandle);
    FS_FCloseFile(cinTable[currentCinematicHandle].fileHandle);
    cinTable[currentCinematicHandle].fileHandle = 0;
    fs_fileAccess = 1;
    FS_FOpenFileRead(cinTable[currentCinematicHandle].fileName, &cinTable[currentCinematicHandle].fileHandle, qtrue);
    Sys_BeginStreamedFile(cinTable[currentCinematicHandle].fileHandle, ROQ_STREAM_READ_AHEAD_BYTES);
    Sys_StreamedRead(cin.file, ROQ_FILE_HEADER_BYTES, SYS_STREAMED_READ_ONE_RECORD, cinTable[currentCinematicHandle].fileHandle);
    RoQ_init();
    cinTable[currentCinematicHandle].status = FMV_LOOPED;
}

/* Source: CoDUOMP.exe 0x004079a0..0x00407e88.
 * Name and chunk IDs: exact same-module Mac symbol RoQInterrupt and the RoQ
 * dispatch table at PE 0x00407e8c. The Windows mono-audio path deliberately
 * retains its observed mono channel count despite decoding duplicated output. */
void RoQInterrupt(void)
{
    uint8_t *chunkData;
    int16_t audioSamples[ROQ_FILE_BUFFER_BYTES / sizeof(int16_t)];
    int32_t sampleFrames;

    if (currentCinematicHandle < 0)
        return;

    /* Retail reads the next chunk without checking the read count or the
     * chunk size against the 64-KiB staging buffer. */
    Sys_StreamedRead(cin.file, cinTable[currentCinematicHandle].chunkSize + ROQ_CHUNK_HEADER_BYTES, SYS_STREAMED_READ_ONE_RECORD, cinTable[currentCinematicHandle].fileHandle);
    if (cinTable[currentCinematicHandle].fileOffset >= cinTable[currentCinematicHandle].fileSize) {
        if (cinTable[currentCinematicHandle].holdAtEnd == qfalse) {
            if (cinTable[currentCinematicHandle].looping) {
                RoQReset();
            } else {
                cinTable[currentCinematicHandle].status = FMV_EOF;
            }
        } else {
            cinTable[currentCinematicHandle].status = FMV_IDLE;
        }
        return;
    }

    chunkData = cin.file;

redump:
    switch (cinTable[currentCinematicHandle].chunkId) {
    case ROQ_QUAD_VQ:
        if ((cinTable[currentCinematicHandle].frameNumber & 1)) {
            cinTable[currentCinematicHandle].motionBaseOffset = cinTable[currentCinematicHandle].frameOffsets[1];
            RoQPrepMcomp(cinTable[currentCinematicHandle].motionXOffset, cinTable[currentCinematicHandle].motionYOffset);
            cinTable[currentCinematicHandle].frameBlitters[1](cin.qStatus[1], chunkData);
            cinTable[currentCinematicHandle].decodedFrame = cin.linbuf + cinTable[currentCinematicHandle].frameSize;
        } else {
            cinTable[currentCinematicHandle].motionBaseOffset = cinTable[currentCinematicHandle].frameOffsets[0];
            RoQPrepMcomp(cinTable[currentCinematicHandle].motionXOffset, cinTable[currentCinematicHandle].motionYOffset);
            cinTable[currentCinematicHandle].frameBlitters[0](cin.qStatus[0], chunkData);
            cinTable[currentCinematicHandle].decodedFrame = cin.linbuf;
        }
        if (cinTable[currentCinematicHandle].frameNumber == 0) {
            Com_Memcpy(cin.linbuf + cinTable[currentCinematicHandle].frameSize, cin.linbuf,
                       cinTable[currentCinematicHandle].samplesPerLine * cinTable[currentCinematicHandle].roqHeight);
        }
        cinTable[currentCinematicHandle].frameNumber++;
        cinTable[currentCinematicHandle].dirty = qtrue;
        break;
    case ROQ_CODEBOOK:
        decodeCodeBook(chunkData, (uint16_t)cinTable[currentCinematicHandle].chunkArgument);
        break;
    case ROQ_SOUND_MONO:
        if (!cinTable[currentCinematicHandle].silent) {
            sampleFrames = RllDecodeMonoToStereo(chunkData, audioSamples, cinTable[currentCinematicHandle].chunkSize, qfalse,
                                                 (uint16_t)cinTable[currentCinematicHandle].chunkArgument);
            MSS_RawSamples(sampleFrames, ROQ_AUDIO_SAMPLE_RATE, ROQ_AUDIO_SAMPLE_WIDTH_BYTES, ROQ_AUDIO_MONO_CHANNELS, audioSamples);
            cinTable[currentCinematicHandle].rawAudioActive = qtrue;
        }
        break;
    case ROQ_SOUND_STEREO:
        if (!cinTable[currentCinematicHandle].silent) {
            sampleFrames = RllDecodeStereoToStereo(chunkData, audioSamples, cinTable[currentCinematicHandle].chunkSize, qfalse,
                                                   (uint16_t)cinTable[currentCinematicHandle].chunkArgument);
            MSS_RawSamples(sampleFrames, ROQ_AUDIO_SAMPLE_RATE, ROQ_AUDIO_SAMPLE_WIDTH_BYTES, ROQ_AUDIO_STEREO_CHANNELS, audioSamples);
            cinTable[currentCinematicHandle].rawAudioActive = qtrue;
        }
        break;
    case ROQ_QUAD_INFO:
        if (cinTable[currentCinematicHandle].frameNumber == -1) {
            readQuadInfo(chunkData);
            setupQuad(0, 0);
            cinTable[currentCinematicHandle].startTime = cinTable[currentCinematicHandle].currentTime =
                CL_ScaledMilliseconds() * com_timescale->value;
        }
        if (cinTable[currentCinematicHandle].frameNumber != 1)
            cinTable[currentCinematicHandle].frameNumber = 0;
        break;
    case ROQ_PACKET:
        cinTable[currentCinematicHandle].packetChunkCount = cinTable[currentCinematicHandle].chunkArgument;
        cinTable[currentCinematicHandle].chunkSize = 0;
        break;
    case ROQ_QUAD_HANG:
        cinTable[currentCinematicHandle].chunkSize = 0;
        break;
    case ROQ_QUAD_JPEG:
        break;
    default:
        cinTable[currentCinematicHandle].status = FMV_EOF;
        break;
    }

    if (cinTable[currentCinematicHandle].fileOffset >= cinTable[currentCinematicHandle].fileSize) {
        if (cinTable[currentCinematicHandle].holdAtEnd == qfalse) {
            if (cinTable[currentCinematicHandle].looping) {
                RoQReset();
            } else {
                cinTable[currentCinematicHandle].status = FMV_EOF;
            }
        } else {
            cinTable[currentCinematicHandle].status = FMV_IDLE;
        }
        return;
    }

    chunkData += cinTable[currentCinematicHandle].chunkSize;
    cinTable[currentCinematicHandle].chunkId = chunkData[0] + chunkData[1] * 256;
    cinTable[currentCinematicHandle].chunkSize = chunkData[2] + chunkData[3] * 256 + chunkData[4] * 65536;
    cinTable[currentCinematicHandle].chunkArgument = chunkData[6] + chunkData[7] * 256;
    cinTable[currentCinematicHandle].motionXOffset = (signed char)chunkData[7];
    cinTable[currentCinematicHandle].motionYOffset = (signed char)chunkData[6];

    if ((uint32_t)cinTable[currentCinematicHandle].chunkSize > ROQ_MAX_CHUNK_SIZE ||
        cinTable[currentCinematicHandle].chunkId == ROQ_FILE) {
        Com_DPrintf("roq_size>65536||roq_id==0x1084 (roq_size=%i,roq_id=%i)\n", cinTable[currentCinematicHandle].chunkSize,
                    cinTable[currentCinematicHandle].chunkId);
        cinTable[currentCinematicHandle].status = FMV_EOF;
        if (cinTable[currentCinematicHandle].looping) {
            RoQReset();
        }
        return;
    }
    if (cinTable[currentCinematicHandle].packetChunkCount && cinTable[currentCinematicHandle].status != FMV_EOF) {
        cinTable[currentCinematicHandle].packetChunkCount--;
        chunkData += ROQ_CHUNK_HEADER_BYTES;
        goto redump;
    }

    cinTable[currentCinematicHandle].fileOffset += cinTable[currentCinematicHandle].chunkSize + ROQ_CHUNK_HEADER_BYTES;
}

/* Source: CoDUOMP.exe 0x00407ee0..0x00407fe8.
 * Name and header layout: exact same-module Mac symbol RoQ_init. The Windows
 * build applies com_timescale twice, with an integer truncation after each
 * multiplication; this differs from the Mac build and is retained because the
 * Windows executable is the behavioral authority for this reconstruction. */
void RoQ_init(void)
{
    int32_t now;

    /* we need to use CL_ScaledMilliseconds because of the smp mode calls from the renderer */
    now = CL_ScaledMilliseconds() * com_timescale->value;
    /* Retail stores startTime then currentTime and rereads startTime for
     * lastTime (0x00407f45). */
    cinTable[currentCinematicHandle].startTime = now;
    cinTable[currentCinematicHandle].currentTime = now;
    cinTable[currentCinematicHandle].lastTime = cinTable[currentCinematicHandle].startTime;

    cinTable[currentCinematicHandle].fileOffset = 24;

    /* get frame rate */
    cinTable[currentCinematicHandle].frameRate = cin.file[6] + cin.file[7] * 256;
    if (!cinTable[currentCinematicHandle].frameRate)
        cinTable[currentCinematicHandle].frameRate = 30;

    cinTable[currentCinematicHandle].frameNumber = -1;
    cinTable[currentCinematicHandle].chunkId = cin.file[8] + cin.file[9] * 256;
    cinTable[currentCinematicHandle].chunkSize = cin.file[10] + cin.file[11] * 256 + cin.file[12] * 65536;
    cinTable[currentCinematicHandle].chunkArgument = cin.file[14] + cin.file[15] * 256;
}

/* Source: CoDUOMP.exe 0x00407ff0..0x004080ee.
 * Name: exact same-module Mac symbol RoQShutdown. The Mac call target proves
 * the conditional audio teardown is MSS_EndRawSamples. */
void RoQShutdown(void)
{
    const char *s;

    /* Retail returns before closing the file when no frame was decoded
     * (0x00407ffb); public stock deliberately closes it. */
    if (!cinTable[currentCinematicHandle].decodedFrame)
        return;
    if (cinTable[currentCinematicHandle].status == FMV_IDLE)
        return;

    Com_DPrintf("finished cinematic\n");
    cinTable[currentCinematicHandle].status = FMV_IDLE;

    if (cinTable[currentCinematicHandle].rawAudioActive)
        MSS_EndRawSamples();

    if (cinTable[currentCinematicHandle].fileHandle) {
        Sys_EndStreamedFile(cinTable[currentCinematicHandle].fileHandle);
        FS_FCloseFile(cinTable[currentCinematicHandle].fileHandle);
        cinTable[currentCinematicHandle].fileHandle = 0;
    }

    if (cinTable[currentCinematicHandle].alterGameState) {
        cls.state = CA_DISCONNECTED;
        /* Quake 3 form, Mac call set (Cvar_VariableString, va, Cbuf_ExecuteText, Cvar_Set); LTCG inlines both
         * helpers, leaving retail's Cvar_FindVar/Cbuf_AddText calls. The Cbuf_ExecuteText edge is what compiles
         * Com_SetRecommended a pass earlier, as retail's float pool needs. */
        s = Cvar_VariableString("nextmap");
        if (s[0]) {
            Cbuf_ExecuteText(EXEC_APPEND, va("%s\n", s));
            Cvar_Set("nextmap", "");
        }
        clientCinematicHandle = -1;
    }

    cinTable[currentCinematicHandle].fileName[0] = 0;
    currentCinematicHandle = -1;
}

/* Source: CoDUOMP.exe 0x004080f0..0x00408167.
 * Name and return type: exact same-module Mac symbol CIN_StopCinematic and
 * the shared FMV status enum. */
cinematic_status_t CIN_StopCinematic(int32_t handle)
{
    if (handle < 0 || handle >= MAX_VIDEO_HANDLES || cinTable[handle].status == FMV_EOF)
        return FMV_EOF;
    currentCinematicHandle = handle;

    Com_DPrintf("trFMV::stop(), closing %s\n", cinTable[currentCinematicHandle].fileName);

    /* Retail 0x0040812c: a record without a decoded frame is left open;
     * public stock deliberately continues to RoQShutdown. */
    if (!cinTable[currentCinematicHandle].decodedFrame)
        return FMV_EOF;

    if (cinTable[currentCinematicHandle].alterGameState) {
        if (cls.state != CA_CINEMATIC)
            return cinTable[currentCinematicHandle].status;
    }
    cinTable[currentCinematicHandle].status = FMV_EOF;
    RoQShutdown();

    return FMV_EOF;
}

/* Source: CoDUOMP.exe 0x00408170..0x004083b9.
 * Name and return type: exact same-module Mac symbol CIN_RunCinematic and the
 * shared FMV status enum. Frame arithmetic deliberately retains the original
 * 32-bit wrapping products before division. */
cinematic_status_t CIN_RunCinematic(int32_t handle)
{
    int start;
    int thisTime;
    int tfps;

    if (handle < 0 || handle >= MAX_VIDEO_HANDLES || cinTable[handle].status == FMV_EOF)
        return FMV_EOF;

    if (cin.currentHandle != handle) {
        currentCinematicHandle = handle;
        cin.currentHandle = currentCinematicHandle;
        cinTable[currentCinematicHandle].status = FMV_EOF;
        RoQReset();
    }

    if (cinTable[handle].playOnWalls < CIN_WALL_VIDEO_FINAL_UPLOAD)
        return cinTable[handle].status;

    currentCinematicHandle = handle;

    if (cinTable[currentCinematicHandle].alterGameState) {
        if (cls.state != CA_CINEMATIC)
            return cinTable[currentCinematicHandle].status;
    }

    if (cinTable[currentCinematicHandle].status == FMV_IDLE)
        return cinTable[currentCinematicHandle].status;

    thisTime = CL_ScaledMilliseconds();
    if (cinTable[currentCinematicHandle].shader && abs(thisTime - cinTable[currentCinematicHandle].currentTime) > 100)
        cinTable[currentCinematicHandle].startTime += thisTime - cinTable[currentCinematicHandle].currentTime;

    if (cinTable[currentCinematicHandle].rawAudioActive)
        tfps = cinTable[currentCinematicHandle].frameRate * MSS_RawSamplesTime() / 1000 + 1;
    else
        tfps = (thisTime - cinTable[currentCinematicHandle].startTime) * cinTable[currentCinematicHandle].frameRate / 1000;

    if (cinTable[currentCinematicHandle].targetFrame < tfps) {
        cinTable[currentCinematicHandle].targetFrame = tfps;
        cinTable[currentCinematicHandle].lastTime = thisTime;
    } else if ((thisTime - cinTable[currentCinematicHandle].lastTime) * cinTable[currentCinematicHandle].frameRate > 4000) {
        cinTable[currentCinematicHandle].status = FMV_EOF;
    }

    start = cinTable[currentCinematicHandle].startTime;
    while (cinTable[currentCinematicHandle].targetFrame != cinTable[currentCinematicHandle].frameNumber &&
           cinTable[currentCinematicHandle].status == FMV_PLAY) {
        RoQInterrupt();
        if (start != cinTable[currentCinematicHandle].startTime) {
            cinTable[currentCinematicHandle].targetFrame =
                (CL_ScaledMilliseconds() - cinTable[currentCinematicHandle].startTime) *
                cinTable[currentCinematicHandle].frameRate / 1000;
            start = cinTable[currentCinematicHandle].startTime;
        }
    }

    cinTable[currentCinematicHandle].currentTime = thisTime;

    if (cinTable[currentCinematicHandle].status == FMV_LOOPED)
        cinTable[currentCinematicHandle].status = FMV_PLAY;

    if (cinTable[currentCinematicHandle].status == FMV_EOF) {
        if (cinTable[currentCinematicHandle].looping)
            RoQReset();
        else
            RoQShutdown();
    }

    /* Retail reads the status after RoQShutdown has reset the current
     * handle to -1 (0x0040839d). */
    return cinTable[currentCinematicHandle].status;
}

/* Source: CoDUOMP.exe 0x004083c0..0x004087c7.
 * Name and public argument order: exact same-module Mac symbol
 * CIN_PlayCinematic. The original clears one contiguous i386 BSS interval
 * containing the separately typed RoQ work areas below; each maintained
 * object is cleared separately so native pointer width cannot alter ownership. */
int32_t CIN_PlayCinematic(const char *arg, int32_t x, int32_t y,
                          int32_t w, int32_t h, int32_t systemBits)
{
    unsigned short RoQID;
    char name[CINEMATIC_NAME_SIZE];
    int i;

    if (strstr(arg, "/") == NULL && strstr(arg, "\\") == NULL)
        Com_sprintf(name, sizeof(name), "video/%s", arg);
    else
        Com_sprintf(name, sizeof(name), "%s", arg);

    if (!(systemBits & CIN_SYSTEM)) {
        for (i = 0; i < MAX_VIDEO_HANDLES; i++) {
            if (!Q_stricmp(cinTable[i].fileName, name))
                return i;
        }
    }

    if ((systemBits & CIN_SYSTEM) && cls.state != CA_DISCONNECTED && cls.state != CA_CINEMATIC &&
        cls.state != CA_LOGO) {
        Com_Printf("Can't play a cinematic while connected to a server; use 'disconnect' first\n");
        return -1;
    }

    Com_DPrintf("SCR_PlayCinematic( %s )\n", arg);

    Com_Memset(&cin, 0, sizeof(cinematics_t));
    currentCinematicHandle = CIN_HandleForVideo();

    cin.currentHandle = currentCinematicHandle;

    strcpy(cinTable[currentCinematicHandle].fileName, name);

    cinTable[currentCinematicHandle].fileSize = 0;
    fs_fileAccess = 1;
    cinTable[currentCinematicHandle].fileSize =
        FS_FOpenFileRead(cinTable[currentCinematicHandle].fileName, &cinTable[currentCinematicHandle].fileHandle, qtrue);

    if (cinTable[currentCinematicHandle].fileSize <= 0) {
        Com_DPrintf("play(%s), ROQSize<=0\n", arg);
        cinTable[currentCinematicHandle].fileName[0] = 0;
        return -1;
    }

    CIN_SetExtents(currentCinematicHandle, x, y, w, h);
    CIN_SetLooping(currentCinematicHandle, (systemBits & CIN_LOOP) != 0);

    cinTable[currentCinematicHandle].height = ROQ_DEFAULT_DIMENSION;
    cinTable[currentCinematicHandle].width = ROQ_DEFAULT_DIMENSION;
    cinTable[currentCinematicHandle].holdAtEnd = (systemBits & CIN_HOLD) != 0;
    cinTable[currentCinematicHandle].alterGameState = systemBits & CIN_SYSTEM;
    cinTable[currentCinematicHandle].playOnWalls = CIN_WALL_VIDEO_ENABLED;
    cinTable[currentCinematicHandle].silent = (systemBits & CIN_SILENT) != 0;
    cinTable[currentCinematicHandle].shader = (systemBits & CIN_SHADER) != 0;
    cinTable[currentCinematicHandle].letterBox = (systemBits & CIN_LETTERBOX) != 0;
    cinTable[currentCinematicHandle].rawAudioActive = qfalse;

    if (cinTable[currentCinematicHandle].alterGameState) {
        /* close the menu */
        if (uivm)
            VM_Call(uivm, UIVM_SET_ACTIVE_MENU, UI_MENU_NONE);
    } else {
        cinTable[currentCinematicHandle].playOnWalls = cl_inGameVideo->integer;
    }

    initRoQ();

    FS_Read(cin.file, ROQ_FILE_HEADER_BYTES, cinTable[currentCinematicHandle].fileHandle);

    RoQID = (unsigned short)(cin.file[0]) + (unsigned short)(cin.file[1]) * 256;
    if (RoQID == ROQ_FILE) {
        RoQ_init();
        Sys_BeginStreamedFile(cinTable[currentCinematicHandle].fileHandle, ROQ_STREAM_READ_AHEAD_BYTES);
        cinTable[currentCinematicHandle].status = FMV_PLAY;
        Com_DPrintf("trFMV::play(), playing %s\n", arg);

        if (cinTable[currentCinematicHandle].alterGameState)
            cls.state = CA_CINEMATIC;

        Con_Close();
        return currentCinematicHandle;
    }
    Com_DPrintf("trFMV::play(), invalid RoQ ID\n");

    RoQShutdown();
    return -1;
}

/* Source: CoDUOMP.exe 0x004087d0..0x00408816.
 * Name and argument order: exact same-module Mac symbol CIN_SetExtents. */
void CIN_SetExtents(int32_t handle, int32_t x, int32_t y,
                    int32_t width, int32_t height)
{
    if (handle < 0 || handle >= MAX_VIDEO_HANDLES || cinTable[handle].status == FMV_EOF)
        return;
    cinTable[handle].screenX = x;
    cinTable[handle].screenY = y;
    cinTable[handle].screenWidth = width;
    cinTable[handle].screenHeight = height;
    cinTable[handle].dirty = qtrue;
}

/* Source: CoDUOMP.exe 0x00408820..0x00408842.
 * Name and signature: exact same-module Mac symbol CIN_SetLooping. */
void CIN_SetLooping(int32_t handle, qboolean looping)
{
    if (handle < 0 || handle >= MAX_VIDEO_HANDLES || cinTable[handle].status == FMV_EOF)
        return;
    cinTable[handle].looping = looping;
}

/* Source: CoDUOMP.exe 0x00408850..0x00408be7.
 * Name and public signature: exact same-module Mac symbol
 * CIN_DrawCinematic. On hardware restricted to 256-pixel cinematic textures,
 * dirty 512-wide frames are reduced into a temporary 256x256 RGBA image;
 * the two specialized branches preserve the DLL's horizontal or 2x2 byte
 * averaging, while the general branch preserves its nearest-sample path. */
void CIN_DrawCinematic(int32_t handle)
{
    float x, y, w, h;
    uint8_t *buf;

    if (handle < 0 || handle >= MAX_VIDEO_HANDLES || cinTable[handle].status == FMV_EOF)
        return;

    if (!cinTable[handle].decodedFrame)
        return;

    x = cinTable[handle].screenX;
    y = cinTable[handle].screenY;
    w = cinTable[handle].screenWidth;
    h = cinTable[handle].screenHeight;
    buf = cinTable[handle].decodedFrame;
    SCR_AdjustFrom640(&x, &y, &w, &h);

    if (cinTable[handle].letterBox) {
        float vh;
        float barHeight;

        vh = cls.rendererConfig.vidHeight;
        barHeight = vh * CIN_LETTERBOX_HEIGHT_FRACTION;
        re.SetColor(colorBlack);
        re.StretchPic(0, 0, w, barHeight, 0, 0, 0, 0, cls.whiteShader);
        re.StretchPic(0, vh - barHeight - 1.0f, w, barHeight + 1.0f, 0, 0, 0, 0, cls.whiteShader);
    }

    if (cinTable[handle].dirty &&
        (cinTable[handle].width != cinTable[handle].displayWidth || cinTable[handle].height != cinTable[handle].displayHeight)) {
        int ix, iy, *buf2, *buf3, xm, ym, ll;

        xm = cinTable[handle].width / 256;
        ym = cinTable[handle].height / 256;
        ll = 8;
        if (cinTable[handle].width == 512)
            ll = 9;

        buf3 = (int *)buf;
        buf2 = Hunk_AllocateTempMemoryInternal(256 * 256 * 4);
        if (xm == 2 && ym == 2) {
            uint8_t *bc2, *bc3;
            int ic, iiy;

            bc2 = (uint8_t *)buf2;
            bc3 = (uint8_t *)buf3;
            for (iy = 0; iy < 256; iy++) {
                iiy = iy << 12;
                for (ix = 0; ix < 2048; ix += 8) {
                    for (ic = ix; ic < (ix + 4); ic++) {
                        *bc2 = (bc3[iiy + ic] + bc3[iiy + 4 + ic] + bc3[iiy + 2048 + ic] + bc3[iiy + 2048 + 4 + ic]) >> 2;
                        bc2++;
                    }
                }
            }
        } else if (xm == 2 && ym == 1) {
            uint8_t *bc2, *bc3;
            int ic, iiy;

            bc2 = (uint8_t *)buf2;
            bc3 = (uint8_t *)buf3;
            for (iy = 0; iy < 256; iy++) {
                iiy = iy << 11;
                for (ix = 0; ix < 2048; ix += 8) {
                    for (ic = ix; ic < (ix + 4); ic++) {
                        *bc2 = (bc3[iiy + ic] + bc3[iiy + 4 + ic]) >> 1;
                        bc2++;
                    }
                }
            }
        } else {
            for (iy = 0; iy < 256; iy++) {
                for (ix = 0; ix < 256; ix++)
                    buf2[(iy << 8) + ix] = buf3[((iy * ym) << ll) + (ix * xm)];
            }
        }
        re.StretchRaw(x, y, w, h, 256, 256, (uint8_t *)buf2, handle, qtrue);
        cinTable[handle].dirty = qfalse;
        Hunk_FreeTempMemory(buf2);
        return;
    }

    re.StretchRaw(x, y, w, h, cinTable[handle].displayWidth, cinTable[handle].displayHeight, buf, handle,
                               cinTable[handle].dirty);
    cinTable[handle].dirty = qfalse;
}

/* Source: CoDUOMP.exe 0x00408bf0..0x00408d59. Name and signature: exact same-module Mac symbol
 * CL_PlayCinematic_f. The direct sound-fade global stores at 0x00408cfe are
 * the compiler-inlined form of MSS_FadeAllSounds(1.0f, 1). */
void CL_PlayCinematic_f(void)
{
    const char *name;
    const char *option;
    int32_t flags = CIN_SYSTEM;

    Com_DPrintf("CL_PlayCinematic_f\n");

    /* Mac call set: CL_StopLogo for the logo state (inlined by Windows LTCG). */
    if (cls.state == CA_CINEMATIC) {
        SCR_StopCinematic();
    } else if (cls.state == CA_LOGO) {
        CL_StopLogo();
    }

    name = Cmd_Argv(CIN_COMMAND_NAME_ARGUMENT);
    option = Cmd_Argv(CIN_COMMAND_OPTION_ARGUMENT);

    if ((option && option[0] == CIN_OPTION_HOLD) ||
        Q_stricmp(name, "demoend.roq") == 0 ||
        Q_stricmp(name, "end.roq") == 0) {
        flags |= CIN_HOLD;
    }

    if (option) {
        if (option[0] == CIN_OPTION_LOOP)
            flags |= CIN_LOOP;
        if (option[0] == CIN_OPTION_LETTERBOX)
            flags |= CIN_LETTERBOX;
    }

    if ((flags & CIN_LETTERBOX) != 0) {
        clientCinematicHandle = CIN_PlayCinematic(
            name, 0, CIN_LETTERBOX_SCREEN_Y, CIN_VIRTUAL_SCREEN_WIDTH,
            CIN_LETTERBOX_SCREEN_HEIGHT, flags);
    } else {
        clientCinematicHandle = CIN_PlayCinematic(
            name, 0, 0, CIN_VIRTUAL_SCREEN_WIDTH,
            CIN_VIRTUAL_SCREEN_HEIGHT, flags);
    }

    if (clientCinematicHandle < 0)
        return;

    MSS_StopSounds(MSS_STOP_ALL_SOUNDS);
    MSS_FadeAllSounds(1.0f, CIN_AUDIO_FADE_MSEC);

    do {
        SCR_RunCinematic();
    } while (cinTable[currentCinematicHandle].decodedFrame == NULL &&
             cinTable[currentCinematicHandle].status == FMV_PLAY);
}

/* Source: CoDUOMP.exe 0x00408d60..0x00408d75.
 * Name and signature: exact same-module Mac symbol SCR_DrawCinematic. */
void SCR_DrawCinematic(void)
{
    if (clientCinematicHandle >= 0 &&
        clientCinematicHandle < MAX_VIDEO_HANDLES) {
        CIN_DrawCinematic(clientCinematicHandle);
    }
}

/* Source: CoDUOMP.exe 0x00408d80..0x00408d95.
 * Name and signature: exact same-module Mac symbol SCR_RunCinematic. */
void SCR_RunCinematic(void)
{
    if (clientCinematicHandle >= 0 &&
        clientCinematicHandle < MAX_VIDEO_HANDLES) {
        (void)CIN_RunCinematic(clientCinematicHandle);
    }
}

/* Source: CoDUOMP.exe 0x00408da0..0x00408dc8.
 * Name and signature: exact same-module Mac symbol SCR_StopCinematic. */
void SCR_StopCinematic(void)
{
    if (clientCinematicHandle >= 0 &&
        clientCinematicHandle < MAX_VIDEO_HANDLES) {
        (void)CIN_StopCinematic(clientCinematicHandle);
        MSS_StopSounds(MSS_STOP_ALL_SOUNDS);
        clientCinematicHandle = -1;
    }
}

/* Source: CoDUOMP.exe 0x00408dd0..0x00408e84.
 * Name and signature: exact same-module Mac symbol CIN_UploadCinematic. */
void CIN_UploadCinematic(int32_t handle)
{
    if (handle >= 0 && handle < MAX_VIDEO_HANDLES) {
        if (!cinTable[handle].decodedFrame)
            return;

        if (cinTable[handle].playOnWalls <= 0 && cinTable[handle].dirty) {
            if (cinTable[handle].playOnWalls == CIN_WALL_VIDEO_DISABLED) {
                cinTable[handle].playOnWalls = CIN_WALL_VIDEO_FINAL_UPLOAD;
            } else {
                if (cinTable[handle].playOnWalls == CIN_WALL_VIDEO_FINAL_UPLOAD) {
                    cinTable[handle].playOnWalls = CIN_WALL_VIDEO_STOPPED;
                } else {
                    cinTable[handle].dirty = qfalse;
                }
            }
        }

        re.UploadCinematic(
            ROQ_LEGACY_MAX_DIMENSION, ROQ_LEGACY_MAX_DIMENSION,
            ROQ_LEGACY_MAX_DIMENSION, ROQ_LEGACY_MAX_DIMENSION,
            cinTable[handle].decodedFrame, handle, cinTable[handle].dirty);

        if (cl_inGameVideo->integer == 0 && cinTable[handle].playOnWalls == CIN_WALL_VIDEO_ENABLED)
            cinTable[handle].playOnWalls--;
    }
}
