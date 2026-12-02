/*
 * FreeRTOS Kernel V11.3.3
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates. All Rights Reserved.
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
 * all the API functions to use the MPU wrappers.  That should only be done when
 * task.h is included from an application file. */
#define MPU_WRAPPERS_INCLUDED_FROM_API_FILE

/* Scheduler includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "timers.h"
#include "event_groups.h"
#include "stream_buffer.h"
#include "mpu_prototypes.h"
#include "mpu_syscall_numbers.h"

#undef MPU_WRAPPERS_INCLUDED_FROM_API_FILE

/*-----------------------------------------------------------*/

#if ( ( configENABLE_MPU == 1 ) && ( configUSE_MPU_WRAPPERS_V1 == 0 ) )

/*
 * Use naked functions to keep the wrapper entry and return flow under assembly control.
 * Mark wrapper parameters as unused because the assembly code reads the ABI registers directly.
 * Place all wrapper functions in the system-call section.
 */
    #define FREERTOS_NAKED_FUNCTION      __attribute__( ( naked ) ) FREERTOS_SYSTEM_CALL
    #define FREERTOS_UNUSED_PARAMETER    __attribute__( ( unused ) )
    #define portSTRINGIFY_IMPL( x )    # x
    #define portSTRINGIFY( x )         portSTRINGIFY_IMPL( x )

    #define portFIRST_RESERVED_SYSTEM_CALL_NUMBER    ( 100U )

/* Keep Wrapper V2 numbers below the port-reserved system-call range. */
    #if ( NUM_SYSTEM_CALLS > portFIRST_RESERVED_SYSTEM_CALL_NUMBER )
        #error NUM_SYSTEM_CALLS overlaps the RH850 port-reserved system-call range.
    #endif

/*
 * Place all Wrapper V2 entry functions in one section, freertos_system_calls,
 * at the start of the unprivileged flash region.
 */

/*
 * Check PSW.UM before calling the API implementation.
 * Call the implementation directly from Supervisor mode.
 * Enter Supervisor mode through a system call from User mode.
 * Keep the branch labels local to avoid duplicate labels when
 * GHS compiles the inline assembly function.
 */

/*-----------------------------------------------------------*/

    #if ( INCLUDE_xTaskDelayUntil == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskDelayUntil( TickType_t * const pxPreviousWakeTime,
                                                                const TickType_t xTimeIncrement );

/* Route xTaskDelayUntil through MPU Wrapper V2. */
        BaseType_t MPU_xTaskDelayUntil( FREERTOS_UNUSED_PARAMETER TickType_t * const pxPreviousWakeTime,
                                        FREERTOS_UNUSED_PARAMETER const TickType_t xTimeIncrement )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                        \n"
                "stsr    5, r6, 0                                     \n"
                "shr     30, r6                                       \n"
                "andi    1, r6, r6                                    \n"
                "popsp   r6-r6                                        \n"
                "bnz MPU_xTaskDelayUntil_Unpriv                       \n"
                "                                                     \n"
                "MPU_xTaskDelayUntil_Priv:                            \n"
                "jr _MPU_xTaskDelayUntilImpl                          \n"
                "                                                     \n"
                "MPU_xTaskDelayUntil_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTaskDelayUntil )
                " \n"
                "                                                     \n"
                "jmp     [lp]                                         \n"
            );
        }

    #endif /* if ( INCLUDE_xTaskDelayUntil == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_xTaskAbortDelay == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskAbortDelay( TaskHandle_t xTask );

/* Route xTaskAbortDelay through MPU Wrapper V2. */
        BaseType_t MPU_xTaskAbortDelay( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                        \n"
                "stsr    5, r6, 0                                     \n"
                "shr     30, r6                                       \n"
                "andi    1, r6, r6                                    \n"
                "popsp   r6-r6                                        \n"
                "bnz MPU_xTaskAbortDelay_Unpriv                       \n"
                "                                                     \n"
                "MPU_xTaskAbortDelay_Priv:                            \n"
                "jr _MPU_xTaskAbortDelayImpl                          \n"
                "                                                     \n"
                "MPU_xTaskAbortDelay_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTaskAbortDelay )
                " \n"
                "                                                     \n"
                "jmp     [lp]                                         \n"
            );
        }

    #endif /* if ( INCLUDE_xTaskAbortDelay == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_vTaskDelay == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTaskDelay( const TickType_t xTicksToDelay );

/* Route vTaskDelay through MPU Wrapper V2. */
        void MPU_vTaskDelay( FREERTOS_UNUSED_PARAMETER const TickType_t xTicksToDelay )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                   \n"
                "stsr    5, r6, 0                                \n"
                "shr     30, r6                                  \n"
                "andi    1, r6, r6                               \n"
                "popsp   r6-r6                                   \n"
                "bnz MPU_vTaskDelay_Unpriv                       \n"
                "                                                \n"
                "MPU_vTaskDelay_Priv:                            \n"
                "jr _MPU_vTaskDelayImpl                          \n"
                "                                                \n"
                "MPU_vTaskDelay_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_vTaskDelay )
                " \n"
                "                                                \n"
                "jmp     [lp]                                    \n"
            );
        }

    #endif /* if ( INCLUDE_vTaskDelay == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_uxTaskPriorityGet == 1 )
        FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxTaskPriorityGet( const TaskHandle_t xTask );

/* Route uxTaskPriorityGet through MPU Wrapper V2. */
        UBaseType_t MPU_uxTaskPriorityGet( FREERTOS_UNUSED_PARAMETER const TaskHandle_t xTask )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                          \n"
                "stsr    5, r6, 0                                       \n"
                "shr     30, r6                                         \n"
                "andi    1, r6, r6                                      \n"
                "popsp   r6-r6                                          \n"
                "bnz MPU_uxTaskPriorityGet_Unpriv                       \n"
                "                                                       \n"
                "MPU_uxTaskPriorityGet_Priv:                            \n"
                "jr _MPU_uxTaskPriorityGetImpl                          \n"
                "                                                       \n"
                "MPU_uxTaskPriorityGet_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_uxTaskPriorityGet )
                " \n"
                "                                                       \n"
                "jmp     [lp]                                           \n"
            );
        }

    #endif /* if ( INCLUDE_uxTaskPriorityGet == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_eTaskGetState == 1 )
        FREERTOS_NAKED_FUNCTION eTaskState MPU_eTaskGetState( TaskHandle_t xTask );

/* Route eTaskGetState through MPU Wrapper V2. */
        eTaskState MPU_eTaskGetState( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                      \n"
                "stsr    5, r6, 0                                   \n"
                "shr     30, r6                                     \n"
                "andi    1, r6, r6                                  \n"
                "popsp   r6-r6                                      \n"
                "bnz MPU_eTaskGetState_Unpriv                       \n"
                "                                                   \n"
                "MPU_eTaskGetState_Priv:                            \n"
                "jr _MPU_eTaskGetStateImpl                          \n"
                "                                                   \n"
                "MPU_eTaskGetState_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_eTaskGetState )
                " \n"
                "                                                   \n"
                "jmp     [lp]                                       \n"
            );
        }

    #endif /* if ( INCLUDE_eTaskGetState == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TRACE_FACILITY == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTaskGetInfo( TaskHandle_t xTask,
                                                       TaskStatus_t * pxTaskStatus,
                                                       BaseType_t xGetFreeStackSpace,
                                                       eTaskState eState );

/* Route vTaskGetInfo through MPU Wrapper V2. */
        void MPU_vTaskGetInfo( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask,
                               FREERTOS_UNUSED_PARAMETER TaskStatus_t * pxTaskStatus,
                               FREERTOS_UNUSED_PARAMETER BaseType_t xGetFreeStackSpace,
                               FREERTOS_UNUSED_PARAMETER eTaskState eState )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                     \n"
                "stsr    5, r6, 0                                  \n"
                "shr     30, r6                                    \n"
                "andi    1, r6, r6                                 \n"
                "popsp   r6-r6                                     \n"
                "bnz MPU_vTaskGetInfo_Unpriv                       \n"
                "                                                  \n"
                "MPU_vTaskGetInfo_Priv:                            \n"
                "jr _MPU_vTaskGetInfoImpl                          \n"
                "                                                  \n"
                "MPU_vTaskGetInfo_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_vTaskGetInfo )
                " \n"
                "                                                  \n"
                "jmp     [lp]                                      \n"
            );
        }

    #endif /* if ( configUSE_TRACE_FACILITY == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_xTaskGetIdleTaskHandle == 1 )
        FREERTOS_NAKED_FUNCTION TaskHandle_t MPU_xTaskGetIdleTaskHandle( void );

/* Route xTaskGetIdleTaskHandle through MPU Wrapper V2. */
        TaskHandle_t MPU_xTaskGetIdleTaskHandle( void )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                               \n"
                "stsr    5, r6, 0                                            \n"
                "shr     30, r6                                              \n"
                "andi    1, r6, r6                                           \n"
                "popsp   r6-r6                                               \n"
                "bnz MPU_xTaskGetIdleTaskHandle_Unpriv                       \n"
                "                                                            \n"
                "MPU_xTaskGetIdleTaskHandle_Priv:                            \n"
                "jr _MPU_xTaskGetIdleTaskHandleImpl                          \n"
                "                                                            \n"
                "MPU_xTaskGetIdleTaskHandle_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTaskGetIdleTaskHandle )
                " \n"
                "                                                            \n"
                "jmp     [lp]                                                \n"
            );
        }

    #endif /* if ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_vTaskSuspend == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTaskSuspend( TaskHandle_t xTaskToSuspend );

/* Route vTaskSuspend through MPU Wrapper V2. */
        void MPU_vTaskSuspend( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTaskToSuspend )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                     \n"
                "stsr    5, r6, 0                                  \n"
                "shr     30, r6                                    \n"
                "andi    1, r6, r6                                 \n"
                "popsp   r6-r6                                     \n"
                "bnz MPU_vTaskSuspend_Unpriv                       \n"
                "                                                  \n"
                "MPU_vTaskSuspend_Priv:                            \n"
                "jr _MPU_vTaskSuspendImpl                          \n"
                "                                                  \n"
                "MPU_vTaskSuspend_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_vTaskSuspend )
                " \n"
                "                                                  \n"
                "jmp     [lp]                                      \n"
            );
        }

    #endif /* if ( INCLUDE_vTaskSuspend == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_vTaskSuspend == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTaskResume( TaskHandle_t xTaskToResume );

