/* Find records by stable IDs and validate case data before gameplay uses it. Hidden records are filtered here. */
#include "cases.h"                                      /* Import cases.h needed by this file. */
#include <stdio.h>                                      /* Import stdio.h needed by this file. */


/* has_text()
 * Check whether a required string is present and nonempty.
 */
/* Function signature: the types show what enters and what this function returns. */
static int has_text(const char *text)
{                                                       /* Open this block. */
    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return text != NULL && text[0] != '\0';
}                                                       /* End has_text(). */


/* tle_case_suspect()
 * Look up a suspect by ID; return NULL if the case or ID is unavailable.
 */
/* Function signature: the types show what enters and what this function returns. */
const TleSuspect *tle_case_suspect(const TleCaseInfo *info, int32_t id)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. */
    if (info == NULL || info->content == NULL || info->content->suspects == NULL) {
        return NULL;                                    /* Return no matching object; the caller must handle NULL. */
    }                                                   /* Close the preceding block. */

    /* Walk the suspect roster rather than assuming IDs equal row positions. */
    for (size_t i = 0; i < info->content->suspect_count; ++i) {
        /* Check identifiers or bounds before using the selected item. */
        if (info->content->suspects[i].id == id) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return &info->content->suspects[i];
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */
    return NULL;                                        /* Return no matching object; the caller must handle NULL. */
}                                                       /* End tle_case_suspect(). */


/* tle_case_claim()
 * Look up a claim and hide reveal-only claims before the reveal.
 */
/* Function signature: the types show what enters and what this function returns. */
const TleClaimCard *tle_case_claim(const TleCaseInfo *info, int32_t id,
                                  int reveal_unlocked)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. */
    if (info == NULL || info->content == NULL || info->content->claims == NULL) {
        return NULL;                                    /* Return no matching object; the caller must handle NULL. */
    }                                                   /* Close the preceding block. */

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i = 0; i < info->content->claim_count; ++i) {
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleClaimCard *card = &info->content->claims[i];

        /* Use the reveal state to decide whether this path is available. */
        if (card->record.id == id && (!card->reveal_only || reveal_unlocked)) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return card;
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */
    return NULL;                                        /* Return no matching object; the caller must handle NULL. */
}                                                       /* End tle_case_claim(). */


/* tle_case_evidence()
 * Look up evidence and hide reveal-only evidence before the reveal.
 */
/* Function signature: the types show what enters and what this function returns. */
const TleEvidenceCard *tle_case_evidence(const TleCaseInfo *info, int32_t id,
                                        int reveal_unlocked)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. */
    if (info == NULL || info->content == NULL || info->content->evidence == NULL) {
        return NULL;                                    /* Return no matching object; the caller must handle NULL. */
    }                                                   /* Close the preceding block. */

    /* Walk this case's evidence cards; availability still needs a lookup check. */
    for (size_t i = 0; i < info->content->evidence_count; ++i) {
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleEvidenceCard *card = &info->content->evidence[i];

        /* Use the reveal state to decide whether this path is available. */
        if (card->record.id == id && (!card->reveal_only || reveal_unlocked)) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return card;
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */
    return NULL;                                        /* Return no matching object; the caller must handle NULL. */
}                                                       /* End tle_case_evidence(). */


/* tle_case_dialogue()
 * Find the scripted dialogue for the selected suspect.
 */
/* Function signature: the types show what enters and what this function returns. */
const TleDialogue *tle_case_dialogue(const TleCaseInfo *info, int32_t suspect_id)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. */
    if (info == NULL || info->content == NULL || info->content->dialogues == NULL) {
        return NULL;                                    /* Return no matching object; the caller must handle NULL. */
    }                                                   /* Close the preceding block. */

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i = 0; i < info->content->dialogue_count; ++i) {
        /* Check identifiers or bounds before using the selected item. */
        if (info->content->dialogues[i].suspect_id == suspect_id) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return &info->content->dialogues[i];
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */
    return NULL;                                        /* Return no matching object; the caller must handle NULL. */
}                                                       /* End tle_case_dialogue(). */


/* tle_case_link_dialogue()
 * Find the prepared discussion for one exact claim/evidence pair.
 */
