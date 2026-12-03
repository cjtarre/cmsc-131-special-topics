/* Technical fixture for the record format. Case writers replace this sample
   with their own story. This file is linked only into checks, never the game. */
#include "sample_case.h"

static const TleSuspect suspects[] = {
    {1, "Sample A", "Technician"},
    {2, "Sample B", "Assistant"},
    {3, "Sample C", "Visitor"}
};
static const TleClaimCard claims[] = {
    {{101, TLE_ENTRY, 1, 1, 1260, 1320, 0, 1},
     "Sample A denies entering between 9 and 10 p.m.", 0},
    {{102, TLE_PRESENCE, 2, 2, 1260, 1320, 0, 0},
     "Sample B was at reception throughout that hour.", 0}
};
static const TleEvidenceCard evidence[] = {
    {{201, TLE_ENTRY, 1, 1, 1302, 1302, 0, 0},
     "Entry log", "Sample A entered at 9:42 p.m.", 0},
    {{202, TLE_PRESENCE, 2, 2, 1260, 1320, 0, 0},
     "Witness note", "Sample B was at reception from 9 to 10 p.m.", 1}
};
static const TleRequiredLink reveal_links[] = {
    {101, 201, TLE_CONTRADICTS}
};
static const TleReveal reveal = {
    "Why does the entry log show your name?",
    "Sample A revises the statement. A reception witness note becomes available.",
    reveal_links, 1
};
static const TleRequiredLink argument_links[] = {
    {101, 201, TLE_CONTRADICTS},
    {102, 202, TLE_SUPPORTS}
};
static const TleArgumentSet arguments[] = {{argument_links, 2}};
static const TleCaseContent content = {
    .briefing = "Technical data example for contributors.",
    .suspects = suspects, .suspect_count = 3,
    .claims = claims, .claim_count = 2,
    .evidence = evidence, .evidence_count = 2,
    .reveal = &reveal,
    .culprit_id = 1,
    .accepted_arguments = arguments, .argument_count = 1,
    .solution = "Fixture answer only. The production stories need their own fair solution."
};
const TleCaseInfo tle_sample_case = {
    .id = 99, .title = "Record format example", .focus = "Contributor fixture",
    .status = "Test fixture", .content = &content
};
