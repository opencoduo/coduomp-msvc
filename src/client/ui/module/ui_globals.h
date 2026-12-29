#ifndef CODUO_UI_GLOBALS_H
#define CODUO_UI_GLOBALS_H

#include "compat/coduo_layout.h"
#include <stddef.h>
#include <stdint.h>

#include "qcommon/com_parse.h"
#include "qcommon/qcommon_limits.h"
#include "qcommon/q_renderer_types.h"
#include "qcommon/q_key_types.h"
#include "qcommon/q_shared_types.h"
#include "qcommon/server_browser_types.h"
#include "client/menu/ui_display_context_types.h"
#include "client/menu/ui_memory.h"
#include "ui_memory_config.h"
#include "client/menu/ui_menu_globals.h"
#include "client/menu/ui_menu_types.h"
#include "client/menu/ui_parse.h"
#include "reference_static_assert.h"

/* Source: uo_ui_mp_x86.dll 0x401c46b0 (.data/.bss).
 * Read directly by vmMain command 8. */
extern int32_t ui_activeMenu;

enum {
    UI_MAX_GAMETYPES = 32,
    /* Retail UI_LoadArenas (0x81f0) stops at 128 maps. */
    UI_MAX_MAPS = 128
};


enum { UI_MAX_MOVIES = 256 };

enum {
    /* Retail ui_arenaInfos (0x55ed0..0x55fd0) holds 64 pointers;
     * UI_LoadArenasFromFile (0x80e0) passes 64 - count. */
    UI_MAX_ARENA_INFOS = 64
};


/* The common rectDef_t/windowDef_t/menuDef_t record family is shared by both
 * client DLLs through ui_menu_types.h. */

REFERENCE_STATIC_ASSERT(ui_globals_h_45, offsetof(windowDef_t, name) == 0x20); /* "original windowDef_t name offset is 32 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_47, offsetof(windowDef_t, group) == 0x28); /* "original windowDef_t group offset is 40 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_49, offsetof(windowDef_t, cinematicName) == 0x2c); /* "original windowDef_t cinematic-name offset is 44 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_51, offsetof(windowDef_t, cinematic) == 0x30); /* "original windowDef_t cinematic offset is 48 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_53, offsetof(windowDef_t, style) == 0x34); /* "original windowDef_t style offset is 52 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_55, offsetof(windowDef_t, border) == 0x38); /* "original windowDef_t border offset is 56 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_57, offsetof(windowDef_t, ownerDraw) == 0x3c); /* "original windowDef_t owner-draw offset is 60 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_59, offsetof(windowDef_t, ownerDrawFlags) == 0x40); /* "original windowDef_t owner-draw flags offset is 64 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_61, offsetof(windowDef_t, borderSize) == 0x44); /* "original windowDef_t border-size offset is 68 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_63, offsetof(windowDef_t, flags) == 0x48); /* "original windowDef_t flags offset is 72 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_65, offsetof(windowDef_t, nextTime) == 0x70); /* "original windowDef_t next-time offset is 112 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_67, offsetof(windowDef_t, rectEffects) == 0x4c); /* "original windowDef_t target rectangle offset is 76 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_69, offsetof(windowDef_t, rectEffects2) == 0x5c); /* "original windowDef_t transition-step rectangle offset is 92 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_71, offsetof(windowDef_t, offsetTime) == 0x6c); /* "original windowDef_t effect interval offset is 108 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_73, offsetof(windowDef_t, foreColor) == 0x74); /* "original windowDef_t foreground-color offset is 116 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_75, offsetof(windowDef_t, backColor) == 0x84); /* "original windowDef_t background-color offset is 132 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_77, offsetof(windowDef_t, borderColor) == 0x94); /* "original windowDef_t border-color offset is 148 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_79, offsetof(windowDef_t, outlineColor) == 0xa4); /* "original windowDef_t outline-color offset is 164 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_81, offsetof(windowDef_t, background) == 0xb4); /* "original windowDef_t background handle offset is 180 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_83, sizeof(windowDef_t) == 184); /* "original windowDef_t size is 184 bytes" */

