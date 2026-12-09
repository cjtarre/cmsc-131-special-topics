/* The Last Entry: Figma-style Win32/GDI shell connected to the production game.
   Reuses the earlier GUI prototype's layout; case data and outcomes come from core. */
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <wchar.h>
#include <wctype.h>
#include <stdio.h>
#include <stdlib.h>
#include "game.h"
#include "report.h"
#include "tle_features.h"
#define W 1440
#define H 900
#define MAX_HITS 180
#define FOLDER_TIMER 1
#define STAMP_TIMER 2
#define INVESTIGATION_TICK 3

typedef struct { RECT bounds; int action; } Hit;
static Hit hits[MAX_HITS];
static int hit_count,hot=-1,keyboard_focus=-1;
static HDC dc;
static HWND hwnd;
static HFONT fonts[2][2][101];
static float scale=1.0f;
static int offset_x,offset_y,folder_progress=100;
static TleGame game;
static uint64_t session_id,started_ms;
static int display_size=18;
static const COLORREF C_BG=RGB(17,23,25), C_TOP=RGB(21,29,31);
static const COLORREF C_SIDE=RGB(23,32,35), C_PANEL=RGB(30,41,44);
static const COLORREF C_PANEL2=RGB(36,48,52), C_EDGE=RGB(53,68,70);
static const COLORREF C_GOLD=RGB(211,178,124);
static const COLORREF C_WHITE=RGB(243,239,231), C_MUTED=RGB(163,177,176);
static const COLORREF C_MINT=RGB(147,203,181);
static const COLORREF C_PAPER=RGB(236,228,212), C_INK=RGB(40,43,42);
static const COLORREF C_FOLDER=RGB(142,111,68), C_FOLDER_LIGHT=RGB(169,134,83);
static int high_contrast;
static HICON game_small_icon,game_large_icon;
static int hint_open;
#if TLE_FEATURE_DISPLAY
static int display_open,display_dropdown;
static TleDisplayDraft display_draft;
#endif
/* Cache by case and person, not just person ID. ID 0 is a UI-only victim slot. */
#define PORTRAIT_CASE_COUNT 3
#define PORTRAIT_PERSON_COUNT 4
#define PORTRAIT_SLOT_COUNT (PORTRAIT_CASE_COUNT * PORTRAIT_PERSON_COUNT)
static HBITMAP portrait_cache[PORTRAIT_SLOT_COUNT];
static int portrait_attempted[PORTRAIT_SLOT_COUNT];
/* Evidence images are optional presentation assets, never evaluation inputs. */
#define EVIDENCE_ASSET_COUNT 21
static HBITMAP evidence_asset_cache[EVIDENCE_ASSET_COUNT];
static int evidence_asset_attempted[EVIDENCE_ASSET_COUNT];
static int evidence_text_mode;

enum View { V_HOME,V_FOLDER_CLOSED,V_FOLDER_OPEN,V_MEMO,V_CASES,V_BRIEF,
 V_ARCHIVE,V_ANALYSIS,V_SUSPECTS,V_RESPONSE,V_ACCUSATION,V_REPORT,V_HELP,V_UNAVAILABLE,V_LINKS,V_ENDING,V_STORY };
static enum View view=V_HOME;
static int evidence,claim,interpretation=TLE_CONTRADICTS,suspect;
static size_t evidence_page,claim_page,link_page;
enum LinkStep { LINK_EVIDENCE,LINK_COMPARE,LINK_SAVED };
static enum LinkStep link_step=LINK_EVIDENCE;
static int evidence_chosen,statement_chosen,interpretation_chosen;
static TleLink last_saved_link;
static int last_saved_valid;
static int editing_from_findings;
static int selected[TLE_MAX_LINKS];
static int report_scroll,report_max;
static int32_t dialogue_person_id;
static const TleDialogue *active_dialogue;
static int dialogue_is_reveal;
static int intro_review_needed;
static uint64_t answered_questions;
static int active_question=-1;
static size_t interview_page;
/* Story-preview selection is independent of production findings. */
static size_t story_person;
static int story_question=-1;
static unsigned completed_cases;
static int stamp_progress=100;
static size_t ending_step;
static char board_notice[240];
enum Action {
 A_NONE=0,A_START,A_MENU,A_FOLDER_OPEN,A_FOLDER_CLOSE,A_READ_MEMO,A_CASES,A_BRIEF,
 A_INVESTIGATE,A_ANALYSIS,A_SUSPECTS,A_RESPONSE,A_ACCUSATION,A_REPORT,A_HELP,A_HINT,
 A_UNAVAILABLE,A_OPEN_REPORT,A_WIZARD_NEXT,A_WIZARD_BACK,A_NEW_LINK,A_ANALYZE_RECORD,A_EDIT_LINK,A_SAVE_LINK,A_ASK,A_MANAGE,A_REMOVE,A_EXPORT,A_EPREV,A_ENEXT,
 A_CPREV,A_CNEXT,A_LPREV,A_LNEXT,A_RUP,A_RDOWN,A_SEARCH,A_NOTEBOOK,A_DISPLAY,A_TIMER,
 A_DISPLAY_X,A_DISPLAY_CANCEL,A_DISPLAY_APPLY,A_DISPLAY_DEFAULTS,A_DISPLAY_CONTRAST,A_DISPLAY_SIZE,A_DISPLAY_SMALL,A_DISPLAY_NORMAL,A_DISPLAY_LARGE,A_HINT_X,A_HINT_CLOSE,A_TIMER_PAUSE,A_ENDING,A_RETRY,A_COMPARE_ACCOUNT,A_REVISE_SAVED,A_MEET_OTHERS,A_QPREV,A_QNEXT,A_EVIDENCE_VIEW,A_ENDING_NEXT,A_ENDING_BACK,A_ENDING_REPLAY,
 A_EVIDENCE_BASE=1000,A_CLAIM_BASE=2000,A_INTERPRET_BASE=3000,
 A_SUSPECT_BASE=4000,A_LINK_BASE=5000,A_CASE_BASE=6000,A_QUESTION_BASE=7000,A_TOPIC_BASE=8000,
 A_DISPLAY_PIXEL_BASE=10000,A_STORY_PERSON_BASE=9000,A_STORY_QUESTION_BASE=9100
};
static const wchar_t *interp_names[]={L"SUPPORTS",L"CONTRADICTS",L"INSUFFICIENT"};
static void refresh(void);
static void apply_display(int size,int contrast);
static void change_view(enum View next);
static void action(int a);
static int32_t followup_person_id(void);
static int wizard_next(void);
static void wizard_reset(void);
static int wizard_save(void);
static const wchar_t *wide(const char *text) {
 static wchar_t slots[16][4096];static unsigned slot;
 wchar_t *out=slots[(slot++)%16];
 if(!text){out[0]=0;return out;}
 if(!MultiByteToWideChar(CP_UTF8,0,text,-1,out,4096)){
  MultiByteToWideChar(CP_UTF8,0,text,4000,out,4000);out[4000]=0;
 }
 return out;
}
static const TleCaseContent *content(void){return game.active_case?game.active_case->content:NULL;}
static const TleCaseStory *story_preview(void){
 return game.active_case && !content()?game.active_case->story:NULL;
}
static const TleSuspect *story_suspect(void){
 const TleCaseStory *s=story_preview();
 return s && story_person<s->suspect_count?&s->suspects[story_person]:NULL;
}
static const TleDialogue *story_answer(void){
 const TleCaseStory *s=story_preview();const TleSuspect *p=story_suspect();
 if(!s || !p || story_question<0 || (size_t)story_question>=s->interview_count)return NULL;
 const TleDialogue *q=&s->interviews[story_question];
 return q->suspect_id==p->id?q:NULL;
}
static int question_available(size_t i){
 const TleCaseContent *c=content();
 return c && i<c->question_count && (!c->questions[i].reveal_only || game.reveal_unlocked);
}
static int question_answered(size_t i){
 return question_available(i) && ((answered_questions & (UINT64_C(1)<<i)) || content()->questions[i].recorded_on_reveal);
}
static int claim_discovered(int32_t id){
 const TleCaseContent *c=content();
 if(!tle_case_claim(game.active_case,id,game.reveal_unlocked))return 0;
 for(size_t i=0;i<c->question_count;i++)if(c->questions[i].claim_id==id)return question_answered(i);
 return 1; /* cases without interactive question data retain their normal flow */
}
static int topic_available(size_t i){
 const TleCaseContent *c=content();
 if(!c || i>=c->link_dialogue_count || !game.reveal_unlocked)return 0;
 for(size_t j=0;j<game.link_count;j++)
  if(game.links[j].claim_id==c->link_dialogues[i].link.claim_id &&
     game.links[j].evidence_id==c->link_dialogues[i].link.evidence_id)return 1;
 return 0;
}
typedef struct {
 const char *text;
 int action;
 int asked;
 int active;
} InterviewChoice;
static size_t interview_choices(const TleSuspect *p, size_t start, InterviewChoice *out, size_t capacity){
 const TleCaseContent *c=content();size_t total=0,used=0;
 if(!c || !p)return 0;
 for(size_t i=0;i<c->question_count;i++)if(question_available(i) && c->questions[i].dialogue.suspect_id==p->id){
  if(total>=start && used<capacity){out[used++]=(InterviewChoice){c->questions[i].dialogue.question,A_QUESTION_BASE+(int)i,question_answered(i),active_question==(int)i};}
  total++;
 }
 for(size_t i=0;i<c->link_dialogue_count;i++)if(topic_available(i) && c->link_dialogues[i].dialogue.suspect_id==p->id){
  if(total>=start && used<capacity){out[used++]=(InterviewChoice){c->link_dialogues[i].dialogue.question,A_TOPIC_BASE+(int)i,0,0};}
  total++;
 }
 return total;
}
static size_t evidence_count(void){
 const TleCaseContent *c=content();size_t n=0;
 if(c)for(size_t i=0;i<c->evidence_count;i++)
  if(tle_case_evidence(game.active_case,c->evidence[i].record.id,game.reveal_unlocked))n++;
 return n;
}
static size_t claim_count(void){
 const TleCaseContent *c=content();size_t n=0;
 if(c)for(size_t i=0;i<c->claim_count;i++)
  if(claim_discovered(c->claims[i].record.id))n++;
 return n;
}
static const TleEvidenceCard *evidence_at(size_t index){
 const TleCaseContent *c=content();size_t n=0;
 if(c)for(size_t i=0;i<c->evidence_count;i++){
  const TleEvidenceCard *e=tle_case_evidence(game.active_case,c->evidence[i].record.id,game.reveal_unlocked);
  if(e && n++==index)return e;
 }
 return NULL;
}
static const TleClaimCard *claim_at(size_t index){
 const TleCaseContent *c=content();size_t n=0;
 if(c)for(size_t i=0;i<c->claim_count;i++){
  const TleClaimCard *c1=tle_case_claim(game.active_case,c->claims[i].record.id,game.reveal_unlocked);
  if(c1 && claim_discovered(c1->record.id) && n++==index)return c1;
 }
 return NULL;
}
static const TleSuspect *person(void){
 const TleCaseContent *c=content();
 return c && suspect>=0 && (size_t)suspect<c->suspect_count?&c->suspects[suspect]:NULL;
}
static int intro_active(void){
 const TleCaseContent *c=content();return c && c->guide && !game.reveal_unlocked;
}
static int32_t claim_speaker(const TleClaimCard *claim_card){
 const TleCaseContent *c=content();
 if(c && claim_card->record.kind==TLE_IDENTITY)
  for(size_t i=0;i<c->link_dialogue_count;i++)
   if(c->link_dialogues[i].link.claim_id==claim_card->record.id)
    return c->link_dialogues[i].dialogue.suspect_id;
 return claim_card->record.person_id;
}
/* Readiness measures exploration, not the answer key or link correctness. */
static int can_accuse(void){
 const TleCaseContent *c=content();
 if(!c || intro_active() || game.link_count<TLE_MIN_ARGUMENT_LINKS)return 0;
 if(!c->guide)return 1;
 size_t covered=0,records=0;
 int32_t seen_evidence[TLE_MAX_LINKS];
 for(size_t i=0;i<c->suspect_count;i++){
  for(size_t j=0;j<game.link_count;j++){
   const TleClaimCard *cl=tle_case_claim(game.active_case,game.links[j].claim_id,game.reveal_unlocked);
   if(cl && cl->reveal_only && (game.active_case!=&tle_after_hours || cl->record.kind!=TLE_IDENTITY) && claim_speaker(cl)==c->suspects[i].id){covered++;break;}
  }
 }
 for(size_t i=0;i<game.link_count;i++){
  const TleClaimCard *cl=tle_case_claim(game.active_case,game.links[i].claim_id,game.reveal_unlocked);
  const TleEvidenceCard *ev=tle_case_evidence(game.active_case,game.links[i].evidence_id,game.reveal_unlocked);
  if(!cl || !cl->reveal_only || (game.active_case==&tle_after_hours && cl->record.kind==TLE_IDENTITY) || !ev || !ev->reveal_only)continue;
  size_t j=0;while(j<records && seen_evidence[j]!=ev->record.id)j++;
  if(j==records)seen_evidence[records++]=ev->record.id;
 }
 return covered==c->suspect_count && records>=c->suspect_count;
}
static const char *accusation_readiness_hint(void){
 if(intro_active())return "Follow the first lead before preparing an accusation.";
 if(game.active_case==&tle_after_hours)return "Test each suspect's later account of that evening. Use at least three different records from the expanded file.";
 if(content() && content()->guide)return "Test each suspect's later account with distinct records from the expanded file.";
 return "Create at least two evidence links before preparing an accusation.";
}
static const wchar_t *outcome_heading(TleOutcome outcome){
 return outcome==TLE_CORRECT_STRONG?L"Case Closed":L"The Case Remains Open";
}
static const wchar_t *open_case_guidance(void){
 return L"The submitted findings are not sufficient to close this case.\n\nBefore resubmitting, consider:\n- Where was each suspect during the incident?\n- Which statements do the records support or contradict?\n- Does your argument account for other suspects?\n\nYour saved links are still available.";
}
static int32_t first_suspect_id(void){
 const TleCaseContent *c=content();
 const TleClaimCard *first=c && c->guide?tle_case_claim(game.active_case,c->guide->first_claim_id,0):NULL;
 return first?claim_speaker(first):0;
}
static const wchar_t *first_interview_title(void){
 static wchar_t title_text[128];
 const TleSuspect *p=tle_case_suspect(game.active_case,first_suspect_id());
 wchar_t name[80];wcsncpy(name,p?wide(p->name):L"the suspect",79);name[79]=0;
 if(p){wchar_t *space=wcschr(name,L' ');if(space)*space=0;}
 swprintf(title_text,128,L"Interview %ls",name);
 return title_text;
}
static const wchar_t *first_record_action(void){
 return game.active_case==&tle_after_hours?L"EXAMINE ENTRY LOG":L"EXAMINE FIRST RECORD";
}
static int first_account_collected(void){
 const TleCaseContent *c=content();
 return !c || !c->guide || claim_discovered(c->guide->first_claim_id);
}
/* The introductory interview is a tutorial: context questions count even
   when they do not add a formal statement to the Evidence Board. */
