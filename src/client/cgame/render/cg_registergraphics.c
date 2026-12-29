// Source: uo_cgame_mp_x86.dll 0x3002ba50..0x3002c988
//
// CG_RegisterGraphics — cgame render/effect media precache for a map load.
// It is the classic id-Tech/CoD cgame CG_RegisterGraphics, proven
// by the registered asset strings ("lagometer", "hintActivate", "hudStanceStand",
// "levelshots/%s.tga", "menu/art/unknownmap", the " - textures"/" - models"/" - items"/
// " - inline models"/" - server models"/" - game media done" CG_LoadingString markers)
// and by the call graph (CG_RegisterItems, CG_RegisterImpactEffects, CG_LoadShellShockCvars).
//
// ABI: __cdecl, no args, no return; /GS-protected (cookie at [ESP+0xa0] after the
// first push, checked by __security_check_cookie 0x30061639).
//
// INLINING: every constant CG_LoadingString call (0x3002a4e0) and the three
// trap_R_RegisterShaderNoMip calls (0x3003dda0, each with its
// CG_DrawInformation(qfalse) loading-screen pump, 0x3002bddf/0x3002c003/0x3002c237)
// are inlined by LTCG; retail shows their bodies at each site.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

#include <string.h>

/* Q3 CG_RegisterGraphics config-string bounds: the loops compare
 * `index - CS_x` against these counts (0x3002c748, 0x3002c7a5, 0x3002c812). */
#define MAX_MODELS CS_MODELS_COUNT
#define MAX_EFFECTS CS_EFFECTS_COUNT
#define MAX_SHELLSHOCKS CS_SHELLSHOCKS_COUNT
#define NUM_HUD_NUMBER_SHADERS 11 /* '0'..'9' and '-' */

