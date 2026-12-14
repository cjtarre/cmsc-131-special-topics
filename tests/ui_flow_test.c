/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
/* Windows integration check of the Figma shell's actions and numeric selections.
   Include the actual shell so this checks its adapters, not a duplicate model. */
/* Define WinMain for later compilation; uses of the name expand to the value/body below. */
#define WinMain tle_shell_WinMain
#include "../src/ui/main.c"                             /* Import ../src/ui/main.c needed by this file. */
/* Remove this temporary macro replacement before later code is compiled. */
#undef WinMain
#include <string.h>                                     /* Import string.h needed by this file. */

/* Declare or initialize the local/shared value used by the following operations. */
static int failures;

/* Test assertion helper: print PASS/FAIL and count failures without changing production rules. */
#define CHECK(condition,label) do { \
    if (!(condition)) { printf("FAIL %s\n",label);++failures; } \
    else { printf("PASS %s\n",label); } \
} while (0)
/* Select records through the same paged wizard actions used by the player. */

/* case_save_finding()
 * Drive the UI selection/review/save actions for one test finding instead of bypassing the wizard.
 */
/* Function signature: the types show what enters and what this function returns. */
static int case_save_finding(int32_t claim_id,int32_t evidence_id,int result)
{                                                       /* Open this block. */
    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_NEW_LINK);

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t e=0,c=0;

    /* Repeat while the condition holds; read the exit condition before following the body. */
    while(e<evidence_count() && evidence_at(e)->record.id!=evidence_id)e++;

    /* Repeat while the condition holds; read the exit condition before following the body. */
    while(c<claim_count() && claim_at(c)->record.id!=claim_id)c++;

    /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
    if(e==evidence_count() || c==claim_count())return 0;

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t page=evidence_page;page<e/4;page++)action(A_ENEXT);

    /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
    if(evidence_page!=e/4)return 0;

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_BASE+(int)e);action(A_WIZARD_NEXT);

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t page=claim_page;page<c/4;page++)action(A_CNEXT);

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if(claim_page!=c/4)return 0;

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_CLAIM_BASE+(int)c);action(A_INTERPRET_BASE+result);action(A_SAVE_LINK);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return link_step==LINK_SAVED && last_saved_valid &&

           /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
           last_saved_link.claim_id==claim_id && last_saved_link.evidence_id==evidence_id &&

           /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
           last_saved_link.interpretation==result;
}                                                       /* End case_save_finding(). */

/* check_final_bow()
 * Exercise check final bow and record whether the expected behavior holds.
 */
/* Function signature: the types show what enters and what this function returns. */
static void check_final_bow(void)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    char error[200],report[16384];

    /* Verify: Final Bow validates as a complete case. */
    puts("\nGAME UI / Final Bow investigation");
    CHECK(tle_case_validate(&tle_final_bow,error,sizeof(error))==TLE_CASE_READY,"Final Bow validates as a complete case");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_CASE_BASE+1);action(A_INVESTIGATE);

    /* Verify: Final Bow begins with Felix and one record. */
    CHECK(view==V_SUSPECTS && person() && person()->id==1 && evidence_count()==1,"Final Bow begins with Felix and one record");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE);action(A_QUESTION_BASE+1);

    /* Verify: Final Bow collects the opening interview. */
    CHECK(initial_interview_complete() && claim_discovered(301),"Final Bow collects the opening interview");

    /* Verify: Final Bow files its opening contradiction. */
    CHECK(case_save_finding(301,401,TLE_CONTRADICTS),"Final Bow files its opening contradiction");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ASK);

    /* Verify: Final Bow unlocks Felix's revised alibi and six records. */
    CHECK(game.reveal_unlocked && view==V_RESPONSE && claim_discovered(302) && evidence_count()==6,
          "Final Bow unlocks Felix's revised alibi and six records");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_MEET_OTHERS);action(A_SUSPECT_BASE);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE+3);action(A_QUESTION_BASE+4);

    /* Verify: Final Bow collects cue and voucher accounts from Felix. */
    CHECK(claim_discovered(305) && claim_discovered(306),"Final Bow collects cue and voucher accounts from Felix");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SUSPECT_BASE+1);action(A_QUESTION_BASE+5);action(A_QUESTION_BASE+6);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SUSPECT_BASE+2);action(A_QUESTION_BASE+7);action(A_QUESTION_BASE+8);

    /* Verify: Final Bow collects both other alibis. */
    CHECK(claim_count()==6 && claim_discovered(303) && claim_discovered(304),"Final Bow collects both other alibis");

    /* Verify: Final Bow files an incomplete booth sighting. */
    CHECK(case_save_finding(302,402,TLE_INSUFFICIENT),"Final Bow files an incomplete booth sighting");

    /* Verify: Final Bow separates cue mode from personal presence. */
    CHECK(case_save_finding(302,405,TLE_INSUFFICIENT),"Final Bow separates cue mode from personal presence");

    /* Verify: Final Bow files the automatic cue contradiction. */
    CHECK(case_save_finding(305,405,TLE_CONTRADICTS),"Final Bow files the automatic cue contradiction");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ASK);

    /* Verify: Final Bow cue follow-up returns to Felix rather than the system subject ID. */
    CHECK(view==V_RESPONSE && active_dialogue && dialogue_person_id==1 && !dialogue_is_reveal,
          "Final Bow cue follow-up returns to Felix rather than the system subject ID");

    /* Verify: Final Bow files the disputed voucher. */
    CHECK(case_save_finding(306,406,TLE_CONTRADICTS),"Final Bow files the disputed voucher");

    /* Verify: Final Bow files Nico's full alibi. */
    CHECK(case_save_finding(303,403,TLE_SUPPORTS),"Final Bow files Nico's full alibi");

    /* Verify: Final Bow still requires Bea's account to be tested. */
    CHECK(!can_accuse(),"Final Bow still requires Bea's account to be tested");

    /* Verify: Final Bow unlocks accusation after testing three speakers. */
    CHECK(case_save_finding(304,404,TLE_SUPPORTS) && can_accuse(),"Final Bow unlocks accusation after testing three speakers");
    /* Saved indices: opening 0, booth 1, cue versus booth 2, cue mode 3, voucher 4, Nico 5, Bea 6. */
    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ACCUSATION);action(A_SUSPECT_BASE+1);action(A_LINK_BASE+3);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_LNEXT);action(A_LINK_BASE+5);action(A_LINK_BASE+6);action(A_REPORT);

    /* Verify: Final Bow wrong suspect cannot access the ending. */
    puts("\nGAME UI / Final Bow verdicts and ending");
    CHECK(game.report.outcome==TLE_INCORRECT_SUSPECT && !accepted_ending(),"Final Bow wrong suspect cannot access the ending");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_NEXT);

    /* Verify: Final Bow cannot advance an unsuccessful outcome. */
    CHECK(!accepted_ending() && !(completed_cases&2u),"Final Bow cannot advance an unsuccessful outcome");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_RETRY);action(A_ACCUSATION);action(A_SUSPECT_BASE);action(A_LINK_BASE+1);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_LNEXT);action(A_LINK_BASE+5);action(A_LINK_BASE+6);action(A_REPORT);

    /* Verify: Final Bow two full alibis and a booth sighting remain incomplete. */
    CHECK(game.report.outcome==TLE_CORRECT_WEAK && !accepted_ending(),"Final Bow two full alibis and a booth sighting remain incomplete");

    /* Verify: Final Bow open report withholds the final response. */
    CHECK(tle_report_format(&game.report,report,sizeof(report))>0 && !strstr(report,content()->ending->response),
          "Final Bow open report withholds the final response");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_RETRY);action(A_ACCUSATION);action(A_SUSPECT_BASE);action(A_LINK_BASE+3);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_LNEXT);action(A_LINK_BASE+5);action(A_LINK_BASE+6);action(A_REPORT);

    /* Verify: Final Bow strong argument starts its own reconstruction. */
    CHECK(game.report.outcome==TLE_CORRECT_STRONG && accepted_ending()==content()->ending && ending_step==0,
          "Final Bow strong argument starts its own reconstruction");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_NEXT);action(A_OPEN_REPORT);action(A_ENDING);

    /* Verify: Final Bow report viewing preserves reconstruction progress. */
    CHECK(ending_step==1,"Final Bow report viewing preserves reconstruction progress");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_BACK);CHECK(ending_step==0,"Final Bow can revisit a reconstruction finding");

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<content()->ending->beat_count;i++)action(A_ENDING_NEXT);

    /* Verify: Final Bow presents Felix's final response before closure. */
    CHECK(!ending_is_closed() && ending_step==3,"Final Bow presents Felix's final response before closure");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_NEXT);

    /* Verify: Final Bow reaches the stamped dossier. */
    CHECK(ending_is_closed() && (completed_cases&2u),"Final Bow reaches the stamped dossier");

    /* Verify: Final Bow report exports after closure. */
    CHECK(tle_report_save(&game,"build/test-final-bow-report.txt",error,sizeof(error)),"Final Bow report exports after closure");
    remove("build/test-final-bow-report.txt");          /* Remove the temporary file. */

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_CASES);CHECK(view==V_CASES,"Final Bow returns to the archive without requiring an export");
}                                                       /* End check_final_bow(). */


/* check_midnight()
 * Exercise check midnight and record whether the expected behavior holds.
 */
