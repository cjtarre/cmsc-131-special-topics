#include "tle_features.h"

/* INVESTIGATOR TOOL: Investigation timer
   Build: make FEATURE_TIMER=1
   Read: CONTRIBUTING.md -> Investigation timer.

   Goal: show elapsed minutes/seconds with Pause and Resume. This is a
   personal timer, not a countdown or a condition for winning the game.

   Your edit scope: src/features/timer.c only.
   Read other files for context, but leave main.c, registry.c, shared
   headers, Makefile, case data, game/report code, assembly, and other
   members' feature files unchanged. If you need a helper/test file or
   a shared-code change, discuss it with Christie before including it.
   Describe the needed integration in your pull request.

   Suggested steps:
   1. Keep timing state in this module, keyed by context->session_id.
      A changed session ID means a fresh investigation, even in the same
      case. Copy context->started_ms as the session's start timestamp.
   2. Use GetTickCount64(), not the date/time clock. Track paused_at,
      total_paused_ms, and whether the timer is currently paused.
   3. elapsed = (paused ? paused_at : now) - started_ms - total_paused_ms.
      On Resume, add now - paused_at to total_paused_ms.
   4. Refresh a time label with a window timer. Kill that Windows timer
      when its window closes; retain the session state for reopening.
   5. A running investigation timer should keep counting while its window
      is closed. A paused timer should stay paused until Resume.

   A modal timer window is acceptable. Copy any context values you keep;
   never store the caller's temporary context pointer in window state.
   Pause only the timer, not the game. Check: reopen, pause/resume, close
   while paused, and start a fresh investigation. No time-based penalty.
*/
#include <stdio.h>

#define TIMER_WINDOW_CLASS "TleInvestigationTimerWindow"
#define TIMER_REFRESH_ID 1
#define TIMER_REFRESH_MS 250
#define TIMER_PAUSE_BUTTON 1001
#define TIMER_CLOSE_BUTTON 1002
#define TIMER_DISPLAY 1003

typedef struct {
    uint64_t session_id;
    uint64_t started_ms;
    uint64_t paused_at_ms;
    uint64_t total_paused_ms;
    int initialized;
    int paused;
} TleTimerState;

static TleTimerState timer_state;

static uint64_t timer_elapsed_ms(void)
{
    uint64_t now = timer_state.paused ? timer_state.paused_at_ms : GetTickCount64();
    uint64_t elapsed = now >= timer_state.started_ms
        ? now - timer_state.started_ms
        : 0;

    return elapsed > timer_state.total_paused_ms
        ? elapsed - timer_state.total_paused_ms
        : 0;
}

static void timer_refresh(HWND window)
{
    char text[64];
    uint64_t elapsed_seconds = timer_elapsed_ms() / 1000;
    unsigned long long minutes = (unsigned long long)(elapsed_seconds / 60);
    unsigned long long seconds = (unsigned long long)(elapsed_seconds % 60);
    HWND display = GetDlgItem(window, TIMER_DISPLAY);
    HWND pause_button = GetDlgItem(window, TIMER_PAUSE_BUTTON);

    (void)snprintf(text, sizeof(text), "Elapsed: %llu:%02llu", minutes, seconds);
    SetWindowTextA(display, text);
    SetWindowTextA(pause_button, timer_state.paused ? "Resume" : "Pause");
}

static void timer_pause_or_resume(void)
{
    uint64_t now = GetTickCount64();

    if (!timer_state.paused) {
        timer_state.paused_at_ms = now;
        timer_state.paused = 1;
    } else {
        uint64_t pause_duration = now >= timer_state.paused_at_ms
            ? now - timer_state.paused_at_ms
            : 0;

        if (UINT64_MAX - timer_state.total_paused_ms < pause_duration) {
            timer_state.total_paused_ms = UINT64_MAX;
        } else {
            timer_state.total_paused_ms += pause_duration;
        }
        timer_state.paused_at_ms = 0;
        timer_state.paused = 0;
    }
}

