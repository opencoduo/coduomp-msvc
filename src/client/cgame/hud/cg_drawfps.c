// Source: uo_cgame_mp_x86.dll 0x30018090..0x30018727
//
// CG_DrawFPS — the cgame frame-timing + renderer performance overlay. It is the
// right-aligned debug HUD that shows the fps line and, when the stats detail level
// is high enough, the renderer counters (tris / verts / prims / ents / memory /
// draw-calls). Takes the current vertical text position `y` (float, the sole stack
// argument), draws each line right-justified at x = 620, advancing `y` downward,
// and returns the updated `y` (float in ST0) so the caller can continue the HUD
// column below it.
//
// This
// routine registers no shader and draws no reticle/scope 2D pic; it maintains a
// 32-sample frame-time ring and prints renderer statistics via va() + the glyph
// string helpers. The behavior — %ifps(...) frame timing plus "%i/%i tris",
// "%i vert", "%i prim", "%i ents", "%.2f/%.2f/%.2f mb", "%.2f dc" — is the classic
// id-Tech / CoD renderer-stats (r_speeds-style) overlay. The Mac cgame symbol
// CG_DrawFPS has the identical three named direct callees (CG_DrawBigString,
// CG_DrawSmallString, and va), resolving the source name.
//
// Data model (all resolved off this function's machine code; see globals.h):
//   cg_statsFrameTimes[32] (0x300a8438) — rolling per-frame elapsed-ms ring.
//   cg_statsFrameCount     (0x300a84bc) — running sample counter; <32 == warmup.
//   cg_statsPrevTimeMs     (0x300a84c0) — previous trap_Milliseconds() snapshot.
//   cg_rendererStats       (0x300a84c4) — renderer_frame_statistics_t, filled via CG_R_TRACK_STATISTICS.
//   cg_drawFPS.integer      (0x3044f18c) — detail level; >1 enables the detailed lines.
//
// Callees / traps:
//   cgame_syscall(CG_MILLISECONDS)            -> trap_Milliseconds() engine ms.
//   cgame_syscall(CG_R_TRACK_STATISTICS, &stats)  -> fill cg_rendererStats.
//   va(fmt, ...)               (0x3004e8a0) — ring-buffer string formatter.
//   CG_DrawBigString  (0x3001cf10)      — 16px glyph draw (fps line).
//   CG_DrawSmallString(0x3001cff0)      — 8px glyph draw (detailed lines).
//
// Machine-code notes / self-check (each branch, width, sign, x87 op, const checked):
//   - Ring update (0x30018090..0x300180e2): sample = trap_Milliseconds() -
//     cg_statsPrevTimeMs; cg_statsPrevTimeMs = now. idx = cg_statsFrameCount, then
//     idx &= 0x8000001f as a SIGNED mod-32 (AND keeps sign bit; if negative,
//     DEC/OR 0xffffffe0/INC restores the two's-complement remainder). Store
//     cg_statsFrameTimes[idx] = sample; cg_statsFrameCount++; if the new count < 32
//     (JL 0x3001871d) bail early, returning the unchanged `y`.
//   - fps aggregate (0x300180e8..0x30018146): a single pass sums every sample into
//     `sum` and tracks the min (EDX, seeded 0x7fffffff, kept via CMP/JLE) and max
//     (ESI, seeded 0, kept via CMP/JGE) frame time. The unrolled loop reads 4
//     samples per +0x10 step over the 32-entry array.
//   - avgMs = sum * (1/32) (FMUL 0x3007bf3c = 0.03125f) held in a scratch.
//   - jitter (0x30018170..0x300181ec): second unrolled pass accumulates
//     Sum |sample - avgMs| (FSUB avgMs; FABS; FADDP), then avgDeviation =
//     that * (1/32); FISTP -> jitterInt.
//   - clamps: if sum==0 sum=1; if min<=0 min=1 (avoid divide-by-zero).
//   - display integers via FISTP (round-to-nearest, the tiny +2^-30 double bias at
//     0x3007be50 is a negligible rounding nudge; modeled with rint):
//       fpsInt  = rint(32000.0f / sum)            (FDIVR 0x3007c044 = 32000.0f)
//       minStat = rint(1000.0f / (float)max)  (FDIVR 0x3007be88 = 0x447a0000 = 1000.0f)
//       maxStat = rint(1000.0f / (float)min)  (FDIVR 0x3007be88 = 0x447a0000 = 1000.0f)
//     printed as va("%ifps(%i-%i,%i)", fpsInt, minStat, maxStat, jitterInt).
//   - each line is drawn right-justified: x = 620.0f - visibleLen*cellW, where
//     visibleLen counts glyphs skipping id-Tech "^<digit>" color escapes (the inline
//     loop at each 0x...5e/0x30/0x39 compare), cellW = 16.0f for the big fps line
//     (0x3007bf00) and 8.0f for the small detailed lines (0x3007be08 = 0x41000000).
//     `y` advances by 2.0f then +20.0f after the fps line, and by 1.0f then +16.0f
//     after each small line (the FADD constants 0x3007bce4 (2.0f) / 0x3007be04
//     (0x41a00000 = 20.0f) and 0x3007bce0 (1.0f) / 0x3007bf00 (16.0f)).
//   - tris line: indexCount/3 and drawnIndexCount/3 (IMUL 0x55555556 = signed /3).
//   - mb line: three byte counts * 2^-20 (FMUL 0x3007c03c = 9.5367431640625e-07 =
//     1/1048576), printed as doubles ("%.2f/%.2f/%.2f mb  "); the middle size is
//     (imageMemory - lightmapMemory).
//   - dc line (0x30018670..0x30018705) is drawn only if cg_rendererStats.overdrawRatio
//     != 0.0f (FUCOMPP against 0.0f at 0x3007bcec; TEST AH,0x44 / JNP skips on
//     ordered equality only; unordered values continue into the draw path); its
//     value is printed as a double ("%.2f dc  ").
//   - both exit paths reload `y` into ST0 (the float return value).

