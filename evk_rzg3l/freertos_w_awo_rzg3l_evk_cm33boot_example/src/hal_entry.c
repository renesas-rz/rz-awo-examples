/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "hal_data.h"
#include "xspi_init.h"
#include "FreeRTOS.h"
#include "semphr.h"
#include "blinky_thread_entry.h"

FSP_CPP_HEADER
void R_BSP_WarmStart(bsp_warm_start_event_t event);

#if BSP_CFG_MCU_LAUNCH_CA55
 #include "ca55_start.h"
#endif

FSP_CPP_FOOTER

/*******************************************************************************************************************//**
 * This function is called at various points during the startup process.  This implementation uses the event that is
 * called right before main() to set up the pins.
 *
 * @param[in]  event    Where at in the start up process the code is currently at
 **********************************************************************************************************************/
void R_BSP_WarmStart (bsp_warm_start_event_t event)
{
    if (BSP_WARM_START_RESET == event)
    {
        /* After reset, execution reaches here before initialization of the C runtime environment, clock and IRQs.
         * Perform any required processing here at this stage. */
    }

    if (BSP_WARM_START_POST_C == event)
    {
        /* C runtime environment and system clocks are setup. */

        /* Configure pins. */
        R_IOPORT_Open(&IOPORT_CFG_CTRL, &IOPORT_CFG_NAME);

        xspi_open();

#if BSP_CFG_MCU_LAUNCH_CA55
        load_ca55_prog();
        xspi_close();
        release_reset_ca55();
#endif
    }
}
