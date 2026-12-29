#include "console.h"

#include "../math/vector_math.h"
#include "../renderer/renderer_api.h"


enum {
    CON_DRAW_MESSAGE_DEFAULT_MODE = 0,
    CON_CHAT_PROMPT_X = 8,
    CON_CHAT_PROMPT_Y_OFFSET = 16,
    CON_CHAT_PROMPT_TEXT_STYLE = 3,
    CON_HUD_TEXT_BASELINE_OFFSET = 12,
    CON_HUD_TEXT_STYLE = 3,
    CON_HUD_CENTERED_FONT = 4,
    CON_HUD_CENTERED_LINE_HEIGHT = 16,
    CON_HUD_LINE_HEIGHT = 12
};

typedef enum con_draw_message_mode_e {
    CON_DRAW_MESSAGE_TOP_DOWN = 0,
    CON_DRAW_MESSAGE_REVERSED = 1,
    CON_DRAW_MESSAGE_BOTTOM_UP = 2,
    CON_DRAW_MESSAGE_BOTTOM_UP_CENTERED = 3
} con_draw_message_mode_t;

/* Source: CoDUOMP.exe 0x0040a780..0x0040a822.
 * Name and parameter order: exact same-module Mac symbol Con_DrawStringOnHUD
 * (PowerPC r3..r8: x, y, text, count, alpha, centered); the right-to-left
 * argument order sets retail's caller schedule (0x0040aa53). The original
 * carries encodedText and encodedCount in EBX/EDI. */
void Con_DrawStringOnHUD(int32_t x, int32_t y, const uint16_t *encodedText,
                         int32_t encodedCount, float alpha, qboolean centered)
{
    vec4_t color;
    int32_t fontHandle;
    float scale;

    /* Trial: retail stores 0.25 after the three 1.0 colour stores in its own
     * slot (alpha stays live until color[3]). */
    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    fontHandle = 0;
    scale = 0.25f;
    color[3] = alpha;

    if (centered != qfalse) {
        fontHandle = CON_HUD_CENTERED_FONT;
        scale = 0.3333333432674408f;
        x -= re.TextConsoleWidth(
                 encodedText, fontHandle, scale, 0.0f, encodedCount) /
             2;
    }

    re.TextConsolePaint(
        (float)x, (float)(y + CON_HUD_TEXT_BASELINE_OFFSET),
        fontHandle, scale, color, encodedText, 0.0f, encodedCount,
        CON_HUD_TEXT_STYLE);
}

/* Source: CoDUOMP.exe 0x0040a830..0x0040aaae.
 * Name: exact same-module Mac symbol Con_DrawMessageWindowBottomUp. The Win32
 * function receives window in ESI; the maintained signature is portable. */
void Con_DrawMessageWindowBottomUp(console_message_window_t *window,
                                   int32_t x, int32_t y, float alpha,
                                   qboolean centered)
{
    int32_t lineHeight;
    int32_t line;
    int32_t slot;
    int32_t elapsed;
    float lineAlpha;
    const uint16_t *encodedText;

    lineHeight = centered ? CON_HUD_CENTERED_LINE_HEIGHT : CON_HUD_LINE_HEIGHT;

    for (line = window->activeLineIndex; line < window->activeLineIndex + window->lineCapacity; line++) {
        slot = line % window->lineCapacity;
        if (!window->lineStartTimes[slot])
            continue;
        if (window->lineStartTimes[slot] > (int32_t)Sys_Milliseconds()) {
            window->lineStartTimes[slot] = 0;
            continue;
        }
        elapsed = Sys_Milliseconds() - window->lineStartTimes[slot];
        if (elapsed < window->scrollTime)
            y += FastRound((1.0f - (float)elapsed / (float)window->scrollTime) * lineHeight);
    }

    for (line = window->activeLineIndex + window->lineCapacity - 1; line >= window->activeLineIndex; line--) {
        slot = line % window->lineCapacity;
        if (!window->lineStartTimes[slot])
            continue;
        if ((int32_t)(Sys_Milliseconds() - window->lineEndTimes[slot]) >= 0) {
            window->lineStartTimes[slot] = 0;
            continue;
        }

        elapsed = Sys_Milliseconds() - window->lineStartTimes[slot];
        if (elapsed < window->fadeInTime)
            lineAlpha = (float)elapsed * alpha / (float)window->fadeInTime;
        else if (window->lineEndTimes[slot] - (int32_t)Sys_Milliseconds() < window->fadeOutTime)
            lineAlpha = (float)(window->lineEndTimes[slot] - (int32_t)Sys_Milliseconds()) * alpha / (float)window->fadeOutTime;
        else
            lineAlpha = alpha;

        encodedText = &con.text[(window->lineIndices[slot] % con.totalLines) * con.lineWidth];
        y -= lineHeight;
        Con_DrawStringOnHUD(x, y, encodedText, con.lineWidth, lineAlpha, centered);
    }
}

