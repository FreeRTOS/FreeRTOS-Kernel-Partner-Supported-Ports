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
        SECTION freertos_system_calls:CODE:NOROOT (2)

/*-----------------------------------------------------------*/

/* Scheduler includes. */
#include "FreeRTOSConfig.h"
#include "mpu_syscall_numbers.h"

/*
 * Set configUSE_MPU_WRAPPERS_V1 to 1 to use MPU wrappers v1.
 * Same default as FreeRTOS.h, which the assembler does not read.
 */
#ifndef configUSE_MPU_WRAPPERS_V1
    #define configUSE_MPU_WRAPPERS_V1    0
#endif

/*-----------------------------------------------------------*/

#if ( ( configENABLE_MPU == 1 ) && ( configUSE_MPU_WRAPPERS_V1 == 0 ) )

#define portFIRST_RESERVED_SYSTEM_CALL_NUMBER    (100U)

/* Keep Wrapper V2 numbers below the port-reserved system-call range. */
#if (NUM_SYSTEM_CALLS > portFIRST_RESERVED_SYSTEM_CALL_NUMBER)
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
 * Keep the branch labels local to avoid duplicate labels.
 */

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTaskDelayUntilImpl
        PUBLIC  _MPU_xTaskDelayUntil
/* Route xTaskDelayUntil through MPU Wrapper V2. */
_MPU_xTaskDelayUntil:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskDelayUntil_Unpriv

MPU_xTaskDelayUntil_Priv:
        jr      _MPU_xTaskDelayUntilImpl

MPU_xTaskDelayUntil_Unpriv:
        syscall SYSTEM_CALL_xTaskDelayUntil

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTaskAbortDelayImpl
        PUBLIC  _MPU_xTaskAbortDelay
/* Route xTaskAbortDelay through MPU Wrapper V2. */
_MPU_xTaskAbortDelay:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskAbortDelay_Unpriv

MPU_xTaskAbortDelay_Priv:
        jr      _MPU_xTaskAbortDelayImpl

MPU_xTaskAbortDelay_Unpriv:
        syscall SYSTEM_CALL_xTaskAbortDelay

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_vTaskDelayImpl
        PUBLIC  _MPU_vTaskDelay
/* Route vTaskDelay through MPU Wrapper V2. */
_MPU_vTaskDelay:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskDelay_Unpriv

MPU_vTaskDelay_Priv:
        jr      _MPU_vTaskDelayImpl

MPU_vTaskDelay_Unpriv:
        syscall SYSTEM_CALL_vTaskDelay

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_uxTaskPriorityGetImpl
        PUBLIC  _MPU_uxTaskPriorityGet
/* Route uxTaskPriorityGet through MPU Wrapper V2. */
_MPU_uxTaskPriorityGet:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxTaskPriorityGet_Unpriv

MPU_uxTaskPriorityGet_Priv:
        jr      _MPU_uxTaskPriorityGetImpl

MPU_uxTaskPriorityGet_Unpriv:
        syscall SYSTEM_CALL_uxTaskPriorityGet

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_eTaskGetStateImpl
        PUBLIC  _MPU_eTaskGetState
/* Route eTaskGetState through MPU Wrapper V2. */
_MPU_eTaskGetState:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_eTaskGetState_Unpriv

MPU_eTaskGetState_Priv:
        jr      _MPU_eTaskGetStateImpl

MPU_eTaskGetState_Unpriv:
        syscall SYSTEM_CALL_eTaskGetState

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_vTaskGetInfoImpl
        PUBLIC  _MPU_vTaskGetInfo
/* Route vTaskGetInfo through MPU Wrapper V2. */
_MPU_vTaskGetInfo:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskGetInfo_Unpriv

MPU_vTaskGetInfo_Priv:
        jr      _MPU_vTaskGetInfoImpl

MPU_vTaskGetInfo_Unpriv:
        syscall SYSTEM_CALL_vTaskGetInfo

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTaskGetIdleTaskHandleImpl
        PUBLIC  _MPU_xTaskGetIdleTaskHandle
/* Route xTaskGetIdleTaskHandle through MPU Wrapper V2. */
_MPU_xTaskGetIdleTaskHandle:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGetIdleTaskHandle_Unpriv

MPU_xTaskGetIdleTaskHandle_Priv:
        jr      _MPU_xTaskGetIdleTaskHandleImpl

MPU_xTaskGetIdleTaskHandle_Unpriv:
        syscall SYSTEM_CALL_xTaskGetIdleTaskHandle

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_vTaskSuspendImpl
        PUBLIC  _MPU_vTaskSuspend
/* Route vTaskSuspend through MPU Wrapper V2. */
_MPU_vTaskSuspend:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskSuspend_Unpriv

MPU_vTaskSuspend_Priv:
        jr      _MPU_vTaskSuspendImpl

MPU_vTaskSuspend_Unpriv:
        syscall SYSTEM_CALL_vTaskSuspend

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_vTaskResumeImpl
        PUBLIC  _MPU_vTaskResume
/* Route vTaskResume through MPU Wrapper V2. */
_MPU_vTaskResume:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskResume_Unpriv

MPU_vTaskResume_Priv:
        jr      _MPU_vTaskResumeImpl

MPU_vTaskResume_Unpriv:
        syscall SYSTEM_CALL_vTaskResume

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTaskGetTickCountImpl
        PUBLIC  _MPU_xTaskGetTickCount
/* Route xTaskGetTickCount through MPU Wrapper V2. */
_MPU_xTaskGetTickCount:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGetTickCount_Unpriv

MPU_xTaskGetTickCount_Priv:
        jr      _MPU_xTaskGetTickCountImpl

MPU_xTaskGetTickCount_Unpriv:
        syscall SYSTEM_CALL_xTaskGetTickCount

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_uxTaskGetNumberOfTasksImpl
        PUBLIC  _MPU_uxTaskGetNumberOfTasks
/* Route uxTaskGetNumberOfTasks through MPU Wrapper V2. */
_MPU_uxTaskGetNumberOfTasks:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxTaskGetNumberOfTasks_Unpriv

MPU_uxTaskGetNumberOfTasks_Priv:
        jr      _MPU_uxTaskGetNumberOfTasksImpl

