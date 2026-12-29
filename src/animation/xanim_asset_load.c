#ifndef XANIM_ASSET_LOAD_C_DECLS
#define XANIM_ASSET_LOAD_C_DECLS
#include <malloc.h>
#include "compat/coduo_compiler.h"
#include "xanim_asset_load.h"
#include "animation_private.h"
#include "qcommon/q_endian.h"
#include "qcommon/com_sprintf.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

enum {
    XANIM_PART_REMAP_SENTINEL = 127,
    XANIM_PART_REMAP_STRING_TYPE = 11,
    XANIM_FILE_VERSION = 14,
    XANIM_FILE_LOOPED_FLAG = 1,
    XANIM_FILE_DELTA_MOTION_SHIFT = 1,
    XANIM_PART_NAME_STRING_TYPE = 9,
    XANIM_NOTETRACK_STRING_USER = 0,
    XANIM_NOTETRACK_STRING_TYPE = 3,
    XANIM_PACKED_UNIT_VECTOR_REMAINDER = 1073676289
};

/* Stream record sizes allocated by XAnimLoadFile: a keyed stream has a
 * six-byte data/frameIndex prefix before its key list; byte-key streams
 * allocate one byte past the keys. */
#define XANIM_KEYED_STREAM_PREFIX_SIZE 6
#define XANIM_SMALL_KEY_STREAM_SIZE (XANIM_KEYED_STREAM_PREFIX_SIZE + 1)
#define XANIM_ROTATION_INLINE2_SIZE (offsetof(xanim_rotation_stream_t, tail) + sizeof(uint16_t))
#define XANIM_TRANSLATION_UNKEYED_SIZE (offsetof(xanim_translation_stream_t, key) + sizeof(uint16_t))

#define XANIM_PART_MASK_DWORDS 4
#endif /* XANIM_ASSET_LOAD_C_DECLS */

#if !defined(XANIM_ASSET_LOAD_C_PIECE) || XANIM_ASSET_LOAD_C_PIECE == 1
/* CoDUOMP.exe 0x00495b90..0x00495bc4 and coduo_lnxded retain the same
 * allocation and assignment. */
void XAnimBeginLoadFiles(void)
{
    xanim_rootTreeHandle = Scr_AllocArray();
}

/* Source: CoDUOMP.exe 0x00495bd0..0x00495cb9.
 * Name: reconstructed Linux engine XAnimLoadPendingFiles. */
void XAnimLoadPendingFiles(xanim_asset_alloc_fn alloc)
{
    uint16_t child;

    for (child = FindNextSibling(xanim_rootTreeHandle);
         child != 0; child = FindNextSibling(child)) {
        uint16_t nameHandle =
            (uint16_t)GetVariableName(child);

        XAnimLoadFile(SL_ConvertToString(nameHandle), alloc);
    }

    /* Windows' ScriptVariable_Release and both binaries' RemoveRefToObject
     * have the same object-release behavior; the latter is the shared source
     * identity retained by the supporting Mac binary. */
    RemoveRefToObject(xanim_rootTreeHandle);
    xanim_rootTreeHandle = 0;
}

/* Source: CoDUOMP.exe 0x00495cc0..0x00495e07 and coduo_lnxded's matching
 * body.  Name: exact supporting Mac symbol XAnimFreeMemory. */
void XAnimFreeMemory(fileData_t *entry)
{
    XAnimParts *record = entry->data.xanimParts;
    uint16_t *partNames;
    uint16_t *names;
    int32_t partCount;
    int32_t index;
    xanim_notetrack_t *noteTrack;

    if (xanim_rootTreeHandle != 0) {
        uint16_t nameHandle = SL_GetLowercaseString_(
            entry->name, 0, 7);

        (void)GetVariable(xanim_rootTreeHandle, nameHandle);
        SL_RemoveRefToString(nameHandle);
    }

    partNames = record->partNameHandles;
    partCount = (int16_t)partNames[0];

    names = partNames + 1;
    for (index = 0; index < partCount; ++index) {
        SL_RemoveRefToString(names[index]);
    }

    noteTrack = record->noteTracks;
    if (noteTrack != NULL) {
        while (noteTrack->nameHandle != 0) {
            SL_RemoveRefToString(noteTrack->nameHandle);
            ++noteTrack;
        }
    }
}

