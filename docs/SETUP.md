# Setup

## First local build

Extract this archive to a new folder named `last-entry-starter`. Open that folder
in the same Git Bash/MSYS2 terminal you use to build CMSC 131 lab programs.
Commands below assume GNU Make and a POSIX shell.

```bash
gcc --version
gcc -dumpmachine
nasm -v
make --version
make
make check
./build/last-entry.exe
```

The compiler target must be a **32-bit Windows** target such as
`i686-w64-mingw32`. NASM uses `-f win32`. The C compiler also needs the Windows
headers and libraries. Keep using the working lab toolchain if you already have
it. If your compiler says `x86_64-w64-mingw32`, select an installed 32-bit compiler
explicitly rather than assuming `-m32` supplies missing libraries.

For an installed cross compiler named `i686-w64-mingw32-gcc`:

```bash
make CC=i686-w64-mingw32-gcc
make CC=i686-w64-mingw32-gcc check
```

If your compiler lives outside PATH, pass its path with forward slashes in CC.
If Make is named `mingw32-make`, use that command instead of `make`, with Git
Bash/MSYS2 tools available on PATH. Run `make clean` before switching compilers.

## What you should see

A dark starter window opens. Begin Investigation opens an assignment placeholder,
then Open Case Archive displays three case buttons. Opening any case displays its
focus and pending content. Check C/NASM Bridge should say Pending implementation.
Report Module Status should also say the feature is pending.

`make check` runs a Windows console program. It confirms the current stub links
and returns -1. It deliberately identifies the engine as unfinished.

`make check-reference` runs C-only reference and state tests using HOST_CC.
It does not test Windows controls or assembly. The same target can run on Linux.

## GitHub repository setup

Suggested name: `cmsc-131-special-topics`. Create an empty private repository on
GitHub under the intended owner. Leave the README, license, and gitignore options
unchecked because the starter includes its own files. Add your teammates as
collaborators using their verified usernames. They can claim tasks in the shared
doc while invitations are being accepted.

Inside the extracted starter folder, run the following after creating the repo.
The URL shown is for Christie owning the suggested repository name. Substitute
the actual URL if your group chooses a different owner/name.

```bash
git init -b main
git add .
git commit -m "chore: scaffold C and NASM project"
git remote add origin https://github.com/cjtarre/cmsc-131-special-topics.git
git push -u origin main
```

If you already have a repository, copy the starter into a clean checkout and
inspect `git status` before adding files. Do not initialize a nested repository.

## Each teammate

```bash
git clone https://github.com/cjtarre/cmsc-131-special-topics.git
cd cmsc-131-special-topics
make
make check
git switch -c feat/your-task
```

Use the actual repository URL and one of the task branches in TEAM_TASKS.md.

## Common build problems

| Message | Action |
|---|---|
| `windows.h` missing | Select your 32-bit MinGW Windows compiler. |
| Cannot find 32-bit startup files/libraries | Check `gcc -dumpmachine` and use a complete 32-bit toolchain. |
| `nasm` or `make` not found | Add the installed tool's bin directory to PATH and reopen the terminal. |
| Undefined `_tle_evaluate_link_asm` | Build the NASM file as win32 and use the supplied Makefile/link symbol. |
| Program says Pending implementation | Expected from this starter; claim the corresponding task. |

## Verification for this archive

The archive's BUILD_STATUS.md records the checks performed before delivery.
The first person with the Windows lab environment should confirm the GUI opens
and the bridge check runs there, then record their result in the tracker.
