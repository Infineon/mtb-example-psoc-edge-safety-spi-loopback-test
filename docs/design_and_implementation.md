[Click here](../README.md) to view the README.

## Design and implementation

This code example uses the dual-CPU three-project structure of all PSOC&trade; Edge E84 MCU applications. The CM33 core has two separate projects for the secure processing environment (SPE) and non-secure processing environment (NSPE). The three project folders are as follows:

**Table 1. Application projects**

Project | Description
--------|------------------------
*proj_cm33_s* | Project for CM33 secure processing environment (SPE)
*proj_cm33_ns* | Project for CM33 non-secure processing environment (NSPE)
*proj_cm55* | CM55 project

<br>

In this code example, at device reset, the secure boot process starts from the ROM boot with the secure enclave (SE) as the root of trust (RoT). From the secure enclave, the boot flow is passed on to the system CPU subsystem where the secure CM33 application starts. After all necessary secure configurations, the flow is passed on to the non-secure CM33 application. The secure CM33 project applies the device configuration (system clocks, pins, clock-to-peripheral connections, Smart I/O, and other platform resources) with the BSP initialization function. The CM33 non-secure application then enables the CM55 core using the `Cy_SysEnableCM55()` function. The project that runs the self-test initializes the SPI under test and the Smart I/O block.

The SPI self-test runs on one core only. The test code is in [spi_safety_test.c](../shared/source/spi_safety_test.c), shared by both projects, and the core is selected at build time with the `SAFETY_TEST_CORE` macro in [spi_safety_test.h](../shared/include/spi_safety_test.h). The core that does not run the test is put to DeepSleep mode.

**Table 2. Self-test core selection**

 `SAFETY_TEST_CORE` | CM33 non-secure CPU | CM55 CPU
 ------------------ | ------------------- | --------
 `SAFETY_TEST_CORE_CM33` (default) | Initializes the debug UART and runs the self-test | Enters DeepSleep mode
 `SAFETY_TEST_CORE_CM55` | Enters DeepSleep mode | Initializes the debug UART and runs the self-test

<br>

On the selected core, the retarget-io middleware is configured to use the debug UART, and the onboard KitProg3 acts as the USB-UART bridge to create the virtual COM port. The application prints a banner that shows the configured core and checks it against the CPUID part number, reporting `verified` when they match. Test result and application messages are prefixed with `[CM33]` or `[CM55]`.

The self-test uses the Class-B Safety Test Library (mtb-stl) and runs once after reset:

1. **Init:** Configure the SPI under test (`CYBSP_DUT_SPI`) as the SPI controller and the Smart I/O block (`CYBSP_SMARTIO_SPI_LOOPBACK`) that connects MOSI to MISO inside the device.

2. **Run:** Enable the loopback and call `SelfTest_SPI_SCB()` until it completes. Each call sends one byte, from 0x00 to 0xFF, and checks that the same byte is received.

3. **Release:** Disable the loopback and the SPI under test.

4. **Report:** On success, the terminal displays `SPI SCB test: Passed`, and the application prints an incrementing counter every second. On failure, the terminal displays an `SPI SCB test: error` line and the application stops.


### Resources and settings

**Table 3. Application resources**

 Resource | Alias/object | Purpose
 :------- | :----------- | :------
 SCB (UART) | CYBSP_DEBUG_UART | Debug UART used by retarget-io for the terminal output
 SCB (SPI) | CYBSP_DUT_SPI | SPI under test (1 Mbps, mode 0, MSB first, 8-bit)
 Peripheral clock | CYBSP_DUT_SPI_CLK_DIV | Clock for the SPI under test
 Smart I/O | CYBSP_SMARTIO_SPI_LOOPBACK | Internal MOSI-to-MISO loopback
 GPIO | CYBSP_DUT_SPI_MOSI, CYBSP_DUT_SPI_MISO | SPI MOSI and MISO pins (analog drive mode)

The SPI under test uses different hardware resources on each kit. These are configured in the `templates/TARGET_<kit>/config/design.modus` file of this CE.

**Table 4. SPI under test resources per kit**

 Kit | SCB (SPI) | MOSI / MISO pins | Smart I/O port | Peripheral clock divider
 :-- | :-------- | :--------------- | :------------- | :-----------------------
 KIT_PSE84_EVAL_EPC2, KIT_PSE84_EVAL_EPC4, KIT_PSE84_AI, KIT_PSE846_EVAL_EPC2 | `scb[11]` | P17.3 / P17.5 | 17 | `div_8[4]`
 KIT_PSE84_HMI | `scb[6]` | P11.1 / P11.2 | 11 | `div_8[3]`

Because these pins are reconfigured for the SPI loopback, some board signals become unusable while this application runs:

**Table 5. Board signals that become unusable**

 Kit | Signals taken over by the SPI loopback
 :-- | :-------------------------------------
 KIT_PSE84_EVAL_EPC2, KIT_PSE84_EVAL_EPC4 | `CYBSP_DISP_TP_RST`, `CYBSP_USB_HOST_ENABLE_POWER`
 KIT_PSE84_AI | DVP camera `CYBSP_DVP_CAM_HREF` and `CYBSP_DVP_CAM_RESET`
 KIT_PSE84_HMI | IMU SPI `CYBSP_IMU_SPI_MOSI` and `CYBSP_IMU_SPI_MISO`
 KIT_PSE846_EVAL_EPC2 | Arduino `CYBSP_ARD_D3` and `CYBSP_ARD_D5`, display `CYBSP_DISP_TP_RST` and `CYBSP_DISP_RST`

**BSP default demo disabled on KIT_PSE84_EVAL_EPC2, KIT_PSE84_EVAL_EPC4, and KIT_PSE846_EVAL_EPC2:** the BSP default configuration of these kits includes a Smart I/O 11 demo. This demo is removed from the `design.modus` file of this CE: the Smart I/O 11 personality, its P11.3 output (`CYBSP_SMART_IO_OUTPUT`; also `CYBSP_ARD_D3` on KIT_PSE84_EVAL_EPC2 and KIT_PSE84_EVAL_EPC4), and the TCPWM `CYBSP_SMARTIO_PWM` that drives it. The two clock dividers that fed them, `CYBSP_SMART_IO_CLK_DIV` (`div_24_5[0]`) and `CYBSP_SMARTIO_PWM_CLK_DIV` (`div_16_5[1]`), are disabled so that no unused clock runs after reset. The Smart I/O block in this CE is dedicated to the SPI loopback, and the removed demo is not related to the SPI self-test. As a result, P11.3 no longer carries the BSP demo signal on these kits.

<br>
