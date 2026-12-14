/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
#include <stdio.h>                                      /* Import stdio.h needed by this file. */
#include "evidence.h"                                   /* Import evidence.h needed by this file. */

/* Stop compilation if this C size/offset no longer matches the documented binary contract. */
_Static_assert(sizeof(void *)==4,"Use the 32-bit Windows compiler");

/* main()
 * Run this test executable, print PASS/FAIL outcomes and return a nonzero exit status if a check failed.
 */
/* Function signature: the types show what enters and what this function returns. */
int main(void)
{                                                       /* Open this block. */
    /* Declare or initialize the local/shared value used by the following operations. */
    int failures=0;

    /* Declare or initialize the local/shared value used by the following operations. */
    TleClaim claim={1,TLE_ENTRY,1,1,540,600,0,0};

    /* Declare or initialize the local/shared value used by the following operations. */
    TleEvidence evidence={1,TLE_ENTRY,1,1,582,582,0,0};

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (int kind=TLE_PRESENCE;kind<=TLE_IDENTITY;++kind) {
        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (int negated=0;negated<=1;++negated) {
            /* Repeat the body for the range shown, keeping its index inside the stated bound. */
            for (int variant=0;variant<8;++variant) {
                /* Declare or initialize the local/shared value used by the following operations. */
                int32_t expected,actual;

                /* Declare or initialize the local/shared value used by the following operations. */
                claim=(TleClaim){1,kind,1,1,540,600,17,negated};

                /* Declare or initialize the local/shared value used by the following operations. */
                evidence=(TleEvidence){1,kind,1,1,530,610,17,0};

                /* Check identifiers or bounds before using the selected item. */
                if (kind==TLE_ENTRY) { evidence.start_minute=evidence.end_minute=582; }

                /* Check identifiers or bounds before using the selected item. */
                if (variant==1) { evidence.person_id=2; }

                /* Check identifiers or bounds before using the selected item. */
                if (variant==2) { evidence.location_id=2; }

                /* Check identifiers or bounds before using the selected item. */
                if (variant==3) { evidence.start_minute=evidence.end_minute=601; }

                /* Check identifiers or bounds before using the selected item. */
                if (variant==4) { evidence.start_minute=evidence.end_minute=540; }

                /* Check identifiers or bounds before using the selected item. */
                if (variant==5) { evidence.start_minute=evidence.end_minute=600; }

                /* Check identifiers or bounds before using the selected item. */
                if (variant==6) { evidence.observed_identity=18; }

                /* Choose this branch according to the condition shown below. */
                if (variant==7) { claim.negated=3; }

                /* Compute the evidence classification in C using the same contract
                 * as NASM. This is the reference, not a natural-language parser.
                 */
                expected=tle_evaluate_link_reference(&claim,&evidence);

                /* Declare/call the 32-bit NASM evaluator at the production C boundary. */
                actual=tle_evaluate_link_asm(&claim,&evidence);

                /* Choose this branch according to the condition shown below. */
                if (actual!=expected) { ++failures; }

                /* Print a test result or diagnostic. */
                printf("%s kind %d negated %d variant %d\n",actual==expected ? "PASS" : "FAIL",kind,negated,variant);
            }                                           /* Close the preceding block. */
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Check the required handle/pointer/state before taking this branch.
     * Declare/call the 32-bit NASM evaluator at the production C boundary.
     */
    if (tle_evaluate_link_asm(NULL,&evidence)!=TLE_INSUFFICIENT ||
        tle_evaluate_link_asm(&claim,NULL)!=TLE_INSUFFICIENT) { ++failures; }

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (int a=-1;a<=3;++a) {
        /* Repeat the body for the range shown, keeping its index inside the stated bound. */
        for (int b=-1;b<=3;++b) {
            /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
            int expected=a>=0 && a<=2 && a==b;

            /* Require the match routine to return a valid Boolean rather than an unexpected value. */
            if (tle_interpretation_matches_asm(a,b)!=expected) { ++failures; }
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Print a test result or diagnostic. */
    printf("%d failure(s) in NASM classification and interpretation parity checks.\n",failures);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return failures ? 1 : 0;
}                                                       /* End main(). */
