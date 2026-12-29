#ifndef FX_ARCHIVE_C_DECLS
#define FX_ARCHIVE_C_DECLS
#include "scripting/script_cpp_compat.h"
extern "C" {
#include "../q_shared.h"
}
/* NOT_FROM_ORIGINAL_SOURCE: q_shared.h maps __alignof to the C++11 alignof
 * that script_cpp_compat.h maps back; VC7.1 stops that cycle at alignof, so
 * keep __alignof the compiler keyword (as fx_util.cpp). */
#undef __alignof
#include "fx_archive.h"
#include "fx_model.h"
#include "fx_api.h"
extern "C" {
#include "../renderer/renderer_api.h"
}

#include "../scripting/script_runtime.h"

#include <string.h>

enum {
    FX_ARCHIVE_RUN_COUNT_MASK = 63,
    FX_ARCHIVE_RUN_TYPE_MASK = 192,
    FX_ARCHIVE_RUN_ZERO_AFTER_1_LITERAL = 0,
    FX_ARCHIVE_RUN_ZERO_AFTER_2_LITERALS = 64,
    FX_ARCHIVE_RUN_ZERO_AFTER_4_LITERALS = 128,
    FX_ARCHIVE_RUN_LITERAL = 192,
    FX_ARCHIVE_RUN_THREE_ZEROS_AFTER_1_LITERAL = FX_ARCHIVE_RUN_ZERO_AFTER_1_LITERAL | 2,
    FX_ARCHIVE_ASSET_NAME_CAPACITY = MAX_QPATH
};

REFERENCE_STATIC_ASSERT_MSG(client_engine_effects_fx_archive, __LINE__, FX_ARCHIVE_ASSET_NAME_CAPACITY <= UINT8_MAX + 1,
               "FX archive asset names must fit the one-byte length field");
#endif /* FX_ARCHIVE_C_DECLS */

#if !defined(FX_ARCHIVE_C_PIECE) || FX_ARCHIVE_C_PIECE == 1
/* CFxArchive members (thiscall): those that keep a stack argument after
 * LTCG end in RET 4 (ReadData 0x0049ff9f, WriteByte 0x0049fc8e).  The first
 * eight have no Mac symbol (inlined everywhere there); their names are not
 * binary symbols. */

/* Source: CoDUOMP.exe 0x0049fc40..0x0049fc55. Built with /GS (units.mk). */
uint8_t CFxArchive::ReadByte()
{
    uint8_t value;
    ReadData(&value, sizeof(value));
    return value;
}

/* Source: CoDUOMP.exe 0x0049fc60..0x0049fc74. */
int16_t CFxArchive::ReadShort()
{
    int16_t value;
    ReadData(&value, sizeof(value));
    return value;
}

/* Source: CoDUOMP.exe 0x0049fc80..0x0049fc90. */
void CFxArchive::WriteByte(uint8_t value)
{
    WriteData(&value, sizeof(value));
}

/* Source: CoDUOMP.exe 0x0049fca0..0x0049fcb0. */
void CFxArchive::WriteShort(int16_t value)
{
    WriteData(&value, sizeof(value));
}

/* Source: CoDUOMP.exe 0x0049fcc0..0x0049fce5. */
CFxArchive::CFxArchive()
{
    buffer = NULL;
    capacity = 0;
    cursor = 0;
    loading = 0;
    saving = 0;
    uncompressedBytes = 0;
    runControlOffset = 0;
    literalBytesRemaining = 0;
    zeroBytesRemaining = 0;
}

/* Source: CoDUOMP.exe 0x0049fcf0..0x0049fd22. */
void CFxArchive::InitRead(uint8_t *buffer, int32_t capacity)
{
    this->buffer = buffer;
    this->capacity = capacity;
    cursor = 0;
    loading = 1;
    saving = 0;
    uncompressedBytes = 0;
    runControlOffset = 0;
    literalBytesRemaining = 0;
    zeroBytesRemaining = 0;
    memset(effectIDs, 0, sizeof(effectIDs));
}

/* Source: CoDUOMP.exe 0x0049fd30..0x0049fd56. */
void CFxArchive::InitWrite(uint8_t *buffer, int32_t capacity)
{
    this->buffer = buffer;
    this->capacity = capacity;
    cursor = 0;
    loading = 0;
    saving = 1;
    uncompressedBytes = 0;
    runControlOffset = 0;
    literalBytesRemaining = 0;
    zeroBytesRemaining = 0;
}

