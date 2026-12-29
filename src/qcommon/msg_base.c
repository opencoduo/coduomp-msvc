/* Built with /GS: retail MSG_WriteString 0x004498f0 and MSG_WriteBigString 0x004499f0 load the security cookie. */
#include "msg.h"

#include "huffman.h"
#include "q_endian.h"
#include "q_string.h"
#include "qcommon_limits.h"

#include <stdint.h>
#include <string.h>

enum {
    MSG_WRITE_BITS_REQUIRED_SPACE = 4,
    MSG_BYTE_MASK = 255,
    MSG_SHORT_MASK = 65535,
    MSG_READ_OVERFLOW_VALUE = -1
};

#define MSG_ANGLE_TO_BYTE_SCALE 0.7111111283302307f
#define MSG_ANGLE_TO_SHORT_SCALE 182.04444885253906f
#define MSG_ANGLE16_FROM_SHORT_SCALE 0.0054931640625f

void Com_Printf(const char *format, ...);

/*
 * Complete base message cursor and primitive-codec subsystem.
 *
 * CoDUOMP.exe 0x004495a0..0x00449dd0 and coduo_lnxded
 * 0x0808012c..0x08080b14 agree on the msg_t state transitions, wire byte
 * order, capacity decisions, string limits and cleaning, and the three
 * independent static reader buffers. Compiler inlining and calling-convention
 * differences do not alter those results. The angle writers retain the only
 * observable arithmetic/conversion differences as complete platform bodies.
 */
/* Quake 3 msg.c's compression state: msg's region-1 .bss at 0x009a9fa8. */
static huffman_t msgHuff;

void MSG_Init(msg_t *message, uint8_t *data, int32_t maxsize)
{
    if (msgInit == qfalse) {
        MSG_initHuffman();
    }

    memset(message, 0, sizeof(*message));
    message->data = data;
    message->maxsize = maxsize;
}

void MSG_BeginReading(msg_t *message)
{
    message->readcount = 0;
    message->bit = 0;
}

void MSG_WriteBits(msg_t *message, int32_t value, int32_t bitCount)
{
    int32_t bitInByte;

    if (message->maxsize - message->cursize < MSG_WRITE_BITS_REQUIRED_SPACE) {
        message->overflowed = qtrue;
        return;
    }

    while (bitCount) {
        bitInByte = message->bit & 7;
        if (!bitInByte) {
            message->bit = message->cursize << 3;
            message->data[message->cursize] = 0;
            message->cursize++;
        }

        if (value & 1) {
            message->data[message->bit >> 3] |= 1 << bitInByte;
        }
        message->bit++;
        /* Retail shifts the signed value with SAR (0x0044964b). */
        value >>= 1;
        bitCount--;
    }
}

void MSG_WriteBit0(msg_t *message)
{
    if (message->cursize >= message->maxsize) {
        message->overflowed = qtrue;
        return;
    }

    if ((message->bit & 7) == 0) {
        message->bit = (int32_t)((uint32_t)message->cursize << 3U);
        message->data[message->cursize] = 0;
        ++message->cursize;
    }
    ++message->bit;
}

void MSG_WriteBit1(msg_t *message)
{
    int32_t bitInByte;

    if (message->cursize >= message->maxsize) {
        message->overflowed = qtrue;
        return;
    }

    bitInByte = message->bit & 7;
    if (bitInByte == 0) {
        message->bit = (int32_t)((uint32_t)message->cursize << 3U);
        message->data[message->cursize] = 0;
        ++message->cursize;
    }
    message->data[message->bit >> 3] |=
        (uint8_t)(UINT32_C(1) << bitInByte);
    ++message->bit;
}

int MSG_ReadBits(msg_t *msg, int bits)
{
    int value;
    int bitIndex;
    int i;

    value = 0;
    for (i = 0; i < bits; i++) {
        bitIndex = msg->bit & 7;
        if (!bitIndex) {
            msg->bit = msg->readcount * 8;
            msg->readcount++;
        }
        value |= ((msg->data[msg->bit >> 3] >> bitIndex) & 1) << i;
        msg->bit++;
    }
    return value;
}

int MSG_ReadBit(msg_t *msg)
{
    int value;
    int bitIndex;

    bitIndex = msg->bit & 7;
    if (!bitIndex) {
        msg->bit = msg->readcount * 8;
        msg->readcount++;
    }
    value = (msg->data[msg->bit >> 3] >> bitIndex) & 1;
    msg->bit++;
    return value;
}

/* CoDUOMP.exe 0x00449780..0x004497c2 and coduo_lnxded
 * 0x0808041f..0x08080472 implement the same fixed-tree symbol loop and rounded
 * byte-count result. Retail walks the input pointer against a down-counted
 * length (0x004497b6..0x004497b8). */