/* The complete item/type-data and capture-state families are shared with
 * cgame through ui_menu_types.h and ui_menu_globals.h. */

REFERENCE_STATIC_ASSERT(ui_globals_h_89, offsetof(itemDef_t, textRect) == 0xb8); /* "original itemDef_t text rectangle offset is 184 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_91, offsetof(itemDef_t, textRect.w) == 0xc0); /* "original itemDef_t text rectangle width offset is 192 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_93, offsetof(itemDef_t, textRect.h) == 0xc4); /* "original itemDef_t text rectangle height offset is 196 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_95, offsetof(itemDef_t, type) == 0xc8); /* "original itemDef_t type offset is 200 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_97, offsetof(itemDef_t, typeValidated) == 0xcc); /* "original itemDef_t validated-type offset is 204 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_99, offsetof(itemDef_t, alignment) == 0xd0); /* "original itemDef_t owner-draw alignment offset is 208 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_101, offsetof(itemDef_t, font) == 0xd4); /* "original itemDef_t font offset is 212 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_103, offsetof(itemDef_t, textalignment) == 0xd8); /* "original itemDef_t text-alignment offset is 216 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_105, offsetof(itemDef_t, textalignx) == 0xdc); /* "original itemDef_t text-alignment X offset is 220 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_107, offsetof(itemDef_t, textaligny) == 0xe0); /* "original itemDef_t text-alignment Y offset is 224 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_109, offsetof(itemDef_t, textscale) == 0xe4); /* "original itemDef_t text-scale offset is 228 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_111, offsetof(itemDef_t, textStyle) == 0xe8); /* "original itemDef_t text-style offset is 232 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_113, offsetof(itemDef_t, text) == 0xec); /* "original itemDef_t text offset is 236 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_115, offsetof(itemDef_t, parent) == 0xf0); /* "original itemDef_t parent offset is 240 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_117, offsetof(itemDef_t, asset) == 0xf4); /* "original itemDef_t asset handle offset is 244 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_119, offsetof(itemDef_t, mouseEnterText) == 0xf8); /* "original itemDef_t mouse-enter-text script offset is 248 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_121, offsetof(itemDef_t, mouseExitText) == 0xfc); /* "original itemDef_t mouse-exit-text script offset is 252 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_123, offsetof(itemDef_t, mouseEnter) == 0x100); /* "original itemDef_t mouse-enter script offset is 256 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_125, offsetof(itemDef_t, mouseExit) == 0x104); /* "original itemDef_t mouse-exit script offset is 260 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_127, offsetof(itemDef_t, action) == 0x108); /* "original itemDef_t action script offset is 264 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_129, offsetof(itemDef_t, accept) == 0x10c); /* "original itemDef_t accept script offset is 268 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_131, offsetof(itemDef_t, onFocus) == 0x110); /* "original itemDef_t focus script offset is 272 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_133, offsetof(itemDef_t, leaveFocus) == 0x114); /* "original itemDef_t leave-focus script offset is 276 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_135, offsetof(itemDef_t, cvar) == 0x118); /* "original itemDef_t cvar offset is 280 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_137, offsetof(itemDef_t, cvarTest) == 0x11c); /* "original itemDef_t cvar-test offset is 284 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_139, offsetof(itemDef_t, enableCvar) == 0x120); /* "original itemDef_t enable-cvar script offset is 288 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_141, offsetof(itemDef_t, cvarFlags) == 0x124); /* "original itemDef_t cvar flags offset is 292 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_143, offsetof(itemDef_t, focusSound) == 0x128); /* "original itemDef_t focus-sound offset is 296 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_145, offsetof(itemDef_t, numColors) == 0x12c); /* "original itemDef_t color-range count offset is 300 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_147, offsetof(itemDef_t, colorRanges) == 0x130); /* "original itemDef_t color-range array offset is 304 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_149, offsetof(itemDef_t, colorRangeType) == 0x248); /* "original itemDef_t color-range type offset is 584 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_151, offsetof(itemDef_t, special) == 0x24c); /* "original itemDef_t feeder/special offset is 588 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_153, offsetof(itemDef_t, cursorPos) == 0x250); /* "original itemDef_t cursor offset is 592 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_155, offsetof(itemDef_t, typeData) == 0x254); /* "original itemDef_t type-data offset is 596 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_157, offsetof(itemDef_t, loadMode) == 0x258); /* "original itemDef_t load-mode offset is 600 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_159, sizeof(itemDef_t) == 604); /* "original itemDef_t size is 604 bytes" */

