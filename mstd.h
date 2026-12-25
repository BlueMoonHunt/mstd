#if !defined(MSTD_H)
#define MSTD_H

/* Compiler */
#if defined(__clang__)

#define COMPILER_CLANG 1
#define COMPILER_MSVC 0
#define COMPILER_GCC 0

#elif defined(_MSC_VER)

#define COMPILER_CLANG 0
#define COMPILER_MSVC 1
#define COMPILER_GCC 0

#elif defined(__GNUC__)

#define COMPILER_CLANG 0
#define COMPILER_MSVC 0
#define COMPILER_GCC 1

#else

#define COMPILER_CLANG 0
#define COMPILER_MSVC 0
#define COMPILER_GCC 0
#error "Unknown compiler!"

#endif

/* OS */
#if defined(_WIN32)
#define OS_WINDOWS 1
#else
#define OS_WINDOWS 0
#endif

#if defined(__linux__)
#define OS_LINUX 1
#else
#define OS_LINUX 0
#endif

#if defined(__ANDROID__)
#define OS_ANDROID 1
#else
#define OS_ANDROID 0
#endif

#if defined(__APPLE__) && defined(__MACH__)
#define OS_MAC 1
#else
#define OS_MAC 0
#endif

#if defined(__APPLE_CC__)
#define OS_MACINTOSH 1
#else
#define OS_MACINTOSH 0
#endif

/* Architecture */
#if defined(__amd64__) || defined(__amd64) || defined(__x86_64__) || defined(__x86_64)
#define ARCH_X64 1
#else
#define ARCH_X64 0
#endif

#if defined(__aarch64__) || defined(_M_ARM64)
#define ARCH_ARM64 1
#else
#define ARCH_ARM64 0
#endif

#if defined(_M_IX86) || defined(i386) || defined(__i386) || defined(__i386__)
#define ARCH_X86 1
#else
#define ARCH_X86 0
#endif

#if defined(__arm__) || defined(_M_ARM)
#define ARCH_ARM 1
#else
#define ARCH_ARM 0
#endif

/* Language */
#if defined(__cplusplus)
#define LANG_CPP 1
#define LANG_C 0
#else
#define LANG_CPP 0
#define LANG_C 1
#endif

/* -bmh: Keywords */

#define global static

#if COMPILER_CLANG || COMPILER_GCC
#define internal static __attribute__((unused))
#elif COMPILER_MSVC
#define internal __pragma(warning(suppress : 4505)) static
#else
#define internal static
#endif

#if OS_WINDOWS
#define export extern __declspec(dllexport)
#else
#define export extern
#endif

#if COMPILER_MSVC
#pragma section(".ro", read)
#define read_only __declspec(allocate(".ro")) const
#elif COMPILER_GCC || COMPILER_CLANG
#define read_only __attribute__((section(".rodata"))) const
#else
#define read_only const
#endif

#if COMPILER_MSVC
#define thread_var __declspec(thread)
#elif COMPILER_CLANG || COMPILER_GCC
#define thread_var __thread
#else
#define thread_var
#endif

#if COMPILER_MSVC
#define force_inline __forceinline
#elif COMPILER_CLANG || COMPILER_GCC
#define force_inline __attribute__((always_inline))
#else
#define force_inline
#endif

#if COMPILER_MSVC
#define no_inline __declspec(noinline)
#elif COMPILER_CLANG || COMPILER_GCC
#define no_inline __attribute__((noinline))
#else
#define no_inline
#endif

#if COMPILER_MSVC
#define unreachable __assume(0)
#elif COMPILER_CLANG || COMPILER_GCC
#define unreachable __builtin_unreachable()
#else
#define unreachable
#endif

/* -bmh: compiler behaviour changes */
#if COMPILER_MSVC
#define _CRT_SECURE_NO_WARNINGS
#elif COMPILER_CLANG
#pragma clang diagnostic error "-Wshift-count-overflow"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Winitializer-overrides"
#elif COMPILER_GCC
#pragma GCC diagnostic ignored "-Woverride-init"
#endif

/* -bmh: os includes */
#if OS_WINDOWS
#include <Windows.h>
#include <shellapi.h>

#pragma comment(lib, "user32")
#pragma comment(lib, "shell32")
#else
#error "TODO"
#endif

/* -bmh: symbol related macros */
#define concat_impl(a, b) a ## b
#define concat(a, b) concat_impl(a, b)

/* -bmh: bit macros */

#define BIT(x) (1ULL << (x))
#define bit(x) BIT(x)
#define bit_shl(val,shift) ((U64)(val) << (shift))
#define bit_shr(val,shift) ((U64)(val) >> (shift))
#define KB(n) (((U64)(n)) << 10)
#define MB(n) (((U64)(n)) << 20)
#define GB(n) (((U64)(n)) << 30)
#define TB(n) (((U64)(n)) << 40)

#define mask(n) (((U64)1 << (n)) - 1)
#define mask_range(high, low) (mask((high) - (low) + 1) << (low))

#define bit_unset(val, index) ((val) &= ~bit(index))
#define bit_set(val, index) ((val) |= bit(index))
#define bit_toggle(val, index) ((val) ^= bit(index))
#define bit_is_set(val, index) (((val) >> (index)) & 1ULL)

/* -bmh: math */
#define clamp_top(val, high) (((val) < (high)) ? (val) : (high))
#define clamp_bottom(val, low) (((val) > (low)) ? (val) : (low))
#define clamp(val, low, high) (clamp_bottom(low, clamp_top(val, high)))

#define num_is_pow2(x) ((x) != 0 && (((x) & ((x) - 1)) == 0))
#define num_is_pow2_or_zero(x) (((x) & ((x) - 1)) == 0)

#define align_up_pow2(x, p) (((x) + ((p) - 1)) & ~((p) - 1))
#define align_down_pow2(x, p) ((x) & ~((p) - 1))

/* -bmh: misc macros */

#define swap(T, a, b)  \
    do {               \
        T temp_ab = a; \
        a = b;         \
        b = temp_ab;   \
    } while (0)

/* -bmh: loop macros */
#define for_each_index(i, n) for (i = 0; i < n; i++)

/* -bmh: Base Int Types */

#if __STDC_VERSION__ >= 199901L
#include <stdint.h>
typedef int8_t I8;
typedef int16_t I16;
typedef int32_t I32;
typedef int64_t I64;
typedef uint8_t U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef uint64_t U64;
#elif defined(_MSC_BUILD)
typedef signed char I8;
typedef signed short I16;
typedef signed long I32;
typedef signed _int64 I64;
typedef unsigned char U8;
typedef unsigned short U16;
typedef unsigned long U32;
typedef unsigned _int64 U64;
#else
typedef signed char I8;
typedef signed short I16;
typedef signed long I32;
typedef signed long long I64;
typedef unsigned char U8;
typedef unsigned short U16;
typedef unsigned long U32;
typedef unsigned long long U64;
#endif

#if COMPILER_GCC || COMPILER_CLANG
#define I8_MIN ((-__INT8_MAX__) - 1)
#define I8_MAX __INT8_MAX__
#define U8_MAX (__INT8_MAX__ * 2U + 1U)

#define I16_MIN ((-__INT16_MAX__) - 1)
#define I16_MAX __INT16_MAX__
#define U16_MAX (__INT16_MAX__ * 2U + 1U)

#define I32_MIN ((-__INT32_MAX__) - 1)
#define I32_MAX __INT32_MAX__
#define U32_MAX (__INT32_MAX__ * 2U + 1U)

#define I64_MIN ((-__INT64_MAX__) - 1LL)
#define I64_MAX __INT64_MAX__
#define U64_MAX (__INT64_MAX__ * 2ULL + 1ULL)

#define F32_MIN __FLT_MIN__
#define F32_MAX __FLT_MAX__

