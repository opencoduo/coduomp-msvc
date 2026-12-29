// Filename:-	stringed_ingame.cpp
//
// The StringEd string package. Names: Mac traceback symbols (C++ mangled
// CStringEdPackage members, SE_* functions, SE_Entry_s, __sinit_
// stringed_ingame_cpp). LTCG C++ in CoDUOMP.exe 0x00471060..0x004781df:
// this unit's standard-library instances come first, its own bodies run from
// the CStringEdPackage constructor 0x00471320 to SE_LoadLanguage 0x00473320,
// and the remaining std::map/set/vector/string instances follow. Retail's
// Rich header counts LTCG C++ objects under the LTCG C product id (0x63);
// its 13 non-LTCG C++ objects are the C++ runtime library.
//
// SE_* entry points have C++ linkage as in retail; seh_text.c (a /TP unit)
// is their only caller.

#pragma warning ( disable : 4786 )	// identifier was truncated

#include "string_ed_api.h"
#include "stringed_interface.h"

// The filesystem services this unit calls (filesystem.h is C only).
extern "C" {
int FS_ReadFile( const char *qpath, void **buffer );
void FS_FreeFile( void *buffer );
char **FS_ListFiles( const char *path, const char *extension, int *numfiles );
void FS_FreeFileList( char **list );
}
#include "qcommon/q_string.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include <map>
#include <set>
#include <string>
#include <vector>
using namespace std;

typedef int SE_BOOL;
#define SE_TRUE		1
#define SE_FALSE	0
typedef const char *LPCSTR;

#define iSE_MAX_FILENAME_LENGTH		64
#define iSE_VERSION					1

#define sSE_STRINGS_DIR				"localizedstrings"
#define sSE_EXPORT_FILE_EXTENSION	".ste"

#define sSE_KEYWORD_VERSION			"VERSION"
#define sSE_KEYWORD_CONFIG			"CONFIG"
#define sSE_KEYWORD_FILENOTES		"FILENOTES"
#define sSE_KEYWORD_NOTES			"NOTES"
#define sSE_KEYWORD_REFERENCE		"REFERENCE"
#define sSE_KEYWORD_FLAGS			"FLAGS"
#define sSE_KEYWORD_ENDMARKER		"ENDMARKER"
#define sSE_KEYWORD_LANG			"LANG_"

#define sSE_EXPORT_SAME				"#same"
#define sSE_DEBUGSTR_PREFIX			"["
#define sSE_DEBUGSTR_SUFFIX			"]"

typedef vector<string> vStrings_t;

// SE_Entry_s: two strings and the flag bits (0x3c bytes).
typedef struct SE_Entry_s
{
	string		m_strString;
	string		m_strDebug;	// english and/or "#same", used for debugging only
	int			m_iFlags;

	SE_Entry_s()
	{
		m_iFlags = 0;
	}

} SE_Entry_t;


typedef map <string, SE_Entry_t>	mapStringEntries_t;

// Original object 0x0389fec8 (0xa4 bytes): parse state at +0x00..+0x74, the
// entries at +0x78, m_bLoadDebug at +0x84, then the flag names and masks.
class CStringEdPackage
{
public:

	SE_BOOL		m_bEndMarkerFound_ParseOnly;
	string		m_strCurrentEntryRef_ParseOnly;
	string		m_strCurrentEntryEnglish_ParseOnly;
	string		m_strCurrentFileRef_ParseOnly;
	string		m_strLoadingLanguage_ParseOnly;	// eg "german"
	SE_BOOL		m_bLoadingEnglish_ParseOnly;

	CStringEdPackage()
	{
		Clear( SE_FALSE );
	}

	~CStringEdPackage()
	{
		Clear( SE_FALSE );
	}

	mapStringEntries_t	m_StringEntries;
	SE_BOOL				m_bLoadDebug;

	vStrings_t			m_vstrFlagNames;
	map <string, int>	m_mapFlagMasks;

	void		Clear( SE_BOOL bChangingLanguages );
	void		SetupNewFileParse( LPCSTR psFileName, SE_BOOL bLoadDebug );
	SE_BOOL		ReadLine( LPCSTR &psParsePos, char *psDest );
	LPCSTR		ParseLine( LPCSTR psLine );
	int			GetFlagMask( LPCSTR psFlagName );
	LPCSTR		ExtractLanguageFromPath( LPCSTR psFileName );
	SE_BOOL		EndMarkerFoundDuringParse( void )
	{
		return m_bEndMarkerFound_ParseOnly;
	}

private:

