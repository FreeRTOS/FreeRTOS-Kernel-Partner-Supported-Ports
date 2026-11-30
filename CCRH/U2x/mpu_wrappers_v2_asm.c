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
 * Use #pragma inline_asm to define assembly-only functions.
 * Place all wrapper functions in the system-call section.
 */
    #define FREERTOS_NAKED_FUNCTION
    #define FREERTOS_UNUSED_PARAMETER

    #define portFIRST_RESERVED_SYSTEM_CALL_NUMBER    ( 100U )

/* Keep Wrapper V2 numbers below the port-reserved system-call range. */
    #if ( NUM_SYSTEM_CALLS > portFIRST_RESERVED_SYSTEM_CALL_NUMBER )
        #error NUM_SYSTEM_CALLS overlaps the RH850 port-reserved system-call range.
    #endif

/*
 * Place all Wrapper V2 entry functions in one section, freertos_system_calls,
 * at the start of the unprivileged flash region.
 */
    #pragma section text "freertos_system_calls"

/*
 * Check PSW.UM before calling the API implementation.
 * Call the implementation directly from Supervisor mode.
 * Enter Supervisor mode through a system call from User mode.
 * Keep the branch labels local to avoid duplicate labels when
 * CC-RH expands the inline assembly function.
 */

/*-----------------------------------------------------------*/

    #if ( INCLUDE_xTaskDelayUntil == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskDelayUntil( TickType_t * const pxPreviousWakeTime,
                                                                const TickType_t xTimeIncrement );

        #pragma inline_asm MPU_xTaskDelayUntil

/* Route xTaskDelayUntil through MPU Wrapper V2. */
        BaseType_t MPU_xTaskDelayUntil( FREERTOS_UNUSED_PARAMETER TickType_t * const pxPreviousWakeTime,
                                        FREERTOS_UNUSED_PARAMETER const TickType_t xTimeIncrement )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTaskDelayUntil_Unpriv

MPU_xTaskDelayUntil_Priv:
    jr      _MPU_xTaskDelayUntilImpl

MPU_xTaskDelayUntil_Unpriv:
    syscall SYSTEM_CALL_xTaskDelayUntil
}
/* *INDENT-ON* */

    #endif /* if ( INCLUDE_xTaskDelayUntil == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_xTaskAbortDelay == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskAbortDelay( TaskHandle_t xTask );

        #pragma inline_asm MPU_xTaskAbortDelay

/* Route xTaskAbortDelay through MPU Wrapper V2. */
        BaseType_t MPU_xTaskAbortDelay( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTaskAbortDelay_Unpriv

MPU_xTaskAbortDelay_Priv:
    jr      _MPU_xTaskAbortDelayImpl

MPU_xTaskAbortDelay_Unpriv:
    syscall SYSTEM_CALL_xTaskAbortDelay
}
/* *INDENT-ON* */

    #endif /* if ( INCLUDE_xTaskAbortDelay == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_vTaskDelay == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTaskDelay( const TickType_t xTicksToDelay );

        #pragma inline_asm MPU_vTaskDelay

/* Route vTaskDelay through MPU Wrapper V2. */
        void MPU_vTaskDelay( FREERTOS_UNUSED_PARAMETER const TickType_t xTicksToDelay )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_vTaskDelay_Unpriv

MPU_vTaskDelay_Priv:
    jr      _MPU_vTaskDelayImpl

MPU_vTaskDelay_Unpriv:
    syscall SYSTEM_CALL_vTaskDelay
}
/* *INDENT-ON* */

    #endif /* if ( INCLUDE_vTaskDelay == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_uxTaskPriorityGet == 1 )
        FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxTaskPriorityGet( const TaskHandle_t xTask );

        #pragma inline_asm MPU_uxTaskPriorityGet

/* Route uxTaskPriorityGet through MPU Wrapper V2. */
        UBaseType_t MPU_uxTaskPriorityGet( FREERTOS_UNUSED_PARAMETER const TaskHandle_t xTask )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_uxTaskPriorityGet_Unpriv

MPU_uxTaskPriorityGet_Priv:
    jr      _MPU_uxTaskPriorityGetImpl

MPU_uxTaskPriorityGet_Unpriv:
    syscall SYSTEM_CALL_uxTaskPriorityGet
}
/* *INDENT-ON* */

    #endif /* if ( INCLUDE_uxTaskPriorityGet == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_eTaskGetState == 1 )
        FREERTOS_NAKED_FUNCTION eTaskState MPU_eTaskGetState( TaskHandle_t xTask );

        #pragma inline_asm MPU_eTaskGetState

/* Route eTaskGetState through MPU Wrapper V2. */
        eTaskState MPU_eTaskGetState( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_eTaskGetState_Unpriv

MPU_eTaskGetState_Priv:
    jr      _MPU_eTaskGetStateImpl

MPU_eTaskGetState_Unpriv:
    syscall SYSTEM_CALL_eTaskGetState
}
/* *INDENT-ON* */

    #endif /* if ( INCLUDE_eTaskGetState == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TRACE_FACILITY == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTaskGetInfo( TaskHandle_t xTask,
                                                       TaskStatus_t * pxTaskStatus,
                                                       BaseType_t xGetFreeStackSpace,
                                                       eTaskState eState );

        #pragma inline_asm MPU_vTaskGetInfo

/* Route vTaskGetInfo through MPU Wrapper V2. */
        void MPU_vTaskGetInfo( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask,
                               FREERTOS_UNUSED_PARAMETER TaskStatus_t * pxTaskStatus,
                               FREERTOS_UNUSED_PARAMETER BaseType_t xGetFreeStackSpace,
                               FREERTOS_UNUSED_PARAMETER eTaskState eState )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_vTaskGetInfo_Unpriv

MPU_vTaskGetInfo_Priv:
    jr      _MPU_vTaskGetInfoImpl

MPU_vTaskGetInfo_Unpriv:
    syscall SYSTEM_CALL_vTaskGetInfo
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TRACE_FACILITY == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_xTaskGetIdleTaskHandle == 1 )
        FREERTOS_NAKED_FUNCTION TaskHandle_t MPU_xTaskGetIdleTaskHandle( void );

        #pragma inline_asm MPU_xTaskGetIdleTaskHandle

/* Route xTaskGetIdleTaskHandle through MPU Wrapper V2. */
        TaskHandle_t MPU_xTaskGetIdleTaskHandle( void )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTaskGetIdleTaskHandle_Unpriv

MPU_xTaskGetIdleTaskHandle_Priv:
    jr      _MPU_xTaskGetIdleTaskHandleImpl

MPU_xTaskGetIdleTaskHandle_Unpriv:
    syscall SYSTEM_CALL_xTaskGetIdleTaskHandle
}
/* *INDENT-ON* */

    #endif /* if ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_vTaskSuspend == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTaskSuspend( TaskHandle_t xTaskToSuspend );

        #pragma inline_asm MPU_vTaskSuspend

/* Route vTaskSuspend through MPU Wrapper V2. */
        void MPU_vTaskSuspend( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTaskToSuspend )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_vTaskSuspend_Unpriv

MPU_vTaskSuspend_Priv:
    jr      _MPU_vTaskSuspendImpl

MPU_vTaskSuspend_Unpriv:
    syscall SYSTEM_CALL_vTaskSuspend
}
/* *INDENT-ON* */

    #endif /* if ( INCLUDE_vTaskSuspend == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_vTaskSuspend == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTaskResume( TaskHandle_t xTaskToResume );

        #pragma inline_asm MPU_vTaskResume