#define F64_MIN __DBL_MIN__
#define F64_MAX __DBL_MAX__

#else
#define I8_MIN ((I8)(-127 - 1))
#define I8_MAX ((I8)127)
#define U8_MAX ((U8)255U)

#define I16_MIN ((I16)(-32767 - 1))
#define I16_MAX ((I16)32767)
#define U16_MAX ((U16)65535U)

#define I32_MIN (-2147483647 - 1)
#define I32_MAX 2147483647
#define U32_MAX 4294967295U

#define I64_MIN (-9223372036854775807LL - 1LL)
#define I64_MAX 9223372036854775807LL
#define U64_MAX 18446744073709551615ULL

#define F32_MAX (*(const float *)(const unsigned int[]){0x7F7FFFFF})
#define F32_MIN (*(const float *)(const unsigned int[]){0x00800000})

#define F64_MAX (*(const double *)(const unsigned long long[]){0x7FEFFFFFFFFFFFFFULL})
#define F64_MIN (*(const double *)(const unsigned long long[]){0x0010000000000000ULL})
#endif

#if COMPILER_MSVC

internal I8 u32_count_zerol(U32 x);
internal I8 u64_count_zerol(U64 x);
internal I8 u32_count_zeror(U32 x);
internal I8 u64_count_zeror(U64 x);

internal I8 u32_msb(U32 x);
internal I8 u64_msb(U64 x);
internal I8 u32_lsp(U32 x);
internal I8 u64_lsp(U64 x);

#define u32_count_set_bits __popcnt
#define u64_count_set_bits __popcnt64

#elif COMPILER_CLANG || COMPILER_GCC

#define u32_msb(x) ((x) == 0 ? -1 : 31 - __builtin_clz(x))
#define u64_msb(x) ((x) == 0 ? -1 : 63 - __builtin_clzll(x))

#define u32_lsp(x) ((x) == 0 ? -1 : __builtin_ctz(x))
#define u64_lsp(x) ((x) == 0 ? -1 : __builtin_ctzll(x))

#define u32_count_set_bits __builtin_popcount
#define u64_count_set_bits __builtin_popcountll

#define u32_count_zerol __builtin_clz
#define u64_count_zerol __builtin_clzll
#define u32_count_zeror __builtin_ctz
#define u64_count_zeror __builtin_ctzll

#endif

/* -bmh: Float Types */

typedef float F32;
typedef double F64;

/* -bmh: Atomic Ops */

#if COMPILER_MSVC
    #if OS_WINDOWS
        #pragma intrinsic(_InterlockedExchangeAdd)
        #pragma intrinsic(_InterlockedExchangeAdd64)
        #pragma intrinsic(_InterlockedCompareExchange)
        #pragma intrinsic(_InterlockedCompareExchange64)
        #pragma intrinsic(_InterlockedExchange)
        #pragma intrinsic(_InterlockedExchange64)
        #pragma intrinsic(_ReadWriteBarrier)
    #endif
#endif

internal void atomic_barrier(void);

internal U32 u32_atomic_load(const volatile U32* src, U32 is_relaxed);
internal void u32_atomic_store(volatile U32* dst, U32 val, U32 is_relaxed);
internal U32 u32_atomic_add_fetch(volatile U32* dst, U32 value);
internal U32 u32_atomic_subtract_fetch(volatile U32* dst, U32 value);
internal U32 u32_atomic_fetch_add(volatile U32* dst, U32 value);
internal U32 u32_atomic_fetch_subtract(volatile U32* dst, U32 value);
internal U32 u32_atomic_fetch_and(volatile U32* dst, U32 value);
internal U32 u32_atomic_fetch_or(volatile U32* dst, U32 value);
internal U32 u32_atomic_fetch_xor(volatile U32* dst, U32 value);
internal U32 u32_atomic_compare_and_swap(volatile U32* dst, U32* expected, U32 desired);
internal U32 u32_atomic_compare_and_swap_weak(volatile U32* dst, U32* expected, U32 desired);
internal U32 u32_atomic_exchange(volatile U32* dst, U32 desired);

internal U64 u64_atomic_load(const volatile U64* src);
internal void u64_atomic_store(volatile U64* dst, U64 val);
internal U64 u64_atomic_add_fetch(volatile U64* dst, U64 value);
internal U64 u64_atomic_subtract_fetch(volatile U64* dst, U64 value);
internal U64 u64_atomic_fetch_add(volatile U64* dst, U64 value);
internal U64 u64_atomic_fetch_subtract(volatile U64* dst, U64 value);
internal U64 u64_atomic_fetch_and(volatile U64* dst, U64 value);
internal U64 u64_atomic_fetch_or(volatile U64* dst, U64 value);
internal U64 u64_atomic_fetch_xor(volatile U64* dst, U64 value);
internal U32 u64_atomic_compare_and_swap(volatile U64* dst, U64* expected, U64 desired);
internal U32 u64_atomic_compare_and_swap_weak(volatile U64* dst, U64* expected, U64 desired);
internal U64 u64_atomic_exchange(volatile U64* dst, U64 desired);

internal void* ptr_atomic_load(void* volatile* src);
internal void ptr_atomic_store(void* volatile* dst, void* val);
internal void* ptr_atomic_exchange(void* volatile* dst, void* desired);
internal void* ptr_atomic_compare_and_swap(void* volatile* dst, void* expected, void* desired);
internal void* ptr_atomic_compare_and_swap_weak(void* volatile* dst, void* expected, void* desired);

/* -bmh: Linked list */
#define sll_push_front_ht_n(head, tail, node, next) ((node)->next = (head), ((head) == 0 ? (tail) = (node) : 0), (head) = (node))
#define sll_push_back_ht_n(head, tail, node, next) ((node)->next = 0, ((head) == 0 ? ((head) = (node)) : ((tail)->next = (node))), (tail) = (node))
#define sll_pop_front_ht_n(head, tail, next) ((head) == (tail) ? ((head) = (tail) = 0) : ((head) = (head)->next))
#define sll_stack_push_n(head, node, next) ((node)->next = (head), (head) = (node))
#define sll_stack_pop_n(head, next) ((head) = (head)->next)

#define dll_push_back_np(head, tail, node, next, prev) ((head) == 0 ? ((head) = (tail) = (node), (node)->next = (node)->prev = 0) : ((node)->prev = (tail), (tail)->next = (node), (tail) = (node), (node)->next = 0))
#define dll_push_front_np(head, tail, node, next, prev) dll_push_back_np(tail, head, node, prev, next)
#define dll_remove_np(head, tail, node, next, prev) ((head) == (node) ? ((head) == (tail) ? ((head) = (tail) = 0) : ((head) = (head)->next, (head)->prev = 0)) : ((tail) == (node) ? ((tail) = (tail)->prev, (tail)->next = 0) : ((node)->next->prev = (node)->prev, (node)->prev->next = (node)->next)))

#define sll_push_front(head, tail, node) sll_push_front_ht_n(head, tail, node, next)
#define sll_push_back(head, tail, node) sll_push_back_ht_n(head, tail, node, next)
#define sll_pop_front(head, tail) sll_pop_front_ht_n(head, tail, next)

#define sll_stack_push(head, node) sll_stack_push_n(head, node, next)
#define sll_stack_pop(head) sll_stack_pop_n(head, next)
#define sll_stack_push_ht(head, tail, node) sll_push_front_ht_n(head, tail, node, next)
#define sll_stack_pop_ht(head, tail) sll_pop_front_ht_n(head, tail, next)

#define sll_queue_push_ht_n(head, tail, node, next) sll_push_back_ht_n(head, tail, node, next)
#define sll_queue_pop_ht_n(head, tail, next) sll_pop_front_ht_n(head, tail, next)
#define sll_queue_push(head, tail, node) sll_push_back(head, tail, node)
#define sll_queue_pop(head, tail) sll_pop_front(head, tail)

