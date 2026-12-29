#ifndef FILESYSTEM_PURE_C_DECLS
#define FILESYSTEM_PURE_C_DECLS
#include "filesystem.h"
#include "filesystem_services.h"

#include "qcommon/com_sprintf.h"
#include "qcommon/q_command.h"
#include "qcommon/q_memory.h"
#include "qcommon/q_string.h"

#include <stdlib.h>
#include <string.h>

enum {
    FS_PURE_CHECKSUM_TEXT_SIZE = 8192,
    FS_PURE_REFERENCE_CLASS_COUNT = 3,
    FS_PURE_MATCH_WORD_BITS = 32,
    FS_PURE_MATCH_WORD_COUNT =
        (FS_MAX_SERVER_PAKS + FS_PURE_MATCH_WORD_BITS - 1) /
        FS_PURE_MATCH_WORD_BITS,
    FS_RESTRICTED_DEMO_PAK0_CHECKSUM =
        (int32_t)0xb1f595f5u,
    FS_DEMO_PAK_CHECKSUM_MASK = 0x02261994
};

/* The four pack reference bytes (general, UI, cgame, game) are tested as one
 * dword by the referenced-pak text APIs (retail 0x00440c8f, 0x00440d8f). */
#define FS_PACK_REFERENCED(pack) (*(const int *)&(pack)->generalReference)
/* The same four bytes are indexed by reference class (retail 0x0044100a). */
#define FS_PACK_REFERENCE(pack, index) (((const unsigned char *)&(pack)->generalReference)[(index)])

#endif /* FILESYSTEM_PURE_C_DECLS */

#if !defined(FILESYSTEM_PURE_C_PIECE) || FILESYSTEM_PURE_C_PIECE == 1

/* Source: CoDUOMP.exe 0x0042c8d0..0x0042c902.
 * Name, argument, and checksum-list role: exact same-module Mac symbol
 * FS_PakIsPure. With no server-referenced checksums every pack is accepted. */
qboolean FS_PakIsPure(const pack_t *pack)
{
    int32_t pakIndex;

    if (fs_numServerPaks) {
        for (pakIndex = 0; pakIndex < fs_numServerPaks; pakIndex++) {
            if (pack->checksum == fs_serverPaks[pakIndex])
                return qtrue;
        }
        return qfalse;
    }
    return qtrue;
}
#endif

#if !defined(FILESYSTEM_PURE_C_PIECE) || FILESYSTEM_PURE_C_PIECE == 2
/* Source: CoDUOMP.exe 0x00430ba0..0x00430be3.
 * Name and boolean argument: exact same-module Mac symbol
 * FS_ClearPakReferences. Cgame- and UI-module references are always cleared;
 * general and game-module references survive the client video restart but
 * are cleared for a complete filesystem/server restart. */
void FS_ClearPakReferences(qboolean preserveGeneralAndGameReferences)
{
    searchpath_t *search;
    for (search = fs_searchpaths; search != NULL; search = search->next) {
        if (search->pack) {
            search->pack->cgameModuleReference = 0;
            search->pack->uiModuleReference = 0;
            if (!preserveGeneralAndGameReferences) {
                search->pack->generalReference = 0;
                search->pack->gameModuleReference = 0;
            }
        }
    }
}
#endif

#if !defined(FILESYSTEM_PURE_C_PIECE) || FILESYSTEM_PURE_C_PIECE == 3
/* Original writable (.data) 0x005c5200..0x005c5297: 38 dwords that no CoDUOMP.exe or coduo_lnxded code
 * references, between dl_download's request status and l_precomp's directive table, i.e. files_tail's data. Quake 3 keeps its pure pak checksum table (pak_checksums, used only by FS_CheckPak0)
 * in this part of files.c; the role of these values is not proven. */
