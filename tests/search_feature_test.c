/* Real Win32 controls: run on Windows with make check-search. */
#include "../src/features/search.c"
static int failures;
#define CHECK(ok, label) do { int passed=(ok); printf("%s %s\n",passed?"PASS":"FAIL",label); if(!passed)failures++; } while(0)
static const TleEvidenceCard cards[] = {
    {{201,TLE_ENTRY,1,1,600,600,0,0},"E201 - Laboratory entry log","First line\nSecond line\r\nThird line\rFourth line",0},
    {{202,TLE_PRESENCE,2,1,610,612,0,0},"E202 - Laboratory terminal log","A verified terminal record.",1},
    {{203,TLE_IDENTITY,7001,0,0,0,2,0},"E203 - Audit notice","A verified recipient.",1},
    {{204,TLE_PRESENCE,3,2,610,615,0,0},"E204 - Media booth recording","Jamie returns a microphone to the lab.",1}
};
static const TleCaseContent case_content = {.evidence=cards,.evidence_count=4};
static const TleCaseInfo case_info = {.id=99,.title="Search fixture",.content=&case_content};
static HWND create_search(SearchState *st, HWND owner)
{
    memset(st,0,sizeof(*st));st->owner=owner;st->case_info=&case_info;
    return CreateWindowExA(0,SEARCH_WND_CLASS,"Search regression check",
                          WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,
                          0,0,SEARCH_W,SEARCH_H,owner,NULL,GetModuleHandleA(NULL),st);
}
static void check_keys(SearchState *st, HWND window)
{
    ShowWindow(window,SW_SHOWNORMAL);SetActiveWindow(window);SetFocus(st->query);
    HWND order[]={st->kind,st->list,st->preview,GetDlgItem(window,ID_CLOSE),st->query};
    CHECK(GetFocus()==st->query,"keyboard check starts with focus in the query box");
    int tab_order=1;
    for(size_t i=0;i<sizeof(order)/sizeof(order[0]);i++){
        MSG key={0};key.hwnd=GetFocus();key.message=WM_KEYDOWN;key.wParam=VK_TAB;
        int handled=search_dialog_key(window,&key);
        if(!handled || GetFocus()!=order[i]){
            printf("Tab step %zu: expected control %d, got %d (handled=%d)\n",
                   i+1,GetDlgCtrlID(order[i]),GetDlgCtrlID(GetFocus()),handled);
            tab_order=0;
        }
    }
    CHECK(tab_order,"Tab cycles through query, filter, results, preview and Close");
    SetFocus(st->query);
    HWND reverse[]={GetDlgItem(window,ID_CLOSE),st->preview,st->list,st->kind,st->query};
    int reverse_order=1;
    for(size_t i=0;i<sizeof(reverse)/sizeof(reverse[0]);i++)
        if(!search_move_focus(window,1) || GetFocus()!=reverse[i])reverse_order=0;
    CHECK(reverse_order,"reverse Tab traversal moves backward and wraps to Close");
    MSG unrelated={0};unrelated.hwnd=st->owner;unrelated.message=WM_KEYDOWN;unrelated.wParam=VK_ESCAPE;
    CHECK(!search_dialog_key(window,&unrelated) && IsWindow(window),"unrelated window messages do not close search");
}
int main(void)
{
    char text[16384],normalized[128],small[2];
    edit_line_breaks("one\ntwo\r\nthree\rfour",normalized,sizeof(normalized));
    CHECK(strcmp(normalized,"one\r\ntwo\r\nthree\r\nfour")==0,"LF, CRLF and CR normalize without duplicate breaks");
    edit_line_breaks("\n",small,sizeof(small));CHECK(small[0]=='\0',"small buffer never stores half a CRLF pair");
    CHECK(tle_search_match_asm("Laboratory log","LAB") &&
          !tle_search_match_asm("Laboratory log","unknown"),
          "NASM matcher stays case insensitive for hits and misses");
    CHECK(ensure_class()!=0,"search window class registers");
    HWND owner=CreateWindowExA(0,"STATIC","Search test owner",WS_POPUP,0,0,1,1,NULL,NULL,GetModuleHandleA(NULL),NULL);
    SearchState st;HWND window=create_search(&st,owner);
    CHECK(owner && window && st.query && st.kind && st.list && st.preview,"search controls are created");
    if(!owner || !window || !st.query || !st.kind || !st.list || !st.preview)return 1;
    CHECK(st.shown==1,"hidden clues stay out of the opening results");
    HDC preview_dc=GetDC(st.preview);SetBkMode(preview_dc,TRANSPARENT);
    HBRUSH preview_brush=(HBRUSH)SendMessageA(window,WM_CTLCOLORSTATIC,(WPARAM)preview_dc,(LPARAM)st.preview);
    CHECK(preview_brush==st.panel_brush && GetBkMode(preview_dc)==OPAQUE && GetBkColor(preview_dc)==C_PANEL,
          "read-only preview paints an opaque panel background instead of retaining old glyphs");
    ReleaseDC(st.preview,preview_dc);
    HDC status_dc=GetDC(st.status);SetBkMode(status_dc,TRANSPARENT);
    SendMessageA(window,WM_CTLCOLORSTATIC,(WPARAM)status_dc,(LPARAM)st.status);
    CHECK(GetBkMode(status_dc)==OPAQUE && GetBkColor(status_dc)==C_BG,
          "status messages paint their own background when text changes");
    ReleaseDC(st.status,status_dc);
    SendMessageA(st.list,LB_SETCURSEL,0,0);show_selected(&st);
    GetWindowTextA(st.preview,text,sizeof(text));
    CHECK(strstr(text,"E201 - Laboratory entry log\r\nEntry record\r\n\r\nFirst line\r\nSecond line\r\nThird line\r\nFourth line")!=NULL,
          "preview preserves heading and authored clue line breaks");
    CHECK(SendMessageA(st.preview,EM_GETLINECOUNT,0,0)>=7,"multiline edit renders separate lines");
    SetWindowTextA(st.query,"no matching clue");
    CHECK(st.shown==0 && GetWindowTextLengthA(st.preview)==0,"no-match query clears stale preview");
    st.reveal_unlocked=1;SetWindowTextA(st.query,"");refresh_results(&st);
    CHECK(st.shown==4,"revealed clues become searchable");
    SetWindowTextA(st.query,"LAB");CHECK(st.shown==3,"uppercase keyword searches titles and clue contents");
    SendMessageA(st.list,LB_SETCURSEL,2,0);show_selected(&st);
    GetWindowTextA(st.preview,text,sizeof(text));
    CHECK(strstr(text,"E204 - Media booth recording") && strstr(text,"to the lab") && !strstr(text,"E201 - Laboratory entry log"),
          "a content-only keyword match shows the correct record without old preview text");
    GetWindowTextA(st.status,text,sizeof(text));
    CHECK(strstr(text,"Keyword found in clue text")!=NULL,"search explains why a title without the keyword still matches");
    SetWindowTextA(st.query,"terminal");SendMessageA(st.list,LB_SETCURSEL,0,0);show_selected(&st);
    GetWindowTextA(st.preview,text,sizeof(text));
    CHECK(st.shown==1 && strstr(text,"E202 - Laboratory terminal log") && !strstr(text,"E204 - Media booth recording"),
          "switching results replaces the previous record instead of accumulating text");
    SetWindowTextA(st.query,"recipient");CHECK(st.shown==1,"keyword search includes clue contents");
    SendMessageA(st.list,LB_SETCURSEL,0,0);show_selected(&st);GetWindowTextA(st.preview,text,sizeof(text));
    CHECK(strstr(text,"E203 - Audit notice")!=NULL,"filtered selection resolves the stored evidence ID");
    SetWindowTextA(st.query,"");SendMessageA(st.kind,CB_SETCURSEL,TLE_PRESENCE,0);
    SendMessageA(window,WM_COMMAND,MAKEWPARAM(ID_KIND,CBN_SELCHANGE),(LPARAM)st.kind);
    CHECK(st.shown==2 && SendMessageA(st.list,LB_GETITEMDATA,0,0)==202 && SendMessageA(st.list,LB_GETITEMDATA,1,0)==204,"record-kind changes refresh matching results");
    check_keys(&st,window);DestroyWindow(window);
    const int escape_controls[]={ID_QUERY,ID_KIND,ID_LIST,ID_PREVIEW,ID_CLOSE};
    int escape_works=1;
    for(size_t i=0;i<sizeof(escape_controls)/sizeof(escape_controls[0]);i++){
        window=create_search(&st,owner);if(!window){escape_works=0;break;}
        ShowWindow(window,SW_SHOWNORMAL);SetActiveWindow(window);
        HWND control=GetDlgItem(window,escape_controls[i]);SetFocus(control);
        MSG key={0};key.hwnd=control;key.message=WM_KEYDOWN;key.wParam=VK_ESCAPE;
        if(!search_dialog_key(window,&key) || IsWindow(window))escape_works=0;
        if(IsWindow(window))DestroyWindow(window);
    }
    CHECK(escape_works,"Escape closes search from every child control");
    DestroyWindow(owner);
    printf("%d failure(s). Search filtering, preview and keyboard checks use real Win32 controls.\n",failures);
    return failures?1:0;
}
