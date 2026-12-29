# uo_cgame_mp_x86.dll — client game module.
TARGET := uo_cgame_mp_x86.dll
MAP_NAME := uo_cgame_mp_x86.map
# Original CodeView record names this PDB; its GUID and age are not reproduced. The link writes it at the
# original path (record at 0x3007fdf8) in the toolkit's wine prefix (Makefile PDB_ORIGINAL_DIR).
PDB_NAME := cgame_mp.pdb
PDB_ORIGINAL_DIR := c:\Projects\Cod\Src\ReleaseShip_mp
# SHA-256 of the original file: 06bbb23ad398949bc081235b5d533486e18e0a598418f7301d64138b781d7e1b
# Starting link settings copied from game (same import set: KERNEL32, USER32, GDI32).
LINK_INPUTS := $(MODULE_DIR)/config/cgame.def
# Import libraries in VC project default order (kernel32, user32, gdi32), as
# retail: the toolkit's own kernel32.lib (LIB path; retail's KERNEL32 hints and
# 0x5d/2179 Rich records) first, then the Platform SDK 2600.2180 User32.Lib and
# Gdi32.Lib (retail's USER32/GDI32 hints). This gives retail's 6-byte thunks led
# by GetCurrentThreadId and KERNEL32 first in the import directory; the MinGW
# libuser32.a/libgdi32.a thunks are 8 bytes and list USER32 first.
MODULE_LINK_FLAGS := kernel32.lib
SDK_DIR ?= inputs/sdk
WIN32_IMPORT_LIB_DIR := $(abspath $(SDK_DIR))
LINK_LIBS := psdk-2600.2180/Lib/User32.Lib psdk-2600.2180/Lib/Gdi32.Lib

include $(MODULE_DIR)/sources.mk
include $(MODULE_DIR)/units.mk
