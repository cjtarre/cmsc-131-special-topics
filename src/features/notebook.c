#include "tle_features.h"
#include <windowsx.h>
#include <stdlib.h>
#include <string.h>

/* INVESTIGATOR TOOL: Investigator's notebook
   Build: make FEATURE_NOTEBOOK=1
   Read: CONTRIBUTING.md -> Investigator's notebook.

   Goal: let the player type, edit, and clear personal notes. The sidebar
   already calls this function; replace the placeholder with your window.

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
   A modal window avoids switching cases while the editor is open.
   Personal notes are not evidence and must never affect the verdict.
   Check: reopen notes, switch cases, cancel Clear, confirm Clear, and
   paste a long note. Closing the app may discard notes for this version.
*/

void tle_feature_notebook(const TleFeatureContext *context)

/* STRUCTS */

#define TLE_MAX_CASES 3				// 3 cases

typedef struct {
    int case_id;                    // cases 1-3
    wchar_t *text;                  // text content; NULL = empty
    size_t capacity;                // allocated memory (includes terminator)
} NotebookEntry;

// declare fixed # of notebooks
static NotebookEntry s_notes[TLE_MAX_CASES] = {0};

// fixed constants per operation
#define IDC_EDIT_NOTES   1001
#define IDC_BTN_CLEAR    1002
#define IDC_BTN_CLOSE    1003

/* HELPERS */ 

// fetch entry for a case; creates entry if NULL
// returns the pointer to said entry
static NotebookEntry *nb_fetch(int case_id) {
	return case_id < 1 || case_id > TLE_MAX_CASES
		? NULL 
		: &s_notes[case_id - 1];
}


// checks if entry has content
// returns 1 (true) or 0 (false)
static int nb_has_content(int case_id) {
    NotebookEntry *entry = nb_fetch(case_id);
    return 
		entry && 						// entry exists
		entry->text && 					// text content exists
		entry->text[0] != L'\0';		// string not empty (is not null term)
}


// fill EDIT window with text content from entry
static void nb_load_edit(HWND edit, int case_id) {
    NotebookEntry *entry = nb_fetch(case_id);

	SetWindowTextW(
		edit, 
		entry && entry->text 
			? entry->text
			: L""
		)
}

// save content from EDIT window to entry
static int nb_save_edit(HWND edit, int case_id){
    
	// get entry
	NotebookEntry *entry = nb_fetch(case_id);
    if (!entry)	return 0;

    int len = GetWindowTextLengthW(edit);
    if (len < 0) return 0;

    size_t needed = (size_t)len + 1; 	// +1 for null terminator

	// check if need to allocate memory
    if (needed > entry->capacity) {
        wchar_t *new_text = (wchar_t *)realloc(entry->text, needed * sizeof(wchar_t));

		// exit on allocation failed
        if (!new_text) return 0;

		// update buffer pointer and capacity
        entry->text = new_text;
        entry->capacity = needed;
    }

	// update entry with new content
    if (len > 0) GetWindowTextW(edit, entry->text, len + 1);
    else if (entry->text) entry->text[0] = L'\0';
    return 1;
}

// free memory + data used by entry
static void nb_clear(int case_id){
    NotebookEntry *entry = nb_fetch(case_id);
    if (entry && entry->text) {
        free(entry->text);
        entry->text = NULL;
        entry->capacity = 0;
    }
}

/* DIALOG PROCEDURE */

// WINDOW event handler
// receives inputs from window interactions
static INT_PTR CALLBACK NotebookDlgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    
	// which case and which window it owns
	static int s_case_id = 0;
    static HWND s_edit = NULL;

	// determines which event to do based on msg received
	switch (msg) {

		// init - runs once (startup)
	    case WM_INITDIALOG:
			// update metadata 
	        s_case_id = (int)lp;
	        s_edit = GetDlgItem(hwnd, IDC_EDIT_NOTES);
	        
			// open window
			nb_load_edit(s_edit, s_case_id);
	        return TRUE;

		// trigger an operation
	    case WM_COMMAND:
	        switch (LOWORD(wp)) {
				
				// clear text from window
	        	case IDC_BTN_CLEAR:
	        	    if (nb_has_content(s_case_id)) {
	        	        if (MessageBoxW(hwnd, L"Clear all notes for this case?", L"Confirm Clear",
	        	                        MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES) {
	        	            nb_clear(s_case_id);
	        	            SetWindowTextW(s_edit, L"");
	        	        }
	        	    }
	        	    return TRUE;
				
				// close window
	        	case IDC_BTN_CLOSE:

				// update on saving or closing [nb_save_edit handles both cases]
	        	case IDOK:
	        	case IDCANCEL:
	        	    nb_save_edit(s_edit, s_case_id);
	        	    EndDialog(hwnd, 0);
	        	    return TRUE;
	        	}
	        break;

		// closes window (remove from view)
	    case WM_CLOSE:
	        PostMessageW(hwnd, WM_COMMAND, MAKEWPARAM(IDC_BTN_CLOSE, 0), 0);
	        return TRUE;

		// destroys window (terminate)
	    case WM_DESTROY:
	        s_edit = NULL;
	        return TRUE;
	    }
    return FALSE;
}