#define dll_push_back(head, tail, node)  dll_push_back_np(head, tail, node, next, prev)
#define dll_push_front(head, tail, node) dll_push_front_np(head, tail, node, next, prev)
#define dll_remove(head, tail, node)     dll_remove_np(head, tail, node, next, prev)

/* -bmh: stdc includes */
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

/* -bmh: ANSI codes */
#define ANSI_SCREEN_CLEAR               "\033[2J\033[H"                                 /* Clear visible screen & move cursor to (1,1) */
#define ANSI_SCREEN_CLEAR_ONLY          "\033[2J"                                       /* Clear visible screen (cursor stays put) */
#define ANSI_SCREEN_CLEAR_ALL           "\033[3J\033[2J\033[H"                          /* Clear screen + scrollback history + home */
#define ANSI_SCREEN_CLEAR_BELOW         "\033[0J"                                       /* Clear from cursor to bottom of screen */
#define ANSI_SCREEN_CLEAR_ABOVE         "\033[1J"                                       /* Clear from cursor to top of screen */
#define ANSI_SCREEN_ALT_ON              "\033[?1049h"                                   /* Switch to clean secondary screen */
#define ANSI_SCREEN_ALT_OFF             "\033[?1049l"                                   /* Restore original terminal screen */
#define ANSI_SCREEN_RESET_HARD          "\033c"                                         /* Full terminal reset (clears everything & state) */
#define ANSI_SCREEN_RESET_SOFT          "\033[!p"                                       /* Reset terminal modes without clearing text */

#define ANSI_CURSOR_HIDE                "\033[?25l"                                     /* Hide cursor */
#define ANSI_CURSOR_SHOW                "\033[?25h"                                     /* Show cursor */
#define ANSI_CURSOR_HOME                "\033[H"                                        /* Move cursor to top-left (1,1) */
#define ANSI_CURSOR_SAVE                "\033[s"                                        /* Save current cursor position (SCO) */
#define ANSI_CURSOR_RESTORE             "\033[u"                                        /* Restore saved cursor position (SCO) */
#define ANSI_CURSOR_DEC_SAVE            "\0337"                                         /* Save cursor position & attributes (DEC) */
#define ANSI_CURSOR_DEC_RESTORE         "\0338"                                         /* Restore cursor position & attributes (DEC) */
#define ANSI_CURSOR_STYLE_DEFAULT       "\033[0 q"                                      /* Reset cursor shape to terminal default */
#define ANSI_CURSOR_BLOCK_BLINK         "\033[1 q"                                      /* Blinking block cursor */
#define ANSI_CURSOR_BLOCK               "\033[2 q"                                      /* Steady block cursor */
#define ANSI_CURSOR_UNDER_BLINK         "\033[3 q"                                      /* Blinking underline cursor */
#define ANSI_CURSOR_UNDER               "\033[4 q"                                      /* Steady underline cursor */
#define ANSI_CURSOR_BAR_BLINK           "\033[5 q"                                      /* Blinking bar (I-beam) cursor */
#define ANSI_CURSOR_BAR                 "\033[6 q"                                      /* Steady bar (I-beam) cursor */
#define ANSI_CURSOR_GOTO(r, c)          "\033[" #r ";" #c "H"                           /* Move to literal row r, col c (1-based) */
#define ANSI_CURSOR_UP(n)               "\033[" #n "A"                                  /* Move up by literal n rows */
#define ANSI_CURSOR_DOWN(n)             "\033[" #n "B"                                  /* Move down by literal n rows */
#define ANSI_CURSOR_RIGHT(n)            "\033[" #n "C"                                  /* Move right by literal n columns */
#define ANSI_CURSOR_LEFT(n)             "\033[" #n "D"                                  /* Move left by literal n columns */
#define ANSI_CURSOR_NEXT_LINE(n)        "\033[" #n "E"                                  /* Move down n lines and to column 1 */
#define ANSI_CURSOR_PREV_LINE(n)        "\033[" #n "F"                                  /* Move up n lines and to column 1 */
#define ANSI_CURSOR_COL(n)              "\033[" #n "G"                                  /* Move to literal column n on current row */
#define ANSI_CURSOR_ROW(n)              "\033[" #n "d"                                  /* Move to literal row n on current column */
#define ANSI_CURSOR_GOTO_FMT            "\033[%d;%dH"                                   /* Format string for runtime row, col */
#define ANSI_CURSOR_UP_FMT              "\033[%dA"                                      /* Format string for runtime up n rows */
#define ANSI_CURSOR_DOWN_FMT            "\033[%dB"                                      /* Format string for runtime down n rows */
#define ANSI_CURSOR_RIGHT_FMT           "\033[%dC"                                      /* Format string for runtime right n cols */
#define ANSI_CURSOR_LEFT_FMT            "\033[%dD"                                      /* Format string for runtime left n cols */
#define ANSI_CURSOR_COL_FMT             "\033[%dG"                                      /* Format string for runtime column n */
#define ANSI_CURSOR_ROW_FMT             "\033[%dd"                                      /* Format string for runtime row n */
#define ANSI_CURSOR_QUERY               "\033[6n"                                       /* Request cursor pos (replies \033[r;cR on stdin) */

#define ANSI_LINE_CLEAR                 "\r\033[2K"                                     /* Erase entire line and return cursor to col 1 */
#define ANSI_LINE_CLEAR_ONLY            "\033[2K"                                       /* Erase entire line (cursor stays at current col) */
#define ANSI_LINE_CLEAR_EOL             "\033[0K"                                       /* Erase from cursor to end of line */
#define ANSI_LINE_CLEAR_BOL             "\033[1K"                                       /* Erase from start of line to cursor */
#define ANSI_LINE_INSERT(n)             "\033[" #n "L"                                  /* Insert literal n blank lines at cursor */
#define ANSI_LINE_DELETE(n)             "\033[" #n "M"                                  /* Delete literal n lines at cursor */
#define ANSI_LINE_WRAP_ON               "\033[?7h"                                      /* Enable automatic line wrapping at right edge */
#define ANSI_LINE_WRAP_OFF              "\033[?7l"                                      /* Disable automatic line wrapping (clips text) */

#define ANSI_CHAR_INSERT(n)             "\033[" #n "@"                                  /* Insert literal n blank chars at cursor */
#define ANSI_CHAR_DELETE(n)             "\033[" #n "P"                                  /* Delete literal n chars at cursor */
#define ANSI_CHAR_ERASE(n)              "\033[" #n "X"                                  /* Erase literal n chars (replace with spaces) */

#define ANSI_SCROLL_UP(n)               "\033[" #n "S"                                  /* Scroll screen up by literal n lines */
#define ANSI_SCROLL_DOWN(n)             "\033[" #n "T"                                  /* Scroll screen down by literal n lines */
#define ANSI_SCROLL_REGION(t, b)        "\033[" #t ";" #b "r"                           /* Lock scrolling to rows t..b (1-based) */
#define ANSI_SCROLL_RESET               "\033[r"                                        /* Reset scroll region to full screen */
#define ANSI_SCROLL_UP_FMT              "\033[%dS"                                      /* Format string for runtime scroll up n */
#define ANSI_SCROLL_DOWN_FMT            "\033[%dT"                                      /* Format string for runtime scroll down n */
#define ANSI_SCROLL_REGION_FMT          "\033[%d;%dr"                                   /* Format string for runtime scroll region t..b */

#define ANSI_LINK(url, text)            "\033]8;;" url "\033\\" text "\033]8;;\033\\"   /* Clickable literal hyperlink */
#define ANSI_LINK_START(url)            "\033]8;;" url "\033\\"                         /* Open literal hyperlink block */
#define ANSI_LINK_END                   "\033]8;;\033\\"                                /* Close hyperlink block */
#define ANSI_LINK_FMT                   "\033]8;;%s\033\\%s\033]8;;\033\\"              /* Format string for runtime URL & text */

