/* Saved appearance preferences, a separate editable draft, drawing helpers and the
 * standalone settings implementation. The main shell also draws an in-game modal.
 */
#include "tle_features.h"                               /* Import tle_features.h needed by this file. */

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
/* Define ID_SIZE for later compilation; uses of the name expand to the value/body below. */
#define ID_SIZE       1001

/* Define ID_CONTRAST for later compilation; uses of the name expand to the value/body below. */
#define ID_CONTRAST   1002

/* Define ID_APPLY for later compilation; uses of the name expand to the value/body below. */
#define ID_APPLY      1003

/* Define ID_CANCEL for later compilation; uses of the name expand to the value/body below. */
#define ID_CANCEL     1004

/* Define ID_DEFAULTS for later compilation; uses of the name expand to the value/body below. */
#define ID_DEFAULTS   1005

/* Define ID_SMALL for later compilation; uses of the name expand to the value/body below. */
#define ID_SMALL      1006

/* Define ID_NORMAL for later compilation; uses of the name expand to the value/body below. */
#define ID_NORMAL     1007

/* Define ID_LARGE for later compilation; uses of the name expand to the value/body below. */
#define ID_LARGE      1008

/* Define ID_PRESETS_CARD for later compilation; uses of the name expand to the value/body below. */
#define ID_PRESETS_CARD 1010

/* Define ID_EXACT_CARD for later compilation; uses of the name expand to the value/body below. */
#define ID_EXACT_CARD 1011

/* Define ID_PREVIEW for later compilation; uses of the name expand to the value/body below. */
#define ID_PREVIEW    1009

/* Define DISPLAY_WIDTH for later compilation; uses of the name expand to the value/body below. */
#define DISPLAY_WIDTH 460

/* Define DISPLAY_HEIGHT for later compilation; uses of the name expand to the value/body below. */
#define DISPLAY_HEIGHT 550

/* Define DISPLAY_CLASS for later compilation; uses of the name expand to the value/body below. */
#define DISPLAY_CLASS L"TLE_DisplaySettings"

/* The draft belongs to this modal dialog; it is applied only on Apply. */
/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    const TleFeatureContext *context;

    /* Declare or initialize the local/shared value used by the following operations. */
    HWND size_combo;

    /* Declare or initialize the local/shared value used by the following operations. */
    HWND contrast_check;

    /* Supply the next part of the surrounding declaration, call or data entry. */
    HBRUSH background_brush;
    HBRUSH panel_brush;                                 /* Brush used to paint panel/control backgrounds. */

    /* Declare or initialize the local/shared value used by the following operations. */
    int draft_size;

    /* Declare or initialize the local/shared value used by the following operations. */
    int draft_contrast;
/* Finish this typedef and give the structure/enum its reusable type name. */
} DisplayDialogState;

/* Keep the last applied settings for later openings during this app session. */
/* Declare or initialize the local/shared value used by the following operations. */
static int applied_size = 18;

/* Declare or initialize the local/shared value used by the following operations. */
static int applied_contrast;

/* Presets are shortcuts for size only. Custom pixel values clear their selection. */

/* sync_presets()
 * Make the Small/Default/Large preset controls reflect the current draft text size.
 */
/* Function signature: the types show what enters and what this function returns. */
static void sync_presets(DisplayDialogState *state)
{                                                       /* Open this block. */
    /* Call GetParent with the arguments shown; follow the declaration for its return contract. */
    HWND dialog = GetParent(state->size_combo);
    HWND preview = GetDlgItem(dialog, ID_PREVIEW);      /* Find a child control by its numeric ID. */

    /* Check the required handle/pointer/state before taking this branch. */
    if (preview) InvalidateRect(preview, NULL, FALSE);

    /* Declare or initialize the local/shared value used by the following operations. */
    const int ids[] = {ID_SMALL, ID_NORMAL, ID_LARGE};

    /* Declare or initialize the local/shared value used by the following operations. */
    const int sizes[] = {14, 18, 22};

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (int i = 0; i < 3; i++)

        /* Send this message synchronously using the Unicode API. Find a child control by its numeric ID. */
        SendMessageW(GetDlgItem(dialog, ids[i]), BM_SETCHECK,
                     state->draft_size == sizes[i] ? BST_CHECKED : BST_UNCHECKED, 0);
}                                                       /* End sync_presets(). */