/* Route vTaskResume through MPU Wrapper V2. */
        void MPU_vTaskResume( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTaskToResume )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                    \n"
                "stsr    5, r6, 0                                 \n"
                "shr     30, r6                                   \n"
                "andi    1, r6, r6                                \n"
                "popsp   r6-r6                                    \n"
                "bnz MPU_vTaskResume_Unpriv                       \n"
                "                                                 \n"
                "MPU_vTaskResume_Priv:                            \n"
                "jr _MPU_vTaskResumeImpl                          \n"
                "                                                 \n"
                "MPU_vTaskResume_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_vTaskResume )
                " \n"
                "                                                 \n"
                "jmp     [lp]                                     \n"
            );
        }

    #endif /* if ( INCLUDE_vTaskSuspend == 1 ) */
/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION TickType_t MPU_xTaskGetTickCount( void );

/* Route xTaskGetTickCount through MPU Wrapper V2. */
    TickType_t MPU_xTaskGetTickCount( void )
    {
        /* Read PSW.UM to identify the current execution mode. */
        __asm__ volatile
        (
            "pushsp  r6-r6                                          \n"
            "stsr    5, r6, 0                                       \n"
            "shr     30, r6                                         \n"
            "andi    1, r6, r6                                      \n"
            "popsp   r6-r6                                          \n"
            "bnz MPU_xTaskGetTickCount_Unpriv                       \n"
            "                                                       \n"
            "MPU_xTaskGetTickCount_Priv:                            \n"
            "jr _MPU_xTaskGetTickCountImpl                          \n"
            "                                                       \n"
            "MPU_xTaskGetTickCount_Unpriv:                          \n"
            "syscall " portSTRINGIFY( SYSTEM_CALL_xTaskGetTickCount )
            " \n"
            "                                                       \n"
            "jmp     [lp]                                           \n"
        );
    }

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxTaskGetNumberOfTasks( void );

/* Route uxTaskGetNumberOfTasks through MPU Wrapper V2. */
    UBaseType_t MPU_uxTaskGetNumberOfTasks( void )
    {
        /* Read PSW.UM to identify the current execution mode. */
        __asm__ volatile
        (
            "pushsp  r6-r6                                               \n"
            "stsr    5, r6, 0                                            \n"
            "shr     30, r6                                              \n"
            "andi    1, r6, r6                                           \n"
            "popsp   r6-r6                                               \n"
            "bnz MPU_uxTaskGetNumberOfTasks_Unpriv                       \n"
            "                                                            \n"
            "MPU_uxTaskGetNumberOfTasks_Priv:                            \n"
            "jr _MPU_uxTaskGetNumberOfTasksImpl                          \n"
            "                                                            \n"
            "MPU_uxTaskGetNumberOfTasks_Unpriv:                          \n"
            "syscall " portSTRINGIFY( SYSTEM_CALL_uxTaskGetNumberOfTasks )
            " \n"
            "                                                            \n"
            "jmp     [lp]                                                \n"
        );
    }

/*-----------------------------------------------------------*/

    #if ( configGENERATE_RUN_TIME_STATS == 1 )

        FREERTOS_NAKED_FUNCTION configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetRunTimeCounter( const TaskHandle_t xTask );

/* Route ulTaskGetRunTimeCounter through MPU Wrapper V2. */
        configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetRunTimeCounter( FREERTOS_UNUSED_PARAMETER const TaskHandle_t xTask )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                \n"
                "stsr    5, r6, 0                                             \n"
                "shr     30, r6                                               \n"
                "andi    1, r6, r6                                            \n"
                "popsp   r6-r6                                                \n"
                "bnz MPU_ulTaskGetRunTimeCounter_Unpriv                       \n"
                "                                                             \n"
                "MPU_ulTaskGetRunTimeCounter_Priv:                            \n"
                "jr _MPU_ulTaskGetRunTimeCounterImpl                          \n"
                "                                                             \n"
                "MPU_ulTaskGetRunTimeCounter_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_ulTaskGetRunTimeCounter )
                " \n"
                "                                                             \n"
                "jmp     [lp]                                                 \n"
            );
        }

    #endif /* if ( configGENERATE_RUN_TIME_STATS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configGENERATE_RUN_TIME_STATS == 1 )

        FREERTOS_NAKED_FUNCTION configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetRunTimePercent( const TaskHandle_t xTask );

/* Route ulTaskGetRunTimePercent through MPU Wrapper V2. */
        configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetRunTimePercent( FREERTOS_UNUSED_PARAMETER const TaskHandle_t xTask )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                \n"
                "stsr    5, r6, 0                                             \n"
                "shr     30, r6                                               \n"
                "andi    1, r6, r6                                            \n"
                "popsp   r6-r6                                                \n"
                "bnz MPU_ulTaskGetRunTimePercent_Unpriv                       \n"
                "                                                             \n"
                "MPU_ulTaskGetRunTimePercent_Priv:                            \n"
                "jr _MPU_ulTaskGetRunTimePercentImpl                          \n"
                "                                                             \n"
                "MPU_ulTaskGetRunTimePercent_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_ulTaskGetRunTimePercent )
                " \n"
                "                                                             \n"
                "jmp     [lp]                                                 \n"
            );
        }

    #endif /* if ( configGENERATE_RUN_TIME_STATS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( ( configGENERATE_RUN_TIME_STATS == 1 ) && ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) )

        FREERTOS_NAKED_FUNCTION configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetIdleRunTimePercent( void );

/* Route ulTaskGetIdleRunTimePercent through MPU Wrapper V2. */
        configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetIdleRunTimePercent( void )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                    \n"
                "stsr    5, r6, 0                                                 \n"
                "shr     30, r6                                                   \n"
                "andi    1, r6, r6                                                \n"
                "popsp   r6-r6                                                    \n"
                "bnz MPU_ulTaskGetIdleRunTimePercent_Unpriv                       \n"
                "                                                                 \n"
                "MPU_ulTaskGetIdleRunTimePercent_Priv:                            \n"
                "jr _MPU_ulTaskGetIdleRunTimePercentImpl                          \n"
                "                                                                 \n"
                "MPU_ulTaskGetIdleRunTimePercent_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_ulTaskGetIdleRunTimePercent )
                " \n"
                "                                                                 \n"
                "jmp     [lp]                                                     \n"
            );
        }

    #endif /* if ( ( configGENERATE_RUN_TIME_STATS == 1 ) && ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) ) */
/*-----------------------------------------------------------*/

    #if ( ( configGENERATE_RUN_TIME_STATS == 1 ) && ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) )

        FREERTOS_NAKED_FUNCTION configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetIdleRunTimeCounter( void );

/* Route ulTaskGetIdleRunTimeCounter through MPU Wrapper V2. */
        configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetIdleRunTimeCounter( void )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                    \n"
                "stsr    5, r6, 0                                                 \n"
                "shr     30, r6                                                   \n"
                "andi    1, r6, r6                                                \n"
                "popsp   r6-r6                                                    \n"
                "bnz MPU_ulTaskGetIdleRunTimeCounter_Unpriv                       \n"
                "                                                                 \n"
                "MPU_ulTaskGetIdleRunTimeCounter_Priv:                            \n"
                "jr _MPU_ulTaskGetIdleRunTimeCounterImpl                          \n"
                "                                                                 \n"
                "MPU_ulTaskGetIdleRunTimeCounter_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_ulTaskGetIdleRunTimeCounter )
                " \n"
                "                                                                 \n"
                "jmp     [lp]                                                     \n"
            );
        }

    #endif /* if ( ( configGENERATE_RUN_TIME_STATS == 1 ) && ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_APPLICATION_TASK_TAG == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTaskSetApplicationTaskTag( TaskHandle_t xTask,
                                                                     TaskHookFunction_t pxHookFunction );

/* Route vTaskSetApplicationTaskTag through MPU Wrapper V2. */
        void MPU_vTaskSetApplicationTaskTag( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask,
                                             FREERTOS_UNUSED_PARAMETER TaskHookFunction_t pxHookFunction )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                   \n"
                "stsr    5, r6, 0                                                \n"
                "shr     30, r6                                                  \n"
                "andi    1, r6, r6                                               \n"
                "popsp   r6-r6                                                   \n"
                "bnz MPU_vTaskSetApplicationTaskTag_Unpriv                       \n"
                "                                                                \n"
                "MPU_vTaskSetApplicationTaskTag_Priv:                            \n"
                "jr _MPU_vTaskSetApplicationTaskTagImpl                          \n"
                "                                                                \n"
                "MPU_vTaskSetApplicationTaskTag_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_vTaskSetApplicationTaskTag )
                " \n"
                "                                                                \n"
                "jmp     [lp]                                                    \n"
            );
        }

    #endif /* if ( configUSE_APPLICATION_TASK_TAG == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_APPLICATION_TASK_TAG == 1 )
        FREERTOS_NAKED_FUNCTION TaskHookFunction_t MPU_xTaskGetApplicationTaskTag( TaskHandle_t xTask );

/* Route xTaskGetApplicationTaskTag through MPU Wrapper V2. */
        TaskHookFunction_t MPU_xTaskGetApplicationTaskTag( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                   \n"
                "stsr    5, r6, 0                                                \n"
                "shr     30, r6                                                  \n"
                "andi    1, r6, r6                                               \n"
                "popsp   r6-r6                                                   \n"
                "bnz MPU_xTaskGetApplicationTaskTag_Unpriv                       \n"
                "                                                                \n"
                "MPU_xTaskGetApplicationTaskTag_Priv:                            \n"
                "jr _MPU_xTaskGetApplicationTaskTagImpl                          \n"
                "                                                                \n"
                "MPU_xTaskGetApplicationTaskTag_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTaskGetApplicationTaskTag )
                " \n"
                "                                                                \n"
                "jmp     [lp]                                                    \n"
            );
        }

    #endif /* if ( configUSE_APPLICATION_TASK_TAG == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configNUM_THREAD_LOCAL_STORAGE_POINTERS != 0 )
        FREERTOS_NAKED_FUNCTION void MPU_vTaskSetThreadLocalStoragePointer( TaskHandle_t xTaskToSet,
                                                                            BaseType_t xIndex,
                                                                            void * pvValue );

