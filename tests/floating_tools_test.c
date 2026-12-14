/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
/* Real Win32 integration: Search and Notebook must coexist without a modal loop. */
#include "tle_features.h"                               /* Import tle_features.h needed by this file. */
#include <windowsx.h>                                   /* Import windowsx.h needed by this file. */
#include <stdio.h>                                      /* Import stdio.h needed by this file. */
#include <string.h>                                     /* Import string.h needed by this file. */
#include <wchar.h>                                      /* Import wchar.h needed by this file. */

/* Define QUERY_ID for later compilation; uses of the name expand to the value/body below. */
#define QUERY_ID 105

/* Define LIST_ID for later compilation; uses of the name expand to the value/body below. */
#define LIST_ID 101

/* Define PREVIEW_ID for later compilation; uses of the name expand to the value/body below. */
#define PREVIEW_ID 103

/* Define KIND_ID for later compilation; uses of the name expand to the value/body below. */
#define KIND_ID 107

/* Define NOTES_ID for later compilation; uses of the name expand to the value/body below. */
#define NOTES_ID 1001

/* Declare or initialize the local/shared value used by the following operations. */
static int failures;

/* Test assertion helper: print PASS/FAIL and count failures without changing production rules. */
#define CHECK(ok, label) do { int pass=(ok); printf("%s %s\n",pass?"PASS":"FAIL",label); if(!pass)failures++; } while(0)

