#include "cases.h"

/* Case 003: verified identity, timed entry, and continuous alibis.
   All evaluator times refer to the evening before the discovery. */
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static const TleSuspect suspects[] = {
    {1, "Mira Velasco", "Student archivist"},
    {2, "Enzo Mercado", "Photographer"},
    {3, "Lia Navarro", "Exhibition curator"}
};
static const TleClaimCard claims[] = {
    {{501, TLE_ENTRY, 1, 1, 1410, 1425, 0, 1}, "Mira: I did not enter the archive room between 11:30 and 11:45 p.m.", 0},
    {{502, TLE_ENTRY, 2, 2, 1430, 1439, 0, 1}, "Enzo: I did not enter the gallery between 11:50 and 11:59 p.m.", 1},
    {{503, TLE_PRESENCE, 1, 3, 1435, 1437, 0, 0}, "Mira: I was at the archive station throughout 11:55-11:57 p.m.", 1},
    {{504, TLE_PRESENCE, 3, 4, 1435, 1437, 0, 0}, "Lia: I was in the security office throughout 11:55-11:57 p.m.", 1},
    {{505, TLE_IDENTITY, 8301, 0, 0, 0, 2, 1}, "Enzo: Visitor credential V-017 was not issued to me.", 1},
    {{506, TLE_IDENTITY, 8302, 0, 0, 0, 2, 1}, "Enzo: I did not sign the approval for photo revision R-03.", 1}
};
static const TleEvidenceCard evidence[] = {
    {{601, TLE_ENTRY, 1, 1, 1418, 1418, 0, 0}, "E601 - Archive room log", "11:38 p.m. - Mira Velasco enters the archive room. The attendant verifies her entry.", 0},
    {{602, TLE_ENTRY, 2, 2, 1415, 1415, 0, 0}, "E602 - Closing-round entry", "11:35 p.m. - Enzo entered the gallery during closing checks. He was seen leaving at 11:40. This record does not cover later entries.", 1},
    {{603, TLE_PRESENCE, 1, 3, 1433, 1439, 0, 0}, "E603 - Archive station record", "11:53-11:59 p.m. - Mira and the archivist reconcile the inventory together. The archivist confirms neither left the station.", 1},
    {{604, TLE_PRESENCE, 3, 4, 1432, 1439, 0, 0}, "E604 - Security office recording", "11:52-11:59 p.m. - Lia is visible in the security office throughout the uncut recording.", 1},
    {{605, TLE_IDENTITY, 8301, 0, 0, 0, 2, 0}, "E605 - Credential register", "V-017 | Issued to Enzo Mercado. The guard verified the photo ID on entry at 11:52 p.m. The matching access record E607 confirms no exit during the incident.", 1},
    {{606, TLE_IDENTITY, 8302, 0, 0, 0, 2, 0}, "E606 - Photo revision approval", "Revision R-03 | Signed approval: Enzo Mercado. Isla flagged a mismatch with the original photograph and requested review. The signature identifies the approver, not who injured Isla.", 1},
    {{607, TLE_ENTRY, 2, 2, 1432, 1432, 0, 0}, "E607 - Verified late entry", "11:52 p.m. - V-017 entered the gallery. The guard verified the holder as Enzo Mercado against E605. Continuous access monitoring confirms no exit until after 11:57 p.m.", 1}
};
static const TleRequiredLink reveal_links[] = {
    {501, 601, TLE_CONTRADICTS}
};
static const TleReveal reveal = {"The archive log records your entry. What did you retrieve?", "I took an inventory copy without asking. I thought it would cause trouble. I returned it and worked at the archive station from 11:53 until 11:59. The inventory copy was unrelated to the incident. I saw a late-entry notation. Ask security for the named register.", reveal_links, COUNT(reveal_links)};
static const TleDialogue dialogues[] = {
    {1, "The archive log records your entry. What did you retrieve?", "I took an inventory copy without asking. I thought it would cause trouble. I returned it and worked at the archive station from 11:53 until 11:59. The inventory copy was unrelated to the incident. I saw a late-entry notation. Ask security for the named register."},
    {2, "Did you return after closing?", "I did not enter the gallery between 11:50 and 11:59 p.m."},
    {3, "Where were you during the incident?", "I was in the security office throughout 11:55-11:57 p.m."}
};
static const TleInterviewQuestion questions[] = {
    {{1, "Did you enter the archive room before closing?", "I did not enter the archive room between 11:30 and 11:45 p.m."}, 501, 0, 0},
    {{1, "What were you working on?", "I was checking exhibition inventory and filing duplicate records."}, 0, 0, 0},
    {{1, "Where were you during the incident?", "I was at the archive station throughout 11:55-11:57 p.m."}, 503, 1, 1},
    {{2, "Did you return after closing?", "I did not enter the gallery between 11:50 and 11:59 p.m."}, 502, 1, 0},
    {{2, "Was V-017 issued to you?", "No. Visitor credential V-017 was not issued to me."}, 505, 1, 0},
    {{2, "Did you approve photo revision R-03?", "I did not sign the approval for photo revision R-03."}, 506, 1, 0},
    {{3, "Where were you during the incident?", "I was in the security office throughout 11:55-11:57 p.m."}, 504, 1, 0},
    {{3, "How are late visitors admitted?", "The guard checks the visitor photo ID against the credential register. Credentials are not transferable."}, 0, 1, 0}
};
static const TleLinkDialogue link_dialogues[] = {
    {{502, 602, TLE_INSUFFICIENT}, {2, "Does the earlier entry resolve your later account?", "That record covers my earlier closing check. It does not establish what happened after 11:50."}},
    {{503, 603, TLE_SUPPORTS}, {1, "Can the archivist confirm your account?", "Yes. We were together until 11:59. I was worried about taking the inventory copy, not the later incident."}},
    {{504, 604, TLE_SUPPORTS}, {3, "What does the office recording show?", "I stayed in the office during the entire interval. The recording is continuous."}},
    {{505, 605, TLE_CONTRADICTS}, {2, "Why was V-017 issued in your name?", "It was issued to me. I did not want the visit connected to the photograph review."}},
    {{506, 606, TLE_CONTRADICTS}, {2, "Why is your signature on revision R-03?", "I approved the revision. Isla questioned the differences from the original. That was the subject of our disagreement."}},
    {{502, 607, TLE_CONTRADICTS}, {2, "What about the verified late entry?", "I returned at 11:52 to discuss the revision. I did not want anyone to know about that visit."}}
};
static const TleRequiredLink required[] = {
    {505, 605, TLE_CONTRADICTS},
    {503, 603, TLE_SUPPORTS},
    {504, 604, TLE_SUPPORTS}
};
static const TleArgumentSet arguments[] = {{required, COUNT(required)}};
static const TleCaseGuide guide = {"One late entry. A credential without a name.", "First lead: interview Mira and compare her account with the archive room log.", "Connect the late credential to its owner. Check the entry and the other alibis.", 501, 601};
static const TleCaseContent content = {
    .briefing = "Isla Santos was found injured at 12:05 a.m. The verified incident window was 11:55-11:57 p.m. the previous evening. Access checks limit possible suspects to three people. A late entry lists V-017 without a name. Begin with Mira and the archive room log.",
    .suspects = suspects, .suspect_count = COUNT(suspects),
    .claims = claims, .claim_count = COUNT(claims),
    .evidence = evidence, .evidence_count = COUNT(evidence),
    .reveal = &reveal, .culprit_id = 2,
    .accepted_arguments = arguments, .argument_count = COUNT(arguments),
    .solution = "Enzo Mercado is responsible for the assault on Isla Santos. E601 explains Mira's unauthorized archive visit, not the assault. E602 covers only an earlier entry and cannot resolve Enzo's later denial. E605 connects V-017 to Enzo. E607 confirms his verified entry at 11:52 and that he did not leave during the incident. E603 and E604 establish continuous alibis for Mira and Lia throughout the incident. The verified access restriction excludes outsiders, leaving Enzo as the only possible suspect. E606 identifies Enzo's approval of a disputed revision and suggests a motive; the signature alone does not establish guilt.",
    .dialogues = dialogues, .dialogue_count = COUNT(dialogues), .guide = &guide,
    .link_dialogues = link_dialogues, .link_dialogue_count = COUNT(link_dialogues),
    .epilogue = "The late credential places Enzo in the gallery. The continuous records clear Mira and Lia. The file is closed and forwarded to the authorities. Isla receives treatment, and the exhibition records are reviewed.",
    .questions = questions, .question_count = COUNT(questions)
};
const TleCaseInfo tle_midnight_exhibit = {
    .id = 3, .title = "The Midnight Exhibit",
    .focus = "Connect a visitor identity across two records.",
    .status = "Ready to investigate", .content = &content
};