	void		AddEntry( LPCSTR psLocalReference );
	void		SetString( LPCSTR psLocalReference, LPCSTR psNewString, SE_BOOL bEnglishDebug );
	void		AddFlagReference( LPCSTR psLocalReference, LPCSTR psFlagName );
	LPCSTR		GetCurrentReference_ParseOnly( void );
	SE_BOOL		CheckLineForKeyword( LPCSTR psKeyword, LPCSTR &psLine);
	LPCSTR		InsideQuotes( LPCSTR psLine );
	LPCSTR		ConvertCRLiterals_Read( LPCSTR psString );
	void		REMKill( char *psBuffer );
	char		*Filename_PathOnly( LPCSTR psFilename );
	char		*Filename_WithoutPath(LPCSTR psFilename);
	char		*Filename_WithoutExt(LPCSTR psFilename);
};

// C linkage keeps the map name undecorated for the comparator's row tools.
extern "C" { CStringEdPackage TheStringPackage; }

LPCSTR SE_Load_Actual( LPCSTR psFileName, SE_BOOL bLoadDebug, SE_BOOL bSpeculativeLoad );
LPCSTR SE_GetFoundFile( string &strResult );
LPCSTR SE_Load( LPCSTR psFileName, SE_BOOL bLoadDebug );
LPCSTR SE_GetStringByPackage( LPCSTR psPackageReference, LPCSTR psStringReference, SE_BOOL bEnglishDebug );
int SE_GetFlags( LPCSTR psPackageReference, LPCSTR psStringReference );
int SE_GetFlags( LPCSTR psPackageAndStringReference );
int SE_GetNumFlags( void );
LPCSTR SE_GetFlagName( int iFlagIndex );
int SE_GetFlagMask( LPCSTR psFlagName );
LPCSTR SE_GetLanguageName( int iLangIndex );
LPCSTR SE_GetLanguageDir( int iLangIndex );


// Source: CoDUOMP.exe 0x004715d0..0x00471689 (this in EBX, RET 4).
void CStringEdPackage::Clear( SE_BOOL bChangingLanguages )
{
	m_StringEntries.clear();

	if ( !bChangingLanguages )
	{
		// if we're changing languages, then I'm going to leave these alone...
		//
		m_vstrFlagNames.clear();
		m_mapFlagMasks.clear();
	}

	m_bEndMarkerFound_ParseOnly = SE_FALSE;
	m_strCurrentEntryRef_ParseOnly = "";
	m_strCurrentEntryEnglish_ParseOnly = "";
	//
	// the other vars are cleared in SetupNewFileParse(), and are ok to not do here.
	//
}


// Source: CoDUOMP.exe 0x00471690..0x004716d2; buffer 0x038b5138.
// returns path only, eg "c:\\a\\b\\c.str" -> "c:\\a\\b"
char *CStringEdPackage::Filename_PathOnly( LPCSTR psFilename )
{
	static char sString[ iSE_MAX_FILENAME_LENGTH ];

	strcpy(sString,psFilename);

	char *p1= strrchr(sString,'\\');
	char *p2= strrchr(sString,'/');
	char *p = (p1>p2)?p1:p2;
	if (p)
		*p=0;

	return sString;
}


// Source: CoDUOMP.exe 0x004716e0..0x0047173c; buffer 0x038b50f8.
// returns (eg) "\dir\name" for "\dir\name.bmp"
char *CStringEdPackage::Filename_WithoutExt( LPCSTR psFilename )
{
	static char sString[ iSE_MAX_FILENAME_LENGTH ];

	strcpy(sString,psFilename);

	char *p = strrchr(sString,'.');
	char *p2= strrchr(sString,'\\');
	char *p3= strrchr(sString,'/');

	// special check, make sure the first suffix we found from the end wasn't just a directory suffix (eg on a path'd filename with no extension anyway)
	//
	if (p &&
		(p2==0 || (p2 && p>p2)) &&
		(p3==0 || (p3 && p>p3))
		)
		*p=0;

	return sString;
}


// Source: CoDUOMP.exe 0x00471740..0x00471773; buffer 0x038b50b8.
// returns local filename only, eg "c:\\a\\b\\c.str" -> "c.str"
char *CStringEdPackage::Filename_WithoutPath( LPCSTR psFilename )
{
	static char sString[ iSE_MAX_FILENAME_LENGTH ];

	LPCSTR psCopyPos = psFilename;

	while (*psFilename)
	{
		if (*psFilename == '/' || *psFilename == '\\')
		{
			psCopyPos = psFilename+1;
		}
		psFilename++;
	}

	strcpy(sString,psCopyPos);

	return sString;
}


