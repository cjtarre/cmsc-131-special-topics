# Shared interfaces

These contracts describe the current C/NASM integration. Feature contributors
should read this file for context and follow the edit scope in CONTRIBUTING.md.
Coordinate shared-interface changes with Christie and update the affected code,
documentation and tests together.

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

Kinds are PRESENCE=1, ENTRY=2, IDENTITY=3. For IDENTITY records, person_id identifies the subject being checked, such as a
credential, voucher or cue. expected_identity and observed_identity contain the
values to compare; these may be person IDs or documented property codes.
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
- IDENTITY: compare the observed and expected values for the same subject.
  Invert the conclusion for a negated claim. A match establishes that property
  only; credential ownership does not establish who used it later.

A single unrelated log entry cannot establish that someone was absent. This
starter has no complete-log absence rule. Add that only with explicit completeness
metadata and tests. The checker tests full-window coverage for a presence claim;
the written case rules combine the resulting findings into a final argument.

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
host tests. All three production cases now have complete content and report READY
through make check-cases. Playtesting remains necessary to assess story clarity.

## Investigator tool boundary

include/tle_features.h defines the only callback boundary for the four investigator tools.
The context contains a const TleGame pointer, parent HWND, session ID, monotonic
start time and a display-apply callback. Do not retain the temporary context
address. Copy needed fields into modeless window state. Keep module state local.

Feature modules are compiled only when their FEATURE_* flag is 1. The registry
provides a callable availability notice otherwise. GUI selection and core reveal,
accusation, and report logic work while the investigator tools are disabled during development.


## Case-writing checklist

Keep final case records in src/cases/. Draft narratives in the shared Doc if useful;
separate Markdown templates are not required. Use tests/fixtures/sample_case.c as
a data-shape example and src/cases/after_hours.c as the current production example.

| Case | Deduction | Current content |
|---|---|---|
| After Hours | A contradiction followed by timed alibis. | Playable with a case-specific ending. |
| The Final Bow | Test a booth alibi against an early sighting, cue mode and complete alibis. | Playable with a case-specific ending. |
| The Midnight Exhibit | Combine registered identity, verified entry and complete alibis. | Playable with a case-specific ending. |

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

The After Hours incident window is 9:54-9:58 p.m. Alex's 9:42 lab entry
contradicts the denial and unlocks a front-desk alibi. The strong authored argument
names Sam with links 102/202 as Contradicts, 103/203 as Supports, and 104/204 as
Supports. The README walkthrough explains how to test it. Review motive and story
fairness through playtesting; READY validates the data, not the quality of the story.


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
- All three current cases use a guided opening. The player completes two initial
  questions, compares the first statement with the first record, and follows up.
  The validated opening contradiction unlocks the expanded evidence file.
- In Case 1, E201 is available initially; asking Alex the first question collects
  C101. C101/E201 Contradicts unlocks the later records. Case 2 uses C301/E401;
  Case 3 uses C501/E601 for their respective opening contradictions.
- TleInterviewQuestion maps a scripted answer to an optional claim ID. Regular
  questions can collect statements; context-only answers do not invent claims.
  Questions marked recorded_on_reveal are collected when the opening reveal runs.
- TleLinkDialogue maps an exact evidence/claim pair to a speaker and response.
  Later follow-ups discuss that record without grading the selected interpretation
  or unlocking more evidence. The core still evaluates reveals and accusations.
- A guide may be NULL for future unguided cases. The current three guides remain
  enabled; investigator tool work does not need to edit them.

After Hours keeps the final argument C102/E202 Contradicts, C103/E203 Supports,
and C104/E204 Supports. E202 is the verified laboratory terminal log. It places
Sam in the lab at 9:52, before the 9:54-9:58 assault window, and contradicts his
account. It does not record his departure or the attack. E203 and E204 establish
Alex's and Jamie's complete alibis. Together with the case's restricted-access
premise, these findings leave Sam as the remaining suspect. E205 identifies Sam
as the recipient of the audit notice and supplies context, not proof of guilt.
NASM compares the structured fields; it does not interpret prose, images or motive.

### Optional ending presentation

`TleCaseContent.ending` may point to a `TleCaseEnding` with one to six
reconstruction beats and a final question, response, and resolution. A null pointer
keeps the existing epilogue screen. These C-only fields do not alter the NASM
record layout or calling convention.

The UI reads this data only from a report with `TLE_CORRECT_STRONG` and
`report_ready`. Each production case shows its own findings, then the closing response, then
the stamped dossier. The final response is post-solution narrative, not evidence
required by an accepted argument. Viewing a report preserves the ending step.
An unsuccessful accusation cannot advance through this sequence.

The Final Bow uses claim IDs 301-306 and evidence IDs 401-406. Cue 41 is identity
subject 8201: mode 1 means automatic and mode 2 means manual. This compares an
event property, not a person's identity or presence. Voucher 82 is subject 8202
and its approver identity is Felix (1). Pair-specific dialogue maps both subjects
back to Felix for interviews. The existing 32-byte evaluator records are unchanged.
