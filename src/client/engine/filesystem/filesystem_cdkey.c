#include "filesystem_local.h"

#include "../client/cgame.h"
#include "../client/server_browser.h"
#include "qcommon/q_string.h"

#include <stdlib.h>
#include <string.h>

#include <windows.h>

enum {
    COM_CDKEY_PAYLOAD_BYTES =
        CL_CDKEY_PART_SIZE + CL_CDKEY_CHECKSUM_SIZE,
    COM_WINDOWS_CDKEY_RECORD_BYTES = COM_CDKEY_PAYLOAD_BYTES + 1
};

/* Original Win32 CD-key storage at 0x005c51cc. The primary CoD:UO key and an
 * optional fs_game-specific unique key share cl_cdkey. The checksum byte region
 * begins at 0x005c51f0: the primary checksum occupies offsets 0..3 and the
 * unique-mod checksum occupies offsets 4..7. Offset 4 is also where primary-key
 * paths write their terminating NUL, so this is one overlapping nine-byte
 * region rather than two independent C arrays. Retail places both in the common
 * unit's data, after com_soundalias's name tables. */
char cl_cdkey[CL_CDKEY_STRING_SIZE] =
    "                                "; /* original 0x005c51cc */
char cl_cdkeyChecksums[CL_CDKEY_CHECKSUM_STORAGE_SIZE] =
    {' ', ' ', ' ', ' '};

/* Source: CoDUOMP.exe 0x0043b020..0x0043b058.
 * Evidence: the exact 17-byte default literal at 0x00598738. The Windows-only
 * helper has no Mac traceback name; its role name describes the complete
 * body. It resets only the primary CoD:UO key and leaves the checksum bytes
 * untouched. Built with /GS (units.mk) for the registry bodies below. */
void Com_ResetCDKeyToDefault(void)
{
    strcpy(cl_cdkey, "                ");
}

/* Source: CoDUOMP.exe 0x0043b060..0x0043b1c4.
 * Exact same-module Mac symbol: Com_ReadCDKey. The Windows executable reads
 * the 21-byte REG_SZ value from HKLM. */
void Com_ReadCDKey(void)
{
    HKEY hkey;
    DWORD size;
    DWORD type;
    char buffer[COM_WINDOWS_CDKEY_RECORD_BYTES];

    if (RegOpenKeyA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Activision\\Call of Duty United Offensive", &hkey)) {
        Com_ResetCDKeyToDefault();
        return;
    }

    type = REG_SZ;
    size = sizeof(buffer);
    if (RegQueryValueExA(hkey, "key", NULL, &type, (BYTE *)buffer, &size)) {
        RegCloseKey(hkey);
        Com_ResetCDKeyToDefault();
        return;
    }
    RegCloseKey(hkey);

    if (size != sizeof(buffer)) {
        Com_ResetCDKeyToDefault();
        return;
    }

    memcpy(cl_cdkey, buffer, CL_CDKEY_PART_SIZE);
    cl_cdkey[CL_CDKEY_PART_SIZE] = 0;
    memcpy(cl_cdkeyChecksums, &buffer[CL_CDKEY_PART_SIZE], CL_CDKEY_CHECKSUM_SIZE);
    cl_cdkeyChecksums[CL_CDKEY_CHECKSUM_SIZE] = 0;

    if (!CL_CDKeyValidate(cl_cdkey, cl_cdkeyChecksums))
        Com_ResetCDKeyToDefault();
}

/* Source: CoDUOMP.exe 0x0043b1d0..0x0043b2b6.
 * Exact same-module Mac symbol: Com_WriteCDKey. Invalid keys are replaced by
 * the default without writing; valid keys are serialized as 16 key bytes,
 * four checksum bytes, and a final NUL. */
void Com_WriteCDKey(void)
{
    HKEY hkey;
    char buffer[COM_WINDOWS_CDKEY_RECORD_BYTES];

    if (!CL_CDKeyValidate(cl_cdkey, cl_cdkeyChecksums)) {
        Com_ResetCDKeyToDefault();
        return;
    }

    if (RegCreateKeyA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Activision\\Call of Duty United Offensive", &hkey))
        return;

    memcpy(buffer, cl_cdkey, CL_CDKEY_PART_SIZE);
    memcpy(&buffer[CL_CDKEY_PART_SIZE], cl_cdkeyChecksums, CL_CDKEY_CHECKSUM_SIZE);
    buffer[CL_CDKEY_PART_SIZE + CL_CDKEY_CHECKSUM_SIZE] = 0;
    RegSetValueExA(hkey, "key", 0, REG_SZ, (const BYTE *)buffer, sizeof(buffer));
    RegCloseKey(hkey);
}
