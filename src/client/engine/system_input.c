#ifndef SYSTEM_INPUT_C_DECLS
#define SYSTEM_INPUT_C_DECLS
#include "reference_static_assert.h"
#include "system_input.h"

#include "client/console.h"
#include "platform/crt_boundary.h"
#include "system_event.h"

#include <string.h>

#include <mmsystem.h>
#include <windows.h>

enum {
    IN_MOUSE_BUTTON_COUNT = 3,
    IN_JOYSTICK_DIRECTION_COUNT = 16,
    IN_JOYSTICK_DIGITAL_AXIS_COUNT = 4,
    IN_JOYSTICK_BALL_AXIS_COUNT = 6,
    IN_JOYSTICK_AXIS_CENTER = 32768,
    IN_JOYSTICK_POV_FORWARD_BIT = 1 << 12,
    IN_JOYSTICK_POV_BACKWARD_BIT = 1 << 13,
    IN_JOYSTICK_POV_RIGHT_BIT = 1 << 14,
    IN_JOYSTICK_POV_LEFT_BIT = 1 << 15,
    IN_MIDI_DEVICE_CAPACITY = 8,
    IN_MIDI_KEY_OFFSET = 179,
    IN_MIDI_FIRST_KEY = 239,
    IN_MIDI_LAST_KEY = 255,
    IN_MIDI_STATUS_TYPE_MASK = 0xf0,
    IN_MIDI_CHANNEL_MASK = 0x0f,
    IN_MIDI_NOTE_ON = 0x90,
    IN_MIDI_NOTE_OFF = 0x80,
    IN_MIDI_DATA_BYTE_MASK = 0xff
};
 /* original 0x048a54a8 */

/* Retail keeps Q3's three Win32 input records: s_midiInfo at 0x009cda50,
 * s_wmv at 0x009cdbbc and joy at 0x009cdbc8. They are file-scope statics in
 * Q3; they are external here so the comparator can name them. */
typedef struct {
    int32_t oldButtonState;
    qboolean mouseActive;
    qboolean mouseInitialized;
} WinMouseVars_t;

typedef struct {
    int32_t numDevices;
    MIDIINCAPSA caps[IN_MIDI_DEVICE_CAPACITY];
    HMIDIIN hMidiIn;
} MidiInfo_t;

typedef struct {
    qboolean avail;
    int32_t id;
    JOYCAPSA jc;
    DWORD oldbuttonstate;
    uint32_t oldpovstate;
    JOYINFOEX ji;
} joystickInfo_t;

REFERENCE_STATIC_ASSERT_MSG(client_engine_system_input, __LINE__, sizeof(MIDIINCAPSA) == 44,
               "original Win32 MIDI capabilities record size");
REFERENCE_STATIC_ASSERT_MSG(client_engine_system_input, __LINE__, sizeof(JOYCAPSA) == 404,
               "original Win32 joystick capabilities record size");
REFERENCE_STATIC_ASSERT_MSG(client_engine_system_input, __LINE__, sizeof(JOYINFOEX) == 52,
               "original Win32 joystick state record size");

static void IN_StartupMouse(void);
static void IN_StartupJoystick(void);
static void IN_JoyMove(void);
static void IN_StartupMIDI(void);
static void IN_ShutdownMIDI(void);
static void MidiInfo_f(void);
#endif /* SYSTEM_INPUT_C_DECLS */

#if !defined(SYSTEM_INPUT_C_PIECE) || SYSTEM_INPUT_C_PIECE == 1
/* Quake 3 win_input.c's DirectInput GUIDs: unreferenced, kept in retail project .rdata
 * (0x0058fcd8..0x0058fd17, after IID_IDirectDraw7) by /OPT:NOREF. */
