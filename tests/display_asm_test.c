/* Direct tests of the production NASM preference rules; no Windows controls required. */
#include "tle_display_asm.h"
#include <stdio.h>

static int checks, failures;
#define CHECK(ok, label) do { \
    ++checks; \
    if (ok) printf("PASS %s\n", label); \
    else { ++failures; printf("FAIL %s\n", label); } \
} while (0)

typedef void (*DisplayAsmFunction)(void);
extern int TLE_DISPLAY_CDECL tle_display_abi_check(DisplayAsmFunction function,
                                                  const uint32_t arguments[6]);

static void check_drafts(void)
{
    TleDisplayDraft saved = {22, 1}, draft = {14, 0};
    puts("\nDISPLAY NASM / Draft isolation and validation");
    CHECK(tle_display_copy_asm(&draft, &saved) && draft.text_size == 22 && draft.high_contrast == 1,
          "opening a draft copies saved preferences");
    CHECK(tle_display_size_asm(&draft, 16) && saved.text_size == 22,
          "draft edits do not change saved preferences");
    CHECK(tle_display_defaults_asm(&draft) && draft.text_size == 18 && !draft.high_contrast &&
          saved.text_size == 22 && saved.high_contrast == 1,
          "Defaults changes only the draft");
    CHECK(tle_display_copy_asm(&draft, &saved) && draft.text_size == 22 && draft.high_contrast == 1,
          "discarded edits are absent when the draft reopens");
    CHECK(tle_display_copy_asm(&draft, &draft) && draft.text_size == 22 && draft.high_contrast == 1,
          "copying a draft to itself preserves both values");

    for (int size = 14; size <= 22; ++size) {
        draft.text_size = size;
        draft.high_contrast = 0;
        CHECK(tle_display_valid_asm(&draft), "every supported pixel size accepts normal contrast");
        draft.high_contrast = 1;
        CHECK(tle_display_valid_asm(&draft), "every supported pixel size accepts high contrast");
    }
    const int32_t bad_sizes[] = {INT32_MIN, -1, 0, 13, 23, INT32_MAX};
    for (size_t i = 0; i < sizeof(bad_sizes) / sizeof(bad_sizes[0]); ++i) {
        draft.text_size = bad_sizes[i];
        draft.high_contrast = 0;
        CHECK(!tle_display_valid_asm(&draft) && !tle_display_commit_asm(&saved, &draft) &&
              saved.text_size == 22 && saved.high_contrast == 1,
              "invalid size cannot change either saved preference");
    }
    const int32_t bad_flags[] = {INT32_MIN, -1, 2, INT32_MAX};
    for (size_t i = 0; i < sizeof(bad_flags) / sizeof(bad_flags[0]); ++i) {
        draft.text_size = 18;
        draft.high_contrast = bad_flags[i];
        CHECK(!tle_display_valid_asm(&draft) && !tle_display_commit_asm(&saved, &draft) &&
              saved.text_size == 22 && saved.high_contrast == 1,
              "contrast must be exactly zero or one before commit");
    }
    draft = (TleDisplayDraft){17, 0};
    CHECK(tle_display_commit_asm(&saved, &draft) && saved.text_size == 17 && !saved.high_contrast,
          "Apply commits valid custom size and contrast together");
    draft = (TleDisplayDraft){14, 1};
    CHECK(tle_display_commit_asm(&saved, &draft) && saved.text_size == 14 && saved.high_contrast == 1,
          "repeated Apply replaces the previously saved values");
}

