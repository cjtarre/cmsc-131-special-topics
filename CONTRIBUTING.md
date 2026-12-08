# Contributing

## Current division

All three cases now have production records, interviews, accepted arguments and
case-specific endings. Further contributions can focus on playtests, clearer
clues and the independent features below. Record full names, GitHub usernames
and task claims in the shared Google Doc. This file does not assign ownership.

For case edits, keep the written timeline, evidence images and structured records
consistent. Use After Hours as the introductory example and docs/INTERFACES.md
as the interface contract. Do not alter shared checker rules just to fit a clue.
An optional guide supports a single-lead introduction and a one-link reveal;
a two-link reveal can use the existing unguided flow.

Run `make check-cases`, `make check-stories`, and the Windows `make check` and
`make check-ui`. Test wrong interpretations, incomplete alibis, unsuccessful
accusations and the complete ending. All three cases should report READY.
Playtest with someone who has not read the solution before treating the writing
and layout as final. Open a focused PR with the changed case and test results.

The four features below are lower-priority extras after the three cases work.
Their slots remain independently claimable. Current claims belong in the shared
Doc so the repository does not duplicate a live ownership tracker.

## Choose a feature

| Feature | File | Branch | Build flag |
|---|---|---|---|
| Evidence search | `src/features/search.c` | `feat/evidence-search` | `FEATURE_SEARCH=1` |
| Notebook | `src/features/notebook.c` | `feat/investigator-notebook` | `FEATURE_NOTEBOOK=1` |
| Display settings | `src/features/display.c` | `feat/display-settings` | `FEATURE_DISPLAY=1` |
| Timer | `src/features/timer.c` | `feat/investigation-timer` | `FEATURE_TIMER=1` |

## Files to edit for your task

Edit **only the feature file you claimed** in the table above. Read any other
file to understand the project, but keep your changes within that assigned file.

Leave these shared files and folders unchanged:

- `src/ui/main.c` and `src/features/registry.c`
- `include/` and `Makefile`
- `src/cases/`, `src/game/`, `src/report/`, and `asm/`
- Existing tests, assets, and another member's feature file

The sidebar connection and feature build flag already exist. You do not need to
edit the main window or build system to replace your feature's placeholder.

If the task needs a new helper/test file or a shared interface change, discuss
it with Christie first. Explain the needed integration in the pull request;
Christie coordinates shared-file changes. Keep unrelated formatting and cleanup
out of the feature branch. These are contribution rules, not Git access locks.

## Feature workflow

Start from the reviewed baseline on main. With a clean working tree:

```bash
git switch main
git pull --ff-only
git switch -c feat/evidence-search
make FEATURE_SEARCH=1
./build/last-entry.exe
```

Use your feature's branch and flag from the table. Replace the availability notice
in your entry point while keeping its signature. Add private helper files only
when useful; update the corresponding enabled-feature Makefile block if needed.
Keep unrelated source changes out of your pull request.

All feature flags default to 0. Disabled modules are excluded from the GUI build,
and the registry supplies a fallback notice. Make rebuilds the GUI each invocation
so changed flags take effect. Required investigation logic belongs in the core.
Feature work can start with After Hours before the other case stories are ready.

## Shared boundaries

Read [docs/INTERFACES.md](docs/INTERFACES.md) and include/tle_features.h first.
TleFeatureContext supplies the parent HWND, read-only current game, session ID,
monotonic start time, and display callback. Do not retain the temporary context
address after your function returns. Copy fields needed by a modeless window.

Use active-case arrays, IDs, and reveal state rather than hard-coded story names
or clue numbers. Handle missing active content safely. Never alter case records,
reveal state, stored links, or the verdict from an optional feature. Coordinate
changes to shared headers and core files before making them.

## Evidence search and filters

Branch: `feat/evidence-search`

File: `src/features/search.c`

Entry point: `tle_feature_search(const TleFeatureContext *context)`

Build with `make FEATURE_SEARCH=1`. The existing function displays a claimable-feature
notice. Replace that function body with your feature and keep the public signature.

### Requirements

Add a small search window that filters available evidence by title or text. Add
one useful filter, such as record kind (Entry, Presence, Identity). Show matching
clue titles and let the player open the selected clue's text in your window.

Read context->game->active_case->content. Use tle_case_evidence with the current
reveal state, so hidden evidence never appears in results. Keep filtering local to
your window; the main archive and stored links must continue to work.

