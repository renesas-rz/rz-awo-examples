/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include <stdint.h>

typedef struct {
    volatile uint32_t flag_other;   // offset 0
    volatile uint32_t flag_me;      // offset 4
    volatile uint32_t turn;         // offset 8
} sw_spinlock_t;

/*
 * Software spinlock implementation for Peterson's algorithm
 *
 * The core using this implementation sets flag_me to indicate interest in acquiring the lock.
 * The other sets flag_other.
 * The turn variable indicates whose turn it is to acquire the lock when both are interested.
 *
 * Note: This implementation only works correctly on 2 candidates.
 */
static inline void sw_spin_lock(sw_spinlock_t *lock)
{
    __asm__ volatile (
        "mov    r1, #1\n\t"
        "str    r1, [%[lock], #4]\n\t"      /* flag_me = 1 */
        "dmb    sy\n\t"
        "mov    r1, #0\n\t"
        "str    r1, [%[lock], #8]\n\t"      /* turn = 0 (give the other processor priority) */
        "dmb    sy\n\t"

    "1:\n\t"
        "ldr    r2, [%[lock], #0]\n\t"      /* load flag_other */
        "cbz    r2, 2f\n\t"                 /* if the other processor's flag == 0, got the lock */
        "ldr    r3, [%[lock], #8]\n\t"      /* load turn */
        "cmp    r3, #0\n\t"
        "beq    1b\n\t"                     /* if turn == 0, and the other processor wants the lock, spin */

    "2:\n\t"
        "dmb    sy\n\t"

        :                                   /* no outputs */
        : [lock] "r" (lock)                 /* inputs */
        : "r1", "r2", "r3", "memory", "cc"  /* clobbers */
    );
}

static inline void sw_spin_unlock(sw_spinlock_t *lock)
{
    __asm__ volatile (
        "dmb    sy\n\t"
        "mov    r1, #0\n\t"
        "str    r1, [%[lock], #4]\n\t"      /* flag_me = 0 */
        "dmb    sy\n\t"

        :                                   /* no outputs */
        : [lock] "r" (lock)                 /* inputs */
        : "r1", "memory"                    /* clobbers */
    );
}