const GUID GUID_SysMouse = { 0x6f1d2b60, 0xd5a0, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
const GUID GUID_XAxis = { 0xa36d02e0, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
const GUID GUID_YAxis = { 0xa36d02e1, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
const GUID GUID_ZAxis = { 0xa36d02e2, 0xc9f3, 0x11cf, { 0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };

cvar_t *in_mouse; /* original 0x048a5484 */
cvar_t *in_midi; /* original 0x048a5480 */
cvar_t *in_midiport; /* original 0x048a54a4 */
cvar_t *in_midichannel; /* original 0x048a5488 */
cvar_t *in_mididevice; /* original 0x048a54a0 */
cvar_t *in_joystick; /* original 0x048a548c */
cvar_t *in_joyBallScale; /* original 0x048a5494 */
cvar_t *in_debugJoystick; /* original 0x048a5490 */
/* Order-chosen placeholder: retail COMMON 0x048a5498 is an unreferenced word between in_joyBallScale
 * (key 272) and joy_threshold (393); CoD 1 MP has the same unreferenced slot (0x01994508) between the same two cvars.
 * The name's key (309) keeps the win_input group order. No source name is known. */
cvar_t *joy_unusedSlot;
cvar_t *joy_threshold; /* original 0x048a549c */

/* Quake 3 win_input.c in_appactive (retail 0x048a54a8, last in the win_input common group by key). Set by the
 * platform window/event layer; the original Win32 activation handler at 0x0046fa90 writes it. */
qboolean in_appactive;
/* Quake 3 win_input.c's statics s_wmv, window_center_x/y, s_midiInfo and joy: retail's name-hashed static
 * region holds them in Quake 3's name order. */
static WinMouseVars_t s_wmv;
static int32_t window_center_x;       /* original 0x009cdbb8 */
static int32_t window_center_y;       /* original 0x009cda48 */
static MidiInfo_t s_midiInfo;

/* The Win32 window procedure installs this handle during WM_CREATE. It is a
 * process-local platform handle, not a serialized or cross-module ABI field. */

static joystickInfo_t joy;

/* Writable initialized table at CoDUOMP.exe 0x005ca4e0 (.data). */
int joyDirectionKeys[IN_JOYSTICK_DIRECTION_COUNT] = {
    K_LEFTARROW,
    K_RIGHTARROW,
    K_UPARROW,
    K_DOWNARROW,
    K_JOY16,
    K_JOY17,
    K_JOY18,
    K_JOY19,
    K_JOY20,
    K_JOY21,
    K_JOY22,
    K_JOY23,
    K_JOY24,
    K_JOY25,
    K_JOY26,
    K_JOY27
};

/* Source: CoDUOMP.exe 0x004699b0..0x00469a72.
 * Role name: this is the Win32 cursor-capture body reached by
 * IN_ActivateMouse. */
static void IN_ActivateWin32Mouse(void)
{
    RECT windowRect;
    const int32_t screenWidth = GetSystemMetrics(SM_CXSCREEN);
    const int32_t screenHeight = GetSystemMetrics(SM_CYSCREEN);

    GetWindowRect(g_wv.hWnd, &windowRect);
    if (windowRect.left < 0)
        windowRect.left = 0;
    if (windowRect.top < 0)
        windowRect.top = 0;
    if (windowRect.right >= screenWidth)
        windowRect.right = screenWidth - 1;
    if (windowRect.bottom >= screenHeight - 1)
        windowRect.bottom = screenHeight - 1;

    window_center_x = (windowRect.right + windowRect.left) / 2;
    window_center_y = (windowRect.bottom + windowRect.top) / 2;
    SetCursorPos(window_center_x, window_center_y);
    SetCapture(g_wv.hWnd);
    if (com_developer->integer == 0)
        ClipCursor(&windowRect);
    while (ShowCursor(FALSE) >= 0) {
    }
}

/* Source: CoDUOMP.exe 0x00469a80..0x00469aaa.
 * Role name: inverse Win32 cursor-capture body used by every mouse
 * deactivation path. */
static void IN_DeactivateWin32Mouse(void)
{
    if (com_developer->integer == 0)
        ClipCursor(NULL);
    ReleaseCapture();
    while (ShowCursor(TRUE) < 0) {
    }
}

/* Source: CoDUOMP.exe 0x00469ab0..0x00469af5.
 * Role name: obtains the Win32 cursor displacement and recenters it. */
static void IN_Win32Mouse(int32_t *deltaX, int32_t *deltaY)
{
    POINT cursor;

    GetCursorPos(&cursor);
    SetCursorPos(window_center_x, window_center_y);
    *deltaX = cursor.x - window_center_x;
    *deltaY = cursor.y - window_center_y;
}

/* Source: CoDUOMP.exe 0x00469b00..0x00469b37.
 * Name: established id-engine platform input interface. */
void IN_ActivateMouse(void)
{
    if (s_wmv.mouseInitialized == qfalse)
        return;
    if (in_mouse->integer == 0) {
        s_wmv.mouseActive = qfalse;
        return;
    }
    if (s_wmv.mouseActive == qfalse) {
        s_wmv.mouseActive = qtrue;
        IN_ActivateWin32Mouse();
    }
}

/* Source: CoDUOMP.exe 0x00469b40..0x00469b61.
 * Name: established id-engine platform input interface. */
void IN_DeactivateMouse(void)
{
    if (s_wmv.mouseInitialized != qfalse && s_wmv.mouseActive != qfalse) {
        s_wmv.mouseActive = qfalse;
        IN_DeactivateWin32Mouse();
    }
}

/* Source: CoDUOMP.exe 0x00469b70..0x00469b9e.
 * Name: established id-engine platform input interface. */
static void IN_StartupMouse(void)
{
    s_wmv.mouseInitialized = qfalse;
    if (in_mouse->integer == 0) {
        Com_Printf("Mouse control not active.\n");
        return;
    }
    s_wmv.mouseInitialized = qtrue;
}

/* Source: CoDUOMP.exe 0x00469ba0..0x00469c1e.
 * Name and button-mask contract: established Win32 id-engine input
 * interface; the original handles the first three mouse buttons. */
void IN_MouseEvent(int32_t buttonMask)
{
    int32_t button;

    if (s_wmv.mouseInitialized == qfalse)
        return;

    for (button = 0; button < IN_MOUSE_BUTTON_COUNT; button++) {
        if ((buttonMask & (1 << button)) && !(s_wmv.oldButtonState & (1 << button))) {
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, K_MOUSE1 + button, qtrue, 0, NULL);
        }
        if (!(buttonMask & (1 << button)) && (s_wmv.oldButtonState & (1 << button))) {
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, K_MOUSE1 + button, qfalse, 0, NULL);
        }
    }
    s_wmv.oldButtonState = buttonMask;
}

/* Source: CoDUOMP.exe 0x00469c20..0x00469c75.
 * Name: established id-engine platform input interface. The compiler inlined
 * IN_Win32Mouse into this body in the shipped executable. */
void IN_MouseMove(void)
{
    int32_t deltaX;
    int32_t deltaY;

    IN_Win32Mouse(&deltaX, &deltaY);
    if (deltaX != 0 || deltaY != 0)
        Sys_QueEvent(0, SE_MOUSE, deltaX, deltaY, 0, NULL);
}

/* Source: CoDUOMP.exe 0x00469c80..0x00469cd3.
 * Name: established id-engine platform input interface. The compiler inlined
 * IN_StartupMouse into the shipped body. */
static void IN_Startup(void)
{
    IN_StartupMouse();
    IN_StartupJoystick();
    IN_StartupMIDI();
    in_mouse->modified = qfalse;
    in_joystick->modified = qfalse;
}

/* Source: CoDUOMP.exe 0x00469ce0..0x00469d2e.
 * Name: established id-engine platform input interface. */
void IN_Shutdown(void)
{
    IN_DeactivateMouse();
    IN_ShutdownMIDI();
    Cmd_RemoveCommand("midiinfo");
}

/* Source: CoDUOMP.exe 0x00469d30..0x00469e12.
 * Name: established id-engine platform input interface. */
void IN_Init(void)
{
    in_midi = Cvar_Get("in_midi", "0", CVAR_ARCHIVE);
    in_midiport = Cvar_Get("in_midiport", "1", CVAR_ARCHIVE);
    in_midichannel =
        Cvar_Get("in_midichannel", "1", CVAR_ARCHIVE);
    in_mididevice = Cvar_Get("in_mididevice", "0", CVAR_ARCHIVE);
    Cmd_AddCommand("midiinfo", MidiInfo_f);

    in_mouse = Cvar_Get("in_mouse", "1",
                        CVAR_ARCHIVE | CVAR_LATCH);
    in_joystick = Cvar_Get("in_joystick", "0",
                           CVAR_ARCHIVE | CVAR_LATCH);
    in_joyBallScale =
        Cvar_Get("in_joyBallScale", "0.02", CVAR_ARCHIVE);
    in_debugJoystick =
        Cvar_Get("in_debugjoystick", "0", CVAR_TEMP);
    joy_threshold =
        Cvar_Get("joy_threshold", "0.15", CVAR_ARCHIVE);

    IN_Startup();
}

/* Source: CoDUOMP.exe 0x00469e20..0x00469e4a.
 * Name: established id-engine platform input interface. The original receives
 * active in EAX and inlines IN_DeactivateMouse. */
void IN_Activate(qboolean active)
{
    in_appactive = active;
    if (active == qfalse)
        IN_DeactivateMouse();
}

/* Source: CoDUOMP.exe 0x00469e50..0x00469ebe.
 * Name: established id-engine platform input interface. */
void IN_Frame(void)
{
    IN_JoyMove();
    if (s_wmv.mouseInitialized == qfalse)
        return;

    if (cls.keyCatchers & KEYCATCH_CONSOLE) {
        /* temporarily deactivate if not in the game and running on the desktop */
        if (Cvar_VariableValue("r_fullscreen") == 0) {
            IN_DeactivateMouse();
            return;
        }
    }

    if (!in_appactive) {
        IN_DeactivateMouse();
        return;
    }

    IN_ActivateMouse();
    IN_MouseMove();
}

/* Source: CoDUOMP.exe 0x00469ec0..0x00469eca.
 * Name: established id-engine platform input interface. */
void IN_ClearStates(void)
{
    s_wmv.oldButtonState = 0;
}

/* Source: CoDUOMP.exe 0x00469ed0..0x0046a067.
 * Name: established id-engine WinMM input interface. */
static void IN_StartupJoystick(void)
{
    int32_t joystickCount;
    MMRESULT result;

    joy.avail = qfalse;
    if (in_joystick->integer == 0)
        return;

    joystickCount = (int32_t)joyGetNumDevs();
    if (joystickCount == 0) {
        Com_DPrintf("joystick not found -- driver not present\n");
        return;
    }

    result = JOYERR_NOERROR;
    for (joy.id = 0; joy.id < joystickCount; ++joy.id) {
        memset(&joy.ji, 0, sizeof(joy.ji));
        joy.ji.dwSize = sizeof(joy.ji);
        joy.ji.dwFlags = JOY_RETURNCENTERED;
        result = joyGetPosEx((UINT)joy.id, &joy.ji);
        if (result == JOYERR_NOERROR)
            break;
    }
    /* Retail tests the last result, as Quake 3 does (0x00469f52). */
    if (result != JOYERR_NOERROR) {
        Com_Printf("joystick not found -- no valid joysticks (%x)\n",
                   result);
        return;
    }

    memset(&joy.jc, 0, sizeof(joy.jc));
    result = joyGetDevCapsA((UINT_PTR)joy.id, &joy.jc,
                            sizeof(joy.jc));
    if (result != JOYERR_NOERROR) {
        Com_Printf(
            "joystick not found -- invalid joystick capabilities (%x)\n",
            result);
        return;
    }

    Com_DPrintf("Joystick found.\n");
    Com_DPrintf("Pname: %s\n", joy.jc.szPname);
    Com_DPrintf("OemVxD: %s\n", joy.jc.szOEMVxD);
    Com_DPrintf("RegKey: %s\n", joy.jc.szRegKey);
    Com_DPrintf("Numbuttons: %i / %i\n",
                (int32_t)joy.jc.wNumButtons,
                (int32_t)joy.jc.wMaxButtons);
    Com_DPrintf("Axis: %i / %i\n",
                (int32_t)joy.jc.wNumAxes,
                (int32_t)joy.jc.wMaxAxes);
    Com_DPrintf("Caps: 0x%x\n", joy.jc.wCaps);
    if (joy.jc.wCaps & JOYCAPS_HASPOV)
        Com_DPrintf("HASPOV\n");
    else
        Com_DPrintf("no POV\n");

    joy.oldbuttonstate = 0;
    joy.oldpovstate = 0;
    joy.avail = qtrue;
}

/* Source: CoDUOMP.exe 0x0046a070..0x0046a0af.
 * Role name: converts a centered unsigned WinMM axis to [-1, 1]. */
static float JoyToF(DWORD axisValue)
{
    /* Exact 0x38000000 float from 0x005b9b68: 1 / 32768. */
    const float centeredAxisScale = 0.000030517578125f;
    float value =
        (int32_t)(axisValue - IN_JOYSTICK_AXIS_CENTER) *
        centeredAxisScale;
    if (value < -1.0f)
        value = -1.0f;
    if (value > 1.0f)
        value = 1.0f;
    return value;
}

/* Source: CoDUOMP.exe 0x0046a0b0..0x0046a0b5.
 * Role name: returns the raw signed displacement of a WinMM axis. */
static int32_t JoyToI(DWORD axisValue)
{
    return (int32_t)(axisValue - IN_JOYSTICK_AXIS_CENTER);
}

/* Source: CoDUOMP.exe 0x0046a0c0..0x0046a3c5.
 * Name: established id-engine WinMM input interface. */
static void IN_JoyMove(void)
{
    float fAxisValue;
    int32_t i;
    DWORD buttonstate;
    uint32_t directions;
    int32_t x, y;

    if (joy.avail == qfalse)
        return;

    memset(&joy.ji, 0, sizeof(joy.ji));
    joy.ji.dwSize = sizeof(joy.ji);
    joy.ji.dwFlags = JOY_RETURNALL;
    if (joyGetPosEx(joy.id, &joy.ji) != JOYERR_NOERROR)
        return;

    if (in_debugJoystick->integer != 0) {
        Com_Printf(
            "%8x %5i %5.2f %5.2f %5.2f %5.2f %6i %6i\n",
            joy.ji.dwButtons, (int32_t)joy.ji.dwPOV,
            JoyToF(joy.ji.dwXpos),
            JoyToF(joy.ji.dwYpos),
            JoyToF(joy.ji.dwZpos),
            JoyToF(joy.ji.dwRpos),
            JoyToI(joy.ji.dwUpos),
            JoyToI(joy.ji.dwVpos));
    }

    /* loop through the joystick buttons; key an event for each state change */
    buttonstate = joy.ji.dwButtons;
    for (i = 0; i < joy.jc.wNumButtons; i++) {
        if ((buttonstate & (1 << i)) && !(joy.oldbuttonstate & (1 << i)))
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, K_JOY1 + i, qtrue, 0, NULL);
        if (!(buttonstate & (1 << i)) && (joy.oldbuttonstate & (1 << i)))
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, K_JOY1 + i, qfalse, 0, NULL);
    }
    joy.oldbuttonstate = buttonstate;

    directions = 0;

    /* convert main joystick motion into 6 direction button bits */
    for (i = 0; i < joy.jc.wNumAxes && i < IN_JOYSTICK_DIGITAL_AXIS_COUNT; i++) {
        /* get the floating point zero-centered, potentially-inverted data for the current axis */
        fAxisValue = JoyToF((&joy.ji.dwXpos)[i]);

        if (fAxisValue < -joy_threshold->value)
            directions |= 1 << (i * 2);
        else if (fAxisValue > joy_threshold->value)
            directions |= 1 << (i * 2 + 1);
    }

    if ((joy.jc.wCaps & JOYCAPS_HASPOV) != 0 &&
        joy.ji.dwPOV != JOY_POVCENTERED) {
        if (joy.ji.dwPOV == JOY_POVFORWARD)
            directions |= IN_JOYSTICK_POV_FORWARD_BIT;
        else if (joy.ji.dwPOV == JOY_POVBACKWARD)
            directions |= IN_JOYSTICK_POV_BACKWARD_BIT;
        else if (joy.ji.dwPOV == JOY_POVRIGHT)
            directions |= IN_JOYSTICK_POV_RIGHT_BIT;
        else if (joy.ji.dwPOV == JOY_POVLEFT)
            directions |= IN_JOYSTICK_POV_LEFT_BIT;
    }

    /* determine which bits have changed and key an auxillary event for each change */
    for (i = 0; i < IN_JOYSTICK_DIRECTION_COUNT; i++) {
        if ((directions & (1 << i)) && !(joy.oldpovstate & (1 << i)))
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, joyDirectionKeys[i], qtrue, 0, NULL);
        if (!(directions & (1 << i)) && (joy.oldpovstate & (1 << i)))
            Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, joyDirectionKeys[i], qfalse, 0, NULL);
    }
    joy.oldpovstate = directions;

    /* if there is a trackball like interface, simulate mouse moves */
    if (joy.jc.wNumAxes >= IN_JOYSTICK_BALL_AXIS_COUNT) {
        x = JoyToI(joy.ji.dwUpos) * in_joyBallScale->value;
        y = JoyToI(joy.ji.dwVpos) * in_joyBallScale->value;
        if (x || y)
            Sys_QueEvent(g_wv.sysMsgTime, SE_MOUSE, x, y, 0, NULL);
    }
}

