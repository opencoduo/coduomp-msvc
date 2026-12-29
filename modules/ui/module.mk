# uo_ui_mp_x86.dll — menu/UI module.
TARGET := uo_ui_mp_x86.dll
MAP_NAME := uo_ui_mp_x86.map
# Original CodeView record names this PDB; its GUID and age are not reproduced. The link writes it at the
# original path (record at 0x40039458) in the toolkit's wine prefix (Makefile PDB_ORIGINAL_DIR).
PDB_NAME := ui_mp.pdb
PDB_ORIGINAL_DIR := c:\Projects\Cod\Src\CompileBin\mp\ui_mp\ReleaseShip_mp
# SHA-256 of the original file: 75638ba8a57261a0a6261ca64aba74db5c3724b1b96fd297603b99066e4caa07
# Starting link settings copied from cgame (same import set: KERNEL32, USER32, GDI32).
LINK_INPUTS := $(MODULE_DIR)/config/ui.def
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