int32_t MSG_WriteBitsCompress(const uint8_t *input, uint8_t *output,
                              int32_t inputLength)
{
    int32_t bitOffset;

    bitOffset = 0;
    for (; inputLength; --inputLength) {
        Huff_offsetTransmit(&msgHuff.compressor, *input, output, &bitOffset);
        ++input;
    }
    return (bitOffset + HUFFMAN_BYTE_BIT_MASK) >> HUFFMAN_BYTE_OFFSET_SHIFT;
}

/* CoDUOMP.exe 0x004497d0..0x00449822: input arrives in EAX and is decoded
 * one Huff_offsetReceive symbol at a time until the bit offset reaches the
 * input extent. Retail has no output bound; the caller's buffer must hold
 * every decoded symbol. */
int32_t MSG_ReadBitsCompress(const uint8_t *input, uint8_t *outputBuf,
                             int32_t readsize)
{
    uint8_t *outptr;
    int32_t get;
    int32_t offset;

    readsize = readsize * HUFFMAN_BITS_PER_BYTE;
    outptr = outputBuf;
    offset = 0;

    for (; offset < readsize; outptr++) {
        Huff_offsetReceive(msgHuff.decompressor.tree, &get, input, &offset);
        *outptr = (uint8_t)get;
    }

    return outptr - outputBuf;
}

void MSG_WriteByte(msg_t *message, int32_t value)
{
    if (message->cursize < message->maxsize) {
        message->data[message->cursize++] = (uint8_t)value;
    } else {
        message->overflowed = qtrue;
    }
}

void MSG_WriteData(msg_t *buf, const void *data, int length)
{
    int newsize;

    newsize = buf->cursize + length;
    if (newsize <= buf->maxsize) {
        memcpy(buf->data + buf->cursize, data, length);
        buf->cursize = newsize;
    } else {
        buf->overflowed = qtrue;
    }
}

/* coduo_lnxded calls the msg unit's LittleShort/LittleLong statics in MSG_WriteShort, MSG_WriteLong,
 * MSG_ReadShort and MSG_ReadLong (0x0808058d..0x0808091a); retail keeps the bodies at 0x00449580/0x00449590. */
void MSG_WriteShort(msg_t *msg, int c)
{
    int newsize;

    newsize = msg->cursize + 2;
    if (newsize <= msg->maxsize) {
        *(short *)&msg->data[msg->cursize] = LittleShort(c);
        msg->cursize = newsize;
    } else {
        msg->overflowed = qtrue;
    }
}

void MSG_WriteLong(msg_t *msg, int c)
{
    int newsize;

    newsize = msg->cursize + 4;
    if (newsize <= msg->maxsize) {
        *(int *)&msg->data[msg->cursize] = LittleLong(c);
        msg->cursize = newsize;
    } else {
        msg->overflowed = qtrue;
    }
}

/* Retail 0x004498f0 is a /GS body (cookie load at 0x004498f6). */
void MSG_WriteString(msg_t *message, const char *string)
{
    int32_t length;
    int32_t index;
    char sanitized[MAX_STRING_CHARS];

    /* Retail shares one empty-string write between the NULL and overlong
     * paths (0x00449907, 0x0044992d). */
    if (string) {
        length = strlen(string);
        if (length >= MAX_STRING_CHARS) {
            Com_Printf("MSG_WriteString: MAX_STRING_CHARS");
        } else {
            for (index = 0; index < length; ++index) {
                sanitized[index] = Q_CleanCharacter(string[index]);
            }
            sanitized[index] = '\0';
            MSG_WriteData(message, sanitized, length + 1);
            return;
        }
    }
    MSG_WriteData(message, "", 1);
}

void MSG_WriteBigString(msg_t *message, const char *string)
{
    char sanitized[BIG_INFO_STRING];
    int32_t length;
    int32_t index;

    if (string == NULL) {
        MSG_WriteData(message, "", 1);
        return;
    }

    length = (int32_t)(uint32_t)strlen(string);
    if (length >= BIG_INFO_STRING) {
        Com_Printf("MSG_WriteString: BIG_INFO_STRING");
        MSG_WriteData(message, "", 1);
        return;
    }

    Q_strncpyz(sanitized, string, BIG_INFO_STRING);
    for (index = 0; index < length; ++index) {
        sanitized[index] = (char)Q_CleanCharacter((uint8_t)sanitized[index]);
    }
    MSG_WriteData(message, sanitized, length + 1);
}

void MSG_WriteAngle(msg_t *message, float angle)
{
    /* CoDUOMP.exe 0x00449b50 is MSG_WriteByte inlined: the capacity test
     * precedes FLD angle; the scale is the binary32 constant 0x3f360b61. */
    MSG_WriteByte(message, (int32_t)(angle * MSG_ANGLE_TO_BYTE_SCALE));
}

void MSG_WriteAngle16(msg_t *message, float angle)
{
    /* Mac MSG_WriteAngle16 calls MSG_WriteShort. Retail 0x00449b80 inlines it (capacity test before the x87
     * product, halfword store at 0x00449ba1); the call also compiles this function after AngleNormalize180,
     * which introduces 182.044449f in the pool (0x005b9c80). */
    MSG_WriteShort(message, (int32_t)(angle * MSG_ANGLE_TO_SHORT_SCALE));
}

