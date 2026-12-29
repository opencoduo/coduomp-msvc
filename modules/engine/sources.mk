# Source units linked into CoDUOMP.exe, in stock link order.
# The seed's public .cpp units
# are held out until the original C/C++ unit split is established.
# src/zlib is zlib 1.1.4 with unzip 0.15 and its id additions, in retail's alphabetical unit
# order with compress.c and uncompr.c (retail 0x4b4080, 0x4b9c80); src/jpeg (IJG JPEG 6b)
# is JPEG_SOURCES below, linked from libjpeg.lib. Their link positions are provisional.
# Within the client, com, system, ui, qcommon, math, collision, scripting and late renderer
# blocks, units follow retail image order (median retail RVA per unit); link order sets LTCG
# compile order.
# script_error_reporting.c sits at its retail place in the scripting block and platform_gamma.c
# links last of the Com_Error-cycle units (retail: just before the JPEG units), after
# backend_geometry.c; with q_shared.h's Q3 declaration order this enters the cycle at
# Com_DPrintf -> Com_PrintMessage and reaches Com_Error before FS_BuildOSPath_Internal.
# retail engine unit order. src/client/engine/units/<unit>.c wrappers include the engine
# C files (and file pieces) of each retail translation unit in retail address order (unit map:
# modules/engine/); C++ (/TP), /GL- and zlib units stay single
# objects at their retail position.
SOURCES := \
	src/client/engine/units/gamma.c \
	src/client/engine/units/com_buildversion.c \
	src/client/engine/units/cl_cgame.c \
	src/client/engine/units/cl_cin.c \
	src/client/engine/units/fastround.c \
	src/client/engine/units/cl_console.c \
	src/client/engine/units/cl_input.c \
	src/client/engine/units/cl_keys.c \
	src/client/engine/units/cl_main.c \
	src/client/engine/units/cl_net_chan.c \
	src/client/engine/units/cl_parse.c \
	src/client/engine/units/cl_scrn.c \
	src/client/engine/units/cl_ui.c \
	src/client/engine/units/cm_load.c \
	src/client/engine/units/cm_patch.c \
	src/client/engine/units/cm_polylib.c \
	src/client/engine/units/cm_staticmodels.c \
	src/client/engine/units/cm_terrain.c \
	src/client/engine/units/cm_test.c \
	src/client/engine/units/q_fabs.c \
	src/client/engine/units/cm_trace.c \
	src/client/engine/units/cm_world.c \
	src/client/engine/units/cmd.c \
	src/client/engine/units/files.c \
	src/client/engine/units/q_math.c \
	src/client/engine/units/com_memory.c \
	src/client/engine/units/com_soundalias.c \
	src/client/engine/units/common.c \
	src/client/engine/units/cvar.c \
	src/client/engine/units/cvar_tail.c \
	src/client/engine/units/dl_download.c \
	src/client/engine/units/files_tail.c \
	src/client/engine/units/huffman.c \
	src/client/engine/units/l_libvar.c \
	src/client/engine/units/l_log.c \
	src/client/engine/units/l_memory.c \
	src/client/engine/units/l_precomp.c \
	src/client/engine/units/l_script.c \
	src/client/engine/units/md4.c \
	src/client/engine/units/msg.c \
	src/client/engine/units/net_chan.c \
	src/client/engine/units/com_parse.c \
	src/client/engine/units/q_shared.c \
	src/client/engine/units/snd_miles.c \
	src/client/engine/units/statmon.c \
	src/client/engine/units/sv_ccmds.c \
	src/client/engine/units/sv_client.c \
	src/client/engine/units/sv_game.c \
	src/client/engine/units/sv_init.c \
	src/client/engine/units/sv_main.c \
	src/client/engine/units/sv_net_chan.c \
	src/client/engine/units/sv_snapshot.c \
	src/client/engine/units/sv_world.c \
	src/client/engine/units/vm.c \
	src/client/engine/units/win_files.c \
	src/client/engine/units/win_cpu.c \
	src/client/engine/units/win_input.c \
	src/client/engine/units/win_localize.c \
	src/client/engine/units/win_main.c \
	src/client/engine/units/win_net.c \
	src/client/engine/units/win_shared.c \
	src/client/engine/units/win_splash.c \
	src/client/engine/units/win_syscon.c \
	src/client/engine/units/win_wndproc.c \
	src/client/engine/localization/seh_text.c \
	src/client/engine/localization/stringed_ingame.cpp \
	src/client/engine/localization/stringed_interface.cpp \
	src/client/engine/units/scr_animtree.c \
	src/client/engine/units/scr_compiler.c \
	src/client/engine/units/scr_main.c \
	src/client/engine/units/scr_memorytree.c \
	src/client/engine/units/scr_parser.c \
	src/client/engine/units/scr_parsetree.c \
	src/client/engine/units/scr_stringlist.c \
	src/client/engine/units/scr_tempmemory.c \
	src/client/engine/units/scr_variable.c \
	src/client/engine/units/scr_vm.c \
	src/client/engine/units/scr_yacc.c \
	src/client/engine/units/dobj.c \
	src/client/engine/units/xanim.c \
	src/client/engine/units/xmodel.c \
	src/client/engine/units/xsurface.c \
	src/client/engine/units/effects.c \
	src/client/engine/effects/fx_export.cpp \
	src/client/engine/effects/fx_memory.c \
	src/client/engine/effects/fx_primitives.cpp \
	src/client/engine/effects/fx_scheduler.cpp \
	src/client/engine/effects/fx_helper.c \
	src/client/engine/effects/fx_template.cpp \
	src/client/engine/effects/fx_save.c \
	src/client/engine/effects/fx_util.cpp \
	src/client/engine/parser/generic_parser.cpp \
	src/zlib/adler32.c \
	src/zlib/compress.c \
	src/zlib/crc32.c \
	src/zlib/deflate.c \
	src/zlib/infblock.c \
	src/zlib/infcodes.c \
	src/zlib/inffast.c \
	src/zlib/inflate.c \
	src/zlib/inftrees.c \
	src/zlib/infutil.c \
	src/zlib/trees.c \
	src/zlib/uncompr.c \
	src/zlib/unzip.c \
	src/zlib/zutil.c \
	src/client/engine/platform/pbcl.cpp \
	src/client/engine/platform/pbsv.cpp

