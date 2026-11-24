# The Last Entry

A CMSC 131 desktop murder mystery in C and 32-bit x86 assembly.

## Start here

1. Read [SETUP.md](docs/SETUP.md) and build the starter on your computer.
2. Claim an area in the shared copy of [TEAM_TASKS.md](docs/TEAM_TASKS.md).
3. Read [INTERFACES.md](docs/INTERFACES.md) before changing shared records or function signatures.
4. Use the agreed Figma layout and complete one vertical slice of After Hours first.

```bash
make
make check
./build/last-entry.exe
```

Use the 32-bit Windows toolchain from the labs, in a terminal with GNU Make and
NASM on PATH. `gcc -dumpmachine` should identify an i686/i386 Windows target.
A MINGW64 prompt alone does not establish which compiler is being used.

## Starter status

| Area | Included now | Still to implement |
|---|---|---|
| Desktop | Menu, assignment placeholder, archive, three case slots, bridge check | Figma layouts, clue controls, interviews, final argument, report display |
| C/NASM | Fixed record layout and callable NASM stub | Evidence rules in assembly and full ABI/parity tests |
| Investigation | Case reset and evidence-link add/revise/remove | Record lookup, reveal conditions, final argument evaluation |
| Cases | Three catalog entries and case-writing templates | Full stories, records, solutions, and reveal requirements |
| Reports | Explicit pending-export entry point | Evaluated report, native save dialog, text export |
| Checks | C reference/state tests and Windows bridge smoke check | Full game, UI, export, and playtests |

The reference checker provides a concrete starting rule set. The assembly routine
returns `Pending implementation`. A successful starter bridge check confirms
linking; it does not mean the game's evidence engine is complete.

## Main files

| Path | Purpose |
|---|---|
| `src/ui/main.c` | Win32 desktop entry point and screen rendering |
| `src/game/` | Investigation state and C reference checker |
| `asm/evidence.asm` | NASM implementation entry point |
| `include/` and `asm/records.inc` | Shared public contracts |
| `src/cases/` | Separate case source files and catalog |
| `src/report/report.c` | Report/export entry point |
| `tests/` | Starter reference and bridge checks |
| `docs/cases/` | Case design templates |

## Collaboration

Create a feature branch from the current `main`, keep commits focused, and open a
pull request with the changed behavior and checks you ran. Example branches are
`feat/evidence-engine`, `feat/investigation-flow`, `feat/case-after-hours`,
`feat/report-export`, and `feat/desktop-ui`. Check with affected contributors
before changing shared headers. Edit the original task-claim message/table to
resolve overlaps before doing the same work.

## Project references

- Approved proposal and group discussion determine the final scope.
- [Figma reference](https://www.figma.com/design/Qi7iIimTMbH7ZgS9GBI5Cl/TLE-Prototype)
- [NASM 32-bit C interface](https://www.nasm.us/doc/nasm11.html)
- [Win32 desktop guide](https://learn.microsoft.com/en-us/windows/win32/learnwin32/your-first-windows-program)
