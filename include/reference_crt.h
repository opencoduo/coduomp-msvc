#ifndef REFERENCE_CRT_H
#define REFERENCE_CRT_H

#include <ctype.h>
#include <float.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* NOT_FROM_ORIGINAL_SOURCE: temporary source spellings for compound operations
 * inherited from the seed. Their callers still require binary comparison.
 * The period CRT owns parsing, formatting, sorting, math and random state. */
#define coduo_crt_scan_float(text, out) sscanf((text), "%f", (out))
#define coduo_crt_scan_vec3(text, out) sscanf((text), "%f %f %f", (out), (out) + 1, (out) + 2)
#define coduo_crt_scan_int(text, out) sscanf((text), "%d", (out))
#define coduo_crt_randf() ((float)rand() / 32768.0f)
#define coduo_crt_rand_unit() ((double)rand() / 32768.0)
#define coduo_server_rand_unit() ((double)rand() / 32768.0)
#define coduo_crt_rand_signed_unit() ((double)rand() / 32768.0 * 2.0 - 1.0)
#define coduo_server_rand_signed_unit() ((double)rand() / 32768.0 * 2.0 - 1.0)
#define coduo_crt_randrange(minimum, maximum) ((minimum) + rand() % ((maximum) - (minimum)))
#define coduo_server_randrange(minimum, maximum) ((minimum) + rand() % ((maximum) - (minimum)))

#endif
