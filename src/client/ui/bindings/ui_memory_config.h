#ifndef UI_UI_MEMORY_CONFIG_H
#define UI_UI_MEMORY_CONFIG_H

#include "client/menu/ui_menu_types.h"

#include <stdint.h>

enum {
    UI_MEMORY_POOL_PE32_CAPACITY = 1024 * 1024,
    UI_STRING_POOL_CAPACITY = 384 * 1024
};

enum { UI_MEMORY_POOL_CAPACITY = UI_MEMORY_POOL_PE32_CAPACITY };

extern unsigned char memoryPool[UI_MEMORY_POOL_CAPACITY];
extern stringDef_t *strHandle[UI_STRING_HASH_SIZE];
extern char strPool[UI_STRING_POOL_CAPACITY];
extern int32_t allocPoint;
extern qboolean outOfMemory;
extern int32_t strPoolIndex;
extern int32_t strHandleCount;
extern const char *emptyStr;

void Controls_GetConfig(void);

#define UI_STRING_REFRESH_BINDINGS() Controls_GetConfig()

#endif