static int next_unasked_question(const TleSuspect *p){
 const TleCaseContent *c=content();
 if(c && p)for(size_t i=0;i<c->question_count;i++)
  if(question_available(i) && c->questions[i].dialogue.suspect_id==p->id && !question_answered(i))return (int)i;
 return -1;
}
static size_t interview_progress(const TleSuspect *p,size_t *total){
 const TleCaseContent *c=content();size_t answered=0;*total=0;
 if(c && p)for(size_t i=0;i<c->question_count;i++)
  if(question_available(i) && c->questions[i].dialogue.suspect_id==p->id){
   (*total)++;if(question_answered(i))answered++;
  }
 return answered;
}
static int initial_interview_complete(void){
 if(!first_account_collected())return 0;
 if(!intro_active())return 1;
 const TleSuspect *first=tle_case_suspect(game.active_case,first_suspect_id());
 return next_unasked_question(first)<0;
}
static int32_t next_unheard_suspect(void){
 const TleCaseContent *c=content();
 if(!c || !c->question_count)return 0;
 for(size_t i=0;i<c->suspect_count;i++){
  int collected=0;
  for(size_t j=0;j<c->claim_count;j++)
   if(c->claims[j].reveal_only && c->claims[j].record.kind!=TLE_IDENTITY && claim_speaker(&c->claims[j])==c->suspects[i].id && claim_discovered(c->claims[j].record.id))collected=1;
  if(!collected)return c->suspects[i].id;
 }
 return 0;
}
static void notice(const char *message){
 snprintf(board_notice,sizeof(board_notice),"%s",message?message:"");refresh();
}
static const wchar_t *current_objective(void){
 const TleCaseContent *c=content();
 if(!c || !c->guide)return L"Examine accounts and compare them with the records.";
 if(game.active_case!=&tle_after_hours && intro_active()){
  if(!initial_interview_complete())return L"Finish the initial interview.";
  if(intro_review_needed)return L"Recheck the first record and your interpretation.";
  if(link_step==LINK_SAVED && last_saved_valid)return L"Ask the suspect about your finding.";
  return wide(c->guide->first_objective);
 }
 if(intro_active()){
  if(!initial_interview_complete())return L"Finish both of Alex's initial questions.";
  if(intro_review_needed)return L"Recheck the time in the entry log.";
  if(link_step==LINK_SAVED && last_saved_valid)return L"Ask Alex about your finding.";
  return L"Compare Alex's account with the entry log.";
 }
 if(game.report_ready && game.report.outcome==TLE_CORRECT_STRONG)return L"Your investigation is complete.";
 if(can_accuse())return L"Review your findings. Prepare your accusation when ready.";
 if(game.active_case!=&tle_after_hours)return wide(c->guide->next_objective);
 if(view==V_SUSPECTS && next_unasked_question(person())>=0)return L"Finish the current interview, or compare an account.";
 if(next_unheard_suspect())return L"Ask each suspect where they were that evening.";
 return L"Check each suspect's later account with different records.";
}
static const wchar_t *act_name(void){
 if(intro_active())return L"ACT I / FIRST DISCREPANCY";
 if(can_accuse())return L"ACT III / THE LAST ENTRY";
 return L"ACT II / BEHIND THE STATEMENTS";
}
static const wchar_t *hint_message(void){
 if(view==V_SUSPECTS){
  if(intro_active())return game.active_case==&tle_after_hours?
   L"Ask both initial questions. The first gives you a statement; the second gives you context. Then examine the entry log, save a comparison and ask Alex about the finding.":
   L"Finish the initial questions. Examine the first record, save a comparison, then ask the suspect about your finding.";
  return L"Finish the regular questions to understand the account. Compare collected statements with records. Follow-up questions concern findings you have saved.";
 }
 if(view==V_ANALYSIS){
  if(link_step==LINK_EVIDENCE)return L"Choose one record and read it first. When you are ready, compare it with one collected statement.";
  if(link_step==LINK_COMPARE)return L"Supports means the record agrees with the statement.\n\nContradicts means the record conflicts with the statement.\n\nInconclusive means the record does not give enough information either way.";
  return intro_active()?L"Question the suspect about this finding before moving on.":L"Use the finding to question a suspect, or save it and continue building your argument.";
 }
 if(view==V_ACCUSATION)return wide(accusation_readiness_hint());
 return current_objective();
}
static const wchar_t *case_heading(void){
 static wchar_t text[160];
 if(game.active_case)swprintf(text,160,L"CASE %03d / %ls",game.active_case->id,wide(game.active_case->title));
 else wcscpy(text,L"CAMPUS INVESTIGATION DESK");
 return text;
}
/* ------------ Win32/GDI drawing primitives ------------ */
static COLORREF color_for(COLORREF c){
 if(!high_contrast)return c;
 if(c==C_INK || c==C_BG)return RGB(0,0,0);
 if(c==C_SIDE || c==C_TOP)return RGB(18,18,18);
 if(c==C_PANEL)return RGB(32,32,32);
 if(c==C_PANEL2)return RGB(48,48,48);
 if(c==C_GOLD)return RGB(255,230,0);
 if(c==C_EDGE || c==C_PAPER || c==C_WHITE || c==C_MUTED || c==C_MINT)return RGB(255,255,255);
 return RGB(0,0,0);
}
static void rect(int x,int y,int w,int h,COLORREF color,int rad) {
  color=color_for(color);
  HBRUSH brush=CreateSolidBrush(color);
  HPEN pen=CreatePen(PS_SOLID,1,color);
  HGDIOBJ ob=SelectObject(dc,brush),op=SelectObject(dc,pen);
  if(rad>0) RoundRect(dc,x,y,x+w,y+h,rad,rad);
  else Rectangle(dc,x,y,x+w,y+h);
  SelectObject(dc,ob); SelectObject(dc,op);
  DeleteObject(brush);DeleteObject(pen);
}
/* Layered soft shadows: no image files, alpha library or extra linker flags. */
static void shadow(int x,int y,int w,int h,int rad,int depth){
 if(high_contrast)return;
 rect(x-2,y+depth-1,w+8,h+7,RGB(15,20,22),rad+5);
 rect(x,y+depth,w+5,h+4,RGB(12,17,19),rad+3);
 rect(x+2,y+depth,w+1,h+1,RGB(9,13,15),rad+1);
}
static void border(int x,int y,int w,int h,COLORREF color,int rad) {
  color=high_contrast?color_for(color==C_GOLD?C_GOLD:C_WHITE):color;
  HPEN pen=CreatePen(PS_SOLID,1,color);
  HGDIOBJ op=SelectObject(dc,pen),ob=SelectObject(dc,GetStockObject(NULL_BRUSH));
  if(rad>0) RoundRect(dc,x,y,x+w,y+h,rad,rad);
  else Rectangle(dc,x,y,x+w,y+h);
  SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(pen);
}
static void line(int x,int y,int w,COLORREF color){rect(x,y,w,1,color,0);}
static HFONT font(int size,int bold,int serif){
  size=size*display_size/18;
  if(size<8)size=8;
  if(size>100)size=100;
  if(!fonts[serif][bold][size])
    fonts[serif][bold][size]=CreateFontW(-size,0,0,0,bold?FW_BOLD:FW_NORMAL,
      FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
      CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,
      serif?L"Georgia":L"Segoe UI");
  return fonts[serif][bold][size];
}
static void text(int x,int y,int w,int h,const wchar_t*s,int size,int bold,
                 COLORREF color,UINT flags){
  HGDIOBJ old=SelectObject(dc,font(size,bold,0));
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color_for(color));
  RECT r={x,y,x+w,y+h};
  DrawTextW(dc,s,-1,&r,flags|DT_NOPREFIX);
  SelectObject(dc,old);
}
static void serif(int x,int y,int w,int h,const wchar_t*s,int size,COLORREF color){
  HGDIOBJ old=SelectObject(dc,font(size,1,1));
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color_for(color));
  RECT r={x,y,x+w,y+h};
  DrawTextW(dc,s,-1,&r,DT_LEFT|DT_TOP|DT_NOPREFIX);
  SelectObject(dc,old);
}
static void body(int x,int y,int w,int h,const wchar_t *s,int size,COLORREF c){
  text(x,y,w,h,s,size,0,c,DT_LEFT|DT_TOP|DT_WORDBREAK);
}
static void title(int x,int y,int w,const wchar_t*s,int size){
  text(x,y,w,60,s,size,1,C_WHITE,DT_LEFT|DT_TOP|DT_SINGLELINE);
}
static void label(int x,int y,int w,const wchar_t*s){
  text(x,y,w,24,s,13,1,C_GOLD,DT_LEFT|DT_TOP|DT_SINGLELINE);
}
static void add_hit(int x,int y,int w,int h,int action){
  if(hit_count>=MAX_HITS)return;
  hits[hit_count].bounds=(RECT){x,y,x+w,y+h};
  hits[hit_count].action=action;hit_count++;
}
/* Measure real GDI glyphs at the current display setting. Prefer a full
   single line, then a two-line label, before reducing the nominal font size.
   Compact controls need less horizontal padding than wide action buttons. */
