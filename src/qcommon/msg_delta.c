#ifndef MSG_DELTA_C_DECLS
#define MSG_DELTA_C_DECLS
#include "msg_delta.h"

#include "q_cvar.h"
#include "q_string.h"

#include <string.h>

void Com_Printf(const char *format, ...);
void Com_Error(errorParm_t code, const char *format, ...);
extern cvar_t *cl_shownet;

#define MSG_RELIABLE_RIGHT_QUOTE_CHAR 0x92
#define MSG_RELIABLE_MAX_ASCII_CHAR 0x7f

/*
 * Complete delta-message codec shared by the Windows client/listen server and
 * Linux dedicated server.  The descriptor tables below have identical field
 * order and wire modes in both retained binaries; their offsets resolve to the
 * same shared entity, archived-entity, client, player-state, objective, and
 * HUD layouts.  Function ranges are CoDUOMP.exe 0x00449de0..0x0044cf71 and
 * coduo_lnxded 0x08080b1d..0x08083884.
 *
 * The only result-affecting platform split is the established x87 conversion
 * width: Windows consumes the low dword of `_ftol2`'s signed-qword result,
 * while Linux used a direct signed-dword FISTP. The maintained body always
 * follows the Windows conversion contract.
 */

enum {
    MSG_USERCMD_STANCE_UPMOVE = -127,
    MSG_SMALL_MOVE_LIMIT = 10,
    MSG_SMALL_MOVE_POSITIVE = 127,
    MSG_SMALL_MOVE_NEGATIVE = -127,
    MSG_MOVE_POSITIVE_FLAG = 0x01,
    MSG_MOVE_NEGATIVE_FLAG = 0x02,
    MSG_HOR_MOVE_RIGHT_POSITIVE = 0x04,
    MSG_HOR_MOVE_RIGHT_NEGATIVE = 0x08,
    MSG_USERCMD_TIME_DELTA_LIMIT = 256,
    MSG_USERCMD_CONTROL_BITS = 1,
    MSG_USERCMD_HORIZONTAL_MOVE_BITS = 4,
    MSG_USERCMD_VERTICAL_MOVE_BITS = 2,
    MSG_USERCMD_BUTTON_HIGH_BITS = 6,
    MSG_USERCMD_WEAPON_BITS = 7,
    MSG_USERCMD_FIRE_BUTTON = 0x01,
    MSG_DELTA_DEFAULT_FLOAT_BITS = 0,
    MSG_DELTA_ANGLE16_BITS = -100,
    MSG_DELTA_SMALL_INT_BIAS = 4096,
    MSG_DELTA_SMALL_INT_RANGE = 8192,
    MSG_DELTA_SMALL_INT_LOW_BITS = 5,
    MSG_DELTA_BYTE_BITS = 8,
    MSG_DELTA_BYTE_BIT_MASK = 7,
    MSG_SHOWNET_DELTA_STRUCT = 2,
    MSG_SHOWNET_ALL = -1,
    MSG_ENTITY_NUMBER_BITS = 10,
    MSG_CLIENT_NUMBER_BITS = 6,
    MSG_HUD_ELEM_COUNT_BITS = 6,
    MSG_HUD_ELEM_LAST_FIELD_BITS = 5,
    MSG_PLAYERSTATE_STAT_BITS = 6,
    MSG_PLAYERSTATE_STAT_COMPACT_INDEX = 3,
    MSG_PLAYERSTATE_STAT_COMPACT_BITS = 6,
    MSG_PLAYERSTATE_STAT_BYTE_INDEX = PLAYERSTATE_STAT_COUNT - 1,
    MSG_PLAYERSTATE_AMMO_GROUP_COUNT = 4,
    MSG_PLAYERSTATE_AMMO_GROUP_SIZE = 16,
    MSG_PLAYERSTATE_VEHICLE_POSITION_COUNT = 7,
    MSG_OBJECTIVE_STATE_BITS = 3,
    MSG_SHOWNET_PLAYERSTATE = -2,
    MSG_SHOWNET_VERBOSE = 4
};


#endif /* MSG_DELTA_C_DECLS */

#if !defined(MSG_DELTA_C_PIECE) || MSG_DELTA_C_PIECE == 1
/* The field tables open the msg unit (before msg_base.c) and
 * the player-state table precedes the objective and hud-element tables: retail
 * emits their names first in the msg literal run, then MSG_WriteString's
 * (0x0059a260), with objective and hud names after player-state names. */
/* Source: CoDUOMP.exe 0x005c5698 (.data). Indexed by the keyed message
 * readers with a proven 0..32 bit count. */
int kbitmask[MSG_BITMASK_TABLE_COUNT] = {
    0x00000000, 0x00000001, 0x00000003, 0x00000007,
    0x0000000f, 0x0000001f, 0x0000003f, 0x0000007f,
    0x000000ff, 0x000001ff, 0x000003ff, 0x000007ff,
    0x00000fff, 0x00001fff, 0x00003fff, 0x00007fff,
    0x0000ffff, 0x0001ffff, 0x0003ffff, 0x0007ffff,
    0x000fffff, 0x001fffff, 0x003fffff, 0x007fffff,
    0x00ffffff, 0x01ffffff, 0x03ffffff, 0x07ffffff,
    0x0fffffff, 0x1fffffff, 0x3fffffff, 0x7fffffff,
    0xffffffff
};

#define MSG_ENTITY_NETFIELD(name_, member_, bits_) \
    {(name_), (int32_t)offsetof(entityState_t, member_), (bits_)}

/* Source: CoDUOMP.exe 0x0058ec68..0x0058ef37 (.rdata). Each original
 * descriptor is {string VA, entityState_t byte offset, wire bit mode}.
 * Native source pointers widen, while offsetof keeps the described record
 * member explicit and portable. */
const netField_t
msg_defaultEntityNetFields[MSG_ENTITY_NETFIELD_COUNT] = {
    MSG_ENTITY_NETFIELD("pos.trTime", pos.trTime, 32),
    MSG_ENTITY_NETFIELD("pos.trBase[0]", pos.trBase[0], 0),
    MSG_ENTITY_NETFIELD("pos.trBase[1]", pos.trBase[1], 0),
    MSG_ENTITY_NETFIELD("pos.trDelta[1]", pos.trDelta[1], 0),
    MSG_ENTITY_NETFIELD("pos.trDelta[0]", pos.trDelta[0], 0),
    MSG_ENTITY_NETFIELD("angles2[1]", angles2[1], 0),
    MSG_ENTITY_NETFIELD("apos.trBase[1]", apos.trBase[1], -100),
    MSG_ENTITY_NETFIELD("apos.trBase[0]", apos.trBase[0], -100),
    MSG_ENTITY_NETFIELD("pos.trBase[2]", pos.trBase[2], 0),
    MSG_ENTITY_NETFIELD("pos.trDelta[2]", pos.trDelta[2], 0),
    MSG_ENTITY_NETFIELD("eventSequence", eventSequence, 8),
    MSG_ENTITY_NETFIELD("eType", eType, 8),
    MSG_ENTITY_NETFIELD("eFlags", eFlags, 24),
    MSG_ENTITY_NETFIELD("groundEntityNum", groundEntityNum, 10),
    MSG_ENTITY_NETFIELD("legsAnim", legsAnim, 10),
    MSG_ENTITY_NETFIELD("clientNum", clientNum, 8),
    MSG_ENTITY_NETFIELD("apos.trBase[2]", apos.trBase[2], -100),
    MSG_ENTITY_NETFIELD("events[0]", events[0], 8),
    MSG_ENTITY_NETFIELD("index", index, 9),
    MSG_ENTITY_NETFIELD("events[1]", events[1], 8),
    MSG_ENTITY_NETFIELD("events[2]", events[2], 8),
    MSG_ENTITY_NETFIELD("events[3]", events[3], 8),
    MSG_ENTITY_NETFIELD("eventParm", eventParm, 8),
    MSG_ENTITY_NETFIELD("torsoAnim", torsoAnim, 10),
    MSG_ENTITY_NETFIELD("surfType", surfType, 8),
    MSG_ENTITY_NETFIELD("scale", scale, 8),
    MSG_ENTITY_NETFIELD("otherEntityNum", otherEntityNum, 10),
    MSG_ENTITY_NETFIELD("fWaistPitch", fWaistPitch, 0),
    MSG_ENTITY_NETFIELD("pos.trType", pos.trType, 8),
    MSG_ENTITY_NETFIELD("xmodel", xmodel, 9),
    MSG_ENTITY_NETFIELD("angles2[0]", angles2[0], 0),
    MSG_ENTITY_NETFIELD("fTorsoHeight", fTorsoHeight, 0),
    MSG_ENTITY_NETFIELD("fTorsoPitch", fTorsoPitch, 0),
    MSG_ENTITY_NETFIELD("apos.trType", apos.trType, 8),
    MSG_ENTITY_NETFIELD("solid", solid, 24),
    MSG_ENTITY_NETFIELD("weapon", weapon, 7),
    MSG_ENTITY_NETFIELD("apos.trTime", apos.trTime, 32),
    MSG_ENTITY_NETFIELD("apos.trDelta[0]", apos.trDelta[0], 0),
    MSG_ENTITY_NETFIELD("eventParms[0]", eventParms[0], 8),
    MSG_ENTITY_NETFIELD("pos.trDuration", pos.trDuration, 32),
    MSG_ENTITY_NETFIELD("animMovetype", animMovetype, 4),
    MSG_ENTITY_NETFIELD("eventParms[1]", eventParms[1], 8),
    MSG_ENTITY_NETFIELD("apos.trDelta[2]", apos.trDelta[2], 0),
    MSG_ENTITY_NETFIELD("eventParms[2]", eventParms[2], 8),
    MSG_ENTITY_NETFIELD("eventParms[3]", eventParms[3], 8),
    MSG_ENTITY_NETFIELD("leanf", leanf, 0),
    MSG_ENTITY_NETFIELD("apos.trDelta[1]", apos.trDelta[1], 0),
    MSG_ENTITY_NETFIELD("loopSound", loopSound, 8),
    MSG_ENTITY_NETFIELD("attackerEntityNum", attackerEntityNum, 10),
    MSG_ENTITY_NETFIELD("iHeadIcon", iHeadIcon, 4),
    MSG_ENTITY_NETFIELD("iHeadIconTeam", iHeadIconTeam, 2),
    MSG_ENTITY_NETFIELD("apos.trDuration", apos.trDuration, 32),
    MSG_ENTITY_NETFIELD("time", time, 32),
    MSG_ENTITY_NETFIELD("time2", time2, 32),
    MSG_ENTITY_NETFIELD("origin2[0]", origin2[0], 0),
    MSG_ENTITY_NETFIELD("origin2[1]", origin2[1], 0),
    MSG_ENTITY_NETFIELD("origin2[2]", origin2[2], 0),
    MSG_ENTITY_NETFIELD("angles2[2]", angles2[2], 0),
    MSG_ENTITY_NETFIELD("constantLight", constantLight, 32),
    MSG_ENTITY_NETFIELD("dmgFlags", dmgFlags, 32)
};

/* Source: CoDUOMP.exe 0x0058ef38..0x0058f207 (.rdata). Vehicle entities use
 * different priorities and encodings for their trajectory/orientation fields. */
