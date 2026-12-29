// pbsv.cpp
//
// PunkBuster server game glue (CoDUOMP.exe 0x004bc9d0..0x004bd98f, LTCG
// C++).  The server object pbsv lives at 0x005cef30; its constant members
// are statically initialized, the dynamic initializer 0x00585240 only
// copies the message prefix, and the atexit thunk 0x005853b0 calls the
// destructor 0x004bd230.  Bodies without callers are retained by the
// /OPT:NOREF link.  copyIfNotExists 0x004bcae0, makefn 0x004bcc80,
// LoadServerDll 0x004bced0 and PbSvAddStrings 0x004bd2a0 check
// __security_cookie (units.mk).

#include "scripting/script_cpp_compat.h"

#include <windows.h>

#include <direct.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "pbsdk.h"

#include "qcommon/q_cvar.h"
#include "qcommon/q_command.h"
#include "../q_shared.h"
#include "../networking/net_address.h"
#include "../../../server/engine/server_client_message.h"
#include "../../../server/engine/server_punkbuster_queries.h"

extern "C" cvar_t *sv_maxclients;

stPbSv pbsv;
/* Explicit zero: retail region 2 0x0389fe98/0x0389fe9c. */
char *ConCapBuf = 0;
int ConCapBufLen = 0;

//
// copyFile (0x004bc9d0; no symbol): copies at most maxlen bytes (0 = no
// limit); true when the whole file was written.
//
int copyFile(char *src, char *dst, int maxlen)
{
	FILE *in;
	FILE *out;
	int len;
	int count;
	int written;
	int ret;
	char *buf;

	in = fopen(src, "rb");
	ret = 0;
	if (in != NULL) {
		out = fopen(dst, "wb");
		if (out != NULL) {
			fseek(in, 0, SEEK_END);
			len = ftell(in);
			if (len > 0 && (maxlen == 0 || len < maxlen)) {
				buf = new char[len];
				if (buf != NULL) {
					fseek(in, 0, SEEK_SET);
					count = fread(buf, 1, len, in);
					written = fwrite(buf, 1, count, out);
					delete [] buf;
					if (written == len)
						ret = 1;
				}
			}
			fclose(out);
		}
		fclose(in);
	}
	return ret;
}

//
// stPbSv::getBasePath (0x004bcaa0)
//
void stPbSv::getBasePath(char *path)
{
	if (m_GameQuery == NULL)
		return;
	strcpy(path, "fs_basepath");
	m_GameQuery(PB_Q_CVAR, path);
}

//
// stPbSv::copyIfNotExists (0x004bcae0): copies a PunkBuster file from the
// base path into the home path when the home path lacks it.
//
void stPbSv::copyIfNotExists(char *basepath, char *fn)
{
	char fn2[512];
	char fn1[512];

	strcpy(fn1, m_HomePath);
	strcat(fn1, fn);
	FILE *f = fopen(fn1, "rb");
	if (f != NULL) {
		fclose(f);
		return;
	}
	strcpy(fn2, basepath);
	strcat(fn2, fn);
	copyFile(fn2, fn1, 0);
}

//
// stPbSv::getHomePath (0x004bcbe0)
//
void stPbSv::getHomePath()
{
	char *path;

	if (m_GameQuery == NULL)
		return;

	path = m_HomePath;
	strcpy(path, "fs_homepath");
	m_GameQuery(PB_Q_CVAR, path);
	if (*m_HomePath == 0)
		_getcwd(m_HomePath, 251);
	if (*m_HomePath != 0) {
		if (m_HomePath[strlen(m_HomePath) - 1] != '\\')
			strcat(m_HomePath, "\\");
	}
	strcat(m_HomePath, "pb\\");
}

//
// stPbSv::makefn (0x004bcc80): on first use, a home path that differs from
// the base path is created and seeded with the PunkBuster DLLs.
//
char *stPbSv::makefn(char *buf, char *fn)
{
	char basepath[PB_PATHLEN];

	if (*m_HomePath == 0) {
		getHomePath();
		getBasePath(basepath);
		if (basepath[strlen(basepath) - 1] != '\\')
			strcat(basepath, "\\");
		strcat(basepath, "pb\\");
		if (stricmp(basepath, m_HomePath) && *basepath && *m_HomePath) {
			_mkdir(m_HomePath);
			copyIfNotExists(basepath, "pbsv.dll");
			copyIfNotExists(basepath, "pbcl.dll");
			copyIfNotExists(basepath, "pbag.dll");
		}
	}
	strcpy(buf, m_HomePath);
	strcat(buf, fn);
	return buf;
}

