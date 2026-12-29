# Per-unit compiler settings for CoDUOMP.exe.
# Each assignment is a setting that produces matching output, with the reason;
# it is not a claim about the original build configuration.
# After changing an assignment, invalidate the unit with `make MODULE=engine -W src/path.c`.
# engine C files compile inside the retail-unit wrappers src/client/engine/units/<unit>.c
# (sources.mk). Their per-file rules below no longer select an object; they record the setting the
# file needs, which the wrapper applies: /GS on the wrapper (rules at the end of this file), /Op as
# `#pragma optimize("p", on)` around the include. C++ (/TP), /GL- and zlib units still compile alone.

# Retail loads __security_cookie (0x5c3610) and calls __security_check_cookie
# (0x5775a9) in char-buffer functions of each of these units.
# Com_Error 0x43a020, Com_EventLoop 0x43abc0, Netchan_Transmit
# 0x44d790 (and the uncatalogued Netchan_TransmitNextFragment 0x44d590),
# LoadScriptFile 0x448950, Com_LoadSoundAliases 0x437f40 and
# Com_SetStringEdReference 0x438a90 load the cookie.
$(BUILD_DIR)/src/client/engine/com_error.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/com_error.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/com_event_loop.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/com_event_loop.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/netchan.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/netchan.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_script.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_script.obj: $(MODULE_DIR)/config/stack-protection.rsp
# Cbuf_Execute 0x42bd60, Cmd_Exec_f 0x42be70 and Cmd_ShowChecksum_f
# 0x42bf90 load the cookie.
$(BUILD_DIR)/src/qcommon/q_command.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/q_command.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/sound/alias/sound_alias_runtime.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/sound/alias/sound_alias_runtime.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/sound/alias/sound_alias_localize.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/sound/alias/sound_alias_localize.obj: $(MODULE_DIR)/config/stack-protection.rsp
# Com_LoadSoundAliasFile 0x00437220 loads __security_cookie (0x0043722a).
$(BUILD_DIR)/src/sound/alias/sound_alias_csv.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/sound/alias/sound_alias_csv.obj: $(MODULE_DIR)/config/stack-protection.rsp
# MSG_WriteString 0x004498f0 and MSG_WriteBigString 0x004499f0 load __security_cookie (0x004498f6, 0x004499fc).
$(BUILD_DIR)/src/qcommon/msg_base.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/msg_base.obj: $(MODULE_DIR)/config/stack-protection.rsp
# NET_OutOfBandPrint 0x0044e140 and NET_OutOfBandData 0x0044e240 load __security_cookie.
$(BUILD_DIR)/src/qcommon/net_oob.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/net_oob.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/animation/dobj_core.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/animation/dobj_core.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/animation/xanim_asset_load.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/animation/xanim_asset_load.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/animation/xmodel_assets.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/animation/xmodel_assets.obj: $(MODULE_DIR)/config/stack-protection.rsp
# SV_Netchan_PrintProfileStats 0x004638a0 loads __security_cookie (0x004638a6).
$(BUILD_DIR)/src/server/engine/server_netchan.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_netchan.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/collision/collision_map_load.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/collision/collision_map_load.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/collision/collision_static_models.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/collision/collision_static_models.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_compare.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_compare.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_directory.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_directory.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_host_files.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_host_files.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_list.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_list.obj: $(MODULE_DIR)/config/stack-protection.rsp
# FS_LoadZipFile 0x42e970 loads the cookie.
$(BUILD_DIR)/src/filesystem/filesystem_pack.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_pack.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_loose_files.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_loose_files.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_open_read.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_open_read.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_open_write.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_open_write.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_pure.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_pure.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_searchpaths.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_searchpaths.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_seek.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_seek.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_short_path.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_short_path.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_write.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/filesystem/filesystem_write.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/com_config.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/com_config.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/huffman.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/huffman.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/msg_delta.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/msg_delta.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_core.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_core.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_define.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_define.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_directives.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_directives.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_evaluate.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_evaluate.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_source.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_source.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_tokenizer.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/precompiler_tokenizer.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/q_checksum.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/q_checksum.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/q_filter.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/q_filter.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/q_cvar.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/q_cvar.obj: $(MODULE_DIR)/config/stack-protection.rsp
# Shared with game/cgame, so their engine objects take /GS here only:
# Com_ScriptError 0x44e670, Com_ScriptWarning 0x44e6e0 and the Info_* buffer
# functions 0x44fb70..0x450180 load the cookie. They depend on this file so
# a flag change rebuilds them without touching the shared sources.
$(BUILD_DIR)/src/qcommon/com_parse.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/com_parse.obj: $(MODULE_DIR)/config/stack-protection.rsp $(MODULE_DIR)/units.mk
$(BUILD_DIR)/src/qcommon/info.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/info.obj: $(MODULE_DIR)/config/stack-protection.rsp $(MODULE_DIR)/units.mk
# NET_StringToAdr 0x44e420 loads the cookie (engine-only unit).
$(BUILD_DIR)/src/qcommon/net_text.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/net_text.obj: $(MODULE_DIR)/config/stack-protection.rsp
# Com_DefaultExtension 0x44f3a0 loads the cookie; its /GS prologue takes EAX,
# so LTCG passes the path in ECX (Com_WriteConfig_f 0x43c36a).
$(BUILD_DIR)/src/qcommon/q_path.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/q_path.obj: $(MODULE_DIR)/config/stack-protection.rsp $(MODULE_DIR)/units.mk
$(BUILD_DIR)/src/server/engine/server_client_gamestate.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_client_gamestate.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_packet.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_packet.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_snapshot_archive.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_snapshot_archive.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_snapshot_send.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_snapshot_send.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_startup.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_startup.obj: $(MODULE_DIR)/config/stack-protection.rsp

