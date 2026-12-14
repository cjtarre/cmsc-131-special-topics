/* Read-only case structures: suspects, clues, interviews, reveals, accepted arguments and post-solution scenes. */
/* Begin a compile-time guard: include/build this block only when the named macro is absent. */
#ifndef TLE_CASES_H

/* Define TLE_CASES_H for later compilation; uses of the name expand to the value/body below. */
#define TLE_CASES_H

#include <stddef.h>                                     /* Import stddef.h needed by this file. */
#include "evidence.h"                                   /* Import evidence.h needed by this file. */

/* Define TLE_MIN_ARGUMENT_LINKS for later compilation; uses of the name expand to the value/body below. */
#define TLE_MIN_ARGUMENT_LINKS 2

/* Define TLE_MAX_ARGUMENT_LINKS for later compilation; uses of the name expand to the value/body below. */
#define TLE_MAX_ARGUMENT_LINKS 3

/* Define TLE_MAX_REVEAL_LINKS for later compilation; uses of the name expand to the value/body below. */
#define TLE_MAX_REVEAL_LINKS 2

/* Define TLE_MAX_INTERVIEW_QUESTIONS for later compilation; uses of the name expand to the value/body below. */
#define TLE_MAX_INTERVIEW_QUESTIONS 64

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Stable record/person/case ID; do not confuse it with a displayed row index. */
    int32_t id;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *name;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *role;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleSuspect;

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Fixed-layout record passed to the evaluator, unlike the display text. */
    TleClaim record;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *text;
    int reveal_only;                                    /* Hide this item until the case reveal is unlocked. */
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleClaimCard;

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Fixed-layout record passed to the evaluator, unlike the display text. */
    TleEvidence record;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *title;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *text;
    int reveal_only;                                    /* Hide this item until the case reveal is unlocked. */
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleEvidenceCard;

