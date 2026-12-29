// pbcl.cpp
//
// PunkBuster client game glue (CoDUOMP.exe 0x004baed0..0x004bc8cf, LTCG
// C++).  The client object pbcl lives at 0x005ced88; its constant members
// are statically initialized, the dynamic initializer 0x005851f0 only
// copies the message prefix, and the atexit thunk 0x00585360 runs the
// inlined destructor.  The bodies of this file without callers (the
// constructor and destructor copies, the member helpers, the
// PbClientProcessEvents thunks, MD5Init, PbClGetGuid) are retained by the
// /OPT:NOREF link.  LoadClientDll 0x004bb1b0 and PbClGetGuid 0x004bbc70
// check __security_cookie (units.mk).

#include "scripting/script_cpp_compat.h"

#include <windows.h>

#include <ctype.h>
#include <direct.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "pbsdk.h"

#include "qcommon/q_cvar.h"
#include "qcommon/q_key_types.h"
#include "qcommon/info.h"
#include "qcommon/vm_runtime.h"
#include "../q_shared.h"
extern "C" {
#include "../client/server_browser.h"
}
#include "../networking/net_address.h"

stPbCl pbcl;
/* Explicit zero: retail region 2 0x0389fe94. */
void *PbClientHinstance = 0;

//
// MD5 (RSA Data Security reference implementation, MD5Init seeded).
//
typedef unsigned long UINT4;
typedef struct {
	UINT4 i[2];					// number of _bits_ handled mod 2^64
	UINT4 buf[4];				// scratch buffer
	unsigned char in[64];		// input buffer
	unsigned char digest[16];	// actual digest after MD5Final call
}
MD5_CTX;
void MD5Init(MD5_CTX *mdContext, unsigned long pseudoRandomNumber);
void MD5Update(MD5_CTX *mdContext, unsigned char *inBuf, unsigned int inLen);
void MD5Final(MD5_CTX *mdContext);
unsigned char PADDING[64] = {
	0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};
// F, G, H and I are basic MD5 functions
#define F(x, y, z) (((x) & (y)) | ((~x) & (z)))
#define G(x, y, z) (((x) & (z)) | ((y) & (~z)))
#define H(x, y, z) ((x) ^ (y) ^ (z))
#define I(x, y, z) ((y) ^ ((x) | (~z)))
// ROTATE_LEFT rotates x left n bits
#define ROTATE_LEFT(x, n) (((x) << (n)) | ((x) >> (32-(n))))
// FF, GG, HH, and II transformations for, 2, 3, and 4
// Rotation is separate from addition to prevent recomputation
#define FF(a, b, c, d, x, s, ac) \
  {(a) += F ((b), (c), (d)) + (x) + (UINT4)(ac); \
   (a) = ROTATE_LEFT ((a), (s)); \
   (a) += (b); \
  }
#define GG(a, b, c, d, x, s, ac) \
  {(a) += G ((b), (c), (d)) + (x) + (UINT4)(ac); \
   (a) = ROTATE_LEFT ((a), (s)); \
   (a) += (b); \
  }
#define HH(a, b, c, d, x, s, ac) \
  {(a) += H ((b), (c), (d)) + (x) + (UINT4)(ac); \
   (a) = ROTATE_LEFT ((a), (s)); \
   (a) += (b); \
  }
#define II(a, b, c, d, x, s, ac) \
  {(a) += I ((b), (c), (d)) + (x) + (UINT4)(ac); \
   (a) = ROTATE_LEFT ((a), (s)); \
   (a) += (b); \
  }
#define PB_GUID_SEED1	11961507
#define PB_GUID_SEED2	334422

//
// stristr (0x004baed0): case-insensitive strstr; the first match of the
// lower-case first character wins unless an upper-case match lies before
// it.
//
const char *stristr(const char *s, const char *find)
{
	char uc[2] = "X";
	char lc[2] = "x";
	const char *p;
	const char *ret = NULL;
	int len;

	if (s == NULL || find == NULL || *find == 0)
		return s;

	len = strlen(find);
	lc[0] = tolower(*find);
	p = s;
	while (ret == NULL && (p = strstr(p, lc)) != NULL) {
		if (!strnicmp(p, find, len))
			ret = p;
		p++;
	}

	uc[0] = toupper(*find);
	if (lc[0] != uc[0]) {
		for (p = strstr(s, uc); p != NULL; p = strstr(p + 1, uc)) {
			if (!strnicmp(p, find, len)) {
				if (ret == NULL)
					return p;
				if (p < ret)
					return p;
				return ret;
			}
		}
	}
	return ret;
}

