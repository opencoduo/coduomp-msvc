# Source units linked into uo_ui_mp_x86.dll.
# Order: retail's ten units in retail address order; wrappers under
# src/client/ui/units/ include each unit's files in retail function order.
# commandList follows g_bindings in .data because ui_bindings.c defines it
# after the binding table (the former ui_script_dispatch.c placement departure).
SOURCES := \
    src/client/ui/units/win32_display.c \
    src/client/ui/units/q_rsqrt_sincos.c \
    src/client/ui/units/q_math.c \
    src/client/ui/units/q_parse.c \
    src/client/ui/units/q_shared.c \
    src/client/ui/units/ui_atoms.c \
    src/client/ui/units/ui_gameinfo.c \
    src/client/ui/units/ui_main.c \
    src/client/ui/units/ui_shared.c \
    src/client/ui/units/ui_syscalls.c
