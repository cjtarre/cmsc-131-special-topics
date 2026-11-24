#include <windows.h>
#include <stdio.h>
#include "game.h"
#include "report.h"

#define ID_START 100
#define ID_OPEN 101
#define ID_BACK 102
#define ID_CASE_BASE 200
#define ID_BRIDGE 300
#define ID_REPORT 301

static TleGame game;
static HINSTANCE app_instance;
static HFONT ui_font;
static HBRUSH background;
static HWND children[24];
static size_t child_count;

static HWND control(HWND parent, const char *type, const char *text,
                    DWORD style, int x, int y, int width, int height, int id)
{
    HWND child = CreateWindowExA(0, type, text, WS_CHILD | WS_VISIBLE | style,
                                x, y, width, height, parent,
                                (HMENU)(INT_PTR)id, app_instance, NULL);
    if (child != NULL) {
        SendMessageA(child, WM_SETFONT, (WPARAM)ui_font, TRUE);
        children[child_count++] = child;
    }
    return child;
}

static void label(HWND window, const char *text, int y, int height)
{
    control(window, "STATIC", text, SS_LEFT, 36, y, 790, height, 0);
}

static void button(HWND window, const char *text, int y, int id)
{
    control(window, "BUTTON", text, WS_TABSTOP | BS_PUSHBUTTON,
            36, y, 330, 40, id);
}

static void render(HWND window)
{
    size_t index;
    char title[160];
    for (index = 0; index < child_count; ++index) {
        DestroyWindow(children[index]);
    }
    child_count = 0;
    InvalidateRect(window, NULL, TRUE);
    label(window, "THE LAST ENTRY", 28, 36);
    switch (game.screen) {
    case TLE_MENU:
        label(window, "C + NASM starter\r\nThree case slots and a working build entry point.", 90, 70);
        button(window, "Begin Investigation", 200, ID_START);
        break;
    case TLE_ASSIGNMENT:
        label(window, "Confidential assignment\r\n\r\nTODO: sealed folder and Campus Records Office memorandum.", 90, 130);
        button(window, "Open Case Archive", 260, ID_OPEN);
        button(window, "Main Menu", 312, ID_BACK);
        break;
    case TLE_ARCHIVE:
        label(window, "Choose a case. Content is pending for all three cases.", 90, 50);
        for (index = 0; index < tle_case_count(); ++index) {
            const TleCaseInfo *entry = tle_case_at(index);
            button(window, entry->title, 170 + (int)index * 56, ID_CASE_BASE + (int)index);
        }
        button(window, "Main Menu", 380, ID_BACK);
        break;
    case TLE_BRIEFING:
        snprintf(title, sizeof(title), "Case %02d - %s", game.active_case->id, game.active_case->title);
        label(window, title, 90, 40);
        label(window, game.active_case->focus, 145, 55);
        label(window, "TODO: briefing, evidence archive, interviews, linking,\r\nfollow-up reveal, final argument, and Case Report.\r\n\r\nThe bridge button calls the actual NASM stub.\r\nIt should report Pending implementation.", 220, 160);
        button(window, "Check C/NASM Bridge", 400, ID_BRIDGE);
        button(window, "Report Module Status", 452, ID_REPORT);
        button(window, "Case Archive", 504, ID_OPEN);
        break;
    default:
        label(window, "This screen is pending implementation.", 90, 50);
        button(window, "Main Menu", 200, ID_BACK);
        break;
    }
}

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_CREATE:
        render(window);
        return 0;
    case WM_CTLCOLORSTATIC:
        SetTextColor((HDC)wparam, RGB(237, 227, 210));
        SetBkColor((HDC)wparam, RGB(30, 30, 33));
        return (LRESULT)background;
    case WM_COMMAND: {
        int id = LOWORD(wparam);
        if (id == ID_BRIDGE) {
            const TleClaim claim = {1, TLE_ENTRY, 1, 1, 540, 600, 0, 1};
            const TleEvidence evidence = {1, TLE_ENTRY, 1, 1, 582, 582, 0, 0};
            int32_t result = tle_evaluate_link_asm(&claim, &evidence);
            MessageBoxA(window, tle_result_name(result), "C/NASM Bridge", MB_OK);
            return 0;
        }
        if (id == ID_REPORT) {
            char error[160];
            tle_report_save(&game, NULL, error, sizeof(error));
            MessageBoxA(window, error, "Report Module", MB_OK);
            return 0;
        }
        if (id == ID_START) {
            game.screen = TLE_ASSIGNMENT;
        } else if (id == ID_OPEN) {
            game.screen = TLE_ARCHIVE;
        } else if (id == ID_BACK) {
            tle_game_init(&game);
        } else if (id >= ID_CASE_BASE && id < ID_CASE_BASE + (int)tle_case_count()) {
            tle_game_select_case(&game, (size_t)(id - ID_CASE_BASE));
        } else {
            return DefWindowProcA(window, message, wparam, lparam);
        }
        render(window);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    default:
        return DefWindowProcA(window, message, wparam, lparam);
    }
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show)
{
    WNDCLASSA window_class = {0};
    HWND window;
    MSG message;
    int received;
    (void)previous;
    (void)command_line;
    app_instance = instance;
    tle_game_init(&game);
    background = CreateSolidBrush(RGB(30, 30, 33));
    ui_font = CreateFontA(-19, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                          CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI");
    window_class.lpfnWndProc = window_proc;
    window_class.hInstance = instance;
    window_class.lpszClassName = "LastEntryStarter";
    window_class.hCursor = LoadCursor(NULL, IDC_ARROW);
    window_class.hbrBackground = background;
    if (!RegisterClassA(&window_class)) {
        return 1;
    }
    window = CreateWindowExA(0, window_class.lpszClassName, "The Last Entry - Starter",
                             WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                             CW_USEDEFAULT, CW_USEDEFAULT, 900, 650,
                             NULL, NULL, instance, NULL);
    if (window == NULL) {
        return 1;
    }
    ShowWindow(window, show);
    while ((received = GetMessageA(&message, NULL, 0, 0)) > 0) {
        if (!IsDialogMessageA(window, &message)) {
            TranslateMessage(&message);
            DispatchMessageA(&message);
        }
    }
    DeleteObject(ui_font);
    DeleteObject(background);
    return received < 0 ? 1 : (int)message.wParam;
}
