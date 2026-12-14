/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
#include <stdio.h>                                      /* Import stdio.h needed by this file. */
#include <stdlib.h>                                     /* Import stdlib.h needed by this file. */
#include <string.h>                                     /* Import string.h needed by this file. */
#include "game.h"                                       /* Import game.h needed by this file. */
#include "report.h"                                     /* Import report.h needed by this file. */

/* Declare or initialize the local/shared value used by the following operations. */
static int failures;

/* check()
 * Print the supplied PASS/FAIL label and update the test failure count.
 */
/* Function signature: the types show what enters and what this function returns. */
static void check(int ok,const char *name)
{                                                       /* Open this block. */
    printf("%s %s\n",ok ? "PASS" : "FAIL",name);        /* Print a test result or diagnostic. */
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    failures+=!ok;
}                                                       /* End check(). */

/* main()
 * Run this test executable, print PASS/FAIL outcomes and return a nonzero exit status if a check failed.
 */
/* Function signature: the types show what enters and what this function returns. */
int main(void)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    TleGame game,before;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleReportSnapshot snapshot;

    /* Declare or initialize the local/shared value used by the following operations. */
    char error[200];
    /* Declare or initialize the local/shared value used by the following operations. */
    char small[8];
    /* Declare or initialize the local/shared value used by the following operations. */
    char *text;

    /* Declare or initialize the local/shared value used by the following operations. */
    char *readback;
    /* Required/current text length; allocation also needs a null terminator. */
    int length;
    /* Supply the next part of the surrounding declaration, call or data entry. */
    FILE *file;

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t strong[]={1,2,3},reordered[]={3,1,2},weak[]={0,1},duplicate[]={1,1};

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *path="build/test-case-report.txt";

    /* Verify: After Hours data validates. */
    puts("\nAFTER HOURS / Case and interview data");
    check(tle_case_validate(&tle_after_hours,error,sizeof(error))==TLE_CASE_READY,"After Hours data validates");

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseContent *case_content=tle_after_hours.content;

    /* Verify: guide points to the first clue and statement. */
    check(case_content->guide!=NULL && case_content->guide->first_claim_id==101 &&
          case_content->guide->first_evidence_id==201,"guide points to the first clue and statement");

    /* Verify: later suspect and incident evidence stay out of the opening. */
    check(tle_case_claim(&tle_after_hours,102,0)==NULL && tle_case_evidence(&tle_after_hours,202,0)==NULL,
          "later suspect and incident evidence stay out of the opening");

    /* Verify: each suspect has a scripted reply. */
    check(tle_case_dialogue(&tle_after_hours,1)!=NULL && tle_case_dialogue(&tle_after_hours,2)!=NULL &&
          tle_case_dialogue(&tle_after_hours,3)!=NULL,"each suspect has a scripted reply");

    /* Verify: dialogue lookup rejects missing cases and unknown suspects. */
    check(tle_case_dialogue(NULL,1)==NULL && tle_case_dialogue(&tle_after_hours,99)==NULL,
          "dialogue lookup rejects missing cases and unknown suspects");

    /* Look up evidence and hide reveal-only evidence before the reveal. */
    const TleEvidenceCard *terminal=tle_case_evidence(&tle_after_hours,202,1);

    /* Verify: terminal evidence contradicts an account without placing Sam at the assault. */
    check(terminal && strstr(terminal->text,"9:52 - Sam Cruz") &&
          strstr(terminal->text,"9:44 - Alex Reyes") &&
          strstr(terminal->text,"do not record departure times") &&
          !strstr(terminal->text,"9:54") && !strstr(terminal->text,"9:58") &&
          terminal->record.start_minute==1312 && terminal->record.end_minute==1312,
          "terminal evidence contradicts an account without placing Sam at the assault");

    /* Find the prepared discussion for one exact claim/evidence pair. */
    const TleLinkDialogue *sam_topic=tle_case_link_dialogue(&tle_after_hours,102,202);

    /* Find the prepared discussion for one exact claim/evidence pair. */
    const TleLinkDialogue *alex_topic=tle_case_link_dialogue(&tle_after_hours,103,203);

    /* Find the prepared discussion for one exact claim/evidence pair. */
    const TleLinkDialogue *jamie_topic=tle_case_link_dialogue(&tle_after_hours,104,204);

    /* Find the prepared discussion for one exact claim/evidence pair. */
    const TleLinkDialogue *audit_topic=tle_case_link_dialogue(&tle_after_hours,105,205);

    /* Verify: later pairs have three distinct speakers. */
    check(sam_topic && sam_topic->dialogue.suspect_id==2 && alex_topic && alex_topic->dialogue.suspect_id==1 &&
          jamie_topic && jamie_topic->dialogue.suspect_id==3,"later pairs have three distinct speakers");

    /* Verify: audit identity topic maps to Sam. */
    check(audit_topic && audit_topic->dialogue.suspect_id==2,"audit identity topic maps to Sam");

    /* Verify: unrelated or absent pairs have no prepared dialogue. */
    check(tle_case_link_dialogue(&tle_after_hours,105,201)==NULL && tle_case_link_dialogue(NULL,102,202)==NULL,
          "unrelated or absent pairs have no prepared dialogue");

    /* Declare or initialize the local/shared value used by the following operations. */
    TleCaseInfo changed=tle_after_hours;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleCaseContent changed_content=*case_content;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleDialogue changed_dialogues[3];

    /* Copy a fixed number of bytes. */
    memcpy(changed_dialogues,case_content->dialogues,sizeof(changed_dialogues));

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    changed.content=&changed_content;changed_content.dialogues=changed_dialogues;

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_dialogues[1].suspect_id=changed_dialogues[0].suspect_id;

    /* Verify: duplicate suspect dialogues rejected. */
    puts("\nAFTER HOURS / Invalid authored data");
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"duplicate suspect dialogues rejected");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_dialogues[1]=case_content->dialogues[1];changed_content.dialogue_count=2;

    /* Verify: partial dialogue roster rejected. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"partial dialogue roster rejected");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    changed_content.dialogue_count=3;changed_dialogues[1].response="";

    /* Verify: empty dialogue reply rejected. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"empty dialogue reply rejected");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_content=*case_content;changed_content.dialogues=NULL;

    /* Verify: dialogue pointer and count must agree. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"dialogue pointer and count must agree");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_content=*case_content;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleLinkDialogue changed_topics[4];

    /* Copy a fixed number of bytes. */
    memcpy(changed_topics,case_content->link_dialogues,sizeof(changed_topics));

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    changed_content.link_dialogues=changed_topics;

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_topics[1].link=changed_topics[0].link;

    /* Verify: duplicate follow-up pairs rejected. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"duplicate follow-up pairs rejected");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_topics[1]=case_content->link_dialogues[1];changed_topics[1].dialogue.suspect_id=999;

    /* Verify: unknown follow-up speaker rejected. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"unknown follow-up speaker rejected");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_content=*case_content;

    /* Verify: interview data maps questions and reveal to statements. */
    check(case_content->question_count==7 && case_content->questions[0].claim_id==101 &&
          case_content->questions[2].recorded_on_reveal,"interview data maps questions and reveal to statements");

    /* Declare or initialize the local/shared value used by the following operations. */
    TleInterviewQuestion changed_questions[7];

    /* Copy a fixed number of bytes. */
    memcpy(changed_questions,case_content->questions,sizeof(changed_questions));

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    changed_content.questions=changed_questions;

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_questions[0].claim_id=999;

    /* Verify: unknown interview claim rejected. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"unknown interview claim rejected");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_questions[0]=case_content->questions[0];changed_questions[0].dialogue.suspect_id=2;

    /* Verify: wrong interview speaker rejected. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"wrong interview speaker rejected");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_questions[0]=case_content->questions[0];changed_questions[1].claim_id=101;

    /* Verify: duplicate interview claim rejected. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"duplicate interview claim rejected");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_content=*case_content;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleCaseGuide changed_guide=*case_content->guide;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    changed_content.guide=&changed_guide;changed_guide.first_claim_id=103;

    /* Verify: guide cannot start from a hidden claim. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"guide cannot start from a hidden claim");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_guide=*case_content->guide;changed_guide.hook="";

    /* Verify: guide requires an opening hook. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"guide requires an opening hook");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    changed_content=*case_content;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleCaseEnding ending=*case_content->ending;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    changed_content.ending=&ending;

    /* Verify: ending reconstructs three findings without inventing attack footage. */
    puts("\nAFTER HOURS / Ending data");
    check(ending.beat_count==3 && strstr(ending.beats[1].text,"does not record"),
          "ending reconstructs three findings without inventing attack footage");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    ending.beat_count=7;

    /* Verify: ending bounds rejected before UI access. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"ending bounds rejected before UI access");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    ending=*case_content->ending;ending.beats=NULL;

    /* Verify: ending requires reconstruction records. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"ending requires reconstruction records");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    ending=*case_content->ending;ending.response="";

    /* Verify: ending requires a final response. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"ending requires a final response");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    ending=*case_content->ending;

    /* Copy a fixed number of bytes. */
    TleEndingBeat beats[3];memcpy(beats,ending.beats,sizeof(beats));ending.beats=beats;beats[0].sources="";

    /* Verify: ending findings require evidence sources. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"ending findings require evidence sources");

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    changed_content.ending=NULL;

    /* Verify: other cases can retain the existing ending without new metadata. */
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_READY,"other cases can retain the existing ending without new metadata");

    /* Initialize a game when the pointer is valid; start with no active investigation. */
    tle_game_init(&game);
    puts("\nAFTER HOURS / Findings and reveal");
    /* Verify: start After Hours. */
    check(tle_game_select_case(&game,0),"start After Hours");

    /* Verify: hidden follow-up link rejected. */
    check(!tle_game_put_link(&game,(TleLink){103,203,TLE_SUPPORTS}),"hidden follow-up link rejected");

    /* Verify: unknown claim rejected. */
    check(!tle_game_put_link(&game,(TleLink){999,201,TLE_SUPPORTS}),"unknown claim rejected");

    /* Verify: store an incorrect theory. */
    check(tle_game_put_link(&game,(TleLink){101,201,TLE_SUPPORTS}),"store an incorrect theory");
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    before=game;

    /* Verify: wrong interpretation does not unlock reveal or mutate state. */
    check(tle_game_try_reveal(&game)==TLE_ACTION_INVALID && memcmp(&game,&before,sizeof(game))==0,
          "wrong interpretation does not unlock reveal or mutate state");

    /* Validate a link, revise an existing claim/evidence pair or append a new one, and invalidate the old report. */
    tle_game_put_link(&game,(TleLink){101,201,TLE_CONTRADICTS});

    /* Verify: correct link unlocks follow-up. */
    check(tle_game_try_reveal(&game)==TLE_ACTION_OK && game.reveal_unlocked,"correct link unlocks follow-up");
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    before=game;

    /* Verify: repeated follow-up does not duplicate or reset state. */
    check(tle_game_try_reveal(&game)==TLE_ACTION_OK && memcmp(&game,&before,sizeof(game))==0,
          "repeated follow-up does not duplicate or reset state");

    /* Declare or initialize the local/shared value used by the following operations. */
    TleEvaluatedLink audit;

    /* Verify: audit recipient record contradicts the written recipient denial. */
    check(tle_game_evaluate_link(&game,(TleLink){105,205,TLE_CONTRADICTS},&audit)==TLE_ACTION_OK &&
          audit.computed==TLE_CONTRADICTS && audit.interpretation_correct,
          "audit recipient record contradicts the written recipient denial");

    /* Verify: Sam contradiction. */
    check(tle_game_put_link(&game,(TleLink){102,202,TLE_CONTRADICTS}),"Sam contradiction");

    /* Verify: Alex alibi. */
    check(tle_game_put_link(&game,(TleLink){103,203,TLE_SUPPORTS}),"Alex alibi");

    /* Verify: Jamie alibi. */
    check(tle_game_put_link(&game,(TleLink){104,204,TLE_SUPPORTS}),"Jamie alibi");

    /* Verify: duplicate argument rejected. */
    puts("\nAFTER HOURS / Accusation validation");
    check(tle_game_submit_accusation(&game,2,duplicate,2)==TLE_ACTION_INVALID,"duplicate argument rejected");

    /* Verify: unknown suspect rejected. */
    check(tle_game_submit_accusation(&game,99,strong,3)==TLE_ACTION_INVALID,"unknown suspect rejected");

    /* Verify: strong argument commits report. */
    check(tle_game_submit_accusation(&game,2,strong,3)==TLE_ACTION_OK &&
          game.report_ready && game.report.outcome==TLE_CORRECT_STRONG,"strong argument commits report");

    /* Verify: solution ties the attack, motive, and alibis to available records. */
    check(strstr(case_content->solution,"9:52")!=NULL && strstr(case_content->solution,"E205")!=NULL &&
          strstr(case_content->solution,"E203")!=NULL,"solution ties the attack, motive, and alibis to available records");

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    snapshot=game.report;

    /* Build a report from a validated snapshot; return the required character count or an error. */
    length=tle_report_format(&snapshot,NULL,0);
    puts("\nAFTER HOURS / Report formatting and export");
    check(length>0,"report size query");                /* Verify: report size query. */
    text=malloc((size_t)length+1);                      /* Allocate heap memory. */
    readback=malloc((size_t)length+1);                  /* Allocate heap memory. */

    /* Check the required handle/pointer/state before taking this branch. This line also takes the shown early return. */
    if (text==NULL || readback==NULL) { free(text);free(readback);return 1; }

    /* Verify: report includes verdict and argument. */
    check(tle_report_format(&snapshot,text,(size_t)length+1)==length &&
          strstr(text,"Sam Cruz")!=NULL && strstr(text,"Included")!=NULL,"report includes verdict and argument");
    memset(small,'x',sizeof(small));                    /* Initialize the selected memory bytes. */

    /* Verify: small report buffer terminates and reports full size. */
    check(tle_report_format(&snapshot,small,sizeof(small))==length && small[sizeof(small)-1]=='\0',
          "small report buffer terminates and reports full size");

    /* Verify: save report atomically. */
    check(tle_report_save(&game,path,error,sizeof(error)),"save report atomically");
    file=fopen(path,"rb");                              /* Open the file using the requested mode. */
    /* Check the required handle/pointer/state before taking this branch. */
    if (file!=NULL) {
        /* Call fread with the arguments shown; follow the declaration for its return contract. */
        size_t count=fread(readback,1,(size_t)length,file);

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        readback[count]='\0';

        /* Verify: file matches formatted snapshot. */
        check(count==(size_t)length && strcmp(text,readback)==0,"file matches formatted snapshot");
        fclose(file);                                   /* Close the file and check for a close failure. */

    /* Print the supplied PASS/FAIL label and update the test failure count. */
    } else { check(0,"saved file opens"); }

    /* Verify: replace existing report. */
    check(tle_report_save(&game,path,error,sizeof(error)),"replace existing report");

    /* Verify: invalid directory gives error. */
    check(!tle_report_save(&game,"build/no-such-folder/report.txt",error,sizeof(error)) && error[0],
          "invalid directory gives error");

    /* Verify: argument order is irrelevant. */
    puts("\nAFTER HOURS / Verdicts and spoiler protection");
    check(tle_game_submit_accusation(&game,2,reordered,3)==TLE_ACTION_OK &&
          game.report.outcome==TLE_CORRECT_STRONG,"argument order is irrelevant");

    /* Verify: wrong suspect verdict. */
    check(tle_game_submit_accusation(&game,1,strong,3)==TLE_ACTION_OK &&
          game.report.outcome==TLE_INCORRECT_SUSPECT,"wrong suspect verdict");

    /* Declare or initialize the local/shared value used by the following operations. */
    char failed_report[8192];

    /* Verify: incorrect report withholds the answer key. */
    check(tle_report_format(&game.report,failed_report,sizeof(failed_report))>0 &&
          strstr(failed_report,"CASE STILL OPEN") && !strstr(failed_report,"CASE EXPLANATION") &&
          !strstr(failed_report,"REQUIRED ARGUMENTS"),"incorrect report withholds the answer key");

    /* Verify: incomplete reasoning yields weak verdict. */
    check(tle_game_submit_accusation(&game,2,weak,2)==TLE_ACTION_OK &&
          game.report.outcome==TLE_CORRECT_WEAK,"incomplete reasoning yields weak verdict");

    /* Verify: weak report withholds the case solution. */
    check(tle_report_format(&game.report,failed_report,sizeof(failed_report))>0 &&
          strstr(failed_report,"CASE STILL OPEN") && !strstr(failed_report,"CASE EXPLANATION"),
          "weak report withholds the case solution");

    /* Verify: open report does not reveal suspect correctness or computed interpretations. */
    check(strstr(failed_report,"Result: Case remains open") && !strstr(failed_report,"Correct suspect") &&
          !strstr(failed_report,"Incorrect suspect") && !strstr(failed_report,"Evaluation:"),
          "open report does not reveal suspect correctness or computed interpretations");

    /* Declare or initialize the local/shared value used by the following operations. */
    TleReportSnapshot alternate_outcome=game.report;

    /* Update this named field in the current structure; the right-hand side supplies the new value. */
    alternate_outcome.outcome=TLE_INCORRECT_SUSPECT;

    /* Declare or initialize the local/shared value used by the following operations. */
    char alternate_report[8192];

    /* Verify: weak and wrong outcomes have identical public feedback for the same submission. */
    check(tle_report_format(&alternate_outcome,alternate_report,sizeof(alternate_report))>0 &&
          strcmp(alternate_report,failed_report)==0,"weak and wrong outcomes have identical public feedback for the same submission");

    /* Verify: strong report includes the epilogue. */
    check(strstr(text,"CASE CLOSED") && strstr(text,"You return the folder to the archive"),"strong report includes the epilogue");

    /* Validate a link, revise an existing claim/evidence pair or append a new one, and invalidate the old report. */
    tle_game_put_link(&game,(TleLink){102,202,TLE_SUPPORTS});

    /* Verify: editing a link invalidates current export. */
    puts("\nAFTER HOURS / Report invalidation");
    check(!game.report_ready,"editing a link invalidates current export");

    /* Verify: invalidated report cannot overwrite a file. */
    check(!tle_report_save(&game,path,error,sizeof(error)),"invalidated report cannot overwrite a file");

    /* Verify: incorrect selected interpretation weakens verdict. */
    check(tle_game_submit_accusation(&game,2,strong,3)==TLE_ACTION_OK &&
          game.report.outcome==TLE_CORRECT_WEAK,"incorrect selected interpretation weakens verdict");

    /* Verify: older snapshot stays unchanged after edits. */
    check(tle_report_format(&snapshot,readback,(size_t)length+1)==length && strcmp(text,readback)==0,
          "older snapshot stays unchanged after edits");

    /* Select a catalog case and reset links, reveal state and report state for that investigation. */
    tle_game_select_case(&game,1);

    /* Verify: switching case clears play state. */
    check(!game.report_ready && !game.reveal_unlocked && game.link_count==0,"switching case clears play state");
    free(text);free(readback);remove(path);             /* Release heap storage. Remove the temporary file. */

    /* Print a test result or diagnostic. */
    printf("\n%d failure(s). Host flow checks use the C test adapter, not production NASM.\n",failures);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return failures ? 1 : 0;
}                                                       /* End main(). */