/* Route vTaskResume through MPU Wrapper V2. */
        void MPU_vTaskResume( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTaskToResume )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_vTaskResume_Unpriv

MPU_vTaskResume_Priv:
    jr      _MPU_vTaskResumeImpl

MPU_vTaskResume_Unpriv:
    syscall SYSTEM_CALL_vTaskResume
}
/* *INDENT-ON* */

    #endif /* if ( INCLUDE_vTaskSuspend == 1 ) */
/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION TickType_t MPU_xTaskGetTickCount( void );

    #pragma inline_asm MPU_xTaskGetTickCount

/* Route xTaskGetTickCount through MPU Wrapper V2. */
    TickType_t MPU_xTaskGetTickCount( void )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTaskGetTickCount_Unpriv

MPU_xTaskGetTickCount_Priv:
    jr      _MPU_xTaskGetTickCountImpl

MPU_xTaskGetTickCount_Unpriv:
    syscall SYSTEM_CALL_xTaskGetTickCount
}
/* *INDENT-ON* */

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxTaskGetNumberOfTasks( void );

    #pragma inline_asm MPU_uxTaskGetNumberOfTasks

/* Route uxTaskGetNumberOfTasks through MPU Wrapper V2. */
    UBaseType_t MPU_uxTaskGetNumberOfTasks( void )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_uxTaskGetNumberOfTasks_Unpriv

MPU_uxTaskGetNumberOfTasks_Priv:
    jr      _MPU_uxTaskGetNumberOfTasksImpl

MPU_uxTaskGetNumberOfTasks_Unpriv:
    syscall SYSTEM_CALL_uxTaskGetNumberOfTasks
}
/* *INDENT-ON* */

/*-----------------------------------------------------------*/

    #if ( configGENERATE_RUN_TIME_STATS == 1 )

        FREERTOS_NAKED_FUNCTION configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetRunTimeCounter( const TaskHandle_t xTask );

        #pragma inline_asm MPU_ulTaskGetRunTimeCounter

/* Route ulTaskGetRunTimeCounter through MPU Wrapper V2. */
        configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetRunTimeCounter( FREERTOS_UNUSED_PARAMETER const TaskHandle_t xTask )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_ulTaskGetRunTimeCounter_Unpriv

MPU_ulTaskGetRunTimeCounter_Priv:
    jr      _MPU_ulTaskGetRunTimeCounterImpl

MPU_ulTaskGetRunTimeCounter_Unpriv:
    syscall SYSTEM_CALL_ulTaskGetRunTimeCounter
}
/* *INDENT-ON* */

    #endif /* if ( configGENERATE_RUN_TIME_STATS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configGENERATE_RUN_TIME_STATS == 1 )

        FREERTOS_NAKED_FUNCTION configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetRunTimePercent( const TaskHandle_t xTask );

        #pragma inline_asm MPU_ulTaskGetRunTimePercent

/* Route ulTaskGetRunTimePercent through MPU Wrapper V2. */
        configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetRunTimePercent( FREERTOS_UNUSED_PARAMETER const TaskHandle_t xTask )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_ulTaskGetRunTimePercent_Unpriv

MPU_ulTaskGetRunTimePercent_Priv:
    jr      _MPU_ulTaskGetRunTimePercentImpl

MPU_ulTaskGetRunTimePercent_Unpriv:
    syscall SYSTEM_CALL_ulTaskGetRunTimePercent
}
/* *INDENT-ON* */

    #endif /* if ( configGENERATE_RUN_TIME_STATS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( ( configGENERATE_RUN_TIME_STATS == 1 ) && ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) )

        FREERTOS_NAKED_FUNCTION configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetIdleRunTimePercent( void );

        #pragma inline_asm MPU_ulTaskGetIdleRunTimePercent

/* Route ulTaskGetIdleRunTimePercent through MPU Wrapper V2. */
        configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetIdleRunTimePercent( void )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_ulTaskGetIdleRunTimePercent_Unpriv

MPU_ulTaskGetIdleRunTimePercent_Priv:
    jr      _MPU_ulTaskGetIdleRunTimePercentImpl

MPU_ulTaskGetIdleRunTimePercent_Unpriv:
    syscall SYSTEM_CALL_ulTaskGetIdleRunTimePercent
}
/* *INDENT-ON* */

    #endif /* if ( ( configGENERATE_RUN_TIME_STATS == 1 ) && ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) ) */
/*-----------------------------------------------------------*/

    #if ( ( configGENERATE_RUN_TIME_STATS == 1 ) && ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) )

        FREERTOS_NAKED_FUNCTION configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetIdleRunTimeCounter( void );

        #pragma inline_asm MPU_ulTaskGetIdleRunTimeCounter

/* Route ulTaskGetIdleRunTimeCounter through MPU Wrapper V2. */
        configRUN_TIME_COUNTER_TYPE MPU_ulTaskGetIdleRunTimeCounter( void )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_ulTaskGetIdleRunTimeCounter_Unpriv

MPU_ulTaskGetIdleRunTimeCounter_Priv:
    jr      _MPU_ulTaskGetIdleRunTimeCounterImpl

MPU_ulTaskGetIdleRunTimeCounter_Unpriv:
    syscall SYSTEM_CALL_ulTaskGetIdleRunTimeCounter
}
/* *INDENT-ON* */

    #endif /* if ( ( configGENERATE_RUN_TIME_STATS == 1 ) && ( INCLUDE_xTaskGetIdleTaskHandle == 1 ) ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_APPLICATION_TASK_TAG == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTaskSetApplicationTaskTag( TaskHandle_t xTask,
                                                                     TaskHookFunction_t pxHookFunction );

        #pragma inline_asm MPU_vTaskSetApplicationTaskTag

/* Route vTaskSetApplicationTaskTag through MPU Wrapper V2. */
        void MPU_vTaskSetApplicationTaskTag( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask,
                                             FREERTOS_UNUSED_PARAMETER TaskHookFunction_t pxHookFunction )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_vTaskSetApplicationTaskTag_Unpriv

MPU_vTaskSetApplicationTaskTag_Priv:
    jr      _MPU_vTaskSetApplicationTaskTagImpl

MPU_vTaskSetApplicationTaskTag_Unpriv:
    syscall SYSTEM_CALL_vTaskSetApplicationTaskTag
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_APPLICATION_TASK_TAG == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_APPLICATION_TASK_TAG == 1 )
        FREERTOS_NAKED_FUNCTION TaskHookFunction_t MPU_xTaskGetApplicationTaskTag( TaskHandle_t xTask );

        #pragma inline_asm MPU_xTaskGetApplicationTaskTag

/* Route xTaskGetApplicationTaskTag through MPU Wrapper V2. */
        TaskHookFunction_t MPU_xTaskGetApplicationTaskTag( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTaskGetApplicationTaskTag_Unpriv

MPU_xTaskGetApplicationTaskTag_Priv:
    jr      _MPU_xTaskGetApplicationTaskTagImpl

MPU_xTaskGetApplicationTaskTag_Unpriv:
    syscall SYSTEM_CALL_xTaskGetApplicationTaskTag
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_APPLICATION_TASK_TAG == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configNUM_THREAD_LOCAL_STORAGE_POINTERS != 0 )
        FREERTOS_NAKED_FUNCTION void MPU_vTaskSetThreadLocalStoragePointer( TaskHandle_t xTaskToSet,
                                                                            BaseType_t xIndex,
                                                                            void * pvValue );

        #pragma inline_asm MPU_vTaskSetThreadLocalStoragePointer

