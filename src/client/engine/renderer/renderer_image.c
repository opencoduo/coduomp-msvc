#ifndef RENDERER_IMAGE_C_DECLS
#define RENDERER_IMAGE_C_DECLS
#include "reference_static_assert.h"
#include "backend.h"
#include "platform_gamma.h"

#include "../math/vector_math.h"
#include "../platform/crt_boundary.h"
#include "gl_api.h"
#include "gl_state.h"
#include "qcommon/com_sprintf.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "jpeg/jpeglib.h"


enum {
    R_IMAGE_NAME_SIZE = 64,
    R_IMAGE_HASH_SIZE = 4096,
    R_IMAGE_HASH_CHARACTER_WEIGHT = 119,
    R_CUBE_FACE_COUNT = 6,
    R_RENORMALIZE_CUBE_SIZE = 64,
    R_PIXEL_COMPONENT_COUNT = 4,
    /* Original storage 0x038878c0..0x038879bf: 32 eight-byte i386 allocation
     * records. The following 0x100 bytes belong to s_gammatable; the
     * active allocation count is discontiguous at 0x0389fec0. */
    R_MAX_IMAGE_ALLOCATIONS = 32
};

#ifndef R_LIGHTMAP_SIZE
#define R_LIGHTMAP_SIZE 512
#endif
#ifndef R_LIGHTMAP_SOURCE_COMPONENTS
#define R_LIGHTMAP_SOURCE_COMPONENTS 3
#endif
#ifndef R_LIGHTMAP_DESTINATION_COMPONENTS
#define R_LIGHTMAP_DESTINATION_COMPONENTS 4
#endif
enum {
    R_DEFAULT_IMAGE_SIZE = 16,
    R_BUILTIN_IMAGE_SIZE = 16,
    R_BUILTIN_UPLOAD_SIZE = 8,
    R_DLIGHT_IMAGE_SIZE = 64
};

enum {
    R_USED_IMAGE_WARNING_BYTES = 20 * 1024 * 1024,
    R_USED_IMAGE_WARNING_STATMON_ENTRY = 6,
    R_USED_IMAGE_WARNING_DURATION_MSEC = 3000
};

/* IEEE-754 single-precision bit pattern of 1.0f. */
#define R_FLOAT_ONE_BITS 0x3f800000
#define R_USED_IMAGE_WARNING_SHADER "gfx/2d/warning@textures.jpg"

/* LIFO ownership record used by R_FreeImageAllocations. kind selects the
 * matching file-buffer or hunk-temp-memory release API; memory is the exact
 * pointer returned by that allocator. The pointer widens only in the native
 * private table and does not cross an original ABI. */
typedef struct renderer_image_allocation_s {
    renderer_image_allocation_kind_t kind;
    void *memory;
} renderer_image_allocation_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, __alignof(renderer_image_allocation_t) == 4,
               "renderer image-allocation alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_image_allocation_t, kind) == 0,
               "renderer image-allocation kind moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_image_allocation_t, memory) == 4,
               "renderer image-allocation pointer moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, sizeof(renderer_image_allocation_t) == 8,
               "renderer image-allocation layout changed");

/* One GL_TextureMode lookup-table row: name is the accepted cvar spelling,
 * minFilter is passed for GL_TEXTURE_MIN_FILTER, and magFilter is passed for
 * GL_TEXTURE_MAG_FILTER. Native pointer widening is private to this table. */
typedef struct renderer_texture_filter_mode_s {
    const char *name;
    uint32_t minFilter;
    uint32_t magFilter;
}
renderer_texture_filter_mode_t;
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, __alignof(renderer_texture_filter_mode_t) == 4,
               "renderer texture-filter mode alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_texture_filter_mode_t, name) == 0,
               "renderer texture-filter mode name moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_texture_filter_mode_t, minFilter) == 4,
               "renderer texture-filter minimum moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_texture_filter_mode_t, magFilter) == 8,
               "renderer texture-filter magnification mode moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, sizeof(renderer_texture_filter_mode_t) == 12,
               "renderer texture-filter mode layout changed");
/* The color portion shared by DXT1, DXT3, and DXT5 blocks: two RGB565
 * endpoints followed by sixteen packed two-bit color-selector indices. */
typedef struct renderer_dxt_color_block_s {
    uint16_t color0;
    uint16_t color1;
    uint32_t colorIndices;
}
renderer_dxt_color_block_t;
/* Serialized DDS_PIXELFORMAT. CoDUOMP.exe field-addresses only fourCC; the
 * remaining format-defined lanes are retained verbatim but otherwise unused
 * by CoDUOMP.exe. */
typedef struct renderer_dds_pixel_format_s {
    uint32_t size;
    uint32_t flags;
    uint32_t fourCC;
    uint32_t rgbBitCount;
    uint32_t redMask;
    uint32_t greenMask;
    uint32_t blueMask;
    uint32_t alphaMask;
}
renderer_dds_pixel_format_t;
/* Complete 128-byte DDS file prefix, including the four-byte magic. LoadDDS
 * consumes magic, size, height, width, mipMapCount, and pixelFormat.fourCC;
 * all other format-defined lanes are unused by CoDUOMP.exe. */
typedef struct renderer_dds_header_s {
    uint32_t magic;
    uint32_t size;
    uint32_t flags;
    uint32_t height;
    uint32_t width;
    uint32_t pitchOrLinearSize;
    uint32_t depth;
    uint32_t mipMapCount;
    uint32_t reserved1[11];                 /* DDS_HEADER.dwReserved1[11] */
    renderer_dds_pixel_format_t pixelFormat;
    uint32_t caps[4];
    uint32_t reserved2;
}
renderer_dds_header_t;
/* The TGA header is byte-shaped so its little-endian 16-bit fields retain the
 * file layout without relying on host packing or unaligned integer loads.
 * LoadTGA uses idLength, type, dimensions, pixelSize, and the vertical-origin
 * bit in imageDescriptor. The color-map descriptor and x/y-origin lanes are
 * retained file fields but otherwise unused by CoDUOMP.exe. */
typedef struct renderer_tga_header_s {
    uint8_t idLength;
    uint8_t colorMapType;
    uint8_t imageType;
    uint8_t colorMapIndex[2];
    uint8_t colorMapLength[2];
    uint8_t colorMapSize;
    uint8_t xOrigin[2];
    uint8_t yOrigin[2];
    uint8_t width[2];
    uint8_t height[2];
    uint8_t pixelSize;
    uint8_t imageDescriptor;
}
renderer_tga_header_t;
/* Quake III TargaHeader. LoadTGA's metadata path reads the 18 file bytes
 * straight into it, so the shorts sit at their unaligned file offsets. */
#define TGA_HEADER_SIZE 18
#pragma pack(push, 1)
typedef struct _TargaHeader {
    unsigned char id_length, colormap_type, image_type;
    unsigned short colormap_index, colormap_length;
    unsigned char colormap_size;
    unsigned short x_origin, y_origin, width, height;
    unsigned char pixel_size, attributes;
}
TargaHeader;
#pragma pack(pop)
/* R_MipMap 0x505520 copies a custom-mip name suffix into this local. */
#define R_MIP_SUFFIX_SIZE 64
/* Retail LoadJPG 0x5070c0 rejects decoded sides above this size. */
#define R_JPEG_MAX_DIMENSION 32768
/* R_CreateDlightImage's original stack object is one contiguous 0x4012-byte
 * TGA record: an 18-byte header followed immediately by 0x4000 image bytes.
 * The byte-shaped header gives this aggregate alignment one without packing. */
typedef struct renderer_dlight_tga_s {
    renderer_tga_header_t header;
    uint8_t imageData[R_DLIGHT_IMAGE_SIZE][R_DLIGHT_IMAGE_SIZE][4];
}
renderer_dlight_tga_t;
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, __alignof(renderer_dxt_color_block_t) == 4,
               "DXT color-block alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dxt_color_block_t, color0) == 0,
               "DXT first endpoint moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dxt_color_block_t, color1) == 2,
               "DXT second endpoint moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dxt_color_block_t, colorIndices) == 4,
               "DXT color selectors moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, sizeof(renderer_dxt_color_block_t) == 8,
               "DXT color-block layout changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, __alignof(renderer_dds_pixel_format_t) == 4,
               "DDS pixel-format alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_pixel_format_t, size) == 0x00,
               "DDS pixel-format size moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_pixel_format_t, flags) == 0x04,
               "DDS pixel-format flags moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_pixel_format_t, fourCC) == 0x08,
               "DDS pixel-format FourCC moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_pixel_format_t, rgbBitCount) == 0x0c,
               "DDS pixel-format bit count moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_pixel_format_t, redMask) == 0x10,
               "DDS pixel-format red mask moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_pixel_format_t, greenMask) == 0x14,
               "DDS pixel-format green mask moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_pixel_format_t, blueMask) == 0x18,
               "DDS pixel-format blue mask moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_pixel_format_t, alphaMask) == 0x1c,
               "DDS pixel-format alpha mask moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, sizeof(renderer_dds_pixel_format_t) == 0x20,
               "DDS pixel-format layout changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, __alignof(renderer_dds_header_t) == 4,
               "DDS header alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, magic) == 0x00,
               "DDS magic moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, size) == 0x04,
               "DDS header size moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, flags) == 0x08,
               "DDS header flags moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, height) == 0x0c,
               "DDS height moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, width) == 0x10,
               "DDS width moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, pitchOrLinearSize) == 0x14,
               "DDS pitch or linear size moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, depth) == 0x18,
               "DDS depth moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, mipMapCount) == 0x1c,
               "DDS mip-map count moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, reserved1) == 0x20,
               "DDS reserved lanes moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, pixelFormat) == 0x4c,
               "DDS pixel format moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, caps) == 0x6c,
               "DDS capabilities moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, reserved2) == 0x7c,
               "DDS trailing reserved lane moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, sizeof(renderer_dds_header_t) == 128,
               "DDS header layout changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_dds_header_t, pixelFormat.fourCC) == 0x54,
               "DDS FourCC offset changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, __alignof(renderer_tga_header_t) == 1,
               "TGA header alignment changed");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_tga_header_t, idLength) == 0x00,
               "TGA ID length moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_tga_header_t, colorMapType) == 0x01,
               "TGA color-map type moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_tga_header_t, imageType) == 0x02,
               "TGA image type moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_tga_header_t, colorMapIndex) == 0x03,
               "TGA color-map index moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_tga_header_t, colorMapLength) == 0x05,
               "TGA color-map length moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_tga_header_t, colorMapSize) == 0x07,
               "TGA color-map size moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_tga_header_t, xOrigin) == 0x08,
               "TGA x origin moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_tga_header_t, yOrigin) == 0x0a,
               "TGA y origin moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_tga_header_t, width) == 0x0c,
               "TGA width moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_tga_header_t, height) == 0x0e,
               "TGA height moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_tga_header_t, pixelSize) == 0x10,
               "TGA pixel size moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, offsetof(renderer_tga_header_t, imageDescriptor) == 0x11,
               "TGA image descriptor moved");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image, __LINE__, sizeof(renderer_tga_header_t) == 18,
               "TGA header layout changed");
enum renderer_dds_constant_e {
    R_DDS_HEADER_SIZE = 124,
    R_DDS_DATA_OFFSET = 128,
    R_DDS_MAX_DIMENSION = 32768,
    R_DDS_MAGIC = 0x20534444, /* little-endian "DDS " */
    R_DDS_FOURCC_DXT1 = 0x31545844,
    R_DDS_FOURCC_DXT3 = 0x33545844,
    R_DDS_FOURCC_DXT5 = 0x35545844
};
enum renderer_tga_constant_e {
    R_TGA_TYPE_UNCOMPRESSED_TRUECOLOR = 2,
    R_TGA_TYPE_UNCOMPRESSED_GRAYSCALE = 3,
    R_TGA_TYPE_RLE_TRUECOLOR = 10,
    R_TGA_PIXEL_SIZE_GRAYSCALE = 8,
    R_TGA_PIXEL_SIZE_RGB = 24,
    R_TGA_PIXEL_SIZE_RGBA = 32,
    R_TGA_ORIGIN_TOP = 0x20,
    R_TGA_RLE_PACKET = 0x80,
    R_TGA_PACKET_LENGTH_MASK = 0x7f
};
/* Source: CoDUOMP.exe 0x005cea08..0x005cea4f. */
#define R_TEXTURE_FILTER_MODE_COUNT 6
/* Maps a unit normal component from [-1, 1] to [0, 255]. */
#define R_RENORMALIZE_ENCODE_SCALE 127.5f
/* strlen("_**.tga"): the face-name suffix appended to a cube map base name. */
#define R_CUBE_FACE_NAME_SUFFIX_LENGTH 7
#define R_MAX_PICMIP 3
/* Exact Windows float at 0x005b9d50 (mathematically 1/(2*3*255)). */
#define R_HEIGHTMAP_GRADIENT_SCALE 0.0006535947904922068f
/* Maps a unit normal component from [-1, 1] to [0, 255]. */
#define R_HEIGHTMAP_ENCODE_SCALE 127.5f

/* SaveJPG and its memory destination follow LoadJPG in retail (0x005073f0..0x0050774f),
 * the Q3 tr_image.c placement; JPEG_BYTES_PER_PIXEL is renderer_screenshot.c's value. */
enum {
    JPEG_BYTES_PER_PIXEL = 4
};

typedef struct renderer_jpeg_destination_s {
    struct jpeg_destination_mgr callbacks; /* original +0x00 */
    JOCTET *buffer;                         /* original +0x14 */
    size_t capacity;                        /* original +0x18 */
} renderer_jpeg_destination_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, __alignof(renderer_jpeg_destination_t) == 0x4,
               "renderer_jpeg_destination_t original alignment");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, offsetof(renderer_jpeg_destination_t, callbacks) == 0x00,
               "renderer_jpeg_destination_t callbacks offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, sizeof(((renderer_jpeg_destination_t *)0)->callbacks) == 0x14,
               "renderer_jpeg_destination_t callbacks extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, offsetof(struct jpeg_destination_mgr, next_output_byte) == 0x00,
               "jpeg destination next_output_byte original offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, offsetof(struct jpeg_destination_mgr, free_in_buffer) == 0x04,
               "jpeg destination free_in_buffer original offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, offsetof(struct jpeg_destination_mgr, init_destination) == 0x08,
               "jpeg destination init_destination original offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, offsetof(struct jpeg_destination_mgr, empty_output_buffer) ==
                   0x0c,
               "jpeg destination empty_output_buffer original offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, offsetof(struct jpeg_destination_mgr, term_destination) == 0x10,
               "jpeg destination term_destination original offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, offsetof(renderer_jpeg_destination_t, buffer) == 0x14,
               "renderer_jpeg_destination_t buffer offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, sizeof(((renderer_jpeg_destination_t *)0)->buffer) == 0x04,
               "renderer_jpeg_destination_t buffer extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, offsetof(renderer_jpeg_destination_t, capacity) == 0x18,
               "renderer_jpeg_destination_t capacity offset");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, sizeof(((renderer_jpeg_destination_t *)0)->capacity) == 0x04,
               "renderer_jpeg_destination_t capacity extent");
REFERENCE_STATIC_ASSERT_MSG(client_engine_renderer_renderer_image_jpeg, __LINE__, sizeof(renderer_jpeg_destination_t) == 0x1c,
               "renderer_jpeg_destination_t original size");
#endif /* RENDERER_IMAGE_C_DECLS */

#if !defined(RENDERER_IMAGE_C_PIECE) || RENDERER_IMAGE_C_PIECE == 1
/* tr_image's region-1 file statics, in retail address order: s_imageAllocs 0x038878c0,
 * s_gammatable 0x038879c0, lightmapUsage 0x03887ac0, s_usedFrame 0x03887ac4, s_gammaOverbrightTable 0x03887ac8,
 * s_overbrighttable 0x03887bc8, s_intensitytable 0x03887cc8, hashTable 0x03887dc8, image_usedImageMemory
 * 0x0388bdc8, s_inverseoverbrighttable 0x0388bdd0, hackSize 0x0388bed0 and usedTextureBytes 0x0388bed4.
 * Quake 3 tr_image.c names (s_gammatable, s_intensitytable, hashTable, hackSize) give retail's key order; the
 * others are chosen for key order (no source name known).
 * R_SumOfUsedImages caches its scan by tr.frameCount in the four counter words. The allocation tracker is 32
 * eight-byte i386 records; native pointers intentionally widen with the host, and the tracker never crosses a
 * serialized or module ABI. Its active count is explicit zero (region 2 0x0389fec0). */
static renderer_image_allocation_t s_imageAllocs[R_MAX_IMAGE_ALLOCATIONS];
static uint8_t s_gammatable[256];
static int32_t lightmapUsage;
static int32_t s_usedFrame;
static uint8_t s_gammaOverbrightTable[256];
static uint8_t s_overbrighttable[256];
static uint8_t s_intensitytable[256];
static image_t *hashTable[R_IMAGE_HASH_SIZE];
static int32_t image_usedImageMemory;
static uint8_t s_inverseoverbrighttable[256];
static uint32_t hackSize;
static int32_t usedTextureBytes;
static int32_t rendererImageAllocationCount = 0;
/* Original texture-filter globals at 0x005ce9fc/0x005cea00 default to
 * GL_LINEAR_MIPMAP_NEAREST/GL_LINEAR; GL_TextureMode updates both. Quake 3 defines
 * them (gl_filter_min/gl_filter_max) in tr_image.c ahead of modes[]: retail .data has
 * them after tr_shader's sky suffixes. */
uint32_t rendererTextureMinFilter = GL_LINEAR_MIPMAP_NEAREST;
uint32_t rendererTextureMagFilter = GL_LINEAR;
/* Writable data in retail (0x005cea08), as Quake III's modes[] table. */
renderer_texture_filter_mode_t rendererTextureFilterModes[] = {
    {"GL_NEAREST", GL_NEAREST, GL_NEAREST},
    {"GL_LINEAR", GL_LINEAR, GL_LINEAR},
    {"GL_NEAREST_MIPMAP_NEAREST", GL_NEAREST_MIPMAP_NEAREST, GL_NEAREST},
    {"GL_LINEAR_MIPMAP_NEAREST", GL_LINEAR_MIPMAP_NEAREST, GL_LINEAR},
    {"GL_NEAREST_MIPMAP_LINEAR", GL_NEAREST_MIPMAP_LINEAR, GL_NEAREST},
    {"GL_LINEAR_MIPMAP_LINEAR", GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR}
};

/* Source: CoDUOMP.exe 0x00504780..0x00504799, repaired from the executable
 * gap inventory. Name: same-module Mac symbol R_RememberImageAllocation. */
void R_RememberImageAllocation(void *memory,
                               renderer_image_allocation_kind_t kind)
{
    /* Retail 0x00504780 has no capacity check. */
    s_imageAllocs[rendererImageAllocationCount].kind = kind;
    s_imageAllocs[rendererImageAllocationCount].memory = memory;
    ++rendererImageAllocationCount;
}

/* Source: CoDUOMP.exe 0x005047a0..0x005047aa, repaired from the executable
 * gap inventory. Name: same-module Mac symbol R_ResetImageAllocations. */
void R_ResetImageAllocations(void)
{
    rendererImageAllocationCount = 0;
}

/* Source: CoDUOMP.exe 0x005047b0..0x005047ff.
 * Name: same-module Mac symbol R_FreeImageAllocations. Allocations are
 * released in strict reverse registration order through their owning API. */
void R_FreeImageAllocations(void)
{
    while (rendererImageAllocationCount > 0) {
        --rendererImageAllocationCount;
        switch (s_imageAllocs[rendererImageAllocationCount].kind) {
        case R_IMAGE_ALLOCATION_FILE:
            ri.FS_FreeFile(
                s_imageAllocs[rendererImageAllocationCount].memory);
            break;
        case R_IMAGE_ALLOCATION_TEMP_MEMORY:
            ri.Hunk_FreeTempMemory(
                s_imageAllocs[rendererImageAllocationCount].memory);
            break;
        }
    }
}

/* Source: CoDUOMP.exe 0x00504800..0x0050482d.
 * Name: same-module Mac symbol R_AllocTempMemory. The unused second argument
 * is the caller's name: every Mac caller passes it in r4 (0x6a274, 0x6b9d8,
 * 0x6bf2c) and the Mac body ignores it; LTCG drops it from the Windows calls,
 * leaving the unreferenced "LoadTGA", "LoadJPG" and "R_LoadCubeMapImage"
 * literals in their callers' pools (0x005b6d58, 0x005b6ce4, 0x005b6b78). */
void *R_AllocTempMemory(size_t size, const char *name)
{
    void *memory = ri.Hunk_AllocateTempMemory(size);

    if (memory != NULL) {
        R_RememberImageAllocation(memory,
                                  R_IMAGE_ALLOCATION_TEMP_MEMORY);
    }
    return memory;
}

/* Source: CoDUOMP.exe 0x00504830..0x00504860, repaired from the executable
 * gap inventory. Name: same-module Mac symbol R_ReadFile. */
int32_t R_ReadFile(const char *name, void **buffer)
{
    const int32_t fileSize = ri.FS_ReadFile(name, buffer);

    if (fileSize >= 0)
        R_RememberImageAllocation(*buffer, R_IMAGE_ALLOCATION_FILE);
    return fileSize;
}

/* Source: CoDUOMP.exe 0x00504870..0x00504893.
 * Name and two-argument source boundary: exact same-module Mac symbol
 * R_GammaCorrect and its calls from the screenshot/cubemap paths. Retail
 * places it in the image unit between R_ReadFile and generateHashValue.
 * MSVC carries buffer in ECX and byteCount in ESI in the Windows body. */
void R_GammaCorrect(uint8_t *buffer, int32_t byteCount)
{
    int32_t byteIndex;

    for (byteIndex = 0; byteIndex < byteCount; ++byteIndex)
        buffer[byteIndex] =
            s_gammaOverbrightTable[buffer[byteIndex]];
}

