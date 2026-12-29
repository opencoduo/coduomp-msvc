#include "q_string.h"

#include <stdint.h>
#include <stdio.h>

/*
 * Complete localized-float helper pair:
 *
 *                                  decimal delimiter     formatter
 * CoDUOMP.exe                      0x00450830            0x00450860
 * uo_cgame_mp_x86.dll             0x3004f620            0x3004f650
 * uo_ui_mp_x86.dll                0x40007650            0x40007680
 * uo_game_mp_x86.dll              0x20058e40            0x20058e70
 * coduo_lnxded                     0x08087d42            0x08087d4c
 * game.mp.uo.i386.so              RVA 0x000949d7        RVA 0x000949e1
 *
 * The four Windows bodies are instruction-identical apart from relocations:
 * French, German, Italian, Spanish, Russian, and Polish use a comma. Both
 * Linux bodies ignore the language argument and always use a period. This is
 * therefore a genuine build-mode distinction, not compiler shaping.
 *
 * Legacy MSVC _snprintf receives bufferSize - 1 and can fill that complete
 * count without terminating; the following explicit store terminates at
 * bufferSize - 1. C99 snprintf reserves one character of its count for NUL.
 * Passing bufferSize to C99 preserves that output-capacity convention when
 * both formatters produce the same character sequence. Conversion, locale,
 * and formatting-error behavior remain provider-specific. The Windows path
 * limits positive precision to 512 before conversion. Linux keeps its
 * literal size-minus-one call.
 * The seed's Windows implementation supplied the legacy conversion and counted
 * output itself, including its two rounding stages and one-byte locale radix.
 * This reference uses the period CRT implementation at Win32 RVA 0x5a60d.
 */

char Q_GetDecimalDelimiter(language_t language)
{
    if (language == LANGUAGE_FRENCH || language == LANGUAGE_GERMAN ||
        language == LANGUAGE_ITALIAN || language == LANGUAGE_SPANISH ||
        language == LANGUAGE_RUSSIAN || language == LANGUAGE_POLISH) {
        return ',';
    }
    return '.';
}

void Q_LocalizedFloatToString(float value, char *buffer, uint32_t bufferSize,
                              int32_t precision, language_t language)
{
    char delimiter;

    _snprintf(buffer, bufferSize - 1u, "%.*f", precision, (double)value);
    buffer[bufferSize - 1u] = '\0';

    delimiter = Q_GetDecimalDelimiter(language);
    if (delimiter == '.') {
        return;
    }
    {
        uint32_t index = 0;
        for (; index < bufferSize; ++index) {
            if (buffer[index] == '.') {
                buffer[index] = delimiter;
                return;
            }
        }
    }
}