# These units also contain retail functions that load __security_cookie
# (0x005c3610) and call __security_check_cookie 0x005775a9.
$(BUILD_DIR)/src/client/engine/client/cgame_frame.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/cgame_frame.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/cgame_init.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/cgame_init.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/cgame_syscalls.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/cgame_syscalls.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/cinematic.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/cinematic.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/client_lifecycle.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/client_lifecycle.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/client_netchan.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/client_netchan.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/command_completion.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/command_completion.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/connectionless.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/connectionless.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/console_commands.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/console_commands.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/console_print.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/console_print.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/console_resize.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/console_resize.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/demo_recording.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/demo_recording.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/download_protocol.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/download_protocol.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/field_input.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/field_input.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/key_input.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/key_input.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/screen.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/screen.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/server_browser.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/server_browser.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/server_commands.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/server_commands.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/server_message_entities.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/client/server_message_entities.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/com_print.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/com_print.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/com_startup.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/com_startup.obj: $(MODULE_DIR)/config/stack-protection.rsp
# FxMemMgr is C++ in retail: the arena and pool descriptors are dynamically
# initialized (0x00584ed0, 0x00584f00..0x005851c8); fx_memory.h keeps C linkage.
$(BUILD_DIR)/src/client/engine/effects/fx_memory.obj: UNIT_CL_FLAGS := /TP
# SFxHelper (0x004aa5b0..0x004aac3b, after FxScheduler) is its own unit; SFxHelper::Print 0x004aa5e0 checks
# __security_cookie. C++ like the other fx units (Mac SFxHelper::*): theFxHelper's constructor folds away and
# the object joins the dynamic-init objects after theFxScheduler.
$(BUILD_DIR)/src/client/engine/effects/fx_helper.obj: UNIT_CL_FLAGS := /TP /EHsc @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/effects/fx_helper.obj: $(MODULE_DIR)/config/stack-protection.rsp
# CPrimitiveTemplate is LTCG C++ in retail: its constructor 0x004aad00 keeps
# an fs:0 EH frame for the member vectors, the parsers instantiate the VC7.1
# std::vector<int>, and ParseGroupFlags 0x004abd40, ParseFlags 0x004ac590 and
# ParseSpawnFlags 0x004ac9f0 load the cookie.
$(BUILD_DIR)/src/client/engine/effects/fx_template.obj: UNIT_CL_FLAGS := /TP /EHsc @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/effects/fx_template.obj: $(MODULE_DIR)/config/stack-protection.rsp
# The FxExport C entry points, CFxScheduler and FxUtil (with the FX_Add*
# factories 0x004b0100..0x004b236f) are LTCG C++ in retail
# (scheduler members take `this` on the stack, fs:0 EH frames for their
# std::string temporaries); RegisterEffect 0x004a65ff, the string-keyed
# PlayEffect overloads and the scheduler archive 0x004a92e6 load the cookie.
$(BUILD_DIR)/src/client/engine/effects/fx_export.obj: UNIT_CL_FLAGS := /TP /EHsc
$(BUILD_DIR)/src/client/engine/effects/fx_scheduler.obj: UNIT_CL_FLAGS := /TP /EHsc @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/effects/fx_scheduler.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/effects/fx_util.obj: UNIT_CL_FLAGS := /TP /EHsc
# fx_util also holds FX_Save/FX_Load (extern "C": no unwind states under /EHsc, so
# LTCG keeps FX_Load's primitive constructors out of line, 0x004afd64).
# The PunkBuster SDK glue is LTCG C++ in retail: stPbCl/stPbSv members take
# this in a register (stPbCl::makefn 0x004bb090 RET 4, stPbSv::AddPbEvent
# 0x004bd0c0 RET 0x10), Mac symbols are C++-mangled (LoadClientDll__6stPbClFv),
# and stPbCl::LoadClientDll 0x004bb1b0, PbClGetGuid 0x004bbc70,
# stPbSv::copyIfNotExists 0x004bcae0, stPbSv::makefn 0x004bcc80,
# stPbSv::LoadServerDll 0x004bced0 and PbSvAddStrings 0x004bd2a0 load the
# cookie.  No EH frames.
$(BUILD_DIR)/src/client/engine/platform/pbcl.obj: UNIT_CL_FLAGS := /TP @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/platform/pbcl.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/platform/pbsv.obj: UNIT_CL_FLAGS := /TP @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/platform/pbsv.obj: $(MODULE_DIR)/config/stack-protection.rsp
# The effect primitives are LTCG C++ in retail (vtables 0x005a1fc4..0x005a20dc
# without RTTI, thiscall virtuals with RET 4, no EH frames); CQuad::Draw
# 0x004a41a0 and CDecal::Draw 0x004a46e0 load the cookie.  /EHsc: with the
# destructible CFxBoltFramePtr member, every scalar deleting destructor calls
# its destructor out of line (0x004a0e63, 0x004a10e3) while ~CParticle and the
# other subclass destructors inline ~CEffect (0x004a1110).  FxPrimitives also holds the bolt-frame
# code (fx_bolt.cpp pieces; CFxBoltFrame::Acquire 0x004a0a40 returns a destructible C++ value), the model registry
# and the archive value helpers.
$(BUILD_DIR)/src/client/engine/effects/fx_primitives.obj: UNIT_CL_FLAGS := /TP /EHsc @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/effects/fx_primitives.obj: $(MODULE_DIR)/config/stack-protection.rsp
# The generic parser (CGenericParser2 0x004b2c60..0x004b3f4b) is LTCG C++ in
# retail: fs:0 EH frames around its new-expressions, thiscall RET N bodies,
# and CGPGroup::Parse 0x004b3a90 loads the cookie.
$(BUILD_DIR)/src/client/engine/parser/generic_parser.obj: UNIT_CL_FLAGS := /TP /EHsc @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/parser/generic_parser.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/filesystem/filesystem_cdkey.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/filesystem/filesystem_cdkey.obj: $(MODULE_DIR)/config/stack-protection.rsp
# Retail SEH_LocalizeTextMessage 0x00470780 checks __security_cookie. C++ in
# retail: its SE_* callees have C++ linkage (Mac SE_GetString__FPCci).
$(BUILD_DIR)/src/client/engine/localization/seh_text.obj: UNIT_CL_FLAGS := /TP /EHsc @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/localization/seh_text.obj: $(MODULE_DIR)/config/stack-protection.rsp
# The StringEd package is LTCG C++ in retail (Rich: LTCG C++ objects carry
# the LTCG C product id 0x63; the 13 plain C++ objects are the C++ runtime):
# CStringEdPackage::Clear 0x004715d0 takes this in EBX and returns RET 4, the
# bodies keep fs:0 EH frames and the VC7.1 std::map/set/vector/string
# instances, and SetupNewFileParse 0x004717d0, ParseLine 0x00471f80, AddEntry
# 0x00472330, SE_Load_Actual 0x004727c0, SE_GetNumLanguages 0x00472d10,
# SE_LoadLanguage 0x00473320 and SE_R_ListFiles 0x004781e0 load the cookie.
$(BUILD_DIR)/src/client/engine/localization/stringed_ingame.obj: UNIT_CL_FLAGS := /TP /EHsc @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/localization/stringed_ingame.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/localization/stringed_interface.obj: UNIT_CL_FLAGS := /TP /EHsc @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/localization/stringed_interface.obj: $(MODULE_DIR)/config/stack-protection.rsp
# script_error_exception.cpp, script_value.c, script_usage.c and script_vm.cpp are no
# longer separate objects; their pieces compile inside the scr_animtree, scr_variable and scr_vm units
# at their retail positions (ScriptRuntime_RaiseError 0x00488490 throws through _CxxThrowException
# 0x004884ad; Scr_Error 0x00490a50 and the Scr_Get*/Cast*/array error paths inline the ScriptErrorClass
# throw, throw info 0x005bde14; Scr_GetEntryUsage has a C++ pointer overload 0x004868e0; VM_Execute
# 0x00488e70 keeps a C++ EH frame, handler 0x00584dc0).
$(BUILD_DIR)/src/client/engine/networking/net_address.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/networking/net_address.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/field_completion.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/field_completion.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/q_shared_engine.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/q_shared_engine.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/sound/sound_alias_localize_command.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/sound/sound_alias_localize_command.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/sound/sound_system.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/sound/sound_system.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_console.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_console.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_cpu.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_cpu.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_event.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_event.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_files.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_files.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_main.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_main.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_platform.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_platform.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_process_lock.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/system_process_lock.obj: $(MODULE_DIR)/config/stack-protection.rsp
# (0x5775a9) in char-buffer functions of each of these renderer units.
$(BUILD_DIR)/src/client/engine/renderer/backend_shader_stage.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/backend_shader_stage.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/backend_sky.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/backend_sky.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/gl_debug_wrappers.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/gl_debug_wrappers.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/gl_logging_controller.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/gl_logging_controller.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/platform_gamma.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/platform_gamma.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/platform_wgl.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/platform_wgl.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/qgl_dispatch.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/qgl_dispatch.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_dpvs.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_dpvs.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_font.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_font.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_image.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_image.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_init.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_init.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_light_visibility.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_light_visibility.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_model_load.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_model_load.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_model_register.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_model_register.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_orientation.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_orientation.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_scene.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_scene.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_screenshot.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_screenshot.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_shader_parse.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_shader_parse.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_static_model_register.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_static_model_register.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_static_model_shader.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_static_model_shader.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_text.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_text.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_water.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_water.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_world_load.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/renderer/renderer_world_load.obj: $(MODULE_DIR)/config/stack-protection.rsp

