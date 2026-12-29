#ifndef DOWNLOAD_PROTOCOL_C_DECLS
#define DOWNLOAD_PROTOCOL_C_DECLS
#include "cgame.h"
#include "download.h"
#include "server_browser.h"

#include "filesystem/filesystem.h"
#include "../filesystem/server_namespace.h"
#include "filesystem/filesystem_path_security.h"
#include "../system_platform.h"
#include "../ui/ui_module_loader.h"

#include <stdio.h>
#include <string.h>

enum {
    CL_DOWNLOAD_NAME_CAPACITY = 256,
    CL_DOWNLOAD_LIST_CAPACITY = 1024,
    CL_UPDATE_FILE_NAME_LENGTH_FLOOR = 4, /* names must be longer (retail cmp 4; jbe) */
    CL_UPDATE_PATH_SHIFT = 7
};
#endif /* DOWNLOAD_PROTOCOL_C_DECLS */

#if !defined(DOWNLOAD_PROTOCOL_C_PIECE) || DOWNLOAD_PROTOCOL_C_PIECE == 1
/* Original Win32 storage at 0x04ad3d00. During an autoupdate download this
 * retains the single update filename until CL_DownloadsComplete launches it. */
char autoupdateFilename[MAX_QPATH];
/* Original 0x0389fce8. This remembers that the aborting state was already
 * reported while the server completes the WWW-download abort handshake. */
qboolean cl_wwwDownloadAbortReported = qfalse;

/* Source: CoDUOMP.exe 0x00411940..0x00411abe.
 * Name and no-argument signature: same-module Mac symbol
 * CL_DownloadsComplete. Autoupdate completion launches the downloaded
 * updater; ordinary pure-server downloads restart the filesystem before
 * telling the server "donedl"; a no-download path enters map loading. */
void CL_DownloadsComplete(void)
{
    (void)Cvar_Set("ui_dl_running", "0");

    if (autoupdateStarted != qfalse) {
        if (strlen(autoupdateFilename) >
            CL_UPDATE_FILE_NAME_LENGTH_FLOOR) {
            const char *const updatePath =
                va("%s/%s", FS_ShiftStr("ni]Zm^l", CL_UPDATE_PATH_SHIFT), autoupdateFilename);

            if (cls.wwwDownloadDisconnected != 0) {
                cls.wwwDownloadDisconnected = 0;
                CL_ClearStaticDownload();
            }
            Sys_StartProcess(updatePath, qtrue);
        }

        autoupdateStarted = qfalse;
        if (cls.wwwDownloadDisconnected == 0)
            CL_Disconnect(qtrue);
        cls.wwwDownloadDisconnected = 0;
        CL_ClearStaticDownload();
        return;
    }

    if (cls.staticDownload.downloadRestart != qfalse) {
        cls.staticDownload.downloadRestart = qfalse;
        FS_Restart(clc.checksumFeed);
        if (cls.wwwDownloadDisconnected == 0)
            CL_AddReliableCommand("donedl");
        cls.wwwDownloadDisconnected = 0;
        CL_ClearStaticDownload();
        return;
    }

    cls.state = CA_LOADING;
    (void)Com_EventLoop();
    if (cls.state != CA_LOADING)
        return;

    (void)Cvar_Set(
        "r_uiFullScreen", "0");
    if (com_sv_running->integer == 0) {
        CL_ShutdownAll();
        Hunk_Clear();
    } else if (cgvm != NULL) {
        return;
    }

    CL_StartHunkUsers();
    (void)Cvar_Set("cl_paused", "1");
    CL_InitCGame();
    CL_SendPureChecksums();
    CL_WritePacket();
    CL_WritePacket();
    CL_WritePacket();
}

/* Source: CoDUOMP.exe 0x00411ac0..0x00411b74.
 * Name and argument order: same-module Mac symbol CL_BeginDownload. This is
 * the in-band UDP download request; the temporary filename and counters are
 * initialized before the reliable "download" command is queued. */
