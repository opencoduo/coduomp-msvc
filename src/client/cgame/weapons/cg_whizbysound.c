#include "../client_recovered.h"
#include "../globals.h"
#include <math.h>

enum { CG_WHIZBY_ENTITYNUM_WORLD = 1022 };

#define DotProduct(x, y) ((x)[0] * (y)[0] + (x)[1] * (y)[1] + (x)[2] * (y)[2])
#define VectorSubtract(a, b, c) ((c)[0] = (a)[0] - (b)[0], (c)[1] = (a)[1] - (b)[1], (c)[2] = (a)[2] - (b)[2])
#define VectorCopy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2])
#define VectorMA(v, s, b, o) ((o)[0] = (v)[0] + (b)[0] * (s), (o)[1] = (v)[1] + (b)[1] * (s), (o)[2] = (v)[2] + (b)[2] * (s))

// Source: uo_cgame_mp_x86.dll 0x300480f0..0x30048259
//
// CG_WhizbySound — play the "whizby" bullet fly-by sound near the listener
// when a shot's trajectory passes close to the current view origin.
// The prior caller-guess
// decl name "CG_TracerMuzzleFlashDist" is also superseded — the bytes prove no
// "distance" is returned (the function is void) and the emitted effect is a sound,
// not a muzzle flash. The name is derived from behavior + the emitted sound handle:
//   * the sole caller CG_BulletTrajectoryEffects (0x30048d60) passes impactOrigin (EAX) and the
//     shot muzzle point (EBX);
//   * the geometry projects the view origin onto the shot ray and gates on close
//     approach to the listener;
//   * the played sound handle read from 0x3044c1e4 is registered from the string
//     "whizby" (0x30078590, RegisterSound trap 0xc3 at 0x3002b943), so this is the
//     bullet fly-by ("whizby") sound.
// The Mac cgame symbol CG_WhizbySound has the identical two named direct callees,
// providing an independent cross-architecture name match.
//
// Register-argument ABI (proven from the bytes and the caller's LEA sequence, not
// cdecl): the impact-origin pointer arrives in EAX and the muzzle-point pointer in
// EBX (both caller-set; EBX is used without ever being loaded in this function).
// No stack arguments; plain RET. Modeled as two const vec3_t.
//
// Callees (identities reused per provisional-decl policy, call shapes re-derived
// from these bytes):
//   0x30049920 VectorNormalize2(const vec3_t in, vec3_t out): in=EDI=&diff,
//     out=ESI=&dir; the FSTP ST0 at 0x3004811e discards its returned length.
//   0x3002ca80 CG_PlaySoundAliasByName(void *channelObj, const char *soundName,
//     int entityNum): ECX=channelObj=&emitPoint, EAX=soundName=whizby handle,
//     pushed stack arg=0x3fe (the entity/loop number). The result is discarded.
//
// .rdata float constants (dumped via objdump -s -j .rdata; never guessed):
//   0x3007bec8 = 140.0f   (max close-approach distance to the listener)
//   0x3007bf00 =  16.0f   (pull-back along the ray for the emit point)
//   0x3007bffc = -64.0f   (t + 64 forward-clearance term)
//   0x3007c000 =  64.0f   (min projection t along the ray)
//
// Globals:
//   0x30487a90/94/98 = cg.refdef.vieworg (the current view/listener origin vec3).
//   0x3044c1e4       = the registered "whizby" sound handle (soundName arg).

/*
 * Plays the whizby alias 16 units short of the point where the shot passes
 * closest to the view, when that point lies on the shot (with 64 units of
 * clearance at both ends) within 140 units of the view. The closest point is
 * its own vector (retail re-LEAs its address for the sound call).
 */
void CG_WhizbySound(const vec3_t muzzle, const vec3_t impactOrigin)
{
    vec3_t forward;
    vec3_t dir;
    vec3_t delta;
    vec3_t toView;
    vec3_t point;
    vec3_t offset;
    float t;
    float dist;

    VectorSubtract(impactOrigin, muzzle, delta);
    VectorNormalize2(delta, forward);
    /* The direction copy made before toView sets retail's x87 operand order:
     * the view differences are consumed by FMUL dir (0x3004813a..0x3004814c) and
     * the VectorMA lanes load t first (0x30048196); MSVC propagates the copy. */
    VectorCopy(forward, dir);
    VectorSubtract(cg.refdef.vieworg, muzzle, toView);
    t = DotProduct(toView, dir);
    if (t < 64) {
        return;
    }
    if (t - -64 > DotProduct(dir, delta)) {
        return;
    }
    VectorMA(muzzle, t, dir, point);
    VectorSubtract(point, cg.refdef.vieworg, offset);
    dist = sqrt(DotProduct(offset, offset));
    if (dist > 140) {
        return;
    }
    point[0] -= dir[0] * 16;
    point[1] -= dir[1] * 16;
    point[2] -= dir[2] * 16;
    CG_PlaySoundAliasByName(CG_WHIZBY_ENTITYNUM_WORLD, point, cgs.media.soundWhizby);
}
