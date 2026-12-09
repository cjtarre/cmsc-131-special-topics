/* Real Win32 controls with a deterministic clock. Run on Windows: make check-tools. */
#include "tle_features.h"
#include <stdio.h>
#include <string.h>
#include "../src/features/display.c"
static ULONGLONG test_now;
static ULONGLONG WINAPI test_tick_count(void) { return test_now; }
#define GetTickCount64 test_tick_count
#include "../src/features/timer.c"
#undef GetTickCount64

static int failures,apply_count,last_size,last_contrast;
#define CHECK(ok,label) do { int passed=(ok); printf("%s %s\n",passed?"PASS":"FAIL",label); if(!passed)failures++; } while(0)
static void record_apply(int size,int contrast)
{
    apply_count++;last_size=size;last_contrast=contrast;
}
static HWND create_display(DisplayDialogState *state,const TleFeatureContext *context)
{
    WNDCLASSEXW wc={0};wc.cbSize=sizeof(wc);wc.lpfnWndProc=display_window_proc;
    wc.hInstance=GetModuleHandleW(NULL);wc.lpszClassName=DISPLAY_CLASS;
    wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
    if(!RegisterClassExW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return NULL;
    ZeroMemory(state,sizeof(*state));state->context=context;
    state->draft_size=applied_size;state->draft_contrast=applied_contrast;
    return CreateWindowExW(WS_EX_DLGMODALFRAME,DISPLAY_CLASS,L"Display check",
                          WS_POPUP|WS_CAPTION|WS_SYSMENU,0,0,DISPLAY_WIDTH,DISPLAY_HEIGHT,
                          context->parent,NULL,wc.hInstance,state);
}
static void choose_display(DisplayDialogState *state,HWND window,int size,int contrast)
{
    SendMessageW(state->size_combo,CB_SETCURSEL,size-14,0);
    SendMessageW(state->contrast_check,BM_SETCHECK,contrast?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(window,WM_COMMAND,MAKEWPARAM(ID_SIZE,CBN_SELCHANGE),(LPARAM)state->size_combo);
    SendMessageW(window,WM_COMMAND,MAKEWPARAM(ID_CONTRAST,BN_CLICKED),(LPARAM)state->contrast_check);
}
static void check_display(const TleFeatureContext *context)
{
    DisplayDialogState state;HWND window=create_display(&state,context);
    CHECK(window && state.size_combo && state.contrast_check,"display controls are created");
    if(!window)return;
    CHECK(GetDlgItem(window,ID_PREVIEW)!=NULL,"display preview is created without a focus stop");
    CHECK(!(GetWindowLongPtrW(GetDlgItem(window,ID_PREVIEW),GWL_STYLE)&WS_TABSTOP),"preview leaves Tab navigation on interactive controls");
    CHECK(SendMessageW(state.size_combo,CB_GETCOUNT,0,0)==9 && state.draft_size==18 && !state.draft_contrast,
          "display starts at 18/off with nine size choices from 14 to 22");
    HDC screen=GetDC(window), memory=CreateCompatibleDC(screen);
    HBITMAP bitmap=CreateCompatibleBitmap(screen,400,180);
    if(memory && bitmap){
        HGDIOBJ old=SelectObject(memory,bitmap);
        DRAWITEMSTRUCT item={0};item.CtlID=ID_PREVIEW;item.hDC=memory;item.rcItem=(RECT){0,0,400,180};
        item.hwndItem=GetDlgItem(window,ID_PREVIEW);item.CtlType=ODT_STATIC;item.itemAction=ODA_DRAWENTIRE;
        choose_display(&state,window,22,1);
        SendMessageW(window,WM_DRAWITEM,ID_PREVIEW,(LPARAM)&item);
        CHECK(GetPixel(memory,1,1)==RGB(0,0,0) && GetPixel(memory,20,40)==RGB(32,32,32) &&
              GetPixel(memory,12,32)==RGB(255,230,0) && GetPixel(memory,20,150)==RGB(255,255,255),
              "high-contrast preview draws black canvas, gray card, yellow selection and white button");
        CHECK(!apply_count && applied_size==18 && !applied_contrast,"rendering the preview does not apply draft settings");
        choose_display(&state,window,18,0);
        SendMessageW(window,WM_DRAWITEM,ID_PREVIEW,(LPARAM)&item);
        CHECK(GetPixel(memory,1,1)==RGB(17,23,25) && GetPixel(memory,20,40)==RGB(30,41,44),
              "turning contrast off redraws the normal preview palette");
        SelectObject(memory,old);
    }else CHECK(0,"preview render buffer is created");
    if(bitmap)DeleteObject(bitmap);
    if(memory)DeleteDC(memory);
    ReleaseDC(window,screen);
    HDC theme_dc=GetDC(window);
    HBRUSH background=CreateSolidBrush(RGB(0,0,0));
    RECT client;GetClientRect(window,&client);
    HDC buffer=CreateCompatibleDC(theme_dc);
    HBITMAP surface=CreateCompatibleBitmap(theme_dc,client.right,client.bottom);
    if(buffer && surface){
        HGDIOBJ previous=SelectObject(buffer,surface);
        FillRect(buffer,&client,background);
        SendMessageW(window,WM_ERASEBKGND,(WPARAM)buffer,0);
        CHECK(GetPixel(buffer,2,2)==RGB(17,23,25),"settings background matches the game palette");
        SendMessageW(window,WM_CTLCOLORSTATIC,(WPARAM)buffer,(LPARAM)state.size_combo);
        CHECK(GetTextColor(buffer)==RGB(243,239,231) && GetBkColor(buffer)==RGB(30,41,44),
              "settings labels use cream text on dark panels");
        SelectObject(buffer,previous);
    }else CHECK(0,"settings theme buffer is created");
    if(surface)DeleteObject(surface);
    if(buffer)DeleteDC(buffer);
    DeleteObject(background);ReleaseDC(window,theme_dc);
    int presets_ok=1;
    for(int i=0;i<3;i++){
        SendMessageW(window,WM_COMMAND,ID_SMALL+i,0);
        if(state.draft_size!=14+4*i || SendMessageW(state.size_combo,CB_GETCURSEL,0,0)!=4*i ||
           SendMessageW(GetDlgItem(window,ID_SMALL+i),BM_GETCHECK,0,0)!=BST_CHECKED)presets_ok=0;
    }
    CHECK(presets_ok && !apply_count && !state.draft_contrast,"presets select 14/18/22 pixels without applying or changing contrast");
    choose_display(&state,window,17,1);
    CHECK(SendMessageW(GetDlgItem(window,ID_SMALL),BM_GETCHECK,0,0)==BST_UNCHECKED &&
          SendMessageW(GetDlgItem(window,ID_NORMAL),BM_GETCHECK,0,0)==BST_UNCHECKED &&
          SendMessageW(GetDlgItem(window,ID_LARGE),BM_GETCHECK,0,0)==BST_UNCHECKED,
          "custom pixel size clears the preset highlight");
    SendMessageW(window,WM_COMMAND,ID_NORMAL,0);
    CHECK(state.draft_size==18 && state.draft_contrast==1,"Default size preset preserves contrast");
    choose_display(&state,window,22,1);
    CHECK(state.draft_size==22 && state.draft_contrast==1 && apply_count==0 && applied_size==18,
          "editing preferences changes only the draft");
    SendMessageW(window,WM_COMMAND,ID_CANCEL,0);
    CHECK(!IsWindow(window) && apply_count==0 && applied_size==18 && !applied_contrast,"Cancel discards the draft");
    window=create_display(&state,context);if(!window){CHECK(0,"display reopens");return;}
    choose_display(&state,window,22,1);SendMessageW(window,WM_COMMAND,ID_APPLY,0);
    CHECK(!IsWindow(window) && apply_count==1 && last_size==22 && last_contrast==1 && applied_size==22 && applied_contrast==1,
          "Apply calls the display callback and retains session preferences");
    window=create_display(&state,context);if(!window){CHECK(0,"display reopens after Apply");return;}
    CHECK(SendMessageW(state.size_combo,CB_GETCURSEL,0,0)==8 && SendMessageW(state.contrast_check,BM_GETCHECK,0,0)==BST_CHECKED,
          "reopening restores the last applied controls");
    SendMessageW(window,WM_COMMAND,ID_DEFAULTS,0);
    CHECK(state.draft_size==18 && !state.draft_contrast && apply_count==1 && applied_size==22,
          "Defaults changes the draft without applying");
    SendMessageW(window,WM_CLOSE,0,0);
    CHECK(applied_size==22 && applied_contrast==1 && apply_count==1,"closing the window discards default changes");
    window=create_display(&state,context);if(!window){CHECK(0,"display opens to apply Defaults");return;}
    SendMessageW(window,WM_COMMAND,ID_DEFAULTS,0);SendMessageW(window,WM_COMMAND,ID_APPLY,0);
    CHECK(last_size==18 && last_contrast==0 && applied_size==18 && !applied_contrast,"Defaults can be applied explicitly");
    int repeated_ok=1;
    for(int i=0;i<10;i++){
        window=create_display(&state,context);if(!window){repeated_ok=0;break;}
        choose_display(&state,window,14+i%9,i%2);SendMessageW(window,WM_COMMAND,ID_APPLY,0);
        if(last_size!=14+i%9 || last_contrast!=i%2 || IsWindow(window))repeated_ok=0;
    }
    CHECK(repeated_ok,"repeated Apply operations use the current selections");
    window=create_display(&state,context);if(!window){CHECK(0,"display opens for keyboard checks");return;}
    ShowWindow(window,SW_SHOWNORMAL);SetActiveWindow(window);SetFocus(state.size_combo);
    const int forward[]={ID_CONTRAST,ID_APPLY,ID_DEFAULTS,ID_CANCEL,ID_SMALL,ID_NORMAL,ID_LARGE,ID_SIZE};int tab_ok=1;
    for(size_t i=0;i<sizeof(forward)/sizeof(forward[0]);i++){
        MSG key={0};key.hwnd=GetFocus();key.message=WM_KEYDOWN;key.wParam=VK_TAB;
        if(!display_dialog_key(window,&key) || GetFocus()!=GetDlgItem(window,forward[i]))tab_ok=0;
    }
    CHECK(tab_ok,"display Tab navigation visits each control and wraps");
    const int reverse[]={ID_LARGE,ID_NORMAL,ID_SMALL,ID_CANCEL,ID_DEFAULTS,ID_APPLY,ID_CONTRAST,ID_SIZE};int reverse_ok=1;
    SetFocus(state.size_combo);
    for(size_t i=0;i<sizeof(reverse)/sizeof(reverse[0]);i++)
        if(!display_move_focus(window,1) || GetFocus()!=GetDlgItem(window,reverse[i]))reverse_ok=0;
    CHECK(reverse_ok,"display reverse Tab traversal visits each control");
    DestroyWindow(window);
    const int controls[]={ID_SIZE,ID_CONTRAST,ID_APPLY,ID_DEFAULTS,ID_CANCEL,ID_SMALL,ID_NORMAL,ID_LARGE};int escape_ok=1;
    int saved_count=apply_count,saved_size=applied_size,saved_contrast=applied_contrast;
    for(size_t i=0;i<sizeof(controls)/sizeof(controls[0]);i++){
        window=create_display(&state,context);if(!window){escape_ok=0;break;}
        ShowWindow(window,SW_SHOWNORMAL);SetActiveWindow(window);SetFocus(GetDlgItem(window,controls[i]));
        MSG key={0};key.hwnd=GetFocus();key.message=WM_KEYDOWN;key.wParam=VK_ESCAPE;
        if(!display_dialog_key(window,&key) || IsWindow(window))escape_ok=0;
        if(IsWindow(window))DestroyWindow(window);
    }
    CHECK(escape_ok && apply_count==saved_count && applied_size==saved_size && applied_contrast==saved_contrast,
          "Escape from any display control cancels without applying");
}
static void check_inline_display(const TleFeatureContext *context)
{
    TleDisplayDraft draft;
    int saved_size=applied_size,saved_contrast=applied_contrast,count=apply_count;
    tle_display_begin(&draft);
    CHECK(draft.text_size==saved_size && draft.high_contrast==saved_contrast,"in-game Display starts from applied preferences");
    draft.text_size=22;draft.high_contrast=1;
    CHECK(applied_size==saved_size && apply_count==count,"in-game draft edits do not change applied settings");
    CHECK(tle_display_apply(context,&draft) && last_size==22 && last_contrast==1,"in-game Apply commits through the shared callback");
    tle_display_begin(&draft);
    CHECK(draft.text_size==22 && draft.high_contrast==1,"in-game reopening retains applied settings");
    draft.text_size=23;
    CHECK(!tle_display_apply(context,&draft) && applied_size==22,"in-game Apply rejects invalid sizes");
    draft.text_size=18;draft.high_contrast=2;
    CHECK(!tle_display_apply(context,&draft),"in-game Apply rejects invalid contrast flags");
    tle_display_defaults(&draft);
    CHECK(draft.text_size==18 && !draft.high_contrast && applied_size==22,"in-game Defaults changes only the draft");
    CHECK(!tle_display_apply(NULL,&draft),"in-game Apply requires a valid callback context");
    draft.text_size=saved_size;draft.high_contrast=saved_contrast;tle_display_apply(context,&draft);
}
static void check_timer(TleFeatureContext context)
{
    uint64_t elapsed;int paused;
    ZeroMemory(&timer_state,sizeof(timer_state));timer_visible=0;
    context.parent=NULL;context.session_id=7;context.started_ms=1000;test_now=5000;
    CHECK(!tle_timer_snapshot(&context,&elapsed,&paused) && elapsed==4000 && !paused,"inline timer begins hidden and uses the investigation start");
    tle_feature_timer(&context);
    CHECK(tle_timer_snapshot(&context,&elapsed,&paused),"Timer button shows the inline widget");
    test_now=6000;tle_timer_toggle_pause(&context);test_now=16000;
    CHECK(tle_timer_snapshot(&context,&elapsed,&paused) && paused && elapsed==5000,"Pause freezes inline elapsed time");
    tle_feature_timer(&context);test_now=17000;
    CHECK(!tle_timer_snapshot(&context,&elapsed,&paused) && paused && elapsed==5000,"hiding a paused timer preserves its state");
    tle_feature_timer(&context);tle_timer_toggle_pause(&context);test_now=18500;
    CHECK(tle_timer_snapshot(&context,&elapsed,&paused) && !paused && elapsed==6500,"Resume excludes the whole pause interval");
    tle_feature_timer(&context);test_now=20500;
    CHECK(!tle_timer_snapshot(&context,&elapsed,&paused) && elapsed==8500,"a hidden running timer keeps counting");
    context.session_id++;context.started_ms=test_now;
    CHECK(!tle_timer_snapshot(&context,&elapsed,&paused) && !paused && elapsed==0,"new investigation resets time and keeps visibility preference");
    tle_feature_timer(&context);tle_timer_toggle_pause(&context);test_now=30000;
    context.session_id++;context.started_ms=test_now;
    CHECK(tle_timer_snapshot(&context,&elapsed,&paused) && !paused && elapsed==0,"session reset clears a paused timer even when visible");
    context.session_id++;context.started_ms=0;test_now=40000;
    tle_timer_snapshot(&context,&elapsed,&paused);
    CHECK(elapsed==0 && !paused,"briefing time is not counted before investigation starts");
    context.started_ms=test_now;test_now=45000;
    tle_timer_snapshot(&context,&elapsed,&paused);
    CHECK(elapsed==5000,"starting the investigation activates the same case session");
    tle_timer_finish(&context);test_now=55000;
    tle_timer_snapshot(&context,&elapsed,&paused);
    CHECK(tle_timer_finished(&context) && elapsed==5000,"Case Closed freezes the completion time");
    tle_timer_toggle_pause(&context);tle_timer_finish(&context);test_now=60000;
    tle_timer_snapshot(&context,&elapsed,&paused);
    CHECK(elapsed==5000 && !paused,"ending replay and Pause cannot alter recorded completion time");
    context.session_id++;context.started_ms=test_now;test_now=63000;
    tle_timer_toggle_pause(&context);test_now=70000;tle_timer_finish(&context);
    tle_timer_snapshot(&context,&elapsed,&paused);
    CHECK(elapsed==3000 && !paused,"finishing while paused excludes the current break");
    context.session_id++;context.started_ms=80000;test_now=82000;
    tle_timer_snapshot(&context,&elapsed,&paused);
    CHECK(!tle_timer_finished(&context) && elapsed==2000,"a new investigation clears the previous completion time");
    CHECK(!tle_timer_snapshot(NULL,NULL,NULL),"null timer context is ignored");
}
int main(void)
{
    HWND owner=CreateWindowExW(0,L"STATIC",L"Investigator tools test owner",WS_POPUP,0,0,1,1,NULL,NULL,GetModuleHandleW(NULL),NULL);
    CHECK(owner!=NULL,"test owner is created");if(!owner)return 1;
    TleGame game,before;ZeroMemory(&game,sizeof(game));
    game.link_count=1;game.links[0]=(TleLink){101,201,TLE_CONTRADICTS};game.reveal_unlocked=1;
    game.accused_id=2;game.report_ready=1;game.report.accused_id=2;
    memcpy(&before,&game,sizeof(game));
    TleFeatureContext context={owner,&game,7,1000,record_apply};
    check_display(&context);check_inline_display(&context);check_timer(context);
    CHECK(memcmp(&game,&before,sizeof(game))==0,"tool handlers preserve supplied links, reveal and report state");
    DestroyWindow(owner);
    printf("%d failure(s). Display controls, timer state and keyboard checks; visual layout is separate.\n",failures);
    return failures?1:0;
}