unsigned int pak_checksums[] = {
    1828684252u, 933995508u, 617038213u, 1664474764u,
    3903826753u, 4208116204u, 3890702505u, 3500853525u,
    2290265991u, 390584149u, 1398808672u, 2329669676u,
    457824184u, 2335700932u, 3410904212u, 395046613u,
    3128347949u, 1810360044u, 1644822996u, 3027506206u,
    598145240u, 3856078381u, 2818208803u, 926483317u,
    3738887625u, 2509048960u, 3618139680u, 2468296120u,
    1133120574u, 108869252u, 76322013u, 63319061u,
    3965979774u, 4213975613u, 2249099023u, 4138818649u,
    1316776600u, 706498678u
};

/* Source: CoDUOMP.exe 0x0043fa80..0x0043fb77.
 * Name and signature: exact same-module Mac symbol FS_FileIsInPAK. A leading
 * host separator is ignored, but relative path components are rejected.
 * Localized packs bypass the pure-server filter exactly as in the original. */
int32_t FS_FileIsInPAK(const char *filename, int32_t *pChecksum)
{
    searchpath_t *search;
    pack_t *pak;
    fileInPack_t *pakFile;
    long hash = 0;

    FS_CheckFileSystemStarted();

    if (!filename)
        Com_Error(ERR_FATAL, "\x15" "FS_FOpenFileRead: NULL 'filename' parameter passed\n");

    // qpaths are not supposed to have a leading slash
    if (filename[0] == '/' || filename[0] == '\\')
        filename++;

    // make absolutely sure that it can't back up the path.
    // The searchpaths do guarantee that something will always
    // be prepended, so we don't need to worry about "c:" or "//limbo"
    if (strstr(filename, "..") || strstr(filename, "::"))
        return -1;

    //
    // search through the path, one element at a time
    //

    for (search = fs_searchpaths; search; search = search->next) {
        //
        if (search->pack)
            hash = FS_HashFileName(filename, search->pack->hashSize);
        // is the element a pak file?
        if (search->pack && search->pack->hashTable[hash]) {
            // disregard if it doesn't match one of the allowed pure pak files
            if (!search->localized && !FS_PakIsPure(search->pack))
                continue;

            // look through all the pak file elements
            pak = search->pack;
            pakFile = pak->hashTable[hash];
            do {
                // case and separator insensitive comparisons
                if (!FS_FilenameCompare(pakFile->name, filename)) {
                    if (pChecksum)
                        *pChecksum = pak->pureChecksum;
                    return 1;
                }
                pakFile = pakFile->next;
            } while (pakFile != NULL);
        }
    }
    return -1;
}
#endif

#if !defined(FILESYSTEM_PURE_C_PIECE) || FILESYSTEM_PURE_C_PIECE == 4
/* Source: CoDUOMP.exe 0x004403a0..0x004405b1.
 * Name and signature: exact same-module Mac symbol FS_idPak. The stock-pak
 * spellings and 24 hexadecimal suffix variants are all explicit in the
 * original comparison chain. */
qboolean FS_idPak(const char *path, const char *mainGame,
                  const char *baseGame)
{
    int32_t pakIndex;
    const char *localized;
    char localPath[MAX_QPATH];
    if (FS_FilenameCompare(path, va("%s/mp_bin", mainGame)) == 0)
        return qtrue;

    for (pakIndex = 0; pakIndex < 24; ++pakIndex) {
        if (FS_FilenameCompare(
                path, va("%s/pak%x", mainGame, pakIndex)) == 0 ||
            FS_FilenameCompare(
                path, va("%s/pakuo%x", baseGame, pakIndex)) == 0 ||
            FS_FilenameCompare(
                path, va("%s/pakuo0%x", baseGame, pakIndex)) == 0 ||
            FS_FilenameCompare(
                path, va("%s/mp_pak%x", mainGame, pakIndex)) == 0 ||
            FS_FilenameCompare(
                path, va("%s/sp_pak%x", mainGame, pakIndex)) == 0) {
            return qtrue;
        }
    }

    localized = strstr(path, "localized_");
    if (localized == NULL)
        return qfalse;

    strcpy(localPath, path);
    localPath[(size_t)(localized - path) + strlen("localized_")] = '\0';
    if (FS_FilenameCompare(
            localPath, va("%s/localized_", mainGame)) != 0 &&
        FS_FilenameCompare(
            localPath, va("%s/localized_", baseGame)) != 0) {
        return qfalse;
    }

    strcpy(localPath, localized + strlen("localized_"));
    Q_strlwr(localPath);
    for (pakIndex = 0; pakIndex < 24; ++pakIndex) {
        if (strstr(localPath, va("_pak%x", pakIndex)) != NULL ||
            strstr(localPath, va("_pakuo%x", pakIndex)) != NULL ||
            strstr(localPath, va("_pakuo0%x", pakIndex)) != NULL) {
            return qtrue;
        }
    }

    return qfalse;
}

