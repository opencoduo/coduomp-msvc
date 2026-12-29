// pbsdk.h
//
// PunkBuster SDK game glue shared by pbcl.cpp and pbsv.cpp.  CoDUOMP.exe
// links it as LTCG C++: the client object pbcl (stPbCl, 0x005ced88, 0x1a8
// bytes) and the server object pbsv (stPbSv, 0x005cef30, 0x168 bytes).
// Names: same-module Mac symbols (pbcl_cpp / pbsv_cpp): the stPbCl/stPbSv
// members LoadClientDll, UnloadClientDll, AddPbEvent, makefn,
// LoadServerDll, UnloadServerDll, copyIfNotExists, getBasePath,
// getHomePath, the PbCl*/PbSv* game callbacks and the C entry points.
// The engine calls only the C entry points; LTCG inlines most of them.

#ifndef PBSDK_H
#define PBSDK_H

// Event types passed to the PunkBuster DLL (AddPbEvent).
#define PB_EV_PACKET		13		// PB_/pb_ connectionless packet
#define PB_EV_CMD			14		// pb_ console command
#define PB_EV_STRINGS		15		// two strings joined by a space
#define PB_EV_INIT			16		// sent after the DLL is (re)loaded
#define PB_EV_COMPLETE_CMD	51		// console tab completion
#define PB_EV_QUERY			113		// load failures are not reported
#define PB_EV_QUERY2		114		// load failures are not reported
#define PB_EV_ENABLE		117
#define PB_EV_DISABLE		118

// ProcessPbEvents arguments.
#define PB_PROCESS_FRAME	0
#define PB_PROCESS_FORCE	-1

// The server's AddPbEvent client index for events not tied to one client.
#define PB_ALL_CLIENTS		-1

// PbClientConnecting stages (CL_CheckForResend).
#define PB_CONNECTING_CHALLENGE	1
#define PB_CONNECTING_REQUEST	2

// Game query types (PbClGameQuery / PbSvGameQuery).
#define PB_Q_MAXCLIENTS		'e'
#define PB_Q_CLIENT			'f'
#define PB_Q_CVAR			'g'
#define PB_Q_SERVERINFO		'h'
#define PB_Q_SERVERADDR		'i'
#define PB_Q_KEYBIND_FIND	'j'
#define PB_Q_KEYBIND		'k'
#define PB_Q_KEYNAME		'l'
#define PB_Q_CVAR_FIND		'm'
#define PB_Q_CVAR_FLAGS		'n'
#define PB_Q_CVAR_DEFAULT	'o'
#define PB_Q_HINSTANCE		'p'
#define PB_Q_VM_FIND		'q'
#define PB_Q_STATS			'r'
#define PB_Q_CVAR_VALIDATE	's'

#define PB_QUERY_LEN		255		// game query result buffers hold 256 bytes

#define PB_CLIENT_MAGIC		0x264b8ba4
#define PB_SERVER_MAGIC		0x357afe19

#ifdef __cplusplus
extern "C" {
#endif

extern char *ConCapBuf;
extern int ConCapBufLen;
extern void *PbClientHinstance;

void PbClientInitialize(void *hinst);
void PbClientProcessEvents(void);
void PbClientForceProcess(void);
char *PbClAddEvent(int event, int datalen, char *data);
int PbTrapPreExecCmd(char *cmdtext);
void PbClientTrapConsole(char *msg, int msglen);
void PbClientConnecting(int type, char *buf, int *buflen);
void PbClientCompleteCommand(char *buf, int buflen);
char *PbClientQuery(void);
void EnablePbCl(void);
void DisablePbCl(void);
char *PbClGetGuid(char *cdkey, int cdkeylen);

void PbServerInitialize(void);
void PbServerProcessEvents(void);
void PbServerForceProcess(void);
char *PbSvAddEvent(int event, int clientIndex, int datalen, char *data);
void PbSvAddStrings(char *s1, char *s2, int clientIndex);
void PbPassConnectString(char *fromAddr, char *connectString);
char *PbAuthClient(char *fromAddr, int cl_punkbuster, char *cl_guid);
void PbServerCompleteCommand(char *buf, int buflen);
char *PbServerQuery(void);
void EnablePbSv(void);
void DisablePbSv(void);
void PbCaptureConsoleOutput(char *msg, int msglen);

// Engine services reached only by the PunkBuster glue (Mac symbols).
void PbMsgToScreen(const char *prefix, const char *message);
void set_cl_punkbuster(const char *value);
void set_sv_punkbuster(const char *value);

#ifdef __cplusplus
}

class stPbCl;
class stPbSv;

// Client game callbacks installed by PbClientInitialize.
char *PbClGameCommand(char *Cmd, char *Result);
char *PbClGameQuery(int type, char *data);
char *PbClGameMsg(char *msg, int type);
char *PbClSendToServer(int datalen, char *data);
char *PbClSendToAddrPort(char *addr, unsigned short port, int datalen, char *data);

