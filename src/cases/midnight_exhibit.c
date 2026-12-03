#include "cases.h"

/* Story and UI foundation only. Do not activate production content until the
   case analyst supplies validated records, reveal links and accepted arguments. */
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

static const TleSuspect suspects[] = {
    {1, "Mira Velasco", "Student archivist"},
    {2, "Enzo Mercado", "Photographer"},
    {3, "Lia Navarro", "Exhibition curator"}
};

/* Scripted dialogue is not yet mapped to evaluator claim IDs. */
static const TleDialogue interviews[] = {
    {1, "Did you enter the archive room before closing?", "I did not enter the archive room between 11:30 and 11:45 p.m."},
    {1, "What were you working on?", "I was checking exhibition inventory and filing duplicate records."},
    {2, "Did you return after closing?", "I did not enter the gallery between 11:50 and 11:59 p.m."},
    {2, "Was V-017 issued to you?", "No. Visitor credential V-017 was not issued to me."},
    {2, "Did you approve photo revision R-03?", "I did not sign the approval for photo revision R-03."},
    {3, "Where were you during the incident?", "I was in the security office throughout 11:55-11:57 p.m."},
    {3, "How are late visitors admitted?", "The guard checks the visitor photo ID against the credential register. Credentials are not transferable."},
};

static const TleCaseStory story = {
    .hook = "One late entry. A credential without a name.",
    .briefing = "At 12:05 a.m., Isla Santos was found injured in the gallery. The verified incident window was 11:55-11:57 p.m. on the previous evening. Access checks exclude outsiders. A late entry lists credential V-017 but no name. Begin with Mira and the archive room log.",
    .objective = "Review Mira, Enzo and Lia's accounts. Consider how a visitor credential can be linked to a person.",
    .suspects = suspects, .suspect_count = COUNT(suspects),
    .interviews = interviews, .interview_count = COUNT(interviews)
};

const TleCaseInfo tle_midnight_exhibit = {
    .id = 3,
    .title = "The Midnight Exhibit",
    .focus = "Connect a visitor identity across two records.",
    .status = "Story preview - analysis pending",
    .content = NULL,
    .story = &story
};
