# Source units linked into uo_cgame_mp_x86.dll.
# Order: retail's units in retail address order. Wrappers under
# src/client/cgame/units/ include the module units of each retail file in retail
# function-address order (Mac PEF traceback order gives the cg_* file
# boundaries). The gamma unit carries globals.c first so it owns the
# pooled "" literal (retail 0x30074a0c); the ui_shared unit ends with the two
# data-only units whose named const objects sit after the toggle victims.
SOURCES := \
    src/client/cgame/units/gamma.c \
    src/client/cgame/units/q_rsqrt_sincos.c \
    src/client/cgame/units/bg_animation.c \
    src/client/cgame/units/bg_misc.c \
    src/client/cgame/units/bg_itemlist.c \
    src/client/cgame/units/bg_pmove.c \
    src/client/cgame/units/bg_slidemove.c \
    src/client/cgame/units/bg_weapons.c \
    src/client/cgame/units/cg_animtree.c \
    src/client/cgame/units/cg_compass.c \
    src/client/cgame/units/cg_consolecmds.c \
    src/client/cgame/units/cg_draw.c \
    src/client/cgame/units/cg_drawtools.c \
    src/client/cgame/units/cg_effects.c \
    src/client/cgame/units/cg_ents.c \
    src/client/cgame/units/cg_event.c \
    src/client/cgame/units/cg_flamethrower.c \
    src/client/cgame/units/cg_hudelem.c \
    src/client/cgame/units/cg_info.c \
    src/client/cgame/units/cg_localents.c \
    src/client/cgame/units/cg_main.c \
    src/client/cgame/units/cg_marks.c \
    src/client/cgame/units/cg_newdraw.c \
    src/client/cgame/units/cg_players.c \
    src/client/cgame/units/cg_playerstate.c \
    src/client/cgame/units/cg_predict.c \
    src/client/cgame/units/cg_scoreboard.c \
    src/client/cgame/units/cg_servercmds.c \
    src/client/cgame/units/cg_shellshock.c \
    src/client/cgame/units/cg_snapshot.c \
    src/client/cgame/units/cg_syscalls.c \
    src/client/cgame/units/cg_view.c \
    src/client/cgame/units/cg_weapons.c \
    src/client/cgame/units/q_math.c \
    src/client/cgame/units/q_parse.c \
    src/client/cgame/units/q_shared.c \
    src/client/cgame/units/script_vm_bridge.c \
    src/client/cgame/units/ui_shared.c
