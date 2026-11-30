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

#ifndef PORTMACRO_H
#define PORTMACRO_H

/* *INDENT-OFF* */
#ifdef __cplusplus
    extern "C" {
#endif
/* *INDENT-ON* */

/*-----------------------------------------------------------
 * Port specific definitions.
 *
 * The settings in this file configure FreeRTOS correctly
 * for the given hardware and compiler.
 *
 * These settings should not be altered.
 *-----------------------------------------------------------*/

/*
 * Type definitions.
 * These are a bit legacy and not really used now,
 * other than portSTACK_TYPE and portBASE_TYPE.
 */
#define portCHAR              char
#define portFLOAT             float
#define portDOUBLE            double
#define portLONG              long
#define portSHORT             short
#define portSTACK_TYPE        uint32_t
#define portBASE_TYPE         long
#define portREGISTER_SEL_0    ( 0 )

typedef portSTACK_TYPE   StackType_t;
typedef long             BaseType_t;
typedef unsigned long    UBaseType_t;

/* Defines the maximum time when using a wait command in a task. */
#if ( configTICK_TYPE_WIDTH_IN_BITS == TICK_TYPE_WIDTH_16_BITS )
    typedef uint16_t     TickType_t;
    #define portMAX_DELAY              ( TickType_t ) 0xFFFF
#elif ( configTICK_TYPE_WIDTH_IN_BITS == TICK_TYPE_WIDTH_32_BITS )
    typedef uint32_t     TickType_t;
    #define portMAX_DELAY              ( TickType_t ) 0xFFFFFFFFUL

/*
 * 32-bit tick type on a 32-bit architecture,
 * so reads of the tick count do not need to be guarded with a critical section.
 */
    #define portTICK_TYPE_IS_ATOMIC    1
#else
    #error configTICK_TYPE_WIDTH_IN_BITS set to unsupported tick type width.
#endif

/*-----------------------------------------------------------*/

/* Architecture specifics. */
#if defined( __CCRH__ )
    #define portLDSR( reg, sel, val )    __ldsr_rh( ( long ) ( reg ), ( long ) ( sel ), ( unsigned long ) ( val ) )
    #define portSTSR( reg, sel )         ( ( uint32_t ) __stsr_rh( ( long ) ( reg ), ( long ) ( sel ) ) )
    #define portSYNCM()                  __syncm()
    #define portSYNCI()                  __synci()
    #define portSYNCP()                  __syncp()
    #define portEI()                     __EI()
    #define portDI()                     __DI()
    #define portSTATIC_FORCEINLINE    static
#elif defined( __ghs__ )
    #include <v800_ghs.h>
    #define portLDSR( reg, sel, val )    __LDSR( ( int ) ( reg ), ( int ) ( sel ), ( unsigned int ) ( val ) )
    #define portSTSR( reg, sel )         ( ( uint32_t ) __STSR( ( int ) ( reg ), ( int ) ( sel ) ) )
    #define portSYNCM()                  __asm( "syncm" )
    #define portSYNCI()                  __SYNCI()
    #define portSYNCP()                  __SYNCP()
    #define portEI()                     __EI()
    #define portDI()                     __DI()
    #define portSTATIC_FORCEINLINE    __attribute__( ( always_inline ) ) static inline
#elif defined( __ICCRH850__ )
    #include <intrinsics.h>
    #define portLDSR( reg, sel, val )    __LDSR( ( int ) ( reg ), ( int ) ( sel ), ( long ) ( val ) )
    #define portSTSR( reg, sel )         ( ( uint32_t ) __STSR( ( int ) ( reg ), ( int ) ( sel ) ) )
    #define portSYNCM()                  __SYNCM()
    #define portSYNCI()                  __SYNCI()
    #define portSYNCP()                  __SYNCP()
    #define portEI()                     __enable_interrupt()
    #define portDI()                     __disable_interrupt()
    #define portSTATIC_FORCEINLINE    __attribute__( ( always_inline ) ) static inline
#endif /* if defined( __CCRH__ ) */

/* Specify 16 interrupt priority levels. */
#define portINT_PRIORITY_HIGHEST    ( 0x0000U )     /* Level 0 (highest) */
#define portINT_PRIORITY_LEVEL1     ( 0x0001U )     /* Level 1 */
#define portINT_PRIORITY_LEVEL2     ( 0x0002U )     /* Level 2 */
#define portINT_PRIORITY_LEVEL3     ( 0x0003U )     /* Level 3 */
#define portINT_PRIORITY_LEVEL4     ( 0x0004U )     /* Level 4 */
#define portINT_PRIORITY_LEVEL5     ( 0x0005U )     /* Level 5 */
#define portINT_PRIORITY_LEVEL6     ( 0x0006U )     /* Level 6 */
#define portINT_PRIORITY_LEVEL7     ( 0x0007U )     /* Level 7 */
#define portINT_PRIORITY_LEVEL8     ( 0x0008U )     /* Level 8 */
#define portINT_PRIORITY_LEVEL9     ( 0x0009U )     /* Level 9 */
#define portINT_PRIORITY_LEVEL10    ( 0x000AU )     /* Level 10 */
#define portINT_PRIORITY_LEVEL11    ( 0x000BU )     /* Level 11 */
#define portINT_PRIORITY_LEVEL12    ( 0x000CU )     /* Level 12 */
#define portINT_PRIORITY_LEVEL13    ( 0x000DU )     /* Level 13 */
#define portINT_PRIORITY_LEVEL14    ( 0x000EU )     /* Level 14 */
#define portINT_PRIORITY_LOWEST     ( 0x000FU )     /* Level 15 (lowest) */

/* Determine the descending of the stack from high address to low address. */
#define portSTACK_GROWTH            ( -1 )

/* Determine the time (in milliseconds) corresponding to each tick. */
#define portTICK_PERIOD_MS          ( ( TickType_t ) 1000 / configTICK_RATE_HZ )

/*
 * It is a multiple of 4 (the two lower-order bits of the address = 0),
 * otherwise a misaligned access causes an MAE (Misaligned Exception).
 */
#define portBYTE_ALIGNMENT          ( 4 )

/* Interrupt control macros. */
#define portENABLE_INTERRUPTS()     portEI()     /* Macro to enable all maskable interrupts. */
#define portDISABLE_INTERRUPTS()    portDI()     /* Macro to disable all maskable interrupts. */

/* SMP build which means configNUMBER_OF_CORES is relevant. */
#define portSUPPORT_SMP              1

#ifndef configNUMBER_OF_CORES
    #define configNUMBER_OF_CORES    1
#endif

/*-----------------------------------------------------------
 * Memory Protection Unit (MPU) support.
 *-----------------------------------------------------------*/

#if ( ( configENABLE_MPU != 0 ) && ( configENABLE_MPU != 1 ) )
    #error configENABLE_MPU must be defined as 0 or 1.
#endif

#if ( configENABLE_MPU == 1 )
    #define portUSING_MPU_WRAPPERS    ( 1 )
    #define portPRIVILEGE_BIT         ( 0x80000000UL )

    #ifndef configTOTAL_MPU_REGIONS
        #error configTOTAL_MPU_REGIONS must be defined in FreeRTOSConfig.h when MPU support is enabled.
    #endif

/*
 * Supported MPU wrapper models:
 *
 * Wrapper V1:
 *   Temporarily switches an unprivileged task to Supervisor mode,
 *   calls the requested FreeRTOS API, and then returns to User mode.
 *
 * Wrapper V2:
 *   Uses the shared system-call handler for controlled privileged API entry.
 *   An optional Access Control List can restrict which protected kernel objects the task may access.
 */

/* Configuration required when MPU Wrapper V2 is selected. */
    #if ( configUSE_MPU_WRAPPERS_V1 == 0 )
        #ifndef configSYSTEM_CALL_STACK_SIZE
            #error \
        configSYSTEM_CALL_STACK_SIZE must be defined to the desired size of the system call stack in words for using MPU wrappers v2.
        #endif

/* Maximum number of protected kernel objects managed by Wrapper V2. */
        #ifndef configPROTECTED_KERNEL_OBJECT_POOL_SIZE
            #error \
        configPROTECTED_KERNEL_OBJECT_POOL_SIZE must be defined to the maximum number of kernel objects in the application.
        #endif

        #if ( configENABLE_ACCESS_CONTROL_LIST == 1 )

/* Number of kernel object access bits stored in one ACL word. */
            #define portACL_ENTRY_SIZE_BITS    ( 32UL )

/* Number of ACL words required to store one access bit per protected object. */
            #define portACL_ENTRY_COUNT           \
    ( ( configPROTECTED_KERNEL_OBJECT_POOL_SIZE + \
        portACL_ENTRY_SIZE_BITS - 1UL ) /         \
      portACL_ENTRY_SIZE_BITS )
        #endif /* configENABLE_ACCESS_CONTROL_LIST == 1 */
    #endif /* configUSE_MPU_WRAPPERS_V1 == 0 */

/* Checks whether an address is inside an MPU region, including both boundary addresses. */
    #define portIS_ADDRESS_WITHIN_RANGE( addr, start, end ) \
    ( ( ( addr ) >= ( start ) ) && ( ( addr ) <= ( end ) ) )

/* Checks whether the region provides all requested access permissions. */
    #define portIS_AUTHORIZED( accessRequest, permissions ) \
    ( ( ( permissions ) & ( accessRequest ) ) == ( accessRequest ) )

/* Define the maximum value representable by uint32_t. */
    #define portUINT32_MAX               ( ~( ( uint32_t ) 0 ) )

/* Define the required byte alignment of RH850 MPU region addresses and sizes. */
    #define portMPU_ADDRESS_ALIGNMENT    ( 4UL )

/* Checks whether adding two uint32_t values could overflow. */
    #define portADD_UINT32_WILL_OVERFLOW( a, b )    ( ( a ) > ( portUINT32_MAX - ( b ) ) )

/*
 * Reserve the highest-numbered hardware MPU regions for FreeRTOS:
 *
 *   Base + 0 : Privileged kernel flash.
 *   Base + 1 : Unprivileged application flash.
 *   Base + 2 : Privileged kernel RAM.
 *   Base + 3 : Current task stack.
 *   Base + 4 : Current task user region 0.
 *   Base + 5 : Current task user region 1.
 *   ...
 *
 * Base is calculated at runtime as:
 *   Implemented MPU regions - configTOTAL_MPU_REGIONS.
 *
 * Add each listed offset to Base to get the hardware MPU region number.
 * Keep the internal layout unchanged.
 */
    #define portPRIVILEGED_FLASH_REGION_OFFSET      ( 0UL )
    #define portUNPRIVILEGED_FLASH_REGION_OFFSET    ( 1UL )
    #define portPRIVILEGED_RAM_REGION_OFFSET        ( 2UL )
    #define portTASK_STACK_REGION_OFFSET            ( 3UL )
    #define portFIRST_CONFIGURABLE_REGION_OFFSET    ( portTASK_STACK_REGION_OFFSET + 1UL )

/*
 * Three fixed regions are used for the kernel and application memory.
 * One additional region protects the current task's stack,
 * and at least one configurable region provides access to other memory used by the task.
 */
    #define portMINIMUM_MPU_REGIONS                 ( portFIRST_CONFIGURABLE_REGION_OFFSET + 1UL )

    #if ( configTOTAL_MPU_REGIONS < portMINIMUM_MPU_REGIONS )
        #error \
    configTOTAL_MPU_REGIONS must provide three fixed regions, one region for the task stack, and at least one region for task-specific application memory.
    #endif

/* Use the remaining regions for task-specific application memory. */
    #define portNUM_CONFIGURABLE_REGIONS             ( configTOTAL_MPU_REGIONS - portFIRST_CONFIGURABLE_REGION_OFFSET )

/*
 * Array indices used only inside xMPU_SETTINGS.xRegionsSettings[]:
 *
 *   Index 0 : Current task stack settings
 *   Index 1 : User region 0 settings
 *   Index 2 : User region 1 settings
 *   ...
 *
 * These indices locate saved task settings.
 * Do not use the listed indices as hardware MPU region numbers or offsets
 * from the FreeRTOS hardware-region base.
 */
    #define portTASK_STACK_SETTINGS_INDEX            ( 0UL )
    #define portFIRST_CONFIGURABLE_SETTINGS_INDEX    ( portTASK_STACK_SETTINGS_INDEX + 1UL )
    #define portTOTAL_NUM_REGIONS                    ( portNUM_CONFIGURABLE_REGIONS + 1UL )

/*
 * RH850 G4MH/G4KH MPU system registers (regID, selID).
 * Accessed with LDSR/STSR in Supervisor mode.
 */
    #define portMPU_REG_MPM                          ( 0 )      /* MPU operation mode. */
    #define portMPU_REG_MPCFG                        ( 2 )      /* MPU configuration, including the number of regions. */
    #define portMPU_REG_MPIDX                        ( 16 )     /* Index of the region accessed by MPLA, MPUA and MPAT. */
    #define portMPU_REG_MPLA                         ( 20 )     /* Lower address of the selected region. */
    #define portMPU_REG_MPUA                         ( 21 )     /* Upper address of the selected region. */
    #define portMPU_REG_MPAT                         ( 22 )     /* Access attributes of the selected region. */
    #define portMPU_REG_SEL                          ( 5 )      /* Selection ID shared by all the MPU registers. */

/*
 * MPM register bits.
 * SVP = 0 (reset value) lets Supervisor mode access any address, the same as PRIVDEFENA on Arm.
 */
    #define portMPU_MPM_MPE                          ( 1UL << 0UL )     /* Enables the MPU. */
    #define portMPU_MPM_SVP                          ( 1UL << 1UL )     /* Applies the MPU check to Supervisor mode. */

/* MPCFG.NMPUE holds the number of implemented MPU regions minus one. */
    #define portMPU_MPCFG_NMPUE_MASK                 ( 0x1FUL )

/* MPAT register bits. */
    #define portMPU_MPAT_UR                          ( 1UL << 0UL )      /* Allows read in User mode. */
    #define portMPU_MPAT_UW                          ( 1UL << 1UL )      /* Allows write in User mode. */
    #define portMPU_MPAT_UX                          ( 1UL << 2UL )      /* Allows execute in User mode. */
    #define portMPU_MPAT_SR                          ( 1UL << 3UL )      /* Allows read in Supervisor mode. */
    #define portMPU_MPAT_SW                          ( 1UL << 4UL )      /* Allows write in Supervisor mode. */
    #define portMPU_MPAT_SX                          ( 1UL << 5UL )      /* Allows execute in Supervisor mode. */
    #define portMPU_MPAT_E                           ( 1UL << 7UL )      /* Enables the region. */
    #define portMPU_MPAT_RG                          ( 1UL << 14UL )     /* Allows read and execute for any SPID. */
    #define portMPU_MPAT_WG                          ( 1UL << 15UL )     /* Allows write for any SPID. */

/* Reads the number of MPU regions implemented on the current core. */
    #define portMPU_GET_NUM_REGIONS() \
    ( ( portSTSR( portMPU_REG_MPCFG, portMPU_REG_SEL ) & portMPU_MPCFG_NMPUE_MASK ) + 1UL )

/* Reads and writes the MPM register of the current core. */
    #define portMPU_GET_MPM()           ( portSTSR( portMPU_REG_MPM, portMPU_REG_SEL ) )
    #define portMPU_SET_MPM( ulMPM )    portLDSR( portMPU_REG_MPM, portMPU_REG_SEL, ( ulMPM ) )

/* Checks whether the MPU of the current core is enabled. */
    #define portMPU_IS_ENABLED()        ( ( portMPU_GET_MPM() & portMPU_MPM_MPE ) != 0UL )

/*
 * Use User and Supervisor permissions instead of assigning a separate SPID to each task.
 * RG_EN and WG_EN make the MPAT permissions independent of the current SPID.
 */
    #define portMPU_REGION_MATCH_ANY_SPID    ( portMPU_MPAT_RG | portMPU_MPAT_WG )

/* Grants read and write access only in Supervisor mode. */
    #define portMPU_REGION_PRIVILEGED_READ_WRITE \
    ( portMPU_REGION_MATCH_ANY_SPID | portMPU_MPAT_SR | portMPU_MPAT_SW )

/* Grants read access only in Supervisor mode. */
    #define portMPU_REGION_PRIVILEGED_READ_ONLY \
    ( portMPU_REGION_MATCH_ANY_SPID | portMPU_MPAT_SR )

/* Grants read and write access in both User and Supervisor modes. */
    #define portMPU_REGION_READ_WRITE                                     \
    ( portMPU_REGION_MATCH_ANY_SPID | portMPU_MPAT_SR | portMPU_MPAT_SW | \
      portMPU_MPAT_UR | portMPU_MPAT_UW )

/* Grants read access in both User and Supervisor modes. */
    #define portMPU_REGION_READ_ONLY \
    ( portMPU_REGION_MATCH_ANY_SPID | portMPU_MPAT_SR | portMPU_MPAT_UR )

/*
 * Execute access is enabled explicitly.
 * Omitting these attributes keeps the region non-executable.
 */
    #define portMPU_REGION_PRIVILEGED_EXECUTABLE    ( portMPU_MPAT_SX )
    #define portMPU_REGION_EXECUTABLE               ( portMPU_MPAT_SX | portMPU_MPAT_UX )

/* Marks the MPU region as enabled in its MPAT settings. */
    #define portMPU_REGION_ENABLE                   ( portMPU_MPAT_E )

/*
 * Store the settings for one RH850 MPU region.
 *
 * Use MPLA and MPUA to define the inclusive address range.
 * Use MPAT to define the access permissions and enable state.
 */
    typedef struct MPURegionSettings
    {
        /* Store the inclusive lower address in MPLA. */
        uint32_t ulMPLA;

        /* Store the inclusive upper address in MPUA. */
        uint32_t ulMPUA;

        /* Store the access permissions, SPID attributes, and enable state in MPAT. */
        uint32_t ulMPAT;
    } MPURegionSettings_t;

/*
 * Bit 0 of xMPU_SETTINGS.ulTaskFlags indicates the task privilege level:
 * set = privileged Supervisor mode, clear = unprivileged User mode.
 */
    #define portTASK_IS_PRIVILEGED_FLAG      ( 1UL << 0UL )
    #define portTASK_IS_UNPRIVILEGED_FLAG    ( 0UL )

/*
 * Get the privilege level assigned to the current task.
 * Read the privilege level from the task's MPU settings.
 * Do not use PSW.UM because a system call runs in Supervisor mode,
 * even when an unprivileged task starts the system call.
 */
    BaseType_t xPortIsTaskPrivileged( void );

    #define portIS_TASK_PRIVILEGED()    xPortIsTaskPrivileged()

    #if ( configUSE_MPU_WRAPPERS_V1 == 0 )

/*
 * Required byte alignment of the Wrapper V2 system-call stack.
 * Override this value if the selected compiler ABI requires a different stack alignment.
 */
        #ifndef portSYSTEM_CALL_STACK_ALIGNMENT
            #define portSYSTEM_CALL_STACK_ALIGNMENT    ( 8UL )
        #endif

/*
 * The alignment must be a non-zero power of two so a bit mask can align the stack address.
 */
        #if ( ( portSYSTEM_CALL_STACK_ALIGNMENT == 0UL ) || \
        ( ( portSYSTEM_CALL_STACK_ALIGNMENT &               \
            ( portSYSTEM_CALL_STACK_ALIGNMENT - 1UL ) ) != 0UL ) )
            #error portSYSTEM_CALL_STACK_ALIGNMENT must be a non-zero power of two.
        #endif