/* Copy the current control values into the temporary draft. */

/* update_draft()
 * Read control values into the settings draft; do not apply them to the game yet.
 */
/* Function signature: the types show what enters and what this function returns. */
static void update_draft(DisplayDialogState *state)
{                                                       /* Open this block. */
    /* Send this message synchronously using the Unicode API. */
    int selected = (int)SendMessageW(state->size_combo, CB_GETCURSEL, 0, 0);

    /* Choose this branch according to the condition shown below. */
    if (selected >= 0 && selected <= 8)

        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        state->draft_size = selected + 14;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    state->draft_contrast =

        /* Send this message synchronously using the Unicode API. */
        SendMessageW(state->contrast_check, BM_GETCHECK, 0, 0) == BST_CHECKED;

    /* Make the Small/Default/Large preset controls reflect the current draft text size. */
    sync_presets(state);
}                                                       /* End update_draft(). */

/* Restore defaults in the draft; the player still has to press Apply. */

/* set_defaults()
 * Restore default values in the settings draft and refresh its controls.
 */
/* Function signature: the types show what enters and what this function returns. */
static void set_defaults(DisplayDialogState *state)
{                                                       /* Open this block. */
    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    state->draft_size = 18;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    state->draft_contrast = 0;

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(state->size_combo, CB_SETCURSEL, 18 - 14, 0);

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(state->contrast_check, BM_SETCHECK, BST_UNCHECKED, 0);

    /* Make the Small/Default/Large preset controls reflect the current draft text size. */
    sync_presets(state);
}                                                       /* End set_defaults(). */

/* Preview uses only the temporary draft. No callback or game-state writes. */

