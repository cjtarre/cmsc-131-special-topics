ifeq ($(origin CC), default)
CC = gcc
endif
NASM ?= nasm
HOST_CC ?= gcc
CFLAGS ?= -std=c11 -Wall -Wextra -Werror -O0 -g
CPPFLAGS += -Iinclude
CORE = src/game/game.c src/game/evidence_reference.c src/cases/catalog.c \
       src/cases/after_hours.c src/cases/final_bow.c src/cases/midnight_exhibit.c \
       src/report/report.c
HEADERS = $(wildcard include/*.h)

.PHONY: all check check-reference clean
all: build/last-entry.exe

build:
	mkdir -p build

build/evidence.obj: asm/evidence.asm asm/records.inc | build
	$(NASM) -f win32 -Iasm/ $< -o $@

build/last-entry.exe: src/ui/main.c $(CORE) $(HEADERS) build/evidence.obj
	$(CC) -m32 $(CPPFLAGS) $(CFLAGS) src/ui/main.c $(CORE) build/evidence.obj -o $@ -mwindows -luser32 -lgdi32 -lcomdlg32

build/contract_test.exe: tests/contract_test.c $(CORE) $(HEADERS) build/evidence.obj
	$(CC) -m32 $(CPPFLAGS) $(CFLAGS) tests/contract_test.c $(CORE) build/evidence.obj -o $@

# Run on Windows in the same terminal used for the labs.
check: build/contract_test.exe
	./build/contract_test.exe

# Host-only C checks. These do not compile the UI or test the NASM routine.
check-reference: build/reference_test.exe
	./build/reference_test.exe

build/reference_test.exe: tests/reference_test.c $(CORE) $(HEADERS) | build
	$(HOST_CC) $(CPPFLAGS) $(CFLAGS) tests/reference_test.c $(CORE) -o $@

clean:
	rm -rf build