// Source: CoDUOMP.exe 0x00471780..0x004717bf.
LPCSTR CStringEdPackage::ExtractLanguageFromPath( LPCSTR psFileName )
{
	return Filename_WithoutPath( Filename_PathOnly( psFileName ) );
}


// Source: CoDUOMP.exe 0x004717d0..0x004718b7 (/GS).
void CStringEdPackage::SetupNewFileParse( LPCSTR psFileName, SE_BOOL bLoadDebug )
{
	char sString[ iSE_MAX_FILENAME_LENGTH ];

	strcpy(sString, Filename_WithoutPath( Filename_WithoutExt( psFileName ) ));
	strupr(sString);

	m_strCurrentFileRef_ParseOnly = sString;	// eg "OBJECTIVES"
	m_strLoadingLanguage_ParseOnly = ExtractLanguageFromPath( psFileName );
	m_bLoadingEnglish_ParseOnly = (!stricmp( m_strLoadingLanguage_ParseOnly.c_str(), "english" )) ? SE_TRUE : SE_FALSE;
	m_bLoadDebug = bLoadDebug;
}


// Source: CoDUOMP.exe 0x004718c0..0x00471908 (keyword in EDI, line in ESI).
// returns SE_TRUE if supplied keyword found at line start (and advances supplied ptr past any whitespace to next arg (or line end))
//
SE_BOOL CStringEdPackage::CheckLineForKeyword( LPCSTR psKeyword, LPCSTR &psLine)
{
	if (!strnicmp(psKeyword, psLine, strlen(psKeyword)) )
	{
		psLine += strlen(psKeyword);

		// skip whitespace to arrive at next item...
		//
		while ( *psLine == '\t' || *psLine == ' ' )
		{
			psLine++;
		}
		return SE_TRUE;
	}

	return SE_FALSE;
}


// Source: CoDUOMP.exe 0x00471910..0x004719e0; static string 0x038b51d8.
// change "\n" to '\n' (i.e. 2-byte char-string to 1-byte ctrl-code)...
//
LPCSTR CStringEdPackage::ConvertCRLiterals_Read( LPCSTR psString )
{
	static string str;
	str = psString;
	int iLoc;
	while ( (iLoc = str.find("\\n")) != -1 )
	{
		str[iLoc  ] = '\n';
		str.erase( iLoc+1,1 );
	}

	return str.c_str();
}


// Source: CoDUOMP.exe 0x004719f0..0x00471a7b.
// kill off any "//" onwards part in the line, but NOT if it's inside a quoted string...
//
void CStringEdPackage::REMKill( char *psBuffer )
{
	char *psScanPos = psBuffer;
	char *p;
	int iDoubleQuotesSoFar = 0;

	// scan forwards in case there are more than one (and the first is inside quotes)...
	//
	while ( (p=strstr(psScanPos,"//")) != NULL)
	{
		// count the number of double quotes before this point, if odd number, then we're inside quotes...
		//
		int iDoubleQuoteCount = iDoubleQuotesSoFar;

		for (int i=0; i<p-psScanPos; i++)
		{
			if (psScanPos[i] == '"')
			{
				iDoubleQuoteCount++;
			}
		}
		if (!(iDoubleQuoteCount&1))
		{
			// not inside quotes, so kill line here...
			//
			*p='\0';
			//
			// and remove any trailing whitespace...
			//
			if (psScanPos[0])	// any strlen? (else access violation with -1 below)
			{
				int iWhiteSpaceScanPos = strlen(psScanPos)-1;
				while (iWhiteSpaceScanPos>=0 && isspace(psScanPos[iWhiteSpaceScanPos]))
				{
					psScanPos[iWhiteSpaceScanPos--] = '\0';
				}
			}

			return;
		}
		else
		{
			// inside quotes (blast), oh well, skip past and keep scanning...
			//
			psScanPos = p+1;
			iDoubleQuotesSoFar = iDoubleQuoteCount;
		}
	}
}


