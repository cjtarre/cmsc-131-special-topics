/* The Win32/GDI shell. Helpers read game data, drawing functions show screens, action()
 * handles choices, and wndproc/WinMain receive Windows events.
 */
/* The Last Entry: Figma-style Win32/GDI shell connected to the production game.
   Reuses the earlier GUI prototype's layout; case data and outcomes come from core. */
/* Begin a compile-time guard: include/build this block only when the named macro is absent. */
#ifndef UNICODE

/* Define UNICODE for later compilation; uses of the name expand to the value/body below. */
#define UNICODE
#endif                                                  /* End this compile-time branch or include guard. */

/* Begin a compile-time guard: include/build this block only when the named macro is absent. */
#ifndef _UNICODE

/* Define _UNICODE for later compilation; uses of the name expand to the value/body below. */
#define _UNICODE
#endif                                                  /* End this compile-time branch or include guard. */

/* Define WIN32_LEAN_AND_MEAN for later compilation; uses of the name expand to the value/body below. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>                                    /* Import windows.h needed by this file. */
#include <windowsx.h>                                   /* Import windowsx.h needed by this file. */
#include <commdlg.h>                                    /* Import commdlg.h needed by this file. */
#include <wchar.h>                                      /* Import wchar.h needed by this file. */
#include <wctype.h>                                     /* Import wctype.h needed by this file. */
#include <stdio.h>                                      /* Import stdio.h needed by this file. */
#include <stdlib.h>                                     /* Import stdlib.h needed by this file. */
#include "game.h"                                       /* Import game.h needed by this file. */
#include "report.h"                                     /* Import report.h needed by this file. */
#include "tle_features.h"                               /* Import tle_features.h needed by this file. */
/* Define W for later compilation; uses of the name expand to the value/body below. */
#define W 1440
/* Define H for later compilation; uses of the name expand to the value/body below. */
#define H 900

/* Define MAX_HITS for later compilation; uses of the name expand to the value/body below. */
#define MAX_HITS 180

/* Define FOLDER_TIMER for later compilation; uses of the name expand to the value/body below. */
#define FOLDER_TIMER 1

/* Define STAMP_TIMER for later compilation; uses of the name expand to the value/body below. */
#define STAMP_TIMER 2

/* Define INVESTIGATION_TICK for later compilation; uses of the name expand to the value/body below. */
#define INVESTIGATION_TICK 3

/* Start a structure type: these named fields travel together. */
typedef struct { RECT bounds; int action; } Hit;

/* Declare or initialize the local/shared value used by the following operations. */
static Hit hits[MAX_HITS];

/* Declare or initialize the local/shared value used by the following operations. */
static int hit_count,hot=-1,keyboard_focus=-1;
/* Declare or initialize the local/shared value used by the following operations. */
static HDC dc;
/* Declare or initialize the local/shared value used by the following operations. */
static HWND hwnd;

/* Declare or initialize the local/shared value used by the following operations. */
static HFONT fonts[2][2][101];

/* Declare or initialize the local/shared value used by the following operations. */
static float scale=1.0f;

/* Declare or initialize the local/shared value used by the following operations. */
static int offset_x,offset_y,folder_progress=100;

/* Declare or initialize the local/shared value used by the following operations. */
static TleGame game;

/* Declare or initialize the local/shared value used by the following operations. */
static uint64_t session_id,started_ms;

/* Declare or initialize the local/shared value used by the following operations. */
static int display_size=18;

/* Declare or initialize the local/shared value used by the following operations. */
static const COLORREF C_BG=RGB(17,23,25), C_TOP=RGB(21,29,31);

/* Declare or initialize the local/shared value used by the following operations. */
static const COLORREF C_SIDE=RGB(23,32,35), C_PANEL=RGB(30,41,44);

/* Declare or initialize the local/shared value used by the following operations. */
static const COLORREF C_PANEL2=RGB(36,48,52), C_EDGE=RGB(53,68,70);

/* Declare or initialize the local/shared value used by the following operations. */
static const COLORREF C_GOLD=RGB(211,178,124);

/* Declare or initialize the local/shared value used by the following operations. */
static const COLORREF C_WHITE=RGB(243,239,231), C_MUTED=RGB(163,177,176);

/* Declare or initialize the local/shared value used by the following operations. */
static const COLORREF C_MINT=RGB(147,203,181);

/* Declare or initialize the local/shared value used by the following operations. */
static const COLORREF C_PAPER=RGB(236,228,212), C_INK=RGB(40,43,42);

/* Declare or initialize the local/shared value used by the following operations. */
static const COLORREF C_FOLDER=RGB(142,111,68), C_FOLDER_LIGHT=RGB(169,134,83);

/* Declare or initialize the local/shared value used by the following operations. */
static int high_contrast;

/* Declare or initialize the local/shared value used by the following operations. */
static HICON game_small_icon,game_large_icon;

/* Declare or initialize the local/shared value used by the following operations. */
static int hint_open;

/* Declare or initialize the local/shared value used by the following operations. */
static HWND active_tool_modal;
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_DISPLAY

/* Declare or initialize the local/shared value used by the following operations. */
static int display_open,display_dropdown;

/* Declare or initialize the local/shared value used by the following operations. */
static TleDisplayDraft display_draft;
#endif                                                  /* End this compile-time branch or include guard. */
/* Cache by case and person, not just person ID. ID 0 is a UI-only victim slot. */
/* Define PORTRAIT_CASE_COUNT for later compilation; uses of the name expand to the value/body below. */
#define PORTRAIT_CASE_COUNT 3

/* Define PORTRAIT_PERSON_COUNT for later compilation; uses of the name expand to the value/body below. */
#define PORTRAIT_PERSON_COUNT 4

/* Define PORTRAIT_SLOT_COUNT for later compilation; uses of the name expand to the value/body below. */
#define PORTRAIT_SLOT_COUNT (PORTRAIT_CASE_COUNT * PORTRAIT_PERSON_COUNT)

/* Declare or initialize the local/shared value used by the following operations. */
static HBITMAP portrait_cache[PORTRAIT_SLOT_COUNT];

/* Declare or initialize the local/shared value used by the following operations. */
static int portrait_attempted[PORTRAIT_SLOT_COUNT];
/* Evidence images are optional presentation assets, never evaluation inputs. */
/* Define EVIDENCE_ASSET_COUNT for later compilation; uses of the name expand to the value/body below. */
#define EVIDENCE_ASSET_COUNT 21

/* Declare or initialize the local/shared value used by the following operations. */
static HBITMAP evidence_asset_cache[EVIDENCE_ASSET_COUNT];

/* Declare or initialize the local/shared value used by the following operations. */
static int evidence_asset_attempted[EVIDENCE_ASSET_COUNT];

/* Declare or initialize the local/shared value used by the following operations. */
static int evidence_text_mode;

/* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
enum View { V_HOME,V_FOLDER_CLOSED,V_FOLDER_OPEN,V_MEMO,V_CASES,V_BRIEF,

 /* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
 V_ARCHIVE,V_ANALYSIS,V_SUSPECTS,V_RESPONSE,V_ACCUSATION,V_REPORT,V_HELP,V_UNAVAILABLE,V_LINKS,V_ENDING,V_STORY };

/* Declare or initialize the local/shared value used by the following operations. */
static enum View view=V_HOME;

/* Define/use a shared evidence-classification value; these codes must agree with NASM. */
static int evidence,claim,interpretation=TLE_CONTRADICTS,suspect;

/* Declare or initialize the local/shared value used by the following operations. */
static size_t evidence_page,claim_page,link_page;

/* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
enum LinkStep { LINK_EVIDENCE,LINK_COMPARE,LINK_SAVED };

/* Declare or initialize the local/shared value used by the following operations. */
static enum LinkStep link_step=LINK_EVIDENCE;

/* Declare or initialize the local/shared value used by the following operations. */
static int evidence_chosen,statement_chosen,interpretation_chosen;

/* Declare or initialize the local/shared value used by the following operations. */
static TleLink last_saved_link;

/* Declare or initialize the local/shared value used by the following operations. */
static int last_saved_valid;

/* Declare or initialize the local/shared value used by the following operations. */
static int editing_from_findings;

/* Declare or initialize the local/shared value used by the following operations. */
static int selected[TLE_MAX_LINKS];

/* Declare or initialize the local/shared value used by the following operations. */
static int report_scroll,report_max;

/* Declare or initialize the local/shared value used by the following operations. */
static int32_t dialogue_person_id;

/* Declare or initialize the local/shared value used by the following operations. */
static const TleDialogue *active_dialogue;

/* Declare or initialize the local/shared value used by the following operations. */
static int dialogue_is_reveal;

/* Declare or initialize the local/shared value used by the following operations. */
static int intro_review_needed;

/* Declare or initialize the local/shared value used by the following operations. */
static uint64_t answered_questions;

/* Declare or initialize the local/shared value used by the following operations. */
static int active_question=-1;

/* Declare or initialize the local/shared value used by the following operations. */
static size_t interview_page;
/* Story-preview selection is independent of production findings. */
/* Declare or initialize the local/shared value used by the following operations. */
static size_t story_person;

/* Declare or initialize the local/shared value used by the following operations. */
static int story_question=-1;

/* Declare or initialize the local/shared value used by the following operations. */
static unsigned completed_cases;

/* Declare or initialize the local/shared value used by the following operations. */
static int stamp_progress=100;

/* Declare or initialize the local/shared value used by the following operations. */
static size_t ending_step;

/* Declare or initialize the local/shared value used by the following operations. */
static char board_notice[240];

/* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
enum Action {
 /* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
 A_NONE=0,A_START,A_MENU,A_FOLDER_OPEN,A_FOLDER_CLOSE,A_READ_MEMO,A_CASES,A_BRIEF,

 /* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
 A_INVESTIGATE,A_ANALYSIS,A_SUSPECTS,A_RESPONSE,A_ACCUSATION,A_REPORT,A_HELP,A_HINT,

 /* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
 A_UNAVAILABLE,A_OPEN_REPORT,A_WIZARD_NEXT,A_WIZARD_BACK,A_NEW_LINK,A_ANALYZE_RECORD,A_EDIT_LINK,A_SAVE_LINK,A_ASK,A_MANAGE,A_REMOVE,A_EXPORT,A_EPREV,A_ENEXT,

 /* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
 A_CPREV,A_CNEXT,A_LPREV,A_LNEXT,A_RUP,A_RDOWN,A_SEARCH,A_NOTEBOOK,A_DISPLAY,A_TIMER,

 /* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
 A_DISPLAY_X,A_DISPLAY_CANCEL,A_DISPLAY_APPLY,A_DISPLAY_DEFAULTS,A_DISPLAY_CONTRAST,A_DISPLAY_SIZE,A_DISPLAY_SMALL,A_DISPLAY_NORMAL,A_DISPLAY_LARGE,A_HINT_X,A_HINT_CLOSE,A_TIMER_PAUSE,A_ENDING,A_RETRY,A_COMPARE_ACCOUNT,A_REVISE_SAVED,A_MEET_OTHERS,A_QPREV,A_QNEXT,A_EVIDENCE_VIEW,A_ENDING_NEXT,A_ENDING_BACK,A_ENDING_REPLAY,

 /* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
 A_EVIDENCE_BASE=1000,A_CLAIM_BASE=2000,A_INTERPRET_BASE=3000,

 /* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
 A_SUSPECT_BASE=4000,A_LINK_BASE=5000,A_CASE_BASE=6000,A_QUESTION_BASE=7000,A_TOPIC_BASE=8000,

 /* Define/use the shell's named view/action IDs; these are UI state, not evidence records. */
 A_DISPLAY_PIXEL_BASE=10000,A_STORY_PERSON_BASE=9000,A_STORY_QUESTION_BASE=9100
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
static const wchar_t *interp_names[]={L"SUPPORTS",L"CONTRADICTS",L"INSUFFICIENT"};

/* Declare refresh so other code can call it with this signature. Sync the floating
 * Search to the current investigation and request a non-erasing repaint.
 */
static void refresh(void);

/* Declare apply_display so other code can call it with this signature. Apply clamped
 * text-size/contrast preferences and clear outdated cached fonts.
 */
static void apply_display(int size,int contrast);

/* Declare change_view so other code can call it with this signature. Change the
 * screen while applying its navigation and selection-preservation rules.
 */
static void change_view(enum View next);

/* Declare action so other code can call it with this signature. Dispatch action IDs
 * into navigation, interview, finding, tool, report and ending behavior.
 */
static void action(int a);

/* Declare followup_person_id so other code can call it with this signature. Resolve
 * the suspect attached to the first reveal requirement.
 */
static int32_t followup_person_id(void);

/* Declare wizard_next so other code can call it with this signature. Advance only
 * when the current draft has its required selection.
 */
static int wizard_next(void);

/* Declare wizard_reset so other code can call it with this signature. Clear the unsaved comparison draft and editing origin. */
static void wizard_reset(void);

/* Declare wizard_save so other code can call it with this signature. Save or revise
 * the reviewed finding, then show the saved state.
 */
static int wizard_save(void);

/* wide()
 * Convert UTF-8 application text to wide characters for Win32/GDI drawing.
 */
/* Function signature: the types show what enters and what this function returns. */
static const wchar_t *wide(const char *text) {
 /* Declare or initialize the local/shared value used by the following operations. */
 static wchar_t slots[16][4096];static unsigned slot;

 /* Declare or initialize the local/shared value used by the following operations. */
 wchar_t *out=slots[(slot++)%16];

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!text){out[0]=0;return out;}

 /* Check identifiers or bounds before using the selected item. */
 if(!MultiByteToWideChar(CP_UTF8,0,text,-1,out,4096)){
  /* Convert UTF-8/narrow text into wide characters. */
  MultiByteToWideChar(CP_UTF8,0,text,4000,out,4000);out[4000]=0;
 }                                                      /* Close the preceding block. */

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return out;
}                                                       /* End wide(). */

/* content()
 * Return active compiled case content, or NULL when no case is active.
 */
/* Function signature: the types show what enters and what this function returns. */
static const TleCaseContent *content(void){return game.active_case?game.active_case->content:NULL;}

/* story_preview()
 * Return presentation-only preview data for an unfinished case when available.
 */
/* Function signature: the types show what enters and what this function returns. */
static const TleCaseStory *story_preview(void){
 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return game.active_case && !content()?game.active_case->story:NULL;
}                                                       /* End story_preview(). */

/* story_suspect()
 * Read the selected person from the optional story preview.
 */
/* Function signature: the types show what enters and what this function returns. */
static const TleSuspect *story_suspect(void){
 /* Return presentation-only preview data for an unfinished case when available. */
 const TleCaseStory *s=story_preview();

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return s && story_person<s->suspect_count?&s->suspects[story_person]:NULL;
}                                                       /* End story_suspect(). */

/* story_answer()
 * Find the selected scripted answer in the optional story preview.
 */
/* Function signature: the types show what enters and what this function returns. */
static const TleDialogue *story_answer(void){
 /* Return presentation-only preview data for an unfinished case when available. Read
  * the selected person from the optional story preview.
  */
 const TleCaseStory *s=story_preview();const TleSuspect *p=story_suspect();

 /* Check the required handle/pointer/state before taking this branch. This line also takes the shown early return. */
 if(!s || !p || story_question<0 || (size_t)story_question>=s->interview_count)return NULL;

 /* Declare or initialize the local/shared value used by the following operations. */
 const TleDialogue *q=&s->interviews[story_question];

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return q->suspect_id==p->id?q:NULL;
}                                                       /* End story_answer(). */

/* question_available()
 * Check reveal state before showing this interview question.
 */
/* Function signature: the types show what enters and what this function returns. */
static int question_available(size_t i){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return c && i<c->question_count && (!c->questions[i].reveal_only || game.reveal_unlocked);
}                                                       /* End question_available(). */

/* question_answered()
 * Read the answered-question bit for the selected question index.
 */
/* Function signature: the types show what enters and what this function returns. */
static int question_answered(size_t i){
 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return question_available(i) && ((answered_questions & (UINT64_C(1)<<i)) || content()->questions[i].recorded_on_reveal);
}                                                       /* End question_answered(). */

/* claim_discovered()
 * Check whether the player has collected this statement through the interview flow.
 */
/* Function signature: the types show what enters and what this function returns. */
static int claim_discovered(int32_t id){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Use the reveal state to decide whether this path is available. This line also takes the shown early return. */
 if(!tle_case_claim(game.active_case,id,game.reveal_unlocked))return 0;

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(size_t i=0;i<c->question_count;i++)if(c->questions[i].claim_id==id)return question_answered(i);

 /* Return one according to this function's contract, usually a successful check or handled dialog event. */
 /* cases without interactive question data retain their normal flow */
 return 1;
}                                                       /* End claim_discovered(). */

/* topic_available()
 * Check whether a prepared evidence discussion is available from the current findings.
 */
/* Function signature: the types show what enters and what this function returns. */
static int topic_available(size_t i){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Check that the required context/data is present before using it. This line also takes the shown early return. */
 if(!c || i>=c->link_dialogue_count || !game.reveal_unlocked)return 0;

 for(size_t j=0;j<game.link_count;j++)                  /* Walk the saved findings currently in use. */

  /* Check identifiers or bounds before using the selected item. */
  if(game.links[j].claim_id==c->link_dialogues[i].link.claim_id &&
     game.links[j].evidence_id==c->link_dialogues[i].link.evidence_id)return 1;

 /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
 return 0;
}                                                       /* End topic_available(). */
/* Start a structure type: these named fields travel together. */
typedef struct {
 /* Declare or initialize the local/shared value used by the following operations. */
 const char *text;
 /* Declare or initialize the local/shared value used by the following operations. */
 int action;
 /* Declare or initialize the local/shared value used by the following operations. */
 int asked;
 /* Declare or initialize the local/shared value used by the following operations. */
 int active;
/* Finish this typedef and give the structure/enum its reusable type name. */
} InterviewChoice;

/* interview_choices()
 * Build a page of available questions and evidence discussions for the selected suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static size_t interview_choices(const TleSuspect *p, size_t start, InterviewChoice *out, size_t capacity){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();size_t total=0,used=0;

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!c || !p)return 0;

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(size_t i=0;i<c->question_count;i++)if(question_available(i) && c->questions[i].dialogue.suspect_id==p->id){
  /* Check storage limits before reading or writing this amount. */
  if(total>=start && used<capacity){out[used++]=(InterviewChoice){c->questions[i].dialogue.question,A_QUESTION_BASE+(int)i,question_answered(i),active_question==(int)i};}

  /* Update the value or counter shown; later checks/drawing use the updated state. */
  total++;
 }                                                      /* Close the preceding block. */

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(size_t i=0;i<c->link_dialogue_count;i++)if(topic_available(i) && c->link_dialogues[i].dialogue.suspect_id==p->id){
  /* Check storage limits before reading or writing this amount. */
  if(total>=start && used<capacity){out[used++]=(InterviewChoice){c->link_dialogues[i].dialogue.question,A_TOPIC_BASE+(int)i,0,0};}

  /* Update the value or counter shown; later checks/drawing use the updated state. */
  total++;
 }                                                      /* Close the preceding block. */

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return total;
}                                                       /* End interview_choices(). */

/* evidence_count()
 * Count the evidence cards currently visible under the reveal rules.
 */
/* Function signature: the types show what enters and what this function returns. */
static size_t evidence_count(void){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();size_t n=0;

 /* Check identifiers or bounds before using the selected item. */
 if(c)for(size_t i=0;i<c->evidence_count;i++)

  /* Use the reveal state to decide whether this path is available. */
  if(tle_case_evidence(game.active_case,c->evidence[i].record.id,game.reveal_unlocked))n++;

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return n;
}                                                       /* End evidence_count(). */

/* claim_count()
 * Count the statements actually collected by the player.
 */
/* Function signature: the types show what enters and what this function returns. */
static size_t claim_count(void){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();size_t n=0;

 /* Choose this branch according to the condition shown below. */
 if(c)for(size_t i=0;i<c->claim_count;i++)

  /* Check identifiers or bounds before using the selected item. */
  if(claim_discovered(c->claims[i].record.id))n++;

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return n;
}                                                       /* End claim_count(). */

/* evidence_at()
 * Convert a visible row index into its evidence card without treating the row as a stable record ID.
 */
/* Function signature: the types show what enters and what this function returns. */
static const TleEvidenceCard *evidence_at(size_t index){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();size_t n=0;

 /* Check identifiers or bounds before using the selected item. */
 if(c)for(size_t i=0;i<c->evidence_count;i++){
  /* Look up evidence and hide reveal-only evidence before the reveal. */
  const TleEvidenceCard *e=tle_case_evidence(game.active_case,c->evidence[i].record.id,game.reveal_unlocked);

  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(e && n++==index)return e;
 }                                                      /* Close the preceding block. */
 return NULL;                                           /* Return no matching object; the caller must handle NULL. */
}                                                       /* End evidence_at(). */

/* claim_at()
 * Convert a collected-statement row index into its claim card.
 */
/* Function signature: the types show what enters and what this function returns. */
static const TleClaimCard *claim_at(size_t index){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();size_t n=0;

 /* Choose this branch according to the condition shown below. */
 if(c)for(size_t i=0;i<c->claim_count;i++){
  /* Look up a claim and hide reveal-only claims before the reveal. */
  const TleClaimCard *c1=tle_case_claim(game.active_case,c->claims[i].record.id,game.reveal_unlocked);

  /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
  if(c1 && claim_discovered(c1->record.id) && n++==index)return c1;
 }                                                      /* Close the preceding block. */
 return NULL;                                           /* Return no matching object; the caller must handle NULL. */
}                                                       /* End claim_at(). */

/* person()
 * Return the currently selected suspect, with an index bound check.
 */
/* Function signature: the types show what enters and what this function returns. */
static const TleSuspect *person(void){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return c && suspect>=0 && (size_t)suspect<c->suspect_count?&c->suspects[suspect]:NULL;
}                                                       /* End person(). */

/* intro_active()
 * Check whether the guided opening still precedes the first reveal.
 */
/* Function signature: the types show what enters and what this function returns. */
static int intro_active(void){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();return c && c->guide && !game.reveal_unlocked;
}                                                       /* End intro_active(). */

/* claim_speaker()
 * Resolve the human speaker, including identity topics whose subject ID is a document or credential.
 */
/* Function signature: the types show what enters and what this function returns. */
static int32_t claim_speaker(const TleClaimCard *claim_card){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Check identifiers or bounds before using the selected item. */
 if(c && claim_card->record.kind==TLE_IDENTITY)

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(size_t i=0;i<c->link_dialogue_count;i++)

   /* Check identifiers or bounds before using the selected item. */
   if(c->link_dialogues[i].link.claim_id==claim_card->record.id)

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return c->link_dialogues[i].dialogue.suspect_id;

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return claim_card->record.person_id;
}                                                       /* End claim_speaker(). */
/* Readiness measures exploration, not the answer key or link correctness. */

/* can_accuse()
 * Check exploration readiness, suspect coverage and distinct records; this does not grade the final answer.
 */
/* Function signature: the types show what enters and what this function returns. */
static int can_accuse(void){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!c || intro_active() || game.link_count<TLE_MIN_ARGUMENT_LINKS)return 0;

 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(!c->guide)return 1;

 /* Declare or initialize the local/shared value used by the following operations. */
 size_t covered=0,records=0;

 /* Declare or initialize the local/shared value used by the following operations. */
 int32_t seen_evidence[TLE_MAX_LINKS];

 /* Walk the suspect roster rather than assuming IDs equal row positions. */
 for(size_t i=0;i<c->suspect_count;i++){
  for(size_t j=0;j<game.link_count;j++){                /* Walk the saved findings currently in use. */
   /* Look up a claim and hide reveal-only claims before the reveal. */
   const TleClaimCard *cl=tle_case_claim(game.active_case,game.links[j].claim_id,game.reveal_unlocked);

   /* Use the reveal state to decide whether this path is available. */
   if(cl && cl->reveal_only && (game.active_case!=&tle_after_hours || cl->record.kind!=TLE_IDENTITY) && claim_speaker(cl)==c->suspects[i].id){covered++;break;}
  }                                                     /* Close the preceding block. */
 }                                                      /* Close the preceding block. */
 for(size_t i=0;i<game.link_count;i++){                 /* Walk the saved findings currently in use. */
  /* Look up a claim and hide reveal-only claims before the reveal. */
  const TleClaimCard *cl=tle_case_claim(game.active_case,game.links[i].claim_id,game.reveal_unlocked);

  /* Look up evidence and hide reveal-only evidence before the reveal. */
  const TleEvidenceCard *ev=tle_case_evidence(game.active_case,game.links[i].evidence_id,game.reveal_unlocked);

  /* Use the reveal state to decide whether this path is available. */
  if(!cl || !cl->reveal_only || (game.active_case==&tle_after_hours && cl->record.kind==TLE_IDENTITY) || !ev || !ev->reveal_only)continue;

  /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
  size_t j=0;while(j<records && seen_evidence[j]!=ev->record.id)j++;

  /* Check identifiers or bounds before using the selected item. */
  if(j==records)seen_evidence[records++]=ev->record.id;
 }                                                      /* Close the preceding block. */

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return covered==c->suspect_count && records>=c->suspect_count;
}                                                       /* End can_accuse(). */

/* accusation_readiness_hint()
 * Explain which investigation work is still needed before accusation preparation.
 */
/* Function signature: the types show what enters and what this function returns. */
static const char *accusation_readiness_hint(void){
 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(intro_active())return "Follow the first lead before preparing an accusation.";

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(game.active_case==&tle_after_hours)return "Test each suspect's later account of that evening. Use at least three different records from the expanded file.";

 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(content() && content()->guide)return "Test each suspect's later account with distinct records from the expanded file.";

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return "Create at least two evidence links before preparing an accusation.";
}                                                       /* End accusation_readiness_hint(). */

/* outcome_heading()
 * Choose the visible outcome heading from the report result.
 */
/* Function signature: the types show what enters and what this function returns. */
static const wchar_t *outcome_heading(TleOutcome outcome){
 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return outcome==TLE_CORRECT_STRONG?L"Case Closed":L"The Case Remains Open";
}                                                       /* End outcome_heading(). */

/* open_case_guidance()
 * Return neutral advice for a case that has not been closed.
 */
/* Function signature: the types show what enters and what this function returns. */
static const wchar_t *open_case_guidance(void){
 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return L"The submitted findings are not sufficient to close this case.\n\nBefore resubmitting, consider:\n- Where was each suspect during the incident?\n- Which statements do the records support or contradict?\n- Does your argument account for other suspects?\n\nYour saved links are still available.";
}                                                       /* End open_case_guidance(). */

/* first_suspect_id()
 * Find the person attached to the guided opening claim.
 */
/* Function signature: the types show what enters and what this function returns. */
static int32_t first_suspect_id(void){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Look up a claim and hide reveal-only claims before the reveal. */
 const TleClaimCard *first=c && c->guide?tle_case_claim(game.active_case,c->guide->first_claim_id,0):NULL;

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return first?claim_speaker(first):0;
}                                                       /* End first_suspect_id(). */

/* first_interview_title()
 * Choose the opening interview heading from the case data.
 */
/* Function signature: the types show what enters and what this function returns. */
static const wchar_t *first_interview_title(void){
 /* Declare or initialize the local/shared value used by the following operations. */
 static wchar_t title_text[128];

 /* Look up a suspect by ID; return NULL if the case or ID is unavailable. Find the person attached to the guided opening claim. */
 const TleSuspect *p=tle_case_suspect(game.active_case,first_suspect_id());

 /* Convert UTF-8 application text to wide characters for Win32/GDI drawing. */
 wchar_t name[80];wcsncpy(name,p?wide(p->name):L"the suspect",79);name[79]=0;

 /* Choose this branch according to the condition shown below. */
 if(p){wchar_t *space=wcschr(name,L' ');if(space)*space=0;}

 swprintf(title_text,128,L"Interview %ls",name);        /* Format wide text within its buffer limit. */

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return title_text;
}                                                       /* End first_interview_title(). */

/* first_record_action()
 * Choose the action label that leads to the first required record.
 */
/* Function signature: the types show what enters and what this function returns. */
static const wchar_t *first_record_action(void){
 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return game.active_case==&tle_after_hours?L"EXAMINE ENTRY LOG":L"EXAMINE FIRST RECORD";
}                                                       /* End first_record_action(). */

/* first_account_collected()
 * Check whether the opening statement has been collected.
 */
/* Function signature: the types show what enters and what this function returns. */
static int first_account_collected(void){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return !c || !c->guide || claim_discovered(c->guide->first_claim_id);
}                                                       /* End first_account_collected(). */
/* The introductory interview is a tutorial: context questions count even
   when they do not add a formal statement to the Evidence Board. */

/* next_unasked_question()
 * Find another available question not yet answered for this suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static int next_unasked_question(const TleSuspect *p){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Choose this branch according to the condition shown below. */
 if(c && p)for(size_t i=0;i<c->question_count;i++)

  /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
  if(question_available(i) && c->questions[i].dialogue.suspect_id==p->id && !question_answered(i))return (int)i;

 /* Return this function's error/Pending code; interpret it using its own return contract. */
 return -1;
}                                                       /* End next_unasked_question(). */

/* interview_progress()
 * Count answered and available questions for a suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static size_t interview_progress(const TleSuspect *p,size_t *total){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();size_t answered=0;*total=0;

 /* Choose this branch according to the condition shown below. */
 if(c && p)for(size_t i=0;i<c->question_count;i++)

  /* Check identifiers or bounds before using the selected item. */
  if(question_available(i) && c->questions[i].dialogue.suspect_id==p->id){
   /* Read the answered-question bit for the selected question index. */
   (*total)++;if(question_answered(i))answered++;
  }                                                     /* Close the preceding block. */

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return answered;
}                                                       /* End interview_progress(). */

/* initial_interview_complete()
 * Check whether the opening interview prompts have been completed.
 */
/* Function signature: the types show what enters and what this function returns. */
static int initial_interview_complete(void){
 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!first_account_collected())return 0;

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!intro_active())return 1;

 /* Look up a suspect by ID; return NULL if the case or ID is unavailable. Find the person attached to the guided opening claim. */
 const TleSuspect *first=tle_case_suspect(game.active_case,first_suspect_id());

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return next_unasked_question(first)<0;
}                                                       /* End initial_interview_complete(). */

/* next_unheard_suspect()
 * Find a suspect who still has an available unanswered question.
 */
/* Function signature: the types show what enters and what this function returns. */
static int32_t next_unheard_suspect(void){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!c || !c->question_count)return 0;

 /* Walk the suspect roster rather than assuming IDs equal row positions. */
 for(size_t i=0;i<c->suspect_count;i++){
  /* Declare or initialize the local/shared value used by the following operations. */
  int collected=0;

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(size_t j=0;j<c->claim_count;j++)

   /* Use the reveal state to decide whether this path is available. */
   if(c->claims[j].reveal_only && c->claims[j].record.kind!=TLE_IDENTITY && claim_speaker(&c->claims[j])==c->suspects[i].id && claim_discovered(c->claims[j].record.id))collected=1;

  /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
  if(!collected)return c->suspects[i].id;
 }                                                      /* Close the preceding block. */

 /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
 return 0;
}                                                       /* End next_unheard_suspect(). */

/* notice()
 * Store a bounded feedback message for the next screen redraw.
 */
/* Function signature: the types show what enters and what this function returns. */
static void notice(const char *message){
 /* Format narrow text within its buffer limit. Sync the floating Search to the
  * current investigation and request a non-erasing repaint.
  */
 snprintf(board_notice,sizeof(board_notice),"%s",message?message:"");refresh();
}                                                       /* End notice(). */

/* current_objective()
 * Choose the journal objective that matches the current investigation stage.
 */
/* Function signature: the types show what enters and what this function returns. */
static const wchar_t *current_objective(void){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(!c || !c->guide)return L"Examine accounts and compare them with the records.";

 /* Choose this branch according to the condition shown below. */
 if(game.active_case!=&tle_after_hours && intro_active()){
  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(!initial_interview_complete())return L"Finish the initial interview.";

  /* Check the interpretation value or its agreement with the evaluator. This line also takes the shown early return. */
  if(intro_review_needed)return L"Recheck the first record and your interpretation.";

  /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
  if(link_step==LINK_SAVED && last_saved_valid)return L"Ask the suspect about your finding.";

  /* Return the computed value/object to the caller; no later line in this function runs on this path. */
  return wide(c->guide->first_objective);
 }                                                      /* Close the preceding block. */
 if(intro_active()){                                    /* Choose this branch according to the condition shown below. */
  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(!initial_interview_complete())return L"Finish both of Alex's initial questions.";

  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(intro_review_needed)return L"Recheck the time in the entry log.";

  /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
  if(link_step==LINK_SAVED && last_saved_valid)return L"Ask Alex about your finding.";

  /* Return the computed value/object to the caller; no later line in this function runs on this path. */
  return L"Compare Alex's account with the entry log.";
 }                                                      /* Close the preceding block. */

 /* Separate the accepted ending/report path from an open case. This line also takes the shown early return. */
 if(game.report_ready && game.report.outcome==TLE_CORRECT_STRONG)return L"Your investigation is complete.";

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(can_accuse())return L"Review your findings. Prepare your accusation when ready.";

 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(game.active_case!=&tle_after_hours)return wide(c->guide->next_objective);

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(view==V_SUSPECTS && next_unasked_question(person())>=0)return L"Finish the current interview, or compare an account.";

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(next_unheard_suspect())return L"Ask each suspect where they were that evening.";

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return L"Check each suspect's later account with different records.";
}                                                       /* End current_objective(). */

