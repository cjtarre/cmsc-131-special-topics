#include "tle_features.h"

/* INVESTIGATOR TOOL: Search clues
   Build: make FEATURE_SEARCH=1
   Read: CONTRIBUTING.md -> Evidence search and filters.

   Goal: open a small window with a keyword box, record-type filter,
   results list, and a read-only clue preview. The sidebar already calls
   this function; replace the placeholder below with your window.

   Your edit scope: src/features/search.c only.
   Read other files for context, but leave main.c, registry.c, shared
   headers, Makefile, case data, game/report code, assembly, and other
   members' feature files unchanged. If you need a helper/test file or
   a shared-code change, discuss it with Christie before including it.
   Describe the needed integration in your pull request.

   Suggested steps:
   1. Check context, context->game, active_case, and its content first.
   2. Walk the current case's evidence array. For each ID, call
      tle_case_evidence(active_case, id, game->reveal_unlocked).
      Only include non-NULL results, so locked clues stay hidden.
   3. Match the keyword against title/text without ASCII case sensitivity.
      An empty keyword shows every available clue of the selected type.
   4. Store each result's record ID as list item data. Resolve that ID
      again when selected; a filtered row number is not a record ID.
   5. Show the selected clue's text and an empty-state message if no match.

   Keep the search local to this window. Do not unlock clues, create
   findings, or change the main board selection. A modal window is fine.
   Check: empty query, mixed case, no matches, type filters, and locked
   clues before/after the reveal. Try all three cases.
*/

#include <stdio.h>
#include <string.h>

#define SEARCH_W 660
#define SEARCH_H 516
#define MARGIN 14
#define GAP 10

#define ID_LIST 101
#define ID_STATUS 102
#define ID_PREVIEW 103
#define ID_CLOSE 104
#define ID_QUERY 105
#define ID_QUERY_LABEL 106
#define ID_KIND 107
#define ID_KIND_LABEL 108

#define QUERY_Y MARGIN
#define KIND_Y (QUERY_Y + 28 + GAP)
#define LIST_Y (KIND_Y + 28 + GAP)
#define STATUS_Y (LIST_Y + 180 + GAP)
#define PREVIEW_Y (STATUS_Y + 22 + GAP)

static const char SEARCH_WND_CLASS[] = "TleEvidenceSearchWindow";

static const COLORREF C_BG = RGB(21, 29, 31);
static const COLORREF C_PANEL = RGB(30, 41, 44);
static const COLORREF C_WHITE = RGB(243, 239, 231);
static const COLORREF C_MUTED = RGB(163, 177, 176);

typedef struct {
    HWND owner;
    HWND list;
    HWND preview;
    HWND status;
    HWND query;
    HWND kind;
    HBRUSH bg_brush;
    HBRUSH panel_brush;
    HFONT font;
    const TleCaseInfo *case_info;
    int reveal_unlocked;
    int shown;
    /* 0 = all kinds; 1-3 mirror TleRecordKind. */
    int kind_filter;
    char query_text[256];
} SearchState;

static const char *kind_name(int32_t kind)
{
    switch (kind) {
    case TLE_PRESENCE: return "Presence";
    case TLE_ENTRY: return "Entry";
    case TLE_IDENTITY: return "Identity";
    default: return "Unknown";
    }
}

static char ascii_lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

/* Case-insensitive ASCII substring search; an empty needle matches at the
   start so an empty query shows every clue. */
static const char *find_ci(const char *haystack, const char *needle)
{
    size_t n = strlen(needle);
    if (n == 0) {
        return haystack;
    }
    for (const char *h = haystack; *h; ++h) {
        size_t i = 0;
        while (i < n && h[i] && ascii_lower(h[i]) == ascii_lower(needle[i])) {
            ++i;
        }
        if (i == n) {
            return h;
        }
    }
    return NULL;
}

/* Standard Win32 EDIT controls need CRLF for hard line breaks. Preserve
   existing CRLF pairs and normalize bare LF/CR from authored clue text. */
static void edit_line_breaks(const char *source, char *dest, size_t capacity)
{
    size_t used = 0;
    if (!capacity) return;
    while (*source) {
        if (*source == '\r' || *source == '\n') {
            if (used + 2 >= capacity) break;
            if (*source == '\r' && source[1] == '\n') ++source;
            dest[used++] = '\r';
            dest[used++] = '\n';
        } else {
            if (used + 1 >= capacity) break;
            dest[used++] = *source;
        }
        ++source;
    }
    dest[used] = '\0';
}