MPU_uxTaskGetNumberOfTasks_Unpriv:
        syscall SYSTEM_CALL_uxTaskGetNumberOfTasks

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_ulTaskGetRunTimeCounterImpl
        PUBLIC  _MPU_ulTaskGetRunTimeCounter
/* Route ulTaskGetRunTimeCounter through MPU Wrapper V2. */
_MPU_ulTaskGetRunTimeCounter:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_ulTaskGetRunTimeCounter_Unpriv

MPU_ulTaskGetRunTimeCounter_Priv:
        jr      _MPU_ulTaskGetRunTimeCounterImpl

MPU_ulTaskGetRunTimeCounter_Unpriv:
        syscall SYSTEM_CALL_ulTaskGetRunTimeCounter

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_ulTaskGetRunTimePercentImpl
        PUBLIC  _MPU_ulTaskGetRunTimePercent
/* Route ulTaskGetRunTimePercent through MPU Wrapper V2. */
_MPU_ulTaskGetRunTimePercent:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_ulTaskGetRunTimePercent_Unpriv

MPU_ulTaskGetRunTimePercent_Priv:
        jr      _MPU_ulTaskGetRunTimePercentImpl

MPU_ulTaskGetRunTimePercent_Unpriv:
        syscall SYSTEM_CALL_ulTaskGetRunTimePercent

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_ulTaskGetIdleRunTimePercentImpl
        PUBLIC  _MPU_ulTaskGetIdleRunTimePercent
/* Route ulTaskGetIdleRunTimePercent through MPU Wrapper V2. */
_MPU_ulTaskGetIdleRunTimePercent:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_ulTaskGetIdleRunTimePercent_Unpriv

MPU_ulTaskGetIdleRunTimePercent_Priv:
        jr      _MPU_ulTaskGetIdleRunTimePercentImpl

MPU_ulTaskGetIdleRunTimePercent_Unpriv:
        syscall SYSTEM_CALL_ulTaskGetIdleRunTimePercent

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_ulTaskGetIdleRunTimeCounterImpl
        PUBLIC  _MPU_ulTaskGetIdleRunTimeCounter
/* Route ulTaskGetIdleRunTimeCounter through MPU Wrapper V2. */
_MPU_ulTaskGetIdleRunTimeCounter:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_ulTaskGetIdleRunTimeCounter_Unpriv

MPU_ulTaskGetIdleRunTimeCounter_Priv:
        jr      _MPU_ulTaskGetIdleRunTimeCounterImpl

MPU_ulTaskGetIdleRunTimeCounter_Unpriv:
        syscall SYSTEM_CALL_ulTaskGetIdleRunTimeCounter

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_vTaskSetApplicationTaskTagImpl
        PUBLIC  _MPU_vTaskSetApplicationTaskTag
/* Route vTaskSetApplicationTaskTag through MPU Wrapper V2. */
_MPU_vTaskSetApplicationTaskTag:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskSetApplicationTaskTag_Unpriv

MPU_vTaskSetApplicationTaskTag_Priv:
        jr      _MPU_vTaskSetApplicationTaskTagImpl

MPU_vTaskSetApplicationTaskTag_Unpriv:
        syscall SYSTEM_CALL_vTaskSetApplicationTaskTag

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTaskGetApplicationTaskTagImpl
        PUBLIC  _MPU_xTaskGetApplicationTaskTag
/* Route xTaskGetApplicationTaskTag through MPU Wrapper V2. */
_MPU_xTaskGetApplicationTaskTag:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGetApplicationTaskTag_Unpriv

MPU_xTaskGetApplicationTaskTag_Priv:
        jr      _MPU_xTaskGetApplicationTaskTagImpl

MPU_xTaskGetApplicationTaskTag_Unpriv:
        syscall SYSTEM_CALL_xTaskGetApplicationTaskTag

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_vTaskSetThreadLocalStoragePointerImpl
        PUBLIC  _MPU_vTaskSetThreadLocalStoragePointer
/* Route vTaskSetThreadLocalStoragePointer through MPU Wrapper V2. */
_MPU_vTaskSetThreadLocalStoragePointer:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskSetThreadLocalStoragePointer_Unpriv

MPU_vTaskSetThreadLocalStoragePointer_Priv:
        jr      _MPU_vTaskSetThreadLocalStoragePointerImpl

MPU_vTaskSetThreadLocalStoragePointer_Unpriv:
        syscall SYSTEM_CALL_vTaskSetThreadLocalStoragePointer

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_pvTaskGetThreadLocalStoragePointerImpl
        PUBLIC  _MPU_pvTaskGetThreadLocalStoragePointer
/* Route pvTaskGetThreadLocalStoragePointer through MPU Wrapper V2. */
_MPU_pvTaskGetThreadLocalStoragePointer:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_pvTaskGetThreadLocalStoragePointer_Unpriv

MPU_pvTaskGetThreadLocalStoragePointer_Priv:
        jr      _MPU_pvTaskGetThreadLocalStoragePointerImpl

MPU_pvTaskGetThreadLocalStoragePointer_Unpriv:
        syscall SYSTEM_CALL_pvTaskGetThreadLocalStoragePointer

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_uxTaskGetSystemStateImpl
        PUBLIC  _MPU_uxTaskGetSystemState
/* Route uxTaskGetSystemState through MPU Wrapper V2. */
_MPU_uxTaskGetSystemState:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxTaskGetSystemState_Unpriv

MPU_uxTaskGetSystemState_Priv:
        jr      _MPU_uxTaskGetSystemStateImpl

MPU_uxTaskGetSystemState_Unpriv:
        syscall SYSTEM_CALL_uxTaskGetSystemState

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_uxTaskGetStackHighWaterMarkImpl
        PUBLIC  _MPU_uxTaskGetStackHighWaterMark
/* Route uxTaskGetStackHighWaterMark through MPU Wrapper V2. */
_MPU_uxTaskGetStackHighWaterMark:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxTaskGetStackHighWaterMark_Unpriv

MPU_uxTaskGetStackHighWaterMark_Priv:
        jr      _MPU_uxTaskGetStackHighWaterMarkImpl

