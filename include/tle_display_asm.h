#ifndef TLE_DISPLAY_ASM_H
#define TLE_DISPLAY_ASM_H

#include <stddef.h>
#include <stdint.h>

/* Shared draft layout: two signed 32-bit values, also used by the C UI. */
typedef struct {
    int32_t text_size;
    int32_t high_contrast;
} TleDisplayDraft;

_Static_assert(sizeof(TleDisplayDraft) == 8, "Display draft size changed");
_Static_assert(offsetof(TleDisplayDraft, high_contrast) == 4, "Display contrast offset changed");

#if defined(__GNUC__) && defined(__i386__)
#define TLE_DISPLAY_CDECL __attribute__((cdecl))
#else
#define TLE_DISPLAY_CDECL
#endif

/* Mutations return 1 on success, or 0 without changing the destination. */
int TLE_DISPLAY_CDECL tle_display_copy_asm(TleDisplayDraft *destination, const TleDisplayDraft *source);
int TLE_DISPLAY_CDECL tle_display_defaults_asm(TleDisplayDraft *draft);
int TLE_DISPLAY_CDECL tle_display_valid_asm(const TleDisplayDraft *draft);
int TLE_DISPLAY_CDECL tle_display_commit_asm(TleDisplayDraft *saved, const TleDisplayDraft *draft);
int TLE_DISPLAY_CDECL tle_display_size_asm(TleDisplayDraft *draft, int32_t size);
/* Preset indices: 0 = Small (14), 1 = Default (18), 2 = Large (22). */
int TLE_DISPLAY_CDECL tle_display_preset_asm(TleDisplayDraft *draft, int32_t preset);
int TLE_DISPLAY_CDECL tle_display_toggle_contrast_asm(TleDisplayDraft *draft);
/* Step must be -1 or +1; wrap within the supported 14-22 range. */
int TLE_DISPLAY_CDECL tle_display_cycle_asm(TleDisplayDraft *draft, int32_t step);
/* Return the matching preset index, or -1 for a custom size or null draft. */
int TLE_DISPLAY_CDECL tle_display_preset_index_asm(const TleDisplayDraft *draft);

#endif
