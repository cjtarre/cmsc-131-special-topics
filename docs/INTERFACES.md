# Shared interfaces

These contracts are a proposed starting point for parallel work. Agree on changes
with the affected contributors and change the matching C, NASM, docs and tests.

## Record memory layout

Both records are exactly 32 bytes: eight signed int32 fields, with no pointers.
They can be passed to a 32-bit NASM routine without string parsing. Display text
belongs in the case/UI layer and is associated with the numeric record ID.

| Byte offset | TleClaim | TleEvidence |
|---|---|---|
| 0 | id | id |
| 4 | kind | kind |
| 8 | person_id | person_id |
| 12 | location_id | location_id |
| 16 | start_minute | start_minute |
| 20 | end_minute | end_minute |
| 24 | expected_identity | observed_identity |
| 28 | negated (0/1) | reserved (0) |

Kinds are PRESENCE=1, ENTRY=2, IDENTITY=3. A visitor number can be represented as
person_id for an IDENTITY record. observed_identity then holds the person's ID.
No case record ID is reused within a case. An evidence link is uniquely identified
by its (claim_id, evidence_id) pair, regardless of interpretation.

## Evaluation boundary

```c
int32_t __cdecl tle_evaluate_link_asm(const TleClaim *claim,
                                    const TleEvidence *evidence);
```

Results: Pending=-1, Supports=0, Contradicts=1, Insufficient=2. Interpretation
correctness is checked by the second NASM function:

```c
int32_t __cdecl tle_interpretation_matches_asm(int32_t computed, int32_t chosen);
```

It returns 1 only for matching classifications in 0-2, and 0 for all other
inputs. The current stub returns -1. Pending must never count as a match.
The game calls NASM directly after it is implemented; the C reference remains
an independent comparison tool for tests.

On Win32, the linker symbol is `_tle_evaluate_link_asm`. With the usual EBP frame,
arguments are [ebp+8] and [ebp+12]. Return the value in EAX. Preserve EBX, ESI, EDI,
EBP and the caller's ESP; caller removes arguments. Do not silently turn Pending
into Insufficient Evidence. It means the implementation is unfinished.

## Starting evidence rules

All minutes are 0-1439 on one case date, with inclusive bounds. Cross-midnight
cases require an agreed representation change. Unrelated person/location/kind,
invalid records and out-of-window records give Insufficient Evidence.

- ENTRY: evidence is a point event inside the claim window. It supports a positive
  entry claim and contradicts a negated entry claim.
- PRESENCE: evidence must cover the entire positive claim window to support it.
  Partial overlap is insufficient. Any overlap contradicts a claim of absence
  throughout that window. A presence record does not establish an entry event.
- IDENTITY: the same subject/visitor number has a recorded observed identity.
  Compare it with expected_identity; invert the conclusion for a negated claim.

A single unrelated log entry cannot establish that someone was absent. This
starter has no complete-log absence rule. Add that only with explicit completeness
metadata and tests. Full-window alibi judgments belong to the written case rules.

## Ownership boundaries

- UI sends IDs and the player's interpretation; game code resolves IDs against
  the current case, checks availability, and calls the evidence routine.
- Adding a link alone does not prove it is correct. Re-evaluate links for reveal
  conditions and the final argument, including after an interpretation changes.
- Keep the original statements alongside follow-ups so existing links retain
  their meaning. A newly revealed claim gets its own ID.
- Report/export uses one evaluated snapshot so later link edits cannot change a
  report already shown. Save cancellation is a normal outcome, separate from an
  I/O failure. Ask before replacing an existing file through the save dialog.

## Game work still to define

Extend `TleCaseInfo` with typed record arrays, suspect entries, solution,
reveal requirements and valid final-argument sets. Each case author provides
these data; game code consumes them. Give linked records stable IDs and verify
all references. Accept more than one evidence set if the case legitimately has
multiple convincing solutions. Keep accepted arguments within 2-3 distinct links.
