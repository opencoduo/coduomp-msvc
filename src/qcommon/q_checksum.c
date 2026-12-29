#ifndef Q_CHECKSUM_C_DECLS
#define Q_CHECKSUM_C_DECLS
#include "reference_static_assert.h"
#include "q_checksum.h"
#include "q_memory.h"

#include <stddef.h>
#include <stdint.h>

#define MD4_INIT_STATE_0 UINT32_C(0x67452301)
#define MD4_INIT_STATE_1 UINT32_C(0xefcdab89)
#define MD4_INIT_STATE_2 UINT32_C(0x98badcfe)
#define MD4_INIT_STATE_3 UINT32_C(0x10325476)
#define MD4_BYTE_BITS 8
#define MD4_COUNT_HIGH_SHIFT 29
#define MD4_FINAL_LENGTH_SIZE 8
#define MD4_FINAL_COUNT_TARGET 56
#define MD4_FINAL_COUNT_TARGET_NEXT_BLOCK 120
#define COM_BLOCK_CHECKSUM_KEY_BYTES 4
#define COM_HASH_POSITION_BIAS 119
#define COM_HASH_MIX_SHIFT 10
#define MD4_ROUND2_CONSTANT UINT32_C(0x5a827999)
#define MD4_ROUND3_CONSTANT UINT32_C(0x6ed9eba1)

enum {
    MD4_STATE_WORD_COUNT = 4,
    MD4_COUNT_WORD_COUNT = 2,
    MD4_BLOCK_SIZE = 64,
    MD4_DIGEST_SIZE = 16,
    MD4_BLOCK_MASK = MD4_BLOCK_SIZE - 1
};

/* RFC 1320 reference context identity used by MD4Init/Update/Final. */
typedef struct {
    uint32_t state[MD4_STATE_WORD_COUNT];
    uint32_t count[MD4_COUNT_WORD_COUNT];
    uint8_t buffer[MD4_BLOCK_SIZE];
} MD4_CTX;

REFERENCE_STATIC_ASSERT_MSG(qcommon_q_checksum, __LINE__, sizeof(MD4_CTX) == 0x58,
               "MD4_CTX size mismatch");
REFERENCE_STATIC_ASSERT_MSG(qcommon_q_checksum, __LINE__, offsetof(MD4_CTX, state) == 0x00,
               "MD4_CTX.state offset mismatch");
REFERENCE_STATIC_ASSERT_MSG(qcommon_q_checksum, __LINE__, offsetof(MD4_CTX, count) == 0x10,
               "MD4_CTX.count offset mismatch");
REFERENCE_STATIC_ASSERT_MSG(qcommon_q_checksum, __LINE__, offsetof(MD4_CTX, buffer) == 0x18,
               "MD4_CTX.buffer offset mismatch");

static void MD4Transform(uint32_t state[4],
                         const uint8_t block[MD4_BLOCK_SIZE]);
static void Encode(uint8_t *output, const uint32_t *input,
                   uint32_t length);
static void Decode(uint32_t *output, const uint8_t *input,
                   uint32_t length);
/* Declarations for objects defined in a later piece of this file. */
extern uint8_t md4_padding[MD4_BLOCK_SIZE];

#endif /* Q_CHECKSUM_C_DECLS */

#if !defined(Q_CHECKSUM_C_PIECE) || Q_CHECKSUM_C_PIECE == 1
/*
 * The complete embedded MD4/checksum subsystem agrees between the two
 * authoritative executable targets:
 *
 *                               Windows CoDUOMP.exe   Linux coduo_lnxded
 * MD4Init                       0x00448c00             0x0807f628
 * MD4Update                     0x00448c30             0x0807f668
 * MD4Final                      0x00448cd0             0x0807f764
 * MD4Transform                  0x00448d90             0x0807f825
 * Encode                        0x004493f0             0x0807ff31
 * Decode                        0x00449430             0x0807ffd9
 * Com_BlockChecksum             0x00449470             0x08080055
 * Com_BlockChecksumKey          0x004494f0             0x080800b1
 * Com_HashKey                   0x00435480             0x0806ba16
 *
 * Both MD4 bodies use the same 0x58-byte context, little-endian word codec,
 * RFC 1320 round graph, bit-count updates, padding boundary, final context
 * clear, and decoded-word scratch clear. Both keyed wrappers update with the
 * four bytes of the native i386 key object before updating with the payload.
 * Com_HashKey uses signed input bytes, wrapping 32-bit multiply/add, and
 * arithmetic shifts by 10 and 20 on both targets.
 */
/* md4_padding is defined with the MD4 bodies (piece 2). */

uint32_t Com_HashKey(const char *text, int32_t length)
{
    int32_t hash;
    int32_t index;

    hash = 0;
    for (index = 0; index < length && text[index] != '\0'; index++) {
        hash += text[index] * (index + COM_HASH_POSITION_BIAS);
    }
    /* Retail 0x004354a9 folds with a chained SAR/XOR (FS_HashFileName). */
    hash = (((hash >> COM_HASH_MIX_SHIFT) ^ hash) >> COM_HASH_MIX_SHIFT) ^ hash;
    return hash;
}
#endif

