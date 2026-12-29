#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <string.h>

// Source: uo_cgame_mp_x86.dll 0x3001c5d0..0x3001c855
//
// CG_FilledBar — RTCW cg_draw.c shape: draw a filled bar in 640x480 space via
// CG_FillRect (0x3001c4e0). UO copies the start color and applies the HUD alpha
// (cg_hudAlpha.value) unless CG_FILLEDBAR_NO_ALPHA_FADE is set, fading
// the caller's end color in place; it has no fraction clamp. Under LTCG the
// flags arrive in EBX, bgColor in ECX and endColor in EDX (callers 0x3001c860
// and 0x300303a0).

#define BAR_BORDERSIZE 1

void CG_FilledBar(float x, float y, float w, float h, const float *startColorIn, float *endColor,
                  const float *bgColor, float frac, int flags)
{
    vec4_t backgroundcolor = { 1, 1, 1, 0.25f }, colorAtPos;
    vec4_t startColor;
    int indent = BAR_BORDERSIZE;

    memcpy(startColor, startColorIn, sizeof(startColor));

    if ((flags & CG_FILLEDBAR_FILLCOLOR) && bgColor) {
        memcpy(backgroundcolor, bgColor, sizeof(backgroundcolor));
    }

    if (!(flags & CG_FILLEDBAR_NO_ALPHA_FADE)) {
        startColor[3] *= cg_hudAlpha.value;
        if (endColor) {
            endColor[3] *= cg_hudAlpha.value;
        }
        backgroundcolor[3] *= cg_hudAlpha.value;
    }

    if (flags & CG_FILLEDBAR_BLEND_COLOR3) {
        colorAtPos[0] = frac * endColor[0] + (1 - frac) * startColor[0];
        colorAtPos[1] = frac * endColor[1] + (1 - frac) * startColor[1];
        colorAtPos[2] = frac * endColor[2] + (1 - frac) * startColor[2];
        colorAtPos[3] = frac * endColor[3] + (1 - frac) * startColor[3];
    }

    // background
    if (flags & CG_FILLEDBAR_FILLCOLOR) {
        // draw background at full size and shrink the remaining box to fit
        // inside with a border.
        CG_FillRect(x, y, w, h, backgroundcolor);

        if (flags & CG_FILLEDBAR_NO_INSET) {
            // fill the whole box (no border)
        } else if (flags & CG_FILLEDBAR_INSET_VERT) {
            indent *= 3;
            y += indent;
            h -= (2 * indent);
        } else {
            x += indent;
            y += indent;
            w -= (2 * indent);
            h -= (2 * indent);
        }
    }

    // adjust for horiz/vertical and draw the fractional box
    if (flags & CG_FILLEDBAR_VERTICAL) {
        if (flags & CG_FILLEDBAR_ANCHOR_END) {
            y += (h * (1 - frac));
        } else if (flags & CG_FILLEDBAR_ANCHOR_CENTER) {
            y += (h * (1 - frac) / 2);
        }

        if (flags & CG_FILLEDBAR_BLEND_COLOR3) {
            CG_FillRect(x, y, w, h * frac, colorAtPos);
        } else {
            CG_FillRect(x, y, w, h * frac, startColor);
        }
    } else {
        if (flags & CG_FILLEDBAR_ANCHOR_END) {
            x += (w * (1 - frac));
        } else if (flags & CG_FILLEDBAR_ANCHOR_CENTER) {
            x += (w * (1 - frac) / 2);
        }

        if (flags & CG_FILLEDBAR_BLEND_COLOR3) {
            CG_FillRect(x, y, w * frac, h, colorAtPos);
        } else {
            CG_FillRect(x, y, w * frac, h, startColor);
        }
    }
}
