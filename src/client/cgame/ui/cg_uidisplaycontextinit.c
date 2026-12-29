// Source: uo_cgame_mp_x86.dll 0x3002da90..0x3002dce8
//
// CG_LoadHudMenu — install the original populated function-pointer and
// asset slots of the static ui_shared display context (displayContextDef_t at
// 0x30421f60), publish it as the global DC (0x30134d2c), then load the HUD menu
// list named by the cg_hudFiles cvar. Quake 3 TA CG_LoadHudMenu shape; the
// slots retail leaves unset (overstrike, text-file, feeder-add, auto-update,
// running-game, execute-text) stay NULL.
//
// Behavior proven from the machine code and the referenced .rdata strings:
//   1. 0x3002daaf..0x3002dc7b: store the fixed set of cgame service addresses into
//      the DC vtable slots (the block of `MOV [0x30421f60+off],<code addr>`
//      immediates). These are the ui_shared.c display->* entry points (registerShaderNoMip,
//      setColor, drawHandlePic, drawText, translateString, getLocalizedString,
//      fillRect, drawRect, ownerDrawVisible, runScript, getCVarString,
//      getCVarValue, setCVar, startLocalSound, ownerDrawHandleKey, feederCount,
//      feederItemText, feederItemImage, keynumToStringBuf, getBindingBuf, setBinding,
//      stopCinematic, ...) plus the remaining populated service slots. Every
//      original address is mapped to its recovered function; four text callbacks
//      use explicitly named native-ABI adapters around their recovered wrappers.
//   2. 0x3002dc85: publish the context: DC = &cgDC (the store of
//      0x30421f60 into 0x30134d2c).
//   3. 0x3002dc8f: g_uiOwnerDrawCount = 0 (the store of 0 into 0x30134d40, which the
//      menu loader below also uses as menuCount).
//   4. 0x3002da9c..0x3002daa6 materialize the arguments and 0x3002dc99 calls
//      cgame_syscall(CG_CVAR_SET, "cg_hudFiles", "ui_mp/hud.txt"). The name string
//      is "cg_hudFiles" (0x30079064) and the value is "ui_mp/hud.txt" (0x300769a8).
//   5. 0x3002dc9f..0x3002dcbf: read the current cg_hudFiles value into a 0x400 stack
//      buffer via cgame_syscall(CG_CVAR_VARIABLE_STRING_BUFFER, "cg_hudFiles", buf,
//      0x400). If the value is empty (buf[0] == 0), fall back to the built-in default
//      "ui_mp/hud.txt" (0x300769a8); otherwise use the buffer contents.
//   6. 0x3002dcca..0x3002dccc: CG_LoadMenus(5, menuFile) — load the selected HUD menu
//      list. The literal 5 is pushed as the stack argument and the chosen filename is
//      passed in EDI (CG_LoadMenus's register argument).
//
// REJECTED: there is no
// aim-down-sight lerp math here — this is the ui_shared display-context installer.
// The real behavior (fill DC, set DC, load the HUD menu list) is the CoD/Q3
// front-end UI_Init/String_Init-style bootstrap; named CG_LoadHudMenu for
// its proven role. The mechanical export mislabeled the DC backing store and the
// ownerDraw/menu count with the same wrong `pm_updateaimdownsightlerp` owner; those
// are corrected in globals.{h,c}.
//
// /GS: the prologue snapshots __security_cookie (0x30081650) into the frame
// (0x3002da96/0x3002daa8) and the epilogue validates it via __security_check_cookie
// (0x30061639) — standard MSVC stack-guard framing around the 0x400 buffer.
//
// Register ABI: this is an ordinary cdecl void(void). EDI is a scratch register used
// only to hold the chosen menu-file pointer that is then passed to CG_LoadMenus in
// EDI (that callee takes its menuFile in EDI).

#include "client/cgame/client_recovered.h"
#include "client/cgame/globals.h"