REFERENCE_STATIC_ASSERT(ui_globals_h_162, offsetof(menuDef_t, window.rect) == 0x00); /* "original menuDef_t rectangle offset is 0" */
REFERENCE_STATIC_ASSERT(ui_globals_h_164, offsetof(menuDef_t, window.name) == 0x20); /* "original menuDef_t name offset is 32 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_166, offsetof(menuDef_t, font) == 0xb8); /* "original menuDef_t font offset is 184 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_168, offsetof(menuDef_t, fullScreen) == 0xbc); /* "original menuDef_t fullscreen offset is 188 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_170, offsetof(menuDef_t, cursorItem) == 0xc8); /* "original menuDef_t cursor-item offset is 200 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_172, offsetof(menuDef_t, itemCount) == 0xc0); /* "original menuDef_t item-count offset is 192 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_174, offsetof(menuDef_t, fontIndex) == 0xc4); /* "original menuDef_t font-index offset is 196 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_176, offsetof(menuDef_t, fadeCycle) == 0xcc); /* "original menuDef_t fade-cycle offset is 204 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_178, offsetof(menuDef_t, onOpen) == 0xdc); /* "original menuDef_t onOpen offset is 220 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_180, offsetof(menuDef_t, onClose) == 0xe0); /* "original menuDef_t onClose offset is 224 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_182, offsetof(menuDef_t, onESC) == 0xe4); /* "original menuDef_t onESC offset is 228 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_184, offsetof(menuDef_t, onKey) == 0xe8); /* "original menuDef_t key-script array offset is 232 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_186, CODUO_ARRAY_OFFSET(menuDef_t, onKey, 255) == 0x4e4); /* "original menuDef_t any-key script offset is 1252 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_188, offsetof(menuDef_t, soundName) == 0x4e8); /* "original menuDef_t sound-loop offset is 1256 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_190, offsetof(menuDef_t, loadMode) == 0x4ec); /* "original menuDef_t load-mode offset is 1260 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_192, offsetof(menuDef_t, focusColor) == 0x4f0); /* "original menuDef_t focus-color offset is 1264 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_194, offsetof(menuDef_t, disableColor) == 0x500); /* "original menuDef_t disable-color offset is 1280 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_196, offsetof(menuDef_t, items) == 0x510); /* "original menuDef_t item-pointer array offset is 1296 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_198, sizeof(menuDef_t) == 2064); /* "original menuDef_t stride is 2064 bytes" */

typedef struct {
    const char *gameType;
    const char *displayName;
} uiGameTypeInfo_t;

enum {
    UI_MAX_TEAMS = 64
};

/* Q3 characterInfo, reduced to the four words UO keeps. */
typedef struct {
    const char *name;
    const char *imageName;
    qhandle_t headImage;
    qboolean female;
} characterInfo;

enum {
    MAX_HEADS = 64,
    MAX_ALIASES = 64,
    TEAM_MEMBERS = 5
};

typedef struct {
    const char *name;
    const char *ai;
    const char *action;
} aliasInfo;

typedef struct {
    const char *teamName;
    const char *imageName;
    const char *teamMembers[TEAM_MEMBERS];
    qhandle_t teamIcon;
    qhandle_t teamIcon_Metal;
    qhandle_t teamIcon_Name;
    int cinematic;
} teamInfo;

typedef struct {
    const char *displayName;
    const char *mapName;
    const char *imageName;
    /* Names and ordering inherited unchanged from Q3 mapInfo. */
    const char *opponentName;
    int32_t teamMembers;
    int32_t typeBits;
    int32_t cinematic;
    int32_t timeToBeat[UI_MAX_GAMETYPES];
    qhandle_t imageShader;
    qboolean active;
} uiMapInfo_t;