/* act_name()
 * Choose the label for the current investigation act.
 */
/* Function signature: the types show what enters and what this function returns. */
static const wchar_t *act_name(void){
 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(intro_active())return L"ACT I / FIRST DISCREPANCY";

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(can_accuse())return L"ACT III / THE LAST ENTRY";

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return L"ACT II / BEHIND THE STATEMENTS";
}                                                       /* End act_name(). */

/* hint_message()
 * Choose a contextual hint without changing evidence or reveal state.
 */
/* Function signature: the types show what enters and what this function returns. */
static const wchar_t *hint_message(void){
 if(view==V_SUSPECTS){                                  /* Choose this branch according to the condition shown below. */
  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(intro_active())return game.active_case==&tle_after_hours?

   /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
   L"Ask both initial questions. The first gives you a statement; the second gives you context. Then examine the entry log, save a comparison and ask Alex about the finding.":

   /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
   L"Finish the initial questions. Examine the first record, save a comparison, then ask the suspect about your finding.";

  /* Return the computed value/object to the caller; no later line in this function runs on this path. */
  return L"Finish the regular questions to understand the account. Compare collected statements with records. Follow-up questions concern findings you have saved.";
 }                                                      /* Close the preceding block. */
 if(view==V_ANALYSIS){                                  /* Choose this branch according to the condition shown below. */
  /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
  if(link_step==LINK_EVIDENCE)return L"Choose one record and read it first. When you are ready, compare it with one collected statement.";

  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(link_step==LINK_COMPARE)return L"Supports means the record agrees with the statement.\n\nContradicts means the record conflicts with the statement.\n\nInconclusive means the record does not give enough information either way.";

  /* Return the computed value/object to the caller; no later line in this function runs on this path. */
  return intro_active()?L"Question the suspect about this finding before moving on.":L"Use the finding to question a suspect, or save it and continue building your argument.";
 }                                                      /* Close the preceding block. */

 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(view==V_ACCUSATION)return wide(accusation_readiness_hint());

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return current_objective();
}                                                       /* End hint_message(). */

/* case_heading()
 * Format the current case number and title for the header.
 */
/* Function signature: the types show what enters and what this function returns. */
static const wchar_t *case_heading(void){
 /* Declare or initialize the local/shared value used by the following operations. */
 static wchar_t text[160];

 /* Check identifiers or bounds before using the selected item. */
 if(game.active_case)swprintf(text,160,L"CASE %03d / %ls",game.active_case->id,wide(game.active_case->title));

 /* Use the alternate path when the preceding condition was not selected. */
 else wcscpy(text,L"CAMPUS INVESTIGATION DESK");

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return text;
}                                                       /* End case_heading(). */
/* ------------ Win32/GDI drawing primitives ------------ */

/* color_for()
 * Map theme colors to the applied contrast palette.
 */
/* Function signature: the types show what enters and what this function returns. */
static COLORREF color_for(COLORREF c){
 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!high_contrast)return c;

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(c==C_INK || c==C_BG)return RGB(0,0,0);

 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(c==C_SIDE || c==C_TOP)return RGB(18,18,18);

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(c==C_PANEL)return RGB(32,32,32);

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(c==C_PANEL2)return RGB(48,48,48);

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(c==C_GOLD)return RGB(255,230,0);

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(c==C_EDGE || c==C_PAPER || c==C_WHITE || c==C_MUTED || c==C_MINT)return RGB(255,255,255);

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return RGB(0,0,0);
}                                                       /* End color_for(). */

/* rect()
 * Draw a filled rectangle or rounded panel and release the temporary brush.
 */
/* Function signature: the types show what enters and what this function returns. */
static void rect(int x,int y,int w,int h,COLORREF color,int rad) {
  color=color_for(color);                               /* Map theme colors to the applied contrast palette. */
  HBRUSH brush=CreateSolidBrush(color);                 /* Create a solid-color brush. */
  HPEN pen=CreatePen(PS_SOLID,1,color);                 /* Create an outline pen. */

  /* Select a drawing object and keep/restore the previous one. */
  HGDIOBJ ob=SelectObject(dc,brush),op=SelectObject(dc,pen);

  /* Choose this branch according to the condition shown below. */
  if(rad>0) RoundRect(dc,x,y,x+w,y+h,rad,rad);

  /* Use the alternate path when the preceding condition was not selected. */
  else Rectangle(dc,x,y,x+w,y+h);

  /* Select a drawing object and keep/restore the previous one. */
  SelectObject(dc,ob); SelectObject(dc,op);
  DeleteObject(brush);DeleteObject(pen);                /* Release a GDI resource owned by this code. */
}                                                       /* End rect(). */
/* Layered soft shadows: no image files, alpha library or extra linker flags. */

/* shadow()
 * Draw offset layers behind a panel to suggest depth.
 */
/* Function signature: the types show what enters and what this function returns. */
static void shadow(int x,int y,int w,int h,int rad,int depth){
 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(high_contrast)return;

 /* Draw a filled rectangle or rounded panel and release the temporary brush. */
 rect(x-2,y+depth-1,w+8,h+7,RGB(15,20,22),rad+5);

 /* Draw a filled rectangle or rounded panel and release the temporary brush. */
 rect(x,y+depth,w+5,h+4,RGB(12,17,19),rad+3);

 /* Draw a filled rectangle or rounded panel and release the temporary brush. */
 rect(x+2,y+depth,w+1,h+1,RGB(9,13,15),rad+1);
}                                                       /* End shadow(). */

/* border()
 * Draw a panel outline without filling its center.
 */
/* Function signature: the types show what enters and what this function returns. */
static void border(int x,int y,int w,int h,COLORREF color,int rad) {
  /* Map theme colors to the applied contrast palette. */
  color=high_contrast?color_for(color==C_GOLD?C_GOLD:C_WHITE):color;
  HPEN pen=CreatePen(PS_SOLID,1,color);                 /* Create an outline pen. */

  /* Select a drawing object and keep/restore the previous one. Use a system-owned drawing object. */
  HGDIOBJ op=SelectObject(dc,pen),ob=SelectObject(dc,GetStockObject(NULL_BRUSH));

  /* Choose this branch according to the condition shown below. */
  if(rad>0) RoundRect(dc,x,y,x+w,y+h,rad,rad);

  /* Use the alternate path when the preceding condition was not selected. */
  else Rectangle(dc,x,y,x+w,y+h);

  /* Select a drawing object and keep/restore the previous one. Release a GDI resource owned by this code. */
  SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(pen);
}                                                       /* End border(). */

/* line()
 * Draw a one-pixel horizontal separator.
 */
/* Function signature: the types show what enters and what this function returns. */
static void line(int x,int y,int w,COLORREF color){rect(x,y,w,1,color,0);}

/* font()
 * Get or create a cached font for size, weight and serif choice.
 */
/* Function signature: the types show what enters and what this function returns. */
static HFONT font(int size,int bold,int serif){
  /* Update the value or counter shown; later checks/drawing use the updated state. */
  size=size*display_size/18;

  if(size<8)size=8;                                     /* Choose this branch according to the condition shown below. */
  if(size>100)size=100;                                 /* Choose this branch according to the condition shown below. */
  if(!fonts[serif][bold][size])                         /* Choose this branch according to the condition shown below. */

    /* Create a wide-character drawing font. Supply the next part of the surrounding declaration, call or data entry. */
    fonts[serif][bold][size]=CreateFontW(-size,0,0,0,bold?FW_BOLD:FW_NORMAL,
      FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
      CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,
      serif?L"Georgia":L"Segoe UI");

  /* Return the computed value/object to the caller; no later line in this function runs on this path. */
  return fonts[serif][bold][size];
}                                                       /* End font(). */

/* text()
 * Draw wide text with the selected font, bounds, color and DrawText flags.
 */
/* Function signature: the types show what enters and what this function returns. */
static void text(int x,int y,int w,int h,const wchar_t*s,int size,int bold,
                 COLORREF color,UINT flags){
  /* Select a drawing object and keep/restore the previous one. Get or create a cached font for size, weight and serif choice. */
  HGDIOBJ old=SelectObject(dc,font(size,bold,0));

  /* Choose opaque or transparent text background. Set the text color. */
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color_for(color));

  /* Declare or initialize the local/shared value used by the following operations. */
  RECT r={x,y,x+w,y+h};
  DrawTextW(dc,s,-1,&r,flags|DT_NOPREFIX);              /* Draw wide text inside the supplied bounds. */
  SelectObject(dc,old);                                 /* Select a drawing object and keep/restore the previous one. */
}                                                       /* End text(). */

/* serif()
 * Draw text using the serif face through the common text helper.
 */
/* Function signature: the types show what enters and what this function returns. */
static void serif(int x,int y,int w,int h,const wchar_t*s,int size,COLORREF color){
  /* Select a drawing object and keep/restore the previous one. Get or create a cached font for size, weight and serif choice. */
  HGDIOBJ old=SelectObject(dc,font(size,1,1));

  /* Choose opaque or transparent text background. Set the text color. */
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color_for(color));

  /* Declare or initialize the local/shared value used by the following operations. */
  RECT r={x,y,x+w,y+h};
  DrawTextW(dc,s,-1,&r,DT_LEFT|DT_TOP|DT_NOPREFIX);     /* Draw wide text inside the supplied bounds. */
  SelectObject(dc,old);                                 /* Select a drawing object and keep/restore the previous one. */
}                                                       /* End serif(). */

/* body()
 * Draw wrapped body text with the shared text helper.
 */
/* Function signature: the types show what enters and what this function returns. */
static void body(int x,int y,int w,int h,const wchar_t *s,int size,COLORREF c){
  /* Draw wide text with the selected font, bounds, color and DrawText flags. */
  text(x,y,w,h,s,size,0,c,DT_LEFT|DT_TOP|DT_WORDBREAK);
}                                                       /* End body(). */

/* title()
 * Draw a screen heading using the shared text helper.
 */
/* Function signature: the types show what enters and what this function returns. */
static void title(int x,int y,int w,const wchar_t*s,int size){
  /* Draw wide text with the selected font, bounds, color and DrawText flags. */
  text(x,y,w,60,s,size,1,C_WHITE,DT_LEFT|DT_TOP|DT_SINGLELINE);
}                                                       /* End title(). */

/* label()
 * Draw a small label with the shared text helper.
 */
/* Function signature: the types show what enters and what this function returns. */
static void label(int x,int y,int w,const wchar_t*s){
  /* Draw wide text with the selected font, bounds, color and DrawText flags. */
  text(x,y,w,24,s,13,1,C_GOLD,DT_LEFT|DT_TOP|DT_SINGLELINE);
}                                                       /* End label(). */

/* add_hit()
 * Register a logical rectangle and the action ID triggered by a click.
 */
/* Function signature: the types show what enters and what this function returns. */
static void add_hit(int x,int y,int w,int h,int action){
  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(hit_count>=MAX_HITS)return;

  /* Declare or initialize the local/shared value used by the following operations. */
  hits[hit_count].bounds=(RECT){x,y,x+w,y+h};

  /* Update the value or counter shown; later checks/drawing use the updated state. */
  hits[hit_count].action=action;hit_count++;
}                                                       /* End add_hit(). */
/* Measure real GDI glyphs at the current display setting. Prefer a full
   single line, then a two-line label, before reducing the nominal font size.
   Compact controls need less horizontal padding than wide action buttons. */
/* Start a structure type: these named fields travel together. */
typedef struct {int size,height,padding,fits;UINT flags;} ButtonCaption;

/* button_caption_layout()
 * Measure a button label, try one or two lines, then reduce size only when needed to fit.
 */
/* Function signature: the types show what enters and what this function returns. */
static ButtonCaption button_caption_layout(const wchar_t *s,int w,int h,int preferred,int bold){
 /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
 int pad=w<=50?4:w<=120?8:12;

 /* Declare or initialize the local/shared value used by the following operations. */
 int width=w-2*pad,available=h-8;

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(int size=preferred;size>=10;size--){
  /* Select a drawing object and keep/restore the previous one. Get or create a cached font for size, weight and serif choice. */
  HGDIOBJ old=SelectObject(dc,font(size,bold,0));

  /* Declare or initialize the local/shared value used by the following operations. */
  RECT single={0,0,width,0},wrapped={0,0,width,0};

  /* Draw wide text inside the supplied bounds. */
  DrawTextW(dc,s,-1,&single,DT_CALCRECT|DT_SINGLELINE|DT_NOPREFIX);

  /* Check identifiers or bounds before using the selected item. */
  if(single.right<=width && single.bottom>0 && single.bottom<=available){
   SelectObject(dc,old);                                /* Select a drawing object and keep/restore the previous one. */

   /* Return the computed value/object to the caller; no later line in this function runs on this path. */
   return (ButtonCaption){size,single.bottom,pad,1,DT_SINGLELINE};
  }                                                     /* Close the preceding block. */

  /* Draw wide text inside the supplied bounds. */
  DrawTextW(dc,s,-1,&wrapped,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
  SelectObject(dc,old);                                 /* Select a drawing object and keep/restore the previous one. */

  /* Check identifiers or bounds before using the selected item. */
  if(wrapped.right<=width && wrapped.bottom>0 && wrapped.bottom<=available &&
     wrapped.bottom<=2*single.bottom)

   /* Return the computed value/object to the caller; no later line in this function runs on this path. */
   return (ButtonCaption){size,wrapped.bottom,pad,1,DT_WORDBREAK};
 }                                                      /* Close the preceding block. */
 /* Defensive fallback for unusually long future content, not normal labels. */
 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return (ButtonCaption){10,available,pad,0,DT_SINGLELINE|DT_END_ELLIPSIS|DT_VCENTER};
}                                                       /* End button_caption_layout(). */

/* button_caption()
 * Draw a button label inside its bounds.
 */
/* Function signature: the types show what enters and what this function returns. */
static void button_caption(int x,int y,int w,int h,const wchar_t *s,int size,int bold,COLORREF color){
 /* Call button_caption_layout with the arguments shown; follow the declaration for its return contract. */
 ButtonCaption c=button_caption_layout(s,w,h,size,bold);

 /* Draw wide text with the selected font, bounds, color and DrawText flags. */
 text(x+c.padding,y+(h-c.height)/2,w-2*c.padding,c.height,s,c.size,bold,color,DT_CENTER|c.flags);
}                                                       /* End button_caption(). */

/* button()
 * Draw an action button and register its clickable area.
 */
/* Function signature: the types show what enters and what this function returns. */
static void button(int x,int y,int w,int h,const wchar_t*s,int action,int primary){
  /* Update the value or counter shown; later checks/drawing use the updated state. */
  COLORREF bg=primary?(high_contrast?C_PAPER:C_GOLD):C_PANEL2;

  if(primary)shadow(x,y,w,h,10,3);                      /* Choose this branch according to the condition shown below. */
  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(x,y,w,h,bg,10);

  /* Choose this branch according to the condition shown below. */
  if(!primary)border(x,y,w,h,C_EDGE,10);
  button_caption(x,y,w,h,s,15,1,primary?C_BG:C_WHITE);  /* Draw a button label inside its bounds. */
  /* Register a logical rectangle and the action ID triggered by a click. */
  add_hit(x,y,w,h,action);
}                                                       /* End button(). */

/* card()
 * Draw a titled panel container.
 */
/* Function signature: the types show what enters and what this function returns. */
static void card(int x,int y,int w,int h,const wchar_t*s){
  shadow(x,y,w,h,13,5);                                 /* Draw offset layers behind a panel to suggest depth. */

  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
  rect(x,y,w,h,C_PANEL,13);border(x,y,w,h,C_EDGE,13);
  label(x+23,y+19,w-46,s);                              /* Draw a small label with the shared text helper. */
  line(x+23,y+53,w-46,C_EDGE);                          /* Draw a one-pixel horizontal separator. */
}                                                       /* End card(). */
/* IDs are stable; never infer a portrait from the selected row or verdict. */

/* portrait_slot()
 * Convert case/person IDs into a safe cache slot; the victim uses a UI-only slot.
 */
/* Function signature: the types show what enters and what this function returns. */
static int portrait_slot(int case_id,int32_t person_id){
 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(case_id<1 || case_id>PORTRAIT_CASE_COUNT || person_id<0 || person_id>=PORTRAIT_PERSON_COUNT)return -1;

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return (case_id-1)*PORTRAIT_PERSON_COUNT+(int)person_id;
}                                                       /* End portrait_slot(). */

/* portrait_path()
 * Select the portrait asset path for the current case/person.
 */
/* Function signature: the types show what enters and what this function returns. */
static const wchar_t *portrait_path(int case_id,int32_t person_id){
 /* Declare or initialize the local/shared value used by the following operations. */
 static const wchar_t *const paths[PORTRAIT_SLOT_COUNT]={
  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/portraits/case001/elena.bmp",L"assets/portraits/case001/alex.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/portraits/case001/sam.bmp",L"assets/portraits/case001/jamie.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/portraits/case002/clara.bmp",L"assets/portraits/case002/felix.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/portraits/case002/nico.bmp",L"assets/portraits/case002/bea.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/portraits/case003/isla.bmp",L"assets/portraits/case003/mira.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/portraits/case003/enzo.bmp",L"assets/portraits/case003/lia.bmp"
 };                                                     /* Close the preceding block. */

 /* Convert case/person IDs into a safe cache slot; the victim uses a UI-only slot. */
 int slot=portrait_slot(case_id,person_id);

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return slot>=0?paths[slot]:NULL;
}                                                       /* End portrait_path(). */

/* portrait_bitmap()
 * Load the case/person portrait once, cache the bitmap and reuse it on later draws.
 */
/* Function signature: the types show what enters and what this function returns. */
static HBITMAP portrait_bitmap(int case_id,int32_t person_id){
 /* Select the portrait asset path for the current case/person. */
 const wchar_t *path=portrait_path(case_id,person_id);

 /* Check the required handle/pointer/state before taking this branch. This line also takes the shown early return. */
 if(!path)return NULL;

 /* Convert case/person IDs into a safe cache slot; the victim uses a UI-only slot. */
 int slot=portrait_slot(case_id,person_id);

 if(!portrait_attempted[slot]){                         /* Choose this branch according to the condition shown below. */
  /* Update the value or counter shown; later checks/drawing use the updated state. */
  portrait_attempted[slot]=1;

  /* Load the requested bitmap/icon asset. */
  portrait_cache[slot]=(HBITMAP)LoadImageW(NULL,path,IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
  /* Also support starting the executable directly from build/. */
  if(!portrait_cache[slot]){                            /* Choose this branch according to the condition shown below. */
   /* Declare or initialize the local/shared value used by the following operations. */
   wchar_t relative[MAX_PATH];
   swprintf(relative,MAX_PATH,L"../%ls",path);          /* Format wide text within its buffer limit. */

   /* Load the requested bitmap/icon asset. */
   portrait_cache[slot]=(HBITMAP)LoadImageW(NULL,relative,IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
  }                                                     /* Close the preceding block. */
 }                                                      /* Close the preceding block. */

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return portrait_cache[slot];
}                                                       /* End portrait_bitmap(). */
/* Stable record IDs avoid wrong images when the evidence list is reordered. */

/* evidence_asset_slot()
 * Map a case and evidence ID to a visual-asset cache slot.
 */
/* Function signature: the types show what enters and what this function returns. */
static int evidence_asset_slot(int case_id,int32_t record_id){
 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(case_id==1 && record_id>=201 && record_id<=205)return (int)(record_id-201);

 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(case_id==2 && record_id>=401 && record_id<=406)return 5+(int)(record_id-401);

 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(case_id==3 && record_id>=601 && record_id<=610)return 11+(int)(record_id-601);

 /* Return this function's error/Pending code; interpret it using its own return contract. */
 return -1;
}                                                       /* End evidence_asset_slot(). */

/* evidence_asset_path()
 * Select the authored prop image path for a record.
 */
/* Function signature: the types show what enters and what this function returns. */
static const wchar_t *evidence_asset_path(int case_id,int32_t record_id){
 /* Declare or initialize the local/shared value used by the following operations. */
 static const wchar_t *const paths[EVIDENCE_ASSET_COUNT]={
  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case001/e201.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case001/e202.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case001/e203.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case001/e204.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case001/e205.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case002/e401.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case002/e402.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case002/e403.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case002/e404.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case002/e405.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case002/e406.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case003/e601.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case003/e602.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case003/e603.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case003/e604.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case003/e605.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case003/e606.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case003/e607.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case003/e608.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case003/e609.bmp",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"assets/evidence/case003/e610.bmp"
 };                                                     /* Close the preceding block. */

 /* Map a case and evidence ID to a visual-asset cache slot. */
 int slot=evidence_asset_slot(case_id,record_id);

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return slot>=0?paths[slot]:NULL;
}                                                       /* End evidence_asset_path(). */

/* evidence_asset_bitmap()
 * Load the case/record evidence prop once and reuse its cached bitmap.
 */
/* Function signature: the types show what enters and what this function returns. */
static HBITMAP evidence_asset_bitmap(int case_id,int32_t record_id){
 /* Select the authored prop image path for a record. */
 const wchar_t *path=evidence_asset_path(case_id,record_id);

 /* Check the required handle/pointer/state before taking this branch. This line also takes the shown early return. */
 if(!path)return NULL;

 /* Map a case and evidence ID to a visual-asset cache slot. */
 int slot=evidence_asset_slot(case_id,record_id);

 /* Check identifiers or bounds before using the selected item. */
 if(!evidence_asset_attempted[slot]){
  /* Update the value or counter shown; later checks/drawing use the updated state. */
  evidence_asset_attempted[slot]=1;

  /* Load the requested bitmap/icon asset. */
  evidence_asset_cache[slot]=(HBITMAP)LoadImageW(NULL,path,IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);

  /* Check identifiers or bounds before using the selected item. */
  if(!evidence_asset_cache[slot]){
   /* Declare or initialize the local/shared value used by the following operations. */
   wchar_t relative[MAX_PATH];
   swprintf(relative,MAX_PATH,L"../%ls",path);          /* Format wide text within its buffer limit. */

   /* Load the requested bitmap/icon asset. */
   evidence_asset_cache[slot]=(HBITMAP)LoadImageW(NULL,relative,IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
  }                                                     /* Close the preceding block. */
 }                                                      /* Close the preceding block. */

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return evidence_asset_cache[slot];
}                                                       /* End evidence_asset_bitmap(). */
/* Aspect-fit the landscape prop; never crop its timestamps or identifiers. */

/* draw_evidence_asset()
 * Scale a prop bitmap into its allotted area using an off-screen surface.
 */
/* Function signature: the types show what enters and what this function returns. */
static int draw_evidence_asset(HBITMAP image,int x,int y,int w,int h){
 /* Update the value or counter shown; later checks/drawing use the updated state. */
 BITMAP info={0};

 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(!image || GetObjectW(image,(int)sizeof(info),&info)!=(int)sizeof(info) || info.bmWidth<=0 || info.bmHeight<=0)return 0;

 /* Declare or initialize the local/shared value used by the following operations. */
 int dw=w,dh=(int)((double)w*info.bmHeight/info.bmWidth);

 /* Check identifiers or bounds before using the selected item. */
 if(dh>h){dh=h;dw=(int)((double)h*info.bmWidth/info.bmHeight);}

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(dw<=0 || dh<=0)return 0;
 HDC source=CreateCompatibleDC(dc);                     /* Create an off-screen drawing context. */

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!source)return 0;

 /* Select a drawing object and keep/restore the previous one. */
 HGDIOBJ old=SelectObject(source,image);

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!old || old==HGDI_ERROR){DeleteDC(source);return 0;}

 /* Declare or initialize the local/shared value used by the following operations. */
 int left=x+(w-dw)/2,top=y+(h-dh)/2;
 /* Clip in logical coordinates so corners follow the same viewport scaling
    as the bitmap. Keep the complete source image and its authored records. */
 /* Call SaveDC with the arguments shown; follow the declaration for its return contract. */
 int saved=SaveDC(dc);

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!saved){SelectObject(source,old);DeleteDC(source);return 0;}

 /* Declare or initialize the local/shared value used by the following operations. */
 int radius=18;
 if(radius>dw)radius=dw;                                /* Choose this branch according to the condition shown below. */
 if(radius>dh)radius=dh;                                /* Choose this branch according to the condition shown below. */

 /* Draw a rounded rectangle. */
 int clipped=BeginPath(dc) && RoundRect(dc,left,top,left+dw,top+dh,radius,radius) &&

             /* Call EndPath, SelectClipPath with the arguments shown; follow the declaration for its return contract. */
             EndPath(dc) && SelectClipPath(dc,RGN_AND);

 if(!clipped){                                          /* Choose this branch according to the condition shown below. */
  /* Select a drawing object and keep/restore the previous one. Delete the off-screen drawing context. */
  AbortPath(dc);RestoreDC(dc,saved);SelectObject(source,old);DeleteDC(source);return 0;
 }                                                      /* Close the preceding block. */
 SetStretchBltMode(dc,HALFTONE);                        /* Select how scaled pixels are sampled. */
 SetBrushOrgEx(dc,0,0,NULL);                            /* Set the brush origin used during drawing. */

 /* Scale and copy pixels between surfaces. */
 BOOL drawn=StretchBlt(dc,left,top,dw,dh,source,0,0,info.bmWidth,info.bmHeight,SRCCOPY);

 /* Call RestoreDC with the arguments shown; follow the declaration for its return contract. */
 RestoreDC(dc,saved);

 /* Select a drawing object and keep/restore the previous one. Delete the off-screen drawing context. */
 SelectObject(source,old);DeleteDC(source);

 /* Choose this branch according to the condition shown below. */
 if(drawn)border(left,top,dw,dh,C_EDGE,radius);

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return drawn!=0;
}                                                       /* End draw_evidence_asset(). */

/* draw_character_portrait()
 * Render the case-specific portrait or a neutral fallback.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_character_portrait(int x,int y,int w,int h,int case_id,int32_t person_id){
 /* Choose this branch according to the condition shown below. */
 if(w>=110 && h>=100)shadow(x,y,w,h,0,3);

 /* Draw a filled rectangle or rounded panel and release the temporary brush. */
 rect(x,y,w,h,C_PANEL2,0);
 /* Contrast changes the frame and text, never removes character identity. */
 /* Load the case/person portrait once, cache the bitmap and reuse it on later draws. */
 HBITMAP image=portrait_bitmap(case_id,person_id);
 /* Update the value or counter shown; later checks/drawing use the updated state. */
 BITMAP info={0};

 /* Check identifiers or bounds before using the selected item. */
 if(image && GetObjectW(image,(int)sizeof(info),&info)==(int)sizeof(info) && info.bmWidth>0 && info.bmHeight>0){
  HDC source=CreateCompatibleDC(dc);                    /* Create an off-screen drawing context. */
  if(source){                                           /* Choose this branch according to the condition shown below. */
   /* Select a drawing object and keep/restore the previous one. */
   HGDIOBJ old=SelectObject(source,image);

   if(old && old!=HGDI_ERROR){                          /* Choose this branch according to the condition shown below. */
    /* Declare or initialize the local/shared value used by the following operations. */
    int dw=w,dh=(int)((double)w*info.bmHeight/info.bmWidth);

    /* Check identifiers or bounds before using the selected item. */
    if(dh>h){dh=h;dw=(int)((double)h*info.bmWidth/info.bmHeight);}

    if(dw>0 && dh>0){                                   /* Choose this branch according to the condition shown below. */
     int old_mode=SetStretchBltMode(dc,COLORONCOLOR);   /* Select how scaled pixels are sampled. */

     /* Scale and copy pixels between surfaces. */
     BOOL drawn=StretchBlt(dc,x+(w-dw)/2,y+(h-dh)/2,dw,dh,source,0,0,info.bmWidth,info.bmHeight,SRCCOPY);

     /* Choose this branch according to the condition shown below. */
     if(old_mode)SetStretchBltMode(dc,old_mode);

     /* Select a drawing object and keep/restore the previous one. Delete the off- screen drawing context. */
     SelectObject(source,old);DeleteDC(source);

     /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
     if(drawn){border(x,y,w,h,C_EDGE,0);return;}

    /* Select a drawing object and keep/restore the previous one. Delete the off- screen drawing context. */
    }else{SelectObject(source,old);DeleteDC(source);}
   }else DeleteDC(source);                              /* Delete the off-screen drawing context. */
  }                                                     /* Close the preceding block. */
 }                                                      /* Close the preceding block. */
 /* Neutral fallback only when the portrait cannot be loaded or drawn. */
 /* Declare or initialize the local/shared value used by the following operations. */
 int unit=w<h?w:h;

 /* Create a solid-color brush. Map theme colors to the applied contrast palette. */
 HBRUSH brush=CreateSolidBrush(color_for(C_MUTED));

 /* Select a drawing object and keep/restore the previous one. Use a system-owned drawing object. */
 HGDIOBJ old_brush=SelectObject(dc,brush),old_pen=SelectObject(dc,GetStockObject(NULL_PEN));
 /* Draw an ellipse. */
 Ellipse(dc,x+w/2-unit/6,y+h/8,x+w/2+unit/6,y+h/8+unit/3);
 /* Draw a rounded rectangle. */
 RoundRect(dc,x+w/2-unit/3,y+h/2,x+w/2+unit/3,y+h-h/10,unit/4,unit/4);

 /* Select a drawing object and keep/restore the previous one. Release a GDI resource owned by this code. */
 SelectObject(dc,old_pen);SelectObject(dc,old_brush);DeleteObject(brush);
 border(x,y,w,h,C_EDGE,0);                              /* Draw a panel outline without filling its center. */
}                                                       /* End draw_character_portrait(). */

/* draw_portrait()
 * Render a suspect portrait and its surrounding dossier treatment.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_portrait(int x,int y,int w,int h,const TleSuspect *p){
 /* Render the case-specific portrait or a neutral fallback. */
 draw_character_portrait(x,y,w,h,game.active_case?game.active_case->id:0,p?p->id:-1);
}                                                       /* End draw_portrait(). */
/* Briefing-only metadata: victims are never added to the suspect roster. */
/* Start a structure type: these named fields travel together. */
typedef struct {const wchar_t *name,*role;} VictimProfile;

/* victim_profile()
 * Return briefing-only victim metadata for a valid case ID; victims are not added to the suspect roster.
 */
/* Function signature: the types show what enters and what this function returns. */
static const VictimProfile *victim_profile(int case_id){
 /* Declare or initialize the local/shared value used by the following operations. */
 static const VictimProfile profiles[]={
  /* Supply the next part of the surrounding declaration, call or data entry. */
  {L"Dr. Elena Santos",L"Laboratory director"},

  /* Supply the next part of the surrounding declaration, call or data entry. */
  {L"Clara Mendoza",L"Production director"},

  /* Supply the next part of the surrounding declaration, call or data entry. */
  {L"Isla Santos",L"Gallery researcher"}
 };                                                     /* Close the preceding block. */

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return case_id>=1 && case_id<=3?&profiles[case_id-1]:NULL;
}                                                       /* End victim_profile(). */

/* status()
 * Draw a small status tag.
 */
/* Function signature: the types show what enters and what this function returns. */
static void status(int x,int y,int w,const wchar_t*s,COLORREF c){
  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
  rect(x,y,w,32,C_PANEL2,9);border(x,y,w,32,c,9);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. */
  text(x+10,y+6,w-20,21,s,12,1,c,DT_LEFT|DT_SINGLELINE);
}                                                       /* End status(). */

/* wrapped_height()
 * Measure how much vertical space wrapped text needs.
 */
