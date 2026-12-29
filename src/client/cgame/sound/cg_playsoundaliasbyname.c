// Source: uo_cgame_mp_x86.dll 0x3002ca80..0x3002cb40
//
// CG_PlaySoundAliasByName — choose and play a sound alias by name.
//
// Custom register ABI (proven from the machine code, not cdecl):
//   ECX = soundPosition       -> forwarded to the 0xc4 and 0xc6 traps
//   EAX = aliasName           -> forwarded to the 0xc4 alias-selection trap
//   [ESP+0x1c] = entityNum    -> the single caller-pushed stack argument
// Returns the sound duration in milliseconds. The two syscall wrappers clean their own
// pushed args; the function itself uses a plain RET (caller owns entityNum), so this
// is not a RET-imm callee-cleanup ABI — the sole caller (CG_LocalSound) balances it.
//
// Machine-code trace:
//   3002ca80 SUB ESP,0x10 / PUSH ESI / PUSH EDI          ; 0x10 locals, save regs
//   3002ca85 MOV EDI,ECX                                 ; EDI = channelObj
//   3002ca87 PUSH EDI / PUSH EAX / PUSH 0xc4 / CALL      ; cgame_syscall(0xc4,name,chan)
//   3002ca94 MOV ESI,EAX / ADD ESP,0xc                   ; ESI = snd_alias_t pointer
//   3002ca99 TEST ESI,ESI / JNZ                          ; if !alias -> return EAX(0)
//   3002caa3 MOV ECX,[ESP+0x1c]                          ; ECX = entityNum
//   3002caa7 PUSH 0 / PUSH EDI / PUSH ECX / PUSH ESI /
//            PUSH 0xc6 / CALL                            ; cgame_syscall(0xc6,handle,
//                                                        ;   entityNum,chan,0)
//   3002cab7 MOV EDI,EAX / ADD ESP,0x14                  ; EDI = durationMs
//   3002cabc TEST EDI,EDI / JZ 0x3002cb38                ; if !duration -> return EDI(0)
//   3002cac0 MOV EAX,[ESI+0x8] / TEST EAX / JZ 0x3002cb38; if !alias->subtitle skip
//   3002cac7 FLD [0x3052ffa8] / FMUL [0x3007be88(1000)] /
//            FSTP [ESP+0x8]                              ; f = cg_subtitleMinTime.value*1000
//   3002cad7 FLD [0x3007be50(2^-30)] / FSTP [ESP+0x10]   ; rounding-bias double eps
//   3002cae1 FLD [ESP+0x8] / FADD [ESP+0x10] /
//            FISTP [ESP+0xc]                             ; v = (int)(f + eps)
//   3002caed CMP [ESP+0xc],EDI / JLE 0x3002cb1f          ; signed: if v<=started -> EAX=started
//   3002caf3 (else recompute the same v into EAX)        ; EAX = max(v, started)
//   3002cb21 MOV EDX,[0x3048c5cc] / PUSH EDX / PUSH EAX /
//            MOV EAX,[ESI+0x8] / PUSH EAX / PUSH 5 / CALL ; cgame_syscall(5,subtitle,
//                                                        ;   clamped, cg_subtitleWidth.integer)
//   3002cb35 ADD ESP,0x10
//   3002cb38 MOV EAX,EDI / POP EDI / POP ESI /
//            ADD ESP,0x10 / RET                          ; return durationMs

#include "../client_recovered.h"
#include "../globals.h"

#define CG_SUBTITLE_MS_PER_SECOND 1000.0f

/* 3002caed..3002cb1f: the max() macro shape evaluates the rounded minimum
 * time twice; retail repeats the inlined Script_RoundToNearestInt only on
 * the winning path. */
#define CG_SUBTITLE_MAX(a, b) (((a) > (b)) ? (a) : (b))

int CG_PlaySoundAliasByName(int32_t entityNum, const void *soundPosition,
                            const char *aliasName)
{
    snd_alias_t *alias;
    int durationMs;

    alias = trap_Com_PickSoundAlias(aliasName, (const float *)soundPosition);
    if (!alias) {
        return 0;
    }

    /* Mac MSS_PlaySoundAlias and its sample/stream callees prove that the
     * result is playback duration in milliseconds. */
    durationMs = trap_MSS_PlaySoundAlias(alias, entityNum, soundPosition, 0);
    if (durationMs && alias->subtitle) {
        trap_Subtitle(alias->subtitle, CG_SUBTITLE_MAX(Script_RoundToNearestInt(cg_subtitleMinTime.value * CG_SUBTITLE_MS_PER_SECOND), durationMs), cg_subtitleWidth.integer);
    }
    return durationMs;
}