REFERENCE_STATIC_ASSERT(ui_globals_h_231, sizeof(uiGameTypeInfo_t) == 8); /* "original uiGameTypeInfo_t stride is 8 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_233, sizeof(characterInfo) == 16); /* "original characterInfo stride is 16 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_aliasinfo, sizeof(aliasInfo) == 12); /* "original aliasInfo stride is 12 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_teaminfo, sizeof(teamInfo) == 44); /* "original teamInfo stride is 44 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_235, sizeof(uiMapInfo_t) == 164); /* "original uiMapInfo_t stride is 164 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_237, offsetof(uiMapInfo_t, imageName) == 0x08); /* "original map image-name offset is 8 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_239, offsetof(uiMapInfo_t, opponentName) == 0x0c); /* "original map opponent-name offset is 12 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_241, offsetof(uiMapInfo_t, teamMembers) == 0x10); /* "original map team-members offset is 16 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_243, offsetof(uiMapInfo_t, typeBits) == 0x14); /* "original map gametype-bit offset is 20 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_245, offsetof(uiMapInfo_t, cinematic) == 0x18); /* "original map cinematic offset is 24 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_247, offsetof(uiMapInfo_t, imageShader) == 0x9c); /* "original map image shader offset is 156 bytes" */
REFERENCE_STATIC_ASSERT(ui_globals_h_249, offsetof(uiMapInfo_t, active) == 0xa0); /* "original map active flag offset is 160 bytes" */


enum {
    UI_MAX_DEMOS = 256
};


typedef struct uiServerFilter_s {
    const char *label;
    const char *gameName;
} uiServerFilter_t;

enum { UI_SERVER_FILTER_COUNT = 1 };

extern const uiServerFilter_t ui_serverFilters[UI_SERVER_FILTER_COUNT];
extern const char *ui_handicapLabels[21];


extern qboolean ui_bypassMouseInput;
extern int32_t activeFontIdx;



enum {
    UI_MAX_DISPLAY_SERVERS = 20000
};


enum {
    UI_MAX_PLAYER_NAMES = 64,
    UI_PLAYER_NAME_SIZE = 32
};

enum {
    UI_MAX_FOUND_PLAYER_SERVERS = 16,
    UI_FOUND_PLAYER_SERVER_TEXT_SIZE = 64,
    UI_MAX_TEAM_PLAYER_NAMES = 64,
    UI_SERVER_HARDWARE_SHADER_COUNT = 6
};

enum {
    UI_SERVER_STATUS_MAX_LINES = MAX_CLIENTS * 2,
    UI_SERVER_STATUS_TEXT_SIZE = 1024
};

typedef struct {
    const char *column[4];
} uiServerStatusLine_t;

typedef struct {
    char address[64];
    uiServerStatusLine_t lines[UI_SERVER_STATUS_MAX_LINES];
    char text[UI_SERVER_STATUS_TEXT_SIZE];
    char pings[MAX_CLIENTS * 3];
    int32_t numLines;
} uiServerStatusInfo_t;

typedef struct {
    char address[64];
    char name[64];
    int32_t startTime;
    /* Q3 pendingServer_t name and exact position. */
    int32_t serverNum;
    qboolean active;
} uiPendingServerStatus_t;