# Scripting units whose retail char-buffer functions load __security_cookie
# (0x5c3610) and call __security_check_cookie (0x5775a9): SL_GetStringForFloat
# 0x482c10, Scr_LoadScript, Scr_AddFields, Scr_LoadAnimTreeInternal, CompileError
# 0x481a10, CompileError2 0x481ad0.
$(BUILD_DIR)/src/scripting/script_anim_runtime.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/scripting/script_anim_runtime.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/scripting/script_compile_load.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/scripting/script_compile_load.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/scripting/script_error_reporting.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/scripting/script_error_reporting.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/scripting/script_import_fields.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/scripting/script_import_fields.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/scripting/script_string.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/scripting/script_string.obj: $(MODULE_DIR)/config/stack-protection.rsp

# The generated parser (script_yy_parse.c) compiles inside the scr_yacc unit (LTCG, /GS);
# retail yyparse (0x490f50) calls every node constructor with stack arguments because the constructors
# take by-value sval_u words (prepend_node 0x482180 and append_node 0x4821e0 read [esp+4]/[esp+8]).

# Retail VectorNormalizeFast 0x00431730 copies the vector to stack locals and
# stores the squared sum and estimate (the game/cgame /Op shape); VectorNormalize
# 0x004315a0 stays a call with its argument in ESI.
$(BUILD_DIR)/src/math/vector_normalization_geometry.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/vector_normalization_geometry.obj: $(MODULE_DIR)/config/consistent-float.rsp

