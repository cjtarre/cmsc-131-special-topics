#ifndef TLE_EVIDENCE_H
#define TLE_EVIDENCE_H

#include <stddef.h>
#include <stdint.h>

/* These values are shared with asm/records.inc. Keep both files synchronized. */
typedef enum {
    TLE_PENDING = -1,
    TLE_SUPPORTS = 0,
    TLE_CONTRADICTS = 1,
    TLE_INSUFFICIENT = 2
} TleResult;

typedef enum {
    TLE_PRESENCE = 1,
    TLE_ENTRY = 2,
    TLE_IDENTITY = 3
} TleRecordKind;

/* Time is minutes since midnight on one case date. Bounds are inclusive. */
typedef struct {
    int32_t id;
    int32_t kind;
    int32_t person_id;
    int32_t location_id;
    int32_t start_minute;
    int32_t end_minute;
    int32_t expected_identity;
    int32_t negated;
} TleClaim;

typedef struct {
    int32_t id;
    int32_t kind;
    int32_t person_id;
    int32_t location_id;
    int32_t start_minute;
    int32_t end_minute;
    int32_t observed_identity;
    int32_t reserved;
} TleEvidence;

_Static_assert(sizeof(TleClaim) == 32, "Claim layout changed");
_Static_assert(sizeof(TleEvidence) == 32, "Evidence layout changed");
_Static_assert(offsetof(TleClaim, negated) == 28, "Claim offset changed");
_Static_assert(offsetof(TleEvidence, observed_identity) == 24, "Evidence offset changed");

#if defined(_WIN32) && defined(__GNUC__)
#define TLE_CDECL __attribute__((cdecl))
#else
#define TLE_CDECL
#endif

/* Starter NASM entry point returns TLE_PENDING until the owner implements it. */
int32_t TLE_CDECL tle_evaluate_link_asm(const TleClaim *claim,
                                      const TleEvidence *evidence);
/* Returns 1 if correct, 0 if incorrect/invalid, -1 while stubbed. */
int32_t TLE_CDECL tle_interpretation_matches_asm(int32_t computed, int32_t chosen);
int32_t tle_evaluate_link_reference(const TleClaim *claim,
                                    const TleEvidence *evidence);
const char *tle_result_name(int32_t result);

#endif