//
// stPbSv::UnloadAgDll (0x004bcdf0) and stPbSv::UnloadClDll (0x004bce10)
//
void stPbSv::UnloadAgDll()
{
	if (m_hPbAgDll != NULL)
		FreeLibrary(m_hPbAgDll);
	m_hPbAgDll = NULL;
}

void stPbSv::UnloadClDll()
{
	field_164 = 0;
	if (m_hPbClDll != NULL)
		FreeLibrary(m_hPbClDll);
	m_hPbClDll = NULL;
}

//
// stPbSv::ClearGameCallbacks (0x004bce30)
//
void stPbSv::ClearGameCallbacks()
{
	m_GameCommand = NULL;
	m_GameQuery = NULL;
	m_GameMsg = NULL;
	m_SendToClient = NULL;
}

//
// stPbSv::SetGameCallbacks (0x004bce50)
//
void stPbSv::SetGameCallbacks()
{
	m_GameCommand = PbSvGameCommand;
	m_GameQuery = PbSvGameQuery;
	m_GameMsg = PbSvGameMsg;
	m_SendToClient = PbSvSendToClient;
	m_SendToAddrPort = PbSvSendToAddrPort;
}

//
// stPbSv::UnloadServerDll (0x004bce90)
//
void stPbSv::UnloadServerDll()
{
	field_4 = 0;
	m_ProcessPbEvents = NULL;
	m_AddPbEvent = NULL;
	m_PbPassConnectString = NULL;
	m_PbAuthClient = NULL;
	m_PbServerTrapConsole = NULL;
	if (m_hPbSvDll != NULL)
		FreeLibrary(m_hPbSvDll);
	m_hPbSvDll = NULL;
}

//
// stPbSv::LoadServerDll (0x004bced0): installs a pending pbsvnew.dll as
// pbsv.dll (keeping the previous one as pbsvold.dll) and loads it.
//
char *stPbSv::LoadServerDll()
{
	char fn[512];
	char fn2[512];
	/* Retail parses the load-failure literal before "pbsvnew.dll" (its .rdata slot sits between "pbsvnew.dll" and
	 * makefn's run): a message local named up front, as here, does that; the name is a reconstruction. */
	char *loadFailure = "PB Error: Server DLL Load Failure";

	if (m_hPbSvDll != NULL)
		return NULL;

	UnloadServerDll();

	FILE *f = fopen(makefn(fn, "pbsvnew.dll"), "rb");
	if (f != NULL) {
		fclose(f);
		setRW(makefn(fn, "pbsvold.dll"));
		remove(makefn(fn, "pbsvold.dll"));
		rename(makefn(fn, "pbsv.dll"), makefn(fn2, "pbsvold.dll"));
		setRW(makefn(fn, "pbsv.dll"));
		remove(makefn(fn, "pbsv.dll"));
		rename(makefn(fn, "pbsvnew.dll"), makefn(fn2, "pbsv.dll"));
	}

	m_hPbSvDll = LoadLibraryA(makefn(fn, "pbsv.dll"));
	if (m_hPbSvDll == NULL)
		return loadFailure;

	m_ProcessPbEvents = (tdPbSvProcessEvents)GetProcAddress(m_hPbSvDll, "sa");
	m_AddPbEvent = (tdPbSvAddEvent)GetProcAddress(m_hPbSvDll, "sb");
	if (m_ProcessPbEvents == NULL || m_AddPbEvent == NULL) {
		UnloadServerDll();
		return "PB Error: Server DLL Get Procedure Failure";
	}

	m_ReloadServer = 0;
	return NULL;
}

//
// stPbSv::AddPbEvent (0x004bd0c0)
//
char *stPbSv::AddPbEvent(int event, int clientIndex, int datalen, char *data, int retBufLen)
{
	if (m_GameCommand == NULL)
		return NULL;

	if (m_ReloadServer || m_hPbSvDll == NULL) {
		if (m_hPbSvDll != NULL) {
			UnloadServerDll();
			return NULL;
		}
		char *err = LoadServerDll();
		if (err != NULL) {
			if (event == PB_EV_QUERY || event == PB_EV_QUERY2)
				return NULL;
			return err;
		}
	}
	return m_AddPbEvent(this, event, clientIndex, datalen, data, retBufLen);
}