// Source: CoDUOMP.exe 0x00471a80..0x00471b5c. Retail copies a line into
// the caller's 16384-byte buffer without a bound.
// returns true while new lines available to be read...
//
SE_BOOL CStringEdPackage::ReadLine( LPCSTR &psParsePos, char *psDest )
{
	if (psParsePos[0])
	{
		LPCSTR psLineEnd = strchr(psParsePos, '\n');
		if (psLineEnd)
		{
			int iCharsToCopy = (psLineEnd - psParsePos);
			strncpy(psDest, psParsePos, iCharsToCopy);
					psDest[iCharsToCopy] = '\0';
			psParsePos += iCharsToCopy;
			while (*psParsePos && strchr("\r\n",*psParsePos))
			{
				psParsePos++;	// skip over CR or CR/LF pairs
			}
		}
		else
		{
			// last line...
			//
			strcpy(psDest, psParsePos);
			psParsePos += strlen(psParsePos);
		}

		// clean up the line...
		//
		if (psDest[0])
		{
			int iWhiteSpaceScanPos = strlen(psDest)-1;
			while (iWhiteSpaceScanPos>=0 && isspace(psDest[iWhiteSpaceScanPos]))
			{
				psDest[iWhiteSpaceScanPos--] = '\0';
			}

			REMKill( psDest );
		}
		return SE_TRUE;
	}

	return SE_FALSE;
}


// Source: CoDUOMP.exe 0x00471b60..0x00471cfe; static string 0x038b51b8.
// remove any outside quotes from this supplied line, plus any leading or trailing whitespace...
//
LPCSTR CStringEdPackage::InsideQuotes( LPCSTR psLine )
{
	// I *could* replace this string object with a declared array, but wasn't sure how long to leave it, or if it'd ever
	//	get changed, so the string object works for any size of result...
	//
	static string str;
	str = "";	// at least get the destructor to clear previous contents before we re-load it

	// skip any leading whitespace...
	//
	while (*psLine == ' ' || *psLine == '\t')
	{
		psLine++;
	}

	// skip any leading quote...
	//
	if (*psLine == '"')
	{
		psLine++;
	}

	// assign it...
	//
	str = psLine;

	if (psLine[0])
	{
		// lose any trailing whitespace...
		//
		while (	str.c_str()[ strlen(str.c_str()) -1 ] == ' ' ||
				str.c_str()[ strlen(str.c_str()) -1 ] == '\t'
				)
		{
			str.erase( strlen(str.c_str()) -1, 1);
		}

		// lose any trailing quote...
		//
		if (str.c_str()[ strlen(str.c_str()) -1 ] == '"')
		{
			str.erase( strlen(str.c_str()) -1, 1);
		}
	}

	// and return it...
	//
	return str.c_str();
}


// Source: CoDUOMP.exe 0x00471d00..0x00471dac.
// returns flag bitmask (eg 00000010b), else 0 for not found
//
int CStringEdPackage::GetFlagMask( LPCSTR psFlagName )
{
	map <string, int>::iterator itFlag = m_mapFlagMasks.find( psFlagName );
	if ( itFlag != m_mapFlagMasks.end() )
	{
		int &iMask = (*itFlag).second;
		return iMask;
	}

	return 0;
}


// Source: CoDUOMP.exe 0x00471db0..0x00471f76.
// I don't anticipate more than 32 flags, but if there are any more then this function will need modifying...
//
void CStringEdPackage::AddFlagReference( LPCSTR psLocalReference, LPCSTR psFlagName )
{
	// add the flag to the list of known ones...
	//
	int iMask = GetFlagMask( psFlagName );
	if (iMask == 0)
	{
		m_vstrFlagNames.push_back( psFlagName );
		iMask = 1 << (m_vstrFlagNames.size()-1);
		m_mapFlagMasks[ psFlagName ] = iMask;
	}
	//
	// then add the reference to this flag to the currently-parsed reference...
	//
	mapStringEntries_t::iterator itEntry = m_StringEntries.find( va("%s_%s",m_strCurrentFileRef_ParseOnly.c_str(), psLocalReference) );
	if (itEntry != m_StringEntries.end())
	{
		SE_Entry_t &Entry = (*itEntry).second;
		Entry.m_iFlags |= iMask;
	}
}