REFERENCE_STATIC_ASSERT(ui_globals_h_383, sizeof(uiServerStatusLine_t) == 16); /* "uiServerStatusLine_t target layout" */
REFERENCE_STATIC_ASSERT(ui_globals_h_385, offsetof(uiServerStatusInfo_t, lines) == 0x40); /* "uiServerStatusInfo_t lines target offset" */
REFERENCE_STATIC_ASSERT(ui_globals_h_387, offsetof(uiServerStatusInfo_t, text) == 0x840); /* "uiServerStatusInfo_t text target offset" */
REFERENCE_STATIC_ASSERT(ui_globals_h_389, offsetof(uiServerStatusInfo_t, pings) == 0xc40); /* "uiServerStatusInfo_t pings target offset" */
REFERENCE_STATIC_ASSERT(ui_globals_h_391, offsetof(uiServerStatusInfo_t, numLines) == 0xd00); /* "retail UI_GetServerStatusInfo 0xe050 line count at 0xd00" */
REFERENCE_STATIC_ASSERT(ui_globals_h_395, sizeof(uiServerStatusInfo_t) == 0xd04); /* "retail memset of 0x341 dwords" */
REFERENCE_STATIC_ASSERT(ui_globals_h_399, sizeof(uiPendingServerStatus_t) == 140); /* "uiPendingServerStatus_t target size" */
REFERENCE_STATIC_ASSERT(ui_globals_h_401, offsetof(uiPendingServerStatus_t, serverNum) == 0x84); /* "uiPendingServerStatus_t server-number target offset" */
REFERENCE_STATIC_ASSERT(ui_globals_h_403, offsetof(uiPendingServerStatus_t, active) == 0x88); /* "uiPendingServerStatus_t active target offset" */


extern int32_t ui_cachedServerInfoColumn;
extern int32_t ui_cachedServerInfoTime;

enum {
    UI_DOWNLOAD_ESTIMATE_SAMPLES = 80
};

extern int32_t ui_downloadEstimateIndex;
extern int32_t ui_downloadEstimates[UI_DOWNLOAD_ESTIMATE_SAMPLES];

enum {
    UI_MAX_MODS = 64
};

typedef struct {
    const char *directory;
    const char *description;
} uiModInfo_t;

enum {
    MAX_PINGREQUESTS = 16,
    MAX_ADDRESSLENGTH = 64
};

typedef struct {
    char adrstr[MAX_ADDRESSLENGTH];
    int start;
} pinglist_t;

/* Q3 serverStatus_t; UO adds serverCount after numDisplayServers. */
typedef struct serverStatus_s {
    pinglist_t pingList[MAX_PINGREQUESTS];
    int numqueriedservers;
    int currentping;
    int nextpingtime;
    int maxservers;
    int refreshtime;
    int numServers;
    int sortKey;
    int sortDir;
    int lastCount;
    qboolean refreshActive;
    int currentServer;
    int displayServers[UI_MAX_DISPLAY_SERVERS];
    int numDisplayServers;
    int serverCount;                    /* last LAN server count */
    int numPlayersOnServers;
    int nextDisplayRefresh;
    int nextSortTime;
    qhandle_t currentServerPreview;
    int currentServerCinematic;
    int motdLen;
    int motdWidth;
    int motdPaintX;
    int motdPaintX2;
    int motdOffset;
    int motdTime;
    char motd[MAX_STRING_CHARS];
} serverStatus_t;

typedef struct {
    int num;
    uiPendingServerStatus_t server[UI_MAX_FOUND_PLAYER_SERVERS];
} pendingServerStatus_t;

/* Source: uo_ui_mp_x86.dll 0x401fd3a0..0x40239c4f.  One object, as in Q3:
 * retail reloads fields after stores through pointers into it. */
