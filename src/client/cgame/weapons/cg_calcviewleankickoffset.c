// Source: uo_cgame_mp_x86.dll 0x30045230..0x3004547e
//
// CG_CalculateWeaponPosition(vec3_t out) — build the per-frame first-person
// view/weapon positional offset into the caller's scratch vec3 `out` (passed in
// EAX -> EDI). The offset is the sum of three contributions, all evaluated in the
// view-effect spin frame, then the aim-down-sight (ADS) view offset is derived
// from the finished point:
//   1. a procedural lean sway (envelope of the interpolated player lean fraction,
//      faded out as ADS zoom increases),
//   2. the current weapon-movement view angles (via CG_CalculateWeaponPosition_BasePosition), plus a fixed
//      per-frame Y/Z view-kick nudge, and
//   3. a time-based recoil bump on Z (rise over the first 150 ms after the last
//      impact event, then decay over the following 300 ms).
// Finally CG_CalculateWeaponPosition_SaveOffsetMovement projects the finished point to cg.adsViewOffset.
//
// The body contains zero info-string / key-value work: no strings, no BIG_INFO_
// STRING buffer, no character scanning. It is dense x87 float math (three FSINCOS
// rotations, a vec3 accumulation, three CG view-math callees, a recoil time
// envelope) writing a vec3 through EDI. The name here is provisional-by-role
// (derived from the dataflow: lean-sway + weapon-movement + recoil into a view
// offset); the exact original CoD symbol is unproven.
//
// ABI: the output vec3 arrives in EAX (the sole caller FUN_30046570 at 0x300466a2
// does `LEA EAX,[ESP+0xfc]` over a stack vec3 it just zeroed with STOSD.REP, then
// CALL). The function copies EAX->EDI and uses EDI as the in/out vec3 for the whole
// body; it also re-zeroes [EDI]/[EDI+4]/[EDI+8] at entry. Plain RET, no stack-arg
// cleanup (register-arg ABI). Modeled here as a normal vec3_t out-parameter.
//
// -------------------------------------------------------------------------------
// Machine-code trace (behavior-affecting), constants dumped from .rdata via
// `objdump -s -j .rdata` (exact):
//   0x3007bce0 = 0x3f800000 =   1.0f
//   0x3007bce4 = 0x40000000 =   2.0f    (envelope: 2.0 - fabs)
//   0x3007bcec = 0x00000000 =   0.0f    (== / seed compares)
//   0x3007bd70 = 0x3c8efa35 =   0.017453292f  (DEG2RAD = PI/180)
//   0x3007bdb0 = 0xbf800000 =  -1.0f    (dir sign flips)
//   0x3007be58 = 0x3e800000 =   0.25f   (recoil scale)
//   0x3007c084 = 0x43160000 = 150.0f    (recoil rise divisor)
//   0x3007c088 = 0x43960000 = 300.0f    (recoil decay divisor)
//   0x3007c08c = 0x3fcccccd =   1.6f    (lean-sway push scale)
//
// Globals:
//   0x30483208  leanFraction  (float bits; interpolated playerState lean fraction,
//                              written by CG_InterpolatePlayerState 0x3003564c as
//                              u32_from_f — read here as a float)
//   0x304832a4  cg.predictedPlayerState.adsFraction  (ADS zoom fraction in [0,1])
//   0x30487af0/af4  the fixed per-frame Y/Z view-kick nudge (floats; reset to 0
//                   each frame by 0x30034d40, accumulated elsewhere)
//   0x304879e0  the last impact-event kick magnitude (float; set by CG_EntityEvent)
//   0x304879e4  the cg.time stamp paired with that kick magnitude
//   0x304831b0  cg.time
//
//   30045230 FLD 0.0                                  ; (seed, popped by first FUCOMPP)
//   3004523e MOV [EDI+8]=[EDI+4]=[EDI]=0              ; zero the output vec3
//   30045246 FLD lean ; FUCOMPP 0.0 ; JNP skip        ; if (lean == 0.0) skip math
//   30045259 FLD ads ; FCOMP 1.0 ; JP skip            ; if (ads >= 1.0) skip math   [do-math iff ads<1.0]
//   30045270 EAX=lean ; AND 0x7fffffff -> fabs(lean)
//   30045284 FLD 2.0 ; FSUB fabs(lean) ; FMUL lean    ; envelope=(2-|lean|)*lean -> [+20]
//   300452a2 FLD env ; FADD ST0 ; FSUBR 0.0           ; -2*env -> [+34]  (== ang for sincos #2, in "deg")
//   300452b2 FLD 1.0 ; FSUB ads ; FMUL env ; FMUL 1.6 ; push=(1-ads)*env*1.6 -> [+20] (overwrites env slot)
//   300452cc FLD 0.0 ; FMUL DEG2RAD -> [+1c]          ; ang #? seed 0
//   ... three FSINCOS blocks over [+24],[+24],[+24] producing sin/cos into scratch
//   300453a8 out[0] += push * dirx                    ; FADD [EDI]  / FSTP [EDI]
//   300453b4 out[1] += push * diry                    ; FADD [EDI+4]/ FSTP [EDI+4]
//   300453c2 out[2] += push * dirz                    ; FADD [EDI+8]/ FSTP [EDI+8]
//   300453d0 CALL 0x30045070  CG_CalculateWeaponPosition_BasePosition(out)      ; out += weapon-movement angles
//   300453d5 out[1] -= af0 ; out[2] += af4            ; fixed per-frame view-kick nudge
//   300453de PUSH EDI ; CALL 0x300450e0               ; CG_CalculateWeaponPosition_ToWorldPosition(out)
//   300453f3 EAX = cg.time - kickTime                 ; ms since last impact event
//   30045401 CMP EAX,0x96 ; JGE                        ; 150 ms rise window
//   3004540c out[2] += (float)elapsed * kick * 0.25 / 150.0 ; then CG_CalculateWeaponPosition_SaveOffsetMovement(out); RET
//   3004543c CMP EAX,0x1c2 ; JGE 0x30045472            ; 450 ms total window
//   30045443 out[2] += (float)(450-elapsed)*kick*0.25/300.0 ; decay
//   30045472 MOV ECX,EDI ; CALL 0x300451a0             ; CG_CalculateWeaponPosition_SaveOffsetMovement(out); RET
//
// BOTH the yaw (block #1) and mid (block #2) sincos phases are a literal 0 (they
// reload slot [esp+0x1c] which was set to 0.0*DEG2RAD at 0x300452cc-d8 and copied
// via edx at 0x300452fa); only the pitch phase (-2*envelope*DEG2RAD, 0x3004533a)
// is nonzero. So the emitted direction collapses to (0, -cos(pitch), -sin(pitch)) --
// a pure Y/Z-plane rotation -- exactly as in the sibling AddLeanToPosition
// (0x3004f370): the two share the identical (2-|x|)*x envelope + sincos-direction
// idiom, differing only in phase/scale source and the -Y-forward sign convention.
// -------------------------------------------------------------------------------

