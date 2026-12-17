/*******************************************************************************
* File Name        : spi_safety_test.c
*
* Description      : This is the source code for the Class-B safety test of
*                    the SPI (SCB) peripheral, shared by the CM33 non-secure and
*                    CM55 projects.
*
* Related Document : See README.md
*
********************************************************************************
* (c) 2026, Infineon Technologies AG, or an affiliate of Infineon
* Technologies AG. All rights reserved.
* This software, associated documentation and materials ("Software") is
* owned by Infineon Technologies AG or one of its affiliates ("Infineon")
* and is protected by and subject to worldwide patent protection, worldwide
* copyright laws, and international treaty provisions. Therefore, you may use
* this Software only as provided in the license agreement accompanying the
* software package from which you obtained this Software. If no license
* agreement applies, then any use, reproduction, modification, translation, or
* compilation of this Software is prohibited without the express written
* permission of Infineon.
*
* Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
* IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
* INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
* THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
* SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
* Infineon reserves the right to make changes to the Software without notice.
* You are responsible for properly designing, programming, and testing the
* functionality and safety of your intended application of the Software, as
* well as complying with any legal requirements related to its use. Infineon
* does not guarantee that the Software will be free from intrusion, data theft
* or loss, or other breaches ("Security Breaches"), and Infineon shall have
* no liability arising out of any Security Breaches. Unless otherwise
* explicitly approved by Infineon, the Software may not be used in any
* application where a failure of the Product or any consequences of the use
* thereof can reasonably be expected to result in personal injury.
*******************************************************************************/

/*******************************************************************************
* Header Files
*******************************************************************************/
#include <stdio.h>
#include "cybsp.h"
#include "SelfTest.h"
#include "retarget_io_init.h"
#include "spi_safety_test.h"

/*******************************************************************************
* Macros
*******************************************************************************/
/* Core name and expected CPUID part number */
#if defined(COMPONENT_CM55)
    #define CORE_TAG                "CM55"
    #define CORE_DESCRIPTION        "Arm Cortex-M55 (proj_cm55)"
    #define CORE_CPUID_PARTNO       (0xD22UL)
#else
    #define CORE_TAG                "CM33"
    #define CORE_DESCRIPTION        "Arm Cortex-M33 non-secure (proj_cm33_ns)"
    #define CORE_CPUID_PARTNO       (0xD21UL)
#endif

/* Prefix for UART messages */
#define LOG_TAG                     "[" CORE_TAG "] "

#define MAX_INDEX_VAL               (0xFFF0U)
#define MUX_SWITCHING_DELAY_US      (100U)
#define PRINT_DELAY_MS              (1000U)

/* Bypass mask generated for the Smart I/O loopback: only the MOSI and MISO
 * channels are taken out of bypass, so the other pins of the port keep working. */
#define SMARTIO_LOOPBACK_BYPASS_MASK (CYBSP_SMARTIO_SPI_LOOPBACK_config.bypassMask)

/*******************************************************************************
* Global Variables
*******************************************************************************/
static cy_stc_scb_spi_context_t CYBSP_DUT_SPI_context;

/*******************************************************************************
* Function Prototypes
*******************************************************************************/
static void self_test_spi_init(void);
static uint8_t self_test_spi_run(void);
static void self_test_spi_release(void);
static void smartio_set_loopback(bool enable);
static void execute_application(void);

/*******************************************************************************
* Function Name: spi_safety_test_init
********************************************************************************
* Summary:
* Prints the configured core and checks it against the CPUID part number.
* The debug UART must be initialized before calling this function.
*
* Parameters:
*  none
*
* Return:
*  void
*
*******************************************************************************/
void spi_safety_test_init(void)
{
    uint32_t cpuid_partno = (SCB->CPUID & SCB_CPUID_PARTNO_Msk) >>
                            SCB_CPUID_PARTNO_Pos;

    /* \x1b[2J\x1b[;H - ANSI ESC sequence for clear screen. */
    printf("\x1b[2J\x1b[;H");

    printf("****************** "
           "Class-B: SPI LOOPBACK SAFETY TEST "
           "****************** \r\n\n");

    printf("Self-tests running on : %s\r\n", CORE_DESCRIPTION);
    printf("CPUID part number     : 0x%03lX (%s)\r\n\n",
           (unsigned long)cpuid_partno,
           (CORE_CPUID_PARTNO == cpuid_partno) ? "verified" : "MISMATCH");
}

/*******************************************************************************
* Function Name: spi_safety_test_process
********************************************************************************
* Summary:
* On the first call, runs the SPI self-test: the SCB under test is configured
* as an SPI master and a Smart I/O block internally routes MOSI back to MISO.
* SelfTest_SPI_SCB() transmits every byte value from 0x00 to 0xFF and checks
* that the same value is received. If the self-test fails, execution stops.
* On the following calls, runs a function that mimics the user application.
*
* Parameters:
*  none
*
* Return:
*  void
*
*******************************************************************************/
void spi_safety_test_process(void)
{
    static bool test_done = false;
    uint8_t status;

    if (test_done)
    {
        /* Mimics the application executed after the self-test passes */
        execute_application();
        return;
    }

    /* Run SPI self-test */
    self_test_spi_init();
    status = self_test_spi_run();
    self_test_spi_release();

    switch (status)
    {
        case PASS_COMPLETE_STATUS:
            printf(LOG_TAG "SPI SCB test: Passed \r\n");
            break;

        case ERROR_TX_NOT_EMPTY:
            printf(LOG_TAG "SPI SCB test: error, SPI TX is not empty \r\n");
            break;

        case ERROR_RX_NOT_EMPTY:
            printf(LOG_TAG "SPI SCB test: error, SPI bus is still busy (timeout) \r\n");
            break;

        case ERROR_STATUS:
            printf(LOG_TAG "SPI SCB test: error, data mismatch or RX timeout \r\n");
            break;

        default:
            printf(LOG_TAG "SPI SCB test: error, unexpected status %u \r\n",
                   (unsigned int)status);
            break;
    }

    /* Stop here if the self-test failed */
    if (PASS_COMPLETE_STATUS != status)
    {
        for (;;)
        {
        }
    }

    test_done = true;
}

