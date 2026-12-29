# uo_game_mp_x86.dll — server game module.
TARGET := uo_game_mp_x86.dll
MAP_NAME := uo_game_mp_x86.map
# Original CodeView record names this PDB; its GUID and age (4) are not reproduced. The link writes it at
# the original path (record at 0x20080df8) in the toolkit's wine prefix (Makefile PDB_ORIGINAL_DIR).
PDB_NAME := game_mp_x86.pdb
PDB_ORIGINAL_DIR := g:\game\main
# SHA-256 of the original file: 9ad513d1a6c0b19711a1c1c2051560c723f92b2ba583bdc3604ffc1ccc9fbfd3
LINK_INPUTS := $(MODULE_DIR)/config/game.def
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