/* RUNTIME DIALOG CONSTRUCTION (templates) */

static int write_word(BYTE **pp, WORD v) {
    *(WORD *)*pp = v;
    *pp += sizeof(WORD);
    return 1;
}

static int write_wstr(BYTE **pp, const WCHAR *s) {
    size_t len = wcslen(s) + 1;
    memcpy(*pp, s, len * sizeof(WCHAR));
    *pp += len * sizeof(WCHAR);
    return 1;
}

static void align_dword(BYTE **pp) {
    *pp = (BYTE *)(((uintptr_t)*pp + 3) & ~3);
}

static void build_notebook_template(BYTE *buf, size_t buf_size, const WCHAR *title) {
    BYTE *p = buf;

    // DLGTEMPLATE header
    DLGTEMPLATE *dlg = (DLGTEMPLATE *)p;
    dlg->style = WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_VISIBLE |
                 DS_MODALFRAME | DS_SETFONT | DS_CENTER;
    dlg->dwExtendedStyle = 0;
    dlg->cdit = 3;				// edit, clear button, close button
    dlg->x = 0;
    dlg->y = 0;
    dlg->cx = 300; 				// dialog units 
    dlg->cy = 220;
    p += sizeof(DLGTEMPLATE);

    write_word(&p, 0);			// Menu - none
    write_word(&p, 0);			// Class - none
    write_wstr(&p, title);		// Title
    
	// Font: 8pt Segoe UI
    write_word(&p, 8);
    write_word(&p, FW_NORMAL);
    *(BYTE *)p = 0; p += sizeof(BYTE); // italic
    write_wstr(&p, L"Segoe UI");

    align_dword(&p);

    { // Control 1: Multiline Edit
        DLGITEMTEMPLATE *item = (DLGITEMTEMPLATE *)p;
        item->style = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_HSCROLL |
                      ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL | ES_AUTOHSCROLL;
        item->dwExtendedStyle = WS_EX_CLIENTEDGE;
        item->x = 7;
        item->y = 7;
        item->cx = 286;
        item->cy = 170;
        item->id = IDC_EDIT_NOTES;
        p += sizeof(DLGITEMTEMPLATE);

        // Predefined class: EDIT = 0x0081
        write_word(&p, 0xFFFF);
        write_word(&p, 0x0081);

        // Title - empty
        write_word(&p, 0);

        // Creation data - none
        write_word(&p, 0);
        align_dword(&p);
    }

    { // Control 2: Clear Button
        DLGITEMTEMPLATE *item = (DLGITEMTEMPLATE *)p;
        item->style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON;
        item->dwExtendedStyle = 0;
        item->x = 7;
        item->y = 185;
        item->cx = 60;
        item->cy = 14;
        item->id = IDC_BTN_CLEAR;
        p += sizeof(DLGITEMTEMPLATE);

        // Predefined class: BUTTON = 0x0080
        write_word(&p, 0xFFFF);
        write_word(&p, 0x0080);
        write_wstr(&p, L"Clear");
        write_word(&p, 0);
        align_dword(&p);
    }

    { // Control 3: Close Button (default)
		DLGITEMTEMPLATE *item = (DLGITEMTEMPLATE *)p;
        item->style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON;
        item->dwExtendedStyle = 0;
        item->x = 233;
        item->y = 185;
        item->cx = 60;
        item->cy = 14;
        item->id = IDC_BTN_CLOSE;
        p += sizeof(DLGITEMTEMPLATE);
        write_word(&p, 0xFFFF);
        write_word(&p, 0x0080);
        write_wstr(&p, L"Close");
        write_word(&p, 0);  
    } // No alignment needed at end 
}

/* ENTRY POINT */

void tle_feature_notebook(const TleFeatureContext *context) {
    if (!context || !context->game || !context->game->active_case) {
        MessageBoxW(context->parent, L"No active case.", L"Notebook", MB_OK | MB_ICONWARNING);
        return;
    }

    HWND parent = context->parent;
    int case_id = context->game->active_case->id;

    // Build window title: "Case Title - Notebook"
    WCHAR title[128];
    const char *case_title = context->game->active_case->title;
    if (case_title) {
        MultiByteToWideChar(CP_UTF8, 0, case_title, -1, title, 128);
        size_t len = wcslen(title);
        if (len + 12 < 128) {
            wcscpy(title + len, L" - Notebook");
        }
    } else wcscpy(title, L"Investigator's Notebook");
    

    // Allocate buffer for dialog template
    size_t buf_size = 4096;
    BYTE *buf = (BYTE *)malloc(buf_size);
    if (!buf) {
        MessageBoxW(parent, L"Failed to allocate dialog template.", L"Notebook", MB_OK | MB_ICONERROR);
        return;
    }

    build_notebook_template(buf, buf_size, title);

    DialogBoxIndirectParamW(
        GetModuleHandleW(NULL),
        (DLGTEMPLATE *)buf,
        parent,
        NotebookDlgProc,
        (LPARAM)case_id
    );

    free(buf);
}