/* Function signature: the types show what enters and what this function returns. */
static void check_midnight(void)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    char report[8192],error[200];

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseInfo *info=&tle_midnight_exhibit;

    /* Verify: Midnight Exhibit has valid production data. */
    puts("\nGAME UI / Midnight Exhibit investigation");
    CHECK(tle_case_validate(info,error,sizeof(error))==TLE_CASE_READY,"Midnight Exhibit has valid production data");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_CASE_BASE+2);

    /* Verify: Midnight Exhibit opens the playable briefing. */
    CHECK(view==V_BRIEF && game.active_case==info && !story_preview(),"Midnight Exhibit opens the playable briefing");

    /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
    if(game.active_case!=info || !content())return;

    /* Verify: Midnight victim is not selectable. */
    CHECK(!tle_case_suspect(info,0) && content()->suspect_count==3,"Midnight victim is not selectable");

    /* Verify: Midnight begins with only the first record. */
    CHECK(claim_count()==0 && evidence_count()==1 && !can_accuse(),"Midnight begins with only the first record");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_INVESTIGATE);

    /* Verify: Midnight starts with Mira. */
    CHECK(person() && person()->id==1 && wcscmp(first_interview_title(),L"Interview Mira")==0,"Midnight starts with Mira");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE);action(A_ANALYSIS);

    /* Verify: Midnight requires both opening questions. */
    CHECK(view==V_SUSPECTS && !initial_interview_complete(),"Midnight requires both opening questions");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE+1);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_NEW_LINK);action(A_EVIDENCE_BASE);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_VIEW);

    /* Verify: switching to evidence text preserves the selected record and findings. */
    CHECK(evidence_text_mode && evidence_chosen && evidence_at((size_t)evidence)->record.id==601 && !game.link_count,
          "switching to evidence text preserves the selected record and findings");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_WIZARD_NEXT);

    /* Verify: text preference persists into comparison. */
    CHECK(evidence_text_mode && link_step==LINK_COMPARE,"text preference persists into comparison");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_VIEW);

    /* Verify: visual preference can be restored without changing wizard step. */
    CHECK(!evidence_text_mode && link_step==LINK_COMPARE,"visual preference can be restored without changing wizard step");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_VIEW);action(A_NEW_LINK);

    /* Verify: new finding resets to visual evidence mode. */
    CHECK(!evidence_text_mode && !evidence_chosen,"new finding resets to visual evidence mode");

    /* Verify: Midnight stores an initial incorrect theory. */
    CHECK(case_save_finding(501,601,TLE_SUPPORTS),"Midnight stores an initial incorrect theory");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ASK);

    /* Verify: Midnight rejects incorrect opening interpretation. */
    CHECK(!game.reveal_unlocked && intro_review_needed,"Midnight rejects incorrect opening interpretation");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_REVISE_SAVED);action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_SAVE_LINK);action(A_ASK);

    /* Verify: Midnight reveal unlocks ten records and Mira's later account. */
    CHECK(view==V_RESPONSE && game.reveal_unlocked && claim_discovered(503) && evidence_count()==10 && game.link_count==1,
          "Midnight reveal unlocks ten records and Mira's later account");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_MEET_OTHERS);action(A_SUSPECT_BASE+1);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE+3);action(A_QUESTION_BASE+4);action(A_QUESTION_BASE+5);

    /* Verify: Midnight collects Enzo's three claims. */
    CHECK(claim_discovered(502) && claim_discovered(505) && claim_discovered(506),"Midnight collects Enzo's three claims");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SUSPECT_BASE+2);action(A_QUESTION_BASE+6);action(A_QUESTION_BASE+7);

    /* Verify: Midnight collects Lia's account and context. */
    CHECK(claim_count()==6 && claim_discovered(504),"Midnight collects Lia's account and context");

    /* Verify: Midnight early entry can be filed as inconclusive. */
    CHECK(case_save_finding(502,602,TLE_INSUFFICIENT),"Midnight early entry can be filed as inconclusive");

    /* Declare or initialize the local/shared value used by the following operations. */
    TleEvaluatedLink evaluated;

    /* Verify: Midnight evaluator does not treat an earlier entry as proof of later absence. */
    CHECK(tle_game_evaluate_link(&game,last_saved_link,&evaluated)==TLE_ACTION_OK && evaluated.computed==TLE_INSUFFICIENT,
          "Midnight evaluator does not treat an earlier entry as proof of later absence");

    /* Verify: Midnight raw credential scan cannot establish personal entry. */
    CHECK(tle_game_evaluate_link(&game,(TleLink){502,608,TLE_INSUFFICIENT},&evaluated)==TLE_ACTION_OK && evaluated.computed==TLE_INSUFFICIENT,
          "Midnight raw credential scan cannot establish personal entry");

    /* Verify: Midnight partial archive recording cannot establish full alibi. */
    CHECK(tle_game_evaluate_link(&game,(TleLink){503,609,TLE_INSUFFICIENT},&evaluated)==TLE_ACTION_OK && evaluated.computed==TLE_INSUFFICIENT,
          "Midnight partial archive recording cannot establish full alibi");

    /* Verify: Midnight key receipt cannot establish full alibi. */
    CHECK(tle_game_evaluate_link(&game,(TleLink){504,610,TLE_INSUFFICIENT},&evaluated)==TLE_ACTION_OK && evaluated.computed==TLE_INSUFFICIENT,
          "Midnight key receipt cannot establish full alibi");

    /* Verify: Midnight later entry contradicts the denial. */
    CHECK(case_save_finding(502,607,TLE_CONTRADICTS),"Midnight later entry contradicts the denial");

    /* Verify: Midnight timed entry evaluates correctly. */
    CHECK(tle_game_evaluate_link(&game,last_saved_link,&evaluated)==TLE_ACTION_OK && evaluated.interpretation_correct==1,
          "Midnight timed entry evaluates correctly");

    /* Verify: Midnight revision signature supports approval, not guilt. */
    CHECK(case_save_finding(506,606,TLE_SUPPORTS),"Midnight revision signature supports approval, not guilt");

    /* Verify: Midnight revision identity evaluates correctly. */
    CHECK(tle_game_evaluate_link(&game,last_saved_link,&evaluated)==TLE_ACTION_OK && evaluated.interpretation_correct==1,
          "Midnight revision identity evaluates correctly");

    /* Verify: Midnight a signature about another subject cannot establish credential identity. */
    CHECK(tle_game_evaluate_link(&game,(TleLink){505,606,TLE_INSUFFICIENT},&evaluated)==TLE_ACTION_OK && evaluated.computed==TLE_INSUFFICIENT,
          "Midnight a signature about another subject cannot establish credential identity");

    /* Verify: Midnight files the credential ownership confirmation. */
    CHECK(case_save_finding(505,605,TLE_SUPPORTS),"Midnight files the credential ownership confirmation");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ASK);

    /* Verify: Midnight credential follow-up routes to Enzo, not credential subject ID. */
    CHECK(view==V_RESPONSE && dialogue_person_id==2 && active_dialogue && strstr(active_dialogue->question,"V-017"),
          "Midnight credential follow-up routes to Enzo, not credential subject ID");

    /* Verify: Midnight multiple findings about Enzo alone do not enable accusation. */
    CHECK(!can_accuse(),"Midnight multiple findings about Enzo alone do not enable accusation");

    /* Verify: Midnight files Mira's continuous alibi. */
    CHECK(case_save_finding(503,603,TLE_SUPPORTS),"Midnight files Mira's continuous alibi");

    /* Verify: Midnight still requires Lia's account. */
    CHECK(!can_accuse(),"Midnight still requires Lia's account");

    /* Verify: Midnight three distinct speakers and records unlock accusation. */
    CHECK(case_save_finding(504,604,TLE_SUPPORTS) && can_accuse(),"Midnight three distinct speakers and records unlock accusation");
    /* Saved indices: opening 0, early entry 1, late entry 2, revision 3, credential 4, Mira 5, Lia 6. */
    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ACCUSATION);action(A_SUSPECT_BASE);action(A_LNEXT);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_LINK_BASE+4);action(A_LINK_BASE+5);action(A_LINK_BASE+6);action(A_REPORT);

    /* Verify: Midnight incorrect accusation stays open without revealing culprit. */
    puts("\nGAME UI / Midnight Exhibit verdicts and ending");
    CHECK(view==V_ENDING && game.report_ready && game.report.outcome==TLE_INCORRECT_SUSPECT && !(completed_cases&4u) && !closed_subject(),
          "Midnight incorrect accusation stays open without revealing culprit");

    /* Verify: Midnight wrong report withholds solution. */
    CHECK(tle_report_format(&game.report,report,sizeof(report))>0 && !strstr(report,content()->solution),"Midnight wrong report withholds solution");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_RETRY);action(A_ACCUSATION);action(A_SUSPECT_BASE+1);action(A_LNEXT);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_LINK_BASE+4);action(A_LINK_BASE+5);action(A_REPORT);

    /* Verify: Midnight incomplete argument stays open. */
    CHECK(view==V_ENDING && game.report.outcome==TLE_CORRECT_WEAK && !(completed_cases&4u) && !closed_subject(),"Midnight incomplete argument stays open");

    /* Verify: Midnight weak report withholds solution. */
    CHECK(tle_report_format(&game.report,report,sizeof(report))>0 && !strstr(report,content()->solution),"Midnight weak report withholds solution");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_RETRY);action(A_ACCUSATION);action(A_SUSPECT_BASE+1);action(A_LNEXT);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_LINK_BASE+4);action(A_LINK_BASE+5);action(A_LINK_BASE+6);action(A_REPORT);

    /* Verify: Midnight credential ownership and two alibis alone cannot close the case. */
    CHECK(view==V_ENDING && game.report.outcome==TLE_CORRECT_WEAK && !(completed_cases&4u) && !closed_subject(),
          "Midnight credential ownership and two alibis alone cannot close the case");

    /* Verify: Midnight ownership-only report withholds solution. */
    CHECK(tle_report_format(&game.report,report,sizeof(report))>0 && !strstr(report,content()->solution),"Midnight ownership-only report withholds solution");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_RETRY);action(A_ACCUSATION);action(A_SUSPECT_BASE+1);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_LINK_BASE+2);action(A_LNEXT);action(A_LINK_BASE+5);action(A_LINK_BASE+6);action(A_REPORT);

    /* Verify: Midnight verified entry and two complete alibis close the case. */
    CHECK(view==V_ENDING && game.report.outcome==TLE_CORRECT_STRONG && (completed_cases&4u) && closed_subject() && closed_subject()->id==2,
          "Midnight verified entry and two complete alibis close the case");

    /* Verify: Midnight successful report includes the resolution and epilogue. */
    CHECK(tle_report_format(&game.report,report,sizeof(report))>0 && strstr(report,content()->solution) && strstr(report,content()->epilogue),
          "Midnight successful report includes the resolution and epilogue");

    /* Verify: Midnight report exports to a text file. */
    CHECK(tle_report_save(&game,"build/test-midnight-report.txt",error,sizeof(error)),"Midnight report exports to a text file");
    remove("build/test-midnight-report.txt");           /* Remove the temporary file. */

    /* Verify: Midnight starts its own reconstruction before closure. */
    CHECK(accepted_ending()==content()->ending && ending_step==0 && !ending_is_closed(),
          "Midnight starts its own reconstruction before closure");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_NEXT);action(A_OPEN_REPORT);action(A_ENDING);

    /* Verify: Midnight optional report preserves the current finding. */
    CHECK(ending_step==1,"Midnight optional report preserves the current finding");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_BACK);CHECK(ending_step==0,"Midnight reconstruction supports Back");

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<content()->ending->beat_count;i++)action(A_ENDING_NEXT);

    /* Verify: Midnight presents Enzo's final response before closure. */
    CHECK(ending_step==3 && !ending_is_closed(),"Midnight presents Enzo's final response before closure");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_NEXT);

    /* Verify: Midnight reaches its stamped dossier after the response. */
    CHECK(ending_is_closed(),"Midnight reaches its stamped dossier after the response");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_REPLAY);CHECK(ending_step==0,"Midnight can replay its reconstruction");

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<=content()->ending->beat_count;i++)action(A_ENDING_NEXT);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_OPEN_REPORT);CHECK(view==V_REPORT,"Midnight opens the accepted report");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_CASES);action(A_CASE_BASE);

    /* Verify: Midnight case switching resets investigation but retains session completion. */
    CHECK(game.active_case==&tle_after_hours && !game.link_count && !game.reveal_unlocked && !game.report_ready && (completed_cases&4u),
          "Midnight case switching resets investigation but retains session completion");
}                                                       /* End check_midnight(). */

