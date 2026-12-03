# The Last Entry

A CMSC 131 desktop murder mystery in C and 32-bit x86 assembly.

Players link evidence to claims, choose an interpretation, unlock a scripted
follow-up, and submit an accusation backed by two or three evidence links.

## Current status

After Hours is the introductory case. It opens with one statement and one clue,
then expands into a five-record investigation after the first contradiction.
All three suspects have scripted interview replies. A recovered incident transcript
links Sam to the attack; the audit notice supplies context for the meeting and
motive. The report explains the false lead and the other suspects' alibis.

The Final Bow and The Midnight Exhibit still need content. The proposed three-case
scope remains unchanged. Christie coordinates the shared core and Case 1; two
pairs can claim the other cases in the shared Doc. The four optional features
remain independent, lower-priority additions and are off by default.

## Build and run

Use the same Git Bash/MSYS2 lab terminal with GNU Make, NASM, and a complete
**32-bit Windows MinGW GCC** toolchain. Run commands from the repository root,
where this README and the Makefile are located.

```bash
gcc -dumpmachine
nasm -v
make --version
make
make check
make check-reference check-handoff check-baseline
./build/last-entry.exe
```

The compiler target should be a 32-bit Windows target such as i686-w64-mingw32.
NASM uses win32 objects. If your installed compiler has an explicit prefix:

```bash
make CC=i686-w64-mingw32-gcc
make CC=i686-w64-mingw32-gcc check
```

Run `make clean` before changing compilers. If Make is named `mingw32-make`, use
that command with Git Bash/MSYS2 tools on PATH. Do not assume `-m32` provides
missing 32-bit libraries for a 64-bit compiler. Host checks use HOST_CC, which
can be set separately when needed.

| Check | What it covers |
|---|---|
| `make check` | C/NASM comparison using the real assembly object; run on Windows. |
| `make check-reference` | C reference/state checks with an explicit Pending-only assembly stub. |
| `make check-handoff` | Shared interfaces and pending behavior with the same explicit stub. |
| `make check-baseline` | C progression/report checks with a host-only C evaluator adapter. |
| `make check-cases` | All three production cases; intentionally fails while two remain pending. |

Host checks do not verify native controls or the production assembly integration.
The test adapters are not linked into the game.

## Controls

1. Select Begin Investigation, read the assignment, and choose a case in the archive.
   Read the opening hook and first lead. Case 1 initially presents only Alex and the entry log.
2. Read the briefing and open Evidence Board. Follow the four steps: choose
   evidence, choose a statement, interpret their relationship, then review and save.
   Next stays inactive until you make an explicit choice. Back preserves the draft.
3. After saving, choose Ask About This, Create Another Link, or Review Saved Links.
   Saved links lets you select exactly one link to edit, or remove selected links.
   Only the required correctly interpreted links unlock the scripted reveal.
   The other records and interviews then open, and the current objective updates.
4. Open Final Accusation. Choose a suspect and click the checkboxes for two or
   three saved links, then submit. Duplicate pairs do not count as separate evidence.
5. Read the Case Report. Save Report exports a .txt copy; Review Case allows changes.
   Editing links requires a fresh report. Save cancellation leaves the game usable.

The optional feature buttons show availability notices until enabled work is
complete. See [CONTRIBUTING.md](CONTRIBUTING.md) for feature files and flags.

### Figma-style navigation

The opening follows Main Menu, Sealed Folder, Open Folder, Memorandum, Case
Archive, and Briefing. The sidebar opens Case Overview, Evidence Board,
Suspects & Dialogue, Final Accusation, and Case Report.
Saved links provides review, editing, and removal. Optional tools stay in the sidebar.
Sidebar visits preserve your unfinished wizard draft; choosing a new case resets it.
During the introductory lead, later interviews, optional tools, and final accusation
wait until the first follow-up. Board guidance appears inline rather than in
instructional message boxes. Actual save/error dialogs remain native Windows dialogs.
The wizard does not calculate or reveal correctness before saving.

Use Prev/Next for longer evidence, statement, and saved-link lists. Selections
persist across pages. Click link checkboxes rather than Ctrl-click. Tab and
Shift+Tab move through visible controls; Enter or Space activates one. Escape
goes back. The report assessment scrolls with the wheel, Up/Dn buttons, or
Page Up/Page Down. Resize or maximize the window; the 1440 x 900 canvas scales
with its hit areas. Readability is best at larger window sizes.

