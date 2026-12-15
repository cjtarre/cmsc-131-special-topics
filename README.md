# The Last Entry

*Every statement tells a story. The records may tell another.*

The Last Entry is a desktop detective game developed as a **CMSC 131 Special Topics project** at the University of the Philippines Visayas. Players take the role of an investigator assigned to unresolved cases. They interview suspects, examine records, identify inconsistencies, and construct evidence-based accusations.

The game combines **C** and **32-bit x86 assembly (NASM)**. C manages the Windows interface, case content, investigation progression, and report generation. NASM evaluates evidence and implements the logic behind all four investigator tools: Search, Notebook, Display, and Timer. C connects player actions to those routines and presents their results.

The project uses the Win32 API and GDI for its native desktop interface, GNU Make for the build process, and Figma as the visual design reference.

---

## Features

The Last Entry combines guided storytelling with a structured investigation system. Players make selections rather than type free-text answers, but must still interpret records and justify their conclusions.

### Case Archive and Briefing

- Open an investigation through a sealed case folder and confidential memorandum
- Browse the case archive and view the briefing for an available case
- View case objectives, suspect information, and availability status
- Identify resolved cases through a **Case Closed** indicator during the current session

### Suspect Interviews

- Interview suspects through scripted questions and responses
- Collect statements that become available for evidence comparison
- Ask contextual questions to understand each suspect's account
- Unlock additional records and interview opportunities through evidence-based follow-ups
- Track interview progress and revisit available suspects
- View suspect portraits and victim profiles for all three cases, with neutral silhouettes as a fallback

### Evidence Board and My Findings

- Examine available evidence records as visual props or original text in both the Examine and Compare views
- Switch between **View Text** and **View Prop**; missing assets and high-contrast mode retain the text view
- Compare a record with a collected statement
- Classify the relationship as **Supports**, **Contradicts**, or **Insufficient Evidence**
- Save findings for later review without revealing the correct interpretation on the comparison screen
- Review, edit, and remove saved findings through My Findings
- Prevent duplicate statement–evidence pairs from being stored as separate findings
- Preserve unfinished comparison selections during navigation where applicable

### Investigation Progression

- Follow the introductory investigation before accessing the expanded case file
- Use the Investigation Journal to view current objectives, hints, and progress
- Unlock investigation actions as the required steps are completed
- Examine later accounts and distinct expanded records before preparing an accusation
- Return to earlier records and interviews to revise a theory

### Final Accusation and Case Report

- Select a suspect and submit two or three distinct findings as supporting arguments
- Evaluate the selected interpretations through the NASM routines
- Determine whether the selected suspect and supporting argument satisfy the case requirements
- After a strong accusation in any case, review three short findings and a case-specific final suspect response before the Case Closed dossier. Back and optional report viewing preserve the current step.
- Save Report is an optional export. Return to Archive completes the ending. The accepted report includes the final interview.
- Provide neutral feedback for unsuccessful accusations without exposing the answer key
- Retain saved findings so the investigation can continue after an unsuccessful attempt
- Review the case assessment and export it as a `.txt` file through a native Windows save dialog

### Appearance and Navigation

- Use a dark, archive-inspired interface based on the Figma design
- Navigate through a consistent sidebar and investigation journal
- Display available, selected, and locked actions through distinct visual states
- View folder-opening and case-closure animations
- Navigate paginated records and findings with keyboard or mouse controls
- Resize the window while preserving the proportions of the logical game canvas

---

## Case Library

The game contains three independent investigations that share the same evaluation engine and interface.

| Case | Title | Investigation Focus | Status |
| --- | --- | --- | --- |
| 001 | After Hours | Compare suspect accounts with records from a campus laboratory | Playable |
| 002 | The Final Bow | Test an alibi against timed observations | Playable |
| 003 | The Midnight Exhibit | Distinguish credential ownership, verified entry, and complete alibis | Playable |

After Hours introduces the investigation mechanics. The Final Bow focuses on timed observations and conflicting accounts. The Midnight Exhibit adds visitor identity and time-window reasoning. All three use the same evaluation engine and case interfaces.

### Investigator Tools

