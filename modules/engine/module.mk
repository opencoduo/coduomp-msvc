# CoDUOMP.exe — multiplayer engine executable.
TARGET := CoDUOMP.exe
MAP_NAME := CoDUOMP.map
# Original CodeView record names this PDB; its GUID and age are not reproduced.
PDB_NAME := CoDMP.pdb
# The original CodeView path (a 0x53-byte record at 0x005bd988, so .rdata$r starts at 0x005bd9dc). The
# link writes the PDB at this exact path in the toolkit's wine prefix (Makefile PDB_ORIGINAL_DIR).
PDB_ORIGINAL_DIR := c:\Projects\Cod\Src\CompileBin\mp\ReleaseShip_mp
# SHA-256 of the original file: 64a5aab259160324078fb5f13f835d26128ba2c3c19d104a493f228434d9d205
# Period SDKs: DirectX before the Platform
# SDK, as the DirectX SDK installs itself; the compiler's CRT headers come last.
# Khronos glext.h/wglext.h are a provisional stand-in for the period copies.
SDK_DIR ?= inputs/sdk
MODULE_CL_FLAGS := /I$(SDK_DIR)/dxsdk-sum2004/Include /I$(SDK_DIR)/psdk-2600.2180/Include \
	/I$(SDK_DIR)/khronos-gl-20190326/Include
# Starting import set from the retail import table.
# mss32.dll has no period import library here. Retail's mss32 thunks are 6-byte
# Microsoft import thunks (0x005397b4..), so the import library is the one LINK writes
# for a stub mss32.dll exporting the retail decorated names (name type "name": the
# import name keeps its leading underscore; dlltool's 8-byte thunks did not match).
# Miles' MSS_auto_cleanup helper is a plain-C member of the same library: retail
# places it among the mss32 thunks, right after the AIL_shutdown thunk it registers
# (0x005399c0/0x005399d0), and MSS_Init calls it with a cdecl call (0x0045520f).
MSS32_LIB := $(BUILD_DIR)/mss32.lib
MSS32_STUB := $(BUILD_DIR)/mss32-stub
# The stub DLL is written as mss32.dll so the import library records retail's DLL name (the import directory
# string; `mss32-stub.dll` shifted every later import-name RVA by +6).
MSS32_STUB_DLL := $(BUILD_DIR)/mss32.dll
LIBWWW_LIB := $(BUILD_DIR)/libwww.lib
LIBJPEG_LIB := $(BUILD_DIR)/libjpeg.lib
RENDERER_LIB := $(BUILD_DIR)/renderer.lib
# Retail .rsrc (icon 133 and string 1): config/CoDUOMP.rc compiled by tools/rsrc-coff.py (the
# toolkit has no RC/CVTRES). The icon image is retail data under RESOURCE_DIR, outside this tree.
RESOURCE_DIR ?= inputs/resources/engine
RESOURCE_OBJ := $(BUILD_DIR)/CoDUOMP.res.obj
LINK_INPUTS := $(LIBJPEG_LIB) $(MSS32_LIB) $(LIBWWW_LIB) $(RENDERER_LIB) $(RESOURCE_OBJ)
MODULE_LINK_FLAGS := /LIBPATH:Z:$(abspath $(SDK_DIR))/psdk-2600.2180/Lib /LIBPATH:Z:$(abspath $(SDK_DIR))/dxsdk-sum2004/Lib
WIN32_IMPORT_LIB_DIR := $(abspath $(SDK_DIR))
# Library order sets the .text groups after the project code: retail has
# the JPEG library members, then WINMM, WSOCK32, mss32 and DDRAW thunks, then libwww, then KERNEL32, USER32, GDI32,
# ADVAPI32 and SHELL32 thunks, then LIBCMT. Absolute entries are build outputs. No dxguid.lib: retail
# defines its five GUIDs in project .rdata. The renderer library follows Shell32, as a
# project dependency follows the project's own libraries (sources.mk RENDERER_SOURCES).
# KERNEL32 comes from the compiler's own lib directory: its import hints equal all 120 of retail's, where
# the Platform SDK 2600.2180 library matches 9. User32/AdvAPI32/Shell32 keep the PSDK copies (17 hints
# differ; the matching VC 7.1 PlatformSDK libraries are not in the toolkit).
VC71_LIB_DIR := $(abspath $(dir $(lastword $(MSVC)))../wineprefix/drive_c/VC71/lib)
LINK_LIBS := $(abspath $(LIBJPEG_LIB)) psdk-2600.2180/Lib/WinMM.Lib psdk-2600.2180/Lib/WSock32.Lib $(abspath $(MSS32_LIB)) \
	dxsdk-sum2004/Lib/ddraw.lib $(abspath $(LIBWWW_LIB)) $(VC71_LIB_DIR)/kernel32.lib \
	psdk-2600.2180/Lib/User32.Lib psdk-2600.2180/Lib/Gdi32.Lib psdk-2600.2180/Lib/AdvAPI32.Lib \
	psdk-2600.2180/Lib/Shell32.Lib $(abspath $(RENDERER_LIB)) $(abspath $(RESOURCE_OBJ))

