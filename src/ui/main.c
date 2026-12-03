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
#include <stdio.h>
#include <stdlib.h>
#include "game.h"
#include "report.h"
#include "tle_features.h"
#define W 1440
#define H 900
#define MAX_HITS 180
#define FOLDER_TIMER 1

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

enum View { V_HOME,V_FOLDER_CLOSED,V_FOLDER_OPEN,V_MEMO,V_CASES,V_BRIEF,
 V_ARCHIVE,V_ANALYSIS,V_SUSPECTS,V_RESPONSE,V_ACCUSATION,V_REPORT,V_HELP,V_UNAVAILABLE,V_LINKS };
static enum View view=V_HOME;
static int evidence,claim,interpretation=TLE_CONTRADICTS,suspect;
static size_t evidence_page,claim_page,link_page;
enum LinkStep { LINK_EVIDENCE,LINK_STATEMENT,LINK_INTERPRETATION,LINK_REVIEW,LINK_SAVED };
static enum LinkStep link_step=LINK_EVIDENCE;
static int evidence_chosen,statement_chosen,interpretation_chosen;
static TleLink last_saved_link;
static int last_saved_valid;
static int selected[TLE_MAX_LINKS];
static int report_scroll,report_max;
static int32_t dialogue_person_id;
static char board_notice[240];
enum Action {
 A_NONE=0,A_START,A_MENU,A_FOLDER_OPEN,A_FOLDER_CLOSE,A_READ_MEMO,A_CASES,A_BRIEF,
 A_INVESTIGATE,A_ANALYSIS,A_SUSPECTS,A_RESPONSE,A_ACCUSATION,A_REPORT,A_HELP,
 A_UNAVAILABLE,A_OPEN_REPORT,A_WIZARD_NEXT,A_WIZARD_BACK,A_NEW_LINK,A_ANALYZE_RECORD,A_EDIT_LINK,A_SAVE_LINK,A_ASK,A_MANAGE,A_REMOVE,A_EXPORT,A_EPREV,A_ENEXT,
 A_CPREV,A_CNEXT,A_LPREV,A_LNEXT,A_RUP,A_RDOWN,A_SEARCH,A_NOTEBOOK,A_DISPLAY,A_TIMER,
 A_EVIDENCE_BASE=1000,A_CLAIM_BASE=2000,A_INTERPRET_BASE=3000,
 A_SUSPECT_BASE=4000,A_LINK_BASE=5000,A_CASE_BASE=6000
};
static const wchar_t *interp_names[]={L"SUPPORTS",L"CONTRADICTS",L"INSUFFICIENT"};
static void refresh(void);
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
static size_t evidence_count(void){
 const TleCaseContent *c=content();size_t n=0;
 if(c)for(size_t i=0;i<c->evidence_count;i++)
  if(tle_case_evidence(game.active_case,c->evidence[i].record.id,game.reveal_unlocked))n++;
 return n;
}
static size_t claim_count(void){
 const TleCaseContent *c=content();size_t n=0;
 if(c)for(size_t i=0;i<c->claim_count;i++)
  if(tle_case_claim(game.active_case,c->claims[i].record.id,game.reveal_unlocked))n++;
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
  if(c1 && n++==index)return c1;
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
static int32_t first_suspect_id(void){
 const TleCaseContent *c=content();
 const TleClaimCard *first=c && c->guide?tle_case_claim(game.active_case,c->guide->first_claim_id,0):NULL;
 return first?first->record.person_id:0;
}
static void notice(const char *message){
 snprintf(board_notice,sizeof(board_notice),"%s",message?message:"");refresh();
}
static const wchar_t *current_objective(void){
 const TleCaseContent *c=content();
 return c && c->guide?wide(intro_active()?c->guide->first_objective:c->guide->next_objective):L"CASE FILE / EVIDENCE BOARD";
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
 if(c==C_INK)return RGB(0,0,0);
 if(c==C_PAPER || c==C_WHITE || c==C_MUTED || c==C_GOLD || c==C_MINT)return RGB(255,255,255);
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
static void border(int x,int y,int w,int h,COLORREF color,int rad) {
  color=high_contrast?RGB(255,255,255):color;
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
static void button(int x,int y,int w,int h,const wchar_t*s,int action,int primary){
  COLORREF bg=primary?C_GOLD:C_PANEL2;
  rect(x,y,w,h,bg,10);
  if(!primary)border(x,y,w,h,C_EDGE,10);
  text(x+15,y,w-30,h,s,15,1,primary?C_BG:C_WHITE,
    DT_VCENTER|DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);
  add_hit(x,y,w,h,action);
}
static void card(int x,int y,int w,int h,const wchar_t*s){
  rect(x,y,w,h,C_PANEL,13);border(x,y,w,h,C_EDGE,13);
  label(x+23,y+19,w-46,s);
  line(x+23,y+53,w-46,C_EDGE);
}
static void status(int x,int y,int w,const wchar_t*s,COLORREF c){
  rect(x,y,w,32,C_PANEL2,9);border(x,y,w,32,c,9);
  text(x+10,y+6,w-20,21,s,12,1,c,DT_LEFT|DT_SINGLELINE);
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
 text(x+15,y,w-30,48,s,15,1,C_MUTED,DT_LEFT|DT_VCENTER|DT_SINGLELINE);
}
static void select_row(int x,int y,int w,int h,const wchar_t*s,int active,int action){
  rect(x,y,w,h,active?C_PANEL2:C_PANEL,9);
  border(x,y,w,h,active?C_GOLD:C_EDGE,9);
  HBRUSH brush=CreateSolidBrush(active?C_GOLD:C_PANEL);
  HPEN pen=CreatePen(PS_SOLID,2,active?C_GOLD:C_MUTED);
  HGDIOBJ ob=SelectObject(dc,brush),op=SelectObject(dc,pen);
  Ellipse(dc,x+18,y+h/2-9,x+36,y+h/2+9);
  SelectObject(dc,ob);SelectObject(dc,op);DeleteObject(brush);DeleteObject(pen);
  if(active)rect(x+23,y+h/2-4,8,8,C_BG,8);
  centered_body(x+52,y+4,w-62,h-8,s,15,active,C_WHITE);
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
static const wchar_t* nav_names[]={L"Case Overview",L"Evidence Board",
                                    L"Suspects & Dialogue",L"Final Accusation",L"Case Report"};
static const int nav_actions[]={A_BRIEF,A_ANALYSIS,A_SUSPECTS,A_ACCUSATION,A_OPEN_REPORT};
static void workspace(int active,const wchar_t*eyebrow,const wchar_t*heading,const wchar_t*desc){
  rect(0,0,W,H,C_BG,0);header(case_heading());
  rect(0,88,266,812,C_SIDE,0);
  label(22,130,223,L"CASE NAVIGATION");
  /* Legacy archive/analysis view indices share the single Evidence Board. */
  int section=active>1?active-1:active;
  for(int i=0;i<5;i++){
    int y=170+i*59;
    if(section==i){rect(15,y,234,47,C_PANEL2,8);rect(15,y+8,4,29,C_GOLD,2);}
    int enabled=!(i==3 && intro_active()) && !(i==4 && !game.report_ready);
    const wchar_t *name=enabled?nav_names[i]:i==3?L"Final Accusation - later":L"Case Report - pending";
    text(32,y+10,208,28,name,15,section==i,
       section==i?C_GOLD:C_MUTED,DT_LEFT|DT_TOP|DT_SINGLELINE);
    if(enabled)add_hit(15,y,234,47,nav_actions[i]);
  }
  if(game.link_count || !intro_active())button(22,544,222,40,L"Saved links",A_MANAGE,0);
  if(!intro_active()){
    label(22,610,222,L"INVESTIGATOR TOOLS");
    button(22,643,222,34,L"Search clues",A_SEARCH,0);
    button(22,686,222,34,L"Notebook",A_NOTEBOOK,0);
    button(22,729,222,34,L"Display settings",A_DISPLAY,0);
    button(22,772,222,34,L"Timer",A_TIMER,0);
  }
  headline(eyebrow,heading,desc);
}

/* ------------ Main menu / folder / memorandum ------------ */
static void draw_home(void){
  rect(0,0,W,H,C_BG,0);rect(0,0,728,H,C_TOP,0);rect(727,0,2,H,C_GOLD,0);
  label(92,158,520,L"A DESKTOP MURDER MYSTERY");
  serif(85,235,570,115,L"THE LAST",88,C_WHITE);
  serif(85,339,560,115,L"ENTRY",99,C_WHITE);
  body(96,493,560,40,L"Some records should never have been found.",23,C_GOLD);
  body(96,544,540,40,L"Three cases. Nine suspects. One archive.",18,C_MUTED);
  button(95,604,285,53,L"BEGIN INVESTIGATION",A_START,1);
  button(95,673,285,53,L"HOW TO PLAY",A_HELP,0);
  text(95,825,600,27,L"CAMPUS RECORDS OFFICE  /  PRIVATE ARCHIVE",12,0,C_MUTED,DT_LEFT);
  card(787,119,572,652,L"ARCHIVE / CONFIDENTIAL");
  label(822,222,496,L"CASE 001");
  title(822,258,515,L"After Hours",37);
  body(822,327,497,109,L"A late-night laboratory entry conflicts with a witness statement. Three people were near the scene. The archive holds the rest.",18,C_MUTED);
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
    body(498,y+125,430,109,L"Three unresolved cases have been flagged. Examine the records and follow the evidence.",16,C_INK);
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
     L"Three incidents have been flagged for review. Each file contains witness statements and evidence records that do not fully agree.\n\n"
     L"Your task is to examine the records, compare the claims, and find the contradictions. Do not trust a statement merely because it sounds certain.\n\n"
     L"A single entry may change everything.",17,C_INK);
  text(345,711,730,29,L"— Campus Records Office",17,1,C_INK,DT_LEFT);
  button(646,786,220,49,L"BACK TO FOLDER",A_FOLDER_CLOSE,0);
  button(888,786,260,49,L"OPEN CASE ARCHIVE",A_CASES,1);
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
  status(x+25,633,190,c->content?L"READY TO OPEN":L"IN PREPARATION",c->content?C_MINT:C_MUTED);
  button(x+223,674,169,46,c->content?L"OPEN CASE FILE":L"VIEW STATUS",A_CASE_BASE+(int)i,c->content!=NULL);
 }
 button(73,780,198,49,L"BACK TO MEMO",A_READ_MEMO,0);footer();
}
static void draw_brief(void){
 const TleCaseContent *c=content();
 rect(0,0,W,H,C_BG,0);header(case_heading());
 label(91,128,860,L"INCIDENT FILE / RESTRICTED");
 title(89,166,1220,wide(game.active_case->title),44);
 body(94,229,1210,49,wide(c->guide?c->guide->hook:game.active_case->focus),18,C_MUTED);
 card(92,294,817,440,L"INCIDENT SUMMARY");
 body(118,367,742,177,wide(c->briefing),18,C_WHITE);
 rect(120,566,742,137,C_PANEL2,9);label(140,588,672,L"YOUR OBJECTIVE");
 body(140,625,679,65,c->guide?wide(c->guide->first_objective):L"Read the records. Test each statement. Follow a lead. Accuse only with evidence.",17,C_WHITE);
 card(935,294,414,440,L"CASE DETAILS");
 label(966,375,344,L"PERSONS OF INTEREST");
 for(size_t i=0;i<c->suspect_count && i<3;i++)
  body(965,419+(int)i*58,337,52,wide(c->suspects[i].name),20,C_WHITE);
 label(966,635,344,L"ONE SCRIPTED FOLLOW-UP");
 button(845,779,235,51,L"BACK TO CASE FILES",A_CASES,0);
 button(1104,779,244,51,L"BEGIN INVESTIGATION",A_INVESTIGATE,1);footer();
}
static int wizard_ready(void){
 return evidence_chosen && statement_chosen && interpretation_chosen &&
        evidence_at((size_t)evidence) && claim_at((size_t)claim) &&
        interpretation>=TLE_SUPPORTS && interpretation<=TLE_INSUFFICIENT;
}
static int wizard_can_advance(void){
 if(link_step==LINK_EVIDENCE)return evidence_chosen && evidence_at((size_t)evidence)!=NULL;
 if(link_step==LINK_STATEMENT)return statement_chosen && claim_at((size_t)claim)!=NULL;
 if(link_step==LINK_INTERPRETATION)return interpretation_chosen && interpretation>=0 && interpretation<=2;
 return 0;
}
static void wizard_steps(void){
 const wchar_t *names[]={L"01  EVIDENCE",L"02  STATEMENT",L"03  INTERPRET",L"04  REVIEW"};
 int current=link_step==LINK_SAVED?3:(int)link_step;
 for(int i=0;i<4;i++){
  int x=305+i*280;
  rect(x,270,264,42,i==current?C_PANEL2:C_PANEL,7);
  border(x,270,264,42,i==current?C_GOLD:C_EDGE,7);
  text(x+14,281,238,24,names[i],14,i==current,i==current?C_GOLD:C_MUTED,DT_LEFT|DT_SINGLELINE);
 }
}
static void disabled_next(void){
 rect(1129,803,280,52,C_PANEL,8);border(1129,803,280,52,C_EDGE,8);
 text(1147,817,244,27,L"NEXT",16,1,C_MUTED,DT_LEFT);
}
static void draw_analysis(void){
 const TleEvidenceCard *e=evidence_chosen?evidence_at((size_t)evidence):NULL;
 const TleClaimCard *c=statement_chosen?claim_at((size_t)claim):NULL;
 const wchar_t *headings[]={L"Choose Your Evidence",L"Choose a Statement",L"Interpret the Connection",L"Review Your Evidence Link",L"Evidence Link Saved"};
 const wchar_t *hints[]={
  L"Select a clue. Read its full record before continuing.",
  L"Choose the claim you want to compare with this evidence.",
  L"What does the record establish about this specific claim?",
  L"Check your selections. Saving records your reasoning; it does not confirm that it is correct.",
  L"Your reasoning is stored. Follow the lead, build another link, or review the saved links."
 };
 workspace(2,current_objective(),headings[link_step],hints[link_step]);
 wizard_steps();
 if(link_step==LINK_EVIDENCE){
  card(305,336,506,400,L"AVAILABLE EVIDENCE");
  for(size_t i=evidence_page*4;i<evidence_count() && i<evidence_page*4+4;i++){
   const TleEvidenceCard *item=evidence_at(i);
   select_row(326,407+(int)(i%4)*70,465,60,wide(item->title),evidence_chosen && evidence==(int)i,A_EVIDENCE_BASE+(int)i);
  }
  page_controls(evidence_page,evidence_count(),4,330,695,A_EPREV,A_ENEXT);
  card(835,336,573,400,L"SELECTED RECORD");
  if(e){
   title(860,410,516,wide(e->title),24);
   body(860,470,516,216,wide(e->text),19,C_WHITE);
  }else body(860,418,516,160,L"Choose a record on the left to read it here. Hidden clues appear only after their follow-up is unlocked.",19,C_MUTED);
 }else if(link_step==LINK_STATEMENT){
  card(305,336,408,400,L"YOUR SELECTED EVIDENCE");
  if(e){title(329,411,358,wide(e->title),22);body(329,473,358,212,wide(e->text),18,C_WHITE);}
  card(737,336,672,400,L"AVAILABLE STATEMENTS");
  for(size_t i=claim_page*4;i<claim_count() && i<claim_page*4+4;i++){
   const TleClaimCard *item=claim_at(i);
   select_row(758,407+(int)(i%4)*70,630,60,wide(item->text),statement_chosen && claim==(int)i,A_CLAIM_BASE+(int)i);
  }
  page_controls(claim_page,claim_count(),4,762,695,A_CPREV,A_CNEXT);
 }else if(link_step==LINK_INTERPRETATION){
  card(305,336,1104,170,L"THE RECORD AND THE CLAIM");
  if(e)body(329,406,1056,30,wide(e->title),19,C_GOLD);
  if(c)body(329,449,1056,48,wide(c->text),19,C_WHITE);
  card(305,527,1104,175,L"YOUR INTERPRETATION");
  for(int i=0;i<3;i++)select_row(327+i*356,598,336,64,interp_names[i],interpretation_chosen && interpretation==i,A_INTERPRET_BASE+i);
  body(329,714,1056,48,L"Supports agrees with the claim. Contradicts conflicts with it. Insufficient means the record cannot settle this claim.",17,C_MUTED);
 }else if(link_step==LINK_REVIEW){
  card(305,336,506,300,L"SELECTED EVIDENCE");
  if(e){title(329,411,458,wide(e->title),22);body(329,469,458,145,wide(e->text),18,C_WHITE);}
  card(835,336,573,300,L"SELECTED STATEMENT");
  if(c)body(860,413,516,192,wide(c->text),21,C_WHITE);
  rect(305,656,1104,95,C_PANEL,10);border(305,656,1104,95,C_EDGE,10);
  label(329,691,380,L"YOUR INTERPRETATION");
  if(interpretation_chosen)text(700,686,670,36,interp_names[interpretation],22,1,C_GOLD,DT_RIGHT|DT_SINGLELINE);
 }else{
  const TleEvidenceCard *saved_e=last_saved_valid?tle_case_evidence(game.active_case,last_saved_link.evidence_id,game.reveal_unlocked):NULL;
  const TleClaimCard *saved_c=last_saved_valid?tle_case_claim(game.active_case,last_saved_link.claim_id,game.reveal_unlocked):NULL;
  card(305,336,1104,400,L"LINK FILED / READY TO REVIEW");
  if(saved_e && saved_c){
   title(329,412,1056,wide(saved_e->title),25);
   body(329,475,1056,82,wide(saved_c->text),21,C_WHITE);
   status(329,584,305,interp_names[last_saved_link.interpretation],C_MINT);
  }
  body(329,650,1056,56,L"A saved link is your interpretation, not a confirmed answer. Ask About This checks whether the current links unlock new information.",18,C_MUTED);
  button(305,803,300,52,L"REVIEW SAVED LINKS",A_MANAGE,0);
  button(623,803,370,52,L"CREATE ANOTHER LINK",A_NEW_LINK,0);
  button(1011,803,398,52,L"ASK ABOUT THIS",A_ASK,1);
  return;
 }
 if(link_step>LINK_EVIDENCE)button(305,803,220,52,L"BACK",A_WIZARD_BACK,0);
 else button(305,803,260,52,L"REVIEW SAVED LINKS",A_MANAGE,0);
 if(link_step==LINK_REVIEW){
  if(wizard_ready())button(1089,803,320,52,L"SAVE EVIDENCE LINK",A_SAVE_LINK,1);
 }else if(wizard_can_advance())button(1129,803,280,52,L"NEXT",A_WIZARD_NEXT,1);
 else disabled_next();
}
static void draw_suspects(void){
 const TleCaseContent *c=content();const TleSuspect *p=person();
 workspace(3,L"CASE FILE / INTERVIEWS",L"Question a Suspect",
  L"Read the original account. Bring evidence to the interview before asking for a follow-up.");
 card(305,270,375,490,L"PERSON OF INTEREST");
 rect(329,344,326,160,C_PANEL2,8);border(329,344,326,160,C_EDGE,8);
 text(358,403,271,38,L"SUSPECT FILE",18,1,C_GOLD,DT_CENTER|DT_VCENTER);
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
 card(703,270,705,490,L"STATEMENTS AND FOLLOW-UP");
 label(728,342,621,L"ORIGINAL ACCOUNT");
 int y=380;
 for(size_t i=0;i<c->claim_count;i++){
  const TleClaimCard *cl=&c->claims[i];
  if(p && cl->record.person_id==p->id && tle_case_claim(game.active_case,cl->record.id,game.reveal_unlocked)){
   body(729,y,642,95,wide(cl->text),18,C_WHITE);y+=104;
  }
 }
 line(730,594,649,C_EDGE);label(728,616,632,L"AVAILABLE LEAD");
 const TleDialogue *d=p?tle_case_dialogue(game.active_case,p->id):NULL;
 const char *question=p && p->id==followup_person_id()?c->reveal->question:d?d->question:NULL;
 body(729,653,640,70,question?wide(question):L"No further interview is recorded for this account.",17,C_WHITE);
 body(306,795,770,44,intro_active()?L"Link the first record to its statement before asking.":L"Listen to the account, then check it against the records.",15,C_MUTED);
 if(question)button(1128,784,281,54,L"ASK ABOUT THIS",A_RESPONSE,1);
}
static void draw_response(void){
 const TleCaseContent *c=content();
 const TleSuspect *speaker=tle_case_suspect(game.active_case,dialogue_person_id);
 const TleDialogue *d=tle_case_dialogue(game.active_case,dialogue_person_id);
 int is_reveal=dialogue_person_id==followup_person_id();
 const char *question=is_reveal?c->reveal->question:d?d->question:"Interview";
 const char *response=is_reveal?c->reveal->response:d?d->response:"No interview is recorded.";
 workspace(3,L"CASE FILE / INTERVIEW NOTES",is_reveal?L"A Lie. A Different Timeline.":L"An Account to Test",
  is_reveal?L"The contradiction opened a lead. Compare the new records before deciding what the lie means.":
            L"This is the suspect's account. It becomes useful when you compare it with the records.");
 card(305,269,359,490,L"PERSON OF INTEREST");
 title(326,352,309,speaker?wide(speaker->name):L"Interview",27);
 body(327,414,300,65,speaker?wide(speaker->role):L"",18,C_MUTED);
 body(327,505,300,132,is_reveal?L"The remaining statements and records are now available on the Evidence Board.":
      L"An interview is testimony. The records must support the conclusion you draw from it.",18,C_WHITE);
 status(325,680,257,L"INTERVIEW / RECORDED",C_MINT);
 card(684,269,725,490,L"INTERVIEW TRANSCRIPT");
 label(707,350,672,L"QUESTION");body(709,385,660,64,wide(question),18,C_WHITE);
 line(709,454,674,C_EDGE);label(707,480,672,L"RECORDED RESPONSE");
 body(709,516,659,203,wide(response),18,C_WHITE);
 button(696,793,222,49,L"BACK TO SUSPECTS",A_SUSPECTS,0);
 button(941,793,212,49,L"EVIDENCE BOARD",A_INVESTIGATE,0);
 button(1172,793,237,49,L"FINAL ACCUSATION",A_ACCUSATION,1);
}
static void draw_link_rows(int x,int y,int width){
 for(size_t i=link_page*4;i<game.link_count && i<link_page*4+4;i++){
  const TleLink *link=&game.links[i];wchar_t item[300];
  const TleEvidenceCard *e=tle_case_evidence(game.active_case,link->evidence_id,game.reveal_unlocked);
  swprintf(item,300,L"L-%02zu / C%d + E%d / %ls\n%ls",i+1,link->claim_id,link->evidence_id,
   interp_names[link->interpretation],e?wide(e->title):L"Unavailable record");
  checkbox_row(x,y+(int)(i%4)*75,width,item,selected[i],A_LINK_BASE+(int)i);
 }
}
static void draw_links(void){
 workspace(2,L"CASE FILE / SAVED REASONING",L"Review Your Evidence Links",
  L"Select links to remove, or select one link to edit it in the evidence wizard.");
 int count=0;
 for(size_t i=0;i<game.link_count;i++)if(selected[i])count++;
 toolbar_button(1005,158,186,L"EDIT SELECTED",A_EDIT_LINK,count==1);
 toolbar_button(1207,158,202,L"REMOVE SELECTED",A_REMOVE,count>0);
 card(305,270,1104,444,L"SAVED LINKS");
 if(game.link_count)draw_link_rows(330,346,1054);
 else body(330,364,1000,80,L"No links yet. Build a link on the Evidence Board.",20,C_MUTED);
 page_controls(link_page,game.link_count,4,330,671,A_LPREV,A_LNEXT);
 button(305,781,277,52,L"BACK TO BOARD",A_ANALYSIS,0);
 button(1110,781,299,52,L"FINAL ACCUSATION",A_ACCUSATION,1);
}
static void draw_accusation(void){
 const TleCaseContent *c=content();wchar_t msg[120];int count=0;
 workspace(4,L"CASE FILE / FINAL ARGUMENT",L"Submit Your Accusation",
  L"Choose a suspect and two or three distinct evidence links to support your argument.");
 card(305,268,489,365,L"STEP 01 / ACCUSED PERSON");
 for(size_t i=0;i<c->suspect_count && i<3;i++){
  wchar_t item[140];swprintf(item,140,L"%ls / %ls",wide(c->suspects[i].name),wide(c->suspects[i].role));
  select_row(326,340+(int)i*77,447,65,item,suspect==(int)i,A_SUSPECT_BASE+(int)i);
 }
 body(326,590,435,30,L"Choose one person of interest.",14,C_MUTED);
 card(812,268,596,443,L"STEP 02 / EVIDENCE LINKS");
 if(game.link_count)draw_link_rows(835,343,549);
 else body(839,392,531,145,L"No evidence links yet. Open the Evidence Board to create your argument.",18,C_MUTED);
 page_controls(link_page,game.link_count,4,837,666,A_LPREV,A_LNEXT);
 for(size_t i=0;i<game.link_count;i++)if(selected[i])count++;
 rect(305,735,1103,105,C_PANEL2,10);label(328,752,770,L"BEFORE YOU SUBMIT");
 swprintf(msg,120,L"%d link(s) selected. Check the suspect and reasoning before filing.",count);
 body(328,785,753,40,msg,16,C_MUTED);
 button(1140,771,246,53,L"SUBMIT ACCUSATION",A_REPORT,1);
}
static void draw_report(void){
 const TleReportSnapshot *r=&game.report;
 const TleSuspect *p=tle_case_suspect(r->case_info,r->accused_id);
 const wchar_t *verdict=r->outcome==TLE_CORRECT_STRONG?L"Correct suspect / Strong evidence":
  r->outcome==TLE_CORRECT_WEAK?L"Correct suspect / Incomplete evidence":L"Incorrect suspect";
 workspace(5,L"CASE FILE / FINAL REPORT",L"Case Report",
  L"Review the filed accusation, evidence assessment, and explanation. Save a text copy for your records.");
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
 button(305,786,270,52,L"REVIEW CASE",A_ANALYSIS,0);
 button(827,786,270,52,L"CASE ARCHIVE",A_CASES,0);
 button(1115,786,294,52,L"SAVE REPORT (.txt)",A_EXPORT,1);
}
static void draw_help(void){
  rect(0,0,W,H,C_BG,0);header(L"FIELD GUIDE / QUICK REFERENCE");
  label(94,131,720,L"INVESTIGATION PROCEDURE");
  title(91,169,1170,L"Follow the evidence.",41);
  body(95,226,1190,60,L"A quick guide to the selection-based game. No free-text answers are required.",17,C_MUTED);
  const wchar_t* st[]={L"01 / REVIEW",L"02 / CONNECT",L"03 / QUESTION",L"04 / ACCUSE"};
  const wchar_t* desc[]={
    L"Open the case file. Read the records and suspect statements.",
    L"Pair a clue with a statement. Choose Supports, Contradicts, or Insufficient.",
    L"Ask scripted follow-up questions when you find a lead.",
    L"Choose a suspect and use two or three evidence links to support your claim."
  };
  for(int i=0;i<4;i++){
    int x=92+(i%2)*634,y=315+(i/2)*191;
    card(x,y,607,164,st[i]);
    body(x+24,y+83,555,64,desc[i],18,C_WHITE);
  }
  body(95,733,1140,41,L"The report assesses your suspect and reasoning. A correct name alone may be an incomplete argument.",15,C_MUTED);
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
  button(888,781,299,52,L"BACK TO CASE FILES",A_CASES,1);
  footer();
}


static void refresh(void){hot=-1;InvalidateRect(hwnd,NULL,FALSE);}
static void change_view(enum View next){
 if(next==V_ARCHIVE)next=V_ANALYSIS;
 if(next==V_ACCUSATION && intro_active()){
  notice("Follow the first lead before preparing an accusation.");next=V_ANALYSIS;
 }
 if(next>=V_BRIEF && next<=V_REPORT && !content())next=V_CASES;
 if(next==V_LINKS && !content())next=V_CASES;
 if(next==V_REPORT && !game.report_ready){
  notice("Submit a fresh accusation before opening the Case Report.");
  return;
 }
 if(view==V_FOLDER_OPEN && next!=V_FOLDER_OPEN)KillTimer(hwnd,FOLDER_TIMER);
 view=next;keyboard_focus=-1;
 if(next!=V_FOLDER_OPEN)folder_progress=100;
 if(next==V_HOME)game.screen=TLE_MENU;
 else if(next==V_CASES)game.screen=TLE_ARCHIVE;
 else if(next==V_BRIEF)game.screen=TLE_BRIEFING;
 else if(next==V_ACCUSATION)game.screen=TLE_ARGUMENT;
 else if(next==V_REPORT)game.screen=TLE_REPORT;
 else if((next>=V_ARCHIVE && next<=V_RESPONSE) || next==V_LINKS)game.screen=TLE_INVESTIGATION;
 else game.screen=TLE_ASSIGNMENT;
 if(next==V_ANALYSIS){evidence_page=(size_t)evidence/4;claim_page=(size_t)claim/4;}
 if(next==V_LINKS || next==V_ACCUSATION)link_page=0;
 refresh();
}
static void apply_display(int size,int contrast){
 display_size=size<14?14:size>22?22:size;high_contrast=contrast!=0;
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
 link_step=LINK_EVIDENCE;evidence_chosen=statement_chosen=interpretation_chosen=0;last_saved_valid=0;keyboard_focus=-1;
 evidence=claim=0;interpretation=TLE_CONTRADICTS;evidence_page=claim_page=0;
 notice("");
}
static int wizard_next(void){
 if(!wizard_can_advance())return 0;
 link_step++;keyboard_focus=-1;return 1;
}
static int wizard_save(void){
 if(link_step!=LINK_REVIEW || !wizard_ready())return 0;
 if(!store_link())return 0;
 const TleClaimCard *c=claim_at((size_t)claim);
 const TleEvidenceCard *e=evidence_at((size_t)evidence);
 last_saved_link=(TleLink){c->record.id,e->record.id,interpretation};
 last_saved_valid=1;link_step=LINK_SAVED;keyboard_focus=-1;
 notice(intro_active()?"Link saved. Ask About This to question the account.":"Link saved. You can question the statement or build another link.");return 1;
}
static int32_t followup_person_id(void){
 const TleCaseContent *c=content();
 if(!c || !c->reveal || !c->reveal->required_count)return 0;
 const TleClaimCard *cl=tle_case_claim(game.active_case,c->reveal->required_links[0].claim_id,game.reveal_unlocked);
 return cl?cl->record.person_id:0;
}
static void request_followup(void){
 const TleClaimCard *old_claim=claim_at((size_t)claim);
 const TleEvidenceCard *old_evidence=evidence_at((size_t)evidence);
 int32_t old_cid=old_claim?old_claim->record.id:0,old_eid=old_evidence?old_evidence->record.id:0;
 if(tle_game_try_reveal(&game)==TLE_ACTION_OK){
  for(size_t i=0;i<claim_count();i++)if(claim_at(i)->record.id==old_cid)claim=(int)i;
  for(size_t i=0;i<evidence_count();i++)if(evidence_at(i)->record.id==old_eid)evidence=(int)i;
  dialogue_person_id=followup_person_id();notice("");change_view(V_RESPONSE);
 }else notice("No follow-up yet. Does the record agree with the statement, or conflict with it?");
}
static void action(int a){
 if(a>=A_CASE_BASE && a<A_CASE_BASE+1000){
  size_t i=(size_t)(a-A_CASE_BASE);const TleCaseInfo *c=tle_case_at(i);char error[200];
  if(!c || tle_case_validate(c,error,sizeof(error))!=TLE_CASE_READY){change_view(V_UNAVAILABLE);return;}
  if(!tle_game_select_case(&game,i))return;
  wizard_reset();suspect=0;last_saved_valid=0;
  evidence_page=claim_page=link_page=0;report_scroll=0;
  for(size_t j=0;j<TLE_MAX_LINKS;j++)selected[j]=0;
  dialogue_person_id=0;notice("");
  ++session_id;started_ms=GetTickCount64();change_view(V_BRIEF);return;
 }
 if(a>=A_LINK_BASE && a<A_LINK_BASE+TLE_MAX_LINKS){
  size_t i=(size_t)(a-A_LINK_BASE);if(i<game.link_count)selected[i]=!selected[i];refresh();return;
 }
 if(a>=A_SUSPECT_BASE && a<A_SUSPECT_BASE+1000){
  int i=a-A_SUSPECT_BASE;
  if(content() && (size_t)i<content()->suspect_count){
   if(intro_active() && content()->suspects[i].id!=first_suspect_id()){
    notice("Start with the first lead on the Evidence Board. Other interviews open afterward.");return;
   }
   suspect=i;notice("");
  }
  refresh();return;
 }
 if(a>=A_INTERPRET_BASE && a<A_INTERPRET_BASE+3){interpretation=a-A_INTERPRET_BASE;interpretation_chosen=1;refresh();return;}
 if(a>=A_CLAIM_BASE && a<A_CLAIM_BASE+1000){
  int i=a-A_CLAIM_BASE;if(claim_at((size_t)i)){claim=i;statement_chosen=1;}refresh();return;
 }
 if(a>=A_EVIDENCE_BASE && a<A_EVIDENCE_BASE+1000){
  int i=a-A_EVIDENCE_BASE;if(evidence_at((size_t)i)){evidence=i;evidence_chosen=1;}refresh();return;
 }
 if(a>=A_SEARCH && a<=A_TIMER){
  TleFeatureContext context={hwnd,&game,session_id,started_ms,apply_display};
  if(a==A_SEARCH)tle_feature_search(&context);
  if(a==A_NOTEBOOK)tle_feature_notebook(&context);
  if(a==A_DISPLAY)tle_feature_display(&context);
  if(a==A_TIMER)tle_feature_timer(&context);
  return;
 }
 switch(a){
 case A_START:change_view(V_FOLDER_CLOSED);break;
 case A_MENU:change_view(V_HOME);break;
 case A_FOLDER_OPEN:animate_folder();break;
 case A_FOLDER_CLOSE:change_view(V_FOLDER_CLOSED);break;
 case A_READ_MEMO:change_view(V_MEMO);break;
 case A_CASES:change_view(V_CASES);break;
 case A_BRIEF:change_view(V_BRIEF);break;
 case A_INVESTIGATE:change_view(V_ANALYSIS);break;
 case A_ANALYSIS:change_view(V_ANALYSIS);break;
 case A_ANALYZE_RECORD:
  link_step=LINK_EVIDENCE;evidence_chosen=evidence_at((size_t)evidence)!=NULL;
  statement_chosen=interpretation_chosen=0;change_view(V_ANALYSIS);break;
 case A_NEW_LINK:wizard_reset();change_view(V_ANALYSIS);break;
 case A_WIZARD_NEXT:wizard_next();refresh();break;
 case A_WIZARD_BACK:
  if(link_step>LINK_EVIDENCE && link_step<=LINK_REVIEW){link_step--;keyboard_focus=-1;}
  refresh();break;
 case A_EDIT_LINK:{
  size_t count=0,index=0;
  for(size_t i=0;i<game.link_count;i++)if(selected[i]){count++;index=i;}
  if(count!=1){notice("Select exactly one saved link to edit.");break;}
  TleLink link=game.links[index];wizard_reset();
  for(size_t i=0;i<claim_count();i++)if(claim_at(i)->record.id==link.claim_id){claim=(int)i;statement_chosen=1;}
  for(size_t i=0;i<evidence_count();i++)if(evidence_at(i)->record.id==link.evidence_id){evidence=(int)i;evidence_chosen=1;}
  interpretation=link.interpretation;interpretation_chosen=1;link_step=LINK_REVIEW;
  change_view(V_ANALYSIS);break;
 }
 case A_SUSPECTS:change_view(V_SUSPECTS);break;
 case A_ACCUSATION:change_view(V_ACCUSATION);break;
 case A_HELP:change_view(V_HELP);break;
 case A_UNAVAILABLE:change_view(V_UNAVAILABLE);break;
 case A_MANAGE:change_view(V_LINKS);break;
 case A_EXPORT:if(game.report_ready)save_report();break;
 case A_OPEN_REPORT:change_view(V_REPORT);break;
 case A_RESPONSE:
  if(!person())break;
  if(person()->id==followup_person_id()){request_followup();break;}
  if(intro_active()){
   notice("Complete the first lead before opening the other interviews.");break;
  }
  if(tle_case_dialogue(game.active_case,person()->id)){
   dialogue_person_id=person()->id;notice("");change_view(V_RESPONSE);
  }else notice("No further interview is recorded for this account.");
  break;
 case A_SAVE_LINK:wizard_save();refresh();break;
 case A_ASK:if(link_step==LINK_SAVED && last_saved_valid)request_followup();break;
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
  size_t indices[TLE_MAX_LINKS],count=0;
  for(size_t i=0;i<game.link_count;i++)if(selected[i])indices[count++]=i;
  if(count<2 || count>3){notice("Select two or three distinct supporting links.");break;}
  if(!person() || tle_game_submit_accusation(&game,person()->id,indices,count)!=TLE_ACTION_OK){
   notice("The argument could not be evaluated. Review your selections.");break;
  }
  report_scroll=0;change_view(V_REPORT);break;
 }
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
static void draw(void){
 int focused_action=keyboard_focus>=0 && keyboard_focus<hit_count?hits[keyboard_focus].action:A_NONE;
 hit_count=0;
 switch(view){
 case V_HOME:draw_home();break;case V_FOLDER_CLOSED:draw_folder(0);break;
 case V_FOLDER_OPEN:draw_folder(1);break;case V_MEMO:draw_memo();break;
 case V_CASES:draw_cases();break;case V_BRIEF:draw_brief();break;
 case V_ARCHIVE:draw_analysis();break;case V_ANALYSIS:draw_analysis();break;
 case V_SUSPECTS:draw_suspects();break;case V_RESPONSE:draw_response();break;
 case V_ACCUSATION:draw_accusation();break;case V_REPORT:draw_report();break;
 case V_HELP:draw_help();break;case V_UNAVAILABLE:draw_unavailable();break;
 case V_LINKS:draw_links();break;
 }
 if(board_notice[0]){
  if(view==V_ANALYSIS)body(305,763,1104,29,wide(board_notice),15,C_MINT);
  else if(view==V_LINKS)body(305,730,1104,40,wide(board_notice),15,C_MINT);
  else if(view==V_ACCUSATION)body(305,686,1104,40,wide(board_notice),15,C_MINT);
 }
 if(focused_action!=A_NONE){
  keyboard_focus=-1;
  for(int i=0;i<hit_count;i++)if(hits[i].action==focused_action){keyboard_focus=i;break;}
 }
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
 switch(view){
 case V_HOME:DestroyWindow(hwnd);break;
 case V_FOLDER_CLOSED:case V_HELP:change_view(V_HOME);break;
 case V_FOLDER_OPEN:case V_MEMO:change_view(V_FOLDER_CLOSED);break;
 case V_CASES:change_view(V_MEMO);break;
 case V_UNAVAILABLE:case V_BRIEF:change_view(V_CASES);break;
 case V_REPORT:change_view(V_ACCUSATION);break;
 case V_RESPONSE:change_view(V_SUSPECTS);break;
 default:change_view(V_BRIEF);break;
 }
}
static LRESULT CALLBACK wndproc(HWND window,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_CREATE:hwnd=window;return 0;
 case WM_SIZE:{RECT r;GetClientRect(window,&r);viewport(r.right,r.bottom);refresh();return 0;}
 case WM_GETMINMAXINFO:{MINMAXINFO *limits=(MINMAXINFO *)lp;limits->ptMinTrackSize.x=1000;limits->ptMinTrackSize.y=650;return 0;}
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:paint(window);return 0;
 case WM_TIMER:
  if(wp==FOLDER_TIMER){folder_progress+=9;if(folder_progress>=100){folder_progress=100;KillTimer(window,FOLDER_TIMER);}refresh();}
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
  if(wp==VK_ESCAPE)escape_back();
  else if(wp==VK_TAB && hit_count){
   int backwards=(GetKeyState(VK_SHIFT)&0x8000)!=0;
   keyboard_focus=backwards?(keyboard_focus<=0?hit_count-1:keyboard_focus-1):(keyboard_focus+1)%hit_count;refresh();
  }else if((wp==VK_RETURN || wp==VK_SPACE) && keyboard_focus>=0 && keyboard_focus<hit_count)action(hits[keyboard_focus].action);
  else if(view==V_REPORT && (wp==VK_NEXT || wp==VK_DOWN))action(A_RDOWN);
  else if(view==V_REPORT && (wp==VK_PRIOR || wp==VK_UP))action(A_RUP);
  return 0;
 case WM_DESTROY:
  KillTimer(window,FOLDER_TIMER);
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
 ShowWindow(window,show);UpdateWindow(window);
 MSG msg;int received;
 while((received=GetMessageW(&msg,NULL,0,0))>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 return received<0?1:(int)msg.wParam;
}