/* Source: CoDUOMP.exe 0x00495e10..0x00495ecb.
 * Name: same-module Mac symbol ReadNoteTracks(const char *, char *, XAnimParts *, void *(*)(int)); the Mac
 * body ignores the leading name and coduo_lnxded 0x080b953f passes XAnimLoadFile's animName there.  Retail
 * Windows passes only pos (EAX), parts and alloc: LTCG drops the dead parameter. */
const uint8_t *ReadNoteTracks(const char *animName, const uint8_t *pos, XAnimParts *parts,
                              xanim_asset_alloc_fn alloc)
{
    int32_t numNoteTracks;
    xanim_notetrack_t *notify;
    int32_t i;
    int32_t frame;

    numNoteTracks = *pos;
    pos++;
    notify = (xanim_notetrack_t *)alloc(numNoteTracks * sizeof(*notify) + sizeof(*notify) + sizeof(notify->nameHandle));
    parts->noteTracks = notify;
    for (i = 0; i < numNoteTracks; i++) {
        notify->nameHandle = SL_GetStringOfLen((const char *)pos, XANIM_NOTETRACK_STRING_USER, strlen((const char *)pos) + 1, XANIM_NOTETRACK_STRING_TYPE);
        pos += strlen((const char *)pos) + 1;
        frame = *(const uint16_t *)pos;
        pos += sizeof(uint16_t);
        notify->time = parts->frameCountMinusOne ? (float)frame / parts->frameCountMinusOne : 0;
        notify++;
    }

    notify->nameHandle = SL_GetStringOfLen("end", XANIM_NOTETRACK_STRING_USER, sizeof("end"), XANIM_NOTETRACK_STRING_TYPE);
    notify->time = 1.0f;
    notify[1].nameHandle = 0;
    return pos;
}

/* Source: CoDUOMP.exe 0x00495ed0..0x00496cfc; statement order and locals
 * follow the unoptimized coduo_lnxded body 0x080b816e..0x080b956f.
 * Name: same-module Mac symbol XAnimLoadFile.  Retail trusts every count,
 * key list and string in the file. */
