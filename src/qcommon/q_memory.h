#ifndef QCOMMON_Q_MEMORY_H
#define QCOMMON_Q_MEMORY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void Com_Memcpy(void *dest, const void *src, const size_t count);
void Com_Memset(void *dest, const int val, const size_t count);

typedef enum {
    PRE_READ,
    PRE_WRITE,
    PRE_READ_WRITE
} e_prefetch;

int Com_Memcmp(const void *src0, const void *src1, const unsigned int count);
void Com_Prefetch(const void *s, const unsigned int bytes, e_prefetch type);
char *CopyStringInternal(const char *string);
void *Z_MallocInternal(size_t size);
void Z_FreeInternal(void *memory);

#ifdef __cplusplus
}
#endif

#endif