/* Start a structure type: these named fields travel together. */
typedef struct {
    int32_t claim_id;                                   /* Stable ID of the statement in this finding. */
    int32_t evidence_id;                                /* Stable ID of the clue in this finding. */
    /* The player-selected Supports/Contradicts/Insufficient classification. */
    int32_t interpretation;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleRequiredLink;

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    const char *question;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *response;

    /* Authored findings that must be present for this reveal or argument. */
    const TleRequiredLink *required_links;
    size_t required_count;                              /* Number of authored findings in this requirement list. */
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleReveal;

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Authored findings that must be present for this reveal or argument. */
    const TleRequiredLink *required_links;
    size_t required_count;                              /* Number of authored findings in this requirement list. */
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleArgumentSet;

/* Optional C-only presentation data. These are not passed to NASM. */
/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    int32_t suspect_id;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *question;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *response;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleDialogue;

/* Optional interactive interview. A nonzero claim_id files the statement when
   the question is answered; recorded_on_reveal collects it during the first
   follow-up instead. These are presentation fields, not NASM records. */
/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    TleDialogue dialogue;
    int32_t claim_id;                                   /* Stable ID of the statement in this finding. */
    int reveal_only;                                    /* Hide this item until the case reveal is unlocked. */

    /* Declare or initialize the local/shared value used by the following operations. */
    int recorded_on_reveal;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleInterviewQuestion;

/* A prepared question about one exact evidence/claim pair. C-only. */
/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    TleRequiredLink link;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleDialogue dialogue;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleLinkDialogue;

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    const char *hook;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *first_objective;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *next_objective;

    /* Declare or initialize the local/shared value used by the following operations. */
    int32_t first_claim_id;

    /* Declare or initialize the local/shared value used by the following operations. */
    int32_t first_evidence_id;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleCaseGuide;

/* Optional, post-solution presentation. Never passed to the evidence checker. */
/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    const char *time;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *title;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *text;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *sources;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleEndingBeat;

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    const TleEndingBeat *beats;

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t beat_count;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *question;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *response;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *resolution;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleCaseEnding;

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    const char *briefing;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleSuspect *suspects;

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t suspect_count;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleClaimCard *claims;

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t claim_count;
    const TleEvidenceCard *evidence;                    /* The selected evidence data used by this operation. */

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t evidence_count;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleReveal *reveal;
    /* Authored culprit used by C when evaluating the final accusation. */
    int32_t culprit_id;

    /* Lists of authored final findings accepted for a strong argument. */
    const TleArgumentSet *accepted_arguments;
    size_t argument_count;                              /* Number of accepted final argument sets. */

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *solution;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleDialogue *dialogues;

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t dialogue_count;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseGuide *guide;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleLinkDialogue *link_dialogues;

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t link_dialogue_count;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *epilogue;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleInterviewQuestion *questions;

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t question_count;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseEnding *ending;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleCaseContent;

/* Read-only narrative preview. No evaluator records, reveal rules or verdicts.
   Case writers may reuse the roster and dialogue when supplying complete content. */
/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    const char *hook;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *briefing;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *objective;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleSuspect *suspects;

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t suspect_count;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleDialogue *interviews;

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t interview_count;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleCaseStory;

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Stable record/person/case ID; do not confuse it with a displayed row index. */
    int id;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *title;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *focus;

    /* Declare or initialize the local/shared value used by the following operations. */
    const char *status;
    /* NULL means the case writer has not supplied the content yet. */
    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseContent *content;
    /* Optional presentation-only story while the production content is NULL. */
    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseStory *story;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleCaseInfo;

/* Start an enum type: named values represent the allowed states. */
typedef enum {
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_CASE_PENDING = -1,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_CASE_INVALID = 0,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_CASE_READY = 1
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleCaseStatus;

/* Declare shared data defined in another source file; do not allocate another copy here. */
extern const TleCaseInfo tle_after_hours;

/* Declare shared data defined in another source file; do not allocate another copy here. */
extern const TleCaseInfo tle_final_bow;

/* Declare shared data defined in another source file; do not allocate another copy here. */
extern const TleCaseInfo tle_midnight_exhibit;

/* Declare tle_case_count so other code can call it with this signature. Return the number of entries in the case catalog. */
size_t tle_case_count(void);

/* Declare tle_case_at so other code can call it with this signature. Return one
 * catalog entry, or NULL when the index is outside the list.
 */
const TleCaseInfo *tle_case_at(size_t index);

/* Declare tle_case_suspect so other code can call it with this signature. Look up a
 * suspect by ID; return NULL if the case or ID is unavailable.
 */
const TleSuspect *tle_case_suspect(const TleCaseInfo *info, int32_t id);

/* tle_case_claim()
 * Look up a claim and hide reveal-only claims before the reveal.
 */
/* Function signature: the types show what enters and what this function returns. */
const TleClaimCard *tle_case_claim(const TleCaseInfo *info, int32_t id,
                                  int reveal_unlocked);

/* tle_case_evidence()
 * Look up evidence and hide reveal-only evidence before the reveal.
 */
/* Function signature: the types show what enters and what this function returns. */
const TleEvidenceCard *tle_case_evidence(const TleCaseInfo *info, int32_t id,
                                        int reveal_unlocked);

/* Declare tle_case_dialogue so other code can call it with this signature. Find the scripted dialogue for the selected suspect. */
const TleDialogue *tle_case_dialogue(const TleCaseInfo *info, int32_t suspect_id);

/* tle_case_link_dialogue()
 * Find the prepared discussion for one exact claim/evidence pair.
 */
/* Function signature: the types show what enters and what this function returns. */
const TleLinkDialogue *tle_case_link_dialogue(const TleCaseInfo *info,
                                              int32_t claim_id, int32_t evidence_id);

/* tle_case_validate()
 * Check the case structure, records, reveal, arguments, interviews and ending metadata before treating it as ready.
 */
/* Function signature: the types show what enters and what this function returns. */
TleCaseStatus tle_case_validate(const TleCaseInfo *info, char *error,
                                size_t error_capacity);

#endif                                                  /* End this compile-time branch or include guard. */