/* Source: CoDUOMP.exe 0x0049fd60..0x0049fd64. The retail body has no
 * callers (LTCG registers: this=EAX, index=EDX, id=ECX); the name is not a
 * binary symbol. */
void CFxArchive::SetEffectID(int32_t index, int32_t effectID)
{
    effectIDs[index] = effectID;
}

/* Source: CoDUOMP.exe 0x0049fd70..0x0049fd8e.
 * Name: same-module Mac symbol CFxArchive::ReadEffectID() (Mac 0x12cf0 reads
 * a short and returns that table entry). */
int CFxArchive::ReadEffectID()
{
    return effectIDs[ReadShort()];
}

/* Source: CoDUOMP.exe 0x0049fd90..0x0049fdf7.
 * Name: same-module Mac symbol CFxArchive::ReadShader. */
int CFxArchive::ReadShader()
{
    uint8_t len;
    char name[FX_ARCHIVE_ASSET_NAME_CAPACITY];

    len = ReadByte();
    if (!len || len >= sizeof(name))
        return 0;

    ReadData(name, len);
    name[len] = 0;
    /* SFxHelper::RegisterShader 0x004aaa90 is callee-cleanup (RET 4). */
    return theFxHelper.RegisterShader(name);
}

/* Source: CoDUOMP.exe 0x0049fe00..0x0049fe66.
 * Name: same-module Mac symbol CFxArchive::ReadModel() (Mac 0x12b70 reads the
 * model name, registers it through SFxHelper::RegisterModel and converts the
 * handle with CFxModel::DObjForHandle; both inline to the Register call
 * here). */
DObj *CFxArchive::ReadModel()
{
    uint8_t len;
    char name[FX_ARCHIVE_ASSET_NAME_CAPACITY];

    len = ReadByte();
    if (!len || len >= sizeof(name))
        return NULL;

    ReadData(name, len);
    name[len] = 0;
    return CFxModel::DObjForHandle(theFxHelper.RegisterModel(name));
}

/* Source: CoDUOMP.exe 0x0049fe70..0x0049ffa1.
 * Name: same-module Mac symbol CFxArchive::ReadData.  Each control byte stores
 * a 1..64 count in its low six bits.  The high two bits select a literal run
 * or a zero run preceded by one, two, or four literal bytes. */
void CFxArchive::ReadData(void *destination, int length)
{
    uint8_t *output = (uint8_t *)destination;
    uint8_t control;

    uncompressedBytes += length;
    for (;;) {
        while (literalBytesRemaining) {
            --literalBytesRemaining;
            --length;
            if (cursor >= capacity)
                Com_Error(ERR_DROP, "\x15Loading FX system state: read past the end of the buffer\n");
            *output++ = buffer[cursor];
            ++cursor;
            if (!length)
                return;
        }

        while (zeroBytesRemaining && length) {
            --zeroBytesRemaining;
            --length;
            *output++ = 0;
            if (!length)
                return;
        }

        if (cursor >= capacity)
            Com_Error(ERR_DROP, "\x15Loading FX system state: read past the end of the buffer\n");
        control = buffer[cursor];
        ++cursor;

        switch (control & FX_ARCHIVE_RUN_TYPE_MASK) {
        case FX_ARCHIVE_RUN_ZERO_AFTER_1_LITERAL:
            literalBytesRemaining = 1;
            zeroBytesRemaining = (control & FX_ARCHIVE_RUN_COUNT_MASK) + 1;
            break;
        case FX_ARCHIVE_RUN_ZERO_AFTER_2_LITERALS:
            literalBytesRemaining = 2;
            zeroBytesRemaining = (control & FX_ARCHIVE_RUN_COUNT_MASK) + 1;
            break;
        case FX_ARCHIVE_RUN_ZERO_AFTER_4_LITERALS:
            literalBytesRemaining = 4;
            zeroBytesRemaining = (control & FX_ARCHIVE_RUN_COUNT_MASK) + 1;
            break;
        default:
            literalBytesRemaining = (control & FX_ARCHIVE_RUN_COUNT_MASK) + 1;
            zeroBytesRemaining = 0;
            break;
        }
    }
}