/* Source: CoDUOMP.exe 0x005048a0..0x005048e9.
 * Name and source boundary: exact same-module Mac symbol generateHashValue.
 * Hashing stops at the extension, folds case, and normalizes backslashes so
 * equivalent renderer paths share one of the 4096 buckets. */
int32_t generateHashValue(const char *name)
{
    uint32_t hash = 0;
    uint32_t index;

    for (index = 0; name[index] != '\0'; ++index) {
        /* MOVSX at 0x005048b4 passes the original signed byte to tolower. */
        int32_t character =
            coduo_crt_tolower((int8_t)(uint8_t)name[index]);

        if (character == '.')
            break;
        if (character == '\\')
            character = '/';
        hash += (uint32_t)character *
                (R_IMAGE_HASH_CHARACTER_WEIGHT + index);
    }

    return (int32_t)(hash & (R_IMAGE_HASH_SIZE - 1));
}

/* Source: CoDUOMP.exe 0x005048f0..0x005049b9.
 * Name and source boundary: exact same-module Mac symbol GL_TextureMode. */
void GL_TextureMode(const char *textureMode)
{
    int32_t modeIndex;
    int32_t imageIndex;

    for (modeIndex = 0; modeIndex < R_TEXTURE_FILTER_MODE_COUNT;
         ++modeIndex) {
        if (Q_stricmp(rendererTextureFilterModes[modeIndex].name,
                      textureMode) == 0) {
            break;
        }
    }

    if (modeIndex == R_TEXTURE_FILTER_MODE_COUNT) {
        ri.Printf(R_PRINT_ALL, "bad filter name\n");
        return;
    }

    rendererTextureMinFilter =
        rendererTextureFilterModes[modeIndex].minFilter;
    rendererTextureMagFilter =
        rendererTextureFilterModes[modeIndex].magFilter;
    for (imageIndex = 0; imageIndex < tr.imageCount; ++imageIndex) {
        image_t *image = tr.images[imageIndex];

        if ((image->flags & IMAGE_FLAG_MIPMAP) == 0)
            continue;
        GL_Bind(image);
        qglTexParameteri(image->target, GL_TEXTURE_MIN_FILTER,
                         rendererTextureMinFilter);
        qglTexParameteri(image->target, GL_TEXTURE_MAG_FILTER,
                         rendererTextureMagFilter);
    }
}

/* Source: CoDUOMP.exe 0x005049c0..0x00504b19.
 * Name: exact same-module Mac symbol R_SumOfUsedImages. Images touched in
 * either the current or immediately preceding renderer frame contribute to
 * the cached totals. */
void R_SumOfUsedImages(int32_t *imageMemory, int32_t *lightmapMemory,
                       int32_t *textureMemory)
{
    if (s_usedFrame != tr.frameCount) {
        int32_t imageIndex;
        const int32_t previousFrame = tr.frameCount - 1;

        s_usedFrame = tr.frameCount;
        image_usedImageMemory = 0;
        lightmapUsage = 0;
        usedTextureBytes = 0;

        for (imageIndex = 0; imageIndex < tr.imageCount; imageIndex++) {
            if (tr.images[imageIndex]->frameUsed == tr.frameCount ||
                tr.images[imageIndex]->frameUsed == previousFrame) {
                image_usedImageMemory += tr.images[imageIndex]->cardMemory;
                if (tr.images[imageIndex]->imageTrack == R_IMAGE_TRACK_LIGHTMAP)
                    lightmapUsage += tr.images[imageIndex]->cardMemory;
                usedTextureBytes += tr.images[imageIndex]->textureMemory;
            }
        }

        if (com_statmon->integer != 0 &&
            usedTextureBytes > R_USED_IMAGE_WARNING_BYTES) {
            StatMon_Warning(
                R_USED_IMAGE_WARNING_STATMON_ENTRY,
                R_USED_IMAGE_WARNING_DURATION_MSEC,
                R_USED_IMAGE_WARNING_SHADER);
        }
    }

    if (imageMemory != NULL)
        *imageMemory = image_usedImageMemory;
    if (lightmapMemory != NULL)
        *lightmapMemory = lightmapUsage;
    if (textureMemory != NULL)
        *textureMemory = usedTextureBytes;
}

/* Source: CoDUOMP.exe 0x00504b20..0x00504b5c.
 * Name and qsort-compatible signature: exact same-module Mac symbol
 * imagecompare. Windows proves that the index array is ordered first by
 * image-tracking category and then by allocated card-memory size. */
static int imagecompare(const void *firstIndexPointer,
                        const void *secondIndexPointer)
{
    const int32_t firstIndex =
        *(const int32_t *)firstIndexPointer;
    const int32_t secondIndex =
        *(const int32_t *)secondIndexPointer;
    const image_t *const firstImage = tr.images[firstIndex];
    const image_t *const secondImage = tr.images[secondIndex];

    if (firstImage->imageTrack < secondImage->imageTrack)
        return -1;
    if (firstImage->imageTrack > secondImage->imageTrack)
        return 1;
    return firstImage->cardMemory - secondImage->cardMemory;
}

/* Source: CoDUOMP.exe 0x00504b60..0x00504b66.
 * Name and signature: exact same-module Mac symbol RE_GetImageMemory. */
uint32_t RE_GetImageMemory(void)
{
    return (uint32_t)tr.imageMemory;
}

/* Source: CoDUOMP.exe 0x00504b70..0x00504b76.
 * Name and signature: exact same-module Mac symbol RE_GetFXImageMemory. */
uint32_t RE_GetFXImageMemory(void)
{
    return tr.fxImageMemory;
}

/* Source: CoDUOMP.exe 0x00504b80..0x00504b8a.
 * Name and signature: exact same-module Mac symbol RE_SetFXImageMemory. */
void RE_SetFXImageMemory(uint32_t imageMemory)
{
    tr.fxImageMemory = imageMemory;
}

/* rendererImageTrackNames and mipBlendColors follow
 * R_SumOfUsedImages: retail emits the track labels between its literal and
 * R_ImageList_f's (0x005b7140..0x005b7195) and lays .data out as
 * rendererTextureFilterModes, rendererImageTrackNames, mipBlendColors. */
/* Source: CoDUOMP.exe 0x005cea50, pointer table to 0x005b7140..0x005b7195.
 * The fixed-width labels are used verbatim by R_FindExistingImage's reuse
 * diagnostic.
 * Retail keeps the pointer array in writable .data, directly after
 * rendererTextureFilterModes (0x005cea08..0x005cea4f), so the pointers are not
 * const-qualified. */
static const char *rendererImageTrackNames[R_IMAGE_TRACK_COUNT] = {
    "misc  ", "debug ", "ui    ", "lmap  ", "effect", "hud   ",
    "vmodel", "model ", "world ", "f/x ", "$tex+?"
};
/* Source: CoDUOMP.exe 0x005cea80..0x005ceabf. UploadImage advances one row
 * per generated mip level before optionally tinting r_colorMipLevels output. */
/* Writable .data storage in retail (0x005cea80), external so the comparator
 * names it. */
uint8_t mipBlendColors[16][4] = {
    {  0,   0,   0,   0},
    {255,   0,   0, 128},
    {  0, 255,   0, 128},
    {  0,   0, 255, 128},
    {255, 255,   0, 128},
    {  0, 255, 255, 128},
    {255,   0, 255, 128},
    {255,   0,   0, 128},
    {  0, 255,   0, 128},
    {  0,   0, 255, 128},
    {255, 128,   0, 128},
    {  0, 255, 128, 128},
    {128,   0, 255, 128},
    {255,   0,   0, 128},
    {  0, 255,   0, 128},
    {  0,   0, 255, 128}
};

/* Source: CoDUOMP.exe 0x00504b90..0x00504e28.
 * Name and void signature: exact same-module Mac symbol R_ImageList_f.
 * The PE proves the complete output order, the image sorting keys, each
 * internal-format and wrapping label, and the per-tracking-category totals. */
void R_ImageList_f(void)
{
    int32_t sortedImageIndices[R_MAX_IMAGES];
    int32_t imageMemoryByTrack[R_IMAGE_TRACK_COUNT];
    const char *yesno[] = {"no ", "yes"};
    int32_t totalImageMemory = 0;
    int32_t totalTexels;
    int32_t imageIndex;
    int32_t sortedIndex;
    int32_t imageTrack;

    /* Retail 0x00504ba4..0x00504baf clears all 11 counters with REP STOS. */
    memset(imageMemoryByTrack, 0, sizeof(imageMemoryByTrack));
    for (imageIndex = 0;
         imageIndex < tr.imageCount;
         ++imageIndex) {
        sortedImageIndices[imageIndex] = imageIndex;
    }
    coduo_crt_qsort(sortedImageIndices,
                        (size_t)(uint32_t)tr.imageCount,
                        sizeof(sortedImageIndices[0]), imagecompare);

    ri.Printf(
        R_PRINT_ALL,
        "\n      -w-- -h-- -mm- -if--- wrap- -type- -KB--- --name-------\n");

    totalTexels = 0;

    for (sortedIndex = 0;
         sortedIndex < tr.imageCount;
         ++sortedIndex) {
        const int32_t imageIndex =
            sortedImageIndices[sortedIndex];
        const image_t *const image = tr.images[imageIndex];

        totalTexels += image->uploadWidth * image->uploadHeight;
        ri.Printf(
            R_PRINT_ALL, "%4i: %4i %4i  %s  ",
            imageIndex, (int32_t)image->uploadWidth,
            (int32_t)image->uploadHeight,
            yesno[image->flags & IMAGE_FLAG_MIPMAP]);

        switch (image->internalFormat) {
        case 1:
            ri.Printf(R_PRINT_ALL, "I    ");
            break;
        case 2:
            ri.Printf(R_PRINT_ALL, "IA   ");
            break;
        case 3:
            ri.Printf(R_PRINT_ALL, "RGB  ");
            break;
        case 4:
        case GL_RGBA:
            ri.Printf(R_PRINT_ALL, "RGBA ");
            break;
        /* Case order as in the retail literal order 0x005b7080..0x005b70b8. */
        case GL_RGBA8:
            ri.Printf(R_PRINT_ALL, "RGBA8");
            break;
        case GL_RGB8:
            ri.Printf(R_PRINT_ALL, "RGB8 ");
            break;
        case GL_COMPRESSED_RGB_S3TC_DXT1_EXT:
        case GL_COMPRESSED_RGBA_S3TC_DXT1_EXT:
            ri.Printf(R_PRINT_ALL, "DXT1 ");
            break;
        case GL_COMPRESSED_RGBA_S3TC_DXT3_EXT:
            ri.Printf(R_PRINT_ALL, "DXT3 ");
            break;
        case GL_COMPRESSED_RGBA_S3TC_DXT5_EXT:
            ri.Printf(R_PRINT_ALL, "DXT5 ");
            break;
        case GL_RGB4_S3TC:
            ri.Printf(R_PRINT_ALL, "S3TC4");
            break;
        case GL_RGBA4:
            ri.Printf(R_PRINT_ALL, "RGBA4");
            break;
        case GL_RGB5:
            ri.Printf(R_PRINT_ALL, "RGB5 ");
            break;
        default:
            ri.Printf(R_PRINT_ALL, "?????");
            break;
        }

        switch (image->flags &
                (IMAGE_FLAG_CLAMP_S | IMAGE_FLAG_CLAMP_T)) {
        case IMAGE_FLAG_NONE:
            ri.Printf(R_PRINT_ALL, " repeat ");
            break;
        case IMAGE_FLAG_CLAMP_S:
            ri.Printf(R_PRINT_ALL, " clampx ");
            break;
        case IMAGE_FLAG_CLAMP_T:
            ri.Printf(R_PRINT_ALL, " clampy ");
            break;
        /* Retail 0x00504d14 dispatches all four values through a table. */
        case IMAGE_FLAG_CLAMP_S | IMAGE_FLAG_CLAMP_T:
            ri.Printf(R_PRINT_ALL, " clamp  ");
            break;
        }

        /* Retail 0x00504d5a and 0x00504dd7 scale by float constants. */
        ri.Printf(R_PRINT_ALL, " %s %6.1f %s\n",
                  rendererImageTrackNames[image->imageTrack],
                  image->cardMemory / 1024.0f,
                  image->imgName);
        totalImageMemory += image->cardMemory;
        imageMemoryByTrack[image->imageTrack] += image->cardMemory;
    }

    ri.Printf(R_PRINT_ALL, " ---------\n");
    ri.Printf(R_PRINT_ALL,
              " %i total texels (not including mipmaps)\n",
              totalTexels);
    ri.Printf(R_PRINT_ALL, " %i total images\n",
              tr.imageCount);
    ri.Printf(R_PRINT_ALL,
              " %.2f MB total image size\n\n",
              totalImageMemory / (1024.0f * 1024.0f));

    for (imageTrack = 0;
         imageTrack < R_IMAGE_TRACK_COUNT;
         ++imageTrack) {
        ri.Printf(
            R_PRINT_ALL, "%s: %.2f MB\n",
            rendererImageTrackNames[imageTrack],
            imageMemoryByTrack[imageTrack] / (1024.0f * 1024.0f));
    }
}

/* Source: CoDUOMP.exe 0x00504e80..0x005050a1.
 * Name and source boundary: exact same-module Mac symbol
 * R_LightScaleTexture. R_SetColorMappings owns the four lookup tables; this
 * routine selects and composes them according to output-gamma support and the
 * image's overbright policy. */
void R_LightScaleTexture(uint8_t *pixels, int32_t width, int32_t height,
                         qboolean onlyGamma, qboolean noOverbright,
                         uint32_t format)
{
    int32_t i;
    int32_t c;
    uint8_t *p;

    if (format != GL_RGBA)
        return;

    p = pixels;
    c = width * height;

    if (onlyGamma) {
        if (!glConfig.deviceSupportsGamma) {
            if (noOverbright) {
                for (i = 0; i < c; i++, p += 4) {
                    p[0] = s_gammatable[p[0]];
                    p[1] = s_gammatable[p[1]];
                    p[2] = s_gammatable[p[2]];
                }
            } else {
                for (i = 0; i < c; i++, p += 4) {
                    p[0] = s_gammaOverbrightTable[p[0]];
                    p[1] = s_gammaOverbrightTable[p[1]];
                    p[2] = s_gammaOverbrightTable[p[2]];
                }
            }
        } else if (noOverbright) {
            for (i = 0; i < c; i++, p += 4) {
                p[0] = s_inverseoverbrighttable[p[0]];
                p[1] = s_inverseoverbrighttable[p[1]];
                p[2] = s_inverseoverbrighttable[p[2]];
            }
        }
    } else {
        if (glConfig.deviceSupportsGamma) {
            if (noOverbright) {
                for (i = 0; i < c; i++, p += 4) {
                    p[0] = s_inverseoverbrighttable[s_intensitytable[p[0]]];
                    p[1] = s_inverseoverbrighttable[s_intensitytable[p[1]]];
                    p[2] = s_inverseoverbrighttable[s_intensitytable[p[2]]];
                }
            } else {
                for (i = 0; i < c; i++, p += 4) {
                    p[0] = s_intensitytable[p[0]];
                    p[1] = s_intensitytable[p[1]];
                    p[2] = s_intensitytable[p[2]];
                }
            }
        } else if (noOverbright) {
            for (i = 0; i < c; i++, p += 4) {
                p[0] = s_gammatable[s_intensitytable[p[0]]];
                p[1] = s_gammatable[s_intensitytable[p[1]]];
                p[2] = s_gammatable[s_intensitytable[p[2]]];
            }
        } else {
            for (i = 0; i < c; i++, p += 4) {
                p[0] = s_gammaOverbrightTable[s_intensitytable[p[0]]];
                p[1] = s_gammaOverbrightTable[s_intensitytable[p[1]]];
                p[2] = s_gammaOverbrightTable[s_intensitytable[p[2]]];
            }
        }
    }
}

/* Source: CoDUOMP.exe 0x005050b0..0x00505189.
 * Name and source boundary: exact same-module Mac symbol
 * GetCardMemoryAmount. RGBA8 uses the four-byte path at 0x00505125;
 * RGB5 and RGBA4 use the two-byte path at 0x0050512c. */
int GetCardMemoryAmount(int internalFormat, int width, int height)
{
    switch (internalFormat) {
    case 3:
    case 4:
    case GL_RGBA:
    case GL_RGB8:
    case GL_BGR:
    case GL_BGRA:
        return width * height * 4;
    case GL_RGB:
        return (glConfig.colorBits > 16 ? 4 : 2) * width * height;
    case GL_LUMINANCE:
        return width * height;
    case GL_RGB5:
    case GL_RGBA4:
        return width * height * 2;
    case GL_RGBA8:
        /* Preserve the four-byte storage accounting for all RGBA8 channels. */
        return width * height * 4;
    case GL_COMPRESSED_RGB_S3TC_DXT1_EXT:
    case GL_COMPRESSED_RGBA_S3TC_DXT1_EXT:
        return ((width + 3) / 4) * ((height + 3) / 4) * 8;
    case GL_COMPRESSED_RGBA_S3TC_DXT3_EXT:
    case GL_COMPRESSED_RGBA_S3TC_DXT5_EXT:
        return ((width + 3) / 4) * ((height + 3) / 4) * 16;
    default:
        return 0;
    }
}

/* Source: CoDUOMP.exe 0x005051a0..0x00505462.
 * Name and source boundary: exact same-module Mac symbol R_MipMap2. The
 * original samples a wrapping 4x4 neighborhood with the separable
 * 1,2,2,1 kernel and writes through temporary hunk storage so input samples
 * are never overwritten before their final use. */
void R_MipMap2(uint32_t *in, int32_t inWidth, int32_t inHeight)
{
    int32_t i;
    int32_t j;
    int32_t k;
    uint8_t *outpix;
    int32_t inWidthMask;
    int32_t inHeightMask;
    int32_t total;
    int32_t outWidth;
    int32_t outHeight;
    uint32_t *temp;

    outWidth = inWidth >> 1;
    outHeight = inHeight >> 1;
    temp = ri.Hunk_AllocateTempMemory(outWidth * outHeight * 4);

    inWidthMask = inWidth - 1;
    inHeightMask = inHeight - 1;

    for (i = 0; i < outHeight; i++) {
        for (j = 0; j < outWidth; j++) {
            outpix = (uint8_t *)(temp + i * outWidth + j);
            for (k = 0; k < 4; k++) {
                total =
                    1 * ((uint8_t *)&in[((i*2-1) & inHeightMask) * inWidth + ((j*2-1) & inWidthMask)])[k] +
                    2 * ((uint8_t *)&in[((i*2-1) & inHeightMask) * inWidth + ((j*2) & inWidthMask)])[k] +
                    2 * ((uint8_t *)&in[((i*2-1) & inHeightMask) * inWidth + ((j*2+1) & inWidthMask)])[k] +
                    1 * ((uint8_t *)&in[((i*2-1) & inHeightMask) * inWidth + ((j*2+2) & inWidthMask)])[k] +
                    2 * ((uint8_t *)&in[((i*2) & inHeightMask) * inWidth + ((j*2-1) & inWidthMask)])[k] +
                    4 * ((uint8_t *)&in[((i*2) & inHeightMask) * inWidth + ((j*2) & inWidthMask)])[k] +
                    4 * ((uint8_t *)&in[((i*2) & inHeightMask) * inWidth + ((j*2+1) & inWidthMask)])[k] +
                    2 * ((uint8_t *)&in[((i*2) & inHeightMask) * inWidth + ((j*2+2) & inWidthMask)])[k] +
                    2 * ((uint8_t *)&in[((i*2+1) & inHeightMask) * inWidth + ((j*2-1) & inWidthMask)])[k] +
                    4 * ((uint8_t *)&in[((i*2+1) & inHeightMask) * inWidth + ((j*2) & inWidthMask)])[k] +
                    4 * ((uint8_t *)&in[((i*2+1) & inHeightMask) * inWidth + ((j*2+1) & inWidthMask)])[k] +
                    2 * ((uint8_t *)&in[((i*2+1) & inHeightMask) * inWidth + ((j*2+2) & inWidthMask)])[k] +
                    1 * ((uint8_t *)&in[((i*2+2) & inHeightMask) * inWidth + ((j*2-1) & inWidthMask)])[k] +
                    2 * ((uint8_t *)&in[((i*2+2) & inHeightMask) * inWidth + ((j*2) & inWidthMask)])[k] +
                    2 * ((uint8_t *)&in[((i*2+2) & inHeightMask) * inWidth + ((j*2+1) & inWidthMask)])[k] +
                    1 * ((uint8_t *)&in[((i*2+2) & inHeightMask) * inWidth + ((j*2+2) & inWidthMask)])[k];
                outpix[k] = total / 36;
            }
        }
    }

    Com_Memcpy(in, temp, outWidth * outHeight * 4);
    ri.Hunk_FreeTempMemory(temp);
}

/* Source: CoDUOMP.exe 0x00505470..0x00505519.
 * Name and source boundary: exact same-module Mac symbol R_MipMap8. */
void R_MipMap8(uint8_t *in, int32_t width, int32_t height)
{
    int32_t i;
    int32_t j;
    uint8_t *out;
    int32_t row;

    if (width == 1 && height == 1)
        return;

    row = width;
    out = in;
    width >>= 1;
    height >>= 1;

    if (width == 0 || height == 0) {
        width += height; /* get largest */
        for (i = 0; i < width; i++, out++, in += 2)
            out[0] = (in[0] + in[1]) >> 1;
        return;
    }

    for (i = 0; i < height; i++, in += row) {
        for (j = 0; j < width; j++, out++, in += 2)
            out[0] = (in[0] + in[1] + in[row] + in[row + 1]) >> 2;
    }
}

/* Source: CoDUOMP.exe 0x00505520..0x00505acf.
 * Name and source boundary: exact same-module Mac symbol R_MipMap. Custom
 * mip names use the mutable "#N" suffix carried by UploadImage: this routine
 * advances it before asking R_LoadImage for the next level. Compressed images
 * already contain their mip chain, so their result advances over one packed
 * level rather than modifying its bytes. */