// Source: CoDUOMP.exe 0x00471f80..0x00472314 (/GS, aligned frame).
// returns NULL for no error, else error message string...
//
LPCSTR CStringEdPackage::ParseLine( LPCSTR psLine )
{
	LPCSTR psErrorMessage = NULL;

	if (psLine)
	{
		if (CheckLineForKeyword( sSE_KEYWORD_VERSION, psLine ))
		{
			// VERSION 	"1"
			//
			LPCSTR psVersionNumber = InsideQuotes( psLine );
			int iVersionNumber = atoi( psVersionNumber );

			if (iVersionNumber != iSE_VERSION)
			{
				psErrorMessage = va("Unexpected version number %d, expecting %d!\n", iVersionNumber, iSE_VERSION);
			}
		}
		else
		if (	CheckLineForKeyword(sSE_KEYWORD_CONFIG, psLine)
			||	CheckLineForKeyword(sSE_KEYWORD_FILENOTES, psLine)
			||	CheckLineForKeyword(sSE_KEYWORD_NOTES, psLine)
			)
		{
			// not used ingame, but need to absorb the token
		}
		else
		if (CheckLineForKeyword(sSE_KEYWORD_REFERENCE, psLine))
		{
			// REFERENCE 	GUARD_GOOD_TO_SEE_YOU
			//
			LPCSTR psLocalReference = InsideQuotes( psLine );
			AddEntry( psLocalReference );
		}
		else
		if (CheckLineForKeyword(sSE_KEYWORD_FLAGS, psLine))
		{
			// FLAGS 	FLAG_CAPTION FLAG_TYPEMATIC
			//
			LPCSTR psReference = GetCurrentReference_ParseOnly();
			if (psReference[0])
			{
				static const char sSeperators[] = " \t";
				char sFlags[1024]={0};	// 1024 chars should be enough to store 8 flag names
				strncpy(sFlags, psLine, sizeof(sFlags)-1);
				char *psToken = strtok( sFlags, sSeperators );
				while( psToken != NULL )
				{
					// psToken = flag name (in caps)
					//
					strupr(psToken);	// jic
					AddFlagReference( psReference, psToken );

					// read next flag for this string...
					//
					psToken = strtok( NULL, sSeperators );
				}
			}
			else
			{
				psErrorMessage = "Error parsing file: Unexpected \"" sSE_KEYWORD_FLAGS "\"\n";
			}
		}
		else
		if (CheckLineForKeyword(sSE_KEYWORD_ENDMARKER, psLine))
		{
			// ENDMARKER
			//
			m_bEndMarkerFound_ParseOnly = SE_TRUE;	// the only major error checking I bother to do (for file truncation)
		}
		else
		if (!strnicmp(sSE_KEYWORD_LANG, psLine, strlen(sSE_KEYWORD_LANG)))
		{
			// LANG_ENGLISH 	"GUARD:  Good to see you, sir.  Taylor is waiting for you in the clean tent.  We need to get you suited up.  "
			//
			LPCSTR psReference = GetCurrentReference_ParseOnly();
			if ( psReference[0] )
			{
				psLine += strlen(sSE_KEYWORD_LANG);

				// what language is this?...
				//
				LPCSTR psWordEnd = psLine;
				while (*psWordEnd && *psWordEnd != ' ' && *psWordEnd != '\t')
				{
					psWordEnd++;
				}
				char sThisLanguage[1024]={0};
				int iCharsToCopy = psWordEnd - psLine;
				if (iCharsToCopy > sizeof(sThisLanguage)-1)
				{
					iCharsToCopy = sizeof(sThisLanguage)-1;
				}
				strncpy(sThisLanguage, psLine, iCharsToCopy);	// already declared as {0} so no need to zero-cap dest buffer

				psLine += strlen(sThisLanguage);
				LPCSTR psSentence = ConvertCRLiterals_Read( InsideQuotes( psLine ) );

				if ( m_bLoadingEnglish_ParseOnly )
				{
					// if loading just "english", then go ahead and store it...
					//
					SetString( psReference, psSentence, SE_FALSE );
				}
				else
				{
					// if loading a foreign language...
					//
					SE_BOOL bSentenceIsEnglish = (!stricmp(sThisLanguage,"english")) ? SE_TRUE: SE_FALSE;	// see whether this is the english master or not

					// this check can be omitted, I'm just being extra careful here...
					//
					if ( !bSentenceIsEnglish )
					{
						// basically this is just checking that an .STE file override is the same language as the .STR...
						//
						if (stricmp( m_strLoadingLanguage_ParseOnly.c_str(), sThisLanguage ))
						{
							psErrorMessage = va("Language \"%s\" found when expecting \"%s\"!\n", sThisLanguage, m_strLoadingLanguage_ParseOnly.c_str());
						}
					}

					if (!psErrorMessage)
					{
						SetString( psReference, psSentence, bSentenceIsEnglish );
					}
				}
			}
			else
			{
				psErrorMessage = "Error parsing file: Unexpected \"" sSE_KEYWORD_LANG "\"\n";
			}
		}
		else
		{
			psErrorMessage = va("Unknown keyword at linestart: \"%s\"\n", psLine);
		}
	}

	return psErrorMessage;
}


