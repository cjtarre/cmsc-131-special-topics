#include <stdio.h>
#include "evidence.h"

_Static_assert(sizeof(void *) == 4, "Use a 32-bit Windows compiler");

int main(void)
{
    const TleClaim claim = {1, TLE_ENTRY, 1, 1, 540, 600, 0, 1};
    const TleEvidence evidence = {1, TLE_ENTRY, 1, 1, 582, 582, 0, 0};
    int32_t reference = tle_evaluate_link_reference(&claim, &evidence);
    int32_t actual = tle_evaluate_link_asm(&claim, &evidence);
    printf("C reference: %s\nNASM: %s\n", tle_result_name(reference), tle_result_name(actual));
    if (actual == TLE_PENDING) {
        if (tle_interpretation_matches_asm(TLE_SUPPORTS, TLE_SUPPORTS) != TLE_PENDING) {
            puts("FAIL incomplete starter interpretation stub contract.");
            return 1;
        }
        puts("PASS starter bridge: NASM linked and returned its documented stub value.");
        puts("Evidence implementation remains pending. Add full parity and register-preservation tests.");
        return 0;
    }
    if (actual != reference ||
        tle_interpretation_matches_asm(actual, reference) != 1 ||
        tle_interpretation_matches_asm(TLE_PENDING, TLE_PENDING) != 0) {
        puts("FAIL evidence result differs from the C reference.");
        return 1;
    }
    puts("PASS this evidence example. Full parity coverage remains a task for the engine owner.");
    return 0;
}
