/*******************************************************************************
* File Name        : spi_safety_test.h
*
* Description      : This file contains the macros and function prototypes for
*                    the Class-B safety test of the SPI (SCB) peripheral.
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

#ifndef SPI_SAFETY_TEST_H
#define SPI_SAFETY_TEST_H

/*******************************************************************************
* Macros
*******************************************************************************/
/* Available cores for the self-tests */
#define SAFETY_TEST_CORE_CM33       (1U)    /* CM33 non-secure (default) */
#define SAFETY_TEST_CORE_CM55       (2U)    /* CM55 */

/* Core that runs the self-tests. The other core enters Deep Sleep. */
#define SAFETY_TEST_CORE            (SAFETY_TEST_CORE_CM33)

#if (SAFETY_TEST_CORE != SAFETY_TEST_CORE_CM33) && \
    (SAFETY_TEST_CORE != SAFETY_TEST_CORE_CM55)
    #error "SAFETY_TEST_CORE must be SAFETY_TEST_CORE_CM33 or SAFETY_TEST_CORE_CM55"
#endif

/* Set to 1 if the self-tests run on this core */
#if ((SAFETY_TEST_CORE == SAFETY_TEST_CORE_CM33) && defined(COMPONENT_CM33)) || \
    ((SAFETY_TEST_CORE == SAFETY_TEST_CORE_CM55) && defined(COMPONENT_CM55))
    #define SAFETY_TEST_ON_THIS_CORE    (1)
#else
    #define SAFETY_TEST_ON_THIS_CORE    (0)
#endif

/*******************************************************************************
* Function Prototypes
*******************************************************************************/
void spi_safety_test_init(void);
void spi_safety_test_process(void);

#endif /* SPI_SAFETY_TEST_H */

/* [] END OF FILE */