#if !defined(Q_CHECKSUM_C_PIECE) || Q_CHECKSUM_C_PIECE == 2
/* Retail keeps md4_padding in the md4 unit's data, after l_script (0x005c5658). */
uint8_t md4_padding[MD4_BLOCK_SIZE] = {0x80};

static void MD4Init(MD4_CTX *context)
{
    context->count[1] = 0;
    context->count[0] = 0;
    context->state[0] = MD4_INIT_STATE_0;
    context->state[1] = MD4_INIT_STATE_1;
    context->state[2] = MD4_INIT_STATE_2;
    context->state[3] = MD4_INIT_STATE_3;
}

static void MD4Update(MD4_CTX *context, const void *data,
                      uint32_t length)
{
    const uint8_t *input = data;
    uint32_t inputIndex;
    uint32_t partLength;
    uint32_t copyIndex;

    inputIndex = (context->count[0] >> 3) & MD4_BLOCK_MASK;
    if ((context->count[0] += (length << 3)) < (length << 3)) {
        context->count[1]++;
    }
    context->count[1] += length >> MD4_COUNT_HIGH_SHIFT;

    partLength = MD4_BLOCK_SIZE - inputIndex;
    /* Retail lays out the transform branch first (0x00448c68). */
    if (length >= partLength) {
        Com_Memcpy(&context->buffer[inputIndex], input, partLength);
        MD4Transform(context->state, context->buffer);
        for (copyIndex = partLength;
             copyIndex + MD4_BLOCK_SIZE - 1 < length;
             copyIndex += MD4_BLOCK_SIZE) {
            MD4Transform(context->state, &input[copyIndex]);
        }
        inputIndex = 0;
    } else {
        copyIndex = 0;
    }

    Com_Memcpy(&context->buffer[inputIndex], &input[copyIndex],
               length - copyIndex);
}

static void MD4Final(uint8_t digest[MD4_DIGEST_SIZE], MD4_CTX *context)
{
    uint8_t bits[MD4_FINAL_LENGTH_SIZE];
    uint32_t inputIndex;
    uint32_t padLength;

    Encode(bits, context->count, MD4_FINAL_LENGTH_SIZE);
    inputIndex = (context->count[0] >> 3) & MD4_BLOCK_MASK;
    padLength = (inputIndex < MD4_FINAL_COUNT_TARGET) ? (MD4_FINAL_COUNT_TARGET - inputIndex) : (MD4_FINAL_COUNT_TARGET_NEXT_BLOCK - inputIndex);

    MD4Update(context, md4_padding, padLength);
    MD4Update(context, bits, MD4_FINAL_LENGTH_SIZE);
    Encode(digest, context->state, MD4_DIGEST_SIZE);

    Com_Memset(context, 0, sizeof(*context));
}

