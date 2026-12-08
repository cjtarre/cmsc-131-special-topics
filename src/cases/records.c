#include "cases.h"
#include <stdio.h>

static int has_text(const char *text)
{
    return text != NULL && text[0] != '\0';
}

const TleSuspect *tle_case_suspect(const TleCaseInfo *info, int32_t id)
{
    if (info == NULL || info->content == NULL || info->content->suspects == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < info->content->suspect_count; ++i) {
        if (info->content->suspects[i].id == id) {
            return &info->content->suspects[i];
        }
    }
    return NULL;
}

const TleClaimCard *tle_case_claim(const TleCaseInfo *info, int32_t id,
                                  int reveal_unlocked)
{
    if (info == NULL || info->content == NULL || info->content->claims == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < info->content->claim_count; ++i) {
        const TleClaimCard *card = &info->content->claims[i];
        if (card->record.id == id && (!card->reveal_only || reveal_unlocked)) {
            return card;
        }
    }
    return NULL;
}

const TleEvidenceCard *tle_case_evidence(const TleCaseInfo *info, int32_t id,
                                        int reveal_unlocked)
{
    if (info == NULL || info->content == NULL || info->content->evidence == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < info->content->evidence_count; ++i) {
        const TleEvidenceCard *card = &info->content->evidence[i];
        if (card->record.id == id && (!card->reveal_only || reveal_unlocked)) {
            return card;
        }
    }
    return NULL;
}

const TleDialogue *tle_case_dialogue(const TleCaseInfo *info, int32_t suspect_id)
{
    if (info == NULL || info->content == NULL || info->content->dialogues == NULL) {
        return NULL;
    }
    for (size_t i = 0; i < info->content->dialogue_count; ++i) {
        if (info->content->dialogues[i].suspect_id == suspect_id) {
            return &info->content->dialogues[i];
        }
    }
    return NULL;
}

const TleLinkDialogue *tle_case_link_dialogue(const TleCaseInfo *info,
                                              int32_t claim_id, int32_t evidence_id)
{
    if (!info || !info->content || !info->content->link_dialogues) return NULL;
    for (size_t i=0; i<info->content->link_dialogue_count; ++i) {
        const TleLinkDialogue *topic=&info->content->link_dialogues[i];
        if (topic->link.claim_id==claim_id && topic->link.evidence_id==evidence_id)
            return topic;
    }
    return NULL;
}

static int fail(char *error, size_t capacity, const char *message)
{
    if (error != NULL && capacity > 0) {
        snprintf(error, capacity, "%s", message);
    }
    return TLE_CASE_INVALID;
}

static int valid_record(int32_t kind, int32_t person, int32_t location,
                        int32_t start, int32_t end, int32_t identity)
{
    if (person <= 0 || kind < TLE_PRESENCE || kind > TLE_IDENTITY) {
        return 0;
    }
    if (kind == TLE_IDENTITY) {
        return identity > 0;
    }
    return location > 0 && start >= 0 && start <= end && end < 1440;
}

static int valid_links(const TleCaseInfo *info, const TleRequiredLink *links,
                        size_t count, int allow_hidden)
{
    if (links == NULL) {
        return 0;
    }
    for (size_t i = 0; i < count; ++i) {
        const TleClaimCard *claim = tle_case_claim(info, links[i].claim_id, allow_hidden);
        const TleEvidenceCard *evidence = tle_case_evidence(info, links[i].evidence_id, allow_hidden);
        if (claim == NULL || evidence == NULL ||
            links[i].interpretation < TLE_SUPPORTS ||
            links[i].interpretation > TLE_INSUFFICIENT ||
            tle_evaluate_link_reference(&claim->record, &evidence->record) != links[i].interpretation) {
            return 0;
        }
        for (size_t j = 0; j < i; ++j) {
            if (links[i].claim_id == links[j].claim_id &&
                links[i].evidence_id == links[j].evidence_id) {
                return 0;
            }
        }
    }
    return 1;
}