/* main()
 * Run this test executable, print PASS/FAIL outcomes and return a nonzero exit status if a check failed.
 */
/* Function signature: the types show what enters and what this function returns. */
int main(void)
{                                                       /* Open this block. */
    /* Create a native window/control using the Unicode API. Get this executable module handle. */
    hwnd=CreateWindowExW(0,L"STATIC",L"TLE UI flow check",WS_POPUP,
                         0,0,1,1,NULL,NULL,GetModuleHandleW(NULL),NULL);

    /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
    if(!hwnd){fprintf(stderr,"Could not create hidden test window.\n");return 1;}

    /* Declare or initialize the local/shared value used by the following operations. */
    const wchar_t *expected_portraits[3][4]={
        /* Supply the next part of the surrounding declaration, call or data entry. */
        {L"assets/portraits/case001/elena.bmp",L"assets/portraits/case001/alex.bmp",L"assets/portraits/case001/sam.bmp",L"assets/portraits/case001/jamie.bmp"},

        /* Supply the next part of the surrounding declaration, call or data entry. */
        {L"assets/portraits/case002/clara.bmp",L"assets/portraits/case002/felix.bmp",L"assets/portraits/case002/nico.bmp",L"assets/portraits/case002/bea.bmp"},

        /* Supply the next part of the surrounding declaration, call or data entry. */
        {L"assets/portraits/case003/isla.bmp",L"assets/portraits/case003/mira.bmp",L"assets/portraits/case003/enzo.bmp",L"assets/portraits/case003/lia.bmp"}
    };                                                  /* Close the preceding block. */

    /* Declare or initialize the local/shared value used by the following operations. */
    int paths_ok=1,slots_ok=1,seen[PORTRAIT_SLOT_COUNT]={0};

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(int c=1;c<=3;c++)for(int p=0;p<4;p++){
        /* Select the portrait asset path for the current case/person. */
        const wchar_t *path=portrait_path(c,p);

        /* Convert case/person IDs into a safe cache slot; the victim uses a UI-only slot. */
        int slot=portrait_slot(c,p);

        /* Choose this branch according to the condition shown below. */
        if(!path || wcscmp(path,expected_portraits[c-1][p])!=0)paths_ok=0;

        /* Choose this branch according to the condition shown below. */
        if(slot<0 || slot>=PORTRAIT_SLOT_COUNT || seen[slot])slots_ok=0;
        /* Use the alternate path when the preceding condition was not selected. */
        else seen[slot]=1;
    }                                                   /* Close the preceding block. */

    /* Verify: all twelve portraits map to their own case and character. */
    puts("\nGAME UI / Assets and case metadata");
    CHECK(paths_ok,"all twelve portraits map to their own case and character");

    /* Verify: portrait cache slots are unique across cases and victims. */
    CHECK(slots_ok,"portrait cache slots are unique across cases and victims");

    /* Verify: invalid portrait identifiers have no asset path. */
    CHECK(!portrait_path(0,1) && !portrait_path(4,1) && !portrait_path(1,-1) && !portrait_path(1,4),
          "invalid portrait identifiers have no asset path");

    /* Verify: invalid portrait identifiers cannot load assets. */
    CHECK(!portrait_bitmap(4,1) && !portrait_bitmap(1,4),"invalid portrait identifiers cannot load assets");

    /* Declare or initialize the local/shared value used by the following operations. */
    int asset_paths_ok=1,asset_slots_ok=1,asset_seen[EVIDENCE_ASSET_COUNT]={0};

    /* Declare or initialize the local/shared value used by the following operations. */
    const int first_id[]={201,401,601},last_id[]={205,406,610};

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(int c=1;c<=3;c++)for(int id=first_id[c-1];id<=last_id[c-1];id++){
        /* Declare or initialize the local/shared value used by the following operations. */
        wchar_t expected[MAX_PATH];

        /* Format wide text within its buffer limit. */
        swprintf(expected,MAX_PATH,L"assets/evidence/case%03d/e%d.bmp",c,id);

        /* Select the authored prop image path for a record. */
        const wchar_t *path=evidence_asset_path(c,id);

        /* Map a case and evidence ID to a visual-asset cache slot. */
        int slot=evidence_asset_slot(c,id);

        /* Choose this branch according to the condition shown below. */
        if(!path || wcscmp(path,expected)!=0)asset_paths_ok=0;

        /* Check identifiers or bounds before using the selected item. */
        if(slot<0 || slot>=EVIDENCE_ASSET_COUNT || asset_seen[slot])asset_slots_ok=0;

        /* Use the alternate path when the preceding condition was not selected. */
        else asset_seen[slot]=1;
    }                                                   /* Close the preceding block. */

    /* Verify: all twenty-one evidence props map to stable record IDs. */
    CHECK(asset_paths_ok,"all twenty-one evidence props map to stable record IDs");

    /* Verify: evidence cache slots do not collide across cases. */
    CHECK(asset_slots_ok,"evidence cache slots do not collide across cases");

    /* Verify: unmapped or wrong-case evidence has no prop path. */
    CHECK(!evidence_asset_path(1,401) && !evidence_asset_path(2,601) && !evidence_asset_path(3,201) &&
          !evidence_asset_path(0,201) && !evidence_asset_path(3,611),"unmapped or wrong-case evidence has no prop path");

    /* Verify: unknown evidence uses text fallback without loading another prop. */
    CHECK(!evidence_asset_bitmap(2,601) && !evidence_asset_bitmap(3,611),"unknown evidence uses text fallback without loading another prop");

    /* Call victim_profile with the arguments shown; follow the declaration for its return contract. */
    const VictimProfile *v1=victim_profile(1),*v2=victim_profile(2),*v3=victim_profile(3);

    /* Verify: each briefing maps to its own victim. */
    CHECK(v1 && v2 && v3 && wcscmp(v1->name,L"Dr. Elena Santos")==0 &&
          wcscmp(v2->name,L"Clara Mendoza")==0 && wcscmp(v3->name,L"Isla Santos")==0,
          "each briefing maps to its own victim");

    /* Verify: victim roles match the case roster. */
    CHECK(v1 && v2 && v3 && wcscmp(v1->role,L"Laboratory director")==0 &&
          wcscmp(v2->role,L"Production director")==0 && wcscmp(v3->role,L"Gallery researcher")==0,
          "victim roles match the case roster");

    /* Verify: unknown cases have no victim profile. */
    CHECK(!victim_profile(0) && !victim_profile(4),"unknown cases have no victim profile");

    /* Initialize a game when the pointer is valid; start with no active investigation. */
    tle_game_init(&game);

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=1;i<=2;i++){
        /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
        action(A_CASE_BASE+(int)i);

        /* Return one catalog entry, or NULL when the index is outside the list. */
        const TleCaseInfo *info=tle_case_at(i);

        /* Return presentation-only preview data for an unfinished case when available. */
        const TleCaseStory *s=story_preview();
        /* Once the analyst activates a case, validate normal routing instead. */
        if(info && info->content){                      /* Choose this branch according to the condition shown below. */
            /* Verify: ready case uses the production briefing rather than the preview. */
            CHECK(view==V_BRIEF && game.active_case==info && !s && content(),
                  "ready case uses the production briefing rather than the preview");
            continue;                                   /* Skip the rest of this iteration and examine the next item. */
        }                                               /* Close the preceding block. */

        /* Verify: pending story opens its own briefing. */
        CHECK(view==V_BRIEF && game.active_case==info && s && !content(),"pending story opens its own briefing");

        if(!s)continue;                                 /* Choose this branch according to the condition shown below. */

        /* Verify: story preview does not mark the case ready or add a victim as a suspect. */
        CHECK(tle_case_validate(info,NULL,0)==TLE_CASE_PENDING && s->suspect_count==3,
              "story preview does not mark the case ready or add a victim as a suspect");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
        action(A_INVESTIGATE);

        /* Verify: preview starts at the first suspect with no selected answer. */
        CHECK(view==V_STORY && story_suspect()==&s->suspects[0] && !story_answer(),"preview starts at the first suspect with no selected answer");

        /* Declare or initialize the local/shared value used by the following operations. */
        int all_questions=1;

        /* Walk the suspect roster rather than assuming IDs equal row positions. */
        for(size_t j=0;j<s->suspect_count;j++){
            /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
            action(A_STORY_PERSON_BASE+(int)j);

            /* Choose this branch according to the condition shown below. */
            if(story_suspect()!=&s->suspects[j])all_questions=0;

            /* Declare or initialize the local/shared value used by the following operations. */
            size_t count=0;

            /* Repeat the body for the range shown, keeping its index inside the stated bound. */
            for(size_t q=0;q<s->interview_count;q++)if(s->interviews[q].suspect_id==s->suspects[j].id){
                /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
                action(A_STORY_QUESTION_BASE+(int)q);

                /* Choose this branch according to the condition shown below. */
                if(story_answer()!=&s->interviews[q])all_questions=0;

                /* Update the value or counter shown; later checks/drawing use the updated state. */
                count++;
            }                                           /* Close the preceding block. */

            /* Choose this branch according to the condition shown below. */
            if(!count || count>4)all_questions=0;
        }                                               /* Close the preceding block. */

        /* Verify: each story suspect has readable scripted questions and responses. */
        CHECK(all_questions,"each story suspect has readable scripted questions and responses");

        /* Find the selected scripted answer in the optional story preview. */
        const TleDialogue *last=story_answer();

        /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
        action(A_STORY_QUESTION_BASE);                  /* belongs to the first suspect, not the last */
        /* Verify: unrelated preview question cannot replace the selected answer. */
        CHECK(story_answer()==last,"unrelated preview question cannot replace the selected answer");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
        action(A_ANALYSIS);action(A_ACCUSATION);action(A_SAVE_LINK);action(A_REPORT);

        /* Verify: preview cannot evaluate evidence, unlock records, or produce a verdict. */
        CHECK(view==V_STORY && !game.link_count && !game.reveal_unlocked && !game.report_ready && !claim_count(),
              "preview cannot evaluate evidence, unlock records, or produce a verdict");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
        action(A_BRIEF);

        /* Verify: preview returns to the correct briefing. */
        CHECK(view==V_BRIEF && story_preview()==s,"preview returns to the correct briefing");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
        action(A_CASES);

        /* Verify: preview returns to the archive. */
        CHECK(view==V_CASES,"preview returns to the archive");
    }                                                   /* Close the preceding block. */

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_CASE_BASE);

    /* Verify: case action opens briefing. */
    puts("\nGAME UI / Opening and interviews");
    CHECK(view==V_BRIEF && game.active_case==&tle_after_hours,"case action opens briefing");

    /* Verify: victim remains outside the selectable suspect roster. */
    CHECK(content()->suspect_count==3 && !tle_case_suspect(game.active_case,0),
          "victim remains outside the selectable suspect roster");

    /* Verify: opening holds the first statement until the question is asked. */
    CHECK(claim_count()==0 && evidence_count()==1,"opening holds the first statement until the question is asked");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ANALYSIS);

    /* Verify: board directs new players to the first interview. */
    CHECK(view==V_SUSPECTS && game.screen==TLE_INVESTIGATION,"board directs new players to the first interview");

    /* Verify: sidebar orders interviews before the Evidence Board. */
    CHECK(sizeof(nav_names)/sizeof(nav_names[0])==5 &&
          wcscmp(nav_names[1],L"Suspect Interviews")==0 && nav_actions[1]==A_SUSPECTS &&
          wcscmp(nav_names[2],L"Evidence Board")==0 && nav_actions[2]==A_ANALYSIS,
          "sidebar orders interviews before the Evidence Board");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_INVESTIGATE);

    /* Verify: investigation starts with Alex's interview. */
    CHECK(view==V_SUSPECTS && person() && person()->id==1,"investigation starts with Alex's interview");

    /* Verify: After Hours retains its opening labels. */
    CHECK(wcscmp(first_interview_title(),L"Interview Alex")==0 &&
          wcscmp(first_record_action(),L"EXAMINE ENTRY LOG")==0,"After Hours retains its opening labels");
    /* A temporary case fixture proves the UI derives its name from case data. */
    /* Declare or initialize the local/shared value used by the following operations. */
    TleCaseInfo alternate=tle_after_hours;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleCaseContent alternate_content=*alternate.content;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleSuspect alternate_suspects[3];

    /* Copy a fixed number of bytes. */
    memcpy(alternate_suspects,alternate_content.suspects,sizeof(alternate_suspects));

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    alternate_suspects[0].name="Felix Ramos";

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    alternate_content.suspects=alternate_suspects;alternate.content=&alternate_content;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game.active_case=&alternate;

    /* Verify: other guided cases use their own opening labels. */
    CHECK(wcscmp(first_interview_title(),L"Interview Felix")==0 &&
          wcscmp(first_record_action(),L"EXAMINE FIRST RECORD")==0 &&
          wcscmp(current_objective(),L"Finish the initial interview.")==0,"other guided cases use their own opening labels");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game.active_case=&tle_after_hours;

    /* Supply the next part of the surrounding declaration, call or data entry. */
    InterviewChoice options[4];

    /* Verify: first interview exposes exactly two questions. */
    CHECK(interview_choices(person(),0,options,4)==2 && options[0].action==A_QUESTION_BASE && options[1].action==A_QUESTION_BASE+1,
          "first interview exposes exactly two questions");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE+3);

    /* Verify: later questions cannot be asked during the first lead. */
    CHECK(claim_count()==0,"later questions cannot be asked during the first lead");

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t question_total=0;

    /* Verify: initial progress starts at zero of two and points to the first question. */
    CHECK(interview_progress(person(),&question_total)==0 && question_total==2 && next_unasked_question(person())==0,
          "initial progress starts at zero of two and points to the first question");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE);

    /* Verify: asking the first question collects the statement. */
    CHECK(question_answered(0) && claim_count()==1 && claim_at(0)->record.id==101,"asking the first question collects the statement");

    /* Verify: first answer advances to the second question instead of comparison. */
    CHECK(interview_progress(person(),&question_total)==1 && question_total==2 && next_unasked_question(person())==1 && !initial_interview_complete(),
          "first answer advances to the second question instead of comparison");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE);

    /* Verify: re-reading the first answer does not complete the interview. */
    CHECK(interview_progress(person(),&question_total)==1,"re-reading the first answer does not complete the interview");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_COMPARE_ACCOUNT);

    /* Verify: comparison cannot skip the second question. */
    CHECK(view==V_SUSPECTS && !wizard_can_advance(),"comparison cannot skip the second question");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ANALYSIS);

    /* Verify: Evidence Board navigation cannot bypass the initial interview. */
    CHECK(view==V_SUSPECTS && person()->id==1,"Evidence Board navigation cannot bypass the initial interview");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_NEW_LINK);action(A_MANAGE);action(A_ACCUSATION);action(A_MEET_OTHERS);

    /* Verify: other navigation cannot bypass the unfinished initial interview. */
    CHECK(view==V_SUSPECTS && person()->id==1 && !game.reveal_unlocked,"other navigation cannot bypass the unfinished initial interview");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE+1);

    /* Verify: second question records context and completes the interview without inventing a statement. */
    CHECK(question_answered(1) && claim_count()==1 && initial_interview_complete(),"second question records context and completes the interview without inventing a statement");

    /* Verify: both regular questions are complete. */
    CHECK(interview_progress(person(),&question_total)==2 && next_unasked_question(person())==-1,"both regular questions are complete");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_COMPARE_ACCOUNT);

    /* Verify: comparison opens with the correct statement even after a context-only answer. */
    CHECK(view==V_ANALYSIS && statement_chosen && claim_at((size_t)claim)->record.id==101,"comparison opens with the correct statement even after a context-only answer");

    /* Change the screen while applying its navigation and selection-preservation rules. */
    change_view(V_ARCHIVE);

    /* Verify: legacy archive navigation resolves to the same board. */
    CHECK(view==V_ANALYSIS,"legacy archive navigation resolves to the same board");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SUSPECT_BASE+1);

    /* Verify: other interviews wait until the first lead is complete. */
    CHECK(person() && person()->id==1,"other interviews wait until the first lead is complete");

    /* Verify: wizard waits for an explicit evidence choice. */
    puts("\nGAME UI / Evidence comparison");
    CHECK(link_step==LINK_EVIDENCE && !wizard_next(),"wizard waits for an explicit evidence choice");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ACCUSATION);

    /* Verify: early accusation redirects to the first lead inline. */
    CHECK(view==V_ANALYSIS && board_notice[0],"early accusation redirects to the first lead inline");

    /* Ask the game core to validate the reveal, then present its scripted response. */
    request_followup();

    /* Verify: premature follow-up stays on the board with inline guidance. */
    CHECK(!game.reveal_unlocked && view==V_ANALYSIS && board_notice[0],"premature follow-up stays on the board with inline guidance");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_BASE);action(A_WIZARD_NEXT);

    /* Verify: comparison is the second step; interpretation is still required. */
    CHECK(link_step==LINK_COMPARE && !wizard_save(),"comparison is the second step; interpretation is still required");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_WIZARD_BACK);

    /* Verify: Back preserves selected evidence. */
    CHECK(link_step==LINK_EVIDENCE && evidence_chosen,"Back preserves selected evidence");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_WIZARD_NEXT);action(A_INVESTIGATE);action(A_ANALYSIS);

    /* Verify: sidebar preserves the comparison draft. */
    CHECK(link_step==LINK_COMPARE && evidence_chosen && statement_chosen,"sidebar preserves the comparison draft");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_INTERPRET_BASE+TLE_SUPPORTS);

    /* Verify: choosing an interpretation does not save prematurely. */
    CHECK(game.link_count==0,"choosing an interpretation does not save prematurely");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SAVE_LINK);action(A_ASK);

    /* Verify: first comparison gives a revision path without revealing new records. */
    CHECK(view==V_ANALYSIS && intro_review_needed && !game.reveal_unlocked,"first comparison gives a revision path without revealing new records");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_REVISE_SAVED);

    /* Verify: revision keeps the record and statement but asks for a new interpretation. */
    CHECK(link_step==LINK_COMPARE && !interpretation_chosen && evidence_chosen && statement_chosen,"revision keeps the record and statement but asks for a new interpretation");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_SAVE_LINK);

    /* Verify: Save files exactly one finding directly from comparison. */
    CHECK(link_step==LINK_SAVED && last_saved_valid && game.link_count==1,"Save files exactly one finding directly from comparison");

    /* Verify: visible rows resolve to record IDs. */
    CHECK(game.links[0].claim_id==101 && game.links[0].evidence_id==201,"visible rows resolve to record IDs");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ASK);

    /* Verify: follow-up uses the evidence evaluator. */
    puts("\nGAME UI / Follow-ups and discoveries");
    CHECK(view==V_RESPONSE && game.reveal_unlocked,"follow-up uses the evidence evaluator");

    /* Verify: follow-up collects Alex's later account; other accounts await interviews. */
    CHECK(claim_count()==2 && evidence_count()==5 && claim_discovered(103),"follow-up collects Alex's later account; other accounts await interviews");

    /* Verify: one saved link does not enable final accusation. */
    CHECK(!can_accuse(),"one saved link does not enable final accusation");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_MEET_OTHERS);

    /* Verify: first follow-up invites the player to select any suspect. */
    CHECK(view==V_SUSPECTS && !person(),"first follow-up invites the player to select any suspect");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SUSPECT_BASE+2);action(A_QUESTION_BASE+5);

    /* Verify: Jamie has a distinct question and collected account. */
    CHECK(claim_discovered(104) && claim_count()==3,"Jamie has a distinct question and collected account");

    /* Verify: Jamie's second regular question remains available. */
    CHECK(next_unasked_question(person())==6,"Jamie's second regular question remains available");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE+6);

    /* Verify: Jamie's context answer completes her regular interview. */
    CHECK(next_unasked_question(person())==-1 && claim_count()==3,"Jamie's context answer completes her regular interview");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_COMPARE_ACCOUNT);action(A_EVIDENCE_BASE+3);action(A_WIZARD_NEXT);

    /* Verify: comparison starts with the interview's selected statement. */
    CHECK(claim_at((size_t)claim)->record.id==104,"comparison starts with the interview's selected statement");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SUSPECTS);action(A_SUSPECT_BASE+1);action(A_QUESTION_BASE+3);

    /* Verify: collecting Sam's account preserves a draft despite changing visible indices. */
    CHECK(claim_discovered(102) && claim_count()==4 && claim_at((size_t)claim)->record.id==104,"collecting Sam's account preserves a draft despite changing visible indices");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE+4);

    /* Verify: audit account is collected separately. */
    CHECK(claim_count()==5 && claim_discovered(105),"audit account is collected separately");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_NEW_LINK);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_BASE+1);action(A_WIZARD_NEXT);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_CLAIM_BASE+1);action(A_INTERPRET_BASE+TLE_SUPPORTS);action(A_SAVE_LINK);action(A_ASK);

    /* Verify: later conversation follows the record rather than grading the interpretation. */
    CHECK(view==V_RESPONSE && dialogue_person_id==2 && active_dialogue,
          "later conversation follows the record rather than grading the interpretation");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SUSPECTS);action(A_SUSPECT_BASE+1);

    /* Verify: Sam's saved finding appears after his two questions. */
    CHECK(interview_choices(person(),0,options,4)==3 && options[2].action==A_TOPIC_BASE,
          "Sam's saved finding appears after his two questions");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_TOPIC_BASE);

    /* Verify: saved finding can be discussed again from interviews. */
    CHECK(view==V_RESPONSE && dialogue_person_id==2,"saved finding can be discussed again from interviews");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_NEW_LINK);action(A_EVIDENCE_BASE+1);action(A_WIZARD_NEXT);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_CLAIM_BASE+1);action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_SAVE_LINK);action(A_ASK);

    /* Verify: Sam terminal link opens Sam's evidence-specific response, not Alex's reveal. */
    CHECK(view==V_RESPONSE && dialogue_person_id==2 && !dialogue_is_reveal && active_dialogue,
          "Sam terminal link opens Sam's evidence-specific response, not Alex's reveal");

    /* Verify: tutorial and one later link do not enable final accusation. */
    CHECK(!can_accuse(),"tutorial and one later link do not enable final accusation");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ACCUSATION);

    /* Verify: early accusation gives non-spoiler readiness guidance. */
    CHECK(view==V_ANALYSIS && strstr(board_notice,"each suspect"),"early accusation gives non-spoiler readiness guidance");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_NEW_LINK);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_BASE+2);action(A_WIZARD_NEXT);action(A_CLAIM_BASE+2);action(A_INTERPRET_BASE+TLE_SUPPORTS);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SAVE_LINK);action(A_ASK);

    /* Verify: Alex alibi opens a different follow-up from the introduction. */
    CHECK(view==V_RESPONSE && dialogue_person_id==1 && !dialogue_is_reveal && active_dialogue,
          "Alex alibi opens a different follow-up from the introduction");

    /* Verify: two later accounts still require exploration of the third. */
    CHECK(!can_accuse(),"two later accounts still require exploration of the third");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SUSPECTS);action(A_SUSPECT_BASE);

    /* Verify: Alex's three questions and saved follow-up remain accessible. */
    CHECK(interview_choices(person(),0,options,4)==4 && options[3].action==A_TOPIC_BASE+1,
          "Alex's three questions and saved follow-up remain accessible");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_NEW_LINK);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_BASE+3);action(A_WIZARD_NEXT);action(A_CLAIM_BASE+3);action(A_INTERPRET_BASE+TLE_SUPPORTS);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SAVE_LINK);action(A_ASK);

    /* Verify: Jamie alibi opens Jamie's follow-up. */
    CHECK(view==V_RESPONSE && dialogue_person_id==3 && !dialogue_is_reveal && active_dialogue,
          "Jamie alibi opens Jamie's follow-up");

    /* Verify: revisiting and interviewing preserve all saved pairs. */
    CHECK(game.link_count==4,"revisiting and interviewing preserve all saved pairs");

    /* Verify: three later accounts and distinct records enable accusation. */
    puts("\nGAME UI / Accusation readiness");
    CHECK(can_accuse(),"three later accounts and distinct records enable accusation");
    /* A guided non-tutorial case may use identity evidence as part of exploration. */
    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    game.active_case=&alternate;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleLink saved_later=game.links[1];

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    game.links[1].claim_id=105;game.links[1].evidence_id=205;

    /* Verify: other guided cases count identity findings under their actual speaker. */
    CHECK(can_accuse(),"other guided cases count identity findings under their actual speaker");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    game.links[1].evidence_id=game.links[2].evidence_id;

    /* Verify: other guided cases also require distinct expanded records. */
    CHECK(!can_accuse(),"other guided cases also require distinct expanded records");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    game.links[1]=saved_later;game.active_case=&tle_after_hours;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleLink original=game.links[3];

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    game.links[3].evidence_id=game.links[2].evidence_id;

    /* Verify: repeated record cannot fulfill exploration threshold. */
    CHECK(!can_accuse(),"repeated record cannot fulfill exploration threshold");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    game.links[3]=original;

    /* Define/use a shared evidence-classification value; these codes must agree with NASM. */
    game.links[3].interpretation=TLE_CONTRADICTS;

    /* Verify: readiness does not grade theories or disclose the answer. */
    CHECK(can_accuse(),"readiness does not grade theories or disclose the answer");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    game.links[3]=original;

    /* Verify: both unsuccessful outcomes have the same public title. */
    puts("\nGAME UI / Open cases and retry navigation");
    CHECK(wcscmp(outcome_heading(TLE_CORRECT_WEAK),outcome_heading(TLE_INCORRECT_SUSPECT))==0 &&
          wcscmp(outcome_heading(TLE_CORRECT_STRONG),outcome_heading(TLE_CORRECT_WEAK))!=0,
          "both unsuccessful outcomes have the same public title");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ACCUSATION);

    /* Verify: accusation does not preselect the last interviewee. */
    CHECK(!person(),"accusation does not preselect the last interviewee");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_LINK_BASE+1);action(A_LINK_BASE+2);action(A_LINK_BASE+3);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SUSPECT_BASE);action(A_REPORT);

    /* Verify: wrong accusation leaves the case open. */
    CHECK(view==V_ENDING && game.report.outcome==TLE_INCORRECT_SUSPECT && !(completed_cases&1u),
          "wrong accusation leaves the case open");

    /* Verify: wrong verdict exposes no final determination or resolved progress. */
    CHECK(!closed_subject() && resolved_count()==0,"wrong verdict exposes no final determination or resolved progress");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_NEXT);action(A_ENDING_REPLAY);

    /* Verify: unsuccessful accusation cannot access closing story. */
    CHECK(!accepted_ending() && ending_step==0,"unsuccessful accusation cannot access closing story");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_RETRY);

    /* Verify: retry returns to Prepare Accusation with all evidence links. */
    CHECK(view==V_ACCUSATION && game.link_count==4,"retry returns to Prepare Accusation with all evidence links");

    /* Verify: retry preserves the submitted suspect and supporting selections. */
    CHECK(suspect==0 && selected[1] && selected[2] && selected[3],"retry preserves the submitted suspect and supporting selections");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and
     * ending behavior. Route Escape to the relevant modal, editing origin or previous
     * screen.
     */
    action(A_ENDING);escape_back();

    /* Verify: Escape from an unsuccessful ending returns to the existing accusation. */
    CHECK(view==V_ACCUSATION && suspect==0 && selected[1] && selected[2] && selected[3],
          "Escape from an unsuccessful ending returns to the existing accusation");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_OPEN_REPORT);action(A_RETRY);

    /* Verify: unsuccessful report retry also preserves the accusation choices. */
    CHECK(view==V_ACCUSATION && suspect==0 && selected[1] && selected[2] && selected[3],
          "unsuccessful report retry also preserves the accusation choices");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ACCUSATION);action(A_SUSPECT_BASE+1);action(A_LINK_BASE+1);action(A_LINK_BASE+2);action(A_REPORT);

    /* Verify: weak argument leads to an open case. */
    CHECK(view==V_ENDING && game.report.outcome==TLE_CORRECT_WEAK && !(completed_cases&1u),
          "weak argument leads to an open case");

    /* Verify: weak verdict exposes no final determination or resolved progress. */
    CHECK(!closed_subject() && resolved_count()==0,"weak verdict exposes no final determination or resolved progress");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_RETRY);action(A_ACCUSATION);action(A_SUSPECT_BASE+1);action(A_LINK_BASE+1);action(A_LINK_BASE+2);action(A_LINK_BASE+3);action(A_REPORT);

    /* Verify: submit action opens the narrative ending. */
    puts("\nGAME UI / Accepted ending and reconstruction");
    CHECK(view==V_ENDING && game.report_ready,"submit action opens the narrative ending");

    /* Verify: strong result closes the case. */
    CHECK(game.report.outcome==TLE_CORRECT_STRONG && (completed_cases&1u),"strong result closes the case");

    /* Verify: closed case reveals accepted suspect and updates progress. */
    CHECK(closed_subject() && closed_subject()->id==2 && resolved_count()==1,"closed case reveals accepted suspect and updates progress");

    /* Verify: accepted case starts with reconstruction, not the closing stamp. */
    CHECK(accepted_ending() && ending_step==0 && !ending_is_closed(),"accepted case starts with reconstruction, not the closing stamp");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_BACK);CHECK(ending_step==0,"reconstruction back stops at the first finding");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_NEXT);action(A_OPEN_REPORT);action(A_ENDING);

    /* Verify: optional report preserves reconstruction progress. */
    CHECK(ending_step==1 && view==V_ENDING,"optional report preserves reconstruction progress");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_BACK);CHECK(ending_step==0,"reconstruction supports review of the previous finding");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING_NEXT);action(A_ENDING_NEXT);action(A_ENDING_NEXT);

    /* Verify: final response follows all reconstruction findings. */
    CHECK(ending_step==accepted_ending()->beat_count && !ending_is_closed(),"final response follows all reconstruction findings");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and
     * ending behavior. Check whether the post-solution sequence has reached the closed
     * dossier.
     */
    action(A_ENDING_NEXT);CHECK(ending_is_closed(),"closing the file reaches the stamped dossier");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    size_t final_step=ending_step;action(A_ENDING_NEXT);

    /* Verify: continuing cannot run past the ending. */
    CHECK(ending_step==final_step,"continuing cannot run past the ending");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and
     * ending behavior. Check whether the post-solution sequence has reached the closed
     * dossier.
     */
    action(A_ENDING_REPLAY);CHECK(ending_step==0 && !ending_is_closed(),"explicit review replays reconstruction without another accusation");

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<=accepted_ending()->beat_count;i++)action(A_ENDING_NEXT);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_OPEN_REPORT);CHECK(view==V_REPORT && stamp_progress==100,"optional report stops stamp animation");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ENDING);CHECK(view==V_ENDING && stamp_progress==100,"report returns to settled conclusion without replaying stamp");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_CASES);CHECK(view==V_CASES && (completed_cases&1u),"archive retains case closure in this session");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_ANALYSIS);action(A_OPEN_REPORT);

    /* Verify: report navigation opens existing snapshot. */
    puts("\nGAME UI / Reports and finding state");
    CHECK(view==V_REPORT && game.report.selected_count==3,"report navigation opens existing snapshot");
    /* Revise a link using visible indices; the previous export must be invalidated. */
    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_NEW_LINK);action(A_EVIDENCE_BASE+3);action(A_WIZARD_NEXT);action(A_CLAIM_BASE+3);action(A_INTERPRET_BASE+TLE_CONTRADICTS);

    /* Verify: UI revision invalidates old report. */
    CHECK(store_link() && !game.report_ready,"UI revision invalidates old report");

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t i=0;i<TLE_MAX_LINKS;i++)selected[i]=0;

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_LINK_BASE+1);action(A_REMOVE);

    /* Verify: removal compacts records and selection state. */
    CHECK(game.link_count==3 && game.links[1].claim_id==103,"removal compacts records and selection state");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_NEW_LINK);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_BASE+4);action(A_WIZARD_NEXT);action(A_CLAIM_BASE+4);action(A_INTERPRET_BASE+TLE_CONTRADICTS);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SAVE_LINK);action(A_ASK);

    /* Verify: identity record routes to Sam, not the subject ID. */
    CHECK(view==V_RESPONSE && dialogue_person_id==2 && active_dialogue &&
          strstr(active_dialogue->question,"audit notice"),"identity record routes to Sam, not the subject ID");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_NEW_LINK);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_BASE);action(A_WIZARD_NEXT);action(A_CLAIM_BASE+4);action(A_INTERPRET_BASE+TLE_INSUFFICIENT);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SAVE_LINK);action(A_ASK);

    /* Verify: unrelated pair returns to the relevant account without grading the link. */
    CHECK(view==V_SUSPECTS && !dialogue_is_reveal && person() && person()->id==2,"unrelated pair returns to the relevant account without grading the link");

    /* Declare or initialize the local/shared value used by the following operations. */
    uint64_t previous_session=session_id;

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_CASE_BASE);

    /* Verify: new case resets links and starts timer session. */
    CHECK(game.link_count==0 && !game.reveal_unlocked && session_id==previous_session+1,"new case resets links and starts timer session");

    /* Verify: case briefing does not start the investigation clock. */
    CHECK(started_ms==0,"case briefing does not start the investigation clock");

    /* Declare or initialize the local/shared value used by the following operations. */
    int any=0;for(size_t i=0;i<TLE_MAX_LINKS;i++)any|=selected[i];

    /* Verify: new case resets UI selections. */
    CHECK(!any && evidence==0 && claim==0,"new case resets UI selections");

    /* Verify: new case clears interview discoveries. */
    CHECK(claim_count()==0 && answered_questions==0,"new case clears interview discoveries");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_INVESTIGATE);action(A_QUESTION_BASE+1);

    /* Verify: context-first order still requires the initial account. */
    CHECK(!initial_interview_complete() && next_unasked_question(person())==0 && claim_count()==0,"context-first order still requires the initial account");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE);action(A_ANALYSIS);

    /* Verify: sidebar selects the initial account after both questions. */
    CHECK(view==V_ANALYSIS && statement_chosen && claim_at((size_t)claim)->record.id==101,"sidebar selects the initial account after both questions");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_BASE);action(A_WIZARD_NEXT);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_CLAIM_BASE);action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_SAVE_LINK);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_MANAGE);action(A_LINK_BASE);action(A_EDIT_LINK);

    /* Verify: Edit restores a saved finding into comparison. */
    puts("\nGAME UI / Editing and creating findings");
    CHECK(view==V_ANALYSIS && link_step==LINK_COMPARE && wizard_ready(),"Edit restores a saved finding into comparison");

    /* Declare or initialize the local/shared value used by the following operations. */
    TleLink before_edit=game.links[0];

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_INTERPRET_BASE+TLE_SUPPORTS);action(A_WIZARD_BACK);

    /* Verify: Back from Edit returns to My Findings and discards unsaved changes. */
    CHECK(view==V_LINKS && !editing_from_findings && game.links[0].interpretation==before_edit.interpretation,
          "Back from Edit returns to My Findings and discards unsaved changes");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and
     * ending behavior. Route Escape to the relevant modal, editing origin or previous
     * screen.
     */
    action(A_EDIT_LINK);escape_back();

    /* Verify: Escape from Edit returns to My Findings. */
    CHECK(view==V_LINKS && !editing_from_findings,"Escape from Edit returns to My Findings");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EDIT_LINK);action(A_SAVE_LINK);

    /* Verify: Save Changes returns to My Findings. */
    CHECK(view==V_LINKS && !editing_from_findings,"Save Changes returns to My Findings");

    /* Verify: editing an existing pair does not duplicate it. */
    CHECK(game.link_count==1,"editing an existing pair does not duplicate it");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_NEW_LINK);

    /* Verify: Create Another Link clears the draft. */
    CHECK(link_step==LINK_EVIDENCE && !evidence_chosen && !statement_chosen && !interpretation_chosen,
          "Create Another Link clears the draft");

    /* Verify: new unsaved draft does not alter stored links. */
    CHECK(game.link_count==1 && !wizard_save(),"new unsaved draft does not alter stored links");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_MANAGE);action(A_REMOVE);

    /* Verify: removal cannot leave a stale saved-link confirmation. */
    CHECK(game.link_count==0 && !last_saved_valid,"removal cannot leave a stale saved-link confirmation");
    /* After the tutorial, comparing early remains possible, and the next
       regular question must remain available when the player returns. */
    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_CASE_BASE);action(A_INVESTIGATE);action(A_QUESTION_BASE);action(A_QUESTION_BASE+1);action(A_COMPARE_ACCOUNT);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_BASE);action(A_WIZARD_NEXT);action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_SAVE_LINK);action(A_ASK);action(A_MEET_OTHERS);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SUSPECT_BASE+2);action(A_QUESTION_BASE+5);action(A_COMPARE_ACCOUNT);

    /* Verify: later interviews may compare before the second regular question. */
    CHECK(view==V_ANALYSIS && next_unasked_question(person())==6,"later interviews may compare before the second regular question");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_EVIDENCE_BASE+3);action(A_WIZARD_NEXT);action(A_INTERPRET_BASE+TLE_SUPPORTS);action(A_SAVE_LINK);action(A_ASK);

    /* Verify: evidence follow-up does not mark an unanswered regular question complete. */
    CHECK(view==V_RESPONSE && dialogue_person_id==3 && next_unasked_question(person())==6,"evidence follow-up does not mark an unanswered regular question complete");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_SUSPECTS);

    /* Verify: returning from a follow-up resumes the same interview. */
    CHECK(view==V_SUSPECTS && person()->id==3 && next_unasked_question(person())==6,"returning from a follow-up resumes the same interview");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_QUESTION_BASE+6);

    /* Verify: resumed context question completes Jamie's interview without an extra statement. */
    CHECK(next_unasked_question(person())==-1 && claim_count()==3,"resumed context question completes Jamie's interview without an extra statement");

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_NEW_LINK);action(A_EVIDENCE_BASE);action(A_WIZARD_NEXT);action(A_CLAIM_BASE);action(A_INTERPRET_BASE+TLE_CONTRADICTS);action(A_SAVE_LINK);

    /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
    action(A_MANAGE);for(size_t i=0;i<TLE_MAX_LINKS;i++)selected[i]=0;

