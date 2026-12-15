/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
/* Real Win32 controls: run on Windows with make check-search. */
#include "../src/features/search.c"                     /* Import ../src/features/search.c needed by this file. */

/* Declare or initialize the local/shared value used by the following operations. */
static int failures;

/* Test assertion helper: print PASS/FAIL and count failures without changing production rules. */
#define CHECK(ok, label) do { int passed=(ok); printf("%s %s\n",passed?"PASS":"FAIL",label); if(!passed)failures++; } while(0)

/* Declare or initialize the local/shared value used by the following operations. */
static const TleEvidenceCard cards[] = {
    /* Record 201: entry; subject 1, location 1, start/end 600/600, identity/value 0,
     * last flag 0. Read evidence.h for the field meanings.
     */
    {{201,TLE_ENTRY,1,1,600,600,0,0},"E201 - Laboratory entry log","First line\nSecond line\r\nThird line\rFourth line",0},

    /* Record 202: presence; subject 2, location 1, start/end 610/612, identity/value
     * 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{202,TLE_PRESENCE,2,1,610,612,0,0},"E202 - Laboratory terminal log","A verified terminal record.",1},

    /* Record 203: identity; subject 7001, location 0, start/end 0/0, identity/value
     * 2, last flag 0. Read evidence.h for the field meanings.
     */
    {{203,TLE_IDENTITY,7001,0,0,0,2,0},"E203 - Audit notice","A verified recipient.",1},

    /* Record 204: presence; subject 3, location 2, start/end 610/615, identity/value
     * 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{204,TLE_PRESENCE,3,2,610,615,0,0},"E204 - Media booth recording","Jamie returns a microphone to the lab.",1}
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
static const TleCaseContent case_content = {.evidence=cards,.evidence_count=4};

/* Declare or initialize the local/shared value used by the following operations. */
static const TleCaseInfo case_info = {.id=99,.title="Search fixture",.content=&case_content};

/* create_search()
 * Create a real test window/control fixture for the following assertions.
 */
/* Function signature: the types show what enters and what this function returns. */
static HWND create_search(SearchState *st, HWND owner)
{                                                       /* Open this block. */
    /* Initialize the selected memory bytes. */
    memset(st,0,sizeof(*st));st->owner=owner;st->case_info=&case_info;

    /* Return the computed value/object to the caller; no later line in this
     * function runs on this path. Supply the next part of the surrounding declaration, call
     * or data entry.
     */
    return CreateWindowExA(0,SEARCH_WND_CLASS,"Search regression check",
                          WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,
                          0,0,SEARCH_W,SEARCH_H,owner,NULL,GetModuleHandleA(NULL),st);
}                                                       /* End create_search(). */

/* check_keys()
 * Exercise check keys and record whether the expected behavior holds.
 */
/* Function signature: the types show what enters and what this function returns. */
static void check_keys(SearchState *st, HWND window)
{                                                       /* Open this block. */
    /* Show or restore the selected window. Activate a window in this thread. */
    ShowWindow(window,SW_SHOWNORMAL);SetActiveWindow(window);SetFocus(st->query);

    /* Find a child control by its numeric ID. */
    HWND order[]={st->kind,st->list,st->preview,GetDlgItem(window,ID_CLOSE),st->query};

    /* Verify: keyboard check starts with focus in the query box. */
    puts("\nSEARCH / Keyboard navigation");
    CHECK(GetFocus()==st->query,"keyboard check starts with focus in the query box");

    /* Declare or initialize the local/shared value used by the following operations. */
    int tab_order=1;

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<sizeof(order)/sizeof(order[0]);i++){
        /* Read the focused control. */
        MSG key={0};key.hwnd=GetFocus();key.message=WM_KEYDOWN;key.wParam=VK_TAB;

        /* Handle Search keys only for its own window and children; leave other windows alone. */
        int handled=search_dialog_key(window,&key);

        /* Choose this branch according to the condition shown below. */
        if(!handled || GetFocus()!=order[i]){
            /* Print a test result or diagnostic. Read a control ID. Read the focused control. */
            printf("Tab step %zu: expected control %d, got %d (handled=%d)\n",
                   i+1,GetDlgCtrlID(order[i]),GetDlgCtrlID(GetFocus()),handled);

            /* Update the value or counter shown; later checks/drawing use the updated state. */
            tab_order=0;
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Verify: Tab cycles through query, filter, results, preview and Close. */
    CHECK(tab_order,"Tab cycles through query, filter, results, preview and Close");
    SetFocus(st->query);                                /* Move keyboard focus to this control. */

    /* Find a child control by its numeric ID. */
    HWND reverse[]={GetDlgItem(window,ID_CLOSE),st->preview,st->list,st->kind,st->query};

    /* Declare or initialize the local/shared value used by the following operations. */
    int reverse_order=1;

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<sizeof(reverse)/sizeof(reverse[0]);i++)

        /* Choose this branch according to the condition shown below. */
        if(!search_move_focus(window,1) || GetFocus()!=reverse[i])reverse_order=0;

    /* Verify: reverse Tab traversal moves backward and wraps to Close. */
    CHECK(reverse_order,"reverse Tab traversal moves backward and wraps to Close");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    MSG unrelated={0};unrelated.hwnd=st->owner;unrelated.message=WM_KEYDOWN;unrelated.wParam=VK_ESCAPE;

    /* Verify: unrelated window messages do not close search. */
    CHECK(!search_dialog_key(window,&unrelated) && IsWindow(window),"unrelated window messages do not close search");
}                                                       /* End check_keys(). */

/* main()
 * Run this test executable, print PASS/FAIL outcomes and return a nonzero exit status if a check failed.
 */
/* Function signature: the types show what enters and what this function returns. */
int main(void)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    char text[16384],normalized[128],small[2];

    /* Normalize authored line breaks into the CRLF pairs needed by a Win32 multiline EDIT control. */
    edit_line_breaks("one\ntwo\r\nthree\rfour",normalized,sizeof(normalized));

    /* Verify: LF, CRLF and CR normalize without duplicate breaks. */
    puts("\nSEARCH / Text normalization");
    CHECK(strcmp(normalized,"one\r\ntwo\r\nthree\r\nfour")==0,"LF, CRLF and CR normalize without duplicate breaks");

    /* Normalize authored line breaks into the CRLF pairs needed by a Win32 multiline EDIT control. */
    edit_line_breaks("\n",small,sizeof(small));CHECK(small[0]=='\0',"small buffer never stores half a CRLF pair");

    /* Verify: keyword matching remains case insensitive in the NASM engine. */
    CHECK(tle_search_find_asm("Laboratory log","LAB") && !tle_search_find_asm("Laboratory log","unknown"),"keyword matching remains case insensitive");

    /* Verify: search window class registers. */
    puts("\nSEARCH / Window and controls");
    CHECK(ensure_class()!=0,"search window class registers");

    /* Create a native window/control using the ANSI API. Get this executable module handle. */
    HWND owner=CreateWindowExA(0,"STATIC","Search test owner",WS_POPUP,0,0,1,1,NULL,NULL,GetModuleHandleA(NULL),NULL);

    /* Call create_search with the arguments shown; follow the declaration for its return contract. */
    SearchState st;HWND window=create_search(&st,owner);

    /* Verify: search controls are created. */
    CHECK(owner && window && st.query && st.kind && st.list && st.preview,"search controls are created");

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if(!owner || !window || !st.query || !st.kind || !st.list || !st.preview)return 1;

    /* Verify: hidden clues stay out of the opening results. */
    CHECK(st.shown==1,"hidden clues stay out of the opening results");

    /* Convert client coordinates to screen coordinates. */
    POINT header={20,20};ClientToScreen(window,&header);

    /* Verify: Search header supports moving the borderless window. */
    CHECK(SendMessageA(window,WM_NCHITTEST,0,MAKELPARAM(header.x,header.y))==HTCAPTION,
          "Search header supports moving the borderless window");

    /* Obtain a drawing context. Choose opaque or transparent text background. */
    HDC preview_dc=GetDC(st.preview);SetBkMode(preview_dc,TRANSPARENT);

    /* Send this message synchronously using the ANSI API. */
    HBRUSH preview_brush=(HBRUSH)SendMessageA(window,WM_CTLCOLORSTATIC,(WPARAM)preview_dc,(LPARAM)st.preview);

    /* Verify: read-only preview paints an opaque panel background instead of retaining old glyphs. */
    CHECK(preview_brush==st.panel_brush && GetBkMode(preview_dc)==OPAQUE && GetBkColor(preview_dc)==C_PANEL,
          "read-only preview paints an opaque panel background instead of retaining old glyphs");
    ReleaseDC(st.preview,preview_dc);                   /* Release a drawing context obtained from a window. */

    /* Obtain a drawing context. Choose opaque or transparent text background. */
    HDC status_dc=GetDC(st.status);SetBkMode(status_dc,TRANSPARENT);

    /* Send this message synchronously using the ANSI API. */
    SendMessageA(window,WM_CTLCOLORSTATIC,(WPARAM)status_dc,(LPARAM)st.status);

    /* Verify: status messages paint their own background when text changes. */
    CHECK(GetBkMode(status_dc)==OPAQUE && GetBkColor(status_dc)==C_BG,
          "status messages paint their own background when text changes");
    ReleaseDC(st.status,status_dc);                     /* Release a drawing context obtained from a window. */

    /* Send this message synchronously using the ANSI API. Resolve the selected list
     * item by stored evidence ID and replace the preview with that record.
     */
    SendMessageA(st.list,LB_SETCURSEL,0,0);show_selected(&st);
    GetWindowTextA(st.preview,text,sizeof(text));       /* Copy narrow control text into the buffer. */

    /* Verify: preview preserves heading and authored clue line breaks. */
    CHECK(strstr(text,"E201 - Laboratory entry log\r\nEntry record\r\n\r\nFirst line\r\nSecond line\r\nThird line\r\nFourth line")!=NULL,
          "preview preserves heading and authored clue line breaks");

    /* Verify: multiline edit renders separate lines. */
    CHECK(SendMessageA(st.preview,EM_GETLINECOUNT,0,0)>=7,"multiline edit renders separate lines");
    SetWindowTextA(st.query,"no matching clue");        /* Replace control text using the ANSI API. */

    /* Verify: no-match query clears stale preview. */
    puts("\nSEARCH / Filtering and preview updates");
    CHECK(st.shown==0 && GetWindowTextLengthA(st.preview)==0,"no-match query clears stale preview");

    /* Replace control text using the ANSI API. Rebuild the result list from
     * available evidence, applying the current keyword and kind filters.
     */
    st.reveal_unlocked=1;SetWindowTextA(st.query,"");refresh_results(&st);

    /* Verify: revealed clues become searchable. */
    CHECK(st.shown==4,"revealed clues become searchable");

    /* Replace control text using the ANSI API. */
    SetWindowTextA(st.query,"LAB");CHECK(st.shown==3,"uppercase keyword searches titles and clue contents");

    /* Send this message synchronously using the ANSI API. Resolve the selected list
     * item by stored evidence ID and replace the preview with that record.
     */
    SendMessageA(st.list,LB_SETCURSEL,2,0);show_selected(&st);
    GetWindowTextA(st.preview,text,sizeof(text));       /* Copy narrow control text into the buffer. */

    /* Verify: a content-only keyword match shows the correct record without old preview text. */
    CHECK(strstr(text,"E204 - Media booth recording") && strstr(text,"to the lab") && !strstr(text,"E201 - Laboratory entry log"),
          "a content-only keyword match shows the correct record without old preview text");
    GetWindowTextA(st.status,text,sizeof(text));        /* Copy narrow control text into the buffer. */

    /* Verify: search explains why a title without the keyword still matches. */
    CHECK(strstr(text,"Keyword found in clue text")!=NULL,"search explains why a title without the keyword still matches");

    /* Replace control text using the ANSI API. Send this message synchronously using the ANSI API. */
    SetWindowTextA(st.query,"terminal");SendMessageA(st.list,LB_SETCURSEL,0,0);show_selected(&st);
    GetWindowTextA(st.preview,text,sizeof(text));       /* Copy narrow control text into the buffer. */

    /* Verify: switching results replaces the previous record instead of accumulating text. */
    CHECK(st.shown==1 && strstr(text,"E202 - Laboratory terminal log") && !strstr(text,"E204 - Media booth recording"),
          "switching results replaces the previous record instead of accumulating text");

    /* Replace control text using the ANSI API. */
    SetWindowTextA(st.query,"recipient");CHECK(st.shown==1,"keyword search includes clue contents");

    /* Send this message synchronously using the ANSI API. Resolve the selected list
     * item by stored evidence ID and replace the preview with that record.
     */
    SendMessageA(st.list,LB_SETCURSEL,0,0);show_selected(&st);GetWindowTextA(st.preview,text,sizeof(text));

    /* Verify: filtered selection resolves the stored evidence ID. */
    CHECK(strstr(text,"E203 - Audit notice")!=NULL,"filtered selection resolves the stored evidence ID");

    /* Replace control text using the ANSI API. Send this message synchronously using the ANSI API. */
    SetWindowTextA(st.query,"");SendMessageA(st.kind,CB_SETCURSEL,TLE_PRESENCE,0);

    /* Send this message synchronously using the ANSI API. */
    SendMessageA(window,WM_COMMAND,MAKEWPARAM(ID_KIND,CBN_SELCHANGE),(LPARAM)st.kind);

    /* Verify: record-kind changes refresh matching results. */
    CHECK(st.shown==2 && SendMessageA(st.list,LB_GETITEMDATA,0,0)==202 && SendMessageA(st.list,LB_GETITEMDATA,1,0)==204,"record-kind changes refresh matching results");

    /* Destroy this window and start its cleanup messages. */
    check_keys(&st,window);DestroyWindow(window);

    /* Declare or initialize the local/shared value used by the following operations. */
    const int escape_controls[]={ID_QUERY,ID_KIND,ID_LIST,ID_PREVIEW,ID_CLOSE};

    /* Declare or initialize the local/shared value used by the following operations. */
    int escape_works=1;

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<sizeof(escape_controls)/sizeof(escape_controls[0]);i++){
        /* Call create_search with the arguments shown; follow the declaration for its return contract. */
        window=create_search(&st,owner);if(!window){escape_works=0;break;}

        /* Show or restore the selected window. Activate a window in this thread. */
        ShowWindow(window,SW_SHOWNORMAL);SetActiveWindow(window);

        /* Find a child control by its numeric ID. Move keyboard focus to this control. */
        HWND control=GetDlgItem(window,escape_controls[i]);SetFocus(control);

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        MSG key={0};key.hwnd=control;key.message=WM_KEYDOWN;key.wParam=VK_ESCAPE;

        /* Choose this branch according to the condition shown below. */
        if(!search_dialog_key(window,&key) || IsWindow(window))escape_works=0;

        /* Choose this branch according to the condition shown below. */
        if(IsWindow(window))DestroyWindow(window);
    }                                                   /* Close the preceding block. */

    /* Verify: Escape closes search from every child control. */
    CHECK(escape_works,"Escape closes search from every child control");
    DestroyWindow(owner);                               /* Destroy this window and start its cleanup messages. */

    /* Print a test result or diagnostic. */
    printf("%d failure(s). Search filtering, preview and keyboard checks use real Win32 controls.\n",failures);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return failures?1:0;
}                                                       /* End main(). */
