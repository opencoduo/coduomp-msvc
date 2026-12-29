// Source: uo_cgame_mp_x86.dll 0x3002efc0..0x3002f90a
//
// CG_DrawPlayerStance - owner draw CG_PLAYER_STANCE (20): the "prone blocked"
// pulse, the stance-change key hints for the bound stance commands, and the
// stance, fatigue and stance-change flash icons, all sliding with the HUD
// compass size.

#include <math.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "math/vector_macros.h"

enum {
    STANCE_FLAG_PRONE = 0x1,
    STANCE_FLAG_CROUCH = 0x2,
    STANCE_FLAG_STANCES = STANCE_FLAG_PRONE | STANCE_FLAG_CROUCH,
    STANCE_FLAG_PRONE_BLOCKED = 0x8000,
    STANCE_FLAG_SPRINT = 0x10000,
    STANCE_FLAG_MASK = STANCE_FLAG_SPRINT | STANCE_FLAG_STANCES,
    STANCE_PRONE_BLOCKED_TIME = 1500,
    STANCE_HINT_TIME = 3000,
    STANCE_HINT_FADE_TIME = 1000,
    STANCE_FLASH_TIME = 1000,
    STANCE_HINT_ROWS = 4,
    STANCE_HINT_COMMANDS = 6
};

enum {
    HUD_STANCE_STAND,
    HUD_STANCE_CROUCH,
    HUD_STANCE_PRONE,
    HUD_STANCE_SPRINT,
    HUD_STANCE_FLASH,
    HUD_FATIGUE_STAND,
    HUD_FATIGUE_CROUCH,
    HUD_FATIGUE_PRONE,
    HUD_FATIGUE_SPRINT
};

#define STANCE_SLIDE_DISTANCE 112.0f
#define STANCE_LINE_GAP 1.5f
#define STANCE_HINT_OFFSET_Y 35.0f
#define STANCE_FLASH_ALPHA 0.8f
#define STANCE_PI 3.14159265f