/* Define the mask used to align the system-call stack address downward. */
        #define portSYSTEM_CALL_STACK_ALIGNMENT_MASK \
    ( ( uintptr_t ) portSYSTEM_CALL_STACK_ALIGNMENT - ( uintptr_t ) 1UL )

/* Store the per-task system-call stack used by Wrapper V2. */
        typedef struct SYSTEM_CALL_STACK_INFO
        {
            /* Provide stack storage while a privileged system-call implementation runs. */
            uint32_t ulSystemCallStackBuffer[ configSYSTEM_CALL_STACK_SIZE ];

            /* Aligned top address of the system-call stack buffer. */
            uint32_t * pulSystemCallStack;

            /*
             * Task stack pointer saved when a system call starts.
             * A non-NULL value also indicates that a system call is in progress.
             */
            uint32_t * pulTaskStack;

            /* Return address used to resume the original unprivileged caller. */
            uint32_t ulLinkRegisterAtSystemCallEntry;
        } xSYSTEM_CALL_STACK_INFO;

    #endif /* configUSE_MPU_WRAPPERS_V1 == 0 */

/*
 * Number of words of ulContext in xMPU_SETTINGS.
 * ulContext holds the context of the task while the task does not run.
 *
 * Layout of ulContext, from ulContext[ 0 ] (lowest address) to the end:
 *   The tables below show the layout for each value of configENABLE_FPU and configENABLE_FXU.
 *
 * FXU: Saved only when configENABLE_FXU is 1.
 * FPU: Saved only when configENABLE_FPU is 1.
 * EIWR: SP of the task.
 *
 * Spare: One word, never written:
 *   pxTopOfStack points to the spare word while the task runs.
 *   portSAVE_CONTEXT saves the context from the spare word down to ulContext[ 0 ].
 */
    #if ( ( configENABLE_FPU == 1 ) && ( configENABLE_FXU == 1 ) )

