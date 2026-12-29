// Source: uo_cgame_mp_x86.dll 0x30037420..0x300377fd

#include "../client_recovered.h"

#include <stdint.h>
#include <string.h>

/*
 * CG_DrawClientScore draws one visible row in the multiplayer scoreboard and
 * returns the next row Y. The sole caller at 0x30037810 is
 * CG_DrawTeamOfClientScore; the behavioral name is also present in the
 * same-module PPC bank.
 *
 * ABI: color/y/entry/boardWidth/alternateShade are five cdecl stack words. The
 * running line counter arrives in EDX and is modeled as the trailing parameter.
 * The caller cleans 0x14 bytes and consumes the float result from ST0.
 */

#define CG_SB_ROW_X_START             129.0f
#define CG_SB_ROW_HEIGHT               12.0f
#define CG_SB_ROW_TEXT_Y_OFFSET        10.5f
#define CG_SB_ROW_TEXT_SCALE            0.22f
#define CG_SB_ROW_ICON_SIZE            13.0f
#define CG_SB_ROW_LOCAL_ALPHA_SCALE     0.2f
#define CG_SB_ROW_ALT_ALPHA_SCALE       0.15f

enum {
    CG_SB_ROW_SHADER_LOAD_MODE = 5,
    CG_SB_ROW_TEXT_FONT = 0,
    CG_SB_ROW_TEXT_STYLE = 3
};

/* Values of cgScoreboardColumn_t.valueSelect. */
enum {
    CG_SB_ROW_VALUE_NAME        = 0,
    CG_SB_ROW_VALUE_SCORE       = 1,
    CG_SB_ROW_VALUE_DEATHS      = 2,
    CG_SB_ROW_VALUE_PING        = 3,
    CG_SB_ROW_VALUE_STATUS_ICON = 4
};

float CG_DrawClientScore(const vec_t *color, float y, const cgScore_t *score,
                         float boardWidth, int alternateShade, int *lineCount)
{
    clientInfo_t *ci;
    vec4_t hcolor;
    float x;
    float iconOffset;
    int i;
    const cgScoreboardColumn_t *col;
    qhandle_t shader;

    /* Mac CG_DrawClientScore calls the retained line check 0x30036ed0;
     * LTCG inlines it here. */
    if (!CG_CheckDrawScoreboardLine(lineCount, y, CG_SB_ROW_HEIGHT)) {
        return y;
    }

    ci = &bgs.clientinfo[score->client];
    if (!ci->infoValid) {
        return y;
    }

    /* The local client's row gets a white highlight, other alternate rows a
     * black one; the two blocks are separate code in the image. */
    if (score->client == cg.clientNum) {
        shader = trap_R_RegisterShaderNoMip(cg_whiteMaterialName, CG_SB_ROW_SHADER_LOAD_MODE);
        hcolor[0] = color[0];
        hcolor[1] = color[1];
        hcolor[2] = color[2];
        hcolor[3] = color[3] * CG_SB_ROW_LOCAL_ALPHA_SCALE;
        trap_R_SetColor(hcolor);
        CG_DrawPic(CG_SB_ROW_X_START, y, boardWidth, CG_SB_ROW_HEIGHT, shader);
    } else if (alternateShade) {
        shader = trap_R_RegisterShaderNoMip(cg_blackMaterialName, CG_SB_ROW_SHADER_LOAD_MODE);
        hcolor[0] = color[0];
        hcolor[1] = color[1];
        hcolor[2] = color[2];
        hcolor[3] = color[3] * CG_SB_ROW_ALT_ALPHA_SCALE;
        trap_R_SetColor(hcolor);
        CG_DrawPic(CG_SB_ROW_X_START, y, boardWidth, CG_SB_ROW_HEIGHT, shader);
    }

    x = CG_SB_ROW_X_START;
    col = cg_scoreboardColumns;
    for (i = 0; i < CG_SCOREBOARD_COLUMN_COUNT; i++, col++) {
        if (col->valueSelect == CG_SB_ROW_VALUE_STATUS_ICON) {
            if (score->statusIcon) {
                /* Measured columns right-align the 13x13 icon in the cell. */
                if (col->mode == CG_SB_COLUMN_MODE_MEASURED) {
                    iconOffset = boardWidth * col->widthFraction - CG_SB_ROW_ICON_SIZE;
                } else {
                    iconOffset = 0;
                }
                hcolor[0] = 1.0f;
                hcolor[1] = 1.0f;
                hcolor[2] = 1.0f;
                hcolor[3] = color[3];
                trap_R_SetColor(hcolor);
                CG_DrawPic(x + iconOffset, y, CG_SB_ROW_ICON_SIZE, CG_SB_ROW_ICON_SIZE, score->statusIcon);
            }
        } else {
            const char *text = "";

            switch (col->valueSelect) {
            case CG_SB_ROW_VALUE_NAME:
                text = ci->name;
                break;
            case CG_SB_ROW_VALUE_SCORE:
                if (score->team != TEAM_SPECTATOR) {
                    text = va("%i", score->score);
                }
                break;
            case CG_SB_ROW_VALUE_DEATHS:
                if (score->team != TEAM_SPECTATOR) {
                    text = va("%i", score->deaths);
                }
                break;
            case CG_SB_ROW_VALUE_PING:
                text = va("%i", score->ping);
                break;
            }

            if (*text) {
                int limit = 0;
                float textOffset;
                vec4_t textColor;

                /* Shorten the text one character at a time until it fits the
                 * cell; the loop has no lower bound. */
                if (trap_R_Text_Width(text, CG_SB_ROW_TEXT_FONT, CG_SB_ROW_TEXT_SCALE, 0) > boardWidth * col->widthFraction) {
                    limit = strlen(text);
                    do {
                        limit--;
                    } while (trap_R_Text_Width(text, CG_SB_ROW_TEXT_FONT, CG_SB_ROW_TEXT_SCALE, limit) > boardWidth * col->widthFraction);
                }
                /* Mac order: the right-align offset (kept on the x87 stack
                 * across the colour stores) before the text colour. */
                if (col->mode == CG_SB_COLUMN_MODE_MEASURED) {
                    /* The cast keeps the FISUB before the syscall's ADD ESP (0x3003774f). */
                    textOffset = (float)(boardWidth * col->widthFraction) - trap_R_Text_Width(text, CG_SB_ROW_TEXT_FONT, CG_SB_ROW_TEXT_SCALE, limit);
                } else {
                    textOffset = 0;
                }
                textColor[0] = 1.0f;
                textColor[1] = 1.0f;
                textColor[2] = 1.0f;
                textColor[3] = color[3];
                trap_R_Text_Paint(x + textOffset, y + CG_SB_ROW_TEXT_Y_OFFSET, CG_SB_ROW_TEXT_FONT, CG_SB_ROW_TEXT_SCALE,
                                  textColor, text, 0, limit, CG_SB_ROW_TEXT_STYLE);
            }
        }
        x += boardWidth * col->widthFraction;
    }
    return y + CG_SB_ROW_HEIGHT;
}
