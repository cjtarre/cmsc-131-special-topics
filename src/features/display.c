#include "tle_features.h"

/* INVESTIGATOR TOOL: Display settings
   Build: make FEATURE_DISPLAY=1
   Read: CONTRIBUTING.md -> Display settings.

   Goal: open a dialog with text-size choices (14-22), a high-contrast
   checkbox, Apply, and Cancel. The sidebar already calls this function.

   Your edit scope: src/features/display.c only.
   Read other files for context, but leave main.c, registry.c, shared
   headers, Makefile, case data, game/report code, assembly, and other
   members' feature files unchanged. If you need a helper/test file or
   a shared-code change, discuss it with Christie before including it.
   Describe the needed integration in your pull request.

   Suggested steps:
   1. Keep the last applied preferences in this module. Initial defaults
      match the game: text size 18 and high contrast off.
   2. Copy those preferences into a temporary dialog draft on opening.
      Changing a control should update the draft, not the game yet.
   3. On Apply, validate size and check context->apply_display is non-NULL.
      Call context->apply_display(size, contrast), remember the applied
      preferences, and close. The shared callback redraws the main view.
   4. Cancel/Close discards the draft. Defaults can restore 18/off in the
      draft; apply them only when the player chooses Apply.

   Use the existing callback rather than editing main.c or its fonts.
   Keep links, case progress, and unfinished comparisons intact.
   Check: Apply, Cancel, reopen, Defaults, and repeated changes. Inspect
   evidence, interviews, endings, and the report at the largest size. */

/* Control IDs let WM_COMMAND identify which setting or button changed. */
#define ID_SIZE       1001
#define ID_CONTRAST   1002
#define ID_APPLY      1003
#define ID_CANCEL     1004
#define ID_DEFAULTS   1005
#define DISPLAY_CLASS L"TLE_DisplaySettings"

/* The draft belongs to this modal dialog; it is applied only on Apply. */
typedef struct {
    const TleFeatureContext *context;
    HWND size_combo;
    HWND contrast_check;
    int draft_size;
    int draft_contrast;
} DisplayDialogState;

/* Keep the last applied settings for later openings during this app session. */
static int applied_size = 18;
static int applied_contrast;

