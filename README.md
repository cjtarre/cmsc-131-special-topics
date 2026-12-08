# The Last Entry

*Every statement tells a story. The records may tell another.*

The Last Entry is a desktop detective game developed as a **CMSC 131 Special Topics project** at the University of the Philippines Visayas. Players take the role of an investigator assigned to unresolved cases. They interview suspects, examine records, identify inconsistencies, and construct evidence-based accusations.

The game combines **C** and **32-bit x86 assembly (NASM)**. C manages the Windows graphical interface, case data, investigation state, and report generation. NASM implements the evidence evaluation routines that classify the relationship between a statement and a record and check the player's selected interpretation.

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

After Hours introduces the investigation mechanics. The Midnight Exhibit extends them with identity verification, incomplete records, and time-window reasoning. The Final Bow tests a claimed booth alibi against an early sighting, an automatic cue, and two complete alibis. All cases share the same evaluation engine and case interfaces.

### Investigator Tools

The four investigator tools add search, personal notes, display settings, and elapsed-time tracking. Each tool has its own module and build flag, so members can develop them independently. Their current entry points are placeholders and their flags default to 0 until implementation and review.

| Feature | Source File | Build Flag |
| --- | --- | --- |
| Evidence search and filters | `src/features/search.c` | `FEATURE_SEARCH=1` |
| Investigator's notebook | `src/features/notebook.c` | `FEATURE_NOTEBOOK=1` |
| Display settings | `src/features/display.c` | `FEATURE_DISPLAY=1` |
| Investigation timer | `src/features/timer.c` | `FEATURE_TIMER=1` |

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
| **Application** | C (C11) | Manages case data, game state, navigation, validation, and reports |
| **Evaluation Engine** | NASM, 32-bit x86 | Evaluates statement–evidence relationships and checks selected interpretations |
| **Desktop Interface** | Win32 API | Handles windows, input events, timers, and native dialogs |
| | GDI | Renders text, cards, controls, portraits, evidence props, and animations |
| **Build Tools** | 32-bit MinGW GCC | Compiles C and links the Windows application with the assembly object |
| | GNU Make | Automates compilation, feature selection, and test execution |
| **Testing** | C test harnesses | Validate game logic, shared interfaces, case content, and C/NASM parity |
| **Design** | Figma | Provides the interface layout, visual system, and prototype reference |
| **Version Control** | Git and GitHub | Track changes and support branch-based team development |

## Project Architecture

The Last Entry follows a modular desktop architecture. The Win32 interface handles player input and presents the current investigation state. The C game core manages the selected case, available records, saved links, and final arguments. The NASM engine performs the low-level evidence comparisons through a shared C/assembly interface.

