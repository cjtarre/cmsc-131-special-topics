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
#define ID_SMALL      1006
#define ID_NORMAL     1007
#define ID_LARGE      1008
#define ID_PRESETS_CARD 1010
#define ID_EXACT_CARD 1011
#define ID_PREVIEW    1009
#define DISPLAY_WIDTH 460
#define DISPLAY_HEIGHT 550
#define DISPLAY_CLASS L"TLE_DisplaySettings"

/* The draft belongs to this modal dialog; it is applied only on Apply. */
typedef struct {
    const TleFeatureContext *context;
    HWND size_combo;
    HWND contrast_check;
    HBRUSH background_brush;
    HBRUSH panel_brush;
    int draft_size;
    int draft_contrast;
} DisplayDialogState;

/* Keep the last applied settings for later openings during this app session. */
static int applied_size = 18;
static int applied_contrast;

/* Presets are shortcuts for size only. Custom pixel values clear their selection. */
static void sync_presets(DisplayDialogState *state)
{
    HWND dialog = GetParent(state->size_combo);
    HWND preview = GetDlgItem(dialog, ID_PREVIEW);
    if (preview) InvalidateRect(preview, NULL, FALSE);
    const int ids[] = {ID_SMALL, ID_NORMAL, ID_LARGE};
    const int sizes[] = {14, 18, 22};
    for (int i = 0; i < 3; i++)
        SendMessageW(GetDlgItem(dialog, ids[i]), BM_SETCHECK,
                     state->draft_size == sizes[i] ? BST_CHECKED : BST_UNCHECKED, 0);
}

/* Copy the current control values into the temporary draft. */
static void update_draft(DisplayDialogState *state)
{
    int selected = (int)SendMessageW(state->size_combo, CB_GETCURSEL, 0, 0);
    if (selected >= 0 && selected <= 8)
        state->draft_size = selected + 14;

    state->draft_contrast =
        SendMessageW(state->contrast_check, BM_GETCHECK, 0, 0) == BST_CHECKED;
    sync_presets(state);
}

/* Restore defaults in the draft; the player still has to press Apply. */
static void set_defaults(DisplayDialogState *state)
{
    state->draft_size = 18;
    state->draft_contrast = 0;
    SendMessageW(state->size_combo, CB_SETCURSEL, 18 - 14, 0);
    SendMessageW(state->contrast_check, BM_SETCHECK, BST_UNCHECKED, 0);
    sync_presets(state);
}