/* Begin a compile-time guard: include/build this block only when the named macro is absent. */
#ifndef TLE_HOST_UI_ADAPTER
    /* Rebuilding the hit list must not move focus when toolbar actions enable. */
    /* Obtain a drawing context. Create an off-screen drawing context. */
    HDC screen=GetDC(hwnd),layout_dc=CreateCompatibleDC(screen);

    /* Create a bitmap compatible with the target context. */
    HBITMAP layout_bitmap=CreateCompatibleBitmap(screen,W,H);

    if(!layout_dc || !layout_bitmap){                   /* Choose this branch according to the condition shown below. */
        /* Verify: layout test creates an off-screen drawing surface. */
        CHECK(0,"layout test creates an off-screen drawing surface");
    /* Finish this block/table entry and continue with the surrounding operation. */
    }else{
        /* Select a drawing object and keep/restore the previous one. */
        HGDIOBJ previous_bitmap=SelectObject(layout_dc,layout_bitmap);

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        dc=layout_dc;view=V_LINKS;keyboard_focus=-1;
        /* Exercise real GDI caption measurements at all supported display sizes. */
        /* Declare or initialize the local/shared value used by the following operations. */
        const struct {const wchar_t *label;int w,h,size;} captions[]={
            /* Supply the next part of the surrounding declaration, call or data entry. */
            {L"VIEW TEXT",166,36,15},{L"VIEW PROP",166,36,15},

            /* Supply the next part of the surrounding declaration, call or data entry. */
            {L"Notebook",106,34,15},{L"HINT",47,30,11},

            /* Supply the next part of the surrounding declaration, call or data entry. */
            {L"Up",40,42,15},{L"Dn",40,42,15},{L"Felix",102,48,14},

            /* Supply the next part of the surrounding declaration, call or data entry. */
            {L"OPEN CASE FILE",169,46,15},{L"START INVESTIGATION",244,51,15},

            /* Supply the next part of the surrounding declaration, call or data entry. */
            {L"COMPARE STATEMENT",330,48,15},{L"FOLLOW UP WITH ENZO",409,52,15},

            /* Supply the next part of the surrounding declaration, call or data entry. */
            {L"CONTINUE INVESTIGATION",294,52,15},{L"REMOVE SELECTED",202,48,15},

            /* Supply the next part of the surrounding declaration, call or data entry. */
            {L"SUBMIT ACCUSATION",246,48,15},

            /* Supply the next part of the surrounding declaration, call or data entry. */
            {L"HEAR THE FINAL RESPONSE",316,52,15},

            /* Supply the next part of the surrounding declaration, call or data entry. */
            {L"REVIEW THE RECONSTRUCTION",373,52,15},

            /* Supply the next part of the surrounding declaration, call or data entry. */
            {L"CLOSE THE CASE FILE",316,52,15}
        };                                              /* Close the preceding block. */

        /* Declare or initialize the local/shared value used by the following operations. */
        int prior_display=display_size,all_fit=1,compact_fit=1;

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for(int size=14;size<=22;size++){
            /* Update the value or counter shown; later checks/drawing use the updated state. */
            display_size=size;

            /* Repeat the body for the range shown, keeping its index inside the stated bound. */
            for(size_t i=0;i<sizeof(captions)/sizeof(captions[0]);i++){
                /* Call button_caption_layout with the arguments shown; follow the declaration for its return contract. */
                ButtonCaption c=button_caption_layout(captions[i].label,captions[i].w,captions[i].h,captions[i].size,1);

                /* Choose this branch according to the condition shown below. */
                if(!c.fits || c.height>captions[i].h-8 || c.flags&DT_END_ELLIPSIS)all_fit=0;

                /* Choose this branch according to the condition shown below. */
                if(captions[i].w<=120 && c.padding>=15)compact_fit=0;
            }                                           /* Close the preceding block. */
        }                                               /* Close the preceding block. */

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        display_size=prior_display;

        /* Verify: action captions fit at all supported display sizes without ellipses. */
        puts("\nGAME UI / Layout and labels");
        CHECK(all_fit,"action captions fit at all supported display sizes without ellipses");

        /* Verify: compact actions retain usable label width. */
        CHECK(compact_fit,"compact actions retain usable label width");

        /* Declare or initialize the local/shared value used by the following operations. */
        int endings_fit=1;

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for(int size=14;size<=22;size++){
            /* Update the value or counter shown; later checks/drawing use the updated state. */
            display_size=size;

            /* Repeat the body for the range shown, keeping its index inside the stated bound. */
            for(size_t c=0;c<tle_case_count();c++){
                /* Return one catalog entry, or NULL when the index is outside the list. */
                const TleCaseEnding *e=tle_case_at(c)->content->ending;

                /* Declare or initialize the local/shared value used by the following operations. */
                const char *fields[10];int widths[10],heights[10],preferred[10];size_t count=0;

                /* Repeat the body for the range shown, keeping its index inside the stated bound. */
                for(size_t b=0;b<e->beat_count;b++){
                    /* Update the value or counter shown; later checks/drawing use the updated state. */
                    fields[count]=e->beats[b].text;widths[count]=939;heights[count]=174;preferred[count++]=21;
                }                                       /* Close the preceding block. */

                /* Update the value or counter shown; later checks/drawing use the updated state. */
                fields[count]=e->question;widths[count]=754;heights[count]=88;preferred[count++]=18;

                /* Update the value or counter shown; later checks/drawing use the updated state. */
                fields[count]=e->response;widths[count]=754;heights[count]=128;preferred[count++]=19;

                /* Update the value or counter shown; later checks/drawing use the updated state. */
                fields[count]=e->resolution;widths[count]=477;heights[count]=145;preferred[count++]=16;

                /* Repeat the body for the range shown, keeping its index inside the stated bound. */
                for(size_t j=0;j<count;j++){
                    /* Convert UTF-8 application text to wide characters for Win32/GDI drawing. */
                    const wchar_t *value=wide(fields[j]);

                    /* Find a size that fits the ending text in its allocated area. */
                    int text_size=ending_text_size(value,widths[j],heights[j],preferred[j]);

                    /* Select a drawing object and keep/restore the previous one. Get
                     * or create a cached font for size, weight and serif choice.
                     */
                    HGDIOBJ old=SelectObject(dc,font(text_size,0,0));RECT measured={0,0,widths[j],0};

                    /* Draw wide text inside the supplied bounds. */
                    DrawTextW(dc,value,-1,&measured,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT);

                    /* Select a drawing object and keep/restore the previous one. */
                    SelectObject(dc,old);if(measured.bottom>heights[j])endings_fit=0;
                }                                       /* Close the preceding block. */
            }                                           /* Close the preceding block. */
        }                                               /* Close the preceding block. */

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        display_size=prior_display;

        /* Verify: all three ending scenes fit their text panels at every display size. */
        CHECK(endings_fit,"all three ending scenes fit their text panels at every display size");

        /* Verify: layout check has one saved link. */
        CHECK(store_link(),"layout check has one saved link");

        /* Draw the screen selected by the current view state. Rendering alone does not establish the correct suspect. */
        selected[0]=0;draw();

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for(int i=0;i<hit_count;i++)if(hits[i].action==A_LINK_BASE)keyboard_focus=i;

        /* Dispatch action IDs into navigation, interview, finding, tool, report and
         * ending behavior. Draw the screen selected by the current view state. Rendering
         * alone does not establish the correct suspect.
         */
        action(A_LINK_BASE);draw();

        /* Verify: checkbox keeps focus when heading actions become available. */
        CHECK(keyboard_focus>=0 && hits[keyboard_focus].action==A_LINK_BASE,
              "checkbox keeps focus when heading actions become available");

        /* Declare or initialize the local/shared value used by the following operations. */
        int edit_position=0,remove_position=0;

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for(int i=0;i<hit_count;i++){
            /* Choose this branch according to the condition shown below. */
            if(hits[i].action==A_EDIT_LINK)edit_position=hits[i].bounds.top==158 && hits[i].bounds.left==1005;

            /* Choose this branch according to the condition shown below. */
            if(hits[i].action==A_REMOVE)remove_position=hits[i].bounds.top==158 && hits[i].bounds.left==1207;
        }                                               /* Close the preceding block. */

        /* Verify: edit and remove actions share the heading row. */
        CHECK(edit_position && remove_position,"edit and remove actions share the heading row");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and
         * ending behavior. Draw the screen selected by the current view state. Rendering
         * alone does not establish the correct suspect.
         */
        action(A_CASE_BASE);action(A_INVESTIGATE);draw();

        /* Declare or initialize the local/shared value used by the following operations. */
        int first_cta=0,board_hit=0,hint_inline=0;

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for(int i=0;i<hit_count;i++){
            /* Choose this branch according to the condition shown below. */
            if(hits[i].action==A_HINT)hint_inline=hits[i].bounds.top==478 && hits[i].bounds.left==190;

            /* Choose this branch according to the condition shown below. */
            if(hits[i].action==A_QUESTION_BASE && hits[i].bounds.top>=803)first_cta=1;

            /* Choose this branch according to the condition shown below. */
            if(hits[i].action==A_ANALYSIS || hits[i].action==A_COMPARE_ACCOUNT)board_hit=1;
        }                                               /* Close the preceding block. */

        /* Verify: initial layout offers first question and locks comparison. */
        CHECK(first_cta && !board_hit,"initial layout offers first question and locks comparison");

        /* Verify: journal hint shares the heading row. */
        CHECK(hint_inline,"journal hint shares the heading row");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and
         * ending behavior. Draw the screen selected by the current view state. Rendering
         * alone does not establish the correct suspect.
         */
        action(A_QUESTION_BASE);draw();

        /* Declare or initialize the local/shared value used by the following operations. */
        int next_cta=0;board_hit=0;

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for(int i=0;i<hit_count;i++){
            /* Choose this branch according to the condition shown below. */
            if(hits[i].action==A_QUESTION_BASE+1 && hits[i].bounds.top>=803)next_cta=1;

            /* Choose this branch according to the condition shown below. */
            if(hits[i].action==A_ANALYSIS || hits[i].action==A_COMPARE_ACCOUNT)board_hit=1;
        }                                               /* Close the preceding block. */

        /* Verify: after first answer the visible primary action asks question two. */
        CHECK(next_cta && !board_hit,"after first answer the visible primary action asks question two");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and
         * ending behavior. Draw the screen selected by the current view state. Rendering
         * alone does not establish the correct suspect.
         */
        action(A_QUESTION_BASE+1);draw();

        /* Declare or initialize the local/shared value used by the following operations. */
        int compare_cta=0;

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for(int i=0;i<hit_count;i++)if(hits[i].action==A_COMPARE_ACCOUNT && hits[i].bounds.top>=803)compare_cta=1;

        /* Verify: after both answers the primary action opens the comparison. */
        CHECK(compare_cta,"after both answers the primary action opens the comparison");

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for(size_t i=1;i<=2;i++){
            /* Return one catalog entry, or NULL when the index is outside the list. */
            const TleCaseInfo *info=tle_case_at(i);

            /* Check that the required context/data is present before using it. */
            if(!info || info->content)continue;

            /* Dispatch action IDs into navigation, interview, finding, tool, report
             * and ending behavior. Draw the screen selected by the current view state.
             * Rendering alone does not establish the correct suspect.
             */
            action(A_CASE_BASE+(int)i);draw();

            /* Declare or initialize the local/shared value used by the following operations. */
            int preview_cta=0;

            /* Repeat the body for the range shown, keeping its index inside the stated bound. */
            for(int j=0;j<hit_count;j++)if(hits[j].action==A_INVESTIGATE)preview_cta=1;

            /* Verify: story briefing offers an interview preview action. */
            CHECK(preview_cta,"story briefing offers an interview preview action");

            /* Dispatch action IDs into navigation, interview, finding, tool, report
             * and ending behavior. Draw the screen selected by the current view state.
             * Rendering alone does not establish the correct suspect.
             */
            action(A_INVESTIGATE);draw();

            /* Declare or initialize the local/shared value used by the following operations. */
            int switches=0,questions=0,analysis_hit=0;

            /* Repeat the body for the range shown, keeping its index inside the stated bound. */
            for(int j=0;j<hit_count;j++){
                /* Declare or initialize the local/shared value used by the following operations. */
                int a=hits[j].action;

                /* Choose this branch according to the condition shown below. */
                if(a>=A_STORY_PERSON_BASE && a<A_STORY_PERSON_BASE+3)switches++;

                /* Choose this branch according to the condition shown below. */
                if(a>=A_STORY_QUESTION_BASE && a<A_STORY_QUESTION_BASE+TLE_MAX_INTERVIEW_QUESTIONS)questions++;

                /* Choose this branch according to the condition shown below. */
                if(a==A_ANALYSIS || a==A_ACCUSATION || a==A_REPORT || a==A_SAVE_LINK)analysis_hit=1;
            }                                           /* Close the preceding block. */

            /* Verify: preview layout exposes dialogue controls but no analysis or verdict actions. */
            CHECK(switches==3 && questions>0 && !analysis_hit,
                  "preview layout exposes dialogue controls but no analysis or verdict actions");
        }                                               /* Close the preceding block. */

        /* Declare or initialize the local/shared value used by the following operations. */
        TleGame before_hint=game;enum View before_hint_view=view;

        /* Dispatch action IDs into navigation, interview, finding, tool, report and
         * ending behavior. Draw the screen selected by the current view state. Rendering
         * alone does not establish the correct suspect.
         */
        action(A_HINT);draw();

        /* Verify: Hint modal exposes only close and Got it controls. */
        puts("\nGAME UI / Hint and display modals");
        CHECK(hint_open && hit_count==2 && hits[0].action==A_HINT_X && hits[1].action==A_HINT_CLOSE,
              "Hint modal exposes only close and Got it controls");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
        action(A_ANALYSIS);

        /* Verify: Hint modal blocks underlying navigation and preserves investigation state. */
        CHECK(view==before_hint_view && memcmp(&before_hint,&game,sizeof(game))==0,
              "Hint modal blocks underlying navigation and preserves investigation state");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
        action(A_HINT_X);

        /* Verify: Hint close icon returns to the same investigation screen. */
        CHECK(!hint_open && view==before_hint_view,"Hint close icon returns to the same investigation screen");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and
         * ending behavior. Draw the screen selected by the current view state. Rendering
         * alone does not establish the correct suspect.
         */
        action(A_HINT);draw();escape_back();

        /* Verify: Escape dismisses Hint without leaving the current screen. */
        CHECK(!hint_open && view==before_hint_view,"Escape dismisses Hint without leaving the current screen");
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_DISPLAY

        /* Declare or initialize the local/shared value used by the following operations. */
        TleGame before_display=game;enum View display_view=view;

        /* Declare or initialize the local/shared value used by the following operations. */
        int old_size=display_size,old_contrast=high_contrast;

        /* Dispatch action IDs into navigation, interview, finding, tool, report and
         * ending behavior. Draw the screen selected by the current view state. Rendering
         * alone does not establish the correct suspect.
         */
        action(A_DISPLAY);action(A_DISPLAY_LARGE);action(A_DISPLAY_CONTRAST);draw();

        /* Verify: Display opens inside the game with only modal controls. */
        CHECK(display_open && hit_count==9,"Display opens inside the game with only modal controls");

        /* Verify: Display preview leaves the game theme unchanged. */
        CHECK(display_size==old_size && high_contrast==old_contrast,"Display preview leaves the game theme unchanged");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
        action(A_ANALYSIS);

        /* Verify: Display blocks background navigation without changing progress. */
        CHECK(view==display_view && memcmp(&before_display,&game,sizeof(game))==0,"Display blocks background navigation without changing progress");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
        action(A_DISPLAY_CANCEL);

        /* Verify: Display Cancel discards the draft. */
        CHECK(!display_open && display_size==old_size && high_contrast==old_contrast,"Display Cancel discards the draft");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and
         * ending behavior. Draw the screen selected by the current view state. Rendering
         * alone does not establish the correct suspect.
         */
        action(A_DISPLAY);action(A_DISPLAY_SIZE);draw();

        /* Verify: Display pixel dropdown exposes all nine exact sizes. */
        CHECK(display_dropdown && hit_count==18,"Display pixel dropdown exposes all nine exact sizes");
        /* Route Escape to the relevant modal, editing origin or previous screen. */
        escape_back();

        /* Verify: first Escape closes only the pixel dropdown. */
        CHECK(display_open && !display_dropdown,"first Escape closes only the pixel dropdown");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
        action(A_DISPLAY_PIXEL_BASE+6);action(A_DISPLAY_APPLY);

        /* Verify: Display Apply commits the selected exact pixel size. */
        CHECK(!display_open && display_size==20,"Display Apply commits the selected exact pixel size");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
        action(A_DISPLAY);action(A_DISPLAY_DEFAULTS);action(A_DISPLAY_APPLY);

        /* Verify: Display Restore Defaults requires Apply. */
        CHECK(display_size==18 && !high_contrast,"Display Restore Defaults requires Apply");

        /* Dispatch action IDs into navigation, interview, finding, tool, report and
         * ending behavior. Draw the screen selected by the current view state. Rendering
         * alone does not establish the correct suspect.
         */
        action(A_DISPLAY);draw();escape_back();

        /* Verify: Escape closes Display and preserves the current screen. */
        CHECK(!display_open && view==display_view,"Escape closes Display and preserves the current screen");
#endif                                                  /* End this compile-time branch or include guard. */

        /* Create a native window/control using the Unicode API. Get this executable module handle. */
        HWND modal_stub=CreateWindowExW(0,L"STATIC",L"Owned tool test",WS_POPUP,0,0,100,100,hwnd,NULL,GetModuleHandleW(NULL),NULL);

        /* Verify: tool modal test window is created. */
        CHECK(modal_stub!=NULL,"tool modal test window is created");

        if(modal_stub){                                 /* Choose this branch according to the condition shown below. */
            /* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
            enum View previous_tool_view=view;TleGame before_tool=game;
            /* This suite uses a STATIC owner, not the registered game class.
               Route lifecycle messages through the real shell procedure. */
            /* Handle Windows messages for the main game: input, paint, timers,
             * sizing and shutdown. Draw the screen selected by the current view state.
             * Rendering alone does not establish the correct suspect.
             */
            wndproc(hwnd,TLE_TOOL_MODAL_BEGIN,(WPARAM)modal_stub,0);draw();

            /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
            action(A_CASES);

            /* Verify: tool modal dims the game and blocks background actions. */
            CHECK(active_tool_modal==modal_stub && hit_count==0 && view==previous_tool_view &&
                  memcmp(&before_tool,&game,sizeof(game))==0,"tool modal dims the game and blocks background actions");

            /* Destroy this window and start its cleanup messages. Handle Windows
             * messages for the main game: input, paint, timers, sizing and shutdown.
             */
            DestroyWindow(modal_stub);wndproc(hwnd,TLE_TOOL_MODAL_END,(WPARAM)modal_stub,0);draw();

            /* Verify: closing a tool modal restores the existing game screen. */
            CHECK(!active_tool_modal && view==previous_tool_view,"closing a tool modal restores the existing game screen");
        }                                               /* Close the preceding block. */

        /* Select a drawing object and keep/restore the previous one. */
        SelectObject(layout_dc,previous_bitmap);
    }                                                   /* Close the preceding block. */

    /* Choose this branch according to the condition shown below. */
    if(layout_bitmap)DeleteObject(layout_bitmap);

    if(layout_dc)DeleteDC(layout_dc);                   /* Choose this branch according to the condition shown below. */
    ReleaseDC(hwnd,screen);                             /* Release a drawing context obtained from a window. */
#endif                                                  /* End this compile-time branch or include guard. */

    /* Call check_final_bow with the arguments shown; follow the declaration for its return contract. */
    check_final_bow();

    /* Call check_midnight with the arguments shown; follow the declaration for its return contract. */
    check_midnight();

    /* Verify: archive progress records three resolved cases in this session. */
    CHECK(resolved_count()==3,"archive progress records three resolved cases in this session");
    DestroyWindow(hwnd);                                /* Destroy this window and start its cleanup messages. */

    /* Print a test result or diagnostic. */
    printf("%d failure(s). UI-action integration; visual checks are separate.\n",failures);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return failures?1:0;
}                                                       /* End main(). */