const netField_t
msg_vehicleEntityNetFields[MSG_ENTITY_NETFIELD_COUNT] = {
    MSG_ENTITY_NETFIELD("pos.trBase[2]", pos.trBase[2], 0),
    MSG_ENTITY_NETFIELD("pos.trBase[0]", pos.trBase[0], 0),
    MSG_ENTITY_NETFIELD("pos.trBase[1]", pos.trBase[1], 0),
    MSG_ENTITY_NETFIELD("apos.trBase[2]", apos.trBase[2], -100),
    MSG_ENTITY_NETFIELD("apos.trBase[1]", apos.trBase[1], -100),
    MSG_ENTITY_NETFIELD("apos.trBase[0]", apos.trBase[0], -100),
    MSG_ENTITY_NETFIELD("angles2[1]", angles2[1], -100),
    MSG_ENTITY_NETFIELD("time", time, -16),
    MSG_ENTITY_NETFIELD("time2", time2, 6),
    MSG_ENTITY_NETFIELD("origin2[0]", origin2[0], 8),
    MSG_ENTITY_NETFIELD("origin2[2]", origin2[2], 8),
    MSG_ENTITY_NETFIELD("angles2[0]", angles2[0], -100),
    MSG_ENTITY_NETFIELD("origin2[1]", origin2[1], -100),
    MSG_ENTITY_NETFIELD("angles2[2]", angles2[2], -100),
    MSG_ENTITY_NETFIELD("leanf", leanf, -100),
    MSG_ENTITY_NETFIELD("loopSound", loopSound, 8),
    MSG_ENTITY_NETFIELD("eType", eType, 8),
    MSG_ENTITY_NETFIELD("eFlags", eFlags, 24),
    MSG_ENTITY_NETFIELD("eventSequence", eventSequence, 8),
    MSG_ENTITY_NETFIELD("events[0]", events[0], 8),
    MSG_ENTITY_NETFIELD("events[1]", events[1], 8),
    MSG_ENTITY_NETFIELD("events[2]", events[2], 8),
    MSG_ENTITY_NETFIELD("events[3]", events[3], 8),
    MSG_ENTITY_NETFIELD("eventParm", eventParm, 8),
    MSG_ENTITY_NETFIELD("eventParms[0]", eventParms[0], 8),
    MSG_ENTITY_NETFIELD("eventParms[1]", eventParms[1], 8),
    MSG_ENTITY_NETFIELD("eventParms[2]", eventParms[2], 8),
    MSG_ENTITY_NETFIELD("eventParms[3]", eventParms[3], 8),
    MSG_ENTITY_NETFIELD("iHeadIcon", iHeadIcon, 6),
    MSG_ENTITY_NETFIELD("iHeadIconTeam", iHeadIconTeam, 2),
    MSG_ENTITY_NETFIELD("animMovetype", animMovetype, 8),
    MSG_ENTITY_NETFIELD("index", index, 9),
    MSG_ENTITY_NETFIELD("torsoAnim", torsoAnim, 10),
    MSG_ENTITY_NETFIELD("surfType", surfType, 8),
    MSG_ENTITY_NETFIELD("scale", scale, 8),
    MSG_ENTITY_NETFIELD("otherEntityNum", otherEntityNum, 10),
    MSG_ENTITY_NETFIELD("fWaistPitch", fWaistPitch, 0),
    MSG_ENTITY_NETFIELD("pos.trType", pos.trType, 8),
    MSG_ENTITY_NETFIELD("xmodel", xmodel, 9),
    MSG_ENTITY_NETFIELD("fTorsoHeight", fTorsoHeight, 0),
    MSG_ENTITY_NETFIELD("fTorsoPitch", fTorsoPitch, 0),
    MSG_ENTITY_NETFIELD("apos.trType", apos.trType, 8),
    MSG_ENTITY_NETFIELD("solid", solid, 24),
    MSG_ENTITY_NETFIELD("weapon", weapon, 7),
    MSG_ENTITY_NETFIELD("apos.trTime", apos.trTime, 32),
    MSG_ENTITY_NETFIELD("apos.trDelta[0]", apos.trDelta[0], 0),
    MSG_ENTITY_NETFIELD("apos.trDelta[2]", apos.trDelta[2], 0),
    MSG_ENTITY_NETFIELD("apos.trDelta[1]", apos.trDelta[1], 0),
    MSG_ENTITY_NETFIELD("attackerEntityNum", attackerEntityNum, 10),
    MSG_ENTITY_NETFIELD("apos.trDuration", apos.trDuration, 32),
    MSG_ENTITY_NETFIELD("constantLight", constantLight, 32),
    MSG_ENTITY_NETFIELD("dmgFlags", dmgFlags, 32),
    MSG_ENTITY_NETFIELD("pos.trTime", pos.trTime, 32),
    MSG_ENTITY_NETFIELD("pos.trDuration", pos.trDuration, 32),
    MSG_ENTITY_NETFIELD("groundEntityNum", groundEntityNum, 10),
    MSG_ENTITY_NETFIELD("legsAnim", legsAnim, 10),
    MSG_ENTITY_NETFIELD("clientNum", clientNum, 8),
    MSG_ENTITY_NETFIELD("pos.trDelta[1]", pos.trDelta[1], 0),
    MSG_ENTITY_NETFIELD("pos.trDelta[0]", pos.trDelta[0], 0),
    MSG_ENTITY_NETFIELD("pos.trDelta[2]", pos.trDelta[2], 0)
};

#undef MSG_ENTITY_NETFIELD

#define MSG_ARCHIVED_ENTITY_NETFIELD(name_, member_, bits_) \
    {(name_), (int32_t)offsetof(archivedEntity_t, member_), (bits_)}

/* Source: CoDUOMP.exe 0x0058f208..0x0058f537 (.rdata). The descriptor offsets
 * prove an entityState_t prefix followed by svFlags, singleClient, absmin, and
 * absmax. */