$(RESOURCE_OBJ): $(MODULE_DIR)/config/CoDUOMP.rc tools/rsrc-coff.py $(RESOURCE_DIR)/CoDUOMP.ico
	@mkdir -p "$(@D)"
	@python3 tools/rsrc-coff.py $(MODULE_DIR)/config/CoDUOMP.rc $(RESOURCE_DIR) "$@"
	@echo "CONVERTED $@"

$(MSS32_STUB).c: $(MODULE_DIR)/config/mss32.def
	@mkdir -p "$(@D)"
	@awk '$$2 == "==" { split($$1, d, "@"); n = d[2] / 4; a = ""; for (i = 0; i < n; i++) a = a (i ? ", " : "") "int a" i; \
		printf "__declspec(dllexport) void __stdcall %s(%s) {}\n", d[1], (n ? a : "void") } \
		$$1 == "PLACEHOLDER" { printf "__declspec(dllexport) void __cdecl %s(void) {}\n", $$2 }' "$<" > "$@"

$(MSS32_LIB): $(MSS32_STUB).c src/client/engine/sound/mss_auto_cleanup.c $(MODULE_DIR)/module.mk | require-host
	@$(MSVC) cl /nologo /c /O2 /GS- "$(MSS32_STUB).c" "/FoZ:$(abspath $(MSS32_STUB)).obj" > "$@.log" 2>&1 || { cat "$@.log"; exit 1; }
	@$(MSVC) link /nologo /dll /noentry /nodefaultlib /machine:x86 "/OUT:Z:$(abspath $(MSS32_STUB_DLL))" \
		"/IMPLIB:Z:$(abspath $(MSS32_STUB)).lib" "Z:$(abspath $(MSS32_STUB)).obj" >> "$@.log" 2>&1 || { cat "$@.log"; exit 1; }
	@$(MSVC) cl /nologo /c /O2 /MT $(MODULE_CL_FLAGS) src/client/engine/sound/mss_auto_cleanup.c \
		"/FoZ:$(abspath $(BUILD_DIR))/mss_auto_cleanup.obj" >> "$@.log" 2>&1 || { cat "$@.log"; exit 1; }
	@$(MSVC) link /lib /nologo "/OUT:Z:$(abspath $@)" "Z:$(abspath $(MSS32_STUB)).lib" \
		"Z:$(abspath $(BUILD_DIR))/mss_auto_cleanup.obj" >> "$@.log" 2>&1 || { cat "$@.log"; exit 1; }
	@echo "ARCHIVED $@"

include $(MODULE_DIR)/sources.mk
include $(MODULE_DIR)/units.mk