MPU_uxTaskGetStackHighWaterMark_Unpriv:
        syscall SYSTEM_CALL_uxTaskGetStackHighWaterMark

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_uxTaskGetStackHighWaterMark2Impl
        PUBLIC  _MPU_uxTaskGetStackHighWaterMark2
/* Route uxTaskGetStackHighWaterMark2 through MPU Wrapper V2. */
_MPU_uxTaskGetStackHighWaterMark2:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxTaskGetStackHighWaterMark2_Unpriv

MPU_uxTaskGetStackHighWaterMark2_Priv:
        jr      _MPU_uxTaskGetStackHighWaterMark2Impl

MPU_uxTaskGetStackHighWaterMark2_Unpriv:
        syscall SYSTEM_CALL_uxTaskGetStackHighWaterMark2

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTaskGetCurrentTaskHandleImpl
        PUBLIC  _MPU_xTaskGetCurrentTaskHandle
/* Route xTaskGetCurrentTaskHandle through MPU Wrapper V2. */
_MPU_xTaskGetCurrentTaskHandle:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGetCurrentTaskHandle_Unpriv

MPU_xTaskGetCurrentTaskHandle_Priv:
        jr      _MPU_xTaskGetCurrentTaskHandleImpl

MPU_xTaskGetCurrentTaskHandle_Unpriv:
        syscall SYSTEM_CALL_xTaskGetCurrentTaskHandle

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTaskGetSchedulerStateImpl
        PUBLIC  _MPU_xTaskGetSchedulerState
/* Route xTaskGetSchedulerState through MPU Wrapper V2. */
_MPU_xTaskGetSchedulerState:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGetSchedulerState_Unpriv

MPU_xTaskGetSchedulerState_Priv:
        jr      _MPU_xTaskGetSchedulerStateImpl

MPU_xTaskGetSchedulerState_Unpriv:
        syscall SYSTEM_CALL_xTaskGetSchedulerState

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_vTaskSetTimeOutStateImpl
        PUBLIC  _MPU_vTaskSetTimeOutState
/* Route vTaskSetTimeOutState through MPU Wrapper V2. */
_MPU_vTaskSetTimeOutState:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTaskSetTimeOutState_Unpriv

MPU_vTaskSetTimeOutState_Priv:
        jr      _MPU_vTaskSetTimeOutStateImpl

MPU_vTaskSetTimeOutState_Unpriv:
        syscall SYSTEM_CALL_vTaskSetTimeOutState

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTaskCheckForTimeOutImpl
        PUBLIC  _MPU_xTaskCheckForTimeOut
/* Route xTaskCheckForTimeOut through MPU Wrapper V2. */
_MPU_xTaskCheckForTimeOut:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskCheckForTimeOut_Unpriv

MPU_xTaskCheckForTimeOut_Priv:
        jr      _MPU_xTaskCheckForTimeOutImpl

MPU_xTaskCheckForTimeOut_Unpriv:
        syscall SYSTEM_CALL_xTaskCheckForTimeOut

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTaskGenericNotifyImpl
        PUBLIC  _MPU_xTaskGenericNotifyEntry
/* Route xTaskGenericNotifyEntry through MPU Wrapper V2. */
_MPU_xTaskGenericNotifyEntry:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGenericNotifyEntry_Unpriv

MPU_xTaskGenericNotifyEntry_Priv:
        jr      _MPU_xTaskGenericNotifyImpl

MPU_xTaskGenericNotifyEntry_Unpriv:
        syscall SYSTEM_CALL_xTaskGenericNotify

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTaskGenericNotifyWaitImpl
        PUBLIC  _MPU_xTaskGenericNotifyWaitEntry
/* Route xTaskGenericNotifyWaitEntry through MPU Wrapper V2. */
_MPU_xTaskGenericNotifyWaitEntry:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGenericNotifyWaitEntry_Unpriv

MPU_xTaskGenericNotifyWaitEntry_Priv:
        jr      _MPU_xTaskGenericNotifyWaitImpl

MPU_xTaskGenericNotifyWaitEntry_Unpriv:
        syscall SYSTEM_CALL_xTaskGenericNotifyWait

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_ulTaskGenericNotifyTakeImpl
        PUBLIC  _MPU_ulTaskGenericNotifyTake
/* Route ulTaskGenericNotifyTake through MPU Wrapper V2. */
_MPU_ulTaskGenericNotifyTake:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_ulTaskGenericNotifyTake_Unpriv

MPU_ulTaskGenericNotifyTake_Priv:
        jr      _MPU_ulTaskGenericNotifyTakeImpl

MPU_ulTaskGenericNotifyTake_Unpriv:
        syscall SYSTEM_CALL_ulTaskGenericNotifyTake

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTaskGenericNotifyStateClearImpl
        PUBLIC  _MPU_xTaskGenericNotifyStateClear
/* Route xTaskGenericNotifyStateClear through MPU Wrapper V2. */
_MPU_xTaskGenericNotifyStateClear:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTaskGenericNotifyStateClear_Unpriv

MPU_xTaskGenericNotifyStateClear_Priv:
        jr      _MPU_xTaskGenericNotifyStateClearImpl

MPU_xTaskGenericNotifyStateClear_Unpriv:
        syscall SYSTEM_CALL_xTaskGenericNotifyStateClear

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_ulTaskGenericNotifyValueClearImpl
        PUBLIC  _MPU_ulTaskGenericNotifyValueClear
/* Route ulTaskGenericNotifyValueClear through MPU Wrapper V2. */
_MPU_ulTaskGenericNotifyValueClear:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_ulTaskGenericNotifyValueClear_Unpriv

MPU_ulTaskGenericNotifyValueClear_Priv:
        jr      _MPU_ulTaskGenericNotifyValueClearImpl

MPU_ulTaskGenericNotifyValueClear_Unpriv:
        syscall SYSTEM_CALL_ulTaskGenericNotifyValueClear

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xQueueGenericSendImpl
        PUBLIC  _MPU_xQueueGenericSend
/* Route xQueueGenericSend through MPU Wrapper V2. */
_MPU_xQueueGenericSend:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueGenericSend_Unpriv

MPU_xQueueGenericSend_Priv:
        jr      _MPU_xQueueGenericSendImpl

MPU_xQueueGenericSend_Unpriv:
        syscall SYSTEM_CALL_xQueueGenericSend

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_uxQueueMessagesWaitingImpl
        PUBLIC  _MPU_uxQueueMessagesWaiting