typedef struct {
    displayContextDef_t uiDC;
    int newHighScoreTime;
    int newBestTime;
    int showPostGameTime;
    qboolean newHighScore;
    qboolean demoAvailable;
    qboolean soundHighScore;
    int characterCount;
    int botIndex;
    characterInfo characterList[MAX_HEADS];
    int aliasCount;
    aliasInfo aliasList[MAX_ALIASES];
    int teamCount;
    teamInfo teamList[UI_MAX_TEAMS];
    int numGameTypes;
    uiGameTypeInfo_t gameTypes[UI_MAX_GAMETYPES];
    int numJoinGameTypes;
    uiGameTypeInfo_t joinGameTypes[UI_MAX_GAMETYPES];
    int redBlue;
    int playerCount;
    int myTeamCount;
    int teamIndex;
    int playerRefresh;
    int playerIndex;
    int playerNumber;
    qboolean teamLeader;
    char playerNames[UI_MAX_PLAYER_NAMES][UI_PLAYER_NAME_SIZE];
    char teamNames[UI_MAX_TEAM_PLAYER_NAMES][UI_PLAYER_NAME_SIZE];
    int teamClientNums[UI_MAX_PLAYER_NAMES];
    int mapCount;
    uiMapInfo_t mapList[UI_MAX_MAPS];
    int field_25b34;
    uiModInfo_t modList[UI_MAX_MODS];
    int modCount;
    int modIndex;
    const char *demoList[UI_MAX_DEMOS];
    int demoCount;
    int demoIndex;
    const char *movieList[UI_MAX_MOVIES];
    int movieCount;
    int movieIndex;
    int previewMovie;
    qhandle_t serverHardwareShaders[UI_SERVER_HARDWARE_SHADER_COUNT];
    qhandle_t punkbusterShader;
    serverStatus_t serverStatus;
    char serverStatusAddress[MAX_ADDRESSLENGTH];
    uiServerStatusInfo_t serverStatusInfo;
    int nextServerStatusRefresh;
    pendingServerStatus_t pendingServerStatus;
    char findPlayerName[MAX_STRING_CHARS];
    char foundPlayerServerAddresses[UI_MAX_FOUND_PLAYER_SERVERS][MAX_ADDRESSLENGTH];
    char foundPlayerServerNames[UI_MAX_FOUND_PLAYER_SERVERS][MAX_ADDRESSLENGTH];
    int currentFoundPlayerServer;
    int numFoundPlayerServers;
    int nextFindPlayerRefresh;
    int currentCrosshair;
    const char *newHighScoreSound;
} uiInfo_t;

REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_1, offsetof(uiInfo_t, characterCount) == 0x1e3f8); /* "retail 0x4021b798" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_2, offsetof(uiInfo_t, aliasCount) == 0x1e800); /* "retail 0x4021bba0" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_3, offsetof(uiInfo_t, teamCount) == 0x1eb04); /* "retail 0x4021bea4" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_4, offsetof(uiInfo_t, numGameTypes) == 0x1f608); /* "retail 0x4021c9a8" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_5, offsetof(uiInfo_t, playerCount) == 0x1f814); /* "retail 0x4021cbb4" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_6, offsetof(uiInfo_t, mapCount) == 0x20930); /* "retail 0x4021dcd0" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_7, offsetof(uiInfo_t, modList) == 0x25b38); /* "retail 0x40222ed8" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_8, offsetof(uiInfo_t, previewMovie) == 0x26550); /* "retail 0x402238f0" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_9, offsetof(uiInfo_t, serverStatus.refreshtime) == 0x269c0); /* "retail 0x40223d60" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_10, offsetof(uiInfo_t, serverStatus.displayServers) == 0x269dc); /* "retail 0x40223d7c" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_11, offsetof(uiInfo_t, serverStatus.numDisplayServers) == 0x3a25c); /* "retail 0x402375fc" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_12, offsetof(uiInfo_t, serverStatus.motd) == 0x3a290); /* "retail 0x40237630" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_13, offsetof(uiInfo_t, serverStatusInfo) == 0x3a6d0); /* "retail 0x40237a70" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_14, offsetof(uiInfo_t, pendingServerStatus) == 0x3b3d8); /* "retail 0x40238778" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_15, offsetof(uiInfo_t, foundPlayerServerAddresses) == 0x3c09c); /* "retail 0x4023943c" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_16, offsetof(uiInfo_t, numFoundPlayerServers) == 0x3c8a0); /* "retail 0x40239c40" */
REFERENCE_STATIC_ASSERT(ui_globals_h_uiinfo_17, offsetof(uiInfo_t, newHighScoreSound) == 0x3c8ac); /* "retail 0x40239c4c" */

extern uiInfo_t uiInfo;


enum {
    UI_MAX_CVARS = 73
};