/*******************************************************************************
* Function Name: self_test_spi_init
********************************************************************************
* Summary:
*  Initializes the SPI master under test, selects slave select line 0, enables
*  the SPI block, and initializes the Smart I/O block with all channels in
*  bypass (normal mode). The SPI interrupt is not used because the self-test
*  polls the SPI FIFOs.
*
* Parameters:
*  none
*
* Return:
*  void
*
*******************************************************************************/
static void self_test_spi_init(void)
{
    if (CY_SCB_SPI_SUCCESS != Cy_SCB_SPI_Init(CYBSP_DUT_SPI_HW, &CYBSP_DUT_SPI_config,
                                              &CYBSP_DUT_SPI_context))
    {
        handle_app_error();
    }
    Cy_SCB_SPI_SetActiveSlaveSelect(CYBSP_DUT_SPI_HW, CY_SCB_SPI_SLAVE_SELECT0);

    Cy_SCB_SPI_Enable(CYBSP_DUT_SPI_HW);

    if (CY_SMARTIO_SUCCESS != Cy_SmartIO_Init(CYBSP_SMARTIO_SPI_LOOPBACK_HW,
                                              &CYBSP_SMARTIO_SPI_LOOPBACK_config))
    {
        handle_app_error();
    }
    smartio_set_loopback(false);
}

/*******************************************************************************
* Function Name: self_test_spi_run
********************************************************************************
* Summary:
*  Enables the Smart I/O loopback and calls SelfTest_SPI_SCB() repeatedly until
*  it reports completion or an error. Each call checks one byte value. The
*  loopback is turned off again before returning.
*
* Parameters:
*  none
*
* Return:
*  uint8_t : PASS_COMPLETE_STATUS, ERROR_STATUS, ERROR_TX_NOT_EMPTY, or
*            ERROR_RX_NOT_EMPTY
*
*******************************************************************************/
static uint8_t self_test_spi_run(void)
{
    uint8_t status = OK_STATUS;

    smartio_set_loopback(true);

    while (OK_STATUS == status)
    {
        status = SelfTest_SPI_SCB(CYBSP_DUT_SPI_HW);

        if (PASS_STILL_TESTING_STATUS == status)
        {
            status = OK_STATUS;
        }
    }

    smartio_set_loopback(false);

    return status;
}

/*******************************************************************************
* Function Name: self_test_spi_release
********************************************************************************
* Summary:
*  Releases the resources used by the self-test: disables and de-initializes
*  the SPI under test. The Smart I/O block stays enabled in
*  bypass mode so the other pins of the port keep their direct connections.
*
* Parameters:
*  none
*
* Return:
*  void
*
*******************************************************************************/
static void self_test_spi_release(void)
{
    Cy_SCB_SPI_Disable(CYBSP_DUT_SPI_HW, &CYBSP_DUT_SPI_context);
    Cy_SCB_SPI_DeInit(CYBSP_DUT_SPI_HW);
}

/*******************************************************************************
* Function Name: smartio_set_loopback
********************************************************************************
* Summary:
*  Switches the Smart I/O block between test mode (MOSI looped back to MISO)
*  and normal mode (all channels bypassed), then flushes the SPI FIFOs after
*  the routing change.
*
* Parameters:
*  enable : true to enable the loopback, false for normal mode
*
* Return:
*  void
*
*******************************************************************************/
static void smartio_set_loopback(bool enable)
{
    Cy_SmartIO_Disable(CYBSP_SMARTIO_SPI_LOOPBACK_HW);
    if (CY_SMARTIO_SUCCESS != Cy_SmartIO_SetChBypass(CYBSP_SMARTIO_SPI_LOOPBACK_HW,
                                                     enable ? SMARTIO_LOOPBACK_BYPASS_MASK :
                                                              CY_SMARTIO_CHANNEL_ALL))
    {
        handle_app_error();
    }
    Cy_SmartIO_Enable(CYBSP_SMARTIO_SPI_LOOPBACK_HW);

    Cy_SysLib_DelayUs(MUX_SWITCHING_DELAY_US);
    Cy_SCB_SPI_ClearRxFifo(CYBSP_DUT_SPI_HW);
    Cy_SCB_SPI_ClearTxFifo(CYBSP_DUT_SPI_HW);
}

/*******************************************************************************
* Function Name: execute_application
********************************************************************************
* Summary:
*  Mimics a custom user application. Increments a count variable and prints it
*  on the UART terminal every second.
*
* Parameters:
*  none
*
* Return:
*  void
*
*******************************************************************************/
static void execute_application(void)
{
    static uint16_t count = 0U;

    printf(LOG_TAG "General application is being executed... count=%d \r\n",
           count);

    Cy_SysLib_Delay(PRINT_DELAY_MS);

    count++;
    if (count > MAX_INDEX_VAL)
    {
        count = 0U;
    }
}

/* [] END OF FILE */