/* Source: CoDUOMP.exe 0x004405c0..0x0044062b.
 * Name and signature: exact same-module Mac symbol FS_serverPak. */
qboolean FS_serverPak(const char *pakName)
{
    char lowercaseName[MAX_QPATH];

    strcpy(lowercaseName, pakName);
    Q_strlwr(lowercaseName);
    return strstr(lowercaseName, "_svr_") != NULL ? qtrue : qfalse;
}

/* Source: CoDUOMP.exe 0x00440630..0x004408f3.
 * Name and signature: exact same-module Mac symbol FS_ComparePaks. The
 * alternate-name form is the '@remote@local' download protocol; the readable
 * form reports one missing pak per line. A redirected bad-checksum file is
 * removed from the home root before it is reported again. */
qboolean FS_ComparePaks(char *neededpaks, int32_t len, qboolean dlstring)
{
    searchpath_t *sp;
    qboolean havepak;
    int i;

    if (!fs_numServerReferencedPaks)
        return qfalse; // Server didn't send any pack information along

    *neededpaks = 0;

    for (i = 0; i < fs_numServerReferencedPaks; i++) {
        // Ok, see if we have this pak file
        havepak = qfalse;

        // never autodownload any of the id paks
        if (FS_idPak(fs_serverReferencedPakNames[i], "main", fs_basegame->string)
            || FS_serverPak(fs_serverReferencedPakNames[i])) {
            continue;
        }

        for (sp = fs_searchpaths; sp; sp = sp->next) {
            if (sp->pack && sp->pack->checksum == fs_serverReferencedPaks[i]) {
                havepak = qtrue; // This is it!
                break;
            }
        }

        if (!havepak && fs_serverReferencedPakNames[i] && *fs_serverReferencedPakNames[i]) {
            // Don't got it

            if (dlstring) {
                // Remote name
                Q_strcat(neededpaks, len, "@");
                Q_strcat(neededpaks, len, fs_serverReferencedPakNames[i]);
                Q_strcat(neededpaks, len, ".pk3");

                // Local name
                Q_strcat(neededpaks, len, "@");
                // Do we have one with the same name?
                if (FS_SV_FileExists(va("%s.pk3", fs_serverReferencedPakNames[i]))) {
                    char st[MAX_OSPATH];
                    // We already have one called this, we need to download it to another name
                    // Make something up with the checksum in it
                    Com_sprintf(st, sizeof(st), "%s.%08x.pk3", fs_serverReferencedPakNames[i], fs_serverReferencedPaks[i]);
                    Q_strcat(neededpaks, len, st);
                } else {
                    Q_strcat(neededpaks, len, fs_serverReferencedPakNames[i]);
                    Q_strcat(neededpaks, len, ".pk3");
                }
            } else {
                Q_strcat(neededpaks, len, fs_serverReferencedPakNames[i]);
                Q_strcat(neededpaks, len, ".pk3");
                // Do we have one with the same name?
                if (FS_SV_FileExists(va("%s.pk3", fs_serverReferencedPakNames[i]))) {
                    Q_strcat(neededpaks, len, " (local file exists with wrong checksum)");
                    if (CL_WWWBadChecksum(va("%s.pk3", fs_serverReferencedPakNames[i]))) {
                        char ospath[MAX_OSPATH];

                        FS_BuildOSPath(fs_homepath->string, va("%s.pk3", fs_serverReferencedPakNames[i]), "", ospath);
                        ospath[strlen(ospath) - 1] = 0;
                        FS_Remove(ospath);
                    }
                }
                Q_strcat(neededpaks, len, "\n");
            }
        }
    }
    if (*neededpaks) {
        Com_Printf("Need paks: %s\n", neededpaks);
        return qtrue;
    }

    return qfalse; // We have them all
}
#endif