void CG_DrawPlayerStance(const rectDef_t *rect, const float *color, int font, float scale, int textStyle)
{
    float x;
    vec4_t drawColor;
    float lineHeight;
    /* Named before lineHeight (dead initializer): retail loads lineHeight
     * first in `y += GAP + lineHeight` (0x3002f60a; first-occurrence rank). */
    float y = 0;
    char *str;
    int count;
    int i;
    int j;
    char *text;
    qhandle_t shader;
    float frac;

    if ((cg.predictedPlayerState.entityStateFlags & EF_IN_VEHICLE) && !(cg.predictedPlayerState.entityStateFlags & EF_VEHICLE_ALLOW_WEAPON)) {
        return;
    }

    if (!cg_hudStanceHintPrints.integer) {
        cg_stanceHintChangeTime = -1;
    } else if (cg_stanceHintChangeTime > cg.time || (cg_stanceHintFlags & STANCE_FLAG_STANCES) != (cg.predictedPlayerState.playerStateFlags & STANCE_FLAG_STANCES)) {
        cg_stanceHintChangeTime = cg.time;
    }

    x = (cg_hudCompassSize.value - 1.0f) * STANCE_SLIDE_DISTANCE + rect->x;
    cg_stanceHintFlags = cg.predictedPlayerState.playerStateFlags & STANCE_FLAG_MASK;
    /* Element copies after the flags store: retail reloads `color` for each
     * dword through ESI (0x3002f033..0x3002f080); memcpy, or the copy before
     * the flags store, keeps the pointer in EDX. */
    VectorCopy(color, drawColor);

    if ((cg.predictedPlayerState.playerStateFlags & STANCE_FLAG_PRONE_BLOCKED) && cg_stanceHintExpireTime < cg.time) {
        cg_stanceHintExpireTime = cg.time + STANCE_PRONE_BLOCKED_TIME;
    }
    /* The prone-blocked print is one test deep (retail inlines its
     * trap_R_Text_Paint); the first jle is threaded past the second test. */
    if (cg_stanceHintExpireTime > cg.time && (cg.predictedPlayerEntity.nextState.eFlags & 1)) {
        cg_stanceHintExpireTime = -1;
    }
    if (cg_stanceHintExpireTime > cg.time) {
        float halfWidth;
        float remaining;
        text = CG_SafeTranslateString("CGAME_PRONE_BLOCKED");
        halfWidth = trap_R_Text_Width(text, font, scale, 0) * 0.5f;
        /* 0x3002f0ec: the half width is formed at the assignment; each float cast keeps its
         * constant product separate (1/1500, 540, PI, 1/180). The float local for the time
         * difference adds c2's (float) record between the fild and `fmul 1/1500`, which
         * retail's schedule needs (0x3002f169); the record emits no bytes. */
        remaining = cg_stanceHintExpireTime - cg.time;
        drawColor[3] = (float)fabs(sin((float)((float)((float)(remaining / 1500.0f) * 540.0f) * STANCE_PI) / 180.0f));
        trap_R_Text_Paint(320.0f - halfWidth, 270.0f, font, scale, drawColor, text, 0, 0, textStyle);
    }

    if (cg_stanceHintChangeTime + STANCE_HINT_TIME > cg.time) {
        /* Declaration order sets the initializer store order: retail and the Mac
         * fill stand, crouch, prone, then the hint names (0x3002f3bb). Each
         * row's list is written with its NULL terminator: retail stores those
         * zeros from its function-wide zero register (EBP, live from
         * 0x3002eff9) and the omitted rest of each row from other zero
         * registers (0x3002f19d..0x3002f2ed); without the terminators EBP
         * holds the font instead. */
        char *standCommands[STANCE_HINT_ROWS][STANCE_HINT_COMMANDS] = {
            { "+gostand", "+moveup", NULL },
            { NULL },
            { "gocrouch", "togglecrouch", "lowerstance", "+movedown", NULL },
            { "goprone", "+prone", NULL }
        };
        char *crouchCommands[STANCE_HINT_ROWS][STANCE_HINT_COMMANDS] = {
            { NULL },
            { "+gostand", "raisestance", "+moveup", NULL },
            { NULL },
            { "goprone", "lowerstance", "toggleprone", "+prone", NULL }
        };
        char *proneCommands[STANCE_HINT_ROWS][STANCE_HINT_COMMANDS] = {
            { NULL },
            { "+gostand", "toggleprone", NULL },
            { "gocrouch", "togglecrouch", "raisestance", "+movedown", "+moveup", NULL },
            { NULL }
        };
        char *hints[STANCE_HINT_ROWS] = { "CGAME_STANCEHINT_JUMP", "CGAME_STANCEHINT_STAND", "CGAME_STANCEHINT_CROUCH", "CGAME_STANCEHINT_PRONE" };
        char *bound[STANCE_HINT_ROWS];

        Controls_GetConfig();
        if (cg_stanceHintChangeTime + STANCE_HINT_TIME - STANCE_HINT_FADE_TIME > cg.time) {
            drawColor[3] = 1.0f;
        } else {
            drawColor[3] = (cg_stanceHintChangeTime - cg.time + STANCE_HINT_TIME) / 1000.0f;
        }
        lineHeight = trap_R_Text_Height(font, scale);

        count = 0;
        /* One `str` serves as the scanned command and, below, as the key-name
         * out-parameter (retail [esp+0x24], Mac r1+64). The command select is
         * the loop's init and increment: retail and Mac select after j++ and
         * test j < 6 before the NULL test (0x3002f4ae..0x3002f4d7). Original
         * behavior: the last increment reads element [i][6], one past the row
         * (for i == 3, past the table into the next frame object); the value
         * is discarded by the j < 6 test. */
        for (i = 0; i < STANCE_HINT_ROWS; i++) {
            bound[i] = NULL;
            for (j = 0, str = (cg_stanceHintFlags & STANCE_FLAG_PRONE) ? proneCommands[i][j]
                              : (cg_stanceHintFlags & STANCE_FLAG_CROUCH) ? crouchCommands[i][j] : standCommands[i][j];
                 j < STANCE_HINT_COMMANDS && str;
                 j++, str = (cg_stanceHintFlags & STANCE_FLAG_PRONE) ? proneCommands[i][j]
                            : (cg_stanceHintFlags & STANCE_FLAG_CROUCH) ? crouchCommands[i][j] : standCommands[i][j]) {
                if (GetCommandHasBinding(str)) {
                    bound[i] = str;
                    count++;
                    break;
                }
            }
        }

        y = rect->h * 0.5f + rect->y - STANCE_LINE_GAP;
        switch (count) {
        case 1:
            y += lineHeight * 0.5f;
            break;
        case 3:
            y -= lineHeight * 0.5f + STANCE_LINE_GAP;
            break;
        }

        for (i = 0; i < STANCE_HINT_ROWS; i++) {
            if (!bound[i]) {
                continue;
            }
            GetKeyBindingLocalizedString(bound[i], &str);
            /* Retail translates before loading the key name for va (0x3002f5a1). */
            text = CG_SafeTranslateString(hints[i]);
            text = va(text, str);
            trap_R_Text_Paint(x + rect->w, y - STANCE_HINT_OFFSET_Y, font, scale, drawColor, text, 0, 0, textStyle);
            /* The Mac hoists GAP + lineHeight; retail adds lineHeight, y, GAP
             * (0x3002f60a) whichever way this sum is written. */
            y += STANCE_LINE_GAP + lineHeight;
        }
    }

    if (cg_stanceHintFlags & STANCE_FLAG_SPRINT) {
        shader = cgs.media.stanceHudShaders[HUD_STANCE_SPRINT];
    } else if (cg_stanceHintFlags & STANCE_FLAG_PRONE) {
        shader = cgs.media.stanceHudShaders[HUD_STANCE_PRONE];
    } else if (cg_stanceHintFlags & STANCE_FLAG_CROUCH) {
        shader = cgs.media.stanceHudShaders[HUD_STANCE_CROUCH];
    } else {
        shader = cgs.media.stanceHudShaders[HUD_STANCE_STAND];
    }
    drawColor[3] = color[3];
    trap_R_SetColor(drawColor);
    CG_DrawPic(x, rect->y, rect->w, rect->h, shader);

    if (cg_stanceHintFlags & STANCE_FLAG_SPRINT) {
        shader = cgs.media.stanceHudShaders[HUD_FATIGUE_SPRINT];
    } else if (cg_stanceHintFlags & STANCE_FLAG_PRONE) {
        shader = cgs.media.stanceHudShaders[HUD_FATIGUE_PRONE];
    } else if (cg_stanceHintFlags & STANCE_FLAG_CROUCH) {
        shader = cgs.media.stanceHudShaders[HUD_FATIGUE_CROUCH];
    } else {
        shader = cgs.media.stanceHudShaders[HUD_FATIGUE_STAND];
    }
    drawColor[0] = 1.0f;
    drawColor[1] = 1.0f;
    drawColor[2] = 1.0f;
    drawColor[3] = 1.0f;
    trap_R_SetColor(drawColor);
    if (cg.predictedPlayerState.fatigueScale > 0.0f) {
        frac = 1.0f - cg.predictedPlayerState.fatigueScale;
        /* The cast stores the h * frac temporary before the arg loads (0x3002f7bb). */
        CG_DrawCroppedPic(x, (float)(rect->y + rect->h * frac), rect->w, rect->h - rect->h * frac, 0.0f, frac, 1.0f, 1.0f, shader);
    }

    if (cg_stanceHintChangeTime + STANCE_FLASH_TIME > cg.time) {
        /* The float cast keeps retail's two multiplies (0.001, 0.8; 0x3002f84e). */
        drawColor[3] = (float)((cg_stanceHintChangeTime - cg.time + STANCE_FLASH_TIME) / 1000.0f) * STANCE_FLASH_ALPHA;
        trap_R_SetColor(drawColor);
        CG_DrawPic(x, rect->y, rect->w, rect->h, cgs.media.stanceHudShaders[HUD_STANCE_FLASH]);
    }

    trap_R_SetColor(NULL);
}
