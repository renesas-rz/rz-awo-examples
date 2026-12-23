/*
* Copyright (c) 2020 - 2026 Renesas Electronics Corporation and/or its affiliates
*
* SPDX-License-Identifier: BSD-3-Clause
*/

#include "xspi_init.h"

#define TZC_GATE_KEEP_OPEN_ALLFLT          (0x0000000FUL) /* Open all filter unit */
#define TZC_SPECUL_DIS_PREFETCH            (0x00000003UL) /* Disable pre-fetch */
#define TZC_RGN_ATTR_EN_ALLFLT             (0x0000000FUL) /* Enable all filter unit */
#define TZC_RGN_ID_ACC_EN_RDWR_NSAID0_1    (0x000F000FUL) /* Enable NSAIDW<x>: 0, 1, NSAIDR<x>: 0, 1   */

#define G3L_SYSC_MAP_XSPI_CS0_START        (0x20000000)
#define G3L_SYSC_MAP_XSPI_CS0_END          (0x27FFFFFF)
#define G3L_SYSC_MAP_XSPI_CS1_START        (0x28000000)
#define G3L_SYSC_MAP_XSPI_CS1_END          (0x2fFFFFFF)
#define G3L_GPIO_XSPI_POC_18               (0x00000001)
#define G3L_GPIO_XSPI_HIZ_SORST_N_1        (R_GPIO_XSPI_HIZ_SORST_N_Msk)
#define G3L_CPG_XSPI_SSEL_800M             (0U << R_CPG_CPG_XSPI_SSEL_SEL_XSPI_SET_Pos)
#define G3L_CPG_XSPI_DDIV_8                (0x00000003 << R_CPG_CPG_XSPI_DDIV_DIV_XSPI_SET_Pos)
#define G3L_GPIO_IOLH_35_L_18              (0x00000000)
#define G3L_GPIO_IOLH_35_H_18              (0x00000000)
#define G3L_GPIO_IOLH_36_L_18              (0x00000000)
#define G3L_GPIO_IOLH_36_H_18              (0x00000000)

static uint32_t CPG_SPI_SSEL_val = 0;
static uint32_t CPG_SPI_DDIV_val = 0;

/*******************************************************************************************************************//**
 * @brief  Open r_xspi_qspi driver
 *
 **********************************************************************************************************************/