static void clear_preview(SearchState *st)
{
    if (!st->preview) return;
    SetWindowTextA(st->preview, "");
    RedrawWindow(st->preview, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
}

static void show_available_status(SearchState *st)
{
    char msg[96];
    if (st->shown == 0) {
        snprintf(msg, sizeof(msg), (st->query_text[0] || st->kind_filter)
                 ? "No clues match the current filters."
                 : "No clues are available in this case yet.");
    } else {
        snprintf(msg, sizeof(msg),
                 "%d clues shown - searching titles and clue text.", st->shown);
    }
    SetWindowTextA(st->status, msg);
}

/* The list stores record IDs, not row numbers, so a selection always
   resolves back to the record it was built from. */
static void show_selected(SearchState *st)
{
    LRESULT sel = SendMessageA(st->list, LB_GETCURSEL, 0, 0);
    if (sel == LB_ERR) {
        clear_preview(st);
        show_available_status(st);
        return;
    }
    LRESULT id = SendMessageA(st->list, LB_GETITEMDATA, (WPARAM)sel, 0);
    const TleEvidenceCard *card = tle_case_evidence(st->case_info, (int32_t)id,
                                                    st->reveal_unlocked);
    if (!card) {
        clear_preview(st);
        SetWindowTextA(st->status, "That clue is not available yet.");
        return;
    }
    char text[8192];
    snprintf(text, sizeof(text), "%s\n%s record\n\n%s",
             card->title, kind_name(card->record.kind), card->text);
    char edit_text[sizeof(text) * 2];
    edit_line_breaks(text, edit_text, sizeof(edit_text));
    SetWindowTextA(st->preview, edit_text);
    RedrawWindow(st->preview, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
    char msg[96];
    if (st->query_text[0]) {
        snprintf(msg, sizeof(msg), "Keyword found in %s - reading %s record.",
                 find_ci(card->title, st->query_text) ? "title" : "clue text",
                 kind_name(card->record.kind));
    } else {
        snprintf(msg, sizeof(msg), "Reading the selected %s record.",
                 kind_name(card->record.kind));
    }
    SetWindowTextA(st->status, msg);
}

static void refresh_results(SearchState *st)
{
    const TleCaseContent *content = st->case_info->content;
    GetWindowTextA(st->query, st->query_text, sizeof(st->query_text));
    SendMessageA(st->list, WM_SETREDRAW, FALSE, 0);
    SendMessageA(st->list, LB_RESETCONTENT, 0, 0);
    st->shown = 0;
    for (size_t i = 0; i < content->evidence_count; ++i) {
        const TleEvidenceCard *card = tle_case_evidence(st->case_info,
                                                        content->evidence[i].record.id,
                                                        st->reveal_unlocked);
        if (!card) {
            continue;
        }
        if (st->kind_filter != 0 && card->record.kind != st->kind_filter) {
            continue;
        }
        if (!find_ci(card->title, st->query_text) &&
            !find_ci(card->text, st->query_text)) {
            continue;
        }
        LRESULT index = SendMessageA(st->list, LB_ADDSTRING, 0, (LPARAM)card->title);
        if (index == LB_ERR) {
            continue;
        }
        SendMessageA(st->list, LB_SETITEMDATA, (WPARAM)index, (LPARAM)card->record.id);
        ++st->shown;
    }
    SendMessageA(st->list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->list, NULL, TRUE);
    clear_preview(st);
    show_available_status(st);
}

static void set_font(HWND control, HFONT font)
{
    SendMessageA(control, WM_SETFONT, (WPARAM)font, TRUE);
}

static LRESULT CALLBACK search_proc(HWND window, UINT msg, WPARAM wp, LPARAM lp)
{
    SearchState *st = (SearchState *)(LONG_PTR)GetWindowLongPtrA(window, 0);
    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCTA *cs = (CREATESTRUCTA *)lp;
        st = (SearchState *)cs->lpCreateParams;
        SetWindowLongPtrA(window, 0, (LONG_PTR)st);
        st->font = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               DEFAULT_PITCH, L"Segoe UI");
        st->bg_brush = CreateSolidBrush(C_BG);
        st->panel_brush = CreateSolidBrush(C_PANEL);
        HWND query_label = CreateWindowExA(0, "STATIC", "Search",
                                           WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                                           MARGIN, QUERY_Y, 60, 28,
                                           window, (HMENU)(LONG_PTR)ID_QUERY_LABEL,
                                           cs->hInstance, NULL);
        st->query = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                                    WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                                    ES_AUTOHSCROLL,
                                    MARGIN + 60 + GAP, QUERY_Y,
                                    SEARCH_W - 2 * MARGIN - 60 - GAP, 28,
                                    window, (HMENU)(LONG_PTR)ID_QUERY, cs->hInstance, NULL);
        HWND kind_label = CreateWindowExA(0, "STATIC", "Record kind",
                                          WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                                          MARGIN, KIND_Y, 90, 28,
                                          window, (HMENU)(LONG_PTR)ID_KIND_LABEL,
                                          cs->hInstance, NULL);
        st->kind = CreateWindowExA(0, "COMBOBOX", "",
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                                   CBS_DROPDOWNLIST | WS_VSCROLL,
                                   MARGIN + 90 + GAP, KIND_Y, 190, 120,
                                   window, (HMENU)(LONG_PTR)ID_KIND, cs->hInstance, NULL);
        SendMessageA(st->kind, CB_ADDSTRING, 0, (LPARAM)"All records");
        SendMessageA(st->kind, CB_ADDSTRING, 0, (LPARAM)"Presence");
        SendMessageA(st->kind, CB_ADDSTRING, 0, (LPARAM)"Entry");
        SendMessageA(st->kind, CB_ADDSTRING, 0, (LPARAM)"Identity");
        SendMessageA(st->kind, CB_SETCURSEL, 0, 0);
        st->kind_filter = 0;
        st->list = CreateWindowExA(0, "LISTBOX", "",
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
                                   WS_BORDER | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                                   MARGIN, LIST_Y, SEARCH_W - 2 * MARGIN, 180,
                                   window, (HMENU)(LONG_PTR)ID_LIST, cs->hInstance, NULL);
        st->status = CreateWindowExA(0, "STATIC", "",
                                     WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                                     MARGIN, STATUS_Y, SEARCH_W - 2 * MARGIN, 22,
                                     window, (HMENU)(LONG_PTR)ID_STATUS, cs->hInstance, NULL);
        st->preview = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
                                      ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                                      MARGIN, PREVIEW_Y,
                                      SEARCH_W - 2 * MARGIN, 150,
                                      window, (HMENU)(LONG_PTR)ID_PREVIEW, cs->hInstance, NULL);
        HWND close_button = CreateWindowExA(0, "BUTTON", "Close",
                                            WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                                            BS_PUSHBUTTON,
                                            SEARCH_W - MARGIN - 90,
                                            SEARCH_H - MARGIN - 30, 90, 30,
                                            window, (HMENU)(LONG_PTR)ID_CLOSE,
                                            cs->hInstance, NULL);
        set_font(query_label, st->font);
        set_font(st->query, st->font);
        set_font(kind_label, st->font);
        set_font(st->kind, st->font);
        set_font(st->list, st->font);
        set_font(st->status, st->font);
        set_font(st->preview, st->font);
        set_font(close_button, st->font);
        refresh_results(st);
        return 0;
    }
    case WM_ERASEBKGND: {
        RECT rect;
        GetClientRect(window, &rect);
        FillRect((HDC)wp, &rect, st->bg_brush);
        return 1;
    }
    case WM_CTLCOLORSTATIC: {
        HDC hdc = (HDC)wp;
        int control_id = GetDlgCtrlID((HWND)lp);
        /* Read-only EDIT controls send WM_CTLCOLORSTATIC, not
           WM_CTLCOLOREDIT. Paint their background opaquely on every redraw. */
        SetBkMode(hdc, OPAQUE);
        if (control_id == ID_KIND || control_id == ID_PREVIEW) {
            SetBkColor(hdc, C_PANEL);
            SetTextColor(hdc, C_WHITE);
            return (LRESULT)st->panel_brush;
        }
        SetBkColor(hdc, C_BG);
        SetTextColor(hdc, control_id == ID_STATUS ? C_MUTED : C_WHITE);
        return (LRESULT)st->bg_brush;
    }
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wp;
        SetBkMode(hdc, OPAQUE);
        SetBkColor(hdc, C_PANEL);
        SetTextColor(hdc, C_WHITE);
        return (LRESULT)st->panel_brush;
    }
    case WM_COMMAND:
        if (HIWORD(wp) == EN_CHANGE && LOWORD(wp) == ID_QUERY) {
            refresh_results(st);
            return 0;
        }
        if (HIWORD(wp) == CBN_SELCHANGE && LOWORD(wp) == ID_KIND) {
            st->kind_filter = (int)SendMessageA(st->kind, CB_GETCURSEL, 0, 0);
            refresh_results(st);
            return 0;
        }
        if (HIWORD(wp) == LBN_SELCHANGE && LOWORD(wp) == ID_LIST) {
            show_selected(st);
            return 0;
        }
        if (LOWORD(wp) == IDCANCEL ||
            (HIWORD(wp) == BN_CLICKED && LOWORD(wp) == ID_CLOSE)) {
            DestroyWindow(window);
            return 0;
        }
        break;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) {
            DestroyWindow(window);
            return 0;
        }
        break;
    case WM_CLOSE:
        DestroyWindow(window);
        return 0;
    case WM_NCDESTROY:
        DeleteObject(st->font);
        DeleteObject(st->bg_brush);
        DeleteObject(st->panel_brush);
        return 0;
    default:
        break;
    }
    return DefWindowProcA(window, msg, wp, lp);
}

