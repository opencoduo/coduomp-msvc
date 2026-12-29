#ifndef REFERENCE_WIN32_DISPLAY_H
#define REFERENCE_WIN32_DISPLAY_H

#include <stddef.h>

/* NOT_FROM_ORIGINAL_SOURCE: the installed period toolkit contains the CRT
 * headers but no display SDK. These declarations describe only the Win32 ABI
 * used by the recovered display cleanup functions. Import libraries supply
 * API linkage; all game instructions are compiled from the checked-in C. */
typedef struct HWND__ *HWND;
typedef struct HDC__ *HDC;
typedef struct _devicemodeA DEVMODEA;
typedef int BOOL;
typedef long LONG;
typedef long LPARAM;
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef BOOL (__stdcall *WNDENUMPROC)(HWND, LPARAM);

#define TRUE 1
#define GWL_STYLE (-16)
#define GWL_EXSTYLE (-20)
#define WS_VISIBLE 0x10000000L
#define WS_EX_TOPMOST 0x00000008L

#ifdef __cplusplus
extern "C" {
#endif
__declspec(dllimport) int __stdcall GetWindowTextA(HWND window, char *text, int capacity);
__declspec(dllimport) LONG __stdcall GetWindowLongA(HWND window, int index);
__declspec(dllimport) LONG __stdcall SetWindowLongA(HWND window, int index, LONG value);
__declspec(dllimport) LONG __stdcall ChangeDisplaySettingsA(DEVMODEA *mode, DWORD flags);
__declspec(dllimport) DWORD __stdcall GetCurrentThreadId(void);
__declspec(dllimport) BOOL __stdcall EnumThreadWindows(DWORD thread, WNDENUMPROC callback, LPARAM context);
__declspec(dllimport) HWND __stdcall GetDesktopWindow(void);
__declspec(dllimport) HDC __stdcall GetDC(HWND window);
__declspec(dllimport) BOOL __stdcall SetDeviceGammaRamp(HDC device, void *ramp);
__declspec(dllimport) int __stdcall ReleaseDC(HWND window, HDC device);
#ifdef __cplusplus
}
#endif

#endif
