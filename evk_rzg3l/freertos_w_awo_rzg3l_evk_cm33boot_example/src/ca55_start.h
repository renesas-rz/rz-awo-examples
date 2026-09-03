/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#ifndef CA55_START_H_
#define CA55_START_H_

#define CA55_RESET_VECTOR_ADDRESS     (0x0005C000) /* Please specify the address in ACPU SRAM. */

// #define RZG3L_XSPI_BASE_ADDRESS      BSP_FEATURE_XSPI_START_ADDRESS
#define RZG3L_XSPI_BASE_ADDRESS       (0x80000000)
#define RZG3L_SPIROM_BL2_BASE         (RZG3L_XSPI_BASE_ADDRESS + 0x00270000)
#define RZG3L_SPIROM_BL2_LIMIT        (RZG3L_XSPI_BASE_ADDRESS + 0x002B0000)
#define BL2_BASE                      RZG3L_SPIROM_BL2_BASE
#define RZG3L_SPIROM_BOOTPARM_SIZE    (0x200)
#define BL2_LIMIT                     RZG3L_SPIROM_BL2_LIMIT
#define BL2_BOOTPARM_SIZE             RZG3L_SPIROM_BOOTPARM_SIZE
#define RZG3L_BL2_SIZE_MAX            (BL2_LIMIT - BL2_BASE) /* This value is not checked/enforced anywhwere */

void release_reset_ca55(void);
void load_ca55_prog(void);

#endif
