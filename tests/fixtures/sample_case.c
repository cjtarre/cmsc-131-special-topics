/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
/* Technical fixture for the record format. Case writers replace this sample
   with their own story. This file is linked only into checks, never the game. */
#include "sample_case.h"                                /* Import sample_case.h needed by this file. */

/* Declare or initialize the local/shared value used by the following operations. */
static const TleSuspect suspects[] = {
    /* Supply the next part of the surrounding declaration, call or data entry. */
    {1, "Sample A", "Technician"},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {2, "Sample B", "Assistant"},

    /* Supply the next part of the surrounding declaration, call or data entry. */
    {3, "Sample C", "Visitor"}
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
static const TleClaimCard claims[] = {
    /* Record 101: entry; subject 1, location 1, start/end 1260/1320, identity/value
     * 0, last flag 1. Read evidence.h for the field meanings.
     */
    {{101, TLE_ENTRY, 1, 1, 1260, 1320, 0, 1},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Sample A denies entering between 9 and 10 p.m.", 0},

    /* Record 102: presence; subject 2, location 2, start/end 1260/1320,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{102, TLE_PRESENCE, 2, 2, 1260, 1320, 0, 0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Sample B was at reception throughout that hour.", 0}
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
static const TleEvidenceCard evidence[] = {
    /* Record 201: entry; subject 1, location 1, start/end 1302/1302, identity/value
     * 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{201, TLE_ENTRY, 1, 1, 1302, 1302, 0, 0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Entry log", "Sample A entered at 9:42 p.m.", 0},

    /* Record 202: presence; subject 2, location 2, start/end 1260/1320,
     * identity/value 0, last flag 0. Read evidence.h for the field meanings.
     */
    {{202, TLE_PRESENCE, 2, 2, 1260, 1320, 0, 0},

     /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
     "Witness note", "Sample B was at reception from 9 to 10 p.m.", 1}
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
static const TleRequiredLink reveal_links[] = {
    /* Define/use a shared evidence-classification value; these codes must agree with NASM. */
    {101, 201, TLE_CONTRADICTS}
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
static const TleReveal reveal = {
    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "Why does the entry log show your name?",

    /* Continue the authored display/test string; its characters are data, not instructions interpreted by NASM. */
    "Sample A revises the statement. A reception witness note becomes available.",
    /* Supply the next part of the surrounding declaration, call or data entry. */
    reveal_links, 1
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
static const TleRequiredLink argument_links[] = {
    /* Define/use a shared evidence-classification value; these codes must agree with NASM. */
    {101, 201, TLE_CONTRADICTS},

    /* Define/use a shared evidence-classification value; these codes must agree with NASM. */
    {102, 202, TLE_SUPPORTS}
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
static const TleArgumentSet arguments[] = {{argument_links, 2}};

/* Declare or initialize the local/shared value used by the following operations. */
static const TleCaseContent content = {
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    .briefing = "Technical data example for contributors.",

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    .suspects = suspects, .suspect_count = 3,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    .claims = claims, .claim_count = 2,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    .evidence = evidence, .evidence_count = 2,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    .reveal = &reveal,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    .culprit_id = 1,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    .accepted_arguments = arguments, .argument_count = 1,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    .solution = "Fixture answer only. The production stories need their own fair solution."
};                                                      /* Close the preceding block. */

/* Declare or initialize the local/shared value used by the following operations. */
const TleCaseInfo tle_sample_case = {
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    .id = 99, .title = "Record format example", .focus = "Contributor fixture",

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    .status = "Test fixture", .content = &content
};                                                      /* Close the preceding block. */