//
// setRW (0x004bafe0)
//
void setRW(char *fn)
{
	_chmod(fn, _S_IREAD | _S_IWRITE);
}

//
// stPbCl::getHomePath (0x004baff0)
//
void stPbCl::getHomePath()
{
	char *path;

	if (m_GameQuery == NULL)
		return;

	path = m_HomePath;
	strcpy(path, "fs_homepath");
	m_GameQuery(PB_Q_CVAR, path);
	if (*m_HomePath == 0)
		_getcwd(m_HomePath, 255);
	if (*m_HomePath != 0) {
		if (m_HomePath[strlen(m_HomePath) - 1] != '\\')
			strcat(m_HomePath, "\\");
	}
	strcat(m_HomePath, "pb\\");
}

//
// stPbCl::makefn (0x004bb090)
//
char *stPbCl::makefn(char *buf, char *fn)
{
	if (*m_HomePath == 0)
		getHomePath();
	strcpy(buf, m_HomePath);
	strcat(buf, fn);
	return buf;
}

//
// stPbCl::UnloadAgDll (0x004bb0f0)
//
void stPbCl::UnloadAgDll()
{
	if (m_hPbAgDll != NULL) {
		FreeLibrary(m_hPbAgDll);
		m_hPbAgDll = NULL;
	}
}

//
// stPbCl::ClearGameCallbacks (0x004bb110)
//
void stPbCl::ClearGameCallbacks()
{
	m_GameCommand = NULL;
	m_GameQuery = NULL;
	m_GameMsg = NULL;
	m_SendToServer = NULL;
}

//
// stPbCl::SetGameCallbacks (0x004bb130)
//
void stPbCl::SetGameCallbacks()
{
	m_GameCommand = PbClGameCommand;
	m_GameQuery = PbClGameQuery;
	m_GameMsg = PbClGameMsg;
	m_SendToServer = PbClSendToServer;
	m_SendToAddrPort = PbClSendToAddrPort;
	m_GlQuery = PbGlQuery;
}

//
// stPbCl::UnloadClientDll (0x004bb170)
//
void stPbCl::UnloadClientDll()
{
	m_ProcessPbEvents = NULL;
	m_AddPbEvent = NULL;
	m_PbClientConnecting = NULL;
	m_PbTrapPreExecCmd = NULL;
	m_PbClientTrapConsole = NULL;
	if (m_hPbClDll != NULL) {
		FreeLibrary(m_hPbClDll);
		m_hPbClDll = NULL;
	}
}

//
// stPbCl::LoadClientDll (0x004bb1b0): installs a pending pbclnew.dll as
// pbcl.dll (keeping the previous one as pbclold.dll) and loads it.
//
char *stPbCl::LoadClientDll()
{
	char fn[512];
	char fn2[512];

	if (m_hPbClDll != NULL)
		return NULL;

	UnloadClientDll();

	FILE *f = fopen(makefn(fn, "pbclnew.dll"), "rb");
	if (f != NULL) {
		fclose(f);
		setRW(makefn(fn, "pbclold.dll"));
		remove(makefn(fn, "pbclold.dll"));
		rename(makefn(fn, "pbcl.dll"), makefn(fn2, "pbclold.dll"));
		setRW(makefn(fn, "pbcl.dll"));
		remove(makefn(fn, "pbcl.dll"));
		rename(makefn(fn, "pbclnew.dll"), makefn(fn2, "pbcl.dll"));
	}

	m_hPbClDll = LoadLibraryA(makefn(fn, "pbcl.dll"));
	if (m_hPbClDll == NULL)
		return "PB Error: Client DLL Load Failure";

	m_ProcessPbEvents = (tdPbClProcessEvents)GetProcAddress(m_hPbClDll, "ca");
	m_AddPbEvent = (tdPbClAddEvent)GetProcAddress(m_hPbClDll, "cb");
	if (m_ProcessPbEvents == NULL || m_AddPbEvent == NULL) {
		UnloadClientDll();
		return "PB Error: Client DLL Get Procedure Failure";
	}

	m_ReloadClient = 0;
	return NULL;
}

