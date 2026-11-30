/*
 * FreeRTOS Kernel V11.3.3
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
 *
 * SPDX-License-Identifier: MIT
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * https://www.FreeRTOS.org
 * https://github.com/FreeRTOS
 *
 */

/* Defining MPU_WRAPPERS_INCLUDED_FROM_API_FILE prevents task.h from redefining
 * all the API functions to use the MPU wrappers. That should only be done when
 * task.h is included from an application file. */
#define MPU_WRAPPERS_INCLUDED_FROM_API_FILE

/* Scheduler includes. */
#include "FreeRTOS.h"
#include "task.h"

#undef MPU_WRAPPERS_INCLUDED_FROM_API_FILE

/*
 * pvPortGetCurrentTCB() uses xTaskGetCurrentTaskHandle():
 *   Set INCLUDE_xTaskGetCurrentTaskHandle to 1 in single core.
 */
#if ( ( INCLUDE_xTaskGetCurrentTaskHandle != 1 ) && ( configNUMBER_OF_CORES == 1 ) )
    #error INCLUDE_xTaskGetCurrentTaskHandle must be set to 1 in single core.
#endif

/*-----------------------------------------------------------
 * Macro definitions.
 *-----------------------------------------------------------*/

/* Hardware specific macros. */
#define portPSW_REGISTER_ID          ( 5 )
#define portFPSR_REGISTER_ID         ( 6 )
#define portFXSR_REGISTER_ID         ( 6 )
#define portFXSR_REGISTER_SEL        ( 10 )

/* PEID register (regID, selID), which holds the ID of the current core. */
#define portPEID_REGISTER_ID         ( 0 )
#define portPEID_REGISTER_SEL        ( 2 )

/* PSW.EBV and PSW.CUx bits are kept as current status. */
#define portINITIAL_PSW_MASK         ( 0x00078000UL )
#define portCURRENT_PSW_VALUE        ( portSTSR( portPSW_REGISTER_ID, portREGISTER_SEL_0 ) )
#define portCURRENT_SR_ZERO_VALUE    ( ( StackType_t ) 0x00000000 )
#define portCURRENT_FPSR_VALUE       ( portSTSR( portFPSR_REGISTER_ID, portREGISTER_SEL_0 ) )
#define portCURRENT_FXSR_VALUE       ( portSTSR( portFXSR_REGISTER_ID, portFXSR_REGISTER_SEL ) )

/* Mask for FPU configuration bits (FN, PEM, RM, FS). */
#define portINITIAL_FPSR_MASK        ( 0x00AE0000UL )
#define portINITIAL_FXSR_MASK        ( 0x00EE0000UL )
#define portPSW_ID_MASK              ( 0x00000020UL )

/* PSW.CU1 permits the use of the FXU. */
#define portPSW_CU1_MASK             ( 0x00020000UL )

#if ( configENABLE_MPU == 1 )

/* PSW.UM controls the CPU privilege level: 0 = Supervisor mode, 1 = User mode. */
    #define portPSW_UM_MASK    ( 0x40000000UL )
#endif /* configENABLE_MPU == 1 */

/*
 * Define the hardware I/O required for the OSTM timer.
 * By default, OSTM0 is used for the U2Ax, U2Bx, U2BxE, and U2Cx device variants.
 *
 * If OSTM0 conflicts with the application, use a different timer.
 * The register addresses for the selected timer must be defined in FreeRTOSConfig.h.
 */
#if !defined( configOSTM0_EIC_ADDRESS ) || !defined( configOSTM0_CMP_ADDRESS ) || \
    !defined( configOSTM0_CTL_ADDRESS ) || !defined( configOSTM0_TS_ADDRESS )
    #error "Define configOSTM0_EIC_ADDRESS, configOSTM0_CMP_ADDRESS, " \
    "configOSTM0_CTL_ADDRESS and configOSTM0_TS_ADDRESS in FreeRTOSConfig.h."
#endif

#define portOSTM_EIC_ADDR    ( configOSTM0_EIC_ADDRESS )
#define portOSTMCMP_ADDR     ( configOSTM0_CMP_ADDRESS )
#define portOSTMCTL_ADDR     ( configOSTM0_CTL_ADDRESS )
#define portOSTMTS_ADDR      ( configOSTM0_TS_ADDRESS )

/* Clock of the OSTM count source. */
#ifndef configTIMER_CLOCK_HZ
    #error "Define configTIMER_CLOCK_HZ in FreeRTOSConfig.h as the clock of the OSTM count source."
#endif

/* Reads back an interrupt control register and waits until the write has taken effect. */
#define portIOREG_DUMMY_READ_SYNCP( pxRegister ) \
    do                                           \
    {                                            \
        ( void ) *( pxRegister );                \
        portSYNCP();                             \
    } while( 0 )

#if ( configNUMBER_OF_CORES > 1 )

/*
 * PEn that run FreeRTOS (SMP scheduling), one bit per PE: bit 0 = PE0, bit 1 = PE1, bit 2 = PE2.
 * Define configCORE_ID_MASK in FreeRTOSConfig.h with contiguous PEn starting from PE0, for example:
 *   ((1UL << 0) | (1UL << 1))                for PE0 and PE1        (configNUMBER_OF_CORES = 2)
 *   ((1UL << 0) | (1UL << 1) | (1UL << 2))   for PE0, PE1 and PE2   (configNUMBER_OF_CORES = 3)
 */
    #ifndef configCORE_ID_MASK
        #error "configCORE_ID_MASK must be defined in FreeRTOSConfig.h (bit n = PEn) when configNUMBER_OF_CORES > 1."
    #endif

/*
 * Check that configCORE_ID_MASK selects contiguous PEn starting from PE0
 * (PE0 to PE(configNUMBER_OF_CORES - 1)).
 *
 * The port uses the PE number as the FreeRTOS core ID,
 * and FreeRTOS uses the core IDs 0 to (configNUMBER_OF_CORES - 1).
 */
    #if ( configCORE_ID_MASK != ( ( 1UL << configNUMBER_OF_CORES ) - 1UL ) )
        #error "configCORE_ID_MASK must select contiguous PEn starting from PE0 (PE0 to PE(configNUMBER_OF_CORES - 1))."
    #endif

/* Base address of IPIR registers (Channel 1). */
    #define portIPI1ENS_REGISTER         ( *( ( volatile uint8_t * ) 0xFFFB9020UL ) )
    #define portIPI1FLGS_REGISTER        ( *( ( volatile uint8_t * ) 0xFFFB9024UL ) )
    #define portIPI1FCLRS_REGISTER       ( *( ( volatile uint8_t * ) 0xFFFB9028UL ) )
    #define portIPI1REQS_REGISTER        ( *( ( volatile uint8_t * ) 0xFFFB9030UL ) )

/*
 * Number of PEn (PE0 to PE6) supported by the port:
 *   The number of PEn depends on the RH850 U2x device.
 *   FreeRTOS uses only the PEn selected by configCORE_ID_MASK (PE0 to PE(configNUMBER_OF_CORES - 1)).
 */
    #define portMAX_CORE_COUNT           ( 7 )

/* Clear the IPI requests from all the PEn supported by the port (PE0 to PE6, one bit per PE). */
    #define portIPI1FCLRS_CLEAR          ( ( uint8_t ) ( ( 1U << portMAX_CORE_COUNT ) - 1U ) )

/*
 * EIC1 address of PEn (n = core ID):
 *   INTC1 of PE0 starts at FFFC 4000H.
 *   INTC1 of each next PEn is 4000H higher.
 *   EIC1 is at offset 002H in INTC1.
 */
    #define portPE0_EIC1_ADDR            ( 0xFFFC4002UL )
    #define portPEn_INTC1_ADDR_OFFSET    ( 0x4000UL )
    #define portPEn_EIC1_ADDR( xCoreID )    ( portPE0_EIC1_ADDR + ( ( uint32_t ) ( xCoreID ) * portPEn_INTC1_ADDR_OFFSET ) )

/* EIC1 value for the IPIR interrupt: Direct vector method, interrupt enabled, highest priority. */
    #define portPEn_EIC1_INITIAL_VALUE    ( 0x8000 )

#endif /* if ( configNUMBER_OF_CORES > 1 ) */

/* Gets the current TP (Text Pointer - r5) value. */
portSTATIC_FORCEINLINE uint32_t prvGetTP( void );

#if ( configENABLE_MPU == 1 )
/* Gets the current GP (Global Pointer - r4) value. */
    portSTATIC_FORCEINLINE uint32_t prvGetGP( void );
#endif /* configENABLE_MPU == 1 */

/* Macros required to set up the initial Stack. */
#define portSTACK_INITIAL_VALUE_R1          ( ( StackType_t ) 0x01010101U )
#define portSTACK_INITIAL_VALUE_R2          ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x02U )
#define portSTACK_INITIAL_VALUE_R3          ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x03U )
#define portSTACK_INITIAL_VALUE_R4          ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x04U )
#define portSTACK_INITIAL_VALUE_R5          ( ( StackType_t ) prvGetTP() )
#define portSTACK_INITIAL_VALUE_R6          ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x06U )
#define portSTACK_INITIAL_VALUE_R7          ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x07U )
#define portSTACK_INITIAL_VALUE_R8          ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x08U )
#define portSTACK_INITIAL_VALUE_R9          ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x09U )
#define portSTACK_INITIAL_VALUE_R10         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x10U )
#define portSTACK_INITIAL_VALUE_R11         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x11U )
#define portSTACK_INITIAL_VALUE_R12         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x12U )
#define portSTACK_INITIAL_VALUE_R13         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x13U )
#define portSTACK_INITIAL_VALUE_R14         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x14U )
#define portSTACK_INITIAL_VALUE_R15         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x15U )
#define portSTACK_INITIAL_VALUE_R16         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x16U )
#define portSTACK_INITIAL_VALUE_R17         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x17U )
#define portSTACK_INITIAL_VALUE_R18         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x18U )
#define portSTACK_INITIAL_VALUE_R19         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x19U )
#define portSTACK_INITIAL_VALUE_R20         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x20U )
#define portSTACK_INITIAL_VALUE_R21         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x21U )
#define portSTACK_INITIAL_VALUE_R22         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x22U )
#define portSTACK_INITIAL_VALUE_R23         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x23U )
#define portSTACK_INITIAL_VALUE_R24         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x24U )
#define portSTACK_INITIAL_VALUE_R25         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x25U )
#define portSTACK_INITIAL_VALUE_R26         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x26U )
#define portSTACK_INITIAL_VALUE_R27         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x27U )
#define portSTACK_INITIAL_VALUE_R28         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x28U )
#define portSTACK_INITIAL_VALUE_R29         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x29U )
#define portSTACK_INITIAL_VALUE_R30         ( ( StackType_t ) portSTACK_INITIAL_VALUE_R1 * 0x30U )

/* OSTM Count Start Trigger Register (OSTMnTS). */
#define portOSTM_COUNTER_START              ( 0x01U )

/* OSTM Control Register (OSTMnCTL). */
#define portOSTM_MODE_INTERVAL_TIMER        ( 0x00U )

/* Disables the interrupts when counting starts. */
#define portOSTM_START_INTERRUPT_DISABLE    ( 0x00U )

/* Enable OSTM Interrupt. */
#define portOSTM_INTERRUPT_ENABLE           ( 0x80U )

/*
 * EITBn (bit 6) = 1: Table reference method for the tick interrupt.
 * With DV = 1 in EBASE or RBASE (selected by PSW.EBV), the CPU uses the direct vector method for every interrupt.
 */
#define portINT_TABLE_VECTOR                ( 0x40U )

/*
 * Macros indicating the status of the scheduler request.
 * portasm also uses these values.
 */