// Source: CoDUOMP.exe 0x00472320..0x0047232d.
// returns reference of string being parsed, else "" for none.
//
LPCSTR CStringEdPackage::GetCurrentReference_ParseOnly( void )
{
	return m_strCurrentEntryRef_ParseOnly.c_str();
}


// Source: CoDUOMP.exe 0x00472330..0x00472553 (/GS).
// add new string entry (assumed to be followed later by optional "FLAGS" and "LANG_xxx" lines)...
//
void CStringEdPackage::AddEntry( LPCSTR psLocalReference )
{
	// the reason I don't just assign it anyway is because the optional .STE override files don't contain flags,
	//	and therefore would wipe out the parsed flags of the .STR file...
	//
	mapStringEntries_t::iterator itEntry = m_StringEntries.find( va("%s_%s",m_strCurrentFileRef_ParseOnly.c_str(), psLocalReference) );
	if (itEntry == m_StringEntries.end())
	{
		SE_Entry_t SE_Entry;
		m_StringEntries[ va("%s_%s", m_strCurrentFileRef_ParseOnly.c_str(), psLocalReference) ] = SE_Entry;
	}
	m_strCurrentEntryRef_ParseOnly = psLocalReference;
}


// Source: CoDUOMP.exe 0x004725e0..0x004727bd.
void CStringEdPackage::SetString( LPCSTR psLocalReference, LPCSTR psNewString, SE_BOOL bEnglishDebug )
{
	mapStringEntries_t::iterator itEntry = m_StringEntries.find( va("%s_%s",m_strCurrentFileRef_ParseOnly.c_str(), psLocalReference) );
	if (itEntry != m_StringEntries.end())
	{
		SE_Entry_t &Entry = (*itEntry).second;

		if ( bEnglishDebug || m_bLoadingEnglish_ParseOnly)
		{
			// then this is the leading english text of a foreign sentence pair (so it's the debug-key text), or it's the only text when it's english being loaded...
			//
			Entry.m_strString = psNewString;
			if (m_bLoadDebug)
			{
				Entry.m_strDebug = sSE_DEBUGSTR_PREFIX;
				Entry.m_strDebug += psNewString;
				Entry.m_strDebug += sSE_DEBUGSTR_SUFFIX;
			}
			m_strCurrentEntryEnglish_ParseOnly = psNewString;	// for possible "#same" resolution in non-english files
		}
		else
		{
			// then this is foreign text (so check for "#same" resolution)...
			//
			if (!stricmp(psNewString, sSE_EXPORT_SAME))
			{
				Entry.m_strString = m_strCurrentEntryEnglish_ParseOnly;	// foreign "#same" is now english
				if (m_bLoadDebug)
				{
					Entry.m_strDebug = sSE_DEBUGSTR_PREFIX;
					Entry.m_strDebug += sSE_EXPORT_SAME;	// english (debug) is now "#same"
					Entry.m_strDebug += sSE_DEBUGSTR_SUFFIX;
				}
			}
			else
			{
				// foreign is foreign
				//
				Entry.m_strString = psNewString;
			}
		}
	}
}


// Source: CoDUOMP.exe 0x004727c0..0x004728e8 (/GS). SE_LoadFileData and
// SE_FreeFileDataAfterLoad are inlined here.
// filename is local here, eg:	"<path>\\<language>\\<filename>.str"
//
// return is either NULL for good else error message to display...
//
LPCSTR SE_Load_Actual( LPCSTR psFileName, SE_BOOL bLoadDebug, SE_BOOL bSpeculativeLoad )
{
	LPCSTR psErrorMessage = NULL;

	unsigned char *psLoadedData = SE_LoadFileData( psFileName );
	if ( psLoadedData )
	{
		// now parse the data...
		//
		char *psParsePos = (char *) psLoadedData;

		TheStringPackage.SetupNewFileParse( psFileName, bLoadDebug );

		char sLineBuffer[16384];	// should be enough for one line of text (some of them can be BIG though)
		while ( !psErrorMessage && TheStringPackage.ReadLine((LPCSTR &) psParsePos, sLineBuffer ) )
		{
			if (strlen(sLineBuffer))
			{
				psErrorMessage = TheStringPackage.ParseLine( sLineBuffer );
			}
		}

		SE_FreeFileDataAfterLoad( psLoadedData );

		if (!psErrorMessage && !TheStringPackage.EndMarkerFoundDuringParse())
		{
			psErrorMessage = va("Truncated file, failed to find \"%s\" at file end!", sSE_KEYWORD_ENDMARKER);
		}
	}
	else
	if ( !bSpeculativeLoad )
	{
		psErrorMessage = va( "Unable to load \"%s\"!", psFileName);
	}

	return psErrorMessage;
}