//
// stPbCl::AddPbEvent (0x004bb380): (re)loads the DLL when needed and
// forwards the event.  A load failure is returned to the caller, except for
// the two query events.
//
char *stPbCl::AddPbEvent(int event, int datalen, char *data, int retBufLen)
{
	if (m_GameCommand == NULL)
		return NULL;

	if (m_ReloadClient || m_hPbClDll == NULL) {
		if (m_hPbClDll != NULL) {
			UnloadClientDll();
			return NULL;
		}
		char *err = LoadClientDll();
		if (err != NULL) {
			if (event == PB_EV_QUERY || event == PB_EV_QUERY2)
				return NULL;
			return err;
		}
	}
	return m_AddPbEvent(this, event, datalen, data, retBufLen);
}

//
// stPbCl::ProcessPbEvents (0x004bb3f0)
//
char *stPbCl::ProcessPbEvents(int level)
{
	if (m_GameCommand == NULL)
		return NULL;

	if (m_hPbClDll == NULL) {
		if (m_ReloadClient && LoadClientDll() == NULL)
			m_AddPbEvent(this, PB_EV_INIT, 0, "", 0);
		return NULL;
	}
	if (m_ReloadClient) {
		UnloadClientDll();
		return NULL;
	}
	return m_ProcessPbEvents(this, level);
}

//
// stPbCl::stPbCl (0x004bb460)
//
stPbCl::stPbCl()
{
	memset(this, 0, sizeof(*this));
	m_Magic = PB_CLIENT_MAGIC;
	strcpy(m_msgPrefix, "PunkBuster Client");
	m_hPbAgDll = NULL;
	m_hPbClDll = NULL;
	ClearGameCallbacks();
	field_4 = 0;
	m_AddPbEvent = NULL;
	m_ProcessPbEvents = NULL;
	m_SendToAddrPort = NULL;
	m_GlQuery = NULL;
	m_PbClientConnecting = NULL;
	m_PbTrapPreExecCmd = NULL;
	m_PbClientTrapConsole = NULL;
	m_ReloadClient = 1;
}

//
// stPbCl::~stPbCl (0x004bb500)
//
stPbCl::~stPbCl()
{
	UnloadClientDll();
	UnloadAgDll();
}

//
// PbClGameCommand (0x004bb550)
//
char *PbClGameCommand(char *Cmd, char *Result)
{
	char *arg = Result;

	while (*arg == ' ')
		arg++;
	while (*arg && *arg != ' ')
		arg++;
	while (*arg == ' ')
		arg++;

	if (!stricmp(Cmd, "set_cl_punkbuster")) {
		set_cl_punkbuster(Result);
		return NULL;
	}
	if (!stricmp(Cmd, "Cvar_Set")) {
		cvar_t *var = Cvar_FindVar(Result);
		if (var != NULL) {
			if (var->flags & CVAR_LATCH)
				Cvar_Set2(Result, arg, qfalse);
			else
				Cvar_Set2(Result, arg, qtrue);
		}
		return NULL;
	}
	if (!stricmp(Cmd, "get_pb_cdkey"))
		PBget_cl_cdkey(Result);
	return NULL;
}