/* Function signature: the types show what enters and what this function returns. */
static int wrapped_height(const wchar_t *s,int width,int size,int bold){
 /* Select a drawing object and keep/restore the previous one. Get or create a cached font for size, weight and serif choice. */
 HGDIOBJ previous=SelectObject(dc,font(size,bold,0));

 /* Declare or initialize the local/shared value used by the following operations. */
 RECT measured={0,0,width,0};

 /* Draw wide text inside the supplied bounds. */
 DrawTextW(dc,s,-1,&measured,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
 SelectObject(dc,previous);                             /* Select a drawing object and keep/restore the previous one. */

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return measured.bottom>measured.top?measured.bottom-measured.top:1;
}                                                       /* End wrapped_height(). */

/* centered_body()
 * Measure and vertically position wrapped text within its area.
 */
/* Function signature: the types show what enters and what this function returns. */
static void centered_body(int x,int y,int w,int h,const wchar_t *s,int size,int bold,COLORREF color){
 /* Select a drawing object and keep/restore the previous one. Get or create a cached font for size, weight and serif choice. */
 HGDIOBJ previous=SelectObject(dc,font(size,bold,0));

 /* Declare or initialize the local/shared value used by the following operations. */
 RECT measured={0,0,w,0};

 /* Draw wide text inside the supplied bounds. */
 DrawTextW(dc,s,-1,&measured,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
 SelectObject(dc,previous);                             /* Select a drawing object and keep/restore the previous one. */

 /* Declare or initialize the local/shared value used by the following operations. */
 int height=measured.bottom-measured.top;

 if(height>h)height=h;                                  /* Choose this branch according to the condition shown below. */
 if(height<1)height=1;                                  /* Choose this branch according to the condition shown below. */

 /* Draw wide text with the selected font, bounds, color and DrawText flags. */
 text(x,y+(h-height)/2,w,height,s,size,bold,color,DT_LEFT|DT_TOP|DT_WORDBREAK);
}                                                       /* End centered_body(). */

/* toolbar_button()
 * Draw an action control with its enabled/disabled state.
 */
/* Function signature: the types show what enters and what this function returns. */
static void toolbar_button(int x,int y,int w,const wchar_t *s,int action,int enabled){
 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(enabled){button(x,y,w,48,s,action,0);return;}

 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
 rect(x,y,w,48,C_PANEL,8);border(x,y,w,48,C_EDGE,8);
 button_caption(x,y,w,48,s,15,1,C_MUTED);               /* Draw a button label inside its bounds. */
}                                                       /* End toolbar_button(). */

/* select_row()
 * Draw a radio-style selectable row and connect it to an action.
 */
/* Function signature: the types show what enters and what this function returns. */
static void select_row(int x,int y,int w,int h,const wchar_t*s,int active,int action){
  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(x,y,w,h,active?C_PANEL2:C_PANEL,9);
  border(x,y,w,h,active?C_GOLD:C_EDGE,9);               /* Draw a panel outline without filling its center. */

  /* Create a solid-color brush. Map theme colors to the applied contrast palette. */
  HBRUSH brush=CreateSolidBrush(color_for(active?C_GOLD:C_PANEL));

  /* Create an outline pen. Map theme colors to the applied contrast palette. */
  HPEN pen=CreatePen(PS_SOLID,2,color_for(active?C_GOLD:C_MUTED));

  /* Select a drawing object and keep/restore the previous one. */
  HGDIOBJ ob=SelectObject(dc,brush),op=SelectObject(dc,pen);
  Ellipse(dc,x+18,y+h/2-9,x+36,y+h/2+9);                /* Draw an ellipse. */

  /* Select a drawing object and keep/restore the previous one. Release a GDI resource owned by this code. */
  SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(brush);DeleteObject(pen);

  /* Choose this branch according to the condition shown below. */
  if(active)rect(x+23,y+h/2-4,8,8,C_BG,8);

  /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
  int tagged=high_contrast && active && w>=300 && h>=50;

  /* Measure and vertically position wrapped text within its area. */
  centered_body(x+52,y+4,w-62-(tagged?85:0),h-8,s,15,active,C_WHITE);

  /* Choose this branch according to the condition shown below. */
  if(tagged)text(x+w-84,y+4,77,h-8,L"SELECTED",10,1,C_GOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
  /* Register a logical rectangle and the action ID triggered by a click. */
  add_hit(x,y,w,h,action);
}                                                       /* End select_row(). */

/* checkbox_row()
 * Draw a selectable finding row with a check indicator.
 */
/* Function signature: the types show what enters and what this function returns. */
static void checkbox_row(int x,int y,int w,const wchar_t*s,int checked,int action){
  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(x,y,w,64,checked?C_PANEL2:C_PANEL,8);
  border(x,y,w,64,checked?C_GOLD:C_EDGE,8);             /* Draw a panel outline without filling its center. */

  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(x+18,y+21,22,22,checked?C_GOLD:C_BG,5);

  /* Draw a panel outline without filling its center. */
  border(x+18,y+21,22,22,checked?C_GOLD:C_MUTED,5);

  /* Choose this branch according to the condition shown below. */
  if(checked)text(x+22,y+21,16,20,L"\x2713",14,1,C_BG,DT_LEFT|DT_TOP);

  /* Measure and vertically position wrapped text within its area. */
  centered_body(x+55,y+4,w-71,56,s,14,0,C_WHITE);
  /* Register a logical rectangle and the action ID triggered by a click. */
  add_hit(x,y,w,64,action);
}                                                       /* End checkbox_row(). */

/* ------------ Common layout ------------ */

/* header()
 * Draw the brand/case header and the inline timer when enabled.
 */
/* Function signature: the types show what enters and what this function returns. */
static void header(const wchar_t*right){
  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a one-pixel horizontal separator. */
  rect(0,0,W,88,C_TOP,0);line(0,87,W,C_GOLD);

  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(37,27,5,32,C_GOLD,2);

  /* Draw a screen heading using the shared text helper. The visible text is "THE LAST ENTRY". */
  title(54,28,300,L"THE LAST ENTRY",23);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The
   * visible text is "PRIVATE INVESTIGATION DESK  /  CAMPUS ARCHIVE".
   */
  text(370,34,560,25,L"PRIVATE INVESTIGATION DESK  /  CAMPUS ARCHIVE",13,1,C_MUTED,DT_LEFT);
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_TIMER

  /* Declare or initialize the local/shared value used by the following operations. */
  TleFeatureContext timer_context={hwnd,&game,session_id,started_ms,apply_display};

  /* Declare or initialize the local/shared value used by the following operations. */
  uint64_t elapsed=0;int paused=0;

  /* Return active compiled case content, or NULL when no case is active. Read
   * elapsed time, pause state and visibility after syncing the timer session.
   */
  int visible=content() && tle_timer_snapshot(&timer_context,&elapsed,&paused);

  if(visible){                                          /* Choose this branch according to the condition shown below. */
    /* Draw a filled rectangle or rounded panel and release the temporary brush. */
    rect(370,18,455,51,C_TOP,0);

    /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "PRIVATE INVESTIGATION DESK". */
    text(370,34,420,25,L"PRIVATE INVESTIGATION DESK",13,1,C_MUTED,DT_LEFT);

    /* Measure how much vertical space wrapped text needs. */
    int case_height=wrapped_height(right,360,13,1);

    if(case_height>52)case_height=52;                   /* Choose this branch according to the condition shown below. */

    /* Draw wide text with the selected font, bounds, color and DrawText flags. */
    text(810,18+(52-case_height)/2,360,case_height,right,13,1,C_GOLD,DT_RIGHT|DT_WORDBREAK);

    /* Report whether the current investigation already has a recorded completion time. */
    int finished=tle_timer_finished(&timer_context);

    /* Declare or initialize the local/shared value used by the following operations. */
    wchar_t clock_text[80];uint64_t seconds=elapsed/1000;

    /* Format wide text within its buffer limit. Supply the next part of the surrounding declaration, call or data entry. */
    swprintf(clock_text,80,L"%ls  %02llu:%02llu",finished?L"SOLVED":paused?L"PAUSED":L"TIME",
             (unsigned long long)(seconds/60),(unsigned long long)(seconds%60));

    /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
    rect(1190,22,220,44,C_PANEL,44);border(1190,22,220,44,C_EDGE,44);

    /* Draw wide text with the selected font, bounds, color and DrawText flags. */
    text(1205,22,147,44,clock_text,14,1,C_GOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

    /* Draw a filled rectangle or rounded panel and release the temporary brush. */
    rect(1362,28,32,32,C_PANEL2,32);
    /* Vector icons remain crisp at every window scale and need no assets. */
    if(finished){                                       /* Choose the correct clock behavior for pause/finish state. */
      /* Create an outline pen. Map theme colors to the applied contrast palette. */
      HPEN pen=CreatePen(PS_SOLID,2,color_for(C_MINT));HGDIOBJ old=SelectObject(dc,pen);

      /* Call MoveToEx, LineTo with the arguments shown; follow the declaration for its return contract. */
      MoveToEx(dc,1370,44,NULL);LineTo(dc,1375,49);LineTo(dc,1386,38);

      /* Select a drawing object and keep/restore the previous one. Release a GDI resource owned by this code. */
      SelectObject(dc,old);DeleteObject(pen);
    /* Finish this block/table entry and continue with the surrounding operation. */
    }else if(paused){
      /* Declare or initialize the local/shared value used by the following operations. */
      POINT triangle[3]={{1374,36},{1374,52},{1385,44}};

      /* Create a solid-color brush. Map theme colors to the applied contrast palette. */
      HBRUSH brush=CreateSolidBrush(color_for(C_GOLD));

      /* Select a drawing object and keep/restore the previous one. Use a system- owned drawing object. */
      HGDIOBJ old_brush=SelectObject(dc,brush),old_pen=SelectObject(dc,GetStockObject(NULL_PEN));

      /* Select a drawing object and keep/restore the previous one. Release a GDI resource owned by this code. */
      Polygon(dc,triangle,3);SelectObject(dc,old_pen);SelectObject(dc,old_brush);DeleteObject(brush);
    /* Finish this block/table entry and continue with the surrounding operation. */
    }else{
      /* Draw a filled rectangle or rounded panel and release the temporary brush. */
      rect(1373,37,4,14,C_GOLD,1);rect(1380,37,4,14,C_GOLD,1);
    }                                                   /* Close the preceding block. */

    /* Choose the correct clock behavior for pause/finish state. */
    if(!finished && started_ms)add_hit(1358,24,40,40,A_TIMER_PAUSE);
  /* Finish this block/table entry and continue with the surrounding operation. */
  }else
#endif                                                  /* End this compile-time branch or include guard. */

  /* Draw wide text with the selected font, bounds, color and DrawText flags. */
  text(1040,34,360,25,right,13,1,C_GOLD,DT_RIGHT);

  /* Register a logical rectangle and the action ID triggered by a click. */
  add_hit(28,17,290,52,A_MENU);
}                                                       /* End header(). */

/* footer()
 * Draw the shared archive footer.
 */
/* Function signature: the types show what enters and what this function returns. */
static void footer(void){
  line(52,840,1335,C_EDGE);                             /* Draw a one-pixel horizontal separator. */

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The
   * visible text is "CAMPUS INCIDENT ARCHIVE  /  RESTRICTED".
   */
  text(53,853,850,21,L"CAMPUS INCIDENT ARCHIVE  /  RESTRICTED",12,0,C_MUTED,DT_LEFT);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "HANDLE WITH CARE". */
  text(1165,853,220,21,L"HANDLE WITH CARE",12,1,C_MUTED,DT_RIGHT);
}                                                       /* End footer(). */

/* headline()
 * Draw the screen eyebrow, heading and short description.
 */
/* Function signature: the types show what enters and what this function returns. */
static void headline(const wchar_t*eyebrow,const wchar_t*heading,const wchar_t*desc){
  label(305,124,1070,eyebrow);                          /* Draw a small label with the shared text helper. */

  /* Draw a screen heading using the shared text helper. */
  title(305,158,view==V_LINKS?670:1092,heading,view==V_LINKS?34:39);
  body(307,218,1085,46,desc,16,C_MUTED);                /* Draw wrapped body text with the shared text helper. */
}                                                       /* End headline(). */

/* Declare or initialize the local/shared value used by the following operations. */
static const wchar_t* nav_names[]={L"Case Overview",L"Suspect Interviews",

                                    /* Continue the authored display/test string; its
                                     * characters are data, not instructions interpreted by
                                     * NASM.
                                     */
                                    L"Evidence Board",L"Final Accusation",L"Case Report"};

/* Declare or initialize the local/shared value used by the following operations. */
static const int nav_actions[]={A_BRIEF,A_SUSPECTS,A_ANALYSIS,A_ACCUSATION,A_OPEN_REPORT};

/* workspace()
 * Draw the shared sidebar, journal, tool buttons and screen heading.
 */
/* Function signature: the types show what enters and what this function returns. */
static void workspace(int active,const wchar_t*eyebrow,const wchar_t*heading,const wchar_t*desc){
  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw
   * the brand/case header and the inline timer when enabled.
   */
  rect(0,0,W,H,C_BG,0);header(case_heading());

  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(0,88,266,812,C_SIDE,0);

  /* Draw a small label with the shared text helper. The visible text is "CASE NAVIGATION". */
  label(22,130,223,L"CASE NAVIGATION");
  /* Legacy archive/analysis view indices share the single Evidence Board. */
  /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
  int section=active==3?1:active==1 || active==2?2:active>3?active-1:active;

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(int i=0;i<5;i++){
    /* Declare or initialize the local/shared value used by the following operations. */
    int y=170+i*59;

    /* Choose this branch according to the condition shown below. */
    if(section==i){rect(15,y,234,47,C_PANEL2,8);rect(15,y+8,4,29,C_GOLD,2);}

    /* Check whether the opening interview prompts have been completed. Check
     * exploration readiness, suspect coverage and distinct records; this does not grade the
     * final answer.
     */
    int enabled=!(i==2 && !initial_interview_complete()) && !(i==3 && !can_accuse()) && !(i==4 && !game.report_ready);

    /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
    const wchar_t *name=enabled?nav_names[i]:i==2?L"Evidence Board - Locked":i==3?L"Final Accusation - Locked":L"Case Report - Locked";

    /* Draw wide text with the selected font, bounds, color and DrawText flags. */
    text(32,y+10,208,28,name,enabled?15:14,section==i,
       section==i?C_GOLD:C_MUTED,DT_LEFT|DT_TOP|DT_SINGLELINE);

    /* Choose this branch according to the condition shown below. */
    if(enabled)add_hit(15,y,234,47,nav_actions[i]);
  }                                                     /* Close the preceding block. */
  /* Keep the hint with the journal title and size the card to its content. */
  /* Choose the label for the current investigation act. */
  const wchar_t *act=game.active_case==&tle_after_hours?act_name():NULL;

  /* Choose the journal objective that matches the current investigation stage. */
  const wchar_t *objective=current_objective();

  /* Declare or initialize the local/shared value used by the following operations. */
  const int journal_y=467, content_y=518;

  /* Measure how much vertical space wrapped text needs. */
  int act_h=act?wrapped_height(act,210,12,1):0;

  /* Declare or initialize the local/shared value used by the following operations. */
  int objective_y=content_y+(act?act_h+7:0);

  /* Measure how much vertical space wrapped text needs. */
  int objective_h=wrapped_height(objective,210,14,0);
  /* Preserve the lower sidebar controls at the largest display setting. */
  /* Declare or initialize the local/shared value used by the following operations. */
  int objective_limit=663-objective_y-12-8-24;

  /* Choose this branch according to the condition shown below. */
  if(objective_h>objective_limit)objective_h=objective_limit;

  /* Declare or initialize the local/shared value used by the following operations. */
  int progress_y=objective_y+objective_h+8;

  /* Declare or initialize the local/shared value used by the following operations. */
  int journal_bottom=progress_y+24+12;

  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(15,journal_y,234,journal_bottom-journal_y,C_PANEL,8);

  /* Draw a panel outline without filling its center. */
  border(15,journal_y,234,journal_bottom-journal_y,C_EDGE,8);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "JOURNAL". */
  text(27,478,157,30,display_size>18?L"JOURNAL":L"INVESTIGATION JOURNAL",12,1,C_GOLD,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
  rect(190,478,47,30,C_PANEL2,6);border(190,478,47,30,C_EDGE,6);
  button_caption(190,478,47,30,L"HINT",11,1,C_WHITE);   /* Draw a button label inside its bounds. */

  /* Register a logical rectangle and the action ID triggered by a click. */
  add_hit(190,478,47,30,A_HINT);
  line(27,511,210,C_EDGE);                              /* Draw a one-pixel horizontal separator. */

  /* Choose this branch according to the condition shown below. */
  if(act)text(27,content_y,210,act_h,act,12,1,C_GOLD,DT_LEFT|DT_TOP|DT_WORDBREAK);

  /* Draw wrapped body text with the shared text helper. */
  body(27,objective_y,210,objective_h,objective,14,C_WHITE);

  /* Count the statements actually collected by the player. */
  size_t statements=claim_count(),findings=game.link_count;

  /* Format wide text within its buffer limit. */
  wchar_t progress[80];swprintf(progress,80,L"%zu statement%ls / %zu finding%ls",statements,statements==1?L"":L"s",findings,findings==1?L"":L"s");

  /* Draw wrapped body text with the shared text helper. */
  body(27,progress_y,210,24,progress,13,C_MUTED);

  /* Choose this branch according to the condition shown below. */
  if(initial_interview_complete() && (game.link_count || !intro_active()))button(22,journal_bottom+13,222,40,L"My Findings",A_MANAGE,0);

  if(!intro_active()){                                  /* Choose this branch according to the condition shown below. */
    /* Draw a small label with the shared text helper. The visible text is "INVESTIGATOR TOOLS". */
    label(22,732,222,L"INVESTIGATOR TOOLS");

    /* Draw an action button and register its clickable area. The visible text is
     * "Search". Its action ID is handled later by action().
     */
    button(22,758,106,34,L"Search",A_SEARCH,0);

    /* Draw an action button and register its clickable area. The visible text is
     * "Notebook". Its action ID is handled later by action().
     */
    button(138,758,106,34,L"Notebook",A_NOTEBOOK,0);

    /* Draw an action button and register its clickable area. The visible text is
     * "Display". Its action ID is handled later by action().
     */
    button(22,800,106,34,L"Display",A_DISPLAY,0);
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_TIMER

    /* Declare or initialize the local/shared value used by the following operations. */
    TleFeatureContext timer_context={hwnd,&game,session_id,started_ms,apply_display};

    /* Read elapsed time, pause state and visibility after syncing the timer session. */
    int visible=tle_timer_snapshot(&timer_context,NULL,NULL);

    /* Draw an action button and register its clickable area. The visible text is
     * "Hide Timer". Its action ID is handled later by action().
     */
    button(138,800,106,34,visible?L"Hide Timer":L"Show Timer",A_TIMER,0);

#else                                                   /* Use the alternate compile-time implementation. */

    /* Draw an action button and register its clickable area. The visible text is
     * "Timer". Its action ID is handled later by action().
     */
    button(138,800,106,34,L"Timer",A_TIMER,0);
#endif                                                  /* End this compile-time branch or include guard. */
  }                                                     /* Close the preceding block. */
  headline(eyebrow,heading,desc);                       /* Draw the screen eyebrow, heading and short description. */
}                                                       /* End workspace(). */

/* ------------ Main menu / folder / memorandum ------------ */

/* draw_home()
 * Draw the main menu. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_home(void){
  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(0,0,W,H,C_BG,0);rect(0,0,728,H,C_TOP,0);rect(727,0,2,H,C_GOLD,0);

  /* Draw a small label with the shared text helper. The visible text is "A DESKTOP DETECTIVE GAME". */
  label(92,158,520,L"A DESKTOP DETECTIVE GAME");

  /* Draw text using the serif face through the common text helper. The visible text is "THE LAST". */
  serif(85,235,570,115,L"THE LAST",88,C_WHITE);

  /* Draw text using the serif face through the common text helper. The visible text is "ENTRY". */
  serif(85,339,560,115,L"ENTRY",99,C_WHITE);

  /* Draw wrapped body text with the shared text helper. The visible text is "Some records should never have been found.". */
  body(96,493,560,40,L"Some records should never have been found.",23,C_GOLD);

  /* Draw wrapped body text with the shared text helper. The visible text is "Three cases. Nine suspects. One archive.". */
  body(96,544,540,40,L"Three cases. Nine suspects. One archive.",18,C_MUTED);

  /* Draw an action button and register its clickable area. The visible text is
   * "START INVESTIGATION". Its action ID is handled later by action().
   */
  button(95,604,285,53,L"START INVESTIGATION",A_START,1);

  /* Draw an action button and register its clickable area. The visible text is "HOW
   * TO PLAY". Its action ID is handled later by action().
   */
  button(95,673,285,53,L"HOW TO PLAY",A_HELP,0);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The
   * visible text is "CAMPUS RECORDS OFFICE  /  PRIVATE ARCHIVE".
   */
  text(95,825,600,27,L"CAMPUS RECORDS OFFICE  /  PRIVATE ARCHIVE",12,0,C_MUTED,DT_LEFT);

  /* Draw a titled panel container. The visible text is "ARCHIVE / CONFIDENTIAL". */
  card(787,119,572,652,L"ARCHIVE / CONFIDENTIAL");

  /* Draw a small label with the shared text helper. The visible text is "CASE 001". */
  label(822,222,496,L"CASE 001");

  /* Draw a screen heading using the shared text helper. The visible text is "After Hours". */
  title(822,258,515,L"After Hours",37);

  /* Draw wrapped body text with the shared text helper. The visible text is "A
   * supervisor is dead. An entry log contradicts the first account. Start with the record.".
   */
  body(822,327,497,109,L"A supervisor is dead. An entry log contradicts the first account. Start with the record.",18,C_MUTED);

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(int i=0;i<3;i++){
    /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
    int x=822+i*162;rect(x,472,145,170,C_PANEL2,8);border(x,472,145,170,C_EDGE,8);

    /* Draw text using the serif face through the common text helper. The visible text is "I". */
    serif(x+39,506,94,110,i==0?L"I":i==1?L"II":L"III",64,i==0?C_GOLD:C_MUTED);
  }                                                     /* Close the preceding block. */

  /* Draw a small label with the shared text helper. The visible text is "YOUR FIRST ASSIGNMENT IS SEALED". */
  label(823,703,487,L"YOUR FIRST ASSIGNMENT IS SEALED");
}                                                       /* End draw_home(). */

/* paper_contents()
 * Draw the introduction document inside the folder presentation.
 */
/* Function signature: the types show what enters and what this function returns. */
static void paper_contents(int y,int opened){
  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(476,y,481,opened?292:242,C_PAPER,6);
  line(497,y+35,438,RGB(174,111,90));                   /* Draw a one-pixel horizontal separator. */

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "CONFIDENTIAL MEMORANDUM". */
  text(497,y+51,436,25,L"CONFIDENTIAL MEMORANDUM",15,1,C_INK,DT_LEFT);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "REFERENCE / TLE-001". */
  text(497,y+83,440,25,L"REFERENCE / TLE-001",13,1,C_INK,DT_LEFT);

  if(opened){                                           /* Choose this branch according to the condition shown below. */
    /* Draw wrapped body text with the shared text helper. The visible text is "Three
     * files await review. Read the records. Find what does not fit.".
     */
    body(498,y+125,430,109,L"Three files await review. Read the records. Find what does not fit.",16,C_INK);
    line(498,y+256,316,RGB(174,111,90));                /* Draw a one-pixel horizontal separator. */
  }                                                     /* Close the preceding block. */
}                                                       /* End paper_contents(). */

/* draw_folder()
 * Draw the folder-opening sequence. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_folder(int opening){
  /* Declare or initialize the local/shared value used by the following operations. */
  int t=opening?folder_progress:0;

  /* Declare or initialize the local/shared value used by the following operations. */
  int paper_y=426-(122*t/100), front_y=498+(70*t/100);

  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw
   * the brand/case header and the inline timer when enabled.
   */
  rect(0,0,W,H,C_BG,0);header(L"ARCHIVE ASSIGNMENT  /  PRIVATE");

  /* Draw a small label with the shared text helper. The visible text is "FILE ACCESS GRANTED". */
  label(95,153,780,opening?L"FILE ACCESS GRANTED":L"A NEW FILE HAS ARRIVED");

  /* Draw a screen heading using the shared text helper. The visible text is "The seal is broken.". */
  title(91,190,1110,opening?L"The seal is broken.":L"An assignment awaits.",40);

  /* Draw wrapped body text with the shared text helper. The visible text is "A
   * confidential memorandum has been released from the folder.".
   */
  body(96,251,1110,47,opening?L"A confidential memorandum has been released from the folder.":
      L"Open the sealed folder to reveal your first assignment.",17,C_MUTED);

  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(397,392,651,345,RGB(8,13,14),13);

  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
  rect(410,386,620,318,C_FOLDER,12);border(410,386,620,318,C_GOLD,12);

  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(437,357,263,56,C_FOLDER_LIGHT,8);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "RECORDS OFFICE". */
  text(460,372,238,29,L"RECORDS OFFICE",15,1,C_INK,DT_LEFT|DT_VCENTER);

  /* Draw the introduction document inside the folder presentation. */
  paper_contents(paper_y,opening&&t>55);

  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(410,front_y,620,opening?136:201,C_FOLDER_LIGHT,12);

  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(411,front_y,13,opening?136:201,C_FOLDER,2);

  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
  rect(483,front_y+44,473,68,C_FOLDER,5);border(483,front_y+44,473,68,C_GOLD,5);

  /* Draw wide text with the selected font, bounds, color and DrawText flags.
   * The visible text is "CONFIDENTIAL   /   EYES ONLY". Supply the next part of the
   * surrounding declaration, call or data entry.
   */
  text(504,front_y+56,438,46,L"CONFIDENTIAL   /   EYES ONLY",22,1,C_WHITE,
      DT_LEFT|DT_VCENTER|DT_SINGLELINE);
  line(431,front_y+(opening?118:178),565,C_GOLD);       /* Draw a one-pixel horizontal separator. */

  /* Register a logical rectangle and the action ID triggered by a click. */
  add_hit(410,front_y,620,opening?136:201,opening?A_READ_MEMO:A_FOLDER_OPEN);

  /* Choose this branch according to the condition shown below. */
  if(opening){button(884,775,210,52,L"CLOSE FOLDER",A_FOLDER_CLOSE,0);

              /* Draw an action button and register its clickable area. The visible
               * text is "READ MEMORANDUM". Its action ID is handled later by action().
               */
              button(1110,775,247,52,L"READ MEMORANDUM",A_READ_MEMO,1);}

  /* Use the alternate path when the preceding condition was not selected. */
  else {button(932,775,209,52,L"BACK TO MENU",A_MENU,0);

        /* Draw an action button and register its clickable area. The visible text is
         * "OPEN FILE". Its action ID is handled later by action().
         */
        button(1156,775,210,52,L"OPEN FILE",A_FOLDER_OPEN,1);}

  footer();                                             /* Draw the shared archive footer. */
}                                                       /* End draw_folder(). */

/* draw_memo()
 * Draw the confidential memorandum. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_memo(void){
  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw
   * the brand/case header and the inline timer when enabled.
   */
  rect(0,0,W,H,C_BG,0);header(L"PERSONAL DESK / NEW ASSIGNMENT");

  /* Draw a small label with the shared text helper. The visible text is "A NEW FILE HAS ARRIVED". */
  label(94,122,900,L"A NEW FILE HAS ARRIVED");

  /* Draw a screen heading using the shared text helper. The visible text is "The first clue is a missing truth.". */
  title(90,158,1240,L"The first clue is a missing truth.",35);

  /* Draw wrapped body text with the shared text helper. The visible text is "Read
   * the assignment before opening the incident archive.".
   */
  body(94,214,1080,38,L"Read the assignment before opening the incident archive.",17,C_MUTED);

  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(300,279,850,501,RGB(8,12,13),8);

  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(291,270,854,494,C_PAPER,7);

  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(291,270,10,494,RGB(174,111,90),0);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "CONFIDENTIAL MEMORANDUM". */
  text(344,315,746,45,L"CONFIDENTIAL MEMORANDUM",26,1,C_INK,DT_LEFT|DT_TOP);
  line(345,365,747,RGB(199,188,171));                   /* Draw a one-pixel horizontal separator. */

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "TO: ARCHIVE INVESTIGATOR". */
  text(345,387,742,25,L"TO: ARCHIVE INVESTIGATOR",14,1,C_INK,DT_LEFT);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "FROM: CAMPUS RECORDS OFFICE". */
  text(345,413,742,25,L"FROM: CAMPUS RECORDS OFFICE",14,0,C_INK,DT_LEFT);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The
   * visible text is "SUBJECT: THREE UNRESOLVED CASES".
   */
  text(345,439,742,25,L"SUBJECT: THREE UNRESOLVED CASES",14,0,C_INK,DT_LEFT);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "Investigator,". */
  text(345,483,740,26,L"Investigator,",18,1,C_INK,DT_LEFT);

  /* Draw wrapped body text with the shared text helper. */
  body(345,518,743,198,
     L"Three campus incidents await review.\n\n"
     L"Interview the people involved. Compare their statements with records. Follow discrepancies and submit an accusation backed by two or three findings.\n\n"
     L"A lie is a lead. It is not a verdict.",17,C_INK);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "— Campus Records Office". */
  text(345,711,730,29,L"— Campus Records Office",17,1,C_INK,DT_LEFT);

  /* Draw an action button and register its clickable area. The visible text is "BACK
   * TO FOLDER". Its action ID is handled later by action().
   */
  button(646,786,220,49,L"BACK TO FOLDER",A_FOLDER_CLOSE,0);

  /* Draw an action button and register its clickable area. The visible text is "OPEN
   * ARCHIVE". Its action ID is handled later by action().
   */
  button(888,786,260,49,L"OPEN ARCHIVE",A_CASES,1);
  footer();                                             /* Draw the shared archive footer. */
}                                                       /* End draw_memo(). */


/* page_controls()
 * Draw previous/next controls for a paginated list.
 */
/* Function signature: the types show what enters and what this function returns. */
static void page_controls(size_t page,size_t count,size_t rows,int x,int y,int prev,int next){
 /* Declare or initialize the local/shared value used by the following operations. */
 wchar_t caption[80];

 /* Format wide text within its buffer limit. */
 swprintf(caption,80,L"%zu / %zu",page+1,count?(count+rows-1)/rows:1);

 /* Draw wide text with the selected font, bounds, color and DrawText flags. */
 text(x,y+8,90,25,caption,13,0,C_MUTED,DT_LEFT);

 /* Choose this branch according to the condition shown below. */
 if(page)button(x+88,y,72,34,L"Prev",prev,0);

 /* Choose this branch according to the condition shown below. */
 if((page+1)*rows<count)button(x+168,y,72,34,L"Next",next,0);
}                                                       /* End page_controls(). */

/* draw_cases()
 * Draw the case archive. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_cases(void){
 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw
  * the brand/case header and the inline timer when enabled.
  */
 rect(0,0,W,H,C_BG,0);header(L"ARCHIVE / CASE FILES");

 /* Draw a small label with the shared text helper. The visible text is "CAMPUS INCIDENT ARCHIVE". */
 label(80,135,900,L"CAMPUS INCIDENT ARCHIVE");

 /* Draw a screen heading using the shared text helper. The visible text is "Active case files". */
 title(79,170,1070,L"Active case files",43);

 /* Draw wrapped body text with the shared text helper. The visible text is "Select a
  * campus investigation. Each file has its own statements and records.".
  */
 body(82,233,1120,48,L"Select a campus investigation. Each file has its own statements and records.",18,C_MUTED);

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(size_t i=0;i<tle_case_count() && i<3;i++){
  /* Return one catalog entry, or NULL when the index is outside the list. */
  const TleCaseInfo *c=tle_case_at(i);int x=72+(int)i*456;

  /* Format wide text within its buffer limit. */
  wchar_t file[80];swprintf(file,80,L"FILE %03d / RESTRICTED",c->id);
  card(x,322,418,421,file);                             /* Draw a titled panel container. */

  /* Draw a screen heading using the shared text helper. */
  title(x+25,397,367,wide(c->title),i==2?28:32);

  /* Draw wrapped body text with the shared text helper. */
  body(x+25,462,367,80,wide(c->focus),16,C_MUTED);
  line(x+25,546,368,C_EDGE);                            /* Draw a one-pixel horizontal separator. */

  /* Draw wrapped body text with the shared text helper. The visible text is "3 suspects / Evidence / Statements". */
  body(x+25,575,360,52,L"3 suspects / Evidence / Statements",16,C_WHITE);

  /* Draw a small status tag. The visible text is "CASE CLOSED". */
  status(x+25,633,190,(completed_cases&(1u<<i))?L"CASE CLOSED":c->content?L"READY TO OPEN":c->story?L"STORY PREVIEW":L"IN PREPARATION",c->content?C_MINT:C_MUTED);

  /* Draw an action button and register its clickable area. The visible text is
   * "REPLAY CASE". Its action ID is handled later by action().
   */
  button(x+223,674,169,46,(completed_cases&(1u<<i))?L"REPLAY CASE":c->content?L"OPEN CASE FILE":c->story?L"PREVIEW CASE":L"VIEW STATUS",A_CASE_BASE+(int)i,c->content!=NULL);
 }                                                      /* Close the preceding block. */

 /* Draw an action button and register its clickable area. The visible text is "BACK
  * TO MEMO". Its action ID is handled later by action().
  */
 button(73,780,198,49,L"BACK TO MEMO",A_READ_MEMO,0);footer();
}                                                       /* End draw_cases(). */

/* draw_brief()
 * Draw the case briefing. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_brief(void){
 /* Return active compiled case content, or NULL when no case is active. Return
  * presentation-only preview data for an unfinished case when available.
  */
 const TleCaseContent *c=content();const TleCaseStory *s=story_preview();

 /* Declare or initialize the local/shared value used by the following operations. */
 const TleSuspect *roster=c?c->suspects:s->suspects;

 /* Declare or initialize the local/shared value used by the following operations. */
 size_t roster_count=c?c->suspect_count:s->suspect_count;

 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw
  * the brand/case header and the inline timer when enabled.
  */
 rect(0,0,W,H,C_BG,0);header(case_heading());

 /* Draw a small label with the shared text helper. The visible text is "INCIDENT FILE / STORY PREVIEW". */
 label(91,128,860,s?L"INCIDENT FILE / STORY PREVIEW":L"INCIDENT FILE / RESTRICTED");

 /* Draw a screen heading using the shared text helper. */
 title(89,166,1220,wide(game.active_case->title),44);

 /* Draw wrapped body text with the shared text helper. */
 body(94,229,1210,49,wide(s?s->hook:c->guide?c->guide->hook:game.active_case->focus),18,C_MUTED);

 /* Draw a titled panel container. The visible text is "INCIDENT SUMMARY". */
 card(92,294,817,440,L"INCIDENT SUMMARY");

 /* Draw wrapped body text with the shared text helper. */
 body(118,367,742,177,wide(s?s->briefing:c->briefing),18,C_WHITE);

 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a small label with the shared text helper. */
 rect(120,566,742,137,C_PANEL2,9);label(140,588,672,s?L"STORY OBJECTIVE":L"YOUR OBJECTIVE");

 /* Draw wrapped body text with the shared text helper. The visible text is "Read the
  * records. Test each statement. Follow a lead. Accuse only with evidence.".
  */
 body(140,625,679,65,s?wide(s->objective):c->guide?wide(c->guide->first_objective):L"Read the records. Test each statement. Follow a lead. Accuse only with evidence.",17,C_WHITE);

 /* Draw a titled panel container. The visible text is "CASE PERSONNEL". */
 card(935,294,414,440,L"CASE PERSONNEL");

 /* Call victim_profile with the arguments shown; follow the declaration for its return contract. */
 const VictimProfile *victim=victim_profile(game.active_case->id);

 /* Declare or initialize the local/shared value used by the following operations. */
 int suspect_y=367,suspect_step=108;

 if(victim){                                            /* Choose this branch according to the condition shown below. */
  /* Render the case-specific portrait or a neutral fallback. */
  draw_character_portrait(962,360,68,74,game.active_case->id,0);

  /* Draw a small label with the shared text helper. The visible text is "VICTIM FILE". */
  label(1047,360,278,L"VICTIM FILE");
  title(1047,382,278,victim->name,19);                  /* Draw a screen heading using the shared text helper. */

  /* Draw wrapped body text with the shared text helper. */
  body(1047,408,278,25,victim->role,15,C_MUTED);
  line(961,445,362,C_EDGE);                             /* Draw a one-pixel horizontal separator. */

  /* Draw a small label with the shared text helper. The visible text is "PERSONS OF INTEREST". */
  label(962,457,362,L"PERSONS OF INTEREST");

  /* Update the value or counter shown; later checks/drawing use the updated state. */
  suspect_y=483;suspect_step=78;
 }                                                      /* Close the preceding block. */

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(size_t i=0;i<roster_count && i<3;i++){
  /* Declare or initialize the local/shared value used by the following operations. */
  const TleSuspect *p=&roster[i];int y=suspect_y+(int)i*suspect_step;

  if(victim){                                           /* Choose this branch according to the condition shown below. */
   /* Render a suspect portrait and its surrounding dossier treatment. */
   draw_portrait(962,y,58,63,p);
   title(1040,y+6,285,wide(p->name),19);                /* Draw a screen heading using the shared text helper. */

   /* Draw wrapped body text with the shared text helper. */
   body(1040,y+32,285,28,wide(p->role),15,C_MUTED);
  /* Finish this block/table entry and continue with the surrounding operation. */
  }else{
   /* Render a suspect portrait and its surrounding dossier treatment. */
   draw_portrait(962,y,78,85,p);
   title(1058,y+13,265,wide(p->name),19);               /* Draw a screen heading using the shared text helper. */

   /* Draw wrapped body text with the shared text helper. */
   body(1058,y+45,265,32,wide(p->role),15,C_MUTED);
  }                                                     /* Close the preceding block. */
 }                                                      /* Close the preceding block. */

 /* Check identifiers or bounds before using the selected item. */
 if(s)body(94,758,720,60,L"Story preview only. Evidence analysis and final accusations are not yet available.",15,C_MUTED);

 /* Draw an action button and register its clickable area. The visible text is "BACK
  * TO CASES". Its action ID is handled later by action().
  */
 button(845,779,235,51,L"BACK TO CASES",A_CASES,0);

 /* Draw an action button and register its clickable area. The visible text is "VIEW
  * INTERVIEWS". Its action ID is handled later by action().
  */
 button(1104,779,244,51,s?L"VIEW INTERVIEWS":L"START INVESTIGATION",A_INVESTIGATE,1);footer();
}                                                       /* End draw_brief(). */
/* A read-only narrative screen uses the same cards, typography and portraits
   as the playable investigation, but never collects a claim or files a link. */