/* draw_display_preview()
 * Draw a sample of the draft size and contrast without changing saved preferences.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_display_preview(const DRAWITEMSTRUCT *item, const DisplayDialogState *state)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    HDC dc = item->hDC;

    /* Declare or initialize the local/shared value used by the following operations. */
    RECT bounds = item->rcItem;

    /* Declare or initialize the local/shared value used by the following operations. */
    int hc = state->draft_contrast;

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    COLORREF bg = hc ? RGB(0,0,0) : RGB(17,23,25);

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    COLORREF panel = hc ? RGB(32,32,32) : RGB(30,41,44);

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    COLORREF fg = hc ? RGB(255,255,255) : RGB(243,239,231);

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    COLORREF accent = hc ? RGB(255,230,0) : RGB(211,178,124);
    HBRUSH brush = CreateSolidBrush(bg);                /* Create a solid-color brush. */

    /* Paint the rectangle background. Release a GDI resource owned by this code. */
    FillRect(dc, &bounds, brush); DeleteObject(brush);

    /* Declare or initialize the local/shared value used by the following operations. */
    RECT card = {bounds.left+12,bounds.top+32,bounds.right-12,bounds.bottom-45};

    /* Create a solid-color brush. Paint the rectangle background. */
    brush=CreateSolidBrush(panel);FillRect(dc,&card,brush);DeleteObject(brush);

    /* Create a solid-color brush. Release a GDI resource owned by this code. */
    brush=CreateSolidBrush(accent);FrameRect(dc,&card,brush);DeleteObject(brush);

    /* Create a wide-character drawing font. */
    HFONT small=CreateFontW(-13,0,0,0,FW_BOLD,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");

    /* Create a wide-character drawing font. */
    HFONT sample=CreateFontW(-state->draft_size,0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");

    /* Select a drawing object and keep/restore the previous one. */
    HGDIOBJ previous=SelectObject(dc,small);

    /* Choose opaque or transparent text background. Set the text color. */
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,fg);

    /* Declare or initialize the local/shared value used by the following operations. */
    RECT caption={bounds.left+12,bounds.top+8,bounds.right-12,bounds.top+28};

    /* Draw wide text inside the supplied bounds. */
    DrawTextW(dc,L"PREVIEW - changes apply only after Apply",-1,&caption,DT_LEFT|DT_SINGLELINE|DT_NOPREFIX);

    /* Declare or initialize the local/shared value used by the following operations. */
    RECT tag={card.left+10,card.top+6,card.right-10,card.top+25};

    /* Set the text color. Draw wide text inside the supplied bounds. */
    SetTextColor(dc,accent);DrawTextW(dc,L"SELECTED STATEMENT",-1,&tag,DT_LEFT|DT_SINGLELINE);

    /* Select a drawing object and keep/restore the previous one. Set the text color. */
    SelectObject(dc,sample);SetTextColor(dc,fg);

    /* Declare or initialize the local/shared value used by the following operations. */
    RECT statement={card.left+10,card.top+29,card.right-10,card.bottom-5};

    /* Draw wide text inside the supplied bounds. */
    DrawTextW(dc,L"I left the lab before the last entry.",-1,&statement,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);

    /* Declare or initialize the local/shared value used by the following operations. */
    RECT button={bounds.left+12,bounds.bottom-35,bounds.right-12,bounds.bottom-8};

    /* Create a solid-color brush. Paint the rectangle background. */
    brush=CreateSolidBrush(hc?RGB(255,255,255):accent);FillRect(dc,&button,brush);DeleteObject(brush);

    /* Select a drawing object and keep/restore the previous one. Set the text color. */
    SelectObject(dc,small);SetTextColor(dc,RGB(0,0,0));

    /* Draw wide text inside the supplied bounds. */
    DrawTextW(dc,L"SAMPLE PRIMARY BUTTON",-1,&button,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

    /* Select a drawing object and keep/restore the previous one. Release a GDI resource owned by this code. */
    SelectObject(dc,previous);DeleteObject(small);DeleteObject(sample);
}                                                       /* End draw_display_preview(). */

/* Owned brushes are released when this settings window closes. */

/* draw_settings_control()
 * Draw an owner-drawn settings control using its state and theme colors.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_settings_control(const DRAWITEMSTRUCT *item)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    HDC dc=item->hDC;RECT r=item->rcItem;

    /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
    int section=item->CtlID==ID_PRESETS_CARD || item->CtlID==ID_EXACT_CARD;

    /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
    int primary=item->CtlID==ID_APPLY;

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    COLORREF bg=primary?RGB(211,178,124):RGB(30,41,44);

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    COLORREF fg=primary?RGB(17,23,25):RGB(243,239,231);

    /* Create a solid-color brush. Paint the rectangle background. */
    HBRUSH brush=CreateSolidBrush(bg);FillRect(dc,&r,brush);DeleteObject(brush);
    /* Create a solid-color brush. */
    brush=CreateSolidBrush(section?RGB(53,68,70):RGB(211,178,124));
    FrameRect(dc,&r,brush);DeleteObject(brush);         /* Release a GDI resource owned by this code. */

    /* Select a drawing object and keep/restore the previous one. Use a system-owned drawing object. */
    HGDIOBJ old=SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));

    /* Choose opaque or transparent text background. Set the text color. */
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,section?RGB(211,178,124):fg);

    /* Copy wide control text into the buffer. */
    wchar_t caption[80];GetWindowTextW(item->hwndItem,caption,80);

    /* Choose this branch according to the condition shown below. */
    if(section){r.left+=14;r.top+=9;r.bottom=r.top+22;}

    /* Choose this branch according to the condition shown below. */
    else if(item->itemState&ODS_SELECTED)OffsetRect(&r,1,1);

    /* Draw wide text inside the supplied bounds. */
    DrawTextW(dc,caption,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|(section?DT_LEFT:DT_CENTER));

    /* Choose this branch according to the condition shown below. */
    if(!section && (item->itemState&ODS_FOCUS)){
        /* Expand or shrink a rectangle. Draw the keyboard-focus indicator. */
        r=item->rcItem;InflateRect(&r,-4,-4);DrawFocusRect(dc,&r);
    }                                                   /* Close the preceding block. */
    SelectObject(dc,old);                               /* Select a drawing object and keep/restore the previous one. */
}                                                       /* End draw_settings_control(). */


/* display_window_proc()
 * Process events for the standalone settings window and keep draft changes separate from applied values.
 */
