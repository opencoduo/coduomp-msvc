#ifndef GAME_BG_ANIMATION_SERVICES_H
#define GAME_BG_ANIMATION_SERVICES_H

/* Game-side ownership of the dependencies used by shared BG animation code. */
#include "server/game/recovered_game.h"
#include "server/game/game_functions.h"
#include "server/game/scr_vm.h"
#include "server/game/g_syscalls.h"

void Com_Error(errorParm_t code, const char *format, ...);
void G_Error(const char *format, ...);

/* NOT_FROM_ORIGINAL_SOURCE: the game BG_LoadAnimTreeInstances body ends after
 * the common client-info loop and therefore has no module-owned suffix. A
 * macro: a used static inline helper keeps an out-of-line copy. */
#define bg_compat_load_additional_anim_tree_instances(masterTree) ((void)(masterTree))

/* NOT_FROM_ORIGINAL_SOURCE: expose the game-owned BG frame clock to the
 * shared original angle routines. */
static inline int32_t bg_compat_animation_frame_time(void)
{
    return bg.frameTime;
}

/* NOT_FROM_ORIGINAL_SOURCE: the controller sine diagnostic belongs only to
 * cgame; both original game-module bodies proceed through the ordinary view-
 * angle path. */
static inline int32_t bg_compat_controller_debug_value(void)
{
    return 0;
}

static inline int32_t bg_compat_controller_debug_time(void)
{
    return 0;
}

/* The game BG animation bodies pass scr_anim_t to the XAnim veneers. */
#define BG_XANIM_IS_LOOPED trap_XAnimIsLooped
#define BG_XANIM_GET_ANIM_NAME trap_XAnimGetAnimName
#define BG_XANIM_GET_WEIGHT trap_XAnimGetWeight
#define BG_XANIM_GET_TIME trap_XAnimGetTime
#define BG_XANIM_SET_COMPLETE_GOAL_WEIGHT trap_XAnimSetCompleteGoalWeight
#define BG_XANIM_SET_COMPLETE_GOAL_WEIGHT_KNOB_ALL trap_XAnimSetCompleteGoalWeightKnobAll
#define BG_XANIM_SET_TIME trap_XAnimSetTime
#define BG_XANIM_SET_ANIM_RATE trap_XAnimSetAnimRate
#define BG_XANIM_CLEAR_GOAL_WEIGHT trap_XAnimClearGoalWeight
#define BG_XANIM_IS_PRIMITIVE trap_XAnimIsPrimitive
#define BG_XANIM_GET_REL_DELTA trap_XAnimGetRelDelta
#define BG_XANIM_GET_LENGTH trap_XAnimGetLength
#define BG_XANIM_GET_ANIM_TREE_SIZE trap_XAnimGetAnimTreeSize

/* The game controller body calls its entity DObj tag helpers directly. */
#define BG_CONTROLLER_SET_TAG_ANGLES(dobjOwner, partBits, tagName, angles) \
    G_DObjSetControlTagAngles((gentity_t *)dobjOwner, partBits, tagName, angles)
#define BG_CONTROLLER_SET_LOCAL_TAG(dobjOwner, partBits, tagName, offset, angles) \
    G_DObjSetLocalTag((gentity_t *)dobjOwner, partBits, tagName, offset, angles)

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game entity/DObj helper boundary to
 * the shared controller application contract. */
static inline void bg_compat_controller_set_control_tag_angles(
    void *dobjOwner, uint32_t *partBits, const char *tagName,
    const vec3_t angles)
{
    (void)G_DObjSetControlTagAngles((gentity_t *)dobjOwner, partBits,
                                    tagName, angles);
}

static inline void bg_compat_controller_set_local_tag(
    void *dobjOwner, uint32_t *partBits, const char *tagName,
    const vec3_t offset, const vec3_t angles)
{
    (void)G_DObjSetLocalTag((gentity_t *)dobjOwner, partBits, tagName,
                            offset, angles);
}

/* NOT_FROM_ORIGINAL_SOURCE: expose the game-owned swing cvar value to the
 * shared original player-angle routine (a macro, as above). */
