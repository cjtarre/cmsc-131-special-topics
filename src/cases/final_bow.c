/* Authored Final Bow data. An automatic cue is not proof of a person at the booth; the full alibis are needed. */
#include "cases.h"                                      /* Import cases.h needed by this file. */

/* Cue mode is an identity comparison about a system event, not a person.
   Subject 8201 = cue 41; value 1 = automatic, value 2 = manual.
   Subject 8202 = voucher 82; identity 1 = Felix Ramos. */
/* Define COUNT(a) for later compilation; uses of the name expand to the value/body below. */
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleSuspect suspects[] = {
    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {1, "Felix Ramos", "Stage manager"},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {2, "Nico Dela Cruz", "Lead actor"},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {3, "Bea Lim", "Props coordinator"}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleClaimCard claims[] = {
    /* Record 301: entry; subject 1, location 1, start/end 1274/1278, identity/value
     * 0, last flag 1. Read evidence.h for the field meanings.
     */
    {{301,TLE_ENTRY,1,1,1274,1278,0,1},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Felix: I did not enter backstage between 9:14 and 9:18 p.m.",0},

    /* Record 302: presence; subject 1, location 2, start/end 1277/1280,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{302,TLE_PRESENCE,1,2,1277,1280,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Felix's follow-up: I was at the control booth throughout 9:17-9:20 p.m.",1},

    /* Record 303: presence; subject 2, location 3, start/end 1277/1280,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{303,TLE_PRESENCE,2,3,1277,1280,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Nico: I was on stage throughout 9:17-9:20 p.m.",1},

    /* Record 304: presence; subject 3, location 4, start/end 1277/1280,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{304,TLE_PRESENCE,3,4,1277,1280,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Bea: I was at the equipment desk throughout 9:17-9:20 p.m.",1},

    /* Record 305: identity; subject 8201, location 0, start/end 0/0, identity/value
     * 2, last flag 0. Read evidence.h for the field meanings.
     */
    {{305,TLE_IDENTITY,8201,0,0,0,2,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Felix: Cue 41 was triggered manually. I was responsible for it.",1},

    /* Record 306: identity; subject 8202, location 0, start/end 0/0, identity/value
     * 1, last flag 1. Read evidence.h for the field meanings.
     */
    {{306,TLE_IDENTITY,8202,0,0,0,1,1},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Felix: I did not approve production voucher 82.",1}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleEvidenceCard evidence[] = {
    /* Record 401: entry; subject 1, location 1, start/end 1276/1276, identity/value
     * 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{401,TLE_ENTRY,1,1,1276,1276,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E401 - Backstage entry note", "9:16 p.m. - The usher personally sees Felix enter backstage. His access card records the same entry.",0},

    /* Record 402: presence; subject 1, location 2, start/end 1274/1274,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{402,TLE_PRESENCE,1,2,1274,1274,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E402 - Booth check", "9:14 p.m. - The usher sees Felix at the control booth. No later booth observation is recorded. This note cannot account for the full incident window.",1},

    /* Record 403: presence; subject 2, location 3, start/end 1270/1282,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{403,TLE_PRESENCE,2,3,1270,1282,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E403 - Performance recording", "9:10-9:22 p.m. - Nico remains continuously visible on stage in the uncut performance recording. This includes the full 9:17-9:20 incident window.",1},

    /* Record 404: presence; subject 3, location 4, start/end 1275/1282,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{404,TLE_PRESENCE,3,4,1275,1282,0,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E404 - Equipment handover", "9:15-9:22 p.m. - Bea and the equipment officer complete the handover together without a break. Both signatures and the officer's verified account cover this interval.",1},

    /* Record 405: identity; subject 8201, location 0, start/end 0/0, identity/value
     * 1, last flag 0. Read evidence.h for the field meanings.
     */
    {{405,TLE_IDENTITY,8201,0,0,0,1,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E405 - Cue configuration", "Cue 41 | Mode: AUTOMATIC | Scheduled: 9:19 p.m. | Executed: 9:19 p.m.\n\nNo manual trigger is recorded. The verified execution log does not identify a person at the booth.",1},

    /* Record 406: identity; subject 8202, location 0, start/end 0/0, identity/value
     * 1, last flag 0. Read evidence.h for the field meanings.
     */
    {{406,TLE_IDENTITY,8202,0,0,0,1,0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E406 - Production voucher", "Voucher 82 | Verified approval: Felix Ramos.\n\nClara requested a review of the duplicate reimbursement before the next production meeting. Approval establishes responsibility for the paperwork, not the assault.",1}
};                                                      /* Close the preceding block. */

/* Define FELIX_REVEAL for later compilation; uses of the name expand to the value/body below. */
#define FELIX_REVEAL "I went backstage for a headset. I should have said so. I left before 9:17 and was at the control booth throughout 9:17-9:20. Cue 41 ran at 9:19. Check the booth note and cue log."

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleRequiredLink reveal_links[] = {{301,401,TLE_CONTRADICTS}};

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleReveal reveal = {
    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "The usher saw you enter at 9:16. Why deny going backstage?",

    /* Call COUNT with the arguments shown; follow the declaration for its return contract. */
    FELIX_REVEAL,reveal_links,COUNT(reveal_links)
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleDialogue dialogues[] = {
    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {1,"The usher saw you enter at 9:16. Why deny going backstage?",FELIX_REVEAL},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {2,"Where were you during the final scene?","On stage. The recording covers my whole scene, including 9:17-9:20."},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {3,"Where were you during the incident?","At the equipment desk with the officer. We finished the handover together."}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleInterviewQuestion questions[] = {
    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{1,"Did you enter backstage during the final scene?","I did not enter backstage between 9:14 and 9:18 p.m."},301,0,0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{1,"What was your responsibility that night?","I managed the stage cues and headset checks. The last scene was busy."},0,0,0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{1,"Where were you during the incident?","I was at the control booth throughout 9:17-9:20 p.m."},302,1,1},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{1,"How did the final cue execute?","Cue 41 was triggered manually. I was responsible for it."},305,1,0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{1,"Did you approve voucher 82?","No. I did not approve production voucher 82."},306,1,0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{2,"Where were you at 9:17-9:20 p.m.?","I was on stage throughout that interval. The recording should show it."},303,1,0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{2,"When did you leave the stage?","After the performance ended at 9:22. I heard about Clara afterward."},0,1,0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{3,"Where were you during the incident?","I was at the equipment desk throughout 9:17-9:20 p.m."},304,1,0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{3,"Who can confirm your handover?","The equipment officer was with me the whole time. We signed the handover together."},0,1,0}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleLinkDialogue link_dialogues[] = {
    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{302,402,TLE_INSUFFICIENT},{1,"Does a sighting at 9:14 cover the later incident?","The usher saw me earlier. That note doesn't say where I was from 9:17 to 9:20. I said the cue would explain it."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{302,405,TLE_INSUFFICIENT},{1,"Does a cue log identify someone at the booth?","The log records an execution mode. It doesn't name a person at the controls."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{305,405,TLE_CONTRADICTS},{1,"Why claim a manual trigger when cue 41 ran automatically?","I thought it would be enough to explain the booth. An automatic cue doesn't need someone standing there."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{306,406,TLE_CONTRADICTS},{1,"Why deny approving voucher 82?","I approved it. Clara wanted to review the duplicate reimbursement. I knew how that would look, but paperwork alone doesn't prove an assault."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{303,403,TLE_SUPPORTS},{2,"Does the recording cover the whole incident window?","Yes. I'm visible through the final scene until 9:22. The recording is uncut."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{304,404,TLE_SUPPORTS},{3,"Was the handover continuous?","Yes. The equipment officer and I were together from 9:15 to 9:22. We did not leave the desk."}}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleRequiredLink required[] = {
    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {305,405,TLE_CONTRADICTS},{303,403,TLE_SUPPORTS},{304,404,TLE_SUPPORTS}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleArgumentSet arguments[] = {{required,COUNT(required)}};

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleCaseGuide guide = {
    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "The last cue ran on time. That does not tell you who was at the controls.",

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "First lead: compare Felix's account with the backstage entry note.",

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "Test the booth alibi. Account for all three suspects from 9:17 to 9:20.",301,401
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleEndingBeat ending_beats[] = {
    /* Supply the next part of the surrounding declaration, call or data entry. */
    {"9:16 p.m.","An entry Felix tried to hide.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "The usher saw Felix enter backstage. His first account was false. He then claimed he had returned to the booth before the assault.\n\nThe entry establishes a visit. It does not establish where he was for the entire incident.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E401 / Backstage entry note   +   Felix's first account"},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {"9:19 p.m.","The cue did not need him.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Felix claimed a manual trigger. Cue 41 ran automatically. The booth sighting was at 9:14, before the incident.\n\nNeither record verifies Felix at the booth from 9:17 to 9:20. A cue on schedule is not a person accounted for.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E402 / Booth check   +   E405 / Cue configuration"},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {"9:17-9:20 p.m.","The full interval matters.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Nico remains on stage in the uncut recording. Bea stays with the equipment officer. Both alibis cover the entire incident.\n\nAccess checks exclude outsiders. Felix remains the only possible suspect. The voucher dispute gives context, not proof by itself.",
     /* Close the preceding block. */
     "E403 / Performance recording   +   E404 / Equipment handover"}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleCaseEnding ending = {
    /* Call COUNT with the arguments shown; follow the declaration for its return contract. */
    ending_beats,COUNT(ending_beats),

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "The cue ran without a manual trigger. Nico and Bea are accounted for. What happened when you went backstage to see Clara?",

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "Clara wanted the reimbursement reviewed. We argued. I shoved her and she fell.\n\nI left instead of getting help. I thought the cue would make it look like I had stayed at the booth.",

    /* Continue the authored story/dialogue text stored in the surrounding case table. */
    "Nico and Bea are cleared by their verified alibis. Felix's response is added to the findings.\n\nClara receives treatment. The file and voucher records are forwarded to the authorities."
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleCaseContent content = {
    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .briefing="At 9:25 p.m., Clara Mendoza was found unconscious backstage after an assault. The verified incident window is 9:17-9:20 p.m. Access checks exclude anyone other than the three people under investigation.\n\nFelix denies entering backstage during the final scene. Begin with his account. Record times and identifications are verified.",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .suspects=suspects,.suspect_count=COUNT(suspects),

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .claims=claims,.claim_count=COUNT(claims),

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .evidence=evidence,.evidence_count=COUNT(evidence),

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .reveal=&reveal,.culprit_id=1,

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .accepted_arguments=arguments,.argument_count=COUNT(arguments),

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .solution="Felix Ramos was responsible for the assault on Clara Mendoza between 9:17 and 9:20 p.m.\n\nE401 contradicts his initial denial of entering backstage. E402 records him at the booth only at 9:14. It cannot establish an alibi during the later incident. E405 records cue 41 as automatic, contradicting his claim of a manual trigger. It does not identify anyone at the booth.\n\nE403 keeps Nico on stage throughout the full incident. E404 keeps Bea with the equipment officer for that entire window. With outsiders excluded by the access checks, Felix is the only remaining possible suspect.\n\nE406 contradicts Felix's denial of approving voucher 82. Clara's requested review supplies a possible motive, but approval alone does not establish the assault. The accepted argument combines the broken cue account with both complete alibis.",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .dialogues=dialogues,.dialogue_count=COUNT(dialogues),.guide=&guide,

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .link_dialogues=link_dialogues,.link_dialogue_count=COUNT(link_dialogues),

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .epilogue="The automatic cue did not establish Felix at the booth. The complete stage recording and equipment handover clear Nico and Bea. The file is closed and forwarded to the authorities. Clara receives treatment, and the duplicate reimbursement is referred for review.",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .questions=questions,.question_count=COUNT(questions),.ending=&ending
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
const TleCaseInfo tle_final_bow = {
    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .id=2,.title="The Final Bow",.focus="Test an alibi against timed observations.",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .status="Ready to investigate",.content=&content
};                                                      /* Close the preceding block. */
