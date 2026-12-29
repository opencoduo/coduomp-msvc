#include "bg_animation.h"
#include "bg_animation_services.h"
#include "qcommon/com_parse.h"
#include "com_parse_error_binding.h"

#include <stdarg.h>
#include <stdio.h>

/*
 * Complete animation-parser diagnostic shared by the cgame and game modules:
 *
 *   uo_cgame_mp_x86.dll        0x30001200
 *   uo_game_mp_x86.dll         0x20001200
 *   game.mp.uo.i386.so         RVA 0x00019a9c
 *
 * All three original bodies format through unbounded vsprintf into a
 * 1024-byte local,
 * test the same bgPlayerAnimScriptPath pointer, and append the current parse
 * line plus one when a source is active.  Windows cgame reads that line field
 * directly while the Linux game calls Com_GetCurrentParseLine; the accessor
 * returns that exact field. The Windows game calls Com_Error, which formats
 * again and forwards through G_Error. Its unused error-code argument is
 * removed by LTCG; the one-format-argument call does not identify G_Error.
 */
void BG_AnimParseError(const char *format, ...)
{
    char message[MAX_STRING_CHARS];
    va_list arguments;

    va_start(arguments, format);
    vsprintf(message, format, arguments);
    va_end(arguments);

    if (bgPlayerAnimScriptPath != NULL) {
        Com_Error(ERR_DROP, "\x15" "%s: (%s, line %i)", message,
                bgPlayerAnimScriptPath, Com_GetCurrentParseLine() + 1);
    } else {
        Com_Error(ERR_DROP, "\x15" "%s", message);
    }
}
