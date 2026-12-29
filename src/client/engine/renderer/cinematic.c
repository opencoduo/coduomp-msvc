#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"

/* Source: CoDUOMP.exe 0x004bf340..0x004bf818.
 * Name and signature: same-module Mac symbol RE_StretchRaw, with all nine
 * arguments independently proved by Windows stack accesses. MSVC inlined the
 * original R_SyncRenderThread and RB immediate-mode calls into this body; they
 * remain source-level calls here. */
void RE_StretchRaw(int x, int y, int w, int h, int cols, int rows,
                   const byte *data, int client, qboolean dirty)
{
    int i, j;
    int start, end;

    if (!tr.registered)
        return;
    R_SyncRenderThread();

    /* we definately want to sync every frame for the cinematics */
    qglFinish();

    start = 0;
    if (r_speeds->integer)
        start = ri.Milliseconds();

    /* make sure rows and cols are powers of 2 */
    for (i = 0; (1 << i) < cols; i++) {
    }
    for (j = 0; (1 << j) < rows; j++) {
    }
    if ((1 << i) != cols || (1 << j) != rows) {
        ri.Error(ERR_DROP,
                 "\x15" "Draw_StretchRaw: size not a power of 2: %i by %i",
                 cols, rows);
    }

    GL_Bind(tr.scratchImages[client]);

    /* if the scratchImage isn't in the format we want, specify it as a new
     * texture */
    if (cols == tr.scratchImages[client]->width && rows == tr.scratchImages[client]->height) {
        if (dirty) {
            /* otherwise, just subimage upload it so that drivers can tell we
             * are going to be changing it and don't try and do a texture
             * compression */
            qglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, cols, rows, GL_RGBA, GL_UNSIGNED_BYTE, data);
        }
    } else {
        tr.scratchImages[client]->width = tr.scratchImages[client]->uploadWidth = cols;
        tr.scratchImages[client]->height = tr.scratchImages[client]->uploadHeight = rows;
        qglTexImage2D(GL_TEXTURE_2D, 0, 3, cols, rows, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    if (r_speeds->integer) {
        end = ri.Milliseconds();
        ri.Printf(R_PRINT_ALL, "qglTexSubImage2D %i, %i: %i msec\n", cols, rows, end - start);
    }

    RB_SetGL2D();

    RB_BeginImmediateMode();
    RB_glColor3f(tr.identityLight, tr.identityLight, tr.identityLight);

    RB_glBegin(GL_QUADS);
    RB_glTexCoord2f(0.5f / cols, 0.5f / rows);
    RB_glVertex2i(x, y);
    RB_glTexCoord2f((cols - 0.5f) / cols, 0.5f / rows);
    RB_glVertex2i(x + w, y);
    RB_glTexCoord2f((cols - 0.5f) / cols, (rows - 0.5f) / rows);
    RB_glVertex2i(x + w, y + h);
    RB_glTexCoord2f(0.5f / cols, (rows - 0.5f) / rows);
    RB_glVertex2i(x, y + h);
    RB_glEnd();
    RB_EndImmediateMode();
}

/* Source: CoDUOMP.exe 0x004bf820..0x004bf927.
 * Name and signature: same-module Mac symbol RE_UploadCinematic, with argument
 * positions proved by the Windows stack accesses. The display width/height are
 * part of the shared renderer API but this upload-only path does not use them. */
void RE_UploadCinematic(int32_t w, int32_t h, int32_t cols, int32_t rows,
                        const uint8_t *data, int32_t client, qboolean dirty)
{
    GL_Bind(tr.scratchImages[client]);

    /* if the scratchImage isn't in the format we want, specify it as a new
     * texture */
    if (cols != tr.scratchImages[client]->width || rows != tr.scratchImages[client]->height) {
        tr.scratchImages[client]->width = tr.scratchImages[client]->uploadWidth = cols;
        tr.scratchImages[client]->height = tr.scratchImages[client]->uploadHeight = rows;
        qglTexImage2D(GL_TEXTURE_2D, 0, 3, cols, rows, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        qglTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    } else {
        if (dirty) {
            /* otherwise, just subimage upload it so that drivers can tell we
             * are going to be changing it and don't try and do a texture
             * compression */
            qglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, cols, rows, GL_RGBA, GL_UNSIGNED_BYTE, data);
        }
    }
}
