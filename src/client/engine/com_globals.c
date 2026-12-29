#include "q_shared.h"
#include <stdio.h>

/* Quake 3 common.c's MAX_NUM_ARGVS. */
#define MAX_NUM_ARGVS 50

/* Quake 3 common.c globals that no code reads, in Quake 3 as in retail; retail's common group keeps them at
 * their name-key places: debuglogfile 0x04927f60 (between com_consoleLines and com_version), com_argv
 * 0x04927f80 (51 pointers, 32-aligned, before com_errorMessage) and com_argc 0x04929084 (between
 * com_cl_running and com_shortversion). */
int com_argc;
char *com_argv[MAX_NUM_ARGVS + 1];
FILE *debuglogfile;

/* Original common error-recursion guard at CoDUOMP.exe 0x0492909c. */
qboolean com_errorEntered;

/* Common frame timestamp at original Win32 0x04929090. The server snapshots
 * this into sv.serverId when spawning or restarting, while client input uses
 * it to derive the duration represented by each new user command. */
int32_t com_frameTime;


/* Original common frame-control slots at CoDUOMP.exe 0x04927eb8,
 * 0x04929064, and 0x0492906c. */
cvar_t *com_developer; /* original 0x04927ea4 */
cvar_t *com_developerScript; /* original 0x0492907c */
cvar_t *com_logfile;   /* original 0x04927ebc */
cvar_t *com_statmon;   /* original 0x04927ea8 */
cvar_t *com_viewlog; /* original 0x04927eb4 */
cvar_t *com_fixedtime;
cvar_t *com_speeds;
cvar_t *com_maxfps;       /* original 0x0492908c */
cvar_t *com_recommendedSet; /* original 0x04929094 */
/* RtCW common.c's "Rafael Notebook" cvar, declared after com_recommendedSet there and never registered or read
 * (no "cl_notebook" string in CoD 1 or UO): retail's unreferenced common-group word 0x04927eac, key 138 between
 * com_statmon (116) and com_skelTimeStamp (149). */
cvar_t *cl_notebook;
cvar_t *com_introPlayed;  /* original 0x04929098 */
cvar_t *com_animCheck;    /* original 0x04929078 */
cvar_t *com_version;      /* original 0x04927f64, registered as "version" */
cvar_t *com_shortversion; /* original 0x04929088, registered as "shortversion" */
int32_t time_game;
int32_t time_frontend;
int32_t time_backend;
/* Quake 3 common.c cvars: retail keeps them in the common unit's group (0x04927ec4 cl_paused, 0x04927ecc
 * com_timescale, 0x04929068 sv_paused), not with the client frame code. */
cvar_t *cl_paused;
cvar_t *sv_paused;
cvar_t *com_timescale;
cvar_t *com_sv_running; /* "sv_running", original 0x04927ed4 */
cvar_t *com_cl_running; /* "cl_running", original 0x04929080 */