typedef struct {int size,height,padding,fits;UINT flags;} ButtonCaption;
static ButtonCaption button_caption_layout(const wchar_t *s,int w,int h,int preferred,int bold){
 int pad=w<=50?4:w<=120?8:12;
 int width=w-2*pad,available=h-8;
 for(int size=preferred;size>=10;size--){
  HGDIOBJ old=SelectObject(dc,font(size,bold,0));
  RECT single={0,0,width,0},wrapped={0,0,width,0};
  DrawTextW(dc,s,-1,&single,DT_CALCRECT|DT_SINGLELINE|DT_NOPREFIX);
  if(single.right<=width && single.bottom>0 && single.bottom<=available){
   SelectObject(dc,old);
   return (ButtonCaption){size,single.bottom,pad,1,DT_SINGLELINE};
  }
  DrawTextW(dc,s,-1,&wrapped,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
  SelectObject(dc,old);
  if(wrapped.right<=width && wrapped.bottom>0 && wrapped.bottom<=available &&
     wrapped.bottom<=2*single.bottom)
   return (ButtonCaption){size,wrapped.bottom,pad,1,DT_WORDBREAK};
 }
 /* Defensive fallback for unusually long future content, not normal labels. */
 return (ButtonCaption){10,available,pad,0,DT_SINGLELINE|DT_END_ELLIPSIS|DT_VCENTER};
}
static void button_caption(int x,int y,int w,int h,const wchar_t *s,int size,int bold,COLORREF color){
 ButtonCaption c=button_caption_layout(s,w,h,size,bold);
 text(x+c.padding,y+(h-c.height)/2,w-2*c.padding,c.height,s,c.size,bold,color,DT_CENTER|c.flags);
}
static void button(int x,int y,int w,int h,const wchar_t*s,int action,int primary){
  COLORREF bg=primary?(high_contrast?C_PAPER:C_GOLD):C_PANEL2;
  if(primary)shadow(x,y,w,h,10,3);
  rect(x,y,w,h,bg,10);
  if(!primary)border(x,y,w,h,C_EDGE,10);
  button_caption(x,y,w,h,s,15,1,primary?C_BG:C_WHITE);
  add_hit(x,y,w,h,action);
}
static void card(int x,int y,int w,int h,const wchar_t*s){
  shadow(x,y,w,h,13,5);
  rect(x,y,w,h,C_PANEL,13);border(x,y,w,h,C_EDGE,13);
  label(x+23,y+19,w-46,s);
  line(x+23,y+53,w-46,C_EDGE);
}
/* IDs are stable; never infer a portrait from the selected row or verdict. */
static int portrait_slot(int case_id,int32_t person_id){
 if(case_id<1 || case_id>PORTRAIT_CASE_COUNT || person_id<0 || person_id>=PORTRAIT_PERSON_COUNT)return -1;
 return (case_id-1)*PORTRAIT_PERSON_COUNT+(int)person_id;
}
static const wchar_t *portrait_path(int case_id,int32_t person_id){
 static const wchar_t *const paths[PORTRAIT_SLOT_COUNT]={
  L"assets/portraits/case001/elena.bmp",L"assets/portraits/case001/alex.bmp",
  L"assets/portraits/case001/sam.bmp",L"assets/portraits/case001/jamie.bmp",
  L"assets/portraits/case002/clara.bmp",L"assets/portraits/case002/felix.bmp",
  L"assets/portraits/case002/nico.bmp",L"assets/portraits/case002/bea.bmp",
  L"assets/portraits/case003/isla.bmp",L"assets/portraits/case003/mira.bmp",
  L"assets/portraits/case003/enzo.bmp",L"assets/portraits/case003/lia.bmp"
 };
 int slot=portrait_slot(case_id,person_id);
 return slot>=0?paths[slot]:NULL;
}
static HBITMAP portrait_bitmap(int case_id,int32_t person_id){
 const wchar_t *path=portrait_path(case_id,person_id);
 if(!path)return NULL;
 int slot=portrait_slot(case_id,person_id);
 if(!portrait_attempted[slot]){
  portrait_attempted[slot]=1;
  portrait_cache[slot]=(HBITMAP)LoadImageW(NULL,path,IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
  /* Also support starting the executable directly from build/. */
  if(!portrait_cache[slot]){
   wchar_t relative[MAX_PATH];
   swprintf(relative,MAX_PATH,L"../%ls",path);
   portrait_cache[slot]=(HBITMAP)LoadImageW(NULL,relative,IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
  }
 }
 return portrait_cache[slot];
}
/* Stable record IDs avoid wrong images when the evidence list is reordered. */
static int evidence_asset_slot(int case_id,int32_t record_id){
 if(case_id==1 && record_id>=201 && record_id<=205)return (int)(record_id-201);
 if(case_id==2 && record_id>=401 && record_id<=406)return 5+(int)(record_id-401);
 if(case_id==3 && record_id>=601 && record_id<=610)return 11+(int)(record_id-601);
 return -1;
}
static const wchar_t *evidence_asset_path(int case_id,int32_t record_id){
 static const wchar_t *const paths[EVIDENCE_ASSET_COUNT]={
  L"assets/evidence/case001/e201.bmp",
  L"assets/evidence/case001/e202.bmp",
  L"assets/evidence/case001/e203.bmp",
  L"assets/evidence/case001/e204.bmp",
  L"assets/evidence/case001/e205.bmp",
  L"assets/evidence/case002/e401.bmp",
  L"assets/evidence/case002/e402.bmp",
  L"assets/evidence/case002/e403.bmp",
  L"assets/evidence/case002/e404.bmp",
  L"assets/evidence/case002/e405.bmp",
  L"assets/evidence/case002/e406.bmp",
  L"assets/evidence/case003/e601.bmp",
  L"assets/evidence/case003/e602.bmp",
  L"assets/evidence/case003/e603.bmp",
  L"assets/evidence/case003/e604.bmp",
  L"assets/evidence/case003/e605.bmp",
  L"assets/evidence/case003/e606.bmp",
  L"assets/evidence/case003/e607.bmp",
  L"assets/evidence/case003/e608.bmp",
  L"assets/evidence/case003/e609.bmp",
  L"assets/evidence/case003/e610.bmp"
 };
 int slot=evidence_asset_slot(case_id,record_id);
 return slot>=0?paths[slot]:NULL;
}
static HBITMAP evidence_asset_bitmap(int case_id,int32_t record_id){
 const wchar_t *path=evidence_asset_path(case_id,record_id);
 if(!path)return NULL;
 int slot=evidence_asset_slot(case_id,record_id);
 if(!evidence_asset_attempted[slot]){
  evidence_asset_attempted[slot]=1;
  evidence_asset_cache[slot]=(HBITMAP)LoadImageW(NULL,path,IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
  if(!evidence_asset_cache[slot]){
   wchar_t relative[MAX_PATH];
   swprintf(relative,MAX_PATH,L"../%ls",path);
   evidence_asset_cache[slot]=(HBITMAP)LoadImageW(NULL,relative,IMAGE_BITMAP,0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION);
  }
 }
 return evidence_asset_cache[slot];
}
/* Aspect-fit the landscape prop; never crop its timestamps or identifiers. */
static int draw_evidence_asset(HBITMAP image,int x,int y,int w,int h){
 BITMAP info={0};
 if(!image || GetObjectW(image,(int)sizeof(info),&info)!=(int)sizeof(info) || info.bmWidth<=0 || info.bmHeight<=0)return 0;
 int dw=w,dh=(int)((double)w*info.bmHeight/info.bmWidth);
 if(dh>h){dh=h;dw=(int)((double)h*info.bmWidth/info.bmHeight);}
 if(dw<=0 || dh<=0)return 0;
 HDC source=CreateCompatibleDC(dc);
 if(!source)return 0;
 HGDIOBJ old=SelectObject(source,image);
 if(!old || old==HGDI_ERROR){DeleteDC(source);return 0;}
 int left=x+(w-dw)/2,top=y+(h-dh)/2;
 /* Clip in logical coordinates so corners follow the same viewport scaling
    as the bitmap. Keep the complete source image and its authored records. */
 int saved=SaveDC(dc);
 if(!saved){SelectObject(source,old);DeleteDC(source);return 0;}
 int radius=18;
 if(radius>dw)radius=dw;
 if(radius>dh)radius=dh;
 int clipped=BeginPath(dc) && RoundRect(dc,left,top,left+dw,top+dh,radius,radius) &&
             EndPath(dc) && SelectClipPath(dc,RGN_AND);
 if(!clipped){
  AbortPath(dc);RestoreDC(dc,saved);SelectObject(source,old);DeleteDC(source);return 0;
 }
 SetStretchBltMode(dc,HALFTONE);
 SetBrushOrgEx(dc,0,0,NULL);
 BOOL drawn=StretchBlt(dc,left,top,dw,dh,source,0,0,info.bmWidth,info.bmHeight,SRCCOPY);
 RestoreDC(dc,saved);
 SelectObject(source,old);DeleteDC(source);
 if(drawn)border(left,top,dw,dh,C_EDGE,radius);
 return drawn!=0;
}
static void draw_character_portrait(int x,int y,int w,int h,int case_id,int32_t person_id){
 if(w>=110 && h>=100)shadow(x,y,w,h,0,3);
 rect(x,y,w,h,C_PANEL2,0);
 /* Contrast changes the frame and text, never removes character identity. */
 HBITMAP image=portrait_bitmap(case_id,person_id);
 BITMAP info={0};
 if(image && GetObjectW(image,(int)sizeof(info),&info)==(int)sizeof(info) && info.bmWidth>0 && info.bmHeight>0){
  HDC source=CreateCompatibleDC(dc);
  if(source){
   HGDIOBJ old=SelectObject(source,image);
   if(old && old!=HGDI_ERROR){
    int dw=w,dh=(int)((double)w*info.bmHeight/info.bmWidth);
    if(dh>h){dh=h;dw=(int)((double)h*info.bmWidth/info.bmHeight);}
    if(dw>0 && dh>0){
     int old_mode=SetStretchBltMode(dc,COLORONCOLOR);
     BOOL drawn=StretchBlt(dc,x+(w-dw)/2,y+(h-dh)/2,dw,dh,source,0,0,info.bmWidth,info.bmHeight,SRCCOPY);
     if(old_mode)SetStretchBltMode(dc,old_mode);
     SelectObject(source,old);DeleteDC(source);
     if(drawn){border(x,y,w,h,C_EDGE,0);return;}
    }else{SelectObject(source,old);DeleteDC(source);}
   }else DeleteDC(source);
  }
 }
 /* Neutral fallback only when the portrait cannot be loaded or drawn. */
 int unit=w<h?w:h;
 HBRUSH brush=CreateSolidBrush(color_for(C_MUTED));
 HGDIOBJ old_brush=SelectObject(dc,brush),old_pen=SelectObject(dc,GetStockObject(NULL_PEN));
 Ellipse(dc,x+w/2-unit/6,y+h/8,x+w/2+unit/6,y+h/8+unit/3);
 RoundRect(dc,x+w/2-unit/3,y+h/2,x+w/2+unit/3,y+h-h/10,unit/4,unit/4);
 SelectObject(dc,old_pen);SelectObject(dc,old_brush);DeleteObject(brush);
 border(x,y,w,h,C_EDGE,0);
}
static void draw_portrait(int x,int y,int w,int h,const TleSuspect *p){
 draw_character_portrait(x,y,w,h,game.active_case?game.active_case->id:0,p?p->id:-1);
}
/* Briefing-only metadata: victims are never added to the suspect roster. */
typedef struct {const wchar_t *name,*role;} VictimProfile;
static const VictimProfile *victim_profile(int case_id){
 static const VictimProfile profiles[]={
  {L"Dr. Elena Santos",L"Laboratory director"},
  {L"Clara Mendoza",L"Production director"},
  {L"Isla Santos",L"Gallery researcher"}
 };
 return case_id>=1 && case_id<=3?&profiles[case_id-1]:NULL;
}
static void status(int x,int y,int w,const wchar_t*s,COLORREF c){
  rect(x,y,w,32,C_PANEL2,9);border(x,y,w,32,c,9);
  text(x+10,y+6,w-20,21,s,12,1,c,DT_LEFT|DT_SINGLELINE);
}
static int wrapped_height(const wchar_t *s,int width,int size,int bold){
 HGDIOBJ previous=SelectObject(dc,font(size,bold,0));
 RECT measured={0,0,width,0};
 DrawTextW(dc,s,-1,&measured,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
 SelectObject(dc,previous);
 return measured.bottom>measured.top?measured.bottom-measured.top:1;
}
static void centered_body(int x,int y,int w,int h,const wchar_t *s,int size,int bold,COLORREF color){
 HGDIOBJ previous=SelectObject(dc,font(size,bold,0));
 RECT measured={0,0,w,0};
 DrawTextW(dc,s,-1,&measured,DT_CALCRECT|DT_WORDBREAK|DT_NOPREFIX);
 SelectObject(dc,previous);
 int height=measured.bottom-measured.top;
 if(height>h)height=h;
 if(height<1)height=1;
 text(x,y+(h-height)/2,w,height,s,size,bold,color,DT_LEFT|DT_TOP|DT_WORDBREAK);
}
static void toolbar_button(int x,int y,int w,const wchar_t *s,int action,int enabled){
 if(enabled){button(x,y,w,48,s,action,0);return;}
 rect(x,y,w,48,C_PANEL,8);border(x,y,w,48,C_EDGE,8);
 button_caption(x,y,w,48,s,15,1,C_MUTED);
}
static void select_row(int x,int y,int w,int h,const wchar_t*s,int active,int action){
  rect(x,y,w,h,active?C_PANEL2:C_PANEL,9);
  border(x,y,w,h,active?C_GOLD:C_EDGE,9);
  HBRUSH brush=CreateSolidBrush(color_for(active?C_GOLD:C_PANEL));
  HPEN pen=CreatePen(PS_SOLID,2,color_for(active?C_GOLD:C_MUTED));
  HGDIOBJ ob=SelectObject(dc,brush),op=SelectObject(dc,pen);
  Ellipse(dc,x+18,y+h/2-9,x+36,y+h/2+9);
  SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(brush);DeleteObject(pen);
  if(active)rect(x+23,y+h/2-4,8,8,C_BG,8);
  int tagged=high_contrast && active && w>=300 && h>=50;
  centered_body(x+52,y+4,w-62-(tagged?85:0),h-8,s,15,active,C_WHITE);
  if(tagged)text(x+w-84,y+4,77,h-8,L"SELECTED",10,1,C_GOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
  add_hit(x,y,w,h,action);
}
static void checkbox_row(int x,int y,int w,const wchar_t*s,int checked,int action){
  rect(x,y,w,64,checked?C_PANEL2:C_PANEL,8);
  border(x,y,w,64,checked?C_GOLD:C_EDGE,8);
  rect(x+18,y+21,22,22,checked?C_GOLD:C_BG,5);
  border(x+18,y+21,22,22,checked?C_GOLD:C_MUTED,5);
  if(checked)text(x+22,y+21,16,20,L"\x2713",14,1,C_BG,DT_LEFT|DT_TOP);
  centered_body(x+55,y+4,w-71,56,s,14,0,C_WHITE);
  add_hit(x,y,w,64,action);
}

/* ------------ Common layout ------------ */
static void header(const wchar_t*right){
  rect(0,0,W,88,C_TOP,0);line(0,87,W,C_GOLD);
  rect(37,27,5,32,C_GOLD,2);
  title(54,28,300,L"THE LAST ENTRY",23);
  text(370,34,560,25,L"PRIVATE INVESTIGATION DESK  /  CAMPUS ARCHIVE",13,1,C_MUTED,DT_LEFT);
#if TLE_FEATURE_TIMER
  TleFeatureContext timer_context={hwnd,&game,session_id,started_ms,apply_display};
  uint64_t elapsed=0;int paused=0;
  int visible=content() && tle_timer_snapshot(&timer_context,&elapsed,&paused);
  if(visible){
    rect(370,18,455,51,C_TOP,0);
    text(370,34,420,25,L"PRIVATE INVESTIGATION DESK",13,1,C_MUTED,DT_LEFT);
    int case_height=wrapped_height(right,360,13,1);
    if(case_height>52)case_height=52;
    text(810,18+(52-case_height)/2,360,case_height,right,13,1,C_GOLD,DT_RIGHT|DT_WORDBREAK);
    int finished=tle_timer_finished(&timer_context);
    wchar_t clock_text[80];uint64_t seconds=elapsed/1000;
    swprintf(clock_text,80,L"%ls  %02llu:%02llu",finished?L"SOLVED":paused?L"PAUSED":L"TIME",
             (unsigned long long)(seconds/60),(unsigned long long)(seconds%60));
    rect(1190,22,220,44,C_PANEL,44);border(1190,22,220,44,C_EDGE,44);
    text(1205,22,147,44,clock_text,14,1,C_GOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    rect(1362,28,32,32,C_PANEL2,32);
    /* Vector icons remain crisp at every window scale and need no assets. */
    if(finished){
      HPEN pen=CreatePen(PS_SOLID,2,color_for(C_MINT));HGDIOBJ old=SelectObject(dc,pen);
      MoveToEx(dc,1370,44,NULL);LineTo(dc,1375,49);LineTo(dc,1386,38);
      SelectObject(dc,old);DeleteObject(pen);
    }else if(paused){
      POINT triangle[3]={{1374,36},{1374,52},{1385,44}};
      HBRUSH brush=CreateSolidBrush(color_for(C_GOLD));
      HGDIOBJ old_brush=SelectObject(dc,brush),old_pen=SelectObject(dc,GetStockObject(NULL_PEN));
      Polygon(dc,triangle,3);SelectObject(dc,old_pen);SelectObject(dc,old_brush);DeleteObject(brush);
    }else{
      rect(1373,37,4,14,C_GOLD,1);rect(1380,37,4,14,C_GOLD,1);
    }
    if(!finished && started_ms)add_hit(1358,24,40,40,A_TIMER_PAUSE);
  }else
#endif
  text(1040,34,360,25,right,13,1,C_GOLD,DT_RIGHT);
  add_hit(28,17,290,52,A_MENU);
}
static void footer(void){
  line(52,840,1335,C_EDGE);
  text(53,853,850,21,L"CAMPUS INCIDENT ARCHIVE  /  RESTRICTED",12,0,C_MUTED,DT_LEFT);
  text(1165,853,220,21,L"HANDLE WITH CARE",12,1,C_MUTED,DT_RIGHT);
}
static void headline(const wchar_t*eyebrow,const wchar_t*heading,const wchar_t*desc){
  label(305,124,1070,eyebrow);
  title(305,158,view==V_LINKS?670:1092,heading,view==V_LINKS?34:39);
  body(307,218,1085,46,desc,16,C_MUTED);
}
static const wchar_t* nav_names[]={L"Case Overview",L"Suspect Interviews",
                                    L"Evidence Board",L"Final Accusation",L"Case Report"};
static const int nav_actions[]={A_BRIEF,A_SUSPECTS,A_ANALYSIS,A_ACCUSATION,A_OPEN_REPORT};
static void workspace(int active,const wchar_t*eyebrow,const wchar_t*heading,const wchar_t*desc){
  rect(0,0,W,H,C_BG,0);header(case_heading());
  rect(0,88,266,812,C_SIDE,0);
  label(22,130,223,L"CASE NAVIGATION");
  /* Legacy archive/analysis view indices share the single Evidence Board. */
  int section=active==3?1:active==1 || active==2?2:active>3?active-1:active;
  for(int i=0;i<5;i++){
    int y=170+i*59;
    if(section==i){rect(15,y,234,47,C_PANEL2,8);rect(15,y+8,4,29,C_GOLD,2);}
    int enabled=!(i==2 && !initial_interview_complete()) && !(i==3 && !can_accuse()) && !(i==4 && !game.report_ready);
    const wchar_t *name=enabled?nav_names[i]:i==2?L"Evidence Board - Locked":i==3?L"Final Accusation - Locked":L"Case Report - Locked";
    text(32,y+10,208,28,name,enabled?15:14,section==i,
       section==i?C_GOLD:C_MUTED,DT_LEFT|DT_TOP|DT_SINGLELINE);
    if(enabled)add_hit(15,y,234,47,nav_actions[i]);
  }
  /* Keep the hint with the journal title and size the card to its content. */
  const wchar_t *act=game.active_case==&tle_after_hours?act_name():NULL;
  const wchar_t *objective=current_objective();
  const int journal_y=467, content_y=518;
  int act_h=act?wrapped_height(act,210,12,1):0;
  int objective_y=content_y+(act?act_h+7:0);
  int objective_h=wrapped_height(objective,210,14,0);
  /* Preserve the lower sidebar controls at the largest display setting. */
  int objective_limit=663-objective_y-12-8-24;
  if(objective_h>objective_limit)objective_h=objective_limit;
  int progress_y=objective_y+objective_h+8;
  int journal_bottom=progress_y+24+12;
  rect(15,journal_y,234,journal_bottom-journal_y,C_PANEL,8);
  border(15,journal_y,234,journal_bottom-journal_y,C_EDGE,8);
  text(27,478,157,30,display_size>18?L"JOURNAL":L"INVESTIGATION JOURNAL",12,1,C_GOLD,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
  rect(190,478,47,30,C_PANEL2,6);border(190,478,47,30,C_EDGE,6);
  button_caption(190,478,47,30,L"HINT",11,1,C_WHITE);
  add_hit(190,478,47,30,A_HINT);
  line(27,511,210,C_EDGE);
  if(act)text(27,content_y,210,act_h,act,12,1,C_GOLD,DT_LEFT|DT_TOP|DT_WORDBREAK);
  body(27,objective_y,210,objective_h,objective,14,C_WHITE);
  size_t statements=claim_count(),findings=game.link_count;
  wchar_t progress[80];swprintf(progress,80,L"%zu statement%ls / %zu finding%ls",statements,statements==1?L"":L"s",findings,findings==1?L"":L"s");
  body(27,progress_y,210,24,progress,13,C_MUTED);
  if(initial_interview_complete() && (game.link_count || !intro_active()))button(22,journal_bottom+13,222,40,L"My Findings",A_MANAGE,0);
  if(!intro_active()){
    label(22,732,222,L"INVESTIGATOR TOOLS");
    button(22,758,106,34,L"Search",A_SEARCH,0);
    button(138,758,106,34,L"Notebook",A_NOTEBOOK,0);
    button(22,800,106,34,L"Display",A_DISPLAY,0);
#if TLE_FEATURE_TIMER
    TleFeatureContext timer_context={hwnd,&game,session_id,started_ms,apply_display};
    int visible=tle_timer_snapshot(&timer_context,NULL,NULL);
    button(138,800,106,34,visible?L"Hide Timer":L"Show Timer",A_TIMER,0);

#else
    button(138,800,106,34,L"Timer",A_TIMER,0);
#endif
  }
  headline(eyebrow,heading,desc);
}

/* ------------ Main menu / folder / memorandum ------------ */
static void draw_home(void){
  rect(0,0,W,H,C_BG,0);rect(0,0,728,H,C_TOP,0);rect(727,0,2,H,C_GOLD,0);
  label(92,158,520,L"A DESKTOP DETECTIVE GAME");
  serif(85,235,570,115,L"THE LAST",88,C_WHITE);
  serif(85,339,560,115,L"ENTRY",99,C_WHITE);
  body(96,493,560,40,L"Some records should never have been found.",23,C_GOLD);
  body(96,544,540,40,L"Three cases. Nine suspects. One archive.",18,C_MUTED);
  button(95,604,285,53,L"START INVESTIGATION",A_START,1);
  button(95,673,285,53,L"HOW TO PLAY",A_HELP,0);
  text(95,825,600,27,L"CAMPUS RECORDS OFFICE  /  PRIVATE ARCHIVE",12,0,C_MUTED,DT_LEFT);
  card(787,119,572,652,L"ARCHIVE / CONFIDENTIAL");
  label(822,222,496,L"CASE 001");
  title(822,258,515,L"After Hours",37);
  body(822,327,497,109,L"A supervisor is dead. An entry log contradicts the first account. Start with the record.",18,C_MUTED);
  for(int i=0;i<3;i++){
    int x=822+i*162;rect(x,472,145,170,C_PANEL2,8);border(x,472,145,170,C_EDGE,8);
    serif(x+39,506,94,110,i==0?L"I":i==1?L"II":L"III",64,i==0?C_GOLD:C_MUTED);
  }
  label(823,703,487,L"YOUR FIRST ASSIGNMENT IS SEALED");
}
static void paper_contents(int y,int opened){
  rect(476,y,481,opened?292:242,C_PAPER,6);
  line(497,y+35,438,RGB(174,111,90));
  text(497,y+51,436,25,L"CONFIDENTIAL MEMORANDUM",15,1,C_INK,DT_LEFT);
  text(497,y+83,440,25,L"REFERENCE / TLE-001",13,1,C_INK,DT_LEFT);
  if(opened){
    body(498,y+125,430,109,L"Three files await review. Read the records. Find what does not fit.",16,C_INK);
    line(498,y+256,316,RGB(174,111,90));
  }
}
static void draw_folder(int opening){
  int t=opening?folder_progress:0;
  int paper_y=426-(122*t/100), front_y=498+(70*t/100);
  rect(0,0,W,H,C_BG,0);header(L"ARCHIVE ASSIGNMENT  /  PRIVATE");
  label(95,153,780,opening?L"FILE ACCESS GRANTED":L"A NEW FILE HAS ARRIVED");
  title(91,190,1110,opening?L"The seal is broken.":L"An assignment awaits.",40);
  body(96,251,1110,47,opening?L"A confidential memorandum has been released from the folder.":
      L"Open the sealed folder to reveal your first assignment.",17,C_MUTED);
  rect(397,392,651,345,RGB(8,13,14),13);
  rect(410,386,620,318,C_FOLDER,12);border(410,386,620,318,C_GOLD,12);
  rect(437,357,263,56,C_FOLDER_LIGHT,8);
  text(460,372,238,29,L"RECORDS OFFICE",15,1,C_INK,DT_LEFT|DT_VCENTER);
  paper_contents(paper_y,opening&&t>55);
  rect(410,front_y,620,opening?136:201,C_FOLDER_LIGHT,12);
  rect(411,front_y,13,opening?136:201,C_FOLDER,2);
  rect(483,front_y+44,473,68,C_FOLDER,5);border(483,front_y+44,473,68,C_GOLD,5);
  text(504,front_y+56,438,46,L"CONFIDENTIAL   /   EYES ONLY",22,1,C_WHITE,
      DT_LEFT|DT_VCENTER|DT_SINGLELINE);
  line(431,front_y+(opening?118:178),565,C_GOLD);
  add_hit(410,front_y,620,opening?136:201,opening?A_READ_MEMO:A_FOLDER_OPEN);
  if(opening){button(884,775,210,52,L"CLOSE FOLDER",A_FOLDER_CLOSE,0);
              button(1110,775,247,52,L"READ MEMORANDUM",A_READ_MEMO,1);}
  else {button(932,775,209,52,L"BACK TO MENU",A_MENU,0);
        button(1156,775,210,52,L"OPEN FILE",A_FOLDER_OPEN,1);}
  footer();
}
static void draw_memo(void){
  rect(0,0,W,H,C_BG,0);header(L"PERSONAL DESK / NEW ASSIGNMENT");
  label(94,122,900,L"A NEW FILE HAS ARRIVED");
  title(90,158,1240,L"The first clue is a missing truth.",35);
  body(94,214,1080,38,L"Read the assignment before opening the incident archive.",17,C_MUTED);
  rect(300,279,850,501,RGB(8,12,13),8);
  rect(291,270,854,494,C_PAPER,7);
  rect(291,270,10,494,RGB(174,111,90),0);
  text(344,315,746,45,L"CONFIDENTIAL MEMORANDUM",26,1,C_INK,DT_LEFT|DT_TOP);
  line(345,365,747,RGB(199,188,171));
  text(345,387,742,25,L"TO: ARCHIVE INVESTIGATOR",14,1,C_INK,DT_LEFT);
  text(345,413,742,25,L"FROM: CAMPUS RECORDS OFFICE",14,0,C_INK,DT_LEFT);
  text(345,439,742,25,L"SUBJECT: THREE UNRESOLVED CASES",14,0,C_INK,DT_LEFT);
  text(345,483,740,26,L"Investigator,",18,1,C_INK,DT_LEFT);
  body(345,518,743,198,
     L"Three campus incidents await review.\n\n"
     L"Interview the people involved. Compare their statements with records. Follow discrepancies and submit an accusation backed by two or three findings.\n\n"
     L"A lie is a lead. It is not a verdict.",17,C_INK);
  text(345,711,730,29,L"— Campus Records Office",17,1,C_INK,DT_LEFT);
  button(646,786,220,49,L"BACK TO FOLDER",A_FOLDER_CLOSE,0);
  button(888,786,260,49,L"OPEN ARCHIVE",A_CASES,1);
  footer();
}

static void page_controls(size_t page,size_t count,size_t rows,int x,int y,int prev,int next){
 wchar_t caption[80];
 swprintf(caption,80,L"%zu / %zu",page+1,count?(count+rows-1)/rows:1);
 text(x,y+8,90,25,caption,13,0,C_MUTED,DT_LEFT);
 if(page)button(x+88,y,72,34,L"Prev",prev,0);
 if((page+1)*rows<count)button(x+168,y,72,34,L"Next",next,0);
}
static void draw_cases(void){
 rect(0,0,W,H,C_BG,0);header(L"ARCHIVE / CASE FILES");
 label(80,135,900,L"CAMPUS INCIDENT ARCHIVE");
 title(79,170,1070,L"Active case files",43);
 body(82,233,1120,48,L"Select a campus investigation. Each file has its own statements and records.",18,C_MUTED);
 for(size_t i=0;i<tle_case_count() && i<3;i++){
  const TleCaseInfo *c=tle_case_at(i);int x=72+(int)i*456;
  wchar_t file[80];swprintf(file,80,L"FILE %03d / RESTRICTED",c->id);
  card(x,322,418,421,file);
  title(x+25,397,367,wide(c->title),i==2?28:32);
  body(x+25,462,367,80,wide(c->focus),16,C_MUTED);
  line(x+25,546,368,C_EDGE);
  body(x+25,575,360,52,L"3 suspects / Evidence / Statements",16,C_WHITE);
  status(x+25,633,190,(completed_cases&(1u<<i))?L"CASE CLOSED":c->content?L"READY TO OPEN":c->story?L"STORY PREVIEW":L"IN PREPARATION",c->content?C_MINT:C_MUTED);
  button(x+223,674,169,46,(completed_cases&(1u<<i))?L"REPLAY CASE":c->content?L"OPEN CASE FILE":c->story?L"PREVIEW CASE":L"VIEW STATUS",A_CASE_BASE+(int)i,c->content!=NULL);
 }
 button(73,780,198,49,L"BACK TO MEMO",A_READ_MEMO,0);footer();
}
static void draw_brief(void){
 const TleCaseContent *c=content();const TleCaseStory *s=story_preview();
 const TleSuspect *roster=c?c->suspects:s->suspects;
 size_t roster_count=c?c->suspect_count:s->suspect_count;
 rect(0,0,W,H,C_BG,0);header(case_heading());
 label(91,128,860,s?L"INCIDENT FILE / STORY PREVIEW":L"INCIDENT FILE / RESTRICTED");
 title(89,166,1220,wide(game.active_case->title),44);
 body(94,229,1210,49,wide(s?s->hook:c->guide?c->guide->hook:game.active_case->focus),18,C_MUTED);
 card(92,294,817,440,L"INCIDENT SUMMARY");
 body(118,367,742,177,wide(s?s->briefing:c->briefing),18,C_WHITE);
 rect(120,566,742,137,C_PANEL2,9);label(140,588,672,s?L"STORY OBJECTIVE":L"YOUR OBJECTIVE");
 body(140,625,679,65,s?wide(s->objective):c->guide?wide(c->guide->first_objective):L"Read the records. Test each statement. Follow a lead. Accuse only with evidence.",17,C_WHITE);
 card(935,294,414,440,L"CASE PERSONNEL");
 const VictimProfile *victim=victim_profile(game.active_case->id);
 int suspect_y=367,suspect_step=108;
 if(victim){
  draw_character_portrait(962,360,68,74,game.active_case->id,0);
  label(1047,360,278,L"VICTIM FILE");
  title(1047,382,278,victim->name,19);
  body(1047,408,278,25,victim->role,15,C_MUTED);
  line(961,445,362,C_EDGE);
  label(962,457,362,L"PERSONS OF INTEREST");
  suspect_y=483;suspect_step=78;
 }
 for(size_t i=0;i<roster_count && i<3;i++){
  const TleSuspect *p=&roster[i];int y=suspect_y+(int)i*suspect_step;
  if(victim){
   draw_portrait(962,y,58,63,p);
   title(1040,y+6,285,wide(p->name),19);
   body(1040,y+32,285,28,wide(p->role),15,C_MUTED);
  }else{
   draw_portrait(962,y,78,85,p);
   title(1058,y+13,265,wide(p->name),19);
   body(1058,y+45,265,32,wide(p->role),15,C_MUTED);
  }
 }
 if(s)body(94,758,720,60,L"Story preview only. Evidence analysis and final accusations are not yet available.",15,C_MUTED);
 button(845,779,235,51,L"BACK TO CASES",A_CASES,0);
 button(1104,779,244,51,s?L"VIEW INTERVIEWS":L"START INVESTIGATION",A_INVESTIGATE,1);footer();
}
/* A read-only narrative screen uses the same cards, typography and portraits
   as the playable investigation, but never collects a claim or files a link. */
static void draw_story(void){
 const TleCaseStory *s=story_preview();const TleSuspect *p=story_suspect();
 const TleDialogue *answer=story_answer();
 if(!s || !p)return;
 rect(0,0,W,H,C_BG,0);header(case_heading());
 label(91,128,1000,L"CASE FILE / STORY PREVIEW");
 title(89,166,1220,L"Suspect Interviews",42);
 body(94,229,1210,45,L"Read the draft accounts. Findings and accusations will be available when the analysis is complete.",18,C_MUTED);
 card(92,294,376,440,L"PERSON OF INTEREST");
 draw_portrait(116,361,328,180,p);
 title(116,554,328,wide(p->name),25);
 body(116,590,328,32,wide(p->role),16,C_MUTED);
 line(116,627,328,C_EDGE);label(116,641,328,L"SWITCH SUSPECT");
 for(size_t i=0;i<s->suspect_count && i<3;i++){
  wchar_t name[48];wcsncpy(name,wide(s->suspects[i].name),47);name[47]=0;
  wchar_t *space=wcschr(name,L' ');if(space)*space=0;
  button(116+(int)i*110,671,102,44,name,A_STORY_PERSON_BASE+(int)i,i==story_person);
 }
 card(490,294,859,440,L"INTERVIEW RECORD");
 size_t shown=0;
 for(size_t i=0;i<s->interview_count && shown<4;i++)if(s->interviews[i].suspect_id==p->id){
  select_row(514,361+(int)shown*50,811,44,wide(s->interviews[i].question),story_question==(int)i,A_STORY_QUESTION_BASE+(int)i);
  shown++;
 }
 line(514,568,811,C_EDGE);label(514,583,811,L"RESPONSE");
 body(514,615,811,95,answer?wide(answer->response):L"Select a question to read the recorded response.",18,answer?C_WHITE:C_MUTED);
 button(92,779,235,51,L"BACK TO BRIEFING",A_BRIEF,0);
 button(345,779,235,51,L"BACK TO CASES",A_CASES,0);
 toolbar_button(1035,781,314,L"ANALYSIS LOCKED",A_ANALYSIS,0);
 footer();
}
static int wizard_ready(void){
 return initial_interview_complete() && evidence_chosen && statement_chosen && interpretation_chosen &&
        evidence_at((size_t)evidence) && claim_at((size_t)claim) &&
        interpretation>=TLE_SUPPORTS && interpretation<=TLE_INSUFFICIENT;
}
static int wizard_can_advance(void){
 return initial_interview_complete() && link_step==LINK_EVIDENCE && evidence_chosen && evidence_at((size_t)evidence)!=NULL;
}
static void wizard_steps(void){
 const wchar_t *names[]={editing_from_findings?L"SAVED RECORD":L"01  EXAMINE RECORD",editing_from_findings?L"EDIT FINDING":L"02  COMPARE AND SAVE"};
 const int xs[]={305,835};
 const int widths[]={506,573};
 int current=link_step==LINK_EVIDENCE?0:1;
 for(int i=0;i<2;i++){
  rect(xs[i],270,widths[i],42,i==current?C_PANEL2:C_PANEL,7);
  border(xs[i],270,widths[i],42,i==current?C_GOLD:C_EDGE,7);
  text(xs[i]+14,281,widths[i]-28,24,names[i],14,i==current,i==current?C_GOLD:C_MUTED,DT_LEFT|DT_SINGLELINE);
 }
}
static void draw_analysis(void){
 const TleEvidenceCard *e=evidence_chosen?evidence_at((size_t)evidence):NULL;
 const wchar_t *headings[]={L"Examine a Record",L"Compare and Save a Finding",L"Finding Saved"};
 const wchar_t *hints[]={L"Select a record and examine the original evidence.",
  L"Choose a statement and decide how the record relates to it.",
  L"Your finding is filed. Continue with the investigation."};
 workspace(2,editing_from_findings?L"MY FINDINGS / EDIT":L"CASE FILE / EVIDENCE BOARD",
           editing_from_findings?L"Edit Your Finding":headings[link_step],
           editing_from_findings?L"Review your saved comparison. Save changes or return to My Findings.":hints[link_step]);
 if(link_step!=LINK_SAVED)wizard_steps();
 if(link_step==LINK_EVIDENCE){
  card(305,336,506,400,L"AVAILABLE RECORDS");
  for(size_t i=evidence_page*4;i<evidence_count() && i<evidence_page*4+4;i++){
   const TleEvidenceCard *item=evidence_at(i);
   select_row(326,407+(int)(i%4)*70,465,60,wide(item->title),evidence_chosen && evidence==(int)i,A_EVIDENCE_BASE+(int)i);
  }
  page_controls(evidence_page,evidence_count(),4,330,695,A_EPREV,A_ENEXT);
  card(835,336,573,400,L"SELECTED RECORD");
  if(e){
   HBITMAP image=!high_contrast?evidence_asset_bitmap(game.active_case->id,e->record.id):NULL;
   int visual=image && !evidence_text_mode && draw_evidence_asset(image,860,395,522,333);
   if(!visual){title(860,410,516,wide(e->title),24);body(860,470,516,246,wide(e->text),19,C_WHITE);}
   if(image && (visual || evidence_text_mode))button(1214,344,166,36,evidence_text_mode?L"VIEW PROP":L"VIEW TEXT",A_EVIDENCE_VIEW,0);
  }
  else body(860,418,516,160,L"Choose a record on the left. Look for a detail that can help check a suspect's account.",19,C_MUTED);
  button(305,803,260,52,L"BACK TO INTERVIEWS",A_SUSPECTS,0);
  if(wizard_can_advance())button(1079,803,330,52,L"COMPARE STATEMENT",A_WIZARD_NEXT,1);
  else toolbar_button(1079,805,330,L"COMPARE STATEMENT",A_WIZARD_NEXT,0);
 }else if(link_step==LINK_COMPARE){
  card(305,326,506,308,L"SELECTED RECORD");
  if(e){
   HBITMAP image=!high_contrast?evidence_asset_bitmap(game.active_case->id,e->record.id):NULL;
   int visual=image && !evidence_text_mode && draw_evidence_asset(image,329,385,458,241);
   if(!visual){body(329,389,458,31,wide(e->title),19,C_GOLD);body(329,427,458,197,wide(e->text),17,C_WHITE);}
   if(image && (visual || evidence_text_mode))button(621,334,166,36,evidence_text_mode?L"VIEW PROP":L"VIEW TEXT",A_EVIDENCE_VIEW,0);
  }
  card(835,326,573,308,L"CHOOSE A STATEMENT");
  for(size_t i=claim_page*4;i<claim_count() && i<claim_page*4+4;i++){
   const TleClaimCard *item=claim_at(i);
   select_row(851,388+(int)(i%4)*50,541,47,wide(item->text),statement_chosen && claim==(int)i,A_CLAIM_BASE+(int)i);
  }
  page_controls(claim_page,claim_count(),4,856,595,A_CPREV,A_CNEXT);
  if(!claim_count())body(856,408,526,110,L"Interview a suspect to collect a statement first.",17,C_MUTED);
  label(305,646,1104,L"WHAT DOES THIS RECORD SHOW?");
  const wchar_t *choices[]={L"Supports",L"Contradicts",L"Inconclusive"};
  for(int i=0;i<3;i++)select_row(305+i*371,674,362,60,choices[i],interpretation_chosen && interpretation==i,A_INTERPRET_BASE+i);
  button(305,803,280,52,editing_from_findings?L"BACK TO MY FINDINGS":L"BACK TO RECORDS",A_WIZARD_BACK,0);
  if(wizard_ready())button(1109,803,300,52,editing_from_findings?L"SAVE CHANGES":L"SAVE FINDING",A_SAVE_LINK,1);
  else toolbar_button(1109,805,300,editing_from_findings?L"SAVE CHANGES":L"SAVE FINDING",A_SAVE_LINK,0);
 }else{
  const TleEvidenceCard *saved_e=last_saved_valid?tle_case_evidence(game.active_case,last_saved_link.evidence_id,game.reveal_unlocked):NULL;
  const TleClaimCard *saved_c=last_saved_valid?tle_case_claim(game.active_case,last_saved_link.claim_id,game.reveal_unlocked):NULL;
  card(305,270,1104,464,L"FINDING SAVED / YOUR NEXT STEP");
  if(saved_e && saved_c){
   title(329,346,1056,wide(saved_e->title),25);
   body(329,410,1056,82,wide(saved_c->text),21,C_WHITE);
   status(329,510,305,interp_names[last_saved_link.interpretation],C_GOLD);
  }
  const TleSuspect *speaker=saved_c?tle_case_suspect(game.active_case,claim_speaker(saved_c)):NULL;
  wchar_t first[48],next[128];wcsncpy(first,speaker?wide(speaker->name):L"the suspect",47);first[47]=0;
  if(speaker){wchar_t *space=wcschr(first,L' ');if(space)*space=0;}
  swprintf(next,128,L"FOLLOW UP WITH %ls",first);
  for(wchar_t *ch=next;*ch;ch++)*ch=(wchar_t)towupper((wint_t)*ch);
  body(329,571,1056,78,intro_review_needed?L"Recheck the record and your interpretation before continuing.":intro_active()?L"Ask the suspect to explain the record. The response may lead to new information.":
       L"Discuss this record with the suspect, or keep investigating. Your finding is not a verdict.",19,C_WHITE);
  if(intro_review_needed)button(1050,803,359,52,L"RECHECK FINDING",A_REVISE_SAVED,1);
  else{
   if(!intro_active())button(305,803,360,52,can_accuse()?L"REVIEW FINDINGS":L"KEEP INVESTIGATING",can_accuse()?A_MANAGE:A_NEW_LINK,0);
   button(1000,803,409,52,next,A_ASK,1);
  }
 }
}
static void draw_legacy_suspects(void){
 const TleCaseContent *c=content();const TleSuspect *p=person();
 workspace(3,L"CASE FILE / INTERVIEWS",intro_active()?first_interview_title():L"Suspect Interviews",
  intro_active()?L"Start with the first account given to the investigators.":L"Choose a person, read their account, and check it against the records.");
 card(305,270,375,490,L"PERSON OF INTEREST");
 draw_portrait(418,343,147,160,p);
 title(328,526,331,p?wide(p->name):L"Select a suspect",26);
 body(329,568,327,36,p?wide(p->role):L"",17,C_MUTED);
 label(329,608,326,intro_active()?L"FIRST INTERVIEW":L"SELECT A SUSPECT");
 for(size_t i=0;i<c->suspect_count && i<3;i++){
  if(!intro_active() || c->suspects[i].id==first_suspect_id()){
   select_row(329,642+(int)i*38,326,34,wide(c->suspects[i].name),suspect==(int)i,A_SUSPECT_BASE+(int)i);
  }else{
   int row_y=642+(int)i*38;
   rect(329,row_y,326,34,C_PANEL,7);border(329,row_y,326,34,C_EDGE,7);
   centered_body(344,row_y,296,34,wide(c->suspects[i].name),15,0,C_MUTED);
  }
 }
 card(703,270,705,490,L"INTERVIEW RECORD");
 label(728,342,621,L"STATEMENTS ON FILE");
 int y=380;
 for(size_t i=0;i<c->claim_count;i++){
  const TleClaimCard *cl=&c->claims[i];
  if(p && claim_speaker(cl)==p->id && tle_case_claim(game.active_case,cl->record.id,game.reveal_unlocked)){
   body(729,y,642,95,wide(cl->text),18,C_WHITE);y+=104;
  }
 }
 if(intro_active()){
  line(730,594,649,C_EDGE);label(728,616,632,L"YOUR NEXT STEP");
  body(729,653,640,70,L"A statement is what someone says happened. A record can help you check it. Examine the first record next.",17,C_WHITE);
 }else{
  const TleDialogue *d=p?tle_case_dialogue(game.active_case,p->id):NULL;
  if(d)button(305,803,310,52,L"INTERVIEW NOTES",A_RESPONSE,0);
  if(!p)body(729,390,642,120,L"Select a suspect on the left to read their account. Then check that account against the records.",19,C_MUTED);
 }
 if(p)button(1030,803,379,52,intro_active()?first_record_action():L"COMPARE RECORDS",A_COMPARE_ACCOUNT,1);
 else toolbar_button(1030,803,379,L"COMPARE RECORDS",A_COMPARE_ACCOUNT,0);
}
static void draw_suspects(void){
 const TleCaseContent *c=content();const TleSuspect *p=person();
 if(!c->question_count){draw_legacy_suspects();return;}
 const TleInterviewQuestion *q=active_question>=0 && question_available((size_t)active_question) && p &&
  c->questions[active_question].dialogue.suspect_id==p->id?&c->questions[active_question]:NULL;
 workspace(3,L"CASE FILE / INTERVIEWS",intro_active()?first_interview_title():L"Suspect Interviews",
  intro_active()?L"Complete the initial questions, then compare the account with the first record.":L"Ask regular questions first. Saved findings unlock evidence-based follow-ups.");
 card(305,270,376,490,L"PERSON OF INTEREST");
 draw_portrait(329,342,328,196,p);
 title(329,554,328,p?wide(p->name):L"Select a suspect",26);
 body(329,592,328,34,p?wide(p->role):L"Choose someone below.",16,C_MUTED);
 line(329,630,328,C_EDGE);label(329,646,328,L"SWITCH SUSPECT");
 for(size_t i=0;i<c->suspect_count && i<3;i++){
  wchar_t name[48];wcsncpy(name,wide(c->suspects[i].name),47);name[47]=0;
  wchar_t *space=wcschr(name,L' ');if(space)*space=0;
  int x=329+(int)i*110,active=suspect==(int)i;
  int enabled=!intro_active() || c->suspects[i].id==first_suspect_id();
  rect(x,677,102,48,active?C_PANEL2:C_PANEL,7);border(x,677,102,48,active?C_GOLD:C_EDGE,7);
  button_caption(x,677,102,48,name,14,active,active?C_GOLD:C_MUTED);
  if(enabled)add_hit(x,677,102,48,A_SUSPECT_BASE+(int)i);
 }
 if(intro_active())body(329,734,328,20,L"More interviews unlock after the first lead.",12,C_MUTED);
 InterviewChoice choices[4];size_t total=interview_choices(p,0,NULL,0);
 if(interview_page*4>=total)interview_page=0;
 interview_choices(p,interview_page*4,choices,4);
 size_t shown=total>interview_page*4?total-interview_page*4:0;if(shown>4)shown=4;
 int expanded=total>2;
 int response_y=expanded?561:526;
 card(703,270,705,expanded?273:238,intro_active()?L"INITIAL INTERVIEW":L"INTERVIEW QUESTIONS");
 size_t regular_count=0,answered=interview_progress(p,&regular_count);
 wchar_t progress[80];swprintf(progress,80,L"%zu / %zu regular questions asked",answered,regular_count);
 if(p)text(1015,290,369,22,progress,12,1,answered==regular_count?C_MINT:C_MUTED,DT_RIGHT|DT_SINGLELINE);
 for(size_t i=0;i<shown;i++){
  wchar_t item[320];swprintf(item,320,L"%ls%ls%ls",choices[i].action>=A_TOPIC_BASE?L"FOLLOW-UP: ":L"",wide(choices[i].text),choices[i].asked?L"  \x2713":L"");
  int row_y=shown<=2?341+(int)i*73:334+(int)i*43;
  int row_h=shown<=2?62:40;
  select_row(726,row_y,659,row_h,item,choices[i].active,choices[i].action);
 }
 if(total>4)page_controls(interview_page,total,4,726,506,A_QPREV,A_QNEXT);
 if(!p)body(726,350,659,100,L"Choose a suspect to begin.",18,C_MUTED);
 else if(!shown)body(726,350,659,100,L"No questions are available yet.",18,C_MUTED);
 card(703,response_y,705,760-response_y,L"INTERVIEW RESPONSE");
 if(q){
  label(726,response_y+69,659,wide(p->name));
  body(726,response_y+99,659,expanded?54:85,wide(q->dialogue.response),expanded?17:21,C_WHITE);
  text(726,719,659,25,q->claim_id?L"STATEMENT COLLECTED":L"CONTEXT RECORDED",12,1,C_MINT,DT_LEFT|DT_SINGLELINE);
 }else body(726,response_y+72,659,90,L"Select a question to begin.",18,C_MUTED);
 int has_account=0;
 for(size_t i=0;p && i<c->claim_count;i++)if(claim_speaker(&c->claims[i])==p->id && claim_discovered(c->claims[i].record.id))has_account=1;
 int next_question=next_unasked_question(p);
 if(intro_active() && !initial_interview_complete()){
  if(next_question>=0)button(1050,803,359,52,answered?L"ASK NEXT QUESTION":L"ASK FIRST QUESTION",A_QUESTION_BASE+next_question,1);
  body(305,805,700,46,L"Complete the initial interview before comparing records.",15,C_MUTED);
 }else if(!intro_active() && next_question>=0){
  if(has_account)button(305,803,345,52,L"COMPARE RECORDS",A_COMPARE_ACCOUNT,0);
  button(1050,803,359,52,answered?L"ASK NEXT QUESTION":L"ASK FIRST QUESTION",A_QUESTION_BASE+next_question,1);
 }else if(can_accuse()){
  button(305,803,345,52,L"COMPARE RECORDS",A_COMPARE_ACCOUNT,0);
  button(1010,803,399,52,L"REVIEW FINDINGS",A_MANAGE,1);
 }else if(has_account)button(1050,803,359,52,intro_active()?(link_step==LINK_SAVED?L"VIEW SAVED FINDING":first_record_action()):L"COMPARE RECORDS",A_COMPARE_ACCOUNT,1);
 else if(p)toolbar_button(1010,805,399,L"ASK A QUESTION FIRST",A_COMPARE_ACCOUNT,0);
 else body(1010,807,399,40,L"Choose a person to start.",17,C_MUTED);
}
static void draw_response(void){
 const TleCaseContent *c=content();
 const TleSuspect *speaker=tle_case_suspect(game.active_case,dialogue_person_id);
 const TleDialogue *d=active_dialogue;
 int is_reveal=dialogue_is_reveal;
 const char *question=is_reveal?c->reveal->question:d?d->question:"Interview";
 const char *response=is_reveal?c->reveal->response:d?d->response:"No interview is recorded.";
 workspace(3,L"CASE FILE / INTERVIEW NOTES",is_reveal?L"A New Lead":L"Follow-up Interview",
  is_reveal?L"The account has changed. Check the later time window.":
            L"Review the response, then continue the investigation.");
 card(305,270,376,490,L"PERSON OF INTEREST");
 draw_portrait(329,342,328,196,speaker);
 title(329,554,328,speaker?wide(speaker->name):L"Interview",26);
 body(329,592,328,34,speaker?wide(speaker->role):L"",16,C_MUTED);
 text(329,665,328,24,L"INTERVIEW RECORDED",13,1,C_MINT,DT_LEFT|DT_SINGLELINE);
 card(703,270,705,490,L"INTERVIEW TRANSCRIPT");
 label(726,350,659,L"QUESTION");body(726,382,659,65,wide(question),18,C_WHITE);
 line(726,454,659,C_EDGE);label(726,480,659,L"RESPONSE");
 body(726,513,659,218,wide(response),18,C_WHITE);
 if(is_reveal){
  button(1010,793,399,49,L"MEET OTHER SUSPECTS",A_MEET_OTHERS,1);
 }else if(next_unasked_question(speaker)>=0){
  button(305,793,360,49,L"EXAMINE RECORDS",A_COMPARE_ACCOUNT,0);
  button(1010,793,399,49,L"FINISH INTERVIEW",A_SUSPECTS,1);
 }else if(next_unheard_suspect()){
  button(305,793,360,49,L"EXAMINE RECORDS",A_COMPARE_ACCOUNT,0);
  button(1010,793,399,49,L"NEXT INTERVIEW",A_MEET_OTHERS,1);
 }else if(can_accuse()){
  button(305,793,360,49,L"EXAMINE RECORDS",A_COMPARE_ACCOUNT,0);
  button(1010,793,399,49,L"REVIEW FINDINGS",A_MANAGE,1);
 }else{
  button(305,793,286,49,L"BACK TO INTERVIEWS",A_SUSPECTS,0);
  button(1010,793,399,49,L"EXAMINE RECORDS",A_COMPARE_ACCOUNT,1);
 }
}
static void draw_link_rows(int x,int y,int width){
 for(size_t i=link_page*4;i<game.link_count && i<link_page*4+4;i++){
  const TleLink *link=&game.links[i];wchar_t item[300];
  const TleEvidenceCard *e=tle_case_evidence(game.active_case,link->evidence_id,game.reveal_unlocked);
  const TleClaimCard *cl=tle_case_claim(game.active_case,link->claim_id,game.reveal_unlocked);
  const TleSuspect *p=cl?tle_case_suspect(game.active_case,claim_speaker(cl)):NULL;
  if(view==V_LINKS && cl)swprintf(item,300,L"%ls / %ls\n%ls",e?wide(e->title):L"Unavailable record",interp_names[link->interpretation],wide(cl->text));
  else swprintf(item,300,L"%ls%ls / %ls\n%ls",p?wide(p->name):L"Statement",cl && cl->record.kind==TLE_IDENTITY?L" (written)":cl && !cl->reveal_only?L" (initial)":L"",interp_names[link->interpretation],e?wide(e->title):L"Unavailable record");
  checkbox_row(x,y+(int)(i%4)*75,width,item,selected[i],A_LINK_BASE+(int)i);
 }
}
static void draw_links(void){
 workspace(2,L"CASE FILE / SAVED REASONING",L"My Findings",
  L"Review your comparisons. Select a finding to edit or remove.");
 int count=0;
 for(size_t i=0;i<game.link_count;i++)if(selected[i])count++;
 toolbar_button(1005,158,186,L"EDIT SELECTED",A_EDIT_LINK,count==1);
 toolbar_button(1207,158,202,L"REMOVE SELECTED",A_REMOVE,count>0);
 card(305,270,1104,444,L"SAVED FINDINGS");
 if(game.link_count)draw_link_rows(330,346,1054);
 else body(330,364,1000,80,L"No findings yet. Compare a record and statement on the Evidence Board.",20,C_MUTED);
 page_controls(link_page,game.link_count,4,330,671,A_LPREV,A_LNEXT);
 if(can_accuse()){
  if(!board_notice[0])body(305,730,1104,40,L"Review your comparisons. When ready, choose the links that explain your conclusion.",15,C_MUTED);
  button(305,781,360,52,L"EXAMINE RECORDS",A_NEW_LINK,0);
  button(1050,781,359,52,L"PREPARE ACCUSATION",A_ACCUSATION,1);
 }else{
  if(!board_notice[0])body(305,730,1104,40,wide(accusation_readiness_hint()),15,C_MUTED);
  button(305,781,277,52,L"BACK TO BOARD",A_ANALYSIS,0);
  button(1050,781,359,52,L"COMPARE ANOTHER RECORD",A_NEW_LINK,1);
 }
}
static void draw_accusation(void){
 const TleCaseContent *c=content();wchar_t msg[120];int count=0;
 workspace(4,L"CASE FILE / FINAL ARGUMENT",L"Submit Your Accusation",
  L"Choose a suspect and two or three findings to explain your argument.");
 card(305,268,489,443,L"STEP 01 / ACCUSED PERSON");
 for(size_t i=0;i<c->suspect_count && i<3;i++){
  wchar_t item[140];swprintf(item,140,L"%ls / %ls",wide(c->suspects[i].name),wide(c->suspects[i].role));
  int y=340+(int)i*77;
  select_row(326,y,371,65,item,suspect==(int)i,A_SUSPECT_BASE+(int)i);
  draw_portrait(710,y,60,65,&c->suspects[i]);
  add_hit(710,y,60,65,A_SUSPECT_BASE+(int)i);
 }
 label(326,590,435,L"BUILD YOUR ARGUMENT");
 body(326,617,435,84,game.active_case==&tle_after_hours?
  L"Choose three findings that reconstruct the incident timeline. Account for the other suspects, not just the person you accuse.":
  L"Choose links that explain the incident and support your accusation.",16,C_MUTED);
 card(812,268,596,443,L"STEP 02 / YOUR FINDINGS");
 if(game.link_count)draw_link_rows(835,343,549);
 else body(839,392,531,145,L"No evidence links yet. Open the Evidence Board to create your argument.",18,C_MUTED);
 page_controls(link_page,game.link_count,4,837,666,A_LPREV,A_LNEXT);
 for(size_t i=0;i<game.link_count;i++)if(selected[i])count++;
 rect(305,735,1103,105,C_PANEL2,10);label(328,752,770,L"BEFORE YOU SUBMIT");
 swprintf(msg,120,L"%d selected / Choose 2 or 3 findings. Review your reasoning before filing.",count);
 body(328,785,783,40,board_notice[0]?wide(board_notice):msg,16,board_notice[0]?C_MINT:C_MUTED);
 if(person() && count>=TLE_MIN_ARGUMENT_LINKS && count<=TLE_MAX_ARGUMENT_LINKS)
  button(1140,771,246,53,L"SUBMIT ACCUSATION",A_REPORT,1);
 else toolbar_button(1140,773,246,L"SUBMIT ACCUSATION",A_REPORT,0);
}
static void draw_report(void){
 const TleReportSnapshot *r=&game.report;
 const TleSuspect *p=tle_case_suspect(r->case_info,r->accused_id);
 const wchar_t *verdict=outcome_heading(r->outcome);
 workspace(5,L"CASE FILE / FINAL REPORT",L"Case Report",
  r->outcome==TLE_CORRECT_STRONG?L"Review the filed accusation, evidence assessment, and explanation. Save a text copy for your records.":
  L"Review your submitted links. The full explanation is available once the case closes.");
 shadow(305,270,1104,129,12,5);
 rect(305,270,1104,129,C_PANEL2,12);border(305,270,1104,129,C_GOLD,12);
 label(329,297,990,L"INVESTIGATION / ASSESSED");title(328,330,1030,verdict,29);
 card(305,425,488,338,L"FILED ACCUSATION");label(329,493,430,L"ACCUSED PERSON");
 title(328,526,440,p?wide(p->name):L"Unknown",27);label(329,584,431,L"SELECTED LINKS");
 for(size_t i=0;i<r->selected_count;i++){
  wchar_t item[160];const TleLink *l=&r->selected[i].selection;
  swprintf(item,160,L"C%d + E%d / %ls",l->claim_id,l->evidence_id,interp_names[l->interpretation]);
  body(329,620+(int)i*35,440,34,item,15,C_WHITE);
 }
 card(815,425,594,338,L"CASE ASSESSMENT / SCROLL TO READ");
 int length=tle_report_format(r,NULL,0);
 char *raw=length>=0?malloc((size_t)length+1):NULL;
 if(raw){
  tle_report_format(r,raw,(size_t)length+1);
  int n=MultiByteToWideChar(CP_UTF8,0,raw,-1,NULL,0);
  wchar_t *full=n>0?malloc((size_t)n*sizeof(*full)):NULL;
  if(full){
   MultiByteToWideChar(CP_UTF8,0,raw,-1,full,n);
   HGDIOBJ previous=SelectObject(dc,font(17,0,0));
   RECT measured={0,0,500,0};DrawTextW(dc,full,-1,&measured,DT_WORDBREAK|DT_CALCRECT|DT_NOPREFIX);
   report_max=measured.bottom>248?measured.bottom-248:0;
   if(report_scroll>report_max)report_scroll=report_max;
   if(report_scroll<0)report_scroll=0;
   int saved_dc=SaveDC(dc);IntersectClipRect(dc,840,493,1340,741);
   RECT area={840,493-report_scroll,1340,493-report_scroll+measured.bottom};
   SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color_for(C_WHITE));
   DrawTextW(dc,full,-1,&area,DT_WORDBREAK|DT_NOPREFIX);RestoreDC(dc,saved_dc);
   SelectObject(dc,previous);free(full);
  }
  free(raw);
 }
 button(1350,493,40,42,L"Up",A_RUP,0);button(1350,697,40,42,L"Dn",A_RDOWN,0);
 button(305,786,270,52,L"BACK TO OUTCOME",A_ENDING,0);
 button(805,786,292,52,L"SAVE REPORT (.txt)",A_EXPORT,0);
 button(1115,786,294,52,r->outcome==TLE_CORRECT_STRONG?L"RETURN TO ARCHIVE":L"CONTINUE INVESTIGATION",r->outcome==TLE_CORRECT_STRONG?A_CASES:A_RETRY,1);
}
/* Only a completed, accepted report can reveal the final determination. */
static const TleSuspect *closed_subject(void){
 const TleReportSnapshot *r=&game.report;
 if(!game.report_ready || r->outcome!=TLE_CORRECT_STRONG)return NULL;
 return tle_case_suspect(r->case_info,r->accused_id);
}
/* Read ending data from the accepted snapshot, never an unfinished theory. */
static const TleCaseEnding *accepted_ending(void){
 if(!closed_subject())return NULL;
 return game.report.case_info->content->ending;
}
static int ending_is_closed(void){
 const TleCaseEnding *e=accepted_ending();
 return closed_subject() && (!e || ending_step>e->beat_count);
}
static void settle_stamp(void){
 KillTimer(hwnd,STAMP_TIMER);stamp_progress=100;
 if(ending_is_closed() && !high_contrast){
  stamp_progress=0;if(!SetTimer(hwnd,STAMP_TIMER,16,NULL))stamp_progress=100;
 }
}
static size_t resolved_count(void){
 size_t n=0;for(size_t i=0;i<tle_case_count() && i<3;i++)if(completed_cases&(1u<<i))n++;
 return n;
}
static void ending_texture(void){
 if(high_contrast)return;
 /* A barely visible ledger pattern, confined to the stamp area. */
 int saved=SaveDC(dc);if(!saved)return;
 IntersectClipRect(dc,286,152,1154,282);
 HPEN pen=CreatePen(PS_SOLID,1,RGB(26,33,34));
 HGDIOBJ old=SelectObject(dc,pen);
 for(int x=286;x<1350;x+=27){MoveToEx(dc,x,152,NULL);LineTo(dc,x-104,282);}
 SelectObject(dc,old);DeleteObject(pen);RestoreDC(dc,saved);
}
static void draw_stamp(void){
 /* One short settling motion on a new successful submission. Returning from
    the report does not replay it. The stamp remains visible throughout. */
 float remaining=(100-stamp_progress)/100.0f;
 float zoom=1.0f+0.10f*remaining;
 int y=218-(int)(12*remaining);
 int saved=SaveDC(dc),transformed=0;
 if(saved && SetGraphicsMode(dc,GM_ADVANCED)){
  XFORM xf={0.994522f*zoom,-0.104528f*zoom,0.104528f*zoom,0.994522f*zoom,720.0f,(FLOAT)y};
  transformed=SetWorldTransform(dc,&xf)!=0;
 }
 if(!transformed && saved){RestoreDC(dc,saved);saved=0;}
 int x=transformed?0:720;int cy=transformed?0:y;
 border(x-230,cy-51,460,102,C_GOLD,5);
 border(x-222,cy-43,444,86,C_GOLD,3);
 text(x-216,cy-36,432,47,L"CASE CLOSED",36,1,C_GOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 text(x-216,cy+14,432,24,L"CAMPUS RECORDS OFFICE",12,1,C_GOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 if(saved)RestoreDC(dc,saved);
}
static void ending_body(int x,int y,int w,int h,const wchar_t *s,int size,COLORREF color);
static void draw_closed_ending(void){
 const TleSuspect *p=closed_subject();const TleCaseContent *c=content();
 size_t count=resolved_count(),total=tle_case_count();if(total>3)total=3;
 ending_texture();draw_stamp();
 text(218,291,1004,56,L"The truth is on record.",42,1,C_WHITE,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
#if TLE_FEATURE_TIMER
 TleFeatureContext timer_context={hwnd,&game,session_id,started_ms,apply_display};
 uint64_t elapsed=0;tle_timer_snapshot(&timer_context,&elapsed,NULL);
 wchar_t completion[120];uint64_t seconds=elapsed/1000;
 swprintf(completion,120,L"Investigation completed in %llum %02llus",
          (unsigned long long)(seconds/60),(unsigned long long)(seconds%60));
 text(218,350,1004,26,completion,16,1,C_MINT,DT_CENTER|DT_SINGLELINE);
#else
 text(218,350,1004,26,L"INVESTIGATION COMPLETE / FINDINGS ACCEPTED",14,1,C_MINT,DT_CENTER|DT_SINGLELINE);
#endif
 card(218,391,1004,264,L"FINAL DETERMINATION");
 draw_portrait(243,465,128,140,p);
 text(390,466,290,43,p?wide(p->name):L"Accused person",26,1,C_WHITE,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
 body(390,515,290,42,p?wide(p->role):L"",16,C_MUTED);
 body(390,563,290,60,L"Responsible for the incident",17,C_GOLD);
 rect(693,461,1,164,C_EDGE,0);
 label(717,465,477,L"CASE RESOLUTION");
 const TleCaseEnding *ending=accepted_ending();
 const wchar_t *story=ending?wide(ending->resolution):
  c && c->epilogue?wide(c->epilogue):L"Your findings have been accepted. The case file is closed and returned to the archive.";
 ending_body(717,493,477,145,story,16,C_WHITE);
 wchar_t progress[96];swprintf(progress,96,L"%zu OF %zu CASES RESOLVED",count,total);
 text(218,671,1004,24,progress,14,1,C_GOLD,DT_CENTER|DT_SINGLELINE);
 for(size_t i=0;i<total;i++){
  int w=170,gap=12,x=720-((int)total*w+((int)total-1)*gap)/2+(int)i*(w+gap);
  int done=(completed_cases&(1u<<i))!=0;wchar_t item[64];
  swprintf(item,64,L"CASE %03d / %ls",tle_case_at(i)->id,done?L"CLOSED":L"OPEN");
  rect(x,702,w,38,done?C_PANEL2:C_PANEL,7);border(x,702,w,38,done?C_MINT:C_EDGE,7);
  text(x+7,702,w-14,38,item,12,1,done?C_MINT:C_MUTED,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 }
 text(218,748,1004,25,count==total?L"Every file has found its answer.":L"One truth uncovered. The archive awaits.",15,0,C_MUTED,DT_CENTER|DT_SINGLELINE);
 button(218,781,267,52,L"VIEW CASE REPORT",A_OPEN_REPORT,0);
 if(ending)button(509,781,373,52,L"REVIEW THE RECONSTRUCTION",A_ENDING_REPLAY,0);
 button(906,781,316,52,L"RETURN TO ARCHIVE",A_CASES,1);
}
/* Keep the short ending scenes inside their panels at every display setting. */
static int ending_text_size(const wchar_t *s,int width,int height,int preferred){
 for(int size=preferred;size>=14;size--){
  RECT measured={0,0,width,0};HGDIOBJ old=SelectObject(dc,font(size,0,0));
  DrawTextW(dc,s,-1,&measured,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT);
  SelectObject(dc,old);
  if(measured.bottom<=height)return size;
 }
 return 14;
}
static void ending_body(int x,int y,int w,int h,const wchar_t *s,int size,COLORREF color){
 body(x,y,w,h,s,ending_text_size(s,w,h,size),color);
}
static void draw_reconstruction(const TleCaseEnding *e){
 wchar_t progress[80];
 swprintf(progress,80,L"FINDINGS ACCEPTED / %zu OF %zu",ending_step+1,e->beat_count+1);
 label(218,189,1004,progress);
 if(ending_step<e->beat_count){
  const TleEndingBeat *beat=&e->beats[ending_step];
  title(215,238,1010,wide(beat->title),35);
  card(218,328,1004,385,L"RECONSTRUCTING THE NIGHT");
  status(247,406,300,wide(beat->time),C_GOLD);
  ending_body(247,467,939,174,wide(beat->text),21,C_WHITE);
  body(247,655,939,40,wide(beat->sources),14,C_MINT);
 }else{
  const TleSuspect *p=closed_subject();
  title(215,238,1010,L"One last question.",40);
  card(218,328,1004,385,L"FINAL INTERVIEW / AFTER THE DEDUCTION");
  draw_portrait(243,404,150,191,p);
  body(243,614,160,70,p?wide(p->name):L"",20,C_GOLD);
  label(428,400,754,L"YOUR QUESTION");
  ending_body(428,431,754,88,wide(e->question),18,C_WHITE);
  label(428,536,754,L"RECORDED RESPONSE");
  ending_body(428,567,754,128,wide(e->response),19,C_WHITE);
 }
 if(ending_step)button(218,769,180,52,L"BACK",A_ENDING_BACK,0);
 button(423,769,267,52,L"VIEW CASE REPORT",A_OPEN_REPORT,0);
 button(906,769,316,52,ending_step==e->beat_count?L"CLOSE THE CASE FILE":
  ending_step+1==e->beat_count?L"HEAR THE FINAL RESPONSE":L"CONTINUE",A_ENDING_NEXT,1);
}
static void draw_ending(void){
 const TleReportSnapshot *r=&game.report;
 rect(0,0,W,H,C_BG,0);header(case_heading());
 label(92,126,1160,L"CAMPUS RECORDS OFFICE / INVESTIGATION OUTCOME");
 if(r->outcome==TLE_CORRECT_STRONG && game.report_ready){
  const TleCaseEnding *e=accepted_ending();
  if(e && !ending_is_closed())draw_reconstruction(e);else draw_closed_ending();
  footer();return;
 }
 /* Identical public presentation for both unsuccessful outcomes. */
 title(90,169,1200,outcome_heading(r->outcome),43);
 body(94,236,1240,44,L"The office cannot close the file on this argument.",18,C_MUTED);
 card(218,306,1004,423,L"MEMORANDUM / FINAL REVIEW");
 status(247,386,300,L"FURTHER REVIEW REQUIRED",C_GOLD);
 body(247,442,938,270,open_case_guidance(),19,C_WHITE);
 button(218,769,267,52,L"VIEW CASE REPORT",A_OPEN_REPORT,0);
 button(906,769,316,52,L"CONTINUE INVESTIGATION",A_RETRY,1);
 footer();
}
static void draw_help(void){
  rect(0,0,W,H,C_BG,0);header(L"FIELD GUIDE / QUICK REFERENCE");
  label(94,131,720,L"INVESTIGATION PROCEDURE");
  title(91,169,1170,L"Follow the evidence.",41);
  body(95,226,1190,60,L"A quick guide to the selection-based game. No free-text answers are required.",17,C_MUTED);
  const wchar_t* st[]={L"01 / INTERVIEW",L"02 / INVESTIGATE",L"03 / FOLLOW UP",L"04 / DEDUCE"};
  const wchar_t* desc[]={
    L"Finish the initial interview. Regular questions collect statements and context.",
    L"Choose a record and compare it with a statement. Save your finding.",
    L"Save a finding, then return to the suspect for an evidence-based follow-up.",
    L"Choose a suspect and use two or three findings to support your claim."
  };
  for(int i=0;i<4;i++){
    int x=92+(i%2)*634,y=315+(i/2)*191;
    card(x,y,607,164,st[i]);
    body(x+24,y+83,555,64,desc[i],18,C_WHITE);
  }
  body(95,733,1140,41,L"A name is not enough. Back your accusation with evidence.",15,C_MUTED);
  button(941,790,209,51,L"RETURN TO MENU",A_MENU,0);
  button(1169,790,176,51,L"CONTINUE",A_START,1);
  footer();
}
static void draw_unavailable(void){
  rect(0,0,W,H,C_BG,0);header(L"ARCHIVE / IN DEVELOPMENT");
  title(102,170,1110,L"Case File Not Yet Available",42);
  card(248,292,940,389,L"UNSEALED CASE FILE / COMING SOON");
  title(298,382,834,L"This file remains closed.",33);
  body(300,477,819,135,
      L"This case is still being prepared. Return to the archive and choose an available investigation.",19,C_MUTED);
  button(888,781,299,52,L"BACK TO CASES",A_CASES,1);
  footer();
}


static void refresh(void){hot=-1;InvalidateRect(hwnd,NULL,FALSE);}
static void change_view(enum View next){
 if(next==V_STORY && !story_preview())next=V_BRIEF;
 if(story_preview() && ((next>=V_ARCHIVE && next<=V_REPORT) || next==V_LINKS || next==V_ENDING))next=V_BRIEF;
 if(next==V_ARCHIVE)next=V_ANALYSIS;
 if(next==V_ACCUSATION && !can_accuse()){
  notice(accusation_readiness_hint());next=V_ANALYSIS;
 }
 if((next==V_ANALYSIS || next==V_LINKS) && content() && !initial_interview_complete()){
  for(size_t i=0;i<content()->suspect_count;i++)if(content()->suspects[i].id==first_suspect_id())suspect=(int)i;
  notice("Finish the initial interview before examining records.");next=V_SUSPECTS;
 }
 if(next>=V_BRIEF && next<=V_REPORT && !content() && !(next==V_BRIEF && story_preview()))next=V_CASES;
 if((next==V_LINKS || next==V_ENDING) && !content())next=V_CASES;
 if((next==V_REPORT || next==V_ENDING) && !game.report_ready){
  notice("Submit a fresh accusation before opening the Case Report.");
  return;
 }
 if(view==V_FOLDER_OPEN && next!=V_FOLDER_OPEN)KillTimer(hwnd,FOLDER_TIMER);
 if(view==V_ENDING && next!=V_ENDING){KillTimer(hwnd,STAMP_TIMER);stamp_progress=100;}
 view=next;keyboard_focus=-1;
 if(next!=V_FOLDER_OPEN)folder_progress=100;
 if(next==V_HOME)game.screen=TLE_MENU;
 else if(next==V_CASES)game.screen=TLE_ARCHIVE;
 else if(next==V_BRIEF || next==V_STORY)game.screen=TLE_BRIEFING;
 else if(next==V_ACCUSATION)game.screen=TLE_ARGUMENT;
 else if(next==V_REPORT || next==V_ENDING)game.screen=TLE_REPORT;
 else if((next>=V_ARCHIVE && next<=V_RESPONSE) || next==V_LINKS)game.screen=TLE_INVESTIGATION;
 else game.screen=TLE_ASSIGNMENT;
 if(next==V_ANALYSIS){
  if(intro_active() && !statement_chosen && !game.link_count){
   const TleCaseContent *c=content();
   for(size_t i=0;i<claim_count();i++)if(claim_at(i)->record.id==c->guide->first_claim_id){claim=(int)i;statement_chosen=1;break;}
  }
  evidence_page=(size_t)evidence/4;claim_page=(size_t)claim/4;
 }
 if(next==V_LINKS || next==V_ACCUSATION)link_page=0;
 if(next==V_ACCUSATION){board_notice[0]=0;suspect=-1;for(size_t i=0;i<TLE_MAX_LINKS;i++)selected[i]=0;}
 refresh();
}
/* A small version of the intro memorandum: cream paper, red margin and ink
   lines. Draw at icon size rather than shrinking unreadable document text. */
static HICON memorandum_window_icon(int size){
 if(size<1)return NULL;
 HDC screen=GetDC(NULL),target=NULL,mask_dc=NULL;
 HBITMAP color=NULL,mask=NULL;HICON icon=NULL;
 if(!screen)return NULL;
 target=CreateCompatibleDC(screen);mask_dc=CreateCompatibleDC(screen);
 color=CreateCompatibleBitmap(screen,size,size);mask=CreateBitmap(size,size,1,1,NULL);
 if(target && mask_dc && color && mask){
  HGDIOBJ old_target=SelectObject(target,color),old_mask=SelectObject(mask_dc,mask);
  if(old_target && old_target!=HGDI_ERROR && old_mask && old_mask!=HGDI_ERROR){
   PatBlt(target,0,0,size,size,BLACKNESS);PatBlt(mask_dc,0,0,size,size,WHITENESS);
   SetMapMode(target,MM_ANISOTROPIC);SetWindowExtEx(target,32,32,NULL);SetViewportExtEx(target,size,size,NULL);
   SetMapMode(mask_dc,MM_ANISOTROPIC);SetWindowExtEx(mask_dc,32,32,NULL);SetViewportExtEx(mask_dc,size,size,NULL);
   RECT paper={5,2,27,30};
   HBRUSH brush=CreateSolidBrush(C_PAPER);FillRect(target,&paper,brush);DeleteObject(brush);
   FillRect(mask_dc,&paper,(HBRUSH)GetStockObject(BLACK_BRUSH));
   RECT margin={5,2,8,30};brush=CreateSolidBrush(RGB(174,111,90));FillRect(target,&margin,brush);DeleteObject(brush);
   brush=CreateSolidBrush(C_INK);
   RECT heading={11,7,24,10},line1={11,14,24,16},line2={11,19,24,21},line3={11,24,21,26};
   FillRect(target,&heading,brush);FillRect(target,&line1,brush);FillRect(target,&line2,brush);FillRect(target,&line3,brush);DeleteObject(brush);
   ICONINFO icon_info={0};icon_info.fIcon=TRUE;icon_info.hbmColor=color;icon_info.hbmMask=mask;
   icon=CreateIconIndirect(&icon_info);
  }
  if(old_target && old_target!=HGDI_ERROR)SelectObject(target,old_target);
  if(old_mask && old_mask!=HGDI_ERROR)SelectObject(mask_dc,old_mask);
 }
 if(color)DeleteObject(color);
 if(mask)DeleteObject(mask);
 if(target)DeleteDC(target);
 if(mask_dc)DeleteDC(mask_dc);
 ReleaseDC(NULL,screen);return icon;
}
static void set_game_icons(HWND window){
 game_small_icon=memorandum_window_icon(GetSystemMetrics(SM_CXSMICON));
 game_large_icon=memorandum_window_icon(GetSystemMetrics(SM_CXICON));
 if(game_small_icon)SendMessageW(window,WM_SETICON,ICON_SMALL,(LPARAM)game_small_icon);
 if(game_large_icon)SendMessageW(window,WM_SETICON,ICON_BIG,(LPARAM)game_large_icon);
}

/* Keep the native caption buttons, resizing and window snapping. Older
   Windows versions may ignore unsupported DWM color attributes. */
static void style_title_bar(HWND window){
 if(!window)return;
 typedef HRESULT (WINAPI *SetAttributeProc)(HWND,DWORD,LPCVOID,DWORD);
 HMODULE module=LoadLibraryW(L"dwmapi.dll");
 if(!module)return;
 FARPROC entry=GetProcAddress(module,"DwmSetWindowAttribute");
 SetAttributeProc set_attribute=NULL;
 if(entry)memcpy(&set_attribute,&entry,sizeof(set_attribute));
 if(set_attribute){
  BOOL dark=TRUE;
  COLORREF caption=high_contrast?RGB(0,0,0):C_TOP;
  COLORREF foreground=high_contrast?RGB(255,255,255):C_WHITE;
  COLORREF edge=high_contrast?RGB(255,255,255):C_EDGE;
  set_attribute(window,20,&dark,sizeof(dark)); /* DWMWA_USE_IMMERSIVE_DARK_MODE */
  set_attribute(window,35,&caption,sizeof(caption)); /* DWMWA_CAPTION_COLOR */
  set_attribute(window,36,&foreground,sizeof(foreground)); /* DWMWA_TEXT_COLOR */
  set_attribute(window,34,&edge,sizeof(edge)); /* DWMWA_BORDER_COLOR */
 }
 FreeLibrary(module);
}

static void apply_display(int size,int contrast){
 display_size=size<14?14:size>22?22:size;high_contrast=contrast!=0;
 style_title_bar(hwnd);
 for(int a=0;a<2;a++)for(int b=0;b<2;b++)for(int i=0;i<101;i++){
  if(fonts[a][b][i]){DeleteObject(fonts[a][b][i]);fonts[a][b][i]=NULL;}
 }
 refresh();
}
static void animate_folder(void){
 change_view(V_FOLDER_OPEN);folder_progress=0;SetTimer(hwnd,FOLDER_TIMER,16,NULL);refresh();
}
static void save_report(void){
 char path[MAX_PATH]="case-report.txt",error[200];OPENFILENAMEA dialog={0};
 dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=hwnd;dialog.lpstrFile=path;dialog.nMaxFile=sizeof(path);
 dialog.lpstrFilter="Text reports (*.txt)\0*.txt\0All files\0*.*\0";dialog.lpstrDefExt="txt";
 dialog.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetSaveFileNameA(&dialog)){
  if(CommDlgExtendedError())MessageBoxW(hwnd,L"The save dialog could not open.",L"Save Report",MB_OK|MB_ICONERROR);
  return;
 }
 if(tle_report_save(&game,path,error,sizeof(error)))MessageBoxW(hwnd,L"Case Report saved.",L"Save Report",MB_OK);
 else MessageBoxW(hwnd,wide(error),L"Save Report",MB_OK|MB_ICONERROR);
}
static int store_link(void){
 const TleClaimCard *c=claim_at((size_t)claim);const TleEvidenceCard *e=evidence_at((size_t)evidence);
 if(!c || !e || !tle_game_put_link(&game,(TleLink){c->record.id,e->record.id,interpretation})){
  notice("Choose available records. If the list is full, remove a stored link first.");
  return 0;
 }
 return 1;
}
static void wizard_reset(void){
 editing_from_findings=0;
 evidence_text_mode=0;
 link_step=LINK_EVIDENCE;evidence_chosen=statement_chosen=interpretation_chosen=0;last_saved_valid=0;intro_review_needed=0;keyboard_focus=-1;
 evidence=claim=0;interpretation=TLE_CONTRADICTS;evidence_page=claim_page=0;
 notice("");
}
static int wizard_next(void){
 if(!wizard_can_advance())return 0;
 link_step++;keyboard_focus=-1;return 1;
}
static int wizard_save(void){
 if(link_step!=LINK_COMPARE || !wizard_ready())return 0;
 if(!store_link())return 0;
 const TleClaimCard *c=claim_at((size_t)claim);
 const TleEvidenceCard *e=evidence_at((size_t)evidence);
 last_saved_link=(TleLink){c->record.id,e->record.id,interpretation};
 last_saved_valid=1;link_step=LINK_SAVED;keyboard_focus=-1;
 intro_review_needed=0;notice("");
 if(editing_from_findings){editing_from_findings=0;change_view(V_LINKS);notice("Finding updated.");}
 return 1;
}
static int32_t followup_person_id(void){
 const TleCaseContent *c=content();
 if(!c || !c->reveal || !c->reveal->required_count)return 0;
 const TleClaimCard *cl=tle_case_claim(game.active_case,c->reveal->required_links[0].claim_id,game.reveal_unlocked);
 return cl?claim_speaker(cl):0;
}
static void request_followup(void){
 if(!initial_interview_complete()){change_view(V_ANALYSIS);return;}
 const TleClaimCard *old_claim=claim_at((size_t)claim);
 const TleEvidenceCard *old_evidence=evidence_at((size_t)evidence);
 int32_t old_cid=old_claim?old_claim->record.id:0,old_eid=old_evidence?old_evidence->record.id:0;
 if(tle_game_try_reveal(&game)==TLE_ACTION_OK){
  for(size_t i=0;i<claim_count();i++)if(claim_at(i)->record.id==old_cid)claim=(int)i;
  for(size_t i=0;i<evidence_count();i++)if(evidence_at(i)->record.id==old_eid)evidence=(int)i;
  dialogue_person_id=followup_person_id();active_dialogue=NULL;dialogue_is_reveal=1;
  for(size_t i=0;i<content()->suspect_count;i++)if(content()->suspects[i].id==dialogue_person_id)suspect=(int)i;
  notice("");change_view(V_RESPONSE);
 }else notice("No follow-up yet. Does the record agree with the statement, or conflict with it?");
}
static void ask_saved_link(void){
 if(!last_saved_valid || link_step!=LINK_SAVED)return;
 const TleCaseContent *c=content();
 if(!c)return;
 /* The initial reveal may only be requested by its own pair, never a later link. */
 if(c->reveal)for(size_t i=0;i<c->reveal->required_count;i++){
  const TleRequiredLink *required=&c->reveal->required_links[i];
  if(last_saved_link.claim_id==required->claim_id && last_saved_link.evidence_id==required->evidence_id){
   if(intro_active()){
    if(last_saved_link.interpretation!=required->interpretation){intro_review_needed=1;notice("Read the statement and the record again. Do they agree?");return;}
    request_followup();return;
   }
   if(c->reveal && game.reveal_unlocked){
    dialogue_person_id=followup_person_id();active_dialogue=NULL;dialogue_is_reveal=1;
    notice("");change_view(V_RESPONSE);return;
   }
  }
 }
 const TleLinkDialogue *topic=tle_case_link_dialogue(game.active_case,last_saved_link.claim_id,last_saved_link.evidence_id);
 if(!topic){
  active_dialogue=NULL;dialogue_is_reveal=0;
  const TleClaimCard *cl=tle_case_claim(game.active_case,last_saved_link.claim_id,game.reveal_unlocked);
  if(cl){
   int32_t speaker=claim_speaker(cl);
   for(size_t i=0;i<c->suspect_count;i++)if(c->suspects[i].id==speaker)suspect=(int)i;
  }
  active_question=-1;notice("The finding is filed. Ask a question or compare another record.");change_view(V_SUSPECTS);return;
 }
 /* Interviews concern the record itself; later dialogue does not grade the player's interpretation. */
 dialogue_person_id=topic->dialogue.suspect_id;active_dialogue=&topic->dialogue;dialogue_is_reveal=0;
 for(size_t i=0;i<c->suspect_count;i++)if(c->suspects[i].id==dialogue_person_id)suspect=(int)i;
 notice("");change_view(V_RESPONSE);
}
static void action(int a){
#if TLE_FEATURE_DISPLAY
 if(display_open){
  if(a==A_DISPLAY_X || a==A_DISPLAY_CANCEL){display_open=display_dropdown=0;keyboard_focus=-1;}
  else if(a==A_DISPLAY_APPLY){
   TleFeatureContext context={hwnd,&game,session_id,started_ms,apply_display};
   if(tle_display_apply(&context,&display_draft)){display_open=display_dropdown=0;keyboard_focus=-1;}
  }else if(a==A_DISPLAY_DEFAULTS){tle_display_defaults(&display_draft);display_dropdown=0;}
  else if(a==A_DISPLAY_CONTRAST){display_draft.high_contrast=!display_draft.high_contrast;display_dropdown=0;}
  else if(a==A_DISPLAY_SIZE)display_dropdown=!display_dropdown;
  else if(a>=A_DISPLAY_SMALL && a<=A_DISPLAY_LARGE){display_draft.text_size=14+4*(a-A_DISPLAY_SMALL);display_dropdown=0;}
  else if(a>=A_DISPLAY_PIXEL_BASE && a<A_DISPLAY_PIXEL_BASE+9){display_draft.text_size=14+a-A_DISPLAY_PIXEL_BASE;display_dropdown=0;}
  refresh();return;
 }
#endif
 if(hint_open){
  if(a==A_HINT_CLOSE || a==A_HINT_X){hint_open=0;keyboard_focus=-1;refresh();}
  return;
 }
 if(a>=A_CASE_BASE && a<A_CASE_BASE+1000){
  size_t i=(size_t)(a-A_CASE_BASE);const TleCaseInfo *c=tle_case_at(i);char error[200];
  if(!c){change_view(V_UNAVAILABLE);return;}
  TleCaseStatus readiness=tle_case_validate(c,error,sizeof(error));
  if(readiness!=TLE_CASE_READY && !(readiness==TLE_CASE_PENDING && c->story)){change_view(V_UNAVAILABLE);return;}
  if(!tle_game_select_case(&game,i))return;
  wizard_reset();suspect=0;last_saved_valid=0;answered_questions=0;active_question=-1;interview_page=0;
  story_person=0;story_question=-1;ending_step=0;
  evidence_page=claim_page=link_page=0;report_scroll=0;
  for(size_t j=0;j<TLE_MAX_LINKS;j++)selected[j]=0;
  dialogue_person_id=0;active_dialogue=NULL;dialogue_is_reveal=0;notice("");
  ++session_id;started_ms=0;change_view(V_BRIEF);return;
 }
 if(story_preview() && (view==V_BRIEF || view==V_STORY)){
  const TleCaseStory *s=story_preview();const TleSuspect *p=story_suspect();
  if(view==V_STORY && a>=A_STORY_PERSON_BASE && a<A_STORY_PERSON_BASE+3){
   size_t i=(size_t)(a-A_STORY_PERSON_BASE);
   if(i<s->suspect_count && i!=story_person){story_person=i;story_question=-1;}refresh();return;
  }
  if(view==V_STORY && a>=A_STORY_QUESTION_BASE && a<A_STORY_QUESTION_BASE+TLE_MAX_INTERVIEW_QUESTIONS){
   size_t i=(size_t)(a-A_STORY_QUESTION_BASE);
   if(p && i<s->interview_count && s->interviews[i].suspect_id==p->id)story_question=(int)i;
   refresh();return;
  }
  if(a==A_INVESTIGATE){change_view(V_STORY);return;}
  if(a!=A_BRIEF && a!=A_CASES && a!=A_MENU)return;
 }
 if(a>=A_QUESTION_BASE && a<A_QUESTION_BASE+TLE_MAX_INTERVIEW_QUESTIONS){
  size_t i=(size_t)(a-A_QUESTION_BASE);
  if(view!=V_SUSPECTS || !person() || !question_available(i) || content()->questions[i].dialogue.suspect_id!=person()->id)return;
  const TleClaimCard *old=statement_chosen?claim_at((size_t)claim):NULL;
  int32_t old_id=old?old->record.id:0;
  answered_questions|=UINT64_C(1)<<i;active_question=(int)i;
  /* Visible statement indices can shift when a new answer is collected. */
  if(old_id)for(size_t j=0;j<claim_count();j++)if(claim_at(j)->record.id==old_id){claim=(int)j;claim_page=j/4;break;}
  notice("");return;
 }
 if(a>=A_TOPIC_BASE && a<A_TOPIC_BASE+1000){
  size_t i=(size_t)(a-A_TOPIC_BASE);
  if(view!=V_SUSPECTS || !person() || !topic_available(i) || content()->link_dialogues[i].dialogue.suspect_id!=person()->id)return;
  active_dialogue=&content()->link_dialogues[i].dialogue;dialogue_person_id=person()->id;dialogue_is_reveal=0;
  notice("");change_view(V_RESPONSE);return;
 }
 if(a>=A_LINK_BASE && a<A_LINK_BASE+TLE_MAX_LINKS){
  size_t i=(size_t)(a-A_LINK_BASE);if(i<game.link_count)selected[i]=!selected[i];
  if(view==V_ACCUSATION)board_notice[0]=0;
  refresh();return;
 }
 if(a>=A_SUSPECT_BASE && a<A_SUSPECT_BASE+1000){
  int i=a-A_SUSPECT_BASE;
  if(content() && (size_t)i<content()->suspect_count){
   if(intro_active() && content()->suspects[i].id!=first_suspect_id()){
    notice("Finish the initial interview and follow-up before meeting the others.");return;
   }
   if(suspect!=i){active_question=-1;interview_page=0;}
   suspect=i;notice("");
  }
  refresh();return;
 }
 if(a>=A_INTERPRET_BASE && a<A_INTERPRET_BASE+3){interpretation=a-A_INTERPRET_BASE;interpretation_chosen=1;refresh();return;}
 if(a>=A_CLAIM_BASE && a<A_CLAIM_BASE+1000){
  int i=a-A_CLAIM_BASE;if(claim_at((size_t)i)){if(!statement_chosen || claim!=i)interpretation_chosen=0;claim=i;statement_chosen=1;}refresh();return;
 }
 if(a>=A_EVIDENCE_BASE && a<A_EVIDENCE_BASE+1000){
  int i=a-A_EVIDENCE_BASE;if(evidence_at((size_t)i)){if(!evidence_chosen || evidence!=i)interpretation_chosen=0;evidence=i;evidence_chosen=1;}refresh();return;
 }
 if(a>=A_SEARCH && a<=A_TIMER){
  TleFeatureContext context={hwnd,&game,session_id,started_ms,apply_display};
  if(a==A_SEARCH)tle_feature_search(&context);
  if(a==A_NOTEBOOK)tle_feature_notebook(&context);
  if(a==A_DISPLAY){
#if TLE_FEATURE_DISPLAY
   tle_display_begin(&display_draft);display_open=1;display_dropdown=0;keyboard_focus=-1;refresh();
#else
   tle_feature_display(&context);
#endif
  }
  if(a==A_TIMER)tle_feature_timer(&context);
  return;
 }
 switch(a){
#if TLE_FEATURE_TIMER
 case A_TIMER_PAUSE:{
  TleFeatureContext context={hwnd,&game,session_id,started_ms,apply_display};
  tle_timer_toggle_pause(&context);refresh();break;
 }
#endif
 case A_START:change_view(V_FOLDER_CLOSED);break;
 case A_MENU:change_view(V_HOME);break;
 case A_FOLDER_OPEN:animate_folder();break;
 case A_FOLDER_CLOSE:change_view(V_FOLDER_CLOSED);break;
 case A_READ_MEMO:change_view(V_MEMO);break;
 case A_CASES:change_view(V_CASES);break;
 case A_BRIEF:change_view(V_BRIEF);break;
 case A_INVESTIGATE:
  if(!started_ms)started_ms=GetTickCount64();
  if(intro_active())for(size_t i=0;i<content()->suspect_count;i++)if(content()->suspects[i].id==first_suspect_id())suspect=(int)i;
  notice("");change_view(V_SUSPECTS);break;
 case A_MEET_OTHERS:if(intro_active()){action(A_INVESTIGATE);break;}suspect=-1;active_question=-1;interview_page=0;notice("");change_view(V_SUSPECTS);break;
 case A_COMPARE_ACCOUNT:
  if(!initial_interview_complete()){change_view(V_ANALYSIS);break;}
  if(link_step==LINK_SAVED && intro_active()){notice("");change_view(V_ANALYSIS);break;}
  if(link_step==LINK_SAVED)wizard_reset();
  if(view==V_SUSPECTS && !statement_chosen && person()){
   int32_t id=0;
   if(intro_active() && content()->guide)id=content()->guide->first_claim_id;
   else if(active_question>=0 && question_available((size_t)active_question) &&
           content()->questions[active_question].dialogue.suspect_id==person()->id)
    id=content()->questions[active_question].claim_id;
   /* Context-only answers should not erase the earlier usable statement. */
   for(size_t i=0;i<claim_count();i++)if(claim_at(i)->record.id==id){claim=(int)i;statement_chosen=1;break;}
   if(!statement_chosen)for(size_t i=0;i<claim_count();i++)if(claim_speaker(claim_at(i))==person()->id){claim=(int)i;statement_chosen=1;break;}
  }
  notice("");change_view(V_ANALYSIS);break;
 case A_REVISE_SAVED:
  if(link_step==LINK_SAVED && last_saved_valid){link_step=LINK_COMPARE;interpretation_chosen=0;intro_review_needed=0;notice("");}
  refresh();break;
 case A_ANALYSIS:if(view!=V_ANALYSIS && link_step==LINK_SAVED && !intro_active())wizard_reset();notice("");change_view(V_ANALYSIS);break;
 case A_ANALYZE_RECORD:
  link_step=LINK_EVIDENCE;evidence_chosen=evidence_at((size_t)evidence)!=NULL;
  statement_chosen=interpretation_chosen=0;change_view(V_ANALYSIS);break;
 case A_NEW_LINK:wizard_reset();change_view(V_ANALYSIS);break;
 case A_EVIDENCE_VIEW:
  if((view==V_ANALYSIS || view==V_ARCHIVE) && link_step!=LINK_SAVED && evidence_chosen && evidence_at((size_t)evidence) && !high_contrast)evidence_text_mode=!evidence_text_mode;
  refresh();break;
 case A_WIZARD_NEXT:wizard_next();refresh();break;
 case A_WIZARD_BACK:
  if(editing_from_findings){wizard_reset();change_view(V_LINKS);break;}
  if(link_step==LINK_COMPARE){link_step=LINK_EVIDENCE;keyboard_focus=-1;}
  refresh();break;
 case A_EDIT_LINK:{
  size_t count=0,index=0;
  for(size_t i=0;i<game.link_count;i++)if(selected[i]){count++;index=i;}
  if(count!=1){notice("Select exactly one saved link to edit.");break;}
  TleLink link=game.links[index];wizard_reset();
  for(size_t i=0;i<claim_count();i++)if(claim_at(i)->record.id==link.claim_id){claim=(int)i;statement_chosen=1;}
  for(size_t i=0;i<evidence_count();i++)if(evidence_at(i)->record.id==link.evidence_id){evidence=(int)i;evidence_chosen=1;}
  interpretation=link.interpretation;interpretation_chosen=1;link_step=LINK_COMPARE;editing_from_findings=1;
  change_view(V_ANALYSIS);break;
 }
 case A_SUSPECTS:
  if(intro_active())for(size_t i=0;i<content()->suspect_count;i++)if(content()->suspects[i].id==first_suspect_id())suspect=(int)i;
  notice("");change_view(V_SUSPECTS);break;
 case A_ACCUSATION:change_view(V_ACCUSATION);break;
 case A_HELP:change_view(V_HELP);break;
 case A_HINT:hint_open=1;keyboard_focus=-1;refresh();break;
 case A_UNAVAILABLE:change_view(V_UNAVAILABLE);break;
 case A_MANAGE:change_view(V_LINKS);break;
 case A_EXPORT:if(game.report_ready)save_report();break;
 case A_OPEN_REPORT:change_view(V_REPORT);break;
 case A_ENDING:change_view(V_ENDING);break;
 case A_ENDING_NEXT:{
  const TleCaseEnding *e=accepted_ending();
  if(view==V_ENDING && e && ending_step<=e->beat_count){
   ending_step++;if(ending_is_closed())settle_stamp();refresh();
  }break;
 }
 case A_ENDING_BACK:
  if(view==V_ENDING && accepted_ending() && ending_step){
   ending_step--;KillTimer(hwnd,STAMP_TIMER);stamp_progress=100;refresh();
  }break;
 case A_ENDING_REPLAY:
  if(view==V_ENDING && accepted_ending()){
   ending_step=0;KillTimer(hwnd,STAMP_TIMER);stamp_progress=100;refresh();
  }break;
 case A_RETRY:wizard_reset();notice("Review your findings or test another statement before submitting again.");change_view(V_ANALYSIS);break;
 case A_RESPONSE:
  if(!person())break;
  if(person()->id==followup_person_id() && intro_active()){notice("Read the first record and save a comparison before the follow-up.");break;}
  if(intro_active()){
   notice("Complete the first lead before opening the other interviews.");break;
  }
  if(tle_case_dialogue(game.active_case,person()->id)){
   dialogue_person_id=person()->id;active_dialogue=tle_case_dialogue(game.active_case,dialogue_person_id);dialogue_is_reveal=0;notice("");change_view(V_RESPONSE);
  }else notice("No further interview is recorded for this account.");
  break;
 case A_SAVE_LINK:wizard_save();refresh();break;
 case A_ASK:ask_saved_link();break;
 case A_REMOVE:
  for(size_t i=game.link_count;i>0;i--)if(selected[i-1]){
   size_t index=i-1;
   int removed_last=last_saved_valid && game.links[index].claim_id==last_saved_link.claim_id &&
                    game.links[index].evidence_id==last_saved_link.evidence_id;
   if(tle_game_remove_link(&game,index)){
    if(removed_last){last_saved_valid=0;if(link_step==LINK_SAVED)wizard_reset();}
    for(size_t j=index;j+1<TLE_MAX_LINKS;j++){selected[j]=selected[j+1];}
    selected[TLE_MAX_LINKS-1]=0;
   }
  }
  if(link_page*4>=game.link_count)link_page=game.link_count?(game.link_count-1)/4:0;
  refresh();break;
 case A_REPORT:{
  if(!can_accuse()){change_view(V_ACCUSATION);break;}
  size_t indices[TLE_MAX_LINKS],count=0;
  for(size_t i=0;i<game.link_count;i++)if(selected[i])indices[count++]=i;
  if(count<2 || count>3){notice("Select two or three distinct supporting links.");break;}
  if(!person()){notice("Choose the person you wish to accuse.");break;}
  if(tle_game_submit_accusation(&game,person()->id,indices,count)!=TLE_ACTION_OK){
   notice("The argument could not be evaluated. Review your selections.");break;
  }
#if TLE_FEATURE_TIMER
  if(game.report.outcome==TLE_CORRECT_STRONG){
   TleFeatureContext context={hwnd,&game,session_id,started_ms,apply_display};
   tle_timer_finish(&context);
  }
#endif
  if(game.report.outcome==TLE_CORRECT_STRONG)
   for(size_t i=0;i<tle_case_count() && i<3;i++)if(tle_case_at(i)==game.active_case)completed_cases|=1u<<i;
  report_scroll=0;ending_step=0;notice("");change_view(V_ENDING);
  settle_stamp();refresh();
  break;
 }
 case A_QPREV:if(interview_page)interview_page--;refresh();break;
 case A_QNEXT:if((interview_page+1)*4<interview_choices(person(),0,NULL,0))interview_page++;refresh();break;
 case A_EPREV:if(evidence_page)evidence_page--;refresh();break;
 case A_ENEXT:if((evidence_page+1)*4<evidence_count())evidence_page++;refresh();break;
 case A_CPREV:if(claim_page)claim_page--;refresh();break;
 case A_CNEXT:if((claim_page+1)*4<claim_count())claim_page++;refresh();break;
 case A_LPREV:if(link_page)link_page--;refresh();break;
 case A_LNEXT:if((link_page+1)*4<game.link_count)link_page++;refresh();break;
 case A_RUP:report_scroll-=100;if(report_scroll<0)report_scroll=0;refresh();break;
 case A_RDOWN:report_scroll+=100;if(report_scroll>report_max)report_scroll=report_max;refresh();break;
 default:break;
 }
}
/* Blend a black veil over the completed frame, preserving the current page.
   Resolve AlphaBlend at runtime so existing build/link commands stay valid. */
static void dim_hint_backdrop(void){
 typedef BOOL (WINAPI *BlendProc)(HDC,int,int,int,int,HDC,int,int,int,int,BLENDFUNCTION);
 HMODULE module=LoadLibraryW(L"msimg32.dll");
 if(!module)return;
 FARPROC entry=GetProcAddress(module,"AlphaBlend");BlendProc blend=NULL;
 if(entry)memcpy(&blend,&entry,sizeof(blend));
 if(blend){
  HDC source=CreateCompatibleDC(dc);
  HBITMAP bitmap=CreateCompatibleBitmap(dc,1,1);
  if(source && bitmap){
   HGDIOBJ old=SelectObject(source,bitmap);
   if(old && old!=HGDI_ERROR){
    SetPixelV(source,0,0,RGB(0,0,0));
    BLENDFUNCTION alpha={AC_SRC_OVER,0,170,0};
    blend(dc,0,0,W,H,source,0,0,1,1,alpha);
    SelectObject(source,old);
   }
  }
  if(bitmap)DeleteObject(bitmap);
  if(source)DeleteDC(source);
 }
 FreeLibrary(module);
}
static void draw_hint_modal(void){
 dim_hint_backdrop();
 hit_count=0;
 const wchar_t *message=hint_message();
 int body_height=wrapped_height(message,560,18,0);
 int height=body_height+170;
 if(height<260)height=260;
 int x=(W-640)/2,y=(H-height)/2;
 shadow(x,y,640,height,14,5);
 rect(x,y,640,height,C_PANEL,14);border(x,y,640,height,C_GOLD,14);
 text(x+28,y+22,520,35,L"Investigation Hint",24,1,C_WHITE,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
 button(x+574,y+20,40,36,L"\x00d7",A_HINT_X,0);
 line(x+28,y+73,584,C_EDGE);
 body(x+28,y+95,560,body_height,message,18,C_WHITE);
 button(x+466,y+height-59,146,36,L"GOT IT",A_HINT_CLOSE,1);
}

#if TLE_FEATURE_DISPLAY
static void draw_display_modal(void){
 dim_hint_backdrop();hit_count=0;
 int x=340,y=90;
 shadow(x,y,760,720,14,5);rect(x,y,760,720,C_PANEL,14);border(x,y,760,720,C_GOLD,14);
 title(x+28,y+22,610,L"Display Settings",28);
 button(x+692,y+20,40,36,L"\x00d7",A_DISPLAY_X,0);
 body(x+28,y+70,704,35,L"Preview your choices. Apply when you are ready.",16,C_MUTED);
 rect(x+28,y+110,704,108,C_PANEL2,8);border(x+28,y+110,704,108,C_EDGE,8);
 label(x+44,y+122,650,L"QUICK PRESETS");
 const wchar_t *names[]={L"Small (14 px)",L"Default (18 px)",L"Large (22 px)"};
 for(int i=0;i<3;i++){
  int bx=x+44+i*224;
  button(bx,y+158,212,40,names[i],A_DISPLAY_SMALL+i,0);
  if(display_draft.text_size==14+4*i)border(bx,y+158,212,40,C_GOLD,8);
 }
 rect(x+28,y+235,704,110,C_PANEL2,8);border(x+28,y+235,704,110,C_EDGE,8);
 label(x+44,y+247,650,L"EXACT SIZE AND CONTRAST");
 wchar_t size_caption[40];swprintf(size_caption,40,L"%d px    %ls",display_draft.text_size,display_dropdown?L"\x25b4":L"\x25be");
 button(x+44,y+282,170,40,size_caption,A_DISPLAY_SIZE,0);
 button(x+242,y+282,444,40,display_draft.high_contrast?L"High contrast: ON":L"High contrast: OFF",A_DISPLAY_CONTRAST,0);
 rect(x+256,y+292,20,20,display_draft.high_contrast?C_GOLD:C_BG,3);
 border(x+256,y+292,20,20,display_draft.high_contrast?C_GOLD:C_MUTED,3);
 if(display_draft.high_contrast)text(x+258,y+291,18,22,L"\x2713",14,1,C_BG,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
 if(display_draft.high_contrast)border(x+242,y+282,444,40,C_GOLD,8);
 /* Only this sample uses draft colors and size; the game stays unchanged. */
 int previous_size=display_size,previous_contrast=high_contrast;
 display_size=display_draft.text_size;high_contrast=display_draft.high_contrast;
 rect(x+28,y+365,704,230,C_BG,8);border(x+28,y+365,704,230,C_EDGE,8);
 label(x+44,y+378,650,L"PREVIEW / SELECTED STATEMENT");
 rect(x+44,y+414,672,103,C_PANEL,8);border(x+44,y+414,672,103,C_GOLD,8);
 body(x+60,y+433,635,70,L"I left the lab before the last entry. Compare my statement with the record.",18,C_WHITE);
 rect(x+44,y+534,672,40,high_contrast?C_PAPER:C_GOLD,8);
 button_caption(x+44,y+534,672,40,L"SAMPLE PRIMARY BUTTON",14,1,C_BG);
 display_size=previous_size;high_contrast=previous_contrast;
 button(x+28,y+641,240,44,L"RESTORE DEFAULTS",A_DISPLAY_DEFAULTS,0);
 button(x+394,y+641,146,44,L"CANCEL",A_DISPLAY_CANCEL,0);
 button(x+556,y+641,176,44,L"APPLY",A_DISPLAY_APPLY,1);
 if(display_dropdown){
  int lx=x+44,ly=y+325;
  rect(lx,ly,170,9*28,C_PANEL2,6);border(lx,ly,170,9*28,C_GOLD,6);
  for(int i=0;i<9;i++){
   wchar_t item[24];swprintf(item,24,L"%d px%ls",14+i,display_draft.text_size==14+i?L"  \x2713":L"");
   if(display_draft.text_size==14+i)rect(lx+2,ly+i*28+1,166,27,C_PANEL,3);
   text(lx+12,ly+i*28,145,28,item,14,display_draft.text_size==14+i,C_WHITE,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
   add_hit(lx,ly+i*28,170,28,A_DISPLAY_PIXEL_BASE+i);
  }
 }
}
#endif

static void draw(void){
 int focused_action=keyboard_focus>=0 && keyboard_focus<hit_count?hits[keyboard_focus].action:A_NONE;
 hit_count=0;
 switch(view){
 case V_HOME:draw_home();break;case V_FOLDER_CLOSED:draw_folder(0);break;
 case V_FOLDER_OPEN:draw_folder(1);break;case V_MEMO:draw_memo();break;
 case V_CASES:draw_cases();break;case V_BRIEF:draw_brief();break;case V_STORY:draw_story();break;
 case V_ARCHIVE:draw_analysis();break;case V_ANALYSIS:draw_analysis();break;
 case V_SUSPECTS:draw_suspects();break;case V_RESPONSE:draw_response();break;
 case V_ACCUSATION:draw_accusation();break;case V_REPORT:draw_report();break;
 case V_ENDING:draw_ending();break;
 case V_HELP:draw_help();break;case V_UNAVAILABLE:draw_unavailable();break;
 case V_LINKS:draw_links();break;
 }
 if(board_notice[0]){
  if(view==V_ANALYSIS)body(305,763,1104,29,wide(board_notice),15,C_MINT);
  else if(view==V_SUSPECTS)body(305,763,1104,29,wide(board_notice),15,C_MINT);
  else if(view==V_LINKS)body(305,730,1104,40,wide(board_notice),15,C_MINT);
 }
 if(hint_open)draw_hint_modal();
#if TLE_FEATURE_DISPLAY
 if(display_open)draw_display_modal();
#endif
 if(focused_action!=A_NONE){
  keyboard_focus=-1;
  for(int i=0;i<hit_count;i++)if(hits[i].action==focused_action){keyboard_focus=i;break;}
 }
 if(hint_open && keyboard_focus<0)keyboard_focus=1;
#if TLE_FEATURE_DISPLAY
 if(display_open && keyboard_focus<0)keyboard_focus=8;
#endif
 if(keyboard_focus>=0 && keyboard_focus<hit_count){
  RECT r=hits[keyboard_focus].bounds;border(r.left+2,r.top+2,r.right-r.left-4,r.bottom-r.top-4,C_GOLD,3);
 }
}
static void viewport(int w,int h){
 float sx=(float)w/W,sy=(float)h/H;scale=sx<sy?sx:sy;
 if(scale<0.02f)scale=0.02f;
 offset_x=(w-(int)(W*scale))/2;offset_y=(h-(int)(H*scale))/2;
}
static int hit_test(int x,int y){
 int lx=(int)((x-offset_x)/scale),ly=(int)((y-offset_y)/scale);
 for(int i=hit_count-1;i>=0;i--){RECT *r=&hits[i].bounds;
  if(lx>=r->left && lx<r->right && ly>=r->top && ly<r->bottom)return i;
 }
 return -1;
}
static void paint(HWND window){
 PAINTSTRUCT ps;HDC front=BeginPaint(window,&ps);RECT client;GetClientRect(window,&client);
 int width=client.right-client.left,height=client.bottom-client.top;
 if(width<=0 || height<=0){EndPaint(window,&ps);return;}
 viewport(width,height);
 HDC back=CreateCompatibleDC(front);
 HBITMAP bitmap=back?CreateCompatibleBitmap(front,width,height):NULL;
 if(!back || !bitmap){if(bitmap)DeleteObject(bitmap);if(back)DeleteDC(back);EndPaint(window,&ps);return;}
 HGDIOBJ previous=SelectObject(back,bitmap);
 if(!previous || previous==HGDI_ERROR){
  DeleteObject(bitmap);DeleteDC(back);EndPaint(window,&ps);return;
 }
 /* Fill the off-screen client, including its letterbox margins. The visible
    window must keep the old frame until the complete next frame is ready. */
 HBRUSH bg=CreateSolidBrush(color_for(C_BG));
 FillRect(back,&client,bg);DeleteObject(bg);
 int saved_dc=SaveDC(back);
 if(saved_dc){
  int pixel_width=(int)(W*scale),pixel_height=(int)(H*scale);
  if(pixel_width<1)pixel_width=1;
  if(pixel_height<1)pixel_height=1;
  /* Render text and shapes at window resolution rather than stretching a
     fixed-size raster. Mouse hit testing uses the same scale and offsets. */
  SetMapMode(back,MM_ANISOTROPIC);
  SetWindowExtEx(back,W,H,NULL);
  SetViewportExtEx(back,pixel_width,pixel_height,NULL);
  SetViewportOrgEx(back,offset_x,offset_y,NULL);
  dc=back;draw();
  RestoreDC(back,saved_dc);
  /* One visible update, with no separate clear or intermediate blank page. */
  BitBlt(front,0,0,width,height,back,0,0,SRCCOPY);
 }
 SelectObject(back,previous);DeleteObject(bitmap);DeleteDC(back);EndPaint(window,&ps);
}
static void escape_back(void){
#if TLE_FEATURE_DISPLAY
 if(display_open){
  if(display_dropdown){display_dropdown=0;refresh();}
  else action(A_DISPLAY_CANCEL);
  return;
 }
#endif
 if(hint_open){action(A_HINT_CLOSE);return;}
 if(editing_from_findings && view==V_ANALYSIS){action(A_WIZARD_BACK);return;}
 switch(view){
 case V_HOME:DestroyWindow(hwnd);break;
 case V_FOLDER_CLOSED:case V_HELP:change_view(V_HOME);break;
 case V_FOLDER_OPEN:case V_MEMO:change_view(V_FOLDER_CLOSED);break;
 case V_CASES:change_view(V_MEMO);break;
 case V_UNAVAILABLE:case V_BRIEF:change_view(V_CASES);break;
 case V_STORY:change_view(V_BRIEF);break;
 case V_REPORT:change_view(V_ENDING);break;
 case V_ENDING:
  if(accepted_ending() && !ending_is_closed()){
   if(ending_step)action(A_ENDING_BACK);
   else change_view(V_REPORT);
  }else change_view(closed_subject()?V_CASES:V_ANALYSIS);
  break;
 case V_RESPONSE:change_view(V_SUSPECTS);break;
 default:change_view(V_BRIEF);break;
 }
}
static LRESULT CALLBACK wndproc(HWND window,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_CREATE:hwnd=window;
#if TLE_FEATURE_TIMER
  SetTimer(window,INVESTIGATION_TICK,1000,NULL);
#endif
  return 0;
 case WM_SIZE:{RECT r;GetClientRect(window,&r);viewport(r.right,r.bottom);refresh();return 0;}
 case WM_GETMINMAXINFO:{MINMAXINFO *limits=(MINMAXINFO *)lp;limits->ptMinTrackSize.x=1000;limits->ptMinTrackSize.y=650;return 0;}
 case WM_THEMECHANGED:style_title_bar(window);refresh();break;
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:paint(window);return 0;
 case WM_TIMER:
#if TLE_FEATURE_TIMER
  if(wp==INVESTIGATION_TICK){
   TleFeatureContext context={hwnd,&game,session_id,started_ms,apply_display};
   if(tle_timer_snapshot(&context,NULL,NULL) && content() && started_ms && !tle_timer_finished(&context))refresh();
   return 0;
  }
#endif
  if(wp==FOLDER_TIMER){folder_progress+=9;if(folder_progress>=100){folder_progress=100;KillTimer(window,FOLDER_TIMER);}refresh();}
  else if(wp==STAMP_TIMER){stamp_progress+=10;if(stamp_progress>=100){stamp_progress=100;KillTimer(window,STAMP_TIMER);}refresh();}
  return 0;
 case WM_MOUSEMOVE:{int h=hit_test(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));hot=h;
  SetCursor(LoadCursorW(NULL,h>=0?IDC_HAND:IDC_ARROW));return 0;}
 case WM_LBUTTONUP:{int h=hit_test(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));
  if(h>=0){action(hits[h].action);}
  return 0;}
 case WM_MOUSEWHEEL:
  if(view==V_REPORT){action(GET_WHEEL_DELTA_WPARAM(wp)>0?A_RUP:A_RDOWN);}
  return 0;
 case WM_KEYDOWN:
#if TLE_FEATURE_DISPLAY
  if(display_open && display_dropdown){
   if(wp==VK_UP || wp==VK_DOWN){
    display_draft.text_size=14+(display_draft.text_size-14+(wp==VK_UP?8:1))%9;refresh();return 0;
   }
   if(wp==VK_RETURN || wp==VK_SPACE){display_dropdown=0;refresh();return 0;}
   if(wp==VK_TAB)display_dropdown=0;
  }
#endif
  if(wp==VK_ESCAPE)escape_back();
  else if(wp==VK_TAB && hit_count){
   int backwards=(GetKeyState(VK_SHIFT)&0x8000)!=0;
   keyboard_focus=backwards?(keyboard_focus<=0?hit_count-1:keyboard_focus-1):(keyboard_focus+1)%hit_count;refresh();
  }else if((wp==VK_RETURN || wp==VK_SPACE) && keyboard_focus>=0 && keyboard_focus<hit_count)action(hits[keyboard_focus].action);
  else if(view==V_REPORT && (wp==VK_NEXT || wp==VK_DOWN))action(A_RDOWN);
  else if(view==V_REPORT && (wp==VK_PRIOR || wp==VK_UP))action(A_RUP);
  return 0;
 case WM_DESTROY:
  if(game_small_icon){DestroyIcon(game_small_icon);game_small_icon=NULL;}
  if(game_large_icon){DestroyIcon(game_large_icon);game_large_icon=NULL;}
  KillTimer(window,FOLDER_TIMER);KillTimer(window,STAMP_TIMER);KillTimer(window,INVESTIGATION_TICK);
  for(int i=0;i<PORTRAIT_SLOT_COUNT;i++)if(portrait_cache[i])DeleteObject(portrait_cache[i]);
  for(int i=0;i<EVIDENCE_ASSET_COUNT;i++)if(evidence_asset_cache[i])DeleteObject(evidence_asset_cache[i]);
  for(int a=0;a<2;a++)for(int b=0;b<2;b++)for(int i=0;i<101;i++)if(fonts[a][b][i])DeleteObject(fonts[a][b][i]);
  PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(window,msg,wp,lp);
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE prev,LPSTR cmd,int show){
 (void)prev;(void)cmd;SetProcessDPIAware();tle_game_init(&game);
 WNDCLASSEXW wc={0};wc.cbSize=sizeof(wc);wc.hInstance=inst;
 wc.lpszClassName=L"TLE_GAME_FIGMA";wc.lpfnWndProc=wndproc;
 wc.hCursor=LoadCursorW(NULL,IDC_ARROW);wc.hIcon=LoadIconW(NULL,IDI_APPLICATION);
 wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
 if(!RegisterClassExW(&wc))return 1;
 HWND window=CreateWindowExW(0,wc.lpszClassName,L"The Last Entry",WS_OVERLAPPEDWINDOW,
  CW_USEDEFAULT,CW_USEDEFAULT,1320,852,NULL,NULL,inst,NULL);
 if(!window)return 2;
 style_title_bar(window);set_game_icons(window);
 ShowWindow(window,show);UpdateWindow(window);
 MSG msg;int received;
 while((received=GetMessageW(&msg,NULL,0,0))>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 return received<0?1:(int)msg.wParam;
}
