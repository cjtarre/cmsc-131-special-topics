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
inputs. The implementation returns 0 for Pending inputs. Pending must never count as a match.
The game calls the implemented NASM routines directly; the C reference remains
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

## Case content and game entry points

`TleCaseInfo.content` points to a `TleCaseContent`, or NULL while a case is pending.
The content holds typed suspects, display cards, reveal requirements, accepted
argument sets, culprit ID, briefing and solution. The 32-byte NASM records above
remain separate from display strings and reveal flags.

Use `tle_case_claim` / `tle_case_evidence` with the current reveal state. A hidden
card returns NULL until unlocked. `tle_case_validate` returns READY, INVALID, or
PENDING and checks content against the reference rules. It is a data check;
playtesting establishes whether the story is fair.

`tle_game_evaluate_link` resolves both cards before calling NASM and returns
ACTION_OK, ACTION_INVALID, or ACTION_PENDING. OK means evaluation completed; check
the returned interpretation_correct field separately. The put_link helper validates actual IDs and availability when a case has content.
Metadata-only placeholders retain the original positive-ID storage behavior.

`tle_game_try_reveal` and `tle_game_submit_accusation` implement reveal gating and
transactional accusation evaluation. Invalid/pending operations preserve state.
Required final argument sets are matched without depending on selection order.

Successful submission stores a TleReportSnapshot containing copied link results.
Case data is const for the app lifetime. The report formatter consumes that
snapshot, and report_ready gates export. Editing/removing links invalidates the
current report. The formatter supports size queries and terminated short buffers. Export writes
a same-directory temporary file and replaces the chosen output atomically. The
native save dialog confirms overwrites. This baseline uses ANSI Windows paths
limited to 259 characters; Unicode/long-path support can be added to core later.

The complete data-shape example in tests/fixtures/sample_case.c is linked only into
host tests. After Hours has provisional production content. The two remaining cases are pending.

## Independent feature boundary

include/tle_features.h defines the only callback boundary for the four additions.
The context contains a const TleGame pointer, parent HWND, session ID, monotonic
start time and a display-apply callback. Do not retain the temporary context
address. Copy needed fields into modeless window state. Keep module state local.

Feature modules are compiled only when their FEATURE_* flag is 1. The registry
provides a callable availability notice otherwise. GUI selection and core reveal,
accusation, and report logic do not require any optional feature.


## Case-writing checklist

Keep final case records in src/cases/. Draft narratives in the shared Doc if useful;
separate Markdown templates are not required. Use tests/fixtures/sample_case.c as
a data-shape example and src/cases/after_hours.c as the current production example.

| Case | Deduction | Current content |
|---|---|---|
| After Hours | A contradiction followed by timed alibis. | Provisional playable script. |
| The Final Bow | Test an alibi with a timed observation and cue log. | Pending. |
| The Midnight Exhibit | Connect a visitor number across two records. | Pending. |

For each case:

1. Write the solution first: incident, location, culprit, three suspects and motives,
   why the culprit fits, and why the other two do not. Explain any false lead fairly.
2. Define one consistent timeline with sources available to the player. Earlier
   pitch timestamps are examples; do not mix them into current case data.
3. Give every claim and clue an ID, display text, kind, subject/visitor identifier,
   relevant location and time/identity fields, and initial or reveal-only visibility.
4. Define one reveal with one or two required links and their interpretations,
   scripted question/response, newly available records, and relevant timeline facts.
5. Define the culprit ID and each accepted final argument of two or three distinct
   links. Write the report solution, omitted-clue explanations, and false-lead resolution.
6. Check that every referenced ID exists, hidden clues do not unlock themselves,
   and conclusions fit the checker rules. Keep content NULL until data is ready.
7. Run `make check-cases`, then the tests and Windows playtest checklist in README.
   Ask a peer to solve the case without reading its solution. A lie alone is not guilt.

The provisional After Hours incident window is 9:54-9:58 p.m. Alex's 9:42 lab entry
contradicts the denial and unlocks a front-desk alibi. The strong authored argument
names Sam with links 102/202 as Contradicts, 103/203 as Supports, and 104/204 as
Supports. The README walkthrough explains how to test it. Review motive and story
fairness before treating this short baseline as the final narrative.


## Optional guided opening and interviews

TleCaseContent now also accepts dialogues/dialogue_count and an optional guide.
These are ordinary C pointers/strings; they do not change either 32-byte assembly
record or cdecl entry point. Existing designated initializers can omit them.

- TleDialogue contains suspect_id, question, and response. If a dialogue array is
  supplied, provide exactly one nonempty entry per suspect with unique known IDs.
  `tle_case_dialogue` performs a lookup by suspect ID and returns NULL if absent.
- TleCaseGuide contains hook, first_objective, next_objective, first_claim_id,
  and first_evidence_id. It describes a one-link introductory reveal, and both
  IDs must be initially available and match that reveal's required pair.
- Cases 2 and 3 can set guide to NULL and use their full initial clue set. Their
  scripted reveals can still require one or two links. Keep one evidence unlock;
  the other interview replies provide character/context without secretly adding records.
- Case 1 marks the later claims and clues reveal_only. The UI initially presents
  C101/E201, then opens the remaining file after the real checker validates the
  contradiction. Other suspect replies and final accusation become available then.
- The unlock speaker is derived from the reveal's claim. That speaker uses
  `tle_game_try_reveal`; other speakers use the dialogue lookup. A reply alone
  does not alter links, unlock records, change a verdict, or grade an interpretation.

After Hours keeps the final argument C102/E202 Contradicts, C103/E203 Supports,
and C104/E204 Supports. E202's written transcript describes the actual attack;
the numeric record establishes Sam's presence over the relevant window. E205
adds a recipient-identity clue with subject 7001 and Sam's identity 2. The story
and report must explain those contents; NASM does not read video or infer motive.