/* Route vTaskSetThreadLocalStoragePointer through MPU Wrapper V2. */
        void MPU_vTaskSetThreadLocalStoragePointer( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTaskToSet,
                                                    FREERTOS_UNUSED_PARAMETER BaseType_t xIndex,
                                                    FREERTOS_UNUSED_PARAMETER void * pvValue )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                          \n"
                "stsr    5, r6, 0                                                       \n"
                "shr     30, r6                                                         \n"
                "andi    1, r6, r6                                                      \n"
                "popsp   r6-r6                                                          \n"
                "bnz MPU_vTaskSetThreadLocalStoragePointer_Unpriv                       \n"
                "                                                                       \n"
                "MPU_vTaskSetThreadLocalStoragePointer_Priv:                            \n"
                "jr _MPU_vTaskSetThreadLocalStoragePointerImpl                          \n"
                "                                                                       \n"
                "MPU_vTaskSetThreadLocalStoragePointer_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_vTaskSetThreadLocalStoragePointer )
                " \n"
                "                                                                       \n"
                "jmp     [lp]                                                           \n"
            );
        }

    #endif /* if ( configNUM_THREAD_LOCAL_STORAGE_POINTERS != 0 ) */
/*-----------------------------------------------------------*/

    #if ( configNUM_THREAD_LOCAL_STORAGE_POINTERS != 0 )
        FREERTOS_NAKED_FUNCTION void * MPU_pvTaskGetThreadLocalStoragePointer( TaskHandle_t xTaskToQuery,
                                                                               BaseType_t xIndex );

/* Route pvTaskGetThreadLocalStoragePointer through MPU Wrapper V2. */
        void * MPU_pvTaskGetThreadLocalStoragePointer( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTaskToQuery,
                                                       FREERTOS_UNUSED_PARAMETER BaseType_t xIndex )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                           \n"
                "stsr    5, r6, 0                                                        \n"
                "shr     30, r6                                                          \n"
                "andi    1, r6, r6                                                       \n"
                "popsp   r6-r6                                                           \n"
                "bnz MPU_pvTaskGetThreadLocalStoragePointer_Unpriv                       \n"
                "                                                                        \n"
                "MPU_pvTaskGetThreadLocalStoragePointer_Priv:                            \n"
                "jr _MPU_pvTaskGetThreadLocalStoragePointerImpl                          \n"
                "                                                                        \n"
                "MPU_pvTaskGetThreadLocalStoragePointer_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_pvTaskGetThreadLocalStoragePointer )
                " \n"
                "                                                                        \n"
                "jmp     [lp]                                                            \n"
            );
        }

    #endif /* if ( configNUM_THREAD_LOCAL_STORAGE_POINTERS != 0 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TRACE_FACILITY == 1 )
        FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxTaskGetSystemState( TaskStatus_t * const pxTaskStatusArray,
                                                                      const UBaseType_t uxArraySize,
                                                                      configRUN_TIME_COUNTER_TYPE * const pulTotalRunTime );

/* Route uxTaskGetSystemState through MPU Wrapper V2. */
        UBaseType_t MPU_uxTaskGetSystemState( FREERTOS_UNUSED_PARAMETER TaskStatus_t * const pxTaskStatusArray,
                                              FREERTOS_UNUSED_PARAMETER const UBaseType_t uxArraySize,
                                              FREERTOS_UNUSED_PARAMETER configRUN_TIME_COUNTER_TYPE * const pulTotalRunTime )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                             \n"
                "stsr    5, r6, 0                                          \n"
                "shr     30, r6                                            \n"
                "andi    1, r6, r6                                         \n"
                "popsp   r6-r6                                             \n"
                "bnz MPU_uxTaskGetSystemState_Unpriv                       \n"
                "                                                          \n"
                "MPU_uxTaskGetSystemState_Priv:                            \n"
                "jr _MPU_uxTaskGetSystemStateImpl                          \n"
                "                                                          \n"
                "MPU_uxTaskGetSystemState_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_uxTaskGetSystemState )
                " \n"
                "                                                          \n"
                "jmp     [lp]                                              \n"
            );
        }

    #endif /* if ( configUSE_TRACE_FACILITY == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_uxTaskGetStackHighWaterMark == 1 )
        FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxTaskGetStackHighWaterMark( TaskHandle_t xTask );

/* Route uxTaskGetStackHighWaterMark through MPU Wrapper V2. */
        UBaseType_t MPU_uxTaskGetStackHighWaterMark( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                    \n"
                "stsr    5, r6, 0                                                 \n"
                "shr     30, r6                                                   \n"
                "andi    1, r6, r6                                                \n"
                "popsp   r6-r6                                                    \n"
                "bnz MPU_uxTaskGetStackHighWaterMark_Unpriv                       \n"
                "                                                                 \n"
                "MPU_uxTaskGetStackHighWaterMark_Priv:                            \n"
                "jr _MPU_uxTaskGetStackHighWaterMarkImpl                          \n"
                "                                                                 \n"
                "MPU_uxTaskGetStackHighWaterMark_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_uxTaskGetStackHighWaterMark )
                " \n"
                "                                                                 \n"
                "jmp     [lp]                                                     \n"
            );
        }

    #endif /* if ( INCLUDE_uxTaskGetStackHighWaterMark == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_uxTaskGetStackHighWaterMark2 == 1 )
        FREERTOS_NAKED_FUNCTION configSTACK_DEPTH_TYPE MPU_uxTaskGetStackHighWaterMark2( TaskHandle_t xTask );

/* Route uxTaskGetStackHighWaterMark2 through MPU Wrapper V2. */
        configSTACK_DEPTH_TYPE MPU_uxTaskGetStackHighWaterMark2( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                     \n"
                "stsr    5, r6, 0                                                  \n"
                "shr     30, r6                                                    \n"
                "andi    1, r6, r6                                                 \n"
                "popsp   r6-r6                                                     \n"
                "bnz MPU_uxTaskGetStackHighWaterMark2_Unpriv                       \n"
                "                                                                  \n"
                "MPU_uxTaskGetStackHighWaterMark2_Priv:                            \n"
                "jr _MPU_uxTaskGetStackHighWaterMark2Impl                          \n"
                "                                                                  \n"
                "MPU_uxTaskGetStackHighWaterMark2_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_uxTaskGetStackHighWaterMark2 )
                " \n"
                "                                                                  \n"
                "jmp     [lp]                                                      \n"
            );
        }

    #endif /* if ( INCLUDE_uxTaskGetStackHighWaterMark2 == 1 ) */
/*-----------------------------------------------------------*/

    #if ( ( INCLUDE_xTaskGetCurrentTaskHandle == 1 ) || ( configUSE_MUTEXES == 1 ) )
        FREERTOS_NAKED_FUNCTION TaskHandle_t MPU_xTaskGetCurrentTaskHandle( void );

/* Route xTaskGetCurrentTaskHandle through MPU Wrapper V2. */
        TaskHandle_t MPU_xTaskGetCurrentTaskHandle( void )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                  \n"
                "stsr    5, r6, 0                                               \n"
                "shr     30, r6                                                 \n"
                "andi    1, r6, r6                                              \n"
                "popsp   r6-r6                                                  \n"
                "bnz MPU_xTaskGetCurrentTaskHandle_Unpriv                       \n"
                "                                                               \n"
                "MPU_xTaskGetCurrentTaskHandle_Priv:                            \n"
                "jr _MPU_xTaskGetCurrentTaskHandleImpl                          \n"
                "                                                               \n"
                "MPU_xTaskGetCurrentTaskHandle_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTaskGetCurrentTaskHandle )
                " \n"
                "                                                               \n"
                "jmp     [lp]                                                   \n"
            );
        }

    #endif /* if ( ( INCLUDE_xTaskGetCurrentTaskHandle == 1 ) || ( configUSE_MUTEXES == 1 ) ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_xTaskGetSchedulerState == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskGetSchedulerState( void );

/* Route xTaskGetSchedulerState through MPU Wrapper V2. */
        BaseType_t MPU_xTaskGetSchedulerState( void )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                               \n"
                "stsr    5, r6, 0                                            \n"
                "shr     30, r6                                              \n"
                "andi    1, r6, r6                                           \n"
                "popsp   r6-r6                                               \n"
                "bnz MPU_xTaskGetSchedulerState_Unpriv                       \n"
                "                                                            \n"
                "MPU_xTaskGetSchedulerState_Priv:                            \n"
                "jr _MPU_xTaskGetSchedulerStateImpl                          \n"
                "                                                            \n"
                "MPU_xTaskGetSchedulerState_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTaskGetSchedulerState )
                " \n"
                "                                                            \n"
                "jmp     [lp]                                                \n"
            );
        }

    #endif /* if ( INCLUDE_xTaskGetSchedulerState == 1 ) */
/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION void MPU_vTaskSetTimeOutState( TimeOut_t * const pxTimeOut );

/* Route vTaskSetTimeOutState through MPU Wrapper V2. */
    void MPU_vTaskSetTimeOutState( FREERTOS_UNUSED_PARAMETER TimeOut_t * const pxTimeOut )
    {
        /* Read PSW.UM to identify the current execution mode. */
        __asm__ volatile
        (
            "pushsp  r6-r6                                             \n"
            "stsr    5, r6, 0                                          \n"
            "shr     30, r6                                            \n"
            "andi    1, r6, r6                                         \n"
            "popsp   r6-r6                                             \n"
            "bnz MPU_vTaskSetTimeOutState_Unpriv                       \n"
            "                                                          \n"
            "MPU_vTaskSetTimeOutState_Priv:                            \n"
            "jr _MPU_vTaskSetTimeOutStateImpl                          \n"
            "                                                          \n"
            "MPU_vTaskSetTimeOutState_Unpriv:                          \n"
            "syscall " portSTRINGIFY( SYSTEM_CALL_vTaskSetTimeOutState )
            " \n"
            "                                                          \n"
            "jmp     [lp]                                              \n"
        );
    }

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskCheckForTimeOut( TimeOut_t * const pxTimeOut,
                                                                 TickType_t * const pxTicksToWait );

