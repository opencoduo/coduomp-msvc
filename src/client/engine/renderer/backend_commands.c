#include "backend.h"

#include "gl_api.h"
#include "gl_state.h"

#include "../client/debug_lines.h"

#include <math.h>
#include <string.h>

/* RB_ShowImages grid: 32 columns of vidWidth/32 (0x005b9bb8), rows of
 * vidHeight/24 (0x005b9da4), mode-2 size scale 1/1024 (0x005b9d54). */
#define RB_SHOW_IMAGES_COLUMNS 32
#define RB_SHOW_IMAGES_COLUMN_SCALE 0.03125f
#define RB_SHOW_IMAGES_ROW_SCALE 0.0416666679084301f
#define RB_SHOW_IMAGES_SIZE_SCALE 0.0009765625f
/* overdrawColors and overdrawStencilReferences are defined at the top of the tr_backend unit
 * (gl_state.c). */

/* Source: CoDUOMP.exe 0x004c0910..0x004c0949.
 *
 * Name: same-module Mac symbol RB_Text_Paint.
 *
 * The standalone Windows body is unreferenced because
 * RB_ExecuteRenderCommands contains an inlined copy. */
const void *RB_Text_Paint(const text_paint_command_t *command)
{
    const int32_t textLength = RB_Text_PaintWithCursor(
        command->x, command->y, command->fontHandle, command->scale,
        &command->color, command->text, command->cursorPosition,
        command->cursorCharacter,
        command->fixedAdvance, command->textStyle);
    const size_t commandSize =
        offsetof(text_paint_command_t, text) +
        (size_t)textLength + 1u;
    const size_t alignedCommandSize =
        (commandSize + (sizeof(int32_t) - 1u)) &
        ~(sizeof(int32_t) - 1u);

    return (const uint8_t *)command + alignedCommandSize;
}

/* Source: CoDUOMP.exe 0x004c0950..0x004c09a1.
 *
 * Name: same-module Mac symbol RB_DrawSurfs.
 *
 * The two REP MOVSD blocks establish the original command layout: a complete
 * 0x188-byte refdef followed by a complete 0x260-byte viewParms record. */
const void *RB_DrawSurfs(const drawSurfsCommand_t *command)
{
    if (tess.indexCount != 0)
        RB_EndSurface();

    backEnd.refdef = command->refdef;
    backEnd.viewParms = command->viewParms;
    RB_RenderDrawSurfList(command->drawSurfs, command->numDrawSurfs);
    return command + 1;
}

/* Source: CoDUOMP.exe 0x004c09b0..0x004c09fa.
 * Name: same-module Mac symbol RB_DrawBuffer. */
const void *RB_DrawBuffer(const drawBufferCommand_t *command)
{
    qglDrawBuffer(command->buffer);

    if (r_clear->integer != 0) {
        qglClearColor(tr.identityLight, 0.0f, tr.identityLight * 0.5f, 1.0f);
        qglClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    }


    return command + 1;
}

/* Source: CoDUOMP.exe 0x004c0a00..0x004c0c74.
 * Name: same-module Mac symbol RB_ShowImages. */