- [ ] Empty query shows all available clues.
- [ ] Search is case-insensitive for the ASCII case text and works with no matches.
- [ ] Changing the filter refreshes the results.
- [ ] Hidden clues become searchable only after their reveal.
- [ ] Selecting a result shows the matching record, not a stale list position.
- [ ] Opening/closing search never changes stored links or the accusation.

## Investigator's notebook

Branch: `feat/investigator-notebook`

File: `src/features/notebook.c`

Entry point: `tle_feature_notebook(const TleFeatureContext *context)`

Build with `make FEATURE_NOTEBOOK=1`. The existing function displays a claimable-feature
notice. Replace that function body with your feature and keep the public signature.

### Requirements

Add a notes window where the player can type, edit, and clear personal notes.
Keep notes separate for each case ID. Retain them in memory when the window closes
and reopens. In-memory notes are enough for this feature; disk persistence is an
extension if the first version is complete.

Use the read-only game context to identify the case. Store note text in your own
module and handle its buffer/allocation safely. The notes window can be modal to
avoid case switches while it is open. The game never grades personal notes.

- [ ] Typed notes remain when the window is reopened.
- [ ] Each case has its own notes.
- [ ] Clear asks before discarding nonempty notes.
- [ ] Long text is handled without truncation or memory errors.
- [ ] Notes never alter case records or reveal flags.
- [ ] Closing the window returns to the investigation.

## Display settings

Branch: `feat/display-settings`

File: `src/features/display.c`

Entry point: `tle_feature_display(const TleFeatureContext *context)`

Build with `make FEATURE_DISPLAY=1`. The existing function displays a claimable-feature
notice. Replace that function body with your feature and keep the public signature.

### Requirements

Add a settings dialog with text-size choices between 14 and 22 pixels and a
high-contrast checkbox. Apply by calling context->apply_display(size, contrast).
The baseline provides that callback and safely rebuilds its current view. Let the
player cancel changes and keep the chosen settings for this app session.

The callback keeps the actual game state. Rebuilding controls can reset temporary
list selections; include this in your manual tests and preserve draft selections
if you add immediate previews. A simple Apply-and-close dialog is a good start.

- [ ] Apply changes the baseline text and background contrast.
- [ ] Cancel leaves the previous settings active.
- [ ] Applying twice does not leak fonts or brushes.
- [ ] Evidence details and reports stay readable and scroll when needed.
- [ ] Stored links, unlocked clues, and the submitted report remain intact.
- [ ] Default settings can be restored.

## Investigation timer

Branch: `feat/investigation-timer`

File: `src/features/timer.c`

Entry point: `tle_feature_timer(const TleFeatureContext *context)`

Build with `make FEATURE_TIMER=1`. The existing function displays a claimable-feature
notice. Replace that function body with your feature and keep the public signature.

### Requirements

Add a timer window displaying elapsed minutes and seconds for the current
investigation. Use GetTickCount64 with context->started_ms, not the wall clock.
Provide Pause and Resume. Keep timing state inside your module and use session_id
to detect when a fresh investigation starts. Pause affects the timer only.

A modal timer window is acceptable. If it updates through a WM_TIMER handler,
create and destroy that timer with your window. Copy the needed context fields;
the passed context pointer belongs to the caller's stack.

- [ ] Elapsed time advances accurately across refreshes.
- [ ] Pause freezes the display and Resume excludes the paused interval.
- [ ] Opening the timer again continues the same session.
- [ ] A new session resets the elapsed time.
- [ ] Window closure cleans up any Windows timer.
- [ ] Timing has no effect on clues, scores, or case progression.

## Before opening a pull request

- [ ] Complete the acceptance checks above on Windows.
- [ ] Build with your flag enabled and again with all flags at 0 (`make`).
- [ ] Run `make check` and `make check-reference check-handoff check-baseline`.
- [ ] Check that baseline investigation and report export still work.
- [ ] Review `git diff` and commit only intended source, focused tests, or docs.
- [ ] Push your branch and open a focused PR with what changed, how you tested it,
      and any remaining issues. A short demo or screenshots can help review.

Use a descriptive commit such as `feat: add evidence search and filters`. Do not
commit build outputs. Contributors need repository write access to push branches;
otherwise coordinate access with Christie. Merge reviewed changes before others
base new work on them. Everyone should understand their feature and the shared
C/NASM evidence checker for the defense.