/* Source: CoDUOMP.exe 0x0046a3d0..0x0046a3f9.
 * Role name: translates a MIDI note-off message to an engine key release. */
static void MIDI_NoteOff(int32_t note)
{
    int qkey;

    qkey = note + IN_MIDI_KEY_OFFSET;
    if (qkey > IN_MIDI_LAST_KEY || qkey < IN_MIDI_FIRST_KEY)
        return;
    Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, qkey, qfalse, 0, NULL);
}

/* Source: CoDUOMP.exe 0x0046a400..0x0046a458.
 * Role name: translates a MIDI note-on message to engine key events. */
static void MIDI_NoteOn(int32_t note, int32_t velocity)
{
    int qkey;

    if (velocity == 0)
        MIDI_NoteOff(note);

    qkey = note + IN_MIDI_KEY_OFFSET;
    if (qkey > IN_MIDI_LAST_KEY || qkey < IN_MIDI_FIRST_KEY)
        return;
    Sys_QueEvent(g_wv.sysMsgTime, SE_KEY, qkey, qtrue, 0, NULL);
}

/* Source: CoDUOMP.exe 0x0046a460..0x0046a4cf.
 * Role name: WinMM input callback installed by IN_StartupMIDI. */
static void CALLBACK MIDI_InputCallback(
    HMIDIIN inputHandle, UINT message, DWORD_PTR instance,
    DWORD_PTR messageData, DWORD_PTR timestamp)
{
    int32_t status;

    switch (message) {
    case MIM_DATA:
        status = messageData & IN_MIDI_DATA_BYTE_MASK;
        if ((status & IN_MIDI_STATUS_TYPE_MASK) == IN_MIDI_NOTE_ON) {
            if ((status & IN_MIDI_CHANNEL_MASK) + 1 == in_midichannel->integer)
                MIDI_NoteOn((messageData >> 8) & IN_MIDI_DATA_BYTE_MASK, (messageData >> 16) & IN_MIDI_DATA_BYTE_MASK);
        } else if ((status & IN_MIDI_STATUS_TYPE_MASK) == IN_MIDI_NOTE_OFF) {
            if ((status & IN_MIDI_CHANNEL_MASK) + 1 == in_midichannel->integer)
                MIDI_NoteOff((messageData >> 8) & IN_MIDI_DATA_BYTE_MASK);
        }
        break;
    }
}