/* Copy the current control values into the temporary draft. */
static void update_draft(DisplayDialogState *state)
{
    int selected = (int)SendMessageW(state->size_combo, CB_GETCURSEL, 0, 0);
    if (selected >= 0 && selected <= 8)
        state->draft_size = selected + 14;

    state->draft_contrast =
        SendMessageW(state->contrast_check, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

/* Restore defaults in the draft; the player still has to press Apply. */
static void set_defaults(DisplayDialogState *state)
{
    state->draft_size = 18;
    state->draft_contrast = 0;
    SendMessageW(state->size_combo, CB_SETCURSEL, 18 - 14, 0);
    SendMessageW(state->contrast_check, BM_SETCHECK, BST_UNCHECKED, 0);
}

static LRESULT CALLBACK display_window_proc(HWND hwnd, UINT message,
                                             WPARAM wParam, LPARAM lParam)
{
    DisplayDialogState *state = (DisplayDialogState *)
        GetWindowLongPtrW(hwnd, GWLP_USERDATA);

    switch (message) {
    case WM_NCCREATE: {
        /* Save the caller-owned state while the modal message loop is active. */
        CREATESTRUCTW *create_info = (CREATESTRUCTW *)lParam;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          (LONG_PTR)create_info->lpCreateParams);
        return TRUE;
    }

    case WM_CREATE: {
        /* Build standard Windows controls so the system supplies their styling. */
        state = (DisplayDialogState *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
        if (!state) return -1;

        HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        HWND size_label = CreateWindowExW(
            0, L"STATIC", L"Text size:", WS_CHILD | WS_VISIBLE,
            25, 25, 120, 25, hwnd, NULL, NULL, NULL);

        state->size_combo = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                CBS_DROPDOWNLIST | WS_VSCROLL,
            150, 22, 190, 220, hwnd, (HMENU)(INT_PTR)ID_SIZE, NULL, NULL);

        for (int size = 14; size <= 22; ++size) {
            wchar_t label[16];
            wsprintfW(label, L"%d px", size);
            SendMessageW(state->size_combo, CB_ADDSTRING, 0, (LPARAM)label);
        }
        SendMessageW(state->size_combo, CB_SETCURSEL,
                     state->draft_size - 14, 0);

        state->contrast_check = CreateWindowExW(
            0, L"BUTTON", L"Enable high contrast",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
            25, 70, 220, 25, hwnd, (HMENU)(INT_PTR)ID_CONTRAST, NULL, NULL);
        SendMessageW(state->contrast_check, BM_SETCHECK,
                     state->draft_contrast ? BST_CHECKED : BST_UNCHECKED, 0);

        HWND apply_button = CreateWindowExW(
            0, L"BUTTON", L"Apply",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
            45, 135, 100, 32, hwnd, (HMENU)(INT_PTR)ID_APPLY, NULL, NULL);
        HWND defaults_button = CreateWindowExW(
            0, L"BUTTON", L"Defaults", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            155, 135, 100, 32, hwnd, (HMENU)(INT_PTR)ID_DEFAULTS, NULL, NULL);
        HWND cancel_button = CreateWindowExW(
            0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
            265, 135, 100, 32, hwnd, (HMENU)(INT_PTR)ID_CANCEL, NULL, NULL);

        HWND controls[] = { size_label, state->size_combo,
                            state->contrast_check, apply_button,
                            defaults_button, cancel_button };
        for (int i = 0; i < 6; ++i)
            if (controls[i])
                SendMessageW(controls[i], WM_SETFONT, (WPARAM)font, TRUE);
        return 0;
    }

    case WM_COMMAND:
        /* Selection changes update only the draft; Apply commits it to the game. */
        if (!state) return 0;
        switch (LOWORD(wParam)) {
        case ID_SIZE:
            if (HIWORD(wParam) == CBN_SELCHANGE) update_draft(state);
            return 0;
        case ID_CONTRAST:
            if (HIWORD(wParam) == BN_CLICKED) update_draft(state);
            return 0;
        case ID_DEFAULTS:
            set_defaults(state);
            return 0;
        case ID_APPLY:
            update_draft(state);
            if (state->draft_size < 14 || state->draft_size > 22) {
                MessageBoxW(hwnd, L"Select a text size between 14 and 22.",
                            L"Invalid text size", MB_OK | MB_ICONWARNING);
                return 0;
            }
            if (!state->context || !state->context->apply_display) {
                MessageBoxW(hwnd, L"The display settings callback is unavailable.",
                            L"Display settings", MB_OK | MB_ICONERROR);
                return 0;
            }
            state->context->apply_display(state->draft_size,
                                          state->draft_contrast);
            applied_size = state->draft_size;
            applied_contrast = state->draft_contrast;
            DestroyWindow(hwnd);
            return 0;
        case ID_CANCEL:
            DestroyWindow(hwnd);
            return 0;
        }
        break;

    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

void tle_feature_display(const TleFeatureContext *context)
{
    if (!context) return;

    /* Register the window class once; later calls reuse the same class. */
    HINSTANCE instance = GetModuleHandleW(NULL);
    WNDCLASSEXW wc = { 0 };
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = display_window_proc;
    wc.hInstance = instance;
    wc.lpszClassName = DISPLAY_CLASS;
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);

    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return;

    /* Initialize this opening from the most recently applied preferences. */
    DisplayDialogState state = { 0 };
    state.context = context;
    state.draft_size = applied_size;
    state.draft_contrast = applied_contrast;

    int x = CW_USEDEFAULT;
    int y = CW_USEDEFAULT;
    RECT parent_rect;
    if (context->parent && GetWindowRect(context->parent, &parent_rect)) {
        x = parent_rect.left +
            ((parent_rect.right - parent_rect.left) - 420) / 2;
        y = parent_rect.top +
            ((parent_rect.bottom - parent_rect.top) - 220) / 2;
    }

    /* Create the owned settings window centered over the game when possible. */
    HWND dialog = CreateWindowExW(
        WS_EX_DLGMODALFRAME, DISPLAY_CLASS, L"Display Settings",
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        x, y, 420, 220, context->parent, NULL, instance, &state);
    if (!dialog) return;

    /* Disable the game while the settings window is open, then run its loop. */
    if (context->parent) EnableWindow(context->parent, FALSE);
    ShowWindow(dialog, SW_SHOW);
    UpdateWindow(dialog);
    SetFocus(state.size_combo);

    MSG msg;
    while (IsWindow(dialog)) {
        BOOL result = GetMessageW(&msg, NULL, 0, 0);
        if (result <= 0) {
            if (result == 0) PostQuitMessage((int)msg.wParam);
            break;
        }
        if (!IsDialogMessageW(dialog, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    /* Restore interaction with the game after the dialog closes. */
    if (IsWindow(dialog)) DestroyWindow(dialog);
    if (context->parent) {
        EnableWindow(context->parent, TRUE);
        SetForegroundWindow(context->parent);
    }
}