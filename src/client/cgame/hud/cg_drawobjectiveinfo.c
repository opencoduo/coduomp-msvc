// Source: uo_cgame_mp_x86.dll 0x30036900..0x30036d5e

#include "../client_recovered.h"
#include "../globals.h"

/*
 * CG_DrawObjectiveInfo — draw the objective-text band above the
 * scoreboard list and return the next Y coordinate.
 *
 * The size-only CG_AddViewWeapon guess is rejected: the function reads the
 * cg_objectiveText cvar, wraps and draws localized text through the scoreboard
 * trap-54 path, and draws a separator rule. Its sole caller is the scoreboard
 * body. Both arguments are cdecl stack slots: drawCtx then the starting Y; the
 * result is returned in ST0.
 * The Mac CG_DrawObjectiveInfo shares the picture, translation, and text-paint
 * calls and performs the same scoreboard objective draw, resolving the name.
 *
 * The rule's "white" shader goes through trap_R_RegisterShaderNoMip; LTCG
 * inlines it and, inside it, CG_DrawInformation(qfalse) (0x30036ad7..0x30036cc6),
 * whose own levelshot registrations stay calls. Of the three line paints only
 * the newline one is inlined (0x30036a0c).
 *
 * The rule's x and width are locals: LTCG weighs the CG_DrawPic site before
 * constant propagation, so the two variable arguments raise its inline cost
 * past the threshold and the rule stays a call (0x30036d23), while the
 * CG_DrawInformation copy's CG_DrawPic inlines; both push immediates.
 */
float CG_DrawObjectiveInfo(const cgScoreboardDrawCtx_t *drawCtx, float y)
{
    const char *start;
    const char *s;
    const char *lastSpace;
    vec4_t color;

    if (cg_objectiveText.string[0]) {
        y += 4;
        start = CG_TranslateMessage(cg_objectiveText.string, "scoreboard objective info");
        s = start;
        lastSpace = NULL;

        while (start && s) {
            if (*start == ' ') {
                start++;
                s = start;
                lastSpace = NULL;
                continue;
            }
            if (*start != '\n' && !(*start == '\\' && start[1] == 'n')) {
                s++;
                if (!*s) {
                    trap_R_Text_Paint(129, y + 9, 0, 0.24f, drawCtx->color, start, 0, s - start, 3);
                    y += 12;
                    break;
                }
                if (*s == '\n' || (*s == '\\' && s[1] == 'n')) {
                    trap_R_Text_Paint(129, y + 9, 0, 0.24f, drawCtx->color, start, 0, s - start, 3);
                    start = s + 1;
                    if (*s != '\n') {
                        start = s + 2;
                    }
                } else if (trap_R_Text_Width(start, 0, 0.24f, s - start) > 374) {
                    /* With no space on the line the length is the raw
                     * NULL - start difference; retail draws it unchanged. */
                    trap_R_Text_Paint(129, y + 9, 0, 0.24f, drawCtx->color, start, 0, lastSpace - start, 3);
                    start = lastSpace + 1;
                    if (!lastSpace) {
                        start = s - 1;
                    }
                } else {
                    if (*s == ' ') {
                        lastSpace = s;
                    }
                    continue;
                }
            } else if (*start == '\n') {
                start++;
            } else {
                start += 2;
            }
            y += 12;
            s = start;
            lastSpace = NULL;
        }

        y += 2;
        {
            qhandle_t hShader = trap_R_RegisterShaderNoMip(cg_whiteMaterialName, 5);
            float x = 125;
            float w = 390;

            color[0] = drawCtx->color[0];
            color[1] = drawCtx->color[1];
            color[2] = drawCtx->color[2];
            color[3] = drawCtx->color[3] * 0.1f;
            trap_R_SetColor(color);
            CG_DrawPic(x, y, w, 1, hShader);
        }
        y += 1;
    }
    return y;
}