The report uses a scrollable GDI assessment panel, not a native text editor.
Save Report exports the complete formatted snapshot, including off-screen text.
The original prototype's sample names and fixed results have been replaced with
current typed case data and real core evaluation. Case names follow the approved
three-case plan even where older Figma labels differ.

`make check-ui` runs a Windows integration check of UI actions against the real
NASM object without a visible game window. It does not replace visual testing.

## Project files

| Location | Contents |
|---|---|
| `src/ui/` | Native Windows interface. |
| `src/game/` | Link storage, progression, and C reference evaluator. |
| `src/cases/` | Case catalog, typed data, and validation. |
| `src/report/` | Report formatting and safe text export. |
| `src/features/` | Independent optional features and registry. |
| `include/`, `asm/` | Public C types and NASM implementation. |
| `tests/` | Reference, interface, progression, and case checks. |

Use [CONTRIBUTING.md](CONTRIBUTING.md) to choose a feature and follow its acceptance
checks. Use [docs/INTERFACES.md](docs/INTERFACES.md) for record layouts, integration
rules, and the case-writing checklist. Names, GitHub usernames, and task claims
stay in the shared Google Doc rather than a second repository tracker.

## Common build problems

| Problem | Action |
|---|---|
| Missing windows.h or 32-bit startup libraries | Select a complete 32-bit MinGW Windows compiler. |
| nasm or make not found | Check the installed tool's bin directory in PATH and reopen the terminal. |
| Undefined _tle_evaluate_link_asm | Use the supplied Makefile, win32 NASM format, and matching 32-bit compiler. |
| Pending case or feature notice | Two case scripts and four optional features remain unfinished. |

## Manual Windows checks

Record the tester, date, commit, case, steps, and actual result in the shared Doc
or an issue. Repeat these checks for each completed case:

- [ ] Menu -> folder/memorandum -> archive -> briefing works.
- [ ] Claim and clue details show the selected record, with readable text.
- [ ] All three interpretations can be selected, saved, revised, and removed.
- [ ] A wrong/unrelated follow-up gives clear feedback without revealing the answer.
- [ ] The required evidence unlocks one follow-up and its new cards exactly once.
- [ ] Hidden clues cannot be selected through an old/stale UI selection.
- [ ] Fewer than 2 or more than 3 final links cannot be submitted.
- [ ] Duplicate supporting pairs do not count twice.
- [ ] Correct/strong, correct/weak, and incorrect suspect outcomes display properly.
- [ ] Save cancellation leaves the game usable; save success creates the right file.
- [ ] Returning to the board allows revisions; an old report cannot be saved as new.
- [ ] Switching cases starts with clear links, reveal state, and accusation.
- [ ] A peer can explain the solution before seeing the report.

Also test save overwrite, an invalid destination, and the current ANSI path limit
of fewer than 260 characters. Confirm failed export does not damage an existing
report. Ask a peer to solve each mystery before seeing its solution.

## Developer walkthrough (spoilers)

<details>
<summary>After Hours: provisional solution and test path</summary>

This is a developer test path that reveals the current draft solution.

1. Begin Investigation, open the archive, and select After Hours.
2. Read the briefing and open the investigation.
3. In Evidence Board, choose evidence 201, then claim 101, then Contradicts.
   Use Next between steps. Review and Save Evidence Link, then click Ask About This.
4. Read Alex's follow-up. The remaining statements and records now appear.
   Notice that the new objective targets the later 9:54-9:58 window.
5. Create Another Link and save evidence 202 + claim 102 as Contradicts.
6. Read Sam and Jamie's interview replies. Review the audit notice and the incident
   transcript. Create Another Link and save evidence 203 + claim 103 as Supports.
7. Create Another Link and save evidence 204 + claim 104 as Supports.
8. Open Final Accusation, select Sam, then check stored links 2, 3 and 4.
9. Submit. The report should say Correct suspect with strong evidence.
10. Save the text file, open it, and compare with the on-screen report.
11. Review the case, change a link, and confirm a fresh report is needed for export.

Repeat with Alex accused to check the incorrect-suspect outcome. Submit Sam with
only the initial Alex contradiction and Sam contradiction to check weak reasoning.

Optional feature buttons should show availability notices in the default build.
These Windows GUI and dialog steps need manual verification on the lab machine.

</details>

## Recorded verification

These results belong to the independent-feature update prepared on December 3,
2026. They do not establish that the user's Windows runtime tests have passed.

