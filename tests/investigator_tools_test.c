/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
/* Real Win32 controls with a deterministic clock. Run on Windows: make check-tools. */
#include "tle_features.h"                               /* Import tle_features.h needed by this file. */
#include <stdio.h>                                      /* Import stdio.h needed by this file. */
#include <string.h>                                     /* Import string.h needed by this file. */
#include "../src/features/display.c"                    /* Import ../src/features/display.c needed by this file. */

/* Declare or initialize the local/shared value used by the following operations. */
static ULONGLONG test_now;

/* test_tick_count()
 * Return the deterministic test clock rather than reading actual elapsed system time.
 */
/* Function signature: the types show what enters and what this function returns. */
static ULONGLONG WINAPI test_tick_count(void) { return test_now; }

/* Replace this call inside the test so time, confirmations or failures can be controlled. */
#define GetTickCount64 test_tick_count
#include "../src/features/timer.c"                      /* Import ../src/features/timer.c needed by this file. */
/* Remove this temporary macro replacement before later code is compiled. */
#undef GetTickCount64

/* Declare or initialize the local/shared value used by the following operations. */
static int failures,apply_count,last_size,last_contrast;

/* Test assertion helper: print PASS/FAIL and count failures without changing production rules. */
#define CHECK(ok,label) do { int passed=(ok); printf("%s %s\n",passed?"PASS":"FAIL",label); if(!passed)failures++; } while(0)

/* record_apply()
 * Capture this callback result so the test can inspect it.
 */
/* Function signature: the types show what enters and what this function returns. */
static void record_apply(int size,int contrast)
{                                                       /* Open this block. */
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    apply_count++;last_size=size;last_contrast=contrast;
}                                                       /* End record_apply(). */

/* create_display()
 * Create a real test window/control fixture for the following assertions.
 */
/* Function signature: the types show what enters and what this function returns. */
static HWND create_display(DisplayDialogState *state,const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    WNDCLASSEXW wc={0};wc.cbSize=sizeof(wc);wc.lpfnWndProc=display_window_proc;

    /* Get this executable module handle. */
    wc.hInstance=GetModuleHandleW(NULL);wc.lpszClassName=DISPLAY_CLASS;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);

    /* Check the required handle/pointer/state before taking this branch. This line also takes the shown early return. */
    if(!RegisterClassExW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return NULL;
    /* Clear the supplied structure. */
    ZeroMemory(state,sizeof(*state));state->context=context;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    state->draft.text_size=applied_preferences.text_size;state->draft.high_contrast=applied_preferences.high_contrast;

    /* Return the computed value/object to the caller; no later line in this
     * function runs on this path. Supply the next part of the surrounding declaration, call
     * or data entry.
     */
    return CreateWindowExW(WS_EX_DLGMODALFRAME,DISPLAY_CLASS,L"Display check",
                          WS_POPUP|WS_CAPTION|WS_SYSMENU,0,0,DISPLAY_WIDTH,DISPLAY_HEIGHT,
                          context->parent,NULL,wc.hInstance,state);
}                                                       /* End create_display(). */

/* choose_display()
 * Set draft display controls and send the same notifications a user action would produce.
 */
/* Function signature: the types show what enters and what this function returns. */
static void choose_display(DisplayDialogState *state,HWND window,int size,int contrast)
{                                                       /* Open this block. */
    /* Send this message synchronously using the Unicode API. */
    SendMessageW(state->size_combo,CB_SETCURSEL,size-14,0);

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(state->contrast_check,BM_SETCHECK,contrast?BST_CHECKED:BST_UNCHECKED,0);

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(window,WM_COMMAND,MAKEWPARAM(ID_SIZE,CBN_SELCHANGE),(LPARAM)state->size_combo);

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(window,WM_COMMAND,MAKEWPARAM(ID_CONTRAST,BN_CLICKED),(LPARAM)state->contrast_check);
}                                                       /* End choose_display(). */

/* check_display()
 * Exercise check display and record whether the expected behavior holds.
 */