# Renderer library: retail linked these 34 /GL units as a static library searched after
# Shell32 (a project dependency appended to the link line). Its import thunks are late-block thunks, its
# common groups follow the library pull order, and the linker's breadth-first pull order (members loaded by
# project references, then each member's undefined symbols in c1 symbol-hash order) gives retail's .text
# order. module.mk archives them into renderer.lib; member order inside the archive does not matter.
RENDERER_SOURCES := \
	src/client/engine/units/tr_backend.c \
	src/client/engine/units/tr_init.c \
	src/client/engine/units/tr_lightvis.c \
	src/client/engine/units/tr_vbo.c \
	src/client/engine/units/win_qgl.c \
	src/client/engine/units/tr_main.c \
	src/client/engine/units/tr_scene.c \
	src/client/engine/units/tr_debug.c \
	src/client/engine/units/tr_shadows.c \
	src/client/engine/units/tr_font.c \
	src/client/engine/units/tr_shade.c \
	src/client/engine/units/tr_flares.c \
	src/client/engine/units/tr_cmds.c \
	src/client/engine/units/tr_surface.c \
	src/client/engine/units/win_glimp.c \
	src/client/engine/units/tr_shader.c \
	src/client/engine/units/tr_image.c \
	src/client/engine/units/tr_bsp.c \
	src/client/engine/units/noise.c \
	src/client/engine/units/tr_dpvs.c \
	src/client/engine/units/tr_smodel_cache.c \
	src/client/engine/units/tr_sky.c \
	src/client/engine/units/tr_marks.c \
	src/client/engine/units/tr_vertexprog.c \
	src/client/engine/units/tr_model.c \
	src/client/engine/units/tr_smodel.c \
	src/client/engine/units/tr_water.c \
	src/client/engine/units/tr_world.c \
	src/client/engine/units/tr_shade_ati.c \
	src/client/engine/units/tr_shade_nv.c \
	src/client/engine/units/tr_shade_arb.c \
	src/client/engine/units/tr_xmodel.c \
	src/client/engine/units/tr_shade_calc.c \
	src/client/engine/units/gl_gamma.c


# IJG JPEG 6b library objects (makefile.vc order, jctrans/jdatadst/jdtrans included): retail links
# them from a library after every project object (0x00524060..0x005397b4, after the gl gamma
# unit), in member pull order (jdapistd, jdapimin, jcapimin, jcomapi, jcparam, jcapistd, jerror,
# ...), and never pulls the three transcoding/stdio-destination members. module.mk archives
# them into libjpeg.lib.
JPEG_SOURCES := \
	src/jpeg/jcapimin.c \
	src/jpeg/jcapistd.c \
	src/jpeg/jctrans.c \
	src/jpeg/jcparam.c \
	src/jpeg/jdatadst.c \
	src/jpeg/jcinit.c \
	src/jpeg/jcmaster.c \
	src/jpeg/jcmarker.c \
	src/jpeg/jcmainct.c \
	src/jpeg/jcprepct.c \
	src/jpeg/jccoefct.c \
	src/jpeg/jccolor.c \
	src/jpeg/jcsample.c \
	src/jpeg/jchuff.c \
	src/jpeg/jcphuff.c \
	src/jpeg/jcdctmgr.c \
	src/jpeg/jfdctfst.c \
	src/jpeg/jfdctflt.c \
	src/jpeg/jfdctint.c \
	src/jpeg/jdapimin.c \
	src/jpeg/jdapistd.c \
	src/jpeg/jdtrans.c \
	src/jpeg/jdatasrc.c \
	src/jpeg/jdmaster.c \
	src/jpeg/jdinput.c \
	src/jpeg/jdmarker.c \
	src/jpeg/jdhuff.c \
	src/jpeg/jdphuff.c \
	src/jpeg/jdmainct.c \
	src/jpeg/jdcoefct.c \
	src/jpeg/jdpostct.c \
	src/jpeg/jddctmgr.c \
	src/jpeg/jidctfst.c \
	src/jpeg/jidctflt.c \
	src/jpeg/jidctint.c \
	src/jpeg/jidctred.c \
	src/jpeg/jdsample.c \
	src/jpeg/jdcolor.c \
	src/jpeg/jquant1.c \
	src/jpeg/jquant2.c \
	src/jpeg/jdmerge.c \
	src/jpeg/jcomapi.c \
	src/jpeg/jutils.c \
	src/jpeg/jerror.c \
	src/jpeg/jmemmgr.c \
	src/jpeg/jmemnobs.c