/* Declare or initialize the local/shared value used by the following operations. */
static const TleEvidenceCard first_cards[] = {
    /* Record 201: entry; subject 1, location 1, start/end 600/600, identity/value 0,
     * last flag 0. Read evidence.h for the field meanings.
     */
    {{201,TLE_ENTRY,1,1,600,600,0,0},"E201 - Entry log","Opening clue.",0},

    /* Record 202: presence; subject 2, location 1, start/end 610/610, identity/value
     * 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{202,TLE_PRESENCE,2,1,610,610,0,0},"E202 - Terminal log","Revealed terminal clue.",1}
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
static const TleEvidenceCard second_cards[] = {
    /* Record 401: entry; subject 1, location 1, start/end 620/620, identity/value 0,
     * last flag 0. Read evidence.h for the field meanings.
     */
    {{401,TLE_ENTRY,1,1,620,620,0,0},"E401 - Backstage note","A different case.",0}
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
static const TleCaseContent first_content = {.evidence=first_cards,.evidence_count=2};

/* Declare or initialize the local/shared value used by the following operations. */
static const TleCaseContent second_content = {.evidence=second_cards,.evidence_count=1};

/* Declare or initialize the local/shared value used by the following operations. */
static const TleCaseInfo first = {.id=1,.title="Case One",.content=&first_content};

/* Declare or initialize the local/shared value used by the following operations. */
static const TleCaseInfo second = {.id=2,.title="Case Two",.content=&second_content};

/* Start a structure type: these named fields travel together. */
typedef struct { HWND owner, notebook, search; int searches; } Windows;

/* find_tools()
 * Locate the requested test window/data without changing game outcomes.
 */
/* Function signature: the types show what enters and what this function returns. */
static BOOL CALLBACK find_tools(HWND window, LPARAM value)
{                                                       /* Open this block. */
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    Windows *found=(Windows *)value;

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if(GetWindow(window,GW_OWNER)!=found->owner)return TRUE;

    /* Read the window class for an ownership/lifecycle check. */
    wchar_t name[80];GetClassNameW(window,name,80);

    /* Choose this branch according to the condition shown below. */
    if(wcscmp(name,L"#32770")==0)found->notebook=window;

    /* Check identifiers or bounds before using the selected item. */
    if(wcscmp(name,L"TleEvidenceSearchWindow")==0){found->search=window;found->searches++;}

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return TRUE;
}                                                       /* End find_tools(). */

/* tool_windows()
 * Enumerate this thread to find the Search and Notebook owned by the test owner.
 */
/* Function signature: the types show what enters and what this function returns. */
static Windows tool_windows(HWND owner)
{                                                       /* Open this block. */
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    Windows result={owner,NULL,NULL,0};

    /* Visit the top-level windows on the current thread. Identify the current test thread. */
    EnumThreadWindows(GetCurrentThreadId(),find_tools,(LPARAM)&result);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return result;
}                                                       /* End tool_windows(). */

/* drag_header()
 * Send a hit-test message at the tool header and check for the draggable HTCAPTION result.
 */
/* Function signature: the types show what enters and what this function returns. */
static int drag_header(HWND window)
{                                                       /* Open this block. */
    /* Convert client coordinates to screen coordinates. */
    POINT point={20,20};ClientToScreen(window,&point);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return SendMessageW(window,WM_NCHITTEST,0,MAKELPARAM(point.x,point.y))==HTCAPTION;
}                                                       /* End drag_header(). */

/* search_handle()
 * Locate the Search owned by this test window on the current thread.
 */
/* Function signature: the types show what enters and what this function returns. */
static HWND search_handle(HWND owner)
{                                                       /* Open this block. */
    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return tool_windows(owner).search;
}                                                       /* End search_handle(). */

/* escape_search()
 * Route a synthetic Escape key through the public Search message hook.
 */
/* Function signature: the types show what enters and what this function returns. */
static int escape_search(HWND child)
{                                                       /* Open this block. */
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    MSG message={0};message.hwnd=child;message.message=WM_KEYDOWN;message.wParam=VK_ESCAPE;

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return tle_search_message(&message);
}                                                       /* End escape_search(). */

/* main()
 * Run this test executable, print PASS/FAIL outcomes and return a nonzero exit status if a check failed.
 */
static RECT control_bounds(HWND window, int id)
{
    RECT bounds={0};
    GetWindowRect(GetDlgItem(window,id),&bounds);
    MapWindowPoints(NULL,window,(POINT *)&bounds,2);
    return bounds;
}
static int controls_inside(HWND window, const int *ids, size_t count)
{
    RECT client;GetClientRect(window,&client);
    for(size_t i=0;i<count;i++){
        RECT child=control_bounds(window,ids[i]);
        if(child.left<0 || child.top<0 || child.right>client.right || child.bottom>client.bottom ||
           child.right<=child.left || child.bottom<=child.top)return 0;
    }
    return 1;
}
static void check_resize_and_wrap(HWND search, HWND notebook)
{
    const int search_ids[]={QUERY_ID,LIST_ID,PREVIEW_ID,104,109};
    const int notebook_ids[]={NOTES_ID,1002,1003,1004};
    MINMAXINFO search_min={0},notebook_min={0};
    SendMessageW(search,WM_GETMINMAXINFO,0,(LPARAM)&search_min);
    SendMessageW(notebook,WM_GETMINMAXINFO,0,(LPARAM)&notebook_min);
    puts("\nFLOATING TOOLS / Resize bounds and word wrap");
    CHECK(search_min.ptMinTrackSize.x>=480 && search_min.ptMinTrackSize.y>=480 &&
          notebook_min.ptMinTrackSize.x>=400 && notebook_min.ptMinTrackSize.y>=340,
          "tools enforce readable minimum tracking sizes");
    RECT area;GetClientRect(search,&area);
    POINT edge={area.right-2,area.bottom/2};ClientToScreen(search,&edge);
    CHECK(SendMessageW(search,WM_NCHITTEST,0,MAKELPARAM(edge.x,edge.y))==HTRIGHT,
          "Search exposes a resize edge");
    GetClientRect(notebook,&area);edge.x=area.right-4;edge.y=area.bottom-4;ClientToScreen(notebook,&edge);
    CHECK(SendMessageW(notebook,WM_NCHITTEST,0,MAKELPARAM(edge.x,edge.y))==HTBOTTOMRIGHT,
          "Notebook exposes a resize corner");

    SetWindowPos(search,NULL,0,0,820,720,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    CHECK(controls_inside(search,search_ids,sizeof(search_ids)/sizeof(search_ids[0])),
          "Search controls stay inside the enlarged window");
    SetWindowPos(search,NULL,0,0,480,480,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    RECT list=control_bounds(search,LIST_ID),status=control_bounds(search,102),preview=control_bounds(search,PREVIEW_ID);
    CHECK(controls_inside(search,search_ids,sizeof(search_ids)/sizeof(search_ids[0])) &&
          list.bottom<=status.top && status.bottom<=preview.top,
          "Search fits its smallest supported size without panel overlap");

    HWND editor=GetDlgItem(notebook,NOTES_ID);
    CHECK(!(GetWindowLongPtrW(editor,GWL_STYLE)&(WS_HSCROLL|ES_AUTOHSCROLL)),
          "Notebook wraps text without a horizontal scrollbar");
    wchar_t note[4096]=L"";
    for(int i=0;i<45;i++)wcscat(note,L"A clue worth keeping in the investigation notes. ");
    SetWindowTextW(editor,note);
    SetWindowPos(notebook,NULL,0,0,420,360,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    int narrow=(int)SendMessageW(editor,EM_GETLINECOUNT,0,0);
    CHECK(controls_inside(notebook,notebook_ids,sizeof(notebook_ids)/sizeof(notebook_ids[0])),
          "Notebook editor and actions fit a small window");
    SetWindowPos(notebook,NULL,0,0,900,650,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    int wide=(int)SendMessageW(editor,EM_GETLINECOUNT,0,0);
    wchar_t restored[4096];GetWindowTextW(editor,restored,4096);
    CHECK(narrow>wide && wcscmp(note,restored)==0,
          "Notebook reflows long notes on resize without changing their text");
    CHECK(controls_inside(notebook,notebook_ids,sizeof(notebook_ids)/sizeof(notebook_ids[0])),
          "Notebook controls stay inside the enlarged window");
    SetWindowTextW(editor,L"Keep this note");
}

/* Function signature: the types show what enters and what this function returns. */
int main(void)
{                                                       /* Open this block. */
    /* Create a native window/control using the Unicode API. Get this executable module handle. */
    HWND owner=CreateWindowExW(0,L"STATIC",L"Game test owner",WS_POPUP,
                               0,0,1200,800,NULL,NULL,GetModuleHandleW(NULL),NULL);
    puts("\nFLOATING TOOLS / Ownership and coexistence");
    /* Verify: game owner is created. */
    CHECK(owner!=NULL,"game owner is created");if(!owner)return 1;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleGame game={0};game.active_case=&first;
    /* Copy a fixed number of bytes. */
    TleGame untouched;memcpy(&untouched,&game,sizeof(game));

    /* Declare or initialize the local/shared value used by the following operations. */
    TleFeatureContext context={owner,&game,1,0,NULL};

    /* Open or focus the single modeless Notebook and load the active case without disabling the game. */
    tle_feature_notebook(&context);

    /* Enumerate this thread to find the Search and Notebook owned by the test owner. */
    HWND notebook=tool_windows(owner).notebook;

    /* Verify: Notebook returns with the game still enabled. */
    CHECK(notebook && IsWindowEnabled(owner),"Notebook returns with the game still enabled");

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if(!notebook){DestroyWindow(owner);return 1;}

    /* Replace control text using the Unicode API. Find a child control by its numeric ID. */
    SetWindowTextW(GetDlgItem(notebook,NOTES_ID),L"Keep this note");

    /* Declare or initialize the local/shared value used by the following operations. */
    TleFeatureContext temporary=context;

    /* Open or focus a single modeless Search, copy required state and return immediately to the main loop. */
    tle_feature_search(&temporary);
    memset(&temporary,0,sizeof(temporary));             /* Initialize the selected memory bytes. */

    /* Locate the Search owned by this test window on the current thread. */
    HWND search=search_handle(owner);

    /* Verify: Search returns immediately while game and Notebook stay enabled. */
    CHECK(search && IsWindowEnabled(owner) && IsWindowEnabled(notebook),
          "Search returns immediately while game and Notebook stay enabled");

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if(!search){DestroyWindow(owner);return 1;}

    /* Find a child control by its numeric ID. */
    HWND query=GetDlgItem(search,QUERY_ID),list=GetDlgItem(search,LIST_ID);

    /* Verify: both floating tools remain owned by the game. */
    CHECK(GetWindow(search,GW_OWNER)==owner && GetWindow(notebook,GW_OWNER)==owner,
          "both floating tools remain owned by the game");

    /* Verify: Search retains copied case data after the temporary context expires. */
    CHECK(SendMessageA(list,LB_GETCOUNT,0,0)==1,"Search retains copied case data after the temporary context expires");

    /* Verify: both tool headers support dragging. */
    CHECK(drag_header(search) && drag_header(notebook),"both tool headers support dragging");
    check_resize_and_wrap(search,notebook);
    /* Read outer-window screen coordinates. */
    RECT start,moved,again;GetWindowRect(search,&start);

    /* Change position or stacking order using the supplied flags. */
    SetWindowPos(search,NULL,start.left+35,start.top+25,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
    GetWindowRect(search,&moved);                       /* Read outer-window screen coordinates. */

    /* Verify: Search position can move independently. */
    puts("\nFLOATING TOOLS / Movement and window reuse");
    CHECK(moved.left==start.left+35 && moved.top==start.top+25,"Search position can move independently");

    /* Replace control text using the ANSI API. Open or focus a single modeless
     * Search, copy required state and return immediately to the main loop.
     */
    SetWindowTextA(query,"entry");tle_feature_search(&context);

    /* Copy narrow control text into the buffer. Read outer-window screen coordinates. */
    char text[256];GetWindowTextA(query,text,sizeof(text));GetWindowRect(search,&again);

    /* Verify: reopening Search reuses its window and preserves filters and dragged position. */
    CHECK(search_handle(owner)==search && tool_windows(owner).searches==1 && strcmp(text,"entry")==0 &&
          again.left==moved.left && again.top==moved.top,
          "reopening Search reuses its window and preserves filters and dragged position");

    /* Open or focus the single modeless Notebook and load the active case without disabling the game. */
    tle_feature_notebook(&context);

    /* Verify: either tool can be reopened without duplicating or clearing Notebook. */
    CHECK(tool_windows(owner).notebook==notebook && GetWindowTextLengthW(GetDlgItem(notebook,NOTES_ID))==14,
          "either tool can be reopened without duplicating or clearing Notebook");

    /* Find a child control by its numeric ID. */
    MSG notebook_key={0};notebook_key.hwnd=GetDlgItem(notebook,NOTES_ID);

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    notebook_key.message=WM_KEYDOWN;notebook_key.wParam=VK_ESCAPE;

    /* Verify: Search keyboard hook leaves Notebook messages alone. */
    CHECK(!tle_search_message(&notebook_key) && IsWindow(search) && IsWindow(notebook),
          "Search keyboard hook leaves Notebook messages alone");

    SendMessageA(list,LB_SETCURSEL,0,0);                /* Send this message synchronously using the ANSI API. */

    /* Send this message synchronously using the ANSI API. */
    SendMessageA(search,WM_COMMAND,MAKEWPARAM(LIST_ID,LBN_SELCHANGE),(LPARAM)list);

    /* Copy current case/session/reveal fields into an open Search and refresh only when those fields change. */
    game.reveal_unlocked=1;tle_search_sync(&context);
    GetWindowTextA(query,text,sizeof(text));            /* Copy narrow control text into the buffer. */

    /* Verify: a reveal preserves the current query and selected clue preview. */
    puts("\nFLOATING TOOLS / Live case and reveal updates");
    CHECK(strcmp(text,"entry")==0 && GetWindowTextLengthA(GetDlgItem(search,PREVIEW_ID))>0,
          "a reveal preserves the current query and selected clue preview");
    SetWindowTextA(query,"terminal");                   /* Replace control text using the ANSI API. */

    /* Verify: an already-open Search receives newly revealed clues. */
    CHECK(SendMessageA(list,LB_GETCOUNT,0,0)==1 && SendMessageA(list,LB_GETITEMDATA,0,0)==202,
          "an already-open Search receives newly revealed clues");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game.active_case=&second;game.reveal_unlocked=0;context.session_id++;

    /* Copy current case/session/reveal fields into an open Search and refresh only
     * when those fields change. Tell an open Notebook to save its old case and load the
     * active case.
     */
    tle_search_sync(&context);tle_notebook_sync_case(&context);
    GetWindowTextA(query,text,sizeof(text));            /* Copy narrow control text into the buffer. */

    /* Verify: switching cases resets Search filters and removes old clue text. */
    CHECK(!text[0] && SendMessageA(list,LB_GETCOUNT,0,0)==1 &&
          SendMessageA(list,LB_GETITEMDATA,0,0)==401 &&
          GetWindowTextLengthA(GetDlgItem(search,PREVIEW_ID))==0,
          "switching cases resets Search filters and removes old clue text");

    /* Verify: case switching updates the open Notebook separately. */
    CHECK(GetWindowTextLengthW(GetDlgItem(notebook,NOTES_ID))==0,
          "case switching updates the open Notebook separately");

    /* Replace control text using the ANSI API. Copy current case/session/reveal
     * fields into an open Search and refresh only when those fields change.
     */
    SetWindowTextA(query,"nothing");context.session_id++;tle_search_sync(&context);

    /* Verify: a fresh investigation of the same case resets Search filters. */
    CHECK(GetWindowTextLengthA(query)==0 && SendMessageA(list,LB_GETCOUNT,0,0)==1,
          "a fresh investigation of the same case resets Search filters");

    /* Copy current case/session/reveal fields into an open Search and refresh only when those fields change. */
    game.active_case=NULL;tle_search_sync(&context);

    /* Verify: an absent active case clears live Search safely. */
    CHECK(SendMessageA(list,LB_GETCOUNT,0,0)==0,"an absent active case clears live Search safely");

    /* Copy a fixed number of bytes. Copy current case/session/reveal fields into an
     * open Search and refresh only when those fields change.
     */
    memcpy(&game,&untouched,sizeof(game));context.session_id++;tle_search_sync(&context);tle_notebook_sync_case(&context);

    /* Verify: returning to the first case restores its notes. */
    CHECK(GetWindowTextLengthW(GetDlgItem(notebook,NOTES_ID))==14,"returning to the first case restores its notes");

    /* Verify: Search Escape closes only Search without locking the game or Notebook. */
    puts("\nFLOATING TOOLS / Keyboard isolation and cleanup");
    CHECK(escape_search(query) && !IsWindow(search) && IsWindow(notebook) && IsWindowEnabled(owner),
          "Search Escape closes only Search without locking the game or Notebook");

    /* Open or focus a single modeless Search, copy required state and return
     * immediately to the main loop. Locate the Search owned by this test window on the
     * current thread.
     */
    tle_feature_search(&context);search=search_handle(owner);

    /* Verify: Search reopens after its heap-owned state was released. */
    CHECK(search && IsWindowEnabled(owner),"Search reopens after its heap-owned state was released");
    notebook_key.hwnd=GetDlgItem(notebook,NOTES_ID);    /* Find a child control by its numeric ID. */

    /* Verify: Notebook Escape closes only Notebook while Search remains open. */
    CHECK(tle_notebook_message(&notebook_key) && !IsWindow(notebook) && IsWindow(search),
          "Notebook Escape closes only Notebook while Search remains open");

    /* Open or focus the single modeless Notebook and load the active case without
     * disabling the game. Enumerate this thread to find the Search and Notebook owned by the
     * test owner.
     */
    tle_feature_notebook(&context);notebook=tool_windows(owner).notebook;

    /* Verify: Notebook can reopen over an existing Search without losing notes. */
    CHECK(notebook && GetWindowTextLengthW(GetDlgItem(notebook,NOTES_ID))==14,
          "Notebook can reopen over an existing Search without losing notes");

    /* Verify: tool interactions do not alter investigation state. */
    CHECK(memcmp(&game,&untouched,sizeof(game))==0,"tool interactions do not alter investigation state");
    DestroyWindow(owner);                               /* Destroy this window and start its cleanup messages. */

    /* Verify: closing the owner destroys both floating tools. */
    CHECK(!IsWindow(search) && !IsWindow(notebook),"closing the owner destroys both floating tools");

    /* Verify: closed Search ignores null messages. */
    CHECK(!tle_search_message(NULL),"closed Search ignores null messages");

    /* Print a test result or diagnostic. */
    printf("%d failure(s). Real Search and Notebook coexistence, movement, state sync and keyboard isolation.\n",failures);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return failures?1:0;
}                                                       /* End main(). */
