/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
/* Real Win32 dialog and note buffers; predictable confirmations and allocation failures. */
#include "tle_features.h"                               /* Import tle_features.h needed by this file. */
#include <stdio.h>                                      /* Import stdio.h needed by this file. */
#include <stdlib.h>                                     /* Import stdlib.h needed by this file. */
#include <string.h>                                     /* Import string.h needed by this file. */

/* Assembly-internal symbols exposed for testing */
typedef struct {
    int case_id;
    wchar_t *text;
    size_t capacity;
} NotebookEntry;

extern NotebookEntry s_notes[3];
extern NotebookEntry *nb_fetch(int case_id);

/* Declare or initialize the local/shared value used by the following operations. */
static int answer=IDNO,prompts,closed,fail_allocation,actually_destroy;

/* Test hook for allocation failure simulation */
extern void* (*realloc_hook)(void*, size_t);
static void* test_realloc_hook(void* ptr, size_t size) {
    return fail_allocation ? NULL : realloc(ptr, size);
}

/* test_message()
 * Count the confirmation prompt and return the controlled test answer.
 */
/* Function signature: the types show what enters and what this function returns. */
static int WINAPI test_message(HWND parent,LPCWSTR text,LPCWSTR title,UINT flags)
{                                                       /* Open this block. */
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    (void)parent;(void)text;(void)title;(void)flags;prompts++;return answer;
}                                                       /* End test_message(). */

/* test_destroy()
 * Count a close attempt; destroy the real test window only when the test flag requests it.
 */
/* Function signature: the types show what enters and what this function returns. */
static BOOL WINAPI test_destroy(HWND window)
{                                                       /* Open this block. */
    /* Destroy this window and start its cleanup messages. */
    closed++;return actually_destroy?DestroyWindow(window):TRUE;
}                                                       /* End test_destroy(). */

/* Replace this call inside the test so time, confirmations or failures can be controlled. */
#define MessageBoxW test_message

/* Replace this call inside the test so time, confirmations or failures can be controlled. */
#define DestroyWindow test_destroy

#include "../src/features/notebook.c"                   /* Import ../src/features/notebook.c needed by this file. */
/* Remove this temporary macro replacement before later code is compiled. */
#undef MessageBoxW
/* Remove this temporary macro replacement before later code is compiled. */
#undef DestroyWindow

/* Declare or initialize the local/shared value used by the following operations. */
static int failures;

/* Test assertion helper: print PASS/FAIL and count failures without changing production rules. */
#define CHECK(ok,label) do{if(ok)printf("PASS %s\n",label);else{printf("FAIL %s\n",label);failures++;}}while(0)

/* main()
 * Run this test executable, print PASS/FAIL outcomes and return a nonzero exit status if a check failed.
 */