The four investigator tools implement evidence search, case-specific notes, display preferences, and elapsed investigation time. Each tool has its own module and build flag. Flags default to 0 for the core-only build; enable all four for the complete demonstration build.

Search matches available evidence titles and clue text, with a record-kind filter. Search and Notebook stay open while you play and can be moved or resized. Notebook wraps long notes and keeps separate notes per case until the app closes.

Display settings offer text-size presets, exact pixel sizes, and contrast. The inline timer can be shown, hidden, paused, or resumed. A successful accusation records the completion time for the ending.

| Tool | C interface | NASM logic | Build flag |
| --- | --- | --- | --- |
| Search | `src/features/search.c` | `asm/search.asm`: ASCII case-insensitive keyword matching and record-kind filtering | `FEATURE_SEARCH=1` |
| Notebook | `src/features/notebook.c` | `asm/notebook_logic.asm`: per-case note storage, buffer growth, Unicode copying, loading, and clearing | `FEATURE_NOTEBOOK=1` |
| Display | `src/features/display.c` | `asm/display.asm`: draft validation, presets, defaults, contrast toggling, size cycling, and preference commits | `FEATURE_DISPLAY=1` |
| Timer | `src/features/timer.c` | `asm/timer.asm`: elapsed time, pause/resume, session resets, and completion capture | `FEATURE_TIMER=1` |

The C modules retain the windows, controls, previews, and operating-system calls. `src/features/registry.c` stays in C to route enabled tools to their handlers. Search receives only records made available by the C investigation layer. Notebook stores UTF-16 text for the current session. Timer receives clock readings from C and returns elapsed milliseconds; hiding its UI does not pause it.

See [CONTRIBUTING.md](CONTRIBUTING.md) for feature requirements and integration rules.

---

## Tech Stack

<p align="center">
  <img src="https://img.shields.io/badge/C-A8B9CC?style=for-the-badge&logo=c&logoColor=black" alt="C">
  <img src="https://img.shields.io/badge/NASM-x86_Assembly-555555?style=for-the-badge" alt="NASM x86 Assembly">
  <img src="https://img.shields.io/badge/Win32-0078D4?style=for-the-badge&logo=windows&logoColor=white" alt="Win32 API">
  <img src="https://img.shields.io/badge/GDI-0078D4?style=for-the-badge" alt="GDI">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/GCC-32--bit_MinGW-59666C?style=for-the-badge" alt="GCC MinGW">
  <img src="https://img.shields.io/badge/GNU_Make-427819?style=for-the-badge" alt="GNU Make">
  <img src="https://img.shields.io/badge/Git-F05032?style=for-the-badge&logo=git&logoColor=white" alt="Git">
  <img src="https://img.shields.io/badge/Figma-F24E1E?style=for-the-badge&logo=figma&logoColor=white" alt="Figma">
</p>

### Technologies

| Layer | Technology | Purpose |
| --- | --- | --- |
| **Application** | C (C11) | Manages case content, investigation progression, navigation, UI integration, and reports |
| **Logic Engine** | NASM, 32-bit x86 | Evaluates evidence and implements Search, Notebook, Display, and Timer rules |
| **Desktop Interface** | Win32 API | Handles windows, input events, timers, and native dialogs |
| | GDI | Renders text, cards, controls, portraits, evidence props, and animations |
| **Build Tools** | 32-bit MinGW GCC | Compiles C and links the Windows application with the enabled assembly objects |
| | GNU Make | Automates compilation, feature selection, and test execution |
| **Testing** | C test harnesses | Validate game and tool behavior, shared interfaces, case content, and C/NASM parity |
| **Design** | Figma | Provides the interface layout, visual system, and prototype reference |
| **Version Control** | Git and GitHub | Track changes and support branch-based team development |

## Project Architecture

The Win32 interface handles input and presents the investigation. The C game core manages available records, saved findings, reveals, and final arguments. C tool adapters handle controls and call NASM for tool logic. The evidence evaluator and investigator tools use the same 32-bit C calling convention.

