#ifndef Q_MEMORY_C_DECLS
#define Q_MEMORY_C_DECLS
#include "q_memory.h"
#include "q_shared_types.h"

#include <stdlib.h>
#include <string.h>

void Sys_OutOfMemory(void);
#endif /* Q_MEMORY_C_DECLS */

#if !defined(Q_MEMORY_C_PIECE) || Q_MEMORY_C_PIECE == 1
/*
 * Complete common heap/string-copy and memory-operation boundary:
 *
 *                              Windows client       Linux dedicated
 * Z_FreeInternal               0x00435520           0x0806bb25
 * Z_MallocInternal             0x00435530           0x0806bb38
 * CopyStringInternal           0x00435560           0x0806bb76
 * Com_Memcpy                   0x00436170           0x080c835c
 * Com_Memset                   0x004362a0           0x080c837d
 *
 * The supporting Mac client exports the same five canonical names. Windows
 * expands the copy/fill operations and duplicates the allocation/clear
 * sequence inside CopyStringInternal; Linux retains libc calls and calls
 * Z_MallocInternal from CopyStringInternal. The resulting ownership, zeroing,
 * byte-copy, and failure contracts agree. The platform-specific
 * Sys_OutOfMemory body remains in each engine.
 */

void Z_FreeInternal(void *memory)
{
    free(memory);
}

void *Z_MallocInternal(size_t size)
{
    void *const memory = malloc(size);

    if (memory == NULL) {
        Sys_OutOfMemory();
    }
    Com_Memset(memory, 0, size);
    return memory;
}

char *CopyStringInternal(const char *string)
{
    char *const copy = Z_MallocInternal(strlen(string) + 1);

    strcpy(copy, string);
    return copy;
}
#endif

#if !defined(Q_MEMORY_C_PIECE) || Q_MEMORY_C_PIECE == 2
/* Quake III id386 forms (CoDUOMP.exe 0x004360e0, 0x00436170, 0x004362a0).
 * Com_Memcpy carries Com_Prefetch's read prefetch inline. */
void _copyDWord(unsigned int *dest, const unsigned int constant,
                const unsigned int count)
{
    __asm
    {
            mov     edx,dest
            mov     eax,constant
            mov     ecx,count
            and     ecx,~7
            jz      padding
            sub     ecx,8
            jmp     loopu
            align   16
loopu:
            test    [edx+ecx*4 + 28],ebx
            mov     [edx+ecx*4],eax
            mov     [edx+ecx*4 + 4],eax
            mov     [edx+ecx*4 + 8],eax
            mov     [edx+ecx*4 + 12],eax
            mov     [edx+ecx*4 + 16],eax
            mov     [edx+ecx*4 + 20],eax
            mov     [edx+ecx*4 + 24],eax
            mov     [edx+ecx*4 + 28],eax
            sub     ecx,8
            jge     loopu
padding:    mov     ecx,count
            mov     ebx,ecx
            and     ecx,7
            jz      outta
            and     ebx,~7
            lea     edx,[edx+ebx*4]
            test    [edx],eax
            cmp     ecx,4
            jl      skip4
            mov     [edx],eax
            mov     [edx+4],eax
            mov     [edx+8],eax
            mov     [edx+12],eax
            add     edx,16
            sub     ecx,4
skip4:      cmp     ecx,2
            jl      skip2
            mov     [edx],eax
            mov     [edx+4],eax
            add     edx,8
            sub     ecx,2
skip2:      cmp     ecx,1
            jl      outta
            mov     [edx],eax
outta:
    }
}

