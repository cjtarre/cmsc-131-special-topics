/* One draggable Notebook with Unicode notes per case. It saves notes in session memory and
 * never edits the investigation verdict.
 */
#include "tle_features.h"                               /* Import tle_features.h needed by this file. */
#include <windowsx.h>                                   /* Import windowsx.h needed by this file. */
#include <stdlib.h>                                     /* Import stdlib.h needed by this file. */
#include <string.h>                                     /* Import string.h needed by this file. */

/* INVESTIGATOR TOOL: Investigator's notebook
   Build: make FEATURE_NOTEBOOK=1
   Read: CONTRIBUTING.md -> Investigator's notebook.

   Goal: let the player type, edit, and clear personal notes. The sidebar
   already calls this function; preserve its floating window and case-note behavior.

   Your edit scope: src/features/notebook.c only.
   Read other files for context, but leave main.c, registry.c, shared
   headers, Makefile, case data, game/report code, assembly, and other
   members' feature files unchanged. If you need a helper/test file or
   a shared-code change, discuss it with Christie before including it.
   Describe the needed integration in your pull request.

   Suggested steps:
   1. Check context->game and its active_case before reading the case ID.
   2. Keep a private collection of note buffers keyed by active_case->id.
      Do not use a shared buffer that overwrites another case's notes.
   3. Open a multiline edit control with a vertical scrollbar. Restore
      that case's text, then capture edits before the window closes.
   4. Ask before clearing nonempty notes. Close should retain the notes.
   5. Size the buffer from the edit control's text length, including the
      terminator. Use matching Unicode APIs and handle allocation failure.

   In-memory notes are enough; writing a notes file is an optional extra.
   The floating window saves the old case before loading another case.
   Personal notes are not evidence and must never affect the verdict.
   Check: drag the header, close/reopen notes, switch cases, cancel Clear, confirm Clear, and
   paste a long note. Closing the app may discard notes for this version.
*/

/* STRUCTS */

/* Define TLE_MAX_CASES for later compilation; uses of the name expand to the value/body below. */
#define TLE_MAX_CASES 3                                 // 3 cases

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    int case_id;                                        // cases 1-3

    /* Declare or initialize the local/shared value used by the following operations. */
    wchar_t *text;                                      // text content; NULL = empty

    /* Amount of allocated storage, not necessarily the amount currently used. */
    size_t capacity;                                    // allocated memory (includes terminator)
/* Finish this typedef and give the structure/enum its reusable type name. */
} NotebookEntry;

// declare fixed # of notebooks

/* Declare or initialize the local/shared value used by the following operations. */
static NotebookEntry s_notes[TLE_MAX_CASES] = {0};

// fixed constants per operation

/* Define IDC_EDIT_NOTES for later compilation; uses of the name expand to the value/body below. */
#define IDC_EDIT_NOTES   1001

/* Define IDC_BTN_CLEAR for later compilation; uses of the name expand to the value/body below. */
#define IDC_BTN_CLEAR    1002

/* Define IDC_BTN_CLOSE for later compilation; uses of the name expand to the value/body below. */
#define IDC_BTN_CLOSE    1003

/* Define IDC_NOTEBOOK_X for later compilation; uses of the name expand to the value/body below. */
#define IDC_NOTEBOOK_X   1004

/* Declare or initialize the local/shared value used by the following operations. */
static HBRUSH notebook_background,notebook_panel;

/* Declare or initialize the local/shared value used by the following operations. */
static HFONT notebook_title_font;

/* Declare or initialize the local/shared value used by the following operations. */
static HWND notebook_window;

/* Define NOTEBOOK_SWITCH_CASE for later compilation; uses of the name expand to the value/body below. */
#define NOTEBOOK_SWITCH_CASE (WM_APP + 72)

/* HELPERS */

// fetch entry for a case; creates entry if NULL
// returns the pointer to said entry

/* nb_fetch()
 * Return the note buffer for case IDs 1 through 3; reject other IDs.
 */
/* Function signature: the types show what enters and what this function returns. */
static NotebookEntry *nb_fetch(int case_id) {
    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return case_id < 1 || case_id > TLE_MAX_CASES
        /* Supply the next part of the surrounding declaration, call or data entry. */
        ? NULL

        /* Supply the next part of the surrounding declaration, call or data entry. */
        : &s_notes[case_id - 1];
}                                                       /* End nb_fetch(). */