#if !defined(FILESYSTEM_PURE_C_PIECE) || FILESYSTEM_PURE_C_PIECE == 5
/* Source: CoDUOMP.exe 0x00440980..0x00440a19.
 * Name and accepted pak checksum: same-family Linux engine symbol
 * FS_CheckRestrictedDemoPaks. Localized paths outside the active language
 * are ignored by the same filter used by normal filesystem lookup. */
void FS_CheckRestrictedDemoPaks(void)
{
    searchpath_t *search;
    if (fs_restrict->integer == 0)
        return;

    (void)Cvar_Set2("fs_restrict", "0", qtrue);
    Com_Printf("\nRunning in restricted demo mode.\n\n");

    for (search = fs_searchpaths;
         search != NULL;
         search = search->next) {
        pack_t *pack;
        if (FS_UseSearchPath(search) == qfalse) {
            continue;
        }

        pack = search->pack;
        if (!pack)
            continue;
        if ((pack->checksum ^ FS_DEMO_PAK_CHECKSUM_MASK) != (FS_RESTRICTED_DEMO_PAK0_CHECKSUM ^ FS_DEMO_PAK_CHECKSUM_MASK))
            Com_Error(ERR_FATAL, "Corrupted pak0.pk3: %u", pack->checksum);
    }
}

/* Source: CoDUOMP.exe 0x00440a20..0x00440ab2.
 * Name: exact same-module Mac symbol FS_LoadedPakChecksums. */
const char *FS_LoadedPakChecksums(void)
{
    /* Buffer name chosen for retail's region-1 key order; Quake 3 `info` cannot give it. */
    static char checksumList[FS_PURE_CHECKSUM_TEXT_SIZE]; /* original 0x009a53a0 (files_tail region 1) */
    searchpath_t *search;
    checksumList[0] = '\0';
    for (search = fs_searchpaths;
         search != NULL;
         search = search->next) {
        if (search->pack != NULL && search->localized == qfalse) {
            Q_strcat(checksumList,
                     sizeof(checksumList),
                     va("%i ", search->pack->checksum));
        }
    }
    return checksumList;
}

/* Source: CoDUOMP.exe 0x00440ac0..0x00440bb5.
 * Name: exact same-module Mac symbol FS_LoadedPakNames. */
const char *FS_LoadedPakNames(void)
{
    /* Buffer name chosen for retail's region-1 key order; Quake 3 `info` cannot give it. */
    static char names[FS_PURE_CHECKSUM_TEXT_SIZE]; /* original 0x009a33a0 (files_tail region 1) */
    searchpath_t *search;
    names[0] = '\0';
    for (search = fs_searchpaths;
         search != NULL;
         search = search->next) {
        if (search->pack == NULL || search->localized != qfalse) {
            continue;
        }

        if (names[0] != '\0') {
            Q_strcat(names,
                     sizeof(names), " ");
        }
        Q_strcat(names, sizeof(names),
                 search->pack->pakBasename);
    }
    return names;
}

/* Source: CoDUOMP.exe 0x00440bc0..0x00440c52.
 * Name: exact same-module Mac symbol FS_LoadedPakPureChecksums. */
const char *FS_LoadedPakPureChecksums(void)
{
    static char info[FS_PURE_CHECKSUM_TEXT_SIZE]; /* original 0x009a13a0 (files_tail region 1) */
    searchpath_t *search;
    info[0] = '\0';
    for (search = fs_searchpaths;
         search != NULL;
         search = search->next) {
        if (search->pack != NULL && search->localized == qfalse) {
            Q_strcat(info,
                     sizeof(info),
                     va("%i ", search->pack->pureChecksum));
        }
    }
    return info;
}

