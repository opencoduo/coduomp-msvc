// Source: uo_cgame_mp_x86.dll 0x3003ab70..0x3003abf3
//
// CG_LocalSound — the "cg_localSound"/"localsound"-style console command handler
// that plays a numbered local (non-positional) sound.
//
// A same-module PPC row (cgame_mp.dll!CG_LocalSound) corroborates the symbol.

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_LocalSound(void)
{
    /* PUSH 0xc / CALL *cgame_syscall / ADD ESP,4 ; CMP EAX,2 / JZ 0x3003ab8f */
    int argc = trap_Argc();
    int soundIndex;
    const char *soundName;
    if (argc != 2) {
        /* PUSH EAX (argc) / PUSH fmt / CALL CG_Printf / ADD ESP,8 / RET */
        CG_Printf("ERROR: CG_LocalSound called with %i args (should be 2)\n",
                         argc);
        return;
    }

    /* PUSH 0x400 / PUSH buf / PUSH 1 / PUSH 0xd / CALL *cgame_syscall :
     * trap_Argv(1, g_textScratchBuffer, 1024) */

    /* PUSH buf / CALL Q_atoi (0x3005b6ce) ; ADD ESP,0x14 cleans the four
     * trap_Argv args plus this one. EAX = parsed sound index. */
    soundIndex = coduo_crt_atoi(CG_Argv(1));

    /* TEST EAX,EAX / JLE 0x3003abdf ; CMP EAX,0x100 / JG 0x3003abdf
     * (signed: reject index <= 0 or > 256) */
    if (soundIndex <= 0 || soundIndex > CS_SOUNDS_COUNT) {
        /* PUSH 0x100 / PUSH EAX (soundIndex) / PUSH fmt / CALL CG_Printf
         * / ADD ESP,0xc / RET  (cdecl: fmt, soundIndex, 256) */
        CG_Printf(
            "ERROR: CG_LocalSound called with index %i (should be in range[1,%i])\n",
            soundIndex, CS_SOUNDS_COUNT);
        return;
    }

    /* ADD EAX,0x295 ; PUSH EAX ; CALL CG_ConfigString (0x3002c990)
     * -> config string for CS_SOUNDS + soundIndex (the config-string-index push
     *    is cleaned together with the clientNum push by the trailing ADD ESP,8). */
    soundName = CG_ConfigString(CS_SOUNDS + soundIndex);

    /* MOV EDX,[cg.snap] ; LEA ECX,[EDX+0x20] ; MOV EDX,[EDX+0xe0] ; PUSH EDX
     * ; CALL CG_PlaySoundAliasByName (0x3002ca80) ; ADD ESP,8 ; RET
     * ECX(this) = &cg.snap->ps.psOrigin, EAX = soundName, stack = clientNum. */
    CG_PlayClientSoundAliasByName(soundName);
}
