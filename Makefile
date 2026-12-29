.DEFAULT_GOAL := all

# One shared source tree, several original modules. Select with MODULE=.
MODULE ?= game
MODULE_DIR := modules/$(MODULE)
ifeq ($(wildcard $(MODULE_DIR)/module.mk),)
$(error Unknown MODULE '$(MODULE)'; available: $(notdir $(wildcard modules/*)))
endif
SOURCES :=
UNIT_CL_FLAGS :=
# Module-wide flags after cl.rsp (for example SDK include paths outside the tree).
MODULE_CL_FLAGS :=
# Module-wide linker arguments appended after link.rsp (library paths, generated import libraries).
MODULE_LINK_FLAGS :=
# Defined before module.mk: per-unit rules in units.mk name objects under it.
BUILD_DIR ?= build/$(MODULE)
include $(MODULE_DIR)/module.mk

MSVC ?= msvc
WIN32_IMPORT_LIB_DIR ?= /usr/i686-w64-mingw32/lib
SHA256 ?= sha256sum
OBJECTS := $(foreach s,$(SOURCES),$(BUILD_DIR)/$(basename $(s)).obj)
OUTPUT := $(BUILD_DIR)/$(TARGET)
FINAL := $(BUILD_DIR)/final/$(TARGET)
MAP := $(BUILD_DIR)/$(MAP_NAME)
PDB := $(BUILD_DIR)/$(PDB_NAME)
RSP := $(BUILD_DIR)/link.rsp
# A module that sets PDB_PATH_LENGTH links its PDB at a root-independent host path whose CodeView name
# ("Z:" plus the path) has the original record's length, then moves it beside the image: the record's
# size, and so every .rdata object after it, no longer depends on the build root.
PDB_LINK_DIR = /tmp/coduo-pdb/$(shell printf '%s' '$(abspath $(BUILD_DIR))' | $(SHA256) | cut -c1-$(1))
pdb_link_path = $(if $(PDB_PATH_LENGTH),$(call PDB_LINK_DIR,$(shell expr $(PDB_PATH_LENGTH) - 18 - $(shell printf '%s' '$(notdir $(1))' | wc -c)))/$(notdir $(1)),$(abspath $(1)))
# A module that sets PDB_ORIGINAL_DIR (the original CodeView directory, e.g. c:\Projects\...) links its PDB
# at that exact Windows path inside the toolkit's wine prefix, so the record carries the original name, then
# moves it beside the image.
MSVC_WINEPREFIX ?= $(abspath $(dir $(realpath $(shell command -v $(MSVC) 2>/dev/null)))../wineprefix)
PDB_ORIGINAL_DRIVE = $(firstword $(subst :, ,$(PDB_ORIGINAL_DIR)))
PDB_ORIGINAL_HOST_DIR = $(MSVC_WINEPREFIX)/drive_$(PDB_ORIGINAL_DRIVE)/$(patsubst $(PDB_ORIGINAL_DRIVE):/%,%,$(subst \,/,$(PDB_ORIGINAL_DIR)))
pdb_link_arg = $(if $(PDB_ORIGINAL_DIR),$(PDB_ORIGINAL_DIR)\$(notdir $(1)),Z:$(call pdb_link_path,$(1)))
pdb_host_path = $(if $(PDB_ORIGINAL_DIR),$(PDB_ORIGINAL_HOST_DIR)/$(notdir $(1)),$(call pdb_link_path,$(1)))
# Header dependencies come from the compiler's own include report.
-include $(OBJECTS:=.d)

.PHONY: all modules require-host dependencies clean
ifeq ($(strip $(SOURCES)),)
all:
	@echo "Module $(MODULE) has no source units." >&2; exit 1
else
all: $(OUTPUT) $(FINAL)
endif

# Builds every module, one after another: they share the toolkit's wine prefix.
modules:
	@for m in game cgame ui engine; do $(MAKE) MODULE=$$m || exit 1; done

require-host:
	@case "$$(uname -s):$$(uname -m)" in Linux:x86_64|Linux:i686) ;; *) echo 'MSVC compilation runs on an x86 Linux host with Wine.' >&2; exit 1;; esac

$(BUILD_DIR)/%.obj: %.c $(MODULE_DIR)/config/cl.rsp | require-host
	@mkdir -p "$(@D)"
	@$(MSVC) cl /c @$(MODULE_DIR)/config/cl.rsp $(MODULE_CL_FLAGS) $(UNIT_CL_FLAGS) "$<" "/FoZ:$(abspath $@)" > "$@.log" 2>&1 || { echo "FAILED $< (see $@.log)"; exit 1; }
	@awk -v target="$@" -v root="$(CURDIR)/" -f tools/dependencies.awk "$@.log" > "$@.d"
	@echo "COMPILED $<"

# C++ units (engine): the same response file; the extension selects the language.
$(BUILD_DIR)/%.obj: %.cpp $(MODULE_DIR)/config/cl.rsp | require-host
	@mkdir -p "$(@D)"
	@$(MSVC) cl /c @$(MODULE_DIR)/config/cl.rsp $(MODULE_CL_FLAGS) $(CPP_CL_FLAGS) $(UNIT_CL_FLAGS) "$<" "/FoZ:$(abspath $@)" > "$@.log" 2>&1 || { echo "FAILED $< (see $@.log)"; exit 1; }
	@awk -v target="$@" -v root="$(CURDIR)/" -f tools/dependencies.awk "$@.log" > "$@.d"
	@echo "COMPILED $<"

# $(call link_image,OUTPUT,MAP,PDB,RSP,LOG,EXTRA_FLAGS)
define link_image
	@mkdir -p "$(dir $(1))"
	@cat $(MODULE_DIR)/config/link.rsp > "$(4)"
	@$(if $(strip $(MODULE_LINK_FLAGS) $(6)),printf '%s\n' $(MODULE_LINK_FLAGS) $(6) >> "$(4)",:)
	@printf '/OUT:Z:%s\n/MAP:Z:%s\n' '$(abspath $(1))' '$(abspath $(2))' >> "$(4)"
	@printf '/PDB:%s\n' '$(call pdb_link_arg,$(3))' >> "$(4)"
	@printf 'Z:%s\n' $(abspath $(OBJECTS)) >> "$(4)"
	@$(if $(LINK_LIBS),printf 'Z:%s\n' $(foreach l,$(LINK_LIBS),$(if $(filter /%,$(l)),$(l),$(WIN32_IMPORT_LIB_DIR)/$(l))) >> "$(4)",:)
	@$(if $(PDB_ORIGINAL_DIR),test -d "$(MSVC_WINEPREFIX)/dosdevices" || { echo 'No wine prefix at $(MSVC_WINEPREFIX); pass MSVC=<toolkit>/bin/msvc.' >&2; exit 1; },:)
	@$(if $(and $(PDB_ORIGINAL_DIR),$(filter-out c,$(PDB_ORIGINAL_DRIVE))),test -e "$(MSVC_WINEPREFIX)/dosdevices/$(PDB_ORIGINAL_DRIVE):" || ln -s ../drive_$(PDB_ORIGINAL_DRIVE) "$(MSVC_WINEPREFIX)/dosdevices/$(PDB_ORIGINAL_DRIVE):",:)
	@$(if $(or $(PDB_PATH_LENGTH),$(PDB_ORIGINAL_DIR)),mkdir -p "$(dir $(call pdb_host_path,$(3)))",:)
	@$(if $(PDB_ORIGINAL_DIR),flock "$(MSVC_WINEPREFIX)/original-pdb.lock" sh -c '$(MSVC) link "@Z:$(abspath $(4))" > "$(5)" 2>&1 && mv "$(call pdb_host_path,$(3))" "$(abspath $(3))"' || { tail -n 20 "$(5)"; exit 1; },$(MSVC) link "@Z:$(abspath $(4))" > "$(5)" 2>&1 || { tail -n 20 "$(5)"; exit 1; })
	@$(if $(PDB_PATH_LENGTH),mv "$(call pdb_link_path,$(3))" "$(abspath $(3))",:)
endef

LINK_DEPENDENCIES := $(OBJECTS) $(MODULE_DIR)/module.mk $(MODULE_DIR)/sources.mk $(LINK_INPUTS) $(MODULE_DIR)/config/link.rsp

$(OUTPUT): $(LINK_DEPENDENCIES) | require-host
	$(call link_image,$(OUTPUT),$(MAP),$(PDB),$(RSP),$(BUILD_DIR)/link.log,)
	@printf 'Complete %s linked from %s project source units.\n' '$(TARGET)' '$(words $(SOURCES))' > "$(BUILD_DIR)/build-status.txt"
	@echo "LINKED $(OUTPUT)"

# The finished file: the linked image with the original build's timestamps, debug ID, Rich header and
# import hints (config/image.txt; see tools/finish-image.py), then checked against the original's hash.
$(FINAL): $(OUTPUT) $(MODULE_DIR)/config/image.txt tools/finish-image.py
	@mkdir -p "$(@D)"
	@python3 tools/finish-image.py $(MODULE_DIR)/config/image.txt "$(OUTPUT)" "$@"
	@if printf '%s  %s\n' $(ORIGINAL_SHA256) "$@" | $(SHA256) -c - > /dev/null 2>&1; then echo "FINAL $@ (identical to the original)"; else echo "FINAL $@ (differs from the original)"; fi

dependencies:
	@for object in $(OBJECTS); do if test -f "$$object.log"; then awk -v target="$$object" -v root="$(CURDIR)/" -f tools/dependencies.awk "$$object.log" > "$$object.d"; fi; done

clean:
	@test ! -d "$(BUILD_DIR)" || rm -r "$(BUILD_DIR)"
