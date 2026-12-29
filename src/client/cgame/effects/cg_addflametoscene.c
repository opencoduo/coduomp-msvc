// Source: uo_cgame_mp_x86.dll 0x300268e0..0x300272ac
//
// CG_AddFlameSpriteToScene (0x300268e0) — add one flame or smoke billboard (RTCW
// CG_AddFlameSpriteToScene shape). Refreshes the flame clock, probes for flame
// damage, pulls the local player's own flame towards the camera, rejects sprites
// behind or inside the camera, and submits a four-vertex poly.
//
// ABI: cdecl (f, lifeFrac, alpha, flag); the chunk lives in EBP.
// Machine-code facts:
//   - /GS unit: the verts array is protected by the cookie.
//   - The colour ramp narrows pow() to float before its float scale.
//   - verts[1..3] are struct copies of verts[0] once its colour is set.

#include "reference_client_crt.h"
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"
#include "client/math/client_math.h"

#include <math.h>
#include <stdlib.h>

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

#define FLAME_KIND_IGNITION 1
#define FLAME_KIND_BLUE 2
#define FLAME_KIND_NONE 3
#define FLAME_KIND_SMOKE 5
#define FLAME_OWNER_UNSET -1
#define FLAME_DAMAGE_CHANCE 5
#define FLAME_DAMAGE_LIFE 0.9f
#define FLAME_SPRITE_WORLD 1
#define FLAME_CAMERA_GAP 20.0f
#define FLAME_CENTER_DROP 20.0f
#define FLAME_MIN_RADIUS 0.5f
#define FLAME_VIEW_DIST 1024
#define FLAME_NEAR_SPRITES 50
#define NUM_FLAME_SPRITES 43
#define FLAME_LIFT_MAX_RADIUS 72.5f
#define FLAME_LIFT_SCALE 0.55f
#define FLAME_LIFT_BIAS 8.8f
#define SMOKE_FRAME_SCALE 0.7
#define SMOKE_FRAME_BASE 20
#define SMOKE_ALPHA_SCALE 76.5f
#define SMOKE_LIFE_MAX 0.4f
#define SMOKE_YOUTH_MAX 0.15f
#define SMOKE_LIFT_SCALE 0.65f
#define SMOKE_DENSITY_DIV 140.0f