/* Route xTaskCheckForTimeOut through MPU Wrapper V2. */
    BaseType_t MPU_xTaskCheckForTimeOut( FREERTOS_UNUSED_PARAMETER TimeOut_t * const pxTimeOut,
                                         FREERTOS_UNUSED_PARAMETER TickType_t * const pxTicksToWait )
    {
        /* Read PSW.UM to identify the current execution mode. */
        __asm__ volatile
        (
            "pushsp  r6-r6                                             \n"
            "stsr    5, r6, 0                                          \n"
            "shr     30, r6                                            \n"
            "andi    1, r6, r6                                         \n"
            "popsp   r6-r6                                             \n"
            "bnz MPU_xTaskCheckForTimeOut_Unpriv                       \n"
            "                                                          \n"
            "MPU_xTaskCheckForTimeOut_Priv:                            \n"
            "jr _MPU_xTaskCheckForTimeOutImpl                          \n"
            "                                                          \n"
            "MPU_xTaskCheckForTimeOut_Unpriv:                          \n"
            "syscall " portSTRINGIFY( SYSTEM_CALL_xTaskCheckForTimeOut )
            " \n"
            "                                                          \n"
            "jmp     [lp]                                              \n"
        );
    }

/*-----------------------------------------------------------*/

    #if ( configUSE_TASK_NOTIFICATIONS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskGenericNotifyEntry( const xTaskGenericNotifyParams_t * pxParams );

/* Route xTaskGenericNotifyEntry through MPU Wrapper V2. */
        BaseType_t MPU_xTaskGenericNotifyEntry( FREERTOS_UNUSED_PARAMETER const xTaskGenericNotifyParams_t * pxParams )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                           \n"
                "stsr    5, r6, 0                                        \n"
                "shr     30, r6                                          \n"
                "andi    1, r6, r6                                       \n"
                "popsp   r6-r6                                           \n"
                "bnz MPU_xTaskGenericNotifyEntry_Unpriv                  \n"
                "                                                        \n"
                "MPU_xTaskGenericNotifyEntry_Priv:                       \n"
                "jr _MPU_xTaskGenericNotifyImpl                          \n"
                "                                                        \n"
                "MPU_xTaskGenericNotifyEntry_Unpriv:                     \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTaskGenericNotify )
                " \n"
                "                                                        \n"
                "jmp     [lp]                                            \n"
            );
        }

    #endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TASK_NOTIFICATIONS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskGenericNotifyWaitEntry( const xTaskGenericNotifyWaitParams_t * pxParams );

/* Route xTaskGenericNotifyWaitEntry through MPU Wrapper V2. */
        BaseType_t MPU_xTaskGenericNotifyWaitEntry( FREERTOS_UNUSED_PARAMETER const xTaskGenericNotifyWaitParams_t * pxParams )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                               \n"
                "stsr    5, r6, 0                                            \n"
                "shr     30, r6                                              \n"
                "andi    1, r6, r6                                           \n"
                "popsp   r6-r6                                               \n"
                "bnz MPU_xTaskGenericNotifyWaitEntry_Unpriv                  \n"
                "                                                            \n"
                "MPU_xTaskGenericNotifyWaitEntry_Priv:                       \n"
                "jr _MPU_xTaskGenericNotifyWaitImpl                          \n"
                "                                                            \n"
                "MPU_xTaskGenericNotifyWaitEntry_Unpriv:                     \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTaskGenericNotifyWait )
                " \n"
                "                                                            \n"
                "jmp     [lp]                                                \n"
            );
        }

    #endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TASK_NOTIFICATIONS == 1 )
        FREERTOS_NAKED_FUNCTION uint32_t MPU_ulTaskGenericNotifyTake( UBaseType_t uxIndexToWaitOn,
                                                                      BaseType_t xClearCountOnExit,
                                                                      TickType_t xTicksToWait );

/* Route ulTaskGenericNotifyTake through MPU Wrapper V2. */
        uint32_t MPU_ulTaskGenericNotifyTake( FREERTOS_UNUSED_PARAMETER UBaseType_t uxIndexToWaitOn,
                                              FREERTOS_UNUSED_PARAMETER BaseType_t xClearCountOnExit,
                                              FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                \n"
                "stsr    5, r6, 0                                             \n"
                "shr     30, r6                                               \n"
                "andi    1, r6, r6                                            \n"
                "popsp   r6-r6                                                \n"
                "bnz MPU_ulTaskGenericNotifyTake_Unpriv                       \n"
                "                                                             \n"
                "MPU_ulTaskGenericNotifyTake_Priv:                            \n"
                "jr _MPU_ulTaskGenericNotifyTakeImpl                          \n"
                "                                                             \n"
                "MPU_ulTaskGenericNotifyTake_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_ulTaskGenericNotifyTake )
                " \n"
                "                                                             \n"
                "jmp     [lp]                                                 \n"
            );
        }

    #endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TASK_NOTIFICATIONS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskGenericNotifyStateClear( TaskHandle_t xTask,
                                                                             UBaseType_t uxIndexToClear );

/* Route xTaskGenericNotifyStateClear through MPU Wrapper V2. */
        BaseType_t MPU_xTaskGenericNotifyStateClear( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask,
                                                     FREERTOS_UNUSED_PARAMETER UBaseType_t uxIndexToClear )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                     \n"
                "stsr    5, r6, 0                                                  \n"
                "shr     30, r6                                                    \n"
                "andi    1, r6, r6                                                 \n"
                "popsp   r6-r6                                                     \n"
                "bnz MPU_xTaskGenericNotifyStateClear_Unpriv                       \n"
                "                                                                  \n"
                "MPU_xTaskGenericNotifyStateClear_Priv:                            \n"
                "jr _MPU_xTaskGenericNotifyStateClearImpl                          \n"
                "                                                                  \n"
                "MPU_xTaskGenericNotifyStateClear_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTaskGenericNotifyStateClear )
                " \n"
                "                                                                  \n"
                "jmp     [lp]                                                      \n"
            );
        }

    #endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TASK_NOTIFICATIONS == 1 )
        FREERTOS_NAKED_FUNCTION uint32_t MPU_ulTaskGenericNotifyValueClear( TaskHandle_t xTask,
                                                                            UBaseType_t uxIndexToClear,
                                                                            uint32_t ulBitsToClear );

/* Route ulTaskGenericNotifyValueClear through MPU Wrapper V2. */
        uint32_t MPU_ulTaskGenericNotifyValueClear( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask,
                                                    FREERTOS_UNUSED_PARAMETER UBaseType_t uxIndexToClear,
                                                    FREERTOS_UNUSED_PARAMETER uint32_t ulBitsToClear )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                      \n"
                "stsr    5, r6, 0                                                   \n"
                "shr     30, r6                                                     \n"
                "andi    1, r6, r6                                                  \n"
                "popsp   r6-r6                                                      \n"
                "bnz MPU_ulTaskGenericNotifyValueClear_Unpriv                       \n"
                "                                                                   \n"
                "MPU_ulTaskGenericNotifyValueClear_Priv:                            \n"
                "jr _MPU_ulTaskGenericNotifyValueClearImpl                          \n"
                "                                                                   \n"
                "MPU_ulTaskGenericNotifyValueClear_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_ulTaskGenericNotifyValueClear )
                " \n"
                "                                                                   \n"
                "jmp     [lp]                                                       \n"
            );
        }

    #endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */
/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueueGenericSend( QueueHandle_t xQueue,
                                                              const void * const pvItemToQueue,
                                                              TickType_t xTicksToWait,
                                                              const BaseType_t xCopyPosition );

/* Route xQueueGenericSend through MPU Wrapper V2. */
    BaseType_t MPU_xQueueGenericSend( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue,
                                      FREERTOS_UNUSED_PARAMETER const void * const pvItemToQueue,
                                      FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait,
                                      FREERTOS_UNUSED_PARAMETER const BaseType_t xCopyPosition )
    {
        /* Read PSW.UM to identify the current execution mode. */
        __asm__ volatile
        (
            "pushsp  r6-r6                                          \n"
            "stsr    5, r6, 0                                       \n"
            "shr     30, r6                                         \n"
            "andi    1, r6, r6                                      \n"
            "popsp   r6-r6                                          \n"
            "bnz MPU_xQueueGenericSend_Unpriv                       \n"
            "                                                       \n"
            "MPU_xQueueGenericSend_Priv:                            \n"
            "jr _MPU_xQueueGenericSendImpl                          \n"
            "                                                       \n"
            "MPU_xQueueGenericSend_Unpriv:                          \n"
            "syscall " portSTRINGIFY( SYSTEM_CALL_xQueueGenericSend )
            " \n"
            "                                                       \n"
            "jmp     [lp]                                           \n"
        );
    }

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxQueueMessagesWaiting( const QueueHandle_t xQueue );

/* Route uxQueueMessagesWaiting through MPU Wrapper V2. */
    UBaseType_t MPU_uxQueueMessagesWaiting( FREERTOS_UNUSED_PARAMETER const QueueHandle_t xQueue )
    {
        /* Read PSW.UM to identify the current execution mode. */
        __asm__ volatile
        (
            "pushsp  r6-r6                                               \n"
            "stsr    5, r6, 0                                            \n"
            "shr     30, r6                                              \n"
            "andi    1, r6, r6                                           \n"
            "popsp   r6-r6                                               \n"
            "bnz MPU_uxQueueMessagesWaiting_Unpriv                       \n"
            "                                                            \n"
            "MPU_uxQueueMessagesWaiting_Priv:                            \n"
            "jr _MPU_uxQueueMessagesWaitingImpl                          \n"
            "                                                            \n"
            "MPU_uxQueueMessagesWaiting_Unpriv:                          \n"
            "syscall " portSTRINGIFY( SYSTEM_CALL_uxQueueMessagesWaiting )
            " \n"
            "                                                            \n"
            "jmp     [lp]                                                \n"
        );
    }

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxQueueSpacesAvailable( const QueueHandle_t xQueue );