/* Route uxQueueMessagesWaiting through MPU Wrapper V2. */
_MPU_uxQueueMessagesWaiting:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxQueueMessagesWaiting_Unpriv

MPU_uxQueueMessagesWaiting_Priv:
        jr      _MPU_uxQueueMessagesWaitingImpl

MPU_uxQueueMessagesWaiting_Unpriv:
        syscall SYSTEM_CALL_uxQueueMessagesWaiting

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_uxQueueSpacesAvailableImpl
        PUBLIC  _MPU_uxQueueSpacesAvailable
/* Route uxQueueSpacesAvailable through MPU Wrapper V2. */
_MPU_uxQueueSpacesAvailable:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxQueueSpacesAvailable_Unpriv

MPU_uxQueueSpacesAvailable_Priv:
        jr      _MPU_uxQueueSpacesAvailableImpl

MPU_uxQueueSpacesAvailable_Unpriv:
        syscall SYSTEM_CALL_uxQueueSpacesAvailable

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xQueueReceiveImpl
        PUBLIC  _MPU_xQueueReceive
/* Route xQueueReceive through MPU Wrapper V2. */
_MPU_xQueueReceive:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueReceive_Unpriv

MPU_xQueueReceive_Priv:
        jr      _MPU_xQueueReceiveImpl

MPU_xQueueReceive_Unpriv:
        syscall SYSTEM_CALL_xQueueReceive

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xQueuePeekImpl
        PUBLIC  _MPU_xQueuePeek
/* Route xQueuePeek through MPU Wrapper V2. */
_MPU_xQueuePeek:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueuePeek_Unpriv

MPU_xQueuePeek_Priv:
        jr      _MPU_xQueuePeekImpl

MPU_xQueuePeek_Unpriv:
        syscall SYSTEM_CALL_xQueuePeek

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xQueueSemaphoreTakeImpl
        PUBLIC  _MPU_xQueueSemaphoreTake
/* Route xQueueSemaphoreTake through MPU Wrapper V2. */
_MPU_xQueueSemaphoreTake:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueSemaphoreTake_Unpriv

MPU_xQueueSemaphoreTake_Priv:
        jr      _MPU_xQueueSemaphoreTakeImpl

MPU_xQueueSemaphoreTake_Unpriv:
        syscall SYSTEM_CALL_xQueueSemaphoreTake

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xQueueGetMutexHolderImpl
        PUBLIC  _MPU_xQueueGetMutexHolder
/* Route xQueueGetMutexHolder through MPU Wrapper V2. */
_MPU_xQueueGetMutexHolder:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueGetMutexHolder_Unpriv

MPU_xQueueGetMutexHolder_Priv:
        jr      _MPU_xQueueGetMutexHolderImpl

MPU_xQueueGetMutexHolder_Unpriv:
        syscall SYSTEM_CALL_xQueueGetMutexHolder

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xQueueTakeMutexRecursiveImpl
        PUBLIC  _MPU_xQueueTakeMutexRecursive
/* Route xQueueTakeMutexRecursive through MPU Wrapper V2. */
_MPU_xQueueTakeMutexRecursive:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueTakeMutexRecursive_Unpriv

MPU_xQueueTakeMutexRecursive_Priv:
        jr      _MPU_xQueueTakeMutexRecursiveImpl

MPU_xQueueTakeMutexRecursive_Unpriv:
        syscall SYSTEM_CALL_xQueueTakeMutexRecursive

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xQueueGiveMutexRecursiveImpl
        PUBLIC  _MPU_xQueueGiveMutexRecursive
/* Route xQueueGiveMutexRecursive through MPU Wrapper V2. */
_MPU_xQueueGiveMutexRecursive:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueGiveMutexRecursive_Unpriv

MPU_xQueueGiveMutexRecursive_Priv:
        jr      _MPU_xQueueGiveMutexRecursiveImpl

MPU_xQueueGiveMutexRecursive_Unpriv:
        syscall SYSTEM_CALL_xQueueGiveMutexRecursive

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xQueueSelectFromSetImpl
        PUBLIC  _MPU_xQueueSelectFromSet
/* Route xQueueSelectFromSet through MPU Wrapper V2. */
_MPU_xQueueSelectFromSet:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueSelectFromSet_Unpriv

MPU_xQueueSelectFromSet_Priv:
        jr      _MPU_xQueueSelectFromSetImpl

MPU_xQueueSelectFromSet_Unpriv:
        syscall SYSTEM_CALL_xQueueSelectFromSet

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xQueueAddToSetImpl
        PUBLIC  _MPU_xQueueAddToSet
/* Route xQueueAddToSet through MPU Wrapper V2. */
_MPU_xQueueAddToSet:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xQueueAddToSet_Unpriv

MPU_xQueueAddToSet_Priv:
        jr      _MPU_xQueueAddToSetImpl

MPU_xQueueAddToSet_Unpriv:
        syscall SYSTEM_CALL_xQueueAddToSet

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_vQueueAddToRegistryImpl
        PUBLIC  _MPU_vQueueAddToRegistry
/* Route vQueueAddToRegistry through MPU Wrapper V2. */
_MPU_vQueueAddToRegistry:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vQueueAddToRegistry_Unpriv

MPU_vQueueAddToRegistry_Priv:
        jr      _MPU_vQueueAddToRegistryImpl

MPU_vQueueAddToRegistry_Unpriv:
        syscall SYSTEM_CALL_vQueueAddToRegistry

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_vQueueUnregisterQueueImpl
        PUBLIC  _MPU_vQueueUnregisterQueue
/* Route vQueueUnregisterQueue through MPU Wrapper V2. */
_MPU_vQueueUnregisterQueue:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vQueueUnregisterQueue_Unpriv

MPU_vQueueUnregisterQueue_Priv:
        jr      _MPU_vQueueUnregisterQueueImpl

MPU_vQueueUnregisterQueue_Unpriv:
        syscall SYSTEM_CALL_vQueueUnregisterQueue

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_pcQueueGetNameImpl
        PUBLIC  _MPU_pcQueueGetName