//
// PbClGameQuery (0x004bb620)
//
char *PbClGameQuery(int type, char *data)
{
	const char *name;
	const char *string;
	const char *resetString;
	uint32_t flags;
	char *arg;
	int i;

	if (data == NULL)
		return NULL;

	data[PB_QUERY_LEN] = 0;
	arg = data;
	while (*arg && *arg != ' ')
		arg++;
	while (*arg == ' ')
		arg++;

	switch (type) {
	case PB_Q_CVAR:
		strncpy(data, Cvar_VariableString(data), PB_QUERY_LEN);
		return NULL;
	case PB_Q_SERVERINFO:
		strncpy(data, Info_ValueForKey(PB_Q_Serverinfo(), data), PB_QUERY_LEN);
		return NULL;
	case PB_Q_SERVERADDR:
		strncpy(data, PB_Q_Serveraddr(), PB_QUERY_LEN);
		return NULL;
	case PB_Q_KEYBIND_FIND:
		for (i = atoi(data); i < MAX_KEYS; i++) {
			if (stristr(Key_GetBinding(i), arg)) {
				itoa(i, data, 10);
				return NULL;
			}
		}
		itoa(-1, data, 10);
		return NULL;
	case PB_Q_KEYBIND:
		strncpy(data, Key_GetBinding(atoi(data)), PB_QUERY_LEN);
		return NULL;
	case PB_Q_KEYNAME:
		strncpy(data, Key_KeynumToString(atoi(data), qtrue), PB_QUERY_LEN);
		return NULL;
	case PB_Q_CVAR_FIND:
		if (*data == 0)
			return NULL;
		while (Cvar_NextExport(&name, &string, &flags, &resetString)) {
			if (name != NULL && string != NULL && *name && *string && stristr(string, data)) {
				strncpy(data, name, PB_QUERY_LEN);
				return NULL;
			}
		}
		*data = 0;
		return NULL;
	case PB_Q_CVAR_VALIDATE:
		return PbCvarValidate(data);
	case PB_Q_CVAR_FLAGS:
		if (!Cvar_NextExport(&name, &string, &flags, &resetString))
			return NULL;
		if (name == NULL)
			name = "";
		itoa(flags, data, 10);
		return (char *)name;
	case PB_Q_CVAR_DEFAULT:
		if (!Cvar_NextExport(&name, &string, &flags, &resetString))
			return NULL;
		if (name == NULL || string == NULL || resetString == NULL)
			name = string = resetString = "";
		if (!strcmp(string, resetString)) {
			*data = 0;
			return (char *)name;
		}
		strncpy(data + 1, resetString, PB_QUERY_LEN - 2);
		*data = '"';
		strcat(data, "\"");
		return (char *)name;
	case PB_Q_HINSTANCE:
		return (char *)PbClientHinstance;
	case PB_Q_VM_FIND:
		return (char *)VM_Find(data);
	}
	*data = 0;
	return NULL;
}

//
// PbClGameMsg (0x004bb990)
//
char *PbClGameMsg(char *msg, int type)
{
	if (strnicmp(pbcl.m_msgPrefix, "[skipnotify]", 12))
		PbMsgToScreen(pbcl.m_msgPrefix, msg);
	else
		Com_Printf("%s: %s\n", pbcl.m_msgPrefix + 12, msg);
	return NULL;
}

//
// PbClSendToServer (0x004bb9e0)
//
char *PbClSendToServer(int datalen, char *data)
{
	CL_SendPbPacket(datalen, (const uint8_t *)data);
	return NULL;
}

//
// PbClSendToAddrPort (0x004bba30)
//
char *PbClSendToAddrPort(char *addr, unsigned short port, int datalen, char *data)
{
	Sys_SendPacketByName(addr, port, datalen, data);
	return NULL;
}

//
// PbClAddEvent (0x004bba50)
//
char *PbClAddEvent(int event, int datalen, char *data)
{
	return pbcl.AddPbEvent(event, datalen, data, 0);
}

//
// PbTrapPreExecCmd (0x004bba60): lets the DLL swallow a console command
// before Cmd_ExecuteString runs it.
//
int PbTrapPreExecCmd(char *cmdtext)
{
	if (pbcl.m_PbTrapPreExecCmd == NULL)
		return 0;
	return pbcl.m_PbTrapPreExecCmd(&pbcl, cmdtext);
}

//
// PbClientTrapConsole (0x004bba80)
//
void PbClientTrapConsole(char *msg, int msglen)
{
	if (pbcl.m_PbClientTrapConsole != NULL)
		pbcl.m_PbClientTrapConsole(&pbcl, msg, msglen);
}

//
// PbClientInitialize (0x004bbaa0)
//
void PbClientInitialize(void *hinst)
{
	PbClientHinstance = hinst;
	pbcl.m_Server = &pbsv;
	pbcl.SetGameCallbacks();
	pbcl.AddPbEvent(PB_EV_INIT, 0, "", 0);
	if (pbcl.m_hPbClDll == NULL)
		Cvar_Set("cl_punkbuster", "0");
}

