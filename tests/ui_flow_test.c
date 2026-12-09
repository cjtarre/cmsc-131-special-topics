/* Windows integration check of the Figma shell's actions and numeric selections.
   Include the actual shell so this checks its adapters, not a duplicate model. */
#define WinMain tle_shell_WinMain
#include "../src/ui/main.c"
#undef WinMain
#include <string.h>
static int failures;
#define CHECK(condition,label) do { \
    if (!(condition)) { printf("FAIL %s\n",label);++failures; } \
    else { printf("PASS %s\n",label); } \
} while (0)
/* Select records through the same paged wizard actions used by the player. */
static int case_save_finding(int32_t claim_id,int32_t evidence_id,int result)
{
    action(A_NEW_LINK);
    size_t e=0,c=0;
    while(e<evidence_count() && evidence_at(e)->record.id!=evidence_id)e++;
    while(c<claim_count() && claim_at(c)->record.id!=claim_id)c++;
    if(e==evidence_count() || c==claim_count())return 0;
    for(size_t page=evidence_page;page<e/4;page++)action(A_ENEXT);
    if(evidence_page!=e/4)return 0;
    action(A_EVIDENCE_BASE+(int)e);action(A_WIZARD_NEXT);
    for(size_t page=claim_page;page<c/4;page++)action(A_CNEXT);
    if(claim_page!=c/4)return 0;
    action(A_CLAIM_BASE+(int)c);action(A_INTERPRET_BASE+result);action(A_SAVE_LINK);
    return link_step==LINK_SAVED && last_saved_valid &&
           last_saved_link.claim_id==claim_id && last_saved_link.evidence_id==evidence_id &&
           last_saved_link.interpretation==result;
}
static void check_final_bow(void)
{
    char error[200],report[16384];
    CHECK(tle_case_validate(&tle_final_bow,error,sizeof(error))==TLE_CASE_READY,"Final Bow validates as a complete case");
    action(A_CASE_BASE+1);action(A_INVESTIGATE);
    CHECK(view==V_SUSPECTS && person() && person()->id==1 && evidence_count()==1,"Final Bow begins with Felix and one record");
    action(A_QUESTION_BASE);action(A_QUESTION_BASE+1);
    CHECK(initial_interview_complete() && claim_discovered(301),"Final Bow collects the opening interview");
    CHECK(case_save_finding(301,401,TLE_CONTRADICTS),"Final Bow files its opening contradiction");
    action(A_ASK);
    CHECK(game.reveal_unlocked && view==V_RESPONSE && claim_discovered(302) && evidence_count()==6,
          "Final Bow unlocks Felix's revised alibi and six records");
    action(A_MEET_OTHERS);action(A_SUSPECT_BASE);
    action(A_QUESTION_BASE+3);action(A_QUESTION_BASE+4);
    CHECK(claim_discovered(305) && claim_discovered(306),"Final Bow collects cue and voucher accounts from Felix");
    action(A_SUSPECT_BASE+1);action(A_QUESTION_BASE+5);action(A_QUESTION_BASE+6);
    action(A_SUSPECT_BASE+2);action(A_QUESTION_BASE+7);action(A_QUESTION_BASE+8);
    CHECK(claim_count()==6 && claim_discovered(303) && claim_discovered(304),"Final Bow collects both other alibis");
    CHECK(case_save_finding(302,402,TLE_INSUFFICIENT),"Final Bow files an incomplete booth sighting");
    CHECK(case_save_finding(302,405,TLE_INSUFFICIENT),"Final Bow separates cue mode from personal presence");
    CHECK(case_save_finding(305,405,TLE_CONTRADICTS),"Final Bow files the automatic cue contradiction");
    action(A_ASK);
    CHECK(view==V_RESPONSE && active_dialogue && dialogue_person_id==1 && !dialogue_is_reveal,
          "Final Bow cue follow-up returns to Felix rather than the system subject ID");
    CHECK(case_save_finding(306,406,TLE_CONTRADICTS),"Final Bow files the disputed voucher");
    CHECK(case_save_finding(303,403,TLE_SUPPORTS),"Final Bow files Nico's full alibi");
    CHECK(!can_accuse(),"Final Bow still requires Bea's account to be tested");
    CHECK(case_save_finding(304,404,TLE_SUPPORTS) && can_accuse(),"Final Bow unlocks accusation after testing three speakers");
    /* Saved indices: opening 0, booth 1, cue versus booth 2, cue mode 3,
       voucher 4, Nico 5, Bea 6. */
    action(A_ACCUSATION);action(A_SUSPECT_BASE+1);action(A_LINK_BASE+3);
    action(A_LNEXT);action(A_LINK_BASE+5);action(A_LINK_BASE+6);action(A_REPORT);
    CHECK(game.report.outcome==TLE_INCORRECT_SUSPECT && !accepted_ending(),"Final Bow wrong suspect cannot access the ending");
    action(A_ENDING_NEXT);
    CHECK(!accepted_ending() && !(completed_cases&2u),"Final Bow cannot advance an unsuccessful outcome");
    action(A_RETRY);action(A_ACCUSATION);action(A_SUSPECT_BASE);action(A_LINK_BASE+1);
    action(A_LNEXT);action(A_LINK_BASE+5);action(A_LINK_BASE+6);action(A_REPORT);
    CHECK(game.report.outcome==TLE_CORRECT_WEAK && !accepted_ending(),"Final Bow two full alibis and a booth sighting remain incomplete");
    CHECK(tle_report_format(&game.report,report,sizeof(report))>0 && !strstr(report,content()->ending->response),
          "Final Bow open report withholds the final response");
    action(A_RETRY);action(A_ACCUSATION);action(A_SUSPECT_BASE);action(A_LINK_BASE+3);
    action(A_LNEXT);action(A_LINK_BASE+5);action(A_LINK_BASE+6);action(A_REPORT);
    CHECK(game.report.outcome==TLE_CORRECT_STRONG && accepted_ending()==content()->ending && ending_step==0,
          "Final Bow strong argument starts its own reconstruction");
    action(A_ENDING_NEXT);action(A_OPEN_REPORT);action(A_ENDING);
    CHECK(ending_step==1,"Final Bow report viewing preserves reconstruction progress");
    action(A_ENDING_BACK);CHECK(ending_step==0,"Final Bow can revisit a reconstruction finding");
    for(size_t i=0;i<content()->ending->beat_count;i++)action(A_ENDING_NEXT);
    CHECK(!ending_is_closed() && ending_step==3,"Final Bow presents Felix's final response before closure");
    action(A_ENDING_NEXT);
    CHECK(ending_is_closed() && (completed_cases&2u),"Final Bow reaches the stamped dossier");
    CHECK(tle_report_save(&game,"build/test-final-bow-report.txt",error,sizeof(error)),"Final Bow report exports after closure");
    remove("build/test-final-bow-report.txt");
    action(A_CASES);CHECK(view==V_CASES,"Final Bow returns to the archive without requiring an export");
}