/*
 * +------------+-------------+--------------------------------------+---------------------------+-------+
 * |    FXU     |     FPU     |           System registers           | General-purpose registers | Spare |
 * +------------+-------------+--------------------------------------+--------+-----------+------+-------+
 * | FXXP, FXSR | FPEPC, FPSR | CTPC, CTPSW, EIWR, EIIC, EIPC, EIPSW | r2, r1 | r30 to r5 |  LP  |       |
 * +------------+-------------+--------------------------------------+--------+-----------+------+-------+
 *
 * <-----------><------------><-------------------------------------><-------><----------><-----><------>
 *       2             2                         6                       2          26       1       1
 */
        #define MAX_CONTEXT_SIZE    40

    #elif ( configENABLE_FPU == 1 )

/*
 * +-------------+--------------------------------------+---------------------------+-------+
 * |     FPU     |           System registers           | General-purpose registers | Spare |
 * +-------------+--------------------------------------+--------+-----------+------+-------+
 * | FPEPC, FPSR | CTPC, CTPSW, EIWR, EIIC, EIPC, EIPSW | r2, r1 | r30 to r5 |  LP  |       |
 * +-------------+--------------------------------------+--------+-----------+------+-------+
 *
 * <------------><-------------------------------------><-------><----------><-----><------>
 *        2                         6                       2          26       1       1
 */
        #define MAX_CONTEXT_SIZE    38

    #elif ( configENABLE_FXU == 1 )

