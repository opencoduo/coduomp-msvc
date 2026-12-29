#include "filesystem.h"

/*
 * Complete streamed-file operation cluster shared by both engine targets.
 * The original bodies differ only in compiler calling convention:
 *
 *   CoDUOMP.exe     Sys_InitStreamThread     0x00468eb0
 *                   Sys_ShutdownStreamThread 0x00468ec0
 *                   Sys_BeginStreamedFile    0x00468ed0
 *                   Sys_EndStreamedFile      0x00468ee0
 *                   Sys_StreamedRead         0x00468ef0
 *                   Sys_StreamSeek           0x00468f10
 *   coduo_lnxded    Sys_BeginStreamedFile 0x080c9349
 *                   Sys_EndStreamedFile   0x080c934e
 *                   Sys_StreamedRead      0x080c9353
 *                   Sys_StreamSeek        0x080c9378
 *
 * Begin/end are empty platform hooks in both binaries. Read multiplies the
 * two signed dword extents and forwards the wrapped dword byte count to
 * FS_Read; seek forwards its three dword arguments unchanged to FS_Seek.
 */

/* Four retained one-instruction bodies precede Sys_StreamedRead in retail,
 * as in Quake 3's unthreaded win_main.c; the Mac build keeps Begin/End next
 * to Sys_StreamedRead. The two RET bodies at 0x00468f30/0x00468f40 after
 * Sys_StreamSeek remain unidentified. */
void Sys_InitStreamThread(void)
{
}

void Sys_ShutdownStreamThread(void)
{
}

void Sys_BeginStreamedFile(int32_t handle, int32_t readAhead)
{
    (void)handle;
    (void)readAhead;
}

void Sys_EndStreamedFile(int32_t handle)
{
    (void)handle;
}

int32_t Sys_StreamedRead(void *buffer, int32_t size, int32_t count,
                         int32_t handle)
{
    return FS_Read(buffer, size * count, handle);
}

/* NOT_FROM_ORIGINAL_SOURCE scaffolding: retail's uncalled Sys_StreamSeek takes handle in
 * EDX and offset in ECX but keeps origin on the stack (0x00468f10). c2's
 * LTCG entry conversion leaves an aggregate parameter on the stack (mini
 * LTCG links: a one-member struct or union), while every scalar origin type
 * and body form converts it to EAX. The dword is the same. */
void Sys_StreamSeek(int32_t handle, int32_t offset, coduo_stream_origin_t origin)
{
    (void)FS_Seek(handle, offset, origin.origin);
}

/* Source: CoDUOMP.exe 0x00468f20..0x00468f23 (OR EAX,-1; RET). An
 * unreferenced leaf returning -1, with no direct code/data xrefs and no named
 * Mac counterpart; its source identity remains unresolved. */
int FUN_00468f20(void)
{
    return -1;
}

/* Source: CoDUOMP.exe 0x00468f30. This unreferenced compiler leaf consists
 * only of RET. It has no direct code/data xrefs and no named Mac counterpart,
 * so its source identity remains honestly unresolved. */
void FUN_00468f30(void)
{
}

/* Source: CoDUOMP.exe 0x00468f40. Unreferenced RET leaf; identity
 * unresolved as for FUN_00468f30. */
void FUN_00468f40(void)
{
}
