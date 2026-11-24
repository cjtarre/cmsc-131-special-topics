#include "evidence.h"

static int valid_time(int32_t start, int32_t end)
{
    return start >= 0 && start <= end && end < 1440;
}

int32_t tle_evaluate_link_reference(const TleClaim *claim,
                                    const TleEvidence *evidence)
{
    int agrees;
    if (claim == NULL || evidence == NULL) {
        return TLE_INSUFFICIENT;
    }
    if (claim->negated != 0 && claim->negated != 1) {
        return TLE_INSUFFICIENT;
    }
    if (claim->kind < TLE_PRESENCE || claim->kind > TLE_IDENTITY ||
        claim->kind != evidence->kind || claim->person_id <= 0 ||
        claim->person_id != evidence->person_id) {
        return TLE_INSUFFICIENT;
    }
    if (claim->kind == TLE_IDENTITY) {
        if (claim->expected_identity <= 0 || evidence->observed_identity <= 0) {
            return TLE_INSUFFICIENT;
        }
        agrees = claim->expected_identity == evidence->observed_identity;
    } else {
        if (claim->location_id <= 0 || claim->location_id != evidence->location_id ||
            !valid_time(claim->start_minute, claim->end_minute) ||
            !valid_time(evidence->start_minute, evidence->end_minute)) {
            return TLE_INSUFFICIENT;
        }
        if (evidence->end_minute < claim->start_minute ||
            evidence->start_minute > claim->end_minute) {
            return TLE_INSUFFICIENT;
        }
        if (claim->kind == TLE_ENTRY) {
            /* An entry is a timestamped event, not a period of occupancy. */
            if (evidence->start_minute != evidence->end_minute) {
                return TLE_INSUFFICIENT;
            }
        } else if (!claim->negated &&
                   (evidence->start_minute > claim->start_minute ||
                    evidence->end_minute < claim->end_minute)) {
            return TLE_INSUFFICIENT;
        }
        agrees = 1;
    }
    if (claim->negated) {
        agrees = !agrees;
    }
    return agrees ? TLE_SUPPORTS : TLE_CONTRADICTS;
}

const char *tle_result_name(int32_t result)
{
    switch (result) {
    case TLE_SUPPORTS: return "Supports";
    case TLE_CONTRADICTS: return "Contradicts";
    case TLE_INSUFFICIENT: return "Insufficient Evidence";
    default: return "Pending implementation";
    }
}
