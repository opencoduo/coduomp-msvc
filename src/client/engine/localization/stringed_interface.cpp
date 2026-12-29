// Filename:-	stringed_interface.cpp
//
// Name: Mac traceback symbols SE_LoadFileData, SE_FreeFileDataAfterLoad,
// SE_R_ListFiles and SE_BuildFileList (C++ mangled, after the
// stringed_ingame.cpp static initializer). LTCG C++ in CoDUOMP.exe:
// SE_LoadFileData 0x004781a0, SE_FreeFileDataAfterLoad 0x004781d0 (both
// inlined into SE_Load_Actual and otherwise uncalled), SE_R_ListFiles
// 0x004781e0, SE_BuildFileList 0x00478340, then this unit's
// std::string::operator+=(char) instances (0x00478380..).

#include "stringed_interface.h"

#include "qcommon/q_string.h"

// The filesystem services this unit calls (filesystem.h is C only).
extern "C" {
int FS_ReadFile( const char *qpath, void **buffer );
void FS_FreeFile( void *buffer );
char **FS_ListFiles( const char *path, const char *extension, int *numfiles );
void FS_FreeFileList( char **list );
}

#include <stdio.h>

#define sSE_INGAME_FILE_EXTENSION ".str"

static int giFilesFound;	// original 0x009d5fb0

// Source: CoDUOMP.exe 0x004781a0..0x004781cf (file name in ECX, length
// pointer in ESI).
unsigned char *SE_LoadFileData( const char *psFileName, int *piLoadedFileLength )
{
	unsigned char *psReturn = NULL;
	if ( piLoadedFileLength )
	{
		*piLoadedFileLength = 0;
	}

	unsigned char *pvLoadedData;
	int iLen = FS_ReadFile( psFileName, (void **)&pvLoadedData );

	if (iLen>0)
	{
		psReturn = pvLoadedData;
		if ( piLoadedFileLength )
		{
			*piLoadedFileLength = iLen;
		}
	}

	return psReturn;
}

// Source: CoDUOMP.exe 0x004781d0..0x004781db (data in EAX).
void SE_FreeFileDataAfterLoad( unsigned char *psLoadedFile )
{
	if ( psLoadedFile )
	{
		FS_FreeFile( psLoadedFile );
	}
}

// Source: CoDUOMP.exe 0x004781e0..0x0047833e. Retail inlines FS_ListFiles
// (FS_ListFilteredFiles with a NULL filter) and FS_FreeFileList; MAX_QPATH
// name buffers are filled by an unbounded sprintf.
static void SE_R_ListFiles( const char *psExtension, const char *psDir, std::string &strResults )
{
	char	**sysFiles, **dirFiles;
	int		numSysFiles, i, numdirs;

	dirFiles = FS_ListFiles( psDir, "/", &numdirs );
	for (i=0;i<numdirs;i++)
	{
		if (dirFiles[i][0] && dirFiles[i][0] != '.')	// skip blanks, plus ".", ".." etc
		{
			char	sDirName[MAX_QPATH];
			sprintf(sDirName, "%s/%s", psDir, dirFiles[i]);
			SE_R_ListFiles( psExtension, sDirName, strResults );
		}
	}

	sysFiles = FS_ListFiles( psDir, psExtension, &numSysFiles );
	for(i=0; i<numSysFiles; i++)
	{
		char	sFilename[MAX_QPATH];
		sprintf(sFilename,"%s/%s", psDir, sysFiles[i]);

		strResults += sFilename;
		strResults += ';';
		giFilesFound++;
	}
	FS_FreeFileList( sysFiles );
	FS_FreeFileList( dirFiles );
}

// Source: CoDUOMP.exe 0x00478340..0x00478370.
//
// expected result is a ';'-delimited string (including last one) of remote filenames...
//
int SE_BuildFileList( const char *psStartDir, std::string &strResults )
{
	giFilesFound = 0;
	strResults = "";

	SE_R_ListFiles( sSE_INGAME_FILE_EXTENSION, psStartDir, strResults );

	return giFilesFound;
}