/* Route uxQueueSpacesAvailable through MPU Wrapper V2. */
    UBaseType_t MPU_uxQueueSpacesAvailable( FREERTOS_UNUSED_PARAMETER const QueueHandle_t xQueue )
    {
        /* Read PSW.UM to identify the current execution mode. */
        __asm__ volatile
        (
            "pushsp  r6-r6                                               \n"
            "stsr    5, r6, 0                                            \n"
            "shr     30, r6                                              \n"
            "andi    1, r6, r6                                           \n"
            "popsp   r6-r6                                               \n"
            "bnz MPU_uxQueueSpacesAvailable_Unpriv                       \n"
            "                                                            \n"
            "MPU_uxQueueSpacesAvailable_Priv:                            \n"
            "jr _MPU_uxQueueSpacesAvailableImpl                          \n"
            "                                                            \n"
            "MPU_uxQueueSpacesAvailable_Unpriv:                          \n"
            "syscall " portSTRINGIFY( SYSTEM_CALL_uxQueueSpacesAvailable )
            " \n"
            "                                                            \n"
            "jmp     [lp]                                                \n"
        );
    }

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueueReceive( QueueHandle_t xQueue,
                                                          void * const pvBuffer,
                                                          TickType_t xTicksToWait );

/* Route xQueueReceive through MPU Wrapper V2. */
    BaseType_t MPU_xQueueReceive( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue,
                                  FREERTOS_UNUSED_PARAMETER void * const pvBuffer,
                                  FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
    {
        /* Read PSW.UM to identify the current execution mode. */
        __asm__ volatile
        (
            "pushsp  r6-r6                                      \n"
            "stsr    5, r6, 0                                   \n"
            "shr     30, r6                                     \n"
            "andi    1, r6, r6                                  \n"
            "popsp   r6-r6                                      \n"
            "bnz MPU_xQueueReceive_Unpriv                       \n"
            "                                                   \n"
            "MPU_xQueueReceive_Priv:                            \n"
            "jr _MPU_xQueueReceiveImpl                          \n"
            "                                                   \n"
            "MPU_xQueueReceive_Unpriv:                          \n"
            "syscall " portSTRINGIFY( SYSTEM_CALL_xQueueReceive )
            " \n"
            "                                                   \n"
            "jmp     [lp]                                       \n"
        );
    }

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueuePeek( QueueHandle_t xQueue,
                                                       void * const pvBuffer,
                                                       TickType_t xTicksToWait );

/* Route xQueuePeek through MPU Wrapper V2. */
    BaseType_t MPU_xQueuePeek( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue,
                               FREERTOS_UNUSED_PARAMETER void * const pvBuffer,
                               FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
    {
        /* Read PSW.UM to identify the current execution mode. */
        __asm__ volatile
        (
            "pushsp  r6-r6                                   \n"
            "stsr    5, r6, 0                                \n"
            "shr     30, r6                                  \n"
            "andi    1, r6, r6                               \n"
            "popsp   r6-r6                                   \n"
            "bnz MPU_xQueuePeek_Unpriv                       \n"
            "                                                \n"
            "MPU_xQueuePeek_Priv:                            \n"
            "jr _MPU_xQueuePeekImpl                          \n"
            "                                                \n"
            "MPU_xQueuePeek_Unpriv:                          \n"
            "syscall " portSTRINGIFY( SYSTEM_CALL_xQueuePeek )
            " \n"
            "                                                \n"
            "jmp     [lp]                                    \n"
        );
    }

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueueSemaphoreTake( QueueHandle_t xQueue,
                                                                TickType_t xTicksToWait );

/* Route xQueueSemaphoreTake through MPU Wrapper V2. */
    BaseType_t MPU_xQueueSemaphoreTake( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue,
                                        FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
    {
        /* Read PSW.UM to identify the current execution mode. */
        __asm__ volatile
        (
            "pushsp  r6-r6                                            \n"
            "stsr    5, r6, 0                                         \n"
            "shr     30, r6                                           \n"
            "andi    1, r6, r6                                        \n"
            "popsp   r6-r6                                            \n"
            "bnz MPU_xQueueSemaphoreTake_Unpriv                       \n"
            "                                                         \n"
            "MPU_xQueueSemaphoreTake_Priv:                            \n"
            "jr _MPU_xQueueSemaphoreTakeImpl                          \n"
            "                                                         \n"
            "MPU_xQueueSemaphoreTake_Unpriv:                          \n"
            "syscall " portSTRINGIFY( SYSTEM_CALL_xQueueSemaphoreTake )
            " \n"
            "                                                         \n"
            "jmp     [lp]                                             \n"
        );
    }

/*-----------------------------------------------------------*/

    #if ( ( configUSE_MUTEXES == 1 ) && ( INCLUDE_xSemaphoreGetMutexHolder == 1 ) )
        FREERTOS_NAKED_FUNCTION TaskHandle_t MPU_xQueueGetMutexHolder( QueueHandle_t xSemaphore );

/* Route xQueueGetMutexHolder through MPU Wrapper V2. */
        TaskHandle_t MPU_xQueueGetMutexHolder( FREERTOS_UNUSED_PARAMETER QueueHandle_t xSemaphore )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                             \n"
                "stsr    5, r6, 0                                          \n"
                "shr     30, r6                                            \n"
                "andi    1, r6, r6                                         \n"
                "popsp   r6-r6                                             \n"
                "bnz MPU_xQueueGetMutexHolder_Unpriv                       \n"
                "                                                          \n"
                "MPU_xQueueGetMutexHolder_Priv:                            \n"
                "jr _MPU_xQueueGetMutexHolderImpl                          \n"
                "                                                          \n"
                "MPU_xQueueGetMutexHolder_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xQueueGetMutexHolder )
                " \n"
                "                                                          \n"
                "jmp     [lp]                                              \n"
            );
        }

    #endif /* if ( ( configUSE_MUTEXES == 1 ) && ( INCLUDE_xSemaphoreGetMutexHolder == 1 ) ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_RECURSIVE_MUTEXES == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueueTakeMutexRecursive( QueueHandle_t xMutex,
                                                                         TickType_t xTicksToWait );

/* Route xQueueTakeMutexRecursive through MPU Wrapper V2. */
        BaseType_t MPU_xQueueTakeMutexRecursive( FREERTOS_UNUSED_PARAMETER QueueHandle_t xMutex,
                                                 FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                 \n"
                "stsr    5, r6, 0                                              \n"
                "shr     30, r6                                                \n"
                "andi    1, r6, r6                                             \n"
                "popsp   r6-r6                                                 \n"
                "bnz MPU_xQueueTakeMutexRecursive_Unpriv                       \n"
                "                                                              \n"
                "MPU_xQueueTakeMutexRecursive_Priv:                            \n"
                "jr _MPU_xQueueTakeMutexRecursiveImpl                          \n"
                "                                                              \n"
                "MPU_xQueueTakeMutexRecursive_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xQueueTakeMutexRecursive )
                " \n"
                "                                                              \n"
                "jmp     [lp]                                                  \n"
            );
        }

    #endif /* if ( configUSE_RECURSIVE_MUTEXES == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_RECURSIVE_MUTEXES == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueueGiveMutexRecursive( QueueHandle_t xMutex );

/* Route xQueueGiveMutexRecursive through MPU Wrapper V2. */
        BaseType_t MPU_xQueueGiveMutexRecursive( FREERTOS_UNUSED_PARAMETER QueueHandle_t xMutex )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                 \n"
                "stsr    5, r6, 0                                              \n"
                "shr     30, r6                                                \n"
                "andi    1, r6, r6                                             \n"
                "popsp   r6-r6                                                 \n"
                "bnz MPU_xQueueGiveMutexRecursive_Unpriv                       \n"
                "                                                              \n"
                "MPU_xQueueGiveMutexRecursive_Priv:                            \n"
                "jr _MPU_xQueueGiveMutexRecursiveImpl                          \n"
                "                                                              \n"
                "MPU_xQueueGiveMutexRecursive_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xQueueGiveMutexRecursive )
                " \n"
                "                                                              \n"
                "jmp     [lp]                                                  \n"
            );
        }

    #endif /* if ( configUSE_RECURSIVE_MUTEXES == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_QUEUE_SETS == 1 )
        FREERTOS_NAKED_FUNCTION QueueSetMemberHandle_t MPU_xQueueSelectFromSet( QueueSetHandle_t xQueueSet,
                                                                                const TickType_t xTicksToWait );

/* Route xQueueSelectFromSet through MPU Wrapper V2. */
        QueueSetMemberHandle_t MPU_xQueueSelectFromSet( FREERTOS_UNUSED_PARAMETER QueueSetHandle_t xQueueSet,
                                                        FREERTOS_UNUSED_PARAMETER const TickType_t xTicksToWait )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                            \n"
                "stsr    5, r6, 0                                         \n"
                "shr     30, r6                                           \n"
                "andi    1, r6, r6                                        \n"
                "popsp   r6-r6                                            \n"
                "bnz MPU_xQueueSelectFromSet_Unpriv                       \n"
                "                                                         \n"
                "MPU_xQueueSelectFromSet_Priv:                            \n"
                "jr _MPU_xQueueSelectFromSetImpl                          \n"
                "                                                         \n"
                "MPU_xQueueSelectFromSet_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xQueueSelectFromSet )
                " \n"
                "                                                         \n"
                "jmp     [lp]                                             \n"
            );
        }

    #endif /* if ( configUSE_QUEUE_SETS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_QUEUE_SETS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueueAddToSet( QueueSetMemberHandle_t xQueueOrSemaphore,
                                                               QueueSetHandle_t xQueueSet );

