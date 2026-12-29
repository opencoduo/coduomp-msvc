#include "q_shared.h"

#include "client/console.h"
#include "platform/crt_boundary.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

enum {
    FIELD_COMPLETION_MATCH_CAPACITY = 1024
};


/* The qcommon field completer is distinct from the client-console completion
 * implementation in client/command_completion.c. Its callbacks communicate
 * through this private state in the original executable. */
/* Quake 3 common.c file statics (region 1 of the common unit, name-hash order). */
static console_input_field_t *completionField; /* original 0x00969218 */
static const char *completionString;           /* original 0x00981e84 */
static int32_t matchCount;                     /* original 0x0098022c */
static char shortestMatch[FIELD_COMPLETION_MATCH_CAPACITY]; /* original 0x00980278 */

/* Source: CoDUOMP.exe 0x0043ca50..0x0043ca6a.
 * Evidence: repaired executable-gap boundary and direct stores.
 * Name and field type: exact same-module Mac symbol Field_Clear. The original
 * clears the text but deliberately leaves pixel/font presentation fields
 * unchanged. */
void Field_Clear(console_input_field_t *field)
{
    memset(field->buffer, 0, sizeof(field->buffer));
    field->cursor = 0;
    field->scroll = 0;
    field->widthInChars = CON_INPUT_BUFFER_SIZE;
}

/* Source: CoDUOMP.exe 0x0043ca70..0x0043cafd.
 * Evidence: repaired executable-gap boundary and the callback addresses in
 * Field_CompleteCommand. Provisional source name distinguishes this private
 * qcommon callback from the client-console callback with the same likely
 * original static name. */
static void Field_FindMatches(const char *candidate)
{
    const int32_t prefixLength =
        (int32_t)strlen(completionString);
    int32_t index;

    if (Q_stricmpn(candidate, completionString, prefixLength) != 0) {
        return;
    }

    ++matchCount;
    if (matchCount == 1) {
        strncpy(shortestMatch, candidate,
                FIELD_COMPLETION_MATCH_CAPACITY - 1);
        shortestMatch[
            FIELD_COMPLETION_MATCH_CAPACITY - 1] = '\0';
        return;
    }

    for (index = 0; candidate[index]; index++) {
        if (tolower(shortestMatch[index]) != tolower(candidate[index]))
            shortestMatch[index] = 0;
    }
}

/* Source: CoDUOMP.exe 0x0043cb00..0x0043cb35.
 * Evidence: repaired executable-gap boundary and the two completion-list
 * callback sites. */
static void Field_PrintMatches(const char *candidate)
{
    const int32_t prefixLength =
        (int32_t)strlen(shortestMatch);

    if (Q_stricmpn(candidate, shortestMatch, prefixLength) == 0) {
        Com_Printf("    %s\n", candidate);
    }
}

/* Source: CoDUOMP.exe 0x0043cb40..0x0043cd17.
 * Provisional source name by role. Q_strcat is expanded at each append site
 * in the optimized Windows body. */
static void Field_ConcatArgs(void)
{
    int32_t i;
    const char *arg;

    for (i = 1; i < Cmd_Argc(); i++) {
        Q_strcat(completionField->buffer, sizeof(completionField->buffer), " ");
        arg = Cmd_Argv(i);
        while (*arg) {
            if (*arg == ' ') {
                Q_strcat(completionField->buffer, sizeof(completionField->buffer), "\"");
                break;
            }
            arg++;
        }
        Q_strcat(completionField->buffer, sizeof(completionField->buffer), Cmd_Argv(i));
        if (*arg == ' ') {
            Q_strcat(completionField->buffer, sizeof(completionField->buffer), "\"");
        }
    }
}

/* Source: CoDUOMP.exe 0x0043cd20..0x0043cd65.
 * Provisional source name by role. */
static void Field_ConcatRemaining(const char *source,
                                  const char *separator)
{
    const char *const remaining = strstr(source, separator);

    if (remaining == NULL) {
        Field_ConcatArgs();
        return;
    }

    Q_strcat(completionField->buffer, CON_INPUT_BUFFER_SIZE,
             remaining + strlen(separator));
}

/* Source: CoDUOMP.exe 0x0043cd70..0x0043cf4e.
 * Evidence: repaired executable-gap boundary, the qcommon completion globals,
 * and the typed field accesses at +0x00 and +0x1c. Source role follows the
 * established qcommon Field_CompleteCommand interface; this Windows build has
 * no same-module Mac traceback symbol for the function. */
void Field_CompleteCommand(console_input_field_t *field)
{
    console_input_field_t temp;

    completionField = field;

    /* Only the first token is used for completion. */
    Cmd_TokenizeString(completionField->buffer);

    completionString = Cmd_Argv(0);
    if (completionString[0] == '\\' || completionString[0] == '/') {
        completionString++;
    }
    matchCount = 0;
    shortestMatch[0] = 0;

    if (strlen(completionString) == 0) {
        return;
    }

    Cmd_CommandCompletion(Field_FindMatches);
    Cvar_CommandCompletion(Field_FindMatches);

    if (matchCount == 0) {
        return;
    }

    Com_Memcpy(&temp, completionField, sizeof(temp));

    if (matchCount == 1) {
        Com_sprintf(completionField->buffer, sizeof(completionField->buffer), "\\%s", shortestMatch);
        if (Cmd_Argc() == 1) {
            Q_strcat(completionField->buffer, sizeof(completionField->buffer), " ");
        } else {
            Field_ConcatRemaining(temp.buffer, completionString);
        }
        completionField->cursor = strlen(completionField->buffer);
        return;
    }

    /* Multiple matches: complete to the shortest. */
    Com_sprintf(completionField->buffer, sizeof(completionField->buffer), "\\%s", shortestMatch);
    completionField->cursor = strlen(completionField->buffer);
    Field_ConcatRemaining(temp.buffer, completionString);

    Com_Printf("]%s\n", completionField->buffer);

    /* Run through again, printing matches. */
    Cmd_CommandCompletion(Field_PrintMatches);
    Cvar_CommandCompletion(Field_PrintMatches);
}