/*
 * +------------+--------------------------------------+---------------------------+-------+
 * |    FXU     |           System registers           | General-purpose registers | Spare |
 * +------------+--------------------------------------+--------+-----------+------+-------+
 * | FXXP, FXSR | CTPC, CTPSW, EIWR, EIIC, EIPC, EIPSW | r2, r1 | r30 to r5 |  LP  |       |
 * +------------+--------------------------------------+--------+-----------+------+-------+
 *
 * <-----------><-------------------------------------><-------><----------><-----><------>
 *       2                         6                       2          26       1       1
 */
        #define MAX_CONTEXT_SIZE    38

    #else /* if ( ( configENABLE_FPU == 1 ) && ( configENABLE_FXU == 1 ) ) */

/*
 * +--------------------------------------+---------------------------+-------+
 * |           System registers           | General-purpose registers | Spare |
 * +--------------------------------------+--------+-----------+------+-------+
 * | CTPC, CTPSW, EIWR, EIIC, EIPC, EIPSW | r2, r1 | r30 to r5 |  LP  |       |
 * +--------------------------------------+--------+-----------+------+-------+
 *
 * <-------------------------------------><-------><----------><-----><------>
 *                    6                       2          26       1       1
 */
        #define MAX_CONTEXT_SIZE    36

    #endif /* if ( ( configENABLE_FPU == 1 ) && ( configENABLE_FXU == 1 ) ) */

