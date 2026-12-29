#include "../module/ui_functions.h"

#define UI_FEEDER_TEAMS 0.0f
#define UI_FEEDER_ACTIVE_MAPS 1.0f
#define UI_FEEDER_ACTIVE_MAPS_ALT 4.0f

enum {
    UI_SHADER_UNREGISTERED = -1
};

// Source: uo_ui_mp_x86.dll 0x4000f060..0x4000f136
// Exact same-module PPC symbol: UI_FeederItemImage.
qhandle_t UI_FeederItemImage(float feeder, int32_t index)
{
    if (feeder == UI_FEEDER_TEAMS) {
        if (index >= 0 && index < uiInfo.characterCount) {
            if (uiInfo.characterList[index].headImage == UI_SHADER_UNREGISTERED) {
                uiInfo.characterList[index].headImage = trap_R_RegisterShaderNoMip(uiInfo.characterList[index].imageName, R_IMAGE_TRACK_UI);
            }
            return uiInfo.characterList[index].headImage;
        }
    } else if (feeder == UI_FEEDER_ACTIVE_MAPS_ALT || feeder == UI_FEEDER_ACTIVE_MAPS) {
        int actual;

        UI_SelectedMap(index, &actual);
        index = actual;
        if (index >= 0 && index < uiInfo.mapCount) {
            if (uiInfo.mapList[index].imageShader == UI_SHADER_UNREGISTERED) {
                uiInfo.mapList[index].imageShader = trap_R_RegisterShaderNoMip(uiInfo.mapList[index].imageName, R_IMAGE_TRACK_UI);
            }
            return uiInfo.mapList[index].imageShader;
        }
    }
    return 0;
}
