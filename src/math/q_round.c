#include "q_math.h"


#include <limits.h>
#include <math.h>

/* Source: CoDUOMP.exe 0x00408e90..0x00408eb0.
 * Evidence: the exact qword at 0x005b9d00 is 2^-30. Retail copies that
 * binary64 bias to a stack double, then FLD/FADD/FISTP with no rounding-mode
 * change or range check: an inline-assembly body under the process
 * round-to-nearest policy. Name: exact Mac client symbol FastRound. */
#define FASTROUND_BIAS 9.31322574615478515625e-10

int32_t FastRound(float f)
{
    double bias = FASTROUND_BIAS;
    int32_t i;

    __asm {
        fld f
        fadd bias
        fistp i
    }
    return i;
}