const netField_t
msg_archivedEntityNetFields[MSG_ARCHIVED_ENTITY_NETFIELD_COUNT] = {
    MSG_ARCHIVED_ENTITY_NETFIELD("absmin[1]", absmin[1], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("absmax[1]", absmax[1], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("absmin[0]", absmin[0], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("absmax[0]", absmax[0], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("absmin[2]", absmin[2], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("absmax[2]", absmax[2], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("pos.trBase[1]", state.pos.trBase[1], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("pos.trBase[0]", state.pos.trBase[0], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("eType", state.eType, 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("eFlags", state.eFlags, 24),
    MSG_ARCHIVED_ENTITY_NETFIELD("pos.trBase[2]", state.pos.trBase[2], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("svFlags", svFlags, 32),
    MSG_ARCHIVED_ENTITY_NETFIELD("groundEntityNum", state.groundEntityNum, 10),
    MSG_ARCHIVED_ENTITY_NETFIELD("apos.trBase[1]", state.apos.trBase[1], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("clientNum", state.clientNum, 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("apos.trBase[0]", state.apos.trBase[0], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("index", state.index, 9),
    MSG_ARCHIVED_ENTITY_NETFIELD("apos.trBase[2]", state.apos.trBase[2], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("eventSequence", state.eventSequence, 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("events[0]", state.events[0], 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("legsAnim", state.legsAnim, 10),
    MSG_ARCHIVED_ENTITY_NETFIELD("events[1]", state.events[1], 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("events[2]", state.events[2], 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("events[3]", state.events[3], 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("weapon", state.weapon, 7),
    MSG_ARCHIVED_ENTITY_NETFIELD("pos.trType", state.pos.trType, 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("xmodel", state.xmodel, 9),
    MSG_ARCHIVED_ENTITY_NETFIELD("pos.trTime", state.pos.trTime, 32),
    MSG_ARCHIVED_ENTITY_NETFIELD("apos.trType", state.apos.trType, 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("solid", state.solid, 24),
    MSG_ARCHIVED_ENTITY_NETFIELD("pos.trDuration", state.pos.trDuration, 32),
    MSG_ARCHIVED_ENTITY_NETFIELD("eventParms[0]", state.eventParms[0], 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("torsoAnim", state.torsoAnim, 10),
    MSG_ARCHIVED_ENTITY_NETFIELD("pos.trDelta[0]", state.pos.trDelta[0], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("pos.trDelta[1]", state.pos.trDelta[1], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("angles2[1]", state.angles2[1], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("angles2[0]", state.angles2[0], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("animMovetype", state.animMovetype, 4),
    MSG_ARCHIVED_ENTITY_NETFIELD("pos.trDelta[2]", state.pos.trDelta[2], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("otherEntityNum", state.otherEntityNum, 10),
    MSG_ARCHIVED_ENTITY_NETFIELD("eventParms[1]", state.eventParms[1], 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("surfType", state.surfType, 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("eventParm", state.eventParm, 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("eventParms[2]", state.eventParms[2], 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("scale", state.scale, 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("eventParms[3]", state.eventParms[3], 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("fTorsoHeight", state.fTorsoHeight, 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("fWaistPitch", state.fWaistPitch, 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("fTorsoPitch", state.fTorsoPitch, 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("apos.trTime", state.apos.trTime, 32),
    MSG_ARCHIVED_ENTITY_NETFIELD("apos.trDelta[0]", state.apos.trDelta[0], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("apos.trDelta[2]", state.apos.trDelta[2], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("singleClient", singleClient, 6),
    MSG_ARCHIVED_ENTITY_NETFIELD("leanf", state.leanf, 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("apos.trDelta[1]", state.apos.trDelta[1], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("loopSound", state.loopSound, 8),
    MSG_ARCHIVED_ENTITY_NETFIELD("attackerEntityNum", state.attackerEntityNum, 10),
    MSG_ARCHIVED_ENTITY_NETFIELD("iHeadIcon", state.iHeadIcon, 4),
    MSG_ARCHIVED_ENTITY_NETFIELD("iHeadIconTeam", state.iHeadIconTeam, 2),
    MSG_ARCHIVED_ENTITY_NETFIELD("apos.trDuration", state.apos.trDuration, 32),
    MSG_ARCHIVED_ENTITY_NETFIELD("time", state.time, 32),
    MSG_ARCHIVED_ENTITY_NETFIELD("time2", state.time2, 32),
    MSG_ARCHIVED_ENTITY_NETFIELD("origin2[0]", state.origin2[0], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("origin2[1]", state.origin2[1], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("origin2[2]", state.origin2[2], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("angles2[2]", state.angles2[2], 0),
    MSG_ARCHIVED_ENTITY_NETFIELD("constantLight", state.constantLight, 32),
    MSG_ARCHIVED_ENTITY_NETFIELD("dmgFlags", state.dmgFlags, 32)
};

#undef MSG_ARCHIVED_ENTITY_NETFIELD

#define MSG_CLIENT_NETFIELD(name_, member_, bits_) \
    {(name_), (int32_t)offsetof(clientState_t, member_), (bits_)}

/* Source: CoDUOMP.exe 0x0058f538..0x0058f63f (.rdata). */
const netField_t
msg_clientNetFields[MSG_CLIENT_NETFIELD_COUNT] = {
    MSG_CLIENT_NETFIELD("team", team, 2),
    MSG_CLIENT_NETFIELD("name[0]", name[0], 32),
    MSG_CLIENT_NETFIELD("name[4]", name[4], 32),
    MSG_CLIENT_NETFIELD("attachModelIndex[0]", attachModelIndex[0], 8),
    MSG_CLIENT_NETFIELD("attachModelIndex[2]", attachModelIndex[2], 8),
    MSG_CLIENT_NETFIELD("attachModelIndex[3]", attachModelIndex[3], 8),
    MSG_CLIENT_NETFIELD("modelindex", modelindex, 8),
    MSG_CLIENT_NETFIELD("attachModelIndex[1]", attachModelIndex[1], 8),
    MSG_CLIENT_NETFIELD("name[8]", name[8], 32),
    MSG_CLIENT_NETFIELD("name[12]", name[12], 32),
    MSG_CLIENT_NETFIELD("attachModelIndex[4]", attachModelIndex[4], 8),
    MSG_CLIENT_NETFIELD("name[16]", name[16], 32),
    MSG_CLIENT_NETFIELD("attachTagIndex[0]", attachTagIndex[0], 5),
    MSG_CLIENT_NETFIELD("attachTagIndex[1]", attachTagIndex[1], 5),
    MSG_CLIENT_NETFIELD("attachTagIndex[2]", attachTagIndex[2], 5),
    MSG_CLIENT_NETFIELD("attachTagIndex[3]", attachTagIndex[3], 5),
    MSG_CLIENT_NETFIELD("attachTagIndex[4]", attachTagIndex[4], 5),
    MSG_CLIENT_NETFIELD("attachModelIndex[5]", attachModelIndex[5], 8),
    MSG_CLIENT_NETFIELD("attachTagIndex[5]", attachTagIndex[5], 5),
    MSG_CLIENT_NETFIELD("name[20]", name[20], 32),
    MSG_CLIENT_NETFIELD("name[24]", name[24], 32),
    MSG_CLIENT_NETFIELD("name[28]", name[28], 32)
};

#undef MSG_CLIENT_NETFIELD

#define MSG_PLAYERSTATE_NETFIELD(name_, member_, bits_) \
    {(name_), (int32_t)offsetof(playerState_t, member_), (bits_)}

/* Source: CoDUOMP.exe 0x0058f640..0x0058fb97 (.rdata). */
const netField_t
msg_playerStateNetFields[MSG_PLAYERSTATE_NETFIELD_COUNT] = {
    MSG_PLAYERSTATE_NETFIELD("commandTime", commandTime, 32),
    MSG_PLAYERSTATE_NETFIELD("origin[1]", psOrigin[1], 0),
    MSG_PLAYERSTATE_NETFIELD("origin[0]", psOrigin[0], 0),
    MSG_PLAYERSTATE_NETFIELD("origin[2]", psOrigin[2], 0),
    MSG_PLAYERSTATE_NETFIELD("viewangles[1]", viewAngles[1], -100),
    MSG_PLAYERSTATE_NETFIELD("viewangles[0]", viewAngles[0], -100),
    MSG_PLAYERSTATE_NETFIELD("iCompassFriendInfo", compassFriendInfo, 32),
    MSG_PLAYERSTATE_NETFIELD("eFlags", entityStateFlags, 24),
    MSG_PLAYERSTATE_NETFIELD("bobCycle", bobCycle, 8),
    MSG_PLAYERSTATE_NETFIELD("viewHeightCurrent", viewHeightCurrent, 0),
    MSG_PLAYERSTATE_NETFIELD("eventSequence", eventIndex, 8),
    MSG_PLAYERSTATE_NETFIELD("legsAnim", legsAnim, 10),
    MSG_PLAYERSTATE_NETFIELD("pm_flags", playerStateFlags, 24),
    MSG_PLAYERSTATE_NETFIELD("delta_angles[1]", deltaAngles[1], 16),
    MSG_PLAYERSTATE_NETFIELD("velocity[1]", velocity[1], 0),
    MSG_PLAYERSTATE_NETFIELD("velocity[0]", velocity[0], 0),
    MSG_PLAYERSTATE_NETFIELD("iCompassTankInfo", compassTankInfo, 32),
    MSG_PLAYERSTATE_NETFIELD("speed", speed, 16),
    MSG_PLAYERSTATE_NETFIELD("mins[0]", playerMins[0], 0),
    MSG_PLAYERSTATE_NETFIELD("mins[1]", playerMins[1], 0),
    MSG_PLAYERSTATE_NETFIELD("maxs[0]", playerMaxs[0], 0),
    MSG_PLAYERSTATE_NETFIELD("maxs[1]", playerMaxs[1], 0),
    MSG_PLAYERSTATE_NETFIELD("maxs[2]", playerMaxs[2], 0),
    MSG_PLAYERSTATE_NETFIELD("proneViewHeight", proneViewHeight, -8),
    MSG_PLAYERSTATE_NETFIELD("crouchViewHeight", crouchViewHeight, -8),
    MSG_PLAYERSTATE_NETFIELD("standViewHeight", standViewHeight, -8),
    MSG_PLAYERSTATE_NETFIELD("deadViewHeight", deadViewHeight, -8),
    MSG_PLAYERSTATE_NETFIELD("walkSpeedScale", walkSpeedScale, 0),
    MSG_PLAYERSTATE_NETFIELD("runSpeedScale", runSpeedScale, 0),
    MSG_PLAYERSTATE_NETFIELD("sprintSpeedScale", sprintSpeedScale, 0),
    MSG_PLAYERSTATE_NETFIELD("proneSpeedScale", proneSpeedScale, 0),
    MSG_PLAYERSTATE_NETFIELD("crouchSpeedScale", crouchSpeedScale, 0),
    MSG_PLAYERSTATE_NETFIELD("strafeSpeedScale", strafeSpeedScale, 0),
    MSG_PLAYERSTATE_NETFIELD("backSpeedScale", backSpeedScale, 0),
    MSG_PLAYERSTATE_NETFIELD("leanSpeedScale", leanSpeedScale, 0),
    MSG_PLAYERSTATE_NETFIELD("fatigueScale", fatigueScale, 0),
    MSG_PLAYERSTATE_NETFIELD("lastSprintTime", lastSprintTime, 0),
    MSG_PLAYERSTATE_NETFIELD("friction", friction, 0),
    MSG_PLAYERSTATE_NETFIELD("groundEntityNum", groundEntityNum, 10),
    MSG_PLAYERSTATE_NETFIELD("viewHeightTarget", viewHeightTarget, -8),
    MSG_PLAYERSTATE_NETFIELD("events[0]", events[0], 8),
    MSG_PLAYERSTATE_NETFIELD("weapons[0]", weaponBits[0], 32),
    MSG_PLAYERSTATE_NETFIELD("weaponslots[0]", weaponSlots[0], 32),
    MSG_PLAYERSTATE_NETFIELD("gravity", gravity, 16),
    MSG_PLAYERSTATE_NETFIELD("serverCursorHintString", serverCursorHintString, -8),
    MSG_PLAYERSTATE_NETFIELD("viewmodelIndex", viewModelIndex, 8),
    MSG_PLAYERSTATE_NETFIELD("events[1]", events[1], 8),
    MSG_PLAYERSTATE_NETFIELD("events[2]", events[2], 8),
    MSG_PLAYERSTATE_NETFIELD("events[3]", events[3], 8),
    MSG_PLAYERSTATE_NETFIELD("delta_angles[0]", deltaAngles[0], 16),
    MSG_PLAYERSTATE_NETFIELD("weapon", currentWeapon, 7),
    MSG_PLAYERSTATE_NETFIELD("movementDir", movementDir, 8),
    MSG_PLAYERSTATE_NETFIELD("viewHeightLerpTarget", viewHeightLerpTarget, -8),
    MSG_PLAYERSTATE_NETFIELD("weaponslots[4]", weaponSlots[4], 32),
    MSG_PLAYERSTATE_NETFIELD("proneDirection", proneDirection, 0),
    MSG_PLAYERSTATE_NETFIELD("aimSpreadScale", aimSpreadScale, 0),
    MSG_PLAYERSTATE_NETFIELD("weapAnim", weaponAnim, 10),
    MSG_PLAYERSTATE_NETFIELD("jumpTime", lastJumpCommandTime, 32),
    MSG_PLAYERSTATE_NETFIELD("velocity[2]", velocity[2], 0),
    MSG_PLAYERSTATE_NETFIELD("weaponTime", weaponTime, -16),
    MSG_PLAYERSTATE_NETFIELD("proneTorsoPitch", proneTorsoPitch, 0),
    MSG_PLAYERSTATE_NETFIELD("proneDirectionPitch", proneDirectionPitch, 0),
    MSG_PLAYERSTATE_NETFIELD("fTorsoPitch", torsoPitch, 0),
    MSG_PLAYERSTATE_NETFIELD("fWaistPitch", waistPitch, 0),
    MSG_PLAYERSTATE_NETFIELD("fTorsoHeight", torsoHeight, 0),
    MSG_PLAYERSTATE_NETFIELD("weaponstate", weaponState, 4),
    MSG_PLAYERSTATE_NETFIELD("torsoTimer", torsoTimer, 16),
    MSG_PLAYERSTATE_NETFIELD("torsoAnim", torsoAnim, 10),
    MSG_PLAYERSTATE_NETFIELD("eventParms[0]", eventParms[0], 8),
    MSG_PLAYERSTATE_NETFIELD("vLadderVec[0]", ladderNormal[0], 0),
    MSG_PLAYERSTATE_NETFIELD("eventParms[3]", eventParms[3], 8),
    MSG_PLAYERSTATE_NETFIELD("viewHeightLerpDown", viewHeightLerpDown, 1),
    MSG_PLAYERSTATE_NETFIELD("weaponDelay", weaponDelay, -16),
    MSG_PLAYERSTATE_NETFIELD("eventParms[1]", eventParms[1], 8),
    MSG_PLAYERSTATE_NETFIELD("viewHeightLerpTime", viewHeightLerpTime, 32),
    MSG_PLAYERSTATE_NETFIELD("eventParms[2]", eventParms[2], 8),
    MSG_PLAYERSTATE_NETFIELD("vLadderVec[1]", ladderNormal[1], 0),
    MSG_PLAYERSTATE_NETFIELD("fWeaponPosFrac", adsFraction, 0),
    MSG_PLAYERSTATE_NETFIELD("pm_type", pmType, 8),
    MSG_PLAYERSTATE_NETFIELD("legsTimer", legsTimer, 16),
    MSG_PLAYERSTATE_NETFIELD("fJumpOriginZ", jumpOriginZ, 0),
    MSG_PLAYERSTATE_NETFIELD("leanf", leanFraction, 0),
    MSG_PLAYERSTATE_NETFIELD("damageEvent", damageEvent, 8),
    MSG_PLAYERSTATE_NETFIELD("damageYaw", damageYaw, 8),
    MSG_PLAYERSTATE_NETFIELD("damagePitch", damagePitch, 8),
    MSG_PLAYERSTATE_NETFIELD("damageCount", damageCount, 7),
    MSG_PLAYERSTATE_NETFIELD("weaponrechamber[0]", weaponRechamberBits[0], 32),
    MSG_PLAYERSTATE_NETFIELD("grenadeTimeLeft", grenadeTimeLeft, -16),
    MSG_PLAYERSTATE_NETFIELD("pm_time", pmTime, -16),
    MSG_PLAYERSTATE_NETFIELD("iFoliageSoundTime", foliageSoundTime, 32),
    MSG_PLAYERSTATE_NETFIELD("iFatigueSoundTime", fatigueSoundTime, 32),
    MSG_PLAYERSTATE_NETFIELD("deltaTime", deltaTime, 32),
    MSG_PLAYERSTATE_NETFIELD("serverCursorHint", serverCursorHint, 8),
    MSG_PLAYERSTATE_NETFIELD("serverCursorHintVal", serverCursorHintVal, 8),
    MSG_PLAYERSTATE_NETFIELD("shellshockIndex", motionState.shellshock.index, 4),
    MSG_PLAYERSTATE_NETFIELD("shellshockTime", motionState.shellshock.time, 32),
    MSG_PLAYERSTATE_NETFIELD("shellshockDuration", motionState.shellshock.duration, 16),
    MSG_PLAYERSTATE_NETFIELD("delta_angles[2]", deltaAngles[2], 16),
    MSG_PLAYERSTATE_NETFIELD("vLadderVec[2]", ladderNormal[2], 0),
    MSG_PLAYERSTATE_NETFIELD("clientNum", psClientNum, 8),
    MSG_PLAYERSTATE_NETFIELD("weapons[1]", weaponBits[1], 32),
    MSG_PLAYERSTATE_NETFIELD("weaponrechamber[1]", weaponRechamberBits[1], 32),
    MSG_PLAYERSTATE_NETFIELD("viewangles[2]", viewAngles[2], -100),
    MSG_PLAYERSTATE_NETFIELD("viewHeightLerpPosAdj", viewHeightLerpPosAdj, 0),
    MSG_PLAYERSTATE_NETFIELD("mins[2]", playerMins[2], 0),
    MSG_PLAYERSTATE_NETFIELD("viewlocked", viewLocked, 8),
    MSG_PLAYERSTATE_NETFIELD("viewlocked_entNum", viewLockedEntityNum, 16),
    MSG_PLAYERSTATE_NETFIELD("vehPos", vehiclePosition, 4),
    MSG_PLAYERSTATE_NETFIELD("vehType", vehicleType, 4),
    MSG_PLAYERSTATE_NETFIELD("vehMotion", vehicleMotion, 2),
    MSG_PLAYERSTATE_NETFIELD("weapons[2]", weaponBits[2], 32),
    MSG_PLAYERSTATE_NETFIELD("weapons[3]", weaponBits[3], 32),
    MSG_PLAYERSTATE_NETFIELD("weaponrechamber[2]", weaponRechamberBits[2], 32),
    MSG_PLAYERSTATE_NETFIELD("weaponrechamber[3]", weaponRechamberBits[3], 32)
};

#undef MSG_PLAYERSTATE_NETFIELD

#define MSG_OBJECTIVE_NETFIELD(name_, member_, bits_) \
    {(name_), (int32_t)offsetof(objective_t, member_), (bits_)}

/* Source: CoDUOMP.exe 0x005c5720..0x005c5767 (.data).
 * The state member is transmitted separately as a three-bit selector. */
netField_t
msg_objectiveNetFields[MSG_OBJECTIVE_NETFIELD_COUNT] = {
    MSG_OBJECTIVE_NETFIELD("origin[0]", origin[0], 0),
    MSG_OBJECTIVE_NETFIELD("origin[1]", origin[1], 0),
    MSG_OBJECTIVE_NETFIELD("origin[2]", origin[2], 0),
    MSG_OBJECTIVE_NETFIELD("icon", icon, 12),
    MSG_OBJECTIVE_NETFIELD("entNum", entityNum, 10),
    MSG_OBJECTIVE_NETFIELD("teamNum", teamNum, 4)
};

#undef MSG_OBJECTIVE_NETFIELD

#define MSG_HUD_ELEM_NETFIELD(name_, member_, bits_) \
    {(name_), (int32_t)offsetof(hudElem_t, member_), (bits_)}

/* Source: CoDUOMP.exe 0x005c5768..0x005c58cf (.data). The original mutable
 * placement is incidental; no instruction writes the descriptors after image
 * load. The final unused78 dword is outside this wire table. */
netField_t
msg_hudElemNetFields[MSG_HUD_ELEM_NETFIELD_COUNT] = {
    MSG_HUD_ELEM_NETFIELD("color.rgba", color.rgba, 32),
    MSG_HUD_ELEM_NETFIELD("type", type, 4),
    MSG_HUD_ELEM_NETFIELD("fontScale", fontScale, 0),
    MSG_HUD_ELEM_NETFIELD("y", y, 10),
    MSG_HUD_ELEM_NETFIELD("x", x, 10),
    MSG_HUD_ELEM_NETFIELD("alignY", alignY, 2),
    MSG_HUD_ELEM_NETFIELD("alignX", alignX, 2),
    MSG_HUD_ELEM_NETFIELD("time", timerValue, 32),
    MSG_HUD_ELEM_NETFIELD("font", font, 4),
    MSG_HUD_ELEM_NETFIELD("text", text, 8),
    MSG_HUD_ELEM_NETFIELD("shaderIndex", materialIndex, 8),
    MSG_HUD_ELEM_NETFIELD("width", width, 10),
    MSG_HUD_ELEM_NETFIELD("height", height, 10),
    MSG_HUD_ELEM_NETFIELD("sort", sortKey, 0),
    MSG_HUD_ELEM_NETFIELD("fromColor.rgba", fromColor.rgba, 32),
    MSG_HUD_ELEM_NETFIELD("fadeStartTime", fadeStartTime, 32),
    MSG_HUD_ELEM_NETFIELD("fadeTime", fadeTime, 16),
    MSG_HUD_ELEM_NETFIELD("scaleStartTime", scaleStartTime, 32),
    MSG_HUD_ELEM_NETFIELD("scaleTime", scaleTime, 16),
    MSG_HUD_ELEM_NETFIELD("fromHeight", scaleFromHeight, 10),
    MSG_HUD_ELEM_NETFIELD("value", value, 0),
    MSG_HUD_ELEM_NETFIELD("label", label, 8),
    MSG_HUD_ELEM_NETFIELD("fromWidth", scaleFromWidth, 10),
    MSG_HUD_ELEM_NETFIELD("moveStartTime", moveStartTime, 32),
    MSG_HUD_ELEM_NETFIELD("moveTime", moveTime, 16),
    MSG_HUD_ELEM_NETFIELD("fromX", moveFromX, 10),
    MSG_HUD_ELEM_NETFIELD("fromY", moveFromY, 10),
    MSG_HUD_ELEM_NETFIELD("duration", rotationPeriodMs, 32),
    MSG_HUD_ELEM_NETFIELD("SCOORD", shaderRightTexcoord, 32),
    MSG_HUD_ELEM_NETFIELD("TCOORD", shaderBottomTexcoord, 32)
};

#undef MSG_HUD_ELEM_NETFIELD

#endif

#if !defined(MSG_DELTA_C_PIECE) || MSG_DELTA_C_PIECE == 2
/* msg_base.c #undefs its copy of the scale. */
#define MSG_ANGLE_TO_SHORT_SCALE 182.04444885253906f
#define MSG_ANGLE_TO_SHORT_NEGATIVE_SCALE (-MSG_ANGLE_TO_SHORT_SCALE)


/* Source: CoDUOMP.exe 0x00449de0..0x00449e20.
 * Evidence: repaired executable-gap record.
 * Name adopted from the matching recovered server-engine primitive; the Mac
 * linker emitted no traceback name for this small helper. */
void MSG_WriteDeltaValue(msg_t *message, int32_t oldValue,
                         int32_t newValue, int32_t bitCount)
{
    if (oldValue == newValue) {
        MSG_WriteBit0(message);
        return;
    }

    MSG_WriteBit1(message);
    MSG_WriteBits(message, newValue, bitCount);
}

/* Source: CoDUOMP.exe 0x00449e30..0x00449e82.
 * Evidence: repaired executable-gap record.
 * Name adopted from the matching recovered server-engine primitive. */
int32_t MSG_ReadDeltaValue(msg_t *message, int32_t oldValue,
                           int32_t bitCount)
{
    if (MSG_ReadBit(message)) {
        return MSG_ReadBits(message, bitCount);
    }
    return oldValue;
}

/* Source: CoDUOMP.exe 0x00449e90..0x00449ed4.
 * Name and signature: exact same-module Mac symbol MSG_WriteDeltaKey. */
void MSG_WriteDeltaKey(msg_t *message, uint32_t key, int32_t oldValue,
                       int32_t newValue, int32_t bitCount)
{
    if (oldValue == newValue) {
        MSG_WriteBit0(message);
        return;
    }

    MSG_WriteBit1(message);
    MSG_WriteBits(message, (int32_t)(key ^ (uint32_t)newValue), bitCount);
}

/* Source: CoDUOMP.exe 0x00449ee0..0x00449f43.
 * Name and signature: exact same-module Mac symbol MSG_ReadDeltaKey. */
int32_t MSG_ReadDeltaKey(msg_t *message, uint32_t key, int32_t oldValue,
                         int32_t bitCount)
{
    if (MSG_ReadBit(message)) {
        return MSG_ReadBits(message, bitCount) ^ (kbitmask[bitCount] & key);
    }
    return oldValue;
}

/* Source: CoDUOMP.exe 0x00449f50..0x00449f5a.
 * Evidence: repaired executable-gap record.
 * Name and signature: exact same-module Mac symbol MSG_WriteKey. */
void MSG_WriteKey(msg_t *message, uint32_t key, int32_t value,
                  int32_t bitCount)
{
    MSG_WriteBits(message, (int32_t)(key ^ (uint32_t)value), bitCount);
}

/* Source: CoDUOMP.exe 0x00449f60..0x00449f7a.
 * Evidence: repaired executable-gap record.
 * Name and signature: exact same-module Mac symbol MSG_ReadKey. */
int32_t MSG_ReadKey(msg_t *message, uint32_t key, int32_t bitCount)
{
    return MSG_ReadBits(message, bitCount) ^
           (int32_t)(kbitmask[bitCount] & key);
}

/* Source: CoDUOMP.exe 0x00449f80..0x00449fd9.
 * Name and signature: exact same-module Mac symbol MSG_WriteDeltaKeyByte. */
void MSG_WriteDeltaKeyByte(msg_t *msg, int key, int oldV, int newV)
{
    /* The callers pass whole ints (MOVZX of the byte fields before PUSH,
     * 0x0044a6aa); only the low bytes are compared (0x00449f84). */
    if ((unsigned char)oldV == (unsigned char)newV) {
        MSG_WriteBit0(msg);
        return;
    }

    MSG_WriteBit1(msg);
    MSG_WriteByte(msg, key ^ newV);
}

/* Source: CoDUOMP.exe 0x00449fe0..0x0044a050.
 * Name and signature: exact same-module Mac symbol MSG_ReadDeltaKeyByte. */
int32_t MSG_ReadDeltaKeyByte(msg_t *message, int32_t key, int32_t oldValue)
{
    /* The key arrives as a whole int (0x0044a9eb); the byte narrowing of the
     * XOR loads both operands with MOVZX (0x0044a02d..0x0044a035). */
    if (MSG_ReadBit(message)) {
        return (uint8_t)(key ^ MSG_ReadByte(message));
    }
    return oldValue;
}

/* Source: CoDUOMP.exe 0x0044a060..0x0044a0c4.
 * Name and signature: exact same-module Mac symbol MSG_WriteDeltaKeyShort. */
void MSG_WriteDeltaKeyShort(msg_t *msg, int key, int oldV, int newV)
{
    /* The callers pass the whole int angles (0x0044a572); only the low
     * halfwords are compared (0x0044a064). */
    if ((short)oldV == (short)newV) {
        MSG_WriteBit0(msg);
        return;
    }

    MSG_WriteBit1(msg);
    MSG_WriteShort(msg, key ^ newV);
}

/* Source: CoDUOMP.exe 0x0044a0d0..0x0044a149.
 * Name and signature: exact same-module Mac symbol MSG_ReadDeltaKeyShort.
 * MSG_ReadDeltaUsercmdKey zero-extends the result with MOVZX before storing
 * each angle (0x0044a874). */
int32_t MSG_ReadDeltaKeyShort(msg_t *message, int32_t key, int32_t oldValue)
{
    /* The key arrives as a whole int (0x0044a86c); the halfword narrowing of
     * the XOR loads both operands with MOVSX (0x0044a11d..0x0044a12c). */
    if (MSG_ReadBit(message)) {
        return (short)(key ^ MSG_ReadShort(message));
    }
    return oldValue;
}

/* Source: CoDUOMP.exe 0x0044a150..0x0044a1d6.
 * Name and signature: exact same-module Mac symbol
 * MSG_WriteReliableCommandToBuffer. The original full-buffer path always
 * terminates output[outputSize - 1]. */
void MSG_WriteReliableCommandToBuffer(const char *input, char *output,
                                      int32_t outputSize)
{
    int32_t length;
    int32_t index;
    unsigned char character;

    length = strlen(input);
    if (length >= outputSize)
        Com_Printf("WARNING: Reliable command is too long (%i/%i) and will be truncated: '%s'\n", length, outputSize, input);
    if (!length)
        Com_Printf("WARNING: Empty reliable command\n");

    for (index = 0; index < outputSize; index++) {
        character = input[index];
        if (!character)
            break;
        if (character == MSG_RELIABLE_RIGHT_QUOTE_CHAR)
            character = '\'';
        else if (character > MSG_RELIABLE_MAX_ASCII_CHAR)
            character = '.';
        output[index] = character;
        if (character == '%')
            output[index] = '.';
    }

    if (index < outputSize)
        output[index] = 0;
    else
        output[outputSize - 1] = 0;
}

/* Source: CoDUOMP.exe 0x0044a1e0..0x0044a2bf.
 * Name and signature: exact same-module Mac symbol MSG_SetDefaultUserCmd.
 * The negative angle scale is exact PE float bits 0xc3360b61; retaining the
 * original negate/subtract form preserves the instruction-level arithmetic. */
void MSG_SetDefaultUserCmd(const playerState_t *playerState,
                           usercmd_t *command)
{
    int32_t axis;
    memset(command, 0, sizeof(*command));
    command->weapon = (uint8_t)playerState->currentWeapon;

    for (axis = 0; axis < 2; ++axis) {
        command->angles[axis] = (-playerState->deltaAngles[axis] - (int32_t)(playerState->viewAngles[axis] * MSG_ANGLE_TO_SHORT_NEGATIVE_SCALE)) & UINT16_MAX;
    }

    if ((playerState->playerStateFlags & PSF_ACTIVE_PLAYER) == 0)
        return;

    if ((playerState->entityStateFlags & EF_PRONE) != 0) {
        command->wbuttons |= PM_WBUTTON_PRONE;
        command->upmove = MSG_USERCMD_STANCE_UPMOVE;
    } else if ((playerState->entityStateFlags &
                EF_CROUCHING) != 0) {
        command->wbuttons |= PM_WBUTTON_CROUCH;
        command->upmove = MSG_USERCMD_STANCE_UPMOVE;
    }

    if (playerState->leanFraction > 0.0f)
        command->wbuttons |= PM_WBUTTON_LEAN_RIGHT;
    else if (playerState->leanFraction < 0.0f)
        command->wbuttons |= PM_WBUTTON_LEAN_LEFT;

    if (playerState->adsFraction != 0.0f)
        command->buttons |= PM_BUTTON_ADS;
    if ((playerState->playerStateFlags & PMF_SPRINTING) != 0)
        command->buttons |= PM_BUTTON_SPRINT;
}

/* Source: CoDUOMP.exe 0x0044a2c0..0x0044a2e9.
 * Evidence: repaired executable-gap record.
 * Name and signature: exact same-module Mac symbol MSG_HorMoveFrom. */
uint32_t MSG_HorMoveFrom(int32_t forwardMove, int32_t rightMove)
{
    uint32_t packedMove = 0;
    if (forwardMove > MSG_SMALL_MOVE_LIMIT)
        packedMove = MSG_MOVE_POSITIVE_FLAG;
    else if (forwardMove < -MSG_SMALL_MOVE_LIMIT)
        packedMove = MSG_MOVE_NEGATIVE_FLAG;

    if (rightMove > MSG_SMALL_MOVE_LIMIT)
        packedMove |= MSG_HOR_MOVE_RIGHT_POSITIVE;
    else if (rightMove < -MSG_SMALL_MOVE_LIMIT)
        packedMove |= MSG_HOR_MOVE_RIGHT_NEGATIVE;
    return packedMove;
}

/* Source: CoDUOMP.exe 0x0044a2f0..0x0044a307.
 * Evidence: repaired executable-gap record.
 * Name and signature: exact same-module Mac symbol MSG_VertMoveFrom. */
uint32_t MSG_VertMoveFrom(int32_t upMove)
{
    uint32_t packedMove = 0;
    if (upMove > MSG_SMALL_MOVE_LIMIT)
        packedMove = MSG_MOVE_POSITIVE_FLAG;
    else if (upMove < -MSG_SMALL_MOVE_LIMIT)
        packedMove = MSG_MOVE_NEGATIVE_FLAG;
    return packedMove;
}

/* Source: CoDUOMP.exe 0x0044a310..0x0044a339.
 * Evidence: repaired executable-gap record.
 * Name and signature: exact same-module Mac symbol MSG_HorMoveTo. */
void MSG_HorMoveTo(uint32_t packedMove, int8_t *forwardMove,
                   int8_t *rightMove)
{
    if ((packedMove & MSG_MOVE_POSITIVE_FLAG) != 0)
        *forwardMove = MSG_SMALL_MOVE_POSITIVE;
    else if ((packedMove & MSG_MOVE_NEGATIVE_FLAG) != 0)
        *forwardMove = MSG_SMALL_MOVE_NEGATIVE;
    else
        *forwardMove = 0;

    if ((packedMove & MSG_HOR_MOVE_RIGHT_POSITIVE) != 0)
        *rightMove = MSG_SMALL_MOVE_POSITIVE;
    else if ((packedMove & MSG_HOR_MOVE_RIGHT_NEGATIVE) != 0)
        *rightMove = MSG_SMALL_MOVE_NEGATIVE;
    else
        *rightMove = 0;
}

/* Source: CoDUOMP.exe 0x0044a340..0x0044a352.
 * Evidence: repaired executable-gap record.
 * Name and signature: exact same-module Mac symbol MSG_VertMoveTo. */
void MSG_VertMoveTo(uint32_t packedMove, int8_t *upMove)
{
    if ((packedMove & MSG_MOVE_POSITIVE_FLAG) != 0)
        *upMove = MSG_SMALL_MOVE_POSITIVE;
    else if ((packedMove & MSG_MOVE_NEGATIVE_FLAG) != 0)
        *upMove = MSG_SMALL_MOVE_NEGATIVE;
    else
        *upMove = 0;
}

/* Source: CoDUOMP.exe 0x0044a360..0x0044a76b.
 * Name and signature: exact same-module Mac symbol MSG_WriteDeltaUsercmdKey.
 * The two control bits select unchanged, the compact pitch/yaw/horizontal
 * form, or the complete command form. */
void MSG_WriteDeltaUsercmdKey(msg_t *msg, int key, const usercmd_t *from,
                              const usercmd_t *to)
{
    int delta;
    int toHorMove;
    int fromHorMove;
    int toVertMove;
    int fromVertMove;

    delta = to->commandTime - from->commandTime;
    if ((unsigned)delta < MSG_USERCMD_TIME_DELTA_LIMIT) {
        MSG_WriteBit1(msg);
        MSG_WriteByte(msg, delta);
    } else {
        MSG_WriteBit0(msg);
        MSG_WriteLong(msg, to->commandTime);
    }

    toHorMove = MSG_HorMoveFrom(to->forwardmove, to->rightmove);
    fromHorMove = MSG_HorMoveFrom(from->forwardmove, from->rightmove);
    toVertMove = MSG_VertMoveFrom(to->upmove);
    fromVertMove = MSG_VertMoveFrom(from->upmove);

    if ((from->buttons >> 1) == (to->buttons >> 1) &&
        from->wbuttons == to->wbuttons &&
        from->weapon == to->weapon &&
        from->angles[2] == to->angles[2] &&
        fromVertMove == toVertMove) {
        if (from->angles[0] == to->angles[0] &&
            from->angles[1] == to->angles[1] &&
            (from->buttons & MSG_USERCMD_FIRE_BUTTON) ==
                (to->buttons & MSG_USERCMD_FIRE_BUTTON) &&
            fromHorMove == toHorMove) {
            MSG_WriteKey(msg, key, 0, MSG_USERCMD_CONTROL_BITS);
            return;
        }

        MSG_WriteKey(msg, key, 1, MSG_USERCMD_CONTROL_BITS);
        MSG_WriteKey(msg, key, 0, MSG_USERCMD_CONTROL_BITS);
        key ^= to->commandTime;
        MSG_WriteKey(msg, key, to->buttons, MSG_USERCMD_CONTROL_BITS);
        MSG_WriteDeltaKeyShort(msg, key, from->angles[0], to->angles[0]);
        MSG_WriteDeltaKeyShort(msg, key, from->angles[1], to->angles[1]);
        MSG_WriteDeltaKey(msg, key, fromHorMove, toHorMove,
                          MSG_USERCMD_HORIZONTAL_MOVE_BITS);
        return;
    }

    MSG_WriteKey(msg, key, 1, MSG_USERCMD_CONTROL_BITS);
    MSG_WriteKey(msg, key, 1, MSG_USERCMD_CONTROL_BITS);
    MSG_WriteKey(msg, key, to->buttons, MSG_USERCMD_CONTROL_BITS);
    MSG_WriteDeltaKeyShort(msg, key, from->angles[0], to->angles[0]);
    MSG_WriteDeltaKeyShort(msg, key, from->angles[1], to->angles[1]);
    MSG_WriteDeltaKey(msg, key, fromHorMove, toHorMove,
                      MSG_USERCMD_HORIZONTAL_MOVE_BITS);

    key ^= to->commandTime;
    MSG_WriteDeltaKeyShort(msg, key, from->angles[2], to->angles[2]);
    MSG_WriteDeltaKey(msg, key, from->buttons >> 1, to->buttons >> 1,
                      MSG_USERCMD_BUTTON_HIGH_BITS);
    MSG_WriteDeltaKeyByte(msg, key, from->wbuttons, to->wbuttons);
    MSG_WriteDeltaKey(msg, key, fromVertMove, toVertMove,
                      MSG_USERCMD_VERTICAL_MOVE_BITS);
    MSG_WriteDeltaKey(msg, key, from->weapon, to->weapon,
                      MSG_USERCMD_WEAPON_BITS);
}

/* Source: CoDUOMP.exe 0x0044a770..0x0044aa55.
 * Name and signature: exact same-module Mac symbol MSG_ReadDeltaUsercmdKey.
 * The destination begins as an exact copy of the base command, after which
 * only fields selected by the keyed control bits are replaced. */
void MSG_ReadDeltaUsercmdKey(msg_t *message, uint32_t key,
                             const usercmd_t *from, usercmd_t *to)
{
    memcpy(to, from, sizeof(*to));

    if (MSG_ReadBit(message))
        to->commandTime = from->commandTime + MSG_ReadByte(message);
    else
        to->commandTime = MSG_ReadLong(message);

    if (MSG_ReadKey(message, key, MSG_USERCMD_CONTROL_BITS) == qfalse)
        return;

    to->buttons &= (uint8_t)~MSG_USERCMD_FIRE_BUTTON;
    if (MSG_ReadKey(message, key, MSG_USERCMD_CONTROL_BITS) == qfalse) {
        key ^= (uint32_t)to->commandTime;
        to->buttons |= (uint8_t)MSG_ReadKey(
            message, key, MSG_USERCMD_CONTROL_BITS);
        to->angles[0] = (unsigned short)MSG_ReadDeltaKeyShort(
            message, key, from->angles[0]);
        to->angles[1] = (unsigned short)MSG_ReadDeltaKeyShort(
            message, key, from->angles[1]);
        MSG_HorMoveTo(
            (uint32_t)MSG_ReadDeltaKey(
                message, key, (int32_t)MSG_HorMoveFrom(
                    from->forwardmove, from->rightmove),
                MSG_USERCMD_HORIZONTAL_MOVE_BITS),
            &to->forwardmove, &to->rightmove);
        return;
    }

    to->buttons |= (uint8_t)MSG_ReadKey(
        message, key, MSG_USERCMD_CONTROL_BITS);
    to->angles[0] = (unsigned short)MSG_ReadDeltaKeyShort(
        message, key, from->angles[0]);
    to->angles[1] = (unsigned short)MSG_ReadDeltaKeyShort(
        message, key, from->angles[1]);
    MSG_HorMoveTo(
        (uint32_t)MSG_ReadDeltaKey(
            message, key, (int32_t)MSG_HorMoveFrom(
                from->forwardmove, from->rightmove),
            MSG_USERCMD_HORIZONTAL_MOVE_BITS),
        &to->forwardmove, &to->rightmove);

    key ^= (uint32_t)to->commandTime;
    to->angles[2] = (unsigned short)MSG_ReadDeltaKeyShort(
        message, key, from->angles[2]);
    to->buttons &= MSG_USERCMD_FIRE_BUTTON;
    to->buttons |= (uint8_t)(MSG_ReadDeltaKey(message, key, from->buttons >> MSG_USERCMD_CONTROL_BITS,
                                              MSG_USERCMD_BUTTON_HIGH_BITS) << MSG_USERCMD_CONTROL_BITS);
    to->wbuttons = (uint8_t)MSG_ReadDeltaKeyByte(
        message, key, from->wbuttons);
    MSG_VertMoveTo(
        (uint32_t)MSG_ReadDeltaKey(
            message, key,
            (int32_t)MSG_VertMoveFrom(from->upmove),
            MSG_USERCMD_VERTICAL_MOVE_BITS),
        &to->upmove);
    to->weapon = (uint8_t)MSG_ReadDeltaKey(
        message, key, from->weapon, MSG_USERCMD_WEAPON_BITS);
}

/* Source: CoDUOMP.exe 0x0044aa60..0x0044abe7.
 * Name and descriptor role: exact same-module Mac symbol MSG_WriteDeltaField;
 * the Windows loads prove the descriptor's offset and bit-mode members. */
void MSG_WriteDeltaField(msg_t *message, const void *from, const void *to,
                         const netField_t *field)
{
    const int32_t *fromF;
    const int32_t *toF;
    float fullFloat;
    int32_t trunc;
    int32_t bits;
    int32_t partialBits;
    int32_t value;

    fromF = (const int32_t *)((const uint8_t *)from + field->offset);
    toF = (const int32_t *)((const uint8_t *)to + field->offset);

    if (*fromF == *toF) {
        MSG_WriteBit0(message);
        return;
    }

    MSG_WriteBit1(message);
    if (field->bits == MSG_DELTA_DEFAULT_FLOAT_BITS) {
        fullFloat = *(const float *)toF;
        trunc = (int32_t)fullFloat;

        if (fullFloat == 0.0f) {
            MSG_WriteBit0(message);
            return;
        }

        MSG_WriteBit1(message);
        if (trunc == fullFloat && trunc + MSG_DELTA_SMALL_INT_BIAS >= 0 &&
            trunc + MSG_DELTA_SMALL_INT_BIAS < MSG_DELTA_SMALL_INT_RANGE) {
            MSG_WriteBit0(message);
            MSG_WriteBits(message, trunc + MSG_DELTA_SMALL_INT_BIAS, MSG_DELTA_SMALL_INT_LOW_BITS);
            MSG_WriteByte(message, (trunc + MSG_DELTA_SMALL_INT_BIAS) >> MSG_DELTA_SMALL_INT_LOW_BITS);
        } else {
            MSG_WriteBit1(message);
            MSG_WriteLong(message, *toF);
        }
        return;
    }

    if (field->bits == MSG_DELTA_ANGLE16_BITS) {
        if (!*toF) {
            MSG_WriteBit0(message);
            return;
        }

        MSG_WriteBit1(message);
        MSG_WriteAngle16(message, *(const float *)toF);
        return;
    }

    if (!*toF) {
        MSG_WriteBit0(message);
        return;
    }

    MSG_WriteBit1(message);
    value = *toF;
    bits = field->bits > 0 ? field->bits : -field->bits;
    partialBits = bits & MSG_DELTA_BYTE_BIT_MASK;
    if (partialBits) {
        MSG_WriteBits(message, value, partialBits);
        bits -= partialBits;
        value >>= partialBits;
    }
    while (bits) {
        MSG_WriteByte(message, value);
        value >>= MSG_DELTA_BYTE_BITS;
        bits -= MSG_DELTA_BYTE_BITS;
    }
}

/* Source: CoDUOMP.exe 0x0044abf0..0x0044accc.
 * Name and signature: exact same-module Mac symbol
 * MSG_WriteDeltaFields. */
void MSG_WriteDeltaFields(msg_t *message, const void *from, const void *to,
                          qboolean force, int32_t count,
                          const netField_t *fields)
{
    int32_t fieldIndex;

    /* The changed-field scan branches straight to the encoder; the unchanged
     * path writes its bit and returns. This shape gives retail's inlined
     * layout in MSG_WriteDeltaPlayerstate (0x0044c3e5..0x0044c49c). */
    if (!force) {
        for (fieldIndex = 0; fieldIndex < count; ++fieldIndex) {
            if (*(const int32_t *)((const uint8_t *)from + fields[fieldIndex].offset) !=
                *(const int32_t *)((const uint8_t *)to + fields[fieldIndex].offset))
                goto changed;
        }
        MSG_WriteBit0(message);
        return;
    }

changed:
    MSG_WriteBit1(message);
    for (fieldIndex = 0; fieldIndex < count; ++fieldIndex)
        MSG_WriteDeltaField(message, from, to, &fields[fieldIndex]);
}

/* Source: CoDUOMP.exe 0x0044acd0..0x0044aefa.
 * Name and signature: exact same-module Mac symbol MSG_WriteDeltaStruct;
 * Windows call sites prove the descriptor and callback argument ordering. */
void MSG_WriteDeltaStruct(msg_t *message, const void *from, const void *to,
                          qboolean force, int32_t count, int32_t numberBits,
                          const netField_t *fields,
                          msg_delta_extra_writer_t extraWriter,
                          qboolean writeForceBit)
{
    int32_t recordNumber;
    int32_t fieldIndex;
    int32_t lastChanged;
    const netField_t *field;

    if (to == NULL) {
        if (cl_shownet != NULL &&
            (cl_shownet->integer >= MSG_SHOWNET_DELTA_STRUCT ||
             cl_shownet->integer == MSG_SHOWNET_ALL)) {
            memcpy(&recordNumber, from, sizeof(recordNumber));
            Com_Printf("W|%3i: #%-3i remove\n", message->cursize,
                       recordNumber);
        }
        if (writeForceBit != qfalse)
            MSG_WriteBit1(message);
        memcpy(&recordNumber, from, sizeof(recordNumber));
        MSG_WriteBits(message, recordNumber, numberBits);
        if (extraWriter != NULL)
            extraWriter(message, NULL);
        MSG_WriteBit1(message);
        return;
    }

    lastChanged = 0;
    for (fieldIndex = 0; fieldIndex < count; ++fieldIndex) {
        int32_t oldValue;
        int32_t newValue;

        memcpy(&oldValue, (const uint8_t *)from + fields[fieldIndex].offset,
               sizeof(oldValue));
        memcpy(&newValue, (const uint8_t *)to + fields[fieldIndex].offset,
               sizeof(newValue));
        if (oldValue != newValue)
            lastChanged = fieldIndex + 1;
    }

    if (lastChanged == 0) {
        if (force == qfalse)
            return;

        if (writeForceBit != qfalse)
            MSG_WriteBit1(message);
        memcpy(&recordNumber, to, sizeof(recordNumber));
        MSG_WriteBits(message, recordNumber, numberBits);
        if (extraWriter != NULL)
            extraWriter(message, to);
        MSG_WriteBit0(message);
        MSG_WriteBit0(message);
        return;
    }

    if (writeForceBit != qfalse)
        MSG_WriteBit1(message);
    memcpy(&recordNumber, to, sizeof(recordNumber));
    MSG_WriteBits(message, recordNumber, numberBits);
    if (extraWriter != NULL)
        extraWriter(message, to);
    MSG_WriteBit0(message);
    MSG_WriteBit1(message);
    MSG_WriteByte(message, lastChanged);
    for (fieldIndex = 0, field = fields; fieldIndex < lastChanged; fieldIndex++, field++)
        MSG_WriteDeltaField(message, from, to, field);
}

/* Source: CoDUOMP.exe 0x0044af00..0x0044af4f.
 * Evidence: repaired executable-gap record. Exact same-module Mac symbol
 * MSG_WriteDeltaEntity_ChangedCallback. The extra bit selects the vehicle
 * entity netfield table on the corresponding reader path. The goto layout is
 * retail's block order: the two inlined MSG_WriteBit0 copies share their
 * overflow and body tails as at 0x0044af12/0x0044af2b only when the NULL copy
 * follows the MSG_WriteBit1 tail call and the non-vehicle copy ends the
 * function; if/else chains, switch and early-return forms merge or swap them. */
void MSG_WriteDeltaEntity_ChangedCallback(msg_t *message,
                                          const void *entityState)
{
    if (!entityState)
        goto nullState;
    if (((const entityState_t *)entityState)->eType != ET_VEHICLE)
        goto defaultFields;
    MSG_WriteBit1(message);
    return;

nullState:
    MSG_WriteBit0(message);
    return;

defaultFields:
    MSG_WriteBit0(message);
}

/* Source: CoDUOMP.exe 0x0044af50..0x0044afb8.
 * Name and signature: exact same-module Mac symbol MSG_WriteDeltaEntity. */
void MSG_WriteDeltaEntity(msg_t *message, const entityState_t *from,
                          const entityState_t *to, qboolean force)
{
    if (to) {
        if (to->eType != ET_VEHICLE) {
            MSG_WriteDeltaStruct(message, from, to, force,
                                 MSG_ENTITY_NETFIELD_COUNT,
                                 MSG_ENTITY_NUMBER_BITS,
                                 msg_defaultEntityNetFields,
                                 MSG_WriteDeltaEntity_ChangedCallback, qfalse);
        } else {
            MSG_WriteDeltaStruct(message, from, to, force,
                                 MSG_ENTITY_NETFIELD_COUNT,
                                 MSG_ENTITY_NUMBER_BITS,
                                 msg_vehicleEntityNetFields,
                                 MSG_WriteDeltaEntity_ChangedCallback, qfalse);
        }
    } else {
        MSG_WriteDeltaStruct(message, from, to, force,
                             MSG_ENTITY_NETFIELD_COUNT,
                             MSG_ENTITY_NUMBER_BITS,
                             msg_defaultEntityNetFields,
                             MSG_WriteDeltaEntity_ChangedCallback, qfalse);
    }
}

/* Source: CoDUOMP.exe 0x0044afc0..0x0044afdb.
 * Evidence: repaired executable-gap record. Name and signature: exact
 * same-module Mac symbol MSG_WriteDeltaArchivedEntity. */
void MSG_WriteDeltaArchivedEntity(msg_t *message,
                                  const archivedEntity_t *from,
                                  const archivedEntity_t *to,
                                  qboolean force)
{
    MSG_WriteDeltaStruct(message, from, to, force,
                         MSG_ARCHIVED_ENTITY_NETFIELD_COUNT,
                         MSG_ENTITY_NUMBER_BITS,
                         msg_archivedEntityNetFields, NULL, qfalse);
}

/* Source: CoDUOMP.exe 0x0044afe0..0x0044b02d.
 * Name and signature: exact same-module Mac symbol MSG_WriteDeltaClient. The
 * MSVC stack-cookie epilogue is compiler support, not maintained source. */
void MSG_WriteDeltaClient(msg_t *message, const clientState_t *from,
                          const clientState_t *to, qboolean force)
{
    clientState_t nullClient;

    if (from == NULL) {
        from = &nullClient;
        memset(&nullClient, 0, sizeof(nullClient));
    }

    MSG_WriteDeltaStruct(message, from, to, force,
                         MSG_CLIENT_NETFIELD_COUNT,
                         MSG_CLIENT_NUMBER_BITS,
                         msg_clientNetFields, NULL, qtrue);
}

/* Source: CoDUOMP.exe 0x0044b030..0x0044b1df.
 * Name and signature: exact same-module Mac symbol MSG_ReadDeltaField. */
void MSG_ReadDeltaField(msg_t *message, const void *from, void *to,
                        const netField_t *field, qboolean print)
{
    const int32_t *fromF;
    int32_t *toF;
    int32_t trunc;
    int32_t bits;
    int32_t partialBits;
    int32_t bit;
    int32_t value;

    fromF = (const int32_t *)((const uint8_t *)from + field->offset);
    toF = (int32_t *)((uint8_t *)to + field->offset);

    if (!MSG_ReadBit(message)) {
        *toF = *fromF;
        return;
    }

    if (field->bits == MSG_DELTA_DEFAULT_FLOAT_BITS) {
        if (!MSG_ReadBit(message)) {
            *toF = 0;
            return;
        }
        if (!MSG_ReadBit(message)) {
            /* coduo_lnxded 0x08081ff5..0x08082015: add the shifted byte,
             * then remove the bias. */
            trunc = MSG_ReadBits(message, MSG_DELTA_SMALL_INT_LOW_BITS);
            trunc += MSG_ReadByte(message) << MSG_DELTA_SMALL_INT_LOW_BITS;
            trunc -= MSG_DELTA_SMALL_INT_BIAS;
            *(float *)toF = trunc;
            if (print)
                Com_Printf("%s:%i ", field->name, trunc);
        } else {
            *toF = MSG_ReadLong(message);
            if (print)
                Com_Printf("%s:%f ", field->name, *(float *)toF);
        }
        return;
    }

    if (field->bits == MSG_DELTA_ANGLE16_BITS) {
        if (!MSG_ReadBit(message))
            *toF = 0;
        else
            *(float *)toF = MSG_ReadAngle16(message);
        return;
    }

    if (!MSG_ReadBit(message)) {
        *toF = 0;
        return;
    }

    /* Retail negates a temporary and copies it (0x0044b16e..0x0044b177). */
    bits = field->bits >= 0 ? field->bits : -field->bits;
    partialBits = bits & MSG_DELTA_BYTE_BIT_MASK;
    if (partialBits)
        value = MSG_ReadBits(message, partialBits);
    else
        value = 0;
    for (bit = partialBits; bit < bits; bit += MSG_DELTA_BYTE_BITS)
        value |= MSG_ReadByte(message) << bit;
    *toF = value;
    if (print)
        Com_Printf("%s:%i ", field->name, value);
}

/* Source: CoDUOMP.exe 0x0044b1e0..0x0044b276.
 * Evidence: repaired executable-gap record. Name and signature: exact
 * same-module Mac symbol MSG_ReadDeltaFields. */
void MSG_ReadDeltaFields(msg_t *message, const void *from, void *to,
                         int32_t count,
                         const netField_t *fields)
{
    int32_t fieldIndex;
    if (MSG_ReadBit(message) != 0) {
        int32_t fieldIndex;
        for (fieldIndex = 0; fieldIndex < count; ++fieldIndex) {
            MSG_ReadDeltaField(message, from, to, &fields[fieldIndex],
                               qfalse);
        }
        return;
    }

    for (fieldIndex = 0; fieldIndex < count; ++fieldIndex) {
        memcpy((uint8_t *)to + fields[fieldIndex].offset,
               (const uint8_t *)from + fields[fieldIndex].offset,
               sizeof(int32_t));
    }
}

/* Source: CoDUOMP.exe 0x0044b280..0x0044b41c.
 * Name and signature: exact same-module Mac symbol MSG_ReadDeltaStruct. */
qboolean MSG_ReadDeltaStruct(msg_t *message, const void *from, void *to,
                             int32_t number, int32_t count,
                             const netField_t *fields)
{
    int32_t fieldIndex;
    int32_t lastChanged;
    qboolean print;
    const netField_t *field;

    if (MSG_ReadBit(message) != 0) {
        if (cl_shownet != NULL &&
            (cl_shownet->integer >= MSG_SHOWNET_DELTA_STRUCT ||
             cl_shownet->integer == MSG_SHOWNET_ALL)) {
            Com_Printf("%3i: #%-3i remove\n", message->readcount, number);
        }
        return qtrue;
    }

    if (MSG_ReadBit(message) == 0) {
        memcpy(to, from,
               (size_t)count * sizeof(int32_t) + sizeof(int32_t));
        return qfalse;
    }

    lastChanged = MSG_ReadByte(message);
    if (lastChanged > count)
        lastChanged = count;

    if (cl_shownet != NULL &&
        (cl_shownet->integer >= MSG_SHOWNET_DELTA_STRUCT ||
         cl_shownet->integer == MSG_SHOWNET_ALL)) {
        print = qtrue;
        Com_Printf("%3i: #%-3i ", message->readcount, *(int32_t *)to);
    } else {
        print = qfalse;
    }

    *(int32_t *)to = number;
    for (fieldIndex = 0, field = fields; fieldIndex < lastChanged; fieldIndex++, field++) {
        MSG_ReadDeltaField(message, from, to, field, print);
    }
    for (fieldIndex = lastChanged, field = &fields[lastChanged]; fieldIndex < count; fieldIndex++, field++) {
        *(int32_t *)((uint8_t *)to + field->offset) = *(const int32_t *)((const uint8_t *)from + field->offset);
    }
    return qfalse;
}

/* Source: CoDUOMP.exe 0x0044b420..0x0044b493.
 * Name and signature: exact same-module Mac symbol MSG_ReadDeltaEntity. */
qboolean MSG_ReadDeltaEntity(msg_t *message, const entityState_t *from,
                             entityState_t *to, int32_t number)
{
    if (MSG_ReadBit(message)) {
        return MSG_ReadDeltaStruct(message, from, to, number,
                                   MSG_ENTITY_NETFIELD_COUNT,
                                   msg_vehicleEntityNetFields);
    }
    return MSG_ReadDeltaStruct(message, from, to, number,
                               MSG_ENTITY_NETFIELD_COUNT,
                               msg_defaultEntityNetFields);
}

/* Source: CoDUOMP.exe 0x0044b4a0..0x0044b4b8.
 * Evidence: repaired executable-gap record. Name and signature: exact
 * same-module Mac symbol MSG_ReadDeltaArchivedEntity. */
qboolean MSG_ReadDeltaArchivedEntity(msg_t *message,
                                     const archivedEntity_t *from,
                                     archivedEntity_t *to,
                                     int32_t number)
{
    return MSG_ReadDeltaStruct(message, from, to, number,
                               MSG_ARCHIVED_ENTITY_NETFIELD_COUNT,
                               msg_archivedEntityNetFields);
}

/* Source: CoDUOMP.exe 0x0044b4c0..0x0044b504.
 * Name and signature: exact same-module Mac symbol MSG_ReadDeltaClient. The
 * MSVC stack-cookie epilogue is compiler support, not maintained source. */
qboolean MSG_ReadDeltaClient(msg_t *message, const clientState_t *from,
                             clientState_t *to, int32_t clientNum)
{
    clientState_t nullClient;

    if (from == NULL) {
        from = &nullClient;
        memset(&nullClient, 0, sizeof(nullClient));
    }

    return MSG_ReadDeltaStruct(message, from, to, clientNum,
                               MSG_CLIENT_NETFIELD_COUNT,
                               msg_clientNetFields);
}

/* Source: CoDUOMP.exe 0x0044b510..0x0044b686.
 * Name and signature: exact same-module Mac symbol MSG_WriteDeltaHudElems. */
void MSG_WriteDeltaHudElems(msg_t *message, const hudElem_t *from,
                            const hudElem_t *to, int32_t maxHudElems)
{
    int32_t hudElemCount = 0;
    int32_t elemIndex;

    while (hudElemCount < maxHudElems &&
           to[hudElemCount].type != HE_TYPE_NONE) {
        ++hudElemCount;
    }
    MSG_WriteBits(message, hudElemCount, MSG_HUD_ELEM_COUNT_BITS);

    /* Quake 3 netfield walk: the scan advances index and descriptor pointer
     * together (0x0044b562); the encoder indexes the table, which keeps the
     * element pointers in their own frame slots (0x0044b629..0x0044b661). */
    for (elemIndex = 0; elemIndex < hudElemCount; ++elemIndex) {
        int32_t lastChanged = 0;
        int32_t fieldIndex;
        const netField_t *field;

        for (fieldIndex = 0, field = msg_hudElemNetFields;
             fieldIndex < sizeof(msg_hudElemNetFields) / sizeof(msg_hudElemNetFields[0]); fieldIndex++, field++) {
            if (*(const int32_t *)((const uint8_t *)&from[elemIndex] + field->offset) !=
                *(const int32_t *)((const uint8_t *)&to[elemIndex] + field->offset))
                lastChanged = fieldIndex;
        }

        MSG_WriteBits(message, lastChanged, MSG_HUD_ELEM_LAST_FIELD_BITS);
        for (fieldIndex = 0; fieldIndex <= lastChanged; fieldIndex++)
            MSG_WriteDeltaField(message, &from[elemIndex], &to[elemIndex], &msg_hudElemNetFields[fieldIndex]);
    }
}

/* Source: CoDUOMP.exe 0x0044b690..0x0044b7a9.
 * Name and signature: exact same-module Mac symbol MSG_ReadDeltaHudElems. */
void MSG_ReadDeltaHudElems(msg_t *message, const hudElem_t *from,
                           hudElem_t *to, int32_t maxHudElems)
{
    const int32_t hudElemCount =
        MSG_ReadBits(message, MSG_HUD_ELEM_COUNT_BITS);
    int32_t elemIndex;

    for (elemIndex = 0; elemIndex < hudElemCount; ++elemIndex) {
        const int32_t lastChanged =
            MSG_ReadBits(message, MSG_HUD_ELEM_LAST_FIELD_BITS);
        int32_t fieldIndex;

        /* The copy loop continues from the read loop's index (0x0044b6ee,
         * 0x0044b728). */
        for (fieldIndex = 0; fieldIndex <= lastChanged; fieldIndex++)
            MSG_ReadDeltaField(message, &from[elemIndex], &to[elemIndex], &msg_hudElemNetFields[fieldIndex], qfalse);
        /* Retail 0x0044b726 compares the index unsigned (JAE): the bound is
         * the table's element count. */
        for (; fieldIndex < sizeof(msg_hudElemNetFields) / sizeof(msg_hudElemNetFields[0]); fieldIndex++)
            *(int32_t *)((uint8_t *)&to[elemIndex] + msg_hudElemNetFields[fieldIndex].offset) =
                *(const int32_t *)((const uint8_t *)&from[elemIndex] + msg_hudElemNetFields[fieldIndex].offset);
    }

    memset(&to[hudElemCount], 0,
           (size_t)(maxHudElems - hudElemCount) * sizeof(*to));
}

/* Source: CoDUOMP.exe 0x0044b7b0..0x0044c5b1.
 * Name and signature: exact same-module Mac symbol MSG_WriteDeltaPlayerstate. */
void MSG_WriteDeltaPlayerstate(msg_t *message, const playerState_t *from,
                               const playerState_t *to)
{
    /* coduo_lnxded 0x08082826: Quake 3 field walk; stat, ammo and clip
     * masks are built per group and the stat writes are one statement per
     * bit (retail 0x0044b7b0). */
    int32_t i;
    int32_t j;
    int32_t lc;
    playerState_t dummy;
    int32_t statsbits;
    int32_t ammobits[MSG_PLAYERSTATE_AMMO_GROUP_COUNT];
    int32_t clipbits;
    int32_t numFields;
    const netField_t *field;
    const int32_t *fromF;
    const int32_t *toF;
    float fullFloat;
    int32_t trunc;
    int32_t value;
    int32_t numBits;
    int32_t partialBits;

    if (from == NULL) {
        from = &dummy;
        memset(&dummy, 0, sizeof(dummy));
    }

    numFields = MSG_PLAYERSTATE_NETFIELD_COUNT;
    lc = 0;
    for (i = 0, field = msg_playerStateNetFields; i < numFields; i++, field++) {
        fromF = (const int32_t *)((const uint8_t *)from + field->offset);
        toF = (const int32_t *)((const uint8_t *)to + field->offset);
        if (*fromF != *toF)
            lc = i + 1;
    }
    MSG_WriteByte(message, lc);

    for (i = 0, field = msg_playerStateNetFields; i < lc; i++, field++) {
        fromF = (const int32_t *)((const uint8_t *)from + field->offset);
        toF = (const int32_t *)((const uint8_t *)to + field->offset);

        if (*fromF == *toF) {
            MSG_WriteBit0(message);
            continue;
        }

        MSG_WriteBit1(message);
        if (field->bits == MSG_DELTA_DEFAULT_FLOAT_BITS) {
            fullFloat = *(const float *)toF;
            trunc = (int32_t)fullFloat;
            if (trunc == fullFloat && trunc + MSG_DELTA_SMALL_INT_BIAS >= 0 &&
                trunc + MSG_DELTA_SMALL_INT_BIAS < MSG_DELTA_SMALL_INT_RANGE) {
                MSG_WriteBit0(message);
                trunc += MSG_DELTA_SMALL_INT_BIAS;
                MSG_WriteBits(message, trunc, MSG_DELTA_SMALL_INT_LOW_BITS);
                MSG_WriteByte(message, trunc >> MSG_DELTA_SMALL_INT_LOW_BITS);
            } else {
                MSG_WriteBit1(message);
                MSG_WriteLong(message, *toF);
            }
        } else if (field->bits == MSG_DELTA_ANGLE16_BITS) {
            if (!*toF) {
                MSG_WriteBit0(message);
            } else {
                MSG_WriteBit1(message);
                fullFloat = *(const float *)toF;
                MSG_WriteAngle16(message, fullFloat);
            }
        } else {
            value = *toF;
            numBits = field->bits > 0 ? field->bits : -field->bits;
            partialBits = numBits & MSG_DELTA_BYTE_BIT_MASK;
            if (partialBits) {
                MSG_WriteBits(message, value, partialBits);
                numBits -= partialBits;
                value >>= partialBits;
            }
            while (numBits) {
                MSG_WriteByte(message, value);
                value >>= MSG_DELTA_BYTE_BITS;
                numBits -= MSG_DELTA_BYTE_BITS;
            }
        }
    }

    statsbits = 0;
    for (i = 0; i < PLAYERSTATE_STAT_COUNT; i++) {
        if (to->stats[i] != from->stats[i])
            statsbits |= 1 << i;
    }
    if (statsbits) {
        MSG_WriteBit1(message);
        MSG_WriteBits(message, statsbits, MSG_PLAYERSTATE_STAT_BITS);
        if (statsbits & 1)
            MSG_WriteShort(message, to->stats[0]);
        if (statsbits & 2)
            MSG_WriteShort(message, to->stats[1]);
        if (statsbits & 4)
            MSG_WriteShort(message, to->stats[2]);
        if (statsbits & 8)
            MSG_WriteBits(message, to->stats[3], MSG_PLAYERSTATE_STAT_COMPACT_BITS);
        if (statsbits & 16)
            MSG_WriteShort(message, to->stats[4]);
        if (statsbits & 32)
            MSG_WriteByte(message, to->stats[5]);
    } else {
        MSG_WriteBit0(message);
    }

    for (j = 0; j < MSG_PLAYERSTATE_AMMO_GROUP_COUNT; j++) {
        ammobits[j] = 0;
        for (i = 0; i < MSG_PLAYERSTATE_AMMO_GROUP_SIZE; i++) {
            if (to->ammo[j * MSG_PLAYERSTATE_AMMO_GROUP_SIZE + i] != from->ammo[j * MSG_PLAYERSTATE_AMMO_GROUP_SIZE + i])
                ammobits[j] |= 1 << i;
        }
    }
    if (ammobits[0] || ammobits[1] || ammobits[2] || ammobits[3]) {
        MSG_WriteBit1(message);
        for (j = 0; j < MSG_PLAYERSTATE_AMMO_GROUP_COUNT; j++) {
            if (ammobits[j]) {
                MSG_WriteBit1(message);
                MSG_WriteShort(message, ammobits[j]);
                for (i = 0; i < MSG_PLAYERSTATE_AMMO_GROUP_SIZE; i++) {
                    if (ammobits[j] & (1 << i))
                        MSG_WriteShort(message, to->ammo[j * MSG_PLAYERSTATE_AMMO_GROUP_SIZE + i]);
                }
            } else {
                MSG_WriteBit0(message);
            }
        }
    } else {
        MSG_WriteBit0(message);
    }

    for (j = 0; j < MSG_PLAYERSTATE_AMMO_GROUP_COUNT; j++) {
        clipbits = 0;
        for (i = 0; i < MSG_PLAYERSTATE_AMMO_GROUP_SIZE; i++) {
            if (to->clips[j * MSG_PLAYERSTATE_AMMO_GROUP_SIZE + i] != from->clips[j * MSG_PLAYERSTATE_AMMO_GROUP_SIZE + i])
                clipbits |= 1 << i;
        }
        if (clipbits) {
            MSG_WriteBit1(message);
            MSG_WriteShort(message, clipbits);
            for (i = 0; i < MSG_PLAYERSTATE_AMMO_GROUP_SIZE; i++) {
                if (clipbits & (1 << i))
                    MSG_WriteShort(message, to->clips[j * MSG_PLAYERSTATE_AMMO_GROUP_SIZE + i]);
            }
        } else {
            MSG_WriteBit0(message);
        }
    }

    if (!memcmp(from->objectives, to->objectives, sizeof(from->objectives))) {
        MSG_WriteBit0(message);
    } else {
        MSG_WriteBit1(message);
        for (i = 0; i < PLAYERSTATE_OBJECTIVE_COUNT; i++) {
            MSG_WriteBits(message, to->objectives[i].state, MSG_OBJECTIVE_STATE_BITS);
            MSG_WriteDeltaFields(message, &from->objectives[i], &to->objectives[i], qfalse,
                                 MSG_OBJECTIVE_NETFIELD_COUNT, msg_objectiveNetFields);
        }
    }

    if (!memcmp(from->hudCurrent, to->hudCurrent, sizeof(from->hudCurrent) + sizeof(from->hudArchival))) {
        MSG_WriteBit0(message);
    } else {
        MSG_WriteBit1(message);
        MSG_WriteDeltaHudElems(message, from->hudArchival, to->hudArchival, PLAYERSTATE_HUD_ELEM_COUNT);
        MSG_WriteDeltaHudElems(message, from->hudCurrent, to->hudCurrent, PLAYERSTATE_HUD_ELEM_COUNT);
    }
}

/* Source: CoDUOMP.exe 0x0044c5c0..0x0044cf71.
 * Name and signature: exact same-module Mac symbol MSG_ReadDeltaPlayerstate. */
void MSG_ReadDeltaPlayerstate(msg_t *message, const playerState_t *from,
                              playerState_t *to)
{
    /* coduo_lnxded 0x080830ed: Quake 3 field walk with the unchanged tail
     * copied after the decoded prefix (retail 0x0044c899..0x0044c8cf), and
     * the stat bits tested one statement at a time (0x0044c93b..0x0044ca2c). */
    int32_t i;
    int32_t j;
    qboolean print;
    int32_t lc;
    int32_t bits;
    const netField_t *field;
    int32_t numFields;
    const int32_t *fromF;
    int32_t *toF;
    int32_t trunc;
    int32_t partialBits;
    int32_t value;
    playerState_t dummy;

    if (from == NULL) {
        from = &dummy;
        memset(&dummy, 0, sizeof(dummy));
    }
    memcpy(to, from, sizeof(*to));

    if (cl_shownet != NULL &&
        (cl_shownet->integer >= MSG_SHOWNET_DELTA_STRUCT ||
         cl_shownet->integer == MSG_SHOWNET_PLAYERSTATE)) {
        print = qtrue;
        Com_Printf("%3i: playerstate ", message->readcount);
    } else {
        print = qfalse;
    }

    numFields = MSG_PLAYERSTATE_NETFIELD_COUNT;
    lc = MSG_ReadByte(message);

    for (i = 0, field = msg_playerStateNetFields; i < lc; i++, field++) {
        fromF = (const int32_t *)((const uint8_t *)from + field->offset);
        toF = (int32_t *)((uint8_t *)to + field->offset);

        if (!MSG_ReadBit(message)) {
            *toF = *fromF;
        } else if (field->bits == MSG_DELTA_DEFAULT_FLOAT_BITS) {
            if (!MSG_ReadBit(message)) {
                trunc = MSG_ReadBits(message, MSG_DELTA_SMALL_INT_LOW_BITS);
                trunc += MSG_ReadByte(message) << MSG_DELTA_SMALL_INT_LOW_BITS;
                trunc -= MSG_DELTA_SMALL_INT_BIAS;
                *(float *)toF = trunc;
                if (print)
                    Com_Printf("%s:%i ", field->name, trunc);
            } else {
                *toF = MSG_ReadLong(message);
                if (print)
                    Com_Printf("%s:%f ", field->name, *(float *)toF);
            }
        } else if (field->bits == MSG_DELTA_ANGLE16_BITS) {
            if (!MSG_ReadBit(message))
                *toF = 0;
            else
                *(float *)toF = MSG_ReadAngle16(message);
        } else {
            bits = field->bits >= 0 ? field->bits : -field->bits;
            partialBits = bits & MSG_DELTA_BYTE_BIT_MASK;
            if (partialBits)
                value = MSG_ReadBits(message, partialBits);
            else
                value = 0;
            for (j = partialBits; j < bits; j += MSG_DELTA_BYTE_BITS)
                value |= MSG_ReadByte(message) << j;
            *toF = value;
            if (print)
                Com_Printf("%s:%i ", field->name, value);
        }
    }
    for (i = lc, field = &msg_playerStateNetFields[lc]; i < numFields; i++, field++) {
        fromF = (const int32_t *)((const uint8_t *)from + field->offset);
        toF = (int32_t *)((uint8_t *)to + field->offset);
        *toF = *fromF;
    }

    if (MSG_ReadBit(message)) {
        if (cl_shownet != NULL && cl_shownet->integer == MSG_SHOWNET_VERBOSE)
            Com_Printf("%s ", "PS_STATS");
        bits = MSG_ReadBits(message, MSG_PLAYERSTATE_STAT_BITS);
        if (bits & 1)
            to->stats[0] = MSG_ReadShort(message);
        if (bits & 2)
            to->stats[1] = MSG_ReadShort(message);
        if (bits & 4)
            to->stats[2] = MSG_ReadShort(message);
        if (bits & 8)
            to->stats[3] = MSG_ReadBits(message, MSG_PLAYERSTATE_STAT_COMPACT_BITS);
        if (bits & 16)
            to->stats[4] = MSG_ReadShort(message);
        if (bits & 32)
            to->stats[5] = MSG_ReadByte(message);
    }

    if (MSG_ReadBit(message)) {
        for (i = 0; i < MSG_PLAYERSTATE_AMMO_GROUP_COUNT; i++) {
            if (MSG_ReadBit(message)) {
                if (cl_shownet != NULL && cl_shownet->integer == MSG_SHOWNET_VERBOSE)
                    Com_Printf("%s ", "PS_AMMO");
                bits = MSG_ReadShort(message);
                for (j = 0; j < MSG_PLAYERSTATE_AMMO_GROUP_SIZE; j++) {
                    if (bits & (1 << j))
                        to->ammo[i * MSG_PLAYERSTATE_AMMO_GROUP_SIZE + j] = MSG_ReadShort(message);
                }
            }
        }
    }

    for (i = 0; i < MSG_PLAYERSTATE_AMMO_GROUP_COUNT; i++) {
        if (MSG_ReadBit(message)) {
            if (cl_shownet != NULL && cl_shownet->integer == MSG_SHOWNET_VERBOSE)
                Com_Printf("%s ", "PS_AMMOCLIP");
            bits = MSG_ReadShort(message);
            for (j = 0; j < MSG_PLAYERSTATE_AMMO_GROUP_SIZE; j++) {
                if (bits & (1 << j))
                    to->clips[i * MSG_PLAYERSTATE_AMMO_GROUP_SIZE + j] = MSG_ReadShort(message);
            }
        }
    }

    if (MSG_ReadBit(message)) {
        for (i = 0; i < PLAYERSTATE_OBJECTIVE_COUNT; i++) {
            to->objectives[i].state = (objectiveState_t)MSG_ReadBits(message, MSG_OBJECTIVE_STATE_BITS);
            MSG_ReadDeltaFields(message, &from->objectives[i], &to->objectives[i],
                                MSG_OBJECTIVE_NETFIELD_COUNT, msg_objectiveNetFields);
        }
    }

    if (MSG_ReadBit(message)) {
        MSG_ReadDeltaHudElems(message, from->hudArchival, to->hudArchival,
                              PLAYERSTATE_HUD_ELEM_COUNT);
        MSG_ReadDeltaHudElems(message, from->hudCurrent, to->hudCurrent,
                              PLAYERSTATE_HUD_ELEM_COUNT);
    }
}
#endif