void XAnimLoadFile(const char *animName, xanim_asset_alloc_fn alloc)
{
    fileData_t *entry;
    char filename[MAX_STRING_CHARS];
    void *buf;
    const uint8_t *pos;
    int version;
    unsigned short numframes;
    short numBones;
    unsigned short *boneNames;
    unsigned short *boneNamesPtr;
    uint8_t flags;
    uint8_t looping;
    uint8_t delta;
    short frameRate;
    XAnimParts *parts;
    unsigned short numframesLoop;
    uint8_t useSmallIndices;
    xanim_part_stream_pair_t *deltaPart;
    xanim_part_stream_pair_t *part;
    unsigned short numQuats;
    unsigned short numTrans;
    union {
        xanim_int16_vec2_t q2;
        xanim_int16_vec4_t q4;
    } quat;
    vec3_t trans;
    int size;
    int dataSize;
    int i;
    int j;
    int16_t *cur;
    int16_t *prev;
    int dot;
    const char *flipBits;
    char *simpleQuatBits;
    uint8_t flipQuat;
    uint8_t simpleQuat;
    int16_t (*quatScratch)[4];
    vec3_t *transScratch;

    entry = FS_GetDataForFile("xanim", animName, "");
    if (!entry) {
        Com_Error(ERR_DROP, "\x15" "Cannot precache 'xanim/%s'.", animName);
        return;
    }
    if (entry->data.xanimParts) {
        return;
    }

    // retail formats the path with an unbounded sprintf
    sprintf(filename, "xanim/%s", animName);
    if (FS_ReadFile(filename, &buf) < 0) {
        Com_Error(ERR_DROP, "\x15" "Cannot find 'xanim/%s'.", animName);
        return;
    }

    pos = (const uint8_t *)buf;
    version = LittleShort(*(const short *)pos);
    pos += sizeof(short);
    if (version != XANIM_FILE_VERSION) {
        FS_FreeFile(buf);
        Com_Error(ERR_DROP, "\x15" "xanim '%s' out of date (version %d, expecting %d)",
                  animName, version, XANIM_FILE_VERSION);
        return;
    }

    numframes = LittleShort(*(const short *)pos);
    pos += sizeof(short);
    numBones = LittleShort(*(const short *)pos);
    pos += sizeof(short);
    boneNames = (unsigned short *)alloc((numBones + 1) * sizeof(unsigned short));
    boneNamesPtr = boneNames + 1;
    boneNames[0] = numBones;

    flags = *pos;
    pos++;
    looping = flags & XANIM_FILE_LOOPED_FLAG;
    delta = (flags >> XANIM_FILE_DELTA_MOTION_SHIFT) & 1;
    frameRate = *(const short *)pos;
    pos += sizeof(short);
    frameRate = LittleShort(frameRate);

    parts = (XAnimParts *)alloc(sizeof(*parts));
    parts->partNameHandles = boneNames;
    parts->frameRate = frameRate;
    parts->looped = looping;
    parts->hasDeltaMotion = delta;
    numframesLoop = looping ? numframes + 1 : numframes;
    useSmallIndices = numframesLoop <= XANIM_SMALL_FRAME_KEY_LIMIT;
    parts->frameCountMinusOne = numframesLoop - 1;
    parts->frequency = parts->frameCountMinusOne ? parts->frameRate / parts->frameCountMinusOne : 0;

    if (delta) {
        deltaPart = (xanim_part_stream_pair_t *)alloc(sizeof(*deltaPart));
        parts->deltaMotion = deltaPart;

        numQuats = *(const unsigned short *)pos;
        pos += sizeof(unsigned short);
        if (numQuats == 0) {
            deltaPart->rotation = NULL;
        } else if (numQuats == 1) {
            ReadQuat2((const int16_t *)pos, &quat.q2);
            pos += sizeof(short);
            deltaPart->rotation = (xanim_rotation_stream_t *)alloc(XANIM_ROTATION_INLINE2_SIZE);
            deltaPart->rotation->data.inlinePrefix.lane0 = quat.q2.components[0];
            deltaPart->rotation->data.inlinePrefix.lane1 = quat.q2.components[1];
            deltaPart->rotation->frameIndex = 0;
        } else {
            if (numQuats < numframesLoop) {
                if (useSmallIndices) {
                    dataSize = numQuats + XANIM_SMALL_KEY_STREAM_SIZE;
                    deltaPart->rotation = (xanim_rotation_stream_t *)alloc(dataSize);
                    dataSize = numQuats;
                    memcpy(deltaPart->rotation->tail.byteKeys, pos, dataSize);
                    pos += dataSize;
                } else {
                    dataSize = numQuats * sizeof(unsigned short) + XANIM_KEYED_STREAM_PREFIX_SIZE;
                    deltaPart->rotation = (xanim_rotation_stream_t *)alloc(dataSize);
                    dataSize = numQuats * sizeof(unsigned short);
                    memcpy(deltaPart->rotation->tail.byteKeys, pos, dataSize);
                    pos += dataSize;
                }
            } else {
                deltaPart->rotation = (xanim_rotation_stream_t *)alloc(XANIM_ROTATION_INLINE2_SIZE);
            }

            dataSize = numQuats * sizeof(xanim_int16_vec2_t);
            deltaPart->rotation->data.frames2 = (xanim_int16_vec2_t *)alloc(dataSize);
            ReadQuat2((const int16_t *)pos, &quat.q2);
            pos += sizeof(short);
            deltaPart->rotation->data.frames2[0].components[0] = quat.q2.components[0];
            deltaPart->rotation->data.frames2[0].components[1] = quat.q2.components[1];
            for (j = 1; j < numQuats; j++) {
                ReadQuat2((const int16_t *)pos, &quat.q2);
                pos += sizeof(short);
                deltaPart->rotation->data.frames2[j].components[0] = quat.q2.components[0];
                deltaPart->rotation->data.frames2[j].components[1] = quat.q2.components[1];
            }
            for (j = 1; j < numQuats; j++) {
                cur = deltaPart->rotation->data.frames2[j].components;
                prev = deltaPart->rotation->data.frames2[j - 1].components;
                dot = cur[0] * prev[0] + cur[1] * prev[1];
                if (dot < 0) {
                    cur[0] = -cur[0];
                    cur[1] = -cur[1];
                }
            }
            deltaPart->rotation->frameIndex = numQuats - 1;
        }

        numTrans = *(const unsigned short *)pos;
        pos += sizeof(unsigned short);
        if (numTrans == 0) {
            deltaPart->translation = NULL;
        } else if (numTrans == 1) {
            trans[0] = *(const float *)pos;
            trans[1] = *(const float *)(pos + 4);
            trans[2] = *(const float *)(pos + 8);
            pos += sizeof(vec3_t);
            deltaPart->translation = (xanim_translation_stream_t *)alloc(sizeof(xanim_translation_stream_t));
            deltaPart->translation->data.inlineLane0 = trans[0];
            deltaPart->translation->inlineLanes.lane1 = trans[1];
            deltaPart->translation->inlineLanes.lane2 = trans[2];
            deltaPart->translation->frameIndex = 0;
        } else {
            if (numTrans < numframesLoop) {
                if (useSmallIndices) {
                    dataSize = numTrans + XANIM_SMALL_KEY_STREAM_SIZE;
                    deltaPart->translation = (xanim_translation_stream_t *)alloc(dataSize);
                    dataSize = numTrans;
                    memcpy(deltaPart->translation->key.byteKeys, pos, dataSize);
                    pos += dataSize;
                } else {
                    dataSize = numTrans * sizeof(unsigned short) + XANIM_KEYED_STREAM_PREFIX_SIZE;
                    deltaPart->translation = (xanim_translation_stream_t *)alloc(dataSize);
                    dataSize = numTrans * sizeof(unsigned short);
                    memcpy(deltaPart->translation->key.byteKeys, pos, dataSize);
                    pos += dataSize;
                }
            } else {
                deltaPart->translation = (xanim_translation_stream_t *)alloc(XANIM_TRANSLATION_UNKEYED_SIZE);
            }

            dataSize = numTrans * sizeof(vec3_t);
            deltaPart->translation->data.frames = (vec3_t *)alloc(dataSize);
            for (j = 0; j < numTrans; j++) {
                deltaPart->translation->data.frames[j][0] = *(const float *)pos;
                deltaPart->translation->data.frames[j][1] = *(const float *)(pos + 4);
                deltaPart->translation->data.frames[j][2] = *(const float *)(pos + 8);
                pos += sizeof(vec3_t);
            }
            deltaPart->translation->frameIndex = numTrans - 1;
        }
    }

    size = ((numBones - 1) >> 3) + 1;
    flipBits = (const char *)pos;
    pos += size;
    simpleQuatBits = (char *)alloc(size);
    memcpy(simpleQuatBits, pos, size);
    pos += size;
    parts->compressedRotationBits = (uint8_t *)simpleQuatBits;

    for (i = 0; i < numBones; i++) {
        size = strlen((const char *)pos) + 1;
        boneNamesPtr[i] = SL_GetStringOfLen((const char *)pos, 0, size, XANIM_PART_NAME_STRING_TYPE);
        pos += size;
    }

    /* Both retail loaders allocate these per-part arrays and never read
     * them. */
    quatScratch = (int16_t (*)[4])alloca(numBones * sizeof(*quatScratch));
    transScratch = (vec3_t *)alloca(numBones * sizeof(*transScratch));

    parts->partStreamPairs = (xanim_part_stream_pair_t *)alloc(numBones * sizeof(xanim_part_stream_pair_t));
    for (i = 0; i < numBones; i++) {
        flipQuat = (flipBits[i >> 3] & (1 << (i & 7))) != 0;
        simpleQuat = (simpleQuatBits[i >> 3] & (1 << (i & 7))) != 0;
        part = &parts->partStreamPairs[i];

        numQuats = *(const unsigned short *)pos;
        pos += sizeof(unsigned short);
        if (numQuats == 0) {
            part->rotation = NULL;
        } else if (numQuats == 1) {
            if (simpleQuat) {
                ReadQuat2((const int16_t *)pos, &quat.q2);
                pos += sizeof(short);
                if (flipQuat) {
                    quat.q2.components[0] = -quat.q2.components[0];
                    quat.q2.components[1] = -quat.q2.components[1];
                }
                part->rotation = (xanim_rotation_stream_t *)alloc(XANIM_ROTATION_INLINE2_SIZE);
                part->rotation->data.inlinePrefix.lane0 = quat.q2.components[0];
                part->rotation->data.inlinePrefix.lane1 = quat.q2.components[1];
            } else {
                ReadQuat((const int16_t *)pos, &quat.q4);
                pos += 3 * sizeof(short);
                if (flipQuat) {
                    quat.q4.components[0] = -quat.q4.components[0];
                    quat.q4.components[1] = -quat.q4.components[1];
                    quat.q4.components[2] = -quat.q4.components[2];
                    quat.q4.components[3] = -quat.q4.components[3];
                }
                part->rotation = (xanim_rotation_stream_t *)alloc(sizeof(xanim_rotation_stream_t));
                part->rotation->data.inlinePrefix.lane0 = quat.q4.components[0];
                part->rotation->data.inlinePrefix.lane1 = quat.q4.components[1];
                part->rotation->tail.inlineFull.lane2 = quat.q4.components[2];
                part->rotation->tail.inlineFull.lane3 = quat.q4.components[3];
            }
            part->rotation->frameIndex = 0;
        } else {
            if (numQuats < numframesLoop) {
                if (useSmallIndices) {
                    dataSize = numQuats + XANIM_SMALL_KEY_STREAM_SIZE;
                    part->rotation = (xanim_rotation_stream_t *)alloc(dataSize);
                    dataSize = numQuats;
                    memcpy(part->rotation->tail.byteKeys, pos, dataSize);
                    pos += dataSize;
                } else {
                    dataSize = numQuats * sizeof(unsigned short) + XANIM_KEYED_STREAM_PREFIX_SIZE;
                    part->rotation = (xanim_rotation_stream_t *)alloc(dataSize);
                    dataSize = numQuats * sizeof(unsigned short);
                    memcpy(part->rotation->tail.byteKeys, pos, dataSize);
                    pos += dataSize;
                }
            } else {
                part->rotation = (xanim_rotation_stream_t *)alloc(XANIM_ROTATION_INLINE2_SIZE);
            }

            if (simpleQuat) {
                dataSize = numQuats * sizeof(xanim_int16_vec2_t);
                part->rotation->data.frames2 = (xanim_int16_vec2_t *)alloc(dataSize);
                ReadQuat2((const int16_t *)pos, &quat.q2);
                pos += sizeof(short);
                if (flipQuat) {
                    quat.q2.components[0] = -quat.q2.components[0];
                    quat.q2.components[1] = -quat.q2.components[1];
                }
                part->rotation->data.frames2[0].components[0] = quat.q2.components[0];
                part->rotation->data.frames2[0].components[1] = quat.q2.components[1];
                for (j = 1; j < numQuats; j++) {
                    ReadQuat2((const int16_t *)pos, &quat.q2);
                    pos += sizeof(short);
                    part->rotation->data.frames2[j].components[0] = quat.q2.components[0];
                    part->rotation->data.frames2[j].components[1] = quat.q2.components[1];
                }
                for (j = 1; j < numQuats; j++) {
                    cur = part->rotation->data.frames2[j].components;
                    prev = part->rotation->data.frames2[j - 1].components;
                    dot = cur[0] * prev[0] + cur[1] * prev[1];
                    if (dot < 0) {
                        cur[0] = -cur[0];
                        cur[1] = -cur[1];
                    }
                }
            } else {
                dataSize = numQuats * sizeof(xanim_int16_vec4_t);
                part->rotation->data.frames4 = (xanim_int16_vec4_t *)alloc(dataSize);
                ReadQuat((const int16_t *)pos, &quat.q4);
                pos += 3 * sizeof(short);
                if (flipQuat) {
                    quat.q4.components[0] = -quat.q4.components[0];
                    quat.q4.components[1] = -quat.q4.components[1];
                    quat.q4.components[2] = -quat.q4.components[2];
                    quat.q4.components[3] = -quat.q4.components[3];
                }
                part->rotation->data.frames4[0].components[0] = quat.q4.components[0];
                part->rotation->data.frames4[0].components[1] = quat.q4.components[1];
                part->rotation->data.frames4[0].components[2] = quat.q4.components[2];
                part->rotation->data.frames4[0].components[3] = quat.q4.components[3];
                for (j = 1; j < numQuats; j++) {
                    ReadQuat((const int16_t *)pos, &quat.q4);
                    pos += 3 * sizeof(short);
                    part->rotation->data.frames4[j].components[0] = quat.q4.components[0];
                    part->rotation->data.frames4[j].components[1] = quat.q4.components[1];
                    part->rotation->data.frames4[j].components[2] = quat.q4.components[2];
                    part->rotation->data.frames4[j].components[3] = quat.q4.components[3];
                }
                for (j = 1; j < numQuats; j++) {
                    cur = part->rotation->data.frames4[j].components;
                    prev = part->rotation->data.frames4[j - 1].components;
                    dot = cur[0] * prev[0] + cur[1] * prev[1] + cur[2] * prev[2] + cur[3] * prev[3];
                    if (dot < 0) {
                        cur[0] = -cur[0];
                        cur[1] = -cur[1];
                        cur[2] = -cur[2];
                        cur[3] = -cur[3];
                    }
                }
            }
            part->rotation->frameIndex = numQuats - 1;
        }

        numTrans = *(const unsigned short *)pos;
        pos += sizeof(unsigned short);
        if (numTrans == 0) {
            part->translation = NULL;
        } else if (numTrans == 1) {
            trans[0] = *(const float *)pos;
            trans[1] = *(const float *)(pos + 4);
            trans[2] = *(const float *)(pos + 8);
            pos += sizeof(vec3_t);
            part->translation = (xanim_translation_stream_t *)alloc(sizeof(xanim_translation_stream_t));
            part->translation->data.inlineLane0 = trans[0];
            part->translation->inlineLanes.lane1 = trans[1];
            part->translation->inlineLanes.lane2 = trans[2];
            part->translation->frameIndex = 0;
        } else {
            if (numTrans < numframesLoop) {
                if (useSmallIndices) {
                    dataSize = numTrans + XANIM_SMALL_KEY_STREAM_SIZE;
                    part->translation = (xanim_translation_stream_t *)alloc(dataSize);
                    dataSize = numTrans;
                    memcpy(part->translation->key.byteKeys, pos, dataSize);
                    pos += dataSize;
                } else {
                    dataSize = numTrans * sizeof(unsigned short) + XANIM_KEYED_STREAM_PREFIX_SIZE;
                    part->translation = (xanim_translation_stream_t *)alloc(dataSize);
                    dataSize = numTrans * sizeof(unsigned short);
                    memcpy(part->translation->key.byteKeys, pos, dataSize);
                    pos += dataSize;
                }
            } else {
                part->translation = (xanim_translation_stream_t *)alloc(XANIM_TRANSLATION_UNKEYED_SIZE);
            }

            dataSize = numTrans * sizeof(vec3_t);
            part->translation->data.frames = (vec3_t *)alloc(dataSize);
            for (j = 0; j < numTrans; j++) {
                part->translation->data.frames[j][0] = *(const float *)pos;
                part->translation->data.frames[j][1] = *(const float *)(pos + 4);
                part->translation->data.frames[j][2] = *(const float *)(pos + 8);
                pos += sizeof(vec3_t);
            }
            part->translation->frameIndex = numTrans - 1;
        }
    }

    pos = ReadNoteTracks(animName, pos, parts, alloc);
    FS_FreeFile(buf);
    entry->data.xanimParts = parts;
    entry->freeData = XAnimFreeMemory;
}
#endif