/* Route vTaskSetThreadLocalStoragePointer through MPU Wrapper V2. */
        void MPU_vTaskSetThreadLocalStoragePointer( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTaskToSet,
                                                    FREERTOS_UNUSED_PARAMETER BaseType_t xIndex,
                                                    FREERTOS_UNUSED_PARAMETER void * pvValue )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_vTaskSetThreadLocalStoragePointer_Unpriv

MPU_vTaskSetThreadLocalStoragePointer_Priv:
    jr      _MPU_vTaskSetThreadLocalStoragePointerImpl

MPU_vTaskSetThreadLocalStoragePointer_Unpriv:
    syscall SYSTEM_CALL_vTaskSetThreadLocalStoragePointer
}
/* *INDENT-ON* */

    #endif /* if ( configNUM_THREAD_LOCAL_STORAGE_POINTERS != 0 ) */
/*-----------------------------------------------------------*/

    #if ( configNUM_THREAD_LOCAL_STORAGE_POINTERS != 0 )
        FREERTOS_NAKED_FUNCTION void * MPU_pvTaskGetThreadLocalStoragePointer( TaskHandle_t xTaskToQuery,
                                                                               BaseType_t xIndex );

        #pragma inline_asm MPU_pvTaskGetThreadLocalStoragePointer

/* Route pvTaskGetThreadLocalStoragePointer through MPU Wrapper V2. */
        void * MPU_pvTaskGetThreadLocalStoragePointer( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTaskToQuery,
                                                       FREERTOS_UNUSED_PARAMETER BaseType_t xIndex )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_pvTaskGetThreadLocalStoragePointer_Unpriv

MPU_pvTaskGetThreadLocalStoragePointer_Priv:
    jr      _MPU_pvTaskGetThreadLocalStoragePointerImpl

MPU_pvTaskGetThreadLocalStoragePointer_Unpriv:
    syscall SYSTEM_CALL_pvTaskGetThreadLocalStoragePointer
}
/* *INDENT-ON* */

    #endif /* if ( configNUM_THREAD_LOCAL_STORAGE_POINTERS != 0 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TRACE_FACILITY == 1 )
        FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxTaskGetSystemState( TaskStatus_t * const pxTaskStatusArray,
                                                                      const UBaseType_t uxArraySize,
                                                                      configRUN_TIME_COUNTER_TYPE * const pulTotalRunTime );

        #pragma inline_asm MPU_uxTaskGetSystemState

/* Route uxTaskGetSystemState through MPU Wrapper V2. */
        UBaseType_t MPU_uxTaskGetSystemState( FREERTOS_UNUSED_PARAMETER TaskStatus_t * const pxTaskStatusArray,
                                              FREERTOS_UNUSED_PARAMETER const UBaseType_t uxArraySize,
                                              FREERTOS_UNUSED_PARAMETER configRUN_TIME_COUNTER_TYPE * const pulTotalRunTime )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_uxTaskGetSystemState_Unpriv

MPU_uxTaskGetSystemState_Priv:
    jr      _MPU_uxTaskGetSystemStateImpl

MPU_uxTaskGetSystemState_Unpriv:
    syscall SYSTEM_CALL_uxTaskGetSystemState
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TRACE_FACILITY == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_uxTaskGetStackHighWaterMark == 1 )
        FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxTaskGetStackHighWaterMark( TaskHandle_t xTask );

        #pragma inline_asm MPU_uxTaskGetStackHighWaterMark

/* Route uxTaskGetStackHighWaterMark through MPU Wrapper V2. */
        UBaseType_t MPU_uxTaskGetStackHighWaterMark( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_uxTaskGetStackHighWaterMark_Unpriv

MPU_uxTaskGetStackHighWaterMark_Priv:
    jr      _MPU_uxTaskGetStackHighWaterMarkImpl

MPU_uxTaskGetStackHighWaterMark_Unpriv:
    syscall SYSTEM_CALL_uxTaskGetStackHighWaterMark
}
/* *INDENT-ON* */

    #endif /* if ( INCLUDE_uxTaskGetStackHighWaterMark == 1 ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_uxTaskGetStackHighWaterMark2 == 1 )
        FREERTOS_NAKED_FUNCTION configSTACK_DEPTH_TYPE MPU_uxTaskGetStackHighWaterMark2( TaskHandle_t xTask );

        #pragma inline_asm MPU_uxTaskGetStackHighWaterMark2

/* Route uxTaskGetStackHighWaterMark2 through MPU Wrapper V2. */
        configSTACK_DEPTH_TYPE MPU_uxTaskGetStackHighWaterMark2( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_uxTaskGetStackHighWaterMark2_Unpriv

MPU_uxTaskGetStackHighWaterMark2_Priv:
    jr      _MPU_uxTaskGetStackHighWaterMark2Impl

MPU_uxTaskGetStackHighWaterMark2_Unpriv:
    syscall SYSTEM_CALL_uxTaskGetStackHighWaterMark2
}
/* *INDENT-ON* */

    #endif /* if ( INCLUDE_uxTaskGetStackHighWaterMark2 == 1 ) */
/*-----------------------------------------------------------*/

    #if ( ( INCLUDE_xTaskGetCurrentTaskHandle == 1 ) || ( configUSE_MUTEXES == 1 ) )
        FREERTOS_NAKED_FUNCTION TaskHandle_t MPU_xTaskGetCurrentTaskHandle( void );

        #pragma inline_asm MPU_xTaskGetCurrentTaskHandle

/* Route xTaskGetCurrentTaskHandle through MPU Wrapper V2. */
        TaskHandle_t MPU_xTaskGetCurrentTaskHandle( void )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTaskGetCurrentTaskHandle_Unpriv

MPU_xTaskGetCurrentTaskHandle_Priv:
    jr      _MPU_xTaskGetCurrentTaskHandleImpl

MPU_xTaskGetCurrentTaskHandle_Unpriv:
    syscall SYSTEM_CALL_xTaskGetCurrentTaskHandle
}
/* *INDENT-ON* */

    #endif /* if ( ( INCLUDE_xTaskGetCurrentTaskHandle == 1 ) || ( configUSE_MUTEXES == 1 ) ) */
/*-----------------------------------------------------------*/

    #if ( INCLUDE_xTaskGetSchedulerState == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskGetSchedulerState( void );

        #pragma inline_asm MPU_xTaskGetSchedulerState

/* Route xTaskGetSchedulerState through MPU Wrapper V2. */
        BaseType_t MPU_xTaskGetSchedulerState( void )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTaskGetSchedulerState_Unpriv

MPU_xTaskGetSchedulerState_Priv:
    jr      _MPU_xTaskGetSchedulerStateImpl

MPU_xTaskGetSchedulerState_Unpriv:
    syscall SYSTEM_CALL_xTaskGetSchedulerState
}
/* *INDENT-ON* */

    #endif /* if ( INCLUDE_xTaskGetSchedulerState == 1 ) */
/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION void MPU_vTaskSetTimeOutState( TimeOut_t * const pxTimeOut );

    #pragma inline_asm MPU_vTaskSetTimeOutState

/* Route vTaskSetTimeOutState through MPU Wrapper V2. */
    void MPU_vTaskSetTimeOutState( FREERTOS_UNUSED_PARAMETER TimeOut_t * const pxTimeOut )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_vTaskSetTimeOutState_Unpriv