# W3C libwww: retail links it as plain C (Rich 0x5f, no /GL;
# callers make cdecl calls into 0x539a60..0x56c180), so its units use their own response file
# instead of cl.rsp and are archived into libwww.lib, from which the linker pulls only the
# referenced members. Retail's HT_OUTOFMEM sites push __FILE__ strings that name the original
# checkout; a #line directive at the top of each compiled copy reproduces them.
# libwww.rsp puts src/libwww ahead of the SDK include paths: the Platform SDK's http.h
# would otherwise shadow HTTP.h (file names are case-insensitive under wine).
LIBWWW_OBJECTS := $(foreach s,$(LIBWWW_SOURCES),$(BUILD_DIR)/$(basename $(s)).obj)
LIBWWW_HEADERS := $(wildcard src/libwww/*.h src/libwww/windows/*.h)
LIBWWW_FILE_DIR := \\Projects\\Cod\\Src\\3rdParty\\libwww\\Library\\src

$(BUILD_DIR)/src/libwww/%.obj: src/libwww/%.c $(MODULE_DIR)/config/libwww.rsp $(LIBWWW_HEADERS) | require-host
	@mkdir -p "$(@D)"
	@{ printf '#line 1 "%s\\\\%s"\n' '$(LIBWWW_FILE_DIR)' '$(notdir $<)'; cat "$<"; } > "$(@:.obj=.c)"
	@$(MSVC) cl /c @$(MODULE_DIR)/config/libwww.rsp $(MODULE_CL_FLAGS) "$(@:.obj=.c)" "/FoZ:$(abspath $@)" > "$@.log" 2>&1 || { echo "FAILED $< (see $@.log)"; exit 1; }
	@echo "COMPILED $<"

$(LIBWWW_LIB): $(LIBWWW_OBJECTS) $(MODULE_DIR)/sources.mk | require-host
	@$(MSVC) link /lib /nologo "/OUT:Z:$(abspath $@)" $(foreach o,$(LIBWWW_OBJECTS),"Z:$(abspath $(o))") > "$@.log" 2>&1 || { cat "$@.log"; exit 1; }
	@echo "ARCHIVED $@"

# IJG JPEG 6b (sources.mk JPEG_SOURCES): LTCG objects archived into libjpeg.lib, so the
# linker places the members it pulls after every project object in pull order, as retail
# does (0x00524060..). Retail compiled the library with /GS: output_message 0x00525ec6,
# get_dht, jpeg_make_d_derived_tbl, jpeg_make_c_derived_tbl and five more load the cookie.
JPEG_OBJECTS := $(foreach s,$(JPEG_SOURCES),$(BUILD_DIR)/$(basename $(s)).obj)
-include $(JPEG_OBJECTS:=.d)
$(JPEG_OBJECTS): UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(JPEG_OBJECTS): $(MODULE_DIR)/config/stack-protection.rsp $(MODULE_DIR)/module.mk

$(LIBJPEG_LIB): $(JPEG_OBJECTS) $(MODULE_DIR)/sources.mk | require-host
	@$(MSVC) link /lib /nologo "/OUT:Z:$(abspath $@)" $(foreach o,$(JPEG_OBJECTS),"Z:$(abspath $(o))") > "$@.log" 2>&1 || { cat "$@.log"; exit 1; }
	@echo "ARCHIVED $@"

# Renderer units (sources.mk RENDERER_SOURCES): LTCG objects archived into renderer.lib, searched after
# Shell32. The linker loads the members project references need, breadth first in c1 symbol-hash order; their .text, import thunks and common groups follow that order.
RENDERER_OBJECTS := $(foreach s,$(RENDERER_SOURCES),$(BUILD_DIR)/$(basename $(s)).obj)
-include $(RENDERER_OBJECTS:=.d)

$(RENDERER_LIB): $(RENDERER_OBJECTS) $(MODULE_DIR)/sources.mk | require-host
	@$(MSVC) link /lib /nologo "/OUT:Z:$(abspath $@)" $(foreach o,$(RENDERER_OBJECTS),"Z:$(abspath $(o))") > "$@.log" 2>&1 || { cat "$@.log"; exit 1; }
	@echo "ARCHIVED $@"