#define portSCHEDULER_NOREQUEST             ( ( BaseType_t ) 0 ) /* Do not modify. */
#define portSCHEDULER_TASKSWITCH            ( ( BaseType_t ) 1 ) /* Do not modify. */
#define portSCHEDULER_STARTFIRSTTASK        ( ( BaseType_t ) 2 ) /* Do not modify. */

/* Number of recursive locks on each core: the task lock and the ISR lock. */
#define portRTOS_LOCK_COUNT                 ( 2 )

#ifndef configSETUP_TICK_INTERRUPT

/*
 * The user has not provided their own tick interrupt configuration,
 * so use the definition in this file (which uses the interval timer).
 */
    #define configSETUP_TICK_INTERRUPT()    prvSetupTimerInterrupt()
#endif /* configSETUP_TICK_INTERRUPT */

/* Number of entries in the RH850 system-call branch table. */
#define portSC_TABLE_ENTRY_COUNT        ( 256U )

/* Highest system-call channel configured in SCCFG. */
#define portSC_TABLE_HIGHEST_CHANNEL    ( 255U )

/* System registers (regID, selID) that configure the SYSCALL table. */
#define portSCCFG_REGISTER_ID           ( 11 )
#define portSCBP_REGISTER_ID            ( 12 )
#define portSYSCALL_REGISTER_SEL        ( 1 )

/*-----------------------------------------------------------
 * Function prototypes.
 *-----------------------------------------------------------*/

/* Used to catch tasks that attempt to return from their implementing function. */
static void prvTaskExitError( void );

/*
 * Sets up the periodic ISR used for the RTOS tick using the OSTM.
 * The application writer can define configSETUP_TICK_INTERRUPT() (in FreeRTOSConfig.h)
 * such that their own tick interrupt configuration is used in place of prvSetupTimerInterrupt().
 */
static void prvSetupTimerInterrupt( void );

/*
 * RH850 system-call branch table.
 * Each entry contains the relative displacement from the table base to the common system-call handler.
 * The table is referenced through the SCBP register when a syscall instruction is executed.
 */
#if ( configENABLE_MPU == 1 )
    PRIVILEGED_DATA volatile uint32_t ulPortSCTable[ portSC_TABLE_ENTRY_COUNT ];
#else
    volatile uint32_t ulPortSCTable[ portSC_TABLE_ENTRY_COUNT ];
#endif /* configENABLE_MPU == 1 */

/* Common handler entered for system-call requests. */
extern void vPortSYSCALL_Handler( void );

/* Initializes and selects the RH850 system-call branch table. */
void vPortSetSCBTable( void );

#if ( configENABLE_MPU == 1 )

/* Configures the fixed FreeRTOS MPU regions on the calling core and enables the MPU. */
    void vPortSetupMPU( void );

/* Checks whether the calling code is running in Supervisor mode. */
    BaseType_t xIsPrivileged( void );

/* Returns the current task to User mode after a privileged operation. */
    void vResetPrivilege( void );

/* Applies the current task's MPU settings to the hardware. */
    void vPortApplyTaskMPUSettings( void );

/* Stores the MPU settings assigned to a task. */
    void vPortStoreTaskMPUSettings( xMPU_SETTINGS * pxMPUSettings,
                                    const struct xMEMORY_REGION * const pxRegions,
                                    StackType_t * pxBottomOfStack,
                                    configSTACK_DEPTH_TYPE uxStackDepth );

/* Creates an MPU range from a start address and size. */
    static BaseType_t prvBuildMPURange( uint32_t ulStartAddress,
                                        uint32_t ulLengthInBytes,
                                        uint32_t * pulLowerAddress,
                                        uint32_t * pulUpperAddress );

/* Converts the standard FreeRTOS region flags to RH850 MPAT attributes. */
    static uint32_t prvBuildTaskRegionAttributes( uint32_t ulParameters );

/* Returns the first hardware MPU region reserved for the current core. */
    static uint8_t prvGetCurrentCoreMPUBaseRegion( void );

/* Clears and disables an unused task MPU region. */
    static void prvDisableTaskRegion( MPURegionSettings_t * pxRegion );

/* Writes one hardware MPU region of the calling core. */
    static void prvMPUSetRegion( uint32_t ulRegion,
                                 uint32_t ulMPLA,
                                 uint32_t ulMPUA,
                                 uint32_t ulMPAT );

/* Configures one fixed hardware MPU region and validates the result. */
    static void prvConfigureFixedMPURegion( uint32_t ulStartAddress,
                                            uint32_t ulEndAddress,
                                            uint32_t ulAttribute,
                                            uint8_t ucRegionNumber );

/* Reserves and configures the fixed MPU regions owned by FreeRTOS. */
    static void prvClaimPortMPURegions( void );

/* Checks that no other code uses the MPU regions reserved for FreeRTOS on the calling core. */
    static void prvCheckPortMPURegionsUnused( uint8_t ucFirstRegion,
                                              uint8_t ucMaxRegions );

/* Clears every MPU region of the calling core. */
    static void prvClearAllMPURegions( uint8_t ucMaxRegions );

    #if ( configUSE_MPU_WRAPPERS_V1 == 0 )

/* Validates a system call and saves the caller context. */
        void * pvPortSystemCallEnter( uint32_t ulSyscallNumber,
                                      uint32_t ulCallerLP,
                                      uint32_t ulCallerSP,
                                      uint32_t ulCallerEIPC ) PRIVILEGED_FUNCTION;

/* Returns the system-call stack pointer of the current task. */
        uint32_t * pulPortSystemCallGetStackTop( void ) PRIVILEGED_FUNCTION;

/* Validates the end of a system call and returns the saved return address of the caller. */
        uint32_t ulPortSystemCallGetCallerLP( uint32_t ulCallerEIPC ) PRIVILEGED_FUNCTION;

/* Returns the saved task stack pointer and clears the active call state. */
        uint32_t * pulPortSystemCallGetCallerSPAndClear( void ) PRIVILEGED_FUNCTION;

/* Converts RH850 User-mode MPAT settings to FreeRTOS access flags. */
        static uint32_t prvGetRegionAccessPermissions( uint32_t ulMPAT );

/* Returns whether the current task is privileged. */
        BaseType_t xPortIsTaskPrivileged( void );

/* Checks whether the current task may access the complete buffer. */
        BaseType_t xPortIsAuthorizedToAccessBuffer( const void * pvBuffer,
                                                    size_t xBufferLength,
                                                    uint32_t ulAccessRequested );

/* Checks whether the current task may access a kernel object. */
        BaseType_t xPortIsAuthorizedToAccessKernelObject( int32_t lObjectIndex );

/* Tracks whether the scheduler is running for Wrapper V2 access checks. */
        PRIVILEGED_DATA static volatile BaseType_t xSchedulerRunning = pdFALSE;
    #endif /* configUSE_MPU_WRAPPERS_V1 == 0 */
#endif /* configENABLE_MPU == 1 */

/* Function to start the first task executing. */
extern void vPortStartFirstTask( void );

/*
 * Scheduler request of each PE, checked by _vIrq_Handler when the interrupt is not nested:
 *   0 (portSCHEDULER_NOREQUEST): No request.
 *   1 (portSCHEDULER_TASKSWITCH): Switch the context.
 *   2 (portSCHEDULER_STARTFIRSTTASK): Start the first task on the other PEn.
 */
PRIVILEGED_DATA volatile BaseType_t xPortScheduleStatus[ configNUMBER_OF_CORES ] = { 0 };

/*
 * Number of interrupt handlers in progress on each PE:
 *   The port switches tasks only when no other interrupt handler is in progress.
 *   An interrupt during a task switches to the interrupt stack of the PE (uxInterruptStack).
 *   An interrupt during another interrupt handler stays on the same interrupt stack.
 *   Make the interrupt stack large enough for the largest number of interrupt handlers in progress at the same time.
 */
PRIVILEGED_DATA volatile UBaseType_t uxInterruptNesting[ configNUMBER_OF_CORES ] = { 0 };

/*
 * Interrupt cause (EIIC) of the ISR that runs on each PE:
 *   SYSCALL and nested interrupts change EIIC.
 *   _vIrq_Handler stores the value, and the handlers set EIIC from the value before eiret.
 */
PRIVILEGED_DATA volatile uint32_t ulPortRunningInterruptCause[ configNUMBER_OF_CORES ] = { 0 };

#ifndef configPORT_ISR_STACK_TOPS
    #error "Define configPORT_ISR_STACK_TOPS in FreeRTOSConfig.h"
#endif

/* Top of the interrupt stack of each PE (configPORT_ISR_STACK_TOPS in FreeRTOSConfig.h). */
const UBaseType_t uxInterruptStack[ configNUMBER_OF_CORES ] = configPORT_ISR_STACK_TOPS;

#if ( configENABLE_MPU == 1 )

/*
 * Values of GP (r4) and TP (r5) used by the kernel:
 *   xPortStartScheduler stores the values before the first task starts on any PE.
 *
 *   The handlers load the values again before kernel code runs for a task in User mode:
 *     A task in User mode can change GP and TP.
 */
    PRIVILEGED_DATA uint32_t ulPortGlobalPointer = 0UL;
    PRIVILEGED_DATA uint32_t ulPortTextPointer = 0UL;
#endif /* configENABLE_MPU == 1 */

/*
 * Number of nested acquisitions of each lock by each PE:
 *   The PE releases the lock only when the number returns to 0.
 *   The task lock and the ISR lock have separate numbers.
 */
volatile UBaseType_t uxLockNesting[ configNUMBER_OF_CORES ][ portRTOS_LOCK_COUNT ] = { 0 };

/* Interrupt handler of the OSTM: Increment the tick and request a task switch when needed. */
extern void vPortTickISR( void );

#if ( configNUMBER_OF_CORES > 1 )

/*
 * Set up the IPIR channel 1 of the current PE:
 *   Clear the pending requests and enable the requests from the other PEn.
 */
    void vPortEIC1( void );

/* Set up the IPIR interrupt (EIC1) of the current PE. */
    void vPortSetupEIC1( void );

/* Request a task switch on a PE: The inter-processor interrupt requests the switch on another PE. */
    void vPortYieldCore( BaseType_t xCoreID );

/*
 * Spinlock between the PEn:
 *   prvExclusiveLock() waits until the lock is free, then takes the lock.
 *   prvExclusiveRelease() frees the lock.
 *   Nested calls are not possible: Use vPortRecursiveLockAcquire() and vPortRecursiveLockRelease().
 */
    static void prvExclusiveLock( BaseType_t xBitPosition,
                                  volatile uint32_t * pulLockWord );
    static void prvExclusiveRelease( BaseType_t xBitPosition,
                                     volatile uint32_t * pulLockWord );

/* Handler of the inter-processor interrupt (IPIR channel 1): portYIELD_CORE() on another PE raises the interrupt. */
    extern void vPortIPIHandler( void );
    void vPortIPIRClearRequest( void );

/*
 * Recursive spinlock between the PEn, for the task lock and the ISR lock of the kernel:
 *   A PE waits until the lock is free.
 *   The PE holding the lock can take the lock again without waiting.
 *   Tasks and interrupt handlers can call the functions.
 */
    void vPortRecursiveLockAcquire( BaseType_t xCoreID,
                                    BaseType_t xFromIsr );
    void vPortRecursiveLockRelease( BaseType_t xCoreID,
                                    BaseType_t xFromIsr );

#endif /* (configNUMBER_OF_CORES > 1) */

/*-----------------------------------------------------------*/

/*
 * Get TP (Text Pointer - r5).
 * Reads the current value of the TP general-purpose register.
 * Returns the uint32_t register value.
 */
#if defined( __CCRH__ )
    #pragma inline_asm  prvGetTP
    static uint32_t prvGetTP( void )
    {
/* *INDENT-OFF* */
    mov r5, r10
/* *INDENT-ON* */
    }