MPU_vTaskSetTimeOutState_Priv:
    jr      _MPU_vTaskSetTimeOutStateImpl

MPU_vTaskSetTimeOutState_Unpriv:
    syscall SYSTEM_CALL_vTaskSetTimeOutState
}
/* *INDENT-ON* */

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskCheckForTimeOut( TimeOut_t * const pxTimeOut,
                                                                 TickType_t * const pxTicksToWait );

    #pragma inline_asm MPU_xTaskCheckForTimeOut

/* Route xTaskCheckForTimeOut through MPU Wrapper V2. */
    BaseType_t MPU_xTaskCheckForTimeOut( FREERTOS_UNUSED_PARAMETER TimeOut_t * const pxTimeOut,
                                         FREERTOS_UNUSED_PARAMETER TickType_t * const pxTicksToWait )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTaskCheckForTimeOut_Unpriv

MPU_xTaskCheckForTimeOut_Priv:
    jr      _MPU_xTaskCheckForTimeOutImpl

MPU_xTaskCheckForTimeOut_Unpriv:
    syscall SYSTEM_CALL_xTaskCheckForTimeOut
}
/* *INDENT-ON* */

/*-----------------------------------------------------------*/

    #if ( configUSE_TASK_NOTIFICATIONS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskGenericNotifyEntry( const xTaskGenericNotifyParams_t * pxParams );

        #pragma inline_asm MPU_xTaskGenericNotifyEntry

/* Route xTaskGenericNotifyEntry through MPU Wrapper V2. */
        BaseType_t MPU_xTaskGenericNotifyEntry( FREERTOS_UNUSED_PARAMETER const xTaskGenericNotifyParams_t * pxParams )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTaskGenericNotifyEntry_Unpriv

MPU_xTaskGenericNotifyEntry_Priv:
    jr      _MPU_xTaskGenericNotifyImpl

MPU_xTaskGenericNotifyEntry_Unpriv:
    syscall SYSTEM_CALL_xTaskGenericNotify
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TASK_NOTIFICATIONS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskGenericNotifyWaitEntry( const xTaskGenericNotifyWaitParams_t * pxParams );

        #pragma inline_asm MPU_xTaskGenericNotifyWaitEntry

/* Route xTaskGenericNotifyWaitEntry through MPU Wrapper V2. */
        BaseType_t MPU_xTaskGenericNotifyWaitEntry( FREERTOS_UNUSED_PARAMETER const xTaskGenericNotifyWaitParams_t * pxParams )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTaskGenericNotifyWaitEntry_Unpriv

MPU_xTaskGenericNotifyWaitEntry_Priv:
    jr      _MPU_xTaskGenericNotifyWaitImpl

MPU_xTaskGenericNotifyWaitEntry_Unpriv:
    syscall SYSTEM_CALL_xTaskGenericNotifyWait
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TASK_NOTIFICATIONS == 1 )
        FREERTOS_NAKED_FUNCTION uint32_t MPU_ulTaskGenericNotifyTake( UBaseType_t uxIndexToWaitOn,
                                                                      BaseType_t xClearCountOnExit,
                                                                      TickType_t xTicksToWait );

        #pragma inline_asm MPU_ulTaskGenericNotifyTake

/* Route ulTaskGenericNotifyTake through MPU Wrapper V2. */
        uint32_t MPU_ulTaskGenericNotifyTake( FREERTOS_UNUSED_PARAMETER UBaseType_t uxIndexToWaitOn,
                                              FREERTOS_UNUSED_PARAMETER BaseType_t xClearCountOnExit,
                                              FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_ulTaskGenericNotifyTake_Unpriv

MPU_ulTaskGenericNotifyTake_Priv:
    jr      _MPU_ulTaskGenericNotifyTakeImpl

MPU_ulTaskGenericNotifyTake_Unpriv:
    syscall SYSTEM_CALL_ulTaskGenericNotifyTake
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TASK_NOTIFICATIONS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTaskGenericNotifyStateClear( TaskHandle_t xTask,
                                                                             UBaseType_t uxIndexToClear );

        #pragma inline_asm MPU_xTaskGenericNotifyStateClear

/* Route xTaskGenericNotifyStateClear through MPU Wrapper V2. */
        BaseType_t MPU_xTaskGenericNotifyStateClear( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask,
                                                     FREERTOS_UNUSED_PARAMETER UBaseType_t uxIndexToClear )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTaskGenericNotifyStateClear_Unpriv

MPU_xTaskGenericNotifyStateClear_Priv:
    jr      _MPU_xTaskGenericNotifyStateClearImpl

MPU_xTaskGenericNotifyStateClear_Unpriv:
    syscall SYSTEM_CALL_xTaskGenericNotifyStateClear
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TASK_NOTIFICATIONS == 1 )
        FREERTOS_NAKED_FUNCTION uint32_t MPU_ulTaskGenericNotifyValueClear( TaskHandle_t xTask,
                                                                            UBaseType_t uxIndexToClear,
                                                                            uint32_t ulBitsToClear );

        #pragma inline_asm MPU_ulTaskGenericNotifyValueClear

/* Route ulTaskGenericNotifyValueClear through MPU Wrapper V2. */
        uint32_t MPU_ulTaskGenericNotifyValueClear( FREERTOS_UNUSED_PARAMETER TaskHandle_t xTask,
                                                    FREERTOS_UNUSED_PARAMETER UBaseType_t uxIndexToClear,
                                                    FREERTOS_UNUSED_PARAMETER uint32_t ulBitsToClear )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_ulTaskGenericNotifyValueClear_Unpriv

MPU_ulTaskGenericNotifyValueClear_Priv:
    jr      _MPU_ulTaskGenericNotifyValueClearImpl

MPU_ulTaskGenericNotifyValueClear_Unpriv:
    syscall SYSTEM_CALL_ulTaskGenericNotifyValueClear
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TASK_NOTIFICATIONS == 1 ) */
/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueueGenericSend( QueueHandle_t xQueue,
                                                              const void * const pvItemToQueue,
                                                              TickType_t xTicksToWait,
                                                              const BaseType_t xCopyPosition );

    #pragma inline_asm MPU_xQueueGenericSend

/* Route xQueueGenericSend through MPU Wrapper V2. */
    BaseType_t MPU_xQueueGenericSend( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue,
                                      FREERTOS_UNUSED_PARAMETER const void * const pvItemToQueue,
                                      FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait,
                                      FREERTOS_UNUSED_PARAMETER const BaseType_t xCopyPosition )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xQueueGenericSend_Unpriv

MPU_xQueueGenericSend_Priv:
    jr      _MPU_xQueueGenericSendImpl

MPU_xQueueGenericSend_Unpriv:
    syscall SYSTEM_CALL_xQueueGenericSend
}
/* *INDENT-ON* */

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxQueueMessagesWaiting( const QueueHandle_t xQueue );

    #pragma inline_asm MPU_uxQueueMessagesWaiting

/* Route uxQueueMessagesWaiting through MPU Wrapper V2. */
    UBaseType_t MPU_uxQueueMessagesWaiting( FREERTOS_UNUSED_PARAMETER const QueueHandle_t xQueue )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_uxQueueMessagesWaiting_Unpriv

MPU_uxQueueMessagesWaiting_Priv:
    jr      _MPU_uxQueueMessagesWaitingImpl

