// Source: uo_cgame_mp_x86.dll 0x3001acc0..0x3001af0e

#include "../client_recovered.h"
#include "../globals.h"
#include "qcommon/sound_types.h"

#include <stdint.h>

/*
 * CG_DrawSoundOverlay (0x3001acc0) — cg_drawSoundOverlay debug overlay.
 * Trap 0xde fills up to 64 channel records plus a CPU value and returns the
 * channel count. The header line shows the four mss_* cvars; the three integer
 * cvars share one string buffer (retail reuses one 0x400 slot). Each channel
 * line is drawn through CG_DrawStringExt (0x3001ce40) with screen
 * rescaling; LTCG inlines the per-line copy and calls the header copy.
 */
enum {
    CG_SOUNDOVERLAY_MAX_CHANNELS = 64
};
#define CG_SOUNDOVERLAY_X       2.0f
#define CG_SOUNDOVERLAY_HEADER_Y 82.0f
#define CG_SOUNDOVERLAY_FIRST_Y 98.0f
#define CG_SOUNDOVERLAY_LINE    16.0f
#define CG_SOUNDOVERLAY_CHAR_W  8.0f
#define CG_SOUNDOVERLAY_CHAR_H  16.0f

void CG_DrawSoundOverlay(void)
{
    mss_sound_overlay_t channels[CG_SOUNDOVERLAY_MAX_CHANNELS];
    int cpu;
    int count;
    char provider[MAX_STRING_CHARS];
    char buffer[MAX_STRING_CHARS];
    int bits;
    int khz;
    int i;
    float y;
    const char *text;

    count = trap_MSS_GetSoundOverlay(cg_drawSoundOverlay.integer, channels, CG_SOUNDOVERLAY_MAX_CHANNELS, &cpu);
    if (count <= 0) {
        return;
    }

    trap_Cvar_VariableStringBuffer(mss_3dProviderCvarName, provider, sizeof(provider));
    trap_Cvar_VariableStringBuffer(mss_bitsCvarName, buffer, sizeof(buffer));
    bits = atoi(buffer);
    trap_Cvar_VariableStringBuffer(mss_khzCvarName, buffer, sizeof(buffer));
    khz = atoi(buffer);
    trap_Cvar_VariableStringBuffer(mss_stereoCvarName, buffer, sizeof(buffer));
    text = va(cg_soundDebugHeaderFormat, cpu, provider, bits, khz, atoi(buffer) ? 2 : 1);
    CG_DrawStringExt(colorWhite, 1, 0, CG_SOUNDOVERLAY_X, CG_SOUNDOVERLAY_HEADER_Y, (void *)text,
                            CG_SOUNDOVERLAY_CHAR_W, CG_SOUNDOVERLAY_CHAR_H, 0);

    y = CG_SOUNDOVERLAY_FIRST_Y;
    for (i = 0; i < count; i++) {
        if (!channels[i].soundFile) {
            text = va(cg_soundChannelIndexFormat, i);
        } else {
            text = va(cg_soundChannelDebugFormat, i, channels[i].soundFile, channels[i].logicalVolume,
                      channels[i].relativeVolume, channels[i].pitchScale, channels[i].basePlaybackRate);
        }
        CG_DrawStringExt(colorWhite, 1, 0, CG_SOUNDOVERLAY_X, y, (void *)text, CG_SOUNDOVERLAY_CHAR_W,
                                CG_SOUNDOVERLAY_CHAR_H, 0);
        y += CG_SOUNDOVERLAY_LINE;
    }
}