uint8_t *R_MipMap(char *name, uint8_t *in,
                  int32_t width, int32_t height, uint32_t format,
                  renderer_image_load_mode_t loadMode)
{
    int i, j;
    uint8_t *pixels;
    uint8_t *out;
    int row;
    char *mip;
    float centerWeight;
    float neighborWeight;

    switch (format) {
    case GL_LUMINANCE:
        R_MipMap8(in, width, height);
        return in;
    case GL_COMPRESSED_RGB_S3TC_DXT1_EXT:
    case GL_COMPRESSED_RGBA_S3TC_DXT1_EXT:
    case GL_COMPRESSED_RGBA_S3TC_DXT3_EXT:
    case GL_COMPRESSED_RGBA_S3TC_DXT5_EXT:
        return in + GetCardMemoryAmount(format, width, height);
    case GL_RGBA:
        break;
    default:
        return in;
    }

    mip = strstr(name, "#");
    if (mip) {
        char suffix[R_MIP_SUFFIX_SIZE];
        char *end;
        int mipLevel;
        uint8_t *pic;
        uint16_t mipWidth;
        uint16_t mipHeight;
        uint32_t mipFormat;
        qboolean mipMapsAvailable;

        /* Retail 0x5055b0..0x5055cf rewrites the mip number in place in
         * the caller's name with sprintf and copies the suffix into a
         * 64-byte local, both without bounds. */
        /* Retail 0x0050557c..0x005055a0 scans the mip number with isdigit
         * (0x0056cf00, ctype mask 4), not isalnum. */
        end = mip + 1;
        while (isdigit(*end))
            end++;
        strcpy(suffix, end);
        *end = 0;
        mipLevel = atoi(mip + 1) + 1;
        sprintf(mip + 1, "%i%s", mipLevel, suffix);

        R_LoadImage(name, &pic, &mipWidth, &mipHeight, &mipFormat,
                    &mipMapsAvailable, loadMode);
        if (pic) {
            if (mipWidth == (width + 1) >> 1 &&
                mipHeight == (height + 1) >> 1) {
                Com_Memcpy(in, pic, mipWidth * mipHeight * 4);
                return in;
            }
            ri.Printf(R_PRINT_WARNING, "WARNING: custom mipmap image '%s' should have dimensions %i x %i instead of %i x %i, refusing to load\n",
                      name, (width + 1) >> 1, (height + 1) >> 1,
                      mipWidth, mipHeight);
        }
    }

    if (!r_simpleMipMaps->integer) {
        R_MipMap2((uint32_t *)in, width, height);
        return in;
    }

    if (width == 1 && height == 1)
        return in;

    row = width * 4;
    out = in;
    width >>= 1;
    height >>= 1;
    pixels = in;

    if (width == 0 || height == 0) {
        width += height; /* get largest */
        for (i = 0; i < width; i++, out += 4, in += 8) {
            out[0] = (in[0] + in[4]) >> 1;
            out[1] = (in[1] + in[5]) >> 1;
            out[2] = (in[2] + in[6]) >> 1;
            out[3] = (in[3] + in[7]) >> 1;
        }
        return pixels;
    }

    centerWeight = r_weightMipMaps->value;
    if (centerWeight <= 0.0f || centerWeight > 1.0f) {
        for (i = 0; i < height; i++, in += row) {
            for (j = 0; j < width; j++, out += 4, in += 8) {
                /* Retail 0x0050595a adds in[0] before in[row]. */
                out[0] = (in[0] + in[row + 0] + in[4] + in[row + 4]) >> 2;
                out[1] = (in[1] + in[5] + in[row + 1] + in[row + 5]) >> 2;
                out[2] = (in[2] + in[6] + in[row + 2] + in[row + 6]) >> 2;
                out[3] = (in[3] + in[7] + in[row + 3] + in[row + 7]) >> 2;
            }
        }
    } else {
        neighborWeight = (1.0f - centerWeight) * 0.25f;
        for (i = 0; i < height; i++, in += row) {
            for (j = 0; j < width; j++, out += 4, in += 8) {
                out[0] = (in[0] + in[4] + in[row + 0] + in[row + 4]) * neighborWeight + in[0] * centerWeight;
                out[1] = (in[1] + in[5] + in[row + 1] + in[row + 5]) * neighborWeight + in[1] * centerWeight;
                out[2] = (in[2] + in[6] + in[row + 2] + in[row + 6]) * neighborWeight + in[2] * centerWeight;
                out[3] = (in[3] + in[7] + in[row + 3] + in[row + 7]) * neighborWeight + in[3] * centerWeight;
            }
        }
    }

    return pixels;
}

/* Source: CoDUOMP.exe 0x00505ad0..0x00505b35.
 * Name and source boundary: exact same-module Mac symbol
 * R_BlendOverTexture_RGBA. Alpha itself is deliberately left unchanged. */
void R_BlendOverTexture_RGBA(uint8_t *pixels, int32_t pixelCount,
                             const uint8_t blendColor[4])
{
    const int32_t alpha = blendColor[3];
    const int32_t inverseAlpha = 255 - alpha;
    const int32_t red = blendColor[0] * alpha;
    const int32_t green = blendColor[1] * alpha;
    const int32_t blue = blendColor[2] * alpha;
    int32_t pixelIndex;

    for (pixelIndex = 0; pixelIndex < pixelCount; ++pixelIndex) {
        pixels[0] = (uint8_t)((pixels[0] * inverseAlpha + red) >> 8);
        pixels[1] = (uint8_t)((pixels[1] * inverseAlpha + green) >> 8);
        pixels[2] = (uint8_t)((pixels[2] * inverseAlpha + blue) >> 8);
        pixels += 4;
    }
}

/* Source: CoDUOMP.exe 0x00505b40..0x00505c9c.
 * Name and source boundary: exact same-module Mac symbol
 * R_BlendOverTexture_S3TC. DXT1 preserves endpoint order unconditionally;
 * DXT3/5 swap endpoints when blending reverses their ordering and remap the
 * two direct-color selector values exactly as the original bit operation. */
void R_BlendOverTexture_S3TC(uint8_t *blocks, int32_t pixelCount,
                             const uint8_t blendColor[4],
                             int32_t blockStride)
{
    renderer_dxt_color_block_t *block;
    int32_t pixelIndex;
    int32_t colorIndex;
    int32_t alpha;
    int32_t inverseAlpha;
    /* Retail's frame (0x00505b40, sub esp,0x34) holds a 12-byte block above
     * the three colour arrays: only the green term stays in memory
     * ([esp+0x3c], 0x00505b79/0x00505be1); red and blue are promoted to
     * EBX/EBP but keep their array home. */
    int32_t blend[3];
    uint16_t oldColors[2];
    uint16_t newColors[2];
    int32_t red[2];
    int32_t green[2];
    int32_t blue[2];

    alpha = blendColor[3];
    blend[0] = (blendColor[0] >> 3 << 11) * alpha;
    blend[1] = (blendColor[1] >> 2 << 5) * alpha;
    blend[2] = (blendColor[2] >> 3) * alpha;
    inverseAlpha = 255 - alpha;

    for (pixelIndex = 0; pixelIndex < pixelCount; pixelIndex += 16) {
        block = (renderer_dxt_color_block_t *)blocks;
        for (colorIndex = 0; colorIndex < 2; ++colorIndex) {
            oldColors[colorIndex] = ((uint16_t *)blocks)[colorIndex];
            red[colorIndex] = ((oldColors[colorIndex] & 0xf800) * inverseAlpha + blend[0]) >> 8 & 0xf800;
            green[colorIndex] = ((oldColors[colorIndex] & 0x07e0) * inverseAlpha + blend[1]) >> 8 & 0x07e0;
            blue[colorIndex] = ((oldColors[colorIndex] & 0x001f) * inverseAlpha + blend[2]) >> 8 & 0x001f;
            /* Retail 0x00505bfa..0x00505c06 builds the colour green, then
             * blue, then red; that IL order also gives the colour arrays
             * their homes (green +0x20, blue +0x28, red +0x30). */
            newColors[colorIndex] = (uint16_t)green[colorIndex];
            newColors[colorIndex] |= blue[colorIndex];
            newColors[colorIndex] |= red[colorIndex];
        }

        if (blockStride == 8 ||
            (oldColors[1] < oldColors[0]) == (newColors[1] < newColors[0])) {
            block->color0 = newColors[0];
            block->color1 = newColors[1];
        } else {
            block->color0 = newColors[1];
            block->color1 = newColors[0];
            block->colorIndices ^= (~block->colorIndices >> 1) & 0x55555555;
        }
        blocks += blockStride;
    }
}

/* Source: CoDUOMP.exe 0x00505ca0..0x00505cf6.
 * Name and source boundary: exact same-module Mac symbol
 * R_BlendOverTexture. */
void R_BlendOverTexture(uint8_t *pixels, int32_t pixelCount,
                        const uint8_t blendColor[4], uint32_t format)
{
    switch (format) {
    case GL_RGBA:
        R_BlendOverTexture_RGBA(pixels, pixelCount, blendColor);
        break;
    case GL_COMPRESSED_RGB_S3TC_DXT1_EXT:
    case GL_COMPRESSED_RGBA_S3TC_DXT1_EXT:
        R_BlendOverTexture_S3TC(pixels, pixelCount, blendColor, 8);
        break;
    case GL_COMPRESSED_RGBA_S3TC_DXT3_EXT:
    case GL_COMPRESSED_RGBA_S3TC_DXT5_EXT:
        R_BlendOverTexture_S3TC(pixels + 8, pixelCount, blendColor, 16);
        break;
    default:
        break;
    }
}

/* Source: CoDUOMP.exe 0x00505d00..0x00505d62.
 * Name and source boundary: exact same-module Mac symbol R_TexImage2D. */
void R_TexImage2D(uint32_t target, int32_t level,
                  int internalFormat, int32_t width, int32_t height,
                  uint32_t format, const uint8_t *pixels)
{
    (void)qglGetError();
    if (internalFormat >= GL_COMPRESSED_RGB_S3TC_DXT1_EXT &&
        internalFormat <= GL_COMPRESSED_RGBA_S3TC_DXT5_EXT) {
        qglCompressedTexImage2DARB(
            target, level, internalFormat, width, height, 0,
            GetCardMemoryAmount(internalFormat, width, height), pixels);
    } else {
        qglTexImage2D(target, level, internalFormat,
                      width, height, 0, format, GL_UNSIGNED_BYTE, pixels);
    }
    (void)qglGetError();
}

/* Source: CoDUOMP.exe 0x00505d70..0x00505e2e.
 * Name and source boundary: exact same-module Mac symbol PickInternalFormat.
 * The Windows jump table has distinguished color-depth cases only for 15/16,
 * 24, and 32 bits; other values continue through the alpha scan. Ordinary
 * texture storage follows r_texturebits independently of framebuffer depth. */
uint32_t PickInternalFormat(const uint8_t *pixels, uint32_t format,
                            int32_t width, int32_t height,
                            uint32_t flags, qboolean isLightmap)
{
    int32_t samples;
    int32_t pixelCount;
    int32_t pixelIndex;

    if (format != GL_RGBA)
        return format;
    if (isLightmap)
        return GL_RGBA8;

    if ((flags & IMAGE_FLAG_COLOR_DEPTH) != 0) {
        switch (glConfig.colorBits) {
        case 32:
            return GL_RGBA;
        case 24:
            return GL_RGB;
        case 15:
        case 16:
            return GL_RGB5;
        default:
            break;
        }
    }

    pixelCount = width * height;
    samples = 3;
    for (pixelIndex = 0; pixelIndex < pixelCount; ++pixelIndex) {
        if (pixels[pixelIndex * 4 + 3] != 255) {
            samples = 4;
            break;
        }
    }

    if (samples == 3) {
        if (r_texturebits->integer == 16)
            return GL_RGB5;
        if (r_texturebits->integer == 32)
            return GL_RGB8;
        return 3;
    }

    if (r_texturebits->integer == 16)
        return GL_RGBA4;
    if (r_texturebits->integer == 32)
        return GL_RGBA8;
    return 4;
}

/* Source: CoDUOMP.exe 0x00505e60..0x0050625a.
 * Name and source boundary: exact same-module Mac symbol UploadImage. The
 * card-memory result counts every GL level actually uploaded. Texture-memory
 * accounting deliberately omits the first requested source mips according to
 * the original 2-picmip rule; it is therefore not just an alias of the card
 * allocation total. */
qboolean UploadImage(const char *name, uint8_t *pixels,
                     uint32_t textureTarget, uint32_t uploadTarget,
                     uint32_t format, int32_t width, int32_t height,
                     uint32_t flags, qboolean isLightmap,
                     int32_t *internalFormat, uint16_t *uploadWidth,
                     uint16_t *uploadHeight, int32_t *cardMemory,
                     int32_t *textureMemory)
{
    char mipName[MAX_QPATH];
    int32_t picmip;
    int32_t textureMipSkips;
    int32_t scaledWidth;
    int32_t scaledHeight;
    uint32_t selectedInternalFormat;
    int32_t levelMemory;
    int32_t mipLevel;

    strcpy(mipName, name);
    *cardMemory = 0;
    *textureMemory = 0;

    if ((width & (width - 1)) != 0 ||
        (height & (height - 1)) != 0) {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: image '%s' is %i x %i, which is not a power of "
                  "2 on both sides\n",
                  name, width, height);
        return qfalse;
    }

    picmip = R_PicmipForImageFlags(flags);
    if ((flags & IMAGE_FLAG_ALLOW_PICMIP) != 0) {
        textureMipSkips = 2 - picmip < 0 ? 0 : 2 - picmip;
    } else {
        textureMipSkips = 0;
    }

    scaledWidth = width >> picmip;
    scaledHeight = height >> picmip;
    while (scaledWidth > glConfig.maxTextureSize ||
           scaledHeight > glConfig.maxTextureSize) {
        scaledWidth >>= 1;
        scaledHeight >>= 1;
    }
    if (scaledWidth < 1)
        scaledWidth = 1;
    if (scaledHeight < 1)
        scaledHeight = 1;

    selectedInternalFormat =
        PickInternalFormat(pixels, format, width, height,
                           flags, isLightmap);

    /* Retail 0x00505f43..0x00505fbf: an unscaled image without mipmaps
     * uploads level 0 and goes straight to the filter selection; a scaled
     * image first shrinks the source with R_MipMap. */
    if (scaledWidth == width && scaledHeight == height) {
        if ((flags & IMAGE_FLAG_MIPMAP) == 0) {
            R_TexImage2D(uploadTarget, 0, selectedInternalFormat,
                         scaledWidth, scaledHeight, format, pixels);

            *uploadWidth = scaledWidth;
            *uploadHeight = scaledHeight;
            *internalFormat = selectedInternalFormat;
            levelMemory = GetCardMemoryAmount(selectedInternalFormat, scaledWidth, scaledHeight);
            *cardMemory += levelMemory;
            *textureMemory += levelMemory;
            goto done;
        }
    } else {
        while (width > scaledWidth || height > scaledHeight) {
            pixels = R_MipMap(mipName, pixels, width, height,
                              format, R_IMAGE_LOAD_PIXELS);
            if (pixels == NULL)
                return qfalse;

            width >>= 1;
            height >>= 1;
            if (width < 1)
                width = 1;
            if (height < 1)
                height = 1;
        }
    }

    /* 0x00506062 passes the raw no-overbright flag bit. */
    R_LightScaleTexture(pixels, scaledWidth, scaledHeight,
                        !(flags & IMAGE_FLAG_MIPMAP),
                        flags & IMAGE_FLAG_NO_OVERBRIGHT, format);

    *uploadWidth = scaledWidth;
    *uploadHeight = scaledHeight;
    *internalFormat = selectedInternalFormat;
    levelMemory = GetCardMemoryAmount(selectedInternalFormat, scaledWidth, scaledHeight);
    *cardMemory += levelMemory;
    if (textureMipSkips != 0) {
        if ((flags & IMAGE_FLAG_MIPMAP) != 0) {
            --textureMipSkips;
            goto upload;
        }
        levelMemory >>= textureMipSkips * 2;
    }
    *textureMemory += levelMemory;

upload:
    R_TexImage2D(uploadTarget, 0, selectedInternalFormat,
                 scaledWidth, scaledHeight, format, pixels);

    if ((flags & IMAGE_FLAG_MIPMAP) != 0) {
        mipLevel = 0;
        while (scaledWidth > 1 || scaledHeight > 1) {
            pixels = R_MipMap(mipName, pixels, scaledWidth, scaledHeight,
                              format, R_IMAGE_LOAD_PIXELS);
            if (pixels == NULL)
                return qfalse;

            scaledWidth >>= 1;
            scaledHeight >>= 1;
            if (scaledWidth < 1)
                scaledWidth = 1;
            if (scaledHeight < 1)
                scaledHeight = 1;
            ++mipLevel;

            levelMemory = GetCardMemoryAmount(selectedInternalFormat, scaledWidth, scaledHeight);
            *cardMemory += levelMemory;
            if (textureMipSkips != 0)
                --textureMipSkips;
            else
                *textureMemory += levelMemory;

            if (r_colorMipLevels->integer != 0)
                R_BlendOverTexture(pixels, scaledWidth * scaledHeight, mipBlendColors[mipLevel], format);
            R_TexImage2D(uploadTarget, mipLevel, selectedInternalFormat,
                         scaledWidth, scaledHeight, format, pixels);
        }
    }