/* Function signature: the types show what enters and what this function returns. */
static void check_display(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Call create_display with the arguments shown; follow the declaration for its return contract. */
    DisplayDialogState state;HWND window=create_display(&state,context);

    /* Verify: display controls are created. */
    puts("\nDISPLAY / Controls and preview");
    CHECK(window && state.size_combo && state.contrast_check,"display controls are created");

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if(!window)return;

    /* Verify: display preview is created without a focus stop. */
    CHECK(GetDlgItem(window,ID_PREVIEW)!=NULL,"display preview is created without a focus stop");

    /* Verify: preview leaves Tab navigation on interactive controls. */
    CHECK(!(GetWindowLongPtrW(GetDlgItem(window,ID_PREVIEW),GWL_STYLE)&WS_TABSTOP),"preview leaves Tab navigation on interactive controls");

    /* Verify: display starts at 18/off with nine size choices from 14 to 22. */
    CHECK(SendMessageW(state.size_combo,CB_GETCOUNT,0,0)==9 && state.draft.text_size==18 && !state.draft.high_contrast,
          "display starts at 18/off with nine size choices from 14 to 22");

    /* Obtain a drawing context. Create an off-screen drawing context. */
    HDC screen=GetDC(window), memory=CreateCompatibleDC(screen);

    /* Create a bitmap compatible with the target context. */
    HBITMAP bitmap=CreateCompatibleBitmap(screen,400,180);

    if(memory && bitmap){                               /* Choose this branch according to the condition shown below. */
        /* Select a drawing object and keep/restore the previous one. */
        HGDIOBJ old=SelectObject(memory,bitmap);

        /* Declare or initialize the local/shared value used by the following operations. */
        DRAWITEMSTRUCT item={0};item.CtlID=ID_PREVIEW;item.hDC=memory;item.rcItem=(RECT){0,0,400,180};

        /* Find a child control by its numeric ID. */
        item.hwndItem=GetDlgItem(window,ID_PREVIEW);item.CtlType=ODT_STATIC;item.itemAction=ODA_DRAWENTIRE;

        /* Set draft display controls and send the same notifications a user action would produce. */
        choose_display(&state,window,22,1);

        /* Send this message synchronously using the Unicode API. */
        SendMessageW(window,WM_DRAWITEM,ID_PREVIEW,(LPARAM)&item);

        /* Verify: high-contrast preview draws black canvas, gray card, yellow selection and white button. */
        CHECK(GetPixel(memory,1,1)==RGB(0,0,0) && GetPixel(memory,20,40)==RGB(32,32,32) &&
              GetPixel(memory,12,32)==RGB(255,230,0) && GetPixel(memory,20,150)==RGB(255,255,255),
              "high-contrast preview draws black canvas, gray card, yellow selection and white button");

        /* Verify: rendering the preview does not apply draft settings. */
        CHECK(!apply_count && applied_preferences.text_size==18 && !applied_preferences.high_contrast,"rendering the preview does not apply draft settings");

        /* Set draft display controls and send the same notifications a user action would produce. */
        choose_display(&state,window,18,0);

        /* Send this message synchronously using the Unicode API. */
        SendMessageW(window,WM_DRAWITEM,ID_PREVIEW,(LPARAM)&item);

        /* Verify: turning contrast off redraws the normal preview palette. */
        CHECK(GetPixel(memory,1,1)==RGB(17,23,25) && GetPixel(memory,20,40)==RGB(30,41,44),
              "turning contrast off redraws the normal preview palette");
        SelectObject(memory,old);                       /* Select a drawing object and keep/restore the previous one. */

    /* Call CHECK with the arguments shown; follow the declaration for its return contract. */
    }else CHECK(0,"preview render buffer is created");

    if(bitmap)DeleteObject(bitmap);                     /* Choose this branch according to the condition shown below. */
    if(memory)DeleteDC(memory);                         /* Choose this branch according to the condition shown below. */
    ReleaseDC(window,screen);                           /* Release a drawing context obtained from a window. */
    HDC theme_dc=GetDC(window);                         /* Obtain a drawing context. */
    HBRUSH background=CreateSolidBrush(RGB(0,0,0));     /* Create a solid-color brush. */
    RECT client;GetClientRect(window,&client);          /* Read the client drawing area. */
    HDC buffer=CreateCompatibleDC(theme_dc);            /* Create an off-screen drawing context. */

    /* Create a bitmap compatible with the target context. */
    HBITMAP surface=CreateCompatibleBitmap(theme_dc,client.right,client.bottom);

    if(buffer && surface){                              /* Choose this branch according to the condition shown below. */
        /* Select a drawing object and keep/restore the previous one. */
        HGDIOBJ previous=SelectObject(buffer,surface);
        FillRect(buffer,&client,background);            /* Paint the rectangle background. */

        /* Send this message synchronously using the Unicode API. */
        SendMessageW(window,WM_ERASEBKGND,(WPARAM)buffer,0);

        /* Verify: settings background matches the game palette. */
        CHECK(GetPixel(buffer,2,2)==RGB(17,23,25),"settings background matches the game palette");

        /* Send this message synchronously using the Unicode API. */
        SendMessageW(window,WM_CTLCOLORSTATIC,(WPARAM)buffer,(LPARAM)state.size_combo);

        /* Verify: settings labels use cream text on dark panels. */
        CHECK(GetTextColor(buffer)==RGB(243,239,231) && GetBkColor(buffer)==RGB(30,41,44),
              "settings labels use cream text on dark panels");
        SelectObject(buffer,previous);                  /* Select a drawing object and keep/restore the previous one. */

    /* Call CHECK with the arguments shown; follow the declaration for its return contract. */
    }else CHECK(0,"settings theme buffer is created");

    if(surface)DeleteObject(surface);                   /* Choose this branch according to the condition shown below. */
    if(buffer)DeleteDC(buffer);                         /* Choose this branch according to the condition shown below. */

    /* Release a GDI resource owned by this code. Release a drawing context obtained from a window. */
    DeleteObject(background);ReleaseDC(window,theme_dc);

    /* Declare or initialize the local/shared value used by the following operations. */
    int presets_ok=1;

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(int i=0;i<3;i++){
        /* Send this message synchronously using the Unicode API. */
        SendMessageW(window,WM_COMMAND,ID_SMALL+i,0);

        /* Choose this branch according to the condition shown below. Send this
         * message synchronously using the Unicode API. Find a child control by its numeric
         * ID.
         */
        if(state.draft.text_size!=14+4*i || SendMessageW(state.size_combo,CB_GETCURSEL,0,0)!=4*i ||
           SendMessageW(GetDlgItem(window,ID_SMALL+i),BM_GETCHECK,0,0)!=BST_CHECKED)presets_ok=0;
    }                                                   /* Close the preceding block. */

    /* Verify: presets select 14/18/22 pixels without applying or changing contrast. */
    puts("\nDISPLAY / Presets and draft settings");
    CHECK(presets_ok && !apply_count && !state.draft.high_contrast,"presets select 14/18/22 pixels without applying or changing contrast");

    /* Set draft display controls and send the same notifications a user action would produce. */
    choose_display(&state,window,17,1);

    /* Verify: custom pixel size clears the preset highlight. */
    CHECK(SendMessageW(GetDlgItem(window,ID_SMALL),BM_GETCHECK,0,0)==BST_UNCHECKED &&
          SendMessageW(GetDlgItem(window,ID_NORMAL),BM_GETCHECK,0,0)==BST_UNCHECKED &&
          SendMessageW(GetDlgItem(window,ID_LARGE),BM_GETCHECK,0,0)==BST_UNCHECKED,
          "custom pixel size clears the preset highlight");

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(window,WM_COMMAND,ID_NORMAL,0);

    /* Verify: Default size preset preserves contrast. */
    CHECK(state.draft.text_size==18 && state.draft.high_contrast==1,"Default size preset preserves contrast");

    /* Set draft display controls and send the same notifications a user action would produce. */
    choose_display(&state,window,22,1);

    /* Verify: editing preferences changes only the draft. */
    CHECK(state.draft.text_size==22 && state.draft.high_contrast==1 && apply_count==0 && applied_preferences.text_size==18,
          "editing preferences changes only the draft");

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(window,WM_COMMAND,ID_CANCEL,0);

    /* Verify: Cancel discards the draft. */
    CHECK(!IsWindow(window) && apply_count==0 && applied_preferences.text_size==18 && !applied_preferences.high_contrast,"Cancel discards the draft");

    /* Call create_display, CHECK with the arguments shown; follow the declaration for its return contract. */
    window=create_display(&state,context);if(!window){CHECK(0,"display reopens");return;}

    /* Set draft display controls and send the same notifications a user action would
     * produce. Send this message synchronously using the Unicode API.
     */
    choose_display(&state,window,22,1);SendMessageW(window,WM_COMMAND,ID_APPLY,0);

    /* Verify: Apply calls the display callback and retains session preferences. */
    puts("\nDISPLAY / Apply, cancel and defaults");
    CHECK(!IsWindow(window) && apply_count==1 && last_size==22 && last_contrast==1 && applied_preferences.text_size==22 && applied_preferences.high_contrast==1,
          "Apply calls the display callback and retains session preferences");

    /* Call create_display, CHECK with the arguments shown; follow the declaration for its return contract. */
    window=create_display(&state,context);if(!window){CHECK(0,"display reopens after Apply");return;}

    /* Verify: reopening restores the last applied controls. */
    CHECK(SendMessageW(state.size_combo,CB_GETCURSEL,0,0)==8 && SendMessageW(state.contrast_check,BM_GETCHECK,0,0)==BST_CHECKED,
          "reopening restores the last applied controls");

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(window,WM_COMMAND,ID_DEFAULTS,0);

    /* Verify: Defaults changes the draft without applying. */
    CHECK(state.draft.text_size==18 && !state.draft.high_contrast && apply_count==1 && applied_preferences.text_size==22,
          "Defaults changes the draft without applying");
    SendMessageW(window,WM_CLOSE,0,0);                  /* Send this message synchronously using the Unicode API. */

    /* Verify: closing the window discards default changes. */
    CHECK(applied_preferences.text_size==22 && applied_preferences.high_contrast==1 && apply_count==1,"closing the window discards default changes");

    /* Call create_display, CHECK with the arguments shown; follow the declaration for its return contract. */
    window=create_display(&state,context);if(!window){CHECK(0,"display opens to apply Defaults");return;}

    /* Send this message synchronously using the Unicode API. */
    SendMessageW(window,WM_COMMAND,ID_DEFAULTS,0);SendMessageW(window,WM_COMMAND,ID_APPLY,0);

    /* Verify: Defaults can be applied explicitly. */
    CHECK(last_size==18 && last_contrast==0 && applied_preferences.text_size==18 && !applied_preferences.high_contrast,"Defaults can be applied explicitly");

    /* Declare or initialize the local/shared value used by the following operations. */
    int repeated_ok=1;

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(int i=0;i<10;i++){
        /* Call create_display with the arguments shown; follow the declaration for its return contract. */
        window=create_display(&state,context);if(!window){repeated_ok=0;break;}

        /* Set draft display controls and send the same notifications a user action
         * would produce. Send this message synchronously using the Unicode API.
         */
        choose_display(&state,window,14+i%9,i%2);SendMessageW(window,WM_COMMAND,ID_APPLY,0);

        /* Choose this branch according to the condition shown below. */
        if(last_size!=14+i%9 || last_contrast!=i%2 || IsWindow(window))repeated_ok=0;
    }                                                   /* Close the preceding block. */

    /* Verify: repeated Apply operations use the current selections. */
    CHECK(repeated_ok,"repeated Apply operations use the current selections");

    /* Call create_display, CHECK with the arguments shown; follow the declaration for its return contract. */
    window=create_display(&state,context);if(!window){CHECK(0,"display opens for keyboard checks");return;}

    /* Show or restore the selected window. Activate a window in this thread. */
    ShowWindow(window,SW_SHOWNORMAL);SetActiveWindow(window);SetFocus(state.size_combo);

    /* Declare or initialize the local/shared value used by the following operations. */
    const int forward[]={ID_CONTRAST,ID_APPLY,ID_DEFAULTS,ID_CANCEL,ID_SMALL,ID_NORMAL,ID_LARGE,ID_SIZE};int tab_ok=1;

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<sizeof(forward)/sizeof(forward[0]);i++){
        /* Read the focused control. */
        MSG key={0};key.hwnd=GetFocus();key.message=WM_KEYDOWN;key.wParam=VK_TAB;

        /* Choose this branch according to the condition shown below. */
        if(!display_dialog_key(window,&key) || GetFocus()!=GetDlgItem(window,forward[i]))tab_ok=0;
    }                                                   /* Close the preceding block. */

    /* Verify: display Tab navigation visits each control and wraps. */
    puts("\nDISPLAY / Keyboard navigation");
    CHECK(tab_ok,"display Tab navigation visits each control and wraps");

    /* Declare or initialize the local/shared value used by the following operations. */
    const int reverse[]={ID_LARGE,ID_NORMAL,ID_SMALL,ID_CANCEL,ID_DEFAULTS,ID_APPLY,ID_CONTRAST,ID_SIZE};int reverse_ok=1;
    SetFocus(state.size_combo);                         /* Move keyboard focus to this control. */

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<sizeof(reverse)/sizeof(reverse[0]);i++)

        /* Choose this branch according to the condition shown below. */
        if(!display_move_focus(window,1) || GetFocus()!=GetDlgItem(window,reverse[i]))reverse_ok=0;

    /* Verify: display reverse Tab traversal visits each control. */
    CHECK(reverse_ok,"display reverse Tab traversal visits each control");
    DestroyWindow(window);                              /* Destroy this window and start its cleanup messages. */

    /* Declare or initialize the local/shared value used by the following operations. */
    const int controls[]={ID_SIZE,ID_CONTRAST,ID_APPLY,ID_DEFAULTS,ID_CANCEL,ID_SMALL,ID_NORMAL,ID_LARGE};int escape_ok=1;

    /* Declare or initialize the local/shared value used by the following operations. */
    int saved_count=apply_count,saved_size=applied_preferences.text_size,saved_contrast=applied_preferences.high_contrast;

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<sizeof(controls)/sizeof(controls[0]);i++){
        /* Call create_display with the arguments shown; follow the declaration for its return contract. */
        window=create_display(&state,context);if(!window){escape_ok=0;break;}

        /* Show or restore the selected window. Activate a window in this thread. */
        ShowWindow(window,SW_SHOWNORMAL);SetActiveWindow(window);SetFocus(GetDlgItem(window,controls[i]));

        /* Read the focused control. */
        MSG key={0};key.hwnd=GetFocus();key.message=WM_KEYDOWN;key.wParam=VK_ESCAPE;

        /* Choose this branch according to the condition shown below. */
        if(!display_dialog_key(window,&key) || IsWindow(window))escape_ok=0;

        /* Choose this branch according to the condition shown below. */
        if(IsWindow(window))DestroyWindow(window);
    }                                                   /* Close the preceding block. */

    /* Verify: Escape from any display control cancels without applying. */
    CHECK(escape_ok && apply_count==saved_count && applied_preferences.text_size==saved_size && applied_preferences.high_contrast==saved_contrast,
          "Escape from any display control cancels without applying");
}                                                       /* End check_display(). */

