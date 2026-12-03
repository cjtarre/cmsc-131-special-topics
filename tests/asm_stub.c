/* Host-only linker stub. It deliberately cannot evaluate any evidence.
   Windows builds use asm/evidence.asm instead. */
#ifndef TLE_HOST_TEST
#error "The assembly test stub must never be included in the Windows app."
#endif
#include "evidence.h"
int32_t tle_evaluate_link_asm(const TleClaim *claim, const TleEvidence *evidence)
{
    (void)claim;
    (void)evidence;
    return TLE_PENDING;
}
int32_t tle_interpretation_matches_asm(int32_t computed, int32_t chosen)
{
    (void)computed;
    (void)chosen;
    return TLE_PENDING;
}