TleCaseStatus tle_case_validate(const TleCaseInfo *info, char *error,
                                size_t capacity)
{
    const TleCaseContent *content;
    int hidden_count = 0;
    if (error != NULL && capacity > 0) {
        error[0] = '\0';
    }
    if (info == NULL || info->id <= 0 || !has_text(info->title)) {
        return fail(error, capacity, "Missing case ID or title.");
    }
    content = info->content;
    if (content == NULL) {
        if (error != NULL && capacity > 0) {
            snprintf(error, capacity, "Case content is pending.");
        }
        return TLE_CASE_PENDING;
    }
    if (!has_text(content->briefing) || !has_text(content->solution) ||
        content->suspects == NULL || content->suspect_count != 3 ||
        content->claims == NULL || content->claim_count == 0 ||
        content->evidence == NULL || content->evidence_count == 0 ||
        content->reveal == NULL || content->accepted_arguments == NULL ||
        content->argument_count == 0) {
        return fail(error, capacity, "Fill the briefing, three suspects, records, reveal, arguments, and solution.");
    }
    for (size_t i = 0; i < content->suspect_count; ++i) {
        if (content->suspects[i].id <= 0 || !has_text(content->suspects[i].name) ||
            !has_text(content->suspects[i].role)) {
            return fail(error, capacity, "Suspects need IDs, names, and roles.");
        }
        for (size_t j = 0; j < i; ++j) {
            if (content->suspects[i].id == content->suspects[j].id) {
                return fail(error, capacity, "Duplicate suspect ID.");
            }
        }
    }
    if (tle_case_suspect(info, content->culprit_id) == NULL) {
        return fail(error, capacity, "The culprit must be one of the three suspects.");
    }
    for (size_t i = 0; i < content->claim_count; ++i) {
        const TleClaimCard *card = &content->claims[i];
        const TleClaim *record = &card->record;
        if (record->id <= 0 || !has_text(card->text) ||
            (card->reveal_only != 0 && card->reveal_only != 1) ||
            (record->negated != 0 && record->negated != 1) ||
            !valid_record(record->kind, record->person_id, record->location_id,
                           record->start_minute, record->end_minute, record->expected_identity)) {
            return fail(error, capacity, "Invalid claim text, fields, or visibility.");
        }
        hidden_count += card->reveal_only;
        for (size_t j = 0; j < i; ++j) {
            if (record->id == content->claims[j].record.id) {
                return fail(error, capacity, "Duplicate claim ID.");
            }
        }
    }
    for (size_t i = 0; i < content->evidence_count; ++i) {
        const TleEvidenceCard *card = &content->evidence[i];
        const TleEvidence *record = &card->record;
        if (record->id <= 0 || !has_text(card->title) || !has_text(card->text) ||
            (card->reveal_only != 0 && card->reveal_only != 1) || record->reserved != 0 ||
            !valid_record(record->kind, record->person_id, record->location_id,
                           record->start_minute, record->end_minute, record->observed_identity) ||
            (record->kind == TLE_ENTRY && record->start_minute != record->end_minute)) {
            return fail(error, capacity, "Invalid evidence text, fields, or visibility.");
        }
        hidden_count += card->reveal_only;
        for (size_t j = 0; j < i; ++j) {
            if (record->id == content->evidence[j].record.id) {
                return fail(error, capacity, "Duplicate evidence ID.");
            }
        }
        for (size_t j = 0; j < content->claim_count; ++j) {
            if (record->id == content->claims[j].record.id) {
                return fail(error, capacity, "Claim and evidence IDs must be distinct within a case.");
            }
        }
    }
    if (hidden_count == 0 || !has_text(content->reveal->question) ||
        !has_text(content->reveal->response) || content->reveal->required_count < 1 ||
        content->reveal->required_count > TLE_MAX_REVEAL_LINKS ||
        !valid_links(info, content->reveal->required_links, content->reveal->required_count, 0)) {
        return fail(error, capacity, "Reveal needs 1-2 valid initial links and a new hidden record.");
    }
    for (size_t i = 0; i < content->argument_count; ++i) {
        const TleArgumentSet *argument = &content->accepted_arguments[i];
        if (argument->required_count < TLE_MIN_ARGUMENT_LINKS ||
            argument->required_count > TLE_MAX_ARGUMENT_LINKS ||
            !valid_links(info, argument->required_links, argument->required_count, 1)) {
            return fail(error, capacity, "Accepted arguments need 2-3 distinct links with valid interpretations.");
        }
    }
    if ((content->dialogues == NULL) != (content->dialogue_count == 0)) {
        return fail(error, capacity, "Dialogue pointer and count disagree.");
    }
    if (content->dialogues != NULL) {
        if (content->dialogue_count != content->suspect_count) {
            return fail(error, capacity, "Supply one dialogue for each suspect.");
        }
        for (size_t i = 0; i < content->dialogue_count; ++i) {
            const TleDialogue *d = &content->dialogues[i];
            if (tle_case_suspect(info, d->suspect_id) == NULL ||
                !has_text(d->question) || !has_text(d->response)) {
                return fail(error, capacity, "Dialogue needs a known suspect, question, and response.");
            }
            for (size_t j = 0; j < i; ++j) {
                if (d->suspect_id == content->dialogues[j].suspect_id) {
                    return fail(error, capacity, "Duplicate suspect dialogue.");
                }
            }
        }
    }
    if ((content->link_dialogues == NULL) != (content->link_dialogue_count == 0))
        return fail(error, capacity, "Link dialogue pointer and count disagree.");
    for (size_t i=0; i<content->link_dialogue_count; ++i) {
        const TleLinkDialogue *topic=&content->link_dialogues[i];
        if (!valid_links(info, &topic->link, 1, 1) ||
            !tle_case_suspect(info, topic->dialogue.suspect_id) ||
            !has_text(topic->dialogue.question) || !has_text(topic->dialogue.response))
            return fail(error, capacity, "Link dialogue needs a valid pair and speaker.");
        for (size_t j=0; j<i; ++j)
            if (topic->link.claim_id==content->link_dialogues[j].link.claim_id &&
                topic->link.evidence_id==content->link_dialogues[j].link.evidence_id)
                return fail(error, capacity, "Duplicate link dialogue pair.");
    }
    if ((content->questions == NULL) != (content->question_count == 0) ||
        content->question_count > TLE_MAX_INTERVIEW_QUESTIONS)
        return fail(error, capacity, "Invalid interview question list.");
    for (size_t i=0; i<content->question_count; ++i) {
        const TleInterviewQuestion *q=&content->questions[i];
        const TleClaimCard *cl=q->claim_id?tle_case_claim(info,q->claim_id,1):NULL;
        if (!tle_case_suspect(info,q->dialogue.suspect_id) ||
            !has_text(q->dialogue.question) || !has_text(q->dialogue.response) ||
            (q->reveal_only!=0 && q->reveal_only!=1) ||
            (q->recorded_on_reveal!=0 && q->recorded_on_reveal!=1) ||
            (q->claim_id && (!cl || cl->reveal_only!=q->reveal_only)) ||
            (q->recorded_on_reveal && (!q->reveal_only || !cl)))
            return fail(error, capacity, "Interview question needs a valid speaker, response, and claim stage.");
        if (cl && cl->record.kind!=TLE_IDENTITY && cl->record.person_id!=q->dialogue.suspect_id)
            return fail(error, capacity, "Interview question must match the claim speaker.");
        for (size_t j=0;j<i;j++)
            if (q->claim_id && q->claim_id==content->questions[j].claim_id)
                return fail(error, capacity, "A claim can only have one interview question.");
    }
    if (content->guide != NULL) {
        const TleCaseGuide *g = content->guide;
        if (!has_text(g->hook) || !has_text(g->first_objective) || !has_text(g->next_objective) ||
            content->reveal->required_count != 1 ||
            g->first_claim_id != content->reveal->required_links[0].claim_id ||
            g->first_evidence_id != content->reveal->required_links[0].evidence_id ||
            tle_case_claim(info, g->first_claim_id, 0) == NULL ||
            tle_case_evidence(info, g->first_evidence_id, 0) == NULL) {
            return fail(error, capacity, "Guide needs a hook, objectives, and the initial reveal pair.");
        }
    }
    if (content->ending) {
        const TleCaseEnding *e=content->ending;
        if (!e->beats || !e->beat_count || e->beat_count>6 ||
            !has_text(e->question) || !has_text(e->response) || !has_text(e->resolution))
            return fail(error, capacity, "Ending needs bounded reconstruction and closing dialogue.");
        for (size_t i=0;i<e->beat_count;i++)
            if (!has_text(e->beats[i].time) || !has_text(e->beats[i].title) ||
                !has_text(e->beats[i].text) || !has_text(e->beats[i].sources))
                return fail(error, capacity, "Ending beat needs a time, finding, and sources.");
    }
    return TLE_CASE_READY;
}