// Source: CoDUOMP.exe 0x004728f0..0x00472975; buffer 0x038b5178.
// returns the next ';'-delimited name and removes it from the list, else NULL
//
LPCSTR SE_GetFoundFile( string &strResult )
{
	static char sTemp[MAX_QPATH];

	if (!strlen(strResult.c_str()))
		return NULL;

	strncpy(sTemp,strResult.c_str(),sizeof(sTemp)-1);
	sTemp[sizeof(sTemp)-1]='\0';

	char *psSemiColon = strchr(sTemp,';');
	if (  psSemiColon)
	{
		 *psSemiColon = '\0';
		  psSemiColon++;
		  strResult.erase(0, psSemiColon - sTemp);
	}
	else
	{
		// no semicolon found, probably last entry? (though i think even those have them on, oh well)
		//
		strResult.erase();
	}

	return sTemp;
}


// Source: CoDUOMP.exe 0x00472980..0x00472a1d (/GS). The .ste override's
// load result becomes the return value.
//
// returns NULL for no error, else error message string...
//
LPCSTR SE_Load( LPCSTR psFileName, SE_BOOL bLoadDebug )
{
	LPCSTR psErrorMessage = SE_Load_Actual( psFileName, bLoadDebug, SE_FALSE );

	// check for any corresponding / overriding .STE files and load them afterwards...
	//
	if ( !psErrorMessage )
	{
		char sFileName[ iSE_MAX_FILENAME_LENGTH ];
		strncpy( sFileName, psFileName, sizeof(sFileName)-1 );
		sFileName[ sizeof(sFileName)-1 ] = '\0';
		char *p = strrchr( sFileName, '.' );
		if (p && strlen(p) == strlen(sSE_EXPORT_FILE_EXTENSION))
		{
			strcpy( p, sSE_EXPORT_FILE_EXTENSION );

			psErrorMessage = SE_Load_Actual( sFileName, bLoadDebug, SE_TRUE );
		}
	}

	return psErrorMessage;
}


// Source: CoDUOMP.exe 0x00472a20..0x00472a6d (/GS); no caller, so no
// retail name: the package form keeps a distinct name so it does not share
// one with SE_GetString in the map.
// convenience-function for the main GetString call...
//
LPCSTR SE_GetStringByPackage( LPCSTR psPackageReference, LPCSTR psStringReference, SE_BOOL bEnglishDebug )
{
	char sReference[256];	// will always be enough, I've decided

	// this is a bit crap really, but it makes knowing the key reference eaiser...
	//
	sprintf(sReference,"%s_%s", psPackageReference, psStringReference);
	return SE_GetString( sReference, bEnglishDebug );
}


// Source: CoDUOMP.exe 0x00472a70..0x00472b75 (reference in EDX).
LPCSTR SE_GetString( LPCSTR psPackageAndStringReference, SE_BOOL bEnglishDebug )
{
	mapStringEntries_t::iterator itEntry = TheStringPackage.m_StringEntries.find( psPackageAndStringReference );
	if (itEntry != TheStringPackage.m_StringEntries.end())
	{
		SE_Entry_t &Entry = (*itEntry).second;

		if ( bEnglishDebug && TheStringPackage.m_bLoadDebug )
		{
			return Entry.m_strDebug.c_str();
		}
		return Entry.m_strString.c_str();
	}

	return NULL;
}


// Source: CoDUOMP.exe 0x00472b80..0x00472bc5 (/GS); no caller.
int SE_GetFlags ( LPCSTR psPackageReference, LPCSTR psStringReference )
{
	char sReference[256];	// will always be enough, I've decided

	// this is a bit crap really, but it makes knowing the key reference eaiser...
	//
	sprintf(sReference,"%s_%s", psPackageReference, psStringReference);

	return SE_GetFlags( sReference );
}


// Source: CoDUOMP.exe 0x00472bd0..0x00472c70.
int SE_GetFlags ( LPCSTR psPackageAndStringReference )
{
	mapStringEntries_t::iterator itEntry = TheStringPackage.m_StringEntries.find( psPackageAndStringReference );
	if (itEntry != TheStringPackage.m_StringEntries.end())
	{
		SE_Entry_t &Entry = (*itEntry).second;

		return Entry.m_iFlags;
	}

	return 0;
}