/* Function signature: the types show what enters and what this function returns. */
int main(void)
{                                                       /* Open this block. */
    realloc_hook = test_realloc_hook;                   /* Install test realloc hook */

    puts("\nNOTEBOOK / Allocation size boundaries");
    CHECK(nb_save_text(1, L"Keep", 4),
          "prepare saved note for overflow checks");

    CHECK(!nb_save_text(1, L"", (size_t)0x7fffffffU) &&
          !nb_save_text(1, L"", (size_t)0x80000000U) &&
          !nb_save_text(1, L"", (size_t)-1),
          "reject lengths that overflow UTF-16 allocation");

    const wchar_t *saved_note = nb_load_text(1);
    CHECK(saved_note && wcscmp(saved_note, L"Keep") == 0,
          "rejected lengths preserve the saved note");
    nb_clear(1);

    BYTE *buffer=calloc(1,4096);                        /* Allocate zeroed heap memory. */

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if(!buffer)return 1;

    /* Construct the dialog and child-control descriptions in memory for the Windows dialog API. */
    build_notebook_template(buffer,L"Notebook test");

    /* Create a modeless dialog from the in-memory template. Get this executable module handle. */
    HWND dialog=CreateDialogIndirectParamW(GetModuleHandleW(NULL),(DLGTEMPLATE *)buffer,NULL,NotebookDlgProc,1);
    free(buffer);                                       /* Release heap storage. */

    /* Verify: standard notebook template creates a real Windows dialog. */
    puts("\nNOTEBOOK / Window, theme and controls");
    CHECK(dialog!=NULL,"standard notebook template creates a real Windows dialog");

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if(!dialog)return 1;

    /* Verify: Notebook is borderless with an in-panel close button. */
    CHECK(!(GetWindowLongPtrW(dialog,GWL_STYLE)&WS_CAPTION) && GetDlgItem(dialog,IDC_NOTEBOOK_X),
          "Notebook is borderless with an in-panel close button");

    /* Verify: Notebook omits the native white dialog frame. */
    CHECK(!(GetWindowLongPtrW(dialog,GWL_EXSTYLE)&WS_EX_DLGMODALFRAME) &&
          !(GetWindowLongPtrW(dialog,GWL_STYLE)&WS_DLGFRAME),"Notebook omits the native white dialog frame");
    HDC theme_dc=GetDC(dialog);                         /* Obtain a drawing context. */

    /* Send this message synchronously using the Unicode API. Find a child control by its numeric ID. */
    LRESULT theme_brush=SendMessageW(dialog,WM_CTLCOLOREDIT,(WPARAM)theme_dc,(LPARAM)GetDlgItem(dialog,IDC_EDIT_NOTES));

    /* Verify: Notebook editor uses the game panel colors. */
    CHECK(theme_brush && GetBkColor(theme_dc)==RGB(30,41,44) && GetTextColor(theme_dc)==RGB(243,239,231),
          "Notebook editor uses the game panel colors");
    ReleaseDC(dialog,theme_dc);                         /* Release a drawing context obtained from a window. */
    HWND edit=GetDlgItem(dialog,IDC_EDIT_NOTES);        /* Find a child control by its numeric ID. */

    /* Verify: notebook editor and action buttons are created. */
    CHECK(edit && GetDlgItem(dialog,IDC_BTN_CLEAR) && GetDlgItem(dialog,IDC_BTN_CLOSE),"notebook editor and action buttons are created");

    /* Verify: notes editor participates in Tab navigation. */
    CHECK((GetWindowLongPtrW(edit,GWL_STYLE)&WS_TABSTOP)!=0,"notes editor participates in Tab navigation");

    /* Verify: Tab from notes reaches Clear. */
    CHECK(GetNextDlgTabItem(dialog,edit,FALSE)==GetDlgItem(dialog,IDC_BTN_CLEAR),"Tab from notes reaches Clear");

    /* Verify: invalid case IDs are rejected. */
    CHECK(!nb_fetch(0) && !nb_fetch(4),"invalid case IDs are rejected");

    /* Replace control text using the Unicode API. */
    SetWindowTextW(edit,L"First unsaved note");answer=IDNO;

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(dialog,WM_COMMAND,IDC_BTN_CLEAR,0);

    /* Verify: Clear asks about newly typed notes and No preserves the draft. */
    puts("\nNOTEBOOK / Clear confirmations");
    CHECK(prompts==1 && GetWindowTextLengthW(edit)>0,"Clear asks about newly typed notes and No preserves the draft");

    /* Send this message synchronously using the Unicode API. */
    answer=IDYES;SendMessageW(dialog,WM_COMMAND,IDC_BTN_CLEAR,0);

    /* Verify: confirmed Clear removes first-use unsaved notes. */
    CHECK(GetWindowTextLengthW(edit)==0 && !s_notes[0].text,"confirmed Clear removes first-use unsaved notes");

    /* Send this message synchronously using the Unicode API. */
    int previous_prompts=prompts;SendMessageW(dialog,WM_COMMAND,IDC_BTN_CLEAR,0);

    /* Verify: clearing an empty editor does not prompt. */
    CHECK(prompts==previous_prompts,"clearing an empty editor does not prompt");
    /* Allocate heap memory. */
    size_t length=70000;wchar_t *large=malloc((length+1)*sizeof(wchar_t));

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if(!large){DestroyWindow(dialog);return 1;}

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<length;i++){large[i]=L'\x00f1';}

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    large[length]=0;
    SetWindowTextW(edit,large);                         /* Replace control text using the Unicode API. */

    /* Verify: long Unicode notes retain more than 64K characters. */
    puts("\nNOTEBOOK / Text storage and case isolation");
    CHECK(GetWindowTextLengthW(edit)==(int)length && nb_save_edit(edit,1) && wcslen(s_notes[0].text)==length,
          "long Unicode notes retain more than 64K characters");

    /* Send this message synchronously using the Unicode API. Replace control text using the Unicode API. */
    SendMessageW(dialog,WM_INITDIALOG,0,2);SetWindowTextW(edit,L"Case two only");

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(dialog,WM_COMMAND,IDC_BTN_CLOSE,0);

    /* Verify: Close saves the current case notes. */
    CHECK(closed==1 && s_notes[1].text && wcscmp(s_notes[1].text,L"Case two only")==0,"Close saves the current case notes");

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(dialog,WM_INITDIALOG,0,1);

    /* Verify: switching cases restores separate note buffers. */
    CHECK(GetWindowTextLengthW(edit)==(int)length && s_notes[1].text && wcscmp(s_notes[1].text,L"Case two only")==0,
          "switching cases restores separate note buffers");

    /* Send this message synchronously using the Unicode API. */
    answer=IDNO;SendMessageW(dialog,WM_COMMAND,IDC_BTN_CLEAR,0);

    /* Verify: cancel Clear preserves previously saved notes. */
    CHECK(GetWindowTextLengthW(edit)==(int)length,"cancel Clear preserves previously saved notes");

    /* Send this message synchronously using the Unicode API. */
    answer=IDYES;SendMessageW(dialog,WM_COMMAND,IDC_BTN_CLEAR,0);

    /* Verify: confirmed Clear affects only the active case. */
    CHECK(!s_notes[0].text && s_notes[0].capacity==0 && GetWindowTextLengthW(edit)==0 && s_notes[1].text,
          "confirmed Clear affects only the active case");

    /* Send this message synchronously using the Unicode API. Replace control text using the Unicode API. */
    SendMessageW(dialog,WM_INITDIALOG,0,3);SetWindowTextW(edit,L"Keep this draft");fail_allocation=1;

    /* Send this message synchronously using the Unicode API. */
    int old_closed=closed;SendMessageW(dialog,WM_COMMAND,IDC_BTN_CLOSE,0);

    /* Verify: allocation failure leaves the window open and keeps the draft. */
    puts("\nNOTEBOOK / Save and failure recovery");
    CHECK(closed==old_closed && GetWindowTextLengthW(edit)>0 && !s_notes[2].text,
          "allocation failure leaves the window open and keeps the draft");

    /* Send this message synchronously using the Unicode API. */
    fail_allocation=0;SendMessageW(dialog,WM_COMMAND,IDCANCEL,0);

    /* Verify: Escape cancel command retains notes after saving succeeds. */
    CHECK(closed==old_closed+1 && s_notes[2].text && wcscmp(s_notes[2].text,L"Keep this draft")==0,
          "Escape cancel command retains notes after saving succeeds");

    /* Declare or initialize the local/shared value used by the following operations. */
    int saved_closes=closed;

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(dialog,WM_COMMAND,IDC_NOTEBOOK_X,0);

    /* Verify: in-panel close button retains the current notes. */
    CHECK(closed==saved_closes+1 && s_notes[2].text,"in-panel close button retains the current notes");

    /* Open or focus the single modeless Notebook and load the active case without disabling the game. */
    int prior=prompts;tle_feature_notebook(NULL);

    /* Verify: null context gives a message without dereferencing it. */
    CHECK(prompts==prior+1,"null context gives a message without dereferencing it");

    /* Release heap storage. Destroy this window and start its cleanup messages. */
    free(large);DestroyWindow(dialog);for(int id=1;id<=3;id++)nb_clear(id);

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    actually_destroy=1;

    /* Create a native window/control using the Unicode API. Get this executable module handle. */
    HWND owner=CreateWindowExW(0,L"STATIC",L"Game owner",WS_POPUP,0,0,1000,700,NULL,NULL,GetModuleHandleW(NULL),NULL);

    /* Declare or initialize the local/shared value used by the following operations. */
    TleCaseInfo first={.id=1,.title="Case One"},second={.id=2,.title="Case Two"};

    /* Declare or initialize the local/shared value used by the following operations. */
    TleGame game={0};game.active_case=&first;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleFeatureContext context={owner,&game,1,0,NULL};

    /* Open or focus the single modeless Notebook and load the active case without disabling the game. */
    tle_feature_notebook(&context);HWND floating=notebook_window;

    /* Verify: floating Notebook returns immediately and keeps the game enabled. */
    puts("\nNOTEBOOK / Floating window lifecycle");
    CHECK(floating && IsWindow(floating) && IsWindowEnabled(owner),"floating Notebook returns immediately and keeps the game enabled");

    if(floating){                                       /* Choose this branch according to the condition shown below. */
        /* Replace control text using the Unicode API. Find a child control by its numeric ID. */
        SetWindowTextW(GetDlgItem(floating,IDC_EDIT_NOTES),L"Case one draft");

        /* Open or focus the single modeless Notebook and load the active case without disabling the game. */
        tle_feature_notebook(&context);

        /* Verify: reopening focuses the existing Notebook without losing the draft. */
        CHECK(notebook_window==floating && GetWindowTextLengthW(GetDlgItem(floating,IDC_EDIT_NOTES))==14,
              "reopening focuses the existing Notebook without losing the draft");

        /* Tell an open Notebook to save its old case and load the active case. */
        game.active_case=&second;tle_notebook_sync_case(&context);

        /* Verify: case switch saves the old notes and loads the new case. */
        CHECK(s_notes[0].text && wcscmp(s_notes[0].text,L"Case one draft")==0 &&
              GetWindowTextLengthW(GetDlgItem(floating,IDC_EDIT_NOTES))==0,"case switch saves the old notes and loads the new case");

        /* Replace control text using the Unicode API. Find a child control by its numeric ID. */
        SetWindowTextW(GetDlgItem(floating,IDC_EDIT_NOTES),L"Case two draft");

        /* Tell an open Notebook to save its old case and load the active case. */
        game.active_case=&first;tle_notebook_sync_case(&context);

        /* Verify: switching back restores the original case notes. */
        CHECK(s_notes[1].text && wcscmp(s_notes[1].text,L"Case two draft")==0 &&
              GetWindowTextLengthW(GetDlgItem(floating,IDC_EDIT_NOTES))==14,"switching back restores the original case notes");

        /* Convert client coordinates to screen coordinates. */
        POINT point={20,20};ClientToScreen(floating,&point);

        /* Verify: Notebook header supports dragging. */
        CHECK(SendMessageW(floating,WM_NCHITTEST,0,MAKELPARAM(point.x,point.y))==HTCAPTION,
              "Notebook header supports dragging");

        /* Send this message synchronously using the Unicode API. */
        SendMessageW(floating,WM_COMMAND,IDC_NOTEBOOK_X,0);

        /* Verify: close icon destroys the floating window without blocking the game. */
        CHECK(!IsWindow(floating) && !notebook_window && IsWindowEnabled(owner),"close icon destroys the floating window without blocking the game");

        /* Open or focus the single modeless Notebook and load the active case without disabling the game. */
        tle_feature_notebook(&context);floating=notebook_window;

        /* Verify: closed floating Notebook reopens with saved notes. */
        CHECK(floating && GetWindowTextLengthW(GetDlgItem(floating,IDC_EDIT_NOTES))==14,"closed floating Notebook reopens with saved notes");

        if(floating){                                   /* Choose this branch according to the condition shown below. */
            /* Find a child control by its numeric ID. */
            MSG key={0};key.hwnd=GetDlgItem(floating,IDC_EDIT_NOTES);key.message=WM_KEYDOWN;key.wParam=VK_ESCAPE;

            /* Let the Windows dialog manager handle keys only for Notebook and its children. */
            CHECK(tle_notebook_message(NULL)==0,"null message leaves Notebook open");
            MSG other=key;other.hwnd=owner;
            CHECK(!tle_notebook_message(&other) && IsWindow(floating),
                  "Escape for the owner window does not close Notebook");
            CHECK(tle_notebook_message(&key)!=0,
                  "Escape message is consumed by the Notebook hook");

            /* Verify: Escape closes the modeless Notebook through the game message hook. */
            puts("\nNOTEBOOK / Escape handling");
            CHECK(!IsWindow(floating) && !notebook_window,"Escape closes the modeless Notebook through the game message hook");
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Destroy this window and start its cleanup messages. Free only the selected case note and reset its storage information. */
    DestroyWindow(owner);for(int id=1;id<=3;id++)nb_clear(id);

    /* Print a test result or diagnostic. */
    printf("%d failure(s). Real Win32 notebook controls; confirmations and allocation failures are controlled.\n",failures);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return failures?1:0;
}                                                       /* End main(). */
