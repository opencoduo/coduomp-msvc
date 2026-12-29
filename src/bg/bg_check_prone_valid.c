#include "bg_pmove.h"
#include "bg_prone_services.h"

#include "math/q_math.h"

#include <math.h>
#include <stdint.h>

// Sources: uo_cgame_mp_x86.dll 0x30006e10..0x3000812a;
//          uo_game_mp_x86.dll  0x20006bf0..0x20007ed7;
//          game.mp.uo.i386.so  RVA 0x2162c..0x22ff2.
//
// BG_CheckProneValid validates a proposed prone body against two caller-supplied
// trace callbacks. The same-module cgame_mp PPC symbol identifies the routine;
// its call graph (PM_VerifyPronePosition, PM_UpdatePronePitch, BG_CheckProne),
// 17-argument shape, three float outputs, and prone constants prove the mapping.
//
// The Windows cgame and game modules retain the same computation and control
// flow apart from their diagnostic-call boundary. Linux retains the same
// decisions with the localized unoptimized spill graphs identified below.
// Each module's bg_prone_services.h names its diagnostic cvars, draw calls
// and color objects; the complete Win32 game body is the binary-matching target.

#define BG_PRONE_CONTENTS_DEFAULT ((uint32_t)0x00810031u)
#define BG_PRONE_CONTENTS_ALT     ((uint32_t)0x00820011u)
#define BG_PRONE_BLOCKING_CONTENTS CONTENTS_WATER

#define BG_PRONE_TRACE_RADIUS             6.0f
#define BG_PRONE_REVERSE_YAW            180.0f
#define BG_PRONE_INITIAL_PROBE_HEIGHT    10.0f
#define BG_PRONE_CLEARANCE_HEIGHT         8.0f
#define BG_PRONE_FORWARD_CLEARANCE       38.0f
#define BG_PRONE_FORWARD_PROBE           24.0f
#define BG_PRONE_CLEARANCE_MARGIN         2.0f
#define BG_PRONE_RAISED_RETRY_HEIGHT     22.0f
#define BG_PRONE_CONNECT_RETRY_HEIGHT    18.0f
#define BG_PRONE_GROUND_TRACE_SCALE       2.5f
#define BG_PRONE_MAX_SLOPE_RATIO         (-0.75f)
#define BG_PRONE_FRONT_DROP_SCALE         2.0f
#define BG_PRONE_REAR_TRACE_SCALE         1.5f
#define BG_PRONE_POINT_TRACE_HEIGHT       5.0f
#define BG_PRONE_MIDPOINT_SCALE           0.5f
#define BG_PRONE_TRACE_FULL_FRACTION      1.0f
#define BG_PRONE_GROUND_NORMAL_MIN_Z      0.7f
#define BG_PRONE_MAX_GROUND_DELTA        24.0
#define BG_PRONE_MIN_PITCH_DELTA        (-45.0f)
#define BG_PRONE_MAX_PITCH_DELTA         70.0f

/* The original expands every diagnostic-line gate at its use site, reloading
 * the module-owned cvar before forwarding the five drawing arguments. */
#define BG_PRONE_DEBUG_LINE(lineStart, lineEnd, lineColor) \
    do { \
        if (BG_PRONE_DEBUG_CVAR.integer) \
            BG_PRONE_DRAW_LINE((lineStart), (lineEnd), (lineColor), BG_PRONE_DEPTH_CVAR.integer, 1); \
    } while (0)