/* Source: CoDUOMP.exe 0x0040aab0..0x0040adaf.
 * Name: exact same-module Mac symbol Con_DrawMessageWindow. The original uses
 * EAX/EDX/ECX for drawMode/window/y; the maintained signature makes the
 * boundary explicit. */
void Con_DrawMessageWindow(console_message_window_t *window,
                           int32_t x, int32_t y, float alpha,
                           int32_t drawMode)
{
    /* One local serves as the remaining scroll time and as the grouped
     * line start time: retail keeps both in [esp+0x1c] (0x0040abba,
     * 0x0040acbc), and one variable gives the packer that shared home. */
    int32_t lineTime;
    qboolean reversed;
    int32_t line;
    int32_t slot;
    int32_t drawY;
    int32_t groupedLineCountdown;
    int32_t groupedLineBaseY = 0;
    float lineAlpha;
    const uint16_t *encodedText;

    if (cl.snap.ps.pmType != PM_TYPE_INTERMISSION &&
        (cls.keyCatchers & (KEYCATCH_UI | KEYCATCH_CGAME)) != 0) {
        return;
    }

    switch (drawMode) {
    case CON_DRAW_MESSAGE_TOP_DOWN:
        reversed = qfalse;
        break;
    case CON_DRAW_MESSAGE_REVERSED:
        reversed = qtrue;
        break;
    case CON_DRAW_MESSAGE_BOTTOM_UP:
    case CON_DRAW_MESSAGE_BOTTOM_UP_CENTERED:
        Con_DrawMessageWindowBottomUp(window, x, y, alpha, drawMode == CON_DRAW_MESSAGE_BOTTOM_UP_CENTERED);
        return;
    default:
        return;
    }

    groupedLineCountdown = 0;
    drawY = y;
    if (reversed)
        drawY -= CON_HUD_LINE_HEIGHT;

    for (line = window->activeLineIndex; line < window->activeLineIndex + window->lineCapacity; line++) {
        slot = line % window->lineCapacity;
        if (!window->lineStartTimes[slot])
            continue;
        if (window->lineStartTimes[slot] > (int32_t)Sys_Milliseconds()) {
            window->lineStartTimes[slot] = 0;
            continue;
        }

        if ((int32_t)Sys_Milliseconds() > window->lineEndTimes[slot]) {
            lineTime = window->scrollTime + window->lineEndTimes[slot] - (int32_t)Sys_Milliseconds();
            if (lineTime <= 0)
                continue;
            if (reversed)
                drawY -= FastRound((float)lineTime / (float)window->scrollTime * CON_HUD_LINE_HEIGHT);
            else
                drawY += FastRound((float)lineTime / (float)window->scrollTime * CON_HUD_LINE_HEIGHT);
            continue;
        }

        lineAlpha = alpha;
        if ((int32_t)Sys_Milliseconds() - window->lineStartTimes[slot] < window->fadeInTime) {
            lineAlpha = (float)((int32_t)Sys_Milliseconds() - window->lineStartTimes[slot]) / (float)window->fadeInTime * alpha;
        } else if (window->lineEndTimes[slot] - (int32_t)Sys_Milliseconds() < window->fadeOutTime) {
            lineAlpha = (float)(window->lineEndTimes[slot] - (int32_t)Sys_Milliseconds()) / (float)window->fadeOutTime * alpha;
        }

        /* Retail recomputes the slot inline and shares its byte offset
         * between both arrays (0x0040ac7d, 0x0040acae). */
        encodedText = &con.text[(window->lineIndices[line % window->lineCapacity] % con.totalLines) * con.lineWidth];

        if (reversed) {
            if (!groupedLineCountdown) {
                int32_t nextLine;

                lineTime = window->lineStartTimes[line % window->lineCapacity];

                for (nextLine = line + 1; nextLine < window->activeLineIndex + window->lineCapacity; nextLine++) {
                    if (window->lineStartTimes[nextLine % window->lineCapacity] != lineTime)
                        break;
                    groupedLineCountdown++;
                }
                if (groupedLineCountdown) {
                    drawY -= groupedLineCountdown * CON_HUD_LINE_HEIGHT;
                    groupedLineBaseY = drawY;
                    groupedLineCountdown++;
                }
            } else {
                drawY += 2 * CON_HUD_LINE_HEIGHT;
            }
        }

        Con_DrawStringOnHUD(x, drawY, encodedText, con.lineWidth, lineAlpha, qfalse);

        if (reversed) {
            if (groupedLineCountdown) {
                groupedLineCountdown--;
                if (!groupedLineCountdown)
                    drawY = groupedLineBaseY;
            }
            drawY -= CON_HUD_LINE_HEIGHT;
        } else {
            drawY += CON_HUD_LINE_HEIGHT;
        }
    }
}