/* Source: CoDUOMP.exe 0x00440c60..0x00440d55.
 * Name: exact same-module Mac symbol FS_ReferencedPakChecksums. A pack is
 * listed when it is referenced or its game directory is neither "main" nor
 * the configured base game. */
const char *FS_ReferencedPakChecksums(void)
{
    /* Buffer name chosen for retail's region-1 key order; Quake 3 `info` cannot give it. */
    static char checksumText[FS_PURE_CHECKSUM_TEXT_SIZE]; /* original 0x0099b3a0 (files_tail region 1) */
    searchpath_t *search;

    checksumText[0] = 0;

    for (search = fs_searchpaths; search; search = search->next) {
        /* is the element a pak file? */
        if (search->pack) {
            if (FS_PACK_REFERENCED(search->pack) ||
                (Q_stricmpn(search->pack->pakGamename, "main", strlen("main")) &&
                 Q_stricmpn(search->pack->pakGamename, fs_basegame->string, strlen(fs_basegame->string)))) {
                Q_strcat(checksumText, sizeof(checksumText), va("%i ", search->pack->checksum));
            }
        }
    }

    return checksumText;
}

/* Source: CoDUOMP.exe 0x00440d60..0x00440f4d.
 * Name: exact same-module Mac symbol FS_ReferencedPakNames. */
const char *FS_ReferencedPakNames(void)
{
    /* Buffer name chosen for retail's region-1 key order; Quake 3 `info` cannot give it. */
    static char names[FS_PURE_CHECKSUM_TEXT_SIZE]; /* original 0x0099d3a0 (files_tail region 1) */
    searchpath_t *search;

    names[0] = 0;

    for (search = fs_searchpaths; search; search = search->next) {
        /* is the element a pak file? */
        if (search->pack) {
            if (FS_PACK_REFERENCED(search->pack) ||
                (Q_stricmpn(search->pack->pakGamename, "main", strlen("main")) &&
                 Q_stricmpn(search->pack->pakGamename, fs_basegame->string, strlen(fs_basegame->string)))) {
                if (*names) {
                    Q_strcat(names, sizeof(names), " ");
                }
                Q_strcat(names, sizeof(names), search->pack->pakGamename);
                Q_strcat(names, sizeof(names), "/");
                Q_strcat(names, sizeof(names), search->pack->pakBasename);
            }
        }
    }

    return names;
}

/* Source: CoDUOMP.exe 0x00440f50..0x0044118e.
 * Name and return type: exact same-module Mac symbol
 * FS_ReferencedPakPureChecksums. The three passes consume the consecutive
 * cgame, UI, and general-reference bytes at pack offsets 0x312, 0x311, and
 * 0x310. Only the general pass includes every matching pack in the final XOR;
 * the first two passes stop after their first match. */
const char *FS_ReferencedPakPureChecksums(void)
{
    static char info[FS_PURE_CHECKSUM_TEXT_SIZE]; /* original 0x0099f3a0 (files_tail region 1) */
    searchpath_t *search;
    int nFlags, numPaks, checksum;

    info[0] = 0;

    checksum = fs_checksumFeed;
    numPaks = 0;
    for (nFlags = FS_PURE_REFERENCE_CLASS_COUNT - 1; nFlags >= 0; nFlags--) {
        if (nFlags == 0) {
            /* add a delimiter between must haves and general refs */
            info[strlen(info) + 1] = '\0';
            info[strlen(info) + 2] = '\0';
            info[strlen(info)] = '@';
            info[strlen(info)] = ' ';
        }
        for (search = fs_searchpaths; search; search = search->next) {
            /* is the element a pak file and has it been referenced based on flag? */
            if (search->pack && !search->localized && FS_PACK_REFERENCE(search->pack, nFlags)) {
                Q_strcat(info, sizeof(info), va("%i ", search->pack->pureChecksum));
                if (nFlags == 2 || nFlags == 1) {
                    break;
                }
                checksum ^= search->pack->pureChecksum;
                numPaks++;
            }
        }
        if (fs_fakeChkSum != 0) {
            /* only added if a non-pure file is referenced */
            Q_strcat(info, sizeof(info), va("%i ", fs_fakeChkSum));
        }
    }
    /* last checksum is the encoded number of referenced pk3s */
    checksum ^= numPaks;
    Q_strcat(info, sizeof(info), va("%i ", checksum));

    return info;
}