MPU_uxQueueMessagesWaiting_Unpriv:
    syscall SYSTEM_CALL_uxQueueMessagesWaiting
}
/* *INDENT-ON* */

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxQueueSpacesAvailable( const QueueHandle_t xQueue );

    #pragma inline_asm MPU_uxQueueSpacesAvailable

/* Route uxQueueSpacesAvailable through MPU Wrapper V2. */
    UBaseType_t MPU_uxQueueSpacesAvailable( FREERTOS_UNUSED_PARAMETER const QueueHandle_t xQueue )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_uxQueueSpacesAvailable_Unpriv

MPU_uxQueueSpacesAvailable_Priv:
    jr      _MPU_uxQueueSpacesAvailableImpl

MPU_uxQueueSpacesAvailable_Unpriv:
    syscall SYSTEM_CALL_uxQueueSpacesAvailable
}
/* *INDENT-ON* */

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueueReceive( QueueHandle_t xQueue,
                                                          void * const pvBuffer,
                                                          TickType_t xTicksToWait );

    #pragma inline_asm MPU_xQueueReceive

/* Route xQueueReceive through MPU Wrapper V2. */
    BaseType_t MPU_xQueueReceive( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue,
                                  FREERTOS_UNUSED_PARAMETER void * const pvBuffer,
                                  FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xQueueReceive_Unpriv

MPU_xQueueReceive_Priv:
    jr      _MPU_xQueueReceiveImpl

MPU_xQueueReceive_Unpriv:
    syscall SYSTEM_CALL_xQueueReceive
}
/* *INDENT-ON* */

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueuePeek( QueueHandle_t xQueue,
                                                       void * const pvBuffer,
                                                       TickType_t xTicksToWait );

    #pragma inline_asm MPU_xQueuePeek

/* Route xQueuePeek through MPU Wrapper V2. */
    BaseType_t MPU_xQueuePeek( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue,
                               FREERTOS_UNUSED_PARAMETER void * const pvBuffer,
                               FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xQueuePeek_Unpriv

MPU_xQueuePeek_Priv:
    jr      _MPU_xQueuePeekImpl

MPU_xQueuePeek_Unpriv:
    syscall SYSTEM_CALL_xQueuePeek
}
/* *INDENT-ON* */

/*-----------------------------------------------------------*/

    FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueueSemaphoreTake( QueueHandle_t xQueue,
                                                                TickType_t xTicksToWait );

    #pragma inline_asm MPU_xQueueSemaphoreTake

/* Route xQueueSemaphoreTake through MPU Wrapper V2. */
    BaseType_t MPU_xQueueSemaphoreTake( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue,
                                        FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xQueueSemaphoreTake_Unpriv

MPU_xQueueSemaphoreTake_Priv:
    jr      _MPU_xQueueSemaphoreTakeImpl

MPU_xQueueSemaphoreTake_Unpriv:
    syscall SYSTEM_CALL_xQueueSemaphoreTake
}
/* *INDENT-ON* */

/*-----------------------------------------------------------*/

    #if ( ( configUSE_MUTEXES == 1 ) && ( INCLUDE_xSemaphoreGetMutexHolder == 1 ) )
        FREERTOS_NAKED_FUNCTION TaskHandle_t MPU_xQueueGetMutexHolder( QueueHandle_t xSemaphore );

        #pragma inline_asm MPU_xQueueGetMutexHolder

/* Route xQueueGetMutexHolder through MPU Wrapper V2. */
        TaskHandle_t MPU_xQueueGetMutexHolder( FREERTOS_UNUSED_PARAMETER QueueHandle_t xSemaphore )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xQueueGetMutexHolder_Unpriv

MPU_xQueueGetMutexHolder_Priv:
    jr      _MPU_xQueueGetMutexHolderImpl

MPU_xQueueGetMutexHolder_Unpriv:
    syscall SYSTEM_CALL_xQueueGetMutexHolder
}
/* *INDENT-ON* */

    #endif /* if ( ( configUSE_MUTEXES == 1 ) && ( INCLUDE_xSemaphoreGetMutexHolder == 1 ) ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_RECURSIVE_MUTEXES == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueueTakeMutexRecursive( QueueHandle_t xMutex,
                                                                         TickType_t xTicksToWait );

        #pragma inline_asm MPU_xQueueTakeMutexRecursive

/* Route xQueueTakeMutexRecursive through MPU Wrapper V2. */
        BaseType_t MPU_xQueueTakeMutexRecursive( FREERTOS_UNUSED_PARAMETER QueueHandle_t xMutex,
                                                 FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xQueueTakeMutexRecursive_Unpriv

MPU_xQueueTakeMutexRecursive_Priv:
    jr      _MPU_xQueueTakeMutexRecursiveImpl

MPU_xQueueTakeMutexRecursive_Unpriv:
    syscall SYSTEM_CALL_xQueueTakeMutexRecursive
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_RECURSIVE_MUTEXES == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_RECURSIVE_MUTEXES == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueueGiveMutexRecursive( QueueHandle_t xMutex );

        #pragma inline_asm MPU_xQueueGiveMutexRecursive

/* Route xQueueGiveMutexRecursive through MPU Wrapper V2. */
        BaseType_t MPU_xQueueGiveMutexRecursive( FREERTOS_UNUSED_PARAMETER QueueHandle_t xMutex )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xQueueGiveMutexRecursive_Unpriv

MPU_xQueueGiveMutexRecursive_Priv:
    jr      _MPU_xQueueGiveMutexRecursiveImpl

MPU_xQueueGiveMutexRecursive_Unpriv:
    syscall SYSTEM_CALL_xQueueGiveMutexRecursive
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_RECURSIVE_MUTEXES == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_QUEUE_SETS == 1 )
        FREERTOS_NAKED_FUNCTION QueueSetMemberHandle_t MPU_xQueueSelectFromSet( QueueSetHandle_t xQueueSet,
                                                                                const TickType_t xTicksToWait );

        #pragma inline_asm MPU_xQueueSelectFromSet

/* Route xQueueSelectFromSet through MPU Wrapper V2. */
        QueueSetMemberHandle_t MPU_xQueueSelectFromSet( FREERTOS_UNUSED_PARAMETER QueueSetHandle_t xQueueSet,
                                                        FREERTOS_UNUSED_PARAMETER const TickType_t xTicksToWait )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xQueueSelectFromSet_Unpriv

MPU_xQueueSelectFromSet_Priv:
    jr      _MPU_xQueueSelectFromSetImpl

MPU_xQueueSelectFromSet_Unpriv:
    syscall SYSTEM_CALL_xQueueSelectFromSet
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_QUEUE_SETS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_QUEUE_SETS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xQueueAddToSet( QueueSetMemberHandle_t xQueueOrSemaphore,
                                                               QueueSetHandle_t xQueueSet );

        #pragma inline_asm MPU_xQueueAddToSet

/* Route xQueueAddToSet through MPU Wrapper V2. */
        BaseType_t MPU_xQueueAddToSet( FREERTOS_UNUSED_PARAMETER QueueSetMemberHandle_t xQueueOrSemaphore,
                                       FREERTOS_UNUSED_PARAMETER QueueSetHandle_t xQueueSet )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xQueueAddToSet_Unpriv

MPU_xQueueAddToSet_Priv:
    jr      _MPU_xQueueAddToSetImpl

MPU_xQueueAddToSet_Unpriv:
    syscall SYSTEM_CALL_xQueueAddToSet
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_QUEUE_SETS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configQUEUE_REGISTRY_SIZE > 0 )
        FREERTOS_NAKED_FUNCTION void MPU_vQueueAddToRegistry( QueueHandle_t xQueue,
                                                              const char * pcName );

        #pragma inline_asm MPU_vQueueAddToRegistry