#include <limits.h>
#include <math.h>

#include "../client_recovered.h"
#include "../globals.h"


/* trap id 6: no-argument engine-milliseconds query (see CG_MILLISECONDS in
 * client_recovered.h). Named by proven role at this call site. */
/* NOT_FROM_ORIGINAL_SOURCE: inline native-width adapter for the original direct
 * CG_MILLISECONDS syscall and its signed target-dword return. */
#define FPS_FRAMES 32

/* Quake 3 CG_DrawFPS, extended with the frame-time spread, the jitter and
 * the renderer statistics lines (cg_drawFPS > 1). */
float CG_DrawFPS(float y)
{
    char *s;
    int w;
    int i, t, frameTime;
    int total, minTime, maxTime;
    float avg, d, dev;
    int fps, minFps, maxFps, jitter;

    t = trap_Milliseconds();
    frameTime = t - cg_statsPrevTimeMs;
    cg_statsPrevTimeMs = t;

    minTime = 0x7fffffff;
    maxTime = 0;
    cg_statsFrameTimes[cg_statsFrameCount % FPS_FRAMES] = frameTime;
    cg_statsFrameCount++;
    if (cg_statsFrameCount >= FPS_FRAMES) {
        total = 0;
        for (i = 0; i < FPS_FRAMES; i++) {
            total += cg_statsFrameTimes[i];
            if (minTime > cg_statsFrameTimes[i]) {
                minTime = cg_statsFrameTimes[i];
            }
            if (maxTime < cg_statsFrameTimes[i]) {
                maxTime = cg_statsFrameTimes[i];
            }
        }
        avg = total / (float)FPS_FRAMES;

        dev = 0;
        for (i = 0; i < FPS_FRAMES; i++) {
            d = (float)fabs(cg_statsFrameTimes[i] - avg);
            dev += d;
        }
        dev = dev / (float)FPS_FRAMES;

        if (!total) {
            total = 1;
        }
        if (minTime <= 0) {
            minTime = 1;
        }

        fps = Script_RoundToNearestInt(32000.0f / total);
        minFps = Script_RoundToNearestInt(1000.0f / maxTime);
        maxFps = Script_RoundToNearestInt(1000.0f / minTime);
        jitter = Script_RoundToNearestInt(dev);
        s = va("%ifps(%i-%i,%i)", fps, minFps, maxFps, jitter);
        w = Q_DrawStrlen(s);
        CG_DrawBigString(620 - w * 16.0f, y + 2, s, 1.0f);
        y += 20;

        if (cg_drawFPS.integer > 1) {
            trap_R_TrackStatistics(&cg_rendererStats);

            s = va("%i/%i tris", cg_rendererStats.indexCount / 3, cg_rendererStats.drawnIndexCount / 3);
            w = Q_DrawStrlen(s);
            CG_DrawSmallString(620 - w * 8.0f, y + 1, s, 1.0f);
            y += 16;

            s = va("%i vert", cg_rendererStats.vertexCount);
            w = Q_DrawStrlen(s);
            CG_DrawSmallString(620 - w * 8.0f, y + 1, s, 1.0f);
            y += 16;

            s = va("%i prim", cg_rendererStats.drawCallCount);
            w = Q_DrawStrlen(s);
            CG_DrawSmallString(620 - w * 8.0f, y + 1, s, 1.0f);
            y += 16;

            s = va("%i ents", cg_rendererStats.entityCount);
            w = Q_DrawStrlen(s);
            CG_DrawSmallString(620 - w * 8.0f, y + 1, s, 1.0f);
            y += 16;

            s = va("%.2f/%.2f/%.2f mb  ", cg_rendererStats.textureMemory / (1024.0f * 1024.0f),
                   (cg_rendererStats.imageMemory - cg_rendererStats.lightmapMemory) / (1024.0f * 1024.0f),
                   cg_rendererStats.imageMemory / (1024.0f * 1024.0f));
            w = Q_DrawStrlen(s);
            CG_DrawSmallString(620 - w * 8.0f, y + 1, s, 1.0f);
            y += 16;

            if (cg_rendererStats.overdrawRatio != 0) {
                s = va("%.2f dc  ", cg_rendererStats.overdrawRatio);
                w = Q_DrawStrlen(s);
                CG_DrawSmallString(620 - w * 8.0f, y + 1, s, 1.0f);
                y += 16;
            }
        }
    }

    return y;
}
