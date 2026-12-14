/* Test fixture/harness. It verifies behavior and is not linked as the production evaluator. */
/* Host-only linker stub. It deliberately cannot evaluate any evidence. Windows builds use asm/evidence.asm instead. */
/* Begin a compile-time guard: include/build this block only when the named macro is absent. */
#ifndef TLE_HOST_TEST

/* Stop compilation deliberately if this forbidden build configuration is selected. */
#error "The assembly test stub must never be included in the Windows app."
#endif                                                  /* End this compile-time branch or include guard. */
#include "evidence.h"                                   /* Import evidence.h needed by this file. */

/* tle_evaluate_link_asm()
 * Test-only linker stub: return Pending instead of pretending that assembly evaluation succeeded.
 */
/* Function signature: the types show what enters and what this function returns. */
int32_t tle_evaluate_link_asm(const TleClaim *claim, const TleEvidence *evidence)
{                                                       /* Open this block. */
    /* Mark this argument as intentionally unused; this stub does not read or change it. */
    (void)claim;

    /* Mark this argument as intentionally unused; this stub does not read or change it. */
    (void)evidence;

    /* Return Pending (-1); test stubs must not fabricate a valid classification. */
    return TLE_PENDING;
}                                                       /* End tle_evaluate_link_asm(). */

/* tle_interpretation_matches_asm()
 * Test-only linker stub: return Pending instead of pretending that assembly evaluation succeeded.
 */
/* Function signature: the types show what enters and what this function returns. */
int32_t tle_interpretation_matches_asm(int32_t computed, int32_t chosen)
{                                                       /* Open this block. */
    /* Mark this argument as intentionally unused; this stub does not read or change it. */
    (void)computed;

    /* Mark this argument as intentionally unused; this stub does not read or change it. */
    (void)chosen;

    /* Return Pending (-1); test stubs must not fabricate a valid classification. */
    return TLE_PENDING;
}                                                       /* End tle_interpretation_matches_asm(). */