/* Preview uses only the temporary draft. No callback or game-state writes. */
static void draw_display_preview(const DRAWITEMSTRUCT *item, const DisplayDialogState *state)
{
    HDC dc = item->hDC;
    RECT bounds = item->rcItem;
    int hc = state->draft_contrast;
    COLORREF bg = hc ? RGB(0,0,0) : RGB(17,23,25);
    COLORREF panel = hc ? RGB(32,32,32) : RGB(30,41,44);
    COLORREF fg = hc ? RGB(255,255,255) : RGB(243,239,231);
    COLORREF accent = hc ? RGB(255,230,0) : RGB(211,178,124);
    HBRUSH brush = CreateSolidBrush(bg);
    FillRect(dc, &bounds, brush); DeleteObject(brush);
    RECT card = {bounds.left+12,bounds.top+32,bounds.right-12,bounds.bottom-45};
    brush=CreateSolidBrush(panel);FillRect(dc,&card,brush);DeleteObject(brush);
    brush=CreateSolidBrush(accent);FrameRect(dc,&card,brush);DeleteObject(brush);
    HFONT small=CreateFontW(-13,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    HFONT sample=CreateFontW(-state->draft_size,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    HGDIOBJ previous=SelectObject(dc,small);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,fg);
    RECT caption={bounds.left+12,bounds.top+8,bounds.right-12,bounds.top+28};
    DrawTextW(dc,L"PREVIEW - changes apply only after Apply",-1,&caption,DT_LEFT|DT_SINGLELINE|DT_NOPREFIX);
    RECT tag={card.left+10,card.top+6,card.right-10,card.top+25};
    SetTextColor(dc,accent);DrawTextW(dc,L"SELECTED STATEMENT",-1,&tag,DT_LEFT|DT_SINGLELINE);
    SelectObject(dc,sample);SetTextColor(dc,fg);
    RECT statement={card.left+10,card.top+29,card.right-10,card.bottom-5};
    DrawTextW(dc,L"I left the lab before the last entry.",-1,&statement,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);
    RECT button={bounds.left+12,bounds.bottom-35,bounds.right-12,bounds.bottom-8};
    brush=CreateSolidBrush(hc?RGB(255,255,255):accent);FillRect(dc,&button,brush);DeleteObject(brush);
    SelectObject(dc,small);SetTextColor(dc,RGB(0,0,0));
    DrawTextW(dc,L"SAMPLE PRIMARY BUTTON",-1,&button,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    SelectObject(dc,previous);DeleteObject(small);DeleteObject(sample);
}

/* Owned brushes are released when this settings window closes. */
static void draw_settings_control(const DRAWITEMSTRUCT *item)
{
    HDC dc=item->hDC;RECT r=item->rcItem;
    int section=item->CtlID==ID_PRESETS_CARD || item->CtlID==ID_EXACT_CARD;
    int primary=item->CtlID==ID_APPLY;
    COLORREF bg=primary?RGB(211,178,124):RGB(30,41,44);
    COLORREF fg=primary?RGB(17,23,25):RGB(243,239,231);
    HBRUSH brush=CreateSolidBrush(bg);FillRect(dc,&r,brush);DeleteObject(brush);
    brush=CreateSolidBrush(section?RGB(53,68,70):RGB(211,178,124));
    FrameRect(dc,&r,brush);DeleteObject(brush);
    HGDIOBJ old=SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,section?RGB(211,178,124):fg);
    wchar_t caption[80];GetWindowTextW(item->hwndItem,caption,80);
    if(section){r.left+=14;r.top+=9;r.bottom=r.top+22;}
    else if(item->itemState&ODS_SELECTED)OffsetRect(&r,1,1);
    DrawTextW(dc,caption,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|(section?DT_LEFT:DT_CENTER));
    if(!section && (item->itemState&ODS_FOCUS)){
        r=item->rcItem;InflateRect(&r,-4,-4);DrawFocusRect(dc,&r);
    }
    SelectObject(dc,old);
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

        state->background_brush=CreateSolidBrush(RGB(17,23,25));
        state->panel_brush=CreateSolidBrush(RGB(30,41,44));
        if(!state->background_brush || !state->panel_brush)return -1;
        HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        HWND presets_box = CreateWindowExW(0, L"STATIC", L"QUICK PRESETS",
            WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
            20, 15, 400, 100, hwnd, (HMENU)(INT_PTR)ID_PRESETS_CARD, NULL, NULL);
        const wchar_t *names[] = {L"Small (14 px)", L"Default (18 px)", L"Large (22 px)"};
        HWND presets[3];
        for (int i = 0; i < 3; i++)
            presets[i] = CreateWindowExW(0, L"BUTTON", names[i],
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_CHECKBOX | BS_PUSHLIKE,
                34 + i * 128, 48, 120, 36, hwnd,
                (HMENU)(INT_PTR)(ID_SMALL + i), NULL, NULL);
        HWND exact_box = CreateWindowExW(0, L"STATIC", L"EXACT SIZE AND CONTRAST",
            WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
            20, 130, 400, 115, hwnd, (HMENU)(INT_PTR)ID_EXACT_CARD, NULL, NULL);
        HWND size_label = CreateWindowExW(
            0, L"STATIC", L"Text size:", WS_CHILD | WS_VISIBLE,
            34, 162, 120, 25, hwnd, NULL, NULL, NULL);

        state->size_combo = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                CBS_DROPDOWNLIST | WS_VSCROLL,
            180, 159, 210, 220, hwnd, (HMENU)(INT_PTR)ID_SIZE, NULL, NULL);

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
            34, 202, 330, 25, hwnd, (HMENU)(INT_PTR)ID_CONTRAST, NULL, NULL);
        SendMessageW(state->contrast_check, BM_SETCHECK,
                     state->draft_contrast ? BST_CHECKED : BST_UNCHECKED, 0);

        CreateWindowExW(0, L"STATIC", L"Display preview",
            WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
            20, 260, 400, 180, hwnd, (HMENU)(INT_PTR)ID_PREVIEW, NULL, NULL);
        HWND apply_button = CreateWindowExW(
            0, L"BUTTON", L"Apply",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            34, 465, 120, 32, hwnd, (HMENU)(INT_PTR)ID_APPLY, NULL, NULL);
        HWND defaults_button = CreateWindowExW(
            0, L"BUTTON", L"Restore Defaults", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            164, 465, 126, 32, hwnd, (HMENU)(INT_PTR)ID_DEFAULTS, NULL, NULL);
        HWND cancel_button = CreateWindowExW(
            0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            300, 465, 110, 32, hwnd, (HMENU)(INT_PTR)ID_CANCEL, NULL, NULL);

        HWND controls[] = { presets_box, presets[0], presets[1], presets[2], exact_box, size_label, state->size_combo,
                            state->contrast_check, apply_button,
                            defaults_button, cancel_button };
        for (size_t i = 0; i < sizeof(controls) / sizeof(controls[0]); ++i)
            if (controls[i])
                SendMessageW(controls[i], WM_SETFONT, (WPARAM)font, TRUE);
        sync_presets(state);
        return 0;
    }

    case WM_COMMAND:
        /* Selection changes update only the draft; Apply commits it to the game. */
        if (!state) return 0;
        switch (LOWORD(wParam)) {
        case ID_SMALL:
        case ID_NORMAL:
        case ID_LARGE:
            state->draft_size = 14 + 4 * (LOWORD(wParam) - ID_SMALL);
            SendMessageW(state->size_combo, CB_SETCURSEL, state->draft_size - 14, 0);
            sync_presets(state);
            return 0;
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
        case IDCANCEL:
        case ID_CANCEL:
            DestroyWindow(hwnd);
            return 0;
        }
        break;

    case WM_ERASEBKGND:
        if(state && state->background_brush){
            RECT client;GetClientRect(hwnd,&client);
            FillRect((HDC)wParam,&client,state->background_brush);return 1;
        }
        break;
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLORBTN:
    case WM_CTLCOLORLISTBOX:
        if(state && state->panel_brush){
            SetTextColor((HDC)wParam,RGB(243,239,231));
            SetBkColor((HDC)wParam,RGB(30,41,44));
            return (LRESULT)state->panel_brush;
        }
        break;
    case WM_DRAWITEM:
        if (state && ((DRAWITEMSTRUCT *)lParam)->CtlID == ID_PREVIEW) {
            draw_display_preview((const DRAWITEMSTRUCT *)lParam, state);
            return TRUE;
        }
        if(state){draw_settings_control((const DRAWITEMSTRUCT *)lParam);return TRUE;}
        break;
    case WM_DESTROY:
        if(state){
            if(state->background_brush)DeleteObject(state->background_brush);
            if(state->panel_brush)DeleteObject(state->panel_brush);
            state->background_brush=NULL;state->panel_brush=NULL;
        }
        return 0;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