void CG_LoadHudMenu(void)
{
    char buff[1024];
    const char *hudSet;

    // 0x3002daaf..0x3002dc7b: the callback stores in retail (Q3 source) order.
    cgDC.registerShaderNoMip = trap_R_RegisterShaderNoMip; // +0x00
    cgDC.setColor            = trap_R_SetColor;            // +0x04
    cgDC.drawHandlePic       = CG_DrawPic;                 // +0x08
    cgDC.drawStretchPic      = trap_R_DrawStretchPic;      // +0x0c
    cgDC.drawText            = trap_R_Text_Paint;          // +0x10
    cgDC.textWidth           = trap_R_Text_Width;          // +0x14
    cgDC.textHeight          = trap_R_Text_Height;         // +0x18
    cgDC.translateString     = trap_SE_TranslateReference; // +0x1c
    cgDC.getLocalizedString  = CG_SafeTranslateString;     // +0x20
    cgDC.localizeWithBinding = CG_TranslateMessage;        // +0x24
    cgDC.registerModel       = trap_R_RegisterModel;           // +0x2c
    cgDC.modelBounds         = trap_R_ModelBounds;         // +0x30
    cgDC.fillRect            = CG_FillRect;                // +0x34
    cgDC.drawRect            = CG_DrawRect;                // +0x38
    cgDC.drawSides           = CG_DrawSides;               // +0x3c
    cgDC.drawTopBottom       = CG_DrawTopBottom;           // +0x40
    cgDC.clearScene          = trap_R_ClearScene;          // +0x44
    cgDC.addRefEntityToScene = trap_R_AddRefEntityToScene; // +0x48
    cgDC.renderScene         = trap_R_RenderScene;         // +0x4c
    cgDC.registerFont        = trap_R_RegisterFont;        // +0x50
    cgDC.ownerDrawItem       = CG_OwnerDraw;               // +0x54
    cgDC.ownerDrawValue      = CG_GetValue;          // +0x58
    cgDC.ownerDrawVisible    = CG_OwnerDrawVisible;        // +0x5c
    cgDC.runScript           = CG_RunMenuScript;           // +0x60
    cgDC.getTeamColor        = CG_GetTeamColor;            // +0x64
    cgDC.setCVar             = trap_Cvar_Set;              // +0x70
    cgDC.getCVarString       = trap_Cvar_VariableStringBuffer; // +0x68
    cgDC.getCVarValue        = CG_Cvar_Get;                // +0x6c
    cgDC.getConfigString     = CG_ConfigString;            // +0x74
    cgDC.drawTextWithCursor  = trap_R_Text_PaintWithCursor; // +0x78
    cgDC.startLocalSound     = CG_PlayClientSoundAliasByName; // +0x84
    cgDC.ownerDrawHandleKey  = CG_OwnerDrawHandleKey;      // +0x88
    cgDC.feederCount         = CG_FeederCount;             // +0x8c
    cgDC.feederItemImage     = CG_FeederItemImage;         // +0x98
    cgDC.feederItemText      = CG_FeederItemText;          // +0x90
    cgDC.feederSelection     = CG_FeederSelection;         // +0x9c
    cgDC.setBinding          = trap_Key_SetBinding;        // +0xb4
    cgDC.getBindingBuf       = trap_Key_GetBindingBuf;     // +0xb0
    cgDC.keynumToStringBuf   = trap_Key_KeynumToStringBuf; // +0xac
    cgDC.error               = Com_Error;                  // +0xbc
    cgDC.print               = Com_Printf;                 // +0xc0
    cgDC.ownerDrawWidth      = CG_OwnerDrawWidth;          // +0xc8
    cgDC.registerAsset       = trap_Com_SoundAliasString;  // +0xcc
    cgDC.playCinematic       = CG_PlayCinematic;           // +0xd0
    cgDC.stopCinematic       = CG_StopCinematic;           // +0xd4
    cgDC.drawCinematic       = CG_DrawCinematic;           // +0xd8
    cgDC.runCinematicFrame   = CG_RunCinematicFrame;       // +0xdc

    Init_Display(&cgDC);

    Menu_Reset();

    trap_Cvar_Set("cg_hudFiles", "ui_mp/hud.txt");
    trap_Cvar_VariableStringBuffer("cg_hudFiles", buff, sizeof(buff));
    hudSet = buff;
    if (hudSet[0] == '\0') {
        hudSet = "ui_mp/hud.txt";
    }

    CG_LoadMenus(5, hudSet);
}