static ATOM ensure_class(void)
{
    static ATOM atom;
    if (!atom) {
        WNDCLASSEXA wc;
        memset(&wc, 0, sizeof(wc));
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = search_proc;
        wc.hInstance = GetModuleHandleA(NULL);
        wc.hIcon = LoadIconA(NULL, IDI_APPLICATION);
        wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
        wc.lpszClassName = SEARCH_WND_CLASS;
        wc.cbWndExtra = sizeof(LONG_PTR);
        atom = RegisterClassExA(&wc);
    }
    return atom;
}

/* This is a regular window, so move Tab focus explicitly rather than
   relying on the dialog manager to process WM_NEXTDLGCTL for us. */
static int search_move_focus(HWND window, int backwards)
{
    HWND current = GetFocus();
    HWND next = (current == window || !IsChild(window, current))
        ? GetDlgItem(window, ID_QUERY)
        : GetNextDlgTabItem(window, current, backwards != 0);
    if (!next) return 0;
    SetFocus(next);
    return GetFocus() == next;
}

/* Child controls receive keyboard input directly. Route it here before
   normal dispatch so Tab/Shift+Tab navigate and Escape closes from any field. */
static int search_dialog_key(HWND window, MSG *message)
{
    if (message->hwnd != window && !IsChild(window, message->hwnd)) return 0;
    if (message->message == WM_KEYDOWN && message->wParam == VK_ESCAPE) {
        SendMessageA(window, WM_COMMAND, IDCANCEL, 0);
        return 1;
    }
    if (message->message == WM_KEYDOWN && message->wParam == VK_TAB) {
        return search_move_focus(window, (GetKeyState(VK_SHIFT) & 0x8000) != 0);
    }
    return IsDialogMessageA(window, message) != 0;
}