/* Function signature: the types show what enters and what this function returns. */
const TleLinkDialogue *tle_case_link_dialogue(const TleCaseInfo *info,
                                              int32_t claim_id, int32_t evidence_id)
{                                                       /* Open this block. */
    /* Check that the required context/data is present before using it. This line also takes the shown early return. */
    if (!info || !info->content || !info->content->link_dialogues) return NULL;

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i=0; i<info->content->link_dialogue_count; ++i) {
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleLinkDialogue *topic=&info->content->link_dialogues[i];

        /* Check identifiers or bounds before using the selected item. */
        if (topic->link.claim_id==claim_id && topic->link.evidence_id==evidence_id)

            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return topic;
    }                                                   /* Close the preceding block. */
    return NULL;                                        /* Return no matching object; the caller must handle NULL. */
}                                                       /* End tle_case_link_dialogue(). */


/* fail()
 * Write a case-validation error and return the invalid-case status.
 */
/* Function signature: the types show what enters and what this function returns. */
static int fail(char *error, size_t capacity, const char *message)
{                                                       /* Open this block. */
    /* Check storage limits before reading or writing this amount. */
    if (error != NULL && capacity > 0) {
        snprintf(error, capacity, "%s", message);       /* Format narrow text within its buffer limit. */
    }                                                   /* Close the preceding block. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return TLE_CASE_INVALID;
}                                                       /* End fail(). */


/* valid_record()
 * Validate a typed record, including identifiers, kind and relevant time or identity values.
 */
/* Function signature: the types show what enters and what this function returns. */
static int valid_record(int32_t kind, int32_t person, int32_t location,
                        int32_t start, int32_t end, int32_t identity)
{                                                       /* Open this block. */
    /* Check identifiers or bounds before using the selected item. */
    if (person <= 0 || kind < TLE_PRESENCE || kind > TLE_IDENTITY) {
        /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
        return 0;
    }                                                   /* Close the preceding block. */
    /* Check identifiers or bounds before using the selected item. */
    if (kind == TLE_IDENTITY) {
        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return identity > 0;
    }                                                   /* Close the preceding block. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return location > 0 && start >= 0 && start <= end && end < 1440;
}                                                       /* End valid_record(). */


/* valid_links()
 * Validate authored link requirements and reject unknown or duplicate pairs.
 */
/* Function signature: the types show what enters and what this function returns. */
static int valid_links(const TleCaseInfo *info, const TleRequiredLink *links,
                        size_t count, int allow_hidden)
{                                                       /* Open this block. */
    /* Check the required handle/pointer/state before taking this branch. */
    if (links == NULL) {
        /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
        return 0;
    }                                                   /* Close the preceding block. */

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i = 0; i < count; ++i) {
        /* Look up a claim and hide reveal-only claims before the reveal. */
        const TleClaimCard *claim = tle_case_claim(info, links[i].claim_id, allow_hidden);

        /* Look up evidence and hide reveal-only evidence before the reveal. */
        const TleEvidenceCard *evidence = tle_case_evidence(info, links[i].evidence_id, allow_hidden);

        /* Check the required handle/pointer/state before taking this branch.
         * Compute the evidence classification in C using the same contract as NASM. This is
         * the reference, not a natural-language parser.
         */
        if (claim == NULL || evidence == NULL ||
            links[i].interpretation < TLE_SUPPORTS ||
            links[i].interpretation > TLE_INSUFFICIENT ||
            tle_evaluate_link_reference(&claim->record, &evidence->record) != links[i].interpretation) {
            /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
            return 0;
        }                                               /* Close the preceding block. */

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (size_t j = 0; j < i; ++j) {
            /* Check identifiers or bounds before using the selected item. */
            if (links[i].claim_id == links[j].claim_id &&
                links[i].evidence_id == links[j].evidence_id) {
                /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
                return 0;
            }                                           /* Close the preceding block. */
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Return one according to this function's contract, usually a successful check or handled dialog event. */
    return 1;
}                                                       /* End valid_links(). */


/* tle_case_validate()
 * Check the case structure, records, reveal, arguments, interviews and ending metadata before treating it as ready.
 */
/* Function signature: the types show what enters and what this function returns. */
TleCaseStatus tle_case_validate(const TleCaseInfo *info, char *error,
                                size_t capacity)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseContent *content;

    /* Declare or initialize the local/shared value used by the following operations. */
    int hidden_count = 0;

    /* Check storage limits before reading or writing this amount. */
    if (error != NULL && capacity > 0) {
        /* Update the value or counter shown; later checks/drawing use the updated state. */
        error[0] = '\0';
    }                                                   /* Close the preceding block. */

    /* Check that the required context/data is present before using it. */
    if (info == NULL || info->id <= 0 || !has_text(info->title)) {
        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return fail(error, capacity, "Missing case ID or title.");
    }                                                   /* Close the preceding block. */

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    content = info->content;

    /* Check the required handle/pointer/state before taking this branch. */
    if (content == NULL) {
        /* Check storage limits before reading or writing this amount. */
        if (error != NULL && capacity > 0) {
            /* Format narrow text within its buffer limit. */
            snprintf(error, capacity, "Case content is pending.");
        }                                               /* Close the preceding block. */

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return TLE_CASE_PENDING;
    }                                                   /* Close the preceding block. */

    /* Choose this branch according to the condition shown below. */
    if (!has_text(content->briefing) || !has_text(content->solution) ||
        content->suspects == NULL || content->suspect_count != 3 ||
        content->claims == NULL || content->claim_count == 0 ||
        content->evidence == NULL || content->evidence_count == 0 ||
        content->reveal == NULL || content->accepted_arguments == NULL ||
        content->argument_count == 0) {
        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return fail(error, capacity, "Fill the briefing, three suspects, records, reveal, arguments, and solution.");
    }                                                   /* Close the preceding block. */

    /* Walk the suspect roster rather than assuming IDs equal row positions. */
    for (size_t i = 0; i < content->suspect_count; ++i) {
        /* Check identifiers or bounds before using the selected item. Check whether a required string is present and nonempty. */
        if (content->suspects[i].id <= 0 || !has_text(content->suspects[i].name) ||
            !has_text(content->suspects[i].role)) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return fail(error, capacity, "Suspects need IDs, names, and roles.");
        }                                               /* Close the preceding block. */

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (size_t j = 0; j < i; ++j) {
            /* Check identifiers or bounds before using the selected item. */
            if (content->suspects[i].id == content->suspects[j].id) {
                /* Return the computed value/object to the caller; no later line in this function runs on this path. */
                return fail(error, capacity, "Duplicate suspect ID.");
            }                                           /* Close the preceding block. */
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Check the required handle/pointer/state before taking this branch. */
    if (tle_case_suspect(info, content->culprit_id) == NULL) {
        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return fail(error, capacity, "The culprit must be one of the three suspects.");
    }                                                   /* Close the preceding block. */

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i = 0; i < content->claim_count; ++i) {
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleClaimCard *card = &content->claims[i];

        /* Declare or initialize the local/shared value used by the following operations. */
        const TleClaim *record = &card->record;

        /* Check identifiers or bounds before using the selected item. Validate
         * a typed record, including identifiers, kind and relevant time or identity values.
         */
        if (record->id <= 0 || !has_text(card->text) ||
            (card->reveal_only != 0 && card->reveal_only != 1) ||
            (record->negated != 0 && record->negated != 1) ||
            !valid_record(record->kind, record->person_id, record->location_id,
                           record->start_minute, record->end_minute, record->expected_identity)) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return fail(error, capacity, "Invalid claim text, fields, or visibility.");
        }                                               /* Close the preceding block. */

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        hidden_count += card->reveal_only;

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (size_t j = 0; j < i; ++j) {
            /* Check identifiers or bounds before using the selected item. */
            if (record->id == content->claims[j].record.id) {
                /* Return the computed value/object to the caller; no later line in this function runs on this path. */
                return fail(error, capacity, "Duplicate claim ID.");
            }                                           /* Close the preceding block. */
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Walk this case's evidence cards; availability still needs a lookup check. */
    for (size_t i = 0; i < content->evidence_count; ++i) {
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleEvidenceCard *card = &content->evidence[i];

        /* Declare or initialize the local/shared value used by the following operations. */
        const TleEvidence *record = &card->record;

        /* Check identifiers or bounds before using the selected item. Validate
         * a typed record, including identifiers, kind and relevant time or identity values.
         */
        if (record->id <= 0 || !has_text(card->title) || !has_text(card->text) ||
            (card->reveal_only != 0 && card->reveal_only != 1) || record->reserved != 0 ||
            !valid_record(record->kind, record->person_id, record->location_id,
                           record->start_minute, record->end_minute, record->observed_identity) ||
            (record->kind == TLE_ENTRY && record->start_minute != record->end_minute)) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return fail(error, capacity, "Invalid evidence text, fields, or visibility.");
        }                                               /* Close the preceding block. */

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        hidden_count += card->reveal_only;

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (size_t j = 0; j < i; ++j) {
            /* Check identifiers or bounds before using the selected item. */
            if (record->id == content->evidence[j].record.id) {
                /* Return the computed value/object to the caller; no later line in this function runs on this path. */
                return fail(error, capacity, "Duplicate evidence ID.");
            }                                           /* Close the preceding block. */
        }                                               /* Close the preceding block. */

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (size_t j = 0; j < content->claim_count; ++j) {
            /* Check identifiers or bounds before using the selected item. */
            if (record->id == content->claims[j].record.id) {
                /* Return the computed value/object to the caller; no later line in this function runs on this path. */
                return fail(error, capacity, "Claim and evidence IDs must be distinct within a case.");
            }                                           /* Close the preceding block. */
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Use the reveal state to decide whether this path is available. Check whether a required string is present and nonempty. */
    if (hidden_count == 0 || !has_text(content->reveal->question) ||
        !has_text(content->reveal->response) || content->reveal->required_count < 1 ||
        content->reveal->required_count > TLE_MAX_REVEAL_LINKS ||
        !valid_links(info, content->reveal->required_links, content->reveal->required_count, 0)) {
        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return fail(error, capacity, "Reveal needs 1-2 valid initial links and a new hidden record.");
    }                                                   /* Close the preceding block. */

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i = 0; i < content->argument_count; ++i) {
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleArgumentSet *argument = &content->accepted_arguments[i];

        /* Choose this branch according to the condition shown below. Validate
         * authored link requirements and reject unknown or duplicate pairs.
         */
        if (argument->required_count < TLE_MIN_ARGUMENT_LINKS ||
            argument->required_count > TLE_MAX_ARGUMENT_LINKS ||
            !valid_links(info, argument->required_links, argument->required_count, 1)) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return fail(error, capacity, "Accepted arguments need 2-3 distinct links with valid interpretations.");
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Check the required handle/pointer/state before taking this branch. */
    if ((content->dialogues == NULL) != (content->dialogue_count == 0)) {
        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return fail(error, capacity, "Dialogue pointer and count disagree.");
    }                                                   /* Close the preceding block. */

    /* Check the required handle/pointer/state before taking this branch. */
    if (content->dialogues != NULL) {
        /* Choose this branch according to the condition shown below. */
        if (content->dialogue_count != content->suspect_count) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return fail(error, capacity, "Supply one dialogue for each suspect.");
        }                                               /* Close the preceding block. */

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (size_t i = 0; i < content->dialogue_count; ++i) {
            /* Declare or initialize the local/shared value used by the following operations. */
            const TleDialogue *d = &content->dialogues[i];

            /* Check the required handle/pointer/state before taking this
             * branch. Check whether a required string is present and nonempty.
             */
            if (tle_case_suspect(info, d->suspect_id) == NULL ||
                !has_text(d->question) || !has_text(d->response)) {
                /* Return the computed value/object to the caller; no later line in this function runs on this path. */
                return fail(error, capacity, "Dialogue needs a known suspect, question, and response.");
            }                                           /* Close the preceding block. */

            /* Repeat the body for the range shown, keeping its index inside the stated bound. */
            for (size_t j = 0; j < i; ++j) {
                /* Check identifiers or bounds before using the selected item. */
                if (d->suspect_id == content->dialogues[j].suspect_id) {
                    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
                    return fail(error, capacity, "Duplicate suspect dialogue.");
                }                                       /* Close the preceding block. */
            }                                           /* Close the preceding block. */
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Check the required handle/pointer/state before taking this branch. */
    if ((content->link_dialogues == NULL) != (content->link_dialogue_count == 0))

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return fail(error, capacity, "Link dialogue pointer and count disagree.");

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i=0; i<content->link_dialogue_count; ++i) {
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleLinkDialogue *topic=&content->link_dialogues[i];

        /* Check identifiers or bounds before using the selected item. Look up
         * a suspect by ID; return NULL if the case or ID is unavailable.
         */
        if (!valid_links(info, &topic->link, 1, 1) ||
            !tle_case_suspect(info, topic->dialogue.suspect_id) ||
            !has_text(topic->dialogue.question) || !has_text(topic->dialogue.response))

            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return fail(error, capacity, "Link dialogue needs a valid pair and speaker.");

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (size_t j=0; j<i; ++j)

            /* Check identifiers or bounds before using the selected item. */
            if (topic->link.claim_id==content->link_dialogues[j].link.claim_id &&
                topic->link.evidence_id==content->link_dialogues[j].link.evidence_id)

                /* Return the computed value/object to the caller; no later line in this function runs on this path. */
                return fail(error, capacity, "Duplicate link dialogue pair.");
    }                                                   /* Close the preceding block. */

    /* Check the required handle/pointer/state before taking this branch.
     * Supply the next part of the surrounding declaration, call or data entry.
     */
    if ((content->questions == NULL) != (content->question_count == 0) ||
        content->question_count > TLE_MAX_INTERVIEW_QUESTIONS)

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return fail(error, capacity, "Invalid interview question list.");

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i=0; i<content->question_count; ++i) {
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleInterviewQuestion *q=&content->questions[i];

        /* Look up a claim and hide reveal-only claims before the reveal. */
        const TleClaimCard *cl=q->claim_id?tle_case_claim(info,q->claim_id,1):NULL;

        /* Check identifiers or bounds before using the selected item. Check whether a required string is present and nonempty. */
        if (!tle_case_suspect(info,q->dialogue.suspect_id) ||
            !has_text(q->dialogue.question) || !has_text(q->dialogue.response) ||
            (q->reveal_only!=0 && q->reveal_only!=1) ||
            (q->recorded_on_reveal!=0 && q->recorded_on_reveal!=1) ||
            (q->claim_id && (!cl || cl->reveal_only!=q->reveal_only)) ||
            (q->recorded_on_reveal && (!q->reveal_only || !cl)))

            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return fail(error, capacity, "Interview question needs a valid speaker, response, and claim stage.");

        /* Check identifiers or bounds before using the selected item. */
        if (cl && cl->record.kind!=TLE_IDENTITY && cl->record.person_id!=q->dialogue.suspect_id)

            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return fail(error, capacity, "Interview question must match the claim speaker.");

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (size_t j=0;j<i;j++)

            /* Check identifiers or bounds before using the selected item. */
            if (q->claim_id && q->claim_id==content->questions[j].claim_id)

                /* Return the computed value/object to the caller; no later line in this function runs on this path. */
                return fail(error, capacity, "A claim can only have one interview question.");
    }                                                   /* Close the preceding block. */

    /* Check the required handle/pointer/state before taking this branch. */
    if (content->guide != NULL) {
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleCaseGuide *g = content->guide;

        /* Choose this branch according to the condition shown below. Look up a
         * claim and hide reveal-only claims before the reveal.
         */
        if (!has_text(g->hook) || !has_text(g->first_objective) || !has_text(g->next_objective) ||
            content->reveal->required_count != 1 ||
            g->first_claim_id != content->reveal->required_links[0].claim_id ||
            g->first_evidence_id != content->reveal->required_links[0].evidence_id ||
            tle_case_claim(info, g->first_claim_id, 0) == NULL ||
            tle_case_evidence(info, g->first_evidence_id, 0) == NULL) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return fail(error, capacity, "Guide needs a hook, objectives, and the initial reveal pair.");
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */
    if (content->ending) {                              /* Choose this branch according to the condition shown below. */
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleCaseEnding *e=content->ending;

        /* Choose this branch according to the condition shown below. Check whether a required string is present and nonempty. */
        if (!e->beats || !e->beat_count || e->beat_count>6 ||
            !has_text(e->question) || !has_text(e->response) || !has_text(e->resolution))

            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return fail(error, capacity, "Ending needs bounded reconstruction and closing dialogue.");

        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (size_t i=0;i<e->beat_count;i++)

            /* Choose this branch according to the condition shown below. Check
             * whether a required string is present and nonempty.
             */
            if (!has_text(e->beats[i].time) || !has_text(e->beats[i].title) ||
                !has_text(e->beats[i].text) || !has_text(e->beats[i].sources))

                /* Return the computed value/object to the caller; no later line in this function runs on this path. */
                return fail(error, capacity, "Ending beat needs a time, finding, and sources.");
    }                                                   /* Close the preceding block. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return TLE_CASE_READY;
}                                                       /* End tle_case_validate(). */
