/***********************************************************************************************************************
 * File Name    : r_riic_greenpack.c
 * Description  : Contains data structures and functions used in r_riic_eeprom.c.
 **********************************************************************************************************************/
/***********************************************************************************************************************
 * DISCLAIMER
 * This software is supplied by Renesas Electronics Corporation and is only intended for use with Renesas products. No
 * other uses are authorized. This software is owned by Renesas Electronics Corporation and is protected under all
 * applicable laws, including copyright laws.
 * THIS SOFTWARE IS PROVIDED "AS IS" AND RENESAS MAKES NO WARRANTIES REGARDING
 * THIS SOFTWARE, WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING BUT NOT LIMITED TO WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT. ALL SUCH WARRANTIES ARE EXPRESSLY DISCLAIMED. TO THE MAXIMUM
 * EXTENT PERMITTED NOT PROHIBITED BY LAW, NEITHER RENESAS ELECTRONICS CORPORATION NOR ANY OF ITS AFFILIATED COMPANIES
 * SHALL BE LIABLE FOR ANY DIRECT, INDIRECT, SPECIAL, INCIDENTAL OR CONSEQUENTIAL DAMAGES FOR ANY REASON RELATED TO THIS
 * SOFTWARE, EVEN IF RENESAS OR ITS AFFILIATES HAVE BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES.
 * Renesas reserves the right, without notice, to make changes to this software and to discontinue the availability of
 * this software. By using this software, you agree to the additional terms and conditions found by accessing the
 * following link:
 * http://www.renesas.com/disclaimer
 *
 * Copyright (C) 2021 Renesas Electronics Corporation. All rights reserved.
 ***********************************************************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "r_riic_greenpack.h"
#include "r_riic_pmic.h"
#include "task.h"


/*******************************************************************************************************************//**
 * @addtogroup r_iic_master_ep
 * @{
 **********************************************************************************************************************/

/*
 * Global Variables
 */

/* Reading IIC call back event through i2c_master callback */
static volatile i2c_master_event_t i2c_event = I2C_MASTER_EVENT_ABORTED;

/*
 * private function declarations
 */
static fsp_err_t validate_i2c_event(void);

/*******************************************************************************************************************//**
 *  @brief       initialize IIC master module
 *  @param[IN]   None
 *  @retval      FSP_SUCCESS                  Upon successful open and start of timer
 *  @retval      Any Other Error code apart from FSP_SUCCESS is  Unsuccessful open or start
 **********************************************************************************************************************/
fsp_err_t init_greenpack(void)
{
    fsp_err_t err     = FSP_SUCCESS;

    /* opening IIC master module */
    err = R_RIIC_MASTER_Open (&g_i2c_greenpack_ctrl, &g_i2c_greenpack_cfg);
    return err;
}


/*******************************************************************************************************************//**
 *  @brief       DeInitialize IIC master module
 *  @param[IN]   None
 *  @retval      None
 **********************************************************************************************************************/
fsp_err_t deinit_greenpack(void)
{
    fsp_err_t err     = FSP_SUCCESS;

    /* close open modules */
    err =  R_RIIC_MASTER_Close (&g_i2c_greenpack_ctrl);
    return err;
}
/*******************************************************************************************************************//**
 *  @brief       GreenPack Control
 *  @param[IN]
 *  @retval      FSP_SUCCESS
 *  @retval      Any Other Error code apart from FSP_SUCCES  Unsuccessful write or read
 **********************************************************************************************************************/
fsp_err_t write_greenpack(uint8_t *data, uint32_t size)
{
    fsp_err_t err   = FSP_SUCCESS;

    /* reset i2c_event */
    i2c_event = (i2c_master_event_t)RESET_VALUE;

    /* Write data to GreenPack  */
    err = R_RIIC_MASTER_Write (&g_i2c_greenpack_ctrl, data, size, false);
    if (FSP_SUCCESS != err)
    {
        return err;
    }
    else
    {
        err = validate_i2c_event();
        if (FSP_ERR_TRANSFER_ABORTED == err)
        {
            return err;
        }
    }
    return err;
}