/* Source: CoDUOMP.exe 0x0046a4d0..0x0046a602.
 * Name: command string and behavior establish the console command role. */
static void MidiInfo_f(void)
{
    int32_t i;
    const char *enableStrings[] = { "disabled", "enabled" };

    Com_Printf("\nMIDI control:       %s\n", enableStrings[in_midi->integer != 0]);
    Com_Printf("port:               %d\n", in_midiport->integer);
    Com_Printf("channel:            %d\n", in_midichannel->integer);
    Com_Printf("current device:     %d\n", in_mididevice->integer);
    Com_Printf("number of devices:  %d\n", s_midiInfo.numDevices);
    for (i = 0; i < s_midiInfo.numDevices; i++) {
        /* The original marks other devices with "..." (0x0046a5a2). */
        if (i == Cvar_VariableValue("in_mididevice"))
            Com_Printf("***");
        else
            Com_Printf("...");
        Com_Printf("device %2d:       %s\n", i, s_midiInfo.caps[i].szPname);
        Com_Printf("...manufacturer ID: 0x%hx\n", s_midiInfo.caps[i].wMid);
        Com_Printf("...product ID:      0x%hx\n", s_midiInfo.caps[i].wPid);
        Com_Printf("\n");
    }
}

/* Source: CoDUOMP.exe 0x0046a610..0x0046a6e0.
 * Name: established id-engine WinMM input interface. */