#elif defined( __ghs__ ) || defined( __ICCRH850__ )
    portSTATIC_FORCEINLINE uint32_t prvGetTP( void )
    {
        uint32_t ulResult;

        __asm volatile ( "mov r5, %0" : "=r" ( ulResult ) );

        return ulResult;
    }

#endif /* if defined( __CCRH__ ) */

#if ( configENABLE_MPU == 1 )

/*
 * Get GP (Global Pointer - r4).
 * Reads the current value of the GP general-purpose register.
 * Returns the uint32_t register value.
 */
    #if defined( __CCRH__ )
        #pragma inline_asm  prvGetGP
        static uint32_t prvGetGP( void )
        {
/* *INDENT-OFF* */
    mov r4, r10
/* *INDENT-ON* */
        }

    #elif defined( __ghs__ ) || defined( __ICCRH850__ )
        portSTATIC_FORCEINLINE uint32_t prvGetGP( void )
        {
            uint32_t ulResult;

            __asm volatile ( "mov r4, %0" : "=r" ( ulResult ) );

            return ulResult;
        }

    #endif /* if defined( __CCRH__ ) */
#endif /* configENABLE_MPU == 1 */

/*-----------------------------------------------------------*/

/*
 * Initializes the RH850 system-call branch table.
 * Every system-call channel is routed to the common system-call handler.
 * Each table entry stores the handler address as a displacement relative to the base address of ulPortSCTable.
 */
void vPortSetSCBTable( void )
{
    for( uint32_t ulIndex = 0U; ulIndex < portSC_TABLE_ENTRY_COUNT; ulIndex++ )
    {
        /* Calculate the handler displacement from the SC table base. */
        ulPortSCTable[ ulIndex ] = ( uint32_t ) vPortSYSCALL_Handler - ( uint32_t ) ulPortSCTable;
    }

    /* Select ulPortSCTable as the system-call branch table. */
    portLDSR( portSCBP_REGISTER_ID, portSYSCALL_REGISTER_SEL, ( uint32_t ) ulPortSCTable );

    /* Enable system-call channels 0 through 255. */
    portLDSR( portSCCFG_REGISTER_ID, portSYSCALL_REGISTER_SEL, portSC_TABLE_HIGHEST_CHANNEL );
}

/*-----------------------------------------------------------*/

/*
 * Interrupt mask for tasks and interrupt handlers (portSET_INTERRUPT_MASK and portSET_INTERRUPT_MASK_FROM_ISR):
 *   Disable the interrupts and return the previous PSW.
 */
UBaseType_t uxPortSetInterruptMask( void )
{
    uint32_t const ulPSWValue = portSTSR( portPSW_REGISTER_ID, portREGISTER_SEL_0 );

    portDISABLE_INTERRUPTS();

    /* It returns current value of Program Status Word register. */
    return ( UBaseType_t ) ulPSWValue;
}

/*-----------------------------------------------------------*/

void vPortClearInterruptMask( UBaseType_t uxSavedInterruptStatus )
{
    uint32_t ulPSWValue = portSTSR( portPSW_REGISTER_ID, portREGISTER_SEL_0 );

    /*
     * Interrupt Disable status is indicated by bit 5 of PSW (PSW.ID)
     * (1: Interrupt is disabled; 0: Interrupt is enabled).
     *
     * Revert to the status before the interrupt mask.
     */
    ulPSWValue &= ( ~( portPSW_ID_MASK ) );
    ulPSWValue |= ( portPSW_ID_MASK & ( uint32_t ) uxSavedInterruptStatus );
    portLDSR( portPSW_REGISTER_ID, portREGISTER_SEL_0, ulPSWValue );
}

/*-----------------------------------------------------------*/

/* Return the core ID: The PEID register (regID 0, selID 2) holds the PE number. */
BaseType_t xPortGetCoreID( void )
{
    #if ( configNUMBER_OF_CORES > 1 )
        /* Get the PEID value. */
        return ( BaseType_t ) portSTSR( portPEID_REGISTER_ID, portPEID_REGISTER_SEL );
    #else
        /* Single core: The core ID is always 0. */
        return ( BaseType_t ) 0;
    #endif
}

/*-----------------------------------------------------------*/

/*
 * Return the TCB of the task running on the current PE:
 *   The kernel keeps the TCB in pxCurrentTCB (single core) or pxCurrentTCBs[] (SMP).
 *   xTaskGetCurrentTaskHandle() returns the TCB in both cases.
 */
void * pvPortGetCurrentTCB( void )
{
    void * pvCurrentTCB = ( void * ) xTaskGetCurrentTaskHandle();

    configASSERT( pvCurrentTCB != NULL );

    return pvCurrentTCB;
}

/*-----------------------------------------------------------*/

/*
 * This function checks if a context switch is required and,
 * if so, updates the scheduler status for the core on which the function is called.
 *
 * The scheduler status is set to indicate that a task switch should occur.
 */
void vPortSetSwitch( BaseType_t xSwitchRequired )
{
    if( xSwitchRequired != pdFALSE )
    {
        xPortScheduleStatus[ xPortGetCoreID() ] = portSCHEDULER_TASKSWITCH;
    }
}

/*-----------------------------------------------------------*/

#if ( configENABLE_MPU == 1 )

/*
 * Set up the first context of a new task, ready to be placed under the scheduler control.
 * Place the context in ulContext of the TCB, in the order read by portRESTORE_CONTEXT.
 *
 * @param[in]  pxTopOfStack   Pointer to top of this task's stack.
 * @param[in]  pxCode         Task function, stored as initial PC for the task.
 * @param[in]  pvParameters   Parameters for task.
 * @param[in]  xRunPrivileged Selects the initial task privilege level.
 * @param[out] pxMPUSettings  MPU and system-call settings for the task, including ulContext.
 *
 * @return     Start of the first context in ulContext.
 */
    StackType_t * pxPortInitialiseStack( StackType_t * pxTopOfStack,
                                         TaskFunction_t pxCode,
                                         void * pvParameters,
                                         BaseType_t xRunPrivileged,
                                         xMPU_SETTINGS * pxMPUSettings )
    {
        /*
         * Preserve the required system-control bits from the current PSW.
         * The task privilege bit is updated below.
         */
        StackType_t xInitialPSW =
            ( StackType_t ) ( portCURRENT_PSW_VALUE & portINITIAL_PSW_MASK );

        /* Ensure that valid MPU settings are provided for the new task. */
        configASSERT( pxMPUSettings != NULL );

        if( xRunPrivileged == pdTRUE )
        {
            /* Mark the task as privileged in its MPU settings. */
            pxMPUSettings->ulTaskFlags = portTASK_IS_PRIVILEGED_FLAG;

            /* Clear PSW.UM so the task starts in Supervisor mode. */
            xInitialPSW &= ( StackType_t ) ~portPSW_UM_MASK;
        }
        else
        {
            /* Mark the task as unprivileged in its MPU settings. */
            pxMPUSettings->ulTaskFlags = portTASK_IS_UNPRIVILEGED_FLAG;

            /* Set PSW.UM so the task starts in User mode. */
            xInitialPSW |= ( StackType_t ) portPSW_UM_MASK;
        }

        #if ( configUSE_MPU_WRAPPERS_V1 == 0 )
        {
            /*
             * Start from the first address after the system-call stack buffer.
             * The RH850 stack grows toward lower addresses.
             */
            uintptr_t uxSystemCallStackTop = ( uintptr_t )
                                             &pxMPUSettings->xSystemCallStackInfo
                                                .ulSystemCallStackBuffer[ configSYSTEM_CALL_STACK_SIZE ];

            /* Align the system-call stack top to the boundary required by the selected compiler ABI. */
            uxSystemCallStackTop &= ~portSYSTEM_CALL_STACK_ALIGNMENT_MASK;

            /* Store the aligned stack pointer used while privileged system-call implementations are running. */
            pxMPUSettings->xSystemCallStackInfo.pulSystemCallStack =
                ( uint32_t * ) uxSystemCallStackTop;

            /*
             * No system call is active when the task is created.
             * This field becomes non-NULL when Wrapper V2 saves the task SP.
             */
            pxMPUSettings->xSystemCallStackInfo.pulTaskStack = NULL;

            /* No caller return address has been saved yet. */
            pxMPUSettings->xSystemCallStackInfo.ulLinkRegisterAtSystemCallEntry = 0UL;
        }
        #endif /* configUSE_MPU_WRAPPERS_V1 == 0 */

        {
            /*
             * Build the first context of the task in ulContext of the TCB, not on the stack of the task:
             *   The order is the order in which portRESTORE_CONTEXT reads the context, from ulContext[ 0 ] up.
             *   MAX_CONTEXT_SIZE in portmacro.h shows the layout.
             *   EIWR holds the SP of the task: The stack of the task is empty when the task starts.
             *   EIPSW holds PSW.UM: User mode or Supervisor mode, selected by xRunPrivileged.
             */
            uint32_t ulIndex = 0UL;

            #if ( configENABLE_FXU == 1 )
                pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portCURRENT_SR_ZERO_VALUE; /* FXXP. */
                ulIndex++;

                /*
                 * Reserve the FXU registers on every PE: The context has the same layout on all PEn.
                 * The FXU registers can be read only when PSW.CU1 is set.
                 */
                if( ( portCURRENT_PSW_VALUE & portPSW_CU1_MASK ) != 0UL )
                {
                    pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) ( portCURRENT_FXSR_VALUE & portINITIAL_FXSR_MASK ); /* FXSR. */
                }
                else
                {
                    pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portCURRENT_SR_ZERO_VALUE; /* FXSR. */
                }
                ulIndex++;
            #endif /* configENABLE_FXU == 1 */

            #if ( configENABLE_FPU == 1 )
                pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portCURRENT_SR_ZERO_VALUE;                          /* FPEPC. */
                ulIndex++;
                pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) ( portCURRENT_FPSR_VALUE & portINITIAL_FPSR_MASK ); /* FPSR. */
                ulIndex++;
            #endif /* configENABLE_FPU == 1 */

            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portCURRENT_SR_ZERO_VALUE; /* CTPC. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) xInitialPSW;               /* CTPSW. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) ( pxTopOfStack + 1 );      /* EIWR: SP of the task. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portCURRENT_SR_ZERO_VALUE; /* EIIC. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) pxCode;                    /* EIPC. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) xInitialPSW;               /* EIPSW. */
            ulIndex++;

            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R2;  /* r2. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R1;  /* r1. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R30; /* r30 (EP). */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R29; /* r29. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R28; /* r28. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R27; /* r27. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R26; /* r26. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R25; /* r25. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R24; /* r24. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R23; /* r23. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R22; /* r22. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R21; /* r21. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R20; /* r20. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R19; /* r19. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R18; /* r18. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R17; /* r17. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R16; /* r16. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R15; /* r15. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R14; /* r14. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R13; /* r13. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R12; /* r12. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R11; /* r11. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R10; /* r10. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R9;  /* r9. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R8;  /* r8. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R7;  /* r7. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) pvParameters;                /* r6. */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) portSTACK_INITIAL_VALUE_R5;  /* r5 (TP). */
            ulIndex++;
            pxMPUSettings->ulContext[ ulIndex ] = ( uint32_t ) prvTaskExitError;            /* LP. */
            ulIndex++;

            /* The first context fills ulContext except the spare word at the end. */
            configASSERT( ulIndex == ( MAX_CONTEXT_SIZE - 1UL ) );

            /*
             * pxTopOfStack in the TCB points to the start of the saved context:
             *   portRESTORE_CONTEXT reads the context from there.
             */
            pxTopOfStack = ( StackType_t * ) &( pxMPUSettings->ulContext[ 0 ] );
        }

        return pxTopOfStack;
    }