//
// stPbSv::ProcessPbEvents (0x004bd130)
//
char *stPbSv::ProcessPbEvents(int level)
{
	if (m_GameCommand == NULL)
		return NULL;

	if (m_hPbSvDll == NULL) {
		if (m_ReloadServer && LoadServerDll() == NULL)
			m_AddPbEvent(this, PB_EV_INIT, PB_ALL_CLIENTS, 0, "", 0);
		return NULL;
	}
	if (m_ReloadServer) {
		UnloadServerDll();
		return NULL;
	}
	return m_ProcessPbEvents(this, level);
}

//
// stPbSv::stPbSv (0x004bd1a0)
//
stPbSv::stPbSv()
{
	m_Magic = PB_SERVER_MAGIC;
	strcpy(m_msgPrefix, "PunkBuster Server");
	m_hPbSvDll = NULL;
	m_ReloadServer = 1;
	ClearGameCallbacks();
	field_4 = 0;
	m_AddPbEvent = NULL;
	m_ProcessPbEvents = NULL;
	m_SendToAddrPort = NULL;
	m_PbPassConnectString = NULL;
	m_PbAuthClient = NULL;
	m_PbServerTrapConsole = NULL;
}

//
// stPbSv::~stPbSv (0x004bd230)
//
stPbSv::~stPbSv()
{
	UnloadServerDll();
	UnloadAgDll();
	UnloadClDll();
}

//
// PbSvAddEvent (0x004bd290)
//
char *PbSvAddEvent(int event, int clientIndex, int datalen, char *data)
{
	return pbsv.AddPbEvent(event, clientIndex, datalen, data, 0);
}

//
// PbSvAddStrings (0x004bd2a0; no symbol): sends "s1 s2" for one client.
//
#define PB_STRINGS_LEN	2048

void PbSvAddStrings(char *s1, char *s2, int clientIndex)
{
	char buf[PB_STRINGS_LEN + 2];

	if (strlen(s1) + strlen(s2) > PB_STRINGS_LEN)
		return;
	strcpy(buf, s1);
	strcat(buf, " ");
	strcat(buf, s2);
	pbsv.AddPbEvent(PB_EV_STRINGS, clientIndex, strlen(buf), buf, 0);
}

//
// PbServerInitialize (0x004bd3d0)
//
void PbServerInitialize(void)
{
	pbsv.SetGameCallbacks();
	pbsv.AddPbEvent(PB_EV_INIT, PB_ALL_CLIENTS, 0, "", 0);
	if (pbsv.m_AddPbEvent == NULL)
		Cvar_Set("sv_punkbuster", "0");
}

//
// PbServerProcessEvents (0x004bd480) and PbServerForceProcess (0x004bd490)
//
void PbServerProcessEvents(void)
{
	pbsv.ProcessPbEvents(PB_PROCESS_FRAME);
}

void PbServerForceProcess(void)
{
	pbsv.ProcessPbEvents(PB_PROCESS_FORCE);
}

//
// PbServerCompleteCommand (0x004bd4a0)
//
void PbServerCompleteCommand(char *buf, int buflen)
{
	pbsv.AddPbEvent(PB_EV_COMPLETE_CMD, PB_ALL_CLIENTS, buflen, buf, 0);
}

//
// PbPassConnectString (0x004bd500)
//
void PbPassConnectString(char *fromAddr, char *connectString)
{
	if (pbsv.m_PbPassConnectString != NULL)
		pbsv.m_PbPassConnectString(&pbsv, fromAddr, connectString);
}

//
// PbAuthClient (0x004bd520): NULL, or the reason to reject the connection.
//
char *PbAuthClient(char *fromAddr, int cl_punkbuster, char *cl_guid)
{
	if (pbsv.m_PbAuthClient == NULL)
		return NULL;
	return pbsv.m_PbAuthClient(&pbsv, fromAddr, cl_punkbuster, cl_guid);
}