void RB_ShowImages(void)
{
    int i;
    float x, y, w, h;
    int start;

    if (!backEnd.projection2D)
        RB_SetGL2D();

    qglClear(GL_COLOR_BUFFER_BIT);
    qglFinish();
    start = ri.Milliseconds();

    GL_Bind(tr.screenImage);
    qglCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, glConfig.vidWidth, glConfig.vidHeight);

    for (i = 0; i < tr.imageCount; i++) {
        if (tr.images[i]->link.textureSheet)
            continue;

        tr.showImagesShader->stages[0]->bundle[0].image[0] = tr.images[i];
        RB_BeginSurface(tr.showImagesShader, 3);

        w = glConfig.vidWidth * RB_SHOW_IMAGES_COLUMN_SCALE;
        h = glConfig.vidHeight * RB_SHOW_IMAGES_ROW_SCALE;
        x = i % RB_SHOW_IMAGES_COLUMNS * w;
        y = i / RB_SHOW_IMAGES_COLUMNS * h;

        /* show in proportional size in mode 2 */
        if (r_showImages->integer == 2) {
            w = w * tr.images[i]->uploadWidth * RB_SHOW_IMAGES_SIZE_SCALE;
            h = h * tr.images[i]->uploadHeight * RB_SHOW_IMAGES_SIZE_SCALE;
        }

        tess.texCoords[R_TESS_BASE_TEXCOORD_SET][0][0] = 0;
        tess.texCoords[R_TESS_BASE_TEXCOORD_SET][0][1] = 0;
        tess.xyz[0] = x;
        tess.xyz[1] = y;
        tess.xyz[2] = 0;

        tess.texCoords[R_TESS_BASE_TEXCOORD_SET][1][0] = 1;
        tess.texCoords[R_TESS_BASE_TEXCOORD_SET][1][1] = 0;
        tess.xyz[3] = x + w;
        tess.xyz[4] = y;
        tess.xyz[5] = 0;

        tess.texCoords[R_TESS_BASE_TEXCOORD_SET][2][0] = 1;
        tess.texCoords[R_TESS_BASE_TEXCOORD_SET][2][1] = 1;
        tess.xyz[6] = x + w;
        tess.xyz[7] = y + h;
        tess.xyz[8] = 0;

        tess.texCoords[R_TESS_BASE_TEXCOORD_SET][3][0] = 0;
        tess.texCoords[R_TESS_BASE_TEXCOORD_SET][3][1] = 1;
        tess.xyz[9] = x;
        tess.xyz[10] = y + h;
        tess.xyz[11] = 0;

        tess.indexes[0] = 0;
        tess.indexes[1] = 1;
        tess.indexes[2] = 3;
        tess.indexes[3] = 3;
        tess.indexes[4] = 1;
        tess.indexes[5] = 2;
        tess.indexCount = 6;
        tess.vertexCount = 4;
        RB_EndSurface();
    }

    qglFinish();
    ri.Printf(R_PRINT_ALL, "%i msec to draw all images\n", ri.Milliseconds() - start);
}

/* Source: CoDUOMP.exe 0x004c0c80..0x004c0d08.
 * Name: same-module Mac symbol RB_SaveScreen. */
const void *RB_SaveScreen(const save_screen_command_t *command)
{
    if (!backEnd.projection2D)
        RB_SetGL2D();
    if (tess.vertexCount != 0)
        RB_EndSurface();

    RB_EndMultitexture();
    GL_Bind(tr.screenImage);
    qglCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0,
                         glConfig.vidWidth, glConfig.vidHeight);

    tr.screenImageSaveTime = backEnd.refdef.time;
    tr.screenImageSMax =
        (float)glConfig.vidWidth / (float)tr.screenImageWidth;
    tr.screenImageTMax =
        (float)glConfig.vidHeight / (float)tr.screenImageHeight;
    return command + 1;
}

/* Source: CoDUOMP.exe 0x004c0d10..0x004c0de6.
 *
 * Name: same-module Mac symbol RB_BlendSavedScreen.
 *
 * The base, clamp, scale, and rounding bias retain the exact constants
 * loaded at 0x004c0d42, 0x004c0d55, 0x004c0d6a, and 0x004c0d82. */