/* Inlined copies widen the byte at the load (MSG_ReadDeltaKeyByte
 * 0x0044a025); the separate success return leaves the copied result register
 * of MSG_ReadDeltaField 0x0044b0d6, MSG_ReadDeltaPlayerstate 0x0044c729 and
 * CL_ParseSnapshot 0x004188e7, 0x0041890b. */
int MSG_ReadByte(msg_t *msg)
{
    int c;

    if (msg->readcount < msg->cursize) {
        c = msg->data[msg->readcount];
        msg->readcount++;
        return c;
    }
    return MSG_READ_OVERFLOW_VALUE;
}

int MSG_ReadShort(msg_t *msg)
{
    int newcount;
    short c;

    newcount = msg->readcount + 2;
    if (newcount <= msg->cursize) {
        c = LittleShort(*(short *)&msg->data[msg->readcount]);
        msg->readcount = newcount;
        return c;
    }
    return MSG_READ_OVERFLOW_VALUE;
}

/* Inlined copies join both paths in one int before the store
 * (MSG_ReadDeltaUsercmdKey 0x0044a7fd..0x0044a810); the separate return of
 * the read value leaves retail's EAX copy into a register destination
 * (CL_ParseCommandString 0x004194ba, SV_ClientCommand 0x0045bdc0). */
int MSG_ReadLong(msg_t *msg)
{
    int newcount;
    int c;

    newcount = msg->readcount + 4;
    if (newcount <= msg->cursize) {
        c = LittleLong(*(int *)&msg->data[msg->readcount]);
        msg->readcount = newcount;
        return c;
    }
    return MSG_READ_OVERFLOW_VALUE;
}

/* Source: CoDUOMP.exe 0x00449c30..0x00449c7a. Retail stops reading at the
 * buffer limit and leaves any rest of the wire string unread (0x00449c66). */
char *MSG_ReadString(msg_t *message)
{
    static char string[MAX_STRING_CHARS]; /* original 0x009a9ba8 (msg region 1) */
    int32_t length;
    int32_t character;

    length = 0;
    do {
        character = MSG_ReadByte(message);
        if (character == MSG_READ_OVERFLOW_VALUE || character == 0)
            break;
        string[length] = Q_CleanCharacter(character);
        length++;
    } while (length < sizeof(string) - 1);

    string[length] = 0;
    return string;
}

/* Source: CoDUOMP.exe 0x00449c80..0x00449cd8. Same limit behavior
 * (0x00449cc3). */
char *MSG_ReadBigString(msg_t *message)
{
    static char string[BIG_INFO_STRING]; /* original 0x009a77a8 (msg region 1) */
    int32_t length;
    int32_t character;

    length = 0;
    do {
        character = MSG_ReadByte(message);
        if (character == MSG_READ_OVERFLOW_VALUE || character == 0)
            break;
        if (character == '%')
            character = '.';
        string[length] = Q_CleanCharacter(character);
        length++;
    } while (length < sizeof(string) - 1);

    string[length] = 0;
    return string;
}

/* Source: CoDUOMP.exe 0x00449ce0..0x00449d3a. Same limit behavior
 * (0x00449d25). */
char *MSG_ReadStringLine(msg_t *message)
{
    static char string[MAX_STRING_CHARS]; /* original 0x009a97a8 (msg region 1) */
    int32_t length;
    int32_t character;

    length = 0;
    do {
        character = MSG_ReadByte(message);
        if (character == MSG_READ_OVERFLOW_VALUE || character == 0 || character == '\n')
            break;
        /* The '%' substitution feeds the cleaner as one conditional
         * expression; a separate reassignment blocked retail's jump
         * threading of the overflow path (0x00449cf9). */
        string[length] = Q_CleanCharacter(character == '%' ? '.' : character);
        length++;
    } while (length < sizeof(string) - 1);

    string[length] = 0;
    return string;
}

float MSG_ReadAngle16(msg_t *message)
{
    /* The scale is exactly 45/8192. Every int16 product is exactly
     * representable in binary32, so the Windows/Linux x87 precision policy
     * cannot change this result. */
    return (float)MSG_ReadShort(message) * MSG_ANGLE16_FROM_SHORT_SCALE;
}

void MSG_ReadData(msg_t *msg, void *data, int len)
{
    int newcount;

    newcount = msg->readcount + len;
    /* Retail lays out the copy path first (0x00449da0). */
    if (newcount <= msg->cursize) {
        memcpy(data, msg->data + msg->readcount, len);
        msg->readcount = newcount;
    } else {
        memset(data, 0xff, len);
    }
}

#undef MSG_ANGLE16_FROM_SHORT_SCALE
#undef MSG_ANGLE_TO_SHORT_SCALE
#undef MSG_ANGLE_TO_BYTE_SCALE