#define ANSI_TITLE(str)                 "\033]0;" str "\007"                            /* Set terminal window & tab title (literal) */
#define ANSI_TITLE_TAB(str)             "\033]1;" str "\007"                            /* Set tab/icon title only (literal) */
#define ANSI_TITLE_WIN(str)             "\033]2;" str "\007"                            /* Set window title only (literal) */
#define ANSI_TITLE_FMT                  "\033]0;%s\007"                                 /* Format string for runtime window & tab title */

#define ANSI_TERM_BELL                  "\007"                                          /* Trigger terminal audible beep or visual flash */
#define ANSI_TERM_PASTE_ON              "\033[?2004h"                                   /* Enable bracketed paste (\033[200~ ... \033[201~) */
#define ANSI_TERM_PASTE_OFF             "\033[?2004l"                                   /* Disable bracketed paste mode */
#define ANSI_TERM_FOCUS_ON              "\033[?1004h"                                   /* Report focus gain (\033[I) and loss (\033[O) */
#define ANSI_TERM_FOCUS_OFF             "\033[?1004l"                                   /* Disable focus reporting */
#define ANSI_TERM_MOUSE_CLICK_ON        "\033[?1000h"                                   /* Report mouse button press/release */
#define ANSI_TERM_MOUSE_CLICK_OFF       "\033[?1000l"                                   /* Disable mouse click reporting */
#define ANSI_TERM_MOUSE_DRAG_ON         "\033[?1002h"                                   /* Report mouse clicks and drag movement */
#define ANSI_TERM_MOUSE_DRAG_OFF        "\033[?1002l"                                   /* Disable mouse drag reporting */
#define ANSI_TERM_MOUSE_ANY_ON          "\033[?1003h"                                   /* Report all mouse movement (even without click) */
#define ANSI_TERM_MOUSE_ANY_OFF         "\033[?1003l"                                   /* Disable all-motion mouse reporting */
#define ANSI_TERM_MOUSE_SGR_ON          "\033[?1006h"                                   /* Enable SGR extended mouse coordinates (>223 cols) */
#define ANSI_TERM_MOUSE_SGR_OFF         "\033[?1006l"                                   /* Disable SGR mouse coordinate mode */
#define ANSI_TERM_QUERY_DEVICE          "\033[c"                                        /* Query terminal device attributes (DA1) */

#define ANSI_FONT_RESET                 "\033[0m"                                       /* Reset all font styles and colors to default */
#define ANSI_FONT_BOLD                  "\033[1m"                                       /* Bold or increased font intensity */
#define ANSI_FONT_DIM                   "\033[2m"                                       /* Faint or decreased font intensity */
#define ANSI_FONT_ITALIC                "\033[3m"                                       /* Italic font style */
#define ANSI_FONT_UNDERLINE             "\033[4m"                                       /* Single underline */
#define ANSI_FONT_BLINK_SLOW            "\033[5m"                                       /* Slow blink (< 150 per min) */
#define ANSI_FONT_BLINK_FAST            "\033[6m"                                       /* Rapid blink (>= 150 per min, rare) */
#define ANSI_FONT_INVERT                "\033[7m"                                       /* Swap foreground and background colors */
#define ANSI_FONT_CONCEAL               "\033[8m"                                       /* Conceal text (e.g., password prompts) */
#define ANSI_FONT_STRIKETHROUGH         "\033[9m"                                       /* Strikethrough line across text */
#define ANSI_FONT_UNDERLINE_DOUBLE      "\033[21m"                                      /* Double underline */
#define ANSI_FONT_OVERLINE              "\033[53m"                                      /* Horizontal line above characters */
#define ANSI_FONT_RESET_INTENSITY       "\033[22m"                                      /* Reset bold and dim intensity to normal */
#define ANSI_FONT_RESET_ITALIC          "\033[23m"                                      /* Reset italic style */
#define ANSI_FONT_RESET_UNDERLINE       "\033[24m"                                      /* Reset single and double underline */
#define ANSI_FONT_RESET_BLINK           "\033[25m"                                      /* Reset slow and fast blink */
#define ANSI_FONT_RESET_INVERT          "\033[27m"                                      /* Reset inverted foreground/background */
#define ANSI_FONT_RESET_CONCEAL         "\033[28m"                                      /* Reset concealed/hidden text */
#define ANSI_FONT_RESET_STRIKETHROUGH   "\033[29m"                                      /* Reset strikethrough */
#define ANSI_FONT_RESET_OVERLINE        "\033[55m"                                      /* Reset overline */

#define ANSI_CLIPBOARD_COPY(b64)        "\033]52;c;" b64 "\007"                         /* Copy base64 string to system clipboard (OSC 52) */
#define ANSI_CLIPBOARD_COPY_FMT         "\033]52;c;%s\007"                              /* Format string for runtime base64 clipboard copy */

#define ANSI_PROGRESS_CLEAR             "\033]9;4;0;0\007"                              /* Clear taskbar/tab progress indicator (OSC 9;4) */
#define ANSI_PROGRESS_NORMAL(pct)       "\033]9;4;1;" #pct "\007"                       /* Set taskbar/tab progress bar (0-100 literal) */
#define ANSI_PROGRESS_ERROR(pct)        "\033]9;4;2;" #pct "\007"                       /* Set red error progress bar (0-100 literal) */
#define ANSI_PROGRESS_INDETERMINATE     "\033]9;4;3;0\007"                              /* Set indeterminate/pulsing progress bar */
#define ANSI_PROGRESS_PAUSED(pct)       "\033]9;4;4;" #pct "\007"                       /* Set yellow paused progress bar (0-100 literal) */
#define ANSI_PROGRESS_NORMAL_FMT        "\033]9;4;1;%d\007"                             /* Format string for runtime taskbar progress (0-100) */

#define ANSI_TAB_NEXT                   "\033[1I"                                       /* Move cursor forward to next hardware tab stop */
#define ANSI_TAB_PREVIOUS               "\033[1Z"                                       /* Move cursor backward to previous hardware tab stop */
#define ANSI_TAB_SET_STOP               "\033H"                                         /* Set a hardware tab stop at current column */
#define ANSI_TAB_CLEAR_CURRENT          "\033[0g"                                       /* Clear hardware tab stop at current column */
#define ANSI_TAB_CLEAR_ALL              "\033[3g"                                       /* Clear all hardware tab stops */

