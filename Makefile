# Use V=1 to show build and test commands. Compiler errors stay visible.
V ?= 0
TLE_QUIET = $(if $(filter 1,$(V)),,@)

# Select this build configuration at make time.
ifeq ($(origin CC), default)
# Set this build variable for the following recipes.
CC = gcc
# End this Makefile conditional.
endif
# Provide this tool/flag default while allowing a command-line override.
NASM ?= nasm
# Provide this tool/flag default while allowing a command-line override.
HOST_CC ?= gcc
# Provide this tool/flag default while allowing a command-line override.
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O0 -g
# Append these flags or source files to the existing variable.
CPPFLAGS += -Iinclude -D_WIN32_WINNT=0x0601
# List shared C game, case, evaluator-reference and report sources.
CORE = src/game/investigation.c src/cases/records.c src/game/game.c src/game/evidence_reference.c src/cases/catalog.c \
       src/cases/after_hours.c src/cases/final_bow.c src/cases/midnight_exhibit.c \
       src/report/report.c
# Default this investigator-tool flag to 0 unless the command line enables it.
FEATURE_SEARCH ?= 0
# Default this investigator-tool flag to 0 unless the command line enables it.
FEATURE_NOTEBOOK ?= 0
# Default this investigator-tool flag to 0 unless the command line enables it.
FEATURE_DISPLAY ?= 0
# Default this investigator-tool flag to 0 unless the command line enables it.
FEATURE_TIMER ?= 0
# Choose the feature registry and enabled investigator-tool source files.
FEATURES = src/features/registry.c
# Select this build configuration at make time.
ifeq ($(FEATURE_SEARCH),1)
# Choose the feature registry and enabled investigator-tool source files.
FEATURES += src/features/search.c
# End this Makefile conditional.
endif
# Select this build configuration at make time.
ifeq ($(FEATURE_NOTEBOOK),1)
# Choose the feature registry and enabled investigator-tool source files.
FEATURES += src/features/notebook.c
# End this Makefile conditional.
endif
# Select this build configuration at make time.
ifeq ($(FEATURE_DISPLAY),1)
# Choose the feature registry and enabled investigator-tool source files.
FEATURES += src/features/display.c
# End this Makefile conditional.
endif
# Select this build configuration at make time.
ifeq ($(FEATURE_TIMER),1)
# Choose the feature registry and enabled investigator-tool source files.
FEATURES += src/features/timer.c
# End this Makefile conditional.
endif
# NASM objects linked into targets that compile the enabled features.
ASM_OBJS = build/evidence.obj
# Select this build configuration at make time.
ifeq ($(FEATURE_SEARCH),1)
# Append these flags or source files to the existing variable.
ASM_OBJS += build/search.obj
# End this Makefile conditional.
endif
ifeq ($(FEATURE_NOTEBOOK),1)
ASM_OBJS += build/notebook_logic.obj
endif

ifeq ($(FEATURE_TIMER),1)
ASM_OBJS += build/timer.obj
endif

ifeq ($(FEATURE_DISPLAY),1)
ASM_OBJS += build/display.obj
endif

# Pass the four feature settings into the C preprocessor for the GUI build.
GUI_FLAGS = -DTLE_FEATURE_SEARCH=$(FEATURE_SEARCH) -DTLE_FEATURE_NOTEBOOK=$(FEATURE_NOTEBOOK) \
            -DTLE_FEATURE_DISPLAY=$(FEATURE_DISPLAY) -DTLE_FEATURE_TIMER=$(FEATURE_TIMER)