void Com_Memcpy(void *dest, const void *src, const size_t count)
{
    __asm
    {
            mov     ebx,src
            mov     ecx,count
            cmp     ecx,4096
            jle     skipClamp
            mov     ecx,4096
skipClamp:
            add     ecx,0x1f
            shr     ecx,5
            jz      skip
            jmp     loopie
            align   16
loopie:     test    byte ptr [ebx],al
            add     ebx,32
            dec     ecx
            jnz     loopie
skip:
    }

    __asm
    {
        push    edi
        push    esi
        mov     ecx,count
        cmp     ecx,0
        je      outta
        mov     edx,dest
        mov     ebx,src
        cmp     ecx,32
        jl      padding

        mov     edi,ecx
        and     edi,~31
        sub     edi,32

        align 16
loopMisAligned:
        mov     eax,[ebx + edi + 0 + 0*8]
        mov     esi,[ebx + edi + 4 + 0*8]
        mov     [edx+edi+0 + 0*8],eax
        mov     [edx+edi+4 + 0*8],esi
        mov     eax,[ebx + edi + 0 + 1*8]
        mov     esi,[ebx + edi + 4 + 1*8]
        mov     [edx+edi+0 + 1*8],eax
        mov     [edx+edi+4 + 1*8],esi
        mov     eax,[ebx + edi + 0 + 2*8]
        mov     esi,[ebx + edi + 4 + 2*8]
        mov     [edx+edi+0 + 2*8],eax
        mov     [edx+edi+4 + 2*8],esi
        mov     eax,[ebx + edi + 0 + 3*8]
        mov     esi,[ebx + edi + 4 + 3*8]
        mov     [edx+edi+0 + 3*8],eax
        mov     [edx+edi+4 + 3*8],esi
        sub     edi,32
        jge     loopMisAligned

        mov     edi,ecx
        and     edi,~31
        add     ebx,edi
        add     edx,edi
        and     ecx,31
        jz      outta

padding:
        cmp     ecx,16
        jl      skip16
        mov     eax,dword ptr [ebx]
        mov     dword ptr [edx],eax
        mov     eax,dword ptr [ebx+4]
        mov     dword ptr [edx+4],eax
        mov     eax,dword ptr [ebx+8]
        mov     dword ptr [edx+8],eax
        mov     eax,dword ptr [ebx+12]
        mov     dword ptr [edx+12],eax
        sub     ecx,16
        add     ebx,16
        add     edx,16
skip16:
        cmp     ecx,8
        jl      skip8
        mov     eax,dword ptr [ebx]
        mov     dword ptr [edx],eax
        mov     eax,dword ptr [ebx+4]
        sub     ecx,8
        mov     dword ptr [edx+4],eax
        add     ebx,8
        add     edx,8
skip8:
        cmp     ecx,4
        jl      skip4
        mov     eax,dword ptr [ebx]
        add     ebx,4
        sub     ecx,4
        mov     dword ptr [edx],eax
        add     edx,4
skip4:
        cmp     ecx,2
        jl      skip2
        mov     ax,word ptr [ebx]
        cmp     ecx,3
        mov     word ptr [edx],ax
        jl      outta
        mov     al,byte ptr [ebx+2]
        mov     byte ptr [edx+2],al
        jmp     outta
skip2:
        cmp     ecx,1
        jl      outta
        mov     al,byte ptr [ebx]
        mov     byte ptr [edx],al
outta:
        pop     esi
        pop     edi
    }
}

void Com_Memset(void *dest, const int val, const size_t count)
{
    unsigned int fillval;

    if (count < 8) {
        __asm
        {
            mov     edx,dest
            mov     eax,val
            mov     ah,al
            mov     ebx,eax
            and     ebx,0xffff
            shl     eax,16
            add     eax,ebx
            mov     ecx,count
            cmp     ecx,4
            jl      skip4
            mov     [edx],eax
            add     edx,4
            sub     ecx,4
    skip4:  cmp     ecx,2
            jl      skip2
            mov     word ptr [edx],ax
            add     edx,2
            sub     ecx,2
    skip2:  cmp     ecx,0
            je      skip1
            mov     byte ptr [edx],al
    skip1:
        }
        return;
    }

    fillval = val;

    fillval = fillval | (fillval << 8);
    fillval = fillval | (fillval << 16);

    _copyDWord((unsigned int *)dest, fillval, count / 4);

    __asm
    {
        mov     ecx,count
        mov     eax,ecx
        and     ecx,3
        jz      skipA
        and     eax,~3
        mov     ebx,dest
        add     ebx,eax
        mov     eax,fillval
        cmp     ecx,2
        jl      skipB
        mov     word ptr [ebx],ax
        cmp     ecx,2
        je      skipA
        mov     byte ptr [ebx+2],al
        jmp     skipA
skipB:
        cmp     ecx,0
        je      skipA
        mov     byte ptr [ebx],al
skipA:
    }
}

/* CoDUOMP.exe 0x00436350. Retail steps the dword index by four while it is
 * below count / 16, so only the first quarter of the 16-byte blocks is
 * compared before the byte tail (0x00436398..0x004363a3). */
qboolean Com_Memcmp(const void *src0, const void *src1, const unsigned int count)
{
    unsigned int i;

    if (count >= 16) {
        unsigned int *dw = (unsigned int *)src0;
        unsigned int *sw = (unsigned int *)src1;
        unsigned int nm2 = count / 16;

        for (i = 0; i < nm2; i += 4) {
            unsigned int tmp = (dw[i] - sw[i]) | (dw[i + 1] - sw[i + 1]) | (dw[i + 2] - sw[i + 2]) | (dw[i + 3] - sw[i + 3]);
            if (tmp) {
                return qfalse;
            }
        }
    }
    if (count & 15) {
        unsigned char *d = (unsigned char *)src0;
        unsigned char *s = (unsigned char *)src1;

        for (i = count & 0xfffffff0; i < count; i++) {
            if (d[i] != s[i]) {
                return qfalse;
            }
        }
    }

    return qtrue;
}

/* CoDUOMP.exe 0x004363f0: Quake III's id386 cache-line touch. */
void Com_Prefetch(const void *s, const unsigned int bytes, e_prefetch type)
{
    switch (type) {
    case PRE_WRITE:
        break;
    case PRE_READ:
    case PRE_READ_WRITE:
        __asm
        {
            mov     ebx,s
            mov     ecx,bytes
            cmp     ecx,4096
            jle     skipClamp
            mov     ecx,4096
skipClamp:
            add     ecx,0x1f
            shr     ecx,5
            jz      skip
            jmp     loopie
            align   16
loopie:     test    byte ptr [ebx],al
            add     ebx,32
            dec     ecx
            jnz     loopie
skip:
        }
        break;
    }
}
#endif