/* check_inline_display()
 * Exercise check inline display and record whether the expected behavior holds.
 */
/* Function signature: the types show what enters and what this function returns. */
static void check_inline_display(const TleFeatureContext *context)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    TleDisplayDraft draft;

    /* Declare or initialize the local/shared value used by the following operations. */
    int saved_size=applied_preferences.text_size,saved_contrast=applied_preferences.high_contrast,count=apply_count;
    tle_display_begin(&draft);                          /* Copy saved display preferences into a fresh draft. */

    /* Verify: in-game Display starts from applied preferences. */
    puts("\nDISPLAY / In-game integration");
    CHECK(draft.text_size==saved_size && draft.high_contrast==saved_contrast,"in-game Display starts from applied preferences");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    draft.text_size=22;draft.high_contrast=1;

    /* Verify: in-game draft edits do not change applied settings. */
    CHECK(applied_preferences.text_size==saved_size && apply_count==count,"in-game draft edits do not change applied settings");

    /* Verify: in-game Apply commits through the shared callback. */
    CHECK(tle_display_apply(context,&draft) && last_size==22 && last_contrast==1,"in-game Apply commits through the shared callback");
    tle_display_begin(&draft);                          /* Copy saved display preferences into a fresh draft. */

    /* Verify: in-game reopening retains applied settings. */
    CHECK(draft.text_size==22 && draft.high_contrast==1,"in-game reopening retains applied settings");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    draft.text_size=23;

    /* Verify: in-game Apply rejects invalid sizes. */
    CHECK(!tle_display_apply(context,&draft) && applied_preferences.text_size==22,"in-game Apply rejects invalid sizes");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    draft.text_size=18;draft.high_contrast=2;

    /* Verify: in-game Apply rejects invalid contrast flags. */
    CHECK(!tle_display_apply(context,&draft),"in-game Apply rejects invalid contrast flags");
    /* Set draft size/contrast to the defaults without applying them. */
    tle_display_defaults(&draft);

    /* Verify: in-game Defaults changes only the draft. */
    CHECK(draft.text_size==18 && !draft.high_contrast && applied_preferences.text_size==22,"in-game Defaults changes only the draft");

    /* Verify: in-game Apply requires a valid callback context. */
    CHECK(!tle_display_apply(NULL,&draft),"in-game Apply requires a valid callback context");

    /* Reject invalid draft values and apply valid preferences through the supplied shell callback. */
    draft.text_size=saved_size;draft.high_contrast=saved_contrast;tle_display_apply(context,&draft);
}                                                       /* End check_inline_display(). */