/*
 * MPU settings stored in each task's TCB.
 * xRegionsSettings[0] stores the task stack region.
 * The following entries store the task's application-defined regions.
 */
    typedef struct MPU_SETTINGS
    {
        MPURegionSettings_t xRegionsSettings[ portTOTAL_NUM_REGIONS ];

        /* Context of the task, saved by portSAVE_CONTEXT when the task stops running. */
        uint32_t ulContext[ MAX_CONTEXT_SIZE ];

        /* Stores task properties, including whether the task is privileged. */
        uint32_t ulTaskFlags;

        #if ( configUSE_MPU_WRAPPERS_V1 == 0 )
            /* Store the Wrapper V2 system-call stack for the task. */
            xSYSTEM_CALL_STACK_INFO xSystemCallStackInfo;

            #if ( configENABLE_ACCESS_CONTROL_LIST == 1 )
                /* Stores one access bit for each protected kernel object. */
                uint32_t ulAccessControlList[ portACL_ENTRY_COUNT ];
            #endif /* configENABLE_ACCESS_CONTROL_LIST == 1 */
        #endif /* configUSE_MPU_WRAPPERS_V1 == 0 */
    } xMPU_SETTINGS;

/* Converts a macro's value into a string for use in inline asm. */
    #define portSYSCALL_TO_STRING( x )    # x
    #define portSYSCALL_STRINGIFY( x )    portSYSCALL_TO_STRING( x )