/* Route xQueueAddToSet through MPU Wrapper V2. */
        BaseType_t MPU_xQueueAddToSet( FREERTOS_UNUSED_PARAMETER QueueSetMemberHandle_t xQueueOrSemaphore,
                                       FREERTOS_UNUSED_PARAMETER QueueSetHandle_t xQueueSet )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                       \n"
                "stsr    5, r6, 0                                    \n"
                "shr     30, r6                                      \n"
                "andi    1, r6, r6                                   \n"
                "popsp   r6-r6                                       \n"
                "bnz MPU_xQueueAddToSet_Unpriv                       \n"
                "                                                    \n"
                "MPU_xQueueAddToSet_Priv:                            \n"
                "jr _MPU_xQueueAddToSetImpl                          \n"
                "                                                    \n"
                "MPU_xQueueAddToSet_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xQueueAddToSet )
                " \n"
                "                                                    \n"
                "jmp     [lp]                                        \n"
            );
        }

    #endif /* if ( configUSE_QUEUE_SETS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configQUEUE_REGISTRY_SIZE > 0 )
        FREERTOS_NAKED_FUNCTION void MPU_vQueueAddToRegistry( QueueHandle_t xQueue,
                                                              const char * pcName );

/* Route vQueueAddToRegistry through MPU Wrapper V2. */
        void MPU_vQueueAddToRegistry( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue,
                                      FREERTOS_UNUSED_PARAMETER const char * pcName )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                            \n"
                "stsr    5, r6, 0                                         \n"
                "shr     30, r6                                           \n"
                "andi    1, r6, r6                                        \n"
                "popsp   r6-r6                                            \n"
                "bnz MPU_vQueueAddToRegistry_Unpriv                       \n"
                "                                                         \n"
                "MPU_vQueueAddToRegistry_Priv:                            \n"
                "jr _MPU_vQueueAddToRegistryImpl                          \n"
                "                                                         \n"
                "MPU_vQueueAddToRegistry_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_vQueueAddToRegistry )
                " \n"
                "                                                         \n"
                "jmp     [lp]                                             \n"
            );
        }

    #endif /* if ( configQUEUE_REGISTRY_SIZE > 0 ) */
/*-----------------------------------------------------------*/

    #if ( configQUEUE_REGISTRY_SIZE > 0 )
        FREERTOS_NAKED_FUNCTION void MPU_vQueueUnregisterQueue( QueueHandle_t xQueue );

/* Route vQueueUnregisterQueue through MPU Wrapper V2. */
        void MPU_vQueueUnregisterQueue( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                              \n"
                "stsr    5, r6, 0                                           \n"
                "shr     30, r6                                             \n"
                "andi    1, r6, r6                                          \n"
                "popsp   r6-r6                                              \n"
                "bnz MPU_vQueueUnregisterQueue_Unpriv                       \n"
                "                                                           \n"
                "MPU_vQueueUnregisterQueue_Priv:                            \n"
                "jr _MPU_vQueueUnregisterQueueImpl                          \n"
                "                                                           \n"
                "MPU_vQueueUnregisterQueue_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_vQueueUnregisterQueue )
                " \n"
                "                                                           \n"
                "jmp     [lp]                                               \n"
            );
        }

    #endif /* if ( configQUEUE_REGISTRY_SIZE > 0 ) */
/*-----------------------------------------------------------*/

    #if ( configQUEUE_REGISTRY_SIZE > 0 )
        FREERTOS_NAKED_FUNCTION const char * MPU_pcQueueGetName( QueueHandle_t xQueue );

/* Route pcQueueGetName through MPU Wrapper V2. */
        const char * MPU_pcQueueGetName( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                       \n"
                "stsr    5, r6, 0                                    \n"
                "shr     30, r6                                      \n"
                "andi    1, r6, r6                                   \n"
                "popsp   r6-r6                                       \n"
                "bnz MPU_pcQueueGetName_Unpriv                       \n"
                "                                                    \n"
                "MPU_pcQueueGetName_Priv:                            \n"
                "jr _MPU_pcQueueGetNameImpl                          \n"
                "                                                    \n"
                "MPU_pcQueueGetName_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_pcQueueGetName )
                " \n"
                "                                                    \n"
                "jmp     [lp]                                        \n"
            );
        }

    #endif /* if ( configQUEUE_REGISTRY_SIZE > 0 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION void * MPU_pvTimerGetTimerID( const TimerHandle_t xTimer );

/* Route pvTimerGetTimerID through MPU Wrapper V2. */
        void * MPU_pvTimerGetTimerID( FREERTOS_UNUSED_PARAMETER const TimerHandle_t xTimer )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                          \n"
                "stsr    5, r6, 0                                       \n"
                "shr     30, r6                                         \n"
                "andi    1, r6, r6                                      \n"
                "popsp   r6-r6                                          \n"
                "bnz MPU_pvTimerGetTimerID_Unpriv                       \n"
                "                                                       \n"
                "MPU_pvTimerGetTimerID_Priv:                            \n"
                "jr _MPU_pvTimerGetTimerIDImpl                          \n"
                "                                                       \n"
                "MPU_pvTimerGetTimerID_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_pvTimerGetTimerID )
                " \n"
                "                                                       \n"
                "jmp     [lp]                                           \n"
            );
        }

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTimerSetTimerID( TimerHandle_t xTimer,
                                                           void * pvNewID );

/* Route vTimerSetTimerID through MPU Wrapper V2. */
        void MPU_vTimerSetTimerID( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer,
                                   FREERTOS_UNUSED_PARAMETER void * pvNewID )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                         \n"
                "stsr    5, r6, 0                                      \n"
                "shr     30, r6                                        \n"
                "andi    1, r6, r6                                     \n"
                "popsp   r6-r6                                         \n"
                "bnz MPU_vTimerSetTimerID_Unpriv                       \n"
                "                                                      \n"
                "MPU_vTimerSetTimerID_Priv:                            \n"
                "jr _MPU_vTimerSetTimerIDImpl                          \n"
                "                                                      \n"
                "MPU_vTimerSetTimerID_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_vTimerSetTimerID )
                " \n"
                "                                                      \n"
                "jmp     [lp]                                          \n"
            );
        }

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTimerIsTimerActive( TimerHandle_t xTimer );

/* Route xTimerIsTimerActive through MPU Wrapper V2. */
        BaseType_t MPU_xTimerIsTimerActive( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                            \n"
                "stsr    5, r6, 0                                         \n"
                "shr     30, r6                                           \n"
                "andi    1, r6, r6                                        \n"
                "popsp   r6-r6                                            \n"
                "bnz MPU_xTimerIsTimerActive_Unpriv                       \n"
                "                                                         \n"
                "MPU_xTimerIsTimerActive_Priv:                            \n"
                "jr _MPU_xTimerIsTimerActiveImpl                          \n"
                "                                                         \n"
                "MPU_xTimerIsTimerActive_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTimerIsTimerActive )
                " \n"
                "                                                         \n"
                "jmp     [lp]                                             \n"
            );
        }

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION TaskHandle_t MPU_xTimerGetTimerDaemonTaskHandle( void );

/* Route xTimerGetTimerDaemonTaskHandle through MPU Wrapper V2. */
        TaskHandle_t MPU_xTimerGetTimerDaemonTaskHandle( void )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                       \n"
                "stsr    5, r6, 0                                                    \n"
                "shr     30, r6                                                      \n"
                "andi    1, r6, r6                                                   \n"
                "popsp   r6-r6                                                       \n"
                "bnz MPU_xTimerGetTimerDaemonTaskHandle_Unpriv                       \n"
                "                                                                    \n"
                "MPU_xTimerGetTimerDaemonTaskHandle_Priv:                            \n"
                "jr _MPU_xTimerGetTimerDaemonTaskHandleImpl                          \n"
                "                                                                    \n"
                "MPU_xTimerGetTimerDaemonTaskHandle_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTimerGetTimerDaemonTaskHandle )
                " \n"
                "                                                                    \n"
                "jmp     [lp]                                                        \n"
            );
        }

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTimerGenericCommandFromTaskEntry( const xTimerGenericCommandFromTaskParams_t * pxParams );

/* Route xTimerGenericCommandFromTaskEntry through MPU Wrapper V2. */
        BaseType_t MPU_xTimerGenericCommandFromTaskEntry( FREERTOS_UNUSED_PARAMETER const xTimerGenericCommandFromTaskParams_t * pxParams )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                     \n"
                "stsr    5, r6, 0                                                  \n"
                "shr     30, r6                                                    \n"
                "andi    1, r6, r6                                                 \n"
                "popsp   r6-r6                                                     \n"
                "bnz MPU_xTimerGenericCommandFromTaskEntry_Unpriv                  \n"
                "                                                                  \n"
                "MPU_xTimerGenericCommandFromTaskEntry_Priv:                       \n"
                "jr _MPU_xTimerGenericCommandFromTaskImpl                          \n"
                "                                                                  \n"
                "MPU_xTimerGenericCommandFromTaskEntry_Unpriv:                     \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTimerGenericCommandFromTask )
                " \n"
                "                                                                  \n"
                "jmp     [lp]                                                      \n"
            );
        }

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION const char * MPU_pcTimerGetName( TimerHandle_t xTimer );

/* Route pcTimerGetName through MPU Wrapper V2. */
        const char * MPU_pcTimerGetName( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                       \n"
                "stsr    5, r6, 0                                    \n"
                "shr     30, r6                                      \n"
                "andi    1, r6, r6                                   \n"
                "popsp   r6-r6                                       \n"
                "bnz MPU_pcTimerGetName_Unpriv                       \n"
                "                                                    \n"
                "MPU_pcTimerGetName_Priv:                            \n"
                "jr _MPU_pcTimerGetNameImpl                          \n"
                "                                                    \n"
                "MPU_pcTimerGetName_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_pcTimerGetName )
                " \n"
                "                                                    \n"
                "jmp     [lp]                                        \n"
            );
        }

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTimerSetReloadMode( TimerHandle_t xTimer,
                                                              const BaseType_t xAutoReload );

/* Route vTimerSetReloadMode through MPU Wrapper V2. */
        void MPU_vTimerSetReloadMode( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer,
                                      FREERTOS_UNUSED_PARAMETER const BaseType_t xAutoReload )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                            \n"
                "stsr    5, r6, 0                                         \n"
                "shr     30, r6                                           \n"
                "andi    1, r6, r6                                        \n"
                "popsp   r6-r6                                            \n"
                "bnz MPU_vTimerSetReloadMode_Unpriv                       \n"
                "                                                         \n"
                "MPU_vTimerSetReloadMode_Priv:                            \n"
                "jr _MPU_vTimerSetReloadModeImpl                          \n"
                "                                                         \n"
                "MPU_vTimerSetReloadMode_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_vTimerSetReloadMode )
                " \n"
                "                                                         \n"
                "jmp     [lp]                                             \n"
            );
        }

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTimerGetReloadMode( TimerHandle_t xTimer );