#else /* configENABLE_MPU == 1 */

/*
 * Set up the stack of a new task so it is ready to be placed under the scheduler control.
 * The registers have to be placed on the stack in the order that the port expects to find them.
 *
 * @param[in]  pxTopOfStack  Pointer to top of this task's stack.
 * @param[in]  pxCode        Task function, stored as initial PC for the task.
 * @param[in]  pvParameters  Parameters for task.
 *
 * @return     Updated stack pointer after the initial context is stored.
 */
    StackType_t * pxPortInitialiseStack( StackType_t * pxTopOfStack,
                                         TaskFunction_t pxCode,
                                         void * pvParameters )
    {
        /* Preserve the required system-control bits from the current PSW. */
        StackType_t xInitialPSW =
            ( StackType_t ) ( portCURRENT_PSW_VALUE & portINITIAL_PSW_MASK );

        /* Simulate the Stack frame as it would be created by a context switch interrupt. */
        *pxTopOfStack = ( StackType_t ) prvTaskExitError;            /* R31 (LP) */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R5;  /* R5 (TP)  */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) pvParameters;                /* R6       */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R7;  /* R7       */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R8;  /* R8       */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R9;  /* R9       */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R10; /* R10      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R11; /* R11      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R12; /* R12      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R13; /* R13      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R14; /* R14      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R15; /* R15      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R16; /* R16      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R17; /* R17      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R18; /* R18      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R19; /* R19      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R20; /* R20      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R21; /* R21      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R22; /* R22      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R23; /* R23      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R24; /* R24      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R25; /* R25      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R26; /* R26      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R27; /* R27      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R28; /* R28      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R29; /* R29      */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R30; /* R30 (EP) */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R1;  /* R1       */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portSTACK_INITIAL_VALUE_R2;  /* R2       */

        pxTopOfStack--;

        /* Keep System pre-configuration (HV, CUx, EBV) as current setting in PSW register. */
        *pxTopOfStack = xInitialPSW;                               /* EIPSW */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) pxCode;                    /* EIPC */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portCURRENT_SR_ZERO_VALUE; /* EIIC */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portCURRENT_SR_ZERO_VALUE; /* EIWR */
        pxTopOfStack--;
        *pxTopOfStack = xInitialPSW;                               /* CTPSW */
        pxTopOfStack--;
        *pxTopOfStack = ( StackType_t ) portCURRENT_SR_ZERO_VALUE; /* CTPC */

        /* If FPU is enabled, initialize the FPU registers in Stack. */
        #if ( configENABLE_FPU == 1 )
            pxTopOfStack--;
            *pxTopOfStack = ( StackType_t ) ( portCURRENT_FPSR_VALUE & portINITIAL_FPSR_MASK ); /* FPSR */
            pxTopOfStack--;
            *pxTopOfStack = ( StackType_t ) portCURRENT_SR_ZERO_VALUE;                          /* FPEPC */
        #endif /* (configENABLE_FPU == 1) */

        /*
         * If FXU is enabled, reserve the FXU registers in the stack on every PE,
         * so that the context frame has the same layout on all PEn.
         *
         * The FXU registers can be read only when PSW.CU1 is set,
         * which the startup code does only on the PEn that implement an FXU.
         *
         * The portasm handlers apply the same rule.
         */
        #if ( configENABLE_FXU == 1 )
            pxTopOfStack--;

            if( ( portCURRENT_PSW_VALUE & portPSW_CU1_MASK ) != 0UL )
            {
                *pxTopOfStack = ( StackType_t ) ( portCURRENT_FXSR_VALUE & portINITIAL_FXSR_MASK ); /* FXSR */
            }
            else
            {
                *pxTopOfStack = ( StackType_t ) portCURRENT_SR_ZERO_VALUE; /* FXSR */
            }

            pxTopOfStack--;
            *pxTopOfStack = ( StackType_t ) portCURRENT_SR_ZERO_VALUE; /* FXXP */
        #endif /* (configENABLE_FXU == 1) */

        return pxTopOfStack;
    }

#endif /* configENABLE_MPU == 1 */

/*-----------------------------------------------------------*/

/* Configures the tick frequency and starts the first task. */
BaseType_t xPortStartScheduler( void )
{
    #if ( configNUMBER_OF_CORES > 1 )
        BaseType_t xCurrentCore = xPortGetCoreID();
    #endif

    /*
     * Prevent interrupt by timer interrupt during starting first task.
     * The interrupt shall be enabled automatically by being restored from task stack.
     */
    portDISABLE_INTERRUPTS();

    #if ( configENABLE_MPU == 1 )

        /*
         * Store the GP and TP values of the kernel before the first task starts on any PE:
         *   The handlers load the values again before kernel code runs for a task in User mode.
         */
        ulPortGlobalPointer = prvGetGP();
        ulPortTextPointer = prvGetTP();

        #if ( configUSE_MPU_WRAPPERS_V1 == 0 )
            /* Enable MPU Wrapper V2 access checks after the MPU is initialized. */
            xSchedulerRunning = pdTRUE;
        #endif /* configUSE_MPU_WRAPPERS_V1 == 0 */
    #endif /* configENABLE_MPU == 1 */

    /* Set up the tick interrupt. */
    configSETUP_TICK_INTERRUPT();

    #if ( configNUMBER_OF_CORES > 1 )
        /* Start scheduler on other cores. */
        for( BaseType_t xCoreID = ( BaseType_t ) 0; xCoreID < ( BaseType_t ) configNUMBER_OF_CORES; xCoreID++ )
        {
            if( xCoreID != xCurrentCore )
            {
                /*
                 * Request the other PEn to start the first task:
                 *   The PEn starts the first task without vTaskSwitchContext().
                 */
                xPortScheduleStatus[ xCoreID ] = portSCHEDULER_STARTFIRSTTASK;
                vPortYieldCore( xCoreID );
            }
            else
            {
                /* The current PE starts the first task with vPortStartFirstTask() below. */
                xPortScheduleStatus[ xCoreID ] = portSCHEDULER_NOREQUEST;
            }
        }
    #endif /* if ( configNUMBER_OF_CORES > 1 ) */

    /* Start the first task on the current PE. */
    vPortStartFirstTask();

    /* Should never get here as the tasks will now be executing! */
    prvTaskExitError();

    /*
     * To prevent compiler warnings in the case that the application writer overrides
     * this functionality by defining configTASK_RETURN_ADDRESS.
     *
     * Call vTaskSwitchContext(), so link time optimization does not remove the symbol.
     */
    vTaskSwitchContext(
        #if ( configNUMBER_OF_CORES > 1 )
            xCurrentCore
        #endif
        );

    return pdFALSE;
}

/*-----------------------------------------------------------*/

/* Used to catch tasks that attempt to return from their implementing function. */
static void prvTaskExitError( void )
{
    /*
     * A function that implements a task must not exit or
     * attempt to return to its caller as there is nothing to return to.
     *
     * If a task wants to exit it should instead call vTaskDelete( NULL ).
     *
     * Artificially force an assert() to be triggered if configASSERT() is defined,
     * then stop here so application writers can catch the error.
     *
     * This statement will always fail, triggering the assert.
     */
    configASSERT( pdFALSE );

    /*
     * The following statement may be unreachable because configASSERT(pdFALSE)
     * always triggers an assertion failure, which typically halts program execution.
     *
     * The warning may be reported to indicate
     * that the compiler detects the subsequent code will not be executed.
     *
     * The warning is acceptable to ensure program is
     * halt regardless of configASSERT(pdFALSE) implementation.
     */
    portDISABLE_INTERRUPTS();

    for( ; ; )
    {
        /* Infinite loop to ensure the function does not return. */
    }
}

/*-----------------------------------------------------------*/

void vPortEndScheduler( void )
{
    /*
     * Not implemented in ports where there is nothing to return to.
     * Artificially force an assert.
     */
    configASSERT( pdFALSE );
}

#if ( configENABLE_MPU == 1 )

    #if defined( __CCRH__ ) || defined( __ICCRH850__ )

/* Linker-defined boundaries of the privileged kernel code region. */
        extern uint32_t _privileged_functions_start__[];
        extern uint32_t _privileged_functions_end__[];

/* Linker-defined boundaries of the unprivileged application code region. */
        extern uint32_t _unprivileged_flash_start__[];
        extern uint32_t _unprivileged_flash_end__[];

/* Linker-defined boundaries of the privileged kernel data region. */
        extern uint32_t _privileged_ram_start__[];
        extern uint32_t _privileged_ram_end__[];

/* Linker-defined boundaries of the MPU wrapper code region. */
        extern uint32_t _syscalls_flash_start__[];
        extern uint32_t _syscalls_flash_end__[];

/* Convert the linker-defined boundaries to addresses used to set up the MPU. */
        #define portPRIVILEGED_FLASH_START_ADDRESS      ( ( uint32_t ) _privileged_functions_start__ )
        #define portPRIVILEGED_FLASH_END_ADDRESS        ( ( uint32_t ) _privileged_functions_end__ )
        #define portUNPRIVILEGED_FLASH_START_ADDRESS    ( ( uint32_t ) _unprivileged_flash_start__ )
        #define portUNPRIVILEGED_FLASH_END_ADDRESS      ( ( uint32_t ) _unprivileged_flash_end__ )
        #define portPRIVILEGED_RAM_START_ADDRESS        ( ( uint32_t ) _privileged_ram_start__ )
        #define portPRIVILEGED_RAM_END_ADDRESS          ( ( uint32_t ) _privileged_ram_end__ )

/* Convert the linker-defined boundaries to addresses used by the system call checks. */
        #define portSYSCALLS_FLASH_START_ADDRESS        ( ( uint32_t ) _syscalls_flash_start__ )
        #define portSYSCALLS_FLASH_END_ADDRESS          ( ( uint32_t ) _syscalls_flash_end__ )

    #elif defined( __ghs__ )

/* Linker-defined boundaries of the privileged kernel code region. */
        extern uint32_t __privileged_functions_start__[];
        extern uint32_t __privileged_functions_end__[];

/* Linker-defined boundaries of the unprivileged application code region. */
        extern uint32_t __unprivileged_flash_start__[];
        extern uint32_t __unprivileged_flash_end__[];

/* Linker-defined boundaries of the privileged kernel data region. */
        extern uint32_t __privileged_ram_start__[];
        extern uint32_t __privileged_ram_end__[];

/* Linker-defined boundaries of the MPU wrapper code region. */
        extern uint32_t __syscalls_flash_start__[];
        extern uint32_t __syscalls_flash_end__[];

/* Convert the linker-defined boundaries to addresses used to set up the MPU. */
        #define portPRIVILEGED_FLASH_START_ADDRESS      ( ( uint32_t ) __privileged_functions_start__ )
        #define portPRIVILEGED_FLASH_END_ADDRESS        ( ( uint32_t ) __privileged_functions_end__ )
        #define portUNPRIVILEGED_FLASH_START_ADDRESS    ( ( uint32_t ) __unprivileged_flash_start__ )
        #define portUNPRIVILEGED_FLASH_END_ADDRESS      ( ( uint32_t ) __unprivileged_flash_end__ )
        #define portPRIVILEGED_RAM_START_ADDRESS        ( ( uint32_t ) __privileged_ram_start__ )
        #define portPRIVILEGED_RAM_END_ADDRESS          ( ( uint32_t ) __privileged_ram_end__ )

/* Convert the linker-defined boundaries to addresses used by the system call checks. */
        #define portSYSCALLS_FLASH_START_ADDRESS        ( ( uint32_t ) __syscalls_flash_start__ )
        #define portSYSCALLS_FLASH_END_ADDRESS          ( ( uint32_t ) __syscalls_flash_end__ )
    #endif /* if defined( __CCRH__ ) || defined( __ICCRH850__ ) */

