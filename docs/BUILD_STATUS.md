# Starter verification

Verified on November 24, 2026.

- The C reference and investigation-state test program passed all 30 checks on Linux GCC.
- The same tests passed with AddressSanitizer and UndefinedBehaviorSanitizer. Leak detection was disabled because the container cannot run LeakSanitizer under its tracing environment. The core uses fixed storage and performs no heap allocation.
- NASM 2.16.01 assembled the Win32 object.
- MinGW GCC 12.2 (i686 Windows target) compiled and linked the GUI and Windows bridge test with -Wall -Wextra -Werror.
- Binary inspection confirms an i386 Windows GUI executable and the expected system DLL imports.
- The Windows GUI and Windows bridge test were not executed here. The environment has no Windows runtime. Run make check and launch the GUI on the group lab setup.

The NASM evidence rules, interpretation check, complete GUI flow, case records,
reveal logic, accusation evaluation and report export remain implementation tasks.
A successful starter bridge smoke check means the stub linked. It does not verify
completed evidence logic. The C reference rule set is a proposed foundation for
the team to confirm against the final stories.