#define ANSI_COLOR_RESET                "\033[0m"                                       /* Reset all colors and font attributes */
#define ANSI_COLOR_FG_DEFAULT           "\033[39m"                                      /* Reset foreground color to terminal default */
#define ANSI_COLOR_BG_DEFAULT           "\033[49m"                                      /* Reset background color to terminal default */
#define ANSI_COLOR_UNDERLINE_DEFAULT    "\033[59m"                                      /* Reset underline color to foreground color */
#define ANSI_COLOR_FG_BLACK             "\033[30m"                                      /* Standard black foreground */
#define ANSI_COLOR_FG_RED               "\033[31m"                                      /* Standard red foreground */
#define ANSI_COLOR_FG_GREEN             "\033[32m"                                      /* Standard green foreground */
#define ANSI_COLOR_FG_YELLOW            "\033[33m"                                      /* Standard yellow foreground */
#define ANSI_COLOR_FG_BLUE              "\033[34m"                                      /* Standard blue foreground */
#define ANSI_COLOR_FG_MAGENTA           "\033[35m"                                      /* Standard magenta foreground */
#define ANSI_COLOR_FG_CYAN              "\033[36m"                                      /* Standard cyan foreground */
#define ANSI_COLOR_FG_WHITE             "\033[37m"                                      /* Standard white foreground */
#define ANSI_COLOR_FG_BRIGHT_BLACK      "\033[90m"                                      /* High-intensity black (gray) foreground */
#define ANSI_COLOR_FG_BRIGHT_RED        "\033[91m"                                      /* High-intensity red foreground */
#define ANSI_COLOR_FG_BRIGHT_GREEN      "\033[92m"                                      /* High-intensity green foreground */
#define ANSI_COLOR_FG_BRIGHT_YELLOW     "\033[93m"                                      /* High-intensity yellow foreground */
#define ANSI_COLOR_FG_BRIGHT_BLUE       "\033[94m"                                      /* High-intensity blue foreground */
#define ANSI_COLOR_FG_BRIGHT_MAGENTA    "\033[95m"                                      /* High-intensity magenta foreground */
#define ANSI_COLOR_FG_BRIGHT_CYAN       "\033[96m"                                      /* High-intensity cyan foreground */
#define ANSI_COLOR_FG_BRIGHT_WHITE      "\033[97m"                                      /* High-intensity white foreground */
#define ANSI_COLOR_BG_BLACK             "\033[40m"                                      /* Standard black background */
#define ANSI_COLOR_BG_RED               "\033[41m"                                      /* Standard red background */
#define ANSI_COLOR_BG_GREEN             "\033[42m"                                      /* Standard green background */
#define ANSI_COLOR_BG_YELLOW            "\033[43m"                                      /* Standard yellow background */
#define ANSI_COLOR_BG_BLUE              "\033[44m"                                      /* Standard blue background */
#define ANSI_COLOR_BG_MAGENTA           "\033[45m"                                      /* Standard magenta background */
#define ANSI_COLOR_BG_CYAN              "\033[46m"                                      /* Standard cyan background */
#define ANSI_COLOR_BG_WHITE             "\033[47m"                                      /* Standard white background */
#define ANSI_COLOR_BG_BRIGHT_BLACK      "\033[100m"                                     /* High-intensity black (gray) background */
#define ANSI_COLOR_BG_BRIGHT_RED        "\033[101m"                                     /* High-intensity red background */
#define ANSI_COLOR_BG_BRIGHT_GREEN      "\033[102m"                                     /* High-intensity green background */
#define ANSI_COLOR_BG_BRIGHT_YELLOW     "\033[103m"                                     /* High-intensity yellow background */
#define ANSI_COLOR_BG_BRIGHT_BLUE       "\033[104m"                                     /* High-intensity blue background */
#define ANSI_COLOR_BG_BRIGHT_MAGENTA    "\033[105m"                                     /* High-intensity magenta background */
#define ANSI_COLOR_BG_BRIGHT_CYAN       "\033[106m"                                     /* High-intensity cyan background */
#define ANSI_COLOR_BG_BRIGHT_WHITE      "\033[107m"                                     /* High-intensity white background */
#define ANSI_COLOR_FG_256(id)           "\033[38;5;" #id "m"                            /* 256-color palette foreground (literal 0-255) */
#define ANSI_COLOR_BG_256(id)           "\033[48;5;" #id "m"                            /* 256-color palette background (literal 0-255) */
#define ANSI_COLOR_UNDERLINE_256(id)    "\033[58;5;" #id "m"                            /* 256-color palette underline (literal 0-255) */
#define ANSI_COLOR_FG_256_FMT           "\033[38;5;%dm"                                 /* Format string for runtime 256-color foreground */
#define ANSI_COLOR_BG_256_FMT           "\033[48;5;%dm"                                 /* Format string for runtime 256-color background */
#define ANSI_COLOR_UNDERLINE_256_FMT    "\033[58;5;%dm"                                 /* Format string for runtime 256-color underline */
#define ANSI_COLOR_FG(r, g, b)          "\033[38;2;" #r ";" #g ";" #b "m"               /* 24-bit TrueColor foreground (literal 0-255) */
#define ANSI_COLOR_BG(r, g, b)          "\033[48;2;" #r ";" #g ";" #b "m"               /* 24-bit TrueColor background (literal 0-255) */
#define ANSI_COLOR_UNDERLINE(r, g, b)   "\033[58;2;" #r ";" #g ";" #b "m"               /* 24-bit TrueColor underline (literal 0-255) */
#define ANSI_COLOR_FG_FMT               "\033[38;2;%d;%d;%dm"                           /* Format string for runtime TrueColor foreground */
#define ANSI_COLOR_BG_FMT               "\033[48;2;%d;%d;%dm"                           /* Format string for runtime TrueColor background */
#define ANSI_COLOR_UNDERLINE_FMT        "\033[58;2;%d;%d;%dm"                           /* Format string for runtime TrueColor underline */

/* -bmh: Memory */
#if COMPILER_MSVC
#define align_of(T) __alignof(T)
#elif COMPILER_CLANG
#define align_of(T) __alignof(T)
#elif COMPILER_GCC
#define align_of(T) __alignof__(T)
#else
#error align_of not defined for this compiler.
#endif

#if COMPILER_MSVC
#define align_to(x) __declspec(align(x))
#elif COMPILER_CLANG || COMPILER_GCC
#define align_to(x) __attribute__((aligned(x)))
#else
#error align_to not defined for this compiler.
#endif

/* Handle Type */
typedef union Handle {
    U64 val[1];
} Handle;

/* -bmh: reserve commit interface */
internal void*  mem_reserve(U64 size);
internal void   mem_commit(void* mem, U64 size);
internal void   mem_decommit(void* mem, U64 size);
internal void   mem_release(void* mem, U64 size);

/* -bmh: mem related info from os */
internal U32 mem_page_size(void);
internal U32 mem_allocation_granularity(void);

/* -bmh: mem wrappers */
internal U8     mem_match(void* mem1, void* mem2, U64 size);
internal void   mem_copy(void* dest, void* src, U64 size);
internal void   mem_move(void* dest, void* src, U64 size);
internal void   mem_set(void* dest, U8 value, U64 size);

#define mem_zero(mem, size)                 mem_set((mem), 0, (size))
#define mem_zero_array(mem, count)          mem_set((mem), 0, sizeof(*(mem)) * (count))
#define mem_copy_array(dest, src, count)    mem_copy((dest), (src), sizeof(*(dest)) * (count))

/* -bmh: wrapped read/write */
internal U64 mem_write_wrapped(U8* ring_base, U64 ring_size, U64 write_pos, U8* src, U64 src_size);
internal U64 mem_read_wrapped(U8* ring_base, U64 ring_size, U64 read_pos, U8* dest, U64 dest_size);

/* -bmh: Arena Types */

typedef struct ArenaTemp ArenaTemp;
struct ArenaTemp {
    U64 cursor;
    ArenaTemp* next;
};

typedef U32 ArenaFlag;

enum {
    ARENA_FLAG_NONE,
    ARENA_FLAG_TEMP,
    ARENA_FLAG_INTERNAL,
};

typedef struct Arena Arena;
struct Arena {
    ArenaTemp* temp_head; /* it's a sll stack*/
    U32 temp_count;
    ArenaFlag flags;
    U64 cursor;
    U64 reserved;
    U64 committed;
};

typedef struct ArenaAllocParams ArenaAllocParams;
struct ArenaAllocParams {
    U64 reserve_size;
    U64 commit_size;
    ArenaFlag flags;
    U8 is_internal;
};

#define ARENA_HEADER_SIZE 64
#define ARENA_COMMIT_SIZE MB(1)
#define ARENA_RESERVE_SIZE MB(100)

/* -bmh: Arena functions */
internal Arena* arena_alloc_(ArenaAllocParams* params);
internal void   arena_release(Arena* arena);
internal void*  arena_push(Arena* arena, U64 size, U64 alignment);
internal void   arena_reset(Arena* arena);