/* First hardware MPU region reserved for FreeRTOS on each core. */
    PRIVILEGED_DATA static uint8_t ucPortMPUBaseRegion[ configNUMBER_OF_CORES ] = { 0 };

/* Indicates whether fixed FreeRTOS MPU regions are ready on each core. */
    PRIVILEGED_DATA static BaseType_t xPortMPUInitialized[ configNUMBER_OF_CORES ] = { pdFALSE };

/*
 * Gets the first MPU region number reserved for the current core.
 * Callers add a fixed offset to reach a specific region.
 */
    static uint8_t prvGetCurrentCoreMPUBaseRegion( void )
    {
        UBaseType_t const uxCoreID = ( UBaseType_t ) portGET_CORE_ID();
        BaseType_t const xCoreMPUInitialized = xPortMPUInitialized[ uxCoreID ];

        configASSERT( xCoreMPUInitialized == pdTRUE );

        return ucPortMPUBaseRegion[ uxCoreID ];
    }

/* Converts a start address and byte length to the inclusive address boundaries written to MPLA and MPUA. */
    static BaseType_t prvBuildMPURange( uint32_t ulStartAddress,
                                        uint32_t ulLengthInBytes,
                                        uint32_t * pulLowerAddress,
                                        uint32_t * pulUpperAddress )
    {
        /* Mask used to check the required MPU address alignment. */
        uint32_t const ulAlignmentMask = portMPU_ADDRESS_ALIGNMENT - 1UL;

        /* Ensure that valid output pointers are provided. */
        configASSERT( pulLowerAddress != NULL );
        configASSERT( pulUpperAddress != NULL );

        /* Reject an empty range or an address calculation that would overflow. */
        if( ( ulLengthInBytes == 0UL ) ||
            portADD_UINT32_WILL_OVERFLOW( ulStartAddress, ulLengthInBytes - 1UL ) )
        {
            return pdFALSE;
        }

        /* The start address must be aligned and the length must be a multiple of the MPU address alignment. */
        if( ( ( ulStartAddress & ulAlignmentMask ) != 0UL ) ||
            ( ( ulLengthInBytes & ulAlignmentMask ) != 0UL ) )
        {
            return pdFALSE;
        }

        /*
         * The MPU ranges use an inclusive upper address.
         * For example, a 4-byte region is starting at 0x1000, and ends at 0x1003.
         */
        uint32_t const ulUpperAddress = ulStartAddress + ulLengthInBytes - 1UL;

        /* Return the validated inclusive MPU address boundaries. */
        *pulLowerAddress = ulStartAddress;
        *pulUpperAddress = ulUpperAddress;

        return pdTRUE;
    }

/*
 * Converts FreeRTOS MPU settings to RH850 MPAT settings.
 *
 * MemoryRegion_t.ulParameters stores the access settings selected by
 * the application, such as read-only, read/write, and execute-never.
 *
 * FreeRTOS settings cannot be written directly to the RH850 MPAT register
 * because FreeRTOS and RH850 use different bit definitions.
 *
 * This function converts the FreeRTOS settings into the RH850 settings
 * used to control User-mode and Supervisor-mode access.
 *
 * The caller adds the region-enable bit after this function returns.
 *
 * Usage note:
 * - Select either tskMPU_REGION_READ_ONLY or tskMPU_REGION_READ_WRITE
 *   for each configured region.
 *
 * - Add tskMPU_REGION_EXECUTE_NEVER for regions that contain only data,
 *   such as buffers, task data, or peripheral registers.
 *
 * - Do not add tskMPU_REGION_EXECUTE_NEVER when code must run from the region.
 * - Execute-never does not change the region's read or write access.
 *
 * Examples:
 * 1/ Read-only code region:
 *      tskMPU_REGION_READ_ONLY
 *
 * 2/ Read-only data region:
 *      tskMPU_REGION_READ_ONLY |
 *      tskMPU_REGION_EXECUTE_NEVER
 *
 * 3/ Read/write data region:
 *      tskMPU_REGION_READ_WRITE |
 *      tskMPU_REGION_EXECUTE_NEVER
 *
 * 4/ Read/write executable region:
 *    (Use this setting only when code must run from a writable region)
 *      tskMPU_REGION_READ_WRITE
 *
 * 5/ Invalid settings:
 *    5.1/ No read or write permission is selected:
 *           tskMPU_REGION_EXECUTE_NEVER
 *
 *    5.2/ Conflicting read/write permissions are selected:
 *           tskMPU_REGION_READ_ONLY |
 *           tskMPU_REGION_READ_WRITE
 *
 * 6/ tskMPU_REGION_EXECUTE_NEVER must be combined with either
 *    tskMPU_REGION_READ_ONLY or tskMPU_REGION_READ_WRITE.
 */
    static uint32_t prvBuildTaskRegionAttributes( uint32_t ulParameters )
    {
        uint32_t ulAttributes;

        /*
         * Get the read-only or read/write setting.
         * The execute-never setting is handled separately below.
         */
        uint32_t const ulAccessPermissions = ulParameters &
                                             ( tskMPU_REGION_READ_ONLY | tskMPU_REGION_READ_WRITE );

        /*
         * A configured region must be either read-only or read/write.
         * Setting both options, or neither option, is not valid.
         */
        configASSERT( ( ulAccessPermissions == tskMPU_REGION_READ_ONLY ) ||
                      ( ulAccessPermissions == tskMPU_REGION_READ_WRITE ) );

        if( ulAccessPermissions == tskMPU_REGION_READ_WRITE )
        {
            /*
             * Allow User-mode tasks and Supervisor-mode code
             * to read from and write to this region.
             */
            ulAttributes = portMPU_REGION_READ_WRITE;
        }
        else
        {
            /*
             * Allow User-mode tasks and Supervisor-mode code
             * to read this region, but do not allow write access.
             */
            ulAttributes = portMPU_REGION_READ_ONLY;
        }

        /*
         * Add execute permission only when the region is not marked as execute-never.
         * Read and write permissions are handled separately.
         */
        if( ( ulParameters & tskMPU_REGION_EXECUTE_NEVER ) == 0UL )
        {
            ulAttributes |= portMPU_REGION_EXECUTABLE;
        }

        return ulAttributes;
    }

/* Clears the settings of an unused task MPU region. */
    static void prvDisableTaskRegion( MPURegionSettings_t * pxRegion )
    {
        /* Ensure that a valid region setting is provided. */
        configASSERT( pxRegion != NULL );

        /* Clear the region boundaries and disable all access permissions. */
        pxRegion->ulMPLA = 0UL;
        pxRegion->ulMPUA = 0UL;
        pxRegion->ulMPAT = 0UL;
    }

/*
 * Writes one hardware MPU region of the calling core.
 * MPLA and MPUA hold inclusive word addresses. Bits 1 and 0 are reserved and written as 0;
 * the hardware handles bits 1 and 0 of the maximum address as 1.
 * Every caller derives ulRegion from MPCFG.NMPUE, which prvClaimPortMPURegions() checks once.
 */
    static void prvMPUSetRegion( uint32_t ulRegion,
                                 uint32_t ulMPLA,
                                 uint32_t ulMPUA,
                                 uint32_t ulMPAT )
    {
        portLDSR( portMPU_REG_MPIDX, portMPU_REG_SEL, ulRegion );
        portLDSR( portMPU_REG_MPLA, portMPU_REG_SEL, ulMPLA & ~( portMPU_ADDRESS_ALIGNMENT - 1UL ) );
        portLDSR( portMPU_REG_MPUA, portMPU_REG_SEL, ulMPUA & ~( portMPU_ADDRESS_ALIGNMENT - 1UL ) );
        portLDSR( portMPU_REG_MPAT, portMPU_REG_SEL, ulMPAT );
    }

/*
 * Configures one fixed hardware MPU region.
 * Checks the address range and the alignment shared by every fixed region below.
 */
    static void prvConfigureFixedMPURegion( uint32_t ulStartAddress,
                                            uint32_t ulEndAddress,
                                            uint32_t ulAttribute,
                                            uint8_t ucRegionNumber )
    {
        /* The linker end symbol is inclusive and must be above the start symbol. */
        configASSERT( ulEndAddress > ulStartAddress );

        /*
         * The MPU matches word addresses. A region that does not start and end on a 4-byte boundary
         * would cover the neighbouring bytes, for example the last bytes of the privileged code.
         */
        configASSERT( ( ulStartAddress & ( portMPU_ADDRESS_ALIGNMENT - 1UL ) ) == 0UL );
        configASSERT( ( ( ulEndAddress + 1UL ) & ( portMPU_ADDRESS_ALIGNMENT - 1UL ) ) == 0UL );

        prvMPUSetRegion( ( uint32_t ) ucRegionNumber, ulStartAddress, ulEndAddress, ulAttribute );
    }

/*
 * Checks that the regions reserved for FreeRTOS have no MPU setting before the scheduler starts.
 * Call this function only when the MPU was already enabled before the scheduler starts.
 * Unused regions hold zero, so a non-zero register means that other code already uses the region.
 */
    static void prvCheckPortMPURegionsUnused( uint8_t ucFirstRegion,
                                              uint8_t ucMaxRegions )
    {
        for( uint32_t ulRegion = ( uint32_t ) ucFirstRegion; ulRegion < ( uint32_t ) ucMaxRegions; ulRegion++ )
        {
            portLDSR( portMPU_REG_MPIDX, portMPU_REG_SEL, ulRegion );

            /*
             * MPIDX is not guaranteed to be reflected in a following STSR of MPLA, MPUA or MPAT.
             * SYNCP waits until the preceding LDSR completes.
             */
            portSYNCP();
            configASSERT( portSTSR( portMPU_REG_MPLA, portMPU_REG_SEL ) == 0UL );
            configASSERT( portSTSR( portMPU_REG_MPUA, portMPU_REG_SEL ) == 0UL );
            configASSERT( portSTSR( portMPU_REG_MPAT, portMPU_REG_SEL ) == 0UL );
        }
    }

/*
 * Clears every MPU region of the current core.
 * Call this function only while the MPU is disabled.
 */
    static void prvClearAllMPURegions( uint8_t ucMaxRegions )
    {
        for( uint32_t ulRegion = 0UL; ulRegion < ( uint32_t ) ucMaxRegions; ulRegion++ )
        {
            prvMPUSetRegion( ulRegion, 0UL, 0UL, 0UL );
        }
    }

