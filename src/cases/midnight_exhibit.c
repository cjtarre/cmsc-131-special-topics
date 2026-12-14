/* Authored Midnight Exhibit data. Credential ownership differs from verified entry, and
 * short snapshots differ from complete alibis.
 */
#include "cases.h"                                      /* Import cases.h needed by this file. */

/* Case 003: credential ownership, independent entry verification, and complete alibis.
   All evaluator times refer to the evening before the discovery. */
/* Define COUNT(a) for later compilation; uses of the name expand to the value/body below. */
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleSuspect suspects[] = {
    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {1, "Mira Velasco", "Student archivist"},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {2, "Enzo Mercado", "Photographer"},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {3, "Lia Navarro", "Exhibition curator"}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleClaimCard claims[] = {
    /* Record 501: entry; subject 1, location 1, start/end 1410/1425, identity/value
     * 0, last flag 1. Read evidence.h for the field meanings.
     */
    {{501, TLE_ENTRY, 1, 1, 1410, 1425, 0, 1}, "Mira: I did not enter the archive room between 11:30 and 11:45 p.m.", 0},

    /* Record 502: entry; subject 2, location 2, start/end 1430/1439, identity/value
     * 0, last flag 1. Read evidence.h for the field meanings.
     */
    {{502, TLE_ENTRY, 2, 2, 1430, 1439, 0, 1}, "Enzo: I did not enter the gallery between 11:50 and 11:59 p.m.", 1},

    /* Record 503: presence; subject 1, location 3, start/end 1435/1437,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{503, TLE_PRESENCE, 1, 3, 1435, 1437, 0, 0}, "Mira: I was at the archive station throughout 11:55-11:57 p.m.", 1},

    /* Record 504: presence; subject 3, location 4, start/end 1435/1437,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{504, TLE_PRESENCE, 3, 4, 1435, 1437, 0, 0}, "Lia: I was in the security office throughout 11:55-11:57 p.m.", 1},

    /* Record 505: identity; subject 8301, location 0, start/end 0/0, identity/value
     * 2, last flag 0. Read evidence.h for the field meanings.
     */
    {{505, TLE_IDENTITY, 8301, 0, 0, 0, 2, 0}, "Enzo: Visitor credential V-017 was issued to me.", 1},

    /* Record 506: identity; subject 8302, location 0, start/end 0/0, identity/value
     * 2, last flag 0. Read evidence.h for the field meanings.
     */
    {{506, TLE_IDENTITY, 8302, 0, 0, 0, 2, 0}, "Enzo: I signed the approval for photo revision R-03.", 1}
};                                                      /* Close the preceding block. */
/* 8301 identifies the credential, not a known person. A raw scan cannot
   establish a personal entry. E607 encodes the independently verified holder
   (Enzo); the player must read E605 to resolve the registration reference. */
/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleEvidenceCard evidence[] = {
    /* Record 601: entry; subject 1, location 1, start/end 1418/1418, identity/value
     * 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{601, TLE_ENTRY, 1, 1, 1418, 1418, 0, 0}, "E601 - Archive room log", "11:38 p.m. - Mira Velasco enters the archive room. The attendant verifies her entry.", 0},

    /* Record 602: entry; subject 2, location 2, start/end 1415/1415, identity/value
     * 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{602, TLE_ENTRY, 2, 2, 1415, 1415, 0, 0}, "E602 - Closing-round entry", "11:35 p.m. - Enzo enters the gallery during closing checks and is seen leaving at 11:40. This record does not cover later entries.", 1},

    /* Record 608: entry; subject 8301, location 2, start/end 1432/1432,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{608, TLE_ENTRY, 8301, 2, 1432, 1432, 0, 0}, "E608 - Gate event log", "11:52 p.m. | G-42 | IN | V-017. The scanner recorded the credential, not the face of its user. The log alone cannot identify who entered.", 1},

    /* Record 605: identity; subject 8301, location 0, start/end 0/0, identity/value
     * 2, last flag 0. Read evidence.h for the field meanings.
     */
    {{605, TLE_IDENTITY, 8301, 0, 0, 0, 2, 0}, "E605 - Credential register", "V-017 | Registered holder: Enzo Mercado | Photo on file. This is the original issuance record, not proof of who used the credential later.", 1},

    /* Record 606: identity; subject 8302, location 0, start/end 0/0, identity/value
     * 2, last flag 0. Read evidence.h for the field meanings.
     */
    {{606, TLE_IDENTITY, 8302, 0, 0, 0, 2, 0}, "E606 - Revision approval", "R-03 | Signed approval: Enzo Mercado. Isla requested a review of the photograph changes, a missing inventory copy, and the curator's early sign-off. The signature establishes approval only.", 1},

    /* Record 609: presence; subject 1, location 3, start/end 1434/1435,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{609, TLE_PRESENCE, 1, 3, 1434, 1435, 0, 0}, "E609 - Inventory workstation snapshot", "11:54-11:55 p.m. - Mira is visible at the archive station. The short recording ends at 11:55; it cannot account for the rest of the incident.", 1},

    /* Record 610: presence; subject 3, location 4, start/end 1436/1437,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{610, TLE_PRESENCE, 3, 4, 1436, 1437, 0, 0}, "E610 - Key counter receipt", "11:56-11:57 p.m. - Lia is observed at the security office key counter. The receipt and attendant cover only this interval.", 1},

    /* Record 603: presence; subject 1, location 3, start/end 1435/1437,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{603, TLE_PRESENCE, 1, 3, 1435, 1437, 0, 0}, "E603 - Archive station recording", "11:55-11:57 p.m. - The separate continuous archive camera shows Mira reconciling inventory with the archivist throughout the interval. Neither leaves the station.", 1},

    /* Record 604: presence; subject 3, location 4, start/end 1435/1437,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{604, TLE_PRESENCE, 3, 4, 1435, 1437, 0, 0}, "E604 - Security office recording", "11:55-11:57 p.m. - The uncut office camera shows Lia from the start of the incident window until its end. She does not leave the office.", 1},

    /* Record 607: entry; subject 2, location 2, start/end 1432/1432, identity/value
     * 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{607, TLE_ENTRY, 2, 2, 1432, 1432, 0, 0}, "E607 - Gate review", "G-42, 11:52 p.m. - The guard independently matched the entrant's face to the registered photo for V-017. All gallery access points were monitored; that entrant did not exit until 11:58. See the register for the name.", 1}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleRequiredLink reveal_links[] = {
    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {501, 601, TLE_CONTRADICTS}
};                                                      /* Close the preceding block. */

/* Define MIRA_REVEAL for later compilation; uses of the name expand to the value/body below. */
#define MIRA_REVEAL "Isla found a missing inventory copy and wanted my access reviewed. I took it without permission. I returned it and worked at the station throughout 11:55-11:57. The records should confirm that. Security also logged a late visitor."

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleReveal reveal = {"The archive log records your entry. What did you retrieve?", MIRA_REVEAL, reveal_links, COUNT(reveal_links)};

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleDialogue dialogues[] = {
    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {1, "The archive log records your entry. What did you retrieve?", MIRA_REVEAL},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {2, "Did you return after closing?", "I did not enter the gallery between 11:50 and 11:59 p.m."},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {3, "Where were you during the incident?", "I was in the security office throughout 11:55-11:57 p.m."}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleInterviewQuestion questions[] = {
    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{1, "Did you enter the archive room before closing?", "I did not enter the archive room between 11:30 and 11:45 p.m."}, 501, 0, 0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{1, "What were you working on?", "Isla found a missing inventory copy assigned to me. I could lose my archive access if it wasn't resolved. I was reconciling the files."}, 0, 0, 0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{1, "Where were you during the incident?", "I was at the archive station throughout 11:55-11:57 p.m."}, 503, 1, 1},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{2, "Did you return after closing?", "I did not enter the gallery between 11:50 and 11:59 p.m. I had already finished the closing check."}, 502, 1, 0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{2, "Was V-017 issued to you?", "Yes. Visitor credential V-017 was issued to me. I had left it with my equipment during closing. A scan would not prove I used it later."}, 505, 1, 0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{2, "Did you approve photo revision R-03?", "I signed the approval for photo revision R-03. Isla wanted a further review. I believed the changes were acceptable."}, 506, 1, 0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{3, "Where were you during the incident?", "I was in the security office throughout 11:55-11:57 p.m. I had gone there to return the keys."}, 504, 1, 0},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {{3, "What had Isla asked you to review?", "She questioned my early sign-off on the exhibition checklist. We spoke before closing. I thought I had resolved it, so I didn't mention the disagreement."}, 0, 1, 0}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleLinkDialogue link_dialogues[] = {
    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{502, 602, TLE_INSUFFICIENT}, {2, "Does the earlier entry resolve your later account?", "That was my earlier closing check. It doesn't establish what happened after 11:50."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{502, 608, TLE_INSUFFICIENT}, {2, "Does the scan show who used the credential?", "It records a card, not a face. Someone else could have picked it up."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{505, 605, TLE_SUPPORTS}, {2, "What does the V-017 register establish?", "It confirms the credential was mine. The register alone doesn't identify its later user."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{506, 606, TLE_SUPPORTS}, {2, "What does your revision approval establish?", "I approved the changes. Isla requested another review, but the signature doesn't establish where I was later."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{503, 609, TLE_INSUFFICIENT}, {1, "Does the snapshot cover the whole incident?", "It ends at 11:55. The station has another camera that covers the rest."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{504, 610, TLE_INSUFFICIENT}, {3, "Does the key counter record cover your account?", "It only covers the time I spent at the counter. The office has a separate continuous recording."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{503, 603, TLE_SUPPORTS}, {1, "Can the archivist confirm the full interval?", "Yes. The camera shows us both throughout the interval. I hid the missing copy because I feared losing my access."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{504, 604, TLE_SUPPORTS}, {3, "What does the full office recording show?", "I stayed there for the entire interval. I should have mentioned Isla's earlier complaint about my sign-off."}},

    /* Store an authored required or discussion pair with its interpretation; the engine still evaluates player findings. */
    {{502, 607, TLE_CONTRADICTS}, {2, "How do you explain the independent gate review?", "The guard matched the entrant's face to the registration photo. I have nothing further to add about the late visit."}}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleRequiredLink required[] = {
    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {502, 607, TLE_CONTRADICTS},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {503, 603, TLE_SUPPORTS},

    /* Store a case-specific ID and its authored metadata/dialogue in this table entry. */
    {504, 604, TLE_SUPPORTS}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleArgumentSet arguments[] = {{required, COUNT(required)}};

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleCaseGuide guide = {"One late entry. A credential without a name.", "First lead: interview Mira and compare her account with the archive room log.", "Distinguish credential ownership from actual use. Check the full incident window for each account.", 501, 601};

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleEndingBeat ending_beats[] = {
    /* Supply the next part of the surrounding declaration, call or data entry. */
    {"11:38 p.m.","Mira's secret was an earlier visit.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Mira retrieved a missing inventory copy without permission. The entry log exposes her lie, but that visit was before the assault.\n\nThe short workstation snapshot is not a full alibi. The separate continuous recording is what accounts for her later.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E601 / Archive room log   +   E609 / Snapshot   +   E603 / Continuous recording"},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {"11:52 p.m.","A credential becomes a verified person.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "V-017 belongs to Enzo. A scan alone could not tell you who used it.\n\nThe guard independently matched the entrant's face to the registered photo. The access review keeps that entrant in the gallery until 11:58. Together, the records identify Enzo's late return.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "E608 / Gate event   +   E605 / Credential register   +   E607 / Gate review"},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {"11:55-11:57 p.m.","No gap in either alibi.",

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "The continuous recordings keep Mira at the archive station and Lia in the security office for the whole incident. Shorter records could not do that.\n\nWith outsiders excluded and Enzo's return verified, the timeline leaves one suspect. His revision approval explains the dispute, not the assault by itself.",

     /* Close the preceding block. */
     "E603 / Archive recording   +   E604 / Security recording   +   E607 / Gate review"}
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleCaseEnding ending = {
    /* Call COUNT with the arguments shown; follow the declaration for its return contract. */
    ending_beats,COUNT(ending_beats),

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "The guard identified you, not just your credential. Mira and Lia are accounted for. Why did you return to see Isla?",

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "I wanted her to withdraw the review of the photo changes. She refused. We argued. I hit her, then left her there.\n\nI thought the card record would leave enough doubt about who had come back.",

    /* Continue the authored story/dialogue text stored in the surrounding case table. */
    "Mira and Lia are cleared by the complete recordings. Enzo's response is added to the findings.\n\nIsla receives treatment. The file and exhibition records are forwarded to the authorities."
};                                                      /* Close the preceding block. */

/* Declare an immutable authored case table/string; the program does not generate these facts at runtime. */
static const TleCaseContent content = {
    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .briefing = "Isla Santos was found injured at 12:05 a.m. The verified incident window was 11:55-11:57 p.m. the previous evening. Controlled access excludes outsiders and limits the possible suspects to three people. Isla had requested a review of several exhibition discrepancies. A late entry lists V-017 without a name. Begin with Mira and the archive room log.",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .suspects = suspects, .suspect_count = COUNT(suspects),

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .claims = claims, .claim_count = COUNT(claims),

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .evidence = evidence, .evidence_count = COUNT(evidence),

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .reveal = &reveal, .culprit_id = 2,

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .accepted_arguments = arguments, .argument_count = COUNT(arguments),

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .solution = "Enzo Mercado is responsible for the assault on Isla Santos. E601 explains Mira's unauthorized archive visit; E609 covers only part of her claimed alibi. E603 covers the entire incident window. E610 is likewise incomplete, but E604 clears Lia throughout the incident. E602 concerns an earlier entry. E608 records only a credential scan; E605 establishes that the credential was issued to Enzo, not that he used it. E607 independently verifies the face of the registered holder at the matching gate event and confirms that he remained in the gallery through the incident. Together with the complete alibis and restricted access, this contradicts Enzo's denial and leaves him as the only possible suspect. E606 supports his revision approval and suggests a motive to conceal the disputed changes, but it does not establish the assault on its own.",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .dialogues = dialogues, .dialogue_count = COUNT(dialogues), .guide = &guide,

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .link_dialogues = link_dialogues, .link_dialogue_count = COUNT(link_dialogues),

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .epilogue = "The verified late entry, not credential ownership alone, places Enzo in the gallery. The complete recordings clear Mira and Lia. The file is closed and forwarded to the authorities. Isla receives treatment, and the exhibition records are reviewed.",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .questions = questions, .question_count = COUNT(questions), .ending = &ending
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
const TleCaseInfo tle_midnight_exhibit = {
    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .id = 3, .title = "The Midnight Exhibit",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .focus = "Distinguish registered identity, verified entry, and complete alibis.",

    /* Attach this authored case field to its data, count or scripted text. C uses it during progression/reporting. */
    .status = "Ready to investigate", .content = &content
};                                                      /* Close the preceding block. */