/* Source: CoDUOMP.exe 0x0040adc0..0x0040aedf.
 * Name and signature: exact same-module Mac symbol Con_DrawSay. */
void Con_DrawSay(int32_t y)
{
    vec4_t color = {1.0f, 1.0f, 1.0f, 1.0f};
    const char *prompt;
    int32_t skip;

    if (!(cls.keyCatchers & KEYCATCH_MESSAGE))
        return;

    if (chat_team) {
        prompt = va("%s:", SEH_SafeTranslateString("EXE_SAYTEAM"));
        re.TextPaint((float)CON_CHAT_PROMPT_X, (float)(y + CON_CHAT_PROMPT_Y_OFFSET), 0, 0.3333333432674408f, color, prompt, 0.0f, 0, CON_CHAT_PROMPT_TEXT_STYLE);
        skip = re.TextWidth(prompt, 0, 0.3333333432674408f, 0.0f, 0) + CON_CHAT_PROMPT_X;
    } else if (chat_squad) {
        prompt = va("%s:", SEH_SafeTranslateString("PATCH_1_5_SAYSQUAD"));
        re.TextPaint((float)CON_CHAT_PROMPT_X, (float)(y + CON_CHAT_PROMPT_Y_OFFSET), 0, 0.3333333432674408f, color, prompt, 0.0f, 0, CON_CHAT_PROMPT_TEXT_STYLE);
        skip = re.TextWidth(prompt, 0, 0.3333333432674408f, 0.0f, 0) + CON_CHAT_PROMPT_X;
    } else {
        prompt = va("%s:", SEH_SafeTranslateString("EXE_SAY"));
        re.TextPaint((float)CON_CHAT_PROMPT_X, (float)(y + CON_CHAT_PROMPT_Y_OFFSET), 0, 0.3333333432674408f, color, prompt, 0.0f, 0, CON_CHAT_PROMPT_TEXT_STYLE);
        skip = re.TextWidth(prompt, 0, 0.3333333432674408f, 0.0f, 0) + CON_CHAT_PROMPT_X;
    }

    /* Mac Con_DrawSay measures the prompt in each arm; retail tail-merges
     * the three arms (0x0040ae9d). */
    Field_Draw(&chatField, skip, y);
}

/* Source: CoDUOMP.exe 0x0040aee0..0x0040aefb.
 * Name and signature: exact same-module Mac symbol Con_DrawNotify. */
void Con_DrawNotify(int32_t x, int32_t y, float alpha,
                    int32_t drawMode)
{
    Con_DrawMessageWindow(
        &con.gameMessageWindow, x, y, alpha, drawMode);
}

/* Source: CoDUOMP.exe 0x0040af00..0x0040af1b.
 * Name and signature: exact same-module Mac symbol Con_DrawBoldMessages. */
void Con_DrawBoldMessages(int32_t x, int32_t y, float alpha,
                          int32_t drawMode)
{
    Con_DrawMessageWindow(
        &con.boldGameMessageWindow, x, y, alpha, drawMode);
}

/* Source: CoDUOMP.exe 0x0040af20..0x0040af73.
 * Name and signature: exact same-module Mac symbol Con_DrawMiniConsole. The
 * cvar setter can clamp the live cvar immediately, so the capacity is sampled
 * after the setter just as in the executable. */
void Con_DrawMiniConsole(int32_t x, int32_t y, float alpha)
{
    if (con_miniconlines->integer > CON_MINICON_MAX_LINES)
        Cvar_Set("con_miniconlines", va("%d", CON_MINICON_MAX_LINES));

    con.miniConsoleWindow.lineCapacity = con_miniconlines->integer;
    Con_DrawMessageWindow(
        &con.miniConsoleWindow, x, y, alpha,
        CON_DRAW_MESSAGE_DEFAULT_MODE);
}

/* Source: CoDUOMP.exe 0x0040af80..0x0040af9b.
 * Name and signature: exact same-module Mac symbol Con_DrawSubtitles. */
void Con_DrawSubtitles(int32_t x, int32_t y, float alpha,
                       int32_t drawMode)
{
    Con_DrawMessageWindow(
        &con.subtitleWindow, x, y, alpha, drawMode);
}