/*
 * Switches the task to Supervisor mode (privileged) through the common system-call handler.
 * Must match portSYSCALL_RAISE_PRIVILEGE in portasm.
 */
    #define portSYSCALL_RAISE_PRIVILEGE    ( 103 )

/*
 * Returns the task to User mode (unprivileged) through the common system-call handler.
 * Must match portSYSCALL_RESET_PRIVILEGE in portasm.
 */
    #define portSYSCALL_RESET_PRIVILEGE    ( 106 )

/*
 * Privilege control:
 * - xIsPrivileged() checks whether PSW.UM indicates Supervisor mode.
 * - portRAISE_PRIVILEGE() raises the SYSCALL in the calling MPU wrapper:
 *     The system-call handler enters Supervisor mode only for a SYSCALL in the MPU wrapper code region.
 *     No function raises the privilege: Code outside the MPU wrappers cannot enter Supervisor mode.
 * - vResetPrivilege() returns the current task to User mode.
 */
    extern BaseType_t xIsPrivileged( void );
    extern void vResetPrivilege( void );

    #define portIS_PRIVILEGED()      xIsPrivileged()
    #define portRAISE_PRIVILEGE()    __asm__ volatile ( "syscall " portSYSCALL_STRINGIFY( portSYSCALL_RAISE_PRIVILEGE ) )
    #define portRESET_PRIVILEGE()    vResetPrivilege()

