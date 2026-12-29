#ifndef CODUOMP_STRING_ED_API_H
#define CODUOMP_STRING_ED_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { SEH_LANGUAGE_COUNT = 14 };

void SEH_InitLanguage(void);
void SEH_UpdateLanguageInfo(void);
const char *SEH_GetLanguageName(int32_t languageIndex);

const char *SEH_StringEd_GetString(const char *key);
void SEH_Init_StringEd(void);
void SEH_Shutdown_StringEd(void);

#ifdef __cplusplus
}

/* String package entry points (stringed_ingame.cpp). C++ linkage in retail
 * (Mac SE_GetString__FPCci, SE_Init__Fv, SE_LoadLanguage__FPCci); only the
 * C++ localization units call them. */
const char *SE_GetString(const char *reference, int useDebug);
void SE_Init(void);
void SE_ShutDown(void);
void SE_NewLanguage(void);
int SE_GetNumLanguages(void);
const char *SE_LoadLanguage(const char *language, int loadDebug);
#endif

#endif