/* draw_story()
 * Draw the unfinished-case story preview. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_story(void){
 /* Return presentation-only preview data for an unfinished case when available. Read
  * the selected person from the optional story preview.
  */
 const TleCaseStory *s=story_preview();const TleSuspect *p=story_suspect();

 /* Find the selected scripted answer in the optional story preview. */
 const TleDialogue *answer=story_answer();

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!s || !p)return;

 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw
  * the brand/case header and the inline timer when enabled.
  */
 rect(0,0,W,H,C_BG,0);header(case_heading());

 /* Draw a small label with the shared text helper. The visible text is "CASE FILE / STORY PREVIEW". */
 label(91,128,1000,L"CASE FILE / STORY PREVIEW");

 /* Draw a screen heading using the shared text helper. The visible text is "Suspect Interviews". */
 title(89,166,1220,L"Suspect Interviews",42);

 /* Draw wrapped body text with the shared text helper. */
 body(94,229,1210,45,L"Read the draft accounts. Findings and accusations will be available when the analysis is complete.",18,C_MUTED);

 /* Draw a titled panel container. The visible text is "PERSON OF INTEREST". */
 card(92,294,376,440,L"PERSON OF INTEREST");

 /* Render a suspect portrait and its surrounding dossier treatment. */
 draw_portrait(116,361,328,180,p);
 title(116,554,328,wide(p->name),25);                   /* Draw a screen heading using the shared text helper. */

 /* Draw wrapped body text with the shared text helper. */
 body(116,590,328,32,wide(p->role),16,C_MUTED);

 /* Draw a one-pixel horizontal separator. Draw a small label with the shared text helper. */
 line(116,627,328,C_EDGE);label(116,641,328,L"SWITCH SUSPECT");

 /* Walk the suspect roster rather than assuming IDs equal row positions. */
 for(size_t i=0;i<s->suspect_count && i<3;i++){
  /* Convert UTF-8 application text to wide characters for Win32/GDI drawing. */
  wchar_t name[48];wcsncpy(name,wide(s->suspects[i].name),47);name[47]=0;

  /* Call wcschr with the arguments shown; follow the declaration for its return contract. */
  wchar_t *space=wcschr(name,L' ');if(space)*space=0;

  /* Draw an action button and register its clickable area. Its action ID is handled later by action(). */
  button(116+(int)i*110,671,102,44,name,A_STORY_PERSON_BASE+(int)i,i==story_person);
 }                                                      /* Close the preceding block. */

 /* Draw a titled panel container. The visible text is "INTERVIEW RECORD". */
 card(490,294,859,440,L"INTERVIEW RECORD");
 /* Declare or initialize the local/shared value used by the following operations. */
 size_t shown=0;

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(size_t i=0;i<s->interview_count && shown<4;i++)if(s->interviews[i].suspect_id==p->id){
  /* Draw a radio-style selectable row and connect it to an action. Its action ID is handled later by action(). */
  select_row(514,361+(int)shown*50,811,44,wide(s->interviews[i].question),story_question==(int)i,A_STORY_QUESTION_BASE+(int)i);
  /* Update the value or counter shown; later checks/drawing use the updated state. */
  shown++;
 }                                                      /* Close the preceding block. */

 /* Draw a one-pixel horizontal separator. Draw a small label with the shared text helper. */
 line(514,568,811,C_EDGE);label(514,583,811,L"RESPONSE");

 /* Draw wrapped body text with the shared text helper. The visible text is "Select a question to read the recorded response.". */
 body(514,615,811,95,answer?wide(answer->response):L"Select a question to read the recorded response.",18,answer?C_WHITE:C_MUTED);

 /* Draw an action button and register its clickable area. The visible text is "BACK
  * TO BRIEFING". Its action ID is handled later by action().
  */
 button(92,779,235,51,L"BACK TO BRIEFING",A_BRIEF,0);

 /* Draw an action button and register its clickable area. The visible text is "BACK
  * TO CASES". Its action ID is handled later by action().
  */
 button(345,779,235,51,L"BACK TO CASES",A_CASES,0);

 /* Draw an action control with its enabled/disabled state. */
 toolbar_button(1035,781,314,L"ANALYSIS LOCKED",A_ANALYSIS,0);
 footer();                                              /* Draw the shared archive footer. */
}                                                       /* End draw_story(). */

/* wizard_ready()
 * Check whether the current comparison has the required explicit selections.
 */
/* Function signature: the types show what enters and what this function returns. */
static int wizard_ready(void){
 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return initial_interview_complete() && evidence_chosen && statement_chosen && interpretation_chosen &&

        /* Convert a visible row index into its evidence card without treating the
         * row as a stable record ID. Convert a collected-statement row index into its claim
         * card.
         */
        evidence_at((size_t)evidence) && claim_at((size_t)claim) &&

        /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
        interpretation>=TLE_SUPPORTS && interpretation<=TLE_INSUFFICIENT;
}                                                       /* End wizard_ready(). */

/* wizard_can_advance()
 * Check whether the current evidence-link step may advance.
 */
/* Function signature: the types show what enters and what this function returns. */
static int wizard_can_advance(void){
 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return initial_interview_complete() && link_step==LINK_EVIDENCE && evidence_chosen && evidence_at((size_t)evidence)!=NULL;
}                                                       /* End wizard_can_advance(). */

/* wizard_steps()
 * Draw the current step indicators for evidence comparison.
 */
/* Function signature: the types show what enters and what this function returns. */
static void wizard_steps(void){
 /* Declare or initialize the local/shared value used by the following operations. */
 const wchar_t *names[]={editing_from_findings?L"SAVED RECORD":L"01  EXAMINE RECORD",editing_from_findings?L"EDIT FINDING":L"02  COMPARE AND SAVE"};

 /* Declare or initialize the local/shared value used by the following operations. */
 const int xs[]={305,835};

 /* Declare or initialize the local/shared value used by the following operations. */
 const int widths[]={506,573};

 /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
 int current=link_step==LINK_EVIDENCE?0:1;

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(int i=0;i<2;i++){
  /* Draw a filled rectangle or rounded panel and release the temporary brush. */
  rect(xs[i],270,widths[i],42,i==current?C_PANEL2:C_PANEL,7);

  /* Draw a panel outline without filling its center. */
  border(xs[i],270,widths[i],42,i==current?C_GOLD:C_EDGE,7);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. */
  text(xs[i]+14,281,widths[i]-28,24,names[i],14,i==current,i==current?C_GOLD:C_MUTED,DT_LEFT|DT_SINGLELINE);
 }                                                      /* Close the preceding block. */
}                                                       /* End wizard_steps(). */

/* draw_analysis()
 * Draw the combined evidence board and comparison wizard. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_analysis(void){
 /* Convert a visible row index into its evidence card without treating the row as a stable record ID. */
 const TleEvidenceCard *e=evidence_chosen?evidence_at((size_t)evidence):NULL;

 /* Declare or initialize the local/shared value used by the following operations. */
 const wchar_t *headings[]={L"Examine a Record",L"Compare and Save a Finding",L"Finding Saved"};

 /* Declare or initialize the local/shared value used by the following operations. */
 const wchar_t *hints[]={L"Select a record and examine the original evidence.",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"Choose a statement and decide how the record relates to it.",

  /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
  L"Your finding is filed. Continue with the investigation."};

 /* Draw the shared sidebar, journal, tool buttons and screen heading. Supply
  * the next part of the surrounding declaration, call or data entry.
  */
 workspace(2,editing_from_findings?L"MY FINDINGS / EDIT":L"CASE FILE / EVIDENCE BOARD",
           editing_from_findings?L"Edit Your Finding":headings[link_step],
           editing_from_findings?L"Review your saved comparison. Save changes or return to My Findings.":hints[link_step]);

 /* Choose this branch according to the condition shown below. */
 if(link_step!=LINK_SAVED)wizard_steps();

 /* Check identifiers or bounds before using the selected item. */
 if(link_step==LINK_EVIDENCE){
  /* Draw a titled panel container. The visible text is "AVAILABLE RECORDS". */
  card(305,336,506,400,L"AVAILABLE RECORDS");

  /* Walk this case's evidence cards; availability still needs a lookup check. */
  for(size_t i=evidence_page*4;i<evidence_count() && i<evidence_page*4+4;i++){
   /* Convert a visible row index into its evidence card without treating the row as a stable record ID. */
   const TleEvidenceCard *item=evidence_at(i);

   /* Draw a radio-style selectable row and connect it to an action. Its action ID is handled later by action(). */
   select_row(326,407+(int)(i%4)*70,465,60,wide(item->title),evidence_chosen && evidence==(int)i,A_EVIDENCE_BASE+(int)i);
  }                                                     /* Close the preceding block. */

  /* Draw previous/next controls for a paginated list. Count the evidence cards currently visible under the reveal rules. */
  page_controls(evidence_page,evidence_count(),4,330,695,A_EPREV,A_ENEXT);

  /* Draw a titled panel container. The visible text is "SELECTED RECORD". */
  card(835,336,573,400,L"SELECTED RECORD");

  if(e){                                                /* Choose this branch according to the condition shown below. */
   /* Load the case/record evidence prop once and reuse its cached bitmap. */
   HBITMAP image=!high_contrast?evidence_asset_bitmap(game.active_case->id,e->record.id):NULL;

   /* Scale a prop bitmap into its allotted area using an off-screen surface. */
   int visual=image && !evidence_text_mode && draw_evidence_asset(image,860,395,522,333);

   /* Check identifiers or bounds before using the selected item. */
   if(!visual){title(860,410,516,wide(e->title),24);body(860,470,516,246,wide(e->text),19,C_WHITE);}

   /* Check identifiers or bounds before using the selected item. */
   if(image && (visual || evidence_text_mode))button(1214,344,166,36,evidence_text_mode?L"VIEW PROP":L"VIEW TEXT",A_EVIDENCE_VIEW,0);
  }                                                     /* Close the preceding block. */

  /* Use the alternate path when the preceding condition was not selected. */
  else body(860,418,516,160,L"Choose a record on the left. Look for a detail that can help check a suspect's account.",19,C_MUTED);

  /* Draw an action button and register its clickable area. The visible text is "BACK
   * TO INTERVIEWS". Its action ID is handled later by action().
   */
  button(305,803,260,52,L"BACK TO INTERVIEWS",A_SUSPECTS,0);

  /* Choose this branch according to the condition shown below. */
  if(wizard_can_advance())button(1079,803,330,52,L"COMPARE STATEMENT",A_WIZARD_NEXT,1);

  /* Use the alternate path when the preceding condition was not selected. */
  else toolbar_button(1079,805,330,L"COMPARE STATEMENT",A_WIZARD_NEXT,0);

 /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
 }else if(link_step==LINK_COMPARE){
  /* Draw a titled panel container. The visible text is "SELECTED RECORD". */
  card(305,326,506,308,L"SELECTED RECORD");

  if(e){                                                /* Choose this branch according to the condition shown below. */
   /* Load the case/record evidence prop once and reuse its cached bitmap. */
   HBITMAP image=!high_contrast?evidence_asset_bitmap(game.active_case->id,e->record.id):NULL;

   /* Scale a prop bitmap into its allotted area using an off-screen surface. */
   int visual=image && !evidence_text_mode && draw_evidence_asset(image,329,385,458,241);

   /* Check identifiers or bounds before using the selected item. */
   if(!visual){body(329,389,458,31,wide(e->title),19,C_GOLD);body(329,427,458,197,wide(e->text),17,C_WHITE);}

   /* Check identifiers or bounds before using the selected item. */
   if(image && (visual || evidence_text_mode))button(621,334,166,36,evidence_text_mode?L"VIEW PROP":L"VIEW TEXT",A_EVIDENCE_VIEW,0);
  }                                                     /* Close the preceding block. */

  /* Draw a titled panel container. The visible text is "CHOOSE A STATEMENT". */
  card(835,326,573,308,L"CHOOSE A STATEMENT");

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(size_t i=claim_page*4;i<claim_count() && i<claim_page*4+4;i++){
   /* Convert a collected-statement row index into its claim card. */
   const TleClaimCard *item=claim_at(i);

   /* Draw a radio-style selectable row and connect it to an action. Its action ID is handled later by action(). */
   select_row(851,388+(int)(i%4)*50,541,47,wide(item->text),statement_chosen && claim==(int)i,A_CLAIM_BASE+(int)i);
  }                                                     /* Close the preceding block. */

  /* Draw previous/next controls for a paginated list. Count the statements actually collected by the player. */
  page_controls(claim_page,claim_count(),4,856,595,A_CPREV,A_CNEXT);

  /* Choose this branch according to the condition shown below. */
  if(!claim_count())body(856,408,526,110,L"Interview a suspect to collect a statement first.",17,C_MUTED);

  /* Draw a small label with the shared text helper. The visible text is "WHAT DOES THIS RECORD SHOW?". */
  label(305,646,1104,L"WHAT DOES THIS RECORD SHOW?");

  /* Declare or initialize the local/shared value used by the following operations. */
  const wchar_t *choices[]={L"Supports",L"Contradicts",L"Inconclusive"};

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(int i=0;i<3;i++)select_row(305+i*371,674,362,60,choices[i],interpretation_chosen && interpretation==i,A_INTERPRET_BASE+i);

  /* Draw an action button and register its clickable area. The visible text is "BACK
   * TO MY FINDINGS". Its action ID is handled later by action().
   */
  button(305,803,280,52,editing_from_findings?L"BACK TO MY FINDINGS":L"BACK TO RECORDS",A_WIZARD_BACK,0);

  /* Choose this branch according to the condition shown below. */
  if(wizard_ready())button(1109,803,300,52,editing_from_findings?L"SAVE CHANGES":L"SAVE FINDING",A_SAVE_LINK,1);

  /* Use the alternate path when the preceding condition was not selected. */
  else toolbar_button(1109,805,300,editing_from_findings?L"SAVE CHANGES":L"SAVE FINDING",A_SAVE_LINK,0);
 /* Finish this block/table entry and continue with the surrounding operation. */
 }else{
  /* Look up evidence and hide reveal-only evidence before the reveal. */
  const TleEvidenceCard *saved_e=last_saved_valid?tle_case_evidence(game.active_case,last_saved_link.evidence_id,game.reveal_unlocked):NULL;

  /* Look up a claim and hide reveal-only claims before the reveal. */
  const TleClaimCard *saved_c=last_saved_valid?tle_case_claim(game.active_case,last_saved_link.claim_id,game.reveal_unlocked):NULL;

  /* Draw a titled panel container. The visible text is "FINDING SAVED / YOUR NEXT STEP". */
  card(305,270,1104,464,L"FINDING SAVED / YOUR NEXT STEP");

  if(saved_e && saved_c){                               /* Choose this branch according to the condition shown below. */
   /* Draw a screen heading using the shared text helper. */
   title(329,346,1056,wide(saved_e->title),25);

   /* Draw wrapped body text with the shared text helper. */
   body(329,410,1056,82,wide(saved_c->text),21,C_WHITE);

   /* Draw a small status tag. */
   status(329,510,305,interp_names[last_saved_link.interpretation],C_GOLD);
  }                                                     /* Close the preceding block. */

  /* Look up a suspect by ID; return NULL if the case or ID is unavailable. Resolve
   * the human speaker, including identity topics whose subject ID is a document or
   * credential.
   */
  const TleSuspect *speaker=saved_c?tle_case_suspect(game.active_case,claim_speaker(saved_c)):NULL;

  /* Convert UTF-8 application text to wide characters for Win32/GDI drawing. */
  wchar_t first[48],next[128];wcsncpy(first,speaker?wide(speaker->name):L"the suspect",47);first[47]=0;

  /* Choose this branch according to the condition shown below. */
  if(speaker){wchar_t *space=wcschr(first,L' ');if(space)*space=0;}

  swprintf(next,128,L"FOLLOW UP WITH %ls",first);       /* Format wide text within its buffer limit. */

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(wchar_t *ch=next;*ch;ch++)*ch=(wchar_t)towupper((wint_t)*ch);

  /* Draw wrapped body text with the shared text helper. The visible text is
   * "Recheck the record and your interpretation before continuing.".
   */
  body(329,571,1056,78,intro_review_needed?L"Recheck the record and your interpretation before continuing.":intro_active()?L"Ask the suspect to explain the record. The response may lead to new information.":
       L"Discuss this record with the suspect, or keep investigating. Your finding is not a verdict.",19,C_WHITE);

  /* Choose this branch according to the condition shown below. */
  if(intro_review_needed)button(1050,803,359,52,L"RECHECK FINDING",A_REVISE_SAVED,1);
  /* Use the alternate path when the preceding condition was not selected. */
  else{
   /* Choose this branch according to the condition shown below. */
   if(!intro_active())button(305,803,360,52,can_accuse()?L"REVIEW FINDINGS":L"KEEP INVESTIGATING",can_accuse()?A_MANAGE:A_NEW_LINK,0);

   /* Draw an action button and register its clickable area. Its action ID is handled later by action(). */
   button(1000,803,409,52,next,A_ASK,1);
  }                                                     /* Close the preceding block. */
 }                                                      /* Close the preceding block. */
}                                                       /* End draw_analysis(). */

/* draw_legacy_suspects()
 * Draw the fallback suspect screen for cases without interactive questions. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_legacy_suspects(void){
 /* Return active compiled case content, or NULL when no case is active. Return the
  * currently selected suspect, with an index bound check.
  */
 const TleCaseContent *c=content();const TleSuspect *p=person();

 /* Draw the shared sidebar, journal, tool buttons and screen heading. Check
  * whether the guided opening still precedes the first reveal. Check whether the guided
  * opening still precedes the first reveal.
  */
 workspace(3,L"CASE FILE / INTERVIEWS",intro_active()?first_interview_title():L"Suspect Interviews",
  intro_active()?L"Start with the first account given to the investigators.":L"Choose a person, read their account, and check it against the records.");

 /* Draw a titled panel container. The visible text is "PERSON OF INTEREST". */
 card(305,270,375,490,L"PERSON OF INTEREST");

 /* Render a suspect portrait and its surrounding dossier treatment. */
 draw_portrait(418,343,147,160,p);

 /* Draw a screen heading using the shared text helper. The visible text is "Select a suspect". */
 title(328,526,331,p?wide(p->name):L"Select a suspect",26);

 /* Draw wrapped body text with the shared text helper. */
 body(329,568,327,36,p?wide(p->role):L"",17,C_MUTED);

 /* Draw a small label with the shared text helper. The visible text is "FIRST INTERVIEW". */
 label(329,608,326,intro_active()?L"FIRST INTERVIEW":L"SELECT A SUSPECT");

 /* Walk the suspect roster rather than assuming IDs equal row positions. */
 for(size_t i=0;i<c->suspect_count && i<3;i++){
  /* Check identifiers or bounds before using the selected item. */
  if(!intro_active() || c->suspects[i].id==first_suspect_id()){
   /* Draw a radio-style selectable row and connect it to an action. Its action ID is handled later by action(). */
   select_row(329,642+(int)i*38,326,34,wide(c->suspects[i].name),suspect==(int)i,A_SUSPECT_BASE+(int)i);
  /* Finish this block/table entry and continue with the surrounding operation. */
  }else{
   /* Declare or initialize the local/shared value used by the following operations. */
   int row_y=642+(int)i*38;

   /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
   rect(329,row_y,326,34,C_PANEL,7);border(329,row_y,326,34,C_EDGE,7);

   /* Measure and vertically position wrapped text within its area. Convert UTF-8
    * application text to wide characters for Win32/GDI drawing.
    */
   centered_body(344,row_y,296,34,wide(c->suspects[i].name),15,0,C_MUTED);
  }                                                     /* Close the preceding block. */
 }                                                      /* Close the preceding block. */

 /* Draw a titled panel container. The visible text is "INTERVIEW RECORD". */
 card(703,270,705,490,L"INTERVIEW RECORD");

 /* Draw a small label with the shared text helper. The visible text is "STATEMENTS ON FILE". */
 label(728,342,621,L"STATEMENTS ON FILE");
 /* Declare or initialize the local/shared value used by the following operations. */
 int y=380;

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(size_t i=0;i<c->claim_count;i++){
  /* Declare or initialize the local/shared value used by the following operations. */
  const TleClaimCard *cl=&c->claims[i];

  /* Use the reveal state to decide whether this path is available. */
  if(p && claim_speaker(cl)==p->id && tle_case_claim(game.active_case,cl->record.id,game.reveal_unlocked)){
   /* Draw wrapped body text with the shared text helper. */
   body(729,y,642,95,wide(cl->text),18,C_WHITE);y+=104;
  }                                                     /* Close the preceding block. */
 }                                                      /* Close the preceding block. */
 if(intro_active()){                                    /* Choose this branch according to the condition shown below. */
  /* Draw a one-pixel horizontal separator. Draw a small label with the shared text helper. */
  line(730,594,649,C_EDGE);label(728,616,632,L"YOUR NEXT STEP");

  /* Draw wrapped body text with the shared text helper. */
  body(729,653,640,70,L"A statement is what someone says happened. A record can help you check it. Examine the first record next.",17,C_WHITE);
 /* Finish this block/table entry and continue with the surrounding operation. */
 }else{
  /* Find the scripted dialogue for the selected suspect. */
  const TleDialogue *d=p?tle_case_dialogue(game.active_case,p->id):NULL;

  /* Choose this branch according to the condition shown below. */
  if(d)button(305,803,310,52,L"INTERVIEW NOTES",A_RESPONSE,0);

  /* Choose this branch according to the condition shown below. */
  if(!p)body(729,390,642,120,L"Select a suspect on the left to read their account. Then check that account against the records.",19,C_MUTED);
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(p)button(1030,803,379,52,intro_active()?first_record_action():L"COMPARE RECORDS",A_COMPARE_ACCOUNT,1);

 /* Use the alternate path when the preceding condition was not selected. */
 else toolbar_button(1030,803,379,L"COMPARE RECORDS",A_COMPARE_ACCOUNT,0);
}                                                       /* End draw_legacy_suspects(). */

/* draw_suspects()
 * Draw the suspect interviews. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_suspects(void){
 /* Return active compiled case content, or NULL when no case is active. Return the
  * currently selected suspect, with an index bound check.
  */
 const TleCaseContent *c=content();const TleSuspect *p=person();

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!c->question_count){draw_legacy_suspects();return;}

 /* Check reveal state before showing this interview question. */
 const TleInterviewQuestion *q=active_question>=0 && question_available((size_t)active_question) && p &&

  /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
  c->questions[active_question].dialogue.suspect_id==p->id?&c->questions[active_question]:NULL;

 /* Draw the shared sidebar, journal, tool buttons and screen heading. Check
  * whether the guided opening still precedes the first reveal. Check whether the guided
  * opening still precedes the first reveal.
  */
 workspace(3,L"CASE FILE / INTERVIEWS",intro_active()?first_interview_title():L"Suspect Interviews",
  intro_active()?L"Complete the initial questions, then compare the account with the first record.":L"Ask regular questions first. Saved findings unlock evidence-based follow-ups.");

 /* Draw a titled panel container. The visible text is "PERSON OF INTEREST". */
 card(305,270,376,490,L"PERSON OF INTEREST");

 /* Render a suspect portrait and its surrounding dossier treatment. */
 draw_portrait(329,342,328,196,p);

 /* Draw a screen heading using the shared text helper. The visible text is "Select a suspect". */
 title(329,554,328,p?wide(p->name):L"Select a suspect",26);

 /* Draw wrapped body text with the shared text helper. The visible text is "Choose someone below.". */
 body(329,592,328,34,p?wide(p->role):L"Choose someone below.",16,C_MUTED);

 /* Draw a one-pixel horizontal separator. Draw a small label with the shared text helper. */
 line(329,630,328,C_EDGE);label(329,646,328,L"SWITCH SUSPECT");

 /* Walk the suspect roster rather than assuming IDs equal row positions. */
 for(size_t i=0;i<c->suspect_count && i<3;i++){
  /* Convert UTF-8 application text to wide characters for Win32/GDI drawing. */
  wchar_t name[48];wcsncpy(name,wide(c->suspects[i].name),47);name[47]=0;

  /* Call wcschr with the arguments shown; follow the declaration for its return contract. */
  wchar_t *space=wcschr(name,L' ');if(space)*space=0;

  /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
  int x=329+(int)i*110,active=suspect==(int)i;

  /* Check whether the guided opening still precedes the first reveal. Find the person attached to the guided opening claim. */
  int enabled=!intro_active() || c->suspects[i].id==first_suspect_id();

  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
  rect(x,677,102,48,active?C_PANEL2:C_PANEL,7);border(x,677,102,48,active?C_GOLD:C_EDGE,7);

  /* Draw a button label inside its bounds. */
  button_caption(x,677,102,48,name,14,active,active?C_GOLD:C_MUTED);

  /* Choose this branch according to the condition shown below. */
  if(enabled)add_hit(x,677,102,48,A_SUSPECT_BASE+(int)i);
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(intro_active())body(329,734,328,20,L"More interviews unlock after the first lead.",12,C_MUTED);

 /* Build a page of available questions and evidence discussions for the selected suspect. */
 InterviewChoice choices[4];size_t total=interview_choices(p,0,NULL,0);

 /* Choose this branch according to the condition shown below. */
 if(interview_page*4>=total)interview_page=0;

 /* Build a page of available questions and evidence discussions for the selected suspect. */
 interview_choices(p,interview_page*4,choices,4);

 /* Declare or initialize the local/shared value used by the following operations. */
 size_t shown=total>interview_page*4?total-interview_page*4:0;if(shown>4)shown=4;

 /* Declare or initialize the local/shared value used by the following operations. */
 int expanded=total>2;

 /* Declare or initialize the local/shared value used by the following operations. */
 int response_y=expanded?561:526;

 /* Draw a titled panel container. The visible text is "INITIAL INTERVIEW". */
 card(703,270,705,expanded?273:238,intro_active()?L"INITIAL INTERVIEW":L"INTERVIEW QUESTIONS");

 /* Count answered and available questions for a suspect. */
 size_t regular_count=0,answered=interview_progress(p,&regular_count);

 /* Format wide text within its buffer limit. */
 wchar_t progress[80];swprintf(progress,80,L"%zu / %zu regular questions asked",answered,regular_count);

 /* Choose this branch according to the condition shown below. */
 if(p)text(1015,290,369,22,progress,12,1,answered==regular_count?C_MINT:C_MUTED,DT_RIGHT|DT_SINGLELINE);

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(size_t i=0;i<shown;i++){
  /* Format wide text within its buffer limit. Convert UTF-8 application text to wide characters for Win32/GDI drawing. */
  wchar_t item[320];swprintf(item,320,L"%ls%ls%ls",choices[i].action>=A_TOPIC_BASE?L"FOLLOW-UP: ":L"",wide(choices[i].text),choices[i].asked?L"  \x2713":L"");

  /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
  int row_y=shown<=2?341+(int)i*73:334+(int)i*43;

  /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
  int row_h=shown<=2?62:40;

  /* Draw a radio-style selectable row and connect it to an action. */
  select_row(726,row_y,659,row_h,item,choices[i].active,choices[i].action);
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(total>4)page_controls(interview_page,total,4,726,506,A_QPREV,A_QNEXT);

 /* Choose this branch according to the condition shown below. */
 if(!p)body(726,350,659,100,L"Choose a suspect to begin.",18,C_MUTED);

 /* Choose this branch according to the condition shown below. */
 else if(!shown)body(726,350,659,100,L"No questions are available yet.",18,C_MUTED);

 /* Draw a titled panel container. The visible text is "INTERVIEW RESPONSE". */
 card(703,response_y,705,760-response_y,L"INTERVIEW RESPONSE");

 if(q){                                                 /* Choose this branch according to the condition shown below. */
  label(726,response_y+69,659,wide(p->name));           /* Draw a small label with the shared text helper. */

  /* Draw wrapped body text with the shared text helper. */
  body(726,response_y+99,659,expanded?54:85,wide(q->dialogue.response),expanded?17:21,C_WHITE);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "STATEMENT COLLECTED". */
  text(726,719,659,25,q->claim_id?L"STATEMENT COLLECTED":L"CONTEXT RECORDED",12,1,C_MINT,DT_LEFT|DT_SINGLELINE);

 /* Draw wrapped body text with the shared text helper. The visible text is "Select a question to begin.". */
 }else body(726,response_y+72,659,90,L"Select a question to begin.",18,C_MUTED);

 /* Declare or initialize the local/shared value used by the following operations. */
 int has_account=0;

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(size_t i=0;p && i<c->claim_count;i++)if(claim_speaker(&c->claims[i])==p->id && claim_discovered(c->claims[i].record.id))has_account=1;

 /* Find another available question not yet answered for this suspect. */
 int next_question=next_unasked_question(p);

 /* Choose this branch according to the condition shown below. */
 if(intro_active() && !initial_interview_complete()){
  /* Choose this branch according to the condition shown below. */
  if(next_question>=0)button(1050,803,359,52,answered?L"ASK NEXT QUESTION":L"ASK FIRST QUESTION",A_QUESTION_BASE+next_question,1);

  /* Draw wrapped body text with the shared text helper. The visible text is
   * "Complete the initial interview before comparing records.".
   */
  body(305,805,700,46,L"Complete the initial interview before comparing records.",15,C_MUTED);

 /* Check whether the guided opening still precedes the first reveal. */
 }else if(!intro_active() && next_question>=0){
  /* Choose this branch according to the condition shown below. */
  if(has_account)button(305,803,345,52,L"COMPARE RECORDS",A_COMPARE_ACCOUNT,0);

  /* Draw an action button and register its clickable area. The visible text is "ASK
   * NEXT QUESTION". Its action ID is handled later by action().
   */
  button(1050,803,359,52,answered?L"ASK NEXT QUESTION":L"ASK FIRST QUESTION",A_QUESTION_BASE+next_question,1);

 /* Check exploration readiness, suspect coverage and distinct records; this does not grade the final answer. */
 }else if(can_accuse()){
  /* Draw an action button and register its clickable area. The visible text is
   * "COMPARE RECORDS". Its action ID is handled later by action().
   */
  button(305,803,345,52,L"COMPARE RECORDS",A_COMPARE_ACCOUNT,0);

  /* Draw an action button and register its clickable area. The visible text is
   * "REVIEW FINDINGS". Its action ID is handled later by action().
   */
  button(1010,803,399,52,L"REVIEW FINDINGS",A_MANAGE,1);

 /* Draw an action button and register its clickable area. The visible text is "VIEW
  * SAVED FINDING". Its action ID is handled later by action().
  */
 }else if(has_account)button(1050,803,359,52,intro_active()?(link_step==LINK_SAVED?L"VIEW SAVED FINDING":first_record_action()):L"COMPARE RECORDS",A_COMPARE_ACCOUNT,1);

 /* Choose this branch according to the condition shown below. */
 else if(p)toolbar_button(1010,805,399,L"ASK A QUESTION FIRST",A_COMPARE_ACCOUNT,0);

 /* Use the alternate path when the preceding condition was not selected. */
 else body(1010,807,399,40,L"Choose a person to start.",17,C_MUTED);
}                                                       /* End draw_suspects(). */

/* draw_response()
 * Draw the recorded follow-up response. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_response(void){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Look up a suspect by ID; return NULL if the case or ID is unavailable. */
 const TleSuspect *speaker=tle_case_suspect(game.active_case,dialogue_person_id);

 /* Declare or initialize the local/shared value used by the following operations. */
 const TleDialogue *d=active_dialogue;

 /* Declare or initialize the local/shared value used by the following operations. */
 int is_reveal=dialogue_is_reveal;

 /* Declare or initialize the local/shared value used by the following operations. */
 const char *question=is_reveal?c->reveal->question:d?d->question:"Interview";

 /* Declare or initialize the local/shared value used by the following operations. */
 const char *response=is_reveal?c->reveal->response:d?d->response:"No interview is recorded.";

 /* Draw the shared sidebar, journal, tool buttons and screen heading. Supply
  * the next part of the surrounding declaration, call or data entry.
  */
 workspace(3,L"CASE FILE / INTERVIEW NOTES",is_reveal?L"A New Lead":L"Follow-up Interview",
  is_reveal?L"The account has changed. Check the later time window.":
            L"Review the response, then continue the investigation.");

 /* Draw a titled panel container. The visible text is "PERSON OF INTEREST". */
 card(305,270,376,490,L"PERSON OF INTEREST");

 /* Render a suspect portrait and its surrounding dossier treatment. */
 draw_portrait(329,342,328,196,speaker);

 /* Draw a screen heading using the shared text helper. The visible text is "Interview". */
 title(329,554,328,speaker?wide(speaker->name):L"Interview",26);

 /* Draw wrapped body text with the shared text helper. */
 body(329,592,328,34,speaker?wide(speaker->role):L"",16,C_MUTED);

 /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "INTERVIEW RECORDED". */
 text(329,665,328,24,L"INTERVIEW RECORDED",13,1,C_MINT,DT_LEFT|DT_SINGLELINE);

 /* Draw a titled panel container. The visible text is "INTERVIEW TRANSCRIPT". */
 card(703,270,705,490,L"INTERVIEW TRANSCRIPT");

 /* Draw a small label with the shared text helper. The visible text is "QUESTION". */
 label(726,350,659,L"QUESTION");body(726,382,659,65,wide(question),18,C_WHITE);

 /* Draw a one-pixel horizontal separator. Draw a small label with the shared text helper. */
 line(726,454,659,C_EDGE);label(726,480,659,L"RESPONSE");

 /* Draw wrapped body text with the shared text helper. */
 body(726,513,659,218,wide(response),18,C_WHITE);

 /* Use the reveal state to decide whether this path is available. */
 if(is_reveal){
  /* Draw an action button and register its clickable area. The visible text is "MEET
   * OTHER SUSPECTS". Its action ID is handled later by action().
   */
  button(1010,793,399,49,L"MEET OTHER SUSPECTS",A_MEET_OTHERS,1);

 /* Find another available question not yet answered for this suspect. */
 }else if(next_unasked_question(speaker)>=0){
  /* Draw an action button and register its clickable area. The visible text is
   * "EXAMINE RECORDS". Its action ID is handled later by action().
   */
  button(305,793,360,49,L"EXAMINE RECORDS",A_COMPARE_ACCOUNT,0);

  /* Draw an action button and register its clickable area. The visible text is
   * "FINISH INTERVIEW". Its action ID is handled later by action().
   */
  button(1010,793,399,49,L"FINISH INTERVIEW",A_SUSPECTS,1);
 /* Find a suspect who still has an available unanswered question. */
 }else if(next_unheard_suspect()){
  /* Draw an action button and register its clickable area. The visible text is
   * "EXAMINE RECORDS". Its action ID is handled later by action().
   */
  button(305,793,360,49,L"EXAMINE RECORDS",A_COMPARE_ACCOUNT,0);

  /* Draw an action button and register its clickable area. The visible text is "NEXT
   * INTERVIEW". Its action ID is handled later by action().
   */
  button(1010,793,399,49,L"NEXT INTERVIEW",A_MEET_OTHERS,1);

 /* Check exploration readiness, suspect coverage and distinct records; this does not grade the final answer. */
 }else if(can_accuse()){
  /* Draw an action button and register its clickable area. The visible text is
   * "EXAMINE RECORDS". Its action ID is handled later by action().
   */
  button(305,793,360,49,L"EXAMINE RECORDS",A_COMPARE_ACCOUNT,0);

  /* Draw an action button and register its clickable area. The visible text is
   * "REVIEW FINDINGS". Its action ID is handled later by action().
   */
  button(1010,793,399,49,L"REVIEW FINDINGS",A_MANAGE,1);
 /* Finish this block/table entry and continue with the surrounding operation. */
 }else{
  /* Draw an action button and register its clickable area. The visible text is "BACK
   * TO INTERVIEWS". Its action ID is handled later by action().
   */
  button(305,793,286,49,L"BACK TO INTERVIEWS",A_SUSPECTS,0);

  /* Draw an action button and register its clickable area. The visible text is
   * "EXAMINE RECORDS". Its action ID is handled later by action().
   */
  button(1010,793,399,49,L"EXAMINE RECORDS",A_COMPARE_ACCOUNT,1);
 }                                                      /* Close the preceding block. */
}                                                       /* End draw_response(). */