# W3C libwww 5.4.0 with id additions: plain C objects archived
# into libwww.lib and pulled from by reference (module.mk). Archive order is alphabetical, as a
# project file lists them; the linker's pull order, not this list, sets their .text order.
LIBWWW_SOURCES := \
	src/libwww/HTAABrow.c \
	src/libwww/HTAAUtil.c \
	src/libwww/HTAccess.c \
	src/libwww/HTAlert.c \
	src/libwww/HTAnchor.c \
	src/libwww/HTANSI.c \
	src/libwww/HTArray.c \
	src/libwww/HTAssoc.c \
	src/libwww/HTAtom.c \
	src/libwww/HTBind.c \
	src/libwww/HTBInit.c \
	src/libwww/HTBound.c \
	src/libwww/HTBufWrt.c \
	src/libwww/HTCache.c \
	src/libwww/HTChannl.c \
	src/libwww/HTChunk.c \
	src/libwww/HTConLen.c \
	src/libwww/HTDialog.c \
	src/libwww/HTDigest.c \
	src/libwww/HTDir.c \
	src/libwww/HTDNS.c \
	src/libwww/HTError.c \
	src/libwww/HTEscape.c \
	src/libwww/HTEvent.c \
	src/libwww/HTEvtLst.c \
	src/libwww/HText.c \
	src/libwww/HTFile.c \
	src/libwww/HTFilter.c \
	src/libwww/HTFormat.c \
	src/libwww/HTFSave.c \
	src/libwww/HTFTP.c \
	src/libwww/HTFTPDir.c \
	src/libwww/HTFWrite.c \
	src/libwww/HTGopher.c \
	src/libwww/HTGuess.c \
	src/libwww/HTHeader.c \
	src/libwww/HTHInit.c \
	src/libwww/HTHome.c \
	src/libwww/HTHost.c \
	src/libwww/HTIcons.c \
	src/libwww/HTInet.c \
	src/libwww/HTInit.c \
	src/libwww/HTLib.c \
	src/libwww/HTLink.c \
	src/libwww/HTList.c \
	src/libwww/HTLocal.c \
	src/libwww/HTLog.c \
	src/libwww/HTMemory.c \
	src/libwww/HTMerge.c \
	src/libwww/HTMethod.c \
	src/libwww/HTMIME.c \
	src/libwww/HTMIMERq.c \
	src/libwww/HTMIMImp.c \
	src/libwww/HTMIMPrs.c \
	src/libwww/HTML.c \
	src/libwww/HTMLGen.c \
	src/libwww/HTMLPDTD.c \
	src/libwww/HTMulti.c \
	src/libwww/HTNDir.c \
	src/libwww/HTNet.c \
	src/libwww/HTNews.c \
	src/libwww/HTNewsLs.c \
	src/libwww/HTNewsRq.c \
	src/libwww/HTNoFree.c \
	src/libwww/HTParse.c \
	src/libwww/HTPEP.c \
	src/libwww/HTPlain.c \
	src/libwww/HTProfil.c \
	src/libwww/HTProt.c \
	src/libwww/HTProxy.c \
	src/libwww/HTReader.c \
	src/libwww/HTReqMan.c \
	src/libwww/HTResponse.c \
	src/libwww/HTRules.c \
	src/libwww/HTSChunk.c \
	src/libwww/HTStream.c \
	src/libwww/HTString.c \
	src/libwww/HTTChunk.c \
	src/libwww/HTTCP.c \
	src/libwww/HTTee.c \
	src/libwww/HTTelnet.c \
	src/libwww/HTTeXGen.c \
	src/libwww/HTTimer.c \
	src/libwww/HTTP.c \
	src/libwww/HTTPGen.c \
	src/libwww/HTTPReq.c \
	src/libwww/HTTrace.c \
	src/libwww/HTTrans.c \
	src/libwww/HTUser.c \
	src/libwww/HTUTree.c \
	src/libwww/HTUU.c \
	src/libwww/HTWriter.c \
	src/libwww/HTWWWStr.c \
	src/libwww/md5.c \
	src/libwww/SGML.c
