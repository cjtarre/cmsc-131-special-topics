/* The ordered list of three cases and safe index-based access to that list. */
#include "cases.h"                                      /* Import cases.h needed by this file. */

/* Declare or initialize the local/shared value used by the following operations. */
static const TleCaseInfo *const cases[] = {
    /* Supply the next part of the surrounding declaration, call or data entry. */
    &tle_after_hours, &tle_final_bow, &tle_midnight_exhibit
};                                                      /* Close the preceding block. */


/* tle_case_count()
 * Return the number of entries in the case catalog.
 */
/* Function signature: the types show what enters and what this function returns. */
size_t tle_case_count(void)
{                                                       /* Open this block. */
    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return sizeof(cases) / sizeof(cases[0]);
}                                                       /* End tle_case_count(). */


/* tle_case_at()
 * Return one catalog entry, or NULL when the index is outside the list.
 */
/* Function signature: the types show what enters and what this function returns. */
const TleCaseInfo *tle_case_at(size_t index)
{                                                       /* Open this block. */
    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return index < tle_case_count() ? cases[index] : NULL;
}                                                       /* End tle_case_at(). */