/* Source: CoDUOMP.exe 0x0049ffb0..0x0049ffc3.
 * Name: same-module Mac symbol CFxArchive::WriteEffectID(int) (Mac 0x12930
 * writes it as a short). */
void CFxArchive::WriteEffectID(int effectID)
{
    WriteShort(effectID);
}

/* Source: CoDUOMP.exe 0x0049ffd0..0x004a001e.
 * Name: same-module Mac symbol CFxArchive::WriteShader. */
void CFxArchive::WriteShader(int shader)
{
    const char *name;
    int32_t len;

    name = re.GetShaderName(shader);
    if (!name)
        name = "";
    len = strlen(name);
    WriteByte(len);
    if (len)
        WriteData(name, len);
}

/* Source: CoDUOMP.exe 0x004a0020..0x004a006e.
 * Name: same-module Mac symbol CFxArchive::WriteModel(DObj_s *) (Mac 0x127b0
 * writes CFxModel::NameForDObj). */
void CFxArchive::WriteModel(DObj *model)
{
    const char *name;
    int32_t len;

    name = CFxModel::NameForDObj(model);
    if (!name)
        name = "";
    len = strlen(name);
    WriteByte(len);
    if (len)
        WriteData(name, len);
}

/* Source: CoDUOMP.exe 0x004a0070..0x004a0283.
 * Name: same-module Mac symbol CFxArchive::WriteData.  This is the exact
 * streaming inverse of CFxArchive::ReadData.  It extends the current control
 * byte in place and, when a literal run ends in two zeros and receives a
 * third, rewrites that tail as a one-literal/three-zero run. */
void CFxArchive::WriteData(const void *source, int length)
{
    const uint8_t *input = (const uint8_t *)source;
    int32_t i;
    int32_t control;

    uncompressedBytes += length;

    /* The control offset is read once into a local for the test and the
     * control-byte store; that local orders every later buffer/cursor load
     * pair as retail does (0x004a0094: cursor before buffer). */
    control = runControlOffset;
    if (control == cursor) {
        buffer[control] = FX_ARCHIVE_RUN_LITERAL;
        buffer[cursor + 1] = *input;
        cursor += 2;
        input++;
        length--;
    }

    if (cursor + length > capacity)
        Com_Error(ERR_DROP, "\x15Saving FX system state: out of memory (%i bytes exceeded on writing %i byte(s))\n", capacity, length);

    /* Loop shape of Mac CFxArchive::WriteData 0x12470: an outer while with
     * each arm advancing i after its stores.  Retail tail-merges those
     * increments (0x004a01cf, 0x004a0276), keeps the length in EBX and spills
     * it around the byte copies (0x004a0180); the outer test threads to the
     * returns (0x004a01db, 0x004a0245). */
    i = 0;
    while (i < length) {
        switch (buffer[runControlOffset] & FX_ARCHIVE_RUN_TYPE_MASK) {
        case FX_ARCHIVE_RUN_ZERO_AFTER_1_LITERAL:
        case FX_ARCHIVE_RUN_ZERO_AFTER_2_LITERALS:
        case FX_ARCHIVE_RUN_ZERO_AFTER_4_LITERALS:
            for (; i < length; i++) {
                if (input[i] || (buffer[runControlOffset] & FX_ARCHIVE_RUN_COUNT_MASK) == FX_ARCHIVE_RUN_COUNT_MASK) {
                    runControlOffset = cursor;
                    buffer[cursor] = FX_ARCHIVE_RUN_LITERAL;
                    buffer[cursor + 1] = input[i];
                    cursor += 2;
                    i++;
                    break;
                }
                buffer[runControlOffset]++;
            }
            break;

        default:
            while (i < length) {
                if ((buffer[runControlOffset] & FX_ARCHIVE_RUN_COUNT_MASK) == 0) {
                    if (!input[i]) {
                        buffer[runControlOffset] = FX_ARCHIVE_RUN_ZERO_AFTER_1_LITERAL;
                        i++;
                        break;
                    }
                } else if ((buffer[runControlOffset] & FX_ARCHIVE_RUN_COUNT_MASK) == 1) {
                    if (!input[i]) {
                        buffer[runControlOffset] = FX_ARCHIVE_RUN_ZERO_AFTER_2_LITERALS;
                        i++;
                        break;
                    }
                } else if ((buffer[runControlOffset] & FX_ARCHIVE_RUN_COUNT_MASK) == 3) {
                    if (!input[i]) {
                        buffer[runControlOffset] = FX_ARCHIVE_RUN_ZERO_AFTER_4_LITERALS;
                        i++;
                        break;
                    }
                } else if ((buffer[runControlOffset] & FX_ARCHIVE_RUN_COUNT_MASK) == FX_ARCHIVE_RUN_COUNT_MASK) {
                    runControlOffset = cursor;
                    buffer[cursor] = FX_ARCHIVE_RUN_LITERAL;
                    buffer[cursor + 1] = input[i];
                    cursor += 2;
                    i++;
                    continue;
                } else if ((buffer[runControlOffset] & FX_ARCHIVE_RUN_COUNT_MASK) > 5 && !input[i] && !buffer[cursor - 2] &&
                           !buffer[cursor - 1]) {
                    buffer[runControlOffset] -= 3;
                    buffer[cursor - 2] = buffer[cursor - 3];
                    buffer[cursor - 3] = FX_ARCHIVE_RUN_THREE_ZEROS_AFTER_1_LITERAL;
                    runControlOffset = cursor - 3;
                    cursor--;
                    i++;
                    break;
                }
                buffer[runControlOffset]++;
                buffer[cursor] = input[i];
                cursor++;
                i++;
            }
            break;
        }
    }
}

