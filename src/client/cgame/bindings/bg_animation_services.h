#ifndef CGAME_BG_ANIMATION_SERVICES_H
#define CGAME_BG_ANIMATION_SERVICES_H

/* Client-side ownership of the dependencies used by shared BG animation
 * code. Scr_FindAnim is the original import-table wrapper, while diagnostics
 * remain implemented by this module. */
#include "client/cgame/client_recovered.h"
#include "bg_animation_tree_binding.h"

/* NOT_FROM_ORIGINAL_SOURCE: retain the cgame-only corpse-row suffix of
 * BG_LoadAnimTreeInstances outside the shared BG implementation. A macro: a
 * used static inline helper keeps an out-of-line copy that retail lacks. */
#define bg_compat_load_additional_anim_tree_instances(masterTree) \
    do { \
        int32_t corpseIndex; \
        for (corpseIndex = 0; corpseIndex < PLAYER_CLONE_COUNT; ++corpseIndex) { \
            cgs.corpseInfo[corpseIndex].animTree = trap_XAnimCreateTree(masterTree); \
        } \
    } while (0)

/* NOT_FROM_ORIGINAL_SOURCE: expose the cgame-owned animation frame clock to
 * the shared original BG angle routines. */
static inline int32_t bg_compat_animation_frame_time(void)
{
    return bg.frameTime;
}

/* The cgame-only controller sine diagnostic of BG_Player_DoControllersInternal
 * 0x4da0 reads cg_debugProneCheck and the BG clock. Macros, not static
 * inline helpers: a used static __inline helper keeps an out-of-line copy in
 * the image. */
#define BG_CONTROLLER_DEBUG_VALUE() (cg_debugProneCheck.integer)
#define BG_CONTROLLER_DEBUG_TIME() (bg.time)

/* NOT_FROM_ORIGINAL_SOURCE: module shape selector for the shared stance
 * test: retail cgame BG_SetNewAnimation 0x3a90 calls BG_IsCrouchingAnim
 * and BG_IsProneAnim old word first, as one != || expression compiles here;
 * the game twin keeps the sequential form when this is undefined. */
#define BG_ANIM_STANCE_TEST_ONE_EXPRESSION

/* The shared BG bodies name the module-owned animation debug cvar. */
#define bg_debugAnim cg_debuganims

/* The goal-weight XAnim wrappers take the packed tree/anim dword; the query
 * wrappers take the scr_anim_t record. Retail BG_SetNewAnimation 0x3a90
 * pushes the stored record dword itself (no shift/or), so the packed value is
 * the record's own storage. ...KnobAll (0x3e800) takes the records directly;
 * pending: declare trap_XAnimSetCompleteGoalWeight (0x3e8e0) the same way. */
#define BG_XANIM_PACKED(anim) (*(uint32_t *)&(anim))
#define BG_XANIM_IS_LOOPED(anim) trap_XAnimIsLooped(anim)
#define BG_XANIM_GET_ANIM_NAME(anim) trap_XAnimGetAnimName(anim)
#define BG_XANIM_GET_WEIGHT(tree, anim) trap_XAnimGetWeight(tree, anim)
#define BG_XANIM_GET_TIME(tree, anim) trap_XAnimGetTime(tree, anim)
#define BG_XANIM_SET_COMPLETE_GOAL_WEIGHT(tree, anim, weight, blendTime, rate, notifyName, restart) \
    trap_XAnimSetCompleteGoalWeight(tree, BG_XANIM_PACKED(anim), weight, blendTime, rate, notifyName, restart)
#define BG_XANIM_SET_COMPLETE_GOAL_WEIGHT_KNOB_ALL(tree, anim, knob, weight, blendTime, rate, notifyName, restart) \
    trap_XAnimSetCompleteGoalWeightKnobAll(tree, anim, knob, weight, blendTime, rate, notifyName, restart)