void CL_BeginDownload(const char *localName, const char *remoteName)
{
    Com_DPrintf(
        "***** CL_BeginDownload *****\n"
        "Localname: %s\n"
        "Remotename: %s\n"
        "****************************\n",
        localName, remoteName);

    strncpy(
        cls.staticDownload.downloadName, localName,
        CL_DOWNLOAD_NAME_CAPACITY - 1);
    cls.staticDownload.downloadName[
        CL_DOWNLOAD_NAME_CAPACITY - 1] = '\0';
    Com_sprintf(
        cls.staticDownload.downloadTempName,
        CL_DOWNLOAD_NAME_CAPACITY, "%s.tmp", localName);

    (void)Cvar_Set(
        "cl_downloadName", remoteName);
    (void)Cvar_Set(
        "cl_downloadSize", "0");
    (void)Cvar_Set(
        "cl_downloadCount", "0");
    Cvar_SetValue("cl_downloadTime", (float)cls.realTime);

    clc.downloadBlock = 0;
    clc.downloadCount = 0;
    CL_AddReliableCommand(va("download %s", remoteName));
}

/* Source: CoDUOMP.exe 0x00411b80..0x00411c1c.
 * Name and no-argument signature: same-module Mac symbol CL_NextDownload.
 * The download list is the original '@remote@local' stream emitted by
 * FS_ComparePaks; each accepted pair is removed before packet transfer starts. */
void CL_NextDownload(void)
{
    char *s;
    char *remoteName, *localName;

    /* We are looking to start a download here */
    if (*clc.downloadList) {
        s = clc.downloadList;

        /* format is: @remotename@localname@remotename@localname, etc. */
        if (*s == '@')
            s++;
        remoteName = s;

        if ((s = strchr(s, '@')) == NULL) {
            CL_DownloadsComplete();
            return;
        }

        *s++ = 0;
        localName = s;
        if ((s = strchr(s, '@')) != NULL)
            *s++ = 0;
        else
            s = localName + strlen(localName); /* point at the nul byte */

        CL_BeginDownload(localName, remoteName);

        cls.staticDownload.downloadRestart = qtrue;

        /* move over the rest */
        memmove(clc.downloadList, s, strlen(s) + 1);

        return;
    }

    CL_DownloadsComplete();
}

/* Source: CoDUOMP.exe 0x00411c20..0x00411e58.
 * Name and no-argument signature: same-module Mac symbol CL_InitDownloads.
 * Autoupdate requests are accepted only from the selected update server.
 * Ordinary missing-pak downloads require both client and server permission;
 * otherwise the readable missing-pak list is reported and loading continues. */
void CL_InitDownloads(void)
{
    char missingPaks[CL_DOWNLOAD_LIST_CAPACITY];
    const char *const updateDirectory =
        FS_ShiftStr("ni]Zm^l", CL_UPDATE_PATH_SHIFT);

    clc.wwwDownloadActive = qfalse;
    clc.wwwDownloadAborting = qfalse;
    cls.wwwDownloadDisconnected = 0;
    CL_ClearStaticDownload();

    if (autoupdateStarted != qfalse &&
        NET_CompareAdr(cls.autoUpdateServer, clc.serverAddress)) {
        /* Retail 0x00411d0e: a short update list falls through to
         * CL_DownloadsComplete without the pak checks. */
        if (strlen(cl_updatefiles->string) >
            CL_UPDATE_FILE_NAME_LENGTH_FLOOR) {
            Q_strncpyz(autoupdateFilename, cl_updatefiles->string, sizeof(autoupdateFilename));
            Q_strncpyz(clc.downloadList,
                       va("@%s/%s@%s/%s",
                          updateDirectory, cl_updatefiles->string,
                          updateDirectory, cl_updatefiles->string),
                       sizeof(clc.downloadList));
            cls.state = CA_CONNECTED;
            CL_NextDownload();
            return;
        }
    } else if (com_sv_running->integer != 0 || /* refused-download arm first: retail literal order */
               cl_allowDownload->integer == 0 ||
               cl_svAllowDownload->integer == 0) {
        if (FS_ComparePaks(
                missingPaks, sizeof(missingPaks), qfalse) != qfalse) {
            /* Retail 0x00411e1e: the autodownload hint is for servers that
             * allow downloads. */
            if (cl_svAllowDownload->integer == 0) {
                Com_Printf(
                    "\nWARNING: You are missing some files referenced by "
                    "the server:\n%s"
                    "You might not be able to join the game\n"
                    "If you are unable to join, you will need to get the "
                    "file elsewhere\n\n",
                    missingPaks);
            } else {
                Com_Printf(
                    "\nWARNING: You are missing some files referenced by "
                    "the server:\n%s"
                    "You might not be able to join the game\n"
                    "Go to the settings menu to turn on autodownload, "
                    "or get the file elsewhere\n\n",
                    missingPaks);
            }
        }
    } else {
        /* Retail 0x00411db8: nothing to download completes directly; the
         * missing-pak report below is only for refused downloads. */
        if (FS_ComparePaks(
                clc.downloadList, sizeof(clc.downloadList),
                qtrue) != qfalse) {
            Com_Printf("Need paks: %s\n", clc.downloadList);
            if (clc.downloadList[0] != '\0') {
                cls.state = CA_CONNECTED;
                CL_NextDownload();
                return;
            }
        }
    }

    CL_DownloadsComplete();
}
#endif

