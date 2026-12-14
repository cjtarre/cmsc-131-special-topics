/* One floating Search window: filter visible evidence, show a preview, handle its own
 * keys, and sync case/reveal changes without blocking the game.
 */
#include "tle_features.h"                               /* Import tle_features.h needed by this file. */

/* INVESTIGATOR TOOL: Search clues
   Build: make FEATURE_SEARCH=1
   Read: CONTRIBUTING.md -> Evidence search and filters.

   Goal: open a small window with a keyword box, record-type filter,
   results list, and a read-only clue preview. The sidebar already calls
   this function. Search is a modeless owned window, like Notebook.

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
   findings, or change the main board selection. The game remains enabled.
   Keep one Search window, copy case/session fields, and sync through the shell.
   Check: empty query, mixed case, no matches, type filters, and locked
   clues before/after the reveal. Try all three cases.
*/

#include <stdio.h>                                      /* Import stdio.h needed by this file. */
#include <stdlib.h>                                     /* Import stdlib.h needed by this file. */
#include <windowsx.h>                                   /* Import windowsx.h needed by this file. */
#include <string.h>                                     /* Import string.h needed by this file. */

/* Define SEARCH_W for later compilation; uses of the name expand to the value/body below. */
#define SEARCH_W 660

/* Define SEARCH_H for later compilation; uses of the name expand to the value/body below. */
#define SEARCH_H 600

/* Define MARGIN for later compilation; uses of the name expand to the value/body below. */
#define MARGIN 14
/* Define GAP for later compilation; uses of the name expand to the value/body below. */
#define GAP 10

/* Define ID_LIST for later compilation; uses of the name expand to the value/body below. */
#define ID_LIST 101

/* Define ID_STATUS for later compilation; uses of the name expand to the value/body below. */
#define ID_STATUS 102

/* Define ID_PREVIEW for later compilation; uses of the name expand to the value/body below. */
#define ID_PREVIEW 103

/* Define ID_CLOSE for later compilation; uses of the name expand to the value/body below. */
#define ID_CLOSE 104

/* Define ID_QUERY for later compilation; uses of the name expand to the value/body below. */
#define ID_QUERY 105

/* Define ID_QUERY_LABEL for later compilation; uses of the name expand to the value/body below. */
#define ID_QUERY_LABEL 106

/* Define ID_KIND for later compilation; uses of the name expand to the value/body below. */
#define ID_KIND 107

/* Define ID_KIND_LABEL for later compilation; uses of the name expand to the value/body below. */
#define ID_KIND_LABEL 108

/* Define ID_SEARCH_X for later compilation; uses of the name expand to the value/body below. */
#define ID_SEARCH_X 109

/* Define QUERY_Y for later compilation; uses of the name expand to the value/body below. */
#define QUERY_Y 72

/* Define KIND_Y for later compilation; uses of the name expand to the value/body below. */
#define KIND_Y (QUERY_Y + 28 + GAP)

/* Define LIST_Y for later compilation; uses of the name expand to the value/body below. */
#define LIST_Y (KIND_Y + 28 + GAP)

/* Define STATUS_Y for later compilation; uses of the name expand to the value/body below. */
#define STATUS_Y (LIST_Y + 180 + GAP)

/* Define PREVIEW_Y for later compilation; uses of the name expand to the value/body below. */
#define PREVIEW_Y (STATUS_Y + 22 + GAP)

/* Declare or initialize the local/shared value used by the following operations. */
static const char SEARCH_WND_CLASS[] = "TleEvidenceSearchWindow";

/* Declare or initialize the local/shared value used by the following operations. */
static const COLORREF C_BG = RGB(21, 29, 31);

/* Declare or initialize the local/shared value used by the following operations. */
static const COLORREF C_PANEL = RGB(30, 41, 44);

/* Declare or initialize the local/shared value used by the following operations. */
static const COLORREF C_WHITE = RGB(243, 239, 231);

/* Declare or initialize the local/shared value used by the following operations. */
static const COLORREF C_MUTED = RGB(163, 177, 176);

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    HWND owner;
    HWND list;                                          /* Handle of the evidence result-list control. */
    HWND preview;                                       /* Handle of the read-only evidence preview. */
    /* Declare or initialize the local/shared value used by the following operations. */
    HWND status;
    HWND query;                                         /* Handle of the editable keyword control. */
    HWND kind;                                          /* Typed rule selector: Presence, Entry or Identity. */
    HBRUSH bg_brush;                                    /* Brush used to paint the tool background. */
    HBRUSH panel_brush;                                 /* Brush used to paint panel/control backgrounds. */
    /* Font resource owned/selected by this window or drawing helper. */
    HFONT font;
    /* Supply the next part of the surrounding declaration, call or data entry. */
    HFONT title_font;
    const TleCaseInfo *case_info;                       /* Read-only metadata/content for this case. */
    int reveal_unlocked;                                /* Whether the expanded case file is available. */

    /* Identifies the current investigation session so tools can detect a reset. */
    uint64_t session_id;
    /* Whether this Search state must be freed when its window is destroyed. */
    int heap_owned;
    /* Declare or initialize the local/shared value used by the following operations. */
    int shown;
    /* 0 = all kinds; 1-3 mirror TleRecordKind. */
    int kind_filter;                                    /* Selected search kind; zero means all kinds. */
    char query_text[256];                               /* Current narrow search query local to Search. */
/* Finish this typedef and give the structure/enum its reusable type name. */
} SearchState;

/* Declare or initialize the local/shared value used by the following operations. */
static HWND search_window;


/* kind_name()
 * Convert the numeric record kind into Presence, Entry, Identity or Unknown.
 */
/* Function signature: the types show what enters and what this function returns. */
static const char *kind_name(int32_t kind)
{                                                       /* Open this block. */
    /* Select one handler from the value shown; the case labels below define the choices. */
    switch (kind) {
    case TLE_PRESENCE: return "Presence";               /* Handle TLE PRESENCE in this switch branch. */
    case TLE_ENTRY: return "Entry";                     /* Handle TLE ENTRY in this switch branch. */
    case TLE_IDENTITY: return "Identity";               /* Handle TLE IDENTITY in this switch branch. */
    default: return "Unknown";                          /* Handle values not matched by a named switch case. */
    }                                                   /* Close the preceding block. */
}                                                       /* End kind_name(). */


