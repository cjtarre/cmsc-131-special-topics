# Team tasks

Copy the claim table into the shared Google Doc so everyone edits one live copy.
Add your full name and GitHub username to claim an area. All areas start unassigned.
Subtasks can be shared by agreement. A claimed area means coordinating its files
and integration; everyone should understand the C/NASM boundary for the defense.

| Area to claim | What you build | Main files | Owner / GitHub | Status |
|---|---|---|---|---|
| Desktop interface | Menu/folder/memo, archive/briefing, evidence and interview views, final argument/report views; connect core functions to controls | `src/ui/` | Unassigned | Open |
| Investigation flow | Validate selected record IDs, revise/remove links, reveal requirements, final argument with 2-3 distinct links, case reset | `src/game/game.c`, `include/game.h` | Unassigned | Open |
| NASM evidence checker | Match the C reference rules in assembly, validate interpretations, preserve cdecl registers, extend parity/ABI tests | `asm/`, `include/evidence.h`, `src/game/evidence_reference.c`, engine tests | Unassigned | Open |
| Case content and records | Write the three short stories, statements, evidence, one reveal per case, required arguments, and record IDs | `src/cases/`, `include/cases.h`, `docs/cases/` | Unassigned | Open |
| Case Report, export, and integration tests | Immutable result snapshot, shared display/text content, native save dialog integration, failure handling and playtest notes | `src/report/`, `include/report.h`, export/game tests | Unassigned | Open |

## Case subtasks

Anyone can claim a case with the content coordinator. Each writer also encodes and
checks their data. This lets story work happen alongside the engine and GUI.

| Case | Writer / GitHub | Peer tester | Status |
|---|---|---|---|
| After Hours | Unassigned | Unassigned | Outline template |
| The Final Bow | Unassigned | Unassigned | Outline template |
| The Midnight Exhibit | Unassigned | Unassigned | Outline template |

## Team

| Full name | GitHub username |
|---|---|
| Francis Nikolai Arceo | To fill in |
| Nicole Ashley Dy | To fill in |
| Dan Guevarra | To fill in |
| Gabrielle Sumergido | To fill in |
| Ma. Christie Jude L. Tarre | cjtarre |

## What counts as done

| Area | Acceptance check |
|---|---|
| UI | Another member can navigate one full case using the agreed Figma reference; pending data has an honest status. |
| Flow | Invalid IDs and duplicate links are handled, revisions are respected, reveals unlock once, and final arguments use distinct current links. |
| NASM | All agreed reference cases match, invalid/null inputs are handled, and EBX/ESI/EDI/EBP/ESP preservation is verified. |
| Content | A peer can solve each case from its evidence; the key clues fit the 2-3-link limit and the timeline is consistent. |
| Report | Completed accusations have matching on-screen/text results; cancel/failure never shows a successful save. |

## Integration order

1. Everyone builds the starter and claims tasks.
2. Agree on the existing record rules and extend them together if a story needs more.
3. Complete one small After Hours path from evidence to reveal to final report.
4. Add the other two cases using the same working path.
5. Playtest all cases and rehearse the demo before the December 9 deadline.

Suggested branches: `feat/desktop-ui`, `feat/investigation-flow`,
`feat/evidence-engine`, `feat/case-after-hours`, `feat/case-final-bow`,
`feat/case-midnight-exhibit`, and `feat/report-export`.