/* Route pcQueueGetName through MPU Wrapper V2. */
_MPU_pcQueueGetName:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_pcQueueGetName_Unpriv

MPU_pcQueueGetName_Priv:
        jr      _MPU_pcQueueGetNameImpl

MPU_pcQueueGetName_Unpriv:
        syscall SYSTEM_CALL_pcQueueGetName

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_pvTimerGetTimerIDImpl
        PUBLIC  _MPU_pvTimerGetTimerID
/* Route pvTimerGetTimerID through MPU Wrapper V2. */
_MPU_pvTimerGetTimerID:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_pvTimerGetTimerID_Unpriv

MPU_pvTimerGetTimerID_Priv:
        jr      _MPU_pvTimerGetTimerIDImpl

MPU_pvTimerGetTimerID_Unpriv:
        syscall SYSTEM_CALL_pvTimerGetTimerID

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_vTimerSetTimerIDImpl
        PUBLIC  _MPU_vTimerSetTimerID
/* Route vTimerSetTimerID through MPU Wrapper V2. */
_MPU_vTimerSetTimerID:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTimerSetTimerID_Unpriv

MPU_vTimerSetTimerID_Priv:
        jr      _MPU_vTimerSetTimerIDImpl

MPU_vTimerSetTimerID_Unpriv:
        syscall SYSTEM_CALL_vTimerSetTimerID

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTimerIsTimerActiveImpl
        PUBLIC  _MPU_xTimerIsTimerActive
/* Route xTimerIsTimerActive through MPU Wrapper V2. */
_MPU_xTimerIsTimerActive:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTimerIsTimerActive_Unpriv

MPU_xTimerIsTimerActive_Priv:
        jr      _MPU_xTimerIsTimerActiveImpl

MPU_xTimerIsTimerActive_Unpriv:
        syscall SYSTEM_CALL_xTimerIsTimerActive

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTimerGetTimerDaemonTaskHandleImpl
        PUBLIC  _MPU_xTimerGetTimerDaemonTaskHandle
/* Route xTimerGetTimerDaemonTaskHandle through MPU Wrapper V2. */
_MPU_xTimerGetTimerDaemonTaskHandle:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTimerGetTimerDaemonTaskHandle_Unpriv

MPU_xTimerGetTimerDaemonTaskHandle_Priv:
        jr      _MPU_xTimerGetTimerDaemonTaskHandleImpl

MPU_xTimerGetTimerDaemonTaskHandle_Unpriv:
        syscall SYSTEM_CALL_xTimerGetTimerDaemonTaskHandle

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTimerGenericCommandFromTaskImpl
        PUBLIC  _MPU_xTimerGenericCommandFromTaskEntry
/* Route xTimerGenericCommandFromTaskEntry through MPU Wrapper V2. */
_MPU_xTimerGenericCommandFromTaskEntry:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTimerGenericCommandFromTaskEntry_Unpriv

MPU_xTimerGenericCommandFromTaskEntry_Priv:
        jr      _MPU_xTimerGenericCommandFromTaskImpl

MPU_xTimerGenericCommandFromTaskEntry_Unpriv:
        syscall SYSTEM_CALL_xTimerGenericCommandFromTask

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_pcTimerGetNameImpl
        PUBLIC  _MPU_pcTimerGetName
/* Route pcTimerGetName through MPU Wrapper V2. */
_MPU_pcTimerGetName:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_pcTimerGetName_Unpriv

MPU_pcTimerGetName_Priv:
        jr      _MPU_pcTimerGetNameImpl

MPU_pcTimerGetName_Unpriv:
        syscall SYSTEM_CALL_pcTimerGetName

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_vTimerSetReloadModeImpl
        PUBLIC  _MPU_vTimerSetReloadMode
/* Route vTimerSetReloadMode through MPU Wrapper V2. */
_MPU_vTimerSetReloadMode:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vTimerSetReloadMode_Unpriv

MPU_vTimerSetReloadMode_Priv:
        jr      _MPU_vTimerSetReloadModeImpl

MPU_vTimerSetReloadMode_Unpriv:
        syscall SYSTEM_CALL_vTimerSetReloadMode

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTimerGetReloadModeImpl
        PUBLIC  _MPU_xTimerGetReloadMode
/* Route xTimerGetReloadMode through MPU Wrapper V2. */
_MPU_xTimerGetReloadMode:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTimerGetReloadMode_Unpriv

MPU_xTimerGetReloadMode_Priv:
        jr      _MPU_xTimerGetReloadModeImpl

MPU_xTimerGetReloadMode_Unpriv:
        syscall SYSTEM_CALL_xTimerGetReloadMode

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_uxTimerGetReloadModeImpl
        PUBLIC  _MPU_uxTimerGetReloadMode
/* Route uxTimerGetReloadMode through MPU Wrapper V2. */
_MPU_uxTimerGetReloadMode:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxTimerGetReloadMode_Unpriv

MPU_uxTimerGetReloadMode_Priv:
        jr      _MPU_uxTimerGetReloadModeImpl

MPU_uxTimerGetReloadMode_Unpriv:
        syscall SYSTEM_CALL_uxTimerGetReloadMode

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTimerGetPeriodImpl
        PUBLIC  _MPU_xTimerGetPeriod
/* Route xTimerGetPeriod through MPU Wrapper V2. */
_MPU_xTimerGetPeriod:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTimerGetPeriod_Unpriv

MPU_xTimerGetPeriod_Priv:
        jr      _MPU_xTimerGetPeriodImpl

MPU_xTimerGetPeriod_Unpriv:
        syscall SYSTEM_CALL_xTimerGetPeriod

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xTimerGetExpiryTimeImpl
        PUBLIC  _MPU_xTimerGetExpiryTime
/* Route xTimerGetExpiryTime through MPU Wrapper V2. */
_MPU_xTimerGetExpiryTime:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xTimerGetExpiryTime_Unpriv

MPU_xTimerGetExpiryTime_Priv:
        jr      _MPU_xTimerGetExpiryTimeImpl

MPU_xTimerGetExpiryTime_Unpriv:
        syscall SYSTEM_CALL_xTimerGetExpiryTime

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xEventGroupWaitBitsImpl
        PUBLIC  _MPU_xEventGroupWaitBitsEntry
