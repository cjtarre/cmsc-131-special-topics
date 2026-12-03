#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "report.h"
static int failures;
static void check(int ok,const char *name)
{
    printf("%s %s\n",ok ? "PASS" : "FAIL",name);
    failures+=!ok;
}
int main(void)
{
    TleGame game,before;
    TleReportSnapshot snapshot;
    char error[200];
    char small[8];
    char *text;
    char *readback;
    int length;
    FILE *file;
    size_t strong[]={1,2,3},reordered[]={3,1,2},weak[]={0,1},duplicate[]={1,1};
    const char *path="build/test-case-report.txt";
    check(tle_case_validate(&tle_after_hours,error,sizeof(error))==TLE_CASE_READY,"After Hours data validates");
    const TleCaseContent *case_content=tle_after_hours.content;
    check(case_content->guide!=NULL && case_content->guide->first_claim_id==101 &&
          case_content->guide->first_evidence_id==201,"guide points to the first clue and statement");
    check(tle_case_claim(&tle_after_hours,102,0)==NULL && tle_case_evidence(&tle_after_hours,202,0)==NULL,
          "later suspect and incident evidence stay out of the opening");
    check(tle_case_dialogue(&tle_after_hours,1)!=NULL && tle_case_dialogue(&tle_after_hours,2)!=NULL &&
          tle_case_dialogue(&tle_after_hours,3)!=NULL,"each suspect has a scripted reply");
    check(tle_case_dialogue(NULL,1)==NULL && tle_case_dialogue(&tle_after_hours,99)==NULL,
          "dialogue lookup rejects missing cases and unknown suspects");
    TleCaseInfo changed=tle_after_hours;
    TleCaseContent changed_content=*case_content;
    TleDialogue changed_dialogues[3];
    memcpy(changed_dialogues,case_content->dialogues,sizeof(changed_dialogues));
    changed.content=&changed_content;changed_content.dialogues=changed_dialogues;
    changed_dialogues[1].suspect_id=changed_dialogues[0].suspect_id;
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"duplicate suspect dialogues rejected");
    changed_dialogues[1]=case_content->dialogues[1];changed_content.dialogue_count=2;
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"partial dialogue roster rejected");
    changed_content.dialogue_count=3;changed_dialogues[1].response="";
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"empty dialogue reply rejected");
    changed_content=*case_content;changed_content.dialogues=NULL;
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"dialogue pointer and count must agree");
    changed_content=*case_content;
    TleCaseGuide changed_guide=*case_content->guide;
    changed_content.guide=&changed_guide;changed_guide.first_claim_id=103;
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"guide cannot start from a hidden claim");
    changed_guide=*case_content->guide;changed_guide.hook="";
    check(tle_case_validate(&changed,error,sizeof(error))==TLE_CASE_INVALID,"guide requires an opening hook");
    tle_game_init(&game);
    check(tle_game_select_case(&game,0),"start After Hours");
    check(!tle_game_put_link(&game,(TleLink){103,203,TLE_SUPPORTS}),"hidden follow-up link rejected");
    check(!tle_game_put_link(&game,(TleLink){999,201,TLE_SUPPORTS}),"unknown claim rejected");
    check(tle_game_put_link(&game,(TleLink){101,201,TLE_SUPPORTS}),"store an incorrect theory");
    before=game;
    check(tle_game_try_reveal(&game)==TLE_ACTION_INVALID && memcmp(&game,&before,sizeof(game))==0,
          "wrong interpretation does not unlock reveal or mutate state");
    tle_game_put_link(&game,(TleLink){101,201,TLE_CONTRADICTS});
    check(tle_game_try_reveal(&game)==TLE_ACTION_OK && game.reveal_unlocked,"correct link unlocks follow-up");
    before=game;
    check(tle_game_try_reveal(&game)==TLE_ACTION_OK && memcmp(&game,&before,sizeof(game))==0,
          "repeated follow-up does not duplicate or reset state");
    TleEvaluatedLink audit;
    check(tle_game_evaluate_link(&game,(TleLink){105,205,TLE_CONTRADICTS},&audit)==TLE_ACTION_OK &&
          audit.computed==TLE_CONTRADICTS && audit.interpretation_correct,
          "audit recipient record contradicts the written recipient denial");
    check(tle_game_put_link(&game,(TleLink){102,202,TLE_CONTRADICTS}),"Sam contradiction");
    check(tle_game_put_link(&game,(TleLink){103,203,TLE_SUPPORTS}),"Alex alibi");
    check(tle_game_put_link(&game,(TleLink){104,204,TLE_SUPPORTS}),"Jamie alibi");
    check(tle_game_submit_accusation(&game,2,duplicate,2)==TLE_ACTION_INVALID,"duplicate argument rejected");
    check(tle_game_submit_accusation(&game,99,strong,3)==TLE_ACTION_INVALID,"unknown suspect rejected");
    check(tle_game_submit_accusation(&game,2,strong,3)==TLE_ACTION_OK &&
          game.report_ready && game.report.outcome==TLE_CORRECT_STRONG,"strong argument commits report");
    check(strstr(case_content->solution,"9:56")!=NULL && strstr(case_content->solution,"E205")!=NULL &&
          strstr(case_content->solution,"E203")!=NULL,"solution ties the attack, motive, and alibis to available records");
    snapshot=game.report;
    length=tle_report_format(&snapshot,NULL,0);
    check(length>0,"report size query");
    text=malloc((size_t)length+1);
    readback=malloc((size_t)length+1);
    if (text==NULL || readback==NULL) { free(text);free(readback);return 1; }
    check(tle_report_format(&snapshot,text,(size_t)length+1)==length &&
          strstr(text,"Sam Cruz")!=NULL && strstr(text,"Included")!=NULL,"report includes verdict and argument");
    memset(small,'x',sizeof(small));
    check(tle_report_format(&snapshot,small,sizeof(small))==length && small[sizeof(small)-1]=='\0',
          "small report buffer terminates and reports full size");
    check(tle_report_save(&game,path,error,sizeof(error)),"save report atomically");
    file=fopen(path,"rb");
    if (file!=NULL) {
        size_t count=fread(readback,1,(size_t)length,file);
        readback[count]='\0';
        check(count==(size_t)length && strcmp(text,readback)==0,"file matches formatted snapshot");
        fclose(file);
    } else { check(0,"saved file opens"); }
    check(tle_report_save(&game,path,error,sizeof(error)),"replace existing report");
    check(!tle_report_save(&game,"build/no-such-folder/report.txt",error,sizeof(error)) && error[0],
          "invalid directory gives error");
    check(tle_game_submit_accusation(&game,2,reordered,3)==TLE_ACTION_OK &&
          game.report.outcome==TLE_CORRECT_STRONG,"argument order is irrelevant");
    check(tle_game_submit_accusation(&game,1,strong,3)==TLE_ACTION_OK &&
          game.report.outcome==TLE_INCORRECT_SUSPECT,"wrong suspect verdict");
    check(tle_game_submit_accusation(&game,2,weak,2)==TLE_ACTION_OK &&
          game.report.outcome==TLE_CORRECT_WEAK,"incomplete reasoning yields weak verdict");
    tle_game_put_link(&game,(TleLink){102,202,TLE_SUPPORTS});
    check(!game.report_ready,"editing a link invalidates current export");
    check(!tle_report_save(&game,path,error,sizeof(error)),"invalidated report cannot overwrite a file");
    check(tle_game_submit_accusation(&game,2,strong,3)==TLE_ACTION_OK &&
          game.report.outcome==TLE_CORRECT_WEAK,"incorrect selected interpretation weakens verdict");
    check(tle_report_format(&snapshot,readback,(size_t)length+1)==length && strcmp(text,readback)==0,
          "older snapshot stays unchanged after edits");
    tle_game_select_case(&game,1);
    check(!game.report_ready && !game.reveal_unlocked && game.link_count==0,"switching case clears play state");
    free(text);free(readback);remove(path);
    printf("\n%d failure(s). Host flow checks use the C test adapter, not production NASM.\n",failures);
    return failures ? 1 : 0;
}
