#ifndef TLE_CASES_H
#define TLE_CASES_H

#include <stddef.h>
#include "evidence.h"

#define TLE_MIN_ARGUMENT_LINKS 2
#define TLE_MAX_ARGUMENT_LINKS 3
#define TLE_MAX_REVEAL_LINKS 2
#define TLE_MAX_INTERVIEW_QUESTIONS 64

typedef struct {
    int32_t id;
    const char *name;
    const char *role;
} TleSuspect;

typedef struct {
    TleClaim record;
    const char *text;
    int reveal_only;
} TleClaimCard;

typedef struct {
    TleEvidence record;
    const char *title;
    const char *text;
    int reveal_only;
} TleEvidenceCard;

typedef struct {
    int32_t claim_id;
    int32_t evidence_id;
    int32_t interpretation;
} TleRequiredLink;

typedef struct {
    const char *question;
    const char *response;
    const TleRequiredLink *required_links;
    size_t required_count;
} TleReveal;

typedef struct {
    const TleRequiredLink *required_links;
    size_t required_count;
} TleArgumentSet;

/* Optional C-only presentation data. These are not passed to NASM. */
typedef struct {
    int32_t suspect_id;
    const char *question;
    const char *response;
} TleDialogue;

/* Optional interactive interview. A nonzero claim_id files the statement when
   the question is answered; recorded_on_reveal collects it during the first
   follow-up instead. These are presentation fields, not NASM records. */
typedef struct {
    TleDialogue dialogue;
    int32_t claim_id;
    int reveal_only;
    int recorded_on_reveal;
} TleInterviewQuestion;

/* A prepared question about one exact evidence/claim pair. C-only. */
typedef struct {
    TleRequiredLink link;
    TleDialogue dialogue;
} TleLinkDialogue;

typedef struct {
    const char *hook;
    const char *first_objective;
    const char *next_objective;
    int32_t first_claim_id;
    int32_t first_evidence_id;
} TleCaseGuide;

/* Optional, post-solution presentation. Never passed to the evidence checker. */
typedef struct {
    const char *time;
    const char *title;
    const char *text;
    const char *sources;
} TleEndingBeat;

typedef struct {
    const TleEndingBeat *beats;
    size_t beat_count;
    const char *question;
    const char *response;
    const char *resolution;
} TleCaseEnding;

typedef struct {
    const char *briefing;
    const TleSuspect *suspects;
    size_t suspect_count;
    const TleClaimCard *claims;
    size_t claim_count;
    const TleEvidenceCard *evidence;
    size_t evidence_count;
    const TleReveal *reveal;
    int32_t culprit_id;
    const TleArgumentSet *accepted_arguments;
    size_t argument_count;
    const char *solution;
    const TleDialogue *dialogues;
    size_t dialogue_count;
    const TleCaseGuide *guide;
    const TleLinkDialogue *link_dialogues;
    size_t link_dialogue_count;
    const char *epilogue;
    const TleInterviewQuestion *questions;
    size_t question_count;
    const TleCaseEnding *ending;
} TleCaseContent;

/* Read-only narrative preview. No evaluator records, reveal rules or verdicts.
   Case writers may reuse the roster and dialogue when supplying complete content. */
typedef struct {
    const char *hook;
    const char *briefing;
    const char *objective;
    const TleSuspect *suspects;
    size_t suspect_count;
    const TleDialogue *interviews;
    size_t interview_count;
} TleCaseStory;

typedef struct {
    int id;
    const char *title;
    const char *focus;
    const char *status;
    /* NULL means the case writer has not supplied the content yet. */
    const TleCaseContent *content;
    /* Optional presentation-only story while the production content is NULL. */
    const TleCaseStory *story;
} TleCaseInfo;

typedef enum {
    TLE_CASE_PENDING = -1,
    TLE_CASE_INVALID = 0,
    TLE_CASE_READY = 1
} TleCaseStatus;

extern const TleCaseInfo tle_after_hours;
extern const TleCaseInfo tle_final_bow;
extern const TleCaseInfo tle_midnight_exhibit;
size_t tle_case_count(void);
const TleCaseInfo *tle_case_at(size_t index);
const TleSuspect *tle_case_suspect(const TleCaseInfo *info, int32_t id);
const TleClaimCard *tle_case_claim(const TleCaseInfo *info, int32_t id,
                                  int reveal_unlocked);
const TleEvidenceCard *tle_case_evidence(const TleCaseInfo *info, int32_t id,
                                        int reveal_unlocked);
const TleDialogue *tle_case_dialogue(const TleCaseInfo *info, int32_t suspect_id);
const TleLinkDialogue *tle_case_link_dialogue(const TleCaseInfo *info,
                                              int32_t claim_id, int32_t evidence_id);
TleCaseStatus tle_case_validate(const TleCaseInfo *info, char *error,
                                size_t error_capacity);

#endif