/* Route xEventGroupWaitBitsEntry through MPU Wrapper V2. */
_MPU_xEventGroupWaitBitsEntry:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xEventGroupWaitBitsEntry_Unpriv

MPU_xEventGroupWaitBitsEntry_Priv:
        jr      _MPU_xEventGroupWaitBitsImpl

MPU_xEventGroupWaitBitsEntry_Unpriv:
        syscall SYSTEM_CALL_xEventGroupWaitBits

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xEventGroupClearBitsImpl
        PUBLIC  _MPU_xEventGroupClearBits
/* Route xEventGroupClearBits through MPU Wrapper V2. */
_MPU_xEventGroupClearBits:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xEventGroupClearBits_Unpriv

MPU_xEventGroupClearBits_Priv:
        jr      _MPU_xEventGroupClearBitsImpl

MPU_xEventGroupClearBits_Unpriv:
        syscall SYSTEM_CALL_xEventGroupClearBits

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xEventGroupSetBitsImpl
        PUBLIC  _MPU_xEventGroupSetBits
/* Route xEventGroupSetBits through MPU Wrapper V2. */
_MPU_xEventGroupSetBits:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xEventGroupSetBits_Unpriv

MPU_xEventGroupSetBits_Priv:
        jr      _MPU_xEventGroupSetBitsImpl

MPU_xEventGroupSetBits_Unpriv:
        syscall SYSTEM_CALL_xEventGroupSetBits

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xEventGroupSyncImpl
        PUBLIC  _MPU_xEventGroupSync
/* Route xEventGroupSync through MPU Wrapper V2. */
_MPU_xEventGroupSync:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xEventGroupSync_Unpriv

MPU_xEventGroupSync_Priv:
        jr      _MPU_xEventGroupSyncImpl

MPU_xEventGroupSync_Unpriv:
        syscall SYSTEM_CALL_xEventGroupSync

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_uxEventGroupGetNumberImpl
        PUBLIC  _MPU_uxEventGroupGetNumber
/* Route uxEventGroupGetNumber through MPU Wrapper V2. */
_MPU_uxEventGroupGetNumber:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_uxEventGroupGetNumber_Unpriv

MPU_uxEventGroupGetNumber_Priv:
        jr      _MPU_uxEventGroupGetNumberImpl

MPU_uxEventGroupGetNumber_Unpriv:
        syscall SYSTEM_CALL_uxEventGroupGetNumber

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_vEventGroupSetNumberImpl
        PUBLIC  _MPU_vEventGroupSetNumber
/* Route vEventGroupSetNumber through MPU Wrapper V2. */
_MPU_vEventGroupSetNumber:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_vEventGroupSetNumber_Unpriv

MPU_vEventGroupSetNumber_Priv:
        jr      _MPU_vEventGroupSetNumberImpl

MPU_vEventGroupSetNumber_Unpriv:
        syscall SYSTEM_CALL_vEventGroupSetNumber

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xStreamBufferSendImpl
        PUBLIC  _MPU_xStreamBufferSend
/* Route xStreamBufferSend through MPU Wrapper V2. */
_MPU_xStreamBufferSend:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferSend_Unpriv

MPU_xStreamBufferSend_Priv:
        jr      _MPU_xStreamBufferSendImpl

MPU_xStreamBufferSend_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferSend

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xStreamBufferReceiveImpl
        PUBLIC  _MPU_xStreamBufferReceive
/* Route xStreamBufferReceive through MPU Wrapper V2. */
_MPU_xStreamBufferReceive:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferReceive_Unpriv

MPU_xStreamBufferReceive_Priv:
        jr      _MPU_xStreamBufferReceiveImpl

MPU_xStreamBufferReceive_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferReceive

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xStreamBufferIsFullImpl
        PUBLIC  _MPU_xStreamBufferIsFull
/* Route xStreamBufferIsFull through MPU Wrapper V2. */
_MPU_xStreamBufferIsFull:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferIsFull_Unpriv

MPU_xStreamBufferIsFull_Priv:
        jr      _MPU_xStreamBufferIsFullImpl

MPU_xStreamBufferIsFull_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferIsFull

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xStreamBufferIsEmptyImpl
        PUBLIC  _MPU_xStreamBufferIsEmpty
/* Route xStreamBufferIsEmpty through MPU Wrapper V2. */
_MPU_xStreamBufferIsEmpty:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferIsEmpty_Unpriv

MPU_xStreamBufferIsEmpty_Priv:
        jr      _MPU_xStreamBufferIsEmptyImpl

MPU_xStreamBufferIsEmpty_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferIsEmpty

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xStreamBufferSpacesAvailableImpl
        PUBLIC  _MPU_xStreamBufferSpacesAvailable
/* Route xStreamBufferSpacesAvailable through MPU Wrapper V2. */
_MPU_xStreamBufferSpacesAvailable:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferSpacesAvailable_Unpriv

MPU_xStreamBufferSpacesAvailable_Priv:
        jr      _MPU_xStreamBufferSpacesAvailableImpl

MPU_xStreamBufferSpacesAvailable_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferSpacesAvailable

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xStreamBufferBytesAvailableImpl
        PUBLIC  _MPU_xStreamBufferBytesAvailable
/* Route xStreamBufferBytesAvailable through MPU Wrapper V2. */
_MPU_xStreamBufferBytesAvailable:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferBytesAvailable_Unpriv

MPU_xStreamBufferBytesAvailable_Priv:
        jr      _MPU_xStreamBufferBytesAvailableImpl

MPU_xStreamBufferBytesAvailable_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferBytesAvailable

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xStreamBufferSetTriggerLevelImpl
        PUBLIC  _MPU_xStreamBufferSetTriggerLevel
/* Route xStreamBufferSetTriggerLevel through MPU Wrapper V2. */
_MPU_xStreamBufferSetTriggerLevel:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferSetTriggerLevel_Unpriv

MPU_xStreamBufferSetTriggerLevel_Priv:
        jr      _MPU_xStreamBufferSetTriggerLevelImpl

MPU_xStreamBufferSetTriggerLevel_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferSetTriggerLevel

        jmp     [lp]