// fill EDIT window with text content from entry

/* nb_load_edit()
 * Load the current case note into the Unicode editor, or show an empty editor.
 */
/* Function signature: the types show what enters and what this function returns. */
static void nb_load_edit(HWND edit, int case_id) {
    /* Return the note buffer for case IDs 1 through 3; reject other IDs. */
    NotebookEntry *entry = nb_fetch(case_id);

    /* Replace control text using the Unicode API. Supply the next part of the surrounding declaration, call or data entry. */
    SetWindowTextW(
        edit,
        entry && entry->text
            ? entry->text
            : L""
        );
}                                                       /* End nb_load_edit(). */

// save content from EDIT window to entry

/* nb_save_edit()
 * Size the note buffer from the editor text, preserve the old allocation on failure and copy the current Unicode draft.
 */
/* Function signature: the types show what enters and what this function returns. */
static int nb_save_edit(HWND edit, int case_id){

    // get entry

    /* Return the note buffer for case IDs 1 through 3; reject other IDs. */
    NotebookEntry *entry = nb_fetch(case_id);

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (!entry) return 0;

    int len = GetWindowTextLengthW(edit);               /* Measure the latest Unicode editor draft. */

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (len < 0) return 0;

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t needed = (size_t)len + 1;                    // +1 for null terminator

    // check if need to allocate memory

    /* Check storage limits before reading or writing this amount. */
    if (needed > entry->capacity) {
        /* Resize storage while checking whether allocation succeeded. */
        wchar_t *new_text = (wchar_t *)realloc(entry->text, needed * sizeof(wchar_t));

        // exit on allocation failed

        /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
        if (!new_text) return 0;

        // update buffer pointer and capacity

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        entry->text = new_text;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        entry->capacity = needed;
    }                                                   /* Close the preceding block. */

    // update entry with new content

    /* Choose this branch according to the condition shown below. */
    if (len > 0) GetWindowTextW(edit, entry->text, len + 1);

    /* Choose this branch according to the condition shown below. */
    else if (entry->text) entry->text[0] = L'\0';

    /* Return one according to this function's contract, usually a successful check or handled dialog event. */
    return 1;
}                                                       /* End nb_save_edit(). */

// free memory + data used by entry

/* nb_clear()
 * Free only the selected case note and reset its storage information.
 */
/* Function signature: the types show what enters and what this function returns. */
static void nb_clear(int case_id){
    /* Return the note buffer for case IDs 1 through 3; reject other IDs. */
    NotebookEntry *entry = nb_fetch(case_id);

    if (entry && entry->text) {                         /* Choose this branch according to the condition shown below. */
        free(entry->text);                              /* Release heap storage. */

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        entry->text = NULL;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        entry->capacity = 0;
    }                                                   /* Close the preceding block. */
}                                                       /* End nb_clear(). */

/* DIALOG PROCEDURE */

// WINDOW event handler
// receives inputs from window interactions

/* NotebookDlgProc()
 * Handle Notebook controls, case changes, dragging, themed painting and close/save behavior.
 */