void xspi_open (void)
{
    uint32_t dat = 0;

    // Fix an issue where Linux changes XSPI_CKP, XSPI_CS0#, and XSPI_RST0# to port mode.
    R_GPIO->PMC_35 = 0x1F;

    /*** Initialize TZC-400 for xSPI ***/
    R_TZC_XSPI->REGION_ATTRIBUTES_0 = TZC_RGN_ATTR_EN_ALLFLT;
    R_TZC_XSPI->REGION_ID_ACCESS_0  = TZC_RGN_ID_ACC_EN_RDWR_NSAID0_1;
    R_TZC_XSPI->GATE_KEEPER         = TZC_GATE_KEEP_OPEN_ALLFLT;
    R_TZC_XSPI->SPECULATION_CTRL    = TZC_SPECUL_DIS_PREFETCH;

    /* Set xSPI CS0 Start Address */
    dat = G3L_SYSC_MAP_XSPI_CS0_START; // MAP_STAADD_CS0 = 0x20000000
    R_SYSC->SYS_XSPI_MAP_STAADD_CS0 = dat;

    /* Set xSPI CS0 End Address */
    dat = G3L_SYSC_MAP_XSPI_CS0_END;   // MAP_ENDADD_CS0 = 0x27FFFFFF
    R_SYSC->SYS_XSPI_MAP_ENDADD_CS0 = dat;

    /* Set xSPI CS1 Start Address */
    dat = G3L_SYSC_MAP_XSPI_CS1_START; // MAP_STAADD_CS1 = 0x28000000
    R_SYSC->SYS_XSPI_MAP_STAADD_CS1 = dat;

    /* Set xSPI CS1 End Address */
    dat = G3L_SYSC_MAP_XSPI_CS1_END;   // MAP_ENDADD_CS1 = 0x2FFFFFFF
    R_SYSC->SYS_XSPI_MAP_ENDADD_CS1 = dat;

    /* Backup register value */
    CPG_SPI_SSEL_val = R_CPG->CPG_XSPI_SSEL;
    CPG_SPI_DDIV_val = R_CPG->CPG_XSPI_DDIV;

    /* Set xSPI clock */
    /* Select 800MHz */
    dat  = 0;
    dat |= R_CPG_CPG_XSPI_SSEL_SEL_XSPI_WEN_Msk; // write enable
    dat |= G3L_CPG_XSPI_SSEL_800M;               // SEL_XSPI_SET[1:0] = 00b:800MHz
    R_CPG->CPG_XSPI_SSEL = dat;

    /* Divisor=1/8 */
    dat  = 0;
    dat |= R_CPG_CPG_XSPI_DDIV_DIV_XSPI_WEN_Msk;    // write enable
    dat |= G3L_CPG_XSPI_DDIV_8;                     // DIV_XSPI_SET[2:0] = 011b:1/8
    R_CPG->CPG_XSPI_DDIV = dat;

    /* Set XSPI IO Voltage Mode Control */
    dat              = G3L_GPIO_XSPI_POC_18;        // XSPI_POC[1:0] = 01b: I/O domain voltage 1.8V
    R_GPIO->XSPI_POC = dat;

    /* Set XSPI/OCTA Output Enable Control  */
    dat              = G3L_GPIO_XSPI_HIZ_SORST_N_1; // SORST_N = 1: Unlock Hi-Z
    R_GPIO->XSPI_HIZ = dat;                         // TODO: Temporarily register/value name

    /* Set Driving Ability Control  */
    dat               = G3L_GPIO_IOLH_35_L_18;      // XSPI_DS = XSPI_CS1# = XSPI_CS0# = XSPI_CKP = 00b: 5.2mA[1.8V]
    R_GPIO->IOLH_35_L = dat;

    /* Set Driving Ability Control  */
    dat               = G3L_GPIO_IOLH_35_H_18;      // XSPI_RST0# = 00b: 5.2mA[1.8V]
    R_GPIO->IOLH_35_H = dat;

    /* Set Driving Ability Control  */
    dat               = G3L_GPIO_IOLH_36_L_18;      // XSPI_IO3 = XSPI_IO2 = XSPI_IO1 = XSPI_IO0 = 00b: 5.2mA[1.8V]
    R_GPIO->IOLH_36_L = dat;

    /* Set Driving Ability Control  */
    dat               = G3L_GPIO_IOLH_36_H_18;      // XSPI_IO7 = XSPI_IO6 = XSPI_IO5 = XSPI_IO4 = 00b: 5.2mA[1.8V]
    R_GPIO->IOLH_36_H = dat;

    /* Open xSPI driver */
    g_qspi0.p_api->open(g_qspi0.p_ctrl, g_qspi0.p_cfg);
}

/*******************************************************************************************************************//**
 * @brief  Pre-initialize function for r_xspi_qspi driver
 *
 * Specify this function to "Extra->Pre initialize function" of the SmartCconfigurator property of the r_xspi_qspi
 * driver.
 *
 **********************************************************************************************************************/
fsp_err_t xspi_pre_init (spi_flash_api_t const * p_api, xspi_qspi_instance_ctrl_t * p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_api);
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_SUCCESS;
}

/*******************************************************************************************************************//**
 * @brief  Post-initialize function for r_xspi_qspi driver
 *
 * Specify this function to "Extra->Post initialize function" of the SmartCconfigurator property of the r_xspi_qspi
 * driver.
 *
 **********************************************************************************************************************/
fsp_err_t xspi_post_init (spi_flash_api_t const * p_api, xspi_qspi_instance_ctrl_t * p_ctrl)
{
    FSP_PARAMETER_NOT_USED(p_api);
    FSP_PARAMETER_NOT_USED(p_ctrl);

    return FSP_SUCCESS;
}

void xspi_close (void)
{
    g_qspi0.p_api->close(g_qspi0.p_ctrl);

#if BSP_CFG_MCU_LAUNCH_CA55
    R_CPG->CPG_XSPI_SSEL = CPG_SPI_SSEL_val;
    R_CPG->CPG_XSPI_DDIV = CPG_SPI_DDIV_val;
#endif

    R_BSP_MODULE_RSTON(FSP_IP_XSPI, 0);
}