#define bg_compat_animation_swing_speed() (bg_swingSpeed.value)

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game-owned BG clocks and diagnostic
 * cvar used by the shared animation-slot runtime. */
static inline int32_t bg_compat_animation_time(void)
{
    return bg.time;
}

/* NOT_FROM_ORIGINAL_SOURCE: expose the game-owned animation sampling clock. */
static inline int32_t bg_compat_animation_sample_time(void)
{
    return bg.levelFrameTime;
}

/* NOT_FROM_ORIGINAL_SOURCE: expose the game animation diagnostic selector. */
static inline int32_t bg_compat_animation_debug_value(void)
{
    return bg_debugAnim.integer;
}

/* NOT_FROM_ORIGINAL_SOURCE: the game syscall veneers already use packed XAnim
 * identifiers, so these adapters retain their exact public contracts (a macro,
 * as above). */
#define bg_compat_animation_get_weight(tree, anim) trap_XAnimGetWeight(tree, anim)

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game packed XAnim time query. */
static inline float bg_compat_animation_get_time(XAnimTree *tree,
                                                  scr_anim_t anim)
{
    return trap_XAnimGetTime(tree, anim);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game packed primitive query. */
static inline qboolean bg_compat_animation_is_primitive(scr_anim_t anim)
{
    return trap_XAnimIsPrimitive(anim);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game animation-length trap. */
static inline int32_t bg_compat_animation_get_length(XAnim *anims,
                                                      uint16_t animIndex)
{
    return trap_XAnimGetLength(anims, animIndex);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game clear-goal trap. */
static inline void bg_compat_animation_clear_goal_weight(
    XAnimTree *tree, scr_anim_t anim, float blendTime)
{
    trap_XAnimClearGoalWeight(tree, anim, blendTime);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game animation-time trap. */
static inline void bg_compat_animation_set_time(XAnimTree *tree,
                                                 scr_anim_t anim, float time)
{
    trap_XAnimSetTime(tree, anim, time);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game animation-rate trap. */
static inline void bg_compat_animation_set_rate(XAnimTree *tree,
                                                 scr_anim_t anim, float rate)
{
    trap_XAnimSetAnimRate(tree, anim, rate);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the module-specific animation-script
 * filesystem trap boundary used by the shared parser body (macros, as above). */
#define bg_compat_anim_script_open(path, handle) trap_FS_FOpenFile((path), (handle), FS_READ)
#define bg_compat_anim_script_read(buffer, length, handle) trap_FS_Read((buffer), (length), (handle))
#define bg_compat_anim_script_close(handle) trap_FS_FCloseFile(handle)

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game XAnim tree-size veneer. */
static inline int32_t bg_compat_xanim_get_tree_size(XAnim *anims)
{
    return trap_XAnimGetAnimTreeSize(anims);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game packed primitive query. */
static inline qboolean bg_compat_xanim_is_primitive(uint16_t animTree,
                                                    uint16_t animIndex)
{
    const scr_anim_t anim = { animIndex, animTree };
    return trap_XAnimIsPrimitive(anim);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game packed animation-name query. */
static inline const char *bg_compat_xanim_get_anim_name(uint16_t animTree,
                                                        uint16_t animIndex)
{
    const scr_anim_t anim = { animIndex, animTree };
    return trap_XAnimGetAnimName(anim);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game packed relative-delta query. */
static inline void bg_compat_xanim_get_rel_delta(
    uint16_t animTree, uint16_t animIndex, vec3_t rotationDelta,
    vec3_t moveDelta)
{
    const scr_anim_t anim = { animIndex, animTree };
    trap_XAnimGetRelDelta(anim, rotationDelta, moveDelta, 0.0f, 1.0f);
}

/* NOT_FROM_ORIGINAL_SOURCE: normalize the game packed loop query. */
static inline qboolean bg_compat_xanim_is_looped(uint16_t animTree,
                                                 uint16_t animIndex)
{
    const scr_anim_t anim = { animIndex, animTree };
    return trap_XAnimIsLooped(anim);
}

#endif