/* Route vQueueAddToRegistry through MPU Wrapper V2. */
        void MPU_vQueueAddToRegistry( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue,
                                      FREERTOS_UNUSED_PARAMETER const char * pcName )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_vQueueAddToRegistry_Unpriv

MPU_vQueueAddToRegistry_Priv:
    jr      _MPU_vQueueAddToRegistryImpl

MPU_vQueueAddToRegistry_Unpriv:
    syscall SYSTEM_CALL_vQueueAddToRegistry
}
/* *INDENT-ON* */

    #endif /* if ( configQUEUE_REGISTRY_SIZE > 0 ) */
/*-----------------------------------------------------------*/

    #if ( configQUEUE_REGISTRY_SIZE > 0 )
        FREERTOS_NAKED_FUNCTION void MPU_vQueueUnregisterQueue( QueueHandle_t xQueue );

        #pragma inline_asm MPU_vQueueUnregisterQueue

/* Route vQueueUnregisterQueue through MPU Wrapper V2. */
        void MPU_vQueueUnregisterQueue( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_vQueueUnregisterQueue_Unpriv

MPU_vQueueUnregisterQueue_Priv:
    jr      _MPU_vQueueUnregisterQueueImpl

MPU_vQueueUnregisterQueue_Unpriv:
    syscall SYSTEM_CALL_vQueueUnregisterQueue
}
/* *INDENT-ON* */

    #endif /* if ( configQUEUE_REGISTRY_SIZE > 0 ) */
/*-----------------------------------------------------------*/

    #if ( configQUEUE_REGISTRY_SIZE > 0 )
        FREERTOS_NAKED_FUNCTION const char * MPU_pcQueueGetName( QueueHandle_t xQueue );

        #pragma inline_asm MPU_pcQueueGetName

/* Route pcQueueGetName through MPU Wrapper V2. */
        const char * MPU_pcQueueGetName( FREERTOS_UNUSED_PARAMETER QueueHandle_t xQueue )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_pcQueueGetName_Unpriv

MPU_pcQueueGetName_Priv:
    jr      _MPU_pcQueueGetNameImpl

MPU_pcQueueGetName_Unpriv:
    syscall SYSTEM_CALL_pcQueueGetName
}
/* *INDENT-ON* */

    #endif /* if ( configQUEUE_REGISTRY_SIZE > 0 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION void * MPU_pvTimerGetTimerID( const TimerHandle_t xTimer );

        #pragma inline_asm MPU_pvTimerGetTimerID

/* Route pvTimerGetTimerID through MPU Wrapper V2. */
        void * MPU_pvTimerGetTimerID( FREERTOS_UNUSED_PARAMETER const TimerHandle_t xTimer )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_pvTimerGetTimerID_Unpriv

MPU_pvTimerGetTimerID_Priv:
    jr      _MPU_pvTimerGetTimerIDImpl

MPU_pvTimerGetTimerID_Unpriv:
    syscall SYSTEM_CALL_pvTimerGetTimerID
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTimerSetTimerID( TimerHandle_t xTimer,
                                                           void * pvNewID );

        #pragma inline_asm MPU_vTimerSetTimerID

/* Route vTimerSetTimerID through MPU Wrapper V2. */
        void MPU_vTimerSetTimerID( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer,
                                   FREERTOS_UNUSED_PARAMETER void * pvNewID )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_vTimerSetTimerID_Unpriv

MPU_vTimerSetTimerID_Priv:
    jr      _MPU_vTimerSetTimerIDImpl

MPU_vTimerSetTimerID_Unpriv:
    syscall SYSTEM_CALL_vTimerSetTimerID
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTimerIsTimerActive( TimerHandle_t xTimer );

        #pragma inline_asm MPU_xTimerIsTimerActive