/* Route xTimerGetReloadMode through MPU Wrapper V2. */
        BaseType_t MPU_xTimerGetReloadMode( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                            \n"
                "stsr    5, r6, 0                                         \n"
                "shr     30, r6                                           \n"
                "andi    1, r6, r6                                        \n"
                "popsp   r6-r6                                            \n"
                "bnz MPU_xTimerGetReloadMode_Unpriv                       \n"
                "                                                         \n"
                "MPU_xTimerGetReloadMode_Priv:                            \n"
                "jr _MPU_xTimerGetReloadModeImpl                          \n"
                "                                                         \n"
                "MPU_xTimerGetReloadMode_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTimerGetReloadMode )
                " \n"
                "                                                         \n"
                "jmp     [lp]                                             \n"
            );
        }

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxTimerGetReloadMode( TimerHandle_t xTimer );

/* Route uxTimerGetReloadMode through MPU Wrapper V2. */
        UBaseType_t MPU_uxTimerGetReloadMode( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                             \n"
                "stsr    5, r6, 0                                          \n"
                "shr     30, r6                                            \n"
                "andi    1, r6, r6                                         \n"
                "popsp   r6-r6                                             \n"
                "bnz MPU_uxTimerGetReloadMode_Unpriv                       \n"
                "                                                          \n"
                "MPU_uxTimerGetReloadMode_Priv:                            \n"
                "jr _MPU_uxTimerGetReloadModeImpl                          \n"
                "                                                          \n"
                "MPU_uxTimerGetReloadMode_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_uxTimerGetReloadMode )
                " \n"
                "                                                          \n"
                "jmp     [lp]                                              \n"
            );
        }

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION TickType_t MPU_xTimerGetPeriod( TimerHandle_t xTimer );

/* Route xTimerGetPeriod through MPU Wrapper V2. */
        TickType_t MPU_xTimerGetPeriod( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                        \n"
                "stsr    5, r6, 0                                     \n"
                "shr     30, r6                                       \n"
                "andi    1, r6, r6                                    \n"
                "popsp   r6-r6                                        \n"
                "bnz MPU_xTimerGetPeriod_Unpriv                       \n"
                "                                                     \n"
                "MPU_xTimerGetPeriod_Priv:                            \n"
                "jr _MPU_xTimerGetPeriodImpl                          \n"
                "                                                     \n"
                "MPU_xTimerGetPeriod_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTimerGetPeriod )
                " \n"
                "                                                     \n"
                "jmp     [lp]                                         \n"
            );
        }

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION TickType_t MPU_xTimerGetExpiryTime( TimerHandle_t xTimer );

/* Route xTimerGetExpiryTime through MPU Wrapper V2. */
        TickType_t MPU_xTimerGetExpiryTime( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                            \n"
                "stsr    5, r6, 0                                         \n"
                "shr     30, r6                                           \n"
                "andi    1, r6, r6                                        \n"
                "popsp   r6-r6                                            \n"
                "bnz MPU_xTimerGetExpiryTime_Unpriv                       \n"
                "                                                         \n"
                "MPU_xTimerGetExpiryTime_Priv:                            \n"
                "jr _MPU_xTimerGetExpiryTimeImpl                          \n"
                "                                                         \n"
                "MPU_xTimerGetExpiryTime_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xTimerGetExpiryTime )
                " \n"
                "                                                         \n"
                "jmp     [lp]                                             \n"
            );
        }

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_EVENT_GROUPS == 1 )
        FREERTOS_NAKED_FUNCTION EventBits_t MPU_xEventGroupWaitBitsEntry( const xEventGroupWaitBitsParams_t * pxParams );

/* Route xEventGroupWaitBitsEntry through MPU Wrapper V2. */
        EventBits_t MPU_xEventGroupWaitBitsEntry( FREERTOS_UNUSED_PARAMETER const xEventGroupWaitBitsParams_t * pxParams )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                            \n"
                "stsr    5, r6, 0                                         \n"
                "shr     30, r6                                           \n"
                "andi    1, r6, r6                                        \n"
                "popsp   r6-r6                                            \n"
                "bnz MPU_xEventGroupWaitBitsEntry_Unpriv                  \n"
                "                                                         \n"
                "MPU_xEventGroupWaitBitsEntry_Priv:                       \n"
                "jr _MPU_xEventGroupWaitBitsImpl                          \n"
                "                                                         \n"
                "MPU_xEventGroupWaitBitsEntry_Unpriv:                     \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xEventGroupWaitBits )
                " \n"
                "                                                         \n"
                "jmp     [lp]                                             \n"
            );
        }

    #endif /* if ( configUSE_EVENT_GROUPS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_EVENT_GROUPS == 1 )
        FREERTOS_NAKED_FUNCTION EventBits_t MPU_xEventGroupClearBits( EventGroupHandle_t xEventGroup,
                                                                      const EventBits_t uxBitsToClear );

/* Route xEventGroupClearBits through MPU Wrapper V2. */
        EventBits_t MPU_xEventGroupClearBits( FREERTOS_UNUSED_PARAMETER EventGroupHandle_t xEventGroup,
                                              FREERTOS_UNUSED_PARAMETER const EventBits_t uxBitsToClear )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                             \n"
                "stsr    5, r6, 0                                          \n"
                "shr     30, r6                                            \n"
                "andi    1, r6, r6                                         \n"
                "popsp   r6-r6                                             \n"
                "bnz MPU_xEventGroupClearBits_Unpriv                       \n"
                "                                                          \n"
                "MPU_xEventGroupClearBits_Priv:                            \n"
                "jr _MPU_xEventGroupClearBitsImpl                          \n"
                "                                                          \n"
                "MPU_xEventGroupClearBits_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xEventGroupClearBits )
                " \n"
                "                                                          \n"
                "jmp     [lp]                                              \n"
            );
        }

    #endif /* if ( configUSE_EVENT_GROUPS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_EVENT_GROUPS == 1 )
        FREERTOS_NAKED_FUNCTION EventBits_t MPU_xEventGroupSetBits( EventGroupHandle_t xEventGroup,
                                                                    const EventBits_t uxBitsToSet );

/* Route xEventGroupSetBits through MPU Wrapper V2. */
        EventBits_t MPU_xEventGroupSetBits( FREERTOS_UNUSED_PARAMETER EventGroupHandle_t xEventGroup,
                                            FREERTOS_UNUSED_PARAMETER const EventBits_t uxBitsToSet )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                           \n"
                "stsr    5, r6, 0                                        \n"
                "shr     30, r6                                          \n"
                "andi    1, r6, r6                                       \n"
                "popsp   r6-r6                                           \n"
                "bnz MPU_xEventGroupSetBits_Unpriv                       \n"
                "                                                        \n"
                "MPU_xEventGroupSetBits_Priv:                            \n"
                "jr _MPU_xEventGroupSetBitsImpl                          \n"
                "                                                        \n"
                "MPU_xEventGroupSetBits_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xEventGroupSetBits )
                " \n"
                "                                                        \n"
                "jmp     [lp]                                            \n"
            );
        }

    #endif /* if ( configUSE_EVENT_GROUPS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_EVENT_GROUPS == 1 )
        FREERTOS_NAKED_FUNCTION EventBits_t MPU_xEventGroupSync( EventGroupHandle_t xEventGroup,
                                                                 const EventBits_t uxBitsToSet,
                                                                 const EventBits_t uxBitsToWaitFor,
                                                                 TickType_t xTicksToWait );

/* Route xEventGroupSync through MPU Wrapper V2. */
        EventBits_t MPU_xEventGroupSync( FREERTOS_UNUSED_PARAMETER EventGroupHandle_t xEventGroup,
                                         FREERTOS_UNUSED_PARAMETER const EventBits_t uxBitsToSet,
                                         FREERTOS_UNUSED_PARAMETER const EventBits_t uxBitsToWaitFor,
                                         FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                        \n"
                "stsr    5, r6, 0                                     \n"
                "shr     30, r6                                       \n"
                "andi    1, r6, r6                                    \n"
                "popsp   r6-r6                                        \n"
                "bnz MPU_xEventGroupSync_Unpriv                       \n"
                "                                                     \n"
                "MPU_xEventGroupSync_Priv:                            \n"
                "jr _MPU_xEventGroupSyncImpl                          \n"
                "                                                     \n"
                "MPU_xEventGroupSync_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xEventGroupSync )
                " \n"
                "                                                     \n"
                "jmp     [lp]                                         \n"
            );
        }

    #endif /* if ( configUSE_EVENT_GROUPS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( ( configUSE_EVENT_GROUPS == 1 ) && ( configUSE_TRACE_FACILITY == 1 ) )

        FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxEventGroupGetNumber( void * xEventGroup );

/* Route uxEventGroupGetNumber through MPU Wrapper V2. */
        UBaseType_t MPU_uxEventGroupGetNumber( FREERTOS_UNUSED_PARAMETER void * xEventGroup )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                              \n"
                "stsr    5, r6, 0                                           \n"
                "shr     30, r6                                             \n"
                "andi    1, r6, r6                                          \n"
                "popsp   r6-r6                                              \n"
                "bnz MPU_uxEventGroupGetNumber_Unpriv                       \n"
                "                                                           \n"
                "MPU_uxEventGroupGetNumber_Priv:                            \n"
                "jr _MPU_uxEventGroupGetNumberImpl                          \n"
                "                                                           \n"
                "MPU_uxEventGroupGetNumber_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_uxEventGroupGetNumber )
                " \n"
                "                                                           \n"
                "jmp     [lp]                                               \n"
            );
        }

    #endif /* if ( ( configUSE_EVENT_GROUPS == 1 ) && ( configUSE_TRACE_FACILITY == 1 ) ) */
