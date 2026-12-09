ifeq ($(origin CC), default)
CC = gcc
endif
NASM ?= nasm
HOST_CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O0 -g
CPPFLAGS += -Iinclude -D_WIN32_WINNT=0x0601
CORE = src/game/investigation.c src/cases/records.c src/game/game.c src/game/evidence_reference.c src/cases/catalog.c \
       src/cases/after_hours.c src/cases/final_bow.c src/cases/midnight_exhibit.c \
       src/report/report.c
FEATURE_SEARCH ?= 0
FEATURE_NOTEBOOK ?= 0
FEATURE_DISPLAY ?= 0
FEATURE_TIMER ?= 0
FEATURES = src/features/registry.c
ifeq ($(FEATURE_SEARCH),1)
FEATURES += src/features/search.c
endif
ifeq ($(FEATURE_NOTEBOOK),1)
FEATURES += src/features/notebook.c
endif
ifeq ($(FEATURE_DISPLAY),1)
FEATURES += src/features/display.c
endif
ifeq ($(FEATURE_TIMER),1)
FEATURES += src/features/timer.c
endif
GUI_FLAGS = -DTLE_FEATURE_SEARCH=$(FEATURE_SEARCH) -DTLE_FEATURE_NOTEBOOK=$(FEATURE_NOTEBOOK) \
            -DTLE_FEATURE_DISPLAY=$(FEATURE_DISPLAY) -DTLE_FEATURE_TIMER=$(FEATURE_TIMER)
HEADERS = $(wildcard include/*.h)

.PHONY: all check check-reference check-handoff check-cases check-baseline clean FORCE
all: build/last-entry.exe

build:
	mkdir -p build

build/evidence.obj: asm/evidence.asm asm/records.inc | build
	$(NASM) -f win32 -Iasm/ $< -o $@

build/last-entry.exe: FORCE src/ui/main.c $(FEATURES) $(CORE) $(HEADERS) build/evidence.obj
	$(CC) -m32 $(CPPFLAGS) $(GUI_FLAGS) $(CFLAGS) src/ui/main.c $(FEATURES) $(CORE) build/evidence.obj -o $@ -mwindows -luser32 -lgdi32 -lcomdlg32

build/contract_test.exe: tests/contract_test.c $(CORE) $(HEADERS) build/evidence.obj
	$(CC) -m32 $(CPPFLAGS) $(CFLAGS) tests/contract_test.c $(CORE) build/evidence.obj -o $@

# Run on Windows in the same terminal used for the labs.
check: build/contract_test.exe build/case_flow_asm_test.exe build/search_feature_test.exe
	./build/contract_test.exe
	./build/case_flow_asm_test.exe
	./build/search_feature_test.exe

# Host-only C checks. These do not compile the UI or test the NASM routine.
check-reference: build/reference_test.exe
	./build/reference_test.exe

build/reference_test.exe: tests/reference_test.c tests/asm_stub.c $(CORE) $(HEADERS) | build
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DTLE_HOST_TEST tests/reference_test.c $(CORE) tests/asm_stub.c -o $@

# Shared handoff checks run on the host; the test ASM stub returns only Pending.
check-handoff: build/handoff_test.exe
	./build/handoff_test.exe

build/handoff_test.exe: tests/handoff_test.c tests/fixtures/sample_case.c tests/fixtures/sample_case.h tests/asm_stub.c $(CORE) $(HEADERS) | build
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DTLE_HOST_TEST tests/handoff_test.c tests/fixtures/sample_case.c $(CORE) tests/asm_stub.c -o $@

# Deliberately exits nonzero until all three production cases have complete data.
check-cases: build/case_validation.exe
	./build/case_validation.exe

build/case_validation.exe: tests/case_validation.c tests/asm_stub.c $(CORE) $(HEADERS) | build
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DTLE_HOST_TEST tests/case_validation.c $(CORE) tests/asm_stub.c -o $@

# Complete baseline flow using the explicitly host-only C evaluator adapter.
check-baseline: build/baseline_test.exe
	./build/baseline_test.exe

build/baseline_test.exe: tests/baseline_test.c tests/evidence_adapter.c $(CORE) $(HEADERS) | build
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DTLE_HOST_TEST tests/baseline_test.c $(CORE) tests/evidence_adapter.c -o $@

# Focused display/timer checks use their real Win32 controls and a test clock.
.PHONY: check-tools
check: check-tools
check-tools: build/investigator_tools_test.exe
	./build/investigator_tools_test.exe

build/investigator_tools_test.exe: tests/investigator_tools_test.c src/features/display.c src/features/timer.c $(HEADERS) | build
	$(CC) -m32 $(CPPFLAGS) $(CFLAGS) tests/investigator_tools_test.c -o $@ -luser32 -lgdi32

FORCE:

clean:
	rm -rf build

# Run on Windows; checks the shell adapters without displaying the game.
.PHONY: check-ui
check-ui: build/ui_flow_test.exe
	./build/ui_flow_test.exe

build/ui_flow_test.exe: tests/ui_flow_test.c src/ui/main.c $(FEATURES) $(CORE) $(HEADERS) build/evidence.obj
	$(CC) -m32 $(CPPFLAGS) $(GUI_FLAGS) $(CFLAGS) tests/ui_flow_test.c $(FEATURES) $(CORE) build/evidence.obj -o $@ -luser32 -lgdi32 -lcomdlg32

# All production stories, reveals and verdicts through either evaluator.
.PHONY: check-stories
check-stories: build/case_flow_test.exe
	./build/case_flow_test.exe

build/case_flow_test.exe: tests/case_flow_test.c tests/evidence_adapter.c $(CORE) $(HEADERS) | build
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) -DTLE_HOST_TEST tests/case_flow_test.c $(CORE) tests/evidence_adapter.c -o $@

build/case_flow_asm_test.exe: tests/case_flow_test.c $(CORE) $(HEADERS) build/evidence.obj
	$(CC) -m32 $(CPPFLAGS) $(CFLAGS) -DTLE_CASE_FLOW_ASM tests/case_flow_test.c $(CORE) build/evidence.obj -o $@

# Search-specific Win32 checks run directly, regardless of the GUI feature flag.
.PHONY: check-search
check-search: build/search_feature_test.exe
	./build/search_feature_test.exe

build/search_feature_test.exe: tests/search_feature_test.c src/features/search.c src/cases/records.c src/game/evidence_reference.c $(HEADERS) | build
	$(CC) -m32 $(CPPFLAGS) $(CFLAGS) tests/search_feature_test.c src/cases/records.c src/game/evidence_reference.c -o $@ -luser32 -lgdi32