/* Route xTimerIsTimerActive through MPU Wrapper V2. */
        BaseType_t MPU_xTimerIsTimerActive( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTimerIsTimerActive_Unpriv

MPU_xTimerIsTimerActive_Priv:
    jr      _MPU_xTimerIsTimerActiveImpl

MPU_xTimerIsTimerActive_Unpriv:
    syscall SYSTEM_CALL_xTimerIsTimerActive
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION TaskHandle_t MPU_xTimerGetTimerDaemonTaskHandle( void );

        #pragma inline_asm MPU_xTimerGetTimerDaemonTaskHandle

/* Route xTimerGetTimerDaemonTaskHandle through MPU Wrapper V2. */
        TaskHandle_t MPU_xTimerGetTimerDaemonTaskHandle( void )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTimerGetTimerDaemonTaskHandle_Unpriv

MPU_xTimerGetTimerDaemonTaskHandle_Priv:
    jr      _MPU_xTimerGetTimerDaemonTaskHandleImpl

MPU_xTimerGetTimerDaemonTaskHandle_Unpriv:
    syscall SYSTEM_CALL_xTimerGetTimerDaemonTaskHandle
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTimerGenericCommandFromTaskEntry( const xTimerGenericCommandFromTaskParams_t * pxParams );

        #pragma inline_asm MPU_xTimerGenericCommandFromTaskEntry

/* Route xTimerGenericCommandFromTaskEntry through MPU Wrapper V2. */
        BaseType_t MPU_xTimerGenericCommandFromTaskEntry( FREERTOS_UNUSED_PARAMETER const xTimerGenericCommandFromTaskParams_t * pxParams )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTimerGenericCommandFromTaskEntry_Unpriv

MPU_xTimerGenericCommandFromTaskEntry_Priv:
    jr      _MPU_xTimerGenericCommandFromTaskImpl

MPU_xTimerGenericCommandFromTaskEntry_Unpriv:
    syscall SYSTEM_CALL_xTimerGenericCommandFromTask
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION const char * MPU_pcTimerGetName( TimerHandle_t xTimer );

        #pragma inline_asm MPU_pcTimerGetName

/* Route pcTimerGetName through MPU Wrapper V2. */
        const char * MPU_pcTimerGetName( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_pcTimerGetName_Unpriv

MPU_pcTimerGetName_Priv:
    jr      _MPU_pcTimerGetNameImpl

MPU_pcTimerGetName_Unpriv:
    syscall SYSTEM_CALL_pcTimerGetName
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION void MPU_vTimerSetReloadMode( TimerHandle_t xTimer,
                                                              const BaseType_t xAutoReload );

        #pragma inline_asm MPU_vTimerSetReloadMode

/* Route vTimerSetReloadMode through MPU Wrapper V2. */
        void MPU_vTimerSetReloadMode( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer,
                                      FREERTOS_UNUSED_PARAMETER const BaseType_t xAutoReload )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_vTimerSetReloadMode_Unpriv

MPU_vTimerSetReloadMode_Priv:
    jr      _MPU_vTimerSetReloadModeImpl

MPU_vTimerSetReloadMode_Unpriv:
    syscall SYSTEM_CALL_vTimerSetReloadMode
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xTimerGetReloadMode( TimerHandle_t xTimer );

        #pragma inline_asm MPU_xTimerGetReloadMode

/* Route xTimerGetReloadMode through MPU Wrapper V2. */
        BaseType_t MPU_xTimerGetReloadMode( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTimerGetReloadMode_Unpriv

MPU_xTimerGetReloadMode_Priv:
    jr      _MPU_xTimerGetReloadModeImpl

MPU_xTimerGetReloadMode_Unpriv:
    syscall SYSTEM_CALL_xTimerGetReloadMode
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxTimerGetReloadMode( TimerHandle_t xTimer );

        #pragma inline_asm MPU_uxTimerGetReloadMode

/* Route uxTimerGetReloadMode through MPU Wrapper V2. */
        UBaseType_t MPU_uxTimerGetReloadMode( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_uxTimerGetReloadMode_Unpriv

MPU_uxTimerGetReloadMode_Priv:
    jr      _MPU_uxTimerGetReloadModeImpl

MPU_uxTimerGetReloadMode_Unpriv:
    syscall SYSTEM_CALL_uxTimerGetReloadMode
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION TickType_t MPU_xTimerGetPeriod( TimerHandle_t xTimer );

        #pragma inline_asm MPU_xTimerGetPeriod

/* Route xTimerGetPeriod through MPU Wrapper V2. */
        TickType_t MPU_xTimerGetPeriod( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTimerGetPeriod_Unpriv

MPU_xTimerGetPeriod_Priv:
    jr      _MPU_xTimerGetPeriodImpl

MPU_xTimerGetPeriod_Unpriv:
    syscall SYSTEM_CALL_xTimerGetPeriod
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_TIMERS == 1 )
        FREERTOS_NAKED_FUNCTION TickType_t MPU_xTimerGetExpiryTime( TimerHandle_t xTimer );

        #pragma inline_asm MPU_xTimerGetExpiryTime

/* Route xTimerGetExpiryTime through MPU Wrapper V2. */
        TickType_t MPU_xTimerGetExpiryTime( FREERTOS_UNUSED_PARAMETER TimerHandle_t xTimer )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xTimerGetExpiryTime_Unpriv

MPU_xTimerGetExpiryTime_Priv:
    jr      _MPU_xTimerGetExpiryTimeImpl

MPU_xTimerGetExpiryTime_Unpriv:
    syscall SYSTEM_CALL_xTimerGetExpiryTime
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_TIMERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_EVENT_GROUPS == 1 )
        FREERTOS_NAKED_FUNCTION EventBits_t MPU_xEventGroupWaitBitsEntry( const xEventGroupWaitBitsParams_t * pxParams );

        #pragma inline_asm MPU_xEventGroupWaitBitsEntry

/* Route xEventGroupWaitBitsEntry through MPU Wrapper V2. */
        EventBits_t MPU_xEventGroupWaitBitsEntry( FREERTOS_UNUSED_PARAMETER const xEventGroupWaitBitsParams_t * pxParams )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xEventGroupWaitBitsEntry_Unpriv

MPU_xEventGroupWaitBitsEntry_Priv:
    jr      _MPU_xEventGroupWaitBitsImpl

MPU_xEventGroupWaitBitsEntry_Unpriv:
    syscall SYSTEM_CALL_xEventGroupWaitBits
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_EVENT_GROUPS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_EVENT_GROUPS == 1 )
        FREERTOS_NAKED_FUNCTION EventBits_t MPU_xEventGroupClearBits( EventGroupHandle_t xEventGroup,
                                                                      const EventBits_t uxBitsToClear );

        #pragma inline_asm MPU_xEventGroupClearBits

/* Route xEventGroupClearBits through MPU Wrapper V2. */
        EventBits_t MPU_xEventGroupClearBits( FREERTOS_UNUSED_PARAMETER EventGroupHandle_t xEventGroup,
                                              FREERTOS_UNUSED_PARAMETER const EventBits_t uxBitsToClear )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xEventGroupClearBits_Unpriv

MPU_xEventGroupClearBits_Priv:
    jr      _MPU_xEventGroupClearBitsImpl

MPU_xEventGroupClearBits_Unpriv:
    syscall SYSTEM_CALL_xEventGroupClearBits
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_EVENT_GROUPS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_EVENT_GROUPS == 1 )
        FREERTOS_NAKED_FUNCTION EventBits_t MPU_xEventGroupSetBits( EventGroupHandle_t xEventGroup,
                                                                    const EventBits_t uxBitsToSet );

        #pragma inline_asm MPU_xEventGroupSetBits

/* Route xEventGroupSetBits through MPU Wrapper V2. */
        EventBits_t MPU_xEventGroupSetBits( FREERTOS_UNUSED_PARAMETER EventGroupHandle_t xEventGroup,
                                            FREERTOS_UNUSED_PARAMETER const EventBits_t uxBitsToSet )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xEventGroupSetBits_Unpriv

MPU_xEventGroupSetBits_Priv:
    jr      _MPU_xEventGroupSetBitsImpl

MPU_xEventGroupSetBits_Unpriv:
    syscall SYSTEM_CALL_xEventGroupSetBits
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_EVENT_GROUPS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_EVENT_GROUPS == 1 )
        FREERTOS_NAKED_FUNCTION EventBits_t MPU_xEventGroupSync( EventGroupHandle_t xEventGroup,
                                                                 const EventBits_t uxBitsToSet,
                                                                 const EventBits_t uxBitsToWaitFor,
                                                                 TickType_t xTicksToWait );

        #pragma inline_asm MPU_xEventGroupSync

/* Route xEventGroupSync through MPU Wrapper V2. */
        EventBits_t MPU_xEventGroupSync( FREERTOS_UNUSED_PARAMETER EventGroupHandle_t xEventGroup,
                                         FREERTOS_UNUSED_PARAMETER const EventBits_t uxBitsToSet,
                                         FREERTOS_UNUSED_PARAMETER const EventBits_t uxBitsToWaitFor,
                                         FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xEventGroupSync_Unpriv

MPU_xEventGroupSync_Priv:
    jr      _MPU_xEventGroupSyncImpl

MPU_xEventGroupSync_Unpriv:
    syscall SYSTEM_CALL_xEventGroupSync
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_EVENT_GROUPS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( ( configUSE_EVENT_GROUPS == 1 ) && ( configUSE_TRACE_FACILITY == 1 ) )

        FREERTOS_NAKED_FUNCTION UBaseType_t MPU_uxEventGroupGetNumber( void * xEventGroup );

        #pragma inline_asm MPU_uxEventGroupGetNumber

/* Route uxEventGroupGetNumber through MPU Wrapper V2. */
        UBaseType_t MPU_uxEventGroupGetNumber( FREERTOS_UNUSED_PARAMETER void * xEventGroup )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_uxEventGroupGetNumber_Unpriv

MPU_uxEventGroupGetNumber_Priv:
    jr      _MPU_uxEventGroupGetNumberImpl

MPU_uxEventGroupGetNumber_Unpriv:
    syscall SYSTEM_CALL_uxEventGroupGetNumber
}
/* *INDENT-ON* */

    #endif /* if ( ( configUSE_EVENT_GROUPS == 1 ) && ( configUSE_TRACE_FACILITY == 1 ) ) */
/*-----------------------------------------------------------*/

    #if ( ( configUSE_EVENT_GROUPS == 1 ) && ( configUSE_TRACE_FACILITY == 1 ) )

        FREERTOS_NAKED_FUNCTION void MPU_vEventGroupSetNumber( void * xEventGroup,
                                                               UBaseType_t uxEventGroupNumber );

        #pragma inline_asm MPU_vEventGroupSetNumber

/* Route vEventGroupSetNumber through MPU Wrapper V2. */
        void MPU_vEventGroupSetNumber( FREERTOS_UNUSED_PARAMETER void * xEventGroup,
                                       FREERTOS_UNUSED_PARAMETER UBaseType_t uxEventGroupNumber )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_vEventGroupSetNumber_Unpriv