#define arena_alloc(...) arena_alloc_(&(ArenaAllocParams){.reserve_size = ARENA_RESERVE_SIZE, .commit_size = ARENA_COMMIT_SIZE, __VA_ARGS__})
#define arena_push_struct(arena, T) arena_push((arena), sizeof(T), align_of(T))
#define arena_push_array(arena, T, count) arena_push((arena), sizeof(T) * (count), align_of(T))

/* -bmh: arena temp functions */
internal void arena_temp_push(Arena *arena);
internal void arena_temp_pop(Arena *arena);
internal void arena_temp_pop_all(Arena* arena);

/* -bmh: VArray */
typedef struct VArray VArray;
struct VArray {
    U32 element_size;
    U32 element_alignment;
    U64 size;
    U64 reserved;
    U64 committed;
};

internal VArray*    varray_create_(U64 capacity_limit, U32 element_size, U32 element_alignment);
internal void       varray_destroy(VArray* array);

#define varray_create(capacity_limit, T)  varray_create_((capacity_limit), sizeof(T), align_of(T))

internal void   varray_reserve(VArray* array, U64 new_capacity); /* -bmh: commit/decommit mem to match aligned capacity */
internal void   varray_push(VArray* array, void* elements, U64 count);
internal void*  varray_pop(VArray* array, U64 count);
internal void   varray_set(VArray* array, void* element, U64 index);
internal void*  varray_get(VArray* array, U64 index);
internal U64    varray_capacity(VArray* array);
internal U64    varray_theoratical_capacity(VArray* array);
internal U64    varray_header_size(VArray* array);
internal void   varray_element_redefine_and_reset_(VArray* array, U32 element_size, U32 alignment);

#define varray_set_val(array, T, value, index)  varray_set((array), &(T){(value)}, (index))
#define varray_push_val(array, T, value) varray_push((array), &(T){(value)}, 1)
#define varray_element_redefine_and_reset(array, T) varray_element_redefine_and_reset_(array, sizeof(T), align_of(T))

/* -bmh: Ring buffer */
typedef struct RingBuffer RingBuffer;
struct RingBuffer {
    U8* base;
    U64 size;
    U64 read_pos;
    U64 write_pos;
};

typedef struct TS_RingBuffer TS_RingBuffer;
struct TS_RingBuffer {
    RingBuffer* ring_buffer;
    Handle mutex;
    Handle cond_var;
};

internal RingBuffer*    ring_buffer_create(Arena* arena, U64 size);
internal U32            ring_buffer_try_read(RingBuffer* ring_buffer, void* data, U64 size);
internal U32            ring_buffer_try_write(RingBuffer* ring_buffer, void* data, U64 size);

#define ring_buffer_try_read_struct(ring_buffer, ptr) ring_buffer_try_read((ring_buffer), sizeof(*(ptr)), (ptr))
#define ring_buffer_try_write_struct(ring_buffer, ptr) ring_buffer_try_write((ring_buffer), sizeof(*(ptr)), (ptr))


internal TS_RingBuffer* ts_ring_buffer_create(Arena* arena, U64 size);
internal void           ts_ring_buffer_destroy(TS_RingBuffer* ring_buffer);
internal RingBuffer*    ts_ring_buffer_open(TS_RingBuffer* rb);
internal void           ts_ring_buffer_close(TS_RingBuffer* rb);
internal U32            ts_ring_buffer_try_read(TS_RingBuffer* ring_buffer, void* data, U64 size);
internal U32            ts_ring_buffer_try_write(TS_RingBuffer* ring_buffer, void* data, U64 size);
internal U32            ts_ring_buffer_read_or_wait(TS_RingBuffer* rb, void* data, U64 size, U64 end_us);
internal U32            ts_ring_buffer_write_or_wait(TS_RingBuffer* rb, void* data, U64 size, U64 end_us);

/* -bmh: unicode */
typedef struct UnicodeDecode {
    U32 inc;
    U32 codepoint;
} UnicodeDecode;

internal UnicodeDecode utf8_decode(U8* str, U32 max);
internal UnicodeDecode utf16_decode(U16* str, U32 max);
internal U32 utf8_encode(U8* str, U32 codepoint);
internal U32 utf16_encode(U16* str, U32 codepoint);
internal U32 utf8_size(U32 cp);
internal U32 utf16_size(U32 cp);

/* -bmh: String types */
typedef struct Str8 Str8;
struct Str8 {
    U32 size;
    U32 allocation;
    U8* data;
};

typedef struct Str16 Str16;
struct Str16 {
    U32 size;
    U32 allocation;
    U16* data;
};

typedef struct Str32 Str32;
struct Str32 {
    U32 size;
    U32 allocation;
    U32* data;
};

#if OS_WINDOWS
typedef U16 CharWide;
typedef Str16 StrWide;
#elif OS_LINUX || OS_MAC
typedef U32 CharWide;
typedef Str32 StrWide;
#endif

/* -bmh: char */
enum {
    CHAR_DIGIT_MASK = mask(4)
};

typedef enum CharType {
    CHAR_TYPE_SPACE = (1 << 4),
    CHAR_TYPE_UPPER = (1 << 5),
    CHAR_TYPE_LOWER = (1 << 6),
    CHAR_TYPE_DIGIT = (1 << 7), /* NOTE: CHAR_TYPE_DIGIT can be removed.*/
} CharType;

global read_only align_to(64) U8 CHAR_LUT[256] = {
    /* White-space: Tab, LF, VT, FF, CR, Space */
    [0x09] = CHAR_TYPE_SPACE,
    [0x0A] = CHAR_TYPE_SPACE,
    [0x0B] = CHAR_TYPE_SPACE,
    [0x0C] = CHAR_TYPE_SPACE,
    [0x0D] = CHAR_TYPE_SPACE,
    [0x20] = CHAR_TYPE_SPACE,

    /* Digits: 0-9 (Decimal + Hex) */
    ['0'] = CHAR_TYPE_DIGIT | 0,
    ['1'] = CHAR_TYPE_DIGIT | 1,
    ['2'] = CHAR_TYPE_DIGIT | 2,
    ['3'] = CHAR_TYPE_DIGIT | 3,
    ['4'] = CHAR_TYPE_DIGIT | 4,
    ['5'] = CHAR_TYPE_DIGIT | 5,
    ['6'] = CHAR_TYPE_DIGIT | 6,
    ['7'] = CHAR_TYPE_DIGIT | 7,
    ['8'] = CHAR_TYPE_DIGIT | 8,
    ['9'] = CHAR_TYPE_DIGIT | 9,

    /* Uppercase Hex: A-F */
    ['A'] = CHAR_TYPE_UPPER | CHAR_TYPE_DIGIT | 10,
    ['B'] = CHAR_TYPE_UPPER | CHAR_TYPE_DIGIT | 11,
    ['C'] = CHAR_TYPE_UPPER | CHAR_TYPE_DIGIT | 12,
    ['D'] = CHAR_TYPE_UPPER | CHAR_TYPE_DIGIT | 13,
    ['E'] = CHAR_TYPE_UPPER | CHAR_TYPE_DIGIT | 14,
    ['F'] = CHAR_TYPE_UPPER | CHAR_TYPE_DIGIT | 15,

    /* Uppercase Non-Hex: G-Z */
    ['G'] = CHAR_TYPE_UPPER,
    ['H'] = CHAR_TYPE_UPPER,
    ['I'] = CHAR_TYPE_UPPER,
    ['J'] = CHAR_TYPE_UPPER,
    ['K'] = CHAR_TYPE_UPPER,
    ['L'] = CHAR_TYPE_UPPER,
    ['M'] = CHAR_TYPE_UPPER,
    ['N'] = CHAR_TYPE_UPPER,
    ['O'] = CHAR_TYPE_UPPER,
    ['P'] = CHAR_TYPE_UPPER,
    ['Q'] = CHAR_TYPE_UPPER,
    ['R'] = CHAR_TYPE_UPPER,
    ['S'] = CHAR_TYPE_UPPER,
    ['T'] = CHAR_TYPE_UPPER,
    ['U'] = CHAR_TYPE_UPPER,
    ['V'] = CHAR_TYPE_UPPER,
    ['W'] = CHAR_TYPE_UPPER,
    ['X'] = CHAR_TYPE_UPPER,
    ['Y'] = CHAR_TYPE_UPPER,
    ['Z'] = CHAR_TYPE_UPPER,

    /* Lowercase Hex: a-f */
    ['a'] = CHAR_TYPE_LOWER | CHAR_TYPE_DIGIT | 10,
    ['b'] = CHAR_TYPE_LOWER | CHAR_TYPE_DIGIT | 11,
    ['c'] = CHAR_TYPE_LOWER | CHAR_TYPE_DIGIT | 12,
    ['d'] = CHAR_TYPE_LOWER | CHAR_TYPE_DIGIT | 13,
    ['e'] = CHAR_TYPE_LOWER | CHAR_TYPE_DIGIT | 14,
    ['f'] = CHAR_TYPE_LOWER | CHAR_TYPE_DIGIT | 15,

    /* Lowercase Non-Hex: g-z */
    ['g'] = CHAR_TYPE_LOWER,
    ['h'] = CHAR_TYPE_LOWER,
    ['i'] = CHAR_TYPE_LOWER,
    ['j'] = CHAR_TYPE_LOWER,
    ['k'] = CHAR_TYPE_LOWER,
    ['l'] = CHAR_TYPE_LOWER,
    ['m'] = CHAR_TYPE_LOWER,
    ['n'] = CHAR_TYPE_LOWER,
    ['o'] = CHAR_TYPE_LOWER,
    ['p'] = CHAR_TYPE_LOWER,
    ['q'] = CHAR_TYPE_LOWER,
    ['r'] = CHAR_TYPE_LOWER,
    ['s'] = CHAR_TYPE_LOWER,
    ['t'] = CHAR_TYPE_LOWER,
    ['u'] = CHAR_TYPE_LOWER,
    ['v'] = CHAR_TYPE_LOWER,
    ['w'] = CHAR_TYPE_LOWER,
    ['x'] = CHAR_TYPE_LOWER,
    ['y'] = CHAR_TYPE_LOWER,
    ['z'] = CHAR_TYPE_LOWER,
};

