# Case 002 — Analysis Handoff

The shared interface, portrait mapping, briefings, and scripted interviews are ready. The Final Bow is still a story preview: `TleCaseInfo.story` is read-only narrative data; `TleCaseInfo.content` remains `NULL`. After Hours and The Midnight Exhibit are complete case implementations.

## Scope for the case analyst

Work in `src/cases/final_bow.c`. Reuse the roster and dialogue already defined in that file. Avoid changing shared UI or the NASM contract unless a verified limitation requires coordination.

| Case | Setting | Analysis focus | Suspect IDs |
| --- | --- | --- | --- |
| The Final Bow | University theater | Compare alibis against timed observations; distinguish an automated system event from physical presence | 1 Felix, 2 Nico, 3 Bea |

Victim portraits use presentation-only person ID 0. Do not add victims to the suspect arrays.

## Deliverables

1. Review the existing briefing and dialogue. Establish a consistent incident timeline and record provenance; revise dialogue if the chosen evidence requires it.
2. Define `TleClaimCard` and `TleEvidenceCard` arrays. Map each collectible answer to a stable claim ID in `TleInterviewQuestion`; context-only questions use claim ID 0.
3. Define an initial visible claim and evidence pair, `TleCaseGuide`, and `TleReveal`. Supply the evidence-based follow-up question and response that unlock the expanded investigation. Add the later account that is recorded on reveal.
4. Supply evidence-specific follow-up dialogue, correctly typed evidence and claim records, and reveal-only flags. Validate each proposed relationship using the existing C reference evaluator and actual NASM implementation. Distinguish a contradiction from insufficient evidence; do not treat lack of proof as proof of absence.
5. Define the culprit, accepted two- or three-link arguments, solution, and epilogue. Ensure the conclusion follows from the records, not just a suspicious statement. Preserve neutral failed-accusation behavior.
6. Ensure the expanded case has an account from each of the three suspects and at least three distinct expanded records so the shared accusation-readiness rule can be met.
7. Populate `TleCaseContent` and set `.content = &content` only once all required fields are valid. The production UI then takes precedence automatically; keep `.story` as a narrative reference or remove it when no longer needed.

Numeric evaluator times must be within one calendar day (0–1439 minutes).

See [INTERFACES.md](INTERFACES.md), [CONTRIBUTING.md](../CONTRIBUTING.md), and `src/cases/after_hours.c` for the shared interface and a complete example. Do not duplicate the assembly evaluator or change record offsets to accommodate a story.

## Acceptance checks

- `make check-reference check-handoff check-baseline`
- `make check` (native NASM parity)
- `make check-ui` (native UI integration; extend tests for the new full investigation)
- `make check-cases` (completed cases must report READY; pending cases deliberately keep the command nonzero)
- Play the new case end to end on Windows, including an incorrect or incomplete accusation, a successful accusation, report export, and case switching.

The narrative preview does not grade claims, save evidence links, unlock records, or close a case. It is deliberately separate from the production investigation. No culprit or accepted argument has been set in The Final Bow preview.