/*
 * Reserves the highest-numbered hardware MPU regions for FreeRTOS,
 * configures the fixed kernel code, application code, and kernel data regions, and enables the MPU.
 * Works both when the MPU was already enabled before the scheduler starts and when it is still disabled.
 */
    static void prvClaimPortMPURegions( void )
    {
        UBaseType_t const uxCoreID = ( UBaseType_t ) portGET_CORE_ID();

        /* Get the number of MPU regions implemented by the current core. */
        uint8_t const ucMaxRegions = ( uint8_t ) portMPU_GET_NUM_REGIONS();

        configASSERT( ucMaxRegions >= ( uint8_t ) configTOTAL_MPU_REGIONS );

        /* FreeRTOS owns one continuous block of the highest region IDs. */
        ucPortMPUBaseRegion[ uxCoreID ] =
            ( uint8_t ) ( ucMaxRegions - ( uint8_t ) configTOTAL_MPU_REGIONS );

        uint8_t const ucCurrentCoreMPUBaseRegion = ucPortMPUBaseRegion[ uxCoreID ];

        /*
         * The MPU may already be enabled with existing MPU settings before the scheduler starts.
         * Keep the current Supervisor-mode access setting (MPM.SVP) when the MPU is enabled.
         * Use the reset value of MPM.SVP (no restriction in Supervisor mode) when the MPU is disabled,
         * the same as PRIVDEFENA in the Arm port.
         */
        uint32_t const ulMPM = portMPU_GET_MPM();
        BaseType_t const xMPUWasEnabled = ( ( ulMPM & portMPU_MPM_MPE ) != 0UL ) ? pdTRUE : pdFALSE;
        uint32_t const ulSvAccess = ( xMPUWasEnabled == pdTRUE ) ? ( ulMPM & portMPU_MPM_SVP ) : 0UL;

        /*
         * Check the FreeRTOS block before changing anything.
         * A conflict with an existing MPU setting then leaves the MPU untouched.
         */
        if( xMPUWasEnabled == pdTRUE )
        {
            /* Regions used outside FreeRTOS must remain below the FreeRTOS-owned block. */
            prvCheckPortMPURegionsUnused( ucCurrentCoreMPUBaseRegion, ucMaxRegions );
        }

        /* Disable the MPU while the fixed regions are programmed. */
        portMPU_SET_MPM( ulMPM & ~portMPU_MPM_MPE );

        if( xMPUWasEnabled == pdFALSE )
        {
            /* No MPU setting exists yet. Clear every region, because the values after reset are undefined. */
            prvClearAllMPURegions( ucMaxRegions );
        }

        /*
         * Region name: "FreeRTOS privileged flash".
         * Privileged flash region for FreeRTOS kernel code.
         * Only Supervisor mode can read and execute this region.
         */
        prvConfigureFixedMPURegion( portPRIVILEGED_FLASH_START_ADDRESS,
                                    portPRIVILEGED_FLASH_END_ADDRESS,
                                    portMPU_REGION_ENABLE |
                                    portMPU_REGION_PRIVILEGED_READ_ONLY |
                                    portMPU_REGION_PRIVILEGED_EXECUTABLE,
                                    ( uint8_t ) ( ucCurrentCoreMPUBaseRegion + portPRIVILEGED_FLASH_REGION_OFFSET ) );

        /*
         * Region name: "FreeRTOS unprivileged flash".
         * Unprivileged flash region for application code.
         * Both User and Supervisor modes can read and execute this region.
         */
        prvConfigureFixedMPURegion( portUNPRIVILEGED_FLASH_START_ADDRESS,
                                    portUNPRIVILEGED_FLASH_END_ADDRESS,
                                    portMPU_REGION_ENABLE |
                                    portMPU_REGION_READ_ONLY |
                                    portMPU_REGION_EXECUTABLE,
                                    ( uint8_t ) ( ucCurrentCoreMPUBaseRegion + portUNPRIVILEGED_FLASH_REGION_OFFSET ) );

        /*
         * Region name: "FreeRTOS privileged RAM".
         * Privileged RAM region for FreeRTOS kernel data.
         * Only Supervisor mode can read and write this region.
         */
        prvConfigureFixedMPURegion( portPRIVILEGED_RAM_START_ADDRESS,
                                    portPRIVILEGED_RAM_END_ADDRESS,
                                    portMPU_REGION_ENABLE |
                                    portMPU_REGION_PRIVILEGED_READ_WRITE,
                                    ( uint8_t ) ( ucCurrentCoreMPUBaseRegion + portPRIVILEGED_RAM_REGION_OFFSET ) );

        /* Enable the MPU only after all fixed regions are programmed. */
        portMPU_SET_MPM( ulSvAccess | portMPU_MPM_MPE );

        /* Make the new protection settings take effect for instruction fetch and operand accesses. */
        portSYNCI();
        xPortMPUInitialized[ uxCoreID ] = pdTRUE;
    }

/* Configures the fixed FreeRTOS MPU regions and enables the MPU before the first task runs. */
    void vPortSetupMPU( void )
    {
        /* Reserve and configure the MPU regions owned by FreeRTOS, then enable the MPU. */
        prvClaimPortMPURegions();
    }

/* Checks whether the current code is running in Supervisor mode. */
    BaseType_t xIsPrivileged( void )
    {
        /* PSW.UM is cleared in Supervisor mode and set in User mode. */
        return ( BaseType_t ) ( ( portCURRENT_PSW_VALUE & portPSW_UM_MASK ) == 0UL );
    }

/* Returns the current task to User mode after a privileged operation. */
    void vResetPrivilege( void )
    {
        __asm__ volatile ( "syscall " portSYSCALL_STRINGIFY( portSYSCALL_RESET_PRIVILEGE ) );
    }

/* Loads the current task's MPU settings into the MPU registers. */
    void vPortApplyTaskMPUSettings( void )
    {
        /* Get the MPU settings stored in the current task's TCB. */
        const xMPU_SETTINGS * const pxMPUSettings = xTaskGetMPUSettings( NULL );

        /* Ensure that valid MPU settings are available for the current task. */
        configASSERT( pxMPUSettings != NULL );

        /* Ensure that the hardware MPU is enabled before updating its regions. */
        configASSERT( portMPU_IS_ENABLED() );

        uint8_t volatile ucCurrentCoreMPUBaseRegion = prvGetCurrentCoreMPUBaseRegion();

        /* Preserve the current MPM settings, including Supervisor-mode access, across the disable/enable below. */
        uint32_t const ulMPM = portMPU_GET_MPM();

        /* Disable the MPU while its regions are reprogrammed for the next task. */
        portMPU_SET_MPM( ulMPM & ~portMPU_MPM_MPE );

        /* Apply the stack and configurable MPU regions of the current task to the local MPU of this core. */
        for( uint32_t ulRegion = 0UL; ulRegion < portTOTAL_NUM_REGIONS; ulRegion++ )
        {
            prvMPUSetRegion( ( uint32_t ) ucCurrentCoreMPUBaseRegion + portTASK_STACK_REGION_OFFSET + ulRegion,
                             pxMPUSettings->xRegionsSettings[ ulRegion ].ulMPLA,
                             pxMPUSettings->xRegionsSettings[ ulRegion ].ulMPUA,
                             pxMPUSettings->xRegionsSettings[ ulRegion ].ulMPAT );
        }

        /* Re-enable the MPU now that all of the task's regions are programmed. */
        portMPU_SET_MPM( ulMPM );

        /* Ensure that all MPU region updates take effect before continuing. */
        portSYNCI();
    }

/* Builds and stores the stack and user-defined MPU regions for one task. */
    void vPortStoreTaskMPUSettings( xMPU_SETTINGS * pxMPUSettings,
                                    const struct xMEMORY_REGION * const pxRegions,
                                    StackType_t * pxBottomOfStack,
                                    configSTACK_DEPTH_TYPE uxStackDepth )
    {
        /* Ensure that valid task MPU settings are provided. */
        configASSERT( pxMPUSettings != NULL );

        /*
         * Update the task stack region when a new stack size is provided.
         * A zero stack depth keeps the existing stack region unchanged.
         */
        if( uxStackDepth > 0U )
        {
            uint32_t ulLower;
            uint32_t ulUpper;

            /* Ensure that a valid stack address is provided. */
            configASSERT( pxBottomOfStack != NULL );

            /* Ensure that converting the stack depth to bytes does not overflow. */
            configASSERT( ( uint32_t ) uxStackDepth <= ( portUINT32_MAX / ( uint32_t ) sizeof( StackType_t ) ) );

            /* Convert the stack depth from StackType_t entries to bytes. */
            uint32_t const ulStackSize = ( uint32_t ) uxStackDepth * ( uint32_t ) sizeof( StackType_t );

            /* Build the inclusive MPU boundaries for the task stack. */
            BaseType_t const xStackRangeValid =
                prvBuildMPURange( ( uint32_t ) pxBottomOfStack, ulStackSize, &ulLower, &ulUpper );
            configASSERT( pdTRUE == xStackRangeValid );

            /* Store the inclusive lower address of the task stack region. */
            pxMPUSettings->xRegionsSettings[ portTASK_STACK_SETTINGS_INDEX ].ulMPLA = ulLower;

            /* Store the inclusive upper address of the task stack region. */
            pxMPUSettings->xRegionsSettings[ portTASK_STACK_SETTINGS_INDEX ].ulMPUA = ulUpper;

            /*
             * Enable read and write access to the task stack.
             * Execute access is not enabled.
             */
            pxMPUSettings->xRegionsSettings[ portTASK_STACK_SETTINGS_INDEX ].ulMPAT = portMPU_REGION_ENABLE |
                                                                                      portMPU_REGION_READ_WRITE;
        }

        /* Configure each user-defined MPU region assigned to the task. */
        for( uint32_t ulSlot = 0UL; ulSlot < portNUM_CONFIGURABLE_REGIONS; ulSlot++ )
        {
            /*
             * The Stack uses settings index 0,
             * so user-defined regions start at portFIRST_CONFIGURABLE_SETTINGS_INDEX.
             */
            MPURegionSettings_t * const pxTarget =
                &pxMPUSettings->xRegionsSettings[ portFIRST_CONFIGURABLE_SETTINGS_INDEX + ulSlot ];

            /* Configure the region only when a valid region list and a non-zero region length are provided. */
            if( ( pxRegions != NULL ) && ( pxRegions[ ulSlot ].ulLengthInBytes > 0UL ) )
            {
                uint32_t ulLower;
                uint32_t ulUpper;

                /* Build the inclusive MPU boundaries for this user region. */
                BaseType_t const xRegionRangeValid =
                    prvBuildMPURange( ( uint32_t ) pxRegions[ ulSlot ].pvBaseAddress,
                                      pxRegions[ ulSlot ].ulLengthInBytes,
                                      &ulLower,
                                      &ulUpper );
                configASSERT( pdTRUE == xRegionRangeValid );

                /* Ensure that the user region does not overlap privileged kernel code. */
                configASSERT( ( ulUpper < ( uint32_t ) portPRIVILEGED_FLASH_START_ADDRESS ) ||
                              ( ulLower > ( uint32_t ) portPRIVILEGED_FLASH_END_ADDRESS ) );

                /* Ensure that the user region does not overlap privileged kernel data. */
                configASSERT( ( ulUpper < ( uint32_t ) portPRIVILEGED_RAM_START_ADDRESS ) ||
                              ( ulLower > ( uint32_t ) portPRIVILEGED_RAM_END_ADDRESS ) );

                /* Store the inclusive lower address of the user region. */
                pxTarget->ulMPLA = ulLower;

                /* Store the inclusive upper address of the user region. */
                pxTarget->ulMPUA = ulUpper;

                /*
                 * Translate the standard FreeRTOS region flags to RH850 MPAT bits.
                 * The FreeRTOS flag values are not the hardware MPAT bit encoding.
                 */
                pxTarget->ulMPAT = portMPU_REGION_ENABLE |
                                   prvBuildTaskRegionAttributes( pxRegions[ ulSlot ].ulParameters );
            }
            else
            {
                /* Clear the settings of an unused task MPU region. */
                prvDisableTaskRegion( pxTarget );
            }
        }
    }

    #if ( configUSE_MPU_WRAPPERS_V1 == 0 )

        #include "mpu_syscall_numbers.h"

