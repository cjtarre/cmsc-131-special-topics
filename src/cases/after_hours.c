#include "cases.h"

/* Introductory mystery. The staged opening teaches one link before opening the file. */
static const TleSuspect suspects[] = {
    {1, "Alex Reyes", "Lab assistant"},
    {2, "Sam Cruz", "Project technician"},
    {3, "Jamie Lim", "Media assistant"}
};
static const TleClaimCard claims[] = {
    {{101,TLE_ENTRY,1,1,1260,1305,0,1},
     "Alex: I never entered the lab between 9:00 and 9:45 p.m.",0},
    {{102,TLE_PRESENCE,2,1,1314,1318,0,1},
     "Sam: I was never inside the lab between 9:54 and 9:58 p.m.",1},
    {{103,TLE_PRESENCE,1,2,1314,1318,0,0},
     "Alex's follow-up: I was at the staffed front desk from 9:54 to 9:58 p.m.",1},
    {{104,TLE_PRESENCE,3,3,1314,1318,0,0},
     "Jamie: I was in the media booth throughout 9:54 to 9:58 p.m.",1},
    /* Subject 7001 identifies the audit notice; identity 2 is its recipient. */
    {{105,TLE_IDENTITY,7001,0,0,0,2,1},
     "Sam's written account: The audit notice was not addressed to me.",1}
};
static const TleEvidenceCard evidence[] = {
    {{201,TLE_ENTRY,1,1,1302,1302,0,0},
     "E201 - Laboratory entry log", "9:42 p.m. The laboratory access system records Alex Reyes entering. Alex's written statement denies any entry between 9:00 and 9:45. The log establishes an entry, not who committed the murder.",0},
    {{202,TLE_PRESENCE,2,1,1314,1318,0,0},
     "E202 - Incident transcript", "Verified overhead recording transcript, 9:54-9:58 p.m.: Sam enters the lab at 9:54. At 9:56 Sam strikes Dr. Santos with a metal inspection torch during an argument. Sam leaves at 9:58; nobody else enters during this interval.",1},
    {{203,TLE_PRESENCE,1,2,1314,1318,0,0},
     "E203 - Front desk witness note", "Alex left the lab at 9:46. At 9:50, the clerk heard Dr. Santos alive on a call. The clerk confirms Alex remained at the staffed front desk throughout 9:54-9:58. Alex's earlier unauthorized visit ended before the recorded attack.",1},
    {{204,TLE_PRESENCE,3,3,1314,1318,0,0},
     "E204 - Media booth recording", "An uninterrupted booth recording identifies Jamie at the editing desk throughout 9:54-9:58 p.m. Jamie did not leave the booth during that interval. At 10:05 Jamie went to return a microphone and discovered Dr. Santos in the lab.",1},
    {{205,TLE_IDENTITY,7001,0,0,0,2,0},
     "E205 - Audit notice", "Audit notice 7001, 9:47 p.m., addressed to Sam: 'The duplicate invoices carry your approval. Meet me at 9:54. I refer these records for review tomorrow.' It identifies the recipient and meeting. The notice suggests a motive; it does not prove murder.",1}
};
static const char alex_response[] =
    "I lied about returning. I forgot my notebook, and I could lose lab access for coming back after hours. I entered at 9:42 and left at 9:46. Dr. Santos was alive when I left. The front desk clerk saw me afterward. If you think I stayed, ask the clerk to check the later time window.";
static const TleRequiredLink reveal_links[] = {{101,201,TLE_CONTRADICTS}};
static const TleReveal reveal = {
    "Your statement denies an entry. Why does the log record you at 9:42?",
    alex_response,reveal_links,1
};
static const TleDialogue dialogues[] = {
    {1,"Why does the entry log contradict your statement?",alex_response},
    {2,"Why were you asked to meet Dr. Santos about the invoices?",
     "That email was addressed to me. I said otherwise because an audit would make everyone assume the worst. The duplicate invoices were a clerical error. Yes, we were supposed to meet, but a meeting request does not put me inside the lab. Check the recording if you do not believe me."},
    {3,"What can you establish about the later time window?",
     "The booth recording was running while I edited the rehearsal audio. It should show me there the whole time. I only went to the lab at 10:05 to return a microphone. That is when I found Dr. Santos. Please compare the recordings; do not take my word for it."}
};
static const TleRequiredLink required[] = {
    {102,202,TLE_CONTRADICTS}, {103,203,TLE_SUPPORTS}, {104,204,TLE_SUPPORTS}
};
static const TleArgumentSet arguments[] = {{required,3}};
static const TleCaseGuide guide = {
    "At 9:50 p.m., Dr. Santos was alive. By 10:05, she was dead. Someone's account does not fit.",
    "First lead: check Alex's statement against the 9:42 entry log.",
    "Next lead: compare who was in the lab during 9:54-9:58 p.m.",
    101,201
};
static const TleCaseContent content = {
    .briefing = "Dr. Elena Santos, a campus laboratory supervisor, was found dead at 10:05 p.m. The incident file places the attack between 9:54 and 9:58. Three staff members are under investigation. Start with one discrepancy: Alex denies entering before 9:45, but the access log records an entry at 9:42. Establish what that contradiction means before making an accusation. The named witnesses and recordings are reliable facts in this short fictional case.",
    .suspects=suspects,.suspect_count=3,
    .claims=claims,.claim_count=5,
    .evidence=evidence,.evidence_count=5,
    .reveal=&reveal,.culprit_id=2,
    .accepted_arguments=arguments,.argument_count=1,
    .solution = "Sam Cruz killed Dr. Elena Santos during their audit meeting. E202 is evidence of the act, not merely opportunity: the verified recording shows Sam strike Dr. Santos with the inspection torch at 9:56. It also contradicts Sam's denial of being in the lab during 9:54-9:58. E205 establishes that Dr. Santos had called Sam to account for duplicate invoices bearing Sam's approval; Sam's interview admits receiving the notice despite the written denial. The pending review provides a motive, but the notice alone would not establish guilt. E203 places Alex at the front desk throughout the attack window and confirms Dr. Santos was alive after Alex's 9:46 departure. Alex lied to hide unauthorized access, not a murder. E204 independently places Jamie in the booth during the attack and explains the 10:05 discovery. A strong final argument uses the incident recording against Sam's denial and both timed alibis.",
    .dialogues=dialogues,.dialogue_count=3,.guide=&guide
};
const TleCaseInfo tle_after_hours = {
    .id=1,.title="After Hours",
    .focus="An after-hours entry. A concealed meeting. A lie that points to the wrong time.",
    .status="Ready to investigate",.content=&content
};