/* Source: CoDUOMP.exe 0x004a0290..0x004a02a8.
 * Name: same-module Mac symbol CFxArchive::ArchiveData. */
void CFxArchive::ArchiveData(void *data, int length)
{
    if (loading)
        ReadData(data, length);
    else
        WriteData(data, length);
}

/* Source: CoDUOMP.exe 0x004a02b0..0x004a02f2.
 * Name and call shape: same-module Mac symbol CFxArchive::ArchiveEffectID(int *)
 * (Mac 0x12370). MSVC inlined ReadEffectID/WriteEffectID into this body. */
void CFxArchive::ArchiveEffectID(int *effectID)
{
    if (loading)
        *effectID = ReadEffectID();
    else
        WriteEffectID(*effectID);
}

/* Source: CoDUOMP.exe 0x004a0300..0x004a0315.
 * Name: same-module Mac symbol CFxArchive::ArchiveShader. */
void CFxArchive::ArchiveShader(int *shader)
{
    if (loading)
        *shader = ReadShader();
    else
        WriteShader(*shader);
}

/* Source: CoDUOMP.exe 0x004a0320..0x004a0335.
 * Name: same-module Mac symbol CFxArchive::ArchiveModel(DObj_s **) (Mac 0x12270). */
void CFxArchive::ArchiveModel(DObj **model)
{
    if (loading)
        *model = ReadModel();
    else
        WriteModel(*model);
}
#endif

#if !defined(FX_ARCHIVE_C_PIECE) || FX_ARCHIVE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x004a0950..0x004a0953. */
uint8_t CFxArchive::IsLoading() const
{
    return loading;
}

/* Source: CoDUOMP.exe 0x004a0960..0x004a0973. */
int32_t CFxArchive::ReadInt()
{
    int32_t value;
    ReadData(&value, sizeof(value));
    return value;
}

/* Source: CoDUOMP.exe 0x004a0980..0x004a0990. */
void CFxArchive::WriteInt(int32_t value)
{
    WriteData(&value, sizeof(value));
}

/* Source: CoDUOMP.exe 0x004a09a0..0x004a09bd. */
void CFxArchive::ArchiveInt(int32_t *value)
{
    ArchiveData(value, sizeof(*value));
}

/* Source: CoDUOMP.exe 0x004a09c0..0x004a09dd. */
void CFxArchive::ArchiveFloat(float *value)
{
    ArchiveData(value, sizeof(*value));
}

/* Source: CoDUOMP.exe 0x004a09e0..0x004a09fd. */
void CFxArchive::ArchiveVec3(vec3_t value)
{
    ArchiveData(value, sizeof(vec3_t));
}
#endif