MPU_vEventGroupSetNumber_Priv:
    jr      _MPU_vEventGroupSetNumberImpl

MPU_vEventGroupSetNumber_Unpriv:
    syscall SYSTEM_CALL_vEventGroupSetNumber
}
/* *INDENT-ON* */

    #endif /* if ( ( configUSE_EVENT_GROUPS == 1 ) && ( configUSE_TRACE_FACILITY == 1 ) ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION size_t MPU_xStreamBufferSend( StreamBufferHandle_t xStreamBuffer,
                                                              const void * pvTxData,
                                                              size_t xDataLengthBytes,
                                                              TickType_t xTicksToWait );

        #pragma inline_asm MPU_xStreamBufferSend

/* Route xStreamBufferSend through MPU Wrapper V2. */
        size_t MPU_xStreamBufferSend( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer,
                                      FREERTOS_UNUSED_PARAMETER const void * pvTxData,
                                      FREERTOS_UNUSED_PARAMETER size_t xDataLengthBytes,
                                      FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xStreamBufferSend_Unpriv

MPU_xStreamBufferSend_Priv:
    jr      _MPU_xStreamBufferSendImpl

MPU_xStreamBufferSend_Unpriv:
    syscall SYSTEM_CALL_xStreamBufferSend
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION size_t MPU_xStreamBufferReceive( StreamBufferHandle_t xStreamBuffer,
                                                                 void * pvRxData,
                                                                 size_t xBufferLengthBytes,
                                                                 TickType_t xTicksToWait );

        #pragma inline_asm MPU_xStreamBufferReceive

/* Route xStreamBufferReceive through MPU Wrapper V2. */
        size_t MPU_xStreamBufferReceive( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer,
                                         FREERTOS_UNUSED_PARAMETER void * pvRxData,
                                         FREERTOS_UNUSED_PARAMETER size_t xBufferLengthBytes,
                                         FREERTOS_UNUSED_PARAMETER TickType_t xTicksToWait )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xStreamBufferReceive_Unpriv

MPU_xStreamBufferReceive_Priv:
    jr      _MPU_xStreamBufferReceiveImpl

MPU_xStreamBufferReceive_Unpriv:
    syscall SYSTEM_CALL_xStreamBufferReceive
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xStreamBufferIsFull( StreamBufferHandle_t xStreamBuffer );

        #pragma inline_asm MPU_xStreamBufferIsFull

/* Route xStreamBufferIsFull through MPU Wrapper V2. */
        BaseType_t MPU_xStreamBufferIsFull( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xStreamBufferIsFull_Unpriv

MPU_xStreamBufferIsFull_Priv:
    jr      _MPU_xStreamBufferIsFullImpl

MPU_xStreamBufferIsFull_Unpriv:
    syscall SYSTEM_CALL_xStreamBufferIsFull
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xStreamBufferIsEmpty( StreamBufferHandle_t xStreamBuffer );

        #pragma inline_asm MPU_xStreamBufferIsEmpty

/* Route xStreamBufferIsEmpty through MPU Wrapper V2. */
        BaseType_t MPU_xStreamBufferIsEmpty( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xStreamBufferIsEmpty_Unpriv

MPU_xStreamBufferIsEmpty_Priv:
    jr      _MPU_xStreamBufferIsEmptyImpl

MPU_xStreamBufferIsEmpty_Unpriv:
    syscall SYSTEM_CALL_xStreamBufferIsEmpty
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION size_t MPU_xStreamBufferSpacesAvailable( StreamBufferHandle_t xStreamBuffer );

        #pragma inline_asm MPU_xStreamBufferSpacesAvailable

/* Route xStreamBufferSpacesAvailable through MPU Wrapper V2. */
        size_t MPU_xStreamBufferSpacesAvailable( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xStreamBufferSpacesAvailable_Unpriv

MPU_xStreamBufferSpacesAvailable_Priv:
    jr      _MPU_xStreamBufferSpacesAvailableImpl

MPU_xStreamBufferSpacesAvailable_Unpriv:
    syscall SYSTEM_CALL_xStreamBufferSpacesAvailable
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION size_t MPU_xStreamBufferBytesAvailable( StreamBufferHandle_t xStreamBuffer );

        #pragma inline_asm MPU_xStreamBufferBytesAvailable

/* Route xStreamBufferBytesAvailable through MPU Wrapper V2. */
        size_t MPU_xStreamBufferBytesAvailable( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xStreamBufferBytesAvailable_Unpriv

MPU_xStreamBufferBytesAvailable_Priv:
    jr      _MPU_xStreamBufferBytesAvailableImpl

MPU_xStreamBufferBytesAvailable_Unpriv:
    syscall SYSTEM_CALL_xStreamBufferBytesAvailable
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION BaseType_t MPU_xStreamBufferSetTriggerLevel( StreamBufferHandle_t xStreamBuffer,
                                                                             size_t xTriggerLevel );

        #pragma inline_asm MPU_xStreamBufferSetTriggerLevel

/* Route xStreamBufferSetTriggerLevel through MPU Wrapper V2. */
        BaseType_t MPU_xStreamBufferSetTriggerLevel( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer,
                                                     FREERTOS_UNUSED_PARAMETER size_t xTriggerLevel )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xStreamBufferSetTriggerLevel_Unpriv

MPU_xStreamBufferSetTriggerLevel_Priv:
    jr      _MPU_xStreamBufferSetTriggerLevelImpl

MPU_xStreamBufferSetTriggerLevel_Unpriv:
    syscall SYSTEM_CALL_xStreamBufferSetTriggerLevel
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #if ( configUSE_STREAM_BUFFERS == 1 )
        FREERTOS_NAKED_FUNCTION size_t MPU_xStreamBufferNextMessageLengthBytes( StreamBufferHandle_t xStreamBuffer );

        #pragma inline_asm MPU_xStreamBufferNextMessageLengthBytes

/* Route xStreamBufferNextMessageLengthBytes through MPU Wrapper V2. */
        size_t MPU_xStreamBufferNextMessageLengthBytes( FREERTOS_UNUSED_PARAMETER StreamBufferHandle_t xStreamBuffer )
/* *INDENT-OFF* */
{
    ; Read PSW.UM to identify the current execution mode.
    pushsp  r6, r6
    stsr    5, r6, 0
    shr     30, r6
    andi    1, r6, r6
    popsp   r6, r6
    bnz     MPU_xStreamBufferNextMessageLengthBytes_Unpriv

MPU_xStreamBufferNextMessageLengthBytes_Priv:
    jr      _MPU_xStreamBufferNextMessageLengthBytesImpl

MPU_xStreamBufferNextMessageLengthBytes_Unpriv:
    syscall SYSTEM_CALL_xStreamBufferNextMessageLengthBytes
}
/* *INDENT-ON* */

    #endif /* if ( configUSE_STREAM_BUFFERS == 1 ) */
/*-----------------------------------------------------------*/

    #pragma section default

/* Remove the macros used only by this Wrapper V2 implementation. */
    #undef portFIRST_RESERVED_SYSTEM_CALL_NUMBER
    #undef FREERTOS_UNUSED_PARAMETER
    #undef FREERTOS_NAKED_FUNCTION

#endif /* if ( ( configENABLE_MPU == 1 ) && ( configUSE_MPU_WRAPPERS_V1 == 0 ) ) */