```mermaid
flowchart TD
    P[Player] --> UI[Win32 / GDI Interface]
    UI --> G[C Game Core]
    UI --> F[C Tool Adapters]
    F --> N[NASM Tool Routines]
    N -->|Results and updated tool state| F
    F -.->|Read-only game context| G
    G --> D[Case Catalog and Records]
    G --> S[Investigation State and Saved Findings]
    G --> E[Evidence Evaluation Interface]
    E --> A[NASM x86 Evaluation Routines]
    A -->|Classification and match result| G
    G -->|Report snapshot| R[C Report Module]
    R -->|Case assessment| UI
    R --> T[Text Report Export]
    C[C Reference Evaluator] -.->|Expected results in tests| V[Parity Test Harness]
    A -.->|Actual assembly results in tests| V
```

Solid arrows show application calls and results. Dashed arrows show read-only context access and test comparisons.

### C and NASM Responsibilities

| Language | Component | Responsibility |
| --- | --- | --- |
| C | `src/ui/main.c` | Renders screens, handles input, collects interview statements, and controls guided navigation |
| C | `src/cases/` | Defines case metadata, typed records, dialogue, and case validation |
| C | `src/game/game.c` | Manages active case state and stored evidence links |
| C | `src/game/investigation.c` | Checks record availability, invokes assembly routines, and resolves reveal and accusation rules |
| C | `src/features/registry.c` | Routes enabled tools to their C entry points |
| C | `src/features/*.c` | Handles tool controls, Win32 calls, callbacks, and C–NASM data transfer |
| NASM | `asm/evidence.asm` | Classifies statement–evidence relationships and checks interpretation matches |
| NASM | `asm/search.asm` | Matches keywords and record kinds for the Search results |
| NASM | `asm/notebook_logic.asm` | Owns per-case note buffers and their save, load, and clear operations |
| NASM | `asm/display.asm` | Validates and updates display drafts and saved preferences |
| NASM | `asm/timer.asm` | Calculates active elapsed time and manages pause, reset, and finish transitions |
| NASM | `asm/records.inc` | Defines assembly-side record offsets and constants shared with C |
| C | `src/game/evidence_reference.c` | Provides a reference implementation for comparison tests |
| C | `src/report/report.c` | Formats the report snapshot and handles text-file export |

The production game calls NASM for evidence evaluation and for each enabled tool. Saved tool data may live in C structures or assembly storage; the relevant NASM routine performs the feature operation. The C reference evaluator remains a test comparison. Host-only adapters and stubs are not linked into the production game.

### C–NASM Interface

C and NASM communicate through **32-bit `cdecl`**. Arguments are passed on the stack from right to left, and the caller removes them after the call. NASM preserves `EBX`, `ESI`, `EDI`, and `EBP`. Integer and pointer results return in `EAX`; the Timer's 64-bit elapsed result returns in `EDX:EAX`. Win32 C symbols use a leading underscore in the assembly object.

`TleClaim` and `TleEvidence` each occupy 32 bytes and contain eight 32-bit fields. Their layouts must agree between `include/evidence.h` and `asm/records.inc`. Timer fields have fixed offsets checked in `src/features/timer.c`. The eight-byte Display draft is shared through `include/tle_display_asm.h`; `include/tle_features.h` defines the context used by the C tool adapters.

| Routine | Purpose |
| --- | --- |
| `tle_evaluate_link_asm` | Receives pointers to a claim and evidence record and returns their classified relationship |
| `tle_interpretation_matches_asm` | Checks whether a selected interpretation matches the computed result |
| `tle_evaluate_link_reference` | Computes the corresponding result in C for reference and parity testing |
| `tle_search_find_asm`, `tle_search_record_match_asm` | Find keywords and decide whether a record passes the Search filters |
| `nb_fetch`, `nb_load_text`, `nb_save_text`, `nb_clear` | Access the current session's per-case Unicode note buffers |
| `tle_timer_start_asm`, `tle_timer_elapsed_asm`, `tle_timer_pause_asm`, `tle_timer_finish_asm` | Sync the investigation session, read elapsed time, toggle pause, and capture completion |
| `tle_display_*_asm` | Copy and validate drafts, select sizes, change contrast, restore defaults, and commit preferences |

The evaluator supports three record kinds:

| Record Kind | Comparison |
| --- | --- |
| Presence | Compares an account of presence against a recorded time interval and location |
| Entry | Compares an entry claim against a timestamped event |
| Identity | Compares an expected identity with an observed identity |

The evaluator also accounts for negated claims. The result codes shared by C and NASM are:

| Value | Result |
| --- | --- |
| `-1` | Pending (reserved for unfinished evaluation) |
| `0` | Supports |
| `1` | Contradicts |
| `2` | Insufficient Evidence |

These results evaluate individual findings. C applies the case-specific rules for unlocking records and determining whether the final accusation is supported by the required argument.

See [Interface Documentation](docs/INTERFACES.md) for the complete record and integration contract.

---

## Project Structure

```text
last-entry-starter/
├── asm/
│   ├── evidence.asm         # Evidence classification and interpretation checks
│   ├── search.asm           # Keyword matching and record-kind filtering
│   ├── notebook_logic.asm   # Per-case Unicode note storage
│   ├── display.asm          # Display preference rules and draft operations
│   ├── timer.asm            # Timing arithmetic and state transitions
│   └── records.inc          # Shared evidence offsets and constants
├── assets/
│   ├── portraits/          # Suspect and victim BMP portraits
│   │   ├── case001/
│   │   ├── case002/
│   │   └── case003/
│   └── evidence/           # Evidence BMP props by case and record ID
│       ├── case001/
│       ├── case002/        # Stage records, cue configuration and voucher
│       └── case003/
├── include/
│   ├── tle_features.h       # C tool context and entry points
│   ├── tle_display_asm.h    # Shared Display draft and NASM declarations
│   └── ...                 # Case, evidence, game, and report interfaces
├── src/
│   ├── cases/               # Case definitions, catalog, and record validation
│   ├── features/            # C tool interfaces and registry
│   ├── game/                # Game state, investigation, and C reference logic
│   ├── report/              # Case report formatting and export
│   └── ui/                  # Native Windows graphical interface
├── tests/                   # Automated tests and host-only adapters
├── docs/
│   └── INTERFACES.md        # Shared C/NASM and case interfaces
├── CONTRIBUTING.md          # Contribution and feature guidelines
├── Makefile                 # Build and test targets
└── README.md
```

The build process creates the `build/` directory for the application executable, assembly objects, and test executables.

---

## Installation and Setup

### Prerequisites

- Windows with Git Bash or an MSYS2-compatible terminal
- A complete **32-bit MinGW GCC** toolchain
- NASM with support for the `win32` object format
- GNU Make (or `mingw32-make`)
- Git for source control

No web server, external database, or additional graphics framework is required.

### 1. Open the Project Directory

Clone the repository if needed:

```bash
git clone https://github.com/cjtarre/cmsc-131-special-topics.git
cd cmsc-131-special-topics
```

Run the remaining commands from the directory containing this README and the Makefile. For development branches, switch to the branch containing the intended implementation before building.

### 2. Verify the Toolchain

```bash
gcc -dumpmachine
nasm -v
make --version
```

Use a 32-bit Windows target such as `i686-w64-mingw32`. The `-m32` compiler flag alone does not install missing 32-bit libraries.

### 3. Build the Game

For the complete game with all four investigator tools:

```bash
make FEATURE_SEARCH=1 FEATURE_NOTEBOOK=1 FEATURE_DISPLAY=1 FEATURE_TIMER=1
```

Plain `make` builds the core game with the four tool flags disabled. It does not enable the investigator tools.

If the installed compiler uses an explicit target prefix:

```bash
make clean
make CC=i686-w64-mingw32-gcc FEATURE_SEARCH=1 FEATURE_NOTEBOOK=1 FEATURE_DISPLAY=1 FEATURE_TIMER=1
```

Use the same compiler for subsequent Windows test targets. Run `make clean` before changing toolchains. If GNU Make is available as `mingw32-make`, substitute that command for `make`.

### 4. Run the Game

```bash
./build/last-entry.exe
```

The application opens in a native Windows window. Run it from the project root so that the relative asset paths resolve correctly.

---

## How to Play