/* draw_link_rows()
 * Draw the visible page of saved findings and their selection states.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_link_rows(int x,int y,int width){
 /* Walk the saved findings currently in use. */
 for(size_t i=link_page*4;i<game.link_count && i<link_page*4+4;i++){
  /* Declare or initialize the local/shared value used by the following operations. */
  const TleLink *link=&game.links[i];wchar_t item[300];

  /* Look up evidence and hide reveal-only evidence before the reveal. */
  const TleEvidenceCard *e=tle_case_evidence(game.active_case,link->evidence_id,game.reveal_unlocked);

  /* Look up a claim and hide reveal-only claims before the reveal. */
  const TleClaimCard *cl=tle_case_claim(game.active_case,link->claim_id,game.reveal_unlocked);

  /* Look up a suspect by ID; return NULL if the case or ID is unavailable. Resolve
   * the human speaker, including identity topics whose subject ID is a document or
   * credential.
   */
  const TleSuspect *p=cl?tle_case_suspect(game.active_case,claim_speaker(cl)):NULL;

  /* Check the interpretation value or its agreement with the evaluator. */
  if(view==V_LINKS && cl)swprintf(item,300,L"%ls / %ls\n%ls",e?wide(e->title):L"Unavailable record",interp_names[link->interpretation],wide(cl->text));

  /* Use the alternate path when the preceding condition was not selected. */
  else swprintf(item,300,L"%ls%ls / %ls\n%ls",p?wide(p->name):L"Statement",cl && cl->record.kind==TLE_IDENTITY?L" (written)":cl && !cl->reveal_only?L" (initial)":L"",interp_names[link->interpretation],e?wide(e->title):L"Unavailable record");

  /* Draw a selectable finding row with a check indicator. Its action ID is handled later by action(). */
  checkbox_row(x,y+(int)(i%4)*75,width,item,selected[i],A_LINK_BASE+(int)i);
 }                                                      /* Close the preceding block. */
}                                                       /* End draw_link_rows(). */

/* draw_links()
 * Draw the My Findings review. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_links(void){
 /* Draw the shared sidebar, journal, tool buttons and screen heading. */
 workspace(2,L"CASE FILE / SAVED REASONING",L"My Findings",
  L"Review your comparisons. Select a finding to edit or remove.");
 /* Declare or initialize the local/shared value used by the following operations. */
 int count=0;

 /* Walk the saved findings currently in use. */
 for(size_t i=0;i<game.link_count;i++)if(selected[i])count++;

 /* Draw an action control with its enabled/disabled state. */
 toolbar_button(1005,158,186,L"EDIT SELECTED",A_EDIT_LINK,count==1);

 /* Draw an action control with its enabled/disabled state. */
 toolbar_button(1207,158,202,L"REMOVE SELECTED",A_REMOVE,count>0);

 /* Draw a titled panel container. The visible text is "SAVED FINDINGS". */
 card(305,270,1104,444,L"SAVED FINDINGS");

 /* Choose this branch according to the condition shown below. */
 if(game.link_count)draw_link_rows(330,346,1054);

 /* Use the alternate path when the preceding condition was not selected. */
 else body(330,364,1000,80,L"No findings yet. Compare a record and statement on the Evidence Board.",20,C_MUTED);

 /* Draw previous/next controls for a paginated list. */
 page_controls(link_page,game.link_count,4,330,671,A_LPREV,A_LNEXT);

 if(can_accuse()){                                      /* Choose this branch according to the condition shown below. */
  /* Choose this branch according to the condition shown below. */
  if(!board_notice[0])body(305,730,1104,40,L"Review your comparisons. When ready, choose the links that explain your conclusion.",15,C_MUTED);

  /* Draw an action button and register its clickable area. The visible text is
   * "EXAMINE RECORDS". Its action ID is handled later by action().
   */
  button(305,781,360,52,L"EXAMINE RECORDS",A_NEW_LINK,0);

  /* Draw an action button and register its clickable area. The visible text is
   * "PREPARE ACCUSATION". Its action ID is handled later by action().
   */
  button(1050,781,359,52,L"PREPARE ACCUSATION",A_ACCUSATION,1);
 /* Finish this block/table entry and continue with the surrounding operation. */
 }else{
  /* Check identifiers or bounds before using the selected item. */
  if(!board_notice[0])body(305,730,1104,40,wide(accusation_readiness_hint()),15,C_MUTED);

  /* Draw an action button and register its clickable area. The visible text is "BACK
   * TO BOARD". Its action ID is handled later by action().
   */
  button(305,781,277,52,L"BACK TO BOARD",A_ANALYSIS,0);

  /* Draw an action button and register its clickable area. The visible text is
   * "COMPARE ANOTHER RECORD". Its action ID is handled later by action().
   */
  button(1050,781,359,52,L"COMPARE ANOTHER RECORD",A_NEW_LINK,1);
 }                                                      /* Close the preceding block. */
}                                                       /* End draw_links(). */

/* draw_accusation()
 * Draw the suspect and supporting-finding selection. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_accusation(void){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();wchar_t msg[120];int count=0;

 /* Draw the shared sidebar, journal, tool buttons and screen heading. */
 workspace(4,L"CASE FILE / FINAL ARGUMENT",L"Submit Your Accusation",
  L"Choose a suspect and two or three findings to explain your argument.");

 /* Draw a titled panel container. The visible text is "STEP 01 / ACCUSED PERSON". */
 card(305,268,489,443,L"STEP 01 / ACCUSED PERSON");

 /* Walk the suspect roster rather than assuming IDs equal row positions. */
 for(size_t i=0;i<c->suspect_count && i<3;i++){
  /* Format wide text within its buffer limit. Convert UTF-8 application text to wide characters for Win32/GDI drawing. */
  wchar_t item[140];swprintf(item,140,L"%ls / %ls",wide(c->suspects[i].name),wide(c->suspects[i].role));

  /* Declare or initialize the local/shared value used by the following operations. */
  int y=340+(int)i*77;

  /* Draw a radio-style selectable row and connect it to an action. Its action ID is handled later by action(). */
  select_row(326,y,371,65,item,suspect==(int)i,A_SUSPECT_BASE+(int)i);

  /* Render a suspect portrait and its surrounding dossier treatment. */
  draw_portrait(710,y,60,65,&c->suspects[i]);

  /* Register a logical rectangle and the action ID triggered by a click. */
  add_hit(710,y,60,65,A_SUSPECT_BASE+(int)i);
 }                                                      /* Close the preceding block. */

 /* Draw a small label with the shared text helper. The visible text is "BUILD YOUR ARGUMENT". */
 label(326,590,435,L"BUILD YOUR ARGUMENT");

 /* Draw wrapped body text with the shared text helper. */
 body(326,617,435,84,game.active_case==&tle_after_hours?
  L"Choose three findings that reconstruct the incident timeline. Account for the other suspects, not just the person you accuse.":
  L"Choose links that explain the incident and support your accusation.",16,C_MUTED);

 /* Draw a titled panel container. The visible text is "STEP 02 / YOUR FINDINGS". */
 card(812,268,596,443,L"STEP 02 / YOUR FINDINGS");

 /* Choose this branch according to the condition shown below. */
 if(game.link_count)draw_link_rows(835,343,549);

 /* Use the alternate path when the preceding condition was not selected. */
 else body(839,392,531,145,L"No evidence links yet. Open the Evidence Board to create your argument.",18,C_MUTED);

 /* Draw previous/next controls for a paginated list. */
 page_controls(link_page,game.link_count,4,837,666,A_LPREV,A_LNEXT);

 /* Walk the saved findings currently in use. */
 for(size_t i=0;i<game.link_count;i++)if(selected[i])count++;

 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a small label with the shared text helper. */
 rect(305,735,1103,105,C_PANEL2,10);label(328,752,770,L"BEFORE YOU SUBMIT");

 /* Format wide text within its buffer limit. */
 swprintf(msg,120,L"%d selected / Choose 2 or 3 findings. Review your reasoning before filing.",count);

 /* Draw wrapped body text with the shared text helper. */
 body(328,785,783,40,board_notice[0]?wide(board_notice):msg,16,board_notice[0]?C_MINT:C_MUTED);

 /* Choose this branch according to the condition shown below. */
 if(person() && count>=TLE_MIN_ARGUMENT_LINKS && count<=TLE_MAX_ARGUMENT_LINKS)

  /* Draw an action button and register its clickable area. The visible text is
   * "SUBMIT ACCUSATION". Its action ID is handled later by action().
   */
  button(1140,771,246,53,L"SUBMIT ACCUSATION",A_REPORT,1);

 /* Use the alternate path when the preceding condition was not selected. */
 else toolbar_button(1140,773,246,L"SUBMIT ACCUSATION",A_REPORT,0);
}                                                       /* End draw_accusation(). */

/* draw_report()
 * Draw the report snapshot and scrolling area. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_report(void){
 /* Declare or initialize the local/shared value used by the following operations. */
 const TleReportSnapshot *r=&game.report;

 /* Look up a suspect by ID; return NULL if the case or ID is unavailable. */
 const TleSuspect *p=tle_case_suspect(r->case_info,r->accused_id);

 /* Choose the visible outcome heading from the report result. */
 const wchar_t *verdict=outcome_heading(r->outcome);

 /* Draw the shared sidebar, journal, tool buttons and screen heading. */
 workspace(5,L"CASE FILE / FINAL REPORT",L"Case Report",
  r->outcome==TLE_CORRECT_STRONG?L"Review the filed accusation, evidence assessment, and explanation. Save a text copy for your records.":
  L"Review your submitted links. The full explanation is available once the case closes.");
 shadow(305,270,1104,129,12,5);                         /* Draw offset layers behind a panel to suggest depth. */

 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
 rect(305,270,1104,129,C_PANEL2,12);border(305,270,1104,129,C_GOLD,12);

 /* Draw a small label with the shared text helper. The visible text is "INVESTIGATION / ASSESSED". */
 label(329,297,990,L"INVESTIGATION / ASSESSED");title(328,330,1030,verdict,29);

 /* Draw a titled panel container. The visible text is "FILED ACCUSATION". */
 card(305,425,488,338,L"FILED ACCUSATION");label(329,493,430,L"ACCUSED PERSON");

 /* Draw a screen heading using the shared text helper. The visible text is "Unknown". */
 title(328,526,440,p?wide(p->name):L"Unknown",27);label(329,584,431,L"SELECTED LINKS");

 /* Walk the submitted findings copied into the report snapshot. */
 for(size_t i=0;i<r->selected_count;i++){
  /* Declare or initialize the local/shared value used by the following operations. */
  wchar_t item[160];const TleLink *l=&r->selected[i].selection;

  /* Format wide text within its buffer limit. */
  swprintf(item,160,L"C%d + E%d / %ls",l->claim_id,l->evidence_id,interp_names[l->interpretation]);

  /* Draw wrapped body text with the shared text helper. */
  body(329,620+(int)i*35,440,34,item,15,C_WHITE);
 }                                                      /* Close the preceding block. */

 /* Draw a titled panel container. The visible text is "CASE ASSESSMENT / SCROLL TO READ". */
 card(815,425,594,338,L"CASE ASSESSMENT / SCROLL TO READ");

 /* Build a report from a validated snapshot; return the required character count or an error. */
 int length=tle_report_format(r,NULL,0);
 char *raw=length>=0?malloc((size_t)length+1):NULL;     /* Allocate heap memory. */
 if(raw){                                               /* Choose this branch according to the condition shown below. */
  /* Build a report from a validated snapshot; return the required character count or an error. */
  tle_report_format(r,raw,(size_t)length+1);

  /* Convert UTF-8/narrow text into wide characters. */
  int n=MultiByteToWideChar(CP_UTF8,0,raw,-1,NULL,0);
  /* Allocate heap memory. */
  wchar_t *full=n>0?malloc((size_t)n*sizeof(*full)):NULL;
  if(full){                                             /* Choose this branch according to the condition shown below. */
   MultiByteToWideChar(CP_UTF8,0,raw,-1,full,n);        /* Convert UTF-8/narrow text into wide characters. */

   /* Select a drawing object and keep/restore the previous one. Get or create a cached font for size, weight and serif choice. */
   HGDIOBJ previous=SelectObject(dc,font(17,0,0));

   /* Draw wide text inside the supplied bounds. */
   RECT measured={0,0,500,0};DrawTextW(dc,full,-1,&measured,DT_WORDBREAK|DT_CALCRECT|DT_NOPREFIX);

   /* Update the value or counter shown; later checks/drawing use the updated state. */
   report_max=measured.bottom>248?measured.bottom-248:0;

   /* Choose this branch according to the condition shown below. */
   if(report_scroll>report_max)report_scroll=report_max;

   if(report_scroll<0)report_scroll=0;                  /* Choose this branch according to the condition shown below. */

   /* Call SaveDC, IntersectClipRect with the arguments shown; follow the declaration for its return contract. */
   int saved_dc=SaveDC(dc);IntersectClipRect(dc,840,493,1340,741);

   /* Declare or initialize the local/shared value used by the following operations. */
   RECT area={840,493-report_scroll,1340,493-report_scroll+measured.bottom};

   /* Choose opaque or transparent text background. Set the text color. */
   SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color_for(C_WHITE));

   /* Draw wide text inside the supplied bounds. */
   DrawTextW(dc,full,-1,&area,DT_WORDBREAK|DT_NOPREFIX);RestoreDC(dc,saved_dc);

   /* Select a drawing object and keep/restore the previous one. Release heap storage. */
   SelectObject(dc,previous);free(full);
  }                                                     /* Close the preceding block. */
  free(raw);                                            /* Release heap storage. */
 }                                                      /* Close the preceding block. */

 /* Draw an action button and register its clickable area. The visible text is "Up". Its action ID is handled later by action(). */
 button(1350,493,40,42,L"Up",A_RUP,0);button(1350,697,40,42,L"Dn",A_RDOWN,0);

 /* Draw an action button and register its clickable area. The visible text is "BACK
  * TO OUTCOME". Its action ID is handled later by action().
  */
 button(305,786,270,52,L"BACK TO OUTCOME",A_ENDING,0);

 /* Draw an action button and register its clickable area. The visible text is "SAVE
  * REPORT (.txt)". Its action ID is handled later by action().
  */
 button(805,786,292,52,L"SAVE REPORT (.txt)",A_EXPORT,0);

 /* Draw an action button and register its clickable area. The visible text is
  * "RETURN TO ARCHIVE". Its action ID is handled later by action().
  */
 button(1115,786,294,52,r->outcome==TLE_CORRECT_STRONG?L"RETURN TO ARCHIVE":L"REVISE ACCUSATION",r->outcome==TLE_CORRECT_STRONG?A_CASES:A_RETRY,1);
}                                                       /* End draw_report(). */
/* Only a completed, accepted report can reveal the final determination. */

/* closed_subject()
 * Return the selected suspect only when a strong accepted report exists.
 */
/* Function signature: the types show what enters and what this function returns. */
static const TleSuspect *closed_subject(void){
 /* Declare or initialize the local/shared value used by the following operations. */
 const TleReportSnapshot *r=&game.report;

 /* Check that the required context/data is present before using it. This line also takes the shown early return. */
 if(!game.report_ready || r->outcome!=TLE_CORRECT_STRONG)return NULL;

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return tle_case_suspect(r->case_info,r->accused_id);
}                                                       /* End closed_subject(). */
/* Read ending data from the accepted snapshot, never an unfinished theory. */

/* accepted_ending()
 * Return case-specific ending data only for an accepted accusation.
 */
/* Function signature: the types show what enters and what this function returns. */
static const TleCaseEnding *accepted_ending(void){
 /* Check the required handle/pointer/state before taking this branch. This line also takes the shown early return. */
 if(!closed_subject())return NULL;

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return game.report.case_info->content->ending;
}                                                       /* End accepted_ending(). */

/* ending_is_closed()
 * Check whether the post-solution sequence has reached the closed dossier.
 */
/* Function signature: the types show what enters and what this function returns. */
static int ending_is_closed(void){
 /* Return case-specific ending data only for an accepted accusation. */
 const TleCaseEnding *e=accepted_ending();

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return closed_subject() && (!e || ending_step>e->beat_count);
}                                                       /* End ending_is_closed(). */

/* settle_stamp()
 * Finish the closure stamp animation state.
 */
/* Function signature: the types show what enters and what this function returns. */
static void settle_stamp(void){
 KillTimer(hwnd,STAMP_TIMER);stamp_progress=100;        /* Stop a Windows timer. */

 /* Choose this branch according to the condition shown below. */
 if(ending_is_closed() && !high_contrast){
  /* Start a Windows timer that posts WM_TIMER. */
  stamp_progress=0;if(!SetTimer(hwnd,STAMP_TIMER,16,NULL))stamp_progress=100;
 }                                                      /* Close the preceding block. */
}                                                       /* End settle_stamp(). */

/* resolved_count()
 * Count cases marked closed in this application session.
 */
/* Function signature: the types show what enters and what this function returns. */
static size_t resolved_count(void){
 /* Return the number of entries in the case catalog. */
 size_t n=0;for(size_t i=0;i<tle_case_count() && i<3;i++)if(completed_cases&(1u<<i))n++;

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return n;
}                                                       /* End resolved_count(). */

/* ending_texture()
 * Draw subtle decorative lines for the closure dossier.
 */
/* Function signature: the types show what enters and what this function returns. */
static void ending_texture(void){
 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(high_contrast)return;
 /* A barely visible ledger pattern, confined to the stamp area. */
 /* Call SaveDC with the arguments shown; follow the declaration for its return contract. */
 int saved=SaveDC(dc);if(!saved)return;

 /* Call IntersectClipRect with the arguments shown; follow the declaration for its return contract. */
 IntersectClipRect(dc,286,152,1154,282);
 HPEN pen=CreatePen(PS_SOLID,1,RGB(26,33,34));          /* Create an outline pen. */
 HGDIOBJ old=SelectObject(dc,pen);                      /* Select a drawing object and keep/restore the previous one. */

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(int x=286;x<1350;x+=27){MoveToEx(dc,x,152,NULL);LineTo(dc,x-104,282);}

 /* Select a drawing object and keep/restore the previous one. Release a GDI resource owned by this code. */
 SelectObject(dc,old);DeleteObject(pen);RestoreDC(dc,saved);
}                                                       /* End ending_texture(). */