/* NOT_FROM_ORIGINAL_SOURCE: tag_origin companion for the cgame trap ABI. */
/* The retained trap wrappers (0x3003e9a0, 0x3003e930, 0x3003e720,
 * 0x3003ed80), as the game binding calls them. */
void trap_XAnimSetTime(XAnimTree *tree, scr_anim_t anim, float time);
void trap_XAnimSetAnimRate(XAnimTree *tree, scr_anim_t anim, float rate);
void trap_XAnimClearGoalWeight(XAnimTree *tree, scr_anim_t anim, float blendTime);
qboolean trap_XAnimIsPrimitive(scr_anim_t anim);
#define BG_XANIM_SET_TIME trap_XAnimSetTime
#define BG_XANIM_SET_ANIM_RATE trap_XAnimSetAnimRate
#define BG_XANIM_CLEAR_GOAL_WEIGHT trap_XAnimClearGoalWeight
#define BG_XANIM_IS_PRIMITIVE trap_XAnimIsPrimitive
/* The retained trap wrapper (0x3003eac0), as the game binding calls it. */
void trap_XAnimGetRelDelta(scr_anim_t anim, float *rot, float *trans, float time1, float time2);
#define BG_XANIM_GET_REL_DELTA trap_XAnimGetRelDelta
/* The retained trap wrappers (0x3003eda0, 0x3003ee30). */
int trap_XAnimGetLength(XAnim *anims, unsigned short animIndex);
int trap_XAnimGetAnimTreeSize(XAnim *anims);
#define BG_XANIM_GET_LENGTH trap_XAnimGetLength
#define BG_XANIM_GET_ANIM_TREE_SIZE trap_XAnimGetAnimTreeSize

/* BG_Player_DoControllers calls the retained cgame tag setters
 * CG_DObjSetControlTagAngles 0x3001fd50 and CG_DObjSetLocalTag 0x3001fd00 (Mac
 * traceback calls), which LTCG inlines; the game binding calls its G_ twins. */
#define BG_CONTROLLER_SET_TAG_ANGLES(dobjOwner, partBits, tagName, angles) \
    CG_DObjSetControlTagAngles((DObj *)(dobjOwner), (tagName), (partBits), (angles))
#define BG_CONTROLLER_SET_LOCAL_TAG(dobjOwner, partBits, tagName, offset, angles) \
    CG_DObjSetLocalTag((DObj *)(dobjOwner), (tagName), (partBits), (angles), (offset))

/* NOT_FROM_ORIGINAL_SOURCE: expose the cgame-owned swing cvar value to the
 * shared original BG player-angle routine (a macro, as above). */
#define bg_compat_animation_swing_speed() (bg_swingSpeed.value)

/* NOT_FROM_ORIGINAL_SOURCE: normalize the two module-owned BG clocks used by
 * the animation-slot runtime. */
static inline int32_t bg_compat_animation_time(void)
{
    return bg.time;
}

/* NOT_FROM_ORIGINAL_SOURCE: expose the cgame-owned animation sampling clock. */
static inline int32_t bg_compat_animation_sample_time(void)
{
    return bg.levelFrameTime;
}