//
// PbClientProcessEvents (0x004bbb60) and PbClientForceProcess (0x004bbb70;
// named after the server's PbServerForceProcess)
//
void PbClientProcessEvents(void)
{
	pbcl.ProcessPbEvents(PB_PROCESS_FRAME);
}

void PbClientForceProcess(void)
{
	pbcl.ProcessPbEvents(PB_PROCESS_FORCE);
}

//
// PbClientConnecting (0x004bbb80): lets the DLL extend the challenge and
// connect packets.
//
void PbClientConnecting(int type, char *buf, int *buflen)
{
	if (pbcl.m_PbClientConnecting != NULL)
		pbcl.m_PbClientConnecting(&pbcl, type, buf, buflen);
}

//
// PbClientCompleteCommand (0x004bbba0)
//
void PbClientCompleteCommand(char *buf, int buflen)
{
	pbcl.AddPbEvent(PB_EV_COMPLETE_CMD, buflen, buf, 0);
}

//
// MD5ToHex (0x004bbc00)
//
void MD5ToHex(MD5_CTX *mdContext, char *hex)
{
	sprintf(hex, "%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x",
		mdContext->digest[0], mdContext->digest[1], mdContext->digest[2], mdContext->digest[3],
		mdContext->digest[4], mdContext->digest[5], mdContext->digest[6], mdContext->digest[7],
		mdContext->digest[8], mdContext->digest[9], mdContext->digest[10], mdContext->digest[11],
		mdContext->digest[12], mdContext->digest[13], mdContext->digest[14], mdContext->digest[15]);
}

//
// PbClGetGuid (0x004bbc70): the client GUID, a hex MD5 of the hex MD5 of
// the CD key under two seeds.
//
char *PbClGetGuid(char *cdkey, int cdkeylen)
{
	MD5_CTX ctx;

	MD5Init(&ctx, PB_GUID_SEED1);
	MD5Update(&ctx, (unsigned char *)cdkey, cdkeylen);
	MD5Final(&ctx);
	MD5ToHex(&ctx, pbcl.m_guid);

	MD5Init(&ctx, PB_GUID_SEED2);
	MD5Update(&ctx, (unsigned char *)pbcl.m_guid, strlen(pbcl.m_guid));
	MD5Final(&ctx);
	MD5ToHex(&ctx, pbcl.m_guid);
	return pbcl.m_guid;
}

//
// PbClientQuery (0x004bbd50; no symbol)
//
char *PbClientQuery(void)
{
	return pbcl.AddPbEvent(PB_EV_QUERY, 0, NULL, 0);
}

//
// EnablePbCl (0x004bbdb0) and DisablePbCl (0x004bbe10)
//
void EnablePbCl(void)
{
	pbcl.AddPbEvent(PB_EV_ENABLE, 0, NULL, 0);
}

void DisablePbCl(void)
{
	pbcl.AddPbEvent(PB_EV_DISABLE, 0, NULL, 0);
}

