# Contributing

## Current division

All three cases now have production records, interviews, accepted arguments and case-specific endings. Further contributions can focus on playtests, clearer clues and the investigator tools below. Record full names, GitHub usernames and task claims in the shared Google Doc. This file does not assign ownership.

For case edits, keep the written timeline, evidence images and structured records consistent. Use After Hours as the introductory example and docs/INTERFACES.md as the interface contract. Do not alter shared checker rules just to fit a clue.
An optional guide supports a single-lead introduction and a one-link reveal;
a two-link reveal can use the existing unguided flow.

Run `make check-cases`, `make check-stories`, and the Windows `make check` and
`make check-ui`. Test wrong interpretations, incomplete alibis, unsuccessful
accusations and the complete ending. All three cases should report READY.
Playtest with someone who has not read the solution before treating the writing and layout as final. Open a focused PR with the changed case and test results.

All four investigator tools are implemented with C interfaces and NASM logic. C handles windows, controls, drawing, clock access, and callbacks. NASM handles Search matching, Notebook storage, Display preference rules, and Timer calculations and state transitions. Keep follow-up changes focused and coordinate ownership in the shared Doc. Build flags support core-only and full-tool checks.

## Investigator tool modules

| Feature | C interface | NASM logic | Build flag |
| --- | --- | --- | --- |
| Evidence search | `src/features/search.c` | `asm/search.asm` | `FEATURE_SEARCH=1` |
| Notebook | `src/features/notebook.c` | `asm/notebook_logic.asm` | `FEATURE_NOTEBOOK=1` |
| Display settings | `src/features/display.c` | `asm/display.asm` | `FEATURE_DISPLAY=1` |
| Timer | `src/features/timer.c` | `asm/timer.asm` | `FEATURE_TIMER=1` |

| Feature | Relevant tests | Focused command |
| --- | --- | --- |
| Evidence search | `tests/search_feature_test.c` | `make check-search` |
| Notebook | `tests/notebook_feature_test.c` | `make check-notebook` |
| Display settings | `tests/display_asm_test.c`, `tests/display_abi.asm`, `tests/investigator_tools_test.c` | `make check-display-asm check-tools` |
| Timer | `tests/investigator_tools_test.c` | `make check-tools` |

Search and Notebook share `tests/floating_tools_test.c`. Display and Timer share `tests/investigator_tools_test.c`. Coordinate edits to these shared tests; keep each change limited to the affected tool.

## Files to edit for your task

Edit the assigned tool's **C interface, NASM logic, and relevant tests** listed above. Read other files for context and keep unrelated changes out of the branch. Preserve the public C entry point and the established C–NASM calling contract.

Coordinate changes to these shared files before editing them:

- `src/ui/main.c` and `src/features/registry.c`
- `include/` and `Makefile`
- `src/cases/`, `src/game/`, and `src/report/`
- `asm/evidence.asm` and `asm/records.inc`
- Shared tests, assets, and another member's tool files

The tool's own assembly file is part of its normal edit scope. `registry.c` stays in C to route enabled tools to their handlers. Case progression and report generation remain in their C modules.

If a task needs a new helper, a shared interface change, or a build update, coordinate it with the team first. Explain the integration in the pull request; Christie coordinates shared-file changes. Keep unrelated formatting and cleanup out of the feature branch. These are contribution rules, not Git access locks.

## Investigator tool workflow

Start a focused branch from `dev`. With a clean working tree:

```bash
git switch dev
git pull --ff-only origin dev
git switch -c fix/evidence-search
make FEATURE_SEARCH=1
./build/last-entry.exe
```

Use a descriptive branch name and the feature flag from the table. Run the focused test command for the affected tool. Preserve the entry point and existing behavior; coordinate shared helpers and build changes.
Keep unrelated source changes out of your pull request. Target `dev`; reviewed integration changes can then move from `dev` to `main`.

All feature flags default to 0. Disabled modules are excluded from the GUI build,
and the registry supplies a fallback notice. Make rebuilds the GUI each invocation
so changed flags take effect. Required investigation logic belongs in the core.
Tool development can use any of the three playable cases.

## Shared boundaries

Read [docs/INTERFACES.md](docs/INTERFACES.md), `include/tle_features.h`, and the relevant NASM declarations first. Display also shares its draft layout through `include/tle_display_asm.h`.
TleFeatureContext supplies the parent HWND, read-only current game, session ID,
monotonic start time, and display callback. Do not retain the temporary context
address after your function returns. Copy fields needed by a modeless window.

Use active-case arrays, IDs, and reveal state rather than hard-coded story names
or clue numbers. Handle missing active content safely. Never alter case records,
reveal state, stored links, or the verdict from an investigator tool. Coordinate
changes to shared headers and core files before making them.

Keep the interface 32-bit `cdecl`: the caller removes arguments, NASM preserves `EBX`, `ESI`, `EDI`, and `EBP`, and C/NASM field offsets must agree. Timer returns a 64-bit elapsed value in `EDX:EAX`. Keep feature logic in NASM and use C for UI and operating-system calls. Test the real assembly object rather than replacing it with a C implementation.

## Evidence search and filters

Files: `src/features/search.c` and `asm/search.asm`

Entry point: `tle_feature_search(const TleFeatureContext *context)`