/* -bmh: Character classification & conversion */
#define char_is_space(c) (CHAR_LUT[(U8)(c)] & CHAR_TYPE_SPACE)
#define char_is_upper(c) (CHAR_LUT[(U8)(c)] & CHAR_TYPE_UPPER)
#define char_is_lower(c) (CHAR_LUT[(U8)(c)] & CHAR_TYPE_LOWER)
#define char_is_alpha(c) (CHAR_LUT[(U8)(c)] & (CHAR_TYPE_UPPER | CHAR_TYPE_LOWER))
#define char_is_alphanumeric(c) (CHAR_LUT[(U8)(c)] & (CHAR_TYPE_UPPER | CHAR_TYPE_LOWER | CHAR_TYPE_DIGIT))
#define char_is_numeric(c) (CHAR_LUT[(U8)(c)] & CHAR_TYPE_DIGIT)
#define char_is_slash(c) (c == '/' || c == '\\')

#define char_to_upper(c) ((U8)((U8)(c) ^ (char_is_lower(c) ? 0x20 : 0)))
#define char_to_lower(c) ((U8)((U8)(c) ^ (char_is_upper(c) ? 0x20 : 0)))

/* -bmh: string constructors/convertors */
internal Str8 str8_from_cstr(char* str);
internal Str8 str8_from_allocation(Arena* arena, U32 allocation_size);
internal Str8 str8_from_fmt(Arena* arena, const char* fmt, ...);
internal Str8 str8_from_str16(Arena* arena, Str16 str);
internal Str8 str8_from_str32(Arena* arena, Str32 str);

#define str8_lit(S) (Str8){.size = (sizeof(S)) - 1, .data = (U8*)(S)}
#define S(S) str8_lit(S)

internal Str16 str16_from_u16str(U16* str);
internal Str16 str16_from_str8(Arena* arena, Str8 str);
internal Str16 str16_from_allocation(Arena* arena, U32 allocation_size);

#define str16_lit(S) ((Str16){ .size = (sizeof(S) / 2) - 1, .data = (S) })

internal Str32 str32_from_u32str(U32* str);
internal Str32 str32_from_str8(Arena* arena, Str8 str);
internal Str32 str32_from_allocation(Arena* arena, U32 allocation_size);

#define str32_lit(S) ((Str32){ .size = (sizeof(S) / 4) - 1, .data = (S) })

/* -bmh: string slice */
internal Str8       str8_slice(Str8 str, U32 begin, U32 end);
internal Str16      str16_slice(Str16 str, U32 begin, U32 end);
internal Str32      str32_slice(Str32 str, U32 begin, U32 end);

/* -bmh: string concat */
internal Str8       str8_concat(Arena* arena, Str8 a, Str8 b);
internal Str16      str16_concat(Arena* arena, Str16 a, Str16 b);
internal Str32      str32_concat(Arena* arena, Str32 a, Str32 b);

/* -bmh: string copy */
internal Str8       str8_copy(Arena* arena, Str8 str);
internal Str16      str16_copy(Arena* arena, Str16 str);
internal Str32      str32_copy(Arena* arena, Str32 str);
internal Str8       str8_copy_nt(Arena* arena, Str8 str);
internal Str16      str16_copy_nt(Arena* arena, Str16 str);
internal Str32      str32_copy_nt(Arena* arena, Str32 str);

/* -bmh: str8 match and find */
internal U32 str8_match(Str8 a, Str8 b, U8 case_sensitive, U8 slash_sensitive);
internal U32 str8_find(Str8 target, Str8 query, U32 offset, U8 case_sensitive, U8 slash_sensitive);
internal U32 str8_find_reverse(Str8 target, Str8 query, U32 offset, U8 case_sensitive, U8 slash_sensitive);

/* -bmh: string builder for system for building a string */
internal U32 str8_try_push(Str8* dest, Str8 src);

/* -bmh: str8/number conversion */
global read_only U8 NUM_CHAR_LUT[16] = {
    '0', '1', '2', '3',
    '4', '5', '6', '7',
    '8', '9', 'a', 'b',
    'c', 'd', 'e', 'f'
};

internal U32 str8_is_integer(Str8 str);

internal Str8   str8_from_u64(Arena* arena, U64 value, U8 base);
internal Str8   str8_from_i64(Arena* arena, I64 value, U8 base);
internal U64    u64_from_str8(Str8 str, U8 base);
internal I64    i64_from_str8(Str8 str, U8 base);

/* -bmh: Dynamic Lib loader */
internal Handle lib_load(Str8 lib_name);
internal void*  lib_symbol_get(Handle lib, Str8 symbol_name);
internal void   lib_unload(Handle lib);

/* -bmh: Time */
typedef U64 Time; /* micro seconds (unix) */

typedef struct Timer {
    U64 ticks;
    F64 delta;
    U64 ticks_pre_sec;
    F64 us_per_tick;
} Timer;

internal U64 microsecond_resolution(void);

/* -bmh: Timer */
internal Timer  timer_create(void);
internal void   timer_update(Timer* timer);
internal U64    timer_get_timestamp_us(Timer* timer);
internal U32    timer_get_timestamp_ms(Timer* timer);

internal U64 ticks_now(void);
internal U64 ticks_now_unix(void);

internal U64 time_now_ns(void);
internal U64 time_now_us(void);
internal F64 time_now_ms(void);
internal F64 time_now_sec(void);
internal U64 time_now_unix_ns(void);
internal U64 time_now_unix_us(void);
internal U64 time_now_unix_ms(void);
internal U64 time_now_unix_sec(void);

