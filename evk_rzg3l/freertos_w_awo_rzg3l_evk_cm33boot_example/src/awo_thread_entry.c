#include <stdio.h>
#include "awo_thread.h"
#include "ca55_start.h"
#include "r_riic_greenpack.h"
#include "xspi_init.h"
/* AWO Thread entry function */
/* pvParameters contains TaskHandle_t */

typedef enum{
    PSTATE_CORE_ON       = 0b1000U,   /* 00_1000b: ON */
    PSTATE_CORE_OFF_EMU  = 0b0001U,   /* 00_0001b: OFF (Emulated) */
    PSTATE_CORE_OFF      = 0U,        /* 00_0000b: OFF */
} pstate_core_t;

typedef enum{
    PSTATE_CLUSTER_ON       = 0b1001000U,   /* 100_1000b: ON */
    PSTATE_CLUSTER_OFF_EMU  = 0b0000001U,   /* 000_0001b: OFF (Emulated) */
    PSTATE_CLUSTER_OFF      = 0U,           /* 000_0000b: OFF */
} pstate_cluster_t;

#define CA55_CORE_NUM               (4)
#define OTP_BASE                    (*(volatile uint32_t *)0x41860000U)
#define CPG_RST_CST                 (*(volatile uint32_t *)(R_SYSC_BASE + 0x0824))

/* resolve warning: implicit declaration of function */
void stdio_close(void);
int stdio_read(uint8_t *pbyBuffer, uint32_t uiCount);
int stdio_write(const uint8_t * pbyBuffer, uint32_t uiCount);
#define NOTIFY(a)  stdio_write((const uint8_t*)a, sizeof(a))

static void transition_to_awo(void);
static void transition_to_allon(void);
static void p_channel_control_handshake_cluster(pstate_cluster_t pstate);
static void p_channel_control_handshake_core(uint32_t core, pstate_core_t pstate);

static void ca55_warm_reset(void);
static void ca55_warm_reset_release(void);

static uint8_t string_buf[32] = {0};
static TaskHandle_t awo_thread;
void sysc_lpm_isr()
{
    /* Save context if RTOS is used */
    FSP_CONTEXT_SAVE

    IRQn_Type irq = R_FSP_CurrentIrqGet();

    /* Clear pending IRQ to make sure it doesn't fire again after exiting */

    R_BSP_IrqStatusClear(irq);

    /* Clear SYSC register in the ISR to guard against IRQ firing after the ISR has finished. */
    R_SYSC->SYS_LP_CTL5_b.CA55SLEEP0_F = 0;
    R_SYSC->SYS_LP_CTL5_b.CA55SLEEP1_F = 0;
    R_SYSC->SYS_LP_CTL5_b.CA55SLEEP2_F = 0;
    R_SYSC->SYS_LP_CTL5_b.CA55SLEEP3_F = 0;

    BaseType_t xWoken = pdFALSE;
    vTaskNotifyGiveFromISR(awo_thread, &xWoken);
    portYIELD_FROM_ISR(xWoken);

    /* Restore context if RTOS is used */
    FSP_CONTEXT_RESTORE
}

void awo_thread_entry(void *pvParameters)
{
    FSP_PARAMETER_NOT_USED (pvParameters);
    awo_thread = xTaskGetCurrentTaskHandle();
    R_BSP_IrqEnable(SYSC_LPM_INT_IRQn);

    while (1)
    {
        ulTaskNotifyTake(pdFALSE, portMAX_DELAY);
        NOTIFY("CM33: AWO request accept.\r\n");

        /* ALLON to AWO */
        transition_to_awo();

        NOTIFY("Hit any key to go to ALLON mode.\r\n");
        stdio_read(string_buf,sizeof(string_buf));
        NOTIFY("\r\n");

        NOTIFY("CM33: Set GreenPAK to ALL_ON\r\n");
        /* AWO to ALLON */
        transition_to_allon();
        NOTIFY("CM33: CA55 start\r\n");
        stdio_close();

        xspi_open();
        load_ca55_prog();
        xspi_close();

        /* Release system boot Cortex-A55. */
        ca55_warm_reset_release();
    }
}

static void ca55_warm_reset(void)
{
    while(R_SYSC->SYS_LP_CA55CK_CTL4 != 0x00000000)
    {
        vTaskDelay(1);
    }

    while ((R_SYSC->SYS_LP_CTL1_b.CA55SLEEP_ACK & 0x01) != 0x01)
    {
        vTaskDelay(1);
    }

    /*
     * Cortex-A55 Core P-Channel Control
     * Cortex-A55 Cluster P-Channel Control
     */
    for (uint32_t core = 0; core < CA55_CORE_NUM; core++)
    {
        p_channel_control_handshake_core(core, PSTATE_CORE_OFF);
    }
    p_channel_control_handshake_cluster(PSTATE_CLUSTER_OFF);
}