/* Function signature: the types show what enters and what this function returns. */
/* Keep the editor and actions inside the current client area. */
static void nb_layout(HWND window)
{
    RECT area;
    GetClientRect(window, &area);
    int width = area.right, height = area.bottom;
    if (width <= 0 || height <= 0) return;

    MoveWindow(GetDlgItem(window, IDC_NOTEBOOK_X), width-54, 20, 32, 32, FALSE);
    MoveWindow(GetDlgItem(window, IDC_EDIT_NOTES), 24, 100, width-48, height-188, FALSE);
    MoveWindow(GetDlgItem(window, IDC_BTN_CLEAR), 24, height-60, 124, 36, FALSE);
    MoveWindow(GetDlgItem(window, IDC_BTN_CLOSE), width-148, height-60, 124, 36, FALSE);

    HRGN outline = CreateRoundRectRgn(0, 0, width+1, height+1, 14, 14);
    if (outline && !SetWindowRgn(window, outline, FALSE)) DeleteObject(outline);
    RedrawWindow(window, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

/* Resize edges take priority over dragging the header. */
static LRESULT nb_resize_hit(HWND window, LPARAM position)
{
    RECT area;
    POINT point = {GET_X_LPARAM(position), GET_Y_LPARAM(position)};
    GetClientRect(window, &area);
    ScreenToClient(window, &point);
    int left=point.x<8, right=point.x>=area.right-8;
    int top=point.y<8, bottom=point.y>=area.bottom-8;
    if (point.x<0 || point.y<0 || point.x>=area.right || point.y>=area.bottom) return HTNOWHERE;
    if (top && left) return HTTOPLEFT;
    if (top && right) return HTTOPRIGHT;
    if (bottom && left) return HTBOTTOMLEFT;
    if (bottom && right) return HTBOTTOMRIGHT;
    if (left) return HTLEFT;
    if (right) return HTRIGHT;
    if (top) return HTTOP;
    if (bottom) return HTBOTTOM;
    if (point.y<85 && point.x<area.right-65) return HTCAPTION;
    return HTCLIENT;
}

static INT_PTR CALLBACK NotebookDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    /* Declare or initialize the local/shared value used by the following operations. */
    static int s_case_id;

    /* Declare or initialize the local/shared value used by the following operations. */
    static HWND s_edit;

    /* Select one handler from the value shown; the case labels below define the choices. */
    switch (msg) {
    case WM_INITDIALOG: {                               /* Initialize the dialog from its creation parameter. */
        /* Query the requested owner/window relationship. */
        RECT owner_rect={0,0,800,570};HWND owner=GetWindow(hwnd,GW_OWNER);

        /* Choose this branch according to the condition shown below. */
        if(owner)GetWindowRect(owner,&owner_rect);

        /* Change position or stacking order using the supplied flags. */
        SetWindowPos(hwnd,NULL,owner_rect.right-554,owner_rect.top+90,530,470,SWP_NOZORDER|SWP_NOACTIVATE);
        /* Create a rounded window region. */
        HRGN outline=CreateRoundRectRgn(0,0,531,471,14,14);

        /* Choose this branch according to the condition shown below. */
        if(outline && !SetWindowRgn(hwnd,outline,FALSE))DeleteObject(outline);

        /* Check identifiers or bounds before using the selected item. */
        if(!notebook_background)notebook_background=CreateSolidBrush(RGB(21,29,31));

        /* Check identifiers or bounds before using the selected item. */
        if(!notebook_panel)notebook_panel=CreateSolidBrush(RGB(30,41,44));

        /* Choose this branch according to the condition shown below. */
        if(!notebook_title_font)notebook_title_font=CreateFontW(-22,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");

        /* Check identifiers or bounds before using the selected item. Get this executable module handle. */
        if(!GetDlgItem(hwnd,IDC_NOTEBOOK_X))CreateWindowExW(0,L"BUTTON",L"\x00d7",WS_CHILD|WS_VISIBLE|BS_OWNERDRAW,
            476,20,32,32,hwnd,(HMENU)(INT_PTR)IDC_NOTEBOOK_X,GetModuleHandleW(NULL),NULL);

        /* Set a control position and size. Find a child control by its numeric ID. */
        MoveWindow(GetDlgItem(hwnd,IDC_EDIT_NOTES),24,100,482,282,TRUE);

        /* Set a control position and size. Find a child control by its numeric ID. */
        MoveWindow(GetDlgItem(hwnd,IDC_BTN_CLEAR),24,410,124,36,TRUE);

        /* Set a control position and size. Find a child control by its numeric ID. */
        MoveWindow(GetDlgItem(hwnd,IDC_BTN_CLOSE),382,410,124,36,TRUE);

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        notebook_window=hwnd;

        /* Declare or initialize the local/shared value used by the following operations. */
        s_case_id = (int)lp;
        s_edit = GetDlgItem(hwnd, IDC_EDIT_NOTES);      /* Find a child control by its numeric ID. */

        /* Send this message synchronously using the Unicode API. */
        SendMessageW(s_edit, EM_SETLIMITTEXT, 1024 * 1024, 0);

        /* Load the current case note into the Unicode editor, or show an empty editor. */
        nb_load_edit(s_edit, s_case_id);
        SendMessageW(s_edit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(8,8));
        nb_layout(hwnd);
        return TRUE;
    }                                                   /* Close the preceding block. */
    case WM_COMMAND:                                    /* Route a child-control notification or command ID. */

        /* Select one handler from the value shown; the case labels below define the choices. */
        switch (LOWORD(wp)) {
        case IDC_BTN_CLEAR:                             /* Handle IDC BTN CLEAR in this switch branch. */
            /* The editor contains the latest draft, including first-use notes. */
            /* Choose this branch according to the condition shown below. Show a native message or confirmation. */
            if (GetWindowTextLengthW(s_edit) > 0 &&
                MessageBoxW(hwnd, L"Clear all notes for this case?", L"Confirm Clear",
                            MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
                /* Free only the selected case note and reset its storage information. */
                nb_clear(s_case_id);
                SetWindowTextW(s_edit, L"");            /* Replace control text using the Unicode API. */
            }                                           /* Close the preceding block. */

            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return TRUE;
        case IDC_NOTEBOOK_X:                            /* Handle IDC NOTEBOOK X in this switch branch. */
        case IDC_BTN_CLOSE:                             /* Handle IDC BTN CLOSE in this switch branch. */
        case IDOK:                                      /* Handle IDOK in this switch branch. */
        case IDCANCEL:                                  /* Handle IDCANCEL in this switch branch. */

            /* Check identifiers or bounds before using the selected item. */
            if (!nb_save_edit(s_edit, s_case_id)) {
                /* Show a native message or confirmation. */
                MessageBoxW(hwnd, L"Could not save these notes. Keep this window open and try again.",
                            L"Notebook", MB_OK | MB_ICONERROR);

                /* Return the computed value/object to the caller; no later line in this function runs on this path. */
                return TRUE;
            }                                           /* Close the preceding block. */
            DestroyWindow(hwnd);                        /* Destroy this window and start its cleanup messages. */

            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return TRUE;
        }                                               /* Close the preceding block. */
        break;                                          /* Leave this switch/loop so execution continues after it. */
    case NOTEBOOK_SWITCH_CASE:                          /* Save the previous case note before showing the new case. */
        /* Check identifiers or bounds before using the selected item. */
        if(s_case_id!=(int)wp){
            /* Check identifiers or bounds before using the selected item. */
            if(!nb_save_edit(s_edit,s_case_id)){
                /* Show a native message or confirmation. */
                MessageBoxW(hwnd,L"Could not save these notes. The notebook will keep its current case open.",L"Notebook",MB_OK|MB_ICONERROR);

                /* Store window-associated pointer/style data. */
                SetWindowLongPtrW(hwnd,DWLP_MSGRESULT,FALSE);return TRUE;
            }                                           /* Close the preceding block. */

            /* Load the current case note into the Unicode editor, or show an empty editor. */
            s_case_id=(int)wp;nb_load_edit(s_edit,s_case_id);
        }                                               /* Close the preceding block. */

        /* Replace control text using the Unicode API. Mark an area for repaint. */
        SetWindowTextW(hwnd,(LPCWSTR)lp);InvalidateRect(hwnd,NULL,FALSE);

        /* Store window-associated pointer/style data. */
        SetWindowLongPtrW(hwnd,DWLP_MSGRESULT,TRUE);return TRUE;

    /* Classify the pointer location; a header can return HTCAPTION for dragging. */
    /* Keep the custom panel while allowing Windows to resize its border. */
    case WM_NCCALCSIZE:
        SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, 0);
        return TRUE;
    case WM_NCACTIVATE:
        SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, TRUE);
        return TRUE;
    case WM_NCPAINT:
        SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, 0);
        return TRUE;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *limits = (MINMAXINFO *)lp;
        limits->ptMinTrackSize.x = 400;
        limits->ptMinTrackSize.y = 340;
        return TRUE;
    }
    case WM_SIZE:
        if (wp != SIZE_MINIMIZED) nb_layout(hwnd);
        return TRUE;
    case WM_NCHITTEST:
        SetWindowLongPtrW(hwnd, DWLP_MSGRESULT, nb_resize_hit(hwnd, lp));
        return TRUE;                                    /* Close the preceding block. */
    /* Handle background repaint so old text/pixels do not remain. */
    case WM_ERASEBKGND: {
        /* Read the client drawing area. Paint the rectangle background. */
        RECT bounds;GetClientRect(hwnd,&bounds);FillRect((HDC)wp,&bounds,notebook_background);return TRUE;
    }                                                   /* Close the preceding block. */
    case WM_CTLCOLOREDIT:                               /* Supply colors/brushes for editable text controls. */
    case WM_CTLCOLORSTATIC:                             /* Supply colors/brushes for labels and read-only edits. */

        /* Choose opaque or transparent text background. Set the text background color. */
        SetBkMode((HDC)wp,OPAQUE);SetBkColor((HDC)wp,RGB(30,41,44));SetTextColor((HDC)wp,RGB(243,239,231));

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return (INT_PTR)notebook_panel;
    case WM_PAINT: {                                    /* Draw the invalid region using the current state. */
        /* Begin handling the invalid paint region. Read the client drawing area. */
        PAINTSTRUCT paint;HDC target=BeginPaint(hwnd,&paint);RECT bounds;GetClientRect(hwnd,&bounds);
        /* Create an outline pen. */
        HPEN pen=CreatePen(PS_SOLID,1,RGB(211,178,124));

        /* Select a drawing object and keep/restore the previous one. Use a system- owned drawing object. */
        HGDIOBJ old_pen=SelectObject(target,pen),old_brush=SelectObject(target,GetStockObject(NULL_BRUSH));
        /* Draw a rounded rectangle. */
        RoundRect(target,0,0,bounds.right,bounds.bottom,14,14);

        /* Select a drawing object and keep/restore the previous one. Release a GDI resource owned by this code. */
        SelectObject(target,old_brush);SelectObject(target,old_pen);DeleteObject(pen);

        /* Select a drawing object and keep/restore the previous one. */
        HGDIOBJ old_font=SelectObject(target,notebook_title_font);

        /* Choose opaque or transparent text background. Set the text color. */
        SetBkMode(target,TRANSPARENT);SetTextColor(target,RGB(243,239,231));

        /* Draw wide text inside the supplied bounds. */
        RECT title={24,20,bounds.right-70,52};DrawTextW(target,L"Investigator's Notebook",-1,&title,DT_LEFT|DT_SINGLELINE);

        /* Select a drawing object and keep/restore the previous one. Use a system- owned drawing object. */
        SelectObject(target,GetStockObject(DEFAULT_GUI_FONT));SetTextColor(target,RGB(211,178,124));

        /* Copy wide control text into the buffer. */
        wchar_t caption[160];GetWindowTextW(hwnd,caption,160);

        /* Draw wide text inside the supplied bounds. */
        RECT subtitle={24,65,bounds.right-24,90};DrawTextW(target,caption,-1,&subtitle,DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);

        /* Select a drawing object and keep/restore the previous one. Finish the paint operation. */
        SelectObject(target,old_font);EndPaint(hwnd,&paint);return TRUE;
    }                                                   /* Close the preceding block. */
    case WM_DRAWITEM: {                                 /* Draw an owner-drawn control from its item state. */
        /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
        const DRAWITEMSTRUCT *item=(const DRAWITEMSTRUCT *)lp;int primary=item->CtlID==IDC_BTN_CLOSE;

        /* Create a solid-color brush. */
        HBRUSH brush=CreateSolidBrush(primary?RGB(211,178,124):RGB(36,48,52));

        /* Paint the rectangle background. Release a GDI resource owned by this code. */
        FillRect(item->hDC,&item->rcItem,brush);DeleteObject(brush);

        /* Select a drawing object and keep/restore the previous one. Use a system- owned drawing object. */
        HGDIOBJ old=SelectObject(item->hDC,GetStockObject(DEFAULT_GUI_FONT));

        /* Choose opaque or transparent text background. Set the text color. */
        SetBkMode(item->hDC,TRANSPARENT);SetTextColor(item->hDC,primary?RGB(17,23,25):RGB(243,239,231));

        /* Draw wide text inside the supplied bounds. */
        RECT r=item->rcItem;DrawTextW(item->hDC,primary?L"DONE":item->CtlID==IDC_NOTEBOOK_X?L"\x00d7":L"CLEAR",-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

        /* Choose this branch according to the condition shown below. */
        if(item->itemState&ODS_FOCUS){InflateRect(&r,-3,-3);DrawFocusRect(item->hDC,&r);}

        /* Select a drawing object and keep/restore the previous one. */
        SelectObject(item->hDC,old);return TRUE;
    }                                                   /* Close the preceding block. */
    case WM_CLOSE:                                      /* Process a close request for this window. */

        /* Call PostMessageW with the arguments shown; follow the declaration for its return contract. */
        PostMessageW(hwnd, WM_COMMAND, MAKEWPARAM(IDC_BTN_CLOSE, 0), 0);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return TRUE;
    /* Release application resources or clear the closing window state. */
    case WM_DESTROY:

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        notebook_window=NULL;

        /* Choose this branch according to the condition shown below. */
        if(notebook_background)DeleteObject(notebook_background);

        /* Choose this branch according to the condition shown below. */
        if(notebook_panel)DeleteObject(notebook_panel);

        /* Choose this branch according to the condition shown below. */
        if(notebook_title_font)DeleteObject(notebook_title_font);

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        notebook_background=notebook_panel=NULL;notebook_title_font=NULL;

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        s_edit = NULL;

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return TRUE;
    }                                                   /* Close the preceding block. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return FALSE;
}                                                       /* End NotebookDlgProc(). */

/* RUNTIME DIALOG CONSTRUCTION (templates) */


/* write_word()
 * Write one WORD into the in-memory Windows dialog template and advance the output pointer.
 */
/* Function signature: the types show what enters and what this function returns. */
static int write_word(BYTE **pp, WORD v) {
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    *(WORD *)*pp = v;

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    *pp += sizeof(WORD);

    /* Return one according to this function's contract, usually a successful check or handled dialog event. */
    return 1;
}                                                       /* End write_word(). */


/* write_wstr()
 * Write a null-terminated wide string into the dialog template and advance the output pointer.
 */
/* Function signature: the types show what enters and what this function returns. */
static int write_wstr(BYTE **pp, const WCHAR *s) {
    size_t len = wcslen(s) + 1;                         /* Measure a wide-character string. */
    memcpy(*pp, s, len * sizeof(WCHAR));                /* Copy a fixed number of bytes. */

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    *pp += len * sizeof(WCHAR);

    /* Return one according to this function's contract, usually a successful check or handled dialog event. */
    return 1;
}                                                       /* End write_wstr(). */


/* align_dword()
 * Align the dialog-template output address to a four-byte boundary.
 */
/* Function signature: the types show what enters and what this function returns. */
static void align_dword(BYTE **pp) {
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    *pp = (BYTE *)(((uintptr_t)*pp + 3) & ~3);
}                                                       /* End align_dword(). */


/* build_notebook_template()
 * Construct the dialog and child-control descriptions in memory for the Windows dialog API.
 */
/* Function signature: the types show what enters and what this function returns. */
static void build_notebook_template(BYTE *buf, const WCHAR *title) {
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    BYTE *p = buf;

    // DLGTEMPLATE header

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    DLGTEMPLATE *dlg = (DLGTEMPLATE *)p;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    dlg->style = WS_POPUP | WS_VISIBLE | WS_THICKFRAME | WS_CLIPCHILDREN |
                 DS_SETFONT | DS_CENTER;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    dlg->dwExtendedStyle = 0;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    dlg->cdit = 3;                                      // edit, clear button, close button

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    dlg->x = 0;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    dlg->y = 0;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    dlg->cx = 300;                                      // dialog units

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    dlg->cy = 220;

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    p += sizeof(DLGTEMPLATE);

    /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
    write_word(&p, 0);                                  // Menu - none

    /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
    write_word(&p, 0);                                  // Class - none

    /* Write a null-terminated wide string into the dialog template and advance the output pointer. */
    write_wstr(&p, title);                              // Title

    // Font: 8pt Segoe UI

    /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
    write_word(&p, 8);

    /* Write a null-terminated wide string into the dialog template and advance the output pointer. */
    write_wstr(&p, L"Segoe UI");

    /* Align the dialog-template output address to a four-byte boundary. */
    align_dword(&p);

    {                                                   // Control 1: Multiline Edit  /* Open this block. */

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        DLGITEMTEMPLATE *item = (DLGITEMTEMPLATE *)p;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        /* Word wrap is enabled by omitting horizontal-scroll styles. */
        item->style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_BORDER | WS_VSCROLL |
                      ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->dwExtendedStyle = WS_EX_CLIENTEDGE;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->x = 7;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->y = 7;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->cx = 286;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->cy = 170;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->id = IDC_EDIT_NOTES;

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        p += sizeof(DLGITEMTEMPLATE);

        // Predefined class: EDIT = 0x0081

        /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
        write_word(&p, 0xFFFF);

        /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
        write_word(&p, 0x0081);

        // Title - empty

        /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
        write_word(&p, 0);

        // Creation data - none

        /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
        write_word(&p, 0);
        /* Align the dialog-template output address to a four-byte boundary. */
        align_dword(&p);
    }                                                   /* Close the preceding block. */

    {                                                   // Control 2: Clear Button  /* Open this block. */

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        DLGITEMTEMPLATE *item = (DLGITEMTEMPLATE *)p;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->dwExtendedStyle = 0;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->x = 7;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->y = 185;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->cx = 60;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->cy = 14;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->id = IDC_BTN_CLEAR;

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        p += sizeof(DLGITEMTEMPLATE);

        // Predefined class: BUTTON = 0x0080

        /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
        write_word(&p, 0xFFFF);

        /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
        write_word(&p, 0x0080);

        /* Write a null-terminated wide string into the dialog template and advance the output pointer. */
        write_wstr(&p, L"Clear");

        /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
        write_word(&p, 0);
        /* Align the dialog-template output address to a four-byte boundary. */
        align_dword(&p);
    }                                                   /* Close the preceding block. */

    {                                                   // Control 3: Close Button (default)  /* Open this block. */

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        DLGITEMTEMPLATE *item = (DLGITEMTEMPLATE *)p;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->dwExtendedStyle = 0;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->x = 233;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->y = 185;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->cx = 60;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->cy = 14;

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        item->id = IDC_BTN_CLOSE;

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        p += sizeof(DLGITEMTEMPLATE);

        /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
        write_word(&p, 0xFFFF);

        /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
        write_word(&p, 0x0080);

        /* Write a null-terminated wide string into the dialog template and advance the output pointer. */
        write_wstr(&p, L"Close");

        /* Write one WORD into the in-memory Windows dialog template and advance the output pointer. */
        write_word(&p, 0);
    }                                                   // No alignment needed at end  /* Close the preceding block. */
}                                                       /* End build_notebook_template(). */

/* ENTRY POINT */


/* tle_feature_notebook()
 * Open or focus the single modeless Notebook and load the active case without disabling the game.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_feature_notebook(const TleFeatureContext *context) {
    /* Check that the required context/data is present before using it. */
    if (!context || !context->game || !context->game->active_case) {
        /* Show a native message or confirmation. */
        MessageBoxW(context ? context->parent : NULL, L"No active case.", L"Notebook", MB_OK | MB_ICONWARNING);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return;
    }                                                   /* Close the preceding block. */

    /* Declare or initialize the local/shared value used by the following operations. */
    HWND parent = context->parent;

    /* Declare or initialize the local/shared value used by the following operations. */
    int case_id = context->game->active_case->id;

    // Build window title: "Case Title - Notebook"

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    WCHAR title[128]={0};

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *case_title = context->game->active_case->title;

    if (case_title) {                                   /* Choose this branch according to the condition shown below. */
        /* Check identifiers or bounds before using the selected item. */
        if(!MultiByteToWideChar(CP_UTF8, 0, case_title, -1, title, 128))
            /* Copy a wide-character string. */
            wcscpy(title,L"Investigator\x2019s Notebook");
        size_t len = wcslen(title);                     /* Measure a wide-character string. */
        if (len + 12 < 128) {                           /* Choose this branch according to the condition shown below. */
            wcscpy(title + len, L" - Notebook");        /* Copy a wide-character string. */
        }                                               /* Close the preceding block. */
    } else wcscpy(title, L"Investigator's Notebook");   /* Copy a wide-character string. */


    /* Choose this branch according to the condition shown below. */
    if(notebook_window && IsWindow(notebook_window)){
        /* Send this message synchronously using the Unicode API. */
        SendMessageW(notebook_window,NOTEBOOK_SWITCH_CASE,(WPARAM)case_id,(LPARAM)title);

        /* Show or restore the selected window. Request that the tool become the foreground window. */
        ShowWindow(notebook_window,SW_SHOWNORMAL);SetForegroundWindow(notebook_window);

        /* Move keyboard focus to this control. Find a child control by its numeric ID. */
        SetFocus(GetDlgItem(notebook_window,IDC_EDIT_NOTES));return;
    }                                                   /* Close the preceding block. */

    // Allocate buffer for dialog template

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t buf_size = 4096;
    BYTE *buf = (BYTE *)malloc(buf_size);               /* Allocate heap memory. */
    if (!buf) {                                         /* Choose this branch according to the condition shown below. */
        /* Show a native message or confirmation. */
        MessageBoxW(parent, L"Failed to allocate dialog template.", L"Notebook", MB_OK | MB_ICONERROR);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return;
    }                                                   /* Close the preceding block. */

    /* Construct the dialog and child-control descriptions in memory for the Windows dialog API. */
    build_notebook_template(buf, title);

    /* Create a modeless dialog from the in-memory template. Get this executable module handle. */
    HWND result = CreateDialogIndirectParamW(
        GetModuleHandleW(NULL),
        (DLGTEMPLATE *)buf,
        parent,
        NotebookDlgProc,
        (LPARAM)case_id
    );

    free(buf);                                          /* Release heap storage. */
    if (!result)                                        /* Choose this branch according to the condition shown below. */

        /* Show a native message or confirmation. */
        MessageBoxW(parent, L"The notebook window could not be opened.", L"Notebook", MB_OK | MB_ICONERROR);
    /* Use the alternate path when the preceding condition was not selected. */
    else{
        /* Show or restore the selected window. Request that the tool become the foreground window. */
        ShowWindow(result,SW_SHOWNORMAL);SetForegroundWindow(result);

        /* Move keyboard focus to this control. Find a child control by its numeric ID. */
        SetFocus(GetDlgItem(result,IDC_EDIT_NOTES));
    }                                                   /* Close the preceding block. */
}                                                       /* End tle_feature_notebook(). */


