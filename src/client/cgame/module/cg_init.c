// Source: uo_cgame_mp_x86.dll 0x3002df30..0x3002e385

#include "../client_recovered.h"
#include "reference_client_crt.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/*
 * CG_Init is the cgame connection/map-load initializer. The assigned G_RunFrame
 * label is rejected: this body consumes the three CGVM_INIT values, clears the
 * cgs/cg/entity/weapon/item/animation state, obtains glconfig and gameState,
 * precaches map media, then builds the initial vote/timeout HUD strings. The
 * same-module PPC bank names this initialization entry CG_Init, and vmMain's
 * command-1 dispatch proves the call role independently of size.
 *
 * The original i386 ABI carries serverMessageNum in EDX and the remaining two
 * values on the stack. The portable recovered signature keeps their semantic
 * source order.
 */

/* Config strings CG_Init reads directly (Quake 3 roles: the server game
 * cg_version string checked against GAME_VERSION, and the level start time). */
enum {
    CS_GAME_VERSION = 2,
    CS_LEVEL_START_TIME = 14
};

#define GAME_VERSION "cod"

void CG_Init(int32_t serverMessageNum, int32_t serverCommandSequence,
             int32_t clientNum)
{
    const char *s;
    float r;

    memset(&cgs, 0, sizeof(cgs));
    memset(&cg, 0, sizeof(cg));
    memset(cg_entities, 0, sizeof(cg_entities));
    memset(cg_weapons, 0, sizeof(cg_weapons));
    memset(cg_items, 0, sizeof(cg_items));
    memset(&bgs, 0, sizeof(bgs));

    /* 0x3002df51: three dword stores of the REP STOSD zero in EAX. */
    memset(&bg, 0, sizeof(bg));

    bgs.soundAliasCallback = trap_Com_SoundAliasString;
    bgs.soundEventCallback = CG_PlayEntitySoundAliasByName;

    cg.clientNum = clientNum;
    cgs.processedSnapshotNum = serverMessageNum;
    cgs.serverCommandSequence = serverCommandSequence;

    cgs.media.whiteShader =
        trap_R_RegisterShader(cg_whiteMaterialName, R_IMAGE_TRACK_HUD);
    cgs.media.hudSoftLineShader =
        trap_R_RegisterShader("hudSoftLine", R_IMAGE_TRACK_HUD);
    cgs.media.hudSoftLineHShader =
        trap_R_RegisterShader("hudSoftLineH", R_IMAGE_TRACK_HUD);

    CG_RegisterCvars();
    CG_InitConsoleCommands();

    trap_GetGlconfig(&cgs.glconfig);
    cgs.screenXScale = cgs.glconfig.vidWidth * (1.0f / 640.0f);
    cgs.screenYScale = cgs.glconfig.vidHeight * (1.0f / 480.0f);

    trap_GetGameState(&cgs.gameState);

    /* 0x3002e104: the inline strcmp against the 4-byte literal is the
     * REPZ CMPSB (ESI = config string, EDI = "cod", ECX = 4). */
    s = CG_ConfigString(CS_GAME_VERSION);
    if (strcmp(s, GAME_VERSION)) {
        CG_Error("Client/Server game mismatch: %s/%s", GAME_VERSION, s);
    }

    s = CG_ConfigString(CS_LEVEL_START_TIME);
    cgs.levelStartTime = atoi(s);

    /* 0x3002e080..0x3002e09b: FMUL 1/32768, FADD ST,ST, FSUB 1. The scaled
     * value is a separate statement: one expression folds 1/32768*2. */
    r = (float)rand() / 32768.0f;
    cgs.initialRandomValue = r * 2.0f - 1.0f;

    CG_ParseServerinfo();
    CG_ParseWolfinfo();
    BG_SetupWeaponInfo();
    CGScr_LoadAnimTrees();

    CG_LoadingString("collision map");
    trap_CM_LoadMap(cgs.mapname);

    String_Init();

    CG_LoadingString("graphics");
    memset(&cg.refdef, 0, sizeof(cg.refdef));
    trap_R_ClearScene();

    CG_LoadingString(cgs.mapname);
    trap_R_LoadWorldMap(cgs.mapname);

    CG_LoadingString("sound aliases");
    trap_Com_LoadSoundAliases(cgs.mapname);

    CG_LoadingString("sounds");
    CG_RegisterSounds();

    CG_LoadingString("game media");
    CG_RegisterGraphics();

    CG_LoadingString("clients");
    CG_AssetCache();
    CG_LoadHudMenu();
    CG_InitFlameChunks();
    CG_InitLocalEntities();
    CG_InitMarkPolys();
    /* 0x3002e2eb clears the visible loading label before config-string assets
     * begin registering and pumping the screen. This is distinct from the full
     * empty-label CG_LoadingString operation that follows. */
    cg.infoScreenText[0] = '\0';
    CG_SetConfigValues();

    CG_LoadingString("");

    CG_NorthDirectionChanged();

    trap_R_FinishLoadingModels();
    trap_MSS_StopSounds(0);
    CG_StartAmbient();
    CG_InitVote();
    CG_InitMatchTimeout();
}