static void check_midnight(void)
{
    char report[8192],error[200];
    const TleCaseInfo *info=&tle_midnight_exhibit;
    CHECK(tle_case_validate(info,error,sizeof(error))==TLE_CASE_READY,"Midnight Exhibit has valid production data");
    action(A_CASE_BASE+2);
    CHECK(view==V_BRIEF && game.active_case==info && !story_preview(),"Midnight Exhibit opens the playable briefing");
    if(game.active_case!=info || !content())return;
    CHECK(!tle_case_suspect(info,0) && content()->suspect_count==3,"Midnight victim is not selectable");
    CHECK(claim_count()==0 && evidence_count()==1 && !can_accuse(),"Midnight begins with only the first record");
    action(A_INVESTIGATE);
    CHECK(person() && person()->id==1 && wcscmp(first_interview_title(),L"Interview Mira")==0,"Midnight starts with Mira");
    action(A_QUESTION_BASE);action(A_ANALYSIS);
    CHECK(view==V_SUSPECTS && !initial_interview_complete(),"Midnight requires both opening questions");
    action(A_QUESTION_BASE+1);
    action(A_NEW_LINK);action(A_EVIDENCE_BASE);
    action(A_EVIDENCE_VIEW);
    CHECK(evidence_text_mode && evidence_chosen && evidence_at((size_t)evidence)->record.id==601 && !game.link_count,
          "switching to evidence text preserves the selected record and findings");
    action(A_WIZARD_NEXT);
    CHECK(evidence_text_mode && link_step==LINK_COMPARE,"text preference persists into comparison");
    action(A_EVIDENCE_VIEW);
    CHECK(!evidence_text_mode && link_step==LINK_COMPARE,"visual preference can be restored without changing wizard step");
    action(A_EVIDENCE_VIEW);action(A_NEW_LINK);
    CHECK(!evidence_text_mode && !evidence_chosen,"new finding resets to visual evidence mode");
    CHECK(case_save_finding(501,601,TLE_SUPPORTS),"Midnight stores an initial incorrect theory");
    action(A_ASK);
    CHECK(!game.reveal_unlocked && intro_review_needed,"Midnight rejects incorrect opening interpretation");
    action(A_REVISE_SAVED);action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_SAVE_LINK);action(A_ASK);
    CHECK(view==V_RESPONSE && game.reveal_unlocked && claim_discovered(503) && evidence_count()==10 && game.link_count==1,
          "Midnight reveal unlocks ten records and Mira's later account");
    action(A_MEET_OTHERS);action(A_SUSPECT_BASE+1);
    action(A_QUESTION_BASE+3);action(A_QUESTION_BASE+4);action(A_QUESTION_BASE+5);
    CHECK(claim_discovered(502) && claim_discovered(505) && claim_discovered(506),"Midnight collects Enzo's three claims");
    action(A_SUSPECT_BASE+2);action(A_QUESTION_BASE+6);action(A_QUESTION_BASE+7);
    CHECK(claim_count()==6 && claim_discovered(504),"Midnight collects Lia's account and context");
    CHECK(case_save_finding(502,602,TLE_INSUFFICIENT),"Midnight early entry can be filed as inconclusive");
    TleEvaluatedLink evaluated;
    CHECK(tle_game_evaluate_link(&game,last_saved_link,&evaluated)==TLE_ACTION_OK && evaluated.computed==TLE_INSUFFICIENT,
          "Midnight evaluator does not treat an earlier entry as proof of later absence");
    CHECK(tle_game_evaluate_link(&game,(TleLink){502,608,TLE_INSUFFICIENT},&evaluated)==TLE_ACTION_OK && evaluated.computed==TLE_INSUFFICIENT,
          "Midnight raw credential scan cannot establish personal entry");
    CHECK(tle_game_evaluate_link(&game,(TleLink){503,609,TLE_INSUFFICIENT},&evaluated)==TLE_ACTION_OK && evaluated.computed==TLE_INSUFFICIENT,
          "Midnight partial archive recording cannot establish full alibi");
    CHECK(tle_game_evaluate_link(&game,(TleLink){504,610,TLE_INSUFFICIENT},&evaluated)==TLE_ACTION_OK && evaluated.computed==TLE_INSUFFICIENT,
          "Midnight key receipt cannot establish full alibi");
    CHECK(case_save_finding(502,607,TLE_CONTRADICTS),"Midnight later entry contradicts the denial");
    CHECK(tle_game_evaluate_link(&game,last_saved_link,&evaluated)==TLE_ACTION_OK && evaluated.interpretation_correct==1,
          "Midnight timed entry evaluates correctly");
    CHECK(case_save_finding(506,606,TLE_SUPPORTS),"Midnight revision signature supports approval, not guilt");
    CHECK(tle_game_evaluate_link(&game,last_saved_link,&evaluated)==TLE_ACTION_OK && evaluated.interpretation_correct==1,
          "Midnight revision identity evaluates correctly");
    CHECK(tle_game_evaluate_link(&game,(TleLink){505,606,TLE_INSUFFICIENT},&evaluated)==TLE_ACTION_OK && evaluated.computed==TLE_INSUFFICIENT,
          "Midnight a signature about another subject cannot establish credential identity");
    CHECK(case_save_finding(505,605,TLE_SUPPORTS),"Midnight files the credential ownership confirmation");
    action(A_ASK);
    CHECK(view==V_RESPONSE && dialogue_person_id==2 && active_dialogue && strstr(active_dialogue->question,"V-017"),
          "Midnight credential follow-up routes to Enzo, not credential subject ID");
    CHECK(!can_accuse(),"Midnight multiple findings about Enzo alone do not enable accusation");
    CHECK(case_save_finding(503,603,TLE_SUPPORTS),"Midnight files Mira's continuous alibi");
    CHECK(!can_accuse(),"Midnight still requires Lia's account");
    CHECK(case_save_finding(504,604,TLE_SUPPORTS) && can_accuse(),"Midnight three distinct speakers and records unlock accusation");
    /* Saved indices: opening 0, early entry 1, late entry 2, revision 3,
       credential 4, Mira 5, Lia 6. */
    action(A_ACCUSATION);action(A_SUSPECT_BASE);action(A_LNEXT);
    action(A_LINK_BASE+4);action(A_LINK_BASE+5);action(A_LINK_BASE+6);action(A_REPORT);
    CHECK(view==V_ENDING && game.report_ready && game.report.outcome==TLE_INCORRECT_SUSPECT && !(completed_cases&4u) && !closed_subject(),
          "Midnight incorrect accusation stays open without revealing culprit");
    CHECK(tle_report_format(&game.report,report,sizeof(report))>0 && !strstr(report,content()->solution),"Midnight wrong report withholds solution");
    action(A_RETRY);action(A_ACCUSATION);action(A_SUSPECT_BASE+1);action(A_LNEXT);
    action(A_LINK_BASE+4);action(A_LINK_BASE+5);action(A_REPORT);
    CHECK(view==V_ENDING && game.report.outcome==TLE_CORRECT_WEAK && !(completed_cases&4u) && !closed_subject(),"Midnight incomplete argument stays open");
    CHECK(tle_report_format(&game.report,report,sizeof(report))>0 && !strstr(report,content()->solution),"Midnight weak report withholds solution");
    action(A_RETRY);action(A_ACCUSATION);action(A_SUSPECT_BASE+1);action(A_LNEXT);
    action(A_LINK_BASE+4);action(A_LINK_BASE+5);action(A_LINK_BASE+6);action(A_REPORT);
    CHECK(view==V_ENDING && game.report.outcome==TLE_CORRECT_WEAK && !(completed_cases&4u) && !closed_subject(),
          "Midnight credential ownership and two alibis alone cannot close the case");
    CHECK(tle_report_format(&game.report,report,sizeof(report))>0 && !strstr(report,content()->solution),"Midnight ownership-only report withholds solution");
    action(A_RETRY);action(A_ACCUSATION);action(A_SUSPECT_BASE+1);
    action(A_LINK_BASE+2);action(A_LNEXT);action(A_LINK_BASE+5);action(A_LINK_BASE+6);action(A_REPORT);
    CHECK(view==V_ENDING && game.report.outcome==TLE_CORRECT_STRONG && (completed_cases&4u) && closed_subject() && closed_subject()->id==2,
          "Midnight verified entry and two complete alibis close the case");
    CHECK(tle_report_format(&game.report,report,sizeof(report))>0 && strstr(report,content()->solution) && strstr(report,content()->epilogue),
          "Midnight successful report includes the resolution and epilogue");
    CHECK(tle_report_save(&game,"build/test-midnight-report.txt",error,sizeof(error)),"Midnight report exports to a text file");
    remove("build/test-midnight-report.txt");
    CHECK(accepted_ending()==content()->ending && ending_step==0 && !ending_is_closed(),
          "Midnight starts its own reconstruction before closure");
    action(A_ENDING_NEXT);action(A_OPEN_REPORT);action(A_ENDING);
    CHECK(ending_step==1,"Midnight optional report preserves the current finding");
    action(A_ENDING_BACK);CHECK(ending_step==0,"Midnight reconstruction supports Back");
    for(size_t i=0;i<content()->ending->beat_count;i++)action(A_ENDING_NEXT);
    CHECK(ending_step==3 && !ending_is_closed(),"Midnight presents Enzo's final response before closure");
    action(A_ENDING_NEXT);
    CHECK(ending_is_closed(),"Midnight reaches its stamped dossier after the response");
    action(A_ENDING_REPLAY);CHECK(ending_step==0,"Midnight can replay its reconstruction");
    for(size_t i=0;i<=content()->ending->beat_count;i++)action(A_ENDING_NEXT);
    action(A_OPEN_REPORT);CHECK(view==V_REPORT,"Midnight opens the accepted report");
    action(A_CASES);action(A_CASE_BASE);
    CHECK(game.active_case==&tle_after_hours && !game.link_count && !game.reveal_unlocked && !game.report_ready && (completed_cases&4u),
          "Midnight case switching resets investigation but retains session completion");
}
int main(void)
{
    hwnd=CreateWindowExW(0,L"STATIC",L"TLE UI flow check",WS_POPUP,
                         0,0,1,1,NULL,NULL,GetModuleHandleW(NULL),NULL);
    if(!hwnd){fprintf(stderr,"Could not create hidden test window.\n");return 1;}
    const wchar_t *expected_portraits[3][4]={
        {L"assets/portraits/case001/elena.bmp",L"assets/portraits/case001/alex.bmp",L"assets/portraits/case001/sam.bmp",L"assets/portraits/case001/jamie.bmp"},
        {L"assets/portraits/case002/clara.bmp",L"assets/portraits/case002/felix.bmp",L"assets/portraits/case002/nico.bmp",L"assets/portraits/case002/bea.bmp"},
        {L"assets/portraits/case003/isla.bmp",L"assets/portraits/case003/mira.bmp",L"assets/portraits/case003/enzo.bmp",L"assets/portraits/case003/lia.bmp"}
    };
    int paths_ok=1,slots_ok=1,seen[PORTRAIT_SLOT_COUNT]={0};
    for(int c=1;c<=3;c++)for(int p=0;p<4;p++){
        const wchar_t *path=portrait_path(c,p);
        int slot=portrait_slot(c,p);
        if(!path || wcscmp(path,expected_portraits[c-1][p])!=0)paths_ok=0;
        if(slot<0 || slot>=PORTRAIT_SLOT_COUNT || seen[slot])slots_ok=0;
        else seen[slot]=1;
    }
    CHECK(paths_ok,"all twelve portraits map to their own case and character");
    CHECK(slots_ok,"portrait cache slots are unique across cases and victims");
    CHECK(!portrait_path(0,1) && !portrait_path(4,1) && !portrait_path(1,-1) && !portrait_path(1,4),
          "invalid portrait identifiers have no asset path");
    CHECK(!portrait_bitmap(4,1) && !portrait_bitmap(1,4),"invalid portrait identifiers cannot load assets");
    int asset_paths_ok=1,asset_slots_ok=1,asset_seen[EVIDENCE_ASSET_COUNT]={0};
    const int first_id[]={201,401,601},last_id[]={205,406,610};
    for(int c=1;c<=3;c++)for(int id=first_id[c-1];id<=last_id[c-1];id++){
        wchar_t expected[MAX_PATH];
        swprintf(expected,MAX_PATH,L"assets/evidence/case%03d/e%d.bmp",c,id);
        const wchar_t *path=evidence_asset_path(c,id);
        int slot=evidence_asset_slot(c,id);
        if(!path || wcscmp(path,expected)!=0)asset_paths_ok=0;
        if(slot<0 || slot>=EVIDENCE_ASSET_COUNT || asset_seen[slot])asset_slots_ok=0;
        else asset_seen[slot]=1;
    }
    CHECK(asset_paths_ok,"all twenty-one evidence props map to stable record IDs");
    CHECK(asset_slots_ok,"evidence cache slots do not collide across cases");
    CHECK(!evidence_asset_path(1,401) && !evidence_asset_path(2,601) && !evidence_asset_path(3,201) &&
          !evidence_asset_path(0,201) && !evidence_asset_path(3,611),"unmapped or wrong-case evidence has no prop path");
    CHECK(!evidence_asset_bitmap(2,601) && !evidence_asset_bitmap(3,611),"unknown evidence uses text fallback without loading another prop");
    const VictimProfile *v1=victim_profile(1),*v2=victim_profile(2),*v3=victim_profile(3);
    CHECK(v1 && v2 && v3 && wcscmp(v1->name,L"Dr. Elena Santos")==0 &&
          wcscmp(v2->name,L"Clara Mendoza")==0 && wcscmp(v3->name,L"Isla Santos")==0,
          "each briefing maps to its own victim");
    CHECK(v1 && v2 && v3 && wcscmp(v1->role,L"Laboratory director")==0 &&
          wcscmp(v2->role,L"Production director")==0 && wcscmp(v3->role,L"Gallery researcher")==0,
          "victim roles match the case roster");
    CHECK(!victim_profile(0) && !victim_profile(4),"unknown cases have no victim profile");
    tle_game_init(&game);
    for(size_t i=1;i<=2;i++){
        action(A_CASE_BASE+(int)i);
        const TleCaseInfo *info=tle_case_at(i);
        const TleCaseStory *s=story_preview();
        /* Once the analyst activates a case, validate normal routing instead. */
        if(info && info->content){
            CHECK(view==V_BRIEF && game.active_case==info && !s && content(),
                  "ready case uses the production briefing rather than the preview");
            continue;
        }
        CHECK(view==V_BRIEF && game.active_case==info && s && !content(),"pending story opens its own briefing");
        if(!s)continue;
        CHECK(tle_case_validate(info,NULL,0)==TLE_CASE_PENDING && s->suspect_count==3,
              "story preview does not mark the case ready or add a victim as a suspect");
        action(A_INVESTIGATE);
        CHECK(view==V_STORY && story_suspect()==&s->suspects[0] && !story_answer(),"preview starts at the first suspect with no selected answer");
        int all_questions=1;
        for(size_t j=0;j<s->suspect_count;j++){
            action(A_STORY_PERSON_BASE+(int)j);
            if(story_suspect()!=&s->suspects[j])all_questions=0;
            size_t count=0;
            for(size_t q=0;q<s->interview_count;q++)if(s->interviews[q].suspect_id==s->suspects[j].id){
                action(A_STORY_QUESTION_BASE+(int)q);
                if(story_answer()!=&s->interviews[q])all_questions=0;
                count++;
            }
            if(!count || count>4)all_questions=0;
        }
        CHECK(all_questions,"each story suspect has readable scripted questions and responses");
        const TleDialogue *last=story_answer();
        action(A_STORY_QUESTION_BASE); /* belongs to the first suspect, not the last */
        CHECK(story_answer()==last,"unrelated preview question cannot replace the selected answer");
        action(A_ANALYSIS);action(A_ACCUSATION);action(A_SAVE_LINK);action(A_REPORT);
        CHECK(view==V_STORY && !game.link_count && !game.reveal_unlocked && !game.report_ready && !claim_count(),
              "preview cannot evaluate evidence, unlock records, or produce a verdict");
        action(A_BRIEF);
        CHECK(view==V_BRIEF && story_preview()==s,"preview returns to the correct briefing");
        action(A_CASES);
        CHECK(view==V_CASES,"preview returns to the archive");
    }
    action(A_CASE_BASE);
    CHECK(view==V_BRIEF && game.active_case==&tle_after_hours,"case action opens briefing");
    CHECK(content()->suspect_count==3 && !tle_case_suspect(game.active_case,0),
          "victim remains outside the selectable suspect roster");
    CHECK(claim_count()==0 && evidence_count()==1,"opening holds the first statement until the question is asked");
    action(A_ANALYSIS);
    CHECK(view==V_SUSPECTS && game.screen==TLE_INVESTIGATION,"board directs new players to the first interview");
    CHECK(sizeof(nav_names)/sizeof(nav_names[0])==5 &&
          wcscmp(nav_names[1],L"Suspect Interviews")==0 && nav_actions[1]==A_SUSPECTS &&
          wcscmp(nav_names[2],L"Evidence Board")==0 && nav_actions[2]==A_ANALYSIS,
          "sidebar orders interviews before the Evidence Board");
    action(A_INVESTIGATE);
    CHECK(view==V_SUSPECTS && person() && person()->id==1,"investigation starts with Alex's interview");
    CHECK(wcscmp(first_interview_title(),L"Interview Alex")==0 &&
          wcscmp(first_record_action(),L"EXAMINE ENTRY LOG")==0,"After Hours retains its opening labels");
    /* A temporary case fixture proves the UI derives its name from case data. */
    TleCaseInfo alternate=tle_after_hours;
    TleCaseContent alternate_content=*alternate.content;
    TleSuspect alternate_suspects[3];
    memcpy(alternate_suspects,alternate_content.suspects,sizeof(alternate_suspects));
    alternate_suspects[0].name="Felix Ramos";
    alternate_content.suspects=alternate_suspects;alternate.content=&alternate_content;
    game.active_case=&alternate;
    CHECK(wcscmp(first_interview_title(),L"Interview Felix")==0 &&
          wcscmp(first_record_action(),L"EXAMINE FIRST RECORD")==0 &&
          wcscmp(current_objective(),L"Finish the initial interview.")==0,"other guided cases use their own opening labels");
    game.active_case=&tle_after_hours;
    InterviewChoice options[4];
    CHECK(interview_choices(person(),0,options,4)==2 && options[0].action==A_QUESTION_BASE && options[1].action==A_QUESTION_BASE+1,
          "first interview exposes exactly two questions");
    action(A_QUESTION_BASE+3);
    CHECK(claim_count()==0,"later questions cannot be asked during the first lead");
    size_t question_total=0;
    CHECK(interview_progress(person(),&question_total)==0 && question_total==2 && next_unasked_question(person())==0,
          "initial progress starts at zero of two and points to the first question");
    action(A_QUESTION_BASE);
    CHECK(question_answered(0) && claim_count()==1 && claim_at(0)->record.id==101,"asking the first question collects the statement");
    CHECK(interview_progress(person(),&question_total)==1 && question_total==2 && next_unasked_question(person())==1 && !initial_interview_complete(),
          "first answer advances to the second question instead of comparison");
    action(A_QUESTION_BASE);
    CHECK(interview_progress(person(),&question_total)==1,"re-reading the first answer does not complete the interview");
    action(A_COMPARE_ACCOUNT);
    CHECK(view==V_SUSPECTS && !wizard_can_advance(),"comparison cannot skip the second question");
    action(A_ANALYSIS);
    CHECK(view==V_SUSPECTS && person()->id==1,"Evidence Board navigation cannot bypass the initial interview");
    action(A_NEW_LINK);action(A_MANAGE);action(A_ACCUSATION);action(A_MEET_OTHERS);
    CHECK(view==V_SUSPECTS && person()->id==1 && !game.reveal_unlocked,"other navigation cannot bypass the unfinished initial interview");
    action(A_QUESTION_BASE+1);
    CHECK(question_answered(1) && claim_count()==1 && initial_interview_complete(),"second question records context and completes the interview without inventing a statement");
    CHECK(interview_progress(person(),&question_total)==2 && next_unasked_question(person())==-1,"both regular questions are complete");
    action(A_COMPARE_ACCOUNT);
    CHECK(view==V_ANALYSIS && statement_chosen && claim_at((size_t)claim)->record.id==101,"comparison opens with the correct statement even after a context-only answer");
    change_view(V_ARCHIVE);
    CHECK(view==V_ANALYSIS,"legacy archive navigation resolves to the same board");
    action(A_SUSPECT_BASE+1);
    CHECK(person() && person()->id==1,"other interviews wait until the first lead is complete");
    CHECK(link_step==LINK_EVIDENCE && !wizard_next(),"wizard waits for an explicit evidence choice");
    action(A_ACCUSATION);
    CHECK(view==V_ANALYSIS && board_notice[0],"early accusation redirects to the first lead inline");
    request_followup();
    CHECK(!game.reveal_unlocked && view==V_ANALYSIS && board_notice[0],"premature follow-up stays on the board with inline guidance");
    action(A_EVIDENCE_BASE);action(A_WIZARD_NEXT);
    CHECK(link_step==LINK_COMPARE && !wizard_save(),"comparison is the second step; interpretation is still required");
    action(A_WIZARD_BACK);
    CHECK(link_step==LINK_EVIDENCE && evidence_chosen,"Back preserves selected evidence");
    action(A_WIZARD_NEXT);action(A_INVESTIGATE);action(A_ANALYSIS);
    CHECK(link_step==LINK_COMPARE && evidence_chosen && statement_chosen,"sidebar preserves the comparison draft");
    action(A_INTERPRET_BASE+TLE_SUPPORTS);
    CHECK(game.link_count==0,"choosing an interpretation does not save prematurely");
    action(A_SAVE_LINK);action(A_ASK);
    CHECK(view==V_ANALYSIS && intro_review_needed && !game.reveal_unlocked,"first comparison gives a revision path without revealing new records");
    action(A_REVISE_SAVED);
    CHECK(link_step==LINK_COMPARE && !interpretation_chosen && evidence_chosen && statement_chosen,"revision keeps the record and statement but asks for a new interpretation");
    action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_SAVE_LINK);
    CHECK(link_step==LINK_SAVED && last_saved_valid && game.link_count==1,"Save files exactly one finding directly from comparison");
    CHECK(game.links[0].claim_id==101 && game.links[0].evidence_id==201,"visible rows resolve to record IDs");
    action(A_ASK);
    CHECK(view==V_RESPONSE && game.reveal_unlocked,"follow-up uses the evidence evaluator");
    CHECK(claim_count()==2 && evidence_count()==5 && claim_discovered(103),"follow-up collects Alex's later account; other accounts await interviews");
    CHECK(!can_accuse(),"one saved link does not enable final accusation");
    action(A_MEET_OTHERS);
    CHECK(view==V_SUSPECTS && !person(),"first follow-up invites the player to select any suspect");
    action(A_SUSPECT_BASE+2);action(A_QUESTION_BASE+5);
    CHECK(claim_discovered(104) && claim_count()==3,"Jamie has a distinct question and collected account");
    CHECK(next_unasked_question(person())==6,"Jamie's second regular question remains available");
    action(A_QUESTION_BASE+6);
    CHECK(next_unasked_question(person())==-1 && claim_count()==3,"Jamie's context answer completes her regular interview");
    action(A_COMPARE_ACCOUNT);action(A_EVIDENCE_BASE+3);action(A_WIZARD_NEXT);
    CHECK(claim_at((size_t)claim)->record.id==104,"comparison starts with the interview's selected statement");
    action(A_SUSPECTS);action(A_SUSPECT_BASE+1);action(A_QUESTION_BASE+3);
    CHECK(claim_discovered(102) && claim_count()==4 && claim_at((size_t)claim)->record.id==104,"collecting Sam's account preserves a draft despite changing visible indices");
    action(A_QUESTION_BASE+4);
    CHECK(claim_count()==5 && claim_discovered(105),"audit account is collected separately");
    action(A_NEW_LINK);
    action(A_EVIDENCE_BASE+1);action(A_WIZARD_NEXT);
    action(A_CLAIM_BASE+1);action(A_INTERPRET_BASE+TLE_SUPPORTS);action(A_SAVE_LINK);action(A_ASK);
    CHECK(view==V_RESPONSE && dialogue_person_id==2 && active_dialogue,
          "later conversation follows the record rather than grading the interpretation");
    action(A_SUSPECTS);action(A_SUSPECT_BASE+1);
    CHECK(interview_choices(person(),0,options,4)==3 && options[2].action==A_TOPIC_BASE,
          "Sam's saved finding appears after his two questions");
    action(A_TOPIC_BASE);
    CHECK(view==V_RESPONSE && dialogue_person_id==2,"saved finding can be discussed again from interviews");
    action(A_NEW_LINK);action(A_EVIDENCE_BASE+1);action(A_WIZARD_NEXT);
    action(A_CLAIM_BASE+1);action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_SAVE_LINK);action(A_ASK);
    CHECK(view==V_RESPONSE && dialogue_person_id==2 && !dialogue_is_reveal && active_dialogue,
          "Sam terminal link opens Sam's evidence-specific response, not Alex's reveal");
    CHECK(!can_accuse(),"tutorial and one later link do not enable final accusation");
    action(A_ACCUSATION);
    CHECK(view==V_ANALYSIS && strstr(board_notice,"each suspect"),"early accusation gives non-spoiler readiness guidance");
    action(A_NEW_LINK);
    action(A_EVIDENCE_BASE+2);action(A_WIZARD_NEXT);action(A_CLAIM_BASE+2);action(A_INTERPRET_BASE+TLE_SUPPORTS);
    action(A_SAVE_LINK);action(A_ASK);
    CHECK(view==V_RESPONSE && dialogue_person_id==1 && !dialogue_is_reveal && active_dialogue,
          "Alex alibi opens a different follow-up from the introduction");
    CHECK(!can_accuse(),"two later accounts still require exploration of the third");
    action(A_SUSPECTS);action(A_SUSPECT_BASE);
    CHECK(interview_choices(person(),0,options,4)==4 && options[3].action==A_TOPIC_BASE+1,
          "Alex's three questions and saved follow-up remain accessible");
    action(A_NEW_LINK);
    action(A_EVIDENCE_BASE+3);action(A_WIZARD_NEXT);action(A_CLAIM_BASE+3);action(A_INTERPRET_BASE+TLE_SUPPORTS);
    action(A_SAVE_LINK);action(A_ASK);
    CHECK(view==V_RESPONSE && dialogue_person_id==3 && !dialogue_is_reveal && active_dialogue,
          "Jamie alibi opens Jamie's follow-up");
    CHECK(game.link_count==4,"revisiting and interviewing preserve all saved pairs");
    CHECK(can_accuse(),"three later accounts and distinct records enable accusation");
    /* A guided non-tutorial case may use identity evidence as part of exploration. */
    game.active_case=&alternate;
    TleLink saved_later=game.links[1];
    game.links[1].claim_id=105;game.links[1].evidence_id=205;
    CHECK(can_accuse(),"other guided cases count identity findings under their actual speaker");
    game.links[1].evidence_id=game.links[2].evidence_id;
    CHECK(!can_accuse(),"other guided cases also require distinct expanded records");
    game.links[1]=saved_later;game.active_case=&tle_after_hours;
    TleLink original=game.links[3];
    game.links[3].evidence_id=game.links[2].evidence_id;
    CHECK(!can_accuse(),"repeated record cannot fulfill exploration threshold");
    game.links[3]=original;
    game.links[3].interpretation=TLE_CONTRADICTS;
    CHECK(can_accuse(),"readiness does not grade theories or disclose the answer");
    game.links[3]=original;
    CHECK(wcscmp(outcome_heading(TLE_CORRECT_WEAK),outcome_heading(TLE_INCORRECT_SUSPECT))==0 &&
          wcscmp(outcome_heading(TLE_CORRECT_STRONG),outcome_heading(TLE_CORRECT_WEAK))!=0,
          "both unsuccessful outcomes have the same public title");
    action(A_ACCUSATION);
    CHECK(!person(),"accusation does not preselect the last interviewee");
    action(A_LINK_BASE+1);action(A_LINK_BASE+2);action(A_LINK_BASE+3);
    action(A_SUSPECT_BASE);action(A_REPORT);
    CHECK(view==V_ENDING && game.report.outcome==TLE_INCORRECT_SUSPECT && !(completed_cases&1u),
          "wrong accusation leaves the case open");
    CHECK(!closed_subject() && resolved_count()==0,"wrong verdict exposes no final determination or resolved progress");
    action(A_ENDING_NEXT);action(A_ENDING_REPLAY);
    CHECK(!accepted_ending() && ending_step==0,"unsuccessful accusation cannot access closing story");
    action(A_RETRY);
    CHECK(view==V_ANALYSIS && game.link_count==4,"retry preserves all evidence links");
    action(A_ACCUSATION);action(A_SUSPECT_BASE+1);action(A_LINK_BASE+1);action(A_LINK_BASE+2);action(A_REPORT);
    CHECK(view==V_ENDING && game.report.outcome==TLE_CORRECT_WEAK && !(completed_cases&1u),
          "weak argument leads to an open case");
    CHECK(!closed_subject() && resolved_count()==0,"weak verdict exposes no final determination or resolved progress");
    action(A_RETRY);action(A_ACCUSATION);action(A_SUSPECT_BASE+1);action(A_LINK_BASE+1);action(A_LINK_BASE+2);action(A_LINK_BASE+3);action(A_REPORT);
    CHECK(view==V_ENDING && game.report_ready,"submit action opens the narrative ending");
    CHECK(game.report.outcome==TLE_CORRECT_STRONG && (completed_cases&1u),"strong result closes the case");
    CHECK(closed_subject() && closed_subject()->id==2 && resolved_count()==1,"closed case reveals accepted suspect and updates progress");
    CHECK(accepted_ending() && ending_step==0 && !ending_is_closed(),"accepted case starts with reconstruction, not the closing stamp");
    action(A_ENDING_BACK);CHECK(ending_step==0,"reconstruction back stops at the first finding");
    action(A_ENDING_NEXT);action(A_OPEN_REPORT);action(A_ENDING);
    CHECK(ending_step==1 && view==V_ENDING,"optional report preserves reconstruction progress");
    action(A_ENDING_BACK);CHECK(ending_step==0,"reconstruction supports review of the previous finding");
    action(A_ENDING_NEXT);action(A_ENDING_NEXT);action(A_ENDING_NEXT);
    CHECK(ending_step==accepted_ending()->beat_count && !ending_is_closed(),"final response follows all reconstruction findings");
    action(A_ENDING_NEXT);CHECK(ending_is_closed(),"closing the file reaches the stamped dossier");
    size_t final_step=ending_step;action(A_ENDING_NEXT);
    CHECK(ending_step==final_step,"continuing cannot run past the ending");
    action(A_ENDING_REPLAY);CHECK(ending_step==0 && !ending_is_closed(),"explicit review replays reconstruction without another accusation");
    for(size_t i=0;i<=accepted_ending()->beat_count;i++)action(A_ENDING_NEXT);
    action(A_OPEN_REPORT);CHECK(view==V_REPORT && stamp_progress==100,"optional report stops stamp animation");
    action(A_ENDING);CHECK(view==V_ENDING && stamp_progress==100,"report returns to settled conclusion without replaying stamp");
    action(A_CASES);CHECK(view==V_CASES && (completed_cases&1u),"archive retains case closure in this session");
    action(A_ANALYSIS);action(A_OPEN_REPORT);
    CHECK(view==V_REPORT && game.report.selected_count==3,"report navigation opens existing snapshot");
    /* Revise a link using visible indices; the previous export must be invalidated. */
    action(A_NEW_LINK);action(A_EVIDENCE_BASE+3);action(A_WIZARD_NEXT);action(A_CLAIM_BASE+3);action(A_INTERPRET_BASE+TLE_CONTRADICTS);
    CHECK(store_link() && !game.report_ready,"UI revision invalidates old report");
    for(size_t i=0;i<TLE_MAX_LINKS;i++)selected[i]=0;
    action(A_LINK_BASE+1);action(A_REMOVE);
    CHECK(game.link_count==3 && game.links[1].claim_id==103,"removal compacts records and selection state");
    action(A_NEW_LINK);
    action(A_EVIDENCE_BASE+4);action(A_WIZARD_NEXT);action(A_CLAIM_BASE+4);action(A_INTERPRET_BASE+TLE_CONTRADICTS);
    action(A_SAVE_LINK);action(A_ASK);
    CHECK(view==V_RESPONSE && dialogue_person_id==2 && active_dialogue &&
          strstr(active_dialogue->question,"audit notice"),"identity record routes to Sam, not the subject ID");
    action(A_NEW_LINK);
    action(A_EVIDENCE_BASE);action(A_WIZARD_NEXT);action(A_CLAIM_BASE+4);action(A_INTERPRET_BASE+TLE_INSUFFICIENT);
    action(A_SAVE_LINK);action(A_ASK);
    CHECK(view==V_SUSPECTS && !dialogue_is_reveal && person() && person()->id==2,"unrelated pair returns to the relevant account without grading the link");
    uint64_t previous_session=session_id;
    action(A_CASE_BASE);
    CHECK(game.link_count==0 && !game.reveal_unlocked && session_id==previous_session+1,"new case resets links and starts timer session");
    CHECK(started_ms==0,"case briefing does not start the investigation clock");
    int any=0;for(size_t i=0;i<TLE_MAX_LINKS;i++)any|=selected[i];
    CHECK(!any && evidence==0 && claim==0,"new case resets UI selections");
    CHECK(claim_count()==0 && answered_questions==0,"new case clears interview discoveries");
    action(A_INVESTIGATE);action(A_QUESTION_BASE+1);
    CHECK(!initial_interview_complete() && next_unasked_question(person())==0 && claim_count()==0,"context-first order still requires the initial account");
    action(A_QUESTION_BASE);action(A_ANALYSIS);
    CHECK(view==V_ANALYSIS && statement_chosen && claim_at((size_t)claim)->record.id==101,"sidebar selects the initial account after both questions");
    action(A_EVIDENCE_BASE);action(A_WIZARD_NEXT);
    action(A_CLAIM_BASE);action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_SAVE_LINK);
    action(A_MANAGE);action(A_LINK_BASE);action(A_EDIT_LINK);
    CHECK(view==V_ANALYSIS && link_step==LINK_COMPARE && wizard_ready(),"Edit restores a saved finding into comparison");
    TleLink before_edit=game.links[0];
    action(A_INTERPRET_BASE+TLE_SUPPORTS);action(A_WIZARD_BACK);
    CHECK(view==V_LINKS && !editing_from_findings && game.links[0].interpretation==before_edit.interpretation,
          "Back from Edit returns to My Findings and discards unsaved changes");
    action(A_EDIT_LINK);escape_back();
    CHECK(view==V_LINKS && !editing_from_findings,"Escape from Edit returns to My Findings");
    action(A_EDIT_LINK);action(A_SAVE_LINK);
    CHECK(view==V_LINKS && !editing_from_findings,"Save Changes returns to My Findings");
    CHECK(game.link_count==1,"editing an existing pair does not duplicate it");
    action(A_NEW_LINK);
    CHECK(link_step==LINK_EVIDENCE && !evidence_chosen && !statement_chosen && !interpretation_chosen,
          "Create Another Link clears the draft");
    CHECK(game.link_count==1 && !wizard_save(),"new unsaved draft does not alter stored links");
    action(A_MANAGE);action(A_REMOVE);
    CHECK(game.link_count==0 && !last_saved_valid,"removal cannot leave a stale saved-link confirmation");
    /* After the tutorial, comparing early remains possible, and the next
       regular question must remain available when the player returns. */
    action(A_CASE_BASE);action(A_INVESTIGATE);action(A_QUESTION_BASE);action(A_QUESTION_BASE+1);action(A_COMPARE_ACCOUNT);
    action(A_EVIDENCE_BASE);action(A_WIZARD_NEXT);action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_SAVE_LINK);action(A_ASK);action(A_MEET_OTHERS);
    action(A_SUSPECT_BASE+2);action(A_QUESTION_BASE+5);action(A_COMPARE_ACCOUNT);
    CHECK(view==V_ANALYSIS && next_unasked_question(person())==6,"later interviews may compare before the second regular question");
    action(A_EVIDENCE_BASE+3);action(A_WIZARD_NEXT);action(A_INTERPRET_BASE+TLE_SUPPORTS);action(A_SAVE_LINK);action(A_ASK);
    CHECK(view==V_RESPONSE && dialogue_person_id==3 && next_unasked_question(person())==6,"evidence follow-up does not mark an unanswered regular question complete");
    action(A_SUSPECTS);
    CHECK(view==V_SUSPECTS && person()->id==3 && next_unasked_question(person())==6,"returning from a follow-up resumes the same interview");
    action(A_QUESTION_BASE+6);
    CHECK(next_unasked_question(person())==-1 && claim_count()==3,"resumed context question completes Jamie's interview without an extra statement");
    action(A_NEW_LINK);action(A_EVIDENCE_BASE);action(A_WIZARD_NEXT);action(A_CLAIM_BASE);action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_SAVE_LINK);
    action(A_MANAGE);for(size_t i=0;i<TLE_MAX_LINKS;i++)selected[i]=0;