/* check_timer()
 * Exercise check timer and record whether the expected behavior holds.
 */
/* Function signature: the types show what enters and what this function returns. */
static void check_timer(TleFeatureContext context)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    uint64_t elapsed;int paused;
    /* Clear the supplied structure. */
    ZeroMemory(&timer_state,sizeof(timer_state));timer_visible=0;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    context.parent=NULL;context.session_id=7;context.started_ms=1000;test_now=5000;

    /* Verify: inline timer begins hidden and uses the investigation start. */
    puts("\nTIMER / Visibility and pause");
    CHECK(!tle_timer_snapshot(&context,&elapsed,&paused) && elapsed==4000 && !paused,"inline timer begins hidden and uses the investigation start");
    /* Toggle visibility of the inline timer; this does not pause it. */
    tle_feature_timer(&context);

    /* Verify: Timer button shows the inline widget. */
    CHECK(tle_timer_snapshot(&context,&elapsed,&paused),"Timer button shows the inline widget");

    /* Sync the session, toggle pause/resume and request a shell repaint. */
    test_now=6000;tle_timer_toggle_pause(&context);test_now=16000;

    /* Verify: Pause freezes inline elapsed time. */
    CHECK(tle_timer_snapshot(&context,&elapsed,&paused) && paused && elapsed==5000,"Pause freezes inline elapsed time");

    /* Toggle visibility of the inline timer; this does not pause it. */
    tle_feature_timer(&context);test_now=17000;

    /* Verify: hiding a paused timer preserves its state. */
    CHECK(!tle_timer_snapshot(&context,&elapsed,&paused) && paused && elapsed==5000,"hiding a paused timer preserves its state");

    /* Toggle visibility of the inline timer; this does not pause it. Sync the
     * session, toggle pause/resume and request a shell repaint.
     */
    tle_feature_timer(&context);tle_timer_toggle_pause(&context);test_now=18500;

    /* Verify: Resume excludes the whole pause interval. */
    CHECK(tle_timer_snapshot(&context,&elapsed,&paused) && !paused && elapsed==6500,"Resume excludes the whole pause interval");

    /* Toggle visibility of the inline timer; this does not pause it. */
    tle_feature_timer(&context);test_now=20500;

    /* Verify: a hidden running timer keeps counting. */
    CHECK(!tle_timer_snapshot(&context,&elapsed,&paused) && elapsed==8500,"a hidden running timer keeps counting");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    context.session_id++;context.started_ms=test_now;

    /* Verify: new investigation resets time and keeps visibility preference. */
    puts("\nTIMER / Session changes");
    CHECK(!tle_timer_snapshot(&context,&elapsed,&paused) && !paused && elapsed==0,"new investigation resets time and keeps visibility preference");

    /* Toggle visibility of the inline timer; this does not pause it. Sync the
     * session, toggle pause/resume and request a shell repaint.
     */
    tle_feature_timer(&context);tle_timer_toggle_pause(&context);test_now=30000;

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    context.session_id++;context.started_ms=test_now;

    /* Verify: session reset clears a paused timer even when visible. */
    CHECK(tle_timer_snapshot(&context,&elapsed,&paused) && !paused && elapsed==0,"session reset clears a paused timer even when visible");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    context.session_id++;context.started_ms=0;test_now=40000;

    /* Read elapsed time, pause state and visibility after syncing the timer session. */
    tle_timer_snapshot(&context,&elapsed,&paused);

    /* Verify: briefing time is not counted before investigation starts. */
    CHECK(elapsed==0 && !paused,"briefing time is not counted before investigation starts");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    context.started_ms=test_now;test_now=45000;

    /* Read elapsed time, pause state and visibility after syncing the timer session. */
    tle_timer_snapshot(&context,&elapsed,&paused);

    /* Verify: starting the investigation activates the same case session. */
    CHECK(elapsed==5000,"starting the investigation activates the same case session");

    /* Capture the successful completion time once; exclude an active pause. */
    tle_timer_finish(&context);test_now=55000;

    /* Read elapsed time, pause state and visibility after syncing the timer session. */
    tle_timer_snapshot(&context,&elapsed,&paused);

    /* Verify: Case Closed freezes the completion time. */
    puts("\nTIMER / Completion time");
    CHECK(tle_timer_finished(&context) && elapsed==5000,"Case Closed freezes the completion time");

    /* Sync the session, toggle pause/resume and request a shell repaint. Capture the
     * successful completion time once; exclude an active pause.
     */
    tle_timer_toggle_pause(&context);tle_timer_finish(&context);test_now=60000;

    /* Read elapsed time, pause state and visibility after syncing the timer session. */
    tle_timer_snapshot(&context,&elapsed,&paused);

    /* Verify: ending replay and Pause cannot alter recorded completion time. */
    CHECK(elapsed==5000 && !paused,"ending replay and Pause cannot alter recorded completion time");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    context.session_id++;context.started_ms=test_now;test_now=63000;

    /* Sync the session, toggle pause/resume and request a shell repaint. Capture the
     * successful completion time once; exclude an active pause.
     */
    tle_timer_toggle_pause(&context);test_now=70000;tle_timer_finish(&context);

    /* Read elapsed time, pause state and visibility after syncing the timer session. */
    tle_timer_snapshot(&context,&elapsed,&paused);

    /* Verify: finishing while paused excludes the current break. */
    CHECK(elapsed==3000 && !paused,"finishing while paused excludes the current break");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    context.session_id++;context.started_ms=80000;test_now=82000;

    /* Read elapsed time, pause state and visibility after syncing the timer session. */
    tle_timer_snapshot(&context,&elapsed,&paused);

    /* Verify: a new investigation clears the previous completion time. */
    CHECK(!tle_timer_finished(&context) && elapsed==2000,"a new investigation clears the previous completion time");

    /* Verify: null timer context is ignored. */
    CHECK(!tle_timer_snapshot(NULL,NULL,NULL),"null timer context is ignored");
}                                                       /* End check_timer(). */