/*
 * The common system-call handler distinguishes scheduler, privilege,
 * and Wrapper V2 requests by their system-call numbers.
 */
    #if ( configUSE_MPU_WRAPPERS_V1 == 0 )

/*
 * Requests the shared system-call handler to restore the original unprivileged task context
 * after a Wrapper V2 implementation returns.
 */
        extern void vRequestSystemCallExit( void );

    #endif /* configUSE_MPU_WRAPPERS_V1 == 0 */

#else /* configENABLE_MPU == 0 */

    #define portUSING_MPU_WRAPPERS    ( 0 )
    #define portPRIVILEGE_BIT         ( 0x0UL )

    #define portIS_PRIVILEGED()
    #define portRAISE_PRIVILEGE()
    #define portRESET_PRIVILEGE()

#endif /* configENABLE_MPU == 1 */

/*-----------------------------------------------------------*/
/* Scheduler utilities. */

/* Called at the end of an ISR that can cause a context switch. */
extern void vPortSetSwitch( BaseType_t xSwitchRequired );

#define portEND_SWITCHING_ISR( x )    vPortSetSwitch( x )

#define portYIELD_FROM_ISR( x )       portEND_SWITCHING_ISR( x )

/* Use to transfer control from one task to perform other tasks of higher priority. */
extern void vPortYield( void );