/*******************************************************************************************************************//**
 *  @brief       GreenPack Control
 *  @param[IN]
 *  @retval      FSP_SUCCESS
 *  @retval      Any Other Error code apart from FSP_SUCCES  Unsuccessful write or read
 **********************************************************************************************************************/
fsp_err_t read_greenpack(uint8_t adr, uint8_t *data, uint32_t size)
{
    fsp_err_t err   = FSP_SUCCESS;

    /* reset i2c_event */
    i2c_event = (i2c_master_event_t)RESET_VALUE;

    /* Write data to GreenPack  */
    err = R_RIIC_MASTER_Write (&g_i2c_greenpack_ctrl, &adr, 1, true);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    err = validate_i2c_event();
    if (FSP_ERR_TRANSFER_ABORTED == err)
    {
        return err;
    }

    /* reset i2c_event */
    i2c_event = (i2c_master_event_t)RESET_VALUE;

    /* Read data to GreenPack  */
    err = R_RIIC_MASTER_Read (&g_i2c_greenpack_ctrl, data, size, false);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    err = validate_i2c_event();
    if (FSP_ERR_TRANSFER_ABORTED == err)
    {
        return err;
    }

    return err;
}

/*******************************************************************************************************************//**
 *  @brief      User callback function
 *  @param[in]  p_args
 *  @retval None
 **********************************************************************************************************************/
void i2c_greenpack_callback(i2c_master_callback_args_t *p_args)
{
    if (NULL != p_args)
    {
        /* capture callback event for validating the i2c transfer event*/
        i2c_event = p_args->event;
    }
}

/*******************************************************************************************************************//**
 *  @brief       Validate i2c receive/transmit  based on required write read operation
 *
 *  @param[in]   None
 *
 *  @retval      FSP_SUCCESS                       successful event receiving returns FSP_SUCCESS
 *               FSP_ERR_TRANSFER_ABORTED          Either on timeout elapsed or received callback event is
 *                                                 I2C_MASTER_EVENT_ABORTED
 **********************************************************************************************************************/
static fsp_err_t validate_i2c_event(void)
{
    uint32_t volatile local_time_out = 0xFFFFFFFF;

    do {
        /* This is to avoid infinite loop */
        --local_time_out;

        if(TIMEOUT_VALUE == local_time_out)
        {
            return FSP_ERR_TRANSFER_ABORTED;
        }

    } while(i2c_event == RESET_VALUE);

    if(i2c_event != I2C_MASTER_EVENT_ABORTED)
    {
        i2c_event = (i2c_master_event_t)RESET_VALUE;  // Make sure this is always Reset before return
        return FSP_SUCCESS;
    }

    i2c_event = (i2c_master_event_t)RESET_VALUE; // Make sure this is always Reset before return
    return FSP_ERR_TRANSFER_ABORTED;
}

