/*
 * The three compare-exchange functions IDF does not define without PSRAM.
 *
 * With PSRAM, CONFIG_STDATOMIC_S32C1I_SPIRAM_WORKAROUND makes esp_libc define
 * __atomic_compare_exchange_1, _2 and _4 (and their companions) because S32C1I
 * cannot reach external RAM. On a no-PSRAM build that option is off, esp_libc
 * defines none of them, and libc_so.c's hook table still names all four for
 * apps' libc -- the 8-byte one IDF defines either way. The kernel then fails
 * to link with undefined references to the 1, 2 and 4-byte versions.
 *
 * Apps are compiled once per target against that uniform ABI and call these by
 * name (user/libespix/atomic.c); on a board with no PSRAM their memory is
 * internal, so a critical section serves as well as IDF's own generic code.
 */
#include <stdbool.h>
#include "freertos/FreeRTOS.h"

#if CONFIG_IDF_TARGET_ARCH_XTENSA && !CONFIG_STDATOMIC_S32C1I_SPIRAM_WORKAROUND

static portMUX_TYPE s_atomic_lock = portMUX_INITIALIZER_UNLOCKED;

#define ATOMIC_CMP_EXCHANGE(n, type)                                              \
    bool __atomic_compare_exchange_##n(volatile void *ptr, void *expected,        \
                                       type desired, bool weak, int success,      \
                                       int failure)                               \
    {                                                                             \
        bool ret = false;                                                         \
        (void)weak;                                                               \
        (void)success;                                                            \
        (void)failure;                                                            \
        portENTER_CRITICAL_SAFE(&s_atomic_lock);                                  \
        if (*(volatile type *)ptr == *(type *)expected) {                         \
            ret = true;                                                           \
            *(volatile type *)ptr = desired;                                      \
        } else {                                                                  \
            *(type *)expected = *(volatile type *)ptr;                            \
        }                                                                         \
        portEXIT_CRITICAL_SAFE(&s_atomic_lock);                                   \
        return ret;                                                               \
    }

ATOMIC_CMP_EXCHANGE(1, unsigned char)
ATOMIC_CMP_EXCHANGE(2, short unsigned int)
ATOMIC_CMP_EXCHANGE(4, unsigned int)

#undef ATOMIC_CMP_EXCHANGE

#endif