/* Function signature: the types show what enters and what this function returns. */
static LRESULT CALLBACK display_window_proc(HWND hwnd, UINT message,
                                             WPARAM wParam, LPARAM lParam)
{                                                       /* Open this block. */
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    DisplayDialogState *state = (DisplayDialogState *)
        GetWindowLongPtrW(hwnd, GWLP_USERDATA);         /* Read window-associated pointer/style data. */

    /* Select one handler from the value shown; the case labels below define the choices. */
    switch (message) {
    case WM_NCCREATE: {                                 /* Handle WM NCCREATE in this switch branch. */
        /* Save the caller-owned state while the modal message loop is active. */
        /* Update the value or counter shown; later checks/drawing use the updated state. */
        CREATESTRUCTW *create_info = (CREATESTRUCTW *)lParam;

        /* Store window-associated pointer/style data. Supply the next part of the surrounding declaration, call or data entry. */
        SetWindowLongPtrW(hwnd, GWLP_USERDATA,
                          (LONG_PTR)create_info->lpCreateParams);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return TRUE;
    }                                                   /* Close the preceding block. */

    case WM_CREATE: {                                   /* Create this window state and its child controls. */
        /* Build standard Windows controls so the system supplies their styling. */
        /* Read window-associated pointer/style data. */
        state = (DisplayDialogState *)GetWindowLongPtrW(hwnd, GWLP_USERDATA);

        /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
        if (!state) return -1;

        /* Create a solid-color brush. */
        state->background_brush=CreateSolidBrush(RGB(17,23,25));
        /* Create a solid-color brush. */
        state->panel_brush=CreateSolidBrush(RGB(30,41,44));

        /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
        if(!state->background_brush || !state->panel_brush)return -1;
        /* Use a system-owned drawing object. */
        HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

        /* Create a native window/control using the Unicode API. Supply the
         * next part of the surrounding declaration, call or data entry.
         */
        HWND presets_box = CreateWindowExW(0, L"STATIC", L"QUICK PRESETS",
            WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
            20, 15, 400, 100, hwnd, (HMENU)(INT_PTR)ID_PRESETS_CARD, NULL, NULL);

        /* Declare or initialize the local/shared value used by the following operations. */
        const wchar_t *names[] = {L"Small (14 px)", L"Default (18 px)", L"Large (22 px)"};

        /* Declare or initialize the local/shared value used by the following operations. */
        HWND presets[3];

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (int i = 0; i < 3; i++)

            /* Create a native window/control using the Unicode API. Supply the
             * next part of the surrounding declaration, call or data entry.
             */
            presets[i] = CreateWindowExW(0, L"BUTTON", names[i],
                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_CHECKBOX | BS_PUSHLIKE,
                34 + i * 128, 48, 120, 36, hwnd,
                (HMENU)(INT_PTR)(ID_SMALL + i), NULL, NULL);

        /* Create a native window/control using the Unicode API. Supply the
         * next part of the surrounding declaration, call or data entry.
         */
        HWND exact_box = CreateWindowExW(0, L"STATIC", L"EXACT SIZE AND CONTRAST",
            WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
            20, 130, 400, 115, hwnd, (HMENU)(INT_PTR)ID_EXACT_CARD, NULL, NULL);

        /* Create a native window/control using the Unicode API. Supply the
         * next part of the surrounding declaration, call or data entry.
         */
        HWND size_label = CreateWindowExW(
            0, L"STATIC", L"Text size:", WS_CHILD | WS_VISIBLE,
            34, 162, 120, 25, hwnd, NULL, NULL, NULL);

        /* Create a native window/control using the Unicode API. Supply the
         * next part of the surrounding declaration, call or data entry.
         */
        state->size_combo = CreateWindowExW(
            0, L"COMBOBOX", L"",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                CBS_DROPDOWNLIST | WS_VSCROLL,
            180, 159, 210, 220, hwnd, (HMENU)(INT_PTR)ID_SIZE, NULL, NULL);

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (int size = 14; size <= 22; ++size) {
            /* Declare or initialize the local/shared value used by the following operations. */
            wchar_t label[16];

            /* Call wsprintfW with the arguments shown; follow the declaration for its return contract. */
            wsprintfW(label, L"%d px", size);

            /* Send this message synchronously using the Unicode API. */
            SendMessageW(state->size_combo, CB_ADDSTRING, 0, (LPARAM)label);
        }                                               /* Close the preceding block. */

        /* Send this message synchronously using the Unicode API. Supply the
         * next part of the surrounding declaration, call or data entry.
         */
        SendMessageW(state->size_combo, CB_SETCURSEL,
                     state->draft_size - 14, 0);

        /* Create a native window/control using the Unicode API. Supply the
         * next part of the surrounding declaration, call or data entry.
         */
        state->contrast_check = CreateWindowExW(
            0, L"BUTTON", L"Enable high contrast",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
            34, 202, 330, 25, hwnd, (HMENU)(INT_PTR)ID_CONTRAST, NULL, NULL);

        /* Send this message synchronously using the Unicode API. Supply the
         * next part of the surrounding declaration, call or data entry.
         */
        SendMessageW(state->contrast_check, BM_SETCHECK,
                     state->draft_contrast ? BST_CHECKED : BST_UNCHECKED, 0);

        /* Create a native window/control using the Unicode API. Supply the
         * next part of the surrounding declaration, call or data entry.
         */
        CreateWindowExW(0, L"STATIC", L"Display preview",
            WS_CHILD | WS_VISIBLE | SS_OWNERDRAW,
            20, 260, 400, 180, hwnd, (HMENU)(INT_PTR)ID_PREVIEW, NULL, NULL);

        /* Create a native window/control using the Unicode API. Supply the
         * next part of the surrounding declaration, call or data entry.
         */
        HWND apply_button = CreateWindowExW(
            0, L"BUTTON", L"Apply",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            34, 465, 120, 32, hwnd, (HMENU)(INT_PTR)ID_APPLY, NULL, NULL);

        /* Create a native window/control using the Unicode API. Supply the
         * next part of the surrounding declaration, call or data entry.
         */
        HWND defaults_button = CreateWindowExW(
            0, L"BUTTON", L"Restore Defaults", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            164, 465, 126, 32, hwnd, (HMENU)(INT_PTR)ID_DEFAULTS, NULL, NULL);

        /* Create a native window/control using the Unicode API. Supply the
         * next part of the surrounding declaration, call or data entry.
         */
        HWND cancel_button = CreateWindowExW(
            0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            300, 465, 110, 32, hwnd, (HMENU)(INT_PTR)ID_CANCEL, NULL, NULL);

        /* Declare or initialize the local/shared value used by the following operations. */
        HWND controls[] = { presets_box, presets[0], presets[1], presets[2], exact_box, size_label, state->size_combo,

                            /* Supply the next part of the surrounding declaration, call or data entry. */
                            state->contrast_check, apply_button,

                            /* Supply the next part of the surrounding declaration, call or data entry. */
                            defaults_button, cancel_button };

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (size_t i = 0; i < sizeof(controls) / sizeof(controls[0]); ++i)

            if (controls[i])                            /* Choose this branch according to the condition shown below. */

                /* Send this message synchronously using the Unicode API. */
                SendMessageW(controls[i], WM_SETFONT, (WPARAM)font, TRUE);

        /* Make the Small/Default/Large preset controls reflect the current draft text size. */
        sync_presets(state);

        /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
        return 0;
    }                                                   /* Close the preceding block. */

    case WM_COMMAND:                                    /* Route a child-control notification or command ID. */
        /* Selection changes update only the draft; Apply commits it to the game. */
        /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
        if (!state) return 0;

        /* Select one handler from the value shown; the case labels below define the choices. */
        switch (LOWORD(wParam)) {
        case ID_SMALL:                                  /* Handle ID SMALL in this switch branch. */
        case ID_NORMAL:                                 /* Handle ID NORMAL in this switch branch. */
        case ID_LARGE:                                  /* Handle ID LARGE in this switch branch. */

            /* Update this named field in the current structure; the right-hand side supplies the new value. */
            state->draft_size = 14 + 4 * (LOWORD(wParam) - ID_SMALL);

            /* Send this message synchronously using the Unicode API. */
            SendMessageW(state->size_combo, CB_SETCURSEL, state->draft_size - 14, 0);

            /* Make the Small/Default/Large preset controls reflect the current draft text size. */
            sync_presets(state);

            /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
            return 0;
        case ID_SIZE:                                   /* Handle ID SIZE in this switch branch. */

            /* Choose this branch according to the condition shown below. */
            if (HIWORD(wParam) == CBN_SELCHANGE) update_draft(state);

            /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
            return 0;
        case ID_CONTRAST:                               /* Handle ID CONTRAST in this switch branch. */

            /* Choose this branch according to the condition shown below. */
            if (HIWORD(wParam) == BN_CLICKED) update_draft(state);

            /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
            return 0;
        case ID_DEFAULTS:                               /* Handle ID DEFAULTS in this switch branch. */

            /* Restore default values in the settings draft and refresh its controls. */
            set_defaults(state);

            /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
            return 0;
        case ID_APPLY:                                  /* Handle ID APPLY in this switch branch. */

            /* Read control values into the settings draft; do not apply them to the game yet. */
            update_draft(state);

            /* Choose this branch according to the condition shown below. */
            if (state->draft_size < 14 || state->draft_size > 22) {
                /* Show a native message or confirmation. */
                MessageBoxW(hwnd, L"Select a text size between 14 and 22.",
                            L"Invalid text size", MB_OK | MB_ICONWARNING);

                /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
                return 0;
            }                                           /* Close the preceding block. */

            /* Choose this branch according to the condition shown below. */
            if (!state->context || !state->context->apply_display) {
                /* Show a native message or confirmation. */
                MessageBoxW(hwnd, L"The display settings callback is unavailable.",
                            L"Display settings", MB_OK | MB_ICONERROR);

                /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
                return 0;
            }                                           /* Close the preceding block. */

            /* Apply clamped text-size/contrast preferences and clear outdated
             * cached fonts. Supply the next part of the surrounding declaration, call or
             * data entry.
             */
            state->context->apply_display(state->draft_size,
                                          state->draft_contrast);

            /* Update the value or counter shown; later checks/drawing use the updated state. */
            applied_size = state->draft_size;

            /* Update the value or counter shown; later checks/drawing use the updated state. */
            applied_contrast = state->draft_contrast;
            DestroyWindow(hwnd);                        /* Destroy this window and start its cleanup messages. */

            /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
            return 0;
        case IDCANCEL:                                  /* Handle IDCANCEL in this switch branch. */
        case ID_CANCEL:                                 /* Handle ID CANCEL in this switch branch. */
            DestroyWindow(hwnd);                        /* Destroy this window and start its cleanup messages. */

            /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
            return 0;
        }                                               /* Close the preceding block. */
        break;                                          /* Leave this switch/loop so execution continues after it. */

    /* Handle background repaint so old text/pixels do not remain. */
    case WM_ERASEBKGND:

        /* Choose this branch according to the condition shown below. */
        if(state && state->background_brush){
            RECT client;GetClientRect(hwnd,&client);    /* Read the client drawing area. */

            /* Paint the rectangle background. */
            FillRect((HDC)wParam,&client,state->background_brush);return 1;
        }                                               /* Close the preceding block. */
        break;                                          /* Leave this switch/loop so execution continues after it. */
    case WM_CTLCOLORSTATIC:                             /* Supply colors/brushes for labels and read-only edits. */
    case WM_CTLCOLORBTN:                                /* Handle WM CTLCOLORBTN in this switch branch. */
    case WM_CTLCOLORLISTBOX:                            /* Supply the result-list background and text colors. */

        /* Choose this branch according to the condition shown below. */
        if(state && state->panel_brush){
            /* Set the text color. */
            SetTextColor((HDC)wParam,RGB(243,239,231));
            SetBkColor((HDC)wParam,RGB(30,41,44));      /* Set the text background color. */

            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return (LRESULT)state->panel_brush;
        }                                               /* Close the preceding block. */
        break;                                          /* Leave this switch/loop so execution continues after it. */
    case WM_DRAWITEM:                                   /* Draw an owner-drawn control from its item state. */

        /* Check identifiers or bounds before using the selected item. */
        if (state && ((DRAWITEMSTRUCT *)lParam)->CtlID == ID_PREVIEW) {
            /* Draw a sample of the draft size and contrast without changing saved preferences. */
            draw_display_preview((const DRAWITEMSTRUCT *)lParam, state);

            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return TRUE;
        }                                               /* Close the preceding block. */

        /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
        if(state){draw_settings_control((const DRAWITEMSTRUCT *)lParam);return TRUE;}

        break;                                          /* Leave this switch/loop so execution continues after it. */
    /* Release application resources or clear the closing window state. */
    case WM_DESTROY:
        if(state){                                      /* Choose this branch according to the condition shown below. */
            /* Choose this branch according to the condition shown below. */
            if(state->background_brush)DeleteObject(state->background_brush);

            /* Choose this branch according to the condition shown below. */
            if(state->panel_brush)DeleteObject(state->panel_brush);

            /* Update this named field in the current structure; the right-hand side supplies the new value. */
            state->background_brush=NULL;state->panel_brush=NULL;
        }                                               /* Close the preceding block. */

        /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
        return 0;
    case WM_CLOSE:                                      /* Process a close request for this window. */
        DestroyWindow(hwnd);                            /* Destroy this window and start its cleanup messages. */

        /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
        return 0;
    }                                                   /* Close the preceding block. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return DefWindowProcW(hwnd, message, wParam, lParam);
}                                                       /* End display_window_proc(). */


/* display_move_focus()
 * Move keyboard focus among the settings controls.
 */
/* Function signature: the types show what enters and what this function returns. */
static int display_move_focus(HWND dialog, int backwards)
{                                                       /* Open this block. */
    HWND current = GetFocus();                          /* Read the focused control. */

    /* Check whether a window belongs to this parent. */
    HWND next = (current == dialog || !IsChild(dialog, current))
        ? GetDlgItem(dialog, ID_SIZE)                   /* Find a child control by its numeric ID. */

        /* Find the next eligible Tab-stop control. */
        : GetNextDlgTabItem(dialog, current, backwards != 0);

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (!next) return 0;
    SetFocus(next);                                     /* Move keyboard focus to this control. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return GetFocus() == next;
}                                                       /* End display_move_focus(). */


/* display_dialog_key()
 * Handle settings-window keyboard input without taking messages from unrelated windows.
 */
/* Function signature: the types show what enters and what this function returns. */
static int display_dialog_key(HWND dialog, MSG *message)
{                                                       /* Open this block. */
    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (message->hwnd != dialog && !IsChild(dialog, message->hwnd)) return 0;

    /* Handle Escape in the window or screen that owns this message. */
    if (message->message == WM_KEYDOWN && message->wParam == VK_ESCAPE) {
        /* Send this message synchronously using the Unicode API. */
        SendMessageW(dialog, WM_COMMAND, ID_CANCEL, 0);

        /* Return one according to this function's contract, usually a successful check or handled dialog event. */
        return 1;
    }                                                   /* Close the preceding block. */

    /* Handle Tab navigation rather than typing a tab into the wrong control. */
    if (message->message == WM_KEYDOWN && message->wParam == VK_TAB)

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return display_move_focus(dialog, (GetKeyState(VK_SHIFT) & 0x8000) != 0);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return IsDialogMessageW(dialog, message) != 0;
}                                                       /* End display_dialog_key(). */


/* tle_feature_display()
 * Open the standalone settings implementation; the shell normally uses its own in-game display modal.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_feature_display(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. This line also takes the shown early return. */
    if (!context) return;

    /* Register the window class once; later calls reuse the same class. */
    HINSTANCE instance = GetModuleHandleW(NULL);        /* Get this executable module handle. */

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    WNDCLASSEXW wc = { 0 };

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    wc.cbSize = sizeof(wc);

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    wc.lpfnWndProc = display_window_proc;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    wc.hInstance = instance;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    wc.lpszClassName = DISPLAY_CLASS;
    /* Load a standard cursor. */
    wc.hCursor = LoadCursorW(NULL, MAKEINTRESOURCEW(32512));

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);

    /* Choose this branch according to the condition shown below. */
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return;

    /* Initialize this opening from the most recently applied preferences. */
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    DisplayDialogState state = { 0 };

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    state.context = context;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    state.draft_size = applied_size;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    state.draft_contrast = applied_contrast;

    /* Declare or initialize the local/shared value used by the following operations. */
    int x = CW_USEDEFAULT;

    /* Declare or initialize the local/shared value used by the following operations. */
    int y = CW_USEDEFAULT;

    /* Declare or initialize the local/shared value used by the following operations. */
    RECT parent_rect;

    /* Choose this branch according to the condition shown below. */
    if (context->parent && GetWindowRect(context->parent, &parent_rect)) {
        /* Update the value or counter shown; later checks/drawing use the updated state. */
        x = parent_rect.left +

            /* Supply the next part of the surrounding declaration, call or data entry. */
            ((parent_rect.right - parent_rect.left) - DISPLAY_WIDTH) / 2;

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        y = parent_rect.top +

            /* Supply the next part of the surrounding declaration, call or data entry. */
            ((parent_rect.bottom - parent_rect.top) - DISPLAY_HEIGHT) / 2;
    }                                                   /* Close the preceding block. */

    /* Create the owned settings window centered over the game when possible. */
    /* Create a native window/control using the Unicode API. Supply the next
     * part of the surrounding declaration, call or data entry.
     */
    HWND dialog = CreateWindowExW(
        WS_EX_DLGMODALFRAME, DISPLAY_CLASS, L"Display Settings",
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        x, y, DISPLAY_WIDTH, DISPLAY_HEIGHT, context->parent, NULL, instance, &state);

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (!dialog) return;

    /* Disable the game while the settings window is open, then run its loop. */
    /* Choose this branch according to the condition shown below. */
    if (context->parent) EnableWindow(context->parent, FALSE);
    ShowWindow(dialog, SW_SHOW);                        /* Show or restore the selected window. */
    UpdateWindow(dialog);                               /* Paint the invalid region now. */
    SetFocus(state.size_combo);                         /* Move keyboard focus to this control. */

    /* Supply the next part of the surrounding declaration, call or data entry. */
    MSG msg;

    /* Repeat while the condition holds; read the exit condition before following the body. */
    while (IsWindow(dialog)) {
        /* Wait for the next thread message; zero means quit and negative means error. */
        BOOL result = GetMessageW(&msg, NULL, 0, 0);

        if (result <= 0) {                              /* Choose this branch according to the condition shown below. */
            /* Choose this branch according to the condition shown below. */
            if (result == 0) PostQuitMessage((int)msg.wParam);
            break;                                      /* Leave this switch/loop so execution continues after it. */
        }                                               /* Close the preceding block. */

        /* Choose this branch according to the condition shown below. */
        if (!display_dialog_key(dialog, &msg)) {
            /* Translate a key message into character messages when needed. */
            TranslateMessage(&msg);
            DispatchMessageW(&msg);                     /* Deliver the message to its window procedure. */
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Restore interaction with the game after the dialog closes. */
    /* Choose this branch according to the condition shown below. */
    if (IsWindow(dialog)) DestroyWindow(dialog);

    if (context->parent) {                              /* Choose this branch according to the condition shown below. */
        EnableWindow(context->parent, TRUE);            /* Change whether the window accepts input. */
        SetForegroundWindow(context->parent);           /* Request that the tool become the foreground window. */
    }                                                   /* Close the preceding block. */
}                                                       /* End tle_feature_display(). */
/* The game shell renders the modal; this module owns saved preferences. */

/* tle_display_begin()
 * Copy saved display preferences into a fresh draft.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_display_begin(TleDisplayDraft *draft)
{                                                       /* Open this block. */
    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (!draft) return;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    draft->text_size=applied_size;draft->high_contrast=applied_contrast;
}                                                       /* End tle_display_begin(). */

/* tle_display_defaults()
 * Set draft size/contrast to the defaults without applying them.
 */
/* Function signature: the types show what enters and what this function returns. */
void tle_display_defaults(TleDisplayDraft *draft)
{                                                       /* Open this block. */
    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if (!draft) return;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    draft->text_size=18;draft->high_contrast=0;
}                                                       /* End tle_display_defaults(). */

/* tle_display_apply()
 * Reject invalid draft values and apply valid preferences through the supplied shell callback.
 */
/* Function signature: the types show what enters and what this function returns. */
int tle_display_apply(const TleFeatureContext *context, const TleDisplayDraft *draft)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. */
    if (!context || !context->apply_display || !draft || draft->text_size<14 || draft->text_size>22 ||
        (draft->high_contrast!=0 && draft->high_contrast!=1))return 0;

    /* Apply clamped text-size/contrast preferences and clear outdated cached fonts. */
    context->apply_display(draft->text_size,draft->high_contrast);

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    applied_size=draft->text_size;applied_contrast=draft->high_contrast;

    /* Return one according to this function's contract, usually a successful check or handled dialog event. */
    return 1;
}                                                       /* End tle_display_apply(). */