void CG_RegisterGraphics(void)
{
    int i;

    Com_Printf("^5---------- Fx System Initialization ---------\n");
    trap_FX_InitSystem();
    Com_Printf("^5----- Fx System Initialization Complete -----\n");

    CG_LoadingString(" - textures");

    for (i = 0; i < NUM_HUD_NUMBER_SHADERS; i++) {
        cgs.media.numberShaders[i] = trap_R_RegisterShader(cg_numberShaderNames[i], R_IMAGE_TRACK_HUD);
    }

    /* Destination slots follow the retail stores (each store lags one call
     * behind its registration); several mechanical cgMedia_t labels in
     * globals.h predate this pairing. */
    cgs.media.netShader = trap_R_RegisterShader("gfx/2d/net.tga", R_IMAGE_TRACK_HUD);
    cgs.media.lagometerShader = trap_R_RegisterShader("lagometer", R_IMAGE_TRACK_HUD);
    cgs.media.connectionShader = trap_R_RegisterShader("headiconDisconnected", R_IMAGE_TRACK_HUD);
    cgs.media.youInKillCamIcon = trap_R_RegisterShader("headiconYouInKillCam", R_IMAGE_TRACK_HUD);

    /* Precache only: these handles are not stored (0x3002bb3b..0x3002bbc2). */
    trap_R_RegisterShader("killIconMelee", R_IMAGE_TRACK_HUD);
    trap_R_RegisterShader("killIconSuicide", R_IMAGE_TRACK_HUD);
    trap_R_RegisterShader("killIconFalling", R_IMAGE_TRACK_HUD);
    trap_R_RegisterShader("killIconCrush", R_IMAGE_TRACK_HUD);
    trap_R_RegisterShader("killIconCrushTank", R_IMAGE_TRACK_HUD);
    trap_R_RegisterShader("killIconCrushJeep", R_IMAGE_TRACK_HUD);
    trap_R_RegisterShader("killIconDrown", R_IMAGE_TRACK_HUD);
    trap_R_RegisterShader("killIconSlime", R_IMAGE_TRACK_HUD);
    trap_R_RegisterShader("killIconDied", R_IMAGE_TRACK_HUD);
    trap_R_RegisterShader("killIconHeadShot", R_IMAGE_TRACK_HUD);
    trap_R_RegisterShader("gfx/icons/hud@bino_owned", R_IMAGE_TRACK_HUD);
    trap_R_RegisterShader("gfx/icons/hud@artillery", R_IMAGE_TRACK_HUD);

    cgs.media.tracerShader = trap_R_RegisterShader("gfx/misc/tracer", R_IMAGE_TRACK_EFFECT);
    cgs.media.selectShader = trap_R_RegisterShader("gfx/2d/select", R_IMAGE_TRACK_HUD);
    cgs.media.usableHintShaders[CURSOR_HINT_ACTIVATE] = trap_R_RegisterShader("hintActivate", R_IMAGE_TRACK_HUD);
    cgs.media.usableHintShaders[CURSOR_HINT_NOACTIVATE] = trap_R_RegisterShader("hintNoActivate", R_IMAGE_TRACK_HUD);
    cgs.media.usableHintShaders[CURSOR_HINT_DOOR] = trap_R_RegisterShader("hintDoor", R_IMAGE_TRACK_HUD);
    cgs.media.usableHintShaders[CURSOR_HINT_DOOR_LOCKED] = trap_R_RegisterShader("hintNoDoor", R_IMAGE_TRACK_HUD);
    cgs.media.usableHintShaders[CURSOR_HINT_MG42] = trap_R_RegisterShader("hintMg42", R_IMAGE_TRACK_HUD);
    cgs.media.usableHintShaders[CURSOR_HINT_LMG] = trap_R_RegisterShader("hintLMGMount", R_IMAGE_TRACK_HUD);
    cgs.media.usableHintShaders[CURSOR_HINT_HEALTH] = trap_R_RegisterShader("hintHealth", R_IMAGE_TRACK_HUD);
    cgs.media.usableHintShaders[CURSOR_HINT_LADDER] = trap_R_RegisterShader("hintLadder", R_IMAGE_TRACK_HUD);
    cgs.media.weaponHudIcons[0] = trap_R_RegisterShader("hintFriendly", R_IMAGE_TRACK_HUD);

    cgs.media.stanceHudShaders[0] = trap_R_RegisterShader("hudStanceStand", R_IMAGE_TRACK_HUD);
    cgs.media.stanceHudShaders[1] = trap_R_RegisterShader("hudStanceCrouch", R_IMAGE_TRACK_HUD);
    cgs.media.stanceHudShaders[2] = trap_R_RegisterShader("hudStanceProne", R_IMAGE_TRACK_HUD);
    cgs.media.stanceHudShaders[3] = trap_R_RegisterShader("hudStanceSprint", R_IMAGE_TRACK_HUD);
    cgs.media.stanceHudShaders[4] = trap_R_RegisterShader("hudStanceFlash", R_IMAGE_TRACK_HUD);
    cgs.media.stanceHudShaders[5] = trap_R_RegisterShader("hudFatigueStand", R_IMAGE_TRACK_HUD);
    cgs.media.stanceHudShaders[6] = trap_R_RegisterShader("hudFatigueCrouch", R_IMAGE_TRACK_HUD);
    cgs.media.stanceHudShaders[7] = trap_R_RegisterShader("hudFatigueProne", R_IMAGE_TRACK_HUD);
    cgs.media.stanceHudShaders[8] = trap_R_RegisterShader("hudFatigueSprint", R_IMAGE_TRACK_HUD);
    cgs.media.hudObjectiveReserved = 0;
    cgs.media.objectiveShaders[0] = trap_R_RegisterShader("hudObjective", R_IMAGE_TRACK_HUD);
    cgs.media.objectiveShaders[1] = trap_R_RegisterShader("hudObjectiveUp", R_IMAGE_TRACK_HUD);
    cgs.media.objectiveShaders[2] = trap_R_RegisterShader("hudObjectiveDown", R_IMAGE_TRACK_HUD);
    cgs.media.compassFriendlyShaders[0] = trap_R_RegisterShader("gfx/hud/hud@objective_friendly.tga", R_IMAGE_TRACK_HUD);
    cgs.media.compassFriendlyShaders[1] = trap_R_RegisterShader("gfx/hud/hud@objective_friendly_chat.tga", R_IMAGE_TRACK_HUD);
    cgs.media.compassTankShaders[0] = trap_R_RegisterShader("gfx/hud/hud@objective_tank.tga", R_IMAGE_TRACK_HUD);
    cgs.media.compassTankShaders[1] = trap_R_RegisterShader("gfx/hud/hud@objective_jeep.dds", R_IMAGE_TRACK_HUD);
    cgs.media.compassTankShaders[2] = trap_R_RegisterShader("gfx/hud/hud@objective_flak_88.dds", R_IMAGE_TRACK_HUD);
    cgs.media.hitDirectionShader = trap_R_RegisterShader("hudHitDirection", R_IMAGE_TRACK_HUD);

    cgs.media.checkboxClear = trap_R_RegisterShaderNoMip("ui/assets/checkbox_clear", R_IMAGE_TRACK_HUD);
    cgs.media.checkboxChecked = trap_R_RegisterShaderNoMip("ui/assets/checkbox_checked", R_IMAGE_TRACK_HUD);
    cgs.media.checkboxFail = trap_R_RegisterShaderNoMip("ui/assets/checkbox_fail", R_IMAGE_TRACK_HUD);

    cgs.media.backTileShader = trap_R_RegisterShader("gfx/2d/backtile", R_IMAGE_TRACK_HUD);
    cgs.media.hudNoWeaponIcon = trap_R_RegisterShader("hudNoWeaponIcon", R_IMAGE_TRACK_HUD);
    cgs.media.flareShader = trap_R_RegisterShader("flareShader", R_IMAGE_TRACK_EFFECT);
    cgs.media.hudColorBar = trap_R_RegisterShader("hudColorBar", R_IMAGE_TRACK_HUD);
    cgs.media.hudAlliedIcon = trap_R_RegisterShader("hudAlliedIcon", R_IMAGE_TRACK_HUD);
    cgs.media.hudAxisIcon = trap_R_RegisterShader("hudAxisIcon", R_IMAGE_TRACK_HUD);
    cgs.media.headiconAxisFlag = trap_R_RegisterShader("gfx/hud/headicon@axis_flag", R_IMAGE_TRACK_HUD);
    cgs.media.headiconAlliesFlag = trap_R_RegisterShader("gfx/hud/headicon@allies_flag", R_IMAGE_TRACK_HUD);

    CG_LoadingString(" - models");

    cgs.media.voiceChatIcon = trap_R_RegisterShader("headiconVoiceChat", R_IMAGE_TRACK_UI);
    cgs.media.balloonShader = trap_R_RegisterShader("headiconTalkBalloon", R_IMAGE_TRACK_UI);
    cgs.media.railCoreShader = trap_R_RegisterShader("railCore", R_IMAGE_TRACK_DEBUG);

    CG_RegisterScoreboardGraphics();

    memset(cg_items, 0, sizeof(cg_items));
    memset(cg_weapons, 0, sizeof(cg_weapons));

    CG_LoadingString(" - items");
    CG_RegisterItems();

    /* 0x3002c5df pushes "wake" (0x30077f90) for the 0x3044bba4 slot. */
    cgs.media.shadowMarkShader = trap_R_RegisterShader("markShadow", R_IMAGE_TRACK_EFFECT);
    cgs.media.wakeMarkShader = trap_R_RegisterShader("wake", R_IMAGE_TRACK_EFFECT);

    CG_LoadingString(" - inline models");

    cgs.numInlineModels = trap_CM_NumInlineModels();
    for (i = 1; i < cgs.numInlineModels; i++) {
        char name[10];
        vec3_t mins, maxs;
        int j;

        Com_sprintf(name, sizeof(name), "*%i", i);
        cgs.inlineDrawModel[i] = trap_R_RegisterModel(name, R_IMAGE_TRACK_MODEL);
        trap_R_ModelBounds(cgs.inlineDrawModel[i], mins, maxs);
        for (j = 0; j < 3; j++) {
            cgs.inlineModelMidpoints[i][j] = mins[j] + 0.5 * (maxs[j] - mins[j]);
        }
    }

    CG_LoadingString(" - server models");
    for (i = 1; i < MAX_MODELS; i++) {
        const char *modelName;

        modelName = CG_ConfigString(CS_MODELS + i);
        if (!modelName[0]) {
            break;
        }
        cgs.gameModels[i] = trap_R_RegisterModel(modelName, R_IMAGE_TRACK_MODEL);
    }

    for (i = 1; i < MAX_EFFECTS; i++) {
        const char *effectName;

        effectName = CG_ConfigString(CS_EFFECTS + i);
        if (!effectName[0]) {
            break;
        }
        cgs.effectDefs[i] = trap_FX_RegisterEffect(effectName);
    }

    for (i = 1; i < MAX_SHELLSHOCKS; i++) {
        const char *shockName;

        shockName = CG_ConfigString(CS_SHELLSHOCKS + i);
        if (!shockName[0]) {
            break;
        }
        if (!CG_LoadShellShockCvars(shockName)) {
            CG_Error("couldn't register shell shock '%s' -- see console\n", shockName);
        }
        CG_SetShellShockParmsFromCvars(&cgs.shellshocks[i]);
    }

    CG_RegisterImpactEffects();

    /* Apparent original-source duplicates: the snow tank-tread and snow
     * jeep-wheel effects are each registered twice from one .rdata string
     * (0x30077e68 at 0x3002c880/0x3002c895, 0x30077dc4 at
     * 0x3002c901/0x3002c916). */
    cgs.media.fleshImpactEffect = trap_FX_RegisterEffect("fx/impacts/flesh_hit_noblood.efx");
    cgs.media.vehicleTreadEffects[VEH_TREAD_EFFECT_TANK_SAND] = trap_FX_RegisterEffect("fx/map_mp/mp_tanktread_sand.efx");
    cgs.media.vehicleTreadEffects[VEH_TREAD_EFFECT_TANK_GRASS] = trap_FX_RegisterEffect("fx/map_mp/mp_tanktread_grass.efx");
    cgs.media.vehicleTreadEffects[VEH_TREAD_EFFECT_TANK_DIRT] = trap_FX_RegisterEffect("fx/map_mp/mp_tanktread_dirt.efx");
    cgs.media.vehicleTreadEffects[VEH_TREAD_EFFECT_TANK_ROCK] = trap_FX_RegisterEffect("fx/map_mp/mp_tanktread_rock.efx");
    cgs.media.vehicleTreadEffects[VEH_TREAD_EFFECT_TANK_SNOW] = trap_FX_RegisterEffect("fx/map_mp/mp_tanktread_snow.efx");
    cgs.media.vehicleTreadEffects[VEH_TREAD_EFFECT_TANK_SNOW_ALT] = trap_FX_RegisterEffect("fx/map_mp/mp_tanktread_snow.efx");
    cgs.media.vehicleTreadEffects[VEH_TREAD_EFFECT_JEEP_SAND] = trap_FX_RegisterEffect("fx/map_mp/mp_jeepwheel_sand.efx");
    cgs.media.vehicleTreadEffects[VEH_TREAD_EFFECT_JEEP_GRASS] = trap_FX_RegisterEffect("fx/map_mp/mp_jeepwheel_grass.efx");
    cgs.media.vehicleTreadEffects[VEH_TREAD_EFFECT_JEEP_DIRT] = trap_FX_RegisterEffect("fx/map_mp/mp_jeepwheel_dirt.efx");
    cgs.media.vehicleTreadEffects[VEH_TREAD_EFFECT_JEEP_ROCK] = trap_FX_RegisterEffect("fx/map_mp/mp_jeepwheel_rock.efx");
    cgs.media.vehicleTreadEffects[VEH_TREAD_EFFECT_JEEP_SNOW] = trap_FX_RegisterEffect("fx/map_mp/mp_jeepwheel_snow.efx");
    cgs.media.vehicleTreadEffects[VEH_TREAD_EFFECT_JEEP_SNOW_ALT] = trap_FX_RegisterEffect("fx/map_mp/mp_jeepwheel_snow.efx");

    CG_LoadingString(" - game media done");
}