#if !defined(XANIM_ASSET_LOAD_C_PIECE) || XANIM_ASSET_LOAD_C_PIECE == 2
/* CoDUOMP.exe 0x00496e00..0x00496ef1 and coduo_lnxded
 * 0x080b9752..0x080b9857 build and intern the same 16-byte-mask remap.
 * Name: exact supporting Mac symbol XAnimSetModel. */
uint16_t XAnimSetModel(XAnimEntry *entry,
                       XModel **models, int32_t modelCount)
{
    XAnimParts *record;
    uint16_t *animPartNameTable;
    int32_t animPartCount;
    const uint16_t *animPartNames;
    int remapSize;
    XAnimToXModel *remap;
    int32_t animPartIndex;
    int32_t sourcePartIndex;
    int32_t modelIndex;
    int32_t modelPartIndex;

    /* Linux 0x080b9752 keeps the parts record, its name table, the part
     * count and the name array in locals, clears the 16-byte mask with a
     * four-dword loop, and reads each model's part-name table once. */
    record = entry->payload.leafAsset->data.xanimParts;
    animPartNameTable = record->partNameHandles;
    animPartCount = (int16_t)animPartNameTable[0];
    animPartNames = animPartNameTable + 1;
    remapSize = animPartCount + DOBJ_PART_REMAP_PREFIX_SIZE;
    remap = (XAnimToXModel *)alloca(remapSize);
    for (modelIndex = 0; modelIndex < XANIM_PART_MASK_DWORDS; ++modelIndex) {
        ((int *)remap->partBits)[modelIndex] = 0;
    }
    for (animPartIndex = animPartCount - 1; animPartIndex >= 0; --animPartIndex) {
        remap->boneIndex[animPartIndex] = XANIM_PART_REMAP_SENTINEL;
    }

    sourcePartIndex = 0;
    for (modelIndex = 0; modelIndex < modelCount; ++modelIndex) {
        const XModelPartNameTable *modelTable =
            models[modelIndex]->info->parts->data.xmodelParts->partNameTableSlot->partNameTable;
        const uint16_t *modelPartNames = modelTable->handles;
        int32_t modelPartCount = modelTable->count;

        /* Linux 0x080b98c9 and retail 0x496ec2 advance the model part before
         * the running source part. */
        for (modelPartIndex = 0; modelPartIndex < modelPartCount; ++modelPartIndex, ++sourcePartIndex) {
            uint16_t modelPartName = modelPartNames[modelPartIndex];

            for (animPartIndex = animPartCount - 1; animPartIndex >= 0; --animPartIndex) {
                if (modelPartName != animPartNames[animPartIndex]) {
                    continue;
                }

                if (remap->boneIndex[animPartIndex] == XANIM_PART_REMAP_SENTINEL) {
                    remap->boneIndex[animPartIndex] = (uint8_t)sourcePartIndex;
                    remap->partBits[sourcePartIndex >> 3] |= (uint8_t)(1U << (sourcePartIndex & 7));
                }
                break;
            }
        }
    }

    return SL_GetStringOfLen((const char *)remap, 0, remapSize,
                             XANIM_PART_REMAP_STRING_TYPE);
}
#endif