//
// PbServerQuery (0x004bd540; no symbol)
//
char *PbServerQuery(void)
{
	return pbsv.AddPbEvent(PB_EV_QUERY, PB_ALL_CLIENTS, 0, NULL, 0);
}

//
// EnablePbSv (0x004bd5a0) and DisablePbSv (0x004bd600)
//
void EnablePbSv(void)
{
	pbsv.AddPbEvent(PB_EV_ENABLE, PB_ALL_CLIENTS, 0, NULL, 0);
}

void DisablePbSv(void)
{
	pbsv.AddPbEvent(PB_EV_DISABLE, PB_ALL_CLIENTS, 0, NULL, 0);
}

//
// PbCaptureConsoleOutput (0x004bd660): Com_PrintMessage and Com_VPrintf
// pass each console message to both DLLs and to the ConCapBuf capture.
//
void PbCaptureConsoleOutput(char *msg, int msglen)
{
	PbClientTrapConsole(msg, msglen);
	if (pbsv.m_PbServerTrapConsole != NULL)
		pbsv.m_PbServerTrapConsole(&pbsv, msg, msglen);
	if (ConCapBuf != NULL) {
		int buflen = strlen(ConCapBuf);
		int len = strlen(msg);
		if (buflen + len < ConCapBufLen)
			strcpy(ConCapBuf + buflen, msg);
	}
}

//
// PbSvGameCommand (0x004bd6e0)
//
char *PbSvGameCommand(char *Cmd, char *Result)
{
	if (!stricmp(Cmd, "set_sv_punkbuster")) {
		set_sv_punkbuster(Result);
		return NULL;
	}
	if (!stricmp(Cmd, "ConCapBufLen")) {
		ConCapBufLen = (int)Result;
		return NULL;
	}
	if (!stricmp(Cmd, "ConCapBuf")) {
		ConCapBuf = Result;
		return NULL;
	}
	if (!stricmp(Cmd, "Cmd_Exec")) {
		int pbcmd = !strnicmp(Result, "pb_", 3);
		Cmd_ExecuteString(Result);
		if (pbcmd)
			PbServerForceProcess();
		return NULL;
	}

	char *arg = Result;
	while (*arg == ' ')
		arg++;
	while (*arg && *arg != ' ')
		arg++;
	char *end = arg;
	while (*arg == ' ')
		arg++;

	if (!stricmp(Cmd, "DropClient")) {
		PB_DropClient(atoi(Result), arg);
		return NULL;
	}
	if (!stricmp(Cmd, "Cvar_Set")) {
		char c = *end;
		*end = 0;
		Cvar_SetExisting(Result, arg);
		*end = c;
	}
	return NULL;
}

//
// PbSvGameQuery (0x004bd820)
//
char *PbSvGameQuery(int type, char *data)
{
	data[PB_QUERY_LEN] = 0;

	switch (type) {
	case PB_Q_MAXCLIENTS:
		itoa(sv_maxclients->integer, data, 10);
		break;
	case PB_Q_CLIENT:
		if (!Pb_Q_client(atoi(data), data))
			return "PB Error: Query Failed";
		break;
	case PB_Q_CVAR: {
		cvar_t *var = Cvar_FindVar(data);
		strncpy(data, var == NULL ? "" : var->string, PB_QUERY_LEN);
		break;
	}
	case PB_Q_STATS:
		if (!Pb_Q_stats(atoi(data), data))
			return "PB Error: Query Failed";
		break;
	}
	return NULL;
}

//
// PbSvGameMsg (0x004bd900)
//
char *PbSvGameMsg(char *msg, int type)
{
	if (strnicmp(pbsv.m_msgPrefix, "[skipnotify]", 12))
		PbMsgToScreen(pbsv.m_msgPrefix, msg);
	else
		Com_Printf("%s: %s\n", pbsv.m_msgPrefix + 12, msg);
	return NULL;
}

//
// PbSvSendToClient (0x004bd950)
//
char *PbSvSendToClient(int datalen, char *data, int index)
{
	SV_SendPbPacket(datalen, data, index);
	return NULL;
}

//
// PbSvSendToAddrPort (0x004bd970)
//
char *PbSvSendToAddrPort(char *addr, unsigned short port, int datalen, char *data)
{
	Sys_SendPacketByName(addr, port, datalen, data);
	return NULL;
}
