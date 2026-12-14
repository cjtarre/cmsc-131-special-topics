/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
/* Host test adapter only. Production links the NASM object. */
/* Begin a compile-time guard: include/build this block only when the named macro is absent. */
#ifndef TLE_HOST_TEST

/* Stop compilation deliberately if this forbidden build configuration is selected. */
#error "Do not link the C evaluator adapter into production."
#endif                                                  /* End this compile-time branch or include guard. */
#include "evidence.h"                                   /* Import evidence.h needed by this file. */

/* tle_evaluate_link_asm()
 * Host-only replacement used in tests. It uses C behavior and is not linked as the production NASM routine.
 */
/* Function signature: the types show what enters and what this function returns. */
int32_t tle_evaluate_link_asm(const TleClaim *claim,const TleEvidence *evidence)
{                                                       /* Open this block. */
    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return tle_evaluate_link_reference(claim,evidence);
}                                                       /* End tle_evaluate_link_asm(). */

/* tle_interpretation_matches_asm()
 * Host-only replacement used in tests. It uses C behavior and is not linked as the production NASM routine.
 */
/* Function signature: the types show what enters and what this function returns. */
int32_t tle_interpretation_matches_asm(int32_t computed,int32_t chosen)
{                                                       /* Open this block. */
    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return computed>=TLE_SUPPORTS && computed<=TLE_INSUFFICIENT && computed==chosen;
}                                                       /* End tle_interpretation_matches_asm(). */