static void ca55_warm_reset_release(void)
{
    /* Set Cortex-A55 Core0 Reset vector address. */
    R_SYSC->SYS_CA55_CFG_RVAH0 = 0;
    R_SYSC->SYS_CA55_CFG_RVAL0 = CA55_RESET_VECTOR_ADDRESS;

    /* Step 12: Reset release setting for Cortex-A55 */
    R_CPG->CPG_RST_CA55_2 = 0x00070007;
    while((R_CPG->CPG_RSTMON_CA55_2 & 0x00000007) == 0x00000007)
    {
        vTaskDelay(1);
    }
    R_CPG->CPG_RST_CA55_1 = 0x3FFF3FFF;
    while((R_CPG->CPG_RSTMON_CA55_1 & 0x00003FFF) == 0x00003FFF)
    {
        vTaskDelay(1);
    }

    /* Step 13: Cortex-A55 Q-Channel Control */
    R_SYSC->SYS_LP_CA55CK_CTL2 = 0x00000F3E;
    while(R_SYSC->SYS_LP_CA55CK_CTL3 != 0x00000F1E)
    {
        vTaskDelay(1);
    }

    /* Step 14:
     * Cortex-A55 Cluster P-Channel Control
     * Cortex-A55 Core P-Channel Control
     */
    p_channel_control_handshake_cluster(PSTATE_CLUSTER_ON);
    p_channel_control_handshake_core(0, PSTATE_CORE_ON);
}

static void p_channel_control_handshake_core(uint32_t core, pstate_core_t pstate)
{
    /* Core P-Channel Control handshake sequence:
     * 1. Assert PREQ with PSTATE to Core
     * 2. Retry PREQ assert if CA55 denies the control (PDENY_MON=1)
     * 3. Wait until the control is accepted (PACCEPT_MON=1)
     * 4. Deassert PREQ
     */
    static volatile uint32_t *pch_ctl_reg[CA55_CORE_NUM] =
    {
        &(R_CPG->CPG_CORE0_PCHCTL),
        &(R_CPG->CPG_CORE1_PCHCTL),
        &(R_CPG->CPG_CORE2_PCHCTL),
        &(R_CPG->CPG_CORE3_PCHCTL)
    };

    static const volatile uint32_t *pch_mon_reg[CA55_CORE_NUM] =
    {
        &(R_CPG->CPG_CORE0_PCHMON),
        &(R_CPG->CPG_CORE1_PCHMON),
        &(R_CPG->CPG_CORE2_PCHMON),
        &(R_CPG->CPG_CORE3_PCHMON)
    };

    do {
        /* PREQ Assert with PSTATE to Core */
        *pch_ctl_reg[core] = pstate << 16 | 0x00000001;
        vTaskDelay(1);
    } while ((*pch_mon_reg[core] & 0x2) == 0x2);

    /* Wait until the control is accepted */
    while(*pch_mon_reg[core] != 0x1)
    {
        vTaskDelay(1);
    }

    /* Deassert PREQ */
    *pch_ctl_reg[core] = pstate << 16 | 0x00000000;
    while(*pch_mon_reg[core] != 0x0)
    {
        vTaskDelay(1);
    }
}

static void p_channel_control_handshake_cluster(pstate_cluster_t pstate)
{
    /* Cluster P-Channel Control handshake sequence:
     * 1. Assert PREQ with PSTATE to Cluster
     * 2. Retry PREQ assert if CA55 denies the control (PDENY_MON=1)
     * 3. Wait until the control is accepted (PACCEPT_MON=1)
     * 4. Deassert PREQ
     */
    do {
        /* PREQ Assert with PSTATE to Cluster */
        R_CPG->CPG_CLUSTER_PCHCTL = pstate << 16 | 0x00000001;
        vTaskDelay(1);
    } while (R_CPG->CPG_CLUSTER_PCHMON_b.PDENY_MON == 1);

    /* Wait until the control is accepted */
    while(R_CPG->CPG_CLUSTER_PCHMON_b.PACCEPT_MON != 1)
    {
        vTaskDelay(1);
    }

    /* Deassert PREQ */
    R_CPG->CPG_CLUSTER_PCHCTL = pstate << 16 | 0x00000000;
    while(R_CPG->CPG_CLUSTER_PCHMON != 0x0)
    {
        vTaskDelay(1);
    }
}

