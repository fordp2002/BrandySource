/*
 * assert.h - a check that the program makes of itself
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 23 December 2026.
 * Licence: GPL-3.0
 */

/* Without an include guard, as the C standard wants: NDEBUG may be defined for a second inclusion */
#undef assert
#ifdef NDEBUG
#define assert(expression) ((void)0)
#else
#define assert(expression) ((expression) ? (void)0 : copro_assert_failed(#expression, __FILE__, __LINE__))
#endif

void copro_assert_failed(const char *expression, const char *file, int line) __attribute__((noreturn));