1. Select **Begin Investigation**, read the assignment, and open an available case from the archive.
2. Read the case briefing and finish the initial interview to collect the first statement and its context.
3. Open the **Evidence Board**. Examine a visual record or its text, compare it with a collected statement, choose an interpretation, and save the finding.
4. Return to the relevant suspect for a follow-up. A valid initial finding can unlock additional records and interviews.
5. Continue interviewing suspects and testing their accounts. Review or revise saved reasoning through **My Findings**. In guided investigations, explore all three later accounts using at least three distinct records from the expanded file.
6. Once available, open **Final Accusation**. Select a suspect and two or three findings that support the argument.
7. Read the outcome. A successful argument closes the case; an unsuccessful attempt allows further investigation without revealing the solution. Open **Case Report** to review or save the assessment.

### Investigation Flow

```mermaid
flowchart TD
    A["Read briefing and complete the opening interview"] --> B["Examine a record, compare, and save a finding"]
    B --> C{"Opening lead confirmed?"}
    C -->|Revise| B
    C -->|Ask the follow-up| D["Interview the suspects and test later records"]
    D --> E["Prepare an accusation when available"]
    E -->|Need more evidence| D
    E --> F{"Argument accepted?"}
    F -->|Revise accusation| E
    F -->|Yes| G["Reconstruction, final response, and Case Closed"]
```

Final Accusation unlocks after the required exploration. The submitted argument is evaluated separately. An unsuccessful attempt returns to Prepare Accusation with the selected suspect and findings retained.

### Controls

| Input | Action |
| --- | --- |
| Mouse | Select controls, records, questions, and findings |
| Tab / Shift+Tab | Move keyboard focus through visible controls |
| Enter / Space | Activate the focused control |
| Escape | Return to the previous relevant screen |
| Prev / Next | Navigate paginated lists |
| Mouse wheel / Page Up / Page Down | Scroll the case assessment |

The game uses a 1440 × 900 logical canvas that scales with the window. A larger window is recommended for comfortable reading.

---

## Testing

The project separates native Windows C/NASM integration tests from host-only C tests. Run the native targets in the same Windows development environment used to build the game.

| Command | Coverage |
| --- | --- |
| `make check` | Real NASM evidence parity and three-case flows, tool integration suites, and direct Display NASM checks |
| `make check-ui` | UI action and gameplay flow checks linked with real NASM; no visible game window required |
| `make check-reference` | Reference and state checks with an explicit Pending-only assembly stub |
| `make check-handoff` | Shared case interfaces and pending behavior using the assembly stub |
| `make check-baseline` | Case progression, findings, accusation, and report logic using a host-only C evaluation adapter |
| `make check-cases` | Validation of all three production case definitions |
| `make check-stories` | Three-case progression using the host-only C evaluation adapter |
| `make check-search` | Search filtering, clue previews, Tab, Shift+Tab, and Escape using real Win32 controls |
| `make check-notebook` | Note buffers, Unicode, confirmations, allocation failures, floating window, and case switching |
| `make check-tools` | Display controls and draft/apply behavior, plus deterministic Timer state checks through production NASM |
| `make check-display-asm` | 62 direct NASM checks for Display validation, draft isolation, presets, defaults, contrast, size cycling, and cdecl register preservation |
| `make check-floating-tools` | Search/Notebook coexistence, resizing, word wrap, state sync, and independent Escape handling |

Test output keeps every PASS/FAIL line under section headings. Build commands are hidden by default; add `V=1` to show them. Compiler errors remain visible.

For a clean Windows build and regression run:

```bash
make clean
make FEATURE_SEARCH=1 FEATURE_NOTEBOOK=1 FEATURE_DISPLAY=1 FEATURE_TIMER=1 all check check-reference check-handoff check-baseline check-cases check-stories check-ui
```

`make check-cases` returns a nonzero status if any production case is incomplete or invalid. All three production cases now report `READY`. Host-only tests do not establish production NASM correctness; `make check` runs both the assembly contract tests and all three case flows against production NASM on Windows. `make check-stories` runs the same case-flow checks with the C test adapter.

### Manual Windows Verification

Automated tests supplement rather than replace playtesting. Verify the following on the target Windows machine:

- The complete menu, case selection, interview, comparison, and follow-up flow
- Readability, button label fitting, portrait and evidence rendering, text/prop switching, keyboard focus, resizing, and animation
- Finding edits and removal, locked controls, and progression requirements
- Successful and unsuccessful outcomes, including spoiler-free failure feedback
- Report scrolling, save cancellation, file overwrite, and invalid destinations
- Correct reset of active investigation state when selecting another case

The current native save dialog uses ANSI paths within the Windows `MAX_PATH` limit. Test report export with the actual destination folder before submission.

### Common Build Problems

| Problem | Action |
| --- | --- |
| Missing `windows.h` or 32-bit startup libraries | Install or select a complete 32-bit MinGW toolchain |
| `nasm` or `make` not found | Add the tool's binary directory to `PATH` and reopen the terminal |
| Undefined evidence or tool assembly symbols | Use the current Makefile and matching 32-bit GCC; it assembles and links the required `win32` objects |
| Case unavailable or validation reports `PENDING` | Complete the relevant case content before enabling it |
| Character portrait or evidence prop missing | Run from the project root and verify the case-specific BMP asset paths |

---

## Data and Session State

Case content is defined in C and compiled into the application. There is no external database. The active investigation, collected statements, saved findings, and archive completion indicators are maintained in memory for the current application session.

Selecting a new case resets the active investigation. Closing the application does not persist investigation progress. An exported case report is a standalone text file, not a saved game that can be reloaded. Editing a finding after an accusation invalidates the current report snapshot until another accusation is submitted.

## Design Considerations

| Principle | Application in The Last Entry |
| --- | --- |
| Consistency | Shared navigation, card layouts, typography, and action styles |
| Visibility of System Status | Journal objectives, interview progress, saved finding confirmation, and case availability indicators |
| Error Prevention and Recovery | Locked actions, valid record selection, distinct final findings, and the ability to revise reasoning |
| Recognition Rather Than Recall | Visible suspect statements, evidence details, interpretation choices, and saved findings |
| Progressive Disclosure | Introduces the first investigation in stages before revealing the expanded records |
| Readability and Feedback | Clear hierarchy, contrast between action states, contextual hints, and distinct outcome screens |

The design aims to guide the player through the investigation without exposing the correct answer before a justified conclusion.

## Development and Collaboration

The repository separates shared game logic, case content, and investigator tools so that contributors can work independently. All three cases have complete production content. See [CONTRIBUTING.md](CONTRIBUTING.md) for tool requirements and edit boundaries. Keep case text, evidence images, and structured records consistent when reviewing a case.

New case content must follow the shared record layouts, use stable identifiers, and define a valid evidence-unlocking reveal and accepted final argument. Investigator tools use the provided feature context and keep their own state separate from investigation progress.

Create feature and fix branches from the latest `dev`, then target pull requests to `dev`. Test the combined implementation there before opening a release pull request to `main`. Coordinate changes to the Makefile, shared C headers, assembly offsets, and evaluator rules before integration. See [CONTRIBUTING.md](CONTRIBUTING.md) for contribution guidelines.

## Project Links