/* Validates a Wrapper V2 system call and saves the caller context. */
        void * pvPortSystemCallEnter( uint32_t ulSyscallNumber,
                                      uint32_t ulCallerLP,
                                      uint32_t ulCallerSP,
                                      uint32_t ulCallerEIPC ) /* PRIVILEGED_FUNCTION */
        {
            /* Table containing the privileged implementation address for each supported FreeRTOS system call. */
            extern UBaseType_t uxSystemCallImplementations[ NUM_SYSTEM_CALLS ];

            /* Get the MPU settings stored in the current task's TCB. */
            xMPU_SETTINGS * const pxMPUSettings = xTaskGetMPUSettings( NULL );

            /*
             * Reject the system call if:
             * - The SYSCALL instruction is outside the MPU wrapper code region:
             *      The application must not raise SYSCALL directly.
             * - The current task MPU settings are unavailable.
             * - The system-call number is outside the supported range.
             * - The requested system call has no registered implementation.
             * - Another system call is already active for this task.
             * - The task system-call stack has not been initialized.
             */
            if( ( ulCallerEIPC < portSYSCALLS_FLASH_START_ADDRESS ) ||
                ( ulCallerEIPC > portSYSCALLS_FLASH_END_ADDRESS ) ||
                ( pxMPUSettings == NULL ) ||
                ( ulSyscallNumber >= ( uint32_t ) NUM_SYSTEM_CALLS ) ||
                ( uxSystemCallImplementations[ ulSyscallNumber ] == ( UBaseType_t ) 0 ) ||
                ( pxMPUSettings->xSystemCallStackInfo.pulTaskStack != NULL ) ||
                ( pxMPUSettings->xSystemCallStackInfo.pulSystemCallStack == NULL ) )
            {
                /* Return NULL to indicate that the system call was rejected. */
                return NULL;
            }

            /* Save the caller return address so execution can resume after the privileged system call completes. */
            pxMPUSettings->xSystemCallStackInfo.ulLinkRegisterAtSystemCallEntry = ulCallerLP;

            /*
             * Save the task stack pointer before switching to the system-call stack.
             * A non-NULL value also marks the call as active.
             */
            pxMPUSettings->xSystemCallStackInfo.pulTaskStack = ( uint32_t * ) ulCallerSP;

            /* Return the privileged implementation address for this system call. */
            return ( void * ) uxSystemCallImplementations[ ulSyscallNumber ];
        }

/* Returns the system-call stack pointer of the current task. */
        uint32_t * pulPortSystemCallGetStackTop( void ) /* PRIVILEGED_FUNCTION */
        {
            /* Get the MPU settings stored in the current task's TCB. */
            xMPU_SETTINGS * const pxMPUSettings = xTaskGetMPUSettings( NULL );

            /* Ensure that valid MPU settings are available for the current task. */
            configASSERT( pxMPUSettings != NULL );

            /* Ensure that the system-call stack has been initialized. */
            configASSERT( pxMPUSettings->xSystemCallStackInfo.pulSystemCallStack != NULL );

            /* Return the stack used while running a privileged system call. */
            return pxMPUSettings->xSystemCallStackInfo.pulSystemCallStack;
        }

/* Validates the end of a Wrapper V2 system call and returns the saved return address of the caller. */
        uint32_t ulPortSystemCallGetCallerLP( uint32_t ulCallerEIPC ) /* PRIVILEGED_FUNCTION */
        {
            /* Get the MPU settings stored in the current task's TCB. */
            xMPU_SETTINGS * const pxMPUSettings = xTaskGetMPUSettings( NULL );

            /* Return 0 to indicate that the request was rejected. */
            uint32_t ulCallerLP = 0UL;

            /* Ensure that valid MPU settings are available for the current task. */
            configASSERT( pxMPUSettings != NULL );

            /*
             * Accept the request only if:
             * - The SYSCALL instruction is in the privileged kernel code region:
             *      Only vRequestSystemCallExit raises the request.
             * - A system call is active for this task.
             */
            if( ( ulCallerEIPC >= portPRIVILEGED_FLASH_START_ADDRESS ) &&
                ( ulCallerEIPC <= portPRIVILEGED_FLASH_END_ADDRESS ) &&
                ( pxMPUSettings->xSystemCallStackInfo.pulTaskStack != NULL ) )
            {
                /* Return the address used to resume the original caller. */
                ulCallerLP = pxMPUSettings->xSystemCallStackInfo.ulLinkRegisterAtSystemCallEntry;
            }

            return ulCallerLP;
        }

/* Returns the saved task stack pointer and clears the active system-call state. */
        uint32_t * pulPortSystemCallGetCallerSPAndClear( void ) /* PRIVILEGED_FUNCTION */
        {
            /* Get the MPU settings stored in the current task's TCB. */
            xMPU_SETTINGS * const pxMPUSettings = xTaskGetMPUSettings( NULL );

            uint32_t * pulCallerSP;

            /* Ensure that valid MPU settings are available for the current task. */
            configASSERT( pxMPUSettings != NULL );

            /* Get the task stack pointer saved when the system call started. */
            pulCallerSP = pxMPUSettings->xSystemCallStackInfo.pulTaskStack;

            /* Ensure that a system call is currently active. */
            configASSERT( pulCallerSP != NULL );

            /* Clear the saved task stack pointer to mark the system call as inactive. */
            pxMPUSettings->xSystemCallStackInfo.pulTaskStack = NULL;

            /* Return the stack pointer used to resume the original task. */
            return pulCallerSP;
        }

/* Converts the enabled User-mode permissions in MPAT to FreeRTOS access flags. */
        static uint32_t prvGetRegionAccessPermissions( uint32_t ulMPAT )
        {
            /* Start with no access permissions. */
            uint32_t ulPermissions = 0UL;

            /* A disabled MPU region does not grant any access permission. */
            if( ( ulMPAT & portMPU_REGION_ENABLE ) == 0UL )
            {
                return 0UL;
            }

            /* Grant FreeRTOS read access when User-mode read access is enabled. */
            if( ( ulMPAT & portMPU_MPAT_UR ) != 0UL )
            {
                ulPermissions |= tskMPU_READ_PERMISSION;
            }

            /* Grant FreeRTOS write access when User-mode write access is enabled. */
            if( ( ulMPAT & portMPU_MPAT_UW ) != 0UL )
            {
                ulPermissions |= tskMPU_WRITE_PERMISSION;
            }

            /* Return the FreeRTOS permissions provided by this MPU region. */
            return ulPermissions;
        }

/*
 * Get the privilege level assigned to the current task.
 * Read the privilege flag from the task's MPU settings.
 * Treat the task as privileged when the MPU settings are not available.
 */
        BaseType_t xPortIsTaskPrivileged( void )
        {
            /* Get the MPU settings stored in the current task's TCB. */
            const xMPU_SETTINGS * const pxMPUSettings = xTaskGetMPUSettings( NULL );

            /* Return privileged when the current task has no MPU settings. */
            if( pxMPUSettings == NULL )
            {
                return pdTRUE;
            }

            /* Return pdTRUE when the task privilege flag is set. */
            return ( ( pxMPUSettings->ulTaskFlags & portTASK_IS_PRIVILEGED_FLAG ) != 0UL ) ? pdTRUE : pdFALSE;
        }

/* Checks whether the current task can access the entire buffer. */
        BaseType_t xPortIsAuthorizedToAccessBuffer( const void * pvBuffer,
                                                    size_t xBufferLength,
                                                    uint32_t ulAccessRequested )
        {
            /* Length of the buffer as a 32-bit value (size_t of portable.h is 32 bits wide on RH850). */
            uint32_t const ulBufferLength = ( uint32_t ) xBufferLength;

            /* Allow access before the scheduler starts or for a privileged task. */
            if( ( xSchedulerRunning == pdFALSE ) || ( portIS_TASK_PRIVILEGED() == pdTRUE ) )
            {
                return pdTRUE;
            }

            /* A zero-length buffer does not access any memory. */
            if( ulBufferLength == 0UL )
            {
                return pdTRUE;
            }

            /* Reject a NULL buffer or a range that exceeds the 32-bit address space. */
            if( ( pvBuffer == NULL ) ||
                portADD_UINT32_WILL_OVERFLOW( ( uint32_t ) pvBuffer, ulBufferLength - 1UL ) )
            {
                return pdFALSE;
            }

            /* Calculate the inclusive start and end addresses of the buffer. */
            uint32_t const ulStart = ( uint32_t ) pvBuffer;
            uint32_t const ulEnd = ulStart + ulBufferLength - 1UL;

            /* Get the MPU settings stored in the current task's TCB. */
            const xMPU_SETTINGS * const pxSettings = xTaskGetMPUSettings( NULL );

            /* Deny access if the current task has no valid MPU settings. */
            if( pxSettings == NULL )
            {
                return pdFALSE;
            }

            /*
             * Check whether one enabled task MPU region contains the entire buffer and
             * provides all requested access permissions.
             */
            for( uint32_t ulRegion = 0UL; ulRegion < portTOTAL_NUM_REGIONS; ulRegion++ )
            {
                /* Get the current task MPU region settings. */
                const MPURegionSettings_t * const pxRegion = &pxSettings->xRegionsSettings[ ulRegion ];

                /* Convert the region MPAT bits to FreeRTOS access flags. */
                uint32_t const ulPermissions = prvGetRegionAccessPermissions( pxRegion->ulMPAT );

                /*
                 * Grant access only when the entire buffer is inside one MPU region and
                 * all requested permissions are allowed.
                 */
                if( portIS_ADDRESS_WITHIN_RANGE( ulStart, pxRegion->ulMPLA, pxRegion->ulMPUA ) &&
                    portIS_ADDRESS_WITHIN_RANGE( ulEnd, pxRegion->ulMPLA, pxRegion->ulMPUA ) &&
                    portIS_AUTHORIZED( ulAccessRequested, ulPermissions ) )
                {
                    return pdTRUE;
                }
            }

            /* Deny access when no task MPU region satisfies the request. */
            return pdFALSE;
        }

        #if ( configENABLE_ACCESS_CONTROL_LIST == 1 )

/* Checks whether the current task ACL allows access to a kernel object. */
            BaseType_t xPortIsAuthorizedToAccessKernelObject( int32_t lObjectIndex )
            {
                /* Allow access before the scheduler starts or for a privileged task. */
                if( ( xSchedulerRunning == pdFALSE ) || ( portIS_TASK_PRIVILEGED() == pdTRUE ) )
                {
                    return pdTRUE;
                }

                /* Reject an invalid or out-of-range kernel object index. */
                if( ( lObjectIndex < 0 ) ||
                    ( ( uint32_t ) lObjectIndex >= ( uint32_t ) configPROTECTED_KERNEL_OBJECT_POOL_SIZE ) )
                {
                    return pdFALSE;
                }

                /* Get the MPU settings stored in the current task's TCB. */
                const xMPU_SETTINGS * const pxSettings = xTaskGetMPUSettings( NULL );

                /* Deny access if the current task has no valid MPU settings. */
                if( pxSettings == NULL )
                {
                    return pdFALSE;
                }

                /* Find the ACL word and bit assigned to the requested kernel object. */
                uint32_t const ulWord = ( uint32_t ) lObjectIndex / portACL_ENTRY_SIZE_BITS;
                uint32_t const ulBit = ( uint32_t ) lObjectIndex % portACL_ENTRY_SIZE_BITS;

                /* Allow access when the object's bit is set in the current task ACL. */
                return ( BaseType_t ) ( ( pxSettings->ulAccessControlList[ ulWord ] & ( 1UL << ulBit ) ) != 0UL );
            }

        #else /* if ( configENABLE_ACCESS_CONTROL_LIST == 1 ) */

/* Allows access to all kernel objects when ACL support is disabled. */
            BaseType_t xPortIsAuthorizedToAccessKernelObject( int32_t lObjectIndex )
            {
                /* The object index is not used when ACL checking is disabled. */
                ( void ) lObjectIndex;

                return pdTRUE;
            }

        #endif /* configENABLE_ACCESS_CONTROL_LIST == 1 */

    #endif /* configUSE_MPU_WRAPPERS_V1 == 0 */
#endif /* configENABLE_MPU == 1 */

/*-----------------------------------------------------------*/

#if ( configNUMBER_OF_CORES > 1 )

    #if ( configNUMBER_OF_CORES > portMAX_CORE_COUNT )
        #error "The port supports PE0 to PE6 only: configNUMBER_OF_CORES must not exceed 7."
    #endif