# Make the selected targets depend on changes to public C headers.
HEADERS = $(wildcard include/*.h)

# These names are commands/targets, not files whose timestamps decide whether they run.
.PHONY: all check check-reference check-handoff check-cases check-baseline clean FORCE
# Target all: rebuild/run when its listed prerequisites require it.
all: build/last-entry.exe

# Target build: rebuild/run when its listed prerequisites require it.
build:
# Create the build output directory.
	mkdir -p build

# Target build/evidence.obj: rebuild/run when its listed prerequisites require it.
build/evidence.obj: asm/evidence.asm asm/records.inc | build
# Assemble the real Win32 NASM object with the shared include directory.
	$(TLE_QUIET)$(NASM) -f win32 -Iasm/ $< -o $@

# Target build/search.obj: rebuild/run when its listed prerequisites require it.
build/search.obj: asm/search.asm | build
# Assemble the real Win32 NASM object with the shared include directory.
	$(TLE_QUIET)$(NASM) -f win32 -Iasm/ $< -o $@

build/notebook_logic.obj: asm/notebook_logic.asm | build
	$(TLE_QUIET)$(NASM) -f win32 -Iasm/ $< -o $@

build/timer.obj: asm/timer.asm | build
	$(TLE_QUIET)$(NASM) -f win32 $< -o $@

build/display.obj: asm/display.asm | build
	$(TLE_QUIET)$(NASM) -f win32 $< -o $@

# Target build/last-entry.exe: rebuild/run when its listed prerequisites require it.
build/last-entry.exe: FORCE src/ui/main.c $(FEATURES) $(CORE) $(HEADERS) $(ASM_OBJS)
# Compile/link this native 32-bit Windows target with the listed sources and libraries.
	$(TLE_QUIET)$(CC) -m32 $(CPPFLAGS) $(GUI_FLAGS) $(CFLAGS) src/ui/main.c $(FEATURES) $(CORE) $(ASM_OBJS) -o $@ -mwindows -luser32 -lgdi32 -lcomdlg32

# Target build/contract_test.exe: rebuild/run when its listed prerequisites require it.
build/contract_test.exe: tests/contract_test.c $(CORE) $(HEADERS) build/evidence.obj
# Compile/link this native 32-bit Windows target with the listed sources and libraries.
	$(TLE_QUIET)$(CC) -m32 $(CPPFLAGS) $(CFLAGS) tests/contract_test.c $(CORE) build/evidence.obj -o $@

# Run on Windows in the same terminal used for the labs.
# Target check: rebuild/run when its listed prerequisites require it.
check: build/contract_test.exe build/case_flow_asm_test.exe build/search_feature_test.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo C AND NASM CONTRACT TESTS
	$(TLE_QUIET)./build/contract_test.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo THREE-CASE NASM STORY TESTS
	$(TLE_QUIET)./build/case_flow_asm_test.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo SEARCH TESTS
	$(TLE_QUIET)./build/search_feature_test.exe

# Host-only C checks. These do not compile the UI or test the NASM routine.
# Target check-reference: rebuild/run when its listed prerequisites require it.
check-reference: build/reference_test.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo C REFERENCE AND STATE TESTS
	$(TLE_QUIET)./build/reference_test.exe

# Target build/reference_test.exe: rebuild/run when its listed prerequisites require it.
build/reference_test.exe: tests/reference_test.c tests/asm_stub.c $(CORE) $(HEADERS) | build
# Build this host C check using its explicitly listed stub/adapter, not production NASM.
	$(TLE_QUIET)$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DTLE_HOST_TEST tests/reference_test.c $(CORE) tests/asm_stub.c -o $@

# Shared handoff checks run on the host; the test ASM stub returns only Pending.
# Target check-handoff: rebuild/run when its listed prerequisites require it.
check-handoff: build/handoff_test.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo CASE CONTRACT TESTS
	$(TLE_QUIET)./build/handoff_test.exe

# Target build/handoff_test.exe: rebuild/run when its listed prerequisites require it.
build/handoff_test.exe: tests/handoff_test.c tests/fixtures/sample_case.c tests/fixtures/sample_case.h tests/asm_stub.c $(CORE) $(HEADERS) | build
# Build this host C check using its explicitly listed stub/adapter, not production NASM.
	$(TLE_QUIET)$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DTLE_HOST_TEST tests/handoff_test.c tests/fixtures/sample_case.c $(CORE) tests/asm_stub.c -o $@

# Deliberately exits nonzero until all three production cases have complete data.
# Target check-cases: rebuild/run when its listed prerequisites require it.
check-cases: build/case_validation.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo CASE DATA VALIDATION
	$(TLE_QUIET)./build/case_validation.exe

# Target build/case_validation.exe: rebuild/run when its listed prerequisites require it.
build/case_validation.exe: tests/case_validation.c tests/asm_stub.c $(CORE) $(HEADERS) | build
# Build this host C check using its explicitly listed stub/adapter, not production NASM.
	$(TLE_QUIET)$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DTLE_HOST_TEST tests/case_validation.c $(CORE) tests/asm_stub.c -o $@

# Complete baseline flow using the explicitly host-only C evaluator adapter.
# Target check-baseline: rebuild/run when its listed prerequisites require it.
check-baseline: build/baseline_test.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo AFTER HOURS TESTS
	$(TLE_QUIET)./build/baseline_test.exe

# Target build/baseline_test.exe: rebuild/run when its listed prerequisites require it.
build/baseline_test.exe: tests/baseline_test.c tests/evidence_adapter.c $(CORE) $(HEADERS) | build
# Build this host C check using its explicitly listed stub/adapter, not production NASM.
	$(TLE_QUIET)$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DTLE_HOST_TEST tests/baseline_test.c $(CORE) tests/evidence_adapter.c -o $@

# Focused display/timer checks use their real Win32 controls and a test clock.
# These names are commands/targets, not files whose timestamps decide whether they run.
.PHONY: check-tools
# Target check: rebuild/run when its listed prerequisites require it.
check: check-tools
# Target check-tools: rebuild/run when its listed prerequisites require it.
check-tools: build/investigator_tools_test.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo DISPLAY AND TIMER TESTS
	$(TLE_QUIET)./build/investigator_tools_test.exe

# Target build/investigator_tools_test.exe: rebuild/run when its listed prerequisites require it.
build/investigator_tools_test.exe: tests/investigator_tools_test.c src/features/display.c src/features/timer.c $(HEADERS) build/timer.obj build/display.obj | build
# Compile/link this native 32-bit Windows target with the listed sources and libraries.
	$(TLE_QUIET)$(CC) -m32 $(CPPFLAGS) $(CFLAGS) tests/investigator_tools_test.c build/timer.obj build/display.obj -o $@ -luser32 -lgdi32

# Notebook uses real Win32 controls; confirmation/allocation outcomes are controlled.
# These names are commands/targets, not files whose timestamps decide whether they run.
.PHONY: check-notebook
# Target check: rebuild/run when its listed prerequisites require it.
check: check-notebook
# Target check-notebook: rebuild/run when its listed prerequisites require it.
check-notebook: build/notebook_feature_test.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo NOTEBOOK TESTS
	$(TLE_QUIET)./build/notebook_feature_test.exe

# Target build/notebook_feature_test.exe: rebuild/run when its listed prerequisites require it.
build/notebook_feature_test.exe: tests/notebook_feature_test.c src/features/notebook.c $(HEADERS) build/notebook_logic.obj | build
# Compile/link this native 32-bit Windows target with the listed sources and libraries.
	$(TLE_QUIET)$(CC) -m32 $(CPPFLAGS) $(CFLAGS) tests/notebook_feature_test.c build/notebook_logic.obj -o $@ -luser32 -lgdi32

# Target FORCE: rebuild/run when its listed prerequisites require it.
FORCE:

# Target clean: rebuild/run when its listed prerequisites require it.
clean:
	rm -rf build

# Run on Windows; checks the shell adapters without displaying the game.
# These names are commands/targets, not files whose timestamps decide whether they run.
.PHONY: check-ui
# Target check-ui: rebuild/run when its listed prerequisites require it.
check-ui: build/ui_flow_test.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo GAME UI TESTS
	$(TLE_QUIET)./build/ui_flow_test.exe

# Target build/ui_flow_test.exe: rebuild/run when its listed prerequisites require it.
build/ui_flow_test.exe: tests/ui_flow_test.c src/ui/main.c $(FEATURES) $(CORE) $(HEADERS) $(ASM_OBJS)
# Compile/link this native 32-bit Windows target with the listed sources and libraries.
	$(TLE_QUIET)$(CC) -m32 $(CPPFLAGS) $(GUI_FLAGS) $(CFLAGS) tests/ui_flow_test.c $(FEATURES) $(CORE) $(ASM_OBJS) -o $@ -luser32 -lgdi32 -lcomdlg32

# All production stories, reveals and verdicts through either evaluator.
# These names are commands/targets, not files whose timestamps decide whether they run.
.PHONY: check-stories
# Target check-stories: rebuild/run when its listed prerequisites require it.
check-stories: build/case_flow_test.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo THREE-CASE STORY TESTS
	$(TLE_QUIET)./build/case_flow_test.exe

# Target build/case_flow_test.exe: rebuild/run when its listed prerequisites require it.
build/case_flow_test.exe: tests/case_flow_test.c tests/evidence_adapter.c $(CORE) $(HEADERS) | build
# Build this host C check using its explicitly listed stub/adapter, not production NASM.
	$(TLE_QUIET)$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DTLE_HOST_TEST tests/case_flow_test.c $(CORE) tests/evidence_adapter.c -o $@

# Target build/case_flow_asm_test.exe: rebuild/run when its listed prerequisites require it.
build/case_flow_asm_test.exe: tests/case_flow_test.c $(CORE) $(HEADERS) build/evidence.obj
# Compile/link this native 32-bit Windows target with the listed sources and libraries.
	$(TLE_QUIET)$(CC) -m32 $(CPPFLAGS) $(CFLAGS) -DTLE_CASE_FLOW_ASM tests/case_flow_test.c $(CORE) build/evidence.obj -o $@

# Search-specific Win32 checks run directly, regardless of the GUI feature flag.
# These names are commands/targets, not files whose timestamps decide whether they run.
.PHONY: check-search
# Target check-search: rebuild/run when its listed prerequisites require it.
check-search: build/search_feature_test.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo SEARCH TESTS
	$(TLE_QUIET)./build/search_feature_test.exe

# Target build/search_feature_test.exe: rebuild/run when its listed prerequisites require it.
build/search_feature_test.exe: tests/search_feature_test.c src/features/search.c src/cases/records.c src/game/evidence_reference.c $(HEADERS) build/search.obj | build
# Compile/link this native 32-bit Windows target with the listed sources and libraries.
	$(TLE_QUIET)$(CC) -m32 $(CPPFLAGS) $(CFLAGS) tests/search_feature_test.c src/cases/records.c src/game/evidence_reference.c build/search.obj -o $@ -luser32 -lgdi32

# Both tool implementations share the game loop; neither may block the other.
# These names are commands/targets, not files whose timestamps decide whether they run.
.PHONY: check-floating-tools
# Target check: rebuild/run when its listed prerequisites require it.
check: check-floating-tools
# Target check-floating-tools: rebuild/run when its listed prerequisites require it.
check-floating-tools: build/floating_tools_test.exe
# Run this test executable; a nonzero exit makes make report failure.
	@echo FLOATING TOOL TESTS
	$(TLE_QUIET)./build/floating_tools_test.exe

# Target build/floating_tools_test.exe: rebuild/run when its listed prerequisites require it.
build/floating_tools_test.exe: tests/floating_tools_test.c src/features/search.c src/features/notebook.c src/cases/records.c src/game/evidence_reference.c $(HEADERS) build/search.obj build/notebook_logic.obj | build
# Compile/link this native 32-bit Windows target with the listed sources and libraries.
	$(TLE_QUIET)$(CC) -m32 $(CPPFLAGS) $(CFLAGS) tests/floating_tools_test.c src/features/search.c src/features/notebook.c src/cases/records.c src/game/evidence_reference.c build/search.obj build/notebook_logic.obj -o $@ -luser32 -lgdi32

# Direct tests use the production Display NASM object regardless of GUI feature flags.
.PHONY: check-display-asm
check: check-display-asm
check-display-asm: build/display_asm_test.exe
	@echo DISPLAY NASM TESTS
	$(TLE_QUIET)./build/display_asm_test.exe

build/display_abi.obj: tests/display_abi.asm | build
	$(TLE_QUIET)$(NASM) -f win32 $< -o $@

build/display_asm_test.exe: tests/display_asm_test.c include/tle_display_asm.h build/display.obj build/display_abi.obj | build
	$(TLE_QUIET)$(CC) -m32 $(CPPFLAGS) $(CFLAGS) tests/display_asm_test.c build/display.obj build/display_abi.obj -o $@