/* draw_stamp()
 * Draw the Case Closed stamp using the animation state.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_stamp(void){
 /* One short settling motion on a new successful submission. Returning from
    the report does not replay it. The stamp remains visible throughout. */
 /* Update the value or counter shown; later checks/drawing use the updated state. */
 float remaining=(100-stamp_progress)/100.0f;

 /* Update the value or counter shown; later checks/drawing use the updated state. */
 float zoom=1.0f+0.10f*remaining;

 /* Declare or initialize the local/shared value used by the following operations. */
 int y=218-(int)(12*remaining);

 /* Call SaveDC with the arguments shown; follow the declaration for its return contract. */
 int saved=SaveDC(dc),transformed=0;

 /* Choose this branch according to the condition shown below. */
 if(saved && SetGraphicsMode(dc,GM_ADVANCED)){
  /* Update the value or counter shown; later checks/drawing use the updated state. */
  XFORM xf={0.994522f*zoom,-0.104528f*zoom,0.104528f*zoom,0.994522f*zoom,720.0f,(FLOAT)y};

  /* Call SetWorldTransform with the arguments shown; follow the declaration for its return contract. */
  transformed=SetWorldTransform(dc,&xf)!=0;
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(!transformed && saved){RestoreDC(dc,saved);saved=0;}

 /* Declare or initialize the local/shared value used by the following operations. */
 int x=transformed?0:720;int cy=transformed?0:y;
 border(x-230,cy-51,460,102,C_GOLD,5);                  /* Draw a panel outline without filling its center. */
 border(x-222,cy-43,444,86,C_GOLD,3);                   /* Draw a panel outline without filling its center. */

 /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "CASE CLOSED". */
 text(x-216,cy-36,432,47,L"CASE CLOSED",36,1,C_GOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

 /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "CAMPUS RECORDS OFFICE". */
 text(x-216,cy+14,432,24,L"CAMPUS RECORDS OFFICE",12,1,C_GOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

 if(saved)RestoreDC(dc,saved);                          /* Choose this branch according to the condition shown below. */
}                                                       /* End draw_stamp(). */

/* Declare ending_body so other code can call it with this signature. Draw fitted ending text without overflowing its area. */
static void ending_body(int x,int y,int w,int h,const wchar_t *s,int size,COLORREF color);

/* draw_closed_ending()
 * Draw the final Case Closed dossier and completion time. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_closed_ending(void){
 /* Return the selected suspect only when a strong accepted report exists. Return
  * active compiled case content, or NULL when no case is active.
  */
 const TleSuspect *p=closed_subject();const TleCaseContent *c=content();

 /* Count cases marked closed in this application session. Return the number of entries in the case catalog. */
 size_t count=resolved_count(),total=tle_case_count();if(total>3)total=3;

 /* Draw subtle decorative lines for the closure dossier. Draw the Case Closed stamp using the animation state. */
 ending_texture();draw_stamp();

 /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "The truth is on record.". */
 text(218,291,1004,56,L"The truth is on record.",42,1,C_WHITE,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_TIMER

 /* Declare or initialize the local/shared value used by the following operations. */
 TleFeatureContext timer_context={hwnd,&game,session_id,started_ms,apply_display};

 /* Read elapsed time, pause state and visibility after syncing the timer session. */
 uint64_t elapsed=0;tle_timer_snapshot(&timer_context,&elapsed,NULL);

 /* Declare or initialize the local/shared value used by the following operations. */
 wchar_t completion[120];uint64_t seconds=elapsed/1000;

 /* Format wide text within its buffer limit. Supply the next part of the surrounding declaration, call or data entry. */
 swprintf(completion,120,L"Investigation completed in %llum %02llus",
          (unsigned long long)(seconds/60),(unsigned long long)(seconds%60));

 /* Draw wide text with the selected font, bounds, color and DrawText flags. */
 text(218,350,1004,26,completion,16,1,C_MINT,DT_CENTER|DT_SINGLELINE);
#else                                                   /* Use the alternate compile-time implementation. */

 /* Draw wide text with the selected font, bounds, color and DrawText flags. The
  * visible text is "INVESTIGATION COMPLETE / FINDINGS ACCEPTED".
  */
 text(218,350,1004,26,L"INVESTIGATION COMPLETE / FINDINGS ACCEPTED",14,1,C_MINT,DT_CENTER|DT_SINGLELINE);
#endif                                                  /* End this compile-time branch or include guard. */

 /* Draw a titled panel container. The visible text is "FINAL DETERMINATION". */
 card(218,391,1004,264,L"FINAL DETERMINATION");

 /* Render a suspect portrait and its surrounding dossier treatment. */
 draw_portrait(243,465,128,140,p);

 /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "Accused person". */
 text(390,466,290,43,p?wide(p->name):L"Accused person",26,1,C_WHITE,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);

 /* Draw wrapped body text with the shared text helper. */
 body(390,515,290,42,p?wide(p->role):L"",16,C_MUTED);

 /* Draw wrapped body text with the shared text helper. The visible text is "Responsible for the incident". */
 body(390,563,290,60,L"Responsible for the incident",17,C_GOLD);

 /* Draw a filled rectangle or rounded panel and release the temporary brush. */
 rect(693,461,1,164,C_EDGE,0);

 /* Draw a small label with the shared text helper. The visible text is "CASE RESOLUTION". */
 label(717,465,477,L"CASE RESOLUTION");

 /* Return case-specific ending data only for an accepted accusation. */
 const TleCaseEnding *ending=accepted_ending();

 /* Convert UTF-8 application text to wide characters for Win32/GDI drawing. */
 const wchar_t *story=ending?wide(ending->resolution):

  /* Convert UTF-8 application text to wide characters for Win32/GDI drawing. */
  c && c->epilogue?wide(c->epilogue):L"Your findings have been accepted. The case file is closed and returned to the archive.";

 /* Draw fitted ending text without overflowing its area. */
 ending_body(717,493,477,145,story,16,C_WHITE);

 /* Format wide text within its buffer limit. */
 wchar_t progress[96];swprintf(progress,96,L"%zu OF %zu CASES RESOLVED",count,total);

 /* Draw wide text with the selected font, bounds, color and DrawText flags. */
 text(218,671,1004,24,progress,14,1,C_GOLD,DT_CENTER|DT_SINGLELINE);

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(size_t i=0;i<total;i++){
  /* Declare or initialize the local/shared value used by the following operations. */
  int w=170,gap=12,x=720-((int)total*w+((int)total-1)*gap)/2+(int)i*(w+gap);

  /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
  int done=(completed_cases&(1u<<i))!=0;wchar_t item[64];

  /* Format wide text within its buffer limit. Return one catalog entry, or NULL when the index is outside the list. */
  swprintf(item,64,L"CASE %03d / %ls",tle_case_at(i)->id,done?L"CLOSED":L"OPEN");

  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
  rect(x,702,w,38,done?C_PANEL2:C_PANEL,7);border(x,702,w,38,done?C_MINT:C_EDGE,7);

  /* Draw wide text with the selected font, bounds, color and DrawText flags. */
  text(x+7,702,w-14,38,item,12,1,done?C_MINT:C_MUTED,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 }                                                      /* Close the preceding block. */

 /* Draw wide text with the selected font, bounds, color and DrawText flags. The
  * visible text is "Every file has found its answer.".
  */
 text(218,748,1004,25,count==total?L"Every file has found its answer.":L"One truth uncovered. The archive awaits.",15,0,C_MUTED,DT_CENTER|DT_SINGLELINE);

 /* Draw an action button and register its clickable area. The visible text is "VIEW
  * CASE REPORT". Its action ID is handled later by action().
  */
 button(218,781,267,52,L"VIEW CASE REPORT",A_OPEN_REPORT,0);

 /* Choose this branch according to the condition shown below. */
 if(ending)button(509,781,373,52,L"REVIEW THE RECONSTRUCTION",A_ENDING_REPLAY,0);

 /* Draw an action button and register its clickable area. The visible text is
  * "RETURN TO ARCHIVE". Its action ID is handled later by action().
  */
 button(906,781,316,52,L"RETURN TO ARCHIVE",A_CASES,1);
}                                                       /* End draw_closed_ending(). */
/* Keep the short ending scenes inside their panels at every display setting. */

/* ending_text_size()
 * Find a size that fits the ending text in its allocated area.
 */
/* Function signature: the types show what enters and what this function returns. */
static int ending_text_size(const wchar_t *s,int width,int height,int preferred){
 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(int size=preferred;size>=14;size--){
  /* Select a drawing object and keep/restore the previous one. Get or create a cached font for size, weight and serif choice. */
  RECT measured={0,0,width,0};HGDIOBJ old=SelectObject(dc,font(size,0,0));

  /* Draw wide text inside the supplied bounds. */
  DrawTextW(dc,s,-1,&measured,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT);
  SelectObject(dc,old);                                 /* Select a drawing object and keep/restore the previous one. */

  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(measured.bottom<=height)return size;
 }                                                      /* Close the preceding block. */

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return 14;
}                                                       /* End ending_text_size(). */

/* ending_body()
 * Draw fitted ending text without overflowing its area.
 */
/* Function signature: the types show what enters and what this function returns. */
static void ending_body(int x,int y,int w,int h,const wchar_t *s,int size,COLORREF color){
 /* Draw wrapped body text with the shared text helper. */
 body(x,y,w,h,s,ending_text_size(s,w,h,size),color);
}                                                       /* End ending_body(). */

/* draw_reconstruction()
 * Show the selected post-solution finding and its cited record sources.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_reconstruction(const TleCaseEnding *e){
 /* Declare or initialize the local/shared value used by the following operations. */
 wchar_t progress[80];

 /* Format wide text within its buffer limit. */
 swprintf(progress,80,L"FINDINGS ACCEPTED / %zu OF %zu",ending_step+1,e->beat_count+1);
 label(218,189,1004,progress);                          /* Draw a small label with the shared text helper. */
 if(ending_step<e->beat_count){                         /* Choose this branch according to the condition shown below. */
  /* Declare or initialize the local/shared value used by the following operations. */
  const TleEndingBeat *beat=&e->beats[ending_step];
  title(215,238,1010,wide(beat->title),35);             /* Draw a screen heading using the shared text helper. */

  /* Draw a titled panel container. The visible text is "RECONSTRUCTING THE NIGHT". */
  card(218,328,1004,385,L"RECONSTRUCTING THE NIGHT");
  status(247,406,300,wide(beat->time),C_GOLD);          /* Draw a small status tag. */

  /* Draw fitted ending text without overflowing its area. Convert UTF-8 application
   * text to wide characters for Win32/GDI drawing.
   */
  ending_body(247,467,939,174,wide(beat->text),21,C_WHITE);

  /* Draw wrapped body text with the shared text helper. */
  body(247,655,939,40,wide(beat->sources),14,C_MINT);
 /* Finish this block/table entry and continue with the surrounding operation. */
 }else{
  /* Return the selected suspect only when a strong accepted report exists. */
  const TleSuspect *p=closed_subject();

  /* Draw a screen heading using the shared text helper. The visible text is "One last question.". */
  title(215,238,1010,L"One last question.",40);

  /* Draw a titled panel container. The visible text is "FINAL INTERVIEW / AFTER THE DEDUCTION". */
  card(218,328,1004,385,L"FINAL INTERVIEW / AFTER THE DEDUCTION");

  /* Render a suspect portrait and its surrounding dossier treatment. */
  draw_portrait(243,404,150,191,p);

  /* Draw wrapped body text with the shared text helper. */
  body(243,614,160,70,p?wide(p->name):L"",20,C_GOLD);

  /* Draw a small label with the shared text helper. The visible text is "YOUR QUESTION". */
  label(428,400,754,L"YOUR QUESTION");

  /* Draw fitted ending text without overflowing its area. Convert UTF-8 application
   * text to wide characters for Win32/GDI drawing.
   */
  ending_body(428,431,754,88,wide(e->question),18,C_WHITE);

  /* Draw a small label with the shared text helper. The visible text is "RECORDED RESPONSE". */
  label(428,536,754,L"RECORDED RESPONSE");

  /* Draw fitted ending text without overflowing its area. Convert UTF-8 application
   * text to wide characters for Win32/GDI drawing.
   */
  ending_body(428,567,754,128,wide(e->response),19,C_WHITE);
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(ending_step)button(218,769,180,52,L"BACK",A_ENDING_BACK,0);

 /* Draw an action button and register its clickable area. The visible text is "VIEW
  * CASE REPORT". Its action ID is handled later by action().
  */
 button(423,769,267,52,L"VIEW CASE REPORT",A_OPEN_REPORT,0);

 /* Draw an action button and register its clickable area. The visible text is "CLOSE THE CASE FILE". */
 button(906,769,316,52,ending_step==e->beat_count?L"CLOSE THE CASE FILE":
  ending_step+1==e->beat_count?L"HEAR THE FINAL RESPONSE":L"CONTINUE",A_ENDING_NEXT,1);
}                                                       /* End draw_reconstruction(). */

/* draw_ending()
 * Draw the accepted reconstruction or neutral open-case result. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_ending(void){
 /* Declare or initialize the local/shared value used by the following operations. */
 const TleReportSnapshot *r=&game.report;

 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw
  * the brand/case header and the inline timer when enabled.
  */
 rect(0,0,W,H,C_BG,0);header(case_heading());

 /* Draw a small label with the shared text helper. The visible text is "CAMPUS RECORDS OFFICE / INVESTIGATION OUTCOME". */
 label(92,126,1160,L"CAMPUS RECORDS OFFICE / INVESTIGATION OUTCOME");

 /* Separate the accepted ending/report path from an open case. */
 if(r->outcome==TLE_CORRECT_STRONG && game.report_ready){
  /* Return case-specific ending data only for an accepted accusation. */
  const TleCaseEnding *e=accepted_ending();

  /* Choose this branch according to the condition shown below. */
  if(e && !ending_is_closed())draw_reconstruction(e);else draw_closed_ending();
  footer();return;                                      /* Draw the shared archive footer. */
 }                                                      /* Close the preceding block. */
 /* Identical public presentation for both unsuccessful outcomes. */
 /* Draw a screen heading using the shared text helper. */
 title(90,169,1200,outcome_heading(r->outcome),43);

 /* Draw wrapped body text with the shared text helper. The visible text is "The office cannot close the file on this argument.". */
 body(94,236,1240,44,L"The office cannot close the file on this argument.",18,C_MUTED);

 /* Draw a titled panel container. The visible text is "MEMORANDUM / FINAL REVIEW". */
 card(218,306,1004,423,L"MEMORANDUM / FINAL REVIEW");

 /* Draw a small status tag. The visible text is "FURTHER REVIEW REQUIRED". */
 status(247,386,300,L"FURTHER REVIEW REQUIRED",C_GOLD);

 /* Draw wrapped body text with the shared text helper. */
 body(247,442,938,270,open_case_guidance(),19,C_WHITE);

 /* Draw an action button and register its clickable area. The visible text is "VIEW
  * CASE REPORT". Its action ID is handled later by action().
  */
 button(218,769,267,52,L"VIEW CASE REPORT",A_OPEN_REPORT,0);

 /* Draw an action button and register its clickable area. The visible text is
  * "REVISE ACCUSATION". Its action ID is handled later by action().
  */
 button(906,769,316,52,L"REVISE ACCUSATION",A_RETRY,1);
 footer();                                              /* Draw the shared archive footer. */
}                                                       /* End draw_ending(). */

/* draw_help()
 * Draw the help instructions. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_help(void){
  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw
   * the brand/case header and the inline timer when enabled.
   */
  rect(0,0,W,H,C_BG,0);header(L"FIELD GUIDE / QUICK REFERENCE");

  /* Draw a small label with the shared text helper. The visible text is "INVESTIGATION PROCEDURE". */
  label(94,131,720,L"INVESTIGATION PROCEDURE");

  /* Draw a screen heading using the shared text helper. The visible text is "Follow the evidence.". */
  title(91,169,1170,L"Follow the evidence.",41);

  /* Draw wrapped body text with the shared text helper. The visible text is "A quick
   * guide to the selection-based game. No free-text answers are required.".
   */
  body(95,226,1190,60,L"A quick guide to the selection-based game. No free-text answers are required.",17,C_MUTED);

  /* Declare or initialize the local/shared value used by the following operations. */
  const wchar_t* st[]={L"01 / INTERVIEW",L"02 / INVESTIGATE",L"03 / FOLLOW UP",L"04 / DEDUCE"};

  /* Declare or initialize the local/shared value used by the following operations. */
  const wchar_t* desc[]={
    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    L"Finish the initial interview. Regular questions collect statements and context.",

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    L"Choose a record and compare it with a statement. Save your finding.",

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    L"Save a finding, then return to the suspect for an evidence-based follow-up.",

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    L"Choose a suspect and use two or three findings to support your claim."
  };                                                    /* Close the preceding block. */

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(int i=0;i<4;i++){
    /* Declare or initialize the local/shared value used by the following operations. */
    int x=92+(i%2)*634,y=315+(i/2)*191;
    card(x,y,607,164,st[i]);                            /* Draw a titled panel container. */

    /* Draw wrapped body text with the shared text helper. */
    body(x+24,y+83,555,64,desc[i],18,C_WHITE);
  }                                                     /* Close the preceding block. */

  /* Draw wrapped body text with the shared text helper. The visible text is "A name
   * is not enough. Back your accusation with evidence.".
   */
  body(95,733,1140,41,L"A name is not enough. Back your accusation with evidence.",15,C_MUTED);

  /* Draw an action button and register its clickable area. The visible text is
   * "RETURN TO MENU". Its action ID is handled later by action().
   */
  button(941,790,209,51,L"RETURN TO MENU",A_MENU,0);

  /* Draw an action button and register its clickable area. The visible text is
   * "CONTINUE". Its action ID is handled later by action().
   */
  button(1169,790,176,51,L"CONTINUE",A_START,1);
  footer();                                             /* Draw the shared archive footer. */
}                                                       /* End draw_help(). */

/* draw_unavailable()
 * Draw the unavailable-case message. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_unavailable(void){
  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw
   * the brand/case header and the inline timer when enabled.
   */
  rect(0,0,W,H,C_BG,0);header(L"ARCHIVE / IN DEVELOPMENT");

  /* Draw a screen heading using the shared text helper. The visible text is "Case File Not Yet Available". */
  title(102,170,1110,L"Case File Not Yet Available",42);

  /* Draw a titled panel container. The visible text is "UNSEALED CASE FILE / COMING SOON". */
  card(248,292,940,389,L"UNSEALED CASE FILE / COMING SOON");

  /* Draw a screen heading using the shared text helper. The visible text is "This file remains closed.". */
  title(298,382,834,L"This file remains closed.",33);

  /* Draw wrapped body text with the shared text helper. */
  body(300,477,819,135,
      L"This case is still being prepared. Return to the archive and choose an available investigation.",19,C_MUTED);

  /* Draw an action button and register its clickable area. The visible text is "BACK
   * TO CASES". Its action ID is handled later by action().
   */
  button(888,781,299,52,L"BACK TO CASES",A_CASES,1);
  footer();                                             /* Draw the shared archive footer. */
}                                                       /* End draw_unavailable(). */



/* refresh()
 * Sync the floating Search to the current investigation and request a non-erasing repaint.
 */
/* Function signature: the types show what enters and what this function returns. */
static void refresh(void){
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_SEARCH

 /* Declare or initialize the local/shared value used by the following operations. */
 TleFeatureContext search_context={hwnd,&game,session_id,started_ms,apply_display};

 /* Copy current case/session/reveal fields into an open Search and refresh only when those fields change. */
 tle_search_sync(&search_context);
#endif                                                  /* End this compile-time branch or include guard. */
 hot=-1;InvalidateRect(hwnd,NULL,FALSE);                /* Mark an area for repaint. */
}                                                       /* End refresh(). */

/* change_view()
 * Change the screen while applying its navigation and selection-preservation rules.
 */
/* Function signature: the types show what enters and what this function returns. */
static void change_view(enum View next){
 /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
 int revisiting_accusation=next==V_ACCUSATION && game.report_ready &&

     /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
     game.report.outcome!=TLE_CORRECT_STRONG && (view==V_ENDING || view==V_REPORT);

 /* Choose this branch according to the condition shown below. */
 if(next==V_STORY && !story_preview())next=V_BRIEF;

 /* Choose this branch according to the condition shown below. */
 if(story_preview() && ((next>=V_ARCHIVE && next<=V_REPORT) || next==V_LINKS || next==V_ENDING))next=V_BRIEF;

 if(next==V_ARCHIVE)next=V_ANALYSIS;                    /* Choose this branch according to the condition shown below. */

 /* Choose this branch according to the condition shown below. */
 if(next==V_ACCUSATION && !can_accuse()){
  /* Store a bounded feedback message for the next screen redraw. Explain which
   * investigation work is still needed before accusation preparation.
   */
  notice(accusation_readiness_hint());next=V_ANALYSIS;
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if((next==V_ANALYSIS || next==V_LINKS) && content() && !initial_interview_complete()){
  /* Walk the suspect roster rather than assuming IDs equal row positions. */
  for(size_t i=0;i<content()->suspect_count;i++)if(content()->suspects[i].id==first_suspect_id())suspect=(int)i;

  /* Store a bounded feedback message for the next screen redraw. */
  notice("Finish the initial interview before examining records.");next=V_SUSPECTS;
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(next>=V_BRIEF && next<=V_REPORT && !content() && !(next==V_BRIEF && story_preview()))next=V_CASES;

 /* Choose this branch according to the condition shown below. */
 if((next==V_LINKS || next==V_ENDING) && !content())next=V_CASES;

 /* Check that the required context/data is present before using it. */
 if((next==V_REPORT || next==V_ENDING) && !game.report_ready){
  /* Store a bounded feedback message for the next screen redraw. */
  notice("Submit a fresh accusation before opening the Case Report.");

  /* Return the computed value/object to the caller; no later line in this function runs on this path. */
  return;
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(view==V_FOLDER_OPEN && next!=V_FOLDER_OPEN)KillTimer(hwnd,FOLDER_TIMER);

 /* Choose this branch according to the condition shown below. */
 if(view==V_ENDING && next!=V_ENDING){KillTimer(hwnd,STAMP_TIMER);stamp_progress=100;}

 /* Update the value or counter shown; later checks/drawing use the updated state. */
 view=next;keyboard_focus=-1;

 /* Choose this branch according to the condition shown below. */
 if(next!=V_FOLDER_OPEN)folder_progress=100;

 if(next==V_HOME)game.screen=TLE_MENU;                  /* Choose this branch according to the condition shown below. */

 /* Choose this branch according to the condition shown below. */
 else if(next==V_CASES)game.screen=TLE_ARCHIVE;

 /* Choose this branch according to the condition shown below. */
 else if(next==V_BRIEF || next==V_STORY)game.screen=TLE_BRIEFING;

 /* Choose this branch according to the condition shown below. */
 else if(next==V_ACCUSATION)game.screen=TLE_ARGUMENT;

 /* Choose this branch according to the condition shown below. */
 else if(next==V_REPORT || next==V_ENDING)game.screen=TLE_REPORT;

 /* Choose this branch according to the condition shown below. */
 else if((next>=V_ARCHIVE && next<=V_RESPONSE) || next==V_LINKS)game.screen=TLE_INVESTIGATION;

 /* Use the alternate path when the preceding condition was not selected. */
 else game.screen=TLE_ASSIGNMENT;

 if(next==V_ANALYSIS){                                  /* Choose this branch according to the condition shown below. */
  /* Check that the required context/data is present before using it. */
  if(intro_active() && !statement_chosen && !game.link_count){
   /* Return active compiled case content, or NULL when no case is active. */
   const TleCaseContent *c=content();

   /* Repeat the body for the range shown, keeping its index inside the stated bound. */
   for(size_t i=0;i<claim_count();i++)if(claim_at(i)->record.id==c->guide->first_claim_id){claim=(int)i;statement_chosen=1;break;}
  }                                                     /* Close the preceding block. */

  /* Declare or initialize the local/shared value used by the following operations. */
  evidence_page=(size_t)evidence/4;claim_page=(size_t)claim/4;
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(next==V_LINKS || next==V_ACCUSATION)link_page=0;

 if(next==V_ACCUSATION){                                /* Choose this branch according to the condition shown below. */
  /* Update the value or counter shown; later checks/drawing use the updated state. */
  board_notice[0]=0;

  /* Choose this branch according to the condition shown below. */
  if(!revisiting_accusation){suspect=-1;for(size_t i=0;i<TLE_MAX_LINKS;i++)selected[i]=0;}
 }                                                      /* Close the preceding block. */

 /* Sync the floating Search to the current investigation and request a non-erasing repaint. */
 refresh();
}                                                       /* End change_view(). */
/* A small version of the intro memorandum: cream paper, red margin and ink
   lines. Draw at icon size rather than shrinking unreadable document text. */

/* memorandum_window_icon()
 * Build a small memorandum-style icon from drawing operations.
 */
/* Function signature: the types show what enters and what this function returns. */
static HICON memorandum_window_icon(int size){
 /* Check the required handle/pointer/state before taking this branch. This line also takes the shown early return. */
 if(size<1)return NULL;
 HDC screen=GetDC(NULL),target=NULL,mask_dc=NULL;       /* Obtain a drawing context. */

 /* Declare or initialize the local/shared value used by the following operations. */
 HBITMAP color=NULL,mask=NULL;HICON icon=NULL;

 /* Check the required handle/pointer/state before taking this branch. This line also takes the shown early return. */
 if(!screen)return NULL;

 /* Create an off-screen drawing context. */
 target=CreateCompatibleDC(screen);mask_dc=CreateCompatibleDC(screen);

 /* Create a bitmap compatible with the target context. */
 color=CreateCompatibleBitmap(screen,size,size);mask=CreateBitmap(size,size,1,1,NULL);

 /* Choose this branch according to the condition shown below. */
 if(target && mask_dc && color && mask){
  /* Select a drawing object and keep/restore the previous one. */
  HGDIOBJ old_target=SelectObject(target,color),old_mask=SelectObject(mask_dc,mask);

  /* Choose this branch according to the condition shown below. */
  if(old_target && old_target!=HGDI_ERROR && old_mask && old_mask!=HGDI_ERROR){
   /* Call PatBlt with the arguments shown; follow the declaration for its return contract. */
   PatBlt(target,0,0,size,size,BLACKNESS);PatBlt(mask_dc,0,0,size,size,WHITENESS);

   /* Call SetMapMode, SetWindowExtEx, SetViewportExtEx with the arguments shown; follow the declaration for its return contract. */
   SetMapMode(target,MM_ANISOTROPIC);SetWindowExtEx(target,32,32,NULL);SetViewportExtEx(target,size,size,NULL);

   /* Call SetMapMode, SetWindowExtEx, SetViewportExtEx with the arguments shown; follow the declaration for its return contract. */
   SetMapMode(mask_dc,MM_ANISOTROPIC);SetWindowExtEx(mask_dc,32,32,NULL);SetViewportExtEx(mask_dc,size,size,NULL);

   /* Declare or initialize the local/shared value used by the following operations. */
   RECT paper={5,2,27,30};

   /* Create a solid-color brush. Paint the rectangle background. */
   HBRUSH brush=CreateSolidBrush(C_PAPER);FillRect(target,&paper,brush);DeleteObject(brush);

   /* Paint the rectangle background. Use a system-owned drawing object. */
   FillRect(mask_dc,&paper,(HBRUSH)GetStockObject(BLACK_BRUSH));

   /* Create a solid-color brush. Paint the rectangle background. */
   RECT margin={5,2,8,30};brush=CreateSolidBrush(RGB(174,111,90));FillRect(target,&margin,brush);DeleteObject(brush);
   brush=CreateSolidBrush(C_INK);                       /* Create a solid-color brush. */

   /* Declare or initialize the local/shared value used by the following operations. */
   RECT heading={11,7,24,10},line1={11,14,24,16},line2={11,19,24,21},line3={11,24,21,26};

   /* Paint the rectangle background. Release a GDI resource owned by this code. */
   FillRect(target,&heading,brush);FillRect(target,&line1,brush);FillRect(target,&line2,brush);FillRect(target,&line3,brush);DeleteObject(brush);

   /* Update the value or counter shown; later checks/drawing use the updated state. */
   ICONINFO icon_info={0};icon_info.fIcon=TRUE;icon_info.hbmColor=color;icon_info.hbmMask=mask;

   /* Call CreateIconIndirect with the arguments shown; follow the declaration for its return contract. */
   icon=CreateIconIndirect(&icon_info);
  }                                                     /* Close the preceding block. */

  /* Choose this branch according to the condition shown below. */
  if(old_target && old_target!=HGDI_ERROR)SelectObject(target,old_target);

  /* Choose this branch according to the condition shown below. */
  if(old_mask && old_mask!=HGDI_ERROR)SelectObject(mask_dc,old_mask);
 }                                                      /* Close the preceding block. */
 if(color)DeleteObject(color);                          /* Choose this branch according to the condition shown below. */
 if(mask)DeleteObject(mask);                            /* Choose this branch according to the condition shown below. */
 if(target)DeleteDC(target);                            /* Choose this branch according to the condition shown below. */
 if(mask_dc)DeleteDC(mask_dc);                          /* Choose this branch according to the condition shown below. */
 ReleaseDC(NULL,screen);return icon;                    /* Release a drawing context obtained from a window. */
}                                                       /* End memorandum_window_icon(). */

/* set_game_icons()
 * Set the small and large icons used by the Windows title bar/task switcher.
 */
/* Function signature: the types show what enters and what this function returns. */
static void set_game_icons(HWND window){
 /* Build a small memorandum-style icon from drawing operations. */
 game_small_icon=memorandum_window_icon(GetSystemMetrics(SM_CXSMICON));

 /* Build a small memorandum-style icon from drawing operations. */
 game_large_icon=memorandum_window_icon(GetSystemMetrics(SM_CXICON));

 /* Choose this branch according to the condition shown below. */
 if(game_small_icon)SendMessageW(window,WM_SETICON,ICON_SMALL,(LPARAM)game_small_icon);

 /* Choose this branch according to the condition shown below. */
 if(game_large_icon)SendMessageW(window,WM_SETICON,ICON_BIG,(LPARAM)game_large_icon);
}                                                       /* End set_game_icons(). */

/* Keep the native caption buttons, resizing and window snapping. Older
   Windows versions may ignore unsupported DWM color attributes. */

/* style_title_bar()
 * Ask supported Windows APIs to use a dark title-bar treatment.
 */
/* Function signature: the types show what enters and what this function returns. */
static void style_title_bar(HWND window){
 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!window)return;

 /* Call HRESULT with the arguments shown; follow the declaration for its return contract. */
 typedef HRESULT (WINAPI *SetAttributeProc)(HWND,DWORD,LPCVOID,DWORD);

 /* Call LoadLibraryW with the arguments shown; follow the declaration for its return contract. */
 HMODULE module=LoadLibraryW(L"dwmapi.dll");

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!module)return;

 /* Call GetProcAddress with the arguments shown; follow the declaration for its return contract. */
 FARPROC entry=GetProcAddress(module,"DwmSetWindowAttribute");

 /* Update the value or counter shown; later checks/drawing use the updated state. */
 SetAttributeProc set_attribute=NULL;

 /* Choose this branch according to the condition shown below. */
 if(entry)memcpy(&set_attribute,&entry,sizeof(set_attribute));

 if(set_attribute){                                     /* Choose this branch according to the condition shown below. */
  /* Update the value or counter shown; later checks/drawing use the updated state. */
  BOOL dark=TRUE;

  /* Update the value or counter shown; later checks/drawing use the updated state. */
  COLORREF caption=high_contrast?RGB(0,0,0):C_TOP;

  /* Update the value or counter shown; later checks/drawing use the updated state. */
  COLORREF foreground=high_contrast?RGB(255,255,255):C_WHITE;

  /* Update the value or counter shown; later checks/drawing use the updated state. */
  COLORREF edge=high_contrast?RGB(255,255,255):C_EDGE;

  /* Call set_attribute with the arguments shown; follow the declaration for its return contract. */
  set_attribute(window,20,&dark,sizeof(dark));          /* DWMWA_USE_IMMERSIVE_DARK_MODE */
  /* Call set_attribute with the arguments shown; follow the declaration for its return contract. */
  set_attribute(window,35,&caption,sizeof(caption));    /* DWMWA_CAPTION_COLOR */
  /* Call set_attribute with the arguments shown; follow the declaration for its return contract. */
  /* DWMWA_TEXT_COLOR */
  set_attribute(window,36,&foreground,sizeof(foreground));
  /* Call set_attribute with the arguments shown; follow the declaration for its return contract. */
  set_attribute(window,34,&edge,sizeof(edge));          /* DWMWA_BORDER_COLOR */
 }                                                      /* Close the preceding block. */

 /* Call FreeLibrary with the arguments shown; follow the declaration for its return contract. */
 FreeLibrary(module);
}                                                       /* End style_title_bar(). */


/* apply_display()
 * Apply clamped text-size/contrast preferences and clear outdated cached fonts.
 */
/* Function signature: the types show what enters and what this function returns. */
static void apply_display(int size,int contrast){
 /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
 display_size=size<14?14:size>22?22:size;high_contrast=contrast!=0;
 /* Ask supported Windows APIs to use a dark title-bar treatment. */
 style_title_bar(hwnd);

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(int a=0;a<2;a++)for(int b=0;b<2;b++)for(int i=0;i<101;i++){
  /* Check the required handle/pointer/state before taking this branch. */
  if(fonts[a][b][i]){DeleteObject(fonts[a][b][i]);fonts[a][b][i]=NULL;}
 }                                                      /* Close the preceding block. */

 /* Sync the floating Search to the current investigation and request a non-erasing repaint. */
 refresh();
}                                                       /* End apply_display(). */

/* animate_folder()
 * Start the introductory folder animation timer.
 */
/* Function signature: the types show what enters and what this function returns. */
static void animate_folder(void){
 /* Change the screen while applying its navigation and selection-preservation rules. Start a Windows timer that posts WM_TIMER. */
 change_view(V_FOLDER_OPEN);folder_progress=0;SetTimer(hwnd,FOLDER_TIMER,16,NULL);refresh();
}                                                       /* End animate_folder(). */

/* save_report()
 * Ask for an output path through the native save dialog, then call the report writer.
 */
/* Function signature: the types show what enters and what this function returns. */
static void save_report(void){
 /* Declare or initialize the local/shared value used by the following operations. */
 char path[MAX_PATH]="case-report.txt",error[200];OPENFILENAMEA dialog={0};

 /* Update this named field in the current structure; the right-hand side supplies the new value. */
 dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=hwnd;dialog.lpstrFile=path;dialog.nMaxFile=sizeof(path);

 /* Update this named field in the current structure; the right-hand side supplies the new value. */
 dialog.lpstrFilter="Text reports (*.txt)\0*.txt\0All files\0*.*\0";dialog.lpstrDefExt="txt";

 /* Update this named field in the current structure; the right-hand side supplies the new value. */
 dialog.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;

 if(!GetSaveFileNameA(&dialog)){                        /* Choose this branch according to the condition shown below. */
  /* Choose this branch according to the condition shown below. */
  if(CommDlgExtendedError())MessageBoxW(hwnd,L"The save dialog could not open.",L"Save Report",MB_OK|MB_ICONERROR);

  /* Return the computed value/object to the caller; no later line in this function runs on this path. */
  return;
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(tle_report_save(&game,path,error,sizeof(error)))MessageBoxW(hwnd,L"Case Report saved.",L"Save Report",MB_OK);

 /* Use the alternate path when the preceding condition was not selected. */
 else MessageBoxW(hwnd,wide(error),L"Save Report",MB_OK|MB_ICONERROR);
}                                                       /* End save_report(). */

/* store_link()
 * Create a link from UI-selected stable record IDs and pass it to the game state function.
 */
/* Function signature: the types show what enters and what this function returns. */
static int store_link(void){
 /* Convert a collected-statement row index into its claim card. Convert a visible
  * row index into its evidence card without treating the row as a stable record ID.
  */
 const TleClaimCard *c=claim_at((size_t)claim);const TleEvidenceCard *e=evidence_at((size_t)evidence);

 /* Check the interpretation value or its agreement with the evaluator. */
 if(!c || !e || !tle_game_put_link(&game,(TleLink){c->record.id,e->record.id,interpretation})){
  /* Store a bounded feedback message for the next screen redraw. */
  notice("Choose available records. If the list is full, remove a stored link first.");

  /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
  return 0;
 }                                                      /* Close the preceding block. */

 /* Return one according to this function's contract, usually a successful check or handled dialog event. */
 return 1;
}                                                       /* End store_link(). */

/* wizard_reset()
 * Clear the unsaved comparison draft and editing origin.
 */
/* Function signature: the types show what enters and what this function returns. */
static void wizard_reset(void){
 /* Update the value or counter shown; later checks/drawing use the updated state. */
 editing_from_findings=0;

 /* Update the value or counter shown; later checks/drawing use the updated state. */
 evidence_text_mode=0;

 /* Update the value or counter shown; later checks/drawing use the updated state. */
 link_step=LINK_EVIDENCE;evidence_chosen=statement_chosen=interpretation_chosen=0;last_saved_valid=0;intro_review_needed=0;keyboard_focus=-1;

 /* Define/use a shared evidence-classification value; these codes must agree with NASM. */
 evidence=claim=0;interpretation=TLE_CONTRADICTS;evidence_page=claim_page=0;
 /* Store a bounded feedback message for the next screen redraw. */
 notice("");
}                                                       /* End wizard_reset(). */

/* wizard_next()
 * Advance only when the current draft has its required selection.
 */
/* Function signature: the types show what enters and what this function returns. */
static int wizard_next(void){
 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!wizard_can_advance())return 0;

 /* Update the value or counter shown; later checks/drawing use the updated state. */
 link_step++;keyboard_focus=-1;return 1;
}                                                       /* End wizard_next(). */

/* wizard_save()
 * Save or revise the reviewed finding, then show the saved state.
 */
/* Function signature: the types show what enters and what this function returns. */
static int wizard_save(void){
 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(link_step!=LINK_COMPARE || !wizard_ready())return 0;

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!store_link())return 0;

 /* Convert a collected-statement row index into its claim card. */
 const TleClaimCard *c=claim_at((size_t)claim);

 /* Convert a visible row index into its evidence card without treating the row as a stable record ID. */
 const TleEvidenceCard *e=evidence_at((size_t)evidence);

 /* Declare or initialize the local/shared value used by the following operations. */
 last_saved_link=(TleLink){c->record.id,e->record.id,interpretation};

 /* Update the value or counter shown; later checks/drawing use the updated state. */
 last_saved_valid=1;link_step=LINK_SAVED;keyboard_focus=-1;
 /* Store a bounded feedback message for the next screen redraw. */
 intro_review_needed=0;notice("");

 /* Choose this branch according to the condition shown below. */
 if(editing_from_findings){editing_from_findings=0;change_view(V_LINKS);notice("Finding updated.");}

 /* Return one according to this function's contract, usually a successful check or handled dialog event. */
 return 1;
}                                                       /* End wizard_save(). */

/* followup_person_id()
 * Resolve the suspect attached to the first reveal requirement.
 */
/* Function signature: the types show what enters and what this function returns. */
static int32_t followup_person_id(void){
 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Use the reveal state to decide whether this path is available. This line also takes the shown early return. */
 if(!c || !c->reveal || !c->reveal->required_count)return 0;

 /* Look up a claim and hide reveal-only claims before the reveal. */
 const TleClaimCard *cl=tle_case_claim(game.active_case,c->reveal->required_links[0].claim_id,game.reveal_unlocked);

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return cl?claim_speaker(cl):0;
}                                                       /* End followup_person_id(). */

/* request_followup()
 * Ask the game core to validate the reveal, then present its scripted response.
 */
/* Function signature: the types show what enters and what this function returns. */
static void request_followup(void){
 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!initial_interview_complete()){change_view(V_ANALYSIS);return;}

 /* Convert a collected-statement row index into its claim card. */
 const TleClaimCard *old_claim=claim_at((size_t)claim);

 /* Convert a visible row index into its evidence card without treating the row as a stable record ID. */
 const TleEvidenceCard *old_evidence=evidence_at((size_t)evidence);

 /* Declare or initialize the local/shared value used by the following operations. */
 int32_t old_cid=old_claim?old_claim->record.id:0,old_eid=old_evidence?old_evidence->record.id:0;

 /* Use the reveal state to decide whether this path is available. */
 if(tle_game_try_reveal(&game)==TLE_ACTION_OK){
  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(size_t i=0;i<claim_count();i++)if(claim_at(i)->record.id==old_cid)claim=(int)i;

  /* Walk this case's evidence cards; availability still needs a lookup check. */
  for(size_t i=0;i<evidence_count();i++)if(evidence_at(i)->record.id==old_eid)evidence=(int)i;

  /* Resolve the suspect attached to the first reveal requirement. */
  dialogue_person_id=followup_person_id();active_dialogue=NULL;dialogue_is_reveal=1;

  /* Walk the suspect roster rather than assuming IDs equal row positions. */
  for(size_t i=0;i<content()->suspect_count;i++)if(content()->suspects[i].id==dialogue_person_id)suspect=(int)i;

  /* Store a bounded feedback message for the next screen redraw. Change the screen
   * while applying its navigation and selection-preservation rules.
   */
  notice("");change_view(V_RESPONSE);

 /* Store a bounded feedback message for the next screen redraw. */
 }else notice("No follow-up yet. Does the record agree with the statement, or conflict with it?");
}                                                       /* End request_followup(). */

/* ask_saved_link()
 * Choose the discussion associated with the saved record pair without treating dialogue as a correctness grade.
 */