- [GitHub Repository](https://github.com/cjtarre/cmsc-131-special-topics)
- [Figma Prototype and Design Reference](https://www.figma.com/design/Qi7iIimTMbH7ZgS9GBI5Cl/TLE-Prototype)
- [Contribution Guide](CONTRIBUTING.md)
- [Interface Documentation](docs/INTERFACES.md)
- [NASM Documentation](https://www.nasm.us/doc/)
- [Win32 Desktop Programming Guide](https://learn.microsoft.com/en-us/windows/win32/learnwin32/your-first-windows-program)

## Contributors

- **Francis Nikolai Arceo** - [@ItsNikolai](https://github.com/ItsNikolai)
- **Nicole Ashley Dy** — [@dynasaurr](https://github.com/dynasaurr)
- **Dan Guevarra** - [@d4landan](https://github.com/d4landan)
- **Gabrielle Sumergido** — [@freshlybakedsnep](https://github.com/freshlybakedsnep)
- **Ma. Christie Jude L. Tarre** — [@cjtarre](https://github.com/cjtarre)

## Course Information

**CMSC 131 — Special Topics Project**

**University of the Philippines Visayas**

**1st Semester, AY 2026–2027**

## Developer Walkthroughs — Spoilers

These sections reveal the suspects, opening leads, and accepted arguments. Open only the case you want to review. Claim numbers identify collected statements; E-numbers identify evidence records.

<details>
<summary><strong>Case 001 — After Hours: reveal solution</strong></summary>

### Opening lead

Complete Alex's opening interview. Compare **claim 101** with **E201 — Laboratory entry log**, choose **Contradicts**, save the finding, and ask Alex about it. The follow-up unlocks the later records and accounts.

### Final argument

**Accuse Sam Cruz** with all three findings below. The opening finding unlocks the investigation but is not one of the final three.

| Evidence | Collected statement | Interpretation |
| --- | --- | --- |
| E202 — Laboratory terminal log | 102 — Sam denies returning after 9:45 | Contradicts |
| E203 — Front desk witness note | 103 — Alex's front desk alibi | Supports |
| E204 — Media booth recording | 104 — Jamie's booth alibi | Supports |

### How the deduction fits together

```mermaid
flowchart TD
    A["E201 contradicts Alex's opening denial"] --> B["Follow-up unlocks later accounts and records"]
    B --> C["E202 contradicts Sam's account"]
    B --> D["E203 supports Alex's complete alibi"]
    B --> E["E204 supports Jamie's complete alibi"]
    C --> F["Combine the findings with verified restricted access"]
    D --> F
    E --> F
    F --> G["Accuse Sam using the three final findings"]
    G --> H["Review reconstruction and final response"]
    H --> I["Close the case; report export is optional"]
```

The terminal log places Sam in the lab at **9:52**, before the **9:54–9:58** assault window. It contradicts his denial without recording the attack or his departure. Alex and Jamie have verified alibis covering the full incident window. The briefing rules out outsiders, so the combined argument leaves Sam as the only possible suspect. Alex's first lie alone does not establish guilt.

</details>

<details>
<summary><strong>Case 002 — The Final Bow: reveal solution</strong></summary>

### Opening lead

Complete Felix's opening interview. Compare **claim 301** with **E401 — Backstage entry note**, choose **Contradicts**, save the finding, and ask the follow-up. After the reveal, ask Felix how cue 41 executed to collect **claim 305**.

### Final argument

**Accuse Felix Ramos** with these three findings:

| Evidence | Collected statement | Interpretation |
| --- | --- | --- |
| E405 — Cue configuration | 305 — Felix claims a manual trigger | Contradicts |
| E403 — Performance recording | 303 — Nico's stage alibi | Supports |
| E404 — Equipment handover | 304 — Bea's handover alibi | Supports |

Cue 41 ran automatically, so it disproves the manual-trigger account. It does not identify a person at the booth. Nico and Bea have complete alibis, and the case's access premise completes the deduction. An earlier booth sighting or voucher signature cannot replace the accepted three findings.

</details>

<details>
<summary><strong>Case 003 — The Midnight Exhibit: reveal solution</strong></summary>

### Opening lead

Complete Mira's opening interview. Compare **claim 501** with **E601 — Archive room log**, choose **Contradicts**, save the finding, and ask the follow-up to unlock the expanded investigation.

### Final argument

**Accuse Enzo Mercado** with these three findings:

| Evidence | Collected statement | Interpretation |
| --- | --- | --- |
| E607 — Gate review | 502 — Enzo denies the later gallery entry | Contradicts |
| E603 — Archive station recording | 503 — Mira's complete archive-station alibi | Supports |
| E604 — Security office recording | 504 — Lia's complete security-office alibi | Supports |

The gate review independently verifies the entrant's face and covers the later visit. Credential ownership in E605 and the raw card scan in E608 cannot replace that verification. Both other suspects need evidence covering the full incident window; partial recordings are insufficient.

</details>

Closing responses appear after an accepted argument. Unsuccessful accusations keep the investigation open and withhold the solution. Completion markers and notes last for the current application session; an exported report is not a reloadable saved game.
