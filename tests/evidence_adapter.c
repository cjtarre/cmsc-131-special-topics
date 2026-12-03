/* Host test adapter only. Production links the NASM object. */
#ifndef TLE_HOST_TEST
#error "Do not link the C evaluator adapter into production."
#endif
#include "evidence.h"
int32_t tle_evaluate_link_asm(const TleClaim *claim,const TleEvidence *evidence)
{
    return tle_evaluate_link_reference(claim,evidence);
}
int32_t tle_interpretation_matches_asm(int32_t computed,int32_t chosen)
{
    return computed>=TLE_SUPPORTS && computed<=TLE_INSUFFICIENT && computed==chosen;
}