Build with `make FEATURE_SEARCH=1`. The tool is implemented; preserve its public signature when making changes.

### Requirements

Search is a floating, resizable window. It filters available evidence by title or text and record kind (Entry, Presence, Identity), then displays the selected clue. Preserve Tab, Shift+Tab, Escape, and live case/reveal updates.

C reads `context->game->active_case->content` and uses `tle_case_evidence` with the current reveal state, so hidden evidence never reaches the result list. NASM checks the ASCII case-insensitive keyword against each available title/text pair and applies the record-kind filter. Keep results local to the Search window; the main archive and stored links must continue to work.

- [x] Empty query shows all available clues.
- [x] Search is case-insensitive for the ASCII case text and works with no matches.
- [x] Changing the filter refreshes the results.
- [x] Hidden clues become searchable only after their reveal.
- [x] Selecting a result shows the matching record, not a stale list position.
- [x] Opening/closing search never changes stored links or the accusation.

## Investigator's notebook

Files: `src/features/notebook.c` and `asm/notebook_logic.asm`

Entry point: `tle_feature_notebook(const TleFeatureContext *context)`

Build with `make FEATURE_NOTEBOOK=1`. The tool is implemented; preserve its public signature when making changes.

### Requirements

Keep the floating, resizable notes window usable while the player investigates.
Keep notes separate for each case ID. Retain them in memory when the window closes
and reopens. In-memory notes are enough for this feature; disk persistence is an
extension if the first version is complete.

C uses the read-only game context to identify the case and transfers editor text through a temporary UTF-16 buffer. NASM owns the three saved case buffers, validates the case ID and allocation size, and handles growth, copying, loading, and clearing. Allocation failure must preserve the saved note and the editor draft. Save the previous case before loading another case into the open window. Wrap text to the editor width and use vertical scrolling. The game never grades personal notes.

- [x] Typed notes remain when the window is reopened.
- [x] Each case has its own notes.
- [x] Clear asks before discarding nonempty notes.
- [x] Long text is handled without truncation or memory errors.
- [x] Notes never alter case records or reveal flags.
- [x] Closing the window returns to the investigation.

## Display settings

Files: `src/features/display.c` and `asm/display.asm`

Entry point: `tle_feature_display(const TleFeatureContext *context)`

Build with `make FEATURE_DISPLAY=1`. The tool is implemented; preserve its public signature when making changes.

### Requirements

Keep the in-game settings modal with text-size presets, exact choices between 14 and 22 pixels, and contrast. Apply by calling context->apply_display(size, contrast).
The baseline provides that callback and safely rebuilds its current view. Let the
player cancel changes and keep the chosen settings for this app session.

Both Display interfaces use the same NASM draft rules. NASM validates 14–22 pixel sizes and 0/1 contrast flags, selects presets, restores defaults, cycles sizes, and commits valid preferences. C draws the preview and invokes the callback only for a valid Apply. The callback updates fonts and colors while preserving investigation progress and selections. Cancel and Escape discard the draft.

- [x] Apply changes the baseline text and background contrast.
- [x] Cancel leaves the previous settings active.
- [x] Applying twice does not leak fonts or brushes.
- [x] Evidence details and reports stay readable and scroll when needed.
- [x] Stored links, unlocked clues, and the submitted report remain intact.
- [x] Default settings can be restored.

## Investigation timer

Files: `src/features/timer.c` and `asm/timer.asm`

Entry point: `tle_feature_timer(const TleFeatureContext *context)`

Build with `make FEATURE_TIMER=1`. The tool is implemented; preserve its public signature when making changes.

### Requirements

Keep the timer in the game header, with elapsed minutes and seconds for the current investigation. C reads `GetTickCount64` and passes the clock value, `context->started_ms`, and `session_id` to NASM. NASM calculates active elapsed time, handles pause/resume, resets changed sessions, and captures completion once. Keep the fixed state offsets synchronized with the C layout checks. Pause affects the timer only.

Show/hide must preserve elapsed time. Freeze the completion time after a successful accusation so the ending can display it. Copy the needed context fields; the passed context pointer belongs to the caller's stack.

- [x] Elapsed time advances accurately across refreshes.
- [x] Pause freezes the display and Resume excludes the paused interval.
- [x] Opening the timer again continues the same session.
- [x] A new session resets the elapsed time.
- [x] Case closure freezes the completion time; a new investigation resets it.
- [x] Timing has no effect on clues, scores, or case progression.

## Before opening a pull request

- [ ] Complete the acceptance checks above on Windows.
- [ ] Build with your flag enabled and again with all flags at 0 (`make`).
- [ ] Run `make check check-ui` and `make check-reference check-handoff check-baseline check-cases check-stories`.
- [ ] Check that baseline investigation and report export still work.
- [ ] Review `git diff` and commit only intended source, focused tests, or docs.
- [ ] Push your branch and open a focused PR with what changed, how you tested it,
      and any remaining issues. A short demo or screenshots can help review.

Use a descriptive commit such as `feat: add evidence search and filters`. Do not
commit build outputs. Contributors need repository write access to push branches;
otherwise coordinate access with Christie. Merge reviewed changes before others
base new work on them. Everyone should understand their feature and the shared
C/NASM evidence checker and their tool's assembly interface for the defense.
