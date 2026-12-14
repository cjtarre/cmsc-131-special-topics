/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
#include <stdio.h>                                      /* Import stdio.h needed by this file. */
#include "cases.h"                                      /* Import cases.h needed by this file. */


/* main()
 * Run this test executable, print PASS/FAIL outcomes and return a nonzero exit status if a check failed.
 */
/* Function signature: the types show what enters and what this function returns. */
int main(void)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    int incomplete = 0;

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i = 0; i < tle_case_count(); ++i) {
        /* Return one catalog entry, or NULL when the index is outside the list. */
        const TleCaseInfo *info = tle_case_at(i);

        /* Declare or initialize the local/shared value used by the following operations. */
        char error[200];

        /* Check the case structure, records, reveal, arguments, interviews and ending metadata before treating it as ready. */
        TleCaseStatus status = tle_case_validate(info, error, sizeof(error));

        /* Print a test result or diagnostic. Supply the next part of the surrounding declaration, call or data entry. */
        printf("%s %s%s%s\n", status == TLE_CASE_READY ? "READY" :
               status == TLE_CASE_PENDING ? "PENDING" : "INVALID",
               info->title, error[0] ? ": " : "", error);

        /* Choose this branch according to the condition shown below. */
        if (status != TLE_CASE_READY) { ++incomplete; }
    }                                                   /* Close the preceding block. */

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return incomplete ? 1 : 0;
}                                                       /* End main(). */