/* main()
 * Run this test executable, print PASS/FAIL outcomes and return a nonzero exit status if a check failed.
 */
/* Function signature: the types show what enters and what this function returns. */
int main(void)
{                                                       /* Open this block. */
    /* Create a native window/control using the Unicode API. Get this executable module handle. */
    HWND owner=CreateWindowExW(0,L"STATIC",L"Investigator tools test owner",WS_POPUP,0,0,1,1,NULL,NULL,GetModuleHandleW(NULL),NULL);
    puts("\nINVESTIGATOR TOOLS / Shared context");
    /* Verify: test owner is created. */
    CHECK(owner!=NULL,"test owner is created");if(!owner)return 1;
    /* Clear the supplied structure. */
    TleGame game,before;ZeroMemory(&game,sizeof(game));

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game.link_count=1;game.links[0]=(TleLink){101,201,TLE_CONTRADICTS};game.reveal_unlocked=1;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game.accused_id=2;game.report_ready=1;game.report.accused_id=2;
    memcpy(&before,&game,sizeof(game));                 /* Copy a fixed number of bytes. */

    /* Declare or initialize the local/shared value used by the following operations. */
    TleFeatureContext context={owner,&game,7,1000,record_apply};

    /* Call check_display, check_inline_display, check_timer with the arguments
     * shown; follow the declaration for its return contract.
     */
    check_display(&context);check_inline_display(&context);check_timer(context);

    /* Verify: tool handlers preserve supplied links, reveal and report state. */
    CHECK(memcmp(&game,&before,sizeof(game))==0,"tool handlers preserve supplied links, reveal and report state");
    DestroyWindow(owner);                               /* Destroy this window and start its cleanup messages. */

    /* Print a test result or diagnostic. */
    printf("%d failure(s). Display controls, timer state and keyboard checks; visual layout is separate.\n",failures);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return failures?1:0;
}                                                       /* End main(). */
