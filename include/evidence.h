/* The C/NASM contract: record kinds, result codes, eight-field structures, layout checks and callable routines. */
/* Begin a compile-time guard: include/build this block only when the named macro is absent. */
#ifndef TLE_EVIDENCE_H

/* Define TLE_EVIDENCE_H for later compilation; uses of the name expand to the value/body below. */
#define TLE_EVIDENCE_H

#include <stddef.h>                                     /* Import stddef.h needed by this file. */
#include <stdint.h>                                     /* Import stdint.h needed by this file. */

/* These values are shared with asm/records.inc. Keep both files synchronized. */
/* Start an enum type: named values represent the allowed states. */
typedef enum {
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_PENDING = -1,

    /* Define/use a shared evidence-classification value; these codes must agree with NASM. */
    TLE_SUPPORTS = 0,

    /* Define/use a shared evidence-classification value; these codes must agree with NASM. */
    TLE_CONTRADICTS = 1,

    /* Define/use a shared evidence-classification value; these codes must agree with NASM. */
    TLE_INSUFFICIENT = 2
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleResult;

/* Start an enum type: named values represent the allowed states. */
typedef enum {
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_PRESENCE = 1,
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_ENTRY = 2,

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TLE_IDENTITY = 3
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleRecordKind;

/* Time is minutes since midnight on one case date. Bounds are inclusive. */
/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Stable record/person/case ID; do not confuse it with a displayed row index. */
    int32_t id;
    int32_t kind;                                       /* Typed rule selector: Presence, Entry or Identity. */

    /* Person or subject ID; identity records may identify a credential, notice or system event. */
    int32_t person_id;
    int32_t location_id;                                /* Location ID used by the relevant presence/entry rule. */
    int32_t start_minute;                               /* Inclusive interval start, in minutes since midnight. */
    int32_t end_minute;                                 /* Inclusive interval end, in minutes since midnight. */
    int32_t expected_identity;                          /* Expected identity/value for the same subject. */

    /* Whether the claim denies the positive fact: 0 means positive and 1 means negated. */
    int32_t negated;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleClaim;

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Stable record/person/case ID; do not confuse it with a displayed row index. */
    int32_t id;
    int32_t kind;                                       /* Typed rule selector: Presence, Entry or Identity. */

    /* Person or subject ID; identity records may identify a credential, notice or system event. */
    int32_t person_id;
    int32_t location_id;                                /* Location ID used by the relevant presence/entry rule. */
    int32_t start_minute;                               /* Inclusive interval start, in minutes since midnight. */
    int32_t end_minute;                                 /* Inclusive interval end, in minutes since midnight. */
    int32_t observed_identity;                          /* Recorded identity/value for the same subject. */
    /* Reserved evidence slot; it keeps the shared record at eight fields. */
    int32_t reserved;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TleEvidence;

/* Stop compilation if this C size/offset no longer matches the documented binary contract. */
_Static_assert(sizeof(TleClaim) == 32, "Claim layout changed");

/* Stop compilation if this C size/offset no longer matches the documented binary contract. */
_Static_assert(sizeof(TleEvidence) == 32, "Evidence layout changed");

/* Stop compilation if this C size/offset no longer matches the documented binary contract. */
_Static_assert(offsetof(TleClaim, negated) == 28, "Claim offset changed");

/* Stop compilation if this C size/offset no longer matches the documented binary contract. */
_Static_assert(offsetof(TleEvidence, observed_identity) == 24, "Evidence offset changed");

/* Choose this compile-time branch; it is not a player decision. */
#if defined(_WIN32) && defined(__GNUC__)

/* Define TLE_CDECL for later compilation; uses of the name expand to the value/body below. */
#define TLE_CDECL __attribute__((cdecl))
#else                                                   /* Use the alternate compile-time implementation. */

/* Define TLE_CDECL for later compilation; uses of the name expand to the value/body below. */
#define TLE_CDECL
#endif                                                  /* End this compile-time branch or include guard. */

/* Production evidence classification uses the real NASM routine. */

/* tle_evaluate_link_asm()
 * Declare/call the 32-bit NASM evaluator at the production C boundary.
 */
/* Function signature: the types show what enters and what this function returns. */
int32_t TLE_CDECL tle_evaluate_link_asm(const TleClaim *claim,
                                      const TleEvidence *evidence);
/* Returns 1 if correct, 0 if incorrect/invalid. */
/* Declare tle_interpretation_matches_asm so other code can call it with this
 * signature. Declare/call the NASM classification-match routine at the production C
 * boundary.
 */
int32_t TLE_CDECL tle_interpretation_matches_asm(int32_t computed, int32_t chosen);

/* Production Search matching uses the real NASM engine; the C shell keeps only the window. */

/* tle_search_find_asm()
 * Case-insensitive ASCII substring search. An empty needle matches the start;
 * return NULL when the needle is not present.
 */
/* Function signature: the types show what enters and what this function returns. */
const char *TLE_CDECL tle_search_find_asm(const char *haystack,
                                        const char *needle);

/* tle_search_record_match_asm()
 * Apply the record-kind filter and the case-insensitive keyword to one clue.
 * Return 1 when the clue should be shown in the current results.
 */
/* Function signature: the types show what enters and what this function returns. */
int32_t TLE_CDECL tle_search_record_match_asm(const char *title,
                                            const char *text, int32_t kind,
                                            const char *query,
                                            int32_t kind_filter);

/* tle_evaluate_link_reference()
 * Compute the evidence classification in C using the same contract as NASM. This is the reference, not a natural-language parser.
 */
/* Function signature: the types show what enters and what this function returns. */
int32_t tle_evaluate_link_reference(const TleClaim *claim,
                                    const TleEvidence *evidence);

/* Declare tle_result_name so other code can call it with this signature. Translate a
 * numeric classification into its readable label.
 */
const char *tle_result_name(int32_t result);

#endif                                                  /* End this compile-time branch or include guard. */
