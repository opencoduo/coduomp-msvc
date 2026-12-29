// Source: uo_cgame_mp_x86.dll 0x30039d80..0x30039f0b
//
// CG_FindVoiceChatFileIndex — resolve a voice-chat command file to its table index.
//
// Behavior: open the file named `fileName` (CG_FS_FOPEN_FILE, mode FS_READ). If the
// returned file handle is 0 (not found), print "voice chat file not found: %s\n" and
// return -1. If the byte length is >= 0x4000 (would overflow the 0x4000-byte read
// buffer), print "^1voice chat file too large: %s is %i, max allowed is %i", close
// the handle, and return -1. Otherwise read up to 0x4000 bytes into a stack buffer,
// NUL-terminate at [length], close the handle, then tokenize the first token with
// Com_Parse (honoring com_parseSession's one-token pushback). If the token is
// NULL/empty, return -1. Finally, walk the eight cg_voiceChatTables[] blocks and
// return the index of the first block whose leading name case-insensitively matches
// the token (Q_stricmpn with the 99999 == Q_stricmp limit); return -1 on no match.
//
// There is no weapon-position/weapon-movement math anywhere in
// the body — it is va/Q_stricmpn/Com_Parse string work over the mp/*_chat.voice
// tables. Named CG_FindVoiceChatFileIndex from that proven role.
// Not a game call; the C frame
//               (a 0x4000 buffer + locals) is the portable equivalent.
//   0x3004e8a0  va(format, ...)            — already reconstructed.
//   0x3004d6b0  Com_ParseExt(char **data_p, qboolean allowLineBreaks) — the Com script
//               tokenizer core; already reconstructed.
//   0x3004e620  Q_stricmpn(s1, s2, limit)  — case-insensitive length-limited compare;
//               limit 0x1869f (99999) is the canonical Q_stricmp idiom.
//   0x30061639  __security_check_cookie (/GS) — validates the frame cookie loaded
//               from [0x30081650]; handled by the C frame, not re-expressed.
//   *0x30085e9c cgame_syscall — the cgame VM trap vector (FS_FOPEN_FILE/READ/
//               FCLOSE_FILE and CG_PRINT here).
//
// ABI: `fileName` arrives in ECX (fastcall-ish register parameter; the entry
// `MOV EDI,ECX` at 0x30039d9f forwards it to the file-open call with no stack arg).
// ESI/EDI/EBP are the callee-saved registers. Expressed here as plain C. Returns -1
// on any failure and the matched table index (0..7) on success.

#include "../client_recovered.h"
#include "../globals.h"

#include <stddef.h>
#include <stdint.h>

#define MAX_VOICEFILESIZE 16384

int32_t CG_FindVoiceChatFileIndex(const char *fileName)
{
    int len, i;
    int f;
    char buf[MAX_VOICEFILESIZE];
    char *ptr;
    char *token;

    len = trap_FS_FOpenFile(fileName, &f, FS_READ);
    if (!f) {
        trap_Print(va("voice chat file not found: %s\n", fileName));
        return -1;
    }
    if (len >= MAX_VOICEFILESIZE) {
        trap_Print(va("^1voice chat file too large: %s is %i, max allowed is %i", fileName, len, MAX_VOICEFILESIZE));
        trap_FS_FCloseFile(f);
        return -1;
    }

    trap_FS_Read(buf, len, f);
    buf[len] = 0;
    trap_FS_FCloseFile(f);

    ptr = buf;
    token = Com_Parse(&ptr);
    if (!token || token[0] == 0) {
        return -1;
    }

    for (i = 0; i < CG_VOICE_CHAT_TABLE_COUNT; i++) {
        if (!Q_stricmp(token, cg_voiceChatTables[i].fileName)) {
            return i;
        }
    }
    return -1;
}
