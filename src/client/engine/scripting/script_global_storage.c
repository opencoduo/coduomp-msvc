#include "script_runtime.h"
#include "scripting/script_value.h"
#include "scripting/script_memory.h"

/*
 * NOT_FROM_ORIGINAL_SOURCE_STORAGE_FILE
 *
 * This is a portable source-level storage aggregation, not a claim that these
 * independently linked C objects reproduce the original executable's physical
 * global layout. The recovered script compiler, VM, string pool, and variable
 * allocator prove the state roles through their original machine-code
 * consumers; keeping their definitions together makes missing storage a link
 * error instead of allowing translation units to invent private copies. Exact
 * original addresses remain a separate recovery audit where they affect
 * behavior or ownership.
 */

/* Retail reads the 16-bit roots below with dword loads (GetBuiltin 0x0047be16, Scr_EndLoadScripts
 * 0x004803f9/0x00480445, Scr_LoadAnimTreeAtIndex 0x004797ed), which this compiler emits only for defined
 * storage, not for communal tentative definitions; this unit is C++, so plain definitions are defined storage.
 * One struct over the range was tried and rejected: its escaped address (Scr_UsingTree's out-parameter,
 * Scr_NearHook's import table) forces reloads that retail does not have. */

/* Retail region 1 of scr_main, 0x009d65f4..0x009d67c7 in c1-key order. No source names are known; every name
 * here except script_stringCanonicalCount, script_animTreeRoot and script_runtimeDeveloperScriptFlag is a recovery
 * name chosen for key order. */
script_export_callbacks_t script_gameExportRoutines;
script_vm_callback_slot_t script_gameImportRoutines[SCRIPT_IMPORT_CALLBACK_COUNT];
uint16_t script_currentTreeIndex;
uint16_t script_codeObject;
int32_t script_pendingLoadCount;
int32_t script_developerEnabled;
uint16_t script_stringCanonicalCount;
uint8_t script_scriptsLoading;
uint8_t script_loadingAnimTree;
uint16_t script_animTreeRoot;
qboolean script_runtimeDeveloperScriptFlag;
uint16_t *script_canonicalStrMap;
uint16_t script_scriptHandles;
int32_t script_debugReportMode;

/* Retail region 2 (explicit zero, declaration order) 0x0389fe18..0x0389fe23. */
uint8_t *script_codeBase = 0;
uint8_t *script_codeEnd = 0;
size_t script_codeSize = 0;

/*
 * Original initialized-data value: no serialized source-file set is active.
 * ShutdownOpcodeLookup restores this sentinel after freeing saved sources.
 */
int32_t script_savedSourceFileCount = SCRIPT_SAVED_SOURCE_FILE_COUNT_NONE;

/* The other units' script state is defined in its own unit: scr_compiler (script_code_emit.c),
 * scr_memorytree (script_memory.c), scr_parser (script_error_reporting.c), scr_stringlist (script_string.c
 * piece 2), scr_variable (script_serialization.c), scr_vm (script_vm.cpp), scr_animtree's explicit-zero
 * script_animCheckEnabled (script_anim_runtime.c) and xanim_poolPayloadSlot (xanim_globals.c).
 * script_variableTypeNames is defined at the end of the scr_vm unit (script_value.c). */