//
// Transform (0x004bbe70): basic MD5 step, transforms buf based on in
//
void Transform(UINT4 *buf, UINT4 *in)
{
	UINT4 a = buf[0], b = buf[1], c = buf[2], d = buf[3];

#define S11 7
#define S12 12
#define S13 17
#define S14 22
	FF ( a, b, c, d, in[ 0], S11, 3614090360); /* 1 */
	FF ( d, a, b, c, in[ 1], S12, 3905402710); /* 2 */
	FF ( c, d, a, b, in[ 2], S13,  606105819); /* 3 */
	FF ( b, c, d, a, in[ 3], S14, 3250441966); /* 4 */
	FF ( a, b, c, d, in[ 4], S11, 4118548399); /* 5 */
	FF ( d, a, b, c, in[ 5], S12, 1200080426); /* 6 */
	FF ( c, d, a, b, in[ 6], S13, 2821735955); /* 7 */
	FF ( b, c, d, a, in[ 7], S14, 4249261313); /* 8 */
	FF ( a, b, c, d, in[ 8], S11, 1770035416); /* 9 */
	FF ( d, a, b, c, in[ 9], S12, 2336552879); /* 10 */
	FF ( c, d, a, b, in[10], S13, 4294925233); /* 11 */
	FF ( b, c, d, a, in[11], S14, 2304563134); /* 12 */
	FF ( a, b, c, d, in[12], S11, 1804603682); /* 13 */
	FF ( d, a, b, c, in[13], S12, 4254626195); /* 14 */
	FF ( c, d, a, b, in[14], S13, 2792965006); /* 15 */
	FF ( b, c, d, a, in[15], S14, 1236535329); /* 16 */

#define S21 5
#define S22 9
#define S23 14
#define S24 20
	GG ( a, b, c, d, in[ 1], S21, 4129170786); /* 17 */
	GG ( d, a, b, c, in[ 6], S22, 3225465664); /* 18 */
	GG ( c, d, a, b, in[11], S23,  643717713); /* 19 */
	GG ( b, c, d, a, in[ 0], S24, 3921069994); /* 20 */
	GG ( a, b, c, d, in[ 5], S21, 3593408605); /* 21 */
	GG ( d, a, b, c, in[10], S22,   38016083); /* 22 */
	GG ( c, d, a, b, in[15], S23, 3634488961); /* 23 */
	GG ( b, c, d, a, in[ 4], S24, 3889429448); /* 24 */
	GG ( a, b, c, d, in[ 9], S21,  568446438); /* 25 */
	GG ( d, a, b, c, in[14], S22, 3275163606); /* 26 */
	GG ( c, d, a, b, in[ 3], S23, 4107603335); /* 27 */
	GG ( b, c, d, a, in[ 8], S24, 1163531501); /* 28 */
	GG ( a, b, c, d, in[13], S21, 2850285829); /* 29 */
	GG ( d, a, b, c, in[ 2], S22, 4243563512); /* 30 */
	GG ( c, d, a, b, in[ 7], S23, 1735328473); /* 31 */
	GG ( b, c, d, a, in[12], S24, 2368359562); /* 32 */

#define S31 4
#define S32 11
#define S33 16
#define S34 23
	HH ( a, b, c, d, in[ 5], S31, 4294588738); /* 33 */
	HH ( d, a, b, c, in[ 8], S32, 2272392833); /* 34 */
	HH ( c, d, a, b, in[11], S33, 1839030562); /* 35 */
	HH ( b, c, d, a, in[14], S34, 4259657740); /* 36 */
	HH ( a, b, c, d, in[ 1], S31, 2763975236); /* 37 */
	HH ( d, a, b, c, in[ 4], S32, 1272893353); /* 38 */
	HH ( c, d, a, b, in[ 7], S33, 4139469664); /* 39 */
	HH ( b, c, d, a, in[10], S34, 3200236656); /* 40 */
	HH ( a, b, c, d, in[13], S31,  681279174); /* 41 */
	HH ( d, a, b, c, in[ 0], S32, 3936430074); /* 42 */
	HH ( c, d, a, b, in[ 3], S33, 3572445317); /* 43 */
	HH ( b, c, d, a, in[ 6], S34,   76029189); /* 44 */
	HH ( a, b, c, d, in[ 9], S31, 3654602809); /* 45 */
	HH ( d, a, b, c, in[12], S32, 3873151461); /* 46 */
	HH ( c, d, a, b, in[15], S33,  530742520); /* 47 */
	HH ( b, c, d, a, in[ 2], S34, 3299628645); /* 48 */

#define S41 6
#define S42 10
#define S43 15
#define S44 21
	II ( a, b, c, d, in[ 0], S41, 4096336452); /* 49 */
	II ( d, a, b, c, in[ 7], S42, 1126891415); /* 50 */
	II ( c, d, a, b, in[14], S43, 2878612391); /* 51 */
	II ( b, c, d, a, in[ 5], S44, 4237533241); /* 52 */
	II ( a, b, c, d, in[12], S41, 1700485571); /* 53 */
	II ( d, a, b, c, in[ 3], S42, 2399980690); /* 54 */
	II ( c, d, a, b, in[10], S43, 4293915773); /* 55 */
	II ( b, c, d, a, in[ 1], S44, 2240044497); /* 56 */
	II ( a, b, c, d, in[ 8], S41, 1873313359); /* 57 */
	II ( d, a, b, c, in[15], S42, 4264355552); /* 58 */
	II ( c, d, a, b, in[ 6], S43, 2734768916); /* 59 */
	II ( b, c, d, a, in[13], S44, 1309151649); /* 60 */
	II ( a, b, c, d, in[ 4], S41, 4149444226); /* 61 */
	II ( d, a, b, c, in[11], S42, 3174756917); /* 62 */
	II ( c, d, a, b, in[ 2], S43,  718787259); /* 63 */
	II ( b, c, d, a, in[ 9], S44, 3951481745); /* 64 */

	buf[0] += a;
	buf[1] += b;
	buf[2] += c;
	buf[3] += d;
}