void tle_feature_search(const TleFeatureContext *context)
{
    if (!context || !context->game || !context->game->active_case) {
        MessageBoxA(context ? context->parent : NULL,
                    "Open a case before searching the evidence archive.",
                    "Evidence search and filters", MB_OK | MB_ICONINFORMATION);
        return;
    }
    const TleCaseInfo *info = context->game->active_case;
    if (!info->content || !info->content->evidence) {
        MessageBoxA(context->parent, "This case has no searchable evidence yet.",
                    "Evidence search and filters", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (!ensure_class()) {
        MessageBoxA(context->parent, "The search window could not be created.",
                    "Evidence search and filters", MB_OK | MB_ICONERROR);
        return;
    }

    SearchState st;
    memset(&st, 0, sizeof(st));
    st.owner = context->parent;
    st.case_info = info;
    st.reveal_unlocked = context->game->reveal_unlocked;

    RECT client = {0, 0, SEARCH_W, SEARCH_H};
    AdjustWindowRectEx(&client, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, FALSE, 0);
    int width = client.right - client.left;
    int height = client.bottom - client.top;
    RECT owner_rect = {0, 0, 0, 0};
    if (st.owner) {
        GetWindowRect(st.owner, &owner_rect);
    }
    int x = owner_rect.left + ((owner_rect.right - owner_rect.left) - width) / 2;
    int y = owner_rect.top + ((owner_rect.bottom - owner_rect.top) - height) / 2;

    HWND window = CreateWindowExA(0, SEARCH_WND_CLASS, "Evidence search and filters",
                                  WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                                  x, y, width, height, st.owner, NULL,
                                  GetModuleHandleA(NULL), &st);
    if (!window) {
        MessageBoxA(context->parent, "The search window could not be created.",
                    "Evidence search and filters", MB_OK | MB_ICONERROR);
        return;
    }

    EnableWindow(st.owner, FALSE);
    ShowWindow(window, SW_SHOWNORMAL);
    UpdateWindow(window);
    SetFocus(st.query);

    MSG msg;
    int message_result;
    while ((message_result = GetMessageW(&msg, NULL, 0, 0)) > 0) {
        if (!search_dialog_key(window, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (!IsWindow(window)) {
            break;
        }
    }
    if (IsWindow(window)) {
        DestroyWindow(window);
    }
    EnableWindow(st.owner, TRUE);
    SetActiveWindow(st.owner);
    /* A nested modal loop must not consume the main application's quit. */
    if (message_result == 0) PostQuitMessage((int)msg.wParam);
}