const void *RB_BlendSavedScreen(
    const blend_saved_screen_command_t *command)
{
    int32_t elapsed;

    if (!backEnd.projection2D)
        RB_SetGL2D();

    /* 0x004c0d22 reads backEnd.refdef.time only AFTER the conditional
     * RB_SetGL2D above, which restamps it with ri.Milliseconds(); the blend
     * follows the 3D view, so this always measures wall-clock milliseconds
     * since RB_SaveScreen stamped the same field. Reading it before the call
     * subtracts a wall-clock stamp from the scene's game time and never blends. */
    elapsed = backEnd.refdef.time - tr.screenImageSaveTime;

    if (elapsed < command->duration) {
        renderer_rgba8_t color;
        float blend;

        /* 0x004c0d42 FLD 0.01 first (pow base, st1), then FILD elapsed /
         * FIDIV duration (exponent, st0) before _CIpow: the retained fraction
         * is 0.01^(elapsed/duration), fading toward 0.01 as the level ramps
         * down. The clamped value is rounded through inlined FastRound. */
        blend = pow(0.009999999776482582, (double)elapsed / command->duration);
        if (blend > 0.99f)
            blend = 0.99f;
        color.components[0] = 255;
        color.components[1] = 255;
        color.components[2] = 255;
        color.components[3] = FastRound(blend * 255.0f);

        RB_DrawStretchPic(tr.screenImageShader,
                          0.0f, 0.0f,
                          (float)glConfig.vidWidth,
                          (float)glConfig.vidHeight,
                          0.0f, tr.screenImageTMax,
                          tr.screenImageSMax, 0.0f,
                          &color);
    }

    return command + 1;
}

/* Source: CoDUOMP.exe 0x004c0df0..0x004c1109.
 * Name and source-level helper boundaries: same-module Mac RB_SwapBuffers call
 * graph. MSVC inlines CL_UpdateDebugData, GL_Cull, RB_glColor3fv,
 * RB_gl{Begin,Vertex2i,End}, and RB_EndImmediateMode into the Windows body.
 * The maintained source restores those original boundaries while retaining
 * the exact Windows conditions, table values, and command result. */
const void *RB_SwapBuffers(const swapBuffersCommand_t *command)
{
    if (tess.indexCount != 0)
        RB_EndSurface();

    CL_UpdateDebugData();
    RB_DrawDebug();
    CL_FlushDebugData(qfalse);

    if (r_showImages->integer != 0)
        RB_ShowImages();

    if (r_measureOverdraw->integer) {
        int i;
        int sum = 0;
        unsigned char *stencilReadback;

        if (r_measureOverdraw->integer >= 2) {
            stencilReadback = ri.Hunk_AllocateTempMemory(glConfig.vidWidth * glConfig.vidHeight);
            qglReadPixels(0, 0, glConfig.vidWidth, glConfig.vidHeight, GL_STENCIL_INDEX, GL_UNSIGNED_BYTE, stencilReadback);

            for (i = 0; i < glConfig.vidWidth * glConfig.vidHeight; i++)
                sum += stencilReadback[i];

            backEnd.pc.overdrawSum += (float)sum;
            ri.Hunk_FreeTempMemory(stencilReadback);
        }

        if (r_measureOverdraw->integer != 2) {
            int32_t colorIndex;

            RB_SetGL2D();
            RB_BeginImmediateMode();
            /* Retail 0x004c0f09 passes 0x10012: source ONE, destination
             * ZERO, depth test disabled. */
            GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ZERO);
            GL_Bind(tr.whiteImage);
            GL_Cull(CT_TWO_SIDED);
            qglLoadIdentity();
            qglStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);

            for (colorIndex =
                     (int32_t)(sizeof(overdrawColors) /
                               sizeof(overdrawColors[0])) - 1;
                 colorIndex >= 0;
                 --colorIndex) {
                qglStencilFunc(GL_GEQUAL,
                               overdrawStencilReferences[colorIndex],
                               UINT32_MAX);
                RB_glColor3fv(overdrawColors[colorIndex]);
                RB_glBegin(GL_POLYGON);
                RB_glVertex2i(0, 0);
                RB_glVertex2i(glConfig.vidWidth, 0);
                RB_glVertex2i(glConfig.vidWidth, glConfig.vidHeight);
                RB_glVertex2i(0, glConfig.vidHeight);
                RB_glEnd();
            }

            RB_EndImmediateMode();
        }
    }

    if (glState.finishCalled == qfalse)
        qglFinish();

    GLimp_LogComment(
        "***************** RB_SwapBuffers *****************\n\n\n");

    if (r_swapDelay->integer == 0) {
        GLimp_EndFrame();
        backEnd.projection2D = qfalse;
    } else {
        qglFlush();
        backEnd.projection2D = qfalse;
        backEnd.endFramePending = qtrue;
    }

    return command + 1;
}