/* The ui_main cvars (Quake 3 vmCvar_t names; the cvar strings are in
 * ui_cvarTable). Retail's ui_main COMMON block orders them by a hash of the
 * names, and two names in one bucket keep first-declaration order, so these
 * declarations follow the table order (ui_server1..16 before the newer
 * script-menu and browser cvars). */
extern vmCvar_t ui_arenasFile;
extern vmCvar_t ui_allowVote;
extern vmCvar_t ui_allowVoteMapRestart;
extern vmCvar_t ui_allowVoteMapRotate;
extern vmCvar_t ui_allowVoteTypeMap;
extern vmCvar_t ui_allowVoteMap;
extern vmCvar_t ui_allowVoteGameType;
extern vmCvar_t ui_allowVoteKick;
extern vmCvar_t ui_allowVoteClientKick;
extern vmCvar_t ui_allowVoteTempBanUser;
extern vmCvar_t ui_allowVoteTempBanClient;
extern vmCvar_t ui_brass;
extern vmCvar_t ui_marks;
extern vmCvar_t ui_server1;
extern vmCvar_t ui_server2;
extern vmCvar_t ui_server3;
extern vmCvar_t ui_server4;
extern vmCvar_t ui_server5;
extern vmCvar_t ui_server6;
extern vmCvar_t ui_server7;
extern vmCvar_t ui_server8;
extern vmCvar_t ui_server9;
extern vmCvar_t ui_server10;
extern vmCvar_t ui_server11;
extern vmCvar_t ui_server12;
extern vmCvar_t ui_server13;
extern vmCvar_t ui_server14;
extern vmCvar_t ui_server15;
extern vmCvar_t ui_server16;
extern vmCvar_t ui_dedicated;
extern vmCvar_t ui_smallFont;
extern vmCvar_t ui_bigFont;
extern vmCvar_t ui_extraBigFont;
extern vmCvar_t ui_cdkeychecked;
extern vmCvar_t ui_selectedPlayer;
extern vmCvar_t ui_netSource;
extern vmCvar_t ui_menuFiles;
extern vmCvar_t ui_gameType;
extern vmCvar_t ui_joinGameType;
extern vmCvar_t ui_netGameType;
extern vmCvar_t ui_netGameTypeName;
extern vmCvar_t ui_newScriptMenu;
extern vmCvar_t ui_newScriptMenuIndex;
extern vmCvar_t ui_scriptMenu;
extern vmCvar_t ui_scriptMenuIndex;
extern vmCvar_t ui_scriptMenuAllowResponse;
extern vmCvar_t ui_waitingScriptMenu;
extern vmCvar_t ui_waitingScriptMenuIndex;
extern vmCvar_t ui_waitingScriptMenuNoMouse;
extern vmCvar_t ui_mapIndex;
extern vmCvar_t ui_currentMap;
extern vmCvar_t ui_currentNetMap;
extern vmCvar_t ui_browserMaster;
extern vmCvar_t ui_browserGameType;
extern vmCvar_t ui_browserSortKey;
extern vmCvar_t ui_browserShowFull;
extern vmCvar_t ui_browserShowEmpty;
extern vmCvar_t ui_browserShowPassword;
extern vmCvar_t ui_browserShowNoPassword;
extern vmCvar_t ui_browserShowPure;
extern vmCvar_t ui_browserShowDedicated;
extern vmCvar_t ui_browserShowJeeps;
extern vmCvar_t ui_browserShowTanks;
extern vmCvar_t ui_browserMod;
extern vmCvar_t ui_browserFriendlyfire;
extern vmCvar_t ui_browserKillcam;
extern vmCvar_t ui_browserShowPunkBuster;
extern vmCvar_t ui_serverStatusTimeOut;
extern vmCvar_t ui_cmd;
extern vmCvar_t ui_isSpectator;
extern vmCvar_t ui_hudAlpha;
extern vmCvar_t ui_languagewarnings;
extern vmCvar_t ui_languagewarningsaserrors;
extern vmCvar_t ui_serverFilterType;
extern vmCvar_t ui_new;

extern cvarTable_t ui_cvarTable[UI_MAX_CVARS];
extern int32_t ui_cvarCount;

#endif