#ifndef TLE_HOST_UI_ADAPTER
    /* Rebuilding the hit list must not move focus when toolbar actions enable. */
    HDC screen=GetDC(hwnd),layout_dc=CreateCompatibleDC(screen);
    HBITMAP layout_bitmap=CreateCompatibleBitmap(screen,W,H);
    if(!layout_dc || !layout_bitmap){
        CHECK(0,"layout test creates an off-screen drawing surface");
    }else{
        HGDIOBJ previous_bitmap=SelectObject(layout_dc,layout_bitmap);
        dc=layout_dc;view=V_LINKS;keyboard_focus=-1;
        /* Exercise real GDI caption measurements at all supported display sizes. */
        const struct {const wchar_t *label;int w,h,size;} captions[]={
            {L"VIEW TEXT",166,36,15},{L"VIEW PROP",166,36,15},
            {L"Notebook",106,34,15},{L"HINT",47,30,11},
            {L"Up",40,42,15},{L"Dn",40,42,15},{L"Felix",102,48,14},
            {L"OPEN CASE FILE",169,46,15},{L"START INVESTIGATION",244,51,15},
            {L"COMPARE STATEMENT",330,48,15},{L"FOLLOW UP WITH ENZO",409,52,15},
            {L"CONTINUE INVESTIGATION",294,52,15},{L"REMOVE SELECTED",202,48,15},
            {L"SUBMIT ACCUSATION",246,48,15},
            {L"HEAR THE FINAL RESPONSE",316,52,15},
            {L"REVIEW THE RECONSTRUCTION",373,52,15},
            {L"CLOSE THE CASE FILE",316,52,15}
        };
        int prior_display=display_size,all_fit=1,compact_fit=1;
        for(int size=14;size<=22;size++){
            display_size=size;
            for(size_t i=0;i<sizeof(captions)/sizeof(captions[0]);i++){
                ButtonCaption c=button_caption_layout(captions[i].label,captions[i].w,captions[i].h,captions[i].size,1);
                if(!c.fits || c.height>captions[i].h-8 || c.flags&DT_END_ELLIPSIS)all_fit=0;
                if(captions[i].w<=120 && c.padding>=15)compact_fit=0;
            }
        }
        display_size=prior_display;
        CHECK(all_fit,"action captions fit at all supported display sizes without ellipses");
        CHECK(compact_fit,"compact actions retain usable label width");
        int endings_fit=1;
        for(int size=14;size<=22;size++){
            display_size=size;
            for(size_t c=0;c<tle_case_count();c++){
                const TleCaseEnding *e=tle_case_at(c)->content->ending;
                const char *fields[10];int widths[10],heights[10],preferred[10];size_t count=0;
                for(size_t b=0;b<e->beat_count;b++){
                    fields[count]=e->beats[b].text;widths[count]=939;heights[count]=174;preferred[count++]=21;
                }
                fields[count]=e->question;widths[count]=754;heights[count]=88;preferred[count++]=18;
                fields[count]=e->response;widths[count]=754;heights[count]=128;preferred[count++]=19;
                fields[count]=e->resolution;widths[count]=477;heights[count]=145;preferred[count++]=16;
                for(size_t j=0;j<count;j++){
                    const wchar_t *value=wide(fields[j]);
                    int text_size=ending_text_size(value,widths[j],heights[j],preferred[j]);
                    HGDIOBJ old=SelectObject(dc,font(text_size,0,0));RECT measured={0,0,widths[j],0};
                    DrawTextW(dc,value,-1,&measured,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT);
                    SelectObject(dc,old);if(measured.bottom>heights[j])endings_fit=0;
                }
            }
        }
        display_size=prior_display;
        CHECK(endings_fit,"all three ending scenes fit their text panels at every display size");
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
        action(A_CASE_BASE);action(A_INVESTIGATE);draw();
        int first_cta=0,board_hit=0,hint_inline=0;
        for(int i=0;i<hit_count;i++){
            if(hits[i].action==A_HINT)hint_inline=hits[i].bounds.top==478 && hits[i].bounds.left==190;
            if(hits[i].action==A_QUESTION_BASE && hits[i].bounds.top>=803)first_cta=1;
            if(hits[i].action==A_ANALYSIS || hits[i].action==A_COMPARE_ACCOUNT)board_hit=1;
        }
        CHECK(first_cta && !board_hit,"initial layout offers first question and locks comparison");
        CHECK(hint_inline,"journal hint shares the heading row");
        action(A_QUESTION_BASE);draw();
        int next_cta=0;board_hit=0;
        for(int i=0;i<hit_count;i++){
            if(hits[i].action==A_QUESTION_BASE+1 && hits[i].bounds.top>=803)next_cta=1;
            if(hits[i].action==A_ANALYSIS || hits[i].action==A_COMPARE_ACCOUNT)board_hit=1;
        }
        CHECK(next_cta && !board_hit,"after first answer the visible primary action asks question two");
        action(A_QUESTION_BASE+1);draw();
        int compare_cta=0;
        for(int i=0;i<hit_count;i++)if(hits[i].action==A_COMPARE_ACCOUNT && hits[i].bounds.top>=803)compare_cta=1;
        CHECK(compare_cta,"after both answers the primary action opens the comparison");
        for(size_t i=1;i<=2;i++){
            const TleCaseInfo *info=tle_case_at(i);
            if(!info || info->content)continue;
            action(A_CASE_BASE+(int)i);draw();
            int preview_cta=0;
            for(int j=0;j<hit_count;j++)if(hits[j].action==A_INVESTIGATE)preview_cta=1;
            CHECK(preview_cta,"story briefing offers an interview preview action");
            action(A_INVESTIGATE);draw();
            int switches=0,questions=0,analysis_hit=0;
            for(int j=0;j<hit_count;j++){
                int a=hits[j].action;
                if(a>=A_STORY_PERSON_BASE && a<A_STORY_PERSON_BASE+3)switches++;
                if(a>=A_STORY_QUESTION_BASE && a<A_STORY_QUESTION_BASE+TLE_MAX_INTERVIEW_QUESTIONS)questions++;
                if(a==A_ANALYSIS || a==A_ACCUSATION || a==A_REPORT || a==A_SAVE_LINK)analysis_hit=1;
            }
            CHECK(switches==3 && questions>0 && !analysis_hit,
                  "preview layout exposes dialogue controls but no analysis or verdict actions");
        }
        TleGame before_hint=game;enum View before_hint_view=view;
        action(A_HINT);draw();
        CHECK(hint_open && hit_count==2 && hits[0].action==A_HINT_X && hits[1].action==A_HINT_CLOSE,
              "Hint modal exposes only close and Got it controls");
        action(A_ANALYSIS);
        CHECK(view==before_hint_view && memcmp(&before_hint,&game,sizeof(game))==0,
              "Hint modal blocks underlying navigation and preserves investigation state");
        action(A_HINT_X);
        CHECK(!hint_open && view==before_hint_view,"Hint close icon returns to the same investigation screen");
        action(A_HINT);draw();escape_back();
        CHECK(!hint_open && view==before_hint_view,"Escape dismisses Hint without leaving the current screen");
#if TLE_FEATURE_DISPLAY
        TleGame before_display=game;enum View display_view=view;
        int old_size=display_size,old_contrast=high_contrast;
        action(A_DISPLAY);action(A_DISPLAY_LARGE);action(A_DISPLAY_CONTRAST);draw();
        CHECK(display_open && hit_count==9,"Display opens inside the game with only modal controls");
        CHECK(display_size==old_size && high_contrast==old_contrast,"Display preview leaves the game theme unchanged");
        action(A_ANALYSIS);
        CHECK(view==display_view && memcmp(&before_display,&game,sizeof(game))==0,"Display blocks background navigation without changing progress");
        action(A_DISPLAY_CANCEL);
        CHECK(!display_open && display_size==old_size && high_contrast==old_contrast,"Display Cancel discards the draft");
        action(A_DISPLAY);action(A_DISPLAY_SIZE);draw();
        CHECK(display_dropdown && hit_count==18,"Display pixel dropdown exposes all nine exact sizes");
        escape_back();
        CHECK(display_open && !display_dropdown,"first Escape closes only the pixel dropdown");
        action(A_DISPLAY_PIXEL_BASE+6);action(A_DISPLAY_APPLY);
        CHECK(!display_open && display_size==20,"Display Apply commits the selected exact pixel size");
        action(A_DISPLAY);action(A_DISPLAY_DEFAULTS);action(A_DISPLAY_APPLY);
        CHECK(display_size==18 && !high_contrast,"Display Restore Defaults requires Apply");
        action(A_DISPLAY);draw();escape_back();
        CHECK(!display_open && view==display_view,"Escape closes Display and preserves the current screen");
#endif
        SelectObject(layout_dc,previous_bitmap);
    }
    if(layout_bitmap)DeleteObject(layout_bitmap);
    if(layout_dc)DeleteDC(layout_dc);
    ReleaseDC(hwnd,screen);
#endif
    check_final_bow();
    check_midnight();
    CHECK(resolved_count()==3,"archive progress records three resolved cases in this session");
    DestroyWindow(hwnd);
    printf("%d failure(s). UI-action integration; visual checks are separate.\n",failures);
    return failures?1:0;
}