// Source: CoDUOMP.exe 0x00472c80..0x00472ca5; no caller.
int SE_GetNumFlags( void )
{
	return TheStringPackage.m_vstrFlagNames.size();
}


// Source: CoDUOMP.exe 0x00472cb0..0x00472cfe; no caller.
LPCSTR SE_GetFlagName( int iFlagIndex )
{
	if ( iFlagIndex < TheStringPackage.m_vstrFlagNames.size())
	{
		return TheStringPackage.m_vstrFlagNames[ iFlagIndex ].c_str();
	}

	return "";
}


// Source: CoDUOMP.exe 0x00472d00..0x00472d0a (flag name in EDX); no caller.
// returns 0 if not found, else flag mask...
//
int SE_GetFlagMask( LPCSTR psFlagName )
{
	return TheStringPackage.GetFlagMask( psFlagName );
}


// Original vector 0x0389ff6c (16 bytes, directly after TheStringPackage).
extern "C" { vector <string> gvLanguagesAvailable; }

// Source: CoDUOMP.exe 0x00472d10..0x00473197 (/GS). The language list is
// rebuilt on every call.
int SE_GetNumLanguages(void)
{
	gvLanguagesAvailable.clear();

	string strResults;
	/*int iFilesFound = */SE_BuildFileList( sSE_STRINGS_DIR, strResults );

	set<string> strUniqueStrings;	// laziness <g>
	LPCSTR p;
	while ((p=SE_GetFoundFile (strResults)) != NULL)
	{
		LPCSTR psLanguage = TheStringPackage.ExtractLanguageFromPath( p );

		if (!strUniqueStrings.count( psLanguage ))
		{
			strUniqueStrings.insert( psLanguage );

			// if english is available, it should always be first... ( I suppose )
			//
			if ( !stricmp(psLanguage,"english") )
			{
				gvLanguagesAvailable.insert( gvLanguagesAvailable.begin(), psLanguage );
			}
			else
			{
				gvLanguagesAvailable.push_back( psLanguage );
			}
		}
	}

	return gvLanguagesAvailable.size();
}


// Source: CoDUOMP.exe 0x004731d0..0x0047321e (index in EAX); no caller.
// SE_GetNumLanguages() must have been called before this...
//
LPCSTR SE_GetLanguageName( int iLangIndex )
{
	if ( iLangIndex < gvLanguagesAvailable.size() )
	{
		return gvLanguagesAvailable[ iLangIndex ].c_str();
	}

	return "";
}


// Source: CoDUOMP.exe 0x00473220..0x00473280 (index in EAX); no caller.
// SE_GetNumLanguages() must have been called before this...
//
LPCSTR SE_GetLanguageDir( int iLangIndex )
{
	if ( iLangIndex < gvLanguagesAvailable.size() )
	{
		return va("%s/%s", sSE_STRINGS_DIR, gvLanguagesAvailable[ iLangIndex ].c_str() );
	}

	return "";
}


// Source: CoDUOMP.exe 0x00473290..0x004732f0.
void SE_NewLanguage(void)
{
	TheStringPackage.Clear( SE_TRUE );
}


// Source: CoDUOMP.exe 0x00473300..0x0047330e.
void SE_Init(void)
{
	TheStringPackage.Clear( SE_FALSE );
}


// Source: CoDUOMP.exe 0x00473310..0x0047331e.
void SE_ShutDown(void)
{
	TheStringPackage.Clear( SE_FALSE );
}


// Source: CoDUOMP.exe 0x00473320..0x004734a3 (/GS).
// returns error message else NULL for ok.
//
// Any errors that result from this should probably be treated as game-fatal, since an asset file is fuxored.
//
LPCSTR SE_LoadLanguage( LPCSTR psLanguage, SE_BOOL bLoadDebug )
{
	LPCSTR psErrorMessage = NULL;

	if (psLanguage && psLanguage[0])
	{
		SE_NewLanguage();

		string strResults;
		/*int iFilesFound = */SE_BuildFileList( sSE_STRINGS_DIR, strResults );

		LPCSTR p;
		while ( (p=SE_GetFoundFile (strResults)) != NULL && !psErrorMessage )
		{
			LPCSTR psThisLang = TheStringPackage.ExtractLanguageFromPath( p );

			if ( !stricmp( psLanguage, psThisLang ) )
			{
				psErrorMessage = SE_Load( p, bLoadDebug );
			}
		}
	}

	return psErrorMessage;
}