/* Check that the PE takes part in SMP scheduling (bit n of configCORE_ID_MASK = PEn). */
    #define portCORE_IS_IN_SMP( xCore )    ( ( ( ( configCORE_ID_MASK ) >> ( uint32_t ) ( xCore ) ) & 1UL ) != 0UL )

    void vPortEIC1( void )
    {
        BaseType_t xCurrentCore = xPortGetCoreID();

        /* Configure IPIR for the current core when it takes part in SMP scheduling. */
        if( portCORE_IS_IN_SMP( xCurrentCore ) )
        {
            /* Clear any pending IPIR flags. */
            portIPI1FCLRS_REGISTER = ( uint8_t ) portIPI1FCLRS_CLEAR;

            /* Enable the IPIR interrupts from all the other cores that take part in SMP scheduling. */
            portIPI1ENS_REGISTER = ( uint8_t ) ( configCORE_ID_MASK & ~( 1UL << ( uint32_t ) xCurrentCore ) );
        }
    }

    void vPortSetupEIC1( void )
    {
        BaseType_t xCurrentCore = xPortGetCoreID();

        /* Configure EIC1 for the current core when it takes part in SMP scheduling. */
        if( portCORE_IS_IN_SMP( xCurrentCore ) )
        {
            /* Get the address of EIC1 of the current PEn. */
            volatile uint16_t * pusEIC1Register;
            pusEIC1Register = ( volatile uint16_t * ) portPEn_EIC1_ADDR( xCurrentCore );

            /* Set the direct vector method, enable the interrupt and set the highest priority. */
            *pusEIC1Register = portPEn_EIC1_INITIAL_VALUE;

            /* Dummy read and sync. */
            portIOREG_DUMMY_READ_SYNCP( pusEIC1Register );
        }
    }

    void vPortIPIRClearRequest( void )
    {
        uint8_t ucIPI1FLGValue = portIPI1FLGS_REGISTER;

        /* Clear IPI requests from requested PEn. */
        portIPI1FCLRS_REGISTER = ucIPI1FLGValue;
    }

    void vPortYieldCore( BaseType_t xCoreID )
    {
        /* Check if we need to yield on a different core */
        if( xCoreID != xPortGetCoreID() )
        {
            /*
             * Inter-processor interrupt generates an interrupt request by
             * writing the corresponding to applicable bits of PEn.
             *
             * The interrupt should be enabled by application in corresponding cores
             * including PSW.ID (EI instruction) and interrupt control setting
             * for ICIPIRn channel (interrupt mask, vector method).
             */
            portIPI1REQS_REGISTER = ( uint8_t ) ( 1UL << ( uint32_t ) xCoreID );
            portSYNCP();
        }
        else
        {
            /* Yielding current core. */
            vPortYield();
        }
    }

/*-----------------------------------------------------------*/

/*
 * Request a task switch on the current PE:
 *   _vIrq_Handler switches the task at the end of the interrupt.
 */
    void vPortIPIHandler( void )
    {
        /* Update xPortScheduleStatus of the PE and clear the IPIR request in a critical section. */
        #if ( configNUMBER_OF_CORES > 1 )
            UBaseType_t uxSavedInterruptStatus;
            uxSavedInterruptStatus = portENTER_CRITICAL_FROM_ISR();
        #endif
        {
            BaseType_t xCurrentCore = xPortGetCoreID();

            /* The first request starts the first task without vTaskSwitchContext(). */
            if( portSCHEDULER_STARTFIRSTTASK != xPortScheduleStatus[ xCurrentCore ] )
            {
                xPortScheduleStatus[ xCurrentCore ] = portSCHEDULER_TASKSWITCH;
            }

            vPortIPIRClearRequest();
        }
        #if ( configNUMBER_OF_CORES > 1 )
            portEXIT_CRITICAL_FROM_ISR( uxSavedInterruptStatus );
        #endif
    }

/*-----------------------------------------------------------*/

#endif /* (configNUMBER_OF_CORES > 1) */

void vPortTickISR( void )
{
    /*
     * Call xTaskIncrementTick() in a critical section in SMP:
     *   xTaskResumeAll() on any PE can also call xTaskIncrementTick().
     */
    #if ( configNUMBER_OF_CORES > 1 )
        UBaseType_t uxSavedInterruptStatus;

        uxSavedInterruptStatus = portENTER_CRITICAL_FROM_ISR();
    #endif
    {
        /* Increment the RTOS tick. */
        if( xTaskIncrementTick() != pdFALSE )
        {
            /* Pend a context switch. */
            xPortScheduleStatus[ xPortGetCoreID() ] = portSCHEDULER_TASKSWITCH;
        }
    }
    #if ( configNUMBER_OF_CORES > 1 )
        portEXIT_CRITICAL_FROM_ISR( uxSavedInterruptStatus );
    #endif
}

/*-----------------------------------------------------------*/

static void prvSetupTimerInterrupt( void )
{
    volatile uint16_t * pusOSTMIntReg;

    /* Interrupt configuration for OSTM Timer. */
    pusOSTMIntReg = ( volatile uint16_t * ) portOSTM_EIC_ADDR;
    *pusOSTMIntReg = ( portINT_TABLE_VECTOR | configTIMER_INT_PRIORITY );

    /* Dummy read and sync. */
    portIOREG_DUMMY_READ_SYNCP( pusOSTMIntReg );

    /* Set OSTM0 control setting. */
    *( ( volatile uint32_t * ) portOSTMCTL_ADDR ) =
        ( portOSTM_INTERRUPT_ENABLE | portOSTM_MODE_INTERVAL_TIMER | portOSTM_START_INTERRUPT_DISABLE );
    *( ( volatile uint32_t * ) portOSTMCMP_ADDR ) = ( configTIMER_CLOCK_HZ / configTICK_RATE_HZ ) - 1UL;

    /* Enable OSTM0 operation. */
    *( ( volatile uint32_t * ) portOSTMTS_ADDR ) = portOSTM_COUNTER_START;
}

/*-----------------------------------------------------------*/

#if ( configNUMBER_OF_CORES > 1 )

/*
 * Word used by the SMP spinlock.
 * configSPINLOCK_ADDRESS must be the address of a 32-bit variable in Cluster RAM,
 * because all the cores share this word and access it exclusively with SET1 and CLR1.
 */
    #ifndef configSPINLOCK_ADDRESS
        #error "Define configSPINLOCK_ADDRESS in FreeRTOSConfig.h as the address of a 32-bit variable in Cluster RAM."
    #endif

    #define portSPINLOCK_WORD    ( ( volatile uint32_t * ) ( configSPINLOCK_ADDRESS ) )

/*
 * Lock bit xBitPosition of the word at pulLockWord:
 *   The atomic SET1 instruction sets the bit and returns the previous value of the bit in the Z flag.
 *   Z = 1 (the bit was 0): The PE holds the lock now.
 *   Z = 0 (the bit was 1): Wait with SNOOZE, then try again.
 *   The atomic CLR1 instruction clears the bit and frees the lock.
 */
    #if defined( __CCRH__ )
        #pragma inline_asm prvExclusiveLock
        static void prvExclusiveLock( BaseType_t xBitPosition,
                                      volatile uint32_t * pulLockWord )
        {
/* *INDENT-OFF* */
    /* r6 is xBitPosition, r7 is pulLockWord. */
Lock:   set1 r6, [r7]
    bz Lock_success
    snooze
    br Lock
Lock_success:
/* *INDENT-ON* */
        }

/*-----------------------------------------------------------*/

        #pragma inline_asm prvExclusiveRelease
        static void prvExclusiveRelease( BaseType_t xBitPosition,
                                         volatile uint32_t * pulLockWord )
        {
/* *INDENT-OFF* */
    /* r6 is xBitPosition, r7 is pulLockWord. */
    clr1 r6, [r7]
/* *INDENT-ON* */
        }

    #elif defined( __ghs__ ) || defined( __ICCRH850__ )
        portSTATIC_FORCEINLINE void prvExclusiveLock( BaseType_t xBitPosition,
                                                      volatile uint32_t * pulLockWord )
        {
            __asm volatile (
                "_L_ExclusiveLock_Lock_Loop:                                \n"

                /* Try to set the bit; Z = original bit value. */
                "    set1       %0, [%1]                                    \n"

                /* Z = 1 => bit was 0 => Lock acquired. */
                "    bz         _L_ExclusiveLock_Lock_Success               \n"
                "                                                           \n"
                "_L_ExclusiveLock_Lock_Wait:                                \n"
                "    snooze                                                 \n"
                "    br         _L_ExclusiveLock_Lock_Loop                  \n"
                "                                                           \n"
                "_L_ExclusiveLock_Lock_Success:                             \n"
                :
                : "r" ( xBitPosition ), "r" ( pulLockWord )

                /* "cc": SET1 modifies the CPU status flags; prevents reuse of stale flags. */
                : "cc", "memory"
                );
        }

/*-----------------------------------------------------------*/

        portSTATIC_FORCEINLINE void prvExclusiveRelease( BaseType_t xBitPosition,
                                                         volatile uint32_t * pulLockWord )
        {
            __asm volatile (

                /* Release the lock. */
                "    clr1       %0, [%1]                                    \n"
                :
                : "r" ( xBitPosition ), "r" ( pulLockWord )

                /* "cc": CLR1 modifies the CPU status flags; prevents reuse of stale flags. */
                : "cc", "memory"
                );
        }

    #endif /* if defined( __CCRH__ ) */

/*-----------------------------------------------------------*/

/*
 * uxLockNesting of the PE counts the nested calls of each lock:
 *   Bit 0 of the spinlock word is the task lock, and bit 1 is the ISR lock.
 *   The first acquisition sets the lock bit (prvExclusiveLock()).
 *   The last release clears the lock bit (prvExclusiveRelease()).
 *   The interrupts stay disabled during the update of uxLockNesting.
 */
    void vPortRecursiveLockAcquire( BaseType_t xCoreID,
                                    BaseType_t xFromIsr )
    {
        UBaseType_t uxSavedInterruptStatus;
        BaseType_t xBitPosition = ( BaseType_t ) ( xFromIsr == pdTRUE );

        uxSavedInterruptStatus = portSET_INTERRUPT_MASK_FROM_ISR();

        if( uxLockNesting[ xCoreID ][ xBitPosition ] == 0U )
        {
            prvExclusiveLock( xBitPosition, portSPINLOCK_WORD );
        }

        uxLockNesting[ xCoreID ][ xBitPosition ]++;
        portCLEAR_INTERRUPT_MASK_FROM_ISR( uxSavedInterruptStatus );
    }

    void vPortRecursiveLockRelease( BaseType_t xCoreID,
                                    BaseType_t xFromIsr )
    {
        UBaseType_t uxSavedInterruptStatus;
        BaseType_t xBitPosition = ( BaseType_t ) ( xFromIsr == pdTRUE );

        uxSavedInterruptStatus = portSET_INTERRUPT_MASK_FROM_ISR();

        /* Sync memory. */
        portSYNCM();

        /*
         * Error check whether vPortRecursiveLockRelease() is not called
         * in pair with vPortRecursiveLockAcquire().
         */
        configASSERT( uxLockNesting[ xCoreID ][ xBitPosition ] > 0U );
        uxLockNesting[ xCoreID ][ xBitPosition ]--;

        if( uxLockNesting[ xCoreID ][ xBitPosition ] == 0U )
        {
            prvExclusiveRelease( xBitPosition, portSPINLOCK_WORD );
        }

        portCLEAR_INTERRUPT_MASK_FROM_ISR( uxSavedInterruptStatus );
    }

/*-----------------------------------------------------------*/

#endif /* (configNUMBER_OF_CORES > 1) */