static void transition_to_awo()
{
    /* Step 1 to 3: Operate on Cortex-A55 side to transition to sleep mode */

    /* Step 4: Warm reset for Cortex-A55 */
    ca55_warm_reset();

    /* Step 5: Cortex-A55 Q-Channel Control */
    R_SYSC->SYS_LP_CA55CK_CTL2 = 0x0000001E;
    while(R_SYSC->SYS_LP_CA55CK_CTL3 != 0x0000001E)
    {
        vTaskDelay(1);
    }
    R_SYSC->SYS_LP_CA55CK_CTL2 = 0x00000000;
    while(R_SYSC->SYS_LP_CA55CK_CTL3 != 0x00000000)
    {
        vTaskDelay(1);
    }

    /* Step: 6: Clock stop setting for Cortex-A55 */
    R_CPG->CPG_CLKON_CA55 = 0x03FF0000;

    /* Step 7: Reset assert setting for Cortex-A55 */
    R_CPG->CPG_RST_CA55_1 = 0x3FFF0000;
    while(R_CPG->CPG_RSTMON_CA55_1 != 0x00003FFF)
    {
        vTaskDelay(1);
    }
    R_CPG->CPG_RST_CA55_2 = 0x00070000;
    while(R_CPG->CPG_RSTMON_CA55_2 != 0x00000007)
    {
        vTaskDelay(1);
    }

    /* Step 7.5: Module, clock stop and reset assert setting for peripheral modules and system bus in PD_ISO. */
    R_CPG->CPG_PWRDN_IP1 = 0xFF07FF07;
    R_CPG->CPG_PWRDN_IP2 = 0x00130013;

    /* Step 8: Module stop setting for peripheral modules and system bus in PD_ISO */
    R_CPG->CPG_BUS_ACPU_MSTOP = 0x00070007;
    R_CPG->CPG_BUS_PERI_COM_MSTOP = 0x3FFF3FFF;
    R_CPG->CPG_BUS_PERI_DDR_MSTOP = 0x00030003;
    R_CPG->CPG_BUS_PERI_VIDEO1_MSTOP = 0xFFFFFFFF;
    R_CPG->CPG_BUS_PERI_VIDEO2_MSTOP = 0x00010001;
    R_CPG->CPG_PWRDN_MSTOP = 0x00010001;

    /* Step 9: Clock stop setting for peripheral modules and system bus in PD_ISO. */
    R_CPG->CPG_CLKON_AXI_ACPU_BUS = 0x01EA0000;
    R_CPG->CPG_CLKON_AXI_COM_BUS = 0x01010000;
    R_CPG->CPG_CLKON_PERI_COM = 0x01010000;
    R_CPG->CPG_CLKON_PERI_DDR = 0x00010000;
    R_CPG->CPG_CLKON_AXI_TZCDDR = 0x007F0000;
    R_CPG->CPG_CLKON_AXI_VIDEO_BUS = 0x01050000;
    R_CPG->CPG_CLKON_PERI_HPB = 0x0001000;
    R_CPG->CPG_CLKON_MCPU_PERI = 0x00070000;
    R_CPG->CPG_PWRDN_CLKON = 0x00010001;

    /* Step 10: Reset assert setting for peripheral modules and system bus in PD_ISOVCC. */
    R_CPG->CPG_RST_AXI_ACPU_BUS = 0x00010000;
    R_CPG->CPG_RST_AXI_COM_BUS = 0x00030000;
    R_CPG->CPG_RST_AXI_PERI_COM = 0x00030000;   /* CPG_RST_PERI_COM->CPG_RST_AXI_PERI_COM */
    R_CPG->CPG_RST_PERI_DDR = 0x00010000;
    R_CPG->CPG_RST_AXI_TZCDDR = 0x003F0000;
    R_CPG->CPG_RST_AXI_VIDEO_BUS = 0x00030000;
    R_CPG->CPG_RST_PERI_VIDEO = 0x00030000;
    R_CPG->CPG_RST_PERI_HPB = 0x00010000;
    R_CPG->CPG_RST_MCPU_PERI = 0x00010000;
    R_CPG->CPG_RST_PERI_CPU = 0x00020000;
    R_CPG->CPG_PWRDN_RST = 0x00010001;

    /* (Skip) Step 11: Clock stop setting and reset assert setting for Cortex-M33 */

    /* Step 12: CSI,DSI,USB PHY Power Ready control (if using CSI,DSI,USB)　*/
    R_SYSC->SYS_PWRRDY_N_b.PWRRDY_N = 0b111;

    /* Step 13: Reset assert for PCIE */
    R_CPG->CPG_RST_PCI = 0x00010000;

    /* Step 14: PLLn Standby (n = 1,4,6,7) */
    R_CPG->CPG_PLL1_STBY = 0x00010000;
    R_CPG->CPG_PLL4_STBY = 0x00010000;
    R_CPG->CPG_PLL6_STBY = 0x00010000;
    R_CPG->CPG_PLL7_STBY = 0x00010000;

    /* Step 15: Reset assert for CPG */
    R_SYSC->SYS_PD_ISO_CTRL = 0x0000FE00;   /* ([8]=0：Reset Force Assert) */

    /* Step 16: Enable the isolation cell for PD_ISOVCC. */
    R_SYSC->SYS_PD_ISO_CTRL = 0x0000FE01;
    R_SYSC->SYS_ISO_IOBUF_SE18_CTRL = 0x00000000;

    /* Shut down the power supply for PD_ISOVCC from PMIC via I2C. */
    fsp_err_t err = greenpak_allon_to_awo(AWO_S2R_MODE);
    if (FSP_SUCCESS != err)
    {
        NOTIFY("CM33 FATAL ERROR: Failed to power down via PMIC.\r\n");
        NOTIFY("ERROR CODE: ");
        char error_string[32] = {0};
        snprintf(error_string, sizeof(error_string), "%d", err);
        NOTIFY(error_string);
        NOTIFY("\r\n");
        while(1)
        {
            vTaskDelay(portMAX_DELAY);
        }
    }
}