/* Source: CoDUOMP.exe 0x004c1110..0x004c1274.
 *
 * Name: same-module Mac symbol RB_ExecuteRenderCommands.
 *
 * The Windows jump table at 0x004c1274 proves command ids 1 through 11 and
 * their handlers. An id outside that range terminates the command stream. */
void RB_ExecuteRenderCommands(const void *data)
{
    const uint8_t *commandBytes = data;
    const int32_t startTime = ri.Milliseconds();

    if (backEnd.endFramePending != qfalse) {
        backEnd.endFramePending = qfalse;
        GLimp_EndFrame();
    }

    backEnd.dynamicBuffer.freeBytes = backEnd.dynamicBuffer.capacity;
    backEnd.dynamicBuffer.allocationSequence = 0;
    backEnd.dynamicBuffer.reclaimSequence = 1;
    backEnd.dynamicBuffer.allocations[0].offset = -1;
    backEnd.dynamicBuffer.currentOffset = 0;
    backEnd.dynamicBuffer.frameSerial = tr.dynamicBufferFrameSerial;

    for (;;) {
        int32_t commandId;
        memcpy(&commandId, commandBytes, sizeof(commandId));

        switch ((renderer_command_id_t)commandId) {
        case RC_SET_COLOR:
            commandBytes = RB_SetColor(
                (const setColorCommand_t *)commandBytes);
            break;

        case RC_STRETCH_PIC: {
            const stretchPicCommand_t *command =
                (const stretchPicCommand_t *)commandBytes;

            RB_DrawStretchPic(command->shader,
                              command->x, command->y,
                              command->w, command->h,
                              command->s1, command->t1,
                              command->s2, command->t2,
                              &backEnd.color2D);
            commandBytes = (const uint8_t *)(command + 1);
            break;
        }

        case RC_STRETCH_PIC_GRADIENT:
            commandBytes = RB_StretchPicGradient(
                (const stretch_pic_gradient_command_t *)commandBytes);
            break;

        case RC_STRETCH_PIC_ROTATE:
            commandBytes = RB_StretchPicRotate(
                (const stretch_pic_rotate_command_t *)commandBytes);
            break;

        case RC_DRAW_QUAD_PIC:
            commandBytes = RB_DrawQuadPic(
                (const draw_quad_pic_command_t *)commandBytes);
            break;

        case RC_TEXT_PAINT_WITH_CURSOR:
            commandBytes = RB_Text_Paint(
                (const text_paint_command_t *)commandBytes);
            break;

        case RC_DRAW_SURFS:
            commandBytes = RB_DrawSurfs(
                (const drawSurfsCommand_t *)commandBytes);
            break;

        case RC_DRAW_BUFFER:
            commandBytes = RB_DrawBuffer(
                (const drawBufferCommand_t *)commandBytes);
            break;

        case RC_SAVE_SCREEN:
            commandBytes = RB_SaveScreen(
                (const save_screen_command_t *)commandBytes);
            break;

        case RC_BLEND_SAVED_SCREEN:
            commandBytes = RB_BlendSavedScreen(
                (const blend_saved_screen_command_t *)commandBytes);
            break;

        case RC_SWAP_BUFFERS:
            commandBytes = RB_SwapBuffers(
                (const swapBuffersCommand_t *)commandBytes);
            break;


        case RC_END_OF_LIST:
        default:
            backEnd.pc.commandMsec = ri.Milliseconds() - startTime;
            if (tr.dynamicBufferMaxFrameSerial <
                backEnd.dynamicBuffer.frameSerial) {
                tr.dynamicBufferMaxFrameSerial =
                    backEnd.dynamicBuffer.frameSerial;
            }
            return;
        }
    }
}