/*-----------------------------------------------------------*/

        PUBWEAK _MPU_xStreamBufferNextMessageLengthBytesImpl
        PUBLIC  _MPU_xStreamBufferNextMessageLengthBytes
/* Route xStreamBufferNextMessageLengthBytes through MPU Wrapper V2. */
_MPU_xStreamBufferNextMessageLengthBytes:
        /* Read PSW.UM to identify the current execution mode. */
        pushsp  r6-r6
        stsr    5, r6, 0
        shr     30, r6
        andi    1, r6, r6
        popsp   r6-r6
        bnz     M:MPU_xStreamBufferNextMessageLengthBytes_Unpriv

MPU_xStreamBufferNextMessageLengthBytes_Priv:
        jr      _MPU_xStreamBufferNextMessageLengthBytesImpl

MPU_xStreamBufferNextMessageLengthBytes_Unpriv:
        syscall SYSTEM_CALL_xStreamBufferNextMessageLengthBytes

        jmp     [lp]

/*-----------------------------------------------------------*/

/* Default weak implementations in case one is not available from
 * mpu_wrappers because of config options. */

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTaskDelayUntilImpl
_MPU_xTaskDelayUntilImpl:
        br      _MPU_xTaskDelayUntilImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTaskAbortDelayImpl
_MPU_xTaskAbortDelayImpl:
        br      _MPU_xTaskAbortDelayImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_vTaskDelayImpl
_MPU_vTaskDelayImpl:
        br      _MPU_vTaskDelayImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_uxTaskPriorityGetImpl
_MPU_uxTaskPriorityGetImpl:
        br      _MPU_uxTaskPriorityGetImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_eTaskGetStateImpl
_MPU_eTaskGetStateImpl:
        br      _MPU_eTaskGetStateImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_vTaskGetInfoImpl
_MPU_vTaskGetInfoImpl:
        br      _MPU_vTaskGetInfoImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTaskGetIdleTaskHandleImpl
_MPU_xTaskGetIdleTaskHandleImpl:
        br      _MPU_xTaskGetIdleTaskHandleImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_vTaskSuspendImpl
_MPU_vTaskSuspendImpl:
        br      _MPU_vTaskSuspendImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_vTaskResumeImpl
_MPU_vTaskResumeImpl:
        br      _MPU_vTaskResumeImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTaskGetTickCountImpl
_MPU_xTaskGetTickCountImpl:
        br      _MPU_xTaskGetTickCountImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_uxTaskGetNumberOfTasksImpl
_MPU_uxTaskGetNumberOfTasksImpl:
        br      _MPU_uxTaskGetNumberOfTasksImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_ulTaskGetRunTimeCounterImpl
_MPU_ulTaskGetRunTimeCounterImpl:
        br      _MPU_ulTaskGetRunTimeCounterImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_ulTaskGetRunTimePercentImpl
_MPU_ulTaskGetRunTimePercentImpl:
        br      _MPU_ulTaskGetRunTimePercentImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_ulTaskGetIdleRunTimePercentImpl
_MPU_ulTaskGetIdleRunTimePercentImpl:
        br      _MPU_ulTaskGetIdleRunTimePercentImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_ulTaskGetIdleRunTimeCounterImpl
_MPU_ulTaskGetIdleRunTimeCounterImpl:
        br      _MPU_ulTaskGetIdleRunTimeCounterImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_vTaskSetApplicationTaskTagImpl
_MPU_vTaskSetApplicationTaskTagImpl:
        br      _MPU_vTaskSetApplicationTaskTagImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTaskGetApplicationTaskTagImpl
_MPU_xTaskGetApplicationTaskTagImpl:
        br      _MPU_xTaskGetApplicationTaskTagImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_vTaskSetThreadLocalStoragePointerImpl
_MPU_vTaskSetThreadLocalStoragePointerImpl:
        br      _MPU_vTaskSetThreadLocalStoragePointerImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_pvTaskGetThreadLocalStoragePointerImpl
_MPU_pvTaskGetThreadLocalStoragePointerImpl:
        br      _MPU_pvTaskGetThreadLocalStoragePointerImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_uxTaskGetSystemStateImpl
_MPU_uxTaskGetSystemStateImpl:
        br      _MPU_uxTaskGetSystemStateImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_uxTaskGetStackHighWaterMarkImpl
_MPU_uxTaskGetStackHighWaterMarkImpl:
        br      _MPU_uxTaskGetStackHighWaterMarkImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_uxTaskGetStackHighWaterMark2Impl
_MPU_uxTaskGetStackHighWaterMark2Impl:
        br      _MPU_uxTaskGetStackHighWaterMark2Impl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTaskGetCurrentTaskHandleImpl
_MPU_xTaskGetCurrentTaskHandleImpl:
        br      _MPU_xTaskGetCurrentTaskHandleImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTaskGetSchedulerStateImpl
_MPU_xTaskGetSchedulerStateImpl:
        br      _MPU_xTaskGetSchedulerStateImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_vTaskSetTimeOutStateImpl
_MPU_vTaskSetTimeOutStateImpl:
        br      _MPU_vTaskSetTimeOutStateImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTaskCheckForTimeOutImpl
_MPU_xTaskCheckForTimeOutImpl:
        br      _MPU_xTaskCheckForTimeOutImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTaskGenericNotifyImpl
_MPU_xTaskGenericNotifyImpl:
        br      _MPU_xTaskGenericNotifyImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTaskGenericNotifyWaitImpl
_MPU_xTaskGenericNotifyWaitImpl:
        br      _MPU_xTaskGenericNotifyWaitImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_ulTaskGenericNotifyTakeImpl
_MPU_ulTaskGenericNotifyTakeImpl:
        br      _MPU_ulTaskGenericNotifyTakeImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTaskGenericNotifyStateClearImpl
_MPU_xTaskGenericNotifyStateClearImpl:
        br      _MPU_xTaskGenericNotifyStateClearImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_ulTaskGenericNotifyValueClearImpl
_MPU_ulTaskGenericNotifyValueClearImpl:
        br      _MPU_ulTaskGenericNotifyValueClearImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xQueueGenericSendImpl
_MPU_xQueueGenericSendImpl:
        br      _MPU_xQueueGenericSendImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_uxQueueMessagesWaitingImpl