/* Function signature: the types show what enters and what this function returns. */
static void ask_saved_link(void){
 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(!last_saved_valid || link_step!=LINK_SAVED)return;

 /* Return active compiled case content, or NULL when no case is active. */
 const TleCaseContent *c=content();

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!c)return;
 /* The initial reveal may only be requested by its own pair, never a later link. */
 /* Use the reveal state to decide whether this path is available. */
 if(c->reveal)for(size_t i=0;i<c->reveal->required_count;i++){
  /* Declare or initialize the local/shared value used by the following operations. */
  const TleRequiredLink *required=&c->reveal->required_links[i];

  /* Check identifiers or bounds before using the selected item. */
  if(last_saved_link.claim_id==required->claim_id && last_saved_link.evidence_id==required->evidence_id){
   if(intro_active()){                                  /* Choose this branch according to the condition shown below. */
    /* Check the interpretation value or its agreement with the evaluator. This line also takes the shown early return. */
    if(last_saved_link.interpretation!=required->interpretation){intro_review_needed=1;notice("Read the statement and the record again. Do they agree?");return;}

    /* Ask the game core to validate the reveal, then present its scripted response. */
    request_followup();return;
   }                                                    /* Close the preceding block. */

   /* Use the reveal state to decide whether this path is available. */
   if(c->reveal && game.reveal_unlocked){
    /* Resolve the suspect attached to the first reveal requirement. */
    dialogue_person_id=followup_person_id();active_dialogue=NULL;dialogue_is_reveal=1;

    /* Store a bounded feedback message for the next screen redraw. Change the screen
     * while applying its navigation and selection-preservation rules.
     */
    notice("");change_view(V_RESPONSE);return;
   }                                                    /* Close the preceding block. */
  }                                                     /* Close the preceding block. */
 }                                                      /* Close the preceding block. */

 /* Find the prepared discussion for one exact claim/evidence pair. */
 const TleLinkDialogue *topic=tle_case_link_dialogue(game.active_case,last_saved_link.claim_id,last_saved_link.evidence_id);

 if(!topic){                                            /* Choose this branch according to the condition shown below. */
  /* Update the value or counter shown; later checks/drawing use the updated state. */
  active_dialogue=NULL;dialogue_is_reveal=0;

  /* Look up a claim and hide reveal-only claims before the reveal. */
  const TleClaimCard *cl=tle_case_claim(game.active_case,last_saved_link.claim_id,game.reveal_unlocked);

  if(cl){                                               /* Choose this branch according to the condition shown below. */
   /* Resolve the human speaker, including identity topics whose subject ID is a document or credential. */
   int32_t speaker=claim_speaker(cl);

   /* Walk the suspect roster rather than assuming IDs equal row positions. */
   for(size_t i=0;i<c->suspect_count;i++)if(c->suspects[i].id==speaker)suspect=(int)i;
  }                                                     /* Close the preceding block. */

  /* Store a bounded feedback message for the next screen redraw. Change the screen
   * while applying its navigation and selection-preservation rules.
   */
  active_question=-1;notice("The finding is filed. Ask a question or compare another record.");change_view(V_SUSPECTS);return;
 }                                                      /* Close the preceding block. */
 /* Interviews concern the record itself; later dialogue does not grade the player's interpretation. */
 /* Update the value or counter shown; later checks/drawing use the updated state. */
 dialogue_person_id=topic->dialogue.suspect_id;active_dialogue=&topic->dialogue;dialogue_is_reveal=0;

 /* Walk the suspect roster rather than assuming IDs equal row positions. */
 for(size_t i=0;i<c->suspect_count;i++)if(c->suspects[i].id==dialogue_person_id)suspect=(int)i;

 /* Store a bounded feedback message for the next screen redraw. Change the screen
  * while applying its navigation and selection-preservation rules.
  */
 notice("");change_view(V_RESPONSE);
}                                                       /* End ask_saved_link(). */

/* action()
 * Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior.
 */
