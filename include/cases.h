#ifndef TLE_CASES_H
#define TLE_CASES_H

#include <stddef.h>
#include "evidence.h"

#define TLE_MIN_ARGUMENT_LINKS 2
#define TLE_MAX_ARGUMENT_LINKS 3
#define TLE_MAX_REVEAL_LINKS 2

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

typedef struct {
    const char *hook;
    const char *first_objective;
    const char *next_objective;
    int32_t first_claim_id;
    int32_t first_evidence_id;
} TleCaseGuide;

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
} TleCaseContent;

typedef struct {
    int id;
    const char *title;
    const char *focus;
    const char *status;
    /* NULL means the case writer has not supplied the content yet. */
    const TleCaseContent *content;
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
TleCaseStatus tle_case_validate(const TleCaseInfo *info, char *error,
                                size_t error_capacity);

#endif