/* tle_notebook_message()
 * Let the Windows dialog manager handle keys only for Notebook and its children.
 */
/* Function signature: the types show what enters and what this function returns. */
int tle_notebook_message(MSG *message)
{
    /* Only handle keys sent to this Notebook or one of its controls. */
    if (!message || !notebook_window || !IsWindow(notebook_window)) return 0;
    if (message->hwnd != notebook_window &&
        !IsChild(notebook_window, message->hwnd)) return 0;

    /* Save and close synchronously. A failed save keeps the draft window open. */
    if (message->message == WM_KEYDOWN && message->wParam == VK_ESCAPE) {
        SendMessageW(notebook_window, WM_COMMAND, MAKEWPARAM(IDCANCEL, 0), 0);
        return 1;
    }

    /* Keep normal dialog navigation, including Tab and Shift+Tab. */
    return IsDialogMessageW(notebook_window, message) != 0;
}                                                       /* End tle_notebook_message(). */

/* tle_notebook_sync_case()
 * Tell an open Notebook to save its old case and load the active case.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_notebook_sync_case(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. This line also takes the shown early return. */
    if(!notebook_window || !IsWindow(notebook_window) || !context || !context->game || !context->game->active_case)return;

    /* Declare or initialize the local/shared value used by the following operations. */
    wchar_t title[160]={0};const TleCaseInfo *info=context->game->active_case;

    /* Check identifiers or bounds before using the selected item. */
    if(info->title)MultiByteToWideChar(CP_UTF8,0,info->title,-1,title,128);

    /* Choose this branch according to the condition shown below. */
    if(!title[0])wcscpy(title,L"Investigation");
    wcscat(title,L" - Notebook");                       /* Append a wide-character string. */

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(notebook_window,NOTEBOOK_SWITCH_CASE,(WPARAM)info->id,(LPARAM)title);
}                                                       /* End tle_notebook_sync_case(). */