/* NOT_FROM_ORIGINAL_SOURCE: expose the cgame animation diagnostic selector. */
static inline int32_t bg_compat_animation_debug_value(void)
{
    return cg_debuganims.integer;
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize packed game XAnim identifiers to the
 * cgame trap ABI, whose wrappers consume the low animation word (a macro, as
 * above). */
#define bg_compat_animation_get_weight(tree, anim) trap_XAnimGetWeight(tree, anim)

/* NOT_FROM_ORIGINAL_SOURCE: normalize the cgame low-word XAnim time trap. */
static inline float bg_compat_animation_get_time(XAnimTree *tree,
                                                  scr_anim_t anim)
{
    return trap_XAnimGetTime(tree, anim);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the cgame packed primitive query. */
static inline qboolean bg_compat_animation_is_primitive(uint32_t anim)
{
    return (qboolean)cgame_syscall(CG_XANIM_IS_PRIMITIVE,
                                   (uint16_t)(anim >> 16),
                                   (uint16_t)anim);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the cgame animation-length trap. */
static inline int32_t bg_compat_animation_get_length(XAnim *anims,
                                                      uint16_t animIndex)
{
    return (int32_t)cgame_syscall(CG_XANIM_GET_LENGTH, (intptr_t)anims,
                                  animIndex);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the cgame clear-goal trap. */
static inline void bg_compat_animation_clear_goal_weight(
    XAnimTree *tree, uint32_t anim, float blendTime)
{
    (void)cgame_syscall(CG_XANIM_CLEAR_GOAL_WEIGHT, (intptr_t)tree,
                        (uint16_t)anim, CG_FloatBits(blendTime));
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the cgame animation-time trap. */
static inline void bg_compat_animation_set_time(XAnimTree *tree,
                                                 uint32_t anim, float time)
{
    (void)cgame_syscall(CG_XANIM_SET_TIME, (intptr_t)tree, (uint16_t)anim,
                        CG_FloatBits(time));
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the cgame animation-rate trap. */
static inline void bg_compat_animation_set_rate(XAnimTree *tree,
                                                 uint32_t anim, float rate)
{
    (void)cgame_syscall(CG_XANIM_SET_ANIM_RATE, (intptr_t)tree,
                        (uint16_t)anim, CG_FloatBits(rate));
}

/* The shared parser's script-file reads are the retained file veneers
 * (0x3003d5f0, 0x3003d600, 0x3003d620), as the Mac BG_AnimParseAnimScript
 * calls trap_FS_FOpenFile/Read/FCloseFile. */
#define bg_compat_anim_script_open(path, handle) trap_FS_FOpenFile((path), (handle), FS_READ)
#define bg_compat_anim_script_read(buffer, length, handle) trap_FS_Read((buffer), (length), (handle))
#define bg_compat_anim_script_close(handle) trap_FS_FCloseFile(handle)

/* NOT_FROM_ORIGINAL_SOURCE: normalize the cgame XAnim tree-size trap used by
 * the shared original finalizer. */
static inline int32_t bg_compat_xanim_get_tree_size(XAnim *anims)
{
    return (int32_t)cgame_syscall(CG_XANIM_GET_ANIM_TREE_SIZE, anims);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the cgame two-word primitive query. */
static inline qboolean bg_compat_xanim_is_primitive(uint16_t animTree,
                                                    uint16_t animIndex)
{
    return (qboolean)cgame_syscall(CG_XANIM_IS_PRIMITIVE,
                                   (int32_t)animTree,
                                   (uint32_t)animIndex);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the cgame two-word animation-name query. */
static inline const char *bg_compat_xanim_get_anim_name(uint16_t animTree,
                                                        uint16_t animIndex)
{
    return (const char *)(intptr_t)cgame_syscall(
        CG_XANIM_GET_ANIM_NAME, (int32_t)animTree, (uint32_t)animIndex);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the cgame relative-delta trap. */
static inline void bg_compat_xanim_get_rel_delta(
    uint16_t animTree, uint16_t animIndex, vec3_t rotationDelta,
    vec3_t moveDelta)
{
    (void)cgame_syscall(CG_XANIM_GET_REL_DELTA, (int32_t)animTree,
                        (uint32_t)animIndex, (intptr_t)rotationDelta,
                        (intptr_t)moveDelta, 0, CG_FloatBits(1.0f));
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the cgame two-word loop query. */
static inline qboolean bg_compat_xanim_is_looped(uint16_t animTree,
                                                 uint16_t animIndex)
{
    return (qboolean)cgame_syscall(CG_XANIM_IS_LOOPED_BY_TREE_INDEX,
                                   (int32_t)animTree,
                                   (uint32_t)animIndex);
}

/* The shared bodies spell their Com_Error literals themselves; dead binding
 * helpers spelling them moved the unit's .rdata run (removed as game). */

#endif
