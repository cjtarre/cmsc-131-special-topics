/* Windows integration check of the Figma shell's actions and numeric selections.
   Include the actual shell so this checks its adapters, not a duplicate model. */
#define WinMain tle_shell_WinMain
#include "../src/ui/main.c"
#undef WinMain
static int failures;
#define CHECK(condition,label) do { \
    if (!(condition)) { printf("FAIL %s\n",label);++failures; } \
    else { printf("PASS %s\n",label); } \
} while (0)
int main(void)
{
    hwnd=CreateWindowExW(0,L"STATIC",L"TLE UI flow check",WS_POPUP,
                         0,0,1,1,NULL,NULL,GetModuleHandleW(NULL),NULL);
    if(!hwnd){fprintf(stderr,"Could not create hidden test window.\n");return 1;}
    tle_game_init(&game);
    action(A_CASE_BASE);
    CHECK(view==V_BRIEF && game.active_case==&tle_after_hours,"case action opens briefing");
    CHECK(claim_count()==1 && evidence_count()==1,"opening presents only the first statement and clue");
    action(A_ANALYSIS);
    CHECK(view==V_ANALYSIS && game.screen==TLE_INVESTIGATION,"analysis maps to core screen");
    CHECK(sizeof(nav_names)/sizeof(nav_names[0])==5 &&
          wcscmp(nav_names[1],L"Evidence Board")==0 && nav_actions[1]==A_ANALYSIS,
          "sidebar has a single Evidence Board entry");
    action(A_INVESTIGATE);
    CHECK(view==V_ANALYSIS,"investigation opens the merged Evidence Board");
    change_view(V_ARCHIVE);
    CHECK(view==V_ANALYSIS,"legacy archive navigation resolves to the same board");
    action(A_SUSPECT_BASE+1);
    CHECK(person() && person()->id==1,"other interviews wait until the first lead is complete");
    action(A_SUSPECT_BASE);
    CHECK(link_step==LINK_EVIDENCE && !wizard_next(),"wizard waits for an explicit evidence choice");
    action(A_ACCUSATION);
    CHECK(view==V_ANALYSIS && board_notice[0],"early accusation redirects to the first lead inline");
    request_followup();
    CHECK(!game.reveal_unlocked && view==V_ANALYSIS && board_notice[0],"premature follow-up stays on the board with inline guidance");
    action(A_EVIDENCE_BASE);
    action(A_WIZARD_NEXT);
    CHECK(link_step==LINK_STATEMENT && !wizard_next(),"wizard waits for a statement choice");
    action(A_WIZARD_BACK);
    CHECK(link_step==LINK_EVIDENCE && evidence_chosen,"Back preserves selected evidence");
    action(A_WIZARD_NEXT);
    action(A_INVESTIGATE);action(A_ANALYSIS);
    CHECK(link_step==LINK_STATEMENT && evidence_chosen,"sidebar preserves the wizard draft");
    action(A_CLAIM_BASE);
    action(A_WIZARD_NEXT);
    CHECK(link_step==LINK_INTERPRETATION && !wizard_next(),"wizard waits for an interpretation choice");
    action(A_INTERPRET_BASE+TLE_CONTRADICTS);
    action(A_WIZARD_NEXT);
    CHECK(link_step==LINK_REVIEW && game.link_count==0,"review does not save prematurely");
    action(A_SAVE_LINK);
    CHECK(link_step==LINK_SAVED && last_saved_valid && game.link_count==1,"Save files exactly one reviewed link");
    CHECK(game.links[0].claim_id==101 && game.links[0].evidence_id==201,"visible rows resolve to record IDs");
    action(A_ASK);
    CHECK(view==V_RESPONSE && game.reveal_unlocked,"follow-up uses real NASM result");
    CHECK(claim_count()==5 && evidence_count()==5,"unlocked cards enter UI lists");
    action(A_SUSPECTS);action(A_SUSPECT_BASE+1);action(A_RESPONSE);
    CHECK(view==V_RESPONSE && dialogue_person_id==2,"Sam has a distinct recorded interview");
    action(A_SUSPECTS);action(A_SUSPECT_BASE+2);action(A_RESPONSE);
    CHECK(view==V_RESPONSE && dialogue_person_id==3,"Jamie has a distinct recorded interview");
    action(A_ANALYSIS);
    action(A_CLAIM_BASE+1);action(A_EVIDENCE_BASE+1);action(A_INTERPRET_BASE+TLE_CONTRADICTS);
    CHECK(store_link(),"Sam link stored");
    action(A_CLAIM_BASE+2);action(A_EVIDENCE_BASE+2);action(A_INTERPRET_BASE+TLE_SUPPORTS);
    CHECK(store_link(),"Alex alibi stored");
    action(A_CLAIM_BASE+3);action(A_EVIDENCE_BASE+3);
    CHECK(store_link(),"Jamie alibi stored");
    action(A_ACCUSATION);action(A_SUSPECT_BASE+1);
    action(A_LINK_BASE+1);action(A_LINK_BASE+2);action(A_LINK_BASE+3);
    action(A_REPORT);
    CHECK(view==V_REPORT && game.report_ready,"submit action creates real report");
    CHECK(game.report.outcome==TLE_CORRECT_STRONG,"UI-selected argument receives strong result");
    action(A_ANALYSIS);action(A_OPEN_REPORT);
    CHECK(view==V_REPORT && game.report.selected_count==3,"report navigation opens existing snapshot");
    /* Revise a link using visible indices; the previous export must be invalidated. */
    interpretation=TLE_CONTRADICTS;
    CHECK(store_link() && !game.report_ready,"UI revision invalidates old report");
    for(size_t i=0;i<TLE_MAX_LINKS;i++)selected[i]=0;
    action(A_LINK_BASE+1);action(A_REMOVE);
    CHECK(game.link_count==3 && game.links[1].claim_id==103,"removal compacts records and selection state");
    uint64_t previous_session=session_id;
    action(A_CASE_BASE);
    CHECK(game.link_count==0 && !game.reveal_unlocked && session_id==previous_session+1,"new case resets links and starts timer session");
    int any=0;for(size_t i=0;i<TLE_MAX_LINKS;i++)any|=selected[i];
    CHECK(!any && evidence==0 && claim==0,"new case resets UI selections");
    action(A_ANALYSIS);
    action(A_EVIDENCE_BASE);action(A_WIZARD_NEXT);
    action(A_CLAIM_BASE);action(A_WIZARD_NEXT);
    action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_WIZARD_NEXT);action(A_SAVE_LINK);
    action(A_MANAGE);action(A_LINK_BASE);action(A_EDIT_LINK);
    CHECK(view==V_ANALYSIS && link_step==LINK_REVIEW && wizard_ready(),"Edit restores a saved link into review");
    action(A_SAVE_LINK);
    CHECK(game.link_count==1,"editing an existing pair does not duplicate it");
    action(A_NEW_LINK);
    CHECK(link_step==LINK_EVIDENCE && !evidence_chosen && !statement_chosen && !interpretation_chosen,
          "Create Another Link clears the draft");
    CHECK(game.link_count==1 && !wizard_save(),"new unsaved draft does not alter stored links");
    action(A_MANAGE);action(A_REMOVE);
    CHECK(game.link_count==0 && !last_saved_valid,"removal cannot leave a stale saved-link confirmation");
