#include "renderer_api.h"

#include "gl_api.h"
#include "gl_state.h"

#include <stdint.h>

typedef enum pb_gl_query_e {
    PB_GL_QUERY_READ_PIXELS = 101,
    PB_GL_QUERY_VIDEO_WIDTH = 102,
    PB_GL_QUERY_VIDEO_HEIGHT = 103,
    PB_GL_QUERY_PIXEL_FORMAT = 104,
    PB_GL_QUERY_PIXEL_TYPE = 105
} pb_gl_query_t;

/* Source: CoDUOMP.exe 0x004c5510..0x004c5543.
 * The five-entry switch table is preserved separately as compiler-emitted
 * data at 0x004c5544..0x004c5557. The same-module Mac PbGlQuery symbol proves
 * the source name and pointer return ABI; Windows independently proves each
 * query result, including the qglReadPixels dispatch pointer at 0x048993ac.
 * Retail stores this function's address for PunkBuster at 0x004bbae8, so it
 * keeps cdecl. */
void *PbGlQuery(int32_t query)
{
    /* Retail 0x004c5523 loads the qglReadPixels pointer value (MOV EAX,[mem]),
     * not the address of the dispatch variable. */
    switch (query) {
    case PB_GL_QUERY_READ_PIXELS:
        return (void *)qglReadPixels;
    case PB_GL_QUERY_VIDEO_WIDTH:
        return (void *)glConfig.vidWidth;
    case PB_GL_QUERY_VIDEO_HEIGHT:
        return (void *)glConfig.vidHeight;
    case PB_GL_QUERY_PIXEL_FORMAT:
        return (void *)GL_RGB;
    case PB_GL_QUERY_PIXEL_TYPE:
        return (void *)GL_UNSIGNED_BYTE;
    default:
        return NULL;
    }
}