- 30 C reference/state checks passed.
- 25 pending-engine/shared-interface checks passed.
- 29 baseline flow/report checks passed using an explicit host C test adapter.
- 5,000 randomized actual NASM instruction/reference comparisons passed in a
  32-bit Unicorn CPU emulator, along with 3 null-pointer and 49 interpretation
  cases. EBX/ESI/EDI/EBP and cdecl ESP preservation were checked on every call.
- MinGW GCC 12.2 and NASM 2.16.01 compiled/linked the Windows GUI and bridge test
  with -Wall -Wextra -Werror.
- Both the default (all features disabled) and all-four-feature-slot builds passed.
- The case validator reports After Hours READY and the two other cases PENDING.
- The graphical Windows application was not executed in this Linux environment.
  Run the GUI and save-dialog paths on Windows before handing it to the class.

The actual Windows bridge test uses NASM. Host tests use deliberately separate
adapters; no adapter is linked into the production game. Those checks predate the restored Figma-style GDI shell. The current UI restores
the prototype layout and connects it to core logic. Two more case scripts/data,
optional features, and Windows visual verification remain work to complete.

The baseline uses ANSI Windows paths shorter than 260 characters. Test filenames
and folders on the target machine, and add wide-path support if required.

## Project links

- [Repository](https://github.com/cjtarre/cmsc-131-special-topics)
- [Shared Google Doc: overview, ideas, proposal, and feature claims](https://docs.google.com/document/d/1vjnNx9j0NGOr9UEePzCC3GsZ4s2SYDqtboCe4cwrDuA/edit?usp=sharing)
- [Figma reference](https://www.figma.com/design/Qi7iIimTMbH7ZgS9GBI5Cl/TLE-Prototype)
- [NASM 32-bit interface reference](https://www.nasm.us/doc/nasm11.html)
- [Win32 desktop guide](https://learn.microsoft.com/en-us/windows/win32/learnwin32/your-first-windows-program)

### Restored shell verification

The Figma-style update compiled with 32-bit MinGW GCC 14 and NASM 2.16.03,
with warnings treated as errors, for both the default and all-four-feature builds.
The 84 host checks passed. A host harness also exercised the actual shell action
functions with OS stubs and the C reference adapter; this is not Windows runtime
verification. The Windows `check-ui` executable compiled against real NASM but
must still be run on Windows. Review rendering, folder animation, keyboard focus,
report scrolling, resizing, and save dialogs on the target PC before submission.


### Evidence wizard update

Evidence Board now shows one decision at a time: Evidence, Statement,
Interpretation, then Review. Saving shows a separate confirmation with follow-up,
new-link, and saved-link actions. Choices stay ungraded until the relevant core
operation evaluates them. Portrait placeholders are unchanged; no image assets
are included in this update.

The default and all-four-feature Windows builds and the updated check-ui test
compile with warnings treated as errors. The 84 host checks and 29 UI-action
harness checks pass using explicit test adapters/OS stubs. Run make check-ui and
visually inspect the new wizard on Windows before treating it as runtime-verified.


### Evidence Board and selection layout

Evidence Archive and Evidence Analysis now share one Evidence Board entry.
Its first wizard step combines the clue list and full record details. Sidebar
navigation and legacy investigation actions open this same board without clearing
an unfinished draft. Saved Links remains a quick-access button and board subview.

Radio and checkbox labels use measured text blocks so wrapped and single-line
labels center beside their selection controls. Suspect names in the interview
view are full bordered selection rows with a visible active state. On Saved Links,
Edit Selected and Remove Selected sit beside the page heading on the right. Edit
is available for exactly one selection; Remove is available for any selection.
The confirmed compatible repaint function is preserved unchanged.


### Guided After Hours update

Case 1 has one evidence-unlocking interview and a separate reply for each suspect.
The first lead uses C101/E201. Afterward, C102-C105 and E202-E205 become available.
C105/E205 tests an identity relationship: subject 7001 is an audit notice and the
observed/expected identity is its recipient, Sam (2). This is separate from the
main three-link final argument. Receiving an audit notice alone does not prove guilt.

The optional TleCaseGuide and TleDialogue arrays are C-only presentation data.
The 32-byte records and NASM ABI are unchanged. Contributors can omit the guide
for later cases and provide all three interview replies. See [INTERFACES.md](docs/INTERFACES.md).

96 host reference, interface, and baseline checks passed after the story update.
37 UI-action checks passed in a host harness with OS stubs and the C evaluator
adapter. Default and all-feature Windows builds and the Windows bridge/UI tests
compiled. Native Windows execution and visual playtesting remain local checks.