/* Source: CoDUOMP.exe 0x00441190..0x00441449.
 * Name and argument order: exact same-module Mac symbol
 * FS_PureServerSetLoadedPaks. The existing set comparison is
 * deliberately order-independent. Reinstalling a changed nonempty set stops
 * stream/room sound state while preserving active 2D and 3D channels. */
void FS_PureServerSetLoadedPaks(const char *pakSums, const char *pakNames)
{
    int i, j, c, d;
    int checksums[FS_MAX_SERVER_PAKS];
    char *names[FS_MAX_SERVER_PAKS];

    Cmd_TokenizeString(pakSums);

    c = Cmd_Argc();
    if (c > FS_MAX_SERVER_PAKS)
        c = FS_MAX_SERVER_PAKS;

    for (i = 0; i < c; i++)
        checksums[i] = atoi(Cmd_Argv(i));

    Cmd_TokenizeString(pakNames);

    d = Cmd_Argc();
    if (d > FS_MAX_SERVER_PAKS)
        d = FS_MAX_SERVER_PAKS;

    for (i = 0; i < d; i++)
        names[i] = CopyStringInternal(Cmd_Argv(i));

    if (c != d)
        Com_Error(ERR_DROP, "pak sum/name mismatch");

    if (c == fs_numServerPaks) {
        for (i = 0; i < c; i++) {
            for (j = 0; j < fs_numServerPaks; j++) {
                if (checksums[i] == fs_serverPaks[j] && !Q_stricmp(names[i], fs_serverPakNames[j]))
                    goto found;
            }
            /* retail 0x00441268 leaves the scan straight to the changed path */
            goto changed;
found:
            ;
        }
        // the pure set is unchanged
        for (i = 0; i < d; i++)
            Z_FreeInternal(names[i]);
        return;
    }

changed:
    MSS_StopSounds(MSS_STOP_PRESERVE_2D_AND_3D);
    FS_ShutdownServerPakNames();

    fs_numServerPaks = c;
    if (fs_numServerPaks) {
        Com_DPrintf("Connected to a pure server.\n");
        Com_Memcpy(fs_serverPaks, checksums, fs_numServerPaks * sizeof(int));
        Com_Memcpy(fs_serverPakNames, names, fs_numServerPaks * sizeof(char *));
        fs_fakeChkSum = 0;
    }
}

/* Source: CoDUOMP.exe 0x00441450..0x004415b1.
 * Name and argument order: exact same-module Mac symbol
 * FS_PureServerSetReferencedPaks. Existing owned names are released before the
 * replacement checksum list is parsed, matching the original update order. */
void FS_PureServerSetReferencedPaks(const char *pakSums, const char *pakNames)
{
    int i, c, d;

    Cmd_TokenizeString(pakSums);

    c = Cmd_Argc();
    if (c > FS_MAX_SERVER_PAKS)
        c = FS_MAX_SERVER_PAKS;

    FS_ShutdownServerReferencedPaks();
    for (i = 0; i < c; i++)
        fs_serverReferencedPaks[i] = atoi(Cmd_Argv(i));

    if (pakNames && *pakNames) {
        Cmd_TokenizeString(pakNames);

        d = Cmd_Argc();
        if (d > FS_MAX_SERVER_PAKS)
            d = FS_MAX_SERVER_PAKS;

        if (c != d)
            Com_Error(ERR_DROP, "pak sum/name mismatch");

        for (i = 0; i < d; i++)
            fs_serverReferencedPakNames[i] = CopyStringInternal(Cmd_Argv(i));
    } else if (c) {
        Com_Error(ERR_DROP, "pak sum/name mismatch");
    }

    fs_numServerReferencedPaks = c;
}
#endif