# AngleNormalize360 (0x00433cd0, inlined into RE_StretchPicRotate 0x004f03cb)
# stores its packed int-to-float conversion to binary32 before the scale, the
# game/cgame /Op shape.
$(BUILD_DIR)/src/math/angle_normalization.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angle_normalization.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Engine q_math is /Op as in game/cgame: _VectorLength 0x00431400 and
# VectorDistance 0x00431450 store their locals and call _CIsqrt, and
# R_ShowLeafLights (0x004c6160) / R_CreateStaticModel (0x00519696) call
# VectorDistanceSquared 0x004314a0 / VectorMax 0x004318a0 out of line.
$(BUILD_DIR)/src/math/q_math.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/q_math.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Retail CrossProduct 0x00431550 sits in the /Op q_math run (_VectorLength
# 0x00431400, VectorNormalize 0x004315a0); its LTCG-inlined copy puts
# CM_PlaneFromPoints 0x0041da80 in /Op mode (edge vectors stored and reloaded).
$(BUILD_DIR)/src/math/cross_product.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/cross_product.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Retail AnglesToAxis 0x004340a0 and its LTCG-inlined copy in CM_CreateStaticModel
# (0x004231ed) keep `fld 0.0; fsub right[i]` for vec3_origin[i] - right[i];
# without /Op the folded constant becomes FCHS.
$(BUILD_DIR)/src/math/angles_to_axis.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/consistent-float.rsp
$(BUILD_DIR)/src/math/angles_to_axis.obj: $(MODULE_DIR)/config/consistent-float.rsp

# Retail engine q_math is one /Op unit (coverage): Q_random 0x004310b0
# and DirToByte 0x00431230 store each int-to-float conversion and dot product,
# vectoyaw 0x00431c80 stores its atan2 result before the 0.0 test, and
# MatrixInverse44 0x00432d30 stores every cofactor product.  The tree splits
# that unit into the files below.
$(BUILD_DIR)/src/math/byte_directions.obj $(BUILD_DIR)/src/math/color_math.obj $(BUILD_DIR)/src/math/convert_quat_to_mat.obj $(BUILD_DIR)/src/math/matrix_inverse.obj $(BUILD_DIR)/src/math/matrix_inverse44.obj $(BUILD_DIR)/src/math/normal_to_latlong.obj $(BUILD_DIR)/src/math/q_random.obj $(BUILD_DIR)/src/math/q_rint.obj $(BUILD_DIR)/src/math/quaternion_trace.obj $(BUILD_DIR)/src/math/radius_from_bounds.obj $(BUILD_DIR)/src/math/round_float.obj $(BUILD_DIR)/src/math/vector_compare_epsilon.obj $(BUILD_DIR)/src/math/vector_projection.obj $(BUILD_DIR)/src/math/vector_rotate_angles.obj $(BUILD_DIR)/src/math/direction_angles.obj $(BUILD_DIR)/src/math/angle_vectors.obj $(BUILD_DIR)/src/math/axis_to_angles.obj $(BUILD_DIR)/src/math/matrix_transform_vector43_equals.obj $(BUILD_DIR)/src/math/vector_angle_multiply.obj $(BUILD_DIR)/src/math/angle_subtract.obj $(BUILD_DIR)/src/math/angle_mod.obj $(BUILD_DIR)/src/math/pitch_for_yaw_on_normal.obj $(BUILD_DIR)/src/math/q_shared_random.obj $(BUILD_DIR)/src/math/vector_yaw.obj $(BUILD_DIR)/src/math/matrix_multiply34.obj $(BUILD_DIR)/src/math/vector_copy.obj $(BUILD_DIR)/src/math/lerp_angle.obj $(BUILD_DIR)/src/math/dobj_skel_matrix_transform_vector43.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/q-math-run.rsp
$(BUILD_DIR)/src/math/byte_directions.obj $(BUILD_DIR)/src/math/color_math.obj $(BUILD_DIR)/src/math/convert_quat_to_mat.obj $(BUILD_DIR)/src/math/matrix_inverse.obj $(BUILD_DIR)/src/math/matrix_inverse44.obj $(BUILD_DIR)/src/math/normal_to_latlong.obj $(BUILD_DIR)/src/math/q_random.obj $(BUILD_DIR)/src/math/q_rint.obj $(BUILD_DIR)/src/math/quaternion_trace.obj $(BUILD_DIR)/src/math/radius_from_bounds.obj $(BUILD_DIR)/src/math/round_float.obj $(BUILD_DIR)/src/math/vector_compare_epsilon.obj $(BUILD_DIR)/src/math/vector_projection.obj $(BUILD_DIR)/src/math/vector_rotate_angles.obj $(BUILD_DIR)/src/math/direction_angles.obj $(BUILD_DIR)/src/math/angle_vectors.obj $(BUILD_DIR)/src/math/axis_to_angles.obj $(BUILD_DIR)/src/math/matrix_transform_vector43_equals.obj $(BUILD_DIR)/src/math/vector_angle_multiply.obj $(BUILD_DIR)/src/math/angle_subtract.obj $(BUILD_DIR)/src/math/angle_mod.obj $(BUILD_DIR)/src/math/pitch_for_yaw_on_normal.obj $(BUILD_DIR)/src/math/q_shared_random.obj $(BUILD_DIR)/src/math/vector_yaw.obj $(BUILD_DIR)/src/math/matrix_multiply34.obj $(BUILD_DIR)/src/math/vector_copy.obj $(BUILD_DIR)/src/math/lerp_angle.obj $(BUILD_DIR)/src/math/dobj_skel_matrix_transform_vector43.obj: $(MODULE_DIR)/config/q-math-run.rsp

# coverage: retail MSG_WriteString 0x004498f0 / MSG_WriteBigString
# 0x004499f0, Hunk_Log 0x00435760 / Hunk_SmallLog 0x00435880 and
# Com_SoundAliasChannelForName 0x00436830 load __security_cookie.
$(BUILD_DIR)/src/qcommon/msg_base.obj $(BUILD_DIR)/src/qcommon/hunk_diagnostics.obj $(BUILD_DIR)/src/sound/alias/sound_alias_parse.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/msg_base.obj $(BUILD_DIR)/src/qcommon/hunk_diagnostics.obj $(BUILD_DIR)/src/sound/alias/sound_alias_parse.obj: $(MODULE_DIR)/config/stack-protection.rsp

# Retail server units whose char-buffer functions load
# __security_cookie (0x5c3610): SV_GetPlayerByName 0x4573d0, SV_GetMapBaseName
# 0x4575b0, SV_ConSay_f 0x458630, SV_AuthorizeRequest 0x459020, SV_DirectConnect
# 0x459b20, SV_DropClient 0x45a6b0, SV_SetConfigstring 0x45ecf0,
# SV_SendServerCommand 0x460e50, SV_Frame 0x463220, VM_Restart 0x4685c0.
$(BUILD_DIR)/src/server/engine/server_operator_clients.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_operator_clients.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_operator_maps.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_operator_maps.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_operator_runtime.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_operator_runtime.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_authorize.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_authorize.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_connect.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_connect.obj: $(MODULE_DIR)/config/stack-protection.rsp
# Retail SV_WriteDownloadToClient 0x0045b160 loads __security_cookie; it is
# the unit's only body with a local array.
$(BUILD_DIR)/src/server/engine/server_download.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_download.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_client_message.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_client_message.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_configstrings.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_configstrings.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_commands.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_commands.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_frame.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/server/engine/server_frame.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/vm_runtime.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/qcommon/vm_runtime.obj: $(MODULE_DIR)/config/stack-protection.rsp
# CM_TraceThroughBrush 0x426a80 loads the cookie (0x426a83) for its
# local axial plane and capsule end point.
$(BUILD_DIR)/src/collision/collision_trace_through_brush.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/collision/collision_trace_through_brush.obj: $(MODULE_DIR)/config/stack-protection.rsp

# IJG JPEG /GS (all of libjpeg, jerror's output_message 0x125ec0 included): module.mk.
# zlib: gen_codes (trees.c, 0x4b85c3) and unzLocateFile (unzip.c, 0x4ba6b6) load the cookie.
$(BUILD_DIR)/src/zlib/trees.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/zlib/trees.obj: $(MODULE_DIR)/config/stack-protection.rsp $(MODULE_DIR)/units.mk
$(BUILD_DIR)/src/zlib/unzip.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/zlib/unzip.obj: $(MODULE_DIR)/config/stack-protection.rsp $(MODULE_DIR)/units.mk

# Wrapper units (src/client/engine/units): /GS where any member file had it.
$(BUILD_DIR)/src/client/engine/units/gamma.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/gamma.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/com_buildversion.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/com_buildversion.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_cgame.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_cgame.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_cin.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_cin.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_console.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_console.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_input.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_input.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_keys.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_keys.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_main.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_main.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_net_chan.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_net_chan.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_parse.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_parse.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_scrn.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_scrn.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_ui.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cl_ui.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cm_load.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cm_load.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cm_staticmodels.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cm_staticmodels.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cm_trace.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cm_trace.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cmd.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cmd.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/files.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/files.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/q_math.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/q_math.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/com_memory.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/com_memory.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/com_soundalias.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/com_soundalias.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/common.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/common.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cvar.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cvar.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cvar_tail.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/cvar_tail.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/files_tail.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/files_tail.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/huffman.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/huffman.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/l_precomp.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/l_precomp.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/l_script.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/l_script.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/md4.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/md4.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/msg.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/msg.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/net_chan.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/net_chan.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/com_parse.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/com_parse.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/q_shared.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/q_shared.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/snd_miles.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/snd_miles.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_ccmds.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_ccmds.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_client.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_client.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_game.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_game.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_init.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_init.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_main.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_main.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_net_chan.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_net_chan.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_snapshot.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_snapshot.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_world.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/sv_world.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/vm.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/vm.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_files.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_files.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_cpu.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_cpu.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_main.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_main.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_net.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_net.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_shared.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_shared.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_syscon.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_syscon.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/scr_animtree.obj: UNIT_CL_FLAGS := /TP @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/scr_animtree.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/scr_compiler.obj: UNIT_CL_FLAGS := /TP @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/scr_compiler.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/scr_main.obj: UNIT_CL_FLAGS := /TP @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/scr_main.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/scr_parser.obj: UNIT_CL_FLAGS := /TP @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/scr_parser.obj: $(MODULE_DIR)/config/stack-protection.rsp
# scr_stringlist takes /EHsc (C++ exceptions, extern "C" functions assumed not to throw). It has
# no try, throw or destructor, so its own code is unchanged; under /EHsc its extern "C" callees are nothrow, so LTCG
# infers SL_FreeString (and SL_RemoveRefToString) cannot throw. VM_Execute's inlined SL_RemoveRefToString free arm
# then has no edge to the try's end, and ENDON's GetObjectVariable result is single-use propagated into
# SetNewVariableValue as in retail (0x0048c424..0x0048c44b: the index load feeds `or edi,7`); VM_Execute 191 -> 0
# rows. MT_FreeIndex (0x00480ee0) still reaches MT_Error's inline throw (0x00480d4f), so no whole-program
# inference gives this; plain /EHs is byte-identical to no /EH here.
$(BUILD_DIR)/src/client/engine/units/scr_stringlist.obj: UNIT_CL_FLAGS := /TP /EHsc @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/scr_stringlist.obj: $(MODULE_DIR)/config/stack-protection.rsp $(MODULE_DIR)/units.mk
# Retail compiles the scr_memorytree, scr_variable and scr_vm units as C++ (their bodies
# call _CxxThrowException 0x00580193 inline; their uninitialized globals sit in the per-unit .bss of
# definitions, not COMMON). Each C++ unit also carries a fixed IL symbol count (+98 here), which is
# what the former units/xanim.c placeholders stood in for.
# scr_animtree, scr_compiler, scr_main, scr_parser and scr_stringlist are C++ in retail too
# (wrapper comments give the evidence); scr_vm takes /EHs for VM_Execute's try/catch.
$(BUILD_DIR)/src/client/engine/units/scr_memorytree.obj: UNIT_CL_FLAGS := /TP
$(BUILD_DIR)/src/client/engine/units/scr_variable.obj: UNIT_CL_FLAGS := /TP @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/scr_variable.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/scr_vm.obj: UNIT_CL_FLAGS := /TP /EHs
$(BUILD_DIR)/src/client/engine/units/scr_yacc.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/scr_yacc.obj: $(MODULE_DIR)/config/stack-protection.rsp
# The DObj, XAnim and XModel units are C++ in retail: xanim's and xmodel's uninitialized
# globals referenced from other units (0x00b8d348 from cl_cgame/sv_game/scr_*, 0x00b8d3bc from dobj and
# tr_model) sit in the per-unit .bss region (C++ definitions), not COMMON; the same-version Mac build
# names xanim.cpp and xmodel.cpp (__sinit_) and mangles dobj's statics (DObjCreateDuplicateParts__FP6DObj_s).
$(BUILD_DIR)/src/client/engine/units/dobj.obj: UNIT_CL_FLAGS := /TP @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/dobj.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/xanim.obj: UNIT_CL_FLAGS := /TP @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/xanim.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/xmodel.obj: UNIT_CL_FLAGS := /TP @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/xmodel.obj: $(MODULE_DIR)/config/stack-protection.rsp
# FxArchive is C++ in retail (Mac CFxArchive::* members; thiscall bodies, ReadData/WriteData RET 4),
# like the other fx units; ReadShader/ReadModel load the cookie.
$(BUILD_DIR)/src/client/engine/units/effects.obj: UNIT_CL_FLAGS := /TP /EHsc @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/effects.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_init.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_init.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_lightvis.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_lightvis.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_vbo.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_vbo.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_qgl.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_qgl.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_main.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_main.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_scene.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_scene.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_font.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_font.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_shade.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_shade.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_flares.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_flares.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_glimp.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/win_glimp.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_shader.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_shader.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_image.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_image.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_bsp.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_bsp.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_dpvs.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_dpvs.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_sky.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_sky.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_model.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_model.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_smodel.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_smodel.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_water.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_water.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_shade_ati.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_shade_ati.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_shade_nv.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_shade_nv.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_shade_arb.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_shade_arb.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_shade_calc.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/tr_shade_calc.obj: $(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/gl_gamma.obj: UNIT_CL_FLAGS := @$(MODULE_DIR)/config/stack-protection.rsp
$(BUILD_DIR)/src/client/engine/units/gl_gamma.obj: $(MODULE_DIR)/config/stack-protection.rsp
