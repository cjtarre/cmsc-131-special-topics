/* A readable C implementation of the same evidence rules, plus result names. It supplies
 * expected classifications for comparison tests.
 */
#include "evidence.h"                                   /* Import evidence.h needed by this file. */


/* valid_time()
 * Check that a time interval is ordered and stays inside one case day.
 */
/* Function signature: the types show what enters and what this function returns. */
static int valid_time(int32_t start, int32_t end)
{                                                       /* Open this block. */
    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return start >= 0 && start <= end && end < 1440;
}                                                       /* End valid_time(). */


/* tle_evaluate_link_reference()
 * Compute the evidence classification in C using the same contract as NASM. This is the reference, not a natural-language parser.
 */
/* Function signature: the types show what enters and what this function returns. */
int32_t tle_evaluate_link_reference(const TleClaim *claim,
                                    const TleEvidence *evidence)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    int agrees;

    /* Check the required handle/pointer/state before taking this branch. */
    if (claim == NULL || evidence == NULL) {
        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return TLE_INSUFFICIENT;
    }                                                   /* Close the preceding block. */

    /* Choose this branch according to the condition shown below. */
    if (claim->negated != 0 && claim->negated != 1) {
        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return TLE_INSUFFICIENT;
    }                                                   /* Close the preceding block. */

    /* Check identifiers or bounds before using the selected item. */
    if (claim->kind < TLE_PRESENCE || claim->kind > TLE_IDENTITY ||
        claim->kind != evidence->kind || claim->person_id <= 0 ||
        claim->person_id != evidence->person_id) {
        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return TLE_INSUFFICIENT;
    }                                                   /* Close the preceding block. */

    /* Check identifiers or bounds before using the selected item. */
    if (claim->kind == TLE_IDENTITY) {
        /* Check identifiers or bounds before using the selected item. */
        if (claim->expected_identity <= 0 || evidence->observed_identity <= 0) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return TLE_INSUFFICIENT;
        }                                               /* Close the preceding block. */

        /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
        agrees = claim->expected_identity == evidence->observed_identity;
    /* Finish this block/table entry and continue with the surrounding operation. */
    } else {
        /* Check identifiers or bounds before using the selected item. Check
         * that a time interval is ordered and stays inside one case day.
         */
        if (claim->location_id <= 0 || claim->location_id != evidence->location_id ||
            !valid_time(claim->start_minute, claim->end_minute) ||
            !valid_time(evidence->start_minute, evidence->end_minute)) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return TLE_INSUFFICIENT;
        }                                               /* Close the preceding block. */

        /* Check identifiers or bounds before using the selected item. Supply
         * the next part of the surrounding declaration, call or data entry.
         */
        if (evidence->end_minute < claim->start_minute ||
            evidence->start_minute > claim->end_minute) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return TLE_INSUFFICIENT;
        }                                               /* Close the preceding block. */

        /* Choose this branch according to the condition shown below. */
        if (claim->kind == TLE_ENTRY) {
            /* An entry is a timestamped event, not a period of occupancy. */
            /* Check identifiers or bounds before using the selected item. */
            if (evidence->start_minute != evidence->end_minute) {
                /* Return the computed value/object to the caller; no later line in this function runs on this path. */
                return TLE_INSUFFICIENT;
            }                                           /* Close the preceding block. */

        /* Supply the next part of the surrounding declaration, call or data entry. */
        } else if (!claim->negated &&
                   (evidence->start_minute > claim->start_minute ||
                    evidence->end_minute < claim->end_minute)) {
            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return TLE_INSUFFICIENT;
        }                                               /* Close the preceding block. */

        /* Update the value or counter shown; later checks/drawing use the updated state. */
        agrees = 1;
    }                                                   /* Close the preceding block. */
    if (claim->negated) {                               /* Choose this branch according to the condition shown below. */
        /* Update the value or counter shown; later checks/drawing use the updated state. */
        agrees = !agrees;
    }                                                   /* Close the preceding block. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return agrees ? TLE_SUPPORTS : TLE_CONTRADICTS;
}                                                       /* End tle_evaluate_link_reference(). */


/* tle_result_name()
 * Translate a numeric classification into its readable label.
 */
/* Function signature: the types show what enters and what this function returns. */
const char *tle_result_name(int32_t result)
{                                                       /* Open this block. */
    /* Select one handler from the value shown; the case labels below define the choices. */
    switch (result) {
    case TLE_SUPPORTS: return "Supports";               /* Handle TLE SUPPORTS in this switch branch. */
    case TLE_CONTRADICTS: return "Contradicts";         /* Handle TLE CONTRADICTS in this switch branch. */

    /* Handle TLE INSUFFICIENT in this switch branch. */
    case TLE_INSUFFICIENT: return "Insufficient Evidence";
    default: return "Pending implementation";           /* Handle values not matched by a named switch case. */
    }                                                   /* Close the preceding block. */
}                                                       /* End tle_result_name(). */
