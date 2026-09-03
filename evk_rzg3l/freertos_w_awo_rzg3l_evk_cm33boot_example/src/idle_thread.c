/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "FreeRTOS.h"
#include "task.h"
#include "hal_data.h"
#include "sw_spin_lock.h"

/* spin lock shared between CA55 and CM33
 * it will use SYS_GPREG_1, SYS_GPREG_2, SYS_GPREG_3 registers to hold the lock struct
 */
static sw_spinlock_t * const shared_lock = (sw_spinlock_t *)&R_SYSC->SYS_GPREG_1;

/***********************************************************************************************************************
 * This function is an alternative version of rm_freertos_port_sleep_preserving_lpm() in port.c to use spin lock for
 * shared resource access between CA55 and CM33.
 *
 * Saves the LPM state, then enters sleep mode. After waking, reenables interrupts briefly to allow any pending
 * interrupts to run.
 *
 * @pre Disable interrupts an suspend all tasks before calling this function.
 *
 * @param[in] xExpectedIdleTime Expected idle time in ticks
 **********************************************************************************************************************/
static void rm_freertos_port_sleep_preserving_lpm_with_lock (uint32_t xExpectedIdleTime)
{
    /* Get IRQ number for the return factor. */
    IRQn_Type irq_for_wakeup = vPortGetWakeUpIrq();

    /* This program jumps to IRQ handler of the return factor. */
 #define portJUMP_TO_IRQ_HANDLER_OF_RETURN_FACTOR    (1)

    /* Sleep until something happens.  configPRE_SLEEP_PROCESSING() can
     * set its parameter to 0 to indicate that its implementation contains
     * its own wait for interrupt or wait for event instruction, and so wfi
     * should not be executed again. The original expected idle
     * time variable must remain unmodified, so this is done in a subroutine. */
    configPRE_SLEEP_PROCESSING(xExpectedIdleTime);
    if (xExpectedIdleTime > 0)
    {
        uint32_t nvic_iser_backup[sizeof(NVIC->ISER) / sizeof(uint32_t)];
        uint32_t nvic_icer[sizeof(NVIC->ICER) / sizeof(uint32_t)];

        /* Go to Cortex-M33 Sleep Mode. Refer to "Cortex-M33 Sleep Mode" section of the user's manual */

        sw_spin_lock(shared_lock);
        /* Sequence "1. Set sleep request for Cortex-M33. */
        BSP_SLEEP_SET_SLEEP_REQ();
        sw_spin_unlock(shared_lock);

        /* Sequence 2.
         * Set the IM33_MASK bit of the SYS_LP_CTL7 register to 1.
         * Interrupts to IM33 are masked and interrupts from IM33 to Cortex-M33 are not accepted.
         * The IM33_MASK bit is automatically cleared after completing the transition to Cortex-M33 Sleep Mode.
         * Refer to the SYS_LP_CTL7 register in the SYSC section.
         */
        R_BSP_IM33_ENABLE();

        /* Sequence 3.
         * Set the return factor to NVIC. Enables only the interrupts used for return from Cortex-M33 Sleep Mode and
         * disables the interrupts used for the normal operation.
         *//* Backup all NVIC ISER registers */
        memcpy((void *) nvic_iser_backup, (void *) NVIC->ISER, sizeof(NVIC->ISER));

        /* Set all NVIC ICER registers except the return factor */
        memset((void *) nvic_icer, ICER1, sizeof(nvic_icer));
        nvic_icer[irq_for_wakeup / ICER2] = (uint32_t) ~(1U << (uint32_t) (irq_for_wakeup % ICER2));
        memcpy((void *) NVIC->ICER, (void *) nvic_icer, sizeof(NVIC->ICER));

        /* Sequence 4.
         * Issue Barrier instruction.
         *
         * DSB should be last instruction executed before WFI
         * infocenter.arm.com/help/index.jsp?topic=/com.arm.doc.dai0321a/BIHICBGB.html
         */
        __DSB();

        /* Sequence 5.
         * Set the SLEEPDEEP bit of the SCR register in Cortex-M33 to 1.
         * Note that to do above in the case of non-secure mode, SLEEPDEEPS bit is required to be 0.
         */
        SCB->SCR = (SCB->SCR & (~SCB_SCR_SLEEPDEEP_Msk)) |
                   ((1 << SCB_SCR_SLEEPDEEP_Pos) & SCB_SCR_SLEEPDEEP_Msk);

        /* Sequence 6.
         * Read SCR register to confirm whether the SLEEPDEEP bit is set to 1.
         */
        while (!(SCB->SCR & SCB_SCR_SLEEPDEEP_Msk))
        {
            ;
        }

        /* Sequence 7.
         * Issue a WFI instruction to enter Cortex-M33 Sleep Mode.
         *
         * If there is a pending interrupt (wake up condition for WFI is true), the MPU does not enter low power mode:
         * http://infocenter.arm.com/help/index.jsp?topic=/com.arm.doc.dui0552a/BABHHGEB.html
         * Note that interrupt will bring the CPU out of the low power mode.  After exiting from low power mode,
         * interrupt will be re-enabled. */
        __WFI();
        __ISB();

        /* Sequence 8.
         * Return from Cortex-M33 Sleep Mode when the event ocurrs or the interrupt set in NVIC occurs.
         */

        /* Sequence 9.
         * Confirm the interrupt cause and perform the processing required for returning from Cortex-M33 Sleep Mode.
         */

        /* Sequence 10.
         * And then clear the interrupt cause.
         */
 #if !portJUMP_TO_IRQ_HANDLER_OF_RETURN_FACTOR
        R_BSP_IrqClearPending(irq_for_wakeup);
 #endif

        /* Sequence 11.
         * Set the interrupt causes for the normal operation to NVIC.
         */

        /* Restore NVIC ISER register from backup */
        memcpy((void *) NVIC->ISER, (void *) nvic_iser_backup, sizeof(NVIC->ISER));

        /* Sequence "12. Clear sleep request for Cortex-M33. */
        sw_spin_lock(shared_lock);
        BSP_SLEEP_CLEAR_SLEEP_REQ();
        sw_spin_unlock(shared_lock);

        /* Re-enable interrupts to allow the interrupt that brought the MPU
         * out of sleep mode to execute immediately. This will not cause a
         * context switch because all tasks are currently suspended. */
        __enable_irq();
        __ISB();

        /* Disable interrupts again to restore the LPM state. */
        __disable_irq();
    }

    configPOST_SLEEP_PROCESSING(xExpectedIdleTime);
}

#if configUSE_IDLE_HOOK

/***********************************************************************************************************************
 * Suspends tasks and sleeps, waking for each interrupt.
 *
 * @note This function will override the default weak implementation of vApplicationIdleHook() defined in port.c.
 **********************************************************************************************************************/
void vApplicationIdleHook (void)
{
    /* Enter a critical section but don't use the taskENTER_CRITICAL() method as that will mask interrupts that should
     * exit sleep mode. This must be done before suspending tasks because a pending interrupt will prevent sleep from
     * WFI, but a task ready to run will not. If a task becomes ready to run before disabling interrupts, a context
     * switch will happen. */
    __disable_irq();

    /* Don't allow a context switch during sleep processing to ensure the LPM state is restored
     * before switching from idle to the next ready task. This is done in the idle task
     * before vPortSuppressTicksAndSleep when configUSE_TICKLESS_IDLE is used. */
    vTaskSuspendAll();

    /* Save current LPM state, then sleep. */
    rm_freertos_port_sleep_preserving_lpm_with_lock(1);

    /* Exit with interrupts enabled. */
    __enable_irq();

    /* Allow context switches again. No need to yield here since the idle task yields when it loops around. */
    (void) xTaskResumeAll();
}

#endif