static void check_controls(void)
{
    TleDisplayDraft draft = {18, 1};
    const int sizes[] = {14, 18, 22};
    puts("\nDISPLAY NASM / Presets, exact size and keyboard rules");
    for (int i = 0; i < 3; ++i) {
        CHECK(tle_display_preset_asm(&draft, i) && draft.text_size == sizes[i] && draft.high_contrast == 1 &&
              tle_display_preset_index_asm(&draft) == i,
              "size preset maps correctly and preserves contrast");
    }
    CHECK(!tle_display_preset_asm(&draft, -1) && !tle_display_preset_asm(&draft, 3) &&
          draft.text_size == 22 && draft.high_contrast == 1,
          "invalid preset indices leave the draft unchanged");
    CHECK(tle_display_size_asm(&draft, 19) && draft.high_contrast == 1 &&
          tle_display_preset_index_asm(&draft) == -1,
          "custom pixel size clears the preset selection");
    CHECK(!tle_display_size_asm(&draft, 13) && !tle_display_size_asm(&draft, 23) && draft.text_size == 19,
          "out-of-range pixel choices preserve the previous size");
    CHECK(tle_display_toggle_contrast_asm(&draft) && !draft.high_contrast && draft.text_size == 19,
          "contrast toggle preserves text size");
    CHECK(tle_display_toggle_contrast_asm(&draft) && draft.high_contrast == 1,
          "contrast can be enabled again");
    draft.high_contrast = 2;
    CHECK(!tle_display_toggle_contrast_asm(&draft) && draft.high_contrast == 2,
          "toggle rejects an invalid contrast flag without changing it");
    draft = (TleDisplayDraft){22, 1};
    CHECK(tle_display_cycle_asm(&draft, 1) && draft.text_size == 14 && draft.high_contrast == 1,
          "forward keyboard step wraps from Large to Small");
    CHECK(tle_display_cycle_asm(&draft, -1) && draft.text_size == 22,
          "backward keyboard step wraps from Small to Large");
    draft.text_size = 18;
    CHECK(tle_display_cycle_asm(&draft, 1) && draft.text_size == 19 &&
          tle_display_cycle_asm(&draft, -1) && draft.text_size == 18,
          "keyboard steps visit exact pixel sizes between presets");
    CHECK(!tle_display_cycle_asm(&draft, 0) && !tle_display_cycle_asm(&draft, 2) && draft.text_size == 18,
          "unsupported keyboard steps leave the draft unchanged");
    draft.text_size = 13;
    CHECK(!tle_display_cycle_asm(&draft, 1) && draft.text_size == 13,
          "keyboard cycling rejects an invalid starting size");
}

static void check_nulls(void)
{
    TleDisplayDraft draft = {19, 1};
    puts("\nDISPLAY NASM / Missing inputs");
    CHECK(!tle_display_copy_asm(NULL, &draft) && !tle_display_copy_asm(&draft, NULL) &&
          draft.text_size == 19 && draft.high_contrast == 1,
          "missing copy pointers cannot change preferences");
    CHECK(!tle_display_valid_asm(NULL) && !tle_display_defaults_asm(NULL),
          "validation and defaults reject a missing draft");
    CHECK(!tle_display_commit_asm(NULL, &draft) && !tle_display_commit_asm(&draft, NULL) &&
          draft.text_size == 19 && draft.high_contrast == 1,
          "missing commit pointers leave saved values unchanged");
    CHECK(!tle_display_size_asm(NULL, 18) && !tle_display_preset_asm(NULL, 1) &&
          !tle_display_cycle_asm(NULL, 1) && !tle_display_toggle_contrast_asm(NULL) &&
          tle_display_preset_index_asm(NULL) == -1,
          "control operations reject a missing draft");
}

static void check_registers(void)
{
    TleDisplayDraft saved = {18, 0}, draft = {22, 1};
    uint32_t args[6] = {(uint32_t)(uintptr_t)&draft, (uint32_t)(uintptr_t)&saved, 0, 0, 0, 0};
    puts("\nDISPLAY NASM / cdecl register preservation");
    CHECK(tle_display_abi_check((DisplayAsmFunction)tle_display_copy_asm, args),
          "copy preserves EBX, ESI, EDI and EBP");
    CHECK(tle_display_abi_check((DisplayAsmFunction)tle_display_defaults_asm, args),
          "defaults preserves EBX, ESI, EDI and EBP");
    CHECK(tle_display_abi_check((DisplayAsmFunction)tle_display_valid_asm, args),
          "validation preserves EBX, ESI, EDI and EBP");
    CHECK(tle_display_abi_check((DisplayAsmFunction)tle_display_commit_asm, args),
          "commit preserves EBX, ESI, EDI and EBP");
    args[1] = 19;
    CHECK(tle_display_abi_check((DisplayAsmFunction)tle_display_size_asm, args),
          "exact size preserves EBX, ESI, EDI and EBP");
    args[1] = 2;
    CHECK(tle_display_abi_check((DisplayAsmFunction)tle_display_preset_asm, args),
          "preset selection preserves EBX, ESI, EDI and EBP");
    CHECK(tle_display_abi_check((DisplayAsmFunction)tle_display_toggle_contrast_asm, args),
          "contrast toggle preserves EBX, ESI, EDI and EBP");
    args[1] = 1;
    CHECK(tle_display_abi_check((DisplayAsmFunction)tle_display_cycle_asm, args),
          "keyboard cycle preserves EBX, ESI, EDI and EBP");
    CHECK(tle_display_abi_check((DisplayAsmFunction)tle_display_preset_index_asm, args),
          "preset lookup preserves EBX, ESI, EDI and EBP");
}

int main(void)
{
    _Static_assert(sizeof(void *) == 4, "Display NASM tests require a 32-bit build");
    check_drafts();
    check_controls();
    check_nulls();
    check_registers();
    printf("%d failure(s) in %d direct NASM display checks.\n", failures, checks);
    return failures ? 1 : 0;
}
