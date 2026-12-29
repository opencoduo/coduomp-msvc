#include "client/cgame/client_recovered.h"

/*
 * CG_ConsolidateHudElemText (0x30029b70) — expand the first "%s" in a HUD
 * element label with its text: copy the label up to "%s", then the text, then
 * the rest of the label into `out` (at most maxlen - 1 characters plus NUL).
 * The combined string becomes the element text, its width the sum of both
 * widths, and the label is cleared. Under LTCG the item arrives in EDI and
 * maxlen in EDX. Caller: CG_GetHudElemInfo.
 */
void CG_ConsolidateHudElemText(cgAlignedDrawItem *self, int maxlen, char *out)
{
    int len;
    int i;
    int j;

    len = 0;
    i = 0;
    while (len < maxlen - 1 && self->label[i]) {
        if (self->label[i] == '%' && self->label[i + 1] == 's') {
            i += 2;
            break;
        }
        out[len++] = self->label[i++];
    }
    j = 0;
    while (len < maxlen - 1 && self->text[j]) {
        out[len++] = self->text[j++];
    }
    while (len < maxlen - 1 && self->label[i]) {
        out[len++] = self->label[i++];
    }
    out[len] = 0;
    self->textWidth += self->labelWidth;
    self->text = out;
    self->label = "";
    self->labelWidth = 0;
}