#define portYIELD()             vPortYield()

#define portMEMORY_BARRIER()    portSYNCM()

/* Return the core ID on which the code is running. */
extern BaseType_t xPortGetCoreID( void );

#define portGET_CORE_ID()    xPortGetCoreID()

#if ( configNUMBER_OF_CORES > 1 )

/* Request the core ID x to yield. */
    extern void vPortYieldCore( BaseType_t xCoreID );

    #define portYIELD_CORE( x )                vPortYieldCore( x )

    #define portENTER_CRITICAL_FROM_ISR()      vTaskEnterCriticalFromISR()
    #define portEXIT_CRITICAL_FROM_ISR( x )    vTaskExitCriticalFromISR( x )

#endif /* if ( configNUMBER_OF_CORES > 1 ) */

#if ( configNUMBER_OF_CORES == 1 )
    #define portGET_ISR_LOCK( xCoreID )
    #define portRELEASE_ISR_LOCK( xCoreID )
    #define portGET_TASK_LOCK( xCoreID )
    #define portRELEASE_TASK_LOCK( xCoreID )
#else
    extern void vPortRecursiveLockAcquire( BaseType_t xCoreID,
                                           BaseType_t xFromIsr );
    extern void vPortRecursiveLockRelease( BaseType_t xCoreID,
                                           BaseType_t xFromIsr );

    #define portGET_ISR_LOCK( xCoreID )         vPortRecursiveLockAcquire( ( xCoreID ), pdTRUE )
    #define portRELEASE_ISR_LOCK( xCoreID )     vPortRecursiveLockRelease( ( xCoreID ), pdTRUE )
    #define portGET_TASK_LOCK( xCoreID )        vPortRecursiveLockAcquire( ( xCoreID ), pdFALSE )
    #define portRELEASE_TASK_LOCK( xCoreID )    vPortRecursiveLockRelease( ( xCoreID ), pdFALSE )
#endif /* if ( configNUMBER_OF_CORES == 1 ) */

/*-----------------------------------------------------------*/
/* Critical section management. */

/* Critical nesting counts are stored in the TCB. */
#define portCRITICAL_NESTING_IN_TCB    1

/* The critical nesting functions defined within tasks.c. */

extern void vTaskEnterCritical( void );
extern void vTaskExitCritical( void );

/* Macro to mark the start of a critical code region. */
#define portENTER_CRITICAL()    vTaskEnterCritical()

/* Macro to mark the end of a critical code region. */
#define portEXIT_CRITICAL()     vTaskExitCritical()

/*-----------------------------------------------------------*/
/* Macros to set and clear the interrupt mask. */
extern UBaseType_t uxPortSetInterruptMask( void );
extern void vPortClearInterruptMask( UBaseType_t uxSavedInterruptStatus );

#define portSET_INTERRUPT_MASK()                  uxPortSetInterruptMask()
#define portCLEAR_INTERRUPT_MASK( x )             vPortClearInterruptMask( ( x ) )
#define portSET_INTERRUPT_MASK_FROM_ISR()         uxPortSetInterruptMask()
#define portCLEAR_INTERRUPT_MASK_FROM_ISR( x )    vPortClearInterruptMask( ( x ) )

/*-----------------------------------------------------------*/
/* Task function macros as described on the FreeRTOS.org WEB site. */

#define portTASK_FUNCTION_PROTO( vFunction, pvParameters )    void vFunction( void * pvParameters )
#define portTASK_FUNCTION( vFunction, pvParameters )          void vFunction( void * pvParameters )

/*-----------------------------------------------------------*/

/* *INDENT-OFF* */
#ifdef __cplusplus
    }
#endif
/* *INDENT-ON* */

#endif /* PORTMACRO_H */