#include <math.h>
#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

/* Retained 0x30044cc0 (recovered_math_transform_leaves.c); the Mac caller
 * CG_CalculateWeaponPosition calls it as CG_CalculateWeaponPosition_SwayMovement. */
void CG_CalculateWeaponPosition_SwayMovement(vec3_t angles);

/* PI/180 — the DEG2RAD constant at 0x3007bd70 (0x3c8efa35). */
#define CG_DEG2RAD 0.017453292f

void CG_CalculateWeaponPosition(vec3_t out)
{
    vec3_t angles;
    vec3_t right;
    int32_t elapsed;

    out[0] = out[1] = out[2] = 0.0f;

    /* Lean sway, faded out by ADS. The roll is spelled as a subtraction from
     * zero (retail 0x300452a8 FSUBR 0.0, not FCHS). */
    if (cg.predictedPlayerState.leanFraction != 0.0f && cg.predictedPlayerState.adsFraction < 1.0f) {
        float lean;
        float scale;

        lean = GetLeanFraction(cg.predictedPlayerState.leanFraction);
        angles[2] = 0.0f - lean * 2.0f;
        angles[0] = 0.0f;
        angles[1] = 0.0f;
        scale = (1.0f - cg.predictedPlayerState.adsFraction) * lean * 1.6f;
        AngleVectors(angles, NULL, right, NULL);
        out[0] = right[0] * scale + out[0];
        out[1] = right[1] * scale + out[1];
        out[2] = right[2] * scale + out[2];
    }

    CG_CalculateWeaponPosition_BasePosition(out);
    CG_CalculateWeaponPosition_SwayMovement(out);
    CG_CalculateWeaponPosition_ToWorldPosition(out);

    /* Impact view kick: rise over 150 ms, decay over the next 300 ms. */
    elapsed = cg.time - cg.landTime;
    if (elapsed < 150) {
        out[2] += (float)elapsed * cg.landChange * 0.25f / 150.0f;
    } else if (elapsed < 450) {
        out[2] += (float)(450 - elapsed) * cg.landChange * 0.25f / 300.0f;
    }

    CG_CalculateWeaponPosition_SaveOffsetMovement(out);
}