static int display_move_focus(HWND dialog, int backwards)
{
    HWND current = GetFocus();
    HWND next = (current == dialog || !IsChild(dialog, current))
        ? GetDlgItem(dialog, ID_SIZE)
        : GetNextDlgTabItem(dialog, current, backwards != 0);
    if (!next) return 0;
    SetFocus(next);
    return GetFocus() == next;
}

static int display_dialog_key(HWND dialog, MSG *message)
{
    if (message->hwnd != dialog && !IsChild(dialog, message->hwnd)) return 0;
    if (message->message == WM_KEYDOWN && message->wParam == VK_ESCAPE) {
        SendMessageW(dialog, WM_COMMAND, ID_CANCEL, 0);
        return 1;
    }
    if (message->message == WM_KEYDOWN && message->wParam == VK_TAB)
        return display_move_focus(dialog, (GetKeyState(VK_SHIFT) & 0x8000) != 0);
    return IsDialogMessageW(dialog, message) != 0;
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
            ((parent_rect.right - parent_rect.left) - DISPLAY_WIDTH) / 2;
        y = parent_rect.top +
            ((parent_rect.bottom - parent_rect.top) - DISPLAY_HEIGHT) / 2;
    }

    /* Create the owned settings window centered over the game when possible. */
    HWND dialog = CreateWindowExW(
        WS_EX_DLGMODALFRAME, DISPLAY_CLASS, L"Display Settings",
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        x, y, DISPLAY_WIDTH, DISPLAY_HEIGHT, context->parent, NULL, instance, &state);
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
        if (!display_dialog_key(dialog, &msg)) {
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
/* The game shell renders the modal; this module owns saved preferences. */
void tle_display_begin(TleDisplayDraft *draft)
{
    if (!draft) return;
    draft->text_size=applied_size;draft->high_contrast=applied_contrast;
}
void tle_display_defaults(TleDisplayDraft *draft)
{
    if (!draft) return;
    draft->text_size=18;draft->high_contrast=0;
}
int tle_display_apply(const TleFeatureContext *context, const TleDisplayDraft *draft)
{
    if (!context || !context->apply_display || !draft || draft->text_size<14 || draft->text_size>22 ||
        (draft->high_contrast!=0 && draft->high_contrast!=1))return 0;
    context->apply_display(draft->text_size,draft->high_contrast);
    applied_size=draft->text_size;applied_contrast=draft->high_contrast;
    return 1;
}