#if !defined(DOWNLOAD_PROTOCOL_C_PIECE) || DOWNLOAD_PROTOCOL_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00413420..0x004136df.
 * Name and state transitions: exact same-module Mac symbol
 * CL_WWWDownload. */
void CL_WWWDownload(void)
{
    char toOsPath[MAX_OSPATH];
    dlDownloadResult_t result;

    if (clc.wwwDownloadAborting) {
        if (!cl_wwwDownloadAbortReported) {
            Com_DPrintf("CL_WWWDownload: WWWDlAborting\n");
            cl_wwwDownloadAbortReported = qtrue;
        }
        return;
    }
    if (cl_wwwDownloadAbortReported) {
        Com_DPrintf("CL_WWWDownload: WWWDlAborting done\n");
        cl_wwwDownloadAbortReported = qfalse;
    }

    result = DL_DownloadLoop();

    if (result == DL_DOWNLOAD_CONTINUE)
        return;

    if (result == DL_DOWNLOAD_SUCCESS) {
        clc.downloadFile = 0;
        FS_BuildOSPath(fs_homepath->string, cls.staticDownload.originalDownloadName, "", toOsPath);
        toOsPath[strlen(toOsPath) - 1] = '\0';
        if (rename(cls.staticDownload.downloadTempName, toOsPath)) {
            FS_CopyFile(cls.staticDownload.downloadTempName, toOsPath);
            remove(cls.staticDownload.downloadTempName);
        }
        cls.staticDownload.downloadTempName[0] = cls.staticDownload.downloadName[0] = '\0';
        Cvar_Set("cl_downloadName", "");
        if (cls.wwwDownloadDisconnected) {
            if (!autoupdateStarted) {
                Cbuf_ExecuteText(EXEC_APPEND, "reconnect\n");
            }
        } else {
            CL_AddReliableCommand("wwwdl done");
            if (strlen(clc.redirectedList) + strlen(cls.staticDownload.originalDownloadName) + 1 >= sizeof(clc.redirectedList)) {
                Com_Printf("ERROR: redirectedList overflow (%s)\n", clc.redirectedList);
            } else {
                strcat(clc.redirectedList, "@");
                strcat(clc.redirectedList, cls.staticDownload.originalDownloadName);
            }
        }
    } else {
        if (cls.wwwDownloadDisconnected) {
            const char *error = va("Download failure while getting '%s'\n", cls.staticDownload.downloadName);
            cls.wwwDownloadDisconnected = qfalse;
            CL_ClearStaticDownload();
            /* Retail passes the message to Com_Error as its format. */
            Com_Error(ERR_DROP, error);
        } else {
            Com_Printf("Download failure while getting '%s'\n", cls.staticDownload.downloadName);
            CL_AddReliableCommand("wwwdl fail");
            clc.wwwDownloadAborting = qtrue;
        }
        return;
    }

    clc.wwwDownloadActive = qfalse;
    CL_NextDownload();
}

/* Source: CoDUOMP.exe 0x004136e0..0x004137ba.
 * Name and pak-name argument: exact same-module Mac symbol
 * CL_WWWBadChecksum. A downloaded pak is removed only when it appears in the
 * redirect history; the separate bad-checksum history prevents redirecting it
 * again during the same connection. */
qboolean CL_WWWBadChecksum(const char *pakName)
{
    if (strstr(clc.redirectedList, va("@%s", pakName))) {
        Com_Printf("WARNING: file %s obtained through download redirect has wrong checksum\n", pakName);
        Com_Printf("         this likely means the server configuration is broken\n");
        if (strlen(clc.badChecksumList) + strlen(pakName) + 1 >= sizeof(clc.badChecksumList)) {
            Com_Printf("ERROR: badChecksumList overflowed (%s)\n", clc.badChecksumList);
            return qfalse;
        }
        strcat(clc.badChecksumList, "@");
        strcat(clc.badChecksumList, pakName);
        Com_DPrintf("bad checksums: %s\n", clc.badChecksumList);
        return qtrue;
    }
    return qfalse;
}
#endif
