# RZ/G3L Cortex-M33 AWO example

This material shows how to set up and invoke AWO Example Program for RZ/G3L.

## Table of Contents
- [RZ/G3L Cortex-M33 AWO example](#rzg3l-cortex-m33-awo-example)
  - [Table of Contents](#table-of-contents)
  - [Getting Started](#getting-started)
    - [Sample Projects](#sample-projects)
    - [Development Environment](#development-environment)
    - [Hardware setup](#hardware-setup)
  - [Demo freertos\_w\_awo\_rzg3l\_evk\_ca55boot\_example](#demo-freertos_w_awo_rzg3l_evk_ca55boot_example)
    - [Deployment of Build Artifacts for CA55 cold boot](#deployment-of-build-artifacts-for-ca55-cold-boot)
    - [CM33 sample project setup for CA55 cold boot](#cm33-sample-project-setup-for-ca55-cold-boot)
    - [Set up the board for CA55 cold boot and xSPI boot mode](#set-up-the-board-for-ca55-cold-boot-and-xspi-boot-mode)
  - [Demo freertos\_w\_awo\_rzg3l\_evk\_cm33boot\_example](#demo-freertos_w_awo_rzg3l_evk_cm33boot_example)
    - [Deployment of Build Artifacts for CM33 cold boot](#deployment-of-build-artifacts-for-cm33-cold-boot)
    - [CM33 sample project setup for CM33 cold boot](#cm33-sample-project-setup-for-cm33-cold-boot)
    - [Set up the board for CM33 cold boot and xSPI boot mode](#set-up-the-board-for-cm33-cold-boot-and-xspi-boot-mode)
  - [CM33 Sample Program Invocation](#cm33-sample-program-invocation)
  - [Assignment of peripherals](#assignment-of-peripherals)

## Getting Started
### Sample Projects
|No.|Program File|Descriptions|
|----|----|----|
|1|freertos_w_awo_rzg3l_evk_ca55boot_example|AWO example project for CA55 cold boot.
|2|freertos_w_awo_rzg3l_evk_cm33boot_example|AWO example project for CM33 cold boot.


### Development Environment
|Hardware|Version|
|----|----|
|[RZ/G3L-EVKIT](https://www.renesas.com/en/design-resources/boards-kits/rz-g3l-evkit)|-|
|[Segger J-link](https://www.segger.com/products/debug-probes/j-link/)| J-Link BASE v11.0 (J-Link DLL v9.70) |


|Software|Version|
|----|----|
|e<sup>2</sup> studio|2026-10 (26.10.0)|
|GNU ARM Embedded 13.3-Rel1|13.3.1.arm-13-24|
|RZ FSP|4.3.0|
|Tera Term|-|


For more information to set up your development environment, refer to the following document.
- [Getting Started with Flexible Software Package](https://www.renesas.com/en/document/apn/rzg2l-getting-started-with-flexible-software-package)

### Hardware setup
1. Connect USB Type Micro-AB cable to SER3_UART Connector.
2. Insert micro SD card containing kernel image, device tree, rootfs support for multi-os communication into SD**n** slot of SMARC board.
3. Connect SEGGER J-Link to RZ/G3L SMARC EVK. For details, please refer to [Getting Started with Flexible Software Package](https://www.renesas.com/en/document/apn/rzg2l-getting-started-with-flexible-software-package)
4. Connect USB-PD Power Charger to USB Type-C Connector (USB-C_PWR_IN).<br>
<img src=./git_images/connection-board.png width="720">


## Demo freertos_w_awo_rzg3l_evk_ca55boot_example

The **freertos_w_awo_rzg3l_evk_ca55boot_example** outputs the message tranfer progress between CPU cores to the console.

### Deployment of Build Artifacts for CA55 cold boot

1. Connect SER3_UART of RZG3L SMARC EVK with Host PC and established serial port connection.
2. Configure DIPSW of RZ/G3L SMARC EVK as follows, to specify CA55 cold boot and SCIF download mode.

#### SW_OPT_MUX

| Switch  | 1   | 2   | 3   | 4  |
|---------|-----|-----|-----|----|
| Setting | OFF | OFF | OFF | ON |

#### SW_MODE

| Switch  | 1   | 2      | 3   | 4  |
|---------|-----|--------|-----|----|
| Setting | OFF | **ON** | OFF | ON |

#### When using SD1 slot

##### BOOT

| Switch  | 1  | 2   | 3   | 4   | 5   | 6   |
|---------|----|-----|-----|-----|-----|-----|
| Setting | ON | OFF | OFF | OFF | OFF | OFF |

##### SYS

| Switch  | 1   | 2   | 3  | 4   | 5   | 6   |
|---------|-----|-----|----|-----|-----|-----|
| Setting | OFF | OFF | ON | OFF | OFF | OFF |

#### When using JTAG & SD2 slot

##### BOOT

| Switch  | 1       | 2   | 3   | 4   | 5   | 6   |
|---------|---------|-----|-----|-----|-----|-----|
| Setting | **OFF** | OFF | OFF | OFF | OFF | OFF |

##### SYS

| Switch  | 1   | 2   | 3  | 4      | 5   | 6   |
|---------|-----|-----|----|--------|-----|-----|
| Setting | OFF | OFF | ON | **ON** | OFF | OFF |

### CM33 sample project setup for CA55 cold boot
1. Open e2 studio 2026-10, import **freertos_w_awo_rzg3l_evk_ca55boot_example** from this repo to your workspace.
2. Build the project. The following files should be generated in Debug and/or Release directory in accordance with the active Build Configuration if there is no build failures.
- freertos_w_awo_rzg3l_evk_ca55boot_example.elf
- freertos_w_awo_rzg3l_evk_ca55boot_example.srec
3. Deploy the generated `.srec` file using Flash Writer via QSPI as follow:
Program the freertos_w_awo_rzg3l_evk_ca55boot_example.srec file as shown:
```
> xls2
===== Qspi writing of RZ/G Board Command =============
Load Program to Spiflash
===== Please Input Program Top Address ============
  Please Input : H'00000
===== Please Input Qspi Save Address ===
  Please Input : H'270000
please send ! ('.' & CR stop load)
```

After the transfer finishes, you should see messages confirming SPI erase and write completion.

Return the board to normal boot mode and continue setup per the Linux Start-up Guide.

### Set up the board for CA55 cold boot and xSPI boot mode

After all build artifacts have been deployed, change the board's DIP switch settings as shown below,
and then power-cycle the board.

#### SW_OPT_MUX

| Switch  | 1   | 2   | 3   | 4  |
|---------|-----|-----|-----|----|
| Setting | OFF | OFF | OFF | ON |

#### SW_MODE

| Switch  | 1   | 2       | 3   | 4  |
|---------|-----|---------|-----|----|
| Setting | OFF | **OFF** | OFF | ON |

#### When using SD1 slot

##### BOOT

| Switch  | 1  | 2   | 3   | 4   | 5   | 6   |
|---------|----|-----|-----|-----|-----|-----|
| Setting | ON | OFF | OFF | OFF | OFF | OFF |

##### SYS

| Switch  | 1   | 2   | 3  | 4   | 5   | 6   |
|---------|-----|-----|----|-----|-----|-----|
| Setting | OFF | OFF | ON | OFF | OFF | OFF |

#### When using JTAG & SD2 slot

##### BOOT

| Switch  | 1       | 2   | 3   | 4   | 5   | 6   |
|---------|---------|-----|-----|-----|-----|-----|
| Setting | **OFF** | OFF | OFF | OFF | OFF | OFF |

##### SYS

| Switch  | 1   | 2   | 3  | 4      | 5   | 6   |
|---------|-----|-----|----|--------|-----|-----|
| Setting | OFF | OFF | ON | **ON** | OFF | OFF |

## Demo freertos_w_awo_rzg3l_evk_cm33boot_example

The **freertos_w_awo_rzg3l_evk_cm33boot_example** outputs the message tranfer progress between CPU cores to the console.

### Deployment of Build Artifacts for CM33 cold boot

1. Connect SER3_UART of RZG3L SMARC EVK with Host PC and established serial port connection.
2. Configure DIPSW of RZ/G3L SMARC EVK as follows, to specify CA55 cold boot and SCIF download mode.

#### SW_OPT_MUX

| Switch  | 1   | 2   | 3   | 4  |
|---------|-----|-----|-----|----|
| Setting | OFF | OFF | OFF | ON |

#### SW_MODE

| Switch  | 1   | 2      | 3   | 4  |
|---------|-----|--------|-----|----|
| Setting | OFF | **ON** | OFF | ON |

#### When using SD1 slot

##### BOOT

| Switch  | 1  | 2   | 3   | 4   | 5   | 6   |
|---------|----|-----|-----|-----|-----|-----|
| Setting | ON | OFF | OFF | OFF | OFF | OFF |

##### SYS

| Switch  | 1   | 2   | 3  | 4   | 5   | 6   |
|---------|-----|-----|----|-----|-----|-----|
| Setting | OFF | OFF | ON | OFF | OFF | OFF |

#### When using JTAG & SD2 slot

##### BOOT

| Switch  | 1       | 2   | 3   | 4   | 5   | 6   |
|---------|---------|-----|-----|-----|-----|-----|
| Setting | **OFF** | OFF | OFF | OFF | OFF | OFF |

##### SYS

| Switch  | 1   | 2   | 3  | 4      | 5   | 6   |
|---------|-----|-----|----|--------|-----|-----|
| Setting | OFF | OFF | ON | **ON** | OFF | OFF |

### CM33 sample project setup for CM33 cold boot
1. Open e2 studio 2026-10, import **freertos_w_awo_rzg3l_evk_cm33boot_example** from this repo to your workspace.
2. Build the project. The following files should be generated in Debug and/or Release directory in accordance with the active Build Configuration if there is no build failures.
- freertos_w_awo_rzg3l_evk_cm33boot_example.elf
- freertos_w_awo_rzg3l_evk_cm33boot_example.srec
3. Deploy the generated `.srec` file using Flash Writer via QSPI as follow:
Program the freertos_w_awo_rzg3l_evk_cm33boot_example.srec file as shown:
```
> xls2
===== Qspi writing of RZ/G2 Board Command =============
Load Program to Spiflash
===== Please Input Program Top Address ============
  Please Input : H'21E00
===== Please Input Qspi Save Address ===
  Please Input : H'00000
please send ! ('.' & CR stop load)
```

After the transfer finishes, you should see messages confirming SPI erase and write completion.

In addition, when using the CM33 cold boot environment,
replace the programming address of `bl2_bp_spi-smarc-rzg3l.srec` in the Linux Start Up Guide with the address below before proceeding.

```
> xls2
===== Qspi writing of RZ/G2 Board Command =============
Load Program to Spiflash
===== Please Input Program Top Address ============
  Please Input : H'00000
===== Please Input Qspi Save Address ===
  Please Input : H'270000
please send ! ('.' & CR stop load)
```

Return the board to normal boot mode and continue setup per the Linux Start-up Guide.

### Set up the board for CM33 cold boot and xSPI boot mode

After all build artifacts have been deployed, change the board's DIP switch settings as shown below,
and then power-cycle the board.

#### SW_OPT_MUX

| Switch  | 1   | 2   | 3   | 4  |
|---------|-----|-----|-----|----|
| Setting | OFF | OFF | OFF | ON |

#### SW_MODE

| Switch  | 1   | 2       | 3   | 4  |
|---------|-----|---------|-----|----|
| Setting | OFF | **OFF** | OFF | ON |

#### When using SD1 slot

##### BOOT

| Switch  | 1  | 2      | 3   | 4   | 5   | 6   |
|---------|----|--------|-----|-----|-----|-----|
| Setting | ON | **ON** | OFF | OFF | OFF | OFF |

##### SYS

| Switch  | 1   | 2   | 3  | 4   | 5   | 6   |
|---------|-----|-----|----|-----|-----|-----|
| Setting | OFF | OFF | ON | OFF | OFF | OFF |

#### When using JTAG & SD2 slot

##### BOOT

| Switch  | 1       | 2      | 3   | 4   | 5   | 6   |
|---------|---------|--------|-----|-----|-----|-----|
| Setting | **OFF** | **ON** | OFF | OFF | OFF | OFF |

##### SYS

| Switch  | 1   | 2   | 3  | 4      | 5   | 6   |
|---------|-----|-----|----|--------|-----|-----|
| Setting | OFF | OFF | ON | **ON** | OFF | OFF |


## CM33 sample program invocation
1. Boot Linux on CA55.

2. Log in as root.
```
smarc-rzg3l login: root
```

3. Invoke the commands below on Linux console to move Linux to Suspend to RAM (S2R):
```
root@smarc-rzg3l:~# echo deep > /sys/power/mem_sleep
root@smarc-rzg3l:~# echo mem > /sys/power/state
```

4. When Linux successfully moves to S2R, you should see the following display on Linux console:
```
[   45.342134] PM: suspend entry (deep)
[   45.345952] Filesystems sync: 0.000 seconds
[   45.351363] Freezing user space processes
[   45.356947] Freezing user space processes completed (elapsed 0.001 seconds)
[   45.363911] OOM killer disabled.
[   45.367133] Freezing remaining freezable tasks
[   45.372905] Freezing remaining freezable tasks completed (elapsed 0.001 seconds)
[   45.380289] printk: Suspending console(s) (use no_console_suspend to debug)
CM33: AWO request accept.
Hit any key to go to ALLON mode.
```
Note1: The board is now in AWO mode, with CM33 running while CA55 is suspended.

Note2: The pins used by the Pmod LED module on the RZ/G3L SMARC board belong to the PD_ISO domain. When the system transitions to the AWO state, GPIO power to this domain is turned off, which causes the LED blinking to stop. This behavior is expected, and the CM33 firmware is operating normally.

5. When hitting any key on your development PC, CM33 AWO example project configures RZ/G3L as ALLON, load BL2 of TrustedFirmware-A to internal SRAM and kick CA55 for restart. Then the Linux will resume from TrustedFirmware-A.:
```
Hit any key to go to ALLON mode.

CM33: Set GreenPAK to ALL_ON
CM33: CA55 start
NOTICE:  BL2: v2.10.5(release):2.10.5/rzg3l_1.0.1-dirty
NOTICE:  BL2: Built : 17:45:57, May  6 2026
NOTICE:  BL2: SYS_LSI_MODE: 0x13061
NOTICE:  BL2: SYS_LSI_DEVID: 0x187d9447
NOTICE:  BL2: Booting BL31
[   34.169597] Disabling non-boot CPUs ...
[   34.171932] psci: CPU3 killed (polled 0 ms)
[   34.173881] psci: CPU2 killed (polled 0 ms)
[   34.176985] psci: CPU1 killed (polled 0 ms)
[   34.178025] Enabling non-boot CPUs ...
[   34.178279] Detected VIPT I-cache on CPU1
[   34.178336] GICv3: CPU1: found redistributor 100 region 0:0x0000000012460000
[   34.178386] CPU1: Booted secondary processor 0x0000000100 [0x412fd050]
[   34.179304] CPU1 is up
[   34.179448] Detected VIPT I-cache on CPU2
[   34.179481] GICv3: CPU2: found redistributor 200 region 0:0x0000000012480000
[   34.179512] CPU2: Booted secondary processor 0x0000000200 [0x412fd050]
[   34.180264] CPU2 is up
[   34.180392] Detected VIPT I-cache on CPU3
[   34.180425] GICv3: CPU3: found redistributor 300 region 0:0x00000000124a0000
[   34.180457] CPU3: Booted secondary processor 0x0000000300 [0x412fd050]
[   34.181287] CPU3 is up
[   34.198196] renesas-gbeth 11c30000.ethernet end0: configuring for phy/rgmii-id link mode
[   34.213687] dwmac4: Master AXI performs any burst length
[   34.213725] renesas-gbeth 11c30000.ethernet end0: No Safety Features support found
[   34.213748] renesas-gbeth 11c30000.ethernet end0: IEEE 1588-2008 Advanced Timestamp supported
[   34.214933] renesas-gbeth 11c40000.ethernet end1: configuring for phy/rgmii-id link mode
[   34.232586] dwmac4: Master AXI performs any burst length
[   34.232615] renesas-gbeth 11c40000.ethernet end1: No Safety Features support found
[   34.232631] renesas-gbeth 11c40000.ethernet end1: IEEE 1588-2008 Advanced Timestamp supported
[   34.319689] usb usb2: root hub lost power or was reset
[   34.319745] usb usb4: root hub lost power or was reset
[   34.403675] usb usb3: root hub lost power or was reset
[   34.403724] usb usb1: root hub lost power or was reset
[   34.697782] usb 1-1: reset high-speed USB device number 2 using ehci-platform
[   35.115517] OOM killer enabled.
[   35.118668] Restarting tasks ... done.
[   35.124523] random: crng reseeded on system resumption
[   35.129965] PM: suspend exit
root@smarc-rzg3l:~#
```

## Assignment of peripherals

The following table shows the expected assignment of peripherals to the FreeRTOS (CM33) in this example project, while all other devices remain assigned to the Linux (CA55) side.

| Peripherals | Main core (CA55) | Sub core (CM33) | Remarks |
|-------------|------------------|-----------------|---------|
| GTM  | ch0-1 | ch2 | 0002-Set-OSTM2-as-critical-clock.patch |