int BG_CheckProneValid(int clientNum, const vec3_t origin, float radius,
                       float height, float yaw, float *groundOffset,
                       float *pitchDown, float *pitchUp,
                       qboolean skipInitialTrace, qboolean allowFallback,
                       const vec3_t groundNormal, pm_trace_fn_t traceFunc,
                       pm_trace_fn_t traceDownFunc,
                       qboolean useAltContentMask, float proneLength,
                       qboolean checkForwardClearance,
                       pm_entity_type_fn_t entityTypeFunc)
{
    uint32_t contentMask;
    trace_t trace;
    vec3_t start;
    vec3_t end;
    vec3_t mins;
    vec3_t maxs;
    vec3_t delta;
    vec3_t forward;
    vec3_t right;
    vec3_t up;
    vec3_t rearHit;
    vec3_t middleHit;
    vec3_t frontHit;
    float traceHeight;
    float frontClearance;
    float slopeDrop;
    float groundTraceDepth;
    qboolean blockedForward = qfalse;

    /* Hard rejections return immediately; failed ground/connector checks
     * leave this block for the optional zero-output fallback. */
    do {
        /* 0x30006e16..0x30006ea1: show the complete proposed prone bounds. */
        mins[0] = -radius;
        mins[1] = -radius;
        mins[2] = 0.0f;
        mins[0] += origin[0];
        mins[1] += origin[1];
        mins[2] += origin[2];
        maxs[0] = radius;
        maxs[1] = radius;
        maxs[2] = height;
        maxs[0] += origin[0];
        maxs[1] += origin[1];
        maxs[2] += origin[2];
        if (BG_PRONE_DEBUG_CVAR.integer) {
            BG_PRONE_DRAW_BOX(mins, maxs, BG_PRONE_COLOR_MEDIUM_CYAN, BG_PRONE_DEPTH_CVAR.integer, 1);
        }

        /* NEG/SBB/AND/ADD at 0x30006ead..0x30006eb7 selects exactly these masks. */
        contentMask = useAltContentMask ? BG_PRONE_CONTENTS_ALT
                                        : BG_PRONE_CONTENTS_DEFAULT;

        /* 0x30006ec3..0x30006fe0: optional initial occupancy/entity probes. */
        if (skipInitialTrace == qfalse) {
            mins[0] = -radius;
            mins[1] = -radius;
            mins[2] = 0.0f;
            maxs[0] = radius;
            maxs[1] = radius;
            maxs[2] = height;
            start[0] = origin[0];
            start[1] = origin[1];
            start[2] = origin[2];
            end[0] = origin[0];
            end[1] = origin[1];
            end[2] = origin[2] + BG_PRONE_INITIAL_PROBE_HEIGHT;
            traceDownFunc(&trace, start, mins, maxs, end, clientNum,
                          (int32_t)contentMask);

            if ((((uint32_t)trace.contents & BG_PRONE_BLOCKING_CONTENTS) != 0u &&
                 trace.startsolid != 0) ||
                trace.allsolid != 0) {
                return 0;
            }

            if (entityTypeFunc != NULL) {
                end[0] = origin[0];
                end[1] = origin[1];
                end[2] = origin[2] - BG_PRONE_INITIAL_PROBE_HEIGHT;
                traceDownFunc(&trace, start, mins, maxs, end, clientNum,
                              (int32_t)contentMask);
                if (entityTypeFunc(trace.entityNum) == ET_VEHICLE) {
                    return 0;
                }
            }
        }

        /* 0x30006fe0..0x30007004: an explicitly supplied fallback normal must be a
         * walkable plane. Ordered x87 comparison: NaN does not take this return. */
        if (allowFallback != qfalse && groundNormal != NULL &&
            groundNormal[2] < BG_PRONE_GROUND_NORMAL_MIN_Z) {
            return 0;
        }

        mins[0] = -BG_PRONE_TRACE_RADIUS;
        mins[1] = -BG_PRONE_TRACE_RADIUS;
        mins[2] = -BG_PRONE_TRACE_RADIUS;
        maxs[0] = BG_PRONE_TRACE_RADIUS;
        maxs[1] = BG_PRONE_TRACE_RADIUS;
        maxs[2] = BG_PRONE_TRACE_RADIUS;
        end[0] = 0.0f;
        end[1] = yaw - BG_PRONE_REVERSE_YAW;
        end[2] = 0.0f;
        AngleVectors(end, forward, right, up);
        traceHeight = height - BG_PRONE_TRACE_RADIUS;

        /* 0x30007097..0x30007178: optional unobstructed clearance behind the prone
         * facing direction. */
        if (checkForwardClearance != qfalse) {
            start[0] = origin[0];
            start[1] = origin[1];
            start[2] = origin[2] + BG_PRONE_CLEARANCE_HEIGHT;
            end[0] = start[0] - forward[0] * BG_PRONE_FORWARD_CLEARANCE;
            end[1] = start[1] - forward[1] * BG_PRONE_FORWARD_CLEARANCE;
            end[2] = start[2] - forward[2] * BG_PRONE_FORWARD_CLEARANCE;
            traceFunc(&trace, start, mins, maxs, end, clientNum,
                      (int32_t)contentMask);
            if (trace.fraction < BG_PRONE_TRACE_FULL_FRACTION) {
                BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_RED);
                return 0;
            }
        }

        /* 0x30007179..0x3000746e: forward body trace and the raised-end retry used
         * when a fallback is allowed. */
        start[0] = origin[0];
        start[1] = origin[1];
        start[2] = origin[2] + traceHeight;
        /* Windows 0x300071a1..0x300071ad rounds proneLength - 6 to a binary32
         * slot once. Linux retains the unrounded value in the x87 domain. */
        end[0] = start[0] + (proneLength - BG_PRONE_TRACE_RADIUS) * forward[0];
        end[1] = start[1] + (proneLength - BG_PRONE_TRACE_RADIUS) * forward[1];
        end[2] = start[2] + (proneLength - BG_PRONE_TRACE_RADIUS) * forward[2];
        traceFunc(&trace, start, mins, maxs, end, clientNum,
                  (int32_t)contentMask);

        if (BG_PRONE_DEBUG_CVAR.integer) {
            BG_PRONE_DRAW_CIRCLE(start, BG_PRONE_TRACE_RADIUS, right, BG_PRONE_COLOR_MEDIUM_CYAN, BG_PRONE_DEPTH_CVAR.integer, 1);
        }
        if (BG_PRONE_DEBUG_CVAR.integer) {
            BG_PRONE_DRAW_CIRCLE(start, BG_PRONE_TRACE_RADIUS, up, BG_PRONE_COLOR_MEDIUM_CYAN, BG_PRONE_DEPTH_CVAR.integer, 1);
        }

        if (trace.fraction < BG_PRONE_TRACE_FULL_FRACTION) {
            if (allowFallback == qfalse) {
                BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_RED);
                return 0;
            }

            blockedForward = qtrue;
            frontClearance = trace.fraction * (proneLength - BG_PRONE_TRACE_RADIUS) + BG_PRONE_TRACE_RADIUS;
            if (frontClearance < radius + BG_PRONE_CLEARANCE_MARGIN) {
                BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_RED);
                return 0;
            }

            if (frontClearance < traceHeight * BG_PRONE_GROUND_NORMAL_MIN_Z + BG_PRONE_FORWARD_PROBE) {
                float traceDistance;

                BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_RED);
                blockedForward = qfalse;
                end[2] += BG_PRONE_RAISED_RETRY_HEIGHT;
                delta[0] = end[0] - start[0];
                delta[1] = end[1] - start[1];
                delta[2] = end[2] - start[2];
                traceDistance = VectorNormalize2(delta, forward);
                traceFunc(&trace, start, mins, maxs, end, clientNum,
                          (int32_t)contentMask);

                if (trace.fraction < BG_PRONE_TRACE_FULL_FRACTION) {
                    blockedForward = qtrue;
                    frontClearance = trace.fraction * traceDistance + BG_PRONE_TRACE_RADIUS;
                    /* Windows compares the live sum after storing a float copy;
                     * Linux reloads the stored clearance before comparing. */
                    if (frontClearance < traceHeight * BG_PRONE_GROUND_NORMAL_MIN_Z + BG_PRONE_FORWARD_PROBE) {
                        BG_PRONE_DEBUG_LINE(start, trace.endpos,
                                            BG_PRONE_COLOR_RED);
                        return 0;
                    }
                    BG_PRONE_DEBUG_LINE(start, trace.endpos,
                                        BG_PRONE_COLOR_YELLOW);
                } else {
                    BG_PRONE_DEBUG_LINE(start, trace.endpos,
                                        BG_PRONE_COLOR_GREEN);
                    frontClearance = proneLength;
                }
            } else {
                BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_YELLOW);
            }
        } else {
            BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_GREEN);
            frontClearance = proneLength;
        }

        frontHit[0] = trace.endpos[0];
        frontHit[1] = trace.endpos[1];
        frontHit[2] = trace.endpos[2];

        /* 0x30007472..0x3000767a: middle downward sample, 24 units along the
         * facing direction. */
        start[0] = origin[0] + forward[0] * BG_PRONE_FORWARD_PROBE;
        start[1] = origin[1] + forward[1] * BG_PRONE_FORWARD_PROBE;
        start[2] = origin[2] + forward[2] * BG_PRONE_FORWARD_PROBE;
        start[2] += traceHeight;
        end[0] = start[0];
        end[1] = start[1];
        end[2] = start[2];
        /* Windows 0x30007513 stores this depth as binary32. Linux retains the same
         * value in the x87 domain through the trace and slope calculation. */
        groundTraceDepth = radius * BG_PRONE_GROUND_TRACE_SCALE + traceHeight - BG_PRONE_TRACE_RADIUS;
        end[2] = start[2] - groundTraceDepth;
        traceFunc(&trace, start, mins, maxs, end, clientNum,
                  (int32_t)contentMask);
        if (trace.fraction == BG_PRONE_TRACE_FULL_FRACTION) {
            BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_RED);
            break;
        }
        if (trace.normal[2] < BG_PRONE_GROUND_NORMAL_MIN_Z) {
            return 0;
        }

        BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_GREEN);
        /* 0x3000767a..0x30007950: when the forward trace was shortened, reject an
         * excessive drop and try the normalized, raised connecting segment. */
        slopeDrop = groundTraceDepth * trace.fraction + BG_PRONE_TRACE_RADIUS;
        middleHit[0] = trace.endpos[0];
        middleHit[1] = trace.endpos[1];
        middleHit[2] = trace.endpos[2];

        if (blockedForward != qfalse) {
            if (frontClearance - slopeDrop < slopeDrop * BG_PRONE_MAX_SLOPE_RATIO) {
                BG_PRONE_DEBUG_LINE(frontHit, middleHit, BG_PRONE_COLOR_RED);
                break;
            }

            BG_PRONE_DEBUG_LINE(frontHit, middleHit,
                                BG_PRONE_COLOR_MEDIUM_CYAN);
            delta[0] = frontHit[0] - middleHit[0];
            delta[1] = frontHit[1] - middleHit[1];
            /* Windows 0x30007735 stores only the Z difference before the two
             * following additions; X and Y stay in x87. */
            delta[2] = frontHit[2] - middleHit[2];
            delta[0] += forward[0] * BG_PRONE_TRACE_RADIUS;
            delta[1] += forward[1] * BG_PRONE_TRACE_RADIUS;
            delta[2] += forward[2] * BG_PRONE_TRACE_RADIUS;
            delta[2] += BG_PRONE_TRACE_RADIUS;
            VectorNormalize(delta);

            /* Windows 0x300077cf stores only the Y connector term before the outer
             * sum; the X connector term remains in x87. */
            end[0] = start[0] + (proneLength - BG_PRONE_TRACE_RADIUS - BG_PRONE_FORWARD_PROBE) * delta[0];
            end[1] = start[1] + (proneLength - BG_PRONE_TRACE_RADIUS - BG_PRONE_FORWARD_PROBE) * delta[1];
            end[2] = start[2] + (proneLength - BG_PRONE_TRACE_RADIUS - BG_PRONE_FORWARD_PROBE) * delta[2];
            end[0] = (end[0] + (origin[0] + (proneLength - BG_PRONE_TRACE_RADIUS) * forward[0])) * BG_PRONE_MIDPOINT_SCALE;
            end[1] = (end[1] + (origin[1] + (proneLength - BG_PRONE_TRACE_RADIUS) * forward[1])) * BG_PRONE_MIDPOINT_SCALE;

            traceFunc(&trace, start, mins, maxs, end, clientNum,
                      (int32_t)contentMask);
            if (trace.fraction < BG_PRONE_TRACE_FULL_FRACTION) {
                BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_RED);
                start[0] = trace.endpos[0];
                start[1] = trace.endpos[1];
                start[2] = trace.endpos[2] + BG_PRONE_CONNECT_RETRY_HEIGHT;
                end[2] += BG_PRONE_CONNECT_RETRY_HEIGHT;
                traceFunc(&trace, start, mins, maxs, end, clientNum,
                          (int32_t)contentMask);
                if (trace.fraction < BG_PRONE_TRACE_FULL_FRACTION) {
                    BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_RED);
                    break;
                }
            }

            BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_GREEN);
            frontHit[0] = trace.endpos[0];
            frontHit[1] = trace.endpos[1];
            frontHit[2] = trace.endpos[2];
        }

        /* 0x30007950..0x30007a3d: sample the ground below the forward hit. */
        start[0] = frontHit[0];
        start[1] = frontHit[1];
        start[2] = frontHit[2];
        end[0] = frontHit[0];
        end[1] = frontHit[1];
        end[2] = frontHit[2] - ((frontHit[2] - middleHit[2]) * BG_PRONE_FRONT_DROP_SCALE + radius);
        traceFunc(&trace, start, mins, maxs, end, clientNum,
                  (int32_t)contentMask);
        if (trace.fraction == BG_PRONE_TRACE_FULL_FRACTION) {
            BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_RED);
            break;
        }
        if (trace.fraction < BG_PRONE_TRACE_FULL_FRACTION &&
            (((uint32_t)trace.contents & BG_PRONE_BLOCKING_CONTENTS) != 0u)) {
            break;
        }
        if (trace.normal[2] < BG_PRONE_GROUND_NORMAL_MIN_Z) {
            return 0;
        }
        BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_GREEN);
        frontHit[0] = trace.endpos[0];
        frontHit[1] = trace.endpos[1];
        frontHit[2] = trace.endpos[2];

        /* 0x30007a3d..0x30007bce: rear/center ground sample and height-delta gate. */
        start[0] = origin[0];
        start[1] = origin[1];
        start[2] = origin[2];
        start[2] += traceHeight;
        end[0] = origin[0];
        end[1] = origin[1];
        end[2] = radius * BG_PRONE_REAR_TRACE_SCALE;
        end[2] = origin[2] - end[2];
        traceFunc(&trace, start, mins, maxs, end, clientNum,
                  (int32_t)contentMask);
        if (trace.fraction == BG_PRONE_TRACE_FULL_FRACTION) {
            BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_RED);
            break;
        }
        if (trace.fraction < BG_PRONE_TRACE_FULL_FRACTION &&
            (((uint32_t)trace.contents & BG_PRONE_BLOCKING_CONTENTS) != 0u)) {
            break;
        }
        if (trace.normal[2] < BG_PRONE_GROUND_NORMAL_MIN_Z) {
            return 0;
        }
        BG_PRONE_DEBUG_LINE(start, trace.endpos, BG_PRONE_COLOR_GREEN);
        rearHit[0] = trace.endpos[0];
        rearHit[1] = trace.endpos[1];
        rearHit[2] = trace.endpos[2];

        if (fabs(rearHit[2] - origin[2] - BG_PRONE_TRACE_RADIUS) > BG_PRONE_MAX_GROUND_DELTA) {
            BG_PRONE_DEBUG_LINE(origin, rearHit, BG_PRONE_COLOR_RED);
            break;
        }

        /* 0x30007bce..0x30007c64: reject excessive pitch change between the two
         * ground segments. The machine code checks the lower bound first. */
        delta[0] = middleHit[0] - rearHit[0];
        delta[1] = middleHit[1] - rearHit[1];
        delta[2] = middleHit[2] - rearHit[2];
        {
            float rearPitch = vectopitch(delta);
            float frontPitch;
            float pitchDelta;

            delta[0] = frontHit[0] - middleHit[0];
            delta[1] = frontHit[1] - middleHit[1];
            delta[2] = frontHit[2] - middleHit[2];
            frontPitch = vectopitch(delta);
            pitchDelta = AngleSubtract(frontPitch, rearPitch);
            if (pitchDelta < BG_PRONE_MIN_PITCH_DELTA ||
                pitchDelta > BG_PRONE_MAX_PITCH_DELTA) {
                BG_PRONE_DEBUG_LINE(rearHit, middleHit,
                                    BG_PRONE_COLOR_MAGENTA);
                BG_PRONE_DEBUG_LINE(middleHit, frontHit,
                                    BG_PRONE_COLOR_MAGENTA);
                break;
            }
        }

        /* 0x30007c64..0x30007e04: point traces between the three samples, five
         * units above the ground. */
        mins[0] = 0.0f;
        mins[1] = 0.0f;
        mins[2] = 0.0f;
        maxs[0] = 0.0f;
        maxs[1] = 0.0f;
        maxs[2] = 0.0f;
        start[0] = rearHit[0];
        start[1] = rearHit[1];
        start[2] = rearHit[2] + BG_PRONE_POINT_TRACE_HEIGHT;
        end[0] = middleHit[0];
        end[1] = middleHit[1];
        end[2] = middleHit[2] + BG_PRONE_POINT_TRACE_HEIGHT;
        traceFunc(&trace, start, mins, maxs, end, clientNum,
                  (int32_t)contentMask);
        if (trace.fraction < BG_PRONE_TRACE_FULL_FRACTION) {
            BG_PRONE_DEBUG_LINE(start, end, BG_PRONE_COLOR_RED);
            break;
        }

        BG_PRONE_DEBUG_LINE(start, end, BG_PRONE_COLOR_GREEN);
        start[0] = end[0];
        start[1] = end[1];
        start[2] = end[2];
        end[0] = frontHit[0];
        end[1] = frontHit[1];
        end[2] = frontHit[2] + BG_PRONE_POINT_TRACE_HEIGHT;
        traceFunc(&trace, start, mins, maxs, end, clientNum,
                  (int32_t)contentMask);
        if (trace.fraction < BG_PRONE_TRACE_FULL_FRACTION) {
            BG_PRONE_DEBUG_LINE(start, end, BG_PRONE_COLOR_RED);
            break;
        }

        BG_PRONE_DEBUG_LINE(start, end, BG_PRONE_COLOR_GREEN);

        /* 0x30007e04..0x30007fb8: successful diagnostic geometry. Each circle gate
         * reloads the module-owned debug cvar independently in the original. */
        if (BG_PRONE_DEBUG_CVAR.integer) {
            BG_PRONE_DRAW_CIRCLE(rearHit, BG_PRONE_TRACE_RADIUS, right, BG_PRONE_COLOR_MEDIUM_CYAN, BG_PRONE_DEPTH_CVAR.integer, 1);
        }
        if (BG_PRONE_DEBUG_CVAR.integer) {
            BG_PRONE_DRAW_CIRCLE(rearHit, BG_PRONE_TRACE_RADIUS, up, BG_PRONE_COLOR_MEDIUM_CYAN, BG_PRONE_DEPTH_CVAR.integer, 1);
        }
        if (BG_PRONE_DEBUG_CVAR.integer) {
            BG_PRONE_DRAW_CIRCLE(middleHit, BG_PRONE_TRACE_RADIUS, right, BG_PRONE_COLOR_MEDIUM_CYAN, BG_PRONE_DEPTH_CVAR.integer, 1);
        }
        if (BG_PRONE_DEBUG_CVAR.integer) {
            BG_PRONE_DRAW_CIRCLE(middleHit, BG_PRONE_TRACE_RADIUS, up, BG_PRONE_COLOR_MEDIUM_CYAN, BG_PRONE_DEPTH_CVAR.integer, 1);
        }
        if (BG_PRONE_DEBUG_CVAR.integer) {
            BG_PRONE_DRAW_CIRCLE(frontHit, BG_PRONE_TRACE_RADIUS, right, BG_PRONE_COLOR_MEDIUM_CYAN, BG_PRONE_DEPTH_CVAR.integer, 1);
        }
        if (BG_PRONE_DEBUG_CVAR.integer) {
            BG_PRONE_DRAW_CIRCLE(frontHit, BG_PRONE_TRACE_RADIUS, up, BG_PRONE_COLOR_MEDIUM_CYAN, BG_PRONE_DEPTH_CVAR.integer, 1);
        }
        BG_PRONE_DEBUG_LINE(rearHit, middleHit, BG_PRONE_COLOR_CYAN);
        BG_PRONE_DEBUG_LINE(middleHit, frontHit, BG_PRONE_COLOR_CYAN);

        /* 0x30007fb8..0x30008079: optional successful outputs. */
        if (groundOffset != NULL) {
            *groundOffset = rearHit[2] - origin[2] - BG_PRONE_TRACE_RADIUS;
        }
        if (pitchDown != NULL) {
            delta[0] = rearHit[0] - middleHit[0];
            delta[1] = rearHit[1] - middleHit[1];
            delta[2] = rearHit[2] - middleHit[2];
            *pitchDown = AngleNormalize180(vectopitch(delta));
        }
        if (pitchUp != NULL) {
            delta[0] = middleHit[0] - frontHit[0];
            delta[1] = middleHit[1] - frontHit[1];
            delta[2] = middleHit[2] - frontHit[2];
            *pitchUp = AngleNormalize180(vectopitch(delta));
        }
        return 1;
    } while (0);

    /* 0x300080d8..0x30008129: allowFallback returns 0 without touching outputs;
     * otherwise the failure is reported as 1 after zeroing each non-NULL output. */
    if (allowFallback == qfalse) {
        if (groundOffset != NULL) {
            *groundOffset = 0.0f;
        }
        if (pitchDown != NULL) {
            *pitchDown = 0.0f;
        }
        if (pitchUp != NULL) {
            *pitchUp = 0.0f;
        }
        return 1;
    }
    return 0;
}

#undef BG_PRONE_DEBUG_LINE
