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
#include <windowsx.h>

#define TIMER_WINDOW_CLASS "TleInvestigationTimerWindow"
#define TIMER_REFRESH_ID 1
#define TIMER_REFRESH_MS 50
#define TIMER_WINDOW_WIDTH 440
#define TIMER_WINDOW_HEIGHT 300

#define TIMER_BG RGB(17, 23, 25)
#define TIMER_PANEL RGB(30, 41, 44)
#define TIMER_PANEL_ACCENT RGB(36, 48, 52)
#define TIMER_EDGE RGB(53, 68, 70)
#define TIMER_GOLD RGB(211, 178, 124)
#define TIMER_WHITE RGB(243, 239, 231)
#define TIMER_MUTED RGB(163, 177, 176)
#define TIMER_INK RGB(40, 43, 42)

#define TIMER_PAUSE_LEFT 24
#define TIMER_PAUSE_RIGHT 204
#define TIMER_DONE_LEFT 220
#define TIMER_DONE_RIGHT 396
#define TIMER_BUTTON_TOP 211
#define TIMER_BUTTON_BOTTOM 255

typedef struct {
    uint64_t session_id;
    uint64_t started_ms;
    uint64_t paused_at_ms;
    uint64_t total_paused_ms;
    int initialized;
    int paused;
} TleTimerState;

static TleTimerState timer_state;

static void timer_draw_text(HDC dc, const wchar_t *text, RECT area,
                            int size, int bold, COLORREF color, UINT flags)
{
    HFONT font = CreateFontW(-size, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL,
                             FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HGDIOBJ old_font = SelectObject(dc, font);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, text, -1, &area, flags | DT_NOPREFIX);

    SelectObject(dc, old_font);
    DeleteObject(font);
}

static void timer_draw_round_rect(HDC dc, RECT area, COLORREF fill,
                                  COLORREF edge, int radius)
{
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, edge);
    HGDIOBJ old_brush = SelectObject(dc, brush);
    HGDIOBJ old_pen = SelectObject(dc, pen);

    RoundRect(dc, area.left, area.top, area.right, area.bottom, radius, radius);

    SelectObject(dc, old_brush);
    SelectObject(dc, old_pen);
    DeleteObject(brush);
    DeleteObject(pen);
}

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
    InvalidateRect(window, NULL, FALSE);
}

static void timer_paint(HWND window)
{
    PAINTSTRUCT paint;
    HDC dc = BeginPaint(window, &paint);
    RECT client;
    RECT text_area;
    RECT panel = { 24, 104, 396, 195 };
    RECT pause_button = {
        TIMER_PAUSE_LEFT, TIMER_BUTTON_TOP,
        TIMER_PAUSE_RIGHT, TIMER_BUTTON_BOTTOM
    };
    RECT done_button = {
        TIMER_DONE_LEFT, TIMER_BUTTON_TOP,
        TIMER_DONE_RIGHT, TIMER_BUTTON_BOTTOM
    };
    HBRUSH background;
    wchar_t time_text[64];
    uint64_t elapsed_ms = timer_elapsed_ms();
    unsigned long long minutes = (unsigned long long)(elapsed_ms / 60000);
    unsigned long long seconds = (unsigned long long)((elapsed_ms / 1000) % 60);
    unsigned long long milliseconds = (unsigned long long)(elapsed_ms % 1000);

    GetClientRect(window, &client);
    background = CreateSolidBrush(TIMER_BG);
    FillRect(dc, &client, background);
    DeleteObject(background);

    text_area = (RECT){ 24, 17, 396, 36 };
    timer_draw_text(dc, L"INVESTIGATION TOOLS", text_area, 11, 1,
                    TIMER_GOLD, DT_LEFT | DT_SINGLELINE);

    text_area = (RECT){ 24, 39, 396, 69 };
    timer_draw_text(dc, L"Investigation timer", text_area, 22, 1,
                    TIMER_WHITE, DT_LEFT | DT_SINGLELINE);

    text_area = (RECT){ 24, 74, 396, 92 };
    timer_draw_text(dc, L"PERSONAL SESSION TRACKER", text_area, 10, 0,
                    TIMER_MUTED, DT_LEFT | DT_SINGLELINE);

    timer_draw_round_rect(dc, panel, TIMER_PANEL, TIMER_EDGE, 10);

    text_area = (RECT){ 44, 116, 376, 135 };
    timer_draw_text(dc, L"ELAPSED INVESTIGATION TIME", text_area, 11, 1,
                    TIMER_GOLD, DT_LEFT | DT_SINGLELINE);

    (void)swprintf(time_text, sizeof(time_text) / sizeof(time_text[0]),
                   L"%llu:%02llu.%03llu", minutes, seconds, milliseconds);
    text_area = (RECT){ 44, 137, 376, 178 };
    timer_draw_text(dc, time_text, text_area, 30, 1,
                    TIMER_WHITE, DT_LEFT | DT_SINGLELINE);

    timer_draw_round_rect(dc, pause_button, TIMER_GOLD, TIMER_GOLD, 8);
    text_area = pause_button;
    timer_draw_text(dc, timer_state.paused ? L"Resume" : L"Pause",
                    text_area, 14, 1, TIMER_INK,
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    timer_draw_round_rect(dc, done_button, TIMER_PANEL_ACCENT, TIMER_EDGE, 8);
    text_area = done_button;
    timer_draw_text(dc, L"Done", text_area, 14, 1, TIMER_WHITE,
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    EndPaint(window, &paint);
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
        if (!SetTimer(window, TIMER_REFRESH_ID, TIMER_REFRESH_MS, NULL)) {
            return -1;
        }
        return 0;

    case WM_PAINT:
        timer_paint(window);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_LBUTTONUP: {
        int x = GET_X_LPARAM(l_param);
        int y = GET_Y_LPARAM(l_param);

        if (x >= TIMER_PAUSE_LEFT && x <= TIMER_PAUSE_RIGHT
            && y >= TIMER_BUTTON_TOP && y <= TIMER_BUTTON_BOTTOM) {
            timer_pause_or_resume();
            timer_refresh(window);
            return 0;
        }
        if (x >= TIMER_DONE_LEFT && x <= TIMER_DONE_RIGHT
            && y >= TIMER_BUTTON_TOP && y <= TIMER_BUTTON_BOTTOM) {
            DestroyWindow(window);
            return 0;
        }
        return 0;
    }

    case WM_KEYDOWN:
        if (w_param == VK_ESCAPE) {
            DestroyWindow(window);
            return 0;
        }
        if (w_param == VK_SPACE) {
            timer_pause_or_resume();
            timer_refresh(window);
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
                             CW_USEDEFAULT, CW_USEDEFAULT,
                             TIMER_WINDOW_WIDTH, TIMER_WINDOW_HEIGHT,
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

        TranslateMessage(&message);
        DispatchMessageA(&message);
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
