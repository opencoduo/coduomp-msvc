# Order: retail unit order, 37 LTCG objects as retail's Rich header. The
# g_* units are the retail game files (src/server/game/g_*.c, functions in
# retail address order); the former game_globals.c and movement.c data live in
# the units retail's .data/.rdata order assigns them.
SOURCES := \
    src/server/game/units/win32_display.c \
    src/server/game/units/q_rsqrt_sincos.c \
    src/server/game/units/bg_animation.c \
    src/server/game/units/bg_misc.c \
    src/server/game/bg_itemlist.c \
    src/server/game/units/bg_pmove.c \
    src/server/game/units/bg_slidemove.c \
    src/server/game/units/bg_weapons.c \
    src/server/game/units/q_math.c \
    src/server/game/g_active.c \
    src/server/game/g_client_fields.c \
    src/server/game/g_client.c \
    src/server/game/g_client_script_cmd.c \
    src/server/game/g_cmds.c \
    src/server/game/g_combat.c \
    src/server/game/g_debug.c \
    src/server/game/g_hudelem.c \
    src/server/game/g_items.c \
    src/server/game/g_main.c \
    src/server/game/g_misc.c \
    src/server/game/g_missile.c \
    src/server/game/g_mover.c \
    src/server/game/g_scr_main.c \
    src/server/game/g_scr_mover.c \
    src/server/game/g_scr_vehicle.c \
    src/server/game/g_spawn.c \
    src/server/game/g_svcmds.c \
    src/server/game/g_syscalls.c \
    src/server/game/g_target.c \
    src/server/game/g_team.c \
    src/server/game/g_trigger.c \
    src/server/game/g_utils.c \
    src/server/game/g_vehicle_path.c \
    src/server/game/g_weapon.c \
    src/server/game/units/q_parse.c \
    src/server/game/units/q_shared.c \
    src/server/game/units/script_vm_bridge.c
