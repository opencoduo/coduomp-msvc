/* String_Init: retail cgame ui_shared (split from ui_memory.c). */
#include "ui_memory.h"

#include "ui_memory_config.h"
#include "ui_menu_globals.h"
#include "ui_parse.h"
#include "ui_runtime.h"

#include "reference_client_crt.h"

#include <stdint.h>
#include <string.h>

void Item_SetupKeywordHash(void);
void Menu_SetupKeywordHash(void);

void String_Init(void)
{
    int32_t index;

    for (index = 0; index < UI_STRING_HASH_SIZE; ++index) {
        strHandle[index] = NULL;
    }
    strHandleCount = 0;
    strPoolIndex = 0;
    menuCount = 0;
    openMenuCount = 0;
    UI_InitMemory();
    Item_SetupKeywordHash();
    Menu_SetupKeywordHash();
    if (DC != NULL && DC->getBindingBuf != NULL) {
        UI_STRING_REFRESH_BINDINGS();
    }
}