#ifndef TLE_HOST_UI_ADAPTER
    /* Rebuilding the hit list must not move focus when toolbar actions enable. */
    HDC screen=GetDC(hwnd),layout_dc=CreateCompatibleDC(screen);
    HBITMAP layout_bitmap=CreateCompatibleBitmap(screen,W,H);
    if(!layout_dc || !layout_bitmap){
        CHECK(0,"layout test creates an off-screen drawing surface");
    }else{
        HGDIOBJ previous_bitmap=SelectObject(layout_dc,layout_bitmap);
        dc=layout_dc;view=V_LINKS;keyboard_focus=-1;
        CHECK(store_link(),"layout check has one saved link");
        selected[0]=0;draw();
        for(int i=0;i<hit_count;i++)if(hits[i].action==A_LINK_BASE)keyboard_focus=i;
        action(A_LINK_BASE);draw();
        CHECK(keyboard_focus>=0 && hits[keyboard_focus].action==A_LINK_BASE,
              "checkbox keeps focus when heading actions become available");
        int edit_position=0,remove_position=0;
        for(int i=0;i<hit_count;i++){
            if(hits[i].action==A_EDIT_LINK)edit_position=hits[i].bounds.top==158 && hits[i].bounds.left==1005;
            if(hits[i].action==A_REMOVE)remove_position=hits[i].bounds.top==158 && hits[i].bounds.left==1207;
        }
        CHECK(edit_position && remove_position,"edit and remove actions share the heading row");
        SelectObject(layout_dc,previous_bitmap);
    }
    if(layout_bitmap)DeleteObject(layout_bitmap);
    if(layout_dc)DeleteDC(layout_dc);
    ReleaseDC(hwnd,screen);
#endif
    DestroyWindow(hwnd);
    printf("%d failure(s). Windows UI-action integration; visual checks are separate.\n",failures);
    return failures?1:0;
}