/* Function signature: the types show what enters and what this function returns. */
static void action(int a){
 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(active_tool_modal && IsWindow(active_tool_modal))return;
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_DISPLAY
 if(display_open){                                      /* Choose this branch according to the condition shown below. */
  /* Choose this branch according to the condition shown below. */
  if(a==A_DISPLAY_X || a==A_DISPLAY_CANCEL){display_open=display_dropdown=0;keyboard_focus=-1;}
  else if(a==A_DISPLAY_APPLY){                          /* Choose this branch according to the condition shown below. */
   /* Declare or initialize the local/shared value used by the following operations. */
   TleFeatureContext context={hwnd,&game,session_id,started_ms,apply_display};

   /* Choose this branch according to the condition shown below. */
   if(tle_display_apply(&context,&display_draft)){display_open=display_dropdown=0;keyboard_focus=-1;}

  /* Set draft size/contrast to the defaults without applying them. */
  }else if(a==A_DISPLAY_DEFAULTS){tle_display_defaults(&display_draft);display_dropdown=0;}

  /* Choose this branch according to the condition shown below. */
  else if(a==A_DISPLAY_CONTRAST){tle_display_toggle_contrast_asm(&display_draft);display_dropdown=0;}

  /* Choose this branch according to the condition shown below. */
  else if(a==A_DISPLAY_SIZE)display_dropdown=!display_dropdown;

  /* Choose this branch according to the condition shown below. */
  else if(a>=A_DISPLAY_SMALL && a<=A_DISPLAY_LARGE){tle_display_preset_asm(&display_draft,a-A_DISPLAY_SMALL);display_dropdown=0;}

  /* Choose this branch according to the condition shown below. */
  else if(a>=A_DISPLAY_PIXEL_BASE && a<A_DISPLAY_PIXEL_BASE+9){tle_display_size_asm(&display_draft,14+a-A_DISPLAY_PIXEL_BASE);display_dropdown=0;}

  /* Sync the floating Search to the current investigation and request a non-erasing repaint. */
  refresh();return;
 }                                                      /* Close the preceding block. */
#endif                                                  /* End this compile-time branch or include guard. */
 if(hint_open){                                         /* Choose this branch according to the condition shown below. */
  /* Choose this branch according to the condition shown below. */
  if(a==A_HINT_CLOSE || a==A_HINT_X){hint_open=0;keyboard_focus=-1;refresh();}

  /* Return the computed value/object to the caller; no later line in this function runs on this path. */
  return;
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(a>=A_CASE_BASE && a<A_CASE_BASE+1000){
  /* Return one catalog entry, or NULL when the index is outside the list. */
  size_t i=(size_t)(a-A_CASE_BASE);const TleCaseInfo *c=tle_case_at(i);char error[200];

  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(!c){change_view(V_UNAVAILABLE);return;}

  /* Check the case structure, records, reveal, arguments, interviews and ending metadata before treating it as ready. */
  TleCaseStatus readiness=tle_case_validate(c,error,sizeof(error));

  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(readiness!=TLE_CASE_READY && !(readiness==TLE_CASE_PENDING && c->story)){change_view(V_UNAVAILABLE);return;}

  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(!tle_game_select_case(&game,i))return;

  /* Clear the unsaved comparison draft and editing origin. */
  wizard_reset();suspect=0;last_saved_valid=0;answered_questions=0;active_question=-1;interview_page=0;

  /* Update the value or counter shown; later checks/drawing use the updated state. */
  story_person=0;story_question=-1;ending_step=0;

  /* Update report validity or scrolling state for the current screen. */
  evidence_page=claim_page=link_page=0;report_scroll=0;

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(size_t j=0;j<TLE_MAX_LINKS;j++)selected[j]=0;

  /* Store a bounded feedback message for the next screen redraw. */
  dialogue_person_id=0;active_dialogue=NULL;dialogue_is_reveal=0;notice("");

  /* Update the value or counter shown; later checks/drawing use the updated state. */
  ++session_id;started_ms=0;
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_NOTEBOOK

  /* Declare or initialize the local/shared value used by the following operations. */
  TleFeatureContext notebook_context={hwnd,&game,session_id,started_ms,apply_display};

  /* Tell an open Notebook to save its old case and load the active case. */
  tle_notebook_sync_case(&notebook_context);
#endif                                                  /* End this compile-time branch or include guard. */

  /* Change the screen while applying its navigation and selection-preservation rules. */
  change_view(V_BRIEF);return;
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(story_preview() && (view==V_BRIEF || view==V_STORY)){
  /* Return presentation-only preview data for an unfinished case when available.
   * Read the selected person from the optional story preview.
   */
  const TleCaseStory *s=story_preview();const TleSuspect *p=story_suspect();

  /* Choose this branch according to the condition shown below. */
  if(view==V_STORY && a>=A_STORY_PERSON_BASE && a<A_STORY_PERSON_BASE+3){
   /* Declare or initialize the local/shared value used by the following operations. */
   size_t i=(size_t)(a-A_STORY_PERSON_BASE);

   /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
   if(i<s->suspect_count && i!=story_person){story_person=i;story_question=-1;}refresh();return;
  }                                                     /* Close the preceding block. */

  /* Choose this branch according to the condition shown below. */
  if(view==V_STORY && a>=A_STORY_QUESTION_BASE && a<A_STORY_QUESTION_BASE+TLE_MAX_INTERVIEW_QUESTIONS){
   /* Declare or initialize the local/shared value used by the following operations. */
   size_t i=(size_t)(a-A_STORY_QUESTION_BASE);

   /* Check identifiers or bounds before using the selected item. */
   if(p && i<s->interview_count && s->interviews[i].suspect_id==p->id)story_question=(int)i;

   /* Sync the floating Search to the current investigation and request a non-erasing repaint. */
   refresh();return;
  }                                                     /* Close the preceding block. */

  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(a==A_INVESTIGATE){change_view(V_STORY);return;}

  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(a!=A_BRIEF && a!=A_CASES && a!=A_MENU)return;
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(a>=A_QUESTION_BASE && a<A_QUESTION_BASE+TLE_MAX_INTERVIEW_QUESTIONS){
  /* Declare or initialize the local/shared value used by the following operations. */
  size_t i=(size_t)(a-A_QUESTION_BASE);

  /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
  if(view!=V_SUSPECTS || !person() || !question_available(i) || content()->questions[i].dialogue.suspect_id!=person()->id)return;

  /* Convert a collected-statement row index into its claim card. */
  const TleClaimCard *old=statement_chosen?claim_at((size_t)claim):NULL;

  /* Declare or initialize the local/shared value used by the following operations. */
  int32_t old_id=old?old->record.id:0;

  /* Call UINT64_C with the arguments shown; follow the declaration for its return contract. */
  answered_questions|=UINT64_C(1)<<i;active_question=(int)i;
  /* Visible statement indices can shift when a new answer is collected. */
  /* Check identifiers or bounds before using the selected item. */
  if(old_id)for(size_t j=0;j<claim_count();j++)if(claim_at(j)->record.id==old_id){claim=(int)j;claim_page=j/4;break;}

  /* Store a bounded feedback message for the next screen redraw. */
  notice("");return;
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(a>=A_TOPIC_BASE && a<A_TOPIC_BASE+1000){
  /* Declare or initialize the local/shared value used by the following operations. */
  size_t i=(size_t)(a-A_TOPIC_BASE);

  /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
  if(view!=V_SUSPECTS || !person() || !topic_available(i) || content()->link_dialogues[i].dialogue.suspect_id!=person()->id)return;

  /* Return active compiled case content, or NULL when no case is active. Return the
   * currently selected suspect, with an index bound check.
   */
  active_dialogue=&content()->link_dialogues[i].dialogue;dialogue_person_id=person()->id;dialogue_is_reveal=0;

  /* Store a bounded feedback message for the next screen redraw. Change the screen
   * while applying its navigation and selection-preservation rules.
   */
  notice("");change_view(V_RESPONSE);return;
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(a>=A_LINK_BASE && a<A_LINK_BASE+TLE_MAX_LINKS){
  /* Declare or initialize the local/shared value used by the following operations. */
  size_t i=(size_t)(a-A_LINK_BASE);if(i<game.link_count)selected[i]=!selected[i];

  /* Choose this branch according to the condition shown below. */
  if(view==V_ACCUSATION)board_notice[0]=0;

  /* Sync the floating Search to the current investigation and request a non-erasing repaint. */
  refresh();return;
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(a>=A_SUSPECT_BASE && a<A_SUSPECT_BASE+1000){
  /* Declare or initialize the local/shared value used by the following operations. */
  int i=a-A_SUSPECT_BASE;

  /* Choose this branch according to the condition shown below. */
  if(content() && (size_t)i<content()->suspect_count){
   /* Check identifiers or bounds before using the selected item. */
   if(intro_active() && content()->suspects[i].id!=first_suspect_id()){
    /* Store a bounded feedback message for the next screen redraw. */
    notice("Finish the initial interview and follow-up before meeting the others.");return;
   }                                                    /* Close the preceding block. */

   /* Choose this branch according to the condition shown below. */
   if(suspect!=i){active_question=-1;interview_page=0;}

   /* Store a bounded feedback message for the next screen redraw. */
   suspect=i;notice("");
  }                                                     /* Close the preceding block. */

  /* Sync the floating Search to the current investigation and request a non-erasing repaint. */
  refresh();return;
 }                                                      /* Close the preceding block. */

 /* Check the interpretation value or its agreement with the evaluator. This line also takes the shown early return. */
 if(a>=A_INTERPRET_BASE && a<A_INTERPRET_BASE+3){interpretation=a-A_INTERPRET_BASE;interpretation_chosen=1;refresh();return;}

 /* Choose this branch according to the condition shown below. */
 if(a>=A_CLAIM_BASE && a<A_CLAIM_BASE+1000){
  /* Convert a collected-statement row index into its claim card. Sync the floating
   * Search to the current investigation and request a non-erasing repaint.
   */
  int i=a-A_CLAIM_BASE;if(claim_at((size_t)i)){if(!statement_chosen || claim!=i)interpretation_chosen=0;claim=i;statement_chosen=1;}refresh();return;
 }                                                      /* Close the preceding block. */

 /* Check identifiers or bounds before using the selected item. */
 if(a>=A_EVIDENCE_BASE && a<A_EVIDENCE_BASE+1000){
  /* Convert a visible row index into its evidence card without treating the row as a
   * stable record ID. Sync the floating Search to the current investigation and request a
   * non-erasing repaint.
   */
  int i=a-A_EVIDENCE_BASE;if(evidence_at((size_t)i)){if(!evidence_chosen || evidence!=i)interpretation_chosen=0;evidence=i;evidence_chosen=1;}refresh();return;
 }                                                      /* Close the preceding block. */
 if(a>=A_SEARCH && a<=A_TIMER){                         /* Choose this branch according to the condition shown below. */
  /* Declare or initialize the local/shared value used by the following operations. */
  TleFeatureContext context={hwnd,&game,session_id,started_ms,apply_display};

  /* Choose this branch according to the condition shown below. */
  if(a==A_SEARCH)tle_feature_search(&context);

  /* Choose this branch according to the condition shown below. */
  if(a==A_NOTEBOOK)tle_feature_notebook(&context);

  if(a==A_DISPLAY){                                     /* Choose this branch according to the condition shown below. */
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_DISPLAY

   /* Copy saved display preferences into a fresh draft. Sync the floating Search to
    * the current investigation and request a non-erasing repaint.
    */
   tle_display_begin(&display_draft);display_open=1;display_dropdown=0;keyboard_focus=-1;refresh();
#else                                                   /* Use the alternate compile-time implementation. */

   /* Open the standalone settings implementation; the shell normally uses its own in-game display modal. */
   tle_feature_display(&context);
#endif                                                  /* End this compile-time branch or include guard. */
  }                                                     /* Close the preceding block. */

  /* Choose this branch according to the condition shown below. */
  if(a==A_TIMER)tle_feature_timer(&context);

  /* Return the computed value/object to the caller; no later line in this function runs on this path. */
  return;
 }                                                      /* Close the preceding block. */
 /* Select one handler from the value shown; the case labels below define the choices. */
 switch(a){
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_TIMER
 case A_TIMER_PAUSE:{                                   /* Handle A TIMER PAUSE in this switch branch. */
  /* Declare or initialize the local/shared value used by the following operations. */
  TleFeatureContext context={hwnd,&game,session_id,started_ms,apply_display};

  /* Sync the session, toggle pause/resume and request a shell repaint. Sync the
   * floating Search to the current investigation and request a non-erasing repaint.
   */
  tle_timer_toggle_pause(&context);refresh();break;
 }                                                      /* Close the preceding block. */
#endif                                                  /* End this compile-time branch or include guard. */
 case A_START:change_view(V_FOLDER_CLOSED);break;       /* Handle A START in this switch branch. */
 case A_MENU:change_view(V_HOME);break;                 /* Handle A MENU in this switch branch. */
 case A_FOLDER_OPEN:animate_folder();break;             /* Handle A FOLDER OPEN in this switch branch. */

 /* Handle A FOLDER CLOSE in this switch branch. */
 case A_FOLDER_CLOSE:change_view(V_FOLDER_CLOSED);break;
 case A_READ_MEMO:change_view(V_MEMO);break;            /* Handle A READ MEMO in this switch branch. */
 case A_CASES:change_view(V_CASES);break;               /* Handle A CASES in this switch branch. */
 case A_BRIEF:change_view(V_BRIEF);break;               /* Handle A BRIEF in this switch branch. */
 case A_INVESTIGATE:                                    /* Handle A INVESTIGATE in this switch branch. */

  /* Choose this branch according to the condition shown below. */
  if(!started_ms)started_ms=GetTickCount64();

  /* Check identifiers or bounds before using the selected item. */
  if(intro_active())for(size_t i=0;i<content()->suspect_count;i++)if(content()->suspects[i].id==first_suspect_id())suspect=(int)i;

  /* Store a bounded feedback message for the next screen redraw. Change the screen
   * while applying its navigation and selection-preservation rules.
   */
  notice("");change_view(V_SUSPECTS);break;

 /* Handle A MEET OTHERS in this switch branch. */
 case A_MEET_OTHERS:if(intro_active()){action(A_INVESTIGATE);break;}suspect=-1;active_question=-1;interview_page=0;notice("");change_view(V_SUSPECTS);break;
 case A_COMPARE_ACCOUNT:                                /* Handle A COMPARE ACCOUNT in this switch branch. */

  /* Choose this branch according to the condition shown below. */
  if(!initial_interview_complete()){change_view(V_ANALYSIS);break;}

  /* Choose this branch according to the condition shown below. */
  if(link_step==LINK_SAVED && intro_active()){notice("");change_view(V_ANALYSIS);break;}

  /* Choose this branch according to the condition shown below. */
  if(link_step==LINK_SAVED)wizard_reset();

  /* Choose this branch according to the condition shown below. */
  if(view==V_SUSPECTS && !statement_chosen && person()){
   /* Declare or initialize the local/shared value used by the following operations. */
   int32_t id=0;

   /* Check identifiers or bounds before using the selected item. */
   if(intro_active() && content()->guide)id=content()->guide->first_claim_id;

   /* Choose this branch according to the condition shown below. Return active
    * compiled case content, or NULL when no case is active. Return the currently selected
    * suspect, with an index bound check.
    */
   else if(active_question>=0 && question_available((size_t)active_question) &&
           content()->questions[active_question].dialogue.suspect_id==person()->id)

    /* Return active compiled case content, or NULL when no case is active. */
    id=content()->questions[active_question].claim_id;
   /* Context-only answers should not erase the earlier usable statement. */
   /* Repeat the body for the range shown, keeping its index inside the stated bound. */
   for(size_t i=0;i<claim_count();i++)if(claim_at(i)->record.id==id){claim=(int)i;statement_chosen=1;break;}

   /* Check identifiers or bounds before using the selected item. */
   if(!statement_chosen)for(size_t i=0;i<claim_count();i++)if(claim_speaker(claim_at(i))==person()->id){claim=(int)i;statement_chosen=1;break;}
  }                                                     /* Close the preceding block. */

  /* Store a bounded feedback message for the next screen redraw. Change the screen
   * while applying its navigation and selection-preservation rules.
   */
  notice("");change_view(V_ANALYSIS);break;
 case A_REVISE_SAVED:                                   /* Handle A REVISE SAVED in this switch branch. */

  /* Check the interpretation value or its agreement with the evaluator. */
  if(link_step==LINK_SAVED && last_saved_valid){link_step=LINK_COMPARE;interpretation_chosen=0;intro_review_needed=0;notice("");}

  /* Sync the floating Search to the current investigation and request a non-erasing repaint. */
  refresh();break;

 /* Handle A ANALYSIS in this switch branch. */
 case A_ANALYSIS:if(view!=V_ANALYSIS && link_step==LINK_SAVED && !intro_active())wizard_reset();notice("");change_view(V_ANALYSIS);break;
 case A_ANALYZE_RECORD:                                 /* Handle A ANALYZE RECORD in this switch branch. */

  /* Convert a visible row index into its evidence card without treating the row as a stable record ID. */
  link_step=LINK_EVIDENCE;evidence_chosen=evidence_at((size_t)evidence)!=NULL;

  /* Change the screen while applying its navigation and selection-preservation rules. */
  statement_chosen=interpretation_chosen=0;change_view(V_ANALYSIS);break;

 /* Handle A NEW LINK in this switch branch. */
 case A_NEW_LINK:wizard_reset();change_view(V_ANALYSIS);break;
 case A_EVIDENCE_VIEW:                                  /* Handle A EVIDENCE VIEW in this switch branch. */

  /* Check identifiers or bounds before using the selected item. */
  if((view==V_ANALYSIS || view==V_ARCHIVE) && link_step!=LINK_SAVED && evidence_chosen && evidence_at((size_t)evidence) && !high_contrast)evidence_text_mode=!evidence_text_mode;

  /* Sync the floating Search to the current investigation and request a non-erasing repaint. */
  refresh();break;
 case A_WIZARD_NEXT:wizard_next();refresh();break;      /* Handle A WIZARD NEXT in this switch branch. */
 case A_WIZARD_BACK:                                    /* Handle A WIZARD BACK in this switch branch. */

  /* Choose this branch according to the condition shown below. */
  if(editing_from_findings){wizard_reset();change_view(V_LINKS);break;}

  /* Check identifiers or bounds before using the selected item. */
  if(link_step==LINK_COMPARE){link_step=LINK_EVIDENCE;keyboard_focus=-1;}

  /* Sync the floating Search to the current investigation and request a non-erasing repaint. */
  refresh();break;
 case A_EDIT_LINK:{                                     /* Handle A EDIT LINK in this switch branch. */
  /* Declare or initialize the local/shared value used by the following operations. */
  size_t count=0,index=0;

  /* Walk the saved findings currently in use. */
  for(size_t i=0;i<game.link_count;i++)if(selected[i]){count++;index=i;}

  /* Choose this branch according to the condition shown below. */
  if(count!=1){notice("Select exactly one saved link to edit.");break;}

  /* Clear the unsaved comparison draft and editing origin. */
  TleLink link=game.links[index];wizard_reset();

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(size_t i=0;i<claim_count();i++)if(claim_at(i)->record.id==link.claim_id){claim=(int)i;statement_chosen=1;}

  /* Walk this case's evidence cards; availability still needs a lookup check. */
  for(size_t i=0;i<evidence_count();i++)if(evidence_at(i)->record.id==link.evidence_id){evidence=(int)i;evidence_chosen=1;}

  /* Update the value or counter shown; later checks/drawing use the updated state. */
  interpretation=link.interpretation;interpretation_chosen=1;link_step=LINK_COMPARE;editing_from_findings=1;

  /* Change the screen while applying its navigation and selection-preservation rules. */
  change_view(V_ANALYSIS);break;
 }                                                      /* Close the preceding block. */
 case A_SUSPECTS:                                       /* Handle A SUSPECTS in this switch branch. */

  /* Check identifiers or bounds before using the selected item. */
  if(intro_active())for(size_t i=0;i<content()->suspect_count;i++)if(content()->suspects[i].id==first_suspect_id())suspect=(int)i;

  /* Store a bounded feedback message for the next screen redraw. Change the screen
   * while applying its navigation and selection-preservation rules.
   */
  notice("");change_view(V_SUSPECTS);break;
 case A_ACCUSATION:change_view(V_ACCUSATION);break;     /* Handle A ACCUSATION in this switch branch. */
 case A_HELP:change_view(V_HELP);break;                 /* Handle A HELP in this switch branch. */
 /* Handle A HINT in this switch branch. */
 case A_HINT:hint_open=1;keyboard_focus=-1;refresh();break;
 case A_UNAVAILABLE:change_view(V_UNAVAILABLE);break;   /* Handle A UNAVAILABLE in this switch branch. */
 case A_MANAGE:change_view(V_LINKS);break;              /* Handle A MANAGE in this switch branch. */
 /* Handle A EXPORT in this switch branch. */
 case A_EXPORT:if(game.report_ready)save_report();break;
 case A_OPEN_REPORT:change_view(V_REPORT);break;        /* Handle A OPEN REPORT in this switch branch. */
 case A_ENDING:change_view(V_ENDING);break;             /* Handle A ENDING in this switch branch. */
 case A_ENDING_NEXT:{                                   /* Handle A ENDING NEXT in this switch branch. */
  /* Return case-specific ending data only for an accepted accusation. */
  const TleCaseEnding *e=accepted_ending();

  /* Choose this branch according to the condition shown below. */
  if(view==V_ENDING && e && ending_step<=e->beat_count){
   /* Check whether the post-solution sequence has reached the closed dossier. Finish the closure stamp animation state. */
   ending_step++;if(ending_is_closed())settle_stamp();refresh();
  /* Finish this typedef and give the structure/enum its reusable type name. */
  }break;
 }                                                      /* Close the preceding block. */
 case A_ENDING_BACK:                                    /* Handle A ENDING BACK in this switch branch. */

  /* Choose this branch according to the condition shown below. */
  if(view==V_ENDING && accepted_ending() && ending_step){
   /* Stop a Windows timer. Sync the floating Search to the current investigation and request a non-erasing repaint. */
   ending_step--;KillTimer(hwnd,STAMP_TIMER);stamp_progress=100;refresh();
  /* Finish this typedef and give the structure/enum its reusable type name. */
  }break;
 case A_ENDING_REPLAY:                                  /* Handle A ENDING REPLAY in this switch branch. */

  /* Choose this branch according to the condition shown below. */
  if(view==V_ENDING && accepted_ending()){
   /* Stop a Windows timer. Sync the floating Search to the current investigation and request a non-erasing repaint. */
   ending_step=0;KillTimer(hwnd,STAMP_TIMER);stamp_progress=100;refresh();
  /* Finish this typedef and give the structure/enum its reusable type name. */
  }break;

 /* Handle A RETRY in this switch branch. */
 case A_RETRY:change_view(V_ACCUSATION);notice("Revise your suspect or supporting findings, then submit again.");break;
 case A_RESPONSE:                                       /* Handle A RESPONSE in this switch branch. */
  if(!person())break;                                   /* Choose this branch according to the condition shown below. */

  /* Check identifiers or bounds before using the selected item. */
  if(person()->id==followup_person_id() && intro_active()){notice("Read the first record and save a comparison before the follow-up.");break;}

  if(intro_active()){                                   /* Choose this branch according to the condition shown below. */
   /* Store a bounded feedback message for the next screen redraw. */
   notice("Complete the first lead before opening the other interviews.");break;
  }                                                     /* Close the preceding block. */

  /* Check identifiers or bounds before using the selected item. */
  if(tle_case_dialogue(game.active_case,person()->id)){
   /* Return the currently selected suspect, with an index bound check. Find the scripted dialogue for the selected suspect. */
   dialogue_person_id=person()->id;active_dialogue=tle_case_dialogue(game.active_case,dialogue_person_id);dialogue_is_reveal=0;notice("");change_view(V_RESPONSE);

  /* Store a bounded feedback message for the next screen redraw. */
  }else notice("No further interview is recorded for this account.");
  break;                                                /* Leave this switch/loop so execution continues after it. */
 case A_SAVE_LINK:wizard_save();refresh();break;        /* Handle A SAVE LINK in this switch branch. */
 case A_ASK:ask_saved_link();break;                     /* Handle A ASK in this switch branch. */
 case A_REMOVE:                                         /* Handle A REMOVE in this switch branch. */

  /* Walk the saved findings currently in use. */
  for(size_t i=game.link_count;i>0;i--)if(selected[i-1]){
   /* Declare or initialize the local/shared value used by the following operations. */
   size_t index=i-1;

   /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
   int removed_last=last_saved_valid && game.links[index].claim_id==last_saved_link.claim_id &&

                    /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
                    game.links[index].evidence_id==last_saved_link.evidence_id;

   /* Choose this branch according to the condition shown below. */
   if(tle_game_remove_link(&game,index)){
    /* Check identifiers or bounds before using the selected item. */
    if(removed_last){last_saved_valid=0;if(link_step==LINK_SAVED)wizard_reset();}

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for(size_t j=index;j+1<TLE_MAX_LINKS;j++){selected[j]=selected[j+1];}

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    selected[TLE_MAX_LINKS-1]=0;
   }                                                    /* Close the preceding block. */
  }                                                     /* Close the preceding block. */

  /* Choose this branch according to the condition shown below. */
  if(link_page*4>=game.link_count)link_page=game.link_count?(game.link_count-1)/4:0;

  /* Sync the floating Search to the current investigation and request a non-erasing repaint. */
  refresh();break;
 case A_REPORT:{                                        /* Handle A REPORT in this switch branch. */
  /* Choose this branch according to the condition shown below. */
  if(!can_accuse()){change_view(V_ACCUSATION);break;}

  /* Declare or initialize the local/shared value used by the following operations. */
  size_t indices[TLE_MAX_LINKS],count=0;

  /* Walk the saved findings currently in use. */
  for(size_t i=0;i<game.link_count;i++)if(selected[i])indices[count++]=i;

  /* Choose this branch according to the condition shown below. */
  if(count<2 || count>3){notice("Select two or three distinct supporting links.");break;}

  /* Choose this branch according to the condition shown below. */
  if(!person()){notice("Choose the person you wish to accuse.");break;}

  /* Check identifiers or bounds before using the selected item. */
  if(tle_game_submit_accusation(&game,person()->id,indices,count)!=TLE_ACTION_OK){
   /* Store a bounded feedback message for the next screen redraw. */
   notice("The argument could not be evaluated. Review your selections.");break;
  }                                                     /* Close the preceding block. */
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_TIMER

  /* Separate the accepted ending/report path from an open case. */
  if(game.report.outcome==TLE_CORRECT_STRONG){
   /* Declare or initialize the local/shared value used by the following operations. */
   TleFeatureContext context={hwnd,&game,session_id,started_ms,apply_display};

   /* Capture the successful completion time once; exclude an active pause. */
   tle_timer_finish(&context);
  }                                                     /* Close the preceding block. */
#endif                                                  /* End this compile-time branch or include guard. */

  /* Separate the accepted ending/report path from an open case. */
  if(game.report.outcome==TLE_CORRECT_STRONG)

   /* Repeat the body for the range shown, keeping its index inside the stated bound. */
   for(size_t i=0;i<tle_case_count() && i<3;i++)if(tle_case_at(i)==game.active_case)completed_cases|=1u<<i;

  /* Store a bounded feedback message for the next screen redraw. Change the screen
   * while applying its navigation and selection-preservation rules.
   */
  report_scroll=0;ending_step=0;notice("");change_view(V_ENDING);

  /* Finish the closure stamp animation state. Sync the floating Search to the
   * current investigation and request a non-erasing repaint.
   */
  settle_stamp();refresh();
  break;                                                /* Leave this switch/loop so execution continues after it. */
 }                                                      /* Close the preceding block. */

 /* Handle A QPREV in this switch branch. */
 case A_QPREV:if(interview_page)interview_page--;refresh();break;

 /* Handle A QNEXT in this switch branch. */
 case A_QNEXT:if((interview_page+1)*4<interview_choices(person(),0,NULL,0))interview_page++;refresh();break;

 /* Handle A EPREV in this switch branch. */
 case A_EPREV:if(evidence_page)evidence_page--;refresh();break;

 /* Handle A ENEXT in this switch branch. */
 case A_ENEXT:if((evidence_page+1)*4<evidence_count())evidence_page++;refresh();break;
 /* Handle A CPREV in this switch branch. */
 case A_CPREV:if(claim_page)claim_page--;refresh();break;

 /* Handle A CNEXT in this switch branch. */
 case A_CNEXT:if((claim_page+1)*4<claim_count())claim_page++;refresh();break;
 /* Handle A LPREV in this switch branch. */
 case A_LPREV:if(link_page)link_page--;refresh();break;

 /* Handle A LNEXT in this switch branch. */
 case A_LNEXT:if((link_page+1)*4<game.link_count)link_page++;refresh();break;

 /* Handle A RUP in this switch branch. */
 case A_RUP:report_scroll-=100;if(report_scroll<0)report_scroll=0;refresh();break;

 /* Handle A RDOWN in this switch branch. */
 case A_RDOWN:report_scroll+=100;if(report_scroll>report_max)report_scroll=report_max;refresh();break;
 default:break;                                         /* Handle values not matched by a named switch case. */
 }                                                      /* Close the preceding block. */
}                                                       /* End action(). */
/* Blend a black veil over the completed frame, preserving the current page.
   Resolve AlphaBlend at runtime so existing build/link commands stay valid. */

/* dim_hint_backdrop()
 * Draw the dark backdrop behind an in-game modal.
 */
/* Function signature: the types show what enters and what this function returns. */
static void dim_hint_backdrop(void){
 /* Call BOOL with the arguments shown; follow the declaration for its return contract. */
 typedef BOOL (WINAPI *BlendProc)(HDC,int,int,int,int,HDC,int,int,int,int,BLENDFUNCTION);

 /* Call LoadLibraryW with the arguments shown; follow the declaration for its return contract. */
 HMODULE module=LoadLibraryW(L"msimg32.dll");

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!module)return;

 /* Call GetProcAddress with the arguments shown; follow the declaration for its return contract. */
 FARPROC entry=GetProcAddress(module,"AlphaBlend");BlendProc blend=NULL;

 /* Choose this branch according to the condition shown below. */
 if(entry)memcpy(&blend,&entry,sizeof(blend));

 if(blend){                                             /* Choose this branch according to the condition shown below. */
  HDC source=CreateCompatibleDC(dc);                    /* Create an off-screen drawing context. */

  /* Create a bitmap compatible with the target context. */
  HBITMAP bitmap=CreateCompatibleBitmap(dc,1,1);

  if(source && bitmap){                                 /* Choose this branch according to the condition shown below. */
   /* Select a drawing object and keep/restore the previous one. */
   HGDIOBJ old=SelectObject(source,bitmap);

   if(old && old!=HGDI_ERROR){                          /* Choose this branch according to the condition shown below. */
    /* Call SetPixelV with the arguments shown; follow the declaration for its return contract. */
    SetPixelV(source,0,0,RGB(0,0,0));

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    BLENDFUNCTION alpha={AC_SRC_OVER,0,170,0};

    /* Call blend with the arguments shown; follow the declaration for its return contract. */
    blend(dc,0,0,W,H,source,0,0,1,1,alpha);
    SelectObject(source,old);                           /* Select a drawing object and keep/restore the previous one. */
   }                                                    /* Close the preceding block. */
  }                                                     /* Close the preceding block. */
  if(bitmap)DeleteObject(bitmap);                       /* Choose this branch according to the condition shown below. */
  if(source)DeleteDC(source);                           /* Choose this branch according to the condition shown below. */
 }                                                      /* Close the preceding block. */

 /* Call FreeLibrary with the arguments shown; follow the declaration for its return contract. */
 FreeLibrary(module);
}                                                       /* End dim_hint_backdrop(). */

/* draw_hint_modal()
 * Draw the contextual hint modal. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_hint_modal(void){
 dim_hint_backdrop();                                   /* Draw the dark backdrop behind an in-game modal. */
 /* Update the value or counter shown; later checks/drawing use the updated state. */
 hit_count=0;

 /* Choose a contextual hint without changing evidence or reveal state. */
 const wchar_t *message=hint_message();

 /* Measure how much vertical space wrapped text needs. */
 int body_height=wrapped_height(message,560,18,0);

 /* Declare or initialize the local/shared value used by the following operations. */
 int height=body_height+170;

 if(height<260)height=260;                              /* Choose this branch according to the condition shown below. */

 /* Declare or initialize the local/shared value used by the following operations. */
 int x=(W-640)/2,y=(H-height)/2;
 shadow(x,y,640,height,14,5);                           /* Draw offset layers behind a panel to suggest depth. */

 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
 rect(x,y,640,height,C_PANEL,14);border(x,y,640,height,C_GOLD,14);

 /* Draw wide text with the selected font, bounds, color and DrawText flags. The visible text is "Investigation Hint". */
 text(x+28,y+22,520,35,L"Investigation Hint",24,1,C_WHITE,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

 /* Draw an action button and register its clickable area. The visible text is
  * "\x00d7". Its action ID is handled later by action().
  */
 button(x+574,y+20,40,36,L"\x00d7",A_HINT_X,0);
 line(x+28,y+73,584,C_EDGE);                            /* Draw a one-pixel horizontal separator. */

 /* Draw wrapped body text with the shared text helper. */
 body(x+28,y+95,560,body_height,message,18,C_WHITE);

 /* Draw an action button and register its clickable area. The visible text is "GOT
  * IT". Its action ID is handled later by action().
  */
 button(x+466,y+height-59,146,36,L"GOT IT",A_HINT_CLOSE,1);
}                                                       /* End draw_hint_modal(). */

/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_DISPLAY

/* draw_display_modal()
 * Draw the in-game display-settings modal. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw_display_modal(void){
 dim_hint_backdrop();hit_count=0;                       /* Draw the dark backdrop behind an in-game modal. */
 /* Declare or initialize the local/shared value used by the following operations. */
 int x=340,y=90;

 /* Draw offset layers behind a panel to suggest depth. Draw a filled rectangle or rounded panel and release the temporary brush. */
 shadow(x,y,760,720,14,5);rect(x,y,760,720,C_PANEL,14);border(x,y,760,720,C_GOLD,14);

 /* Draw a screen heading using the shared text helper. The visible text is "Display Settings". */
 title(x+28,y+22,610,L"Display Settings",28);

 /* Draw an action button and register its clickable area. The visible text is
  * "\x00d7". Its action ID is handled later by action().
  */
 button(x+692,y+20,40,36,L"\x00d7",A_DISPLAY_X,0);

 /* Draw wrapped body text with the shared text helper. The visible text is "Preview your choices. Apply when you are ready.". */
 body(x+28,y+70,704,35,L"Preview your choices. Apply when you are ready.",16,C_MUTED);

 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
 rect(x+28,y+110,704,108,C_PANEL2,8);border(x+28,y+110,704,108,C_EDGE,8);

 /* Draw a small label with the shared text helper. The visible text is "QUICK PRESETS". */
 label(x+44,y+122,650,L"QUICK PRESETS");

 /* Declare or initialize the local/shared value used by the following operations. */
 const wchar_t *names[]={L"Small (14 px)",L"Default (18 px)",L"Large (22 px)"};

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(int i=0;i<3;i++){
  /* Declare or initialize the local/shared value used by the following operations. */
  int bx=x+44+i*224;

  /* Draw an action button and register its clickable area. Its action ID is handled later by action(). */
  button(bx,y+158,212,40,names[i],A_DISPLAY_SMALL+i,0);

  /* Choose this branch according to the condition shown below. */
  if(tle_display_preset_index_asm(&display_draft)==i)border(bx,y+158,212,40,C_GOLD,8);
 }                                                      /* Close the preceding block. */

 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
 rect(x+28,y+235,704,110,C_PANEL2,8);border(x+28,y+235,704,110,C_EDGE,8);

 /* Draw a small label with the shared text helper. The visible text is "EXACT SIZE AND CONTRAST". */
 label(x+44,y+247,650,L"EXACT SIZE AND CONTRAST");

 /* Format wide text within its buffer limit. */
 wchar_t size_caption[40];swprintf(size_caption,40,L"%d px    %ls",display_draft.text_size,display_dropdown?L"\x25b4":L"\x25be");

 /* Draw an action button and register its clickable area. Its action ID is handled later by action(). */
 button(x+44,y+282,170,40,size_caption,A_DISPLAY_SIZE,0);

 /* Draw an action button and register its clickable area. The visible text is "High
  * contrast: ON". Its action ID is handled later by action().
  */
 button(x+242,y+282,444,40,display_draft.high_contrast?L"High contrast: ON":L"High contrast: OFF",A_DISPLAY_CONTRAST,0);

 /* Draw a filled rectangle or rounded panel and release the temporary brush. */
 rect(x+256,y+292,20,20,display_draft.high_contrast?C_GOLD:C_BG,3);

 /* Draw a panel outline without filling its center. */
 border(x+256,y+292,20,20,display_draft.high_contrast?C_GOLD:C_MUTED,3);

 /* Choose this branch according to the condition shown below. */
 if(display_draft.high_contrast)text(x+258,y+291,18,22,L"\x2713",14,1,C_BG,DT_CENTER|DT_VCENTER|DT_SINGLELINE);

 /* Choose this branch according to the condition shown below. */
 if(display_draft.high_contrast)border(x+242,y+282,444,40,C_GOLD,8);
 /* Only this sample uses draft colors and size; the game stays unchanged. */
 /* Declare or initialize the local/shared value used by the following operations. */
 int previous_size=display_size,previous_contrast=high_contrast;

 /* Update the value or counter shown; later checks/drawing use the updated state. */
 display_size=display_draft.text_size;high_contrast=display_draft.high_contrast;

 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
 rect(x+28,y+365,704,230,C_BG,8);border(x+28,y+365,704,230,C_EDGE,8);

 /* Draw a small label with the shared text helper. The visible text is "PREVIEW / SELECTED STATEMENT". */
 label(x+44,y+378,650,L"PREVIEW / SELECTED STATEMENT");

 /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
 rect(x+44,y+414,672,103,C_PANEL,8);border(x+44,y+414,672,103,C_GOLD,8);

 /* Draw wrapped body text with the shared text helper. The visible text is "I left
  * the lab before the last entry. Compare my statement with the record.".
  */
 body(x+60,y+433,635,70,L"I left the lab before the last entry. Compare my statement with the record.",18,C_WHITE);

 /* Draw a filled rectangle or rounded panel and release the temporary brush. */
 rect(x+44,y+534,672,40,high_contrast?C_PAPER:C_GOLD,8);

 /* Draw a button label inside its bounds. */
 button_caption(x+44,y+534,672,40,L"SAMPLE PRIMARY BUTTON",14,1,C_BG);

 /* Update the value or counter shown; later checks/drawing use the updated state. */
 display_size=previous_size;high_contrast=previous_contrast;

 /* Draw an action button and register its clickable area. The visible text is
  * "RESTORE DEFAULTS". Its action ID is handled later by action().
  */
 button(x+28,y+641,240,44,L"RESTORE DEFAULTS",A_DISPLAY_DEFAULTS,0);

 /* Draw an action button and register its clickable area. The visible text is
  * "CANCEL". Its action ID is handled later by action().
  */
 button(x+394,y+641,146,44,L"CANCEL",A_DISPLAY_CANCEL,0);

 /* Draw an action button and register its clickable area. The visible text is
  * "APPLY". Its action ID is handled later by action().
  */
 button(x+556,y+641,176,44,L"APPLY",A_DISPLAY_APPLY,1);

 if(display_dropdown){                                  /* Choose this branch according to the condition shown below. */
  /* Declare or initialize the local/shared value used by the following operations. */
  int lx=x+44,ly=y+325;

  /* Draw a filled rectangle or rounded panel and release the temporary brush. Draw a panel outline without filling its center. */
  rect(lx,ly,170,9*28,C_PANEL2,6);border(lx,ly,170,9*28,C_GOLD,6);

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(int i=0;i<9;i++){
   /* Format wide text within its buffer limit. */
   wchar_t item[24];swprintf(item,24,L"%d px%ls",14+i,display_draft.text_size==14+i?L"  \x2713":L"");

   /* Choose this branch according to the condition shown below. */
   if(display_draft.text_size==14+i)rect(lx+2,ly+i*28+1,166,27,C_PANEL,3);

   /* Draw wide text with the selected font, bounds, color and DrawText flags. */
   text(lx+12,ly+i*28,145,28,item,14,display_draft.text_size==14+i,C_WHITE,DT_LEFT|DT_VCENTER|DT_SINGLELINE);

   /* Register a logical rectangle and the action ID triggered by a click. */
   add_hit(lx,ly+i*28,170,28,A_DISPLAY_PIXEL_BASE+i);
  }                                                     /* Close the preceding block. */
 }                                                      /* Close the preceding block. */
}                                                       /* End draw_display_modal(). */
#endif                                                  /* End this compile-time branch or include guard. */


/* draw()
 * Draw the screen selected by the current view state. Rendering alone does not establish the correct suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
static void draw(void){
 /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
 int focused_action=keyboard_focus>=0 && keyboard_focus<hit_count?hits[keyboard_focus].action:A_NONE;
 /* Update the value or counter shown; later checks/drawing use the updated state. */
 hit_count=0;
 /* Select one handler from the value shown; the case labels below define the choices. */
 switch(view){
 /* Handle V HOME in this switch branch. */
 case V_HOME:draw_home();break;case V_FOLDER_CLOSED:draw_folder(0);break;

 /* Handle V FOLDER OPEN in this switch branch. */
 case V_FOLDER_OPEN:draw_folder(1);break;case V_MEMO:draw_memo();break;

 /* Handle V CASES in this switch branch. */
 case V_CASES:draw_cases();break;case V_BRIEF:draw_brief();break;case V_STORY:draw_story();break;

 /* Handle V ARCHIVE in this switch branch. */
 case V_ARCHIVE:draw_analysis();break;case V_ANALYSIS:draw_analysis();break;

 /* Handle V SUSPECTS in this switch branch. */
 case V_SUSPECTS:draw_suspects();break;case V_RESPONSE:draw_response();break;

 /* Handle V ACCUSATION in this switch branch. */
 case V_ACCUSATION:draw_accusation();break;case V_REPORT:draw_report();break;
 case V_ENDING:draw_ending();break;                     /* Handle V ENDING in this switch branch. */

 /* Handle V HELP in this switch branch. */
 case V_HELP:draw_help();break;case V_UNAVAILABLE:draw_unavailable();break;
 case V_LINKS:draw_links();break;                       /* Handle V LINKS in this switch branch. */
 }                                                      /* Close the preceding block. */
 if(board_notice[0]){                                   /* Choose this branch according to the condition shown below. */
  /* Check identifiers or bounds before using the selected item. */
  if(view==V_ANALYSIS)body(305,763,1104,29,wide(board_notice),15,C_MINT);

  /* Check identifiers or bounds before using the selected item. */
  else if(view==V_SUSPECTS)body(305,763,1104,29,wide(board_notice),15,C_MINT);

  /* Check identifiers or bounds before using the selected item. */
  else if(view==V_LINKS)body(305,730,1104,40,wide(board_notice),15,C_MINT);
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(active_tool_modal && IsWindow(active_tool_modal)){dim_hint_backdrop();hit_count=0;keyboard_focus=-1;}

 if(hint_open)draw_hint_modal();                        /* Choose this branch according to the condition shown below. */
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_DISPLAY
 if(display_open)draw_display_modal();                  /* Choose this branch according to the condition shown below. */
#endif                                                  /* End this compile-time branch or include guard. */
 if(focused_action!=A_NONE){                            /* Choose this branch according to the condition shown below. */
  /* Update the value or counter shown; later checks/drawing use the updated state. */
  keyboard_focus=-1;

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(int i=0;i<hit_count;i++)if(hits[i].action==focused_action){keyboard_focus=i;break;}
 }                                                      /* Close the preceding block. */

 /* Choose this branch according to the condition shown below. */
 if(hint_open && keyboard_focus<0)keyboard_focus=1;
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_DISPLAY

 /* Choose this branch according to the condition shown below. */
 if(display_open && keyboard_focus<0)keyboard_focus=8;
#endif                                                  /* End this compile-time branch or include guard. */

 /* Choose this branch according to the condition shown below. */
 if(keyboard_focus>=0 && keyboard_focus<hit_count){
  /* Draw a panel outline without filling its center. */
  RECT r=hits[keyboard_focus].bounds;border(r.left+2,r.top+2,r.right-r.left-4,r.bottom-r.top-4,C_GOLD,3);
 }                                                      /* Close the preceding block. */
}                                                       /* End draw(). */

/* viewport()
 * Compute scale and offsets so the logical canvas fits the real client area.
 */
/* Function signature: the types show what enters and what this function returns. */
static void viewport(int w,int h){
 /* Update the value or counter shown; later checks/drawing use the updated state. */
 float sx=(float)w/W,sy=(float)h/H;scale=sx<sy?sx:sy;

 if(scale<0.02f)scale=0.02f;                            /* Choose this branch according to the condition shown below. */

 /* Declare or initialize the local/shared value used by the following operations. */
 offset_x=(w-(int)(W*scale))/2;offset_y=(h-(int)(H*scale))/2;
}                                                       /* End viewport(). */

/* hit_test()
 * Convert a screen click into logical coordinates and find the registered action rectangle.
 */
/* Function signature: the types show what enters and what this function returns. */
static int hit_test(int x,int y){
 /* Declare or initialize the local/shared value used by the following operations. */
 int lx=(int)((x-offset_x)/scale),ly=(int)((y-offset_y)/scale);

 /* Repeat the body for the range shown, keeping its index inside the stated bound. */
 for(int i=hit_count-1;i>=0;i--){RECT *r=&hits[i].bounds;

  /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
  if(lx>=r->left && lx<r->right && ly>=r->top && ly<r->bottom)return i;
 }                                                      /* Close the preceding block. */

 /* Return this function's error/Pending code; interpret it using its own return contract. */
 return -1;
}                                                       /* End hit_test(). */

/* paint()
 * Draw the scene to a back buffer, compose the scaled frame and present it without the old erase flash.
 */
/* Function signature: the types show what enters and what this function returns. */
static void paint(HWND window){
 /* Begin handling the invalid paint region. Read the client drawing area. */
 PAINTSTRUCT ps;HDC front=BeginPaint(window,&ps);RECT client;GetClientRect(window,&client);

 /* Declare or initialize the local/shared value used by the following operations. */
 int width=client.right-client.left,height=client.bottom-client.top;

 /* Check identifiers or bounds before using the selected item. This line also takes the shown early return. */
 if(width<=0 || height<=0){EndPaint(window,&ps);return;}

 /* Compute scale and offsets so the logical canvas fits the real client area. */
 viewport(width,height);
 HDC back=CreateCompatibleDC(front);                    /* Create an off-screen drawing context. */

 /* Create a bitmap compatible with the target context. */
 HBITMAP bitmap=back?CreateCompatibleBitmap(front,width,height):NULL;

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!back || !bitmap){if(bitmap)DeleteObject(bitmap);if(back)DeleteDC(back);EndPaint(window,&ps);return;}

 /* Select a drawing object and keep/restore the previous one. */
 HGDIOBJ previous=SelectObject(back,bitmap);

 /* Choose this branch according to the condition shown below. */
 if(!previous || previous==HGDI_ERROR){
  /* Release a GDI resource owned by this code. Delete the off-screen drawing context. */
  DeleteObject(bitmap);DeleteDC(back);EndPaint(window,&ps);return;
 }                                                      /* Close the preceding block. */
 /* Fill the off-screen client, including its letterbox margins. The visible
    window must keep the old frame until the complete next frame is ready. */
 /* Create a solid-color brush. Map theme colors to the applied contrast palette. */
 HBRUSH bg=CreateSolidBrush(color_for(C_BG));

 /* Paint the rectangle background. Release a GDI resource owned by this code. */
 FillRect(back,&client,bg);DeleteObject(bg);

 /* Call SaveDC with the arguments shown; follow the declaration for its return contract. */
 int saved_dc=SaveDC(back);

 if(saved_dc){                                          /* Choose this branch according to the condition shown below. */
  /* Declare or initialize the local/shared value used by the following operations. */
  int pixel_width=(int)(W*scale),pixel_height=(int)(H*scale);

  /* Check identifiers or bounds before using the selected item. */
  if(pixel_width<1)pixel_width=1;
  if(pixel_height<1)pixel_height=1;                     /* Choose this branch according to the condition shown below. */
  /* Render text and shapes at window resolution rather than stretching a
     fixed-size raster. Mouse hit testing uses the same scale and offsets. */
  /* Call SetMapMode with the arguments shown; follow the declaration for its return contract. */
  SetMapMode(back,MM_ANISOTROPIC);

  /* Call SetWindowExtEx with the arguments shown; follow the declaration for its return contract. */
  SetWindowExtEx(back,W,H,NULL);

  /* Call SetViewportExtEx with the arguments shown; follow the declaration for its return contract. */
  SetViewportExtEx(back,pixel_width,pixel_height,NULL);

  /* Call SetViewportOrgEx with the arguments shown; follow the declaration for its return contract. */
  SetViewportOrgEx(back,offset_x,offset_y,NULL);

  /* Draw the screen selected by the current view state. Rendering alone does not establish the correct suspect. */
  dc=back;draw();

  /* Call RestoreDC with the arguments shown; follow the declaration for its return contract. */
  RestoreDC(back,saved_dc);
  /* One visible update, with no separate clear or intermediate blank page. */
  BitBlt(front,0,0,width,height,back,0,0,SRCCOPY);      /* Copy pixels between drawing surfaces. */
 }                                                      /* Close the preceding block. */

 /* Select a drawing object and keep/restore the previous one. Release a GDI resource owned by this code. */
 SelectObject(back,previous);DeleteObject(bitmap);DeleteDC(back);EndPaint(window,&ps);
}                                                       /* End paint(). */

/* escape_back()
 * Route Escape to the relevant modal, editing origin or previous screen.
 */
/* Function signature: the types show what enters and what this function returns. */
static void escape_back(void){
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_DISPLAY
 if(display_open){                                      /* Choose this branch according to the condition shown below. */
  /* Choose this branch according to the condition shown below. */
  if(display_dropdown){display_dropdown=0;refresh();}

  /* Use the alternate path when the preceding condition was not selected. */
  else action(A_DISPLAY_CANCEL);

  /* Return the computed value/object to the caller; no later line in this function runs on this path. */
  return;
 }                                                      /* Close the preceding block. */
#endif                                                  /* End this compile-time branch or include guard. */

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(hint_open){action(A_HINT_CLOSE);return;}

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(editing_from_findings && view==V_ANALYSIS){action(A_WIZARD_BACK);return;}

 /* Select one handler from the value shown; the case labels below define the choices. */
 switch(view){
 case V_HOME:DestroyWindow(hwnd);break;                 /* Handle V HOME in this switch branch. */

 /* Handle V FOLDER CLOSED in this switch branch. */
 case V_FOLDER_CLOSED:case V_HELP:change_view(V_HOME);break;

 /* Handle V FOLDER OPEN in this switch branch. */
 case V_FOLDER_OPEN:case V_MEMO:change_view(V_FOLDER_CLOSED);break;
 case V_CASES:change_view(V_MEMO);break;                /* Handle V CASES in this switch branch. */

 /* Handle V UNAVAILABLE in this switch branch. */
 case V_UNAVAILABLE:case V_BRIEF:change_view(V_CASES);break;
 case V_STORY:change_view(V_BRIEF);break;               /* Handle V STORY in this switch branch. */
 case V_REPORT:change_view(V_ENDING);break;             /* Handle V REPORT in this switch branch. */
 case V_ENDING:                                         /* Handle V ENDING in this switch branch. */

  /* Choose this branch according to the condition shown below. */
  if(accepted_ending() && !ending_is_closed()){
   /* Choose this branch according to the condition shown below. */
   if(ending_step)action(A_ENDING_BACK);

   /* Use the alternate path when the preceding condition was not selected. */
   else change_view(V_REPORT);

  /* Change the screen while applying its navigation and selection-preservation
   * rules. Return the selected suspect only when a strong accepted report exists.
   */
  }else change_view(closed_subject()?V_CASES:V_ACCUSATION);
  break;                                                /* Leave this switch/loop so execution continues after it. */
 case V_RESPONSE:change_view(V_SUSPECTS);break;         /* Handle V RESPONSE in this switch branch. */
 default:change_view(V_BRIEF);break;                    /* Handle values not matched by a named switch case. */
 }                                                      /* Close the preceding block. */
}                                                       /* End escape_back(). */

/* wndproc()
 * Handle Windows messages for the main game: input, paint, timers, sizing and shutdown.
 */
/* Function signature: the types show what enters and what this function returns. */
static LRESULT CALLBACK wndproc(HWND window,UINT msg,WPARAM wp,LPARAM lp){
 /* Select one handler from the value shown; the case labels below define the choices. */
 switch(msg){
 /* Track a modal tool so the shell can dim/block its own actions. */
 case TLE_TOOL_MODAL_BEGIN:

  /* Sync the floating Search to the current investigation and request a non-erasing repaint. Paint the invalid region now. */
  active_tool_modal=(HWND)wp;keyboard_focus=-1;refresh();UpdateWindow(window);return 0;
 case TLE_TOOL_MODAL_END:                               /* Release the shell modal-tool marker when that tool closes. */

  /* Check the required handle/pointer/state before taking this branch. */
  if(active_tool_modal==(HWND)wp){active_tool_modal=NULL;keyboard_focus=-1;refresh();}

  /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
  return 0;
 case WM_CREATE:hwnd=window;                            /* Create this window state and its child controls. */
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_TIMER
  SetTimer(window,INVESTIGATION_TICK,1000,NULL);        /* Start a Windows timer that posts WM_TIMER. */
#endif                                                  /* End this compile-time branch or include guard. */

  /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
  return 0;

 /* Recompute layout/scaling after the client size changes. */
 case WM_SIZE:{RECT r;GetClientRect(window,&r);viewport(r.right,r.bottom);refresh();return 0;}

 /* Set the supported minimum main-window size. */
 case WM_GETMINMAXINFO:{MINMAXINFO *limits=(MINMAXINFO *)lp;limits->ptMinTrackSize.x=1000;limits->ptMinTrackSize.y=650;return 0;}

 /* Refresh the title-bar/theme treatment after a Windows theme change. */
 case WM_THEMECHANGED:style_title_bar(window);refresh();break;
 /* Handle background repaint so old text/pixels do not remain. */
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:paint(window);return 0;                  /* Draw the invalid region using the current state. */
 case WM_TIMER:                                         /* Update timer-driven animation or elapsed-time display. */
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_TIMER
  if(wp==INVESTIGATION_TICK){                           /* Choose this branch according to the condition shown below. */
   /* Declare or initialize the local/shared value used by the following operations. */
   TleFeatureContext context={hwnd,&game,session_id,started_ms,apply_display};

   /* Choose the correct clock behavior for pause/finish state. */
   if(tle_timer_snapshot(&context,NULL,NULL) && content() && started_ms && !tle_timer_finished(&context))refresh();

   /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
   return 0;
  }                                                     /* Close the preceding block. */
#endif                                                  /* End this compile-time branch or include guard. */

  /* Choose this branch according to the condition shown below. */
  if(wp==FOLDER_TIMER){folder_progress+=9;if(folder_progress>=100){folder_progress=100;KillTimer(window,FOLDER_TIMER);}refresh();}

  /* Choose this branch according to the condition shown below. */
  else if(wp==STAMP_TIMER){stamp_progress+=10;if(stamp_progress>=100){stamp_progress=100;KillTimer(window,STAMP_TIMER);}refresh();}

  /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
  return 0;

 /* Update hover hit/cursor information. */
 case WM_MOUSEMOVE:{int h=hit_test(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));hot=h;

  /* Choose the cursor for the current hit area. Load a standard cursor. */
  SetCursor(LoadCursorW(NULL,h>=0?IDC_HAND:IDC_ARROW));return 0;}

 /* Resolve the released click to a registered action. */
 case WM_LBUTTONUP:{int h=hit_test(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));

  if(h>=0){action(hits[h].action);}                     /* Choose this branch according to the condition shown below. */

  /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
  return 0;}

 case WM_MOUSEWHEEL:                                    /* Move through the scrollable report content. */

  /* Choose this branch according to the condition shown below. */
  if(view==V_REPORT){action(GET_WHEEL_DELTA_WPARAM(wp)>0?A_RUP:A_RDOWN);}

  /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
  return 0;
 case WM_KEYDOWN:                                       /* Route the pressed key according to the active window/view. */
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_DISPLAY

  /* Choose this branch according to the condition shown below. */
  if(display_open && display_dropdown){
   if(wp==VK_UP || wp==VK_DOWN){                        /* Choose this branch according to the condition shown below. */
    /* Sync the floating Search to the current investigation and request a non- erasing repaint. */
    tle_display_cycle_asm(&display_draft,wp==VK_UP?-1:1);refresh();return 0;
   }                                                    /* Close the preceding block. */

   /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
   if(wp==VK_RETURN || wp==VK_SPACE){display_dropdown=0;refresh();return 0;}

   /* Handle Tab navigation rather than typing a tab into the wrong control. */
   if(wp==VK_TAB)display_dropdown=0;
  }                                                     /* Close the preceding block. */
#endif                                                  /* End this compile-time branch or include guard. */
  /* Handle Escape in the window or screen that owns this message. */
  if(wp==VK_ESCAPE)escape_back();

  /* Handle Tab navigation rather than typing a tab into the wrong control. */
  else if(wp==VK_TAB && hit_count){
   int backwards=(GetKeyState(VK_SHIFT)&0x8000)!=0;     /* Read the current state of the modifier key. */

   /* Sync the floating Search to the current investigation and request a non-erasing repaint. */
   keyboard_focus=backwards?(keyboard_focus<=0?hit_count-1:keyboard_focus-1):(keyboard_focus+1)%hit_count;refresh();

  /* Dispatch action IDs into navigation, interview, finding, tool, report and ending behavior. */
  }else if((wp==VK_RETURN || wp==VK_SPACE) && keyboard_focus>=0 && keyboard_focus<hit_count)action(hits[keyboard_focus].action);

  /* Choose this branch according to the condition shown below. */
  else if(view==V_REPORT && (wp==VK_NEXT || wp==VK_DOWN))action(A_RDOWN);

  /* Choose this branch according to the condition shown below. */
  else if(view==V_REPORT && (wp==VK_PRIOR || wp==VK_UP))action(A_RUP);

  /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
  return 0;
 /* Release application resources or clear the closing window state. */
 case WM_DESTROY:

  /* Check the required handle/pointer/state before taking this branch. */
  if(game_small_icon){DestroyIcon(game_small_icon);game_small_icon=NULL;}

  /* Check the required handle/pointer/state before taking this branch. */
  if(game_large_icon){DestroyIcon(game_large_icon);game_large_icon=NULL;}

  /* Stop a Windows timer. */
  KillTimer(window,FOLDER_TIMER);KillTimer(window,STAMP_TIMER);KillTimer(window,INVESTIGATION_TICK);

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(int i=0;i<PORTRAIT_SLOT_COUNT;i++)if(portrait_cache[i])DeleteObject(portrait_cache[i]);

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(int i=0;i<EVIDENCE_ASSET_COUNT;i++)if(evidence_asset_cache[i])DeleteObject(evidence_asset_cache[i]);

  /* Repeat the body for the range shown, keeping its index inside the stated bound. */
  for(int a=0;a<2;a++)for(int b=0;b<2;b++)for(int i=0;i<101;i++)if(fonts[a][b][i])DeleteObject(fonts[a][b][i]);
  PostQuitMessage(0);return 0;                          /* Make the main message loop receive WM_QUIT. */
 }                                                      /* Close the preceding block. */

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return DefWindowProcW(window,msg,wp,lp);
}                                                       /* End wndproc(). */

/* WinMain()
 * Initialize the game and native window, then route Search/Notebook keys before normal message dispatch.
 */
/* Function signature: the types show what enters and what this function returns. */
int WINAPI WinMain(HINSTANCE inst,HINSTANCE prev,LPSTR cmd,int show){
 /* Enable system-DPI awareness before creating the game window. Initialize a game
  * when the pointer is valid; start with no active investigation.
  */
 (void)prev;(void)cmd;SetProcessDPIAware();tle_game_init(&game);

 /* Update the value or counter shown; later checks/drawing use the updated state. */
 WNDCLASSEXW wc={0};wc.cbSize=sizeof(wc);wc.hInstance=inst;

 /* Update this named field in the current structure; the right-hand side supplies the new value. */
 wc.lpszClassName=L"TLE_GAME_FIGMA";wc.lpfnWndProc=wndproc;

 /* Load a standard cursor. Load a Windows icon. */
 wc.hCursor=LoadCursorW(NULL,IDC_ARROW);wc.hIcon=LoadIconW(NULL,IDI_APPLICATION);

 /* Update this named field in the current structure; the right-hand side supplies the new value. */
 wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!RegisterClassExW(&wc))return 1;

 /* Create a native window/control using the Unicode API. Supply the next part
  * of the surrounding declaration, call or data entry.
  */
 HWND window=CreateWindowExW(0,wc.lpszClassName,L"The Last Entry",WS_OVERLAPPEDWINDOW,
  CW_USEDEFAULT,CW_USEDEFAULT,1320,852,NULL,NULL,inst,NULL);

 /* Choose this branch according to the condition shown below. This line also takes the shown early return. */
 if(!window)return 2;

 /* Ask supported Windows APIs to use a dark title-bar treatment. Set the small and
  * large icons used by the Windows title bar/task switcher.
  */
 style_title_bar(window);set_game_icons(window);

 /* Show or restore the selected window. Paint the invalid region now. */
 ShowWindow(window,show);UpdateWindow(window);

 /* Declare or initialize the local/shared value used by the following operations. */
 MSG msg;int received;

 /* Run the message loop while GetMessage returns positive; zero is quit and negative is an error. */
 while((received=GetMessageW(&msg,NULL,0,0))>0){
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_SEARCH

  /* Choose this branch according to the condition shown below. */
  if(tle_search_message(&msg))continue;
#endif                                                  /* End this compile-time branch or include guard. */
/* Choose this compile-time branch; it is not a player decision. */
#if TLE_FEATURE_NOTEBOOK

  /* Choose this branch according to the condition shown below. */
  if(tle_notebook_message(&msg))continue;
#endif                                                  /* End this compile-time branch or include guard. */

  /* Translate a key message into character messages when needed. Deliver the message to its window procedure. */
  TranslateMessage(&msg);DispatchMessageW(&msg);
 }                                                      /* Close the preceding block. */

 /* Return the computed value/object to the caller; no later line in this function runs on this path. */
 return received<0?1:(int)msg.wParam;
}                                                       /* End WinMain(). */