```mermaid
flowchart TD
    P[Player] --> UI[Win32 / GDI Interface]
    UI --> G[C Game Core]
    UI --> F[Investigator Tool Modules]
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

Solid arrows show the main application flow. Dashed arrows show optional read-only access and testing relationships.

### C and NASM Responsibilities

| Language | Component | Responsibility |
| --- | --- | --- |
| C | `src/ui/main.c` | Renders screens, handles input, collects interview statements, and controls guided navigation |
| C | `src/cases/` | Defines case metadata, typed records, dialogue, and case validation |
| C | `src/game/game.c` | Manages active case state and stored evidence links |
| C | `src/game/investigation.c` | Checks record availability, invokes assembly routines, and resolves reveal and accusation rules |
| NASM | `asm/evidence.asm` | Classifies statement–evidence relationships and checks interpretation matches |
| NASM | `asm/records.inc` | Defines assembly-side record offsets and constants shared with C |
| C | `src/game/evidence_reference.c` | Provides a reference implementation for comparison tests |
| C | `src/report/report.c` | Formats the report snapshot and handles text-file export |

The production game invokes the NASM routines for evidence evaluation. The C reference evaluator is used as a comparison implementation in tests; host-only adapters and stubs are not linked into the production game.

### C–NASM Interface

The C and assembly modules communicate through a 32-bit `cdecl` interface. The `TleClaim` and `TleEvidence` structures each occupy 32 bytes and contain eight 32-bit integer fields. The shared field definitions and offsets must remain consistent between `include/evidence.h` and `asm/records.inc`.

| Routine | Purpose |
| --- | --- |
| `tle_evaluate_link_asm` | Receives pointers to a claim and evidence record and returns their classified relationship |
| `tle_interpretation_matches_asm` | Checks whether a selected interpretation matches the computed result |
| `tle_evaluate_link_reference` | Computes the corresponding result in C for reference and parity testing |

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
│   ├── evidence.asm         # NASM evidence evaluation
│   └── records.inc          # Shared record offsets and constants
├── assets/
│   ├── portraits/          # Suspect and victim BMP portraits
│   │   ├── case001/
│   │   ├── case002/
│   │   └── case003/
│   └── evidence/           # Evidence BMP props by case and record ID
│       ├── case001/
│       ├── case002/        # Stage records, cue configuration and voucher
│       └── case003/
├── include/                 # Public C types and interfaces
├── src/
│   ├── cases/               # Case definitions, catalog, and record validation
│   ├── features/            # Investigator tool modules
│   ├── game/                # Game state, investigation, and C reference logic
│   ├── report/              # Case report formatting and export
│   └── ui/                  # Native Windows graphical interface
├── tests/                   # Automated tests and host-only adapters
├── docs/
│   ├── INTERFACES.md        # Shared contracts and case-writing guide
│   └── CASE_ANALYSIS_HANDOFF.md # Remaining case implementation guide
├── CONTRIBUTING.md          # Contribution and feature guidelines
├── Makefile                 # Build and test targets
└── README.md
```

The build process creates the `build/` directory for the application executable, assembly object, and test executables.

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

```bash
make
```

If the installed compiler uses an explicit target prefix:

```bash
make clean
make CC=i686-w64-mingw32-gcc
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
| `make check` | Production NASM classification and interpretation parity against the C reference |
| `make check-ui` | UI action and gameplay flow checks linked with real NASM; no visible game window required |
| `make check-reference` | Reference and state checks with an explicit Pending-only assembly stub |
| `make check-handoff` | Shared case interfaces and pending behavior using the assembly stub |
| `make check-baseline` | Case progression, findings, accusation, and report logic using a host-only C evaluation adapter |
| `make check-cases` | Validation of all three production case definitions |

For a clean Windows build and regression run:

```bash
make clean
make
make check
make check-reference check-handoff check-baseline
make check-ui
make check-cases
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
| Undefined `_tle_evaluate_link_asm` or related symbols | Use the supplied Makefile, `win32` NASM objects, and matching 32-bit GCC |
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

New case content must follow the shared record layouts, use stable identifiers, and define a valid evidence-unlocking reveal and accepted final argument. Optional modules should use the provided feature context rather than change the investigation state directly.

Feature work is maintained in focused branches. Changes to shared C headers, assembly record offsets, or evaluation rules should be coordinated before integration. See [CONTRIBUTING.md](CONTRIBUTING.md) for task requirements, branch conventions, and acceptance checks.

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

### Developer solution guide (spoilers)

All three endings require the correct suspect and these three distinct findings.
The opening contradiction unlocks more records but is not the final argument.

| Case | Suspect | Required findings |
|---|---|---|
| After Hours | Sam Cruz | 102 + E202 Contradicts; 103 + E203 Supports; 104 + E204 Supports |
| The Final Bow | Felix Ramos | 305 + E405 Contradicts; 303 + E403 Supports; 304 + E404 Supports |
| The Midnight Exhibit | Enzo Mercado | 502 + E607 Contradicts; 503 + E603 Supports; 504 + E604 Supports |

For The Final Bow, ask Felix about cue 41 after the opening reveal to collect
claim 305. The automatic cue disproves the manual-trigger claim; it does not
place a person at the booth. The two complete alibis and restricted-access premise
are needed for the final deduction. A voucher signature alone cannot close it.
For The Midnight Exhibit, credential ownership alone cannot replace the verified
gate review. Both other suspects need complete recordings, not partial snapshots.

The closing responses are post-solution scenes, not evidence needed to obtain a
strong verdict. Wrong or incomplete accusations withhold those scenes and keep
the investigation open. Completion markers last for the current application
session; closing the app does not save campaign progress.