// Server game callbacks installed by PbServerInitialize.
char *PbSvGameCommand(char *Cmd, char *Result);
char *PbSvGameQuery(int type, char *data);
char *PbSvGameMsg(char *msg, int type);
char *PbSvSendToClient(int datalen, char *data, int index);
char *PbSvSendToAddrPort(char *addr, unsigned short port, int datalen, char *data);

extern "C" void *PbGlQuery(int query);

const char *stristr(const char *s, const char *find);
void setRW(char *fn);

typedef char *(*tdPbGameCommand)(char *, char *);
typedef char *(*tdPbGameQuery)(int, char *);
typedef char *(*tdPbGameMsg)(char *, int);
typedef char *(*tdPbSendToServer)(int, char *);
typedef char *(*tdPbSendToClient)(int, char *, int);
typedef char *(*tdPbSendToAddrPort)(char *, unsigned short, int, char *);
typedef void *(*tdPbGlQuery)(int);

// Client DLL entry points "cb" (AddPbEvent) and "ca" (ProcessPbEvents) and
// the traps the DLL installs.
typedef char *(*tdPbClAddEvent)(stPbCl *, int, int, char *, int);
typedef char *(*tdPbClProcessEvents)(stPbCl *, int);
typedef void (*tdPbClientConnecting)(stPbCl *, int, char *, int *);
typedef int (*tdPbTrapPreExecCmd)(stPbCl *, char *);
typedef void (*tdPbClientTrapConsole)(stPbCl *, char *, int);

// Server DLL entry points "sb" (AddPbEvent) and "sa" (ProcessPbEvents) and
// the traps the DLL installs.
typedef char *(*tdPbSvAddEvent)(stPbSv *, int, int, int, char *, int);
typedef char *(*tdPbSvProcessEvents)(stPbSv *, int);
typedef void (*tdPbPassConnectString)(stPbSv *, char *, char *);
typedef char *(*tdPbAuthClient)(stPbSv *, char *, int, char *);
typedef void (*tdPbServerTrapConsole)(stPbSv *, char *, int);

#define PB_GUIDLEN			32
#define PB_MSGPREFIXLEN		32
#define PB_PATHLEN			260

class stPbCl {
public:
	int m_Magic;
	int field_4;
	HINSTANCE m_hPbClDll;
	HINSTANCE m_hPbAgDll;
	int m_ReloadClient;
	char m_guid[PB_GUIDLEN + 1];
	char m_msgPrefix[PB_MSGPREFIXLEN];
	char m_HomePath[PB_PATHLEN];
	char field_159[31];
	tdPbGameCommand m_GameCommand;
	tdPbGameQuery m_GameQuery;
	tdPbGameMsg m_GameMsg;
	tdPbSendToServer m_SendToServer;
	tdPbClAddEvent m_AddPbEvent;
	tdPbClProcessEvents m_ProcessPbEvents;
	tdPbSendToAddrPort m_SendToAddrPort;
	tdPbGlQuery m_GlQuery;
	tdPbClientConnecting m_PbClientConnecting;
	tdPbTrapPreExecCmd m_PbTrapPreExecCmd;
	tdPbClientTrapConsole m_PbClientTrapConsole;
	stPbSv *m_Server;

	stPbCl();
	~stPbCl();
	char *LoadClientDll();
	void UnloadClientDll();
	void UnloadAgDll();
	char *AddPbEvent(int event, int datalen, char *data, int retBufLen);
	char *ProcessPbEvents(int level);
	char *makefn(char *buf, char *fn);
	void getHomePath();
	void ClearGameCallbacks();
	void SetGameCallbacks();
};

class stPbSv {
public:
	int m_Magic;
	int field_4;
	HINSTANCE m_hPbSvDll;
	HINSTANCE m_hPbAgDll;
	HINSTANCE m_hPbClDll;
	char m_msgPrefix[PB_MSGPREFIXLEN];
	char m_HomePath[PB_PATHLEN];
	int m_ReloadServer;
	tdPbGameCommand m_GameCommand;
	tdPbGameQuery m_GameQuery;
	tdPbGameMsg m_GameMsg;
	tdPbSendToClient m_SendToClient;
	tdPbSvAddEvent m_AddPbEvent;
	tdPbSvProcessEvents m_ProcessPbEvents;
	tdPbSendToAddrPort m_SendToAddrPort;
	tdPbPassConnectString m_PbPassConnectString;
	tdPbAuthClient m_PbAuthClient;
	tdPbServerTrapConsole m_PbServerTrapConsole;
	int field_164;

	stPbSv();
	~stPbSv();
	char *LoadServerDll();
	void UnloadServerDll();
	void UnloadAgDll();
	void UnloadClDll();
	char *AddPbEvent(int event, int clientIndex, int datalen, char *data, int retBufLen);
	char *ProcessPbEvents(int level);
	char *makefn(char *buf, char *fn);
	void getHomePath();
	void getBasePath(char *path);
	void copyIfNotExists(char *basepath, char *fn);
	void ClearGameCallbacks();
	void SetGameCallbacks();
};

extern stPbCl pbcl;
extern stPbSv pbsv;

#endif // __cplusplus

#endif // PBSDK_H