/* -bmh: File */
#define FILE_MAX_RETRIES 5

typedef U32 FileAccessFlag;

enum {
    FILE_ACCESS_FLAG_OPEN_EXISTING  = 1 << 0,
    FILE_ACCESS_FLAG_CREATE_ALWAYS  = 1 << 1,
    FILE_ACCESS_FLAG_OPEN_ALWAYS    = 1 << 2,
    FILE_ACCESS_FLAG_SHARE_READ     = 1 << 3,
    FILE_ACCESS_FLAG_SHARE_WRITE    = 1 << 5,
    FILE_ACCESS_FLAG_EXECUTE        = 1 << 6,
    FILE_ACCESS_FLAG_READ           = 1 << 7,
    FILE_ACCESS_FLAG_WRITE          = 1 << 8,
    FILE_ACCESS_FLAG_APPEND         = 1 << 9,
    FILE_ACCESS_FLAG_INHERIT_HANDLE = 1 << 10,
    FILE_ACCESS_FLAG_SHARE_RW       = FILE_ACCESS_FLAG_SHARE_WRITE | FILE_ACCESS_FLAG_SHARE_READ,
    FILE_ACCESS_FLAG_RW             = FILE_ACCESS_FLAG_READ | FILE_ACCESS_FLAG_WRITE,
};

typedef U8 FileEventType;

enum {
    FILE_EVENT_TYPE_NULL,
    FILE_EVENT_TYPE_MODIFIED,
    FILE_EVENT_TYPE_ADDED,
    FILE_EVENT_TYPE_DELETED,
    FILE_EVENT_TYPE_RENAMED,
};

typedef struct FileEvents FileEvents;
struct FileEvents {
    U64 count;
    FileEventType* type_array;
    Str8* file_array;
};

/* -bmh: File functions */
internal Str8   file_path_bin(void);
internal Str8   file_path_cwd(void);
internal U32    file_delete(Str8 path);
internal U32    file_copy(Str8 src, Str8 dest);
internal U32    file_move(Str8 src, Str8 dest);
internal U32    file_exists(Str8 path);
internal U32    file_directory_exists(Str8 path);
internal Handle file_open(Str8 name, FileAccessFlag access);
internal void   file_close(Handle file);
internal void   file_write(Handle file, void* data, U64 size, U64 offset);
internal Str8   file_read(Arena* arena, Handle file, U64 size, U64 offset);
internal U64    file_size_get(Handle file);

/* -bmh: std in/out/err */
internal Handle file_stdin_get(void);
internal U32    file_stdin_set(Handle handle);
internal Handle file_stdout_get(void);
internal U32    file_stdout_set(Handle handle);
internal Handle file_stderr_get(void);
internal U32    file_stderr_set(Handle handle);

#define file_read_struct(arena, file, T, offset) (T*)file_read((arena), (file), sizeof(T), (offset))
#define file_write_struct(file, struct_ptr, offset) file_write((file), (struct_ptr), sizeof(*(struct_ptr)), (offset))
#define file_write_string(file, str) file_write((file), (str).data, (str).size, 0)

/* -bmh: File watcher functions */
internal Handle file_watcher_create(Arena* arena, Str8 path, U32 watch_sub_directory);
internal void   file_watcher_poll_events(Arena* arena, Handle watcher, FileEvents* events, U32 timeout_ms);
internal void   file_watcher_destroy(Handle watcher);

/* -bmh: Process */
typedef U8 ProcessPriority;

enum {
    PROCESS_PRIORITY_NORMAL    = 0,
    PROCESS_PRIORITY_IDLE      = bit(0),
    PROCESS_PRIORITY_HIGH      = bit(1),
    PROCESS_PRIORITY_REALTIME  = bit(2),
};

typedef struct ProcessCreateParams ProcessCreateParams;
struct ProcessCreateParams {
    Str8 cmd_line;
    Str8 cmd_header;
    Handle stdin_handle;
    Handle stdout_handle;
    Handle stderr_handle;
    ProcessPriority priority;
    U8 run_detached;
    U8 hidden;
    U8 wait;
    U8 _pad[4];
};

internal U32 process_create_(ProcessCreateParams* params);
internal U32 process_id(void);

#if OS_WINDOWS
#define process_create(...) process_create_(&(ProcessCreateParams){.cmd_header = S("powershell.exe -NoProfile -NonInteractive -Command "), __VA_ARGS__})
#elif OS_LINUX
#error "TODO"
#elif OS_MAC
#error "TODO"
#endif

/* -bmh: system related function */
internal force_inline void cpu_relax(void) {
#if COMPILER_GCC || COMPILER_CLANG
#if ARCH_X64 || ARCH_X86
    __builtin_ia32_pause();
#elif ARCH_ARM || ARCH_ARM64
    __asm__ __volatile__("yield");
#endif
#elif COMPILER_MSVC
#if ARCH_X64 || ARCH_X86
    _mm_pause();
#elif ARCH_ARM || ARCH_ARM64
    __yield();
#endif
#endif
}

internal Str8 env_var(Arena* arena, Str8 name);

/* -bmh: Thread */
#if OS_WINDOWS
#if !WIN32_THREAD_ENTITY_CAPACITY
#define WIN32_THREAD_ENTITY_CAPACITY 10000
#endif
#endif

typedef void(ThreadEntryFunction)(void*);

internal void   thread_entrypoint(ThreadEntryFunction* func, void* data);
internal Handle thread_create(ThreadEntryFunction* func, void* data);
internal void   thread_destroy(Handle thread);
internal U32    thread_join(Handle thread, U64 end_time_us);
internal U32    thread_id(void);
internal void   thread_sleep(U64 us);

/* -bmh: Mutex */
internal Handle mutex_create(void);
internal void   mutex_destroy(Handle mutex);
internal void   mutex_take(Handle mutex);
internal void   mutex_drop(Handle mutex);

/* -bmh: RW Mutex */
internal Handle rw_mutex_create(void);
internal void   rw_mutex_destroy(Handle mutex);
internal void   rw_mutex_take(Handle mutex, U32 write_mode);
internal void   rw_mutex_drop(Handle mutex, U32 write_mode);

/* -bmh: Condition Variable */
internal Handle cond_var_create(void);
internal void   cond_var_destroy(Handle cond_var);
internal U32    cond_var_wait(Handle cond_var, Handle rw_mutex, U64 end_us);
internal U32    cond_var_wait_rw(Handle cond_var, Handle rw_mutex, U32 write_mode, U64 end_us);
internal void   cond_var_wake(Handle cond_var);
internal void   cond_var_wake_all(Handle cond_var);

#define cond_var_wait_r(var, mutex) cond_var_wait_rw((var), (mutex), (0))
#define cond_var_wait_w(var, mutex) cond_var_wait_rw((var), (mutex), (1))

/* -bmh: Semaphore */
internal Handle semaphore_create(U32 initial_count, U32 max_count, Str8 name);
internal void   semaphore_destroy(Handle semaphore);
internal Handle semaphore_open(Str8 name);
internal void   semaphore_close(Handle semaphore);
internal U32    semaphore_take(Handle semaphore, U64 end_us);
internal void   semaphore_drop(Handle semaphore, U64 count);

/* -bmh: Barriers */
internal Handle barrier_create(U32 count);
internal void   barrier_destroy(Handle barrier);
internal void   barrier_wait(Handle barrier);

/* -bmh: Atomic wait-on-address */
internal void atomic_wait_U32(volatile U32* addr, U32 expected_value, U64 end_us);
internal void atomic_wake(volatile U32* addr);
internal void atomic_wake_all(volatile U32* addr);

/* -bmh: Spinlock */
internal void spinlock_acquire(volatile U32* lock);
internal void spinlock_release(volatile U32* lock);

#endif /* MSTD_H */