#define GREENPAK_PMIC_REG_TIMEOUT_MS  (100U)
static fsp_err_t update_greenpak_pmic_reg_bit(uint8_t addr, uint8_t bit, bool const is_assert, bool const is_greenpak)
{
    fsp_err_t err_iic;
    uint8_t   write_data[2];
    uint8_t   read_data;

    write_data[0] = addr;
    write_data[1] = is_assert ? (uint8_t) (0x01 << bit) : (uint8_t) ~(0x01 << bit);

    /* Read current register value */
    uint32_t retry = 0U;
    do {
        err_iic = is_greenpak ? read_greenpack(write_data[0], &read_data, 1)
                              : read_pmic(write_data[0], &read_data, 1);
        if ((++retry >= GREENPAK_PMIC_REG_TIMEOUT_MS) && (FSP_SUCCESS != err_iic)) {
            return err_iic;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    } while (err_iic != FSP_SUCCESS);

    write_data[1] = is_assert ? (uint8_t) (write_data[1] | read_data)
                              : (uint8_t) (write_data[1] & read_data);

    err_iic = is_greenpak ? write_greenpack(write_data, 2) : write_pmic(write_data, 2);
    if (FSP_SUCCESS != err_iic) {
        return err_iic;
    }

    /* Read back and verify */
    retry = 0U;
    do {
        err_iic = is_greenpak ? read_greenpack(write_data[0], &read_data, 1)
                              : read_pmic(write_data[0], &read_data, 1);
        if ((++retry >= GREENPAK_PMIC_REG_TIMEOUT_MS) && (FSP_SUCCESS != err_iic)) {
            return err_iic;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    } while (err_iic != FSP_SUCCESS && read_data != write_data[1]);

    return FSP_SUCCESS;
}

static fsp_err_t update_greenpak_reg_bit(uint8_t addr, uint8_t bit, bool const is_assert)
{
    return update_greenpak_pmic_reg_bit(addr, bit, is_assert, true);
}

static fsp_err_t update_pmic_reg_bit(uint8_t addr, uint8_t bit, bool const is_assert)
{
    return update_greenpak_pmic_reg_bit(addr, bit, is_assert, false);
}

typedef struct {
    uint8_t reg;
    uint8_t bit;
    bool    value;
    bool    skip_in_s2r_mode;
} pmic_reg_op_t;

static const pmic_reg_op_t allon_to_awo_ops[] = {
    {0x27, 1, false, true /* skip in AWO S2R mode */ }, /* BUCK2 Enable SLEEP = 0 */
    {0x35, 1, true, false},  /* BUCK4 Enable SLEEP = 1 */
    {0x3c, 1, true, false},  /* BUCK5 Enable SLEEP = 1 */
    {0x54, 7, false, true /* skip in AWO S2R mode */ }, /* LDO3 Enable SLEEP = 0 */
    {0x80, 0, false, false}, /* MPIO0 Assertion = 0 */
    {0x80, 2, false, false}, /* MPIO2 Assertion = 0 */
};

fsp_err_t greenpak_allon_to_awo(awo_mode_t awo_s2r_mode)
{
    fsp_err_t err = init_pmic();
    if (FSP_SUCCESS != err) {
        return err;
    }

    for (uint32_t i = 0; i < sizeof(allon_to_awo_ops) / sizeof(pmic_reg_op_t); i++) {
        if (awo_s2r_mode == AWO_S2R_MODE && allon_to_awo_ops[i].skip_in_s2r_mode) {
            continue;
        }
        err = update_pmic_reg_bit(allon_to_awo_ops[i].reg, allon_to_awo_ops[i].bit, allon_to_awo_ops[i].value);
        if (FSP_SUCCESS != err) {
            goto end_before_greenpak;
        }
    }

    deinit_pmic();

    err = init_greenpack();
    if (FSP_SUCCESS != err) {
        return err;
    }

    /* SLP_EN_REQ = 0 */
    err = update_greenpak_reg_bit(0xf4, 0, false);
    if (FSP_SUCCESS != err) {
        goto end;
    }
    /* SLP_EN_REQ =1 */
    err = update_greenpak_reg_bit(0xf4, 0, true);
    if (FSP_SUCCESS != err) {
        goto end;
    }

end:
    deinit_greenpack();
    return err;
end_before_greenpak:
    deinit_pmic();
    return err;
}

fsp_err_t greenpak_awo_to_allon(void)
{
    uint8_t read_data;

    /* Status Register 1 READ */
    fsp_err_t err_iic = init_greenpack();
    if (FSP_SUCCESS != err_iic) {
        return err_iic;
    }

    uint32_t retry = 0U;
    do {
        err_iic = read_greenpack(0xf5, &read_data, 1);
        if ((++retry >= GREENPAK_PMIC_REG_TIMEOUT_MS) && (FSP_SUCCESS != err_iic)) {
            goto end;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    } while(err_iic != FSP_SUCCESS);

    if(!(read_data & 0x01))
    {
        /* SLP_EN_STS is already on */
        err_iic = FSP_ERR_IN_USE;
        goto end;
    }

    /* SLP_EN_REQ = 0 */
    err_iic = update_greenpak_reg_bit(0xf4, 0, false);
    if (FSP_SUCCESS != err_iic) {
        goto end;
    }
    /* SLP_EN_REQ =1 */
    update_greenpak_reg_bit(0xf4, 0, true);
    if (FSP_SUCCESS != err_iic) {
        goto end;
    }

    vTaskDelay(pdMS_TO_TICKS(100));

end:
    deinit_greenpack();
    return err_iic;
}


/*******************************************************************************************************************//**
 * @} (end addtogroup r_iic_master_ep)
 **********************************************************************************************************************/