//
// MD5Init (0x004bc780): the initial state is offset by a seed.
//
void MD5Init(MD5_CTX *mdContext, unsigned long pseudoRandomNumber)
{
	mdContext->i[0] = mdContext->i[1] = (UINT4)0;

	// Load magic initialization constants.
	mdContext->buf[0] = (UINT4)0x67452301 + (pseudoRandomNumber * 11);
	mdContext->buf[1] = (UINT4)0xefcdab89 + (pseudoRandomNumber * 71);
	mdContext->buf[2] = (UINT4)0x98badcfe + (pseudoRandomNumber * 37);
	mdContext->buf[3] = (UINT4)0x10325476 + (pseudoRandomNumber * 97);
}

//
// MD5Update (0x004bc7d0)
//
void MD5Update(MD5_CTX *mdContext, unsigned char *inBuf, unsigned int inLen)
{
	UINT4 in[16];
	int mdi;
	unsigned int i, ii;

	// compute number of bytes mod 64
	mdi = (int)((mdContext->i[0] >> 3) & 0x3F);

	// update number of bits
	if ((mdContext->i[0] + ((UINT4)inLen << 3)) < mdContext->i[0])
		mdContext->i[1]++;
	mdContext->i[0] += ((UINT4)inLen << 3);
	mdContext->i[1] += ((UINT4)inLen >> 29);

	while (inLen--) {
		// add new character to buffer, increment mdi
		mdContext->in[mdi++] = *inBuf++;

		// transform if necessary
		if (mdi == 0x40) {
			for (i = 0, ii = 0; i < 16; i++, ii += 4)
				in[i] = (((UINT4)mdContext->in[ii+3]) << 24) |
						(((UINT4)mdContext->in[ii+2]) << 16) |
						(((UINT4)mdContext->in[ii+1]) << 8) |
						((UINT4)mdContext->in[ii]);
			Transform (mdContext->buf, in);
			mdi = 0;
		}
	}
}

//
// MD5Final (0x004bc8d0)
//
void MD5Final(MD5_CTX *mdContext)
{
	UINT4 in[16];
	int mdi;
	unsigned int i, ii;
	unsigned int padLen;

	// save number of bits
	in[14] = mdContext->i[0];
	in[15] = mdContext->i[1];

	// compute number of bytes mod 64
	mdi = (int)((mdContext->i[0] >> 3) & 0x3F);

	// pad out to 56 mod 64
	padLen = (mdi < 56) ? (56 - mdi) : (120 - mdi);
	MD5Update (mdContext, PADDING, padLen);

	// append length in bits and transform
	for (i = 0, ii = 0; i < 14; i++, ii += 4)
		in[i] = (((UINT4)mdContext->in[ii+3]) << 24) |
				(((UINT4)mdContext->in[ii+2]) << 16) |
				(((UINT4)mdContext->in[ii+1]) << 8) |
				((UINT4)mdContext->in[ii]);
	Transform (mdContext->buf, in);

	// store buffer in digest
	for (i = 0, ii = 0; i < 4; i++, ii += 4) {
		mdContext->digest[ii] = (unsigned char)(mdContext->buf[i] & 0xFF);
		mdContext->digest[ii+1] = (unsigned char)((mdContext->buf[i] >> 8) & 0xFF);
		mdContext->digest[ii+2] = (unsigned char)((mdContext->buf[i] >> 16) & 0xFF);
		mdContext->digest[ii+3] = (unsigned char)((mdContext->buf[i] >> 24) & 0xFF);
	}
}