/* ascii_lower()
 * Convert ASCII uppercase letters to lowercase without changing other characters.
 */
/* Function signature: the types show what enters and what this function returns. */
static char ascii_lower(char c)
{                                                       /* Open this block. */
    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}                                                       /* End ascii_lower(). */

/* Case-insensitive ASCII substring search; an empty needle matches at the start so an empty query shows every clue. */

/* find_ci()
 * Find an ASCII case-insensitive substring; an empty query matches the start.
 */
/* Function signature: the types show what enters and what this function returns. */
static const char *find_ci(const char *haystack, const char *needle)
{                                                       /* Open this block. */
    size_t n = strlen(needle);                          /* Measure a narrow string. */
    if (n == 0) {                                       /* Choose this branch according to the condition shown below. */
        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return haystack;
    }                                                   /* Close the preceding block. */

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (const char *h = haystack; *h; ++h) {
        /* Declare or initialize the local/shared value used by the following operations. */
        size_t i = 0;

        /* Repeat while the condition holds; read the exit condition before following the body. */
        while (i < n && h[i] && ascii_lower(h[i]) == ascii_lower(needle[i])) {
            /* Update the value or counter shown; later checks/drawing use the updated state. */
            ++i;
        }                                               /* Close the preceding block. */
        if (i == n) {                                   /* Choose this branch according to the condition shown below. */
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return h;
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */
    return NULL;                                        /* Return no matching object; the caller must handle NULL. */
}                                                       /* End find_ci(). */

/* Standard Win32 EDIT controls need CRLF for hard line breaks. Preserve
   existing CRLF pairs and normalize bare LF/CR from authored clue text. */

/* edit_line_breaks()
 * Normalize authored line breaks into the CRLF pairs needed by a Win32 multiline EDIT control.
 */
/* Function signature: the types show what enters and what this function returns. */
static void edit_line_breaks(const char *source, char *dest, size_t capacity)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    size_t used = 0;

    /* Check storage limits before reading or writing this amount. This line also takes the shown early return. */
    if (!capacity) return;

    /* Repeat while the condition holds; read the exit condition before following the body. */
    while (*source) {
        /* Choose this branch according to the condition shown below. */
        if (*source == '\r' || *source == '\n') {
            /* Check storage limits before reading or writing this amount. */
            if (used + 2 >= capacity) break;

            /* Choose this branch according to the condition shown below. */
            if (*source == '\r' && source[1] == '\n') ++source;

            /* Update the value or counter shown; later checks/drawing use the updated state. */
            dest[used++] = '\r';

            /* Update the value or counter shown; later checks/drawing use the updated state. */
            dest[used++] = '\n';
        /* Finish this block/table entry and continue with the surrounding operation. */
        } else {
            /* Check storage limits before reading or writing this amount. */
            if (used + 1 >= capacity) break;

            /* Update the value or counter shown; later checks/drawing use the updated state. */
            dest[used++] = *source;
        }                                               /* Close the preceding block. */
        /* Update the value or counter shown; later checks/drawing use the updated state. */
        ++source;
    }                                                   /* Close the preceding block. */

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    dest[used] = '\0';
}                                                       /* End edit_line_breaks(). */


/* clear_preview()
 * Replace the old clue preview with empty text and repaint its background.
 */
/* Function signature: the types show what enters and what this function returns. */
static void clear_preview(SearchState *st)
{                                                       /* Open this block. */
    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (!st->preview) return;
    SetWindowTextA(st->preview, "");                    /* Replace control text using the ANSI API. */

    /* Repaint the specified control/area using these flags. */
    RedrawWindow(st->preview, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
}                                                       /* End clear_preview(). */


/* show_available_status()
 * Explain how many clues match, or why the current result list is empty.
 */
/* Function signature: the types show what enters and what this function returns. */
static void show_available_status(SearchState *st)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    char msg[96];
    if (st->shown == 0) {                               /* Choose this branch according to the condition shown below. */
        /* Format narrow text within its buffer limit. Supply the next part of the surrounding declaration, call or data entry. */
        snprintf(msg, sizeof(msg), (st->query_text[0] || st->kind_filter)
                 ? "No clues match the current filters."
                 : "No clues are available in this case yet.");
    /* Finish this block/table entry and continue with the surrounding operation. */
    } else {
        /* Format narrow text within its buffer limit. */
        snprintf(msg, sizeof(msg),
                 "%d clues shown - searching titles and clue text.", st->shown);
    }                                                   /* Close the preceding block. */
    SetWindowTextA(st->status, msg);                    /* Replace control text using the ANSI API. */
}                                                       /* End show_available_status(). */

/* The list stores record IDs, not row numbers, so a selection always resolves back to the record it was built from. */

/* show_selected()
 * Resolve the selected list item by stored evidence ID and replace the preview with that record.
 */
/* Function signature: the types show what enters and what this function returns. */
static void show_selected(SearchState *st)
{                                                       /* Open this block. */
    /* Send this message synchronously using the ANSI API. */
    LRESULT sel = SendMessageA(st->list, LB_GETCURSEL, 0, 0);

    /* Check whether the result-list selection/data lookup succeeded. */
    if (sel == LB_ERR) {
        /* Replace the old clue preview with empty text and repaint its background. */
        clear_preview(st);

        /* Explain how many clues match, or why the current result list is empty. */
        show_available_status(st);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return;
    }                                                   /* Close the preceding block. */

    /* Send this message synchronously using the ANSI API. */
    LRESULT id = SendMessageA(st->list, LB_GETITEMDATA, (WPARAM)sel, 0);

    /* Look up evidence and hide reveal-only evidence before the reveal. Supply
     * the next part of the surrounding declaration, call or data entry.
     */
    const TleEvidenceCard *card = tle_case_evidence(st->case_info, (int32_t)id,
                                                    st->reveal_unlocked);

    if (!card) {                                        /* Choose this branch according to the condition shown below. */
        /* Replace the old clue preview with empty text and repaint its background. */
        clear_preview(st);

        /* Replace control text using the ANSI API. */
        SetWindowTextA(st->status, "That clue is not available yet.");

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return;
    }                                                   /* Close the preceding block. */

    /* Declare or initialize the local/shared value used by the following operations. */
    char text[8192];

    /* Format narrow text within its buffer limit. Convert the numeric record kind into Presence, Entry, Identity or Unknown. */
    snprintf(text, sizeof(text), "%s\n%s record\n\n%s",
             card->title, kind_name(card->record.kind), card->text);

    /* Declare or initialize the local/shared value used by the following operations. */
    char edit_text[sizeof(text) * 2];

    /* Normalize authored line breaks into the CRLF pairs needed by a Win32 multiline EDIT control. */
    edit_line_breaks(text, edit_text, sizeof(edit_text));
    SetWindowTextA(st->preview, edit_text);             /* Replace control text using the ANSI API. */

    /* Repaint the specified control/area using these flags. */
    RedrawWindow(st->preview, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
    /* Declare or initialize the local/shared value used by the following operations. */
    char msg[96];
    if (st->query_text[0]) {                            /* Choose this branch according to the condition shown below. */
        /* Format narrow text within its buffer limit. Find an ASCII case-
         * insensitive substring; an empty query matches the start.
         */
        snprintf(msg, sizeof(msg), "Keyword found in %s - reading %s record.",
                 find_ci(card->title, st->query_text) ? "title" : "clue text",
                 kind_name(card->record.kind));
    /* Finish this block/table entry and continue with the surrounding operation. */
    } else {
        /* Format narrow text within its buffer limit. Convert the numeric record kind into Presence, Entry, Identity or Unknown. */
        snprintf(msg, sizeof(msg), "Reading the selected %s record.",
                 kind_name(card->record.kind));
    }                                                   /* Close the preceding block. */
    SetWindowTextA(st->status, msg);                    /* Replace control text using the ANSI API. */
}                                                       /* End show_selected(). */


/* refresh_results()
 * Rebuild the result list from available evidence, applying the current keyword and kind filters.
 */
/* Function signature: the types show what enters and what this function returns. */
static void refresh_results(SearchState *st)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseContent *content = st->case_info ? st->case_info->content : NULL;

    /* Copy narrow control text into the buffer. */
    GetWindowTextA(st->query, st->query_text, sizeof(st->query_text));

    /* Send this message synchronously using the ANSI API. */
    SendMessageA(st->list, WM_SETREDRAW, FALSE, 0);

    /* Send this message synchronously using the ANSI API. */
    SendMessageA(st->list, LB_RESETCONTENT, 0, 0);

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    st->shown = 0;

    /* Walk this case's evidence cards; availability still needs a lookup check. */
    for (size_t i = 0; content && content->evidence && i < content->evidence_count; ++i) {
        /* Look up evidence and hide reveal-only evidence before the reveal.
         * Supply the next part of the surrounding declaration, call or data entry.
         */
        const TleEvidenceCard *card = tle_case_evidence(st->case_info,
                                                        content->evidence[i].record.id,
                                                        st->reveal_unlocked);

        if (!card) {                                    /* Choose this branch according to the condition shown below. */
            continue;                                   /* Skip the rest of this iteration and examine the next item. */
        }                                               /* Close the preceding block. */

        /* Choose this branch according to the condition shown below. */
        if (st->kind_filter != 0 && card->record.kind != st->kind_filter) {
            continue;                                   /* Skip the rest of this iteration and examine the next item. */
        }                                               /* Close the preceding block. */

        /* Choose this branch according to the condition shown below. Find an
         * ASCII case-insensitive substring; an empty query matches the start.
         */
        if (!find_ci(card->title, st->query_text) &&
            !find_ci(card->text, st->query_text)) {
            continue;                                   /* Skip the rest of this iteration and examine the next item. */
        }                                               /* Close the preceding block. */

        /* Send this message synchronously using the ANSI API. */
        LRESULT index = SendMessageA(st->list, LB_ADDSTRING, 0, (LPARAM)card->title);

        /* Check whether the result-list selection/data lookup succeeded. */
        if (index == LB_ERR) {
            continue;                                   /* Skip the rest of this iteration and examine the next item. */
        }                                               /* Close the preceding block. */

        /* Send this message synchronously using the ANSI API. */
        SendMessageA(st->list, LB_SETITEMDATA, (WPARAM)index, (LPARAM)card->record.id);

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        ++st->shown;
    }                                                   /* Close the preceding block. */

    /* Send this message synchronously using the ANSI API. */
    SendMessageA(st->list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(st->list, NULL, TRUE);               /* Mark an area for repaint. */
    /* Replace the old clue preview with empty text and repaint its background. */
    clear_preview(st);

    /* Explain how many clues match, or why the current result list is empty. */
    show_available_status(st);
}                                                       /* End refresh_results(). */


/* set_font()
 * Apply a font to a native child control and request redraw.
 */
/* Function signature: the types show what enters and what this function returns. */
static void set_font(HWND control, HFONT font)
{                                                       /* Open this block. */
    /* Send this message synchronously using the ANSI API. */
    SendMessageA(control, WM_SETFONT, (WPARAM)font, TRUE);
}                                                       /* End set_font(). */


/* search_proc()
 * Handle Search window creation, control changes, drawing, dragging and cleanup. The state lives until the window is destroyed.
 */
/* Function signature: the types show what enters and what this function returns. */
/* Resize controls without clearing filters, selection or the clue preview. */
static void search_layout(HWND window, SearchState *st)
{
    if (!st || !st->query) return;
    RECT area;
    GetClientRect(window, &area);
    int width=area.right, height=area.bottom;
    if (width<=0 || height<=0) return;

    int button_y=height-MARGIN-30;
    int available=button_y-GAP-LIST_Y-(GAP+22+GAP);
    int list_height=available*55/100;
    int status_y=LIST_Y+list_height+GAP;
    int preview_y=status_y+22+GAP;
    HWND title=FindWindowExW(window,NULL,L"STATIC",L"Evidence Search");
    MoveWindow(title,MARGIN,20,width-90,30,FALSE);
    MoveWindow(GetDlgItem(window,ID_SEARCH_X),width-48,14,32,32,FALSE);
    MoveWindow(st->query,MARGIN+60+GAP,QUERY_Y,width-2*MARGIN-60-GAP,28,FALSE);
    MoveWindow(st->kind,MARGIN+90+GAP,KIND_Y,190,120,FALSE);
    MoveWindow(st->list,MARGIN,LIST_Y,width-2*MARGIN,list_height,FALSE);
    MoveWindow(st->status,MARGIN,status_y,width-2*MARGIN,22,FALSE);
    MoveWindow(st->preview,MARGIN,preview_y,width-2*MARGIN,button_y-GAP-preview_y,FALSE);
    MoveWindow(GetDlgItem(window,ID_CLOSE),width-MARGIN-90,button_y,90,30,FALSE);

    HRGN outline=CreateRoundRectRgn(0,0,width+1,height+1,14,14);
    if (outline && !SetWindowRgn(window,outline,FALSE)) DeleteObject(outline);
    RedrawWindow(window,NULL,NULL,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN);
}

static LRESULT search_resize_hit(HWND window, LPARAM position)
{
    RECT area;
    POINT point={GET_X_LPARAM(position),GET_Y_LPARAM(position)};
    GetClientRect(window,&area);
    ScreenToClient(window,&point);
    int left=point.x<8, right=point.x>=area.right-8;
    int top=point.y<8, bottom=point.y>=area.bottom-8;
    if(point.x<0 || point.y<0 || point.x>=area.right || point.y>=area.bottom) return HTNOWHERE;
    if(top && left) return HTTOPLEFT;
    if(top && right) return HTTOPRIGHT;
    if(bottom && left) return HTBOTTOMLEFT;
    if(bottom && right) return HTBOTTOMRIGHT;
    if(left) return HTLEFT;
    if(right) return HTRIGHT;
    if(top) return HTTOP;
    if(bottom) return HTBOTTOM;
    if(point.x<area.right-60 && point.y<60) return HTCAPTION;
    return HTCLIENT;
}

static LRESULT CALLBACK search_proc(HWND window, UINT msg, WPARAM wp, LPARAM lp)
{                                                       /* Open this block. */
    /* Read window-associated pointer/style data. */
    /* Suppress the native frame even before WM_CREATE installs the state. */
    if (msg==WM_NCCALCSIZE || msg==WM_NCPAINT) return 0;
    if (msg==WM_NCACTIVATE) return TRUE;
    SearchState *st = (SearchState *)(LONG_PTR)GetWindowLongPtrA(window, 0);

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (!st && msg != WM_CREATE) return DefWindowProcA(window, msg, wp, lp);

    /* Select one handler from the value shown; the case labels below define the choices. */
    switch (msg) {
    case WM_CREATE: {                                   /* Create this window state and its child controls. */
        /* Update the value or counter shown; later checks/drawing use the updated state. */
        CREATESTRUCTA *cs = (CREATESTRUCTA *)lp;

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        st = (SearchState *)cs->lpCreateParams;
        SetWindowLongPtrA(window, 0, (LONG_PTR)st);     /* Store window-associated pointer/style data. */

        /* Create a wide-character drawing font. Supply the next part of the surrounding declaration, call or data entry. */
        st->font = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               DEFAULT_PITCH, L"Segoe UI");
        st->bg_brush = CreateSolidBrush(C_BG);          /* Create a solid-color brush. */
        st->panel_brush = CreateSolidBrush(C_PANEL);    /* Create a solid-color brush. */

        /* Create a wide-character drawing font. Supply the next part of the surrounding declaration, call or data entry. */
        st->title_font=CreateFontW(-22,0,0,0,FW_BOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");

        /* Create a native window/control using the ANSI API. Supply the next
         * part of the surrounding declaration, call or data entry.
         */
        HWND title=CreateWindowExA(0,"STATIC","Evidence Search",WS_CHILD|WS_VISIBLE|SS_NOPREFIX,
                                     MARGIN,20,SEARCH_W-90,30,window,NULL,cs->hInstance,NULL);

        /* Apply a font to a native child control and request redraw. */
        set_font(title,st->title_font);

        /* Create a native window/control using the Unicode API. Supply the
         * next part of the surrounding declaration, call or data entry.
         */
        CreateWindowExW(0,L"BUTTON",L"\x00d7",WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,
                        SEARCH_W-48,14,32,32,window,(HMENU)(INT_PTR)ID_SEARCH_X,cs->hInstance,NULL);

        /* Create a native window/control using the ANSI API. Supply the next
         * part of the surrounding declaration, call or data entry.
         */
        HWND query_label = CreateWindowExA(0, "STATIC", "Search",
                                           WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                                           MARGIN, QUERY_Y, 60, 28,
                                           window, (HMENU)(LONG_PTR)ID_QUERY_LABEL,
                                           cs->hInstance, NULL);

        /* Create a native window/control using the ANSI API. Supply the next
         * part of the surrounding declaration, call or data entry.
         */
        st->query = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                                    WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                                    ES_AUTOHSCROLL,
                                    MARGIN + 60 + GAP, QUERY_Y,
                                    SEARCH_W - 2 * MARGIN - 60 - GAP, 28,
                                    window, (HMENU)(LONG_PTR)ID_QUERY, cs->hInstance, NULL);

        /* Create a native window/control using the ANSI API. Supply the next
         * part of the surrounding declaration, call or data entry.
         */
        HWND kind_label = CreateWindowExA(0, "STATIC", "Record kind",
                                          WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                                          MARGIN, KIND_Y, 90, 28,
                                          window, (HMENU)(LONG_PTR)ID_KIND_LABEL,
                                          cs->hInstance, NULL);

        /* Create a native window/control using the ANSI API. Supply the next
         * part of the surrounding declaration, call or data entry.
         */
        st->kind = CreateWindowExA(0, "COMBOBOX", "",
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                                   CBS_DROPDOWNLIST | WS_VSCROLL,
                                   MARGIN + 90 + GAP, KIND_Y, 190, 120,
                                   window, (HMENU)(LONG_PTR)ID_KIND, cs->hInstance, NULL);

        /* Send this message synchronously using the ANSI API. */
        SendMessageA(st->kind, CB_ADDSTRING, 0, (LPARAM)"All records");

        /* Send this message synchronously using the ANSI API. */
        SendMessageA(st->kind, CB_ADDSTRING, 0, (LPARAM)"Presence");

        /* Send this message synchronously using the ANSI API. */
        SendMessageA(st->kind, CB_ADDSTRING, 0, (LPARAM)"Entry");

        /* Send this message synchronously using the ANSI API. */
        SendMessageA(st->kind, CB_ADDSTRING, 0, (LPARAM)"Identity");

        /* Send this message synchronously using the ANSI API. */
        SendMessageA(st->kind, CB_SETCURSEL, 0, 0);

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        st->kind_filter = 0;

        /* Create a native window/control using the ANSI API. Supply the next
         * part of the surrounding declaration, call or data entry.
         */
        st->list = CreateWindowExA(0, "LISTBOX", "",
                                   WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
                                   WS_BORDER | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                                   MARGIN, LIST_Y, SEARCH_W - 2 * MARGIN, 180,
                                   window, (HMENU)(LONG_PTR)ID_LIST, cs->hInstance, NULL);

        /* Create a native window/control using the ANSI API. Supply the next
         * part of the surrounding declaration, call or data entry.
         */
        st->status = CreateWindowExA(0, "STATIC", "",
                                     WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                                     MARGIN, STATUS_Y, SEARCH_W - 2 * MARGIN, 22,
                                     window, (HMENU)(LONG_PTR)ID_STATUS, cs->hInstance, NULL);

        /* Create a native window/control using the ANSI API. Supply the next
         * part of the surrounding declaration, call or data entry.
         */
        st->preview = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "",
                                      WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL |
                                      ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                                      MARGIN, PREVIEW_Y,
                                      SEARCH_W - 2 * MARGIN, 150,
                                      window, (HMENU)(LONG_PTR)ID_PREVIEW, cs->hInstance, NULL);

        /* Create a native window/control using the ANSI API. Supply the next
         * part of the surrounding declaration, call or data entry.
         */
        HWND close_button = CreateWindowExA(0, "BUTTON", "Close",
                                            WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                                            BS_OWNERDRAW,
                                            SEARCH_W - MARGIN - 90,
                                            SEARCH_H - MARGIN - 30, 90, 30,
                                            window, (HMENU)(LONG_PTR)ID_CLOSE,
                                            cs->hInstance, NULL);

        /* Apply a font to a native child control and request redraw. */
        set_font(query_label, st->font);
        set_font(st->query, st->font);                  /* Apply a font to a native child control and request redraw. */

        /* Apply a font to a native child control and request redraw. */
        set_font(kind_label, st->font);
        set_font(st->kind, st->font);                   /* Apply a font to a native child control and request redraw. */
        set_font(st->list, st->font);                   /* Apply a font to a native child control and request redraw. */

        /* Apply a font to a native child control and request redraw. */
        set_font(st->status, st->font);

        /* Apply a font to a native child control and request redraw. */
        set_font(st->preview, st->font);

        /* Apply a font to a native child control and request redraw. */
        set_font(close_button, st->font);

        /* Rebuild the result list from available evidence, applying the current keyword and kind filters. */
        refresh_results(st);
        search_layout(window,st);
        return 0;
    }
    case WM_SIZE:
        if (wp!=SIZE_MINIMIZED) search_layout(window,st);
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *limits=(MINMAXINFO *)lp;
        limits->ptMinTrackSize.x=480;
        limits->ptMinTrackSize.y=480;
        return 0;
    }
    case WM_PAINT: {                                    /* Draw the invalid region using the current state. */
        /* Begin handling the invalid paint region. Read the client drawing area. */
        PAINTSTRUCT paint;HDC target=BeginPaint(window,&paint);RECT bounds;GetClientRect(window,&bounds);
        /* Create an outline pen. */
        HPEN pen=CreatePen(PS_SOLID,1,RGB(211,178,124));

        /* Select a drawing object and keep/restore the previous one. Use a system- owned drawing object. */
        HGDIOBJ old_pen=SelectObject(target,pen),old_brush=SelectObject(target,GetStockObject(NULL_BRUSH));
        /* Draw a rounded rectangle. */
        RoundRect(target,0,0,bounds.right,bounds.bottom,14,14);

        /* Select a drawing object and keep/restore the previous one. Release a GDI resource owned by this code. */
        SelectObject(target,old_brush);SelectObject(target,old_pen);DeleteObject(pen);EndPaint(window,&paint);return 0;
    }                                                   /* Close the preceding block. */
    case WM_DRAWITEM: {                                 /* Draw an owner-drawn control from its item state. */
        /* Declare or initialize the local/shared value used by the following operations. */
        const DRAWITEMSTRUCT *item=(const DRAWITEMSTRUCT *)lp;

        /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
        int primary=item->CtlID==ID_CLOSE;

        /* Create a solid-color brush. */
        HBRUSH brush=CreateSolidBrush(primary?RGB(211,178,124):C_PANEL);

        /* Paint the rectangle background. Release a GDI resource owned by this code. */
        FillRect(item->hDC,&item->rcItem,brush);DeleteObject(brush);

        /* Choose opaque or transparent text background. Set the text color. */
        SetBkMode(item->hDC,TRANSPARENT);SetTextColor(item->hDC,primary?RGB(17,23,25):C_WHITE);

        /* Select a drawing object and keep/restore the previous one. */
        HGDIOBJ old=SelectObject(item->hDC,st->font);RECT r=item->rcItem;

        /* Draw wide text inside the supplied bounds. */
        DrawTextW(item->hDC,primary?L"DONE":L"\x00d7",-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

        /* Choose this branch according to the condition shown below. */
        if(item->itemState&ODS_FOCUS){InflateRect(&r,-3,-3);DrawFocusRect(item->hDC,&r);}

        /* Select a drawing object and keep/restore the previous one. */
        SelectObject(item->hDC,old);return TRUE;
    }                                                   /* Close the preceding block. */
    /* Handle background repaint so old text/pixels do not remain. */
    case WM_ERASEBKGND: {
        /* Declare or initialize the local/shared value used by the following operations. */
        RECT rect;
        GetClientRect(window, &rect);                   /* Read the client drawing area. */
        FillRect((HDC)wp, &rect, st->bg_brush);         /* Paint the rectangle background. */

        /* Return one according to this function's contract, usually a successful check or handled dialog event. */
        return 1;
    }                                                   /* Close the preceding block. */
    case WM_CTLCOLORSTATIC: {                           /* Supply colors/brushes for labels and read-only edits. */
        /* Declare or initialize the local/shared value used by the following operations. */
        HDC hdc = (HDC)wp;
        int control_id = GetDlgCtrlID((HWND)lp);        /* Read a control ID. */
        /* Read-only EDIT controls send WM_CTLCOLORSTATIC, not WM_CTLCOLOREDIT. Paint their background opaquely on every redraw. */
        SetBkMode(hdc, OPAQUE);                         /* Choose opaque or transparent text background. */

        /* Check identifiers or bounds before using the selected item. */
        if (control_id == ID_KIND || control_id == ID_PREVIEW) {
            SetBkColor(hdc, C_PANEL);                   /* Set the text background color. */
            SetTextColor(hdc, C_WHITE);                 /* Set the text color. */

            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return (LRESULT)st->panel_brush;
        }                                               /* Close the preceding block. */
        SetBkColor(hdc, C_BG);                          /* Set the text background color. */
        /* Set the text color. */
        SetTextColor(hdc, control_id == ID_STATUS ? C_MUTED : C_WHITE);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return (LRESULT)st->bg_brush;
    }                                                   /* Close the preceding block. */
    case WM_CTLCOLORLISTBOX:                            /* Supply the result-list background and text colors. */
    case WM_CTLCOLOREDIT: {                             /* Supply colors/brushes for editable text controls. */
        /* Declare or initialize the local/shared value used by the following operations. */
        HDC hdc = (HDC)wp;
        SetBkMode(hdc, OPAQUE);                         /* Choose opaque or transparent text background. */
        SetBkColor(hdc, C_PANEL);                       /* Set the text background color. */
        SetTextColor(hdc, C_WHITE);                     /* Set the text color. */

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return (LRESULT)st->panel_brush;
    }                                                   /* Close the preceding block. */
    case WM_COMMAND:                                    /* Route a child-control notification or command ID. */

        /* Check identifiers or bounds before using the selected item. */
        if (HIWORD(wp) == EN_CHANGE && LOWORD(wp) == ID_QUERY) {
            /* Rebuild the result list from available evidence, applying the current keyword and kind filters. */
            refresh_results(st);

            /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
            return 0;
        }                                               /* Close the preceding block. */

        /* Check identifiers or bounds before using the selected item. */
        if (HIWORD(wp) == CBN_SELCHANGE && LOWORD(wp) == ID_KIND) {
            /* Send this message synchronously using the ANSI API. */
            st->kind_filter = (int)SendMessageA(st->kind, CB_GETCURSEL, 0, 0);

            /* Rebuild the result list from available evidence, applying the current keyword and kind filters. */
            refresh_results(st);

            /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
            return 0;
        }                                               /* Close the preceding block. */

        /* Check identifiers or bounds before using the selected item. */
        if (HIWORD(wp) == LBN_SELCHANGE && LOWORD(wp) == ID_LIST) {
            /* Resolve the selected list item by stored evidence ID and replace the preview with that record. */
            show_selected(st);

            /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
            return 0;
        }                                               /* Close the preceding block. */

        /* Check identifiers or bounds before using the selected item. */
        if (LOWORD(wp) == IDCANCEL || LOWORD(wp) == ID_SEARCH_X ||
            (HIWORD(wp) == BN_CLICKED && LOWORD(wp) == ID_CLOSE)) {
            DestroyWindow(window);                      /* Destroy this window and start its cleanup messages. */

            /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
            return 0;
        }                                               /* Close the preceding block. */
        break;                                          /* Leave this switch/loop so execution continues after it. */
    case WM_KEYDOWN:                                    /* Route the pressed key according to the active window/view. */
        /* Handle Escape in the window or screen that owns this message. */
        if (wp == VK_ESCAPE) {
            DestroyWindow(window);                      /* Destroy this window and start its cleanup messages. */

            /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
            return 0;
        }                                               /* Close the preceding block. */
        break;                                          /* Leave this switch/loop so execution continues after it. */

    /* Classify the pointer location; a header can return HTCAPTION for dragging. */
    case WM_NCHITTEST:
        return search_resize_hit(window,lp);            /* Close the preceding block. */
    case WM_CLOSE:                                      /* Process a close request for this window. */
        DestroyWindow(window);                          /* Destroy this window and start its cleanup messages. */

        /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
        return 0;
    case WM_NCDESTROY:                                  /* Release per-window resources after child-window teardown. */

        /* Check the required handle/pointer/state before taking this branch. */
        if (search_window == window) search_window = NULL;
        SetWindowLongPtrA(window, 0, 0);                /* Store window-associated pointer/style data. */
        DeleteObject(st->font);                         /* Release a GDI resource owned by this code. */
        DeleteObject(st->title_font);                   /* Release a GDI resource owned by this code. */
        DeleteObject(st->bg_brush);                     /* Release a GDI resource owned by this code. */
        DeleteObject(st->panel_brush);                  /* Release a GDI resource owned by this code. */
        if (st->heap_owned) free(st);                   /* Choose this branch according to the condition shown below. */

        /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
        return 0;
    default:                                            /* Handle values not matched by a named switch case. */
        break;                                          /* Leave this switch/loop so execution continues after it. */
    }                                                   /* Close the preceding block. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return DefWindowProcA(window, msg, wp, lp);
}                                                       /* End search_proc(). */


/* ensure_class()
 * Register the Search window class once, then reuse it.
 */
/* Function signature: the types show what enters and what this function returns. */
static ATOM ensure_class(void)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    static ATOM atom;

    if (!atom) {                                        /* Choose this branch according to the condition shown below. */
        /* Supply the next part of the surrounding declaration, call or data entry. */
        WNDCLASSEXA wc;
        memset(&wc, 0, sizeof(wc));                     /* Initialize the selected memory bytes. */

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        wc.cbSize = sizeof(wc);

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        wc.lpfnWndProc = search_proc;
        wc.hInstance = GetModuleHandleA(NULL);          /* Get this executable module handle. */
        wc.hIcon = LoadIconA(NULL, IDI_APPLICATION);    /* Load a Windows icon. */
        wc.hCursor = LoadCursorA(NULL, IDC_ARROW);      /* Load a standard cursor. */

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        wc.lpszClassName = SEARCH_WND_CLASS;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        wc.cbWndExtra = sizeof(LONG_PTR);
        atom = RegisterClassExA(&wc);                   /* Register the native window class. */
    }                                                   /* Close the preceding block. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return atom;
}                                                       /* End ensure_class(). */

/* This is a regular window, so move Tab focus explicitly rather than
   relying on the dialog manager to process WM_NEXTDLGCTL for us. */

/* search_move_focus()
 * Move focus through Search controls in forward or reverse Tab order.
 */
/* Function signature: the types show what enters and what this function returns. */
static int search_move_focus(HWND window, int backwards)
{                                                       /* Open this block. */
    HWND current = GetFocus();                          /* Read the focused control. */

    /* Check whether a window belongs to this parent. */
    HWND next = (current == window || !IsChild(window, current))
        ? GetDlgItem(window, ID_QUERY)                  /* Find a child control by its numeric ID. */

        /* Find the next eligible Tab-stop control. */
        : GetNextDlgTabItem(window, current, backwards != 0);

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (!next) return 0;
    SetFocus(next);                                     /* Move keyboard focus to this control. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return GetFocus() == next;
}                                                       /* End search_move_focus(). */

/* Child controls receive keyboard input directly. Route it here before
   normal dispatch so Tab/Shift+Tab navigate and Escape closes from any field. */

/* search_dialog_key()
 * Handle Search keys only for its own window and children; leave other windows alone.
 */
/* Function signature: the types show what enters and what this function returns. */
static int search_dialog_key(HWND window, MSG *message)
{                                                       /* Open this block. */
    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (message->hwnd != window && !IsChild(window, message->hwnd)) return 0;

    /* Handle Escape in the window or screen that owns this message. */
    if (message->message == WM_KEYDOWN && message->wParam == VK_ESCAPE) {
        /* Send this message synchronously using the ANSI API. */
        SendMessageA(window, WM_COMMAND, IDCANCEL, 0);

        /* Return one according to this function's contract, usually a successful check or handled dialog event. */
        return 1;
    }                                                   /* Close the preceding block. */

    /* Handle Tab navigation rather than typing a tab into the wrong control. */
    if (message->message == WM_KEYDOWN && message->wParam == VK_TAB) {
        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return search_move_focus(window, (GetKeyState(VK_SHIFT) & 0x8000) != 0);
    }                                                   /* Close the preceding block. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return IsDialogMessageA(window, message) != 0;
}                                                       /* End search_dialog_key(). */

/* Refresh only when the active case/session or reveal visibility changes.
   The context itself is temporary; retain copied fields, never its address. */

/* tle_search_sync()
 * Copy current case/session/reveal fields into an open Search and refresh only when those fields change.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_search_sync(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. This line also takes the shown early return. */
    if (!context || !search_window || !IsWindow(search_window)) return;

    /* Read window-associated pointer/style data. */
    SearchState *st = (SearchState *)(LONG_PTR)GetWindowLongPtrA(search_window, 0);

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (!st) return;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseInfo *info = context->game ? context->game->active_case : NULL;

    /* Declare or initialize the local/shared value used by the following operations. */
    int revealed = context->game ? context->game->reveal_unlocked : 0;

    /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
    int new_case = st->case_info != info || st->session_id != context->session_id;

    /* Use the reveal state to decide whether this path is available. This line also takes the shown early return. */
    if (!new_case && st->reveal_unlocked == revealed) return;

    /* Send this message synchronously using the ANSI API. */
    LRESULT row = SendMessageA(st->list, LB_GETCURSEL, 0, 0);

    /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
    LRESULT selected_id = row == LB_ERR ? LB_ERR :

        /* Send this message synchronously using the ANSI API. */
        SendMessageA(st->list, LB_GETITEMDATA, (WPARAM)row, 0);

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    st->case_info = info;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    st->session_id = context->session_id;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    st->reveal_unlocked = revealed;

    if (new_case) {                                     /* Choose this branch according to the condition shown below. */
        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        st->kind_filter = 0;

        /* Send this message synchronously using the ANSI API. */
        SendMessageA(st->kind, CB_SETCURSEL, 0, 0);
        SetWindowTextA(st->query, "");                  /* Replace control text using the ANSI API. */
    }                                                   /* Close the preceding block. */

    /* Rebuild the result list from available evidence, applying the current keyword and kind filters. */
    refresh_results(st);

    /* Check whether the result-list selection/data lookup succeeded. */
    if (!new_case && selected_id != LB_ERR) {
        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (int i = 0; i < st->shown; ++i) {
            /* Check identifiers or bounds before using the selected item. */
            if (SendMessageA(st->list, LB_GETITEMDATA, (WPARAM)i, 0) == selected_id) {
                /* Send this message synchronously using the ANSI API. */
                SendMessageA(st->list, LB_SETCURSEL, (WPARAM)i, 0);

                /* Resolve the selected list item by stored evidence ID and replace the preview with that record. */
                show_selected(st);
                break;                                  /* Leave this switch/loop so execution continues after it. */
            }                                           /* Close the preceding block. */
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */
}                                                       /* End tle_search_sync(). */


/* tle_search_message()
 * Route messages to the open Search without consuming Notebook or main-window messages.
 */
/* Function signature: the types show what enters and what this function returns. */
int tle_search_message(MSG *message)
{                                                       /* Open this block. */
    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return message && search_window && IsWindow(search_window)

        /* Handle Search keys only for its own window and children; leave other windows alone. */
        ? search_dialog_key(search_window, message) : 0;
}                                                       /* End tle_search_message(). */


/* tle_feature_search()
 * Open or focus a single modeless Search, copy required state and return immediately to the main loop.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_feature_search(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. */
    if (!context || !context->game || !context->game->active_case) {
        /* Show a native message or confirmation. */
        MessageBoxA(context ? context->parent : NULL,
                    "Open a case before searching the evidence archive.",
                    "Evidence search and filters", MB_OK | MB_ICONINFORMATION);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return;
    }                                                   /* Close the preceding block. */

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseInfo *info = context->game->active_case;

    /* Check that the required context/data is present before using it. */
    if (!info->content || !info->content->evidence) {
        /* Show a native message or confirmation. */
        MessageBoxA(context->parent, "This case has no searchable evidence yet.",
                    "Evidence search and filters", MB_OK | MB_ICONINFORMATION);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return;
    }                                                   /* Close the preceding block. */

    /* Choose this branch according to the condition shown below. */
    if (search_window && IsWindow(search_window)) {
        /* Copy current case/session/reveal fields into an open Search and refresh only when those fields change. */
        tle_search_sync(context);
        ShowWindow(search_window, SW_SHOWNORMAL);       /* Show or restore the selected window. */

        /* Change position or stacking order using the supplied flags. Supply
         * the next part of the surrounding declaration, call or data entry.
         */
        SetWindowPos(search_window, HWND_TOP, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE);
        SetForegroundWindow(search_window);             /* Request that the tool become the foreground window. */

        /* Read window-associated pointer/style data. */
        SearchState *existing = (SearchState *)(LONG_PTR)GetWindowLongPtrA(search_window, 0);

        /* Choose this branch according to the condition shown below. */
        if (existing) SetFocus(existing->query);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return;
    }                                                   /* Close the preceding block. */
    if (!ensure_class()) {                              /* Choose this branch according to the condition shown below. */
        /* Show a native message or confirmation. */
        MessageBoxA(context->parent, "The search window could not be created.",
                    "Evidence search and filters", MB_OK | MB_ICONERROR);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return;
    }                                                   /* Close the preceding block. */
    SearchState *st = calloc(1, sizeof(*st));           /* Allocate zeroed heap memory. */
    if (!st) {                                          /* Choose this branch according to the condition shown below. */
        /* Show a native message or confirmation. */
        MessageBoxA(context->parent, "There is not enough memory to open Search.",
                    "Evidence search and filters", MB_OK | MB_ICONERROR);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return;
    }                                                   /* Close the preceding block. */

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    st->owner = context->parent;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    st->case_info = info;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    st->reveal_unlocked = context->game->reveal_unlocked;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    st->session_id = context->session_id;

    /* Declare or initialize the local/shared value used by the following operations. */
    RECT bounds = {0, 0, SEARCH_W, SEARCH_H};

    /* Choose this branch according to the condition shown below. */
    if (st->owner) GetWindowRect(st->owner, &bounds);
    /* Start offset from the centered Notebook so both title bars are reachable.
       This is initial placement only; subsequent opens preserve dragged positions. */
    /* Declare or initialize the local/shared value used by the following operations. */
    int x = bounds.left + 24;

    /* Declare or initialize the local/shared value used by the following operations. */
    int y = bounds.top + 96;

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    MONITORINFO monitor = {0};

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    monitor.cbSize = sizeof(monitor);

    /* Choose this branch according to the condition shown below. */
    if (GetMonitorInfoW(MonitorFromWindow(st->owner, MONITOR_DEFAULTTONEAREST), &monitor)) {
        /* Choose this branch according to the condition shown below. */
        if (x + SEARCH_W > monitor.rcWork.right) x = monitor.rcWork.right - SEARCH_W;

        /* Choose this branch according to the condition shown below. */
        if (y + SEARCH_H > monitor.rcWork.bottom) y = monitor.rcWork.bottom - SEARCH_H;

        /* Choose this branch according to the condition shown below. */
        if (x < monitor.rcWork.left) x = monitor.rcWork.left;

        /* Choose this branch according to the condition shown below. */
        if (y < monitor.rcWork.top) y = monitor.rcWork.top;
    }                                                   /* Close the preceding block. */

    /* Create a native window/control using the ANSI API. Supply the next part
     * of the surrounding declaration, call or data entry.
     */
    HWND window = CreateWindowExA(0, SEARCH_WND_CLASS, "Evidence search and filters",
                                 WS_POPUP | WS_THICKFRAME | WS_CLIPCHILDREN, x, y, SEARCH_W, SEARCH_H,
                                 st->owner, NULL, GetModuleHandleA(NULL), st);

    if (!window) {                                      /* Choose this branch according to the condition shown below. */
        free(st);                                       /* Release heap storage. */

        /* Show a native message or confirmation. */
        MessageBoxA(context->parent, "The search window could not be created.",
                    "Evidence search and filters", MB_OK | MB_ICONERROR);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return;
    }                                                   /* Close the preceding block. */
    /* Transfer heap ownership only after CreateWindow succeeds. Test fixtures
       may still pass stack-allocated SearchState records directly to the class. */
    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    st->heap_owned = 1;

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    search_window = window;

    /* Create a rounded window region. */
    HRGN outline = CreateRoundRectRgn(0, 0, SEARCH_W + 1, SEARCH_H + 1, 14, 14);

    /* Choose this branch according to the condition shown below. */
    if (outline && !SetWindowRgn(window, outline, FALSE)) DeleteObject(outline);
    ShowWindow(window, SW_SHOWNORMAL);                  /* Show or restore the selected window. */
    UpdateWindow(window);                               /* Paint the invalid region now. */
    SetFocus(st->query);                                /* Move keyboard focus to this control. */
    /* No nested GetMessage loop and no EnableWindow(owner, FALSE). Both owned
       tool windows share the main loop and remain independently usable. */
}                                                       /* End tle_feature_search(). */