void CG_AddFlameSpriteToScene(flameChunk_t *f, float lifeFrac, float alpha, int flag)
{
    int rollAngle;
    vec3_t point, vec, angles, end;
    float radius, sdist, ofs, fade;
    int frameNum, smokeFrame, i;
    unsigned char alphaChar;
    polyVert_t verts[4];

    if (f->kind == FLAME_KIND_NONE) {
        return;
    }

    CG_UpdateFlameTime();

    if (alpha < 0) {
        return; // we dont want to see this
    }
    if (f->kind == FLAME_KIND_IGNITION) {
        return;
    }

    if ((f->kind != FLAME_KIND_BLUE || f->ownerSentinel == FLAME_OWNER_UNSET) && !(rand() % FLAME_DAMAGE_CHANCE) && f->lifeFraction < FLAME_DAMAGE_LIFE) {
        CG_FlameDamage(f->ownerClientNum, f->worldPos, f->radius, f);
    }

    /* Mac 0x63684..0x636a4: each arm converts and stores its own roll
     * (fctiwz per arm). The two assignments, not a ternary, give retail's
     * rollAngle home below angles (0x300269c9, 0x30026dc8). */
    if (flag == FLAME_SPRITE_WORLD) {
        rollAngle = f->radiusBaseA;
    } else {
        rollAngle = f->radiusBaseB;
    }
    radius = f->radius * 0.5f;
    VectorCopy(f->worldPos, point);
    if (f->centerOffset[0] != 0 || f->centerOffset[1] != 0 || f->centerOffset[2] != 0) {
        if (f->centerOffset[2] < 0) {
            point[2] -= (float)fabs(f->centerOffset[2]) * FLAME_CENTER_DROP;
        }
    }

    // move our own flame towards the camera
    VectorSubtract(point, cg.refdef.vieworg, vec);
    sdist = VectorNormalize(vec);
    ofs = (radius < sdist) ? -radius : -sdist - FLAME_CAMERA_GAP;
    if (f->ownerClientNum == cg.snap->ps.psClientNum) {
        VectorMA(point, ofs, vec, point);
        radius *= 1.0f + ofs / sdist;
    }
    if (radius < FLAME_MIN_RADIUS) {
        radius = FLAME_MIN_RADIUS;
    }

    fade = __max(f->lifeFraction - 0.5f, 0);
    alphaChar = (float)pow(1.0f - fade * 2, 1.0) * 80 + 20;

    if (f->kind == FLAME_KIND_SMOKE) {
        verts[0].modulate[0] = alphaChar * (249 / 255.0f);
        verts[0].modulate[1] = alphaChar * (239 / 255.0f);
        verts[0].modulate[2] = alphaChar * (219 / 255.0f);
        verts[0].modulate[3] = alpha * SMOKE_ALPHA_SCALE;
    } else if (f->kind == FLAME_KIND_BLUE && f->ownerSentinel == FLAME_OWNER_UNSET) {
        verts[0].modulate[0] = __min(f->lifeFraction * 2, 1.0f) * 255;
        verts[0].modulate[1] = __min(f->lifeFraction * 2, 1.0f) * 255;
        verts[0].modulate[2] = __min(f->lifeFraction * 2, 1.0f) * 255;
        verts[0].modulate[3] = 255;
    } else {
        verts[0].modulate[0] = 255;
        verts[0].modulate[1] = 255;
        verts[0].modulate[2] = 255;
        verts[0].modulate[3] = 255;
    }
    if (f->kind != FLAME_KIND_SMOKE && cg_rFullscreenCvar.integer && cg_rOverbrightBitsCvar.integer) {
        verts[0].modulate[0] >>= 1;
        verts[0].modulate[1] >>= 1;
        verts[0].modulate[2] >>= 1;
    }
    verts[1] = verts[0];
    verts[2] = verts[0];
    verts[3] = verts[0];

    // reject sprites behind the camera
    VectorMA(cg.refdef.vieworg, FLAME_VIEW_DIST, cg.refdef.viewaxis[0], end);
    ProjectPointOntoVector(point, cg.refdef.vieworg, end, angles);
    VectorSubtract(angles, cg.refdef.vieworg, vec);
    sdist = VectorNormalize(vec);
    if (sdist == 0) {
        return;
    }
    if (DotProduct(cg.refdef.viewaxis[0], vec) < 0) {
        return;
    }
    if (sdist < f->radius && cg_flameDamageBillboardCount++ > FLAME_NEAR_SPRITES) {
        return;
    }

    if (cg_flameSpriteViewRelative) {
        vectoangles(cg.refdef.viewaxis[0], angles);
        angles[2] = rollAngle;
        AngleVectors(angles, NULL, cg_flameSpriteRight, cg_flameSpriteUp);
    } else {
        VectorCopy(cg_flameSpriteSrcRight, cg_flameSpriteRight);
        VectorCopy(cg_flameSpriteSrcUp, cg_flameSpriteUp);
    }

    {
        // a named negated radius keeps retail's `fld up[i]; fmul st,st(k)` on every
        // lane (0x30026e73); the inline `-radius` is a CSE temporary loaded first
        float negRadius = -radius;

        VectorMA(point, negRadius, cg_flameSpriteUp, point);
        VectorMA(point, negRadius, cg_flameSpriteRight, point);
    }
    VectorCopy(point, verts[0].xyz);
    verts[0].st[0] = 0;
    verts[0].st[1] = 0;

    VectorMA(point, radius * 2, cg_flameSpriteUp, point);
    VectorCopy(point, verts[1].xyz);
    verts[1].st[0] = 0;
    verts[1].st[1] = 1;

    VectorMA(point, radius * 2, cg_flameSpriteRight, point);
    VectorCopy(point, verts[2].xyz);
    verts[2].st[0] = 1;
    verts[2].st[1] = 1;

    VectorMA(point, -radius * 2, cg_flameSpriteUp, point);
    VectorCopy(point, verts[3].xyz);
    verts[3].st[0] = 1;
    verts[3].st[1] = 0;

    frameNum = (int)floor(lifeFrac * NUM_FLAME_SPRITES);
    if (frameNum < 0) {
        frameNum = 0;
    } else if (frameNum > NUM_FLAME_SPRITES - 1) {
        frameNum = NUM_FLAME_SPRITES - 1;
    }

    /* Mac 0x63d38: CG_FlameSmokeParticle(f) behind an emitScatterIndex test
     * against a global not yet identified; the empty callee leaves no code. */
    if (f->emitScatterIndex) {
        CG_FlameSmokeParticle(f);
    }

    // lift the sprite so its base sits on the flame
    for (i = 0; i < 4; i++) {
        verts[i].xyz[2] = verts[i].xyz[2] + __min(radius, FLAME_LIFT_MAX_RADIUS) * FLAME_LIFT_SCALE - FLAME_LIFT_BIAS;
    }

    if (frameNum < NUM_FLAME_SPRITES) {
        if (flag == FLAME_SPRITE_WORLD) {
            if (f->overrideMaterial) {
                trap_R_AddPolyToScene(f->overrideMaterial, 4, verts);
                return;
            }
            trap_R_AddPolyToScene(cg_flameFireMaterials[frameNum], 4, verts);
            return;
        }

        smokeFrame = frameNum * SMOKE_FRAME_SCALE + SMOKE_FRAME_BASE;
        if (smokeFrame < NUM_FLAME_SPRITES) {
            // smoke rises as it ages
            // pow stays inside the per-vertex expression, as the Mac body calls it per
            // pass; LTCG hoists it and keeps retail's rolled loop and product order.
            // The clamp argument is written inline: a named local lets MSVC thread
            // the second __max test, which retail repeats (0x300271c5). The outer
            // no-op cast keeps the youth factor live for a second use (`fld st(1)`
            // at 0x30027217) instead of consuming it.
            for (i = 0; i < 4; i++) {
                verts[i].xyz[2] += (float)((float)(__min(__max(1.0f - f->lifeFraction - 0.5f, 0), SMOKE_LIFE_MAX) / SMOKE_LIFE_MAX) * (float)(__min(f->lifeFraction, SMOKE_YOUTH_MAX) / SMOKE_YOUTH_MAX) * radius * SMOKE_LIFT_SCALE * (pow(f->smokeDensityRate / SMOKE_DENSITY_DIV, 1.0) + 0.5));
            }
            trap_R_AddPolyToScene(cg_flameFireMaterials[smokeFrame], 4, verts);
        }
    }

    VectorCopy(f->worldPos, cg_flameLastSpritePos);
}