/*-----------------------------------------------------------*/

    #if ( ( configUSE_EVENT_GROUPS == 1 ) && ( configUSE_TRACE_FACILITY == 1 ) )

        FREERTOS_NAKED_FUNCTION void MPU_vEventGroupSetNumber( void * xEventGroup,
                                                               UBaseType_t uxEventGroupNumber );

/* Route vEventGroupSetNumber through MPU Wrapper V2. */
        void MPU_vEventGroupSetNumber( FREERTOS_UNUSED_PARAMETER void * xEventGroup,
                                       FREERTOS_UNUSED_PARAMETER UBaseType_t uxEventGroupNumber )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                             \n"
                "stsr    5, r6, 0                                          \n"
                "shr     30, r6                                            \n"
                "andi    1, r6, r6                                         \n"
                "popsp   r6-r6                                             \n"
                "bnz MPU_vEventGroupSetNumber_Unpriv                       \n"
                "                                                          \n"
                "MPU_vEventGroupSetNumber_Priv:                            \n"
                "jr _MPU_vEventGroupSetNumberImpl                          \n"
                "                                                          \n"
                "MPU_vEventGroupSetNumber_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_vEventGroupSetNumber )
                " \n"
                "                                                          \n"
                "jmp     [lp]                                              \n"
            );
        }

    #endif /* if ( ( configUSE_EVENT_GROUPS == 1 ) && ( configUSE_TRACE_FACILITY == 1 ) ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION size_t MPU_xStreamBufferSend( StreamBufferHandle_t xStreamBuffer,
                                                              const void * pvTxData,
                                                              size_t xDataLengthBytes,
                                                              TickType_t xTicksToWait );

/* Route xStreamBufferSend through MPU Wrapper V2. */
        size_t MPU_xStreamBufferSend( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer,
                                      FREERTOS_UNUSED_PARAMETER const void * pvTxData,
                                      FREERTOS_UNUSED_PARAMETER size_t xDataLengthBytes,
                                      FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                          \n"
                "stsr    5, r6, 0                                       \n"
                "shr     30, r6                                         \n"
                "andi    1, r6, r6                                      \n"
                "popsp   r6-r6                                          \n"
                "bnz MPU_xStreamBufferSend_Unpriv                       \n"
                "                                                       \n"
                "MPU_xStreamBufferSend_Priv:                            \n"
                "jr _MPU_xStreamBufferSendImpl                          \n"
                "                                                       \n"
                "MPU_xStreamBufferSend_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xStreamBufferSend )
                " \n"
                "                                                       \n"
                "jmp     [lp]                                           \n"
            );
        }

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION size_t MPU_xStreamBufferReceive( StreamBufferHandle_t xStreamBuffer,
                                                                 void * pvRxData,
                                                                 size_t xBufferLengthBytes,
                                                                 TickType_t xTicksToWait );

/* Route xStreamBufferReceive through MPU Wrapper V2. */
        size_t MPU_xStreamBufferReceive( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer,
                                         FREERTOS_UNUSED_PARAMETER void * pvRxData,
                                         FREERTOS_UNUSED_PARAMETER size_t xBufferLengthBytes,
                                         FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                             \n"
                "stsr    5, r6, 0                                          \n"
                "shr     30, r6                                            \n"
                "andi    1, r6, r6                                         \n"
                "popsp   r6-r6                                             \n"
                "bnz MPU_xStreamBufferReceive_Unpriv                       \n"
                "                                                          \n"
                "MPU_xStreamBufferReceive_Priv:                            \n"
                "jr _MPU_xStreamBufferReceiveImpl                          \n"
                "                                                          \n"
                "MPU_xStreamBufferReceive_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xStreamBufferReceive )
                " \n"
                "                                                          \n"
                "jmp     [lp]                                              \n"
            );
        }

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xStreamBufferIsFull( StreamBufferHandle_t xStreamBuffer );

/* Route xStreamBufferIsFull through MPU Wrapper V2. */
        BaseType_t MPU_xStreamBufferIsFull( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                            \n"
                "stsr    5, r6, 0                                         \n"
                "shr     30, r6                                           \n"
                "andi    1, r6, r6                                        \n"
                "popsp   r6-r6                                            \n"
                "bnz MPU_xStreamBufferIsFull_Unpriv                       \n"
                "                                                         \n"
                "MPU_xStreamBufferIsFull_Priv:                            \n"
                "jr _MPU_xStreamBufferIsFullImpl                          \n"
                "                                                         \n"
                "MPU_xStreamBufferIsFull_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xStreamBufferIsFull )
                " \n"
                "                                                         \n"
                "jmp     [lp]                                             \n"
            );
        }

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xStreamBufferIsEmpty( StreamBufferHandle_t xStreamBuffer );

/* Route xStreamBufferIsEmpty through MPU Wrapper V2. */
        BaseType_t MPU_xStreamBufferIsEmpty( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                             \n"
                "stsr    5, r6, 0                                          \n"
                "shr     30, r6                                            \n"
                "andi    1, r6, r6                                         \n"
                "popsp   r6-r6                                             \n"
                "bnz MPU_xStreamBufferIsEmpty_Unpriv                       \n"
                "                                                          \n"
                "MPU_xStreamBufferIsEmpty_Priv:                            \n"
                "jr _MPU_xStreamBufferIsEmptyImpl                          \n"
                "                                                          \n"
                "MPU_xStreamBufferIsEmpty_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xStreamBufferIsEmpty )
                " \n"
                "                                                          \n"
                "jmp     [lp]                                              \n"
            );
        }

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION size_t MPU_xStreamBufferSpacesAvailable( StreamBufferHandle_t xStreamBuffer );

/* Route xStreamBufferSpacesAvailable through MPU Wrapper V2. */
        size_t MPU_xStreamBufferSpacesAvailable( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                     \n"
                "stsr    5, r6, 0                                                  \n"
                "shr     30, r6                                                    \n"
                "andi    1, r6, r6                                                 \n"
                "popsp   r6-r6                                                     \n"
                "bnz MPU_xStreamBufferSpacesAvailable_Unpriv                       \n"
                "                                                                  \n"
                "MPU_xStreamBufferSpacesAvailable_Priv:                            \n"
                "jr _MPU_xStreamBufferSpacesAvailableImpl                          \n"
                "                                                                  \n"
                "MPU_xStreamBufferSpacesAvailable_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xStreamBufferSpacesAvailable )
                " \n"
                "                                                                  \n"
                "jmp     [lp]                                                      \n"
            );
        }

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION size_t MPU_xStreamBufferBytesAvailable( StreamBufferHandle_t xStreamBuffer );

/* Route xStreamBufferBytesAvailable through MPU Wrapper V2. */
        size_t MPU_xStreamBufferBytesAvailable( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                    \n"
                "stsr    5, r6, 0                                                 \n"
                "shr     30, r6                                                   \n"
                "andi    1, r6, r6                                                \n"
                "popsp   r6-r6                                                    \n"
                "bnz MPU_xStreamBufferBytesAvailable_Unpriv                       \n"
                "                                                                 \n"
                "MPU_xStreamBufferBytesAvailable_Priv:                            \n"
                "jr _MPU_xStreamBufferBytesAvailableImpl                          \n"
                "                                                                 \n"
                "MPU_xStreamBufferBytesAvailable_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xStreamBufferBytesAvailable )
                " \n"
                "                                                                 \n"
                "jmp     [lp]                                                     \n"
            );
        }

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xStreamBufferSetTriggerLevel( StreamBufferHandle_t xStreamBuffer,
                                                                             size_t xTriggerLevel );

/* Route xStreamBufferSetTriggerLevel through MPU Wrapper V2. */
        BaseType_t MPU_xStreamBufferSetTriggerLevel( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer,
                                                     FREERTOS_UNUSED_PARAMETER size_t xTriggerLevel )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                     \n"
                "stsr    5, r6, 0                                                  \n"
                "shr     30, r6                                                    \n"
                "andi    1, r6, r6                                                 \n"
                "popsp   r6-r6                                                     \n"
                "bnz MPU_xStreamBufferSetTriggerLevel_Unpriv                       \n"
                "                                                                  \n"
                "MPU_xStreamBufferSetTriggerLevel_Priv:                            \n"
                "jr _MPU_xStreamBufferSetTriggerLevelImpl                          \n"
                "                                                                  \n"
                "MPU_xStreamBufferSetTriggerLevel_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xStreamBufferSetTriggerLevel )
                " \n"
                "                                                                  \n"
                "jmp     [lp]                                                      \n"
            );
        }

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION size_t MPU_xStreamBufferNextMessageLengthBytes( StreamBufferHandle_t xStreamBuffer );

/* Route xStreamBufferNextMessageLengthBytes through MPU Wrapper V2. */
        size_t MPU_xStreamBufferNextMessageLengthBytes( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer )
        {
            /* Read PSW.UM to identify the current execution mode. */
            __asm__ volatile
            (
                "pushsp  r6-r6                                                            \n"
                "stsr    5, r6, 0                                                         \n"
                "shr     30, r6                                                           \n"
                "andi    1, r6, r6                                                        \n"
                "popsp   r6-r6                                                            \n"
                "bnz MPU_xStreamBufferNextMessageLengthBytes_Unpriv                       \n"
                "                                                                         \n"
                "MPU_xStreamBufferNextMessageLengthBytes_Priv:                            \n"
                "jr _MPU_xStreamBufferNextMessageLengthBytesImpl                          \n"
                "                                                                         \n"
                "MPU_xStreamBufferNextMessageLengthBytes_Unpriv:                          \n"
                "syscall " portSTRINGIFY( SYSTEM_CALL_xStreamBufferNextMessageLengthBytes )
                " \n"
                "                                                                         \n"
                "jmp     [lp]                                                             \n"
            );
        }

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

/* Remove the macros used only by this Wrapper V2 implementation. */
    #undef portFIRST_RESERVED_SYSTEM_CALL_NUMBER
    #undef portSTRINGIFY
    #undef portSTRINGIFY_IMPL
    #undef FREERTOS_UNUSED_PARAMETER
    #undef FREERTOS_NAKED_FUNCTION

#endif /* if ( ( configENABLE_MPU == 1 ) && ( configUSE_MPU_WRAPPERS_V1 == 0 ) ) */