static void IN_StartupMIDI(void)
{
    int32_t i;

    if (!Cvar_VariableValue("in_midi"))
        return;

    s_midiInfo.numDevices = midiInGetNumDevs();

    for (i = 0; i < s_midiInfo.numDevices; i++)
        midiInGetDevCapsA(i, &s_midiInfo.caps[i], sizeof(s_midiInfo.caps[i]));

    if (midiInOpen(&s_midiInfo.hMidiIn, in_mididevice->integer, (DWORD_PTR)MIDI_InputCallback, 0,
                   CALLBACK_FUNCTION) != MMSYSERR_NOERROR) {
        /* The original passes the whole MIDIINCAPS record for %s
         * (0x0046a6ad..0x0046a6c3). */
        Com_Printf("WARNING: could not open MIDI device %d: '%s'\n", in_mididevice->integer,
                   s_midiInfo.caps[(int32_t)in_mididevice->value]);
        return;
    }

    midiInStart(s_midiInfo.hMidiIn);
}

/* Source: CoDUOMP.exe 0x0046a6f0..0x0046a710.
 * Name: established id-engine WinMM input interface. */
static void IN_ShutdownMIDI(void)
{
    if (s_midiInfo.hMidiIn)
        midiInClose(s_midiInfo.hMidiIn);
    memset(&s_midiInfo, 0, sizeof(s_midiInfo));
}
#endif

#if !defined(SYSTEM_INPUT_C_PIECE) || SYSTEM_INPUT_C_PIECE == 2
/* Source: CoDUOMP.exe 0x0046bdf0..0x0046bdf9.
 * Name: established id-engine input command. The original is the two-call
 * shutdown/reinitialize sequence registered as "in_restart" by Sys_Init. */
void IN_Restart(void)
{
    IN_Shutdown();
    IN_Init();
}
#endif