#if !defined(XANIM_ASSET_LOAD_C_PIECE) || XANIM_ASSET_LOAD_C_PIECE == 3
/* CoDUOMP.exe 0x0049cd80..0x0049cdef and coduo_lnxded
 * 0x080c1876..0x080c1965 implement the same packed quaternion expansion.
 * ReadQuat is the exact supporting Mac symbol.  The authority targets are
 * little-endian; their LittleShort calls/identity helpers therefore do
 * not alter the three serialized lanes. */
void ReadQuat(const int16_t packed[3],
              xanim_int16_vec4_t *out)
{
    int x;
    int y;
    int z;
    int remaining;
    int last;

    out->components[0] = LittleShort(packed[0]);
    out->components[1] = LittleShort(packed[1]);
    out->components[2] = LittleShort(packed[2]);

    /* Linux 0x080c18e0 copies the three stored lanes into int locals before
     * the squared sum; retail 0x49cd97 sign-extends the stored registers. */
    x = out->components[0];
    y = out->components[1];
    z = out->components[2];
    remaining = XANIM_PACKED_UNIT_VECTOR_REMAINDER - (x * x + y * y + z * z);
    /* Retail stores one halfword from AX on both paths (0x49cde2). The float
     * floor call instantiates VC7.1 <math.h>'s C++ floorf and floor(float),
     * which retail emits at the start of the xmodel unit (0x0049cce0,
     * 0x0049cd00). */
    if (remaining > 0)
        last = (int)floor(sqrt((float)remaining) + 0.5f);
    else
        last = 0;
    out->components[3] = (short)last;
}

/* CoDUOMP.exe 0x0049cdf0..0x0049ce38 and coduo_lnxded
 * 0x080c1966..0x080c19f3 agree; ReadQuat2 is the exact Mac symbol. */
void ReadQuat2(const int16_t packed[1],
               xanim_int16_vec2_t *out)
{
    int remaining;
    short last;

    out->components[0] = LittleShort(packed[0]);
    remaining = XANIM_PACKED_UNIT_VECTOR_REMAINDER - out->components[0] * out->components[0];
    /* Retail stores one halfword from AX on both paths (0x49ce2b). */
    if (remaining > 0)
        last = floor(sqrt((float)remaining) + 0.5f);
    else
        last = 0;
    out->components[1] = last;
}
#endif
