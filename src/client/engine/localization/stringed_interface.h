#ifndef STRINGED_INTERFACE_H
#define STRINGED_INTERFACE_H

/* Filesystem services the string package calls (stringed_interface.cpp). */

#pragma warning(disable : 4786)
#include <string>

unsigned char *SE_LoadFileData(const char *psFileName, int *piLoadedFileLength = NULL);
void SE_FreeFileDataAfterLoad(unsigned char *psLoadedFile);
int SE_BuildFileList(const char *psStartDir, std::string &strResults);

#endif