static void transition_to_allon(void)
{
    /* Step 1: Supply the power for PD_ISO from PMIC via I2C */
    fsp_err_t err = greenpak_awo_to_allon();
    if (FSP_SUCCESS != err)
    {
        NOTIFY("CM33 FATAL ERROR: Failed to power up via PMIC.\r\n");
        NOTIFY("ERROR CODE: ");
        char error_string[32] = {0};
        snprintf(error_string, sizeof(error_string), "%d", err);
        NOTIFY(error_string);
        NOTIFY("\r\n");
        while(1)
        {
            vTaskDelay(portMAX_DELAY);
        }
    }

    /* Step 2: Disable the isolation cell for PD_ISO */
    R_SYSC->SYS_PD_ISO_CTRL = 0x0000FE00;
    R_SYSC->SYS_ISO_IOBUF_SE18_CTRL = 0x00000001;

    /* Step 3: Reset deassert for CPG */
    R_SYSC->SYS_PD_ISO_CTRL = 0x0000FF00;   /* ([8]=1：Reset Normal Control) */

    /* Step 3.5: PLLn ON (n = 1,4,6,7) */
    R_CPG->CPG_PLL1_STBY = 0x00010001;
    R_CPG->CPG_PLL4_STBY = 0x00010001;
    R_CPG->CPG_PLL6_STBY = 0x00010001;
    R_CPG->CPG_PLL7_STBY = 0x00010001;

    /* PLLn ON Check (after Isolation Enable OFF) */
    while(  R_CPG->CPG_PLL1_MON != 0x00000011 ||
            R_CPG->CPG_PLL4_MON != 0x00000011 ||
            R_CPG->CPG_PLL6_MON != 0x00000011 ||
            R_CPG->CPG_PLL7_MON != 0x00000011)
    {
        vTaskDelay(1);
    }

    /* Step 4: Initial setting of DDR PHY for return to ALL_ON mode. */
    R_CPG->CPG_PWRDN_IP2 = 0x00130012;
    R_CPG->CPG_CLKON_DDR = 0x00010001;
    R_CPG->CPG_PWRDN_CLKON = 0x00010000;
    while((R_CPG->CPG_CLKMON_DDR & 0x00000001) != 0x00000001)
    {
        vTaskDelay(1);
    }
    R_CPG->CPG_CLKON_DDR = 0x00010000;

    /* Step 5: Clock start setting for desired peripheral modules in PD_ISO. */
    R_CPG->CPG_CLKON_LCDC = 0x00070007;
    R_CPG->CPG_CLKON_H264 = 0x00030003;
    R_CPG->CPG_CLKON_BSC = 0x00010001;
    R_CPG->CPG_PWRDN_IP1 = 0xFF030000;
    R_CPG->CPG_PWRDN_IP2 = 0x00130000;
    R_CPG->CPG_CLKON_USB = 0x001F001F;
    while((R_CPG->CPG_CLKMON_USB & 0x0000001F) != 0x0000001F)
    {
        vTaskDelay(1);
    }
    R_CPG->CPG_CLKON_USB = 0x001F0000;

    /* Step 6: CSI,DSI,USB PHY Power Ready control (if using CSI,DSI,USB) */
    R_SYSC->SYS_PWRRDY_N = 0;
    R_CPG->CPG_RST_USB = 0x001F0000;

    /* Step 7: Reset deassert for PCIE (if use PCIe) */
    R_CPG->CPG_RST_PCI = 0x00010001;

    /* Step 8-1: Restore of SRAM_Repair_Data */
    uint32_t otp_reg = OTP_BASE;
    OTP_BASE = (otp_reg & ~0x10U);
    R_CPG->CPG_RET_FUNC2 = 0x00000006;
    R_CPG->CPG_RET_FUNC1 = 0x00010000;
    R_CPG->CPG_RET_FUNC1 = 0x00010001;
    while ((R_CPG->CPG_RET_FUNC3 & 0x00000001) != 0x00000001)
    {
        vTaskDelay(1);
    }
    OTP_BASE = otp_reg;

    /* Step 8-2: Clock start setting for system bus and desired peripheral modules in PD_ISO. */
    R_CPG->CPG_CLKON_AXI_ACPU_BUS = 0x01EA01EA;
    R_CPG->CPG_CLKON_AXI_COM_BUS = 0x01010101;
    R_CPG->CPG_CLKON_PERI_COM = 0x01010101;
    R_CPG->CPG_CLKON_PERI_DDR = 0x00010001;
    R_CPG->CPG_CLKON_AXI_TZCDDR = 0x00010001;
    R_CPG->CPG_CLKON_AXI_VIDEO_BUS = 0x01050105;
    R_CPG->CPG_CLKON_PERI_HPB = 0x00010001;
    R_CPG->CPG_CLKON_MCPU_PERI = 0x00070007;
    R_CPG->CPG_PWRDN_IP1 = 0xFF070000;
    R_CPG->CPG_PWRDN_CLKON = 0x00010000;
    R_CPG->CPG_CLKON_DDR = 0x00010001;

    /* Step 9: Release reset setting for system bus and desired peripheral modules in PD_ISO. */
    R_CPG->CPG_PWRDN_RST = 0x00010000;
    R_CPG->CPG_RST_AXI_ACPU_BUS = 0x00010001;
    R_CPG->CPG_RST_AXI_COM_BUS = 0x00030003;
    R_CPG->CPG_RST_AXI_PERI_COM = 0x00030003;   /* CPG_RST_PERI_COM->CPG_RST_AXI_PERI_COM */
    R_CPG->CPG_RST_PERI_DDR = 0x00010001;
    R_CPG->CPG_RST_AXI_TZCDDR = 0x003F003F;
    R_CPG->CPG_RST_AXI_VIDEO_BUS = 0x00030003;
    R_CPG->CPG_RST_PERI_VIDEO = 0x00030003;
    R_CPG->CPG_RST_PERI_HPB = 0x00010001;
    R_CPG->CPG_RST_MCPU_PERI = 0x00010001;
    R_CPG->CPG_RST_PERI_CPU = 0x00020002;

    /* Step 10: Release MSTOP bit for system bus and desired peripheral modules in PD_ISO. */
    R_CPG->CPG_BUS_ACPU_MSTOP = 0x00070000;
    R_CPG->CPG_BUS_PERI_COM_MSTOP = 0x3FFF0000;
    R_CPG->CPG_BUS_PERI_DDR_MSTOP = 0x00030000;
    R_CPG->CPG_BUS_TZCDDR_MSTOP = 0x000F0000;
    R_CPG->CPG_MHU_MSTOP = 0x00010000;
    R_CPG->CPG_PWRDN_MSTOP = 0x00010000;
    R_CPG->CPG_BUS_PERI_VIDEO1_MSTOP = 0xFFFF0000;
    R_CPG->CPG_BUS_PERI_VIDEO2_MSTOP = 0x00010000;

    /* Step 11: Clock start setting for Coretex-A55 */
    R_CPG->CPG_CLKON_CA55 = 0x03FF03FF; /* All clock on */
    while((R_CPG->CPG_CLKMON_CA55 & 0x000003FF) != 0x000003FF)
    {
        vTaskDelay(1);
    }

    /* TCZ settings before releasing reset for Cortex-A55 */
    R_TZC_SRAM_ACPU->REGION_ATTRIBUTES_0 = 0x0000000F;
    R_TZC_SRAM_ACPU->REGION_ID_ACCESS_0 = 0x000F000F;
    R_TZC_SRAM_ACPU->GATE_KEEPER = 0x0000000F;
    R_TZC_SRAM_ACPU->SPECULATION_CTRL = 0x00000003;

    /* Step 12-14: Release reset for Cortex-A55 will be executed after this function */
}