static void MD4Transform(uint32_t state[4],
                         const uint8_t block[MD4_BLOCK_SIZE])
{
    uint32_t a = state[0], b = state[1], c = state[2], d = state[3], x[MD4_BLOCK_SIZE / sizeof(uint32_t)];

    Decode(x, block, MD4_BLOCK_SIZE);

#define MD4_ROTATE_LEFT(value, bits) \
    (((value) << (bits)) | ((value) >> (32U - (bits))))
#define MD4_ROUND1(a_, b_, c_, d_, x_, s_) \
    do { \
        (a_) += (((~(b_)) & (d_)) | ((b_) & (c_))) + (x_); \
        (a_) = MD4_ROTATE_LEFT((a_), (s_)); \
    } while (0)
/* RFC 1320 three-term G: MSVC folds it into retail's or/and/and/or
 * sequence and register use (first step ends 0x00448fd6); the hand-folded
 * two-term majority schedules differently. */
#define MD4_ROUND2(a_, b_, c_, d_, x_, s_) \
    do { \
        (a_) += (((b_) & (c_)) | ((b_) & (d_)) | ((c_) & (d_))) + \
                (x_) + MD4_ROUND2_CONSTANT; \
        (a_) = MD4_ROTATE_LEFT((a_), (s_)); \
    } while (0)
#define MD4_ROUND3(a_, b_, c_, d_, x_, s_) \
    do { \
        (a_) += ((b_) ^ (c_) ^ (d_)) + (x_) + MD4_ROUND3_CONSTANT; \
        (a_) = MD4_ROTATE_LEFT((a_), (s_)); \
    } while (0)

    MD4_ROUND1(a, b, c, d, x[0], 3);
    MD4_ROUND1(d, a, b, c, x[1], 7);
    MD4_ROUND1(c, d, a, b, x[2], 11);
    MD4_ROUND1(b, c, d, a, x[3], 19);
    MD4_ROUND1(a, b, c, d, x[4], 3);
    MD4_ROUND1(d, a, b, c, x[5], 7);
    MD4_ROUND1(c, d, a, b, x[6], 11);
    MD4_ROUND1(b, c, d, a, x[7], 19);
    MD4_ROUND1(a, b, c, d, x[8], 3);
    MD4_ROUND1(d, a, b, c, x[9], 7);
    MD4_ROUND1(c, d, a, b, x[10], 11);
    MD4_ROUND1(b, c, d, a, x[11], 19);
    MD4_ROUND1(a, b, c, d, x[12], 3);
    MD4_ROUND1(d, a, b, c, x[13], 7);
    MD4_ROUND1(c, d, a, b, x[14], 11);
    MD4_ROUND1(b, c, d, a, x[15], 19);

    MD4_ROUND2(a, b, c, d, x[0], 3);
    MD4_ROUND2(d, a, b, c, x[4], 5);
    MD4_ROUND2(c, d, a, b, x[8], 9);
    MD4_ROUND2(b, c, d, a, x[12], 13);
    MD4_ROUND2(a, b, c, d, x[1], 3);
    MD4_ROUND2(d, a, b, c, x[5], 5);
    MD4_ROUND2(c, d, a, b, x[9], 9);
    MD4_ROUND2(b, c, d, a, x[13], 13);
    MD4_ROUND2(a, b, c, d, x[2], 3);
    MD4_ROUND2(d, a, b, c, x[6], 5);
    MD4_ROUND2(c, d, a, b, x[10], 9);
    MD4_ROUND2(b, c, d, a, x[14], 13);
    MD4_ROUND2(a, b, c, d, x[3], 3);
    MD4_ROUND2(d, a, b, c, x[7], 5);
    MD4_ROUND2(c, d, a, b, x[11], 9);
    MD4_ROUND2(b, c, d, a, x[15], 13);

    MD4_ROUND3(a, b, c, d, x[0], 3);
    MD4_ROUND3(d, a, b, c, x[8], 9);
    MD4_ROUND3(c, d, a, b, x[4], 11);
    MD4_ROUND3(b, c, d, a, x[12], 15);
    MD4_ROUND3(a, b, c, d, x[2], 3);
    MD4_ROUND3(d, a, b, c, x[10], 9);
    MD4_ROUND3(c, d, a, b, x[6], 11);
    MD4_ROUND3(b, c, d, a, x[14], 15);
    MD4_ROUND3(a, b, c, d, x[1], 3);
    MD4_ROUND3(d, a, b, c, x[9], 9);
    MD4_ROUND3(c, d, a, b, x[5], 11);
    MD4_ROUND3(b, c, d, a, x[13], 15);
    MD4_ROUND3(a, b, c, d, x[3], 3);
    MD4_ROUND3(d, a, b, c, x[11], 9);
    MD4_ROUND3(c, d, a, b, x[7], 11);
    MD4_ROUND3(b, c, d, a, x[15], 15);

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;

    Com_Memset(x, 0, sizeof(x));

#undef MD4_ROUND3
#undef MD4_ROUND2
#undef MD4_ROUND1
#undef MD4_ROTATE_LEFT
}

static void Encode(uint8_t *output, const uint32_t *input,
                   uint32_t length)
{
    uint32_t i, j;

    for (i = 0, j = 0; j < length; i++, j += 4) {
        output[j] = (uint8_t)(input[i] & 0xff);
        output[j + 1] = (uint8_t)((input[i] >> 8) & 0xff);
        output[j + 2] = (uint8_t)((input[i] >> 16) & 0xff);
        output[j + 3] = (uint8_t)((input[i] >> 24) & 0xff);
    }
}

static void Decode(uint32_t *output, const uint8_t *input,
                   uint32_t length)
{
    uint32_t inputIndex;
    uint32_t outputIndex;

    outputIndex = 0;
    for (inputIndex = 0; inputIndex < length; inputIndex += 4U) {
        output[outputIndex] =
            ((uint32_t)input[inputIndex]) |
            ((uint32_t)input[inputIndex + 1U] << 8U) |
            ((uint32_t)input[inputIndex + 2U] << 16U) |
            ((uint32_t)input[inputIndex + 3U] << 24U);
        outputIndex++;
    }
}

/* Retail 0x00449470 and 0x004494f0 are the Quake 3 bodies: the digest is
 * read back as four ints, the key is hashed from its own stack slot, and
 * both carry a /GS cookie (units.mk). */
uint32_t Com_BlockChecksum(const void *buffer, int32_t length)
{
    int digest[4];
    uint32_t val;
    MD4_CTX ctx;

    MD4Init(&ctx);
    MD4Update(&ctx, buffer, length);
    MD4Final((uint8_t *)digest, &ctx);

    val = digest[0] ^ digest[1] ^ digest[2] ^ digest[3];

    return val;
}

uint32_t Com_BlockChecksumKey(const void *buffer, int32_t length, int32_t key)
{
    int digest[4];
    uint32_t val;
    MD4_CTX ctx;

    MD4Init(&ctx);
    MD4Update(&ctx, &key, COM_BLOCK_CHECKSUM_KEY_BYTES);
    MD4Update(&ctx, buffer, length);
    MD4Final((uint8_t *)digest, &ctx);

    val = digest[0] ^ digest[1] ^ digest[2] ^ digest[3];

    return val;
}
#endif
