/* Authored After Hours data: one opening contradiction, later accounts, complete alibis,
 * accepted argument and successful ending.
 */
#include "cases.h"                                      /* Import cases.h needed by this file. */

/* Introductory mystery. The staged opening teaches one link before opening the file. */
/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleSuspect suspects[] = {
    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {1, "Alex Reyes", "Lab assistant"},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {2, "Sam Cruz", "Project technician"},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {3, "Jamie Lim", "Media assistant"}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleClaimCard claims[] = {
    /* Record 101: entry; subject 1, location 1, start/end 1260/1305, identity/value
     * 0, last flag 1. Read evidence.h for the field meanings.
     */
    {{101,TLE_ENTRY,1,1,1260,1305,0,1},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Alex: I never entered the lab between 9:00 and 9:45 p.m.",0},

    /* Record 102: presence; subject 2, location 1, start/end 1305/1325,
     * identity/value 0, last flag 1. Read evidence.h for the field meanings.
     */
    {{102,TLE_PRESENCE,2,1,1305,1325,0,1},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Sam: I finished my work before 9:45 p.m. I did not return to the lab afterward.",1},

    /* Record 103: presence; subject 1, location 2, start/end 1308/1320,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{103,TLE_PRESENCE,1,2,1308,1320,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Alex's follow-up: I helped the clerk close the front desk from 9:48 to 10:00 p.m.",1},

    /* Record 104: presence; subject 3, location 3, start/end 1309/1321,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{104,TLE_PRESENCE,3,3,1309,1321,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Jamie: I was editing in the media booth from 9:49 until 10:01 p.m.",1},
    /* Subject 7001 identifies the audit notice; identity 2 is its recipient. */
    /* Record 105: identity; subject 7001, location 0, start/end 0/0, identity/value
     * 2, last flag 1. Read evidence.h for the field meanings.
     */
    {{105,TLE_IDENTITY,7001,0,0,0,2,1},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Sam's written account: The audit notice was not addressed to me.",1}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleEvidenceCard evidence[] = {
    /* Record 201: entry; subject 1, location 1, start/end 1302/1302, identity/value
     * 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{201,TLE_ENTRY,1,1,1302,1302,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E201 - Laboratory entry log", "9:42 p.m. - Alex Reyes enters the laboratory.",0},

    /* Record 202: presence; subject 2, location 1, start/end 1312/1312,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{202,TLE_PRESENCE,2,1,1312,1312,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E202 - Laboratory terminal log", "Verified in-person terminal sign-ins (p.m.)\n9:44 - Alex Reyes | Document lookup\n9:52 - Sam Cruz | Inventory lookup\n\nSession logs do not record departure times.",1},

    /* Record 203: presence; subject 1, location 2, start/end 1308/1320,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{203,TLE_PRESENCE,1,2,1308,1320,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E203 - Front desk witness note", "Closing shift note (p.m.)\n9:46 - Alex leaves the lab.\n9:48-10:00 - Alex and I reconcile the desk inventory together without a break.\n9:50 - I hear Dr. Santos on a call.",1},

    /* Record 204: presence; subject 3, location 3, start/end 1309/1321,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{204,TLE_PRESENCE,3,3,1309,1321,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E204 - Media booth recording", "9:49-10:01 p.m. - Jamie is visible at the editing desk throughout the booth recording.\n\n10:05 p.m. - Jamie returns a microphone to the lab and finds Dr. Santos.",1},

    /* Record 205: identity; subject 7001, location 0, start/end 0/0, identity/value
     * 2, last flag 0. Read evidence.h for the field meanings.
     */
    {{205,TLE_IDENTITY,7001,0,0,0,2,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E205 - Audit notice", "Notice 7001, 9:47 p.m.\nTo: Sam Cruz\n\n'Please reconcile the duplicate invoices under your approval. We need to discuss them before tomorrow's review.'",1}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const char alex_response[] =

    /* Close the preceding block. */
    "All right. I came back for my notebook. I wasn't allowed in after hours; I panicked.\n\nI entered at 9:42 and left at 9:46. Dr. Santos was still alive. I helped the clerk close the front desk from 9:48 to 10:00. Ask the clerk.";

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleRequiredLink reveal_links[] = {{101,201,TLE_CONTRADICTS}};

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleReveal reveal = {
    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "The log shows you entered at 9:42. Why deny it?",

    /* Supply the next part of the surrounding declaration, call or data entry. */
    alex_response,reveal_links,1
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleDialogue dialogues[] = {
    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {1,"The log shows you entered at 9:42. Why deny it?",alex_response},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {2,"What were you doing that evening?",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "I was handling project paperwork. I already gave my statement. If something doesn't fit, show me the record."},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {3,"What happened before you found Dr. Santos?",

     /* Close the preceding block. */
     "I was editing rehearsal audio. At 10:05, I took the microphone back. That's when I found her. Check the booth recording."}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleInterviewQuestion questions[] = {
    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{1,"When were you in the lab?", "I never entered the lab between 9:00 and 9:45 p.m."},101,0,0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{1,"Why were you on campus so late?", "I still had work to finish. I know the office needs a clear timeline."},0,0,0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{1,"Where did you go afterward?", "I helped the clerk close the front desk from 9:48 to 10:00 p.m."},103,1,1},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{2,"Where were you that evening?", "I finished my work before 9:45 p.m. I did not return to the lab afterward."},102,1,0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{2,"Did you receive the audit notice?", "The audit notice was not addressed to me. You can check the paperwork."},105,1,0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{3,"Where were you before the discovery?", "I was editing in the media booth from 9:49 until 10:01 p.m."},104,1,0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{3,"How did you find Dr. Santos?", "At 10:05 I returned a microphone to the lab. That's when I found her."},0,1,0}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleLinkDialogue link_dialogues[] = {
    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{102,202,TLE_CONTRADICTS}, {2,"Why is your name on the terminal log after 9:45?",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "I went back to check the inventory records. I thought the extra visit would raise questions about the audit.\n\nI should have mentioned it. The notice explains the paperwork."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{103,203,TLE_SUPPORTS}, {1,"Tell me more about the front desk note.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "I was afraid the unauthorized visit would cost me my job. Ask the clerk about that shift. Please check the others' accounts too."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{104,204,TLE_SUPPORTS}, {3,"What did you do after the booth recording?",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "I finished editing and returned the microphone. When I reached the lab at 10:05, I found her."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{105,205,TLE_CONTRADICTS}, {2,"The audit notice was addressed to you. Why deny it?",

     /* Close the preceding block. */
     "Yes, the notice was for me. I knew how it would look. I said the invoices were a clerical error. A meeting request alone doesn't prove what happened."}}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleRequiredLink required[] = {
    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {102,202,TLE_CONTRADICTS}, {103,203,TLE_SUPPORTS}, {104,204,TLE_SUPPORTS}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleArgumentSet arguments[] = {{required,3}};

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleCaseGuide guide = {
    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "Alive at 9:50. Found dead at 10:05. One account does not add up.",

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "First lead: read Alex's statement, then check it against the entry log.",

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "Next lead: account for all three suspects from 9:54 to 9:58.",
    /* Supply the next part of the surrounding declaration, call or data entry. */
    101,201
};                                                      /* Close the preceding block. */
/* Shown only after an accepted accusation. The response is an ending scene,
   not a clue the player must somehow collect before submitting. */
/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleEndingBeat ending_beats[] = {
    /* Supply the next part of the surrounding declaration, call or data entry. */
    {"9:42 p.m.", "The first lie was not the answer.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Alex entered the lab despite denying it. But the desk note places him elsewhere during the assault. Dr. Santos was heard alive after he left.\n\nYou found a lie. Then you checked what it actually proved.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E201 / Laboratory entry log   +   E203 / Front desk witness note"},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {"9:52 p.m.", "Sam's account breaks.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Sam said he never returned after 9:45. The verified terminal log places him in the lab at 9:52.\n\nIt does not record his departure or the attack. The contradiction matters, but it needs the rest of the timeline.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E202 / Laboratory terminal log   +   Sam's recorded account"},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {"9:54-9:58 p.m.", "Two alibis. One remaining suspect.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Alex is at the front desk. Jamie is in the media booth. Both records cover the full assault window.\n\nAccess checks exclude outsiders. With Alex and Jamie accounted for, Sam is the only remaining suspect.",

     /* Close the preceding block. */
     "E203 / Front desk witness note   +   E204 / Media booth recording"}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleCaseEnding ending = {
    /* Supply the next part of the surrounding declaration, call or data entry. */
    ending_beats, sizeof(ending_beats)/sizeof(ending_beats[0]),

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "Alex and Jamie are accounted for during the assault. Your account conflicts with the records. What happened after you returned?",

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "I thought I could stop her from reporting the invoices. We argued. I struck her. Then I left her there.\n\nI thought hiding the visit would keep my name out of it.",

    /* Continue the authored story/dialogue text stored in the surrounding case table. */
    "Alex and Jamie are cleared by their verified alibis. Sam's response is added to your findings.\n\nThe laboratory file is closed and forwarded to the authorities."
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleCaseContent content = {
    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .briefing = "At 10:05 p.m., Jamie found Dr. Elena Santos dead in the campus lab.\n\nA fatal assault occurred between 9:54 and 9:58. Access checks rule out anyone besides the three staff under investigation. Begin with Alex's account.\n\nRecord times and identifications are verified.",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .suspects=suspects,.suspect_count=3,

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .claims=claims,.claim_count=5,

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .evidence=evidence,.evidence_count=5,

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .reveal=&reveal,.culprit_id=2,

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .accepted_arguments=arguments,.argument_count=1,

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .solution = "Sam Cruz was responsible for the fatal assault on Dr. Santos between 9:54 and 9:58 p.m.\n\nE202 records Sam at the lab terminal at 9:52, before the incident window. It contradicts his account but does not show when he left or what happened afterward.\n\nE205 identifies Sam as the recipient of an invoice review notice. It suggests a possible motive, not guilt.\n\nAlex's lie hid an unauthorized visit. E203 places Alex at the front desk during the attack and confirms Dr. Santos was alive after Alex left at 9:46.\n\nE204 keeps Jamie in the booth during the same window and explains the 10:05 discovery.\n\nAccess checks exclude outsiders. The verified alibis eliminate Alex and Jamie for the full incident window. Sam remains the only possible suspect. His inaccurate account and the audit notice provide context for the deduction.",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .dialogues=dialogues,.dialogue_count=3,.guide=&guide,

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .link_dialogues=link_dialogues,.link_dialogue_count=4,

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .questions=questions,.question_count=sizeof(questions)/sizeof(questions[0]),

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .ending=&ending,

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .epilogue="The Records Office accepts your findings. Your reconstruction identifies Sam Cruz as the only suspect who could have committed the assault. The audit records provide context for his return. Alex and Jamie are cleared by their verified alibis.\n\nThe laboratory file is closed and forwarded to the authorities. You return the folder to the archive."
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
const TleCaseInfo tle_after_hours = {
    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .id=1,.title="After Hours",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .focus="A late entry. A hidden meeting. Three accounts to test.",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .status="Ready to investigate",.content=&content
};                                                      /* Close the preceding block. */