static LRESULT CALLBACK timer_window_proc(HWND window, UINT message,
                                          WPARAM w_param, LPARAM l_param)
{
    switch (message) {
    case WM_CREATE:
        if (!CreateWindowExA(0, "STATIC", "Elapsed: 0:00",
                             WS_CHILD | WS_VISIBLE | SS_CENTER,
                             20, 20, 260, 32, window,
                             (HMENU)(INT_PTR)TIMER_DISPLAY,
                             GetModuleHandleA(NULL), NULL)
            || !CreateWindowExA(0, "BUTTON", "Pause",
                                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                48, 72, 90, 30, window,
                                (HMENU)(INT_PTR)TIMER_PAUSE_BUTTON,
                                GetModuleHandleA(NULL), NULL)
            || !CreateWindowExA(0, "BUTTON", "Close",
                                WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                162, 72, 90, 30, window,
                                (HMENU)(INT_PTR)TIMER_CLOSE_BUTTON,
                                GetModuleHandleA(NULL), NULL)
            || !SetTimer(window, TIMER_REFRESH_ID, TIMER_REFRESH_MS, NULL)) {
            return -1;
        }
        timer_refresh(window);
        return 0;

    case WM_COMMAND:
        if (LOWORD(w_param) == TIMER_PAUSE_BUTTON
            && HIWORD(w_param) == BN_CLICKED) {
            timer_pause_or_resume();
            timer_refresh(window);
            return 0;
        }
        if (LOWORD(w_param) == TIMER_CLOSE_BUTTON
            && HIWORD(w_param) == BN_CLICKED) {
            DestroyWindow(window);
            return 0;
        }
        break;

    case WM_TIMER:
        if (w_param == TIMER_REFRESH_ID) {
            timer_refresh(window);
            return 0;
        }
        break;

    case WM_CLOSE:
        DestroyWindow(window);
        return 0;

    case WM_DESTROY:
        KillTimer(window, TIMER_REFRESH_ID);
        return 0;
    }

    return DefWindowProcA(window, message, w_param, l_param);
}

static int timer_register_window_class(void)
{
    static int registered;
    WNDCLASSEXA window_class;

    if (registered) {
        return 1;
    }

    ZeroMemory(&window_class, sizeof(window_class));
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = timer_window_proc;
    window_class.hInstance = GetModuleHandleA(NULL);
    window_class.hCursor = LoadCursorA(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    window_class.lpszClassName = TIMER_WINDOW_CLASS;

    if (!RegisterClassExA(&window_class)
        && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return 0;
    }

    registered = 1;
    return 1;
}

static void timer_show_window(HWND parent)
{
    HWND window;
    MSG message;
    int parent_was_enabled = parent
        ? IsWindowEnabled(parent)
        : 0;

    if (!timer_register_window_class()) {
        MessageBoxA(parent, "Could not initialize the timer window.",
                    "Investigation timer", MB_OK | MB_ICONERROR);
        return;
    }

    window = CreateWindowExA(WS_EX_DLGMODALFRAME, TIMER_WINDOW_CLASS,
                             "Investigation timer",
                             WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                             CW_USEDEFAULT, CW_USEDEFAULT, 316, 154,
                             parent, NULL, GetModuleHandleA(NULL), NULL);
    if (!window) {
        MessageBoxA(parent, "Could not open the timer window.",
                    "Investigation timer", MB_OK | MB_ICONERROR);
        return;
    }

    if (parent && parent_was_enabled) {
        EnableWindow(parent, FALSE);
    }

    while (IsWindow(window)) {
        BOOL result = GetMessageA(&message, NULL, 0, 0);

        if (result <= 0) {
            if (result == 0) {
                PostQuitMessage((int)message.wParam);
            } else {
                MessageBoxA(parent, "The timer window stopped unexpectedly.",
                            "Investigation timer", MB_OK | MB_ICONERROR);
            }
            DestroyWindow(window);
            break;
        }

        if (!IsDialogMessageA(window, &message)) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
    }

    if (parent && parent_was_enabled) {
        EnableWindow(parent, TRUE);
        SetActiveWindow(parent);
    }
}

void tle_feature_timer(const TleFeatureContext *context)
{
    if (!context) {
        return;
    }

    if (!timer_state.initialized || timer_state.session_id != context->session_id) {
        timer_state.session_id = context->session_id;
        timer_state.started_ms = context->started_ms;
        timer_state.paused_at_ms = 0;
        timer_state.total_paused_ms = 0;
        timer_state.paused = 0;
        timer_state.initialized = 1;
    }

    timer_show_window(context->parent);
}