done:
    if ((flags & IMAGE_FLAG_MIPMAP) != 0) {
        qglTexParameteri(textureTarget, GL_TEXTURE_MIN_FILTER,
                         rendererTextureMinFilter);
        qglTexParameteri(textureTarget, GL_TEXTURE_MAG_FILTER,
                         rendererTextureMagFilter);
    } else {
        qglTexParameteri(textureTarget, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        qglTexParameteri(textureTarget, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    GL_CheckErrors("uploading an image");
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00506260..0x0050633a.
 * Name and source boundary: exact same-module Mac symbol R_AllocImage. The
 * engine hunk owns image records for the renderer lifetime; only the two
 * upload-accounting fields are initialized here because the original does
 * not blanket-clear the record. */
image_t *R_AllocImage(const char *name, uint32_t target,
                      int32_t width, int32_t height, uint32_t flags,
                      int32_t imageTrack)
{
    image_t *image;
    int32_t hash;
    if (strlen(name) >= R_IMAGE_NAME_SIZE)
        ri.Error(ERR_DROP,
                 "\x15R_AllocImage: \"%s\" is too long\n", name);
    if (tr.imageCount == R_MAX_IMAGES)
        ri.Error(ERR_DROP,
                 "\x15R_AllocImage: MAX_DRAWIMAGES hit\n");

    tr.images[tr.imageCount] = ri.Hunk_Alloc(sizeof(*image));
    image = tr.images[tr.imageCount];
    image->texnum = tr.imageCount + R_IMAGE_FIRST_TEXTURE_ID;
    ++tr.imageCount;

    strcpy(image->imgName, name);
    image->width = (uint16_t)width;
    image->height = (uint16_t)height;
    image->flags = flags;
    image->target = target;
    image->cardMemory = 0;
    image->textureMemory = 0;

    hash = generateHashValue(name);
    image->hashNext = hashTable[hash];
    hashTable[hash] = image;
    image->imageTrack = (renderer_image_track_t)imageTrack;
    return image;
}

/* Source: CoDUOMP.exe 0x00506340..0x0050637f.
 * Name and source boundary: exact same-module Mac symbol R_DeleteImage. */
void R_DeleteImage(image_t *image)
{
    if (glState.currenttextures[glState.currenttmu] == image->texnum) {
        qglBindTexture(image->target, 0);
        glState.currenttextures[glState.currenttmu] = 0;
    }
    qglDeleteTextures(1, &image->texnum);
}

/* Source: CoDUOMP.exe 0x00506380..0x005063dd.
 * Name and source boundary: exact same-module Mac symbol R_FreeImage.
 * Hunk-owned image record storage itself is not individually freed. */
void R_FreeImage(image_t *image)
{
    const int32_t hash = generateHashValue(image->imgName);

    hashTable[hash] = image->hashNext;
    --tr.imageCount;
    R_DeleteImage(image);
}

/* Source: CoDUOMP.exe 0x005063e0..0x00506677.
 *
 * Name and source boundary: exact same-module Mac symbol
 * R_CreateImageInternal. UploadImage remains its separately bounded original
 * callee; the image target and upload target are distinct for cube-map faces.
 */
qboolean R_CreateImageInternal(image_t *image, uint8_t *pixels,
                               uint32_t uploadTarget, uint32_t format,
                               const float *colorScale)
{
    qboolean isLightmap = qfalse;
    int32_t pixelIndex;
    int32_t cardMemory;
    int32_t textureMemory;

    if (!strncmp(image->imgName, "*lightmap", 9))
        isLightmap = qtrue;

    if (colorScale != NULL) {
        for (pixelIndex = 0; pixelIndex < image->width * image->height;
             ++pixelIndex) {
            pixels[pixelIndex * 4 + 0] = (uint8_t)__min(255, __max(0, pixels[pixelIndex * 4 + 0] * colorScale[0]));
            pixels[pixelIndex * 4 + 1] = (uint8_t)__min(255, __max(0, pixels[pixelIndex * 4 + 1] * colorScale[1]));
            pixels[pixelIndex * 4 + 2] = (uint8_t)__min(255, __max(0, pixels[pixelIndex * 4 + 2] * colorScale[2]));
            pixels[pixelIndex * 4 + 3] = (uint8_t)__min(255, __max(0, pixels[pixelIndex * 4 + 3] * colorScale[3]));
        }
    }

    GL_Bind(image);

    /* 0x005065b1..0x005065ed passes both outputs uninitialized; UploadImage
     * clears them before any other work. */
    if (UploadImage(image->imgName, pixels, image->target, uploadTarget,
                    format, image->width, image->height, image->flags,
                    isLightmap, &image->internalFormat,
                    &image->uploadWidth, &image->uploadHeight,
                    &cardMemory, &textureMemory) == qfalse) {
        return qfalse;
    }

    image->cardMemory += cardMemory;
    image->textureMemory += textureMemory;
    tr.imageMemory += cardMemory;
    qglTexParameteri(image->target, GL_TEXTURE_WRAP_S,
                     (image->flags & IMAGE_FLAG_CLAMP_S) != 0
                         ? GL_CLAMP_TO_EDGE : GL_REPEAT);
    qglTexParameteri(image->target, GL_TEXTURE_WRAP_T,
                     (image->flags & IMAGE_FLAG_CLAMP_T) != 0
                         ? GL_CLAMP_TO_EDGE : GL_REPEAT);
    return qtrue;
}

/* Source: CoDUOMP.exe 0x00506680..0x0050670d.
 * Name and source boundary: exact same-module Mac symbol R_CreateImage. The
 * delayed-upload branch records the active model image group instead of
 * creating a GL texture; the later sheet builder consumes those fields. */
image_t *R_CreateImage(const char *name, uint8_t *pixels,
                       int32_t width, int32_t height, uint32_t format,
                       uint32_t flags, int32_t imageTrack,
                       const float *colorScale)
{
    image_t *image = R_AllocImage(name, GL_TEXTURE_2D, width, height,
                                  flags, imageTrack);

    if ((flags & IMAGE_FLAG_DELAYED_UPLOAD) != 0) {
        if (format == GL_RGBA || (width >= 4 && height >= 4)) {
            image->internalFormat = format;
            image->link.delayedShader = NULL;
            image->state.delay.group = tr.delayedImageGroup;
            image->state.delay.groupTriCount =
                tr.delayedImageGroupTriCount;
            return image;
        }

        image->flags &= ~IMAGE_FLAG_DELAYED_UPLOAD;
        tr.delayedImageCount = (int32_t)(
            (uint32_t)tr.delayedImageCount - 1u);
    }

    if (R_CreateImageInternal(image, pixels, GL_TEXTURE_2D,
                              format, colorScale) == qfalse) {
        R_FreeImage(image);
        image = NULL;
    }
    return image;
}

/* Source: CoDUOMP.exe 0x00506710..0x005067b5.
 * Name: same-module Mac symbol TransposeDDSBlockDXT1. The explicit byte
 * packing preserves the DDS little-endian selector layout on every host. */
void TransposeDDSBlockDXT1(const uint8_t source[8], uint8_t destination[8])
{
    memcpy(destination, source, 4);
    destination[4] = (source[4] & 0x03) | ((source[5] & 0x03) << 2) |
                     ((source[6] & 0x03) << 4) | ((source[7] & 0x03) << 6);
    destination[5] = ((source[4] >> 2) & 0x03) | (source[5] & 0x0c) |
                     ((source[6] & 0x0c) << 2) | ((source[7] & 0x0c) << 4);
    destination[6] = ((source[4] >> 4) & 0x03) | ((source[5] >> 2) & 0x0c) |
                     (source[6] & 0x30) | ((source[7] & 0x30) << 2);
    destination[7] = ((source[4] >> 6) & 0x03) | ((source[5] >> 4) & 0x0c) |
                     ((source[6] >> 2) & 0x30) | (source[7] & 0xc0);
}

/* Source: CoDUOMP.exe 0x005067c0..0x00506850.
 * Name: same-module Mac symbol TransposeDDSBlockDXT3. */
void TransposeDDSBlockDXT3(const uint8_t source[16],
                           uint8_t destination[16])
{
    TransposeDDSBlockDXT1(source + 8, destination + 8);
    destination[0] = (source[2] << 4) | (source[0] & 0x0f);
    destination[1] = (source[4] & 0x0f) | (source[6] << 4);
    destination[2] = (source[2] & 0xf0) | (source[0] >> 4);
    destination[3] = (source[6] & 0xf0) | (source[4] >> 4);
    destination[4] = (source[1] & 0x0f) | (source[3] << 4);
    destination[5] = (source[5] & 0x0f) | (source[7] << 4);
    destination[6] = (source[3] & 0xf0) | (source[1] >> 4);
    destination[7] = (source[7] & 0xf0) | (source[5] >> 4);
}

/* Source: CoDUOMP.exe 0x00506860..0x00506986.
 * Name: same-module Mac symbol TransposeDDSBlockDXT5. */
void TransposeDDSBlockDXT5(const uint8_t source[16],
                           uint8_t destination[16])
{
    /* Retail 0x00506879..0x0050689c fills three bytes of each input dword;
     * the fourth byte is never initialized and every mask below ignores it.
     * The two input and two output selector dwords share one 16-byte frame
     * array (0x00506882..0x00506939), so the outputs are stored and read
     * back from memory. */
    /* Byte and dword views of one 16-byte frame union: retail reloads the
     * input dwords from memory inside the selector expressions (0x005068e4)
     * and reads each output byte from its dword with a shift (0x00506944). */
    union {
        uint8_t bytes[16];
        uint32_t words[4];
    } selectors;

    TransposeDDSBlockDXT1(source + 8, destination + 8);
    selectors.bytes[0] = source[2];
    selectors.bytes[1] = source[3];
    selectors.bytes[2] = source[4];
    selectors.bytes[4] = source[5];
    selectors.bytes[5] = source[6];
    selectors.bytes[6] = source[7];
    selectors.words[2] = ((((((selectors.words[1] & 0x38) << 6) | (selectors.words[0] & 0x38)) << 3) | (selectors.words[1] & 0x38007)) << 6) | (((selectors.words[1] & 0x7000) | ((selectors.words[0] >> 6) & 0x1c0)) >> 3) | (selectors.words[0] & 0x38007);
    selectors.words[3] = (((((selectors.words[0] >> 6) & 0x7000) | (selectors.words[1] & 0x1c0000)) >> 3 | (selectors.words[0] & 0xe001c0)) >> 6) | ((((selectors.words[1] & 0xe00) << 6) | (selectors.words[0] & 0xe00)) << 3) | (selectors.words[1] & 0xe001c0);
    destination[0] = source[0];
    destination[1] = source[1];
    destination[2] = selectors.bytes[8];
    destination[3] = selectors.bytes[9];
    destination[4] = selectors.bytes[10];
    destination[5] = selectors.bytes[12];
    destination[6] = selectors.bytes[13];
    destination[7] = selectors.bytes[14];
}

/* Source: CoDUOMP.exe 0x00506990..0x00506b7d.
 * Name and source boundary: exact same-module Mac symbol LoadDDS. A metadata-
 * only request reads and closes just the 128-byte header. Pixel-loading keeps
 * the tracked file allocation alive because the returned compressed data is a
 * view beginning immediately after that header. */
void LoadDDS(const char *name, uint8_t **pixels,
             uint16_t *width, uint16_t *height, uint32_t *format,
             qboolean *mipMapsAvailable,
             renderer_image_load_mode_t loadMode)
{
    renderer_dds_header_t localHeader;
    renderer_dds_header_t *header;
    int32_t fileSize;
    void *fileBuffer;
    int32_t fileHandle;

    /* 0x00506990: the handle and the buffer pointer have separate frame
     * slots (0x88 frame), so both are function-scope locals. */
    if (loadMode == R_IMAGE_LOAD_METADATA) {
        /* 0x005069a5..0x005069b8: a short file returns without closing
         * the handle. */
        fileSize = ri.FS_FOpenFileByMode(name, &fileHandle, FS_READ);
        if (fileSize <= R_DDS_DATA_OFFSET)
            return;
        ri.FS_Read(&localHeader, sizeof(localHeader), fileHandle);
        ri.FS_FCloseFile(fileHandle);
        header = &localHeader;
    } else {
        fileSize = R_ReadFile(name, &fileBuffer);
        if (fileSize <= R_DDS_DATA_OFFSET)
            return;
        header = fileBuffer;
    }

    if (header->magic != R_DDS_MAGIC)
        return;

    switch (header->pixelFormat.fourCC) {
    case R_DDS_FOURCC_DXT1:
        *format = GL_COMPRESSED_RGBA_S3TC_DXT1_EXT;
        break;
    case R_DDS_FOURCC_DXT3:
        *format = GL_COMPRESSED_RGBA_S3TC_DXT3_EXT;
        break;
    case R_DDS_FOURCC_DXT5:
        *format = GL_COMPRESSED_RGBA_S3TC_DXT5_EXT;
        break;
    default:
        return;
    }

    /* 0x00506a6a tests the header size only after *format is set. */
    if (header->size != R_DDS_HEADER_SIZE)
        return;

    /* R_IsPowerOfTwo (0x004f70f0, renderer_shader_parse.c) is inlined here;
     * the width argument stays live in ECX for the warning (0x00506a74). */
    if (!R_IsPowerOfTwo(header->width) || !R_IsPowerOfTwo(header->height)) {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: image '%s' is %i x %i, which is not a power of "
                  "2 on both sides\n",
                  name, header->width, header->height);
        *format = 0;
        return;
    }

    *mipMapsAvailable = qfalse;
    if (header->mipMapCount != 0 && header->mipMapCount != 1) {
        if (1 << header->mipMapCount !=
            (header->width > header->height ? header->width
                                            : header->height) * 2) {
            ri.Printf(R_PRINT_WARNING,
                      "WARNING: image '%s' does not have the correct number "
                      "of mipmaps",
                      name);
            *format = 0;
            return;
        }
        *mipMapsAvailable = qtrue;
    }

    if (header->width > R_DDS_MAX_DIMENSION ||
        header->height > R_DDS_MAX_DIMENSION) {
        ri.Printf(R_PRINT_WARNING,
                  "WARNING: image '%s' is greater than %i on one or more "
                  "axes",
                  name, R_DDS_MAX_DIMENSION);
        *format = 0;
        return;
    }

    *width = header->width;
    *height = header->height;
    if (loadMode != R_IMAGE_LOAD_METADATA)
        *pixels = (uint8_t *)header + R_DDS_DATA_OFFSET;
}

/* Source: CoDUOMP.exe 0x00506b80..0x005070ba.
 * Name and source boundary: exact same-module Mac symbol LoadTGA. TGA stores
 * color channels as BGR(A); this decoder produces RGBA and honors the vertical
 * origin bit through destination strides. R_IMAGE_LOAD_TILE additionally
 * transposes portrait images during the copy, matching LoadImageTile's sole
 * use of mode 2. The twelve LittleShort calls are Mac's lhbrx; the tr_image unit's LittleShort static is
 * retail 0x00504730. */
void LoadTGA(const char *name, uint8_t **pixels,
             uint16_t *width, uint16_t *height, uint32_t *format,
             renderer_image_load_mode_t loadMode)
{
    /* Retail loads the header width and height as 16-bit values
     * (0x00506ceb/0x00506cf0: dword loads, `mov cx,bx`, then movzx for the
     * products) and keeps the 16-bit height for the tile swap (0x00506dc2). */
    unsigned short columns, rows;
    int numPixels;
    uint8_t *pixbuf;
    int row, column;
    uint8_t *buf_p;
    uint8_t *buffer;
    TargaHeader targa_header;
    uint8_t *targa_rgba;
    int pixelStride;
    int rowAdvance;

    if (!loadMode) {
        int f;

        /* Retail 0x506ba2 returns on a short file without closing it. */
        if (ri.FS_FOpenFileByMode(name, &f, FS_READ) < TGA_HEADER_SIZE)
            return;
        ri.FS_Read(&targa_header, TGA_HEADER_SIZE, f);
        ri.FS_FCloseFile(f);
        /* Mac LoadTGA swaps the six header shorts in place here (lhbrx 0x6bcfc..0x6bd68). */
        targa_header.colormap_index = LittleShort(targa_header.colormap_index);
        targa_header.colormap_length = LittleShort(targa_header.colormap_length);
        targa_header.x_origin = LittleShort(targa_header.x_origin);
        targa_header.y_origin = LittleShort(targa_header.y_origin);
        targa_header.width = LittleShort(targa_header.width);
        targa_header.height = LittleShort(targa_header.height);
        buf_p = NULL;
    } else {
        R_ReadFile(name, (void **)&buffer);
        if (!buffer)
            return;

        buf_p = buffer;

        targa_header.id_length = *buf_p++;
        targa_header.colormap_type = *buf_p++;
        targa_header.image_type = *buf_p++;

        targa_header.colormap_index = LittleShort(*(short *)buf_p);
        buf_p += 2;
        targa_header.colormap_length = LittleShort(*(short *)buf_p);
        buf_p += 2;
        targa_header.colormap_size = *buf_p++;
        targa_header.x_origin = LittleShort(*(short *)buf_p);
        buf_p += 2;
        targa_header.y_origin = LittleShort(*(short *)buf_p);
        buf_p += 2;
        targa_header.width = LittleShort(*(short *)buf_p);
        buf_p += 2;
        targa_header.height = LittleShort(*(short *)buf_p);
        buf_p += 2;
        targa_header.pixel_size = *buf_p++;
        targa_header.attributes = *buf_p++;
    }

    if (targa_header.image_type != 2 && targa_header.image_type != 10 &&
        targa_header.image_type != 3) {
        ri.Error(ERR_DROP, "\x15LoadTGA: %s Only type 2 (RGB), 3 (gray), and 10 (RGB) TGA images supported\n", name);
    }

    /* Retail format 0x5b6da0 spells the conversion "% c" (no 's'). */
    if (targa_header.colormap_type != 0)
        ri.Error(ERR_DROP, "\x15LoadTGA: % colormaps not supported\n", name);

    if ((targa_header.pixel_size != 32 && targa_header.pixel_size != 24) &&
        targa_header.image_type != 3) {
        ri.Error(ERR_DROP, "\x15LoadTGA: %s Only 32 or 24 bit images supported (no colormaps)\n", name);
    }

    columns = targa_header.width;
    rows = targa_header.height;
    numPixels = columns * rows;

    *width = targa_header.width;
    *height = targa_header.height;
    *format = GL_RGBA;

    if (!loadMode)
        return;

    /* Mac LoadTGA 0x6bf0c/0x6bf1c sets the stride in each arm; MSVC still
     * stores it once before the test (0x00506d39), and this form gives
     * retail's stride and row homes ([esp+0x1c], [esp+0x20]). */
    if (targa_header.attributes & 0x20) {
        pixelStride = 4;
        rowAdvance = 0;
    } else {
        pixelStride = 4;
        rowAdvance = -columns * 8;
    }

    targa_rgba = R_AllocTempMemory(numPixels * 4, "LoadTGA");
    *pixels = targa_rgba;

    pixbuf = targa_rgba;
    if (rowAdvance < 0)
        pixbuf += (rows - 1) * columns * 4;

    if (loadMode == R_IMAGE_LOAD_TILE && *width < *height) {
        *width = rows;
        *height = columns;
        pixbuf = targa_rgba;
        /* 0x00506dda/0x00506df9: each arm forms the transposed stride. */
        if (targa_header.attributes & 0x20) {
            pixelStride = rows * 4;
            rowAdvance = 4 - columns * pixelStride;
        } else {
            pixelStride = rows * 4;
            rowAdvance = -4 - columns * pixelStride;
            /* Mac 0x6bf98..0x6bfa4: the start column is (rows - 1) * 4. */
            pixbuf += (rows - 1) * 4;
        }
    }

    if (targa_header.id_length != 0)
        buf_p += targa_header.id_length; /* skip TARGA image comment */

    if (targa_header.image_type == 2 || targa_header.image_type == 3) {
        /* Uncompressed RGB or gray scale image */
        for (row = 0; row < rows; row++) {
            for (column = 0; column < columns; column++) {
                unsigned char red, green, blue, alphabyte;

                switch (targa_header.pixel_size) {
                case 8:
                    blue = *buf_p++;
                    green = blue;
                    red = blue;
                    pixbuf[0] = red;
                    pixbuf[1] = green;
                    pixbuf[2] = blue;
                    pixbuf[3] = 255;
                    break;
                case 24:
                    blue = *buf_p++;
                    green = *buf_p++;
                    red = *buf_p++;
                    pixbuf[0] = red;
                    pixbuf[1] = green;
                    pixbuf[2] = blue;
                    pixbuf[3] = 255;
                    break;
                case 32:
                    blue = *buf_p++;
                    green = *buf_p++;
                    red = *buf_p++;
                    alphabyte = *buf_p++;
                    pixbuf[0] = red;
                    pixbuf[1] = green;
                    pixbuf[2] = blue;
                    pixbuf[3] = alphabyte;
                    break;
                default:
                    ri.Error(ERR_DROP, "\x15LoadTGA: illegal pixel_size '%d' in file '%s'\n", targa_header.pixel_size, name);
                    break;
                }
                pixbuf += pixelStride;
            }
            pixbuf += rowAdvance;
        }
    } else if (targa_header.image_type == 10) {
        /* Runlength encoded RGB images */
        unsigned char red, green, blue, alphabyte, packetHeader, j;
        int packetSize;

        red = 0;
        green = 0;
        blue = 0;
        alphabyte = 0xff;

        /* Retail 0x506fff retests the row without advancing it: a zero
         * width with a nonzero height never terminates. */
        for (row = 0; row < rows;) {
            for (column = 0; column < columns;) {
                packetHeader = *buf_p++;
                packetSize = 1 + (packetHeader & 0x7f);
                if (packetHeader & 0x80) { /* run-length packet */
                    switch (targa_header.pixel_size) {
                    case 24:
                        blue = *buf_p++;
                        green = *buf_p++;
                        red = *buf_p++;
                        alphabyte = 255;
                        break;
                    case 32:
                        blue = *buf_p++;
                        green = *buf_p++;
                        red = *buf_p++;
                        alphabyte = *buf_p++;
                        break;
                    default:
                        ri.Error(ERR_DROP, "\x15LoadTGA: illegal pixel_size '%d' in file '%s'\n", targa_header.pixel_size, name);
                        break;
                    }

                    for (j = 0; j < packetSize; j++) {
                        pixbuf[0] = red;
                        pixbuf[1] = green;
                        pixbuf[2] = blue;
                        pixbuf[3] = alphabyte;
                        pixbuf += pixelStride;
                        column++;
                        if (column == columns) { /* run spans across rows */
                            column = 0;
                            row++;
                            if (row == rows)
                                goto breakOut;
                            pixbuf += rowAdvance;
                        }
                    }
                } else { /* non run-length packet */
                    for (j = 0; j < packetSize; j++) {
                        switch (targa_header.pixel_size) {
                        case 24:
                            blue = *buf_p++;
                            green = *buf_p++;
                            red = *buf_p++;
                            pixbuf[0] = red;
                            pixbuf[1] = green;
                            pixbuf[2] = blue;
                            pixbuf[3] = 255;
                            break;
                        case 32:
                            blue = *buf_p++;
                            green = *buf_p++;
                            red = *buf_p++;
                            alphabyte = *buf_p++;
                            pixbuf[0] = red;
                            pixbuf[1] = green;
                            pixbuf[2] = blue;
                            pixbuf[3] = alphabyte;
                            break;
                        default:
                            ri.Error(ERR_DROP, "\x15LoadTGA: illegal pixel_size '%d' in file '%s'\n", targa_header.pixel_size, name);
                            break;
                        }
                        pixbuf += pixelStride;
                        column++;
                        if (column == columns) { /* pixel packet run spans across rows */
                            column = 0;
                            row++;
                            if (row == rows)
                                goto breakOut;
                            pixbuf += rowAdvance;
                        }
                    }
                }
            }
        }
breakOut:;
    }
}

/* Source: CoDUOMP.exe 0x005070c0..0x005073e2.
 * Name and source boundary: exact same-module Mac symbol LoadJPG. The original
 * executable embeds IJG libjpeg configured for four-byte RGB samples (src/jpeg,
 * RGB_PIXELSIZE 4), then makes the RGBA copy, size limit, metadata mode, and
 * portrait tile transpose. */
void LoadJPG(const char *name, uint8_t **pixels,
             uint16_t *width, uint16_t *height, uint32_t *format,
             renderer_image_load_mode_t loadMode)
{
    struct jpeg_decompress_struct cinfo;
    struct jpeg_error_mgr jerr;
    uint8_t *buffer;
    JSAMPROW bbuf;
    int row_stride;
    uint8_t *out;
    uint8_t *fbuffer;
    int len;
    uint32_t i;
    int j;

    len = R_ReadFile(name, (void **)&fbuffer);
    if (!fbuffer)
        return;

    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_decompress(&cinfo);
    jpeg_mem_src(&cinfo, fbuffer, len);
    jpeg_read_header(&cinfo, TRUE);
    jpeg_start_decompress(&cinfo);

    if (cinfo.output_width > R_JPEG_MAX_DIMENSION ||
        cinfo.output_height > R_JPEG_MAX_DIMENSION) {
        ri.Printf(R_PRINT_WARNING, "WARNING: image '%s' is larger than %i on at least one side\n", name, R_JPEG_MAX_DIMENSION);
        jpeg_destroy_decompress(&cinfo);
        return;
    }

    *width = cinfo.output_width;
    *height = cinfo.output_height;
    *format = GL_RGBA;
    if (!loadMode) {
        jpeg_destroy_decompress(&cinfo);
        return;
    }

    out = R_AllocTempMemory(cinfo.output_width * cinfo.output_height * 4, "LoadJPG");
    *pixels = out;
    row_stride = cinfo.output_width * 4;

    if (loadMode == R_IMAGE_LOAD_TILE &&
        cinfo.output_width < cinfo.output_height) {
        /* Retail 0x507288 steps each transposed column by the source row
         * size, not the transposed row size. */
        buffer = CODUO_ALLOCA(row_stride);
        while (cinfo.output_scanline < cinfo.output_height) {
            bbuf = buffer;
            jpeg_read_scanlines(&cinfo, &bbuf, 1);
            for (i = 0; i < cinfo.output_width; i++) {
                out[0] = buffer[i * 4 + 0];
                out[1] = buffer[i * 4 + 1];
                out[2] = buffer[i * 4 + 2];
                out[3] = 255;
                out += row_stride;
            }
            out += 4 - row_stride * cinfo.output_width;
        }
        *width = cinfo.output_height;
        *height = cinfo.output_width;
    } else {
        /* Mac 0x6baac branches from the tile arm to the one finish/destroy
         * tail shared with this arm (0x6bc28). */
        buffer = malloc(row_stride);
        while (cinfo.output_scanline < cinfo.output_height) {
            bbuf = buffer;
            jpeg_read_scanlines(&cinfo, &bbuf, 1);
            for (i = 0, j = 0; j < row_stride; j += 4, i += cinfo.output_components) {
                out[j + 0] = buffer[i + 0];
                out[j + 1] = buffer[i + 1];
                out[j + 2] = buffer[i + 2];
                out[j + 3] = 255;
            }
            out += row_stride;
        }
        free(buffer);
    }
    jpeg_finish_decompress(&cinfo);
    jpeg_destroy_decompress(&cinfo);
}

/* hackSize (above): jpeg_finish_compress invokes JpegTermDestination before SaveJPG passes the completed byte
 * count to FS_WriteFile. */

/* Source: CoDUOMP.exe 0x005073f0..0x00507402, recovered from the executable-gap
 * ledger. Role and signature are proved by jpegDest's destination-manager
 * callback table and the standard libjpeg destination contract. */
static void JpegInitDestination(j_compress_ptr compressor)
{
    renderer_jpeg_destination_t *destination =
        (renderer_jpeg_destination_t *)compressor->dest;

    destination->callbacks.next_output_byte = destination->buffer;
    destination->callbacks.free_in_buffer = destination->capacity;
}

/* Source: CoDUOMP.exe 0x00507410..0x00507412, recovered from the executable-gap
 * ledger. */
static boolean JpegEmptyOutputBuffer(j_compress_ptr compressor)
{
    /* Retail 0x00507410 is `mov al,1; ret`: the buffer is never refilled. */
    (void)compressor;
    return TRUE;
}

/* Source: CoDUOMP.exe 0x00507420..0x00507433, recovered from the executable-gap
 * ledger. The byte count is capacity minus libjpeg's unused tail. */
static void JpegTermDestination(j_compress_ptr compressor)
{
    const renderer_jpeg_destination_t *destination =
        (const renderer_jpeg_destination_t *)compressor->dest;

    hackSize =
        (uint32_t)(destination->capacity -
                   destination->callbacks.free_in_buffer);
}

/* Source: CoDUOMP.exe 0x00507440..0x0050747d, recovered from the executable-gap
 * ledger. Name: exact same-module Mac symbol jpegDest. Native libjpeg owns the
 * destination-manager object's layout; only its caller-supplied output buffer
 * and capacity are engine state. */
static void jpegDest(j_compress_ptr compressor, JOCTET *buffer,
                     size_t capacity)
{
    renderer_jpeg_destination_t *destination;

    if (compressor->dest == NULL) {
        compressor->dest =
            (struct jpeg_destination_mgr *)(*compressor->mem->alloc_small)(
                (j_common_ptr)compressor, JPOOL_PERMANENT,
                sizeof(renderer_jpeg_destination_t));
    }

    destination = (renderer_jpeg_destination_t *)compressor->dest;
    destination->callbacks.init_destination = JpegInitDestination;
    destination->callbacks.empty_output_buffer = JpegEmptyOutputBuffer;
    destination->callbacks.term_destination = JpegTermDestination;
    destination->buffer = buffer;
    destination->capacity = capacity;
}

/* Source: CoDUOMP.exe 0x00507480..0x0050774f.
 * Name and source boundary: exact same-module Mac symbol SaveJPG. The original
 * embeds an IJG build configured for four-byte RGB input (src/jpeg,
 * RGB_PIXELSIZE 4). */
void SaveJPG(const char *fileName, int quality,
             int image_width, int image_height,
             qboolean flipVertical, byte *image_buffer)
{
    /* Retail 0x00507480 takes image_width in ECX and the rest on the stack
     * in this order (callers 0x004c19bf, 0x004c1f51, 0x00509900). Like Q3,
     * it does not clear the compressor before jpeg_create_compress. */
    struct jpeg_compress_struct cinfo;
    struct jpeg_error_mgr jerr;
    JSAMPROW row_pointer[1];
    int row_stride;
    unsigned char *out;

    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_compress(&cinfo);

    out = ri.Hunk_AllocateTempMemory(image_width * image_height * JPEG_BYTES_PER_PIXEL);
    jpegDest(&cinfo, out, image_width * image_height * JPEG_BYTES_PER_PIXEL);

    cinfo.image_width = image_width;
    cinfo.image_height = image_height;
    cinfo.input_components = JPEG_BYTES_PER_PIXEL;
    cinfo.in_color_space = JCS_RGB;
    jpeg_set_defaults(&cinfo);
    jpeg_set_quality(&cinfo, quality, TRUE);
    jpeg_start_compress(&cinfo, TRUE);

    row_stride = image_width * JPEG_BYTES_PER_PIXEL;
    while (cinfo.next_scanline < cinfo.image_height) {
        if (flipVertical)
            row_pointer[0] = &image_buffer[(cinfo.image_height - cinfo.next_scanline - 1) * row_stride];
        else
            row_pointer[0] = &image_buffer[cinfo.next_scanline * row_stride];
        (void)jpeg_write_scanlines(&cinfo, row_pointer, 1);
    }

    jpeg_finish_compress(&cinfo);
    ri.FS_WriteFile(fileName, out, hackSize);
    ri.Hunk_FreeTempMemory(out);
    jpeg_destroy_compress(&cinfo);
}

/* Source: CoDUOMP.exe 0x00507750..0x00507853.
 * Name: exact same-module Mac symbol R_MangleTextureName. The compact forms
 * omit identity color channels, but texture target and image flags remain in
 * every key so differently configured images cannot alias in the image hash. */
const char *R_MangleTextureName(const char *name, uint32_t textureTarget,
                                uint32_t flags, const float colorScale[4],
                                float heightScale)
{
    const char *mangledName;

    if ((flags & IMAGE_FLAG_HEIGHT_TO_NORMAL) != 0) {
        mangledName = va("$h2n_%s:%x/%x/%g", name, textureTarget, flags,
                         heightScale);
    } else if (colorScale == NULL) {
        mangledName = va("$tex_%s:%x/%x", name, textureTarget, flags);
    } else if (colorScale[3] != 1.0f) {
        mangledName = va("$tex_%s:%x/%x/%g/%g/%g/%g", name, textureTarget,
                         flags, colorScale[0], colorScale[1], colorScale[2],
                         colorScale[3]);
    /* Three-component test first: matches the retail literal order. */
    } else if (colorScale[0] != colorScale[1] ||
               colorScale[0] != colorScale[2]) {
        mangledName = va("$tex_%s:%x/%x/%g/%g/%g", name, textureTarget,
                         flags, colorScale[0], colorScale[1], colorScale[2]);
    } else if (colorScale[0] != 1.0f) {
        mangledName = va("$tex_%s:%x/%x/%g", name, textureTarget, flags,
                         colorScale[0]);
    } else {
        mangledName = va("$tex_%s:%x/%x", name, textureTarget, flags);
    }

    if (strlen(mangledName) < MAX_QPATH)
        return mangledName;

    ri.Printf(R_PRINT_WARNING,
              "WARNING: mangled name for $texturename + %s is too long\n",
              name);
    return NULL;
}

/* Source: CoDUOMP.exe 0x00507860..0x00507991.
 * Name and intended parameter roles: exact same-module Mac symbol
 * R_UnmangleTextureName. At Windows 0x00507877 the two strchr arguments are
 * still on the stack, so [esp+0x20] resolves to mangledName; the independent
 * Mac build expresses the same separator-versus-prefix comparison directly. */
void R_UnmangleTextureName(const char *originalName,
                           const char *mangledName, char *outputName,
                           uint32_t *textureTarget, uint32_t *flags,
                           float colorScale[4], float *heightScale)
{
    /* Retail 0x00507865..0x005078d6 rematerializes mangledName + 5 from its
     * argument slot at each use and tests the name length itself. */
    const char *textureName = mangledName + 5;
    const char *separator = strchr(textureName, ':');
    const int textureNameLength = separator - textureName;

    if (textureNameLength == 0) {
        strcpy(outputName, originalName);
    } else {
        size_t baseNameLength;

        /* Retail 0x0050789d..0x005078c1 is Com_StripExtension inlined. */
        Com_StripExtension(originalName, outputName);
        baseNameLength = strlen(outputName);
        Com_Memcpy(outputName + baseNameLength, textureName,
                   textureNameLength);
        outputName[baseNameLength + textureNameLength] = '\0';
    }

    /* Retail 0x005078f1..0x005078fe advances the separator once, before the
     * prefix test, and keeps it in EBP for either sscanf. */
    ++separator;
    if (strncmp(mangledName, "$h2n", 4) == 0) {
        (void)sscanf(separator, "%x/%x/%g", textureTarget, flags,
                     heightScale);
        colorScale[0] = 1.0f;
        colorScale[1] = 1.0f;
        colorScale[2] = 1.0f;
        colorScale[3] = 1.0f;
    } else {
        const int32_t fieldCount =
            sscanf(separator, "%x/%x/%g/%g/%g/%g", textureTarget,
                   flags, &colorScale[0], &colorScale[1], &colorScale[2],
                   &colorScale[3]);
        if (fieldCount < 3)
            colorScale[0] = 1.0f;
        if (fieldCount < 5) {
            colorScale[1] = colorScale[0];
            colorScale[2] = colorScale[0];
        }
        if (fieldCount < 6)
            colorScale[3] = 1.0f;
        *heightScale = 1.0f;
    }
}

/* Source: CoDUOMP.exe 0x005079a0..0x00507c24.
 * Name: exact same-module Mac symbol R_HeightmapImage. Each normal uses wrapped
 * central differences of the summed RGB height channels. With MSVC's x87
 * code normalX stays on the register stack, normalY is stored before its
 * square (0x00507b3c), the length uses a double 1.0 divide (0x00507b50) and
 * the first inverseLength product uses the unrounded quotient; each channel
 * rounds through the inlined FastRound (bias hoisted per row). */
void R_HeightmapImage(uint8_t *pixels, int32_t width, int32_t height,
                      float heightScale)
{
    uint8_t *normalPixels;
    int32_t byteCount;
    int32_t row;
    int32_t column;
    int32_t previousRow;
    int32_t nextRow;
    int32_t previousColumn;
    int32_t nextColumn;
    int32_t left;
    int32_t right;
    int32_t above;
    int32_t below;
    int32_t pixel;
    float normalX;
    float normalY;
    float normalZ;
    float inverseLength;

    normalZ = 1.0f;
    if (heightScale > 0.0f)
        normalZ = 1.0f / heightScale;

    byteCount = width * height * 4;
    normalPixels = ri.Hunk_AllocateTempMemory(byteCount);

    for (row = 0; row < height; row++) {
        previousRow = (row == 0 ? height : row) - 1;
        nextRow = row + 1 == height ? 0 : row + 1;
        for (column = 0; column < width; column++) {
            /* Retail 0x00507a84/0x00507a92 wraps the column neighbours with
             * the image height, not its width (original behavior; exact only
             * for square height maps). */
            previousColumn = (column == 0 ? height : column) - 1;
            nextColumn = column + 1 == height ? 0 : column + 1;

            /* Retail 0x00507a9d: pixel is formed before left, so the
             * previous-column reload takes EDX. */
            pixel = (row * width + column) * 4;
            left = (row * width + previousColumn) * 4;
            right = (row * width + nextColumn) * 4;
            above = (previousRow * width + column) * 4;
            below = (nextRow * width + column) * 4;

            normalX = (pixels[right] + pixels[right + 1] + pixels[right + 2] -
                       pixels[left] - pixels[left + 1] - pixels[left + 2]) *
                      R_HEIGHTMAP_GRADIENT_SCALE;
            normalY = (pixels[below] + pixels[below + 1] + pixels[below + 2] -
                       pixels[above] - pixels[above + 1] - pixels[above + 2]) *
                      R_HEIGHTMAP_GRADIENT_SCALE;
            /* Retail 0x00507bad: with the explicit narrowing the lane-2
             * inverseLength reload issues after the lane-1 byte load. */
            inverseLength = (float)(1.0 / sqrt(normalY * normalY + normalX * normalX + normalZ * normalZ));

            normalPixels[pixel] = FastRound((normalX * inverseLength + 1.0f) * R_HEIGHTMAP_ENCODE_SCALE);
            normalPixels[pixel + 1] = FastRound((normalY * inverseLength + 1.0f) * R_HEIGHTMAP_ENCODE_SCALE);
            normalPixels[pixel + 2] = FastRound((normalZ * inverseLength + 1.0f) * R_HEIGHTMAP_ENCODE_SCALE);
            normalPixels[pixel + 3] = pixels[pixel + 3];
        }
    }

    Com_Memcpy(pixels, normalPixels, byteCount);
    ri.Hunk_FreeTempMemory(normalPixels);
}

/* Source: CoDUOMP.exe 0x00507c30..0x00507ca5.
 * Name: exact same-module Mac symbol R_FlipImageDiagonally. The operation is
 * defined only for square RGBA images; nonsquare input is left untouched. */
void R_FlipImageDiagonally(uint8_t *pixels, int32_t width, int32_t height)
{
    uint32_t *pixelWords;
    int32_t row;
    /* Mac 0x6acf0 loops on width (`cmpw r4,r5; mr r22,r4`); LTCG then passes the
     * only-compared height in EDX, as retail's callers do (0x0050842b). */
    if (width != height)
        return;

    pixelWords = (uint32_t *)pixels;
    for (row = 1; row < width; ++row) {
        int32_t column;
        for (column = 0; column < row; ++column) {
            const int32_t first = row * width + column;
            const int32_t second = column * width + row;
            const uint32_t temporary = pixelWords[second];
            pixelWords[second] = pixelWords[first];
            pixelWords[first] = temporary;
        }
    }
}

/* Source: CoDUOMP.exe 0x00507cb0..0x00507d04.
 * Name: exact same-module Mac symbol R_FlipImageHorizontally. */
void R_FlipImageHorizontally(uint8_t *pixels, int32_t width, int32_t height)
{
    uint32_t *row;
    uint32_t *right;
    uint32_t temporary;
    int32_t y;
    int32_t x;

    /* Retail 0x00507cb1 tests height before halving width (LTCG passes
     * width in EAX and height in ECX, pixels on the stack); each row start
     * is indexed from the image base. The mirrored element is indexed
     * backwards from the row end, so MSVC forms its cursor only after the
     * empty-row test (0x00507cce). */
    for (y = 0; y < height; ++y) {
        row = (uint32_t *)pixels + y * width;
        right = &row[width - 1];
        for (x = 0; x < width / 2; ++x) {
            temporary = row[x];
            row[x] = right[-x];
            right[-x] = temporary;
        }
    }
}

/* Source: CoDUOMP.exe 0x00507d10..0x00507d8b.
 * Name: exact same-module Mac symbol R_FlipImageVertically. */
void R_FlipImageVertically(uint8_t *pixels, int32_t width, int32_t height)
{
    uint32_t *column;
    uint32_t temporary;
    int32_t lastRow;
    int32_t x;
    int32_t y;

    /* Retail 0x507d44..0x507d5d steps the top by +width and the bottom by
     * NEG/SHL -width from column + lastRow: indexed rows off one column. */
    lastRow = (height - 1) * width;
    for (x = 0; x < width; ++x) {
        column = (uint32_t *)pixels + x;
        for (y = 0; y < height / 2; ++y) {
            temporary = column[y * width];
            column[y * width] = column[lastRow - y * width];
            column[lastRow - y * width] = temporary;
        }
    }
}

/* Source: CoDUOMP.exe 0x00507d90..0x00507f23.
 * Name and source boundary: exact same-module Mac symbol R_LoadImage. The
 * caller may supply any four-character extension, but format probing always
 * replaces it with .dds followed by the uncompressed .tga/.jpg fallbacks. */
void R_LoadImage(const char *name, uint8_t **pixels,
                 uint16_t *width, uint16_t *height, uint32_t *format,
                 qboolean *mipMapsAvailable,
                 renderer_image_load_mode_t loadMode)
{
    char imageName[MAX_QPATH];
    int32_t baseNameLength;

    *pixels = NULL;
    *width = 0;
    *height = 0;
    *format = 0;
    *mipMapsAvailable = qfalse;

    baseNameLength = strlen(name);
    /* Retail 0x00507de1 compares against 5 (JL). */
    if (baseNameLength < 5)
        return;

    if (baseNameLength >= MAX_QPATH) {
        ri.Error(ERR_DROP,
                 "\x15image name '%s' is longer than %i characters\n",
                 name, MAX_QPATH - 1);
    }
    if (name[baseNameLength - 4] == '.')
        baseNameLength -= 4;
    if (baseNameLength >= MAX_QPATH - 4) {
        ri.Error(
            ERR_DROP,
            "\x15image name '%s' with its extension is longer than %i "
            "characters\n",
            name, MAX_QPATH - 1);
    }

    memcpy(imageName, name, baseNameLength);
    imageName[baseNameLength] = '.';
    imageName[baseNameLength + 4] = 0;
    imageName[baseNameLength + 1] = 'd';
    imageName[baseNameLength + 2] = 'd';
    imageName[baseNameLength + 3] = 's';
    LoadDDS(imageName, pixels, width, height, format,
            mipMapsAvailable, loadMode);

    if (*format == 0) {
        *mipMapsAvailable = qtrue;
        imageName[baseNameLength + 1] = 't';
        imageName[baseNameLength + 2] = 'g';
        imageName[baseNameLength + 3] = 'a';
        LoadTGA(imageName, pixels, width, height, format, loadMode);

        if (*format == 0) {
            imageName[baseNameLength + 1] = 'j';
            imageName[baseNameLength + 2] = 'p';
            imageName[baseNameLength + 3] = 'g';
            LoadJPG(imageName, pixels, width, height, format, loadMode);
        }
    }

    if (*format != 0 && *pixels == NULL)
        ++tr.delayedImageCount;
}

/* Source: CoDUOMP.exe 0x00507f30..0x0050861d.
 * Name and ordinary four-argument signature: exact same-module Mac symbol
 * R_LoadCubeMapImage. The special $renormalize image is generated in memory;
 * ordinary cube maps load six named faces, validate a common square layout,
 * and apply the original per-face orientation transforms before upload. */
image_t *R_LoadCubeMapImage(const char *name, uint32_t flags,
                            renderer_image_track_t imageTrack,
                            const float colorScale[4])
{
    /* The original constructs these tables in its stack frame at
     * 0x00507f51..0x00508132. The suffix pointers target the six literals at
     * 0x005b22fc..0x005b2313 in rt/lf/bk/ft/up/dn order. */
    const char *const rendererCubeFaceSuffixes[R_CUBE_FACE_COUNT] = {
        "rt", "lf", "bk", "ft", "up", "dn"
    };
    uint8_t *facePixels[R_CUBE_FACE_COUNT];
    char faceName[R_IMAGE_NAME_SIZE];
    int32_t height;
    int32_t width;
    image_t *image;
    int32_t face;

    if (Q_stricmp(name, "$renormalize") == 0) {
        /* Retail 0x00507fcb..0x0050807b builds these two tables only after
         * the name test, so they are scoped to this block. */
        const int32_t rendererCubeDirectionAxes[R_CUBE_FACE_COUNT][3] = {
            {0, 2, 1}, {0, 2, 1}, {1, 0, 2},
            {1, 0, 2}, {2, 0, 1}, {2, 0, 1}
        };
        const float rendererCubeDirectionSigns[R_CUBE_FACE_COUNT][3] = {
            { 1.0f, -1.0f, -1.0f},
            {-1.0f,  1.0f, -1.0f},
            { 1.0f,  1.0f,  1.0f},
            {-1.0f,  1.0f, -1.0f},
            { 1.0f,  1.0f, -1.0f},
            {-1.0f, -1.0f, -1.0f}
        };
        int32_t y;
        int32_t x;
        vec3_t direction;
        vec3_t normal;
        float *rowDirection;
        float *columnDirection;

        flags &= ~(IMAGE_FLAG_MIPMAP | IMAGE_FLAG_ALLOW_PICMIP |
                   IMAGE_FLAG_USE_PICMIP2);
        /* Retail stores width (0x20) before height (0x28), 0x00508011. */
        height = width = R_RENORMALIZE_CUBE_SIZE;

        /* Retail 0x0050813d..0x005082e0: odd texel-centre coordinates
         * 1..127 in 1/64 steps; the row axis is written once per row. Mac
         * 0x6a274 counts rows and columns 0..63, converts `2 * n + 1` and
         * stores each texel through facePixels[face] at `(y * 64 + x) * 4`;
         * that form gives retail's `add ebx, 2` slot and strcpy operand order
         * (a walked pixel pointer does not). */
        for (face = 0; face < R_CUBE_FACE_COUNT; face++) {
            facePixels[face] = R_AllocTempMemory(R_RENORMALIZE_CUBE_SIZE * R_RENORMALIZE_CUBE_SIZE * R_PIXEL_COMPONENT_COUNT, "R_LoadCubeMapImage");
            direction[rendererCubeDirectionAxes[face][0]] = rendererCubeDirectionSigns[face][0];
            rowDirection = &direction[rendererCubeDirectionAxes[face][2]];
            columnDirection = &direction[rendererCubeDirectionAxes[face][1]];
            for (y = 0; y < R_RENORMALIZE_CUBE_SIZE; y++) {
                *rowDirection = ((y * 2 + 1) * (1.0f / R_RENORMALIZE_CUBE_SIZE) - 1.0f) * rendererCubeDirectionSigns[face][2];
                for (x = 0; x < R_RENORMALIZE_CUBE_SIZE; x++) {
                    *columnDirection = ((x * 2 + 1) * (1.0f / R_RENORMALIZE_CUBE_SIZE) - 1.0f) * rendererCubeDirectionSigns[face][1];
                    VectorNormalize2(direction, normal);
                    /* Retail 0x00508229..0x0050828c rounds through an
                     * inlined FastRound, not a truncating cast. */
                    facePixels[face][(y * R_RENORMALIZE_CUBE_SIZE + x) * R_PIXEL_COMPONENT_COUNT + 0] = FastRound((normal[0] + 1.0f) * R_RENORMALIZE_ENCODE_SCALE);
                    facePixels[face][(y * R_RENORMALIZE_CUBE_SIZE + x) * R_PIXEL_COMPONENT_COUNT + 1] = FastRound((normal[1] + 1.0f) * R_RENORMALIZE_ENCODE_SCALE);
                    facePixels[face][(y * R_RENORMALIZE_CUBE_SIZE + x) * R_PIXEL_COMPONENT_COUNT + 2] = FastRound((normal[2] + 1.0f) * R_RENORMALIZE_ENCODE_SCALE);
                    facePixels[face][(y * R_RENORMALIZE_CUBE_SIZE + x) * R_PIXEL_COMPONENT_COUNT + 3] = 255;
                }
            }
        }
    } else {
        int32_t baseNameLength = strlen(name);
        uint32_t commonFormat;
        int32_t face;

        /* Retail 0x00508303..0x00508309: signed `len + 7 < 64` (jl). */
        if (baseNameLength + R_CUBE_FACE_NAME_SUFFIX_LENGTH >= R_IMAGE_NAME_SIZE) {
            /* Retail 0x0050830b warns and fails the load (not ERR_DROP). */
            ri.Printf(R_PRINT_WARNING, "Cube map name will exceed max qpath\n");
            return NULL;
        }

        strcpy(faceName, name);
        strcat(faceName, "_**.tga");
        /* Retail increments the length once (`inc esi`, 0x00508367) and the face
         * loop's suffix address is hoisted from it (0x0050836b). */
        ++baseNameLength;
        width = 0;
        height = 0;
        commonFormat = 0;

        for (face = 0; face < R_CUBE_FACE_COUNT; ++face) {
            uint16_t faceWidth;
            uint16_t faceHeight;
            uint32_t faceFormat;
            qboolean mipMapsAvailable;

            strcpy(faceName + baseNameLength, rendererCubeFaceSuffixes[face]);
            R_LoadImage(faceName, &facePixels[face], &faceWidth, &faceHeight,
                        &faceFormat, &mipMapsAvailable, R_IMAGE_LOAD_PIXELS);
            if (facePixels[face] == NULL)
                return NULL;

            if (face == 0) {
                width = faceWidth;
                height = faceHeight;
                commonFormat = faceFormat;
                if (width != height) {
                    ri.Printf(R_PRINT_WARNING,
                             "Cube map face images should be square ('%s')\n",
                             faceName);
                    return NULL;
                }
            } else {
                if (width != faceWidth || height != faceHeight) {
                    ri.Printf(R_PRINT_WARNING,
                             "Cube map face images are not all the same size "
                             "('%s')\n",
                             faceName);
                    return NULL;
                }
                if (commonFormat != faceFormat) {
                    ri.Printf(
                        R_PRINT_WARNING,
                        "Cube map face images are not all the same format "
                        "('%s')\n",
                        faceName);
                    return NULL;
                }
            }
        }

        R_FlipImageDiagonally(facePixels[0], width, height);
        R_FlipImageDiagonally(facePixels[1], width, height);
        R_FlipImageHorizontally(facePixels[1], width, height);
        R_FlipImageVertically(facePixels[1], width, height);
        R_FlipImageVertically(facePixels[2], width, height);
        R_FlipImageHorizontally(facePixels[3], width, height);
        R_FlipImageDiagonally(facePixels[4], width, height);
        R_FlipImageDiagonally(facePixels[5], width, height);
    }

    image = R_AllocImage(
        name, GL_TEXTURE_CUBE_MAP_ARB, width, height,
        flags | IMAGE_FLAG_CLAMP_S | IMAGE_FLAG_CLAMP_T,
        (int32_t)imageTrack);

    for (face = 0; face < R_CUBE_FACE_COUNT; ++face) {
        if (R_CreateImageInternal(
                image, facePixels[face],
                GL_TEXTURE_CUBE_MAP_POSITIVE_X_ARB + (uint32_t)face,
                GL_RGBA, colorScale) == qfalse) {
            R_FreeImage(image);
            return NULL;
        }
    }
    return image;
}

/* Source: CoDUOMP.exe 0x00508620..0x00508740.
 * Name: exact same-module Mac symbol R_FindExistingImage. Existing image
 * records are keyed by case-insensitive extensionless hash/name matching. */
image_t *R_FindExistingImage(const char *name, uint32_t textureTarget,
                             uint32_t flags,
                             renderer_image_track_t imageTrack)
{
    const int32_t hash = generateHashValue(name);
    image_t *image = hashTable[hash];
    uint32_t changedFlags;

    while (image != NULL) {
        if (Q_stricmp(name, image->imgName) == 0)
            break;
        image = image->hashNext;
    }
    if (image == NULL)
        return NULL;

    changedFlags = image->flags ^ flags;
    if (changedFlags != 0 && strcmp(name, "*white") != 0 &&
        strcmp(name, "*gray") != 0) {
        if ((changedFlags & IMAGE_FLAG_MIPMAP) != 0) {
            ri.Printf(R_PRINT_DEVELOPER,
                      "WARNING: reused image %s with mixed mipmap allowance\n",
                      name);
        }
        if ((changedFlags & IMAGE_FLAG_ALLOW_PICMIP) != 0) {
            ri.Printf(R_PRINT_DEVELOPER,
                      "WARNING: reused image %s with mixed picmip allowance\n",
                      name);
        }
        if ((changedFlags & IMAGE_FLAG_USE_PICMIP2) != 0) {
            ri.Printf(R_PRINT_DEVELOPER,
                      "WARNING: reused image %s with mixed picmip type "
                      "(model / world)\n",
                      name);
        }
        if ((changedFlags & (IMAGE_FLAG_CLAMP_S | IMAGE_FLAG_CLAMP_T)) != 0) {
            ri.Printf(R_PRINT_ALL,
                      "WARNING: reused image %s with mixed clamp modes\n",
                      name);
        }
    }

    if (image->target != textureTarget) {
        ri.Printf(R_PRINT_WARNING,
                  "ERROR: image '%s' cannot be used in a cube map and in a "
                  "normal texture",
                  name);
    }

    if (image->imageTrack != imageTrack) {
        ri.Printf(R_PRINT_ALL,
                  "WARNING: image '%s' changed type from %s to %s.\n", name,
                  rendererImageTrackNames[image->imageTrack],
                  rendererImageTrackNames[imageTrack]);
    }
    image->imageTrack = imageTrack;
    return image;
}

/* Source: CoDUOMP.exe 0x00508750..0x005088fa.
 * Name and source-level record fallback: exact same-module Mac symbol
 * R_LoadSingleDelayedImage. A failed upload retains the hash-chain identity
 * and requested name while making the logical image behave like the default
 * image. */
void R_LoadSingleDelayedImage(image_t *image)
{
    uint8_t *pixels;
    uint16_t width;
    uint16_t height;
    uint32_t format;
    qboolean mipMapsAvailable;

    image->flags &= ~IMAGE_FLAG_DELAYED_UPLOAD;
    image->link.textureSheet = NULL;
    image->state.sheet.x = 0;
    image->state.sheet.y = 0;
    image->state.sheet.rotated = 0;
    --tr.delayedImageCount;

    /* Retail 0x5087aa..0x5087b6 clears these after the count store. */
    pixels = NULL;
    width = 0;
    height = 0;
    format = 0;
    R_LoadImage(image->imgName, &pixels, &width, &height, &format,
                &mipMapsAvailable, R_IMAGE_LOAD_PIXELS);

    if (width != image->width || height != image->height ||
        format != image->internalFormat ||
        (format != GL_RGBA && mipMapsAvailable == qfalse &&
         (image->flags & IMAGE_FLAG_MIPMAP) != 0)) {
        R_FreeImageAllocations();
        ri.Error(
            ERR_DROP,
            "\x15" "delayed-load image '%s' changed from %ix%i type 0x%04x %s "
            "mipmaps to %ix%i type 0x%04x %s mipmaps\n",
            image->imgName, width, height, format,
            (image->flags & IMAGE_FLAG_MIPMAP) != 0 ? "with" : "without",
            image->width, image->height, image->internalFormat,
            mipMapsAvailable != qfalse ? "with" : "without");
    }

    if (R_CreateImageInternal(image, pixels, GL_TEXTURE_2D,
                              format, NULL) == qfalse) {
        char requestedName[MAX_QPATH];
        image_t *hashNext;

        strcpy(requestedName, image->imgName);
        hashNext = image->hashNext;
        if (glState.currenttextures[glState.currenttmu] == image->texnum) {
            qglBindTexture(image->target, 0);
            glState.currenttextures[glState.currenttmu] = 0;
        }
        qglDeleteTextures(1, &image->texnum);

        *image = *tr.defaultImage;
        strcpy(image->imgName, requestedName);
        image->hashNext = hashNext;
    }

    R_FreeImageAllocations();
}

/* Source: CoDUOMP.exe 0x00508900..0x0050897c.
 * Name and source-level signature: exact same-module Mac symbol
 * R_UpdateDelayLoadImage. Images in the same delayed group move together when
 * the current shader cannot be merged with the shader already recorded. */
void R_UpdateDelayLoadImage(image_t *image, shader_t *shader,
                            qboolean forceLoad)
{
    int32_t previousGroup;
    int32_t imageIndex;
    if ((image->flags & IMAGE_FLAG_DELAYED_UPLOAD) == 0)
        return;

    if (forceLoad != qfalse) {
        R_LoadSingleDelayedImage(image);
        return;
    }

    if (shader == image->link.delayedShader)
        return;

    if (image->link.delayedShader == NULL) {
        image->link.delayedShader = shader;
    } else if (CompareMergableShaders(image->link.delayedShader, shader,
                                      image, image) != 0) {
        R_LoadSingleDelayedImage(image);
        return;
    }

    previousGroup = image->state.delay.group;
    if (previousGroup == tr.delayedImageGroup)
        return;

    for (imageIndex = 0; imageIndex < tr.imageCount; ++imageIndex) {
        image_t *groupImage = tr.images[imageIndex];
        if (groupImage != NULL &&
            (groupImage->flags & IMAGE_FLAG_DELAYED_UPLOAD) != 0 &&
            groupImage->state.delay.group == previousGroup) {
            groupImage->state.delay.group = tr.delayedImageGroup;
        }
    }
}

/* Source: CoDUOMP.exe 0x00508980..0x00508c4d.
 * Name and ordinary six-argument signature: exact same-module Mac symbol
 * R_FindImageFile. Windows instructions prove delayed-metadata selection,
 * existing-sheet rejection, height-map conversion gates, and the cleanup on
 * every new image-load path. */
image_t *R_FindImageFile(const char *name, uint32_t textureTarget,
                         uint32_t flags,
                         renderer_image_track_t imageTrack,
                         const float colorScale[4], float heightScale)
{
    image_t *image;
    if (name == NULL)
        return NULL;

    if (r_optimize->integer == 0 || r_optimizeTextures->integer == 0)
        flags &= ~IMAGE_FLAG_DELAYED_UPLOAD;

    if (imageTrack == R_IMAGE_TRACK_GENERATED_TEXTURE) {
        name = R_MangleTextureName(name, textureTarget, flags,
                                   colorScale, heightScale);
        if (name == NULL)
            return NULL;
    }

    image =
        R_FindExistingImage(name, textureTarget, flags, imageTrack);
    /* One `return image` serves the delayed path and the unmerged path (Mac
     * R_FindImageFile 0x653a0+0x134 is reached from all three). Its own body
     * is the same either way; inlined into ParseStage the shared return lets
     * the re-test's jns reach the unmerged return (0x004fee2a -> 0x004fee44). */
    if (image != NULL) {
        if ((image->flags & IMAGE_FLAG_DELAYED_UPLOAD) != 0) {
            R_UpdateDelayLoadImage(
                image, NULL,
                (flags & IMAGE_FLAG_DELAYED_UPLOAD) == 0 ? qtrue : qfalse);
            if ((image->flags & IMAGE_FLAG_DELAYED_UPLOAD) != 0) {
                image->state.delay.groupTriCount +=
                    tr.delayedImageGroupTriCount;
            }
        } else if (image->link.textureSheet != NULL) {
            /* 0x00508a3c..0x00508a4a calls renderer import slot 1
             * (Error) with drop level 1. */
            ri.Error(
                ERR_DROP,
                "\x15" "tried to load image '%s', which has been merged with "
                "other textures, after the map finished loading\n",
                name);
            return NULL;
        }
        return image;
    }

    /* 0x00508a57..0x00508c4d: every new-image path joins one transient
     * cleanup and return of the selected image; the compiler repeats that
     * tail after each producer. */
    if (imageTrack == R_IMAGE_TRACK_GENERATED_TEXTURE) {
        image = R_AllocImage(name, textureTarget, 0, 0, flags,
                             (int32_t)imageTrack);
    } else if (textureTarget == GL_TEXTURE_2D) {
        uint8_t *pixels;
        uint16_t width;
        uint16_t height;
        uint32_t format;
        qboolean mipMapsAvailable;
        renderer_image_load_mode_t loadMode;
        /* The 2D path works on its own flags copy: retail gives the flags and
         * the colour scale fresh EBX/EBP homes (0x00508a90, 0x00508a96) while
         * EBP held the texture target before, and every result joins the
         * shared Printf/free tail (0x00508c32..0x00508c3f). The colour scale
         * is the parameter itself: a local pointer copy builds the same code
         * here but makes ParseImage's call kill ParseStage's imageColorScale
         * words, splitting ParseStage's loop-head landing pad. */
        uint32_t imageFlags = flags;
        /* Retail 0x00508aa5..0x00508abe compares each color-scale word
         * with the 1.0f bit pattern as integers. */
        if ((imageFlags & IMAGE_FLAG_DELAYED_UPLOAD) != 0 &&
            ((imageFlags & IMAGE_FLAG_HEIGHT_TO_NORMAL) != 0 ||
             (colorScale != NULL &&
              (((const int32_t *)colorScale)[0] != R_FLOAT_ONE_BITS ||
               ((const int32_t *)colorScale)[1] != R_FLOAT_ONE_BITS ||
               ((const int32_t *)colorScale)[2] != R_FLOAT_ONE_BITS ||
               ((const int32_t *)colorScale)[3] != R_FLOAT_ONE_BITS)))) {
            imageFlags &= ~IMAGE_FLAG_DELAYED_UPLOAD;
        }

        loadMode =
            (imageFlags & IMAGE_FLAG_DELAYED_UPLOAD) != 0
                ? R_IMAGE_LOAD_METADATA : R_IMAGE_LOAD_PIXELS;

        R_LoadImage(name, &pixels, &width, &height, &format,
                    &mipMapsAvailable, loadMode);

        if (mipMapsAvailable == qfalse &&
            (imageFlags & IMAGE_FLAG_MIPMAP) != 0) {
            /* 0x00508b01..0x00508b20 calls renderer import slot 0
             * (Printf), not slot 1 (Error), at warning level 2. The original
             * then disables mipmapping for this image and continues loading. */
            ri.Printf(
                R_PRINT_WARNING,
                "image '%s' requested mipmaps, but they aren't available\n",
                name);
            imageFlags &= ~(IMAGE_FLAG_MIPMAP | IMAGE_FLAG_ALLOW_PICMIP |
                       IMAGE_FLAG_USE_PICMIP2);

            /* Preserve this recovered boundary's validated input, state, and compatibility invariants. */
            image = R_CreateImage(name, pixels, width, height, format,
                                  imageFlags, (int32_t)imageTrack, colorScale);
        } else if (format == 0) {
            image = NULL;
        } else if ((imageFlags & IMAGE_FLAG_HEIGHT_TO_NORMAL) != 0) {
            /* 0x00508b58..0x00508b7b: an equality case and the DXT case
             * range (0x83ef < format <= 0x83f3) of one switch. */
            switch (format) {
            case GL_RGBA:
                if ((imageFlags & IMAGE_FLAG_DELAYED_UPLOAD) == 0)
                    R_HeightmapImage(pixels, width, height, heightScale);
                image = R_CreateImage(name, pixels, width, height, GL_RGBA,
                                      imageFlags, (int32_t)imageTrack, colorScale);
                break;
            case GL_COMPRESSED_RGB_S3TC_DXT1_EXT:
            case GL_COMPRESSED_RGBA_S3TC_DXT1_EXT:
            case GL_COMPRESSED_RGBA_S3TC_DXT3_EXT:
            case GL_COMPRESSED_RGBA_S3TC_DXT5_EXT:
                /* 0x00508b75..0x00508c3a joins the warning-only renderer
                 * Printf tail and returns no image. */
                ri.Printf(R_PRINT_WARNING,
                          "image '%s': heightToNormal not valid for DDS "
                          "textures\n",
                          name);
                image = NULL;
                break;
            default:
                image = NULL;
                break;
            }
        } else {
            image = R_CreateImage(name, pixels, width, height, format,
                                  imageFlags, (int32_t)imageTrack, colorScale);
        }

        R_FreeImageAllocations();
        return image;
    } else if (textureTarget == GL_TEXTURE_CUBE_MAP_ARB) {
        image = R_LoadCubeMapImage(name, flags, imageTrack, colorScale);
    } else {
        /* 0x00508c2c..0x00508c3a reports this through renderer import slot 0
         * at warning level 2, then frees transient image allocations. */
        ri.Printf(R_PRINT_WARNING, "Unknown texture target 0x%04x\n",
                  textureTarget);
        image = NULL;
    }

    R_FreeImageAllocations();
    return image;
}

/* Source: CoDUOMP.exe 0x00508c50..0x00508d50.
 * Name and ordinary five-argument signature: exact same-module Mac symbol
 * R_FindImageInstance. The mangled key carries target, flags, color scale, and
 * height scale; identity color scale is passed onward as NULL. */
image_t *R_FindImageInstance(const char *originalName,
                             renderer_image_track_t imageTrack,
                             const char *mangledName, shader_t *shader,
                             qboolean forceLoad)
{
    char imageName[R_IMAGE_NAME_SIZE];
    uint32_t textureTarget;
    uint32_t flags;
    float colorScale[4];
    float heightScale;
    float *effectiveColorScale;
    image_t *image;

    R_UnmangleTextureName(originalName, mangledName, imageName,
                          &textureTarget, &flags, colorScale, &heightScale);

    if (colorScale[0] == 1.0f && colorScale[1] == 1.0f &&
        colorScale[2] == 1.0f && colorScale[3] == 1.0f) {
        effectiveColorScale = NULL;
    } else {
        effectiveColorScale = colorScale;
    }

    if (forceLoad == qfalse && r_optimizeTextures->integer != 0 &&
        r_optimize->integer != 0 &&
        (flags & IMAGE_FLAG_NO_TEXTURE_SHEET) == 0) {
        flags |= IMAGE_FLAG_DELAYED_UPLOAD;
    } else {
        flags &= ~IMAGE_FLAG_DELAYED_UPLOAD;
    }

    image = R_FindImageFile(
        imageName, textureTarget, flags, imageTrack,
        effectiveColorScale, heightScale);
    if (image != NULL)
        R_UpdateDelayLoadImage(image, shader, forceLoad);
    return image;
}
#endif

#if !defined(RENDERER_IMAGE_C_PIECE) || RENDERER_IMAGE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00508e00..0x00508ef0.
 * Name and signature: exact same-module Mac symbol CopyImageTileLevel_DXT1.
 * DXT tile coordinates and dimensions are pixel units, while each copied or
 * transposed unit is one 4x4 compressed block. A tall tile is stored rotated
 * in the destination sheet and therefore takes the transpose path. */
void CopyImageTileLevel_DXT1(uint16_t destinationWidth,
                             uint8_t *destinationPixels,
                             const uint8_t *sourcePixels,
                             uint16_t destinationX, uint16_t destinationY,
                             uint16_t sourceWidth, uint16_t sourceHeight)
{
    uint8_t *destination;
    const uint8_t *source;
    const uint8_t *sourceBlock;
    uint16_t sourceX;
    uint16_t sourceY;

    destination = destinationPixels + destinationY * destinationWidth / 2 + destinationX * 2;
    source = sourcePixels;

    if (sourceWidth >= sourceHeight) {
        for (sourceY = 0; sourceY < sourceHeight; sourceY += 4) {
            Com_Memcpy(destination, source, sourceWidth * 2);
            source += sourceWidth * 2;
            destination += destinationWidth * 2;
        }
        return;
    }

    for (sourceX = 0; sourceX < sourceWidth; sourceX += 4) {
        sourceBlock = source + sourceX * 2;
        for (sourceY = 0; sourceY < sourceHeight; sourceY += 4) {
            TransposeDDSBlockDXT1(sourceBlock, destination);
            sourceBlock += sourceWidth * 2;
            destination += 8;
        }
        destination += (destinationWidth - sourceHeight) * 2;
    }
}

/* Source: CoDUOMP.exe 0x00508f00..0x0050900d.
 * Name and signature: exact same-module Mac symbol CopyImageTile_DXT1; the
 * fourth (allocation-end) parameter is unused (Mac 0x64e00 ignores r6). */
void CopyImageTile_DXT1(const image_t *destinationImage,
                        uint8_t *destinationPixels,
                        const uint8_t *sourcePixels,
                        uint8_t *destinationPixelsEnd,
                        uint16_t destinationX, uint16_t destinationY,
                        uint16_t sourceWidth, uint16_t sourceHeight)
{
    uint16_t destinationWidth;
    uint16_t destinationHeight;

    CopyImageTileLevel_DXT1(destinationImage->width, destinationPixels,
                            sourcePixels, destinationX, destinationY,
                            sourceWidth, sourceHeight);

    if (!(destinationImage->flags & IMAGE_FLAG_MIPMAP))
        return;

    destinationWidth = destinationImage->width;
    destinationHeight = destinationImage->height;
    do {
        destinationPixels += GetCardMemoryAmount(destinationImage->internalFormat,
                                                  destinationWidth,
                                                  destinationHeight);
        destinationWidth >>= 1;
        destinationHeight >>= 1;
        sourcePixels += GetCardMemoryAmount(destinationImage->internalFormat,
                                             sourceWidth, sourceHeight);
        destinationX >>= 1;
        destinationY >>= 1;
        sourceWidth >>= 1;
        sourceHeight >>= 1;

        if ((destinationX & 3) != 0 || (destinationY & 3) != 0)
            break;

        CopyImageTileLevel_DXT1(destinationWidth,
                                destinationPixels, sourcePixels,
                                destinationX, destinationY,
                                sourceWidth, sourceHeight);
    } while (sourceWidth > 1 || sourceHeight > 1);
}

/* Source: CoDUOMP.exe 0x00509010..0x005090ff.
 * Name and signature: exact same-module Mac symbol CopyImageTileLevel_DXT3. */
void CopyImageTileLevel_DXT3(uint16_t destinationWidth,
                             uint8_t *destinationPixels,
                             const uint8_t *sourcePixels,
                             uint16_t destinationX, uint16_t destinationY,
                             uint16_t sourceWidth, uint16_t sourceHeight)
{
    uint8_t *destination;
    const uint8_t *source;
    const uint8_t *sourceBlock;
    uint16_t sourceX;
    uint16_t sourceY;

    destination = destinationPixels + destinationY * destinationWidth + destinationX * 4;
    source = sourcePixels;

    if (sourceWidth >= sourceHeight) {
        for (sourceY = 0; sourceY < sourceHeight; sourceY += 4) {
            Com_Memcpy(destination, source, sourceWidth * 4);
            source += sourceWidth * 4;
            destination += destinationWidth * 4;
        }
        return;
    }

    for (sourceX = 0; sourceX < sourceWidth; sourceX += 4) {
        sourceBlock = source + sourceX * 4;
        for (sourceY = 0; sourceY < sourceHeight; sourceY += 4) {
            TransposeDDSBlockDXT3(sourceBlock, destination);
            sourceBlock += sourceWidth * 4;
            destination += 16;
        }
        destination += (destinationWidth - sourceHeight) * 4;
    }
}

/* Source: CoDUOMP.exe 0x00509100..0x0050920d.
 * Name and signature: exact same-module Mac symbol CopyImageTile_DXT3. */
void CopyImageTile_DXT3(const image_t *destinationImage,
                        uint8_t *destinationPixels,
                        const uint8_t *sourcePixels,
                        uint8_t *destinationPixelsEnd,
                        uint16_t destinationX, uint16_t destinationY,
                        uint16_t sourceWidth, uint16_t sourceHeight)
{
    uint16_t destinationWidth;
    uint16_t destinationHeight;

    CopyImageTileLevel_DXT3(destinationImage->width, destinationPixels,
                            sourcePixels, destinationX, destinationY,
                            sourceWidth, sourceHeight);

    if (!(destinationImage->flags & IMAGE_FLAG_MIPMAP))
        return;

    destinationWidth = destinationImage->width;
    destinationHeight = destinationImage->height;
    do {
        destinationPixels += GetCardMemoryAmount(destinationImage->internalFormat,
                                                  destinationWidth,
                                                  destinationHeight);
        destinationWidth >>= 1;
        destinationHeight >>= 1;
        sourcePixels += GetCardMemoryAmount(destinationImage->internalFormat,
                                             sourceWidth, sourceHeight);
        destinationX >>= 1;
        destinationY >>= 1;
        sourceWidth >>= 1;
        sourceHeight >>= 1;

        if ((destinationX & 3) != 0 || (destinationY & 3) != 0)
            break;

        CopyImageTileLevel_DXT3(destinationWidth,
                                destinationPixels, sourcePixels,
                                destinationX, destinationY,
                                sourceWidth, sourceHeight);
    } while (sourceWidth > 1 || sourceHeight > 1);
}

/* Source: CoDUOMP.exe 0x00509210..0x005092ff.
 * Name and signature: exact same-module Mac symbol CopyImageTileLevel_DXT5. */
void CopyImageTileLevel_DXT5(uint16_t destinationWidth,
                             uint8_t *destinationPixels,
                             const uint8_t *sourcePixels,
                             uint16_t destinationX, uint16_t destinationY,
                             uint16_t sourceWidth, uint16_t sourceHeight)
{
    uint8_t *destination;
    const uint8_t *source;
    const uint8_t *sourceBlock;
    uint16_t sourceX;
    uint16_t sourceY;

    destination = destinationPixels + destinationY * destinationWidth + destinationX * 4;
    source = sourcePixels;

    if (sourceWidth >= sourceHeight) {
        for (sourceY = 0; sourceY < sourceHeight; sourceY += 4) {
            Com_Memcpy(destination, source, sourceWidth * 4);
            source += sourceWidth * 4;
            destination += destinationWidth * 4;
        }
        return;
    }

    for (sourceX = 0; sourceX < sourceWidth; sourceX += 4) {
        sourceBlock = source + sourceX * 4;
        for (sourceY = 0; sourceY < sourceHeight; sourceY += 4) {
            TransposeDDSBlockDXT5(sourceBlock, destination);
            sourceBlock += sourceWidth * 4;
            destination += 16;
        }
        destination += (destinationWidth - sourceHeight) * 4;
    }
}

/* Source: CoDUOMP.exe 0x00509300..0x0050940d.
 * Name and signature: exact same-module Mac symbol CopyImageTile_DXT5. */
void CopyImageTile_DXT5(const image_t *destinationImage,
                        uint8_t *destinationPixels,
                        const uint8_t *sourcePixels,
                        uint8_t *destinationPixelsEnd,
                        uint16_t destinationX, uint16_t destinationY,
                        uint16_t sourceWidth, uint16_t sourceHeight)
{
    uint16_t destinationWidth;
    uint16_t destinationHeight;

    CopyImageTileLevel_DXT5(destinationImage->width, destinationPixels,
                            sourcePixels, destinationX, destinationY,
                            sourceWidth, sourceHeight);

    if (!(destinationImage->flags & IMAGE_FLAG_MIPMAP))
        return;

    destinationWidth = destinationImage->width;
    destinationHeight = destinationImage->height;
    do {
        destinationPixels += GetCardMemoryAmount(destinationImage->internalFormat,
                                                  destinationWidth,
                                                  destinationHeight);
        destinationWidth >>= 1;
        destinationHeight >>= 1;
        sourcePixels += GetCardMemoryAmount(destinationImage->internalFormat,
                                             sourceWidth, sourceHeight);
        destinationX >>= 1;
        destinationY >>= 1;
        sourceWidth >>= 1;
        sourceHeight >>= 1;

        if ((destinationX & 3) != 0 || (destinationY & 3) != 0)
            break;

        CopyImageTileLevel_DXT5(destinationWidth,
                                destinationPixels, sourcePixels,
                                destinationX, destinationY,
                                sourceWidth, sourceHeight);
    } while (sourceWidth > 1 || sourceHeight > 1);
}

/* Source: CoDUOMP.exe 0x00509410..0x00509469.
 * Name and seven-argument signature: exact same-module Mac symbol
 * CopyImageTile_RGBA. Source rows are tightly packed; destination rows use the
 * owning texture-sheet image width. */
void CopyImageTile_RGBA(const image_t *destinationImage,
                        uint8_t *destinationPixels,
                        const uint8_t *sourcePixels,
                        uint16_t destinationX, uint16_t destinationY,
                        uint16_t sourceWidth, uint16_t sourceHeight)
{
    uint8_t *destination = destinationPixels +
        (destinationY * destinationImage->width + destinationX) *
        R_PIXEL_COMPONENT_COUNT;
    uint16_t row;

    /* 0x00509449 calls Com_Memcpy; 0x00509452 rereads the sheet width for
     * each destination row step. */
    for (row = 0; row < sourceHeight; ++row) {
        Com_Memcpy(destination, sourcePixels,
                   sourceWidth * R_PIXEL_COMPONENT_COUNT);
        sourcePixels += sourceWidth * R_PIXEL_COMPONENT_COUNT;
        destination += destinationImage->width * R_PIXEL_COMPONENT_COUNT;
    }
}

/* Source: CoDUOMP.exe 0x00509470..0x005096cf.
 * Name and six-argument source signature: exact same-module Mac symbol
 * LoadImageTile. The allocation-end pointer is carried by the recursive image
 * group upload API and forwarded to the DXT tile copies (Mac 0x64580 passes
 * it in r6), which never dereference it; Windows keeps its stack slot.
 * Retail 0x005094f4 and 0x005096c9 return straight after each load error. */
void LoadImageTile(image_t *image, image_t *destinationImage,
                   uint8_t *destinationPixels,
                   uint8_t *destinationPixelsEnd,
                   uint16_t destinationX, uint16_t destinationY)
{
    uint8_t *sourcePixels;
    uint16_t sourceWidth;
    uint16_t sourceHeight;
    uint32_t format;
    qboolean mipMapsAvailable;
    int32_t picmip;

    image->flags &= ~IMAGE_FLAG_DELAYED_UPLOAD;
    image->texnum = destinationImage->texnum;
    image->link.textureSheet = destinationImage;
    image->state.sheet.x = destinationX;
    image->state.sheet.y = destinationY;
    image->state.sheet.rotated = image->width < image->height;

    --tr.delayedImageCount;
    R_LoadImage(image->imgName, &sourcePixels, &sourceWidth, &sourceHeight,
                &format, &mipMapsAvailable, R_IMAGE_LOAD_TILE);

    if (sourcePixels == NULL) {
        ri.Error(ERR_DROP,
                 "\x15image '%s' got deleted between initial scan and actual "
                 "load\n",
                 image->imgName);
        return;
    }

    if ((uint32_t)sourceWidth + sourceHeight !=
            (uint32_t)image->width + image->height ||
        (sourceWidth != image->width && sourceWidth != image->height) ||
        format != image->internalFormat ||
        (format != GL_RGBA && mipMapsAvailable == qfalse &&
         (image->flags & IMAGE_FLAG_MIPMAP) != 0)) {
        ri.Error(ERR_DROP,
                 "\x15image '%s' changed between initial scan and actual "
                 "load\n",
                 image->imgName);
        return;
    }

    picmip = R_PicmipForImageFlags(image->flags);
    while (picmip != 0 && sourceWidth > 4 && sourceHeight > 4) {
        sourcePixels = R_MipMap(image->imgName, sourcePixels,
                                sourceWidth, sourceHeight, format,
                                R_IMAGE_LOAD_TILE);
        if (sourcePixels == NULL) {
            ri.Error(ERR_DROP,
                     "\x15tried to put image '%s' on a texture sheet, but it "
                     "has an invalid custom mipmap\n",
                     image->imgName);
        }
        sourceWidth >>= 1;
        sourceHeight >>= 1;
        --picmip;
    }

    /* Retail 0x5095c5 goes straight from the picmip loop to the copy: it
     * has no maximum-texture-size reduction and no sheet-bounds check. */
    switch (destinationImage->internalFormat) {
    case GL_RGBA:
        CopyImageTile_RGBA(destinationImage, destinationPixels, sourcePixels,
                           destinationX, destinationY,
                           sourceWidth, sourceHeight);
        break;
    case GL_COMPRESSED_RGB_S3TC_DXT1_EXT:
    case GL_COMPRESSED_RGBA_S3TC_DXT1_EXT:
        CopyImageTile_DXT1(destinationImage, destinationPixels, sourcePixels,
                           destinationPixelsEnd, destinationX, destinationY,
                           sourceWidth, sourceHeight);
        break;
    case GL_COMPRESSED_RGBA_S3TC_DXT3_EXT:
        CopyImageTile_DXT3(destinationImage, destinationPixels, sourcePixels,
                           destinationPixelsEnd, destinationX, destinationY,
                           sourceWidth, sourceHeight);
        break;
    case GL_COMPRESSED_RGBA_S3TC_DXT5_EXT:
        CopyImageTile_DXT5(destinationImage, destinationPixels, sourcePixels,
                           destinationPixelsEnd, destinationX, destinationY,
                           sourceWidth, sourceHeight);
        break;
    default:
        break;
    }

    R_FreeImageAllocations();
}

/* Source: CoDUOMP.exe 0x005096d0..0x005097a6.
 * Name and signature: exact same-module Mac symbol UploadImageGroup_r. The
 * terminal node is distinguished by next == NULL; preceding elements point
 * to child lists and advance one sheet coordinate by the child's extent. */
void UploadImageGroup_r(renderer_image_group_node_t *group,
                        image_t *destinationImage,
                        uint8_t *destinationPixels,
                        uint8_t *destinationPixelsEnd,
                        uint16_t destinationX, uint16_t destinationY)
{
    while (group->next != NULL) {
        if (group->width == group->child->width) {
            UploadImageGroup_r(group->child, destinationImage,
                               destinationPixels, destinationPixelsEnd,
                               destinationX, destinationY);
            destinationY += group->child->height;
        } else {
            UploadImageGroup_r(group->child, destinationImage,
                               destinationPixels, destinationPixelsEnd,
                               destinationX, destinationY);
            destinationX += group->child->width;
        }
        group = group->next;
    }

    if (r_debugOptTex->integer != 0) {
        ri.Printf(R_PRINT_ALL,
                  "  %-36s(%4i,%4i)%4i x %4i from %4i x %4i\n",
                  group->image->imgName, destinationX, destinationY,
                  group->width, group->height,
                  group->image->width, group->image->height);
    }

    LoadImageTile(group->image, destinationImage,
                  destinationPixels, destinationPixelsEnd,
                  destinationX, destinationY);
}

/* Source: CoDUOMP.exe 0x005097b0..0x00509929.
 * Name and signature: exact same-module Mac symbol UploadImageGroup. A lone
 * image bypasses sheet creation; a merged group allocates one packed buffer,
 * fills it recursively, uploads it as one GL texture, then releases the
 * temporary zone allocation. */
void UploadImageGroup(renderer_image_group_node_t *group,
                      int32_t groupIndex, uint32_t format, uint32_t flags)
{
    image_t *sheetImage;
    int32_t allocationBytes;
    uint8_t *pixels;
    if (group->next == NULL) {
        if (r_debugOptTex->integer != 0) {
            ri.Printf(R_PRINT_ALL,
                      "image %2i: %4i x %4i from %4i x %4i -- %s\n",
                      groupIndex, group->width, group->height,
                      group->image->width, group->image->height,
                      group->image->imgName);
        }
        R_LoadSingleDelayedImage(group->image);
        return;
    }

    if (r_debugOptTex->integer != 0) {
        ri.Printf(R_PRINT_ALL, "sheet %2i: %4i x %4i\n",
                  groupIndex, group->width, group->height);
    }

    sheetImage =
        R_AllocImage(va("*sheet%03i", groupIndex), GL_TEXTURE_2D,
                     group->width, group->height, flags,
                     R_IMAGE_TRACK_MODEL);
    sheetImage->internalFormat = format;

    /* Retail 0x509862..0x5098b1 sums the level sizes with no validity or
     * overflow check before the allocation. */
    allocationBytes =
        GetCardMemoryAmount(format, group->width, group->height);
    if (format != GL_RGBA && (sheetImage->flags & IMAGE_FLAG_MIPMAP) != 0) {
        int32_t mipWidth = group->width;
        int32_t mipHeight = group->height;

        do {
            mipWidth = (mipWidth + 1) >> 1;
            mipHeight = (mipHeight + 1) >> 1;
            allocationBytes +=
                GetCardMemoryAmount(format, mipWidth, mipHeight);
        } while (mipWidth != 1 || mipHeight != 1);
    }

    pixels = ri.Z_Malloc(allocationBytes);
    UploadImageGroup_r(group, sheetImage, pixels,
                       pixels + allocationBytes, 0, 0);

    if (format == GL_RGBA && r_debugOptTex->integer != 0) {
        SaveJPG(va("%s.jpg", sheetImage->imgName + 1), 100,
                sheetImage->width, sheetImage->height,
                qfalse, pixels);
    }

    (void)R_CreateImageInternal(sheetImage, pixels, GL_TEXTURE_2D,
                                format, NULL);
    ri.Z_Free(pixels);
}

/* Source: CoDUOMP.exe 0x00509930..0x00509974.
 * Name and signature: exact same-module Mac symbol
 * compare_mergable_common. The spelling is retained from the original symbol. */
int compare_mergable_common(const renderer_image_group_node_t *left,
                            const renderer_image_group_node_t *right)
{
    const int32_t leftShortSide =
        left->width < left->height ? left->width : left->height;
    const int32_t rightShortSide =
        right->width < right->height ? right->width : right->height;
    int32_t difference = leftShortSide - rightShortSide;

    if (difference == 0) {
        difference = (left->width + left->height) -
                     (right->width + right->height);
        if (difference == 0)
            difference = left->triangleCount - right->triangleCount;
    }
    return difference;
}

/* Source: CoDUOMP.exe 0x00509980..0x005099a1.
 * Name: exact same-module Mac symbol compare_mergable_grouped. */
int compare_mergable_grouped(const void *leftElement,
                             const void *rightElement)
{
    const renderer_image_group_node_t *left =
        *(renderer_image_group_node_t *const *)leftElement;
    const renderer_image_group_node_t *right =
        *(renderer_image_group_node_t *const *)rightElement;
    const int32_t difference = left->group - right->group;

    return difference != 0
        ? difference : compare_mergable_common(left, right);
}

/* Source: CoDUOMP.exe 0x005099b0..0x005099dc.
 * Name: exact same-module Mac symbol compare_mergable_ungrouped. Null array
 * elements sort after live group nodes before the common size/triangle-count
 * ordering. */
int compare_mergable_ungrouped(const void *leftElement,
                               const void *rightElement)
{
    const renderer_image_group_node_t *left =
        *(renderer_image_group_node_t *const *)leftElement;
    const renderer_image_group_node_t *right =
        *(renderer_image_group_node_t *const *)rightElement;

    if (left == NULL)
        return right != NULL;
    if (right == NULL)
        return -1;
    return compare_mergable_common(left, right);
}

/* Source: CoDUOMP.exe 0x005099e0..0x00509a8d.
 * Name and signature: exact same-module Mac symbol PickMergeDirection. The
 * lookahead favors a vertical merge when doing so preserves a later matching
 * pair; zero means side-by-side and one means stacked. */
renderer_image_merge_direction_t PickMergeDirection(
    renderer_image_group_node_t *const *groups,
    int32_t groupCount, int32_t groupIndex)
{
    int32_t scanIndex;

    if (groups[groupIndex]->width == groups[groupIndex]->height)
        return R_IMAGE_MERGE_HORIZONTAL;
    if (groups[groupIndex]->width == glConfig.maxTextureSize)
        return R_IMAGE_MERGE_VERTICAL;

    for (scanIndex = groupIndex + 1; scanIndex < groupCount; ++scanIndex) {
        if (groups[scanIndex]->height != groups[groupIndex]->height)
            break;
        if (groups[scanIndex]->width > groups[groupIndex]->width * 2)
            break;
        if (groups[scanIndex]->width == groups[groupIndex]->width * 2) {
            while (scanIndex < groupCount &&
                   groups[scanIndex]->height == groups[groupIndex]->height)
                ++scanIndex;
            while (scanIndex < groupCount &&
                   groups[scanIndex]->width < groups[groupIndex]->width &&
                   groups[scanIndex]->height == groups[groupIndex]->height * 2)
                ++scanIndex;
            if (scanIndex < groupCount &&
                groups[scanIndex]->width == groups[groupIndex]->width &&
                groups[scanIndex]->height == groups[groupIndex]->height * 2)
                return R_IMAGE_MERGE_VERTICAL;
            return R_IMAGE_MERGE_HORIZONTAL;
        }
    }

    return R_IMAGE_MERGE_VERTICAL;
}

/* Source: CoDUOMP.exe 0x00509a90..0x00509bd1.
 * Name and signature: exact same-module Mac symbol MergeImageList. Equal-size
 * adjacent groups are replaced by a node from caller-owned merge storage and
 * reinserted into the list's height/width ordering. */
int32_t MergeImageList(renderer_image_group_node_t **groups,
                       int32_t groupCount,
                       renderer_image_group_node_t *mergeNodes,
                       int32_t mergeNodeCount)
{
    int32_t groupIndex;
    if (groupCount == 1)
        return mergeNodeCount;

    groupIndex = 1;
    while (groupIndex < groupCount) {
        renderer_image_group_node_t *merged;
        int32_t scanIndex;

        if (groups[groupIndex]->height == glConfig.maxTextureSize)
            return mergeNodeCount;

        if (groups[groupIndex]->width != groups[groupIndex - 1]->width ||
            groups[groupIndex]->height != groups[groupIndex - 1]->height) {
            ++groupIndex;
            continue;
        }

        merged = &mergeNodes[mergeNodeCount];
        merged->child = groups[groupIndex - 1];
        merged->next = groups[groupIndex];
        merged->group = groups[groupIndex]->group;
        merged->triangleCount =
            groups[groupIndex]->triangleCount + groups[groupIndex - 1]->triangleCount;

        switch (PickMergeDirection(groups, groupCount, groupIndex)) {
        case R_IMAGE_MERGE_VERTICAL:
            merged->width = groups[groupIndex]->width;
            merged->height = groups[groupIndex]->height * 2;
            break;
        case R_IMAGE_MERGE_HORIZONTAL:
            merged->width = groups[groupIndex]->width * 2;
            merged->height = groups[groupIndex]->height;
            break;
        }

        for (scanIndex = groupIndex + 1; scanIndex < groupCount; ++scanIndex) {
            if (groups[scanIndex]->height > merged->height)
                break;
            if (groups[scanIndex]->height == merged->height &&
                groups[scanIndex]->width >= merged->width)
                break;
            groups[scanIndex - 2] = groups[scanIndex];
        }
        groups[scanIndex - 2] = merged;

        for (; scanIndex < groupCount; ++scanIndex)
            groups[scanIndex - 1] = groups[scanIndex];
        groups[scanIndex - 1] = NULL;

        --groupCount;
        ++mergeNodeCount;
    }

    return mergeNodeCount;
}

/* Source: CoDUOMP.exe 0x00509be0..0x00509c91.
 * Name and signature: exact same-module Mac symbol CombineImageGroups. One
 * equal-size adjacent pair is enough to unify the pair's group ids throughout
 * the list; regrouping the sorted array makes the next combination discoverable. */
int32_t CombineImageGroups(renderer_image_group_node_t **groups,
                           int32_t *groupCount)
{
    int32_t groupIndex;
    coduo_crt_qsort(groups, (size_t)*groupCount, sizeof(*groups),
                        compare_mergable_ungrouped);
    while (*groupCount != 0 && groups[*groupCount - 1] == NULL)
        --*groupCount;

    for (groupIndex = 1; groupIndex < *groupCount; ++groupIndex) {
        int32_t survivingGroup;
        int32_t replacedGroup;
        int32_t scanIndex;

        if (groups[groupIndex]->height == glConfig.maxTextureSize)
            break;

        if (groups[groupIndex]->width == groups[groupIndex - 1]->width &&
            groups[groupIndex]->height == groups[groupIndex - 1]->height) {
            replacedGroup = groups[groupIndex]->group;
            survivingGroup = groups[groupIndex - 1]->group;
            for (scanIndex = 0; scanIndex < *groupCount; ++scanIndex) {
                if (groups[scanIndex]->group == replacedGroup)
                    groups[scanIndex]->group = survivingGroup;
            }

            coduo_crt_qsort(groups, (size_t)*groupCount, sizeof(*groups),
                            compare_mergable_grouped);
            return survivingGroup;
        }
    }

    return 0;
}

/* Source: CoDUOMP.exe 0x00509ca0..0x00509f0a.
 * Name and signature: exact same-module Mac symbol
 * MergeAndLoadDelayedImages. Stack-owned leaf and merge nodes describe every
 * packed group; group ids are first merged independently, then compatible
 * groups are combined until no equal-size pair remains. */
void MergeAndLoadDelayedImages(image_t **images, int32_t imageCount,
                               uint32_t format, uint32_t flags)
{
    renderer_image_group_node_t *nodes;
    renderer_image_group_node_t **groups;
    int32_t imageIndex;
    int32_t mergeNodeCount;
    int32_t groupStart;
    int32_t combinedGroup;
    int32_t groupIndex;
    int32_t picmip;
    int32_t clampedPicmip;

    if (r_debugOptTex->integer != 0)
        ri.Printf(R_PRINT_ALL, "%i groups -> ", imageCount);

    nodes = CODUO_ALLOCA((imageCount * 2 - 1) * sizeof(*nodes));
    groups = CODUO_ALLOCA((imageCount * 2 - 1) * sizeof(*groups));

    for (imageIndex = 0; imageIndex < imageCount; ++imageIndex) {
        nodes[imageIndex].image = images[imageIndex];
        nodes[imageIndex].next = NULL;
        nodes[imageIndex].group = images[imageIndex]->state.delay.group;
        nodes[imageIndex].triangleCount =
            images[imageIndex]->state.delay.groupTriCount;
        nodes[imageIndex].width =
            images[imageIndex]->width > images[imageIndex]->height
                ? images[imageIndex]->width : images[imageIndex]->height;
        nodes[imageIndex].height = images[imageIndex]->width +
                                   images[imageIndex]->height -
                                   nodes[imageIndex].width;

        /* Retail 0x00509d57 tests the picmip flag before the in-place
         * R_PicmipForImageFlags copy (0x00509d5d..0x00509d8f) tests it again.
         * The two ->integer loads tail-merge into one select (cvar pointer
         * and picmip share EDI) and the clamp goes through a select into a
         * second register. */
        if (images[imageIndex]->flags & IMAGE_FLAG_ALLOW_PICMIP) {
            uint32_t imageFlags = images[imageIndex]->flags;
            picmip = (imageFlags & IMAGE_FLAG_USE_PICMIP2) != 0 ? r_picmip2->integer : r_picmip->integer;
            if ((imageFlags & IMAGE_FLAG_ALLOW_PICMIP) == 0) {
                picmip = 0;
            } else {
                clampedPicmip = picmip > R_MAX_PICMIP ? R_MAX_PICMIP : picmip;
                picmip = clampedPicmip & ~(clampedPicmip >> 31);
            }
            while (picmip != 0 && nodes[imageIndex].width > 4 &&
                   nodes[imageIndex].height > 4) {
                nodes[imageIndex].width >>= 1;
                nodes[imageIndex].height >>= 1;
                --picmip;
            }
        }
        while (nodes[imageIndex].width > glConfig.maxTextureSize) {
            nodes[imageIndex].width >>= 1;
            nodes[imageIndex].height >>= 1;
        }
        groups[imageIndex] = &nodes[imageIndex];
    }

    mergeNodeCount = imageCount;
    coduo_crt_qsort(groups, (size_t)imageCount, sizeof(*groups),
                        compare_mergable_grouped);

    for (groupStart = 0; groupStart < imageCount;) {
        int32_t groupEnd = groupStart + 1;
        while (groupEnd < imageCount &&
               groups[groupStart]->group == groups[groupEnd]->group) {
            ++groupEnd;
        }
        mergeNodeCount = MergeImageList(
            &groups[groupStart], groupEnd - groupStart,
            nodes, mergeNodeCount);
        groupStart = groupEnd;
    }

    while ((combinedGroup = CombineImageGroups(groups, &imageCount)) != 0) {
        int32_t groupStart = 0;
        int32_t groupEnd;
        while (groups[groupStart]->group != combinedGroup)
            ++groupStart;

        /* Retail 0x00509e86..0x00509e95 compares against the start
         * node's group, not the returned group id. */
        groupEnd = groupStart + 1;
        while (groupEnd < imageCount &&
               groups[groupStart]->group == groups[groupEnd]->group) {
            ++groupEnd;
        }
        mergeNodeCount = MergeImageList(
            &groups[groupStart], groupEnd - groupStart,
            nodes, mergeNodeCount);
    }

    if (r_debugOptTex->integer != 0)
        ri.Printf(R_PRINT_ALL, "%i groups\n", imageCount);

    for (groupIndex = 0;
         groupIndex < imageCount; ++groupIndex) {
        UploadImageGroup(groups[groupIndex], groupIndex, format, flags);
    }
}

/* Source: CoDUOMP.exe 0x00509f10..0x00509f32.
 * Name and signature: exact same-module Mac symbol compare_image_types. */
int compare_image_types(const void *leftElement, const void *rightElement)
{
    const image_t *left = *(image_t *const *)leftElement;
    const image_t *right = *(image_t *const *)rightElement;
    const int32_t formatDifference =
        left->internalFormat - right->internalFormat;

    if (formatDifference != 0)
        return formatDifference;
    return (int32_t)(left->flags & IMAGE_FLAG_MIPMAP) -
           (int32_t)(right->flags & IMAGE_FLAG_MIPMAP);
}

/* Source: CoDUOMP.exe 0x00509f40..0x0050a029.
 * Name and signature: exact same-module Mac symbol R_LoadDelayedImages. The
 * working list contains only delayed images and is partitioned by internal
 * format and mip-chain requirement before texture-sheet packing. */
void R_LoadDelayedImages(void)
{
    image_t **delayedImages;
    int32_t delayedImageCount;
    int32_t imageIndex;
    int32_t typeStart;
    tr.delayedImageGroup = 0;
    if (tr.delayedImageCount == 0)
        return;

    delayedImages = CODUO_ALLOCA(
        (size_t)tr.delayedImageCount * sizeof(*delayedImages));
    delayedImageCount = 0;

    for (imageIndex = 0;
         imageIndex < tr.imageCount; ++imageIndex) {
        image_t *image = tr.images[imageIndex];
        if (image != NULL &&
            (image->flags & IMAGE_FLAG_DELAYED_UPLOAD) != 0) {
            delayedImages[delayedImageCount++] = image;
        }
    }

    coduo_crt_qsort(delayedImages, (size_t)delayedImageCount,
                        sizeof(*delayedImages), compare_image_types);

    for (typeStart = 0; typeStart < delayedImageCount;) {
        int32_t typeEnd = typeStart + 1;
        image_t *firstImage;
        while (typeEnd < delayedImageCount &&
               delayedImages[typeStart]->internalFormat ==
                   delayedImages[typeEnd]->internalFormat &&
               ((delayedImages[typeEnd]->flags ^
                 delayedImages[typeStart]->flags) & IMAGE_FLAG_MIPMAP) == 0) {
            ++typeEnd;
        }

        firstImage = delayedImages[typeStart];
        MergeAndLoadDelayedImages(
            &delayedImages[typeStart], typeEnd - typeStart,
            firstImage->internalFormat,
            firstImage->flags & IMAGE_FLAG_MIPMAP);
        typeStart = typeEnd;
    }

    tr.delayedImageCount = 0;
}

/* Source: CoDUOMP.exe 0x0050a030..0x0050a256.
 * Name: exact same-module Mac symbol R_CreateDlightImage. The radial formula,
 * cvar defaults, truncation and clamp, image flags, and optional diagnostic TGA
 * are all proved independently by the Windows instructions. */
static void R_CreateDlightImage(void)
{
    uint8_t pixels[R_DLIGHT_IMAGE_SIZE][R_DLIGHT_IMAGE_SIZE][4];
    renderer_dlight_tga_t tga;
    cvar_t *radius =
        ri.Cvar_Get("r_dlightRadius", "0.1124278", CVAR_NONE);
    cvar_t *shift =
        ri.Cvar_Get("r_dlightShift", "0.3162278", CVAR_NONE);

    const float shiftSquared = shift->value * shift->value;
    /* Retail 0x0050a088 loads radius->value once, before unitFalloff. */
    const float radiusValue = radius->value;
    const float unitFalloff = 1.0f / (shiftSquared + 1.0f);
    const float radiusFalloff =
        1.0f / (radiusValue * radiusValue + shiftSquared);
    const float intensityScale = 255.0f / (radiusFalloff - unitFalloff);

    /* Exact Windows float 0x3a841883, mathematically 1/(31.5*31.5). */
    const float normalizedDistanceScale = 0.001007810584269464f;
    int32_t x;
    for (x = 0; x < R_DLIGHT_IMAGE_SIZE; ++x) {
        const float centeredX = 31.5f - (float)x;
        int32_t y;
        for (y = 0; y < R_DLIGHT_IMAGE_SIZE; ++y) {
            const float centeredY = 31.5f - (float)y;
            const float normalizedDistanceSquared =
                (centeredY * centeredY + centeredX * centeredX) *
                normalizedDistanceScale;
            /* Retail 0x0050a0c1..0x0050a0c9 multiplies the stored scale by
             * 1 / (shift^2 + 1) once, outside both loops. */
            int32_t intensity = (int32_t)(
                intensityScale /
                    (normalizedDistanceSquared + shiftSquared) -
                intensityScale * (1.0f / (shiftSquared + 1.0f)));

            if (intensity > 255)
                intensity = 255;
            else if (intensity < 0)
                intensity = 0;

            pixels[y][x][0] =
            pixels[y][x][1] =
            pixels[y][x][2] = intensity;
            pixels[y][x][3] = 255;
        }
    }

    tr.dlightImage = R_CreateImage(
        "*dlight", &pixels[0][0][0],
        R_DLIGHT_IMAGE_SIZE, R_DLIGHT_IMAGE_SIZE, GL_RGBA,
        IMAGE_FLAG_CLAMP_S | IMAGE_FLAG_CLAMP_T,
        R_IMAGE_TRACK_MISC, NULL);

    /* Retail 0x0050a17a/0x0050a18a test cvar +0x18, modificationCount: the
     * diagnostic TGA is written once either cvar has been changed. */
    if (radius->modificationCount > 1 || shift->modificationCount > 1) {
        memset(&tga.header, 0, sizeof(tga.header));
        tga.header.imageType = 2;
        tga.header.width[0] = R_DLIGHT_IMAGE_SIZE & 255;
        tga.header.width[1] = R_DLIGHT_IMAGE_SIZE >> 8;
        tga.header.height[0] = R_DLIGHT_IMAGE_SIZE & 255;
        tga.header.height[1] = R_DLIGHT_IMAGE_SIZE >> 8;
        tga.header.pixelSize = 32;
        memcpy(tga.imageData, pixels, sizeof(pixels));
        ri.FS_WriteFile("dlight.tga", &tga, (int32_t)sizeof(tga));
    }
}

/* Source: CoDUOMP.exe 0x0050a260..0x0050a359.
 * Name: exact same-module Mac symbol R_CreateDefaultImage. The Mac body proves
 * that the Windows optimizer inlined the source-level R_CreateImage call. */
static void R_CreateDefaultImage(void)
{
    uint8_t pixels[R_DEFAULT_IMAGE_SIZE][R_DEFAULT_IMAGE_SIZE][4];
    int32_t coordinate;

    memset(pixels, 32, sizeof(pixels));
    for (coordinate = 0; coordinate < R_DEFAULT_IMAGE_SIZE; ++coordinate) {
        pixels[0][coordinate][0] =
        pixels[0][coordinate][1] =
        pixels[0][coordinate][2] = 0;
        pixels[0][coordinate][3] = 255;

        pixels[R_DEFAULT_IMAGE_SIZE - 1][coordinate][0] =
        pixels[R_DEFAULT_IMAGE_SIZE - 1][coordinate][1] =
        pixels[R_DEFAULT_IMAGE_SIZE - 1][coordinate][2] = 0;
        pixels[R_DEFAULT_IMAGE_SIZE - 1][coordinate][3] = 255;

        pixels[coordinate][0][0] =
        pixels[coordinate][0][1] =
        pixels[coordinate][0][2] = 0;
        pixels[coordinate][0][3] = 255;

        pixels[coordinate][R_DEFAULT_IMAGE_SIZE - 1][0] =
        pixels[coordinate][R_DEFAULT_IMAGE_SIZE - 1][1] =
        pixels[coordinate][R_DEFAULT_IMAGE_SIZE - 1][2] = 0;
        pixels[coordinate][R_DEFAULT_IMAGE_SIZE - 1][3] = 255;
    }

    tr.defaultImage = R_CreateImage(
        "*default", &pixels[0][0][0],
        R_DEFAULT_IMAGE_SIZE, R_DEFAULT_IMAGE_SIZE, GL_RGBA,
        IMAGE_FLAG_MIPMAP, R_IMAGE_TRACK_MISC, NULL);
}

/* Source: CoDUOMP.exe 0x0050a360..0x0050a370.
 * Name and argument: exact same-module Mac symbol
 * SmallestTextureSizeFitting. Callers supply positive dimensions. */
int32_t SmallestTextureSizeFitting(int32_t dimension)
{
    int32_t textureSize = 1;

    --dimension;
    while (dimension != 0) {
        dimension >>= 1;
        textureSize <<= 1;
    }
    return textureSize;
}

/* Source: CoDUOMP.exe 0x0050a380..0x0050a435.
 * Name: exact same-module Mac symbol R_CreateScreenImage. */
static void R_CreateScreenImage(void)
{
    const int32_t textureWidth =
        SmallestTextureSizeFitting(glConfig.vidWidth);
    const int32_t textureHeight =
        SmallestTextureSizeFitting(glConfig.vidHeight);

    uint8_t *pixels;

    pixels = ri.Hunk_AllocateTempMemory(textureWidth * textureHeight * 4);
    Com_Memset(pixels, 255, textureWidth * textureHeight * 4);

    tr.screenImage = R_CreateImage(
        "*screen", pixels, textureWidth, textureHeight, GL_RGBA,
        IMAGE_FLAG_COLOR_DEPTH | IMAGE_FLAG_CLAMP_S | IMAGE_FLAG_CLAMP_T,
        R_IMAGE_TRACK_MISC, NULL);
    tr.screenImageWidth = textureWidth;
    tr.screenImageHeight = textureHeight;

    ri.Hunk_FreeTempMemory(pixels);
}

/* Source: CoDUOMP.exe 0x0050a440..0x0050a648.
 * Name: exact same-module Mac symbol R_CreateBuiltinImages. The Mac body proves
 * the source-level R_CreateImage calls that MSVC expanded inline. */
void R_CreateBuiltinImages(void)
{
    uint8_t pixels[R_BUILTIN_IMAGE_SIZE][R_BUILTIN_IMAGE_SIZE][4];
    int32_t x;
    int32_t y;
    int32_t imageIndex;

    R_CreateDefaultImage();

    memset(pixels, 255, sizeof(pixels));
    tr.whiteImage = R_CreateImage(
        "*white", &pixels[0][0][0],
        R_BUILTIN_UPLOAD_SIZE, R_BUILTIN_UPLOAD_SIZE, GL_RGBA,
        IMAGE_FLAG_NONE, R_IMAGE_TRACK_MISC, NULL);

    /* with overbright bits active, we need an image which is some fraction
     * of full color, for default lightmaps, etc */
    for (x = 0; x < R_BUILTIN_IMAGE_SIZE; x++) {
        for (y = 0; y < R_BUILTIN_IMAGE_SIZE; y++) {
            pixels[y][x][0] =
            pixels[y][x][1] =
            pixels[y][x][2] = tr.identityLightByte;
            pixels[y][x][3] = 255;
        }
    }
    tr.identityLightImage = R_CreateImage(
        "*identityLight", &pixels[0][0][0],
        R_BUILTIN_UPLOAD_SIZE, R_BUILTIN_UPLOAD_SIZE, GL_RGBA,
        IMAGE_FLAG_NONE, R_IMAGE_TRACK_MISC, NULL);

    memset(pixels, 192, sizeof(pixels));
    tr.grayImage = R_CreateImage(
        "*gray", &pixels[0][0][0],
        R_BUILTIN_UPLOAD_SIZE, R_BUILTIN_UPLOAD_SIZE, GL_RGBA,
        IMAGE_FLAG_NONE, R_IMAGE_TRACK_MISC, NULL);

    for (imageIndex = 0;
         imageIndex < R_MAX_SCRATCH_IMAGES;
         ++imageIndex) {
        tr.scratchImages[imageIndex] = R_CreateImage(
            "*scratch", &pixels[0][0][0],
            R_BUILTIN_IMAGE_SIZE, R_BUILTIN_IMAGE_SIZE, GL_RGBA,
            IMAGE_FLAG_ALLOW_PICMIP | IMAGE_FLAG_CLAMP_S |
                IMAGE_FLAG_CLAMP_T,
            R_IMAGE_TRACK_MISC, NULL);
    }

    R_CreateDlightImage();
    R_CreateScreenImage();
}
#endif

#if !defined(RENDERER_IMAGE_C_PIECE) || RENDERER_IMAGE_C_PIECE == 3
/* Source: CoDUOMP.exe 0x0050a860..0x0050a87a.
 * Name: exact same-module Mac symbol R_InitImages. The Windows R_Init copy is
 * inlined, while this retained out-of-line body performs the same sequence. */
void R_InitImages(void)
{
    memset(hashTable, 0, sizeof(hashTable));
    R_SetColorMappings();
    R_CreateBuiltinImages();
}

/* Source: CoDUOMP.exe 0x0050a880..0x0050a99d.
 * Name: exact same-module Mac symbol R_DeleteTextures. Mac proves the two
 * source-level GL_SelectTexture calls that MSVC expanded in the Windows body. */
void R_DeleteTextures(void)
{
    int32_t imageIndex;
    for (imageIndex = 0; imageIndex < tr.imageCount; ++imageIndex) {
        qglDeleteTextures(1, &tr.images[imageIndex]->texnum);
    }

    memset(tr.images, 0, sizeof(tr.images));
    memset(glState.currenttextures, 0, sizeof(glState.currenttextures));

    if (qglBindTexture == NULL)
        return;

    if (qglActiveTextureARB != NULL) {
        GL_SelectTexture(1);
        qglBindTexture(GL_TEXTURE_2D, 0);
        GL_SelectTexture(0);
        qglBindTexture(GL_TEXTURE_2D, 0);
    } else {
        qglBindTexture(GL_TEXTURE_2D, 0);
    }
}
#endif

#if !defined(RENDERER_IMAGE_C_PIECE) || RENDERER_IMAGE_C_PIECE == 4
/* Source: CoDUOMP.exe 0x0050aa90..0x0050aa97.
 * The original retained helper receives a GL texture number in EAX and
 * performs an unchecked lookup in tr.images: `mov eax,[eax*4+0x04888b20]`
 * addresses tr.images (0x04889b20) less R_IMAGE_FIRST_TEXTURE_ID entries.
 * No corresponding Mac symbol survived. */
image_t *R_GetImageByIndex(int32_t texnum)
{
    return tr.images[texnum - R_IMAGE_FIRST_TEXTURE_ID];
}
#endif

#if !defined(RENDERER_IMAGE_C_PIECE) || RENDERER_IMAGE_C_PIECE == 5
/* Source: CoDUOMP.exe 0x0050aad0..0x0050ab66.
 * Name and signature: exact same-module Mac symbol
 * R_ColorShiftLightingBytes. The Windows OR gate, maximum-channel selection,
 * integer scaling, and alpha copy are retained verbatim. */
void R_ColorShiftLightingBytes(const uint8_t in[4], uint8_t out[4])
{
    int32_t shift;
    int32_t r;
    int32_t g;
    int32_t b;

    /* Quake III's r_mapOverBrightBits term is the constant 1 here. */
    shift = 1 - tr.overbrightBits;

    r = in[0] << shift;
    g = in[1] << shift;
    b = in[2] << shift;

    if ((r | g | b) > 255) {
        int32_t max;

        max = r > g ? r : g;
        max = max > b ? max : b;
        r = r * 255 / max;
        g = g * 255 / max;
        b = b * 255 / max;
    }

    out[0] = r;
    out[1] = g;
    out[2] = b;
    out[3] = in[3];
}
#endif

#if !defined(RENDERER_IMAGE_C_PIECE) || RENDERER_IMAGE_C_PIECE == 6
/* Source: CoDUOMP.exe 0x0050af10..0x0050af70.
 * Name and five-argument source signature: exact same-module Mac symbol
 * R_CopyLightmap. The source is packed RGB; the copied alpha byte is replaced
 * with the proved opaque value after every color-shift call. */
void R_CopyLightmap(uint8_t *destination, const uint8_t *source,
                    int32_t destinationX, int32_t destinationY,
                    int32_t destinationWidth)
{
    uint8_t *out;
    int32_t row;
    int32_t column;

    out = &destination[(destinationY * destinationWidth + destinationX) *
                       R_LIGHTMAP_DESTINATION_COMPONENTS];
    for (row = 0; row < R_LIGHTMAP_SIZE; ++row) {
        for (column = 0; column < R_LIGHTMAP_SIZE; ++column) {
            R_ColorShiftLightingBytes(source, out);
            out[3] = 255;
            source += R_LIGHTMAP_SOURCE_COMPONENTS;
            out += R_LIGHTMAP_DESTINATION_COMPONENTS;
        }
        /* 0x0050af20: the row step excludes the 512 pixels just written. */
        out += (destinationWidth - R_LIGHTMAP_SIZE) *
               R_LIGHTMAP_DESTINATION_COMPONENTS;
    }
}
#endif