_MPU_uxQueueMessagesWaitingImpl:
        br      _MPU_uxQueueMessagesWaitingImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_uxQueueSpacesAvailableImpl
_MPU_uxQueueSpacesAvailableImpl:
        br      _MPU_uxQueueSpacesAvailableImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xQueueReceiveImpl
_MPU_xQueueReceiveImpl:
        br      _MPU_xQueueReceiveImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xQueuePeekImpl
_MPU_xQueuePeekImpl:
        br      _MPU_xQueuePeekImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xQueueSemaphoreTakeImpl
_MPU_xQueueSemaphoreTakeImpl:
        br      _MPU_xQueueSemaphoreTakeImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xQueueGetMutexHolderImpl
_MPU_xQueueGetMutexHolderImpl:
        br      _MPU_xQueueGetMutexHolderImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xQueueTakeMutexRecursiveImpl
_MPU_xQueueTakeMutexRecursiveImpl:
        br      _MPU_xQueueTakeMutexRecursiveImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xQueueGiveMutexRecursiveImpl
_MPU_xQueueGiveMutexRecursiveImpl:
        br      _MPU_xQueueGiveMutexRecursiveImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xQueueSelectFromSetImpl
_MPU_xQueueSelectFromSetImpl:
        br      _MPU_xQueueSelectFromSetImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xQueueAddToSetImpl
_MPU_xQueueAddToSetImpl:
        br      _MPU_xQueueAddToSetImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_vQueueAddToRegistryImpl
_MPU_vQueueAddToRegistryImpl:
        br      _MPU_vQueueAddToRegistryImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_vQueueUnregisterQueueImpl
_MPU_vQueueUnregisterQueueImpl:
        br      _MPU_vQueueUnregisterQueueImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_pcQueueGetNameImpl
_MPU_pcQueueGetNameImpl:
        br      _MPU_pcQueueGetNameImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_pvTimerGetTimerIDImpl
_MPU_pvTimerGetTimerIDImpl:
        br      _MPU_pvTimerGetTimerIDImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_vTimerSetTimerIDImpl
_MPU_vTimerSetTimerIDImpl:
        br      _MPU_vTimerSetTimerIDImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTimerIsTimerActiveImpl
_MPU_xTimerIsTimerActiveImpl:
        br      _MPU_xTimerIsTimerActiveImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTimerGetTimerDaemonTaskHandleImpl
_MPU_xTimerGetTimerDaemonTaskHandleImpl:
        br      _MPU_xTimerGetTimerDaemonTaskHandleImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTimerGenericCommandFromTaskImpl
_MPU_xTimerGenericCommandFromTaskImpl:
        br      _MPU_xTimerGenericCommandFromTaskImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_pcTimerGetNameImpl
_MPU_pcTimerGetNameImpl:
        br      _MPU_pcTimerGetNameImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_vTimerSetReloadModeImpl
_MPU_vTimerSetReloadModeImpl:
        br      _MPU_vTimerSetReloadModeImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTimerGetReloadModeImpl
_MPU_xTimerGetReloadModeImpl:
        br      _MPU_xTimerGetReloadModeImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_uxTimerGetReloadModeImpl
_MPU_uxTimerGetReloadModeImpl:
        br      _MPU_uxTimerGetReloadModeImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTimerGetPeriodImpl
_MPU_xTimerGetPeriodImpl:
        br      _MPU_xTimerGetPeriodImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xTimerGetExpiryTimeImpl
_MPU_xTimerGetExpiryTimeImpl:
        br      _MPU_xTimerGetExpiryTimeImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xEventGroupWaitBitsImpl
_MPU_xEventGroupWaitBitsImpl:
        br      _MPU_xEventGroupWaitBitsImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xEventGroupClearBitsImpl
_MPU_xEventGroupClearBitsImpl:
        br      _MPU_xEventGroupClearBitsImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xEventGroupSetBitsImpl
_MPU_xEventGroupSetBitsImpl:
        br      _MPU_xEventGroupSetBitsImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xEventGroupSyncImpl
_MPU_xEventGroupSyncImpl:
        br      _MPU_xEventGroupSyncImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_uxEventGroupGetNumberImpl
_MPU_uxEventGroupGetNumberImpl:
        br      _MPU_uxEventGroupGetNumberImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_vEventGroupSetNumberImpl
_MPU_vEventGroupSetNumberImpl:
        br      _MPU_vEventGroupSetNumberImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xStreamBufferSendImpl
_MPU_xStreamBufferSendImpl:
        br      _MPU_xStreamBufferSendImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xStreamBufferReceiveImpl
_MPU_xStreamBufferReceiveImpl:
        br      _MPU_xStreamBufferReceiveImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xStreamBufferIsFullImpl
_MPU_xStreamBufferIsFullImpl:
        br      _MPU_xStreamBufferIsFullImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xStreamBufferIsEmptyImpl
_MPU_xStreamBufferIsEmptyImpl:
        br      _MPU_xStreamBufferIsEmptyImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xStreamBufferSpacesAvailableImpl
_MPU_xStreamBufferSpacesAvailableImpl:
        br      _MPU_xStreamBufferSpacesAvailableImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xStreamBufferBytesAvailableImpl
_MPU_xStreamBufferBytesAvailableImpl:
        br      _MPU_xStreamBufferBytesAvailableImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xStreamBufferSetTriggerLevelImpl
_MPU_xStreamBufferSetTriggerLevelImpl:
        br      _MPU_xStreamBufferSetTriggerLevelImpl

        SECTION freertos_system_calls:CODE:NOROOT(1)
        PUBWEAK _MPU_xStreamBufferNextMessageLengthBytesImpl
_MPU_xStreamBufferNextMessageLengthBytesImpl:
        br      _MPU_xStreamBufferNextMessageLengthBytesImpl

/*-----------------------------------------------------------*/

/* Remove the macro used only by this Wrapper V2 implementation. */
#undef portFIRST_RESERVED_SYSTEM_CALL_NUMBER

#endif /* if ( ( configENABLE_MPU == 1 ) && ( configUSE_MPU_WRAPPERS_V1 == 0 ) ) */
        END
