;/*
; * FreeRTOS Kernel V11.3.3
; * Copyright (C) 2021 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
; *
; * SPDX-License-Identifier: MIT
; *
; * Permission is hereby granted, free of charge, to any person obtaining a copy of
; * this software and associated documentation files (the "Software"), to deal in
; * the Software without restriction, including without limitation the rights to
; * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
; * the Software, and to permit persons to whom the Software is furnished to do so,
; * subject to the following conditions:
; *
; * The above copyright notice and this permission notice shall be included in all
; * copies or substantial portions of the Software.
; *
; * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
; * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
; * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
; * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
; * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
; * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
; *
; * https://www.FreeRTOS.org
; * https://github.com/FreeRTOS
; *
; */

#include "memory_regions.h"

; Stop when memory_regions.h does not define a configuration macro of the assembler code:
;   #if reads a missing macro as 0.
;   The assembler code then does not match the configuration of the C files.
#if !defined( configNUMBER_OF_CORES ) || !defined( configENABLE_FPU ) || !defined( configENABLE_FXU ) || \
    !defined( configENABLE_MPU ) || !defined( configUSE_MPU_WRAPPERS_V1 )
    #error "memory_regions.h must define configNUMBER_OF_CORES, configENABLE_FPU, configENABLE_FXU, configENABLE_MPU and configUSE_MPU_WRAPPERS_V1."
#endif

;------------------------------------------------------------------------------
; Extern symbols.
;------------------------------------------------------------------------------
    EXTERN  _uxInterruptNesting
    EXTERN  _xPortScheduleStatus
    EXTERN  _vTaskSwitchContext
    EXTERN  _pvPortGetCurrentTCB
    EXTERN  _xPortGetCoreID
    EXTERN  _uxInterruptStack
    EXTERN  _ulPortRunningInterruptCause

#if (1 == configENABLE_MPU)
    EXTERN  _vPortApplyTaskMPUSettings
    EXTERN  _vPortSetupMPU
    EXTERN  __syscalls_flash_start__
    EXTERN  __syscalls_flash_end__
    EXTERN  __privileged_functions_start__
    EXTERN  __privileged_functions_end__
    EXTERN  _ulPortGlobalPointer
    EXTERN  _ulPortTextPointer

#if (configNUMBER_OF_CORES > 1)
    EXTERN  _pxCurrentTCBs
#else
    EXTERN  _pxCurrentTCB
#endif

#if (0 == configUSE_MPU_WRAPPERS_V1)
    EXTERN  _pvPortSystemCallEnter
    EXTERN  _pulPortSystemCallGetStackTop
    EXTERN  _ulPortSystemCallGetCallerLP
    EXTERN  _pulPortSystemCallGetCallerSPAndClear
#endif
#endif

;------------------------------------------------------------------------------
; Public symbols.
;------------------------------------------------------------------------------
    SECTION .text:CODE(2)
    PUBLIC  _vIrq_Handler
    PUBLIC  _vPortStartFirstTask
    PUBLIC  _vPortYield
    PUBLIC  _vPortSYSCALL_Handler
    PUBLIC  _vSYSCALL_YIELD_Handler
    PUBLIC  _vTRAP0_Handler

#if (1 == configENABLE_MPU)
#if (0 == configUSE_MPU_WRAPPERS_V1)
    PUBLIC  _vRequestSystemCallExit
#endif
#endif

;------------------------------------------------------------------------------
; Macro definitions.
;------------------------------------------------------------------------------
    #define EIPC                                0
    #define EIPSW                               1
    #define PSW                                 5
    #define FPSR                                6
    #define FPEPC                               7
    #define FXSR                                6
    #define FXXP                                13
    #define EIIC                                13
    #define CTPC                                16
    #define CTPSW                               17
    #define EIWR                                28
    #define PEID                                0
    #define EIIC_MSK                            0x00000FFF

; SYSCALL number used to start the scheduler.
    #define portSYSCALL_START_SCHEDULER         102

; SYSCALL number used to request a context switch.
    #define portSYSCALL_YIELD                   105

; Mask used to extract the SYSCALL number from EIIC.
    #define EIIC_vSYSCALL_MSK                   0x00FF

#if (1 == configENABLE_MPU)
; SYSCALL number used to enter Supervisor mode.
    #define portSYSCALL_RAISE_PRIVILEGE         103

; SYSCALL number used to return to User mode.
    #define portSYSCALL_RESET_PRIVILEGE         106

; EIPSW bit used to select User or Supervisor mode.
    #define EIPSW_UM                            0x40000000

; Size in bytes of the context saved by portSAVE_CONTEXT in ulContext of the TCB:
;   The size is MAX_CONTEXT_SIZE of portmacro.h minus 1 word.
;   portSAVE_CONTEXT never writes the spare word at the end of ulContext.
;   LP, r5 to r30, r1, r2, EIPSW, EIPC, EIIC, EIWR, CTPSW and CTPC: 35 words.
;   FPSR and FPEPC: 2 more words when configENABLE_FPU is 1.
;   FXSR and FXXP: 2 more words when configENABLE_FXU is 1.
    #define CONTEXT_SIZE_GENERAL_IN_BYTES       (35 * 4)

#if (1 == configENABLE_FPU)
    #define CONTEXT_SIZE_FPU_IN_BYTES           (2 * 4)
#else
    #define CONTEXT_SIZE_FPU_IN_BYTES           0
#endif

#if (1 == configENABLE_FXU)
    #define CONTEXT_SIZE_FXU_IN_BYTES           (2 * 4)
#else
    #define CONTEXT_SIZE_FXU_IN_BYTES           0
#endif

    #define CONTEXT_SIZE_IN_BYTES               (CONTEXT_SIZE_GENERAL_IN_BYTES + CONTEXT_SIZE_FPU_IN_BYTES + CONTEXT_SIZE_FXU_IN_BYTES)

#if (0 == configUSE_MPU_WRAPPERS_V1)
; SYSCALL number used to exit a Wrapper V2 system call.
    #define portSYSCALL_SYSTEM_CALL_EXIT        104

; Number of system calls handled by the Wrapper V2 entry path.
    #define NUM_SYSTEM_CALLS                    70

; Offsets in bytes, from EIPSW, in the frame saved by SAVE_REGISTER.
; _vSYSCALL_GetPositionOfRegInStack returns the address of EIPSW:
;   The FXU and FPU registers are saved below EIPSW.
;   Each PUSHSP saves the lowest register number at the highest address.
;   Frame from EIPSW:
;     EIPSW at +0, EIPC at +4, EIIC at +8, LP at +12,
;     EP at +16, CTPSW at +20, CTPC at +24, EIWR at +28,
;     r2 at +32, r1 at +36,
;     r19 at +40, r18 at +44, and so on to r5 at +96.
;   EIWR holds the SP of the interrupted code:
;     The handler writes the SP to use after eiret in the EIWR position.
    #define STACK_OFFSET_TO_EIPSW               0
    #define STACK_OFFSET_TO_EIPC                4
    #define STACK_OFFSET_TO_LP                  12
    #define STACK_OFFSET_TO_EIWR                28
#endif
#endif

#if (1 == configENABLE_MPU)
;------------------------------------------------------------------------------
; Load the top of the interrupt stack of the current PE into SP.
; Use only SP:
;   The other registers still hold the values of the interrupted code.
;------------------------------------------------------------------------------
LOAD_INTERRUPT_STACK_TO_SP MACRO
    #if (configNUMBER_OF_CORES > 1)
    stsr    PEID, sp, 2      ; Get PEID: The core ID is the PEID.
    shl     2, sp            ; 4 bytes for each PE.
    movhi   HI1(_uxInterruptStack), sp, sp
    ld.w    LW1(_uxInterruptStack)[sp], sp
    #else
    mov     _uxInterruptStack, sp
    ld.w    0[sp], sp
    #endif
    ENDM

;------------------------------------------------------------------------------
; Load the address of the TCB of the running task of the current PE into SP.
; Use only SP:
;   The other registers still hold the values of the task.
;------------------------------------------------------------------------------
LOAD_CURRENT_TCB_TO_SP MACRO
    #if (configNUMBER_OF_CORES > 1)
    stsr    PEID, sp, 2      ; Get PEID: The core ID is the PEID.
    shl     2, sp            ; 4 bytes for each PE.
    movhi   HI1(_pxCurrentTCBs), sp, sp
    ld.w    LW1(_pxCurrentTCBs)[sp], sp
    #else
    mov     _pxCurrentTCB, sp
    ld.w    0[sp], sp
    #endif
    ENDM

;------------------------------------------------------------------------------
; Load the GP (r4) and TP (r5) values of the kernel from ulPortGlobalPointer and ulPortTextPointer:
;   A task in User mode can change GP and TP.
;   The macro uses GP and TP as the scratch registers.
; Use the macro only after the TP value of the interrupted code is saved:
;   TP is part of the saved context.
;------------------------------------------------------------------------------
LOAD_KERNEL_BASE_REGISTERS MACRO
    mov     _ulPortGlobalPointer, gp
    ld.w    0[gp], gp
    mov     _ulPortTextPointer, tp
    ld.w    0[tp], tp
    ENDM
#endif

;------------------------------------------------------------------------------
; Set SP to the value in EIWR before eiret, when the MPU is enabled:
;   EIWR holds the SP of the interrupted code, or the SP selected by the handler.
;
; Without the MPU, the handlers do not use EIWR for the SP:
;   The macro is empty.
;------------------------------------------------------------------------------
LOAD_SP_FROM_EIWR MACRO
    #if (1 == configENABLE_MPU)
    stsr    EIWR, sp
    #endif
    ENDM

;------------------------------------------------------------------------------
; Set EIIC to the interrupt cause of the ISR that runs on the current PE, before eiret:
;   SYSCALL and nested interrupts change EIIC.
;   The ISR reads its interrupt number from EIIC after the handler returns.
;   Only _vIrq_Handler writes ulPortRunningInterruptCause.
; Use only r7:
;   Use the macro before r7 of the interrupted code is restored.
;------------------------------------------------------------------------------
LOAD_EIIC_FROM_RUNNING_INTERRUPT_CAUSE MACRO
    #if (configNUMBER_OF_CORES > 1)
    stsr    PEID, r7, 2      ; Get PEID: The core ID is the PEID.
    shl     2, r7            ; 4 bytes for each PE.
    movhi   HI1(_ulPortRunningInterruptCause), r7, r7
    ld.w    LW1(_ulPortRunningInterruptCause)[r7], r7
    #else
    mov     _ulPortRunningInterruptCause, r7
    ld.w    0[r7], r7
    #endif
    ldsr    r7, EIIC
    ENDM

;------------------------------------------------------------------------------
; Save the full context of the current task:
;   With the MPU, in ulContext of the TCB,
;   then store the location of the context in pxTopOfStack of the TCB.
;
;   Without the MPU, on the stack of the task, then store the SP in the TCB.
;------------------------------------------------------------------------------
portSAVE_CONTEXT MACRO
    #if (1 == configENABLE_MPU)
    ; Save the context in ulContext of the TCB, not on the stack of the task:
    ;   A task in User mode can set the SP to any address.
    ;   EIWR holds the SP of the task: SP is free to use as a scratch register.
    LOAD_CURRENT_TCB_TO_SP
    ld.w    0[sp], sp        ; pxTopOfStack: Location in the TCB where the context is saved.
    #endif

    prepare {lp}, 0

    ; Save r1, r2, r5 to r30, and EIPSW, EIPC, EIIC, EIWR, CTPSW, CTPC on the stack.
    pushsp  r5-r30
    ; $nowarning
    pushsp  r1-r2
    ; $warning

    stsr    EIPSW, r15
    stsr    EIPC, r16
    stsr    EIIC, r17
    stsr    EIWR, r18
    stsr    CTPSW, r19
    stsr    CTPC, r20
    pushsp  r15-r20

    ; Save FPU registers to stack if FPU is enabled.
    #if (1 == configENABLE_FPU)
    stsr    FPSR, r18
    stsr    FPEPC, r19
    pushsp  r18-r19
    #endif

    ; Save FXU registers to stack if FXU is enabled.
    #if (1 == configENABLE_FXU)
    mov     r0, r20
    mov     r0, r21
    stsr    5, r19, 0        ; Get PSW.
    shl     14, r19          ; Move PSW.CU1 to the sign bit: PSW.CU1 is 1 only on a PE with an FXU.
    bp      $+10             ; Skip the next 2 instructions if PSW.CU1 is 0:
                             ;   The FXU registers cannot be accessed.
    stsr    FXSR, r20, 10    ; If PSW.CU1 is 1, save the FXU register.
    stsr    FXXP, r21, 10    ; If PSW.CU1 is 1, save the FXU register.
    pushsp  r20-r21
    #endif

    #if (1 == configENABLE_MPU)
    ; Keep the location of the saved context in r20:
    ;   r20 is already saved, and the C functions keep r20 unchanged.
    mov     sp, r20

    ; Continue on the interrupt stack of the PE:
    ;   No interrupt handler runs on the PE when the context of a task is saved.
    LOAD_INTERRUPT_STACK_TO_SP

    ; Load the GP and TP values of the kernel before the C functions run.
    LOAD_KERNEL_BASE_REGISTERS

    ; Store the location of the saved context in pxTopOfStack of the TCB.
    ; Get current TCB, the return value is stored in r10 (IAR compiler).
    jarl    _pvPortGetCurrentTCB, lp
    st.w    r20, 0[r10]
    #else
    ; Get current TCB, the return value is stored in r10 (IAR compiler).
    jarl    _pvPortGetCurrentTCB, lp
    st.w    sp, 0[r10]
    #endif

    ENDM

;------------------------------------------------------------------------------
; Restore the full context of the current task:
;   With the MPU, from ulContext of the TCB,
;   then set the SP of the task from EIWR.
;
;   Without the MPU, from the stack of the task,
;   after loading the SP from the TCB.
;------------------------------------------------------------------------------
portRESTORE_CONTEXT MACRO
    ; Current TCB is returned by r10 (IAR compiler).
    jarl    _pvPortGetCurrentTCB, lp
    ld.w    0[r10], sp       ; Restore the stack pointer from the TCB.

    #if (1 == configENABLE_MPU)
    ; Store in pxTopOfStack of the TCB the location where the context is saved next:
    ;   The spare word at the end of ulContext.
    addi    CONTEXT_SIZE_IN_BYTES, sp, r11
    st.w    r11, 0[r10]
    #endif

    ; Restore FXU registers if FXU is enabled.
    #if (1 == configENABLE_FXU)
    popsp   r20-r21
    stsr    5, r19, 0        ; Get PSW.
    shl     14, r19          ; Move PSW.CU1 to the sign bit: PSW.CU1 is 1 only on a PE with an FXU.
    bp      $+10             ; Skip the next 2 instructions if PSW.CU1 is 0:
                             ;   The FXU registers cannot be accessed.
    ldsr    r21, FXXP, 10    ; If PSW.CU1 is 1, restore the FXU register.
    ldsr    r20, FXSR, 10    ; If PSW.CU1 is 1, restore the FXU register.
    #endif

    ; Restore FPU registers if FPU is enabled.
    #if (1 == configENABLE_FPU)
    popsp   r18-r19
    ldsr    r19, FPEPC
    ldsr    r18, FPSR
    #endif

    ; Restore EIPSW, EIPC, EIWR, CTPSW, CTPC, then r1, r2, r5 to r30.
    ; Do not restore the saved EIIC (r17):
    ;   LOAD_EIIC_FROM_RUNNING_INTERRUPT_CAUSE sets EIIC.
    popsp   r15-r20
    ldsr    r20, CTPC
    ldsr    r19, CTPSW
    ldsr    r18, EIWR        ; Restore EIWR (with the MPU: SP of the task).
    ldsr    r16, EIPC
    ldsr    r15, EIPSW
    LOAD_EIIC_FROM_RUNNING_INTERRUPT_CAUSE

    ; $nowarning
    popsp   r1-r2
    ; $warning
    popsp   r5-r30

    dispose 0, {lp}

    LOAD_SP_FROM_EIWR        ; With the MPU: SP of the task.

    ENDM

;------------------------------------------------------------------------------
; Save the registers used by the interrupt and SYSCALL handlers.
;------------------------------------------------------------------------------
SAVE_REGISTER MACRO
    ; Save r1, r2, r5 to r19, ep, lp, and EIPSW, EIPC, EIIC, EIWR, CTPSW, CTPC on the stack.
    ; Do not save r20 to r29, to use less stack:
    ;   The handlers do not use r20 to r29.
    ;   The C functions called by the handlers keep r20 to r29 unchanged.
    pushsp  r5-r19
    ; $nowarning
    pushsp  r1-r2
    ; $warning

    stsr    EIPSW, r19
    stsr    EIPC, r18
    stsr    EIIC, r17
    mov     lp, r16
    mov     ep, r15
    stsr    CTPSW, r14
    stsr    CTPC, r13
    stsr    EIWR, r12        ; Copy EIWR to r12 for saving to the stack.

    ; Save general-purpose registers and the interrupt context to the stack.
    pushsp  r12-r19

    ; Save FPU registers to stack if FPU is enabled.
    #if (1 == configENABLE_FPU)
    stsr    FPSR, r18
    stsr    FPEPC, r19
    pushsp  r18-r19
    #endif

    ; Save FXU registers to stack if FXU is enabled.
    #if (1 == configENABLE_FXU)
    mov     r0, r17
    mov     r0, r18
    stsr    5, r19, 0        ; Get PSW.
    shl     14, r19          ; Move PSW.CU1 to the sign bit: PSW.CU1 is 1 only on a PE with an FXU.
    bp      $+10             ; Skip the next 2 instructions if PSW.CU1 is 0:
                             ;   The FXU registers cannot be accessed.
    stsr    FXSR, r17, 10    ; If PSW.CU1 is 1, save the FXU register.
    stsr    FXXP, r18, 10    ; If PSW.CU1 is 1, save the FXU register.
    pushsp  r17-r18
    #endif

    ENDM

;------------------------------------------------------------------------------
; Restore the registers saved by SAVE_REGISTER.
;------------------------------------------------------------------------------
RESTORE_REGISTER MACRO
    ; Restore FXU registers if FXU is enabled.
    #if (1 == configENABLE_FXU)
    popsp   r17-r18
    stsr    5, r19, 0        ; Get PSW.
    shl     14, r19          ; Move PSW.CU1 to the sign bit: PSW.CU1 is 1 only on a PE with an FXU.
    bp      $+10             ; Skip the next 2 instructions if PSW.CU1 is 0:
                             ;   The FXU registers cannot be accessed.
    ldsr    r18, FXXP, 10    ; If PSW.CU1 is 1, restore the FXU register.
    ldsr    r17, FXSR, 10    ; If PSW.CU1 is 1, restore the FXU register.
    #endif

    ; Restore FPU registers if FPU is enabled.
    #if (1 == configENABLE_FPU)
    popsp   r18-r19
    ldsr    r19, FPEPC
    ldsr    r18, FPSR
    #endif

    ; Load the saved system context from the stack into r12 to r19.
    ; Do not restore the saved EIIC (r17):
    ;   LOAD_EIIC_FROM_RUNNING_INTERRUPT_CAUSE sets EIIC.
    popsp   r12-r19
    ldsr    r13, CTPC
    ldsr    r14, CTPSW
    mov     r15, ep
    mov     r16, lp

    ; Restore EIWR: With the MPU, EIWR holds the SP after eiret.
    ldsr    r12, EIWR

    ldsr    r18, EIPC
    ldsr    r19, EIPSW
    LOAD_EIIC_FROM_RUNNING_INTERRUPT_CAUSE

    ; $nowarning
    popsp   r1-r2
    ; $warning
    popsp   r5-r19

    ENDM

;------------------------------------------------------------------------------
; Configure the local MPU regions and restore the first task on the other PEn.
; Reached from _vIrq_Handler_StartFirstTask.
;------------------------------------------------------------------------------
_vPortStartFirstTask_SlaveCores:
    #if (1 == configENABLE_MPU)
    jarl    _vPortSetupMPU, lp

    ; Apply the selected task memory permissions before restoring the context of the task.
    jarl    _vPortApplyTaskMPUSettings, lp
    #endif

    portRESTORE_CONTEXT
    eiret

;------------------------------------------------------------------------------
; Configure the local MPU regions and restore the first task on PE0.
; Reached through the shared SYSCALL handler on portSYSCALL_START_SCHEDULER.
;------------------------------------------------------------------------------
_vRestoreContextOfFirstTask:
    popsp   r6-r7            ; Restore r6, r7 used in SYSCALL_Handler.

    #if (1 == configENABLE_MPU)
    jarl    _vPortSetupMPU, lp

    ; Apply the selected task memory permissions before restoring the context of the task.
    jarl    _vPortApplyTaskMPUSettings, lp
    #endif

    portRESTORE_CONTEXT
    eiret

;------------------------------------------------------------------------------
; Request a task yield through _vPortSYSCALL_Handler.
;------------------------------------------------------------------------------
_vPortYield:
    syscall portSYSCALL_YIELD
    jmp     [lp]             ; Return to caller function.

;------------------------------------------------------------------------------
; Handle all SYSCALL exceptions:
;   vPortSetSCBTable() points every entry of the SYSCALL table to _vPortSYSCALL_Handler.
;   _vPortSYSCALL_Handler reads the SYSCALL number from EIIC and branches:
;     0 to NUM_SYSTEM_CALLS - 1: _vSYSCALL_Enter_MPUv2_Handler.
;     portSYSCALL_SYSTEM_CALL_EXIT (104): _vSYSCALL_Exit_MPUv2_Handler.
;     portSYSCALL_START_SCHEDULER (102): _vRestoreContextOfFirstTask.
;     portSYSCALL_YIELD (105): _vSYSCALL_YIELD_Handler.
;     portSYSCALL_RAISE_PRIVILEGE (103): _vPortRaisePrivilege_ASM.
;     portSYSCALL_RESET_PRIVILEGE (106): _vPortResetPrivilege_ASM.
;     Other numbers: Do nothing and return.
;
; With the MPU, do not write to the stack of a task in User mode:
;   The task can set the SP to any address.
;   Keep the SP of the interrupted code in EIWR, and use the interrupt stack of the PE.
;   Every exit sets the SP from EIWR again (LOAD_SP_FROM_EIWR).
;------------------------------------------------------------------------------
_vPortSYSCALL_Handler:
#if (1 == configENABLE_MPU)
    ; Keep the SP of the interrupted code in EIWR:
    ;   SP is then free to use as a scratch register.
    ldsr    sp, EIWR
    stsr    EIPSW, sp
    shl     1, sp            ; Move EIPSW.UM to the sign bit.
    bn      M:_vPortSYSCALL_Handler_FromUserMode
    stsr    EIWR, sp         ; From Supervisor mode: Keep the SP of the interrupted code.
    br      _vPortSYSCALL_Handler_ReadNumber

_vPortSYSCALL_Handler_FromUserMode:
    ; From User mode: Use the interrupt stack of the PE:
    ;   No interrupt handler runs on the PE when a task in User mode runs.
    LOAD_INTERRUPT_STACK_TO_SP

_vPortSYSCALL_Handler_ReadNumber:
#endif
    ; Save r6 and r7, then read the SYSCALL number from EIIC.
    pushsp  r6-r7            ; Save r6, r7 before using r6, r7 in SYSCALL_Handler.
    stsr    EIIC, r6
    andi    EIIC_vSYSCALL_MSK, r6, r6

#if (1 == configENABLE_MPU)
#if (0 == configUSE_MPU_WRAPPERS_V1)
    mov     NUM_SYSTEM_CALLS, r7
    cmp     r7, r6
    bl      M:_vSYSCALL_Enter_MPUv2_Handler

    mov     portSYSCALL_SYSTEM_CALL_EXIT, r7
    cmp     r6, r7
    be      M:_vSYSCALL_Exit_MPUv2_Handler
#endif
#endif

;------------------------------------------------------------------------------
; Handle the yield and the start of the scheduler.
; With MPU wrapper V1, also handle the privilege changes.
;------------------------------------------------------------------------------
_vSYSCALL_PORT_Handler:
    mov     portSYSCALL_YIELD, r7
    cmp     r7, r6
    be      M:_vSYSCALL_YIELD_Handler

    mov     portSYSCALL_START_SCHEDULER, r7
    cmp     r7, r6
#if (1 == configENABLE_MPU)
    be      M:_vSYSCALL_PORT_Handler_CheckStartScheduler
#else
    be      M:_vRestoreContextOfFirstTask
#endif

#if (1 == configENABLE_MPU)
#if (1 == configUSE_MPU_WRAPPERS_V1)
    mov     portSYSCALL_RAISE_PRIVILEGE, r7
    cmp     r7, r6
    be      M:_vPortRaisePrivilege_ASM

    mov     portSYSCALL_RESET_PRIVILEGE, r7
    cmp     r7, r6
    be      M:_vPortResetPrivilege_ASM
#endif
#endif

    ; Other SYSCALL numbers and rejected requests: Do nothing and return.
_vSYSCALL_PORT_Handler_Return:
    LOAD_EIIC_FROM_RUNNING_INTERRUPT_CAUSE
    popsp r6-r7 ; Restore r6, r7 used in SYSCALL_Handler.
    LOAD_SP_FROM_EIWR
    eiret

#if (1 == configENABLE_MPU)
;------------------------------------------------------------------------------
; Accept the start of the scheduler only from the privileged code section:
;   Only _vPortStartFirstTask raises portSYSCALL_START_SCHEDULER.
;   EIPC holds the address after the SYSCALL, and a task cannot write EIPC.
;------------------------------------------------------------------------------
_vSYSCALL_PORT_Handler_CheckStartScheduler:
    stsr    EIPC, r6
    mov     __privileged_functions_start__, r7
    cmp     r7, r6
    bl      M:_vSYSCALL_PORT_Handler_Return    ; Reject: EIPC is below the section.
    mov     __privileged_functions_end__, r7
    cmp     r6, r7
    bl      M:_vSYSCALL_PORT_Handler_Return    ; Reject: EIPC is above the section.
    jr      _vRestoreContextOfFirstTask
#endif

#if (1 == configENABLE_MPU)
#if (1 == configUSE_MPU_WRAPPERS_V1)
;------------------------------------------------------------------------------
; Request Supervisor mode through the shared SYSCALL handler.
; Grant Supervisor mode only when the SYSCALL instruction is in the MPU wrapper code region:
;   The region is __syscalls_flash_start__ to __syscalls_flash_end__, and holds the MPU wrappers.
;------------------------------------------------------------------------------
_vPortRaisePrivilege_ASM:
_vPortCheck_syscalls_flash_start__:
    stsr    EIPC, r6
    mov     __syscalls_flash_start__, r7
    cmp     r6, r7
    bnh     M:_vPortCheck_syscalls_flash_end__

_vPortExitRaisePrivilege:
    LOAD_EIIC_FROM_RUNNING_INTERRUPT_CAUSE
    popsp   r6-r7            ; Restore r6, r7 used in SYSCALL_Handler.
    LOAD_SP_FROM_EIWR
    eiret                    ; Return to caller function.

_vPortCheck_syscalls_flash_end__:
    mov     __syscalls_flash_end__, r7
    cmp     r6, r7
    bnl     M:_vPortAllowRaisePrivilege
    br      _vPortExitRaisePrivilege

_vPortAllowRaisePrivilege:
    stsr    EIPSW, r6
    mov     EIPSW_UM, r7
    not     r7, r7
    and     r7, r6
    ldsr    r6, EIPSW

    ; Run the MPU wrapper with the GP and TP values of the kernel:
    ;   A task can change GP and TP before the SYSCALL.
    LOAD_KERNEL_BASE_REGISTERS
    br      _vPortExitRaisePrivilege

_vPortResetPrivilege_ASM:
_vPortAllowDropRaisePrivilege:
    stsr    EIPSW, r6
    mov     EIPSW_UM, r7
    or      r7, r6
    ldsr    r6, EIPSW
    br      _vPortExitRaisePrivilege
#endif
#endif

#if (1 == configENABLE_MPU)
#if (0 == configUSE_MPU_WRAPPERS_V1)
;------------------------------------------------------------------------------
; Validate the caller of MPU Wrapper V2 system calls
; (channel lower than NUM_SYSTEM_CALLS) and run the system call
; on the system-call stack of the task.
;
; Schedule _vRequestSystemCallExit to run once the call completes.
;------------------------------------------------------------------------------
_vSYSCALL_Enter_MPUv2_Handler:
    popsp   r6-r7           ; Restore r6, r7 used in SYSCALL_Handler.

    ; Save the caller context:
    ;   From User mode: On the interrupt stack of the PE.
    ;   From Supervisor mode: On the stack of the caller.
    SAVE_REGISTER

    ; Load the GP and TP values of the kernel before the C functions run.
    LOAD_KERNEL_BASE_REGISTERS

_vSYSCALL_Enter_MPUv2_Handler_UnPri_Impl:
    jarl    _vSYSCALL_GetPositionOfRegInStack, lp
    ld.w    STACK_OFFSET_TO_EIPC[r10], r9     ; Arg4 ulCallerEIPC: Address after the SYSCALL.
    ld.w    STACK_OFFSET_TO_EIWR[r10], r8     ; Arg3 ulCallerSP: SP of the task before the SYSCALL.
    ld.w    STACK_OFFSET_TO_LP[r10], r7       ; Arg2 ulCallerLP: Return address of the MPU wrapper.

    stsr    EIIC, r6
    andi    EIIC_vSYSCALL_MSK, r6, r6         ; Arg1 ulSyscallNumber: System call number from EIIC.
    jarl    _pvPortSystemCallEnter, lp        ; r10: Implementation address, or 0 when rejected.
    cmp     r0, r10
    be      M:_vSYSCALL_Enter_MPUv2_Handler_Return

    mov     r10, r7
    jarl    _vSYSCALL_GetPositionOfRegInStack, lp
    st.w    r7, STACK_OFFSET_TO_EIPC[r10]     ; From SAVE_REGISTER, EIPC position.

    stsr    EIPSW, r6        ; Set Supervisor mode in the saved EIPSW.
    mov     EIPSW_UM, r7
    not     r7, r7
    and     r7, r6
    st.w    r6, STACK_OFFSET_TO_EIPSW[r10]    ; From SAVE_REGISTER, EIPSW position.

    mov     _vRequestSystemCallExit, lp
    st.w    lp, STACK_OFFSET_TO_LP[r10]       ; From SAVE_REGISTER, LP position.

    ; Set the system-call stack of the task as the SP after the return from the exception.
    jarl    _pulPortSystemCallGetStackTop, lp
    mov     r10, r7          ; Keep the result: _vSYSCALL_GetPositionOfRegInStack uses r10 and r11.
    jarl    _vSYSCALL_GetPositionOfRegInStack, lp
    st.w    r7, STACK_OFFSET_TO_EIWR[r10]     ; From SAVE_REGISTER, EIWR position: SP after eiret.

    RESTORE_REGISTER

    ; Run the implementation of the system call with the GP and TP values of the kernel.
    LOAD_KERNEL_BASE_REGISTERS
    LOAD_SP_FROM_EIWR
    eiret

_vSYSCALL_Enter_MPUv2_Handler_Return:
    RESTORE_REGISTER
    LOAD_SP_FROM_EIWR
    eiret

;------------------------------------------------------------------------------
; Get the address of EIPSW in the frame saved by SAVE_REGISTER:
;   Skip the FXU and FPU registers, saved below EIPSW.
; Output r10: Address of EIPSW.
; Uses r11 as a scratch register.
;------------------------------------------------------------------------------
_vSYSCALL_GetPositionOfRegInStack:
    mov     sp, r10

#if (1 == configENABLE_FXU)
    mov     8, r11           ; Skip 2 stack slots (4 bytes each) for FXU.
    add     r11, r10         ; r10 += r11. The FXU slots are reserved on every PE.
#endif

#if (1 == configENABLE_FPU)
    mov     8, r11           ; Skip 2 stack slots (4 bytes each) for FPU.
    add     r11, r10         ; r10 += r11.
#endif
    jmp     [lp]

;------------------------------------------------------------------------------
; End MPU Wrapper V2 system calls (channel portSYSCALL_SYSTEM_CALL_EXIT):
;   Validate the request from _vRequestSystemCallExit.
;   Return to the caller of the MPU wrapper in User mode on the task stack.
;
; The return value of the system call stays in r10.
;------------------------------------------------------------------------------
_vSYSCALL_Exit_MPUv2_Handler:
    popsp   r6-r7            ; Restore r6, r7 used in SYSCALL_Handler.

    ; Save the caller context:
    ;   From _vRequestSystemCallExit: On the system-call stack.
    ;   From User mode: On the interrupt stack of the PE.
    SAVE_REGISTER

    ; Load the GP and TP values of the kernel before the C functions run:
    ;   A task in User mode can also raise portSYSCALL_SYSTEM_CALL_EXIT.
    LOAD_KERNEL_BASE_REGISTERS

_vSYSCALL_Exit_MPUv2_Handler_UnPriv_Impl:
    jarl    _vSYSCALL_GetPositionOfRegInStack, lp
    ld.w    STACK_OFFSET_TO_EIPC[r10], r6     ; Arg1 ulCallerEIPC: Address after the SYSCALL.
    jarl    _ulPortSystemCallGetCallerLP, lp  ; r10: Return address, or 0 when rejected.
    cmp     r0, r10
    be      _vSYSCALL_Exit_MPUv2_Handler_Return

    mov     r10, r7
    jarl    _vSYSCALL_GetPositionOfRegInStack, lp
    st.w    r7, STACK_OFFSET_TO_LP[r10]       ; From SAVE_REGISTER, LP position.
    st.w    r7, STACK_OFFSET_TO_EIPC[r10]     ; From SAVE_REGISTER, EIPC position (LP == EIPC).
    stsr    EIPSW, r6        ; Set User mode in the saved EIPSW.
    mov     EIPSW_UM, r7
    or      r7, r6
    st.w    r6, STACK_OFFSET_TO_EIPSW[r10]    ; From SAVE_REGISTER, EIPSW position.

    ; Set the task stack as the SP after the return from the exception.
    jarl    _pulPortSystemCallGetCallerSPAndClear, lp
    mov     r10, r7          ; Keep the result: _vSYSCALL_GetPositionOfRegInStack uses r10 and r11.
    jarl    _vSYSCALL_GetPositionOfRegInStack, lp
    st.w    r7, STACK_OFFSET_TO_EIWR[r10]     ; From SAVE_REGISTER, EIWR position: SP after eiret.

    RESTORE_REGISTER
    LOAD_SP_FROM_EIWR
    eiret

_vSYSCALL_Exit_MPUv2_Handler_Return:
    RESTORE_REGISTER
    LOAD_SP_FROM_EIWR
    eiret

#endif
#endif

;------------------------------------------------------------------------------
; Handle task yield through the shared system-call flow.
; With the MPU, check the interrupt handlers of the PE first:
;   The context of the task is saved in ulContext of the TCB only when the task is switched.
;------------------------------------------------------------------------------
_vSYSCALL_YIELD_Handler:
    popsp   r6-r7            ; Restore r6, r7 used in SYSCALL_Handler.

#if (1 == configENABLE_MPU)
    ; Save the registers used by the handler, then load the GP and TP values of the kernel.
    SAVE_REGISTER
    LOAD_KERNEL_BASE_REGISTERS

    ; Check uxInterruptNesting of the PE:
    ;   0: Switch the task now.
    ;   Not 0: An interrupt handler runs on the PE.
    ;     Set xPortScheduleStatus of the PE to request the switch, then return.
    ;     _vIrq_Handler switches the task when the last interrupt handler of the PE ends.
    jarl    _xPortGetCoreID, lp         ; Return value is contained in r10 (IAR compiler).
    mov     r10, r11
    shl     2, r11
    mov     _uxInterruptNesting, r19
    add     r11, r19
    ld.w    0[r19], r18
    cmp     r0, r18
    be      M:_vSYSCALL_YIELD_Handler_SaveContext

    mov     _xPortScheduleStatus, r19
    add     r11, r19

    ; Set xPortScheduleStatus[coreID] = portSCHEDULER_TASKSWITCH.
    mov     1, r17
    st.w    r17, 0[r19]

    RESTORE_REGISTER
    LOAD_SP_FROM_EIWR
    eiret

_vSYSCALL_YIELD_Handler_SaveContext:
    ; Restore the registers of the task, then save the context of the task in ulContext of the TCB.
    RESTORE_REGISTER
    portSAVE_CONTEXT

    ; Pass the core ID (r10) as parameter by r6 (IAR compiler) in SMP support.
    jarl    _xPortGetCoreID, lp         ; Return value is contained in r10 (IAR compiler).
    mov     r10, r6

    ; Call the scheduler to select the next task.
    ; vTaskSwitchContext does not raise a SYSCALL on the current PE:
    ;   A yield request for the current PE is only recorded (xYieldPendings).
    ;   A yield request for another PE uses an inter-processor interrupt.
    ; PSW.ID is 1: No EI level interrupt changes uxInterruptNesting of the PE here.
    jarl    _vTaskSwitchContext, lp

    ; Apply the selected task memory permissions before restoring the context of the task.
    jarl    _vPortApplyTaskMPUSettings, lp

    ; Restore the context of the next task to run.
    portRESTORE_CONTEXT
    eiret
#else
    ; Save the context of the current task.
    portSAVE_CONTEXT

    ; Check uxInterruptNesting of the PE:
    ;   0: Switch the task now.
    ;   Not 0: An interrupt handler runs on the PE.
    ;     Set xPortScheduleStatus of the PE to request the switch, then return.
    ;     _vIrq_Handler switches the task when the last interrupt handler of the PE ends.
    jarl    _xPortGetCoreID, lp         ; Return value is contained in r10 (IAR compiler).
    mov     r10, r11
    shl     2, r11
    mov     _uxInterruptNesting, r19
    add     r11, r19
    ld.w    0[r19], r18
    cmp     r0, r18
    be      M:_vSYSCALL_YIELD_Handler_ContextSwitch

    mov     _xPortScheduleStatus, r19
    add     r11, r19

    ; Set xPortScheduleStatus[coreID] = portSCHEDULER_TASKSWITCH.
    mov     1, r17
    st.w    r17, 0[r19]
    br      _vSYSCALL_YIELD_Handler_Exit

_vSYSCALL_YIELD_Handler_ContextSwitch:
    ; Pass coreID (r10) as parameter by r6 (IAR compiler) in SMP support.
    mov     r10, r6

    ; Call the scheduler to select the next task.
    ; vTaskSwitchContext does not raise a SYSCALL on the current PE:
    ;   A yield request for the current PE is only recorded (xYieldPendings).
    ;   A yield request for another PE uses an inter-processor interrupt.
    ; PSW.ID is 1: No EI level interrupt changes uxInterruptNesting of the PE here.
    jarl    _vTaskSwitchContext, lp

_vSYSCALL_YIELD_Handler_Exit:
    ; Restore the context of the next task to run.
    portRESTORE_CONTEXT
    eiret
#endif

;------------------------------------------------------------------------------
; _vIrq_Handler
; Handle EI level interrupts and call the registered ISR.
; With the MPU, do not write to the stack of a task in User mode:
;   The task can set the SP to any address.
;   Keep the SP of the interrupted code in EIWR, and use the interrupt stack of the PE.
;   Every exit sets the SP from EIWR again (LOAD_SP_FROM_EIWR).
;------------------------------------------------------------------------------
_vIrq_Handler:
#if (1 == configENABLE_MPU)
    ; Keep the SP of the interrupted code in EIWR:
    ;   SP is then free to use as a scratch register.
    ldsr    sp, EIWR
    stsr    EIPSW, sp
    shl     1, sp            ; Move EIPSW.UM to the sign bit.
    bn      M:_vIrq_Handler_FromUserMode
    stsr    EIWR, sp         ; From Supervisor mode: Keep the SP of the interrupted code.
#endif
    ; Save used registers.
    SAVE_REGISTER
#if (1 == configENABLE_MPU)
    br      _vIrq_Handler_GetCoreID

_vIrq_Handler_FromUserMode:
    ; From User mode: Use the interrupt stack of the PE:
    ;   No interrupt handler runs on the PE when a task in User mode runs.
    LOAD_INTERRUPT_STACK_TO_SP

    ; Save used registers, then load the GP and TP values of the kernel.
    SAVE_REGISTER
    LOAD_KERNEL_BASE_REGISTERS

_vIrq_Handler_GetCoreID:
#endif

    ; Get the core ID, then increase uxInterruptNesting of the current PE.
    jarl    _xPortGetCoreID, lp         ; Return value is contained in r10 (IAR compiler).
    mov     r10, r17
    shl     2, r17

    mov     _uxInterruptNesting, r19
    add     r17, r19
    ld.w    0[r19], r18
    addi    0x1, r18, r16
    st.w    r16, 0[r19]

    ; Switch to the interrupt stack of the PE for an interrupt of a task:
    ;   uxInterruptNesting of the PE was 0 before the increment.
    ;   Keep the SP of the task in r16 for the end of the interrupt handler.
    ;   A nested interrupt already uses the interrupt stack.
    cmp     r0, r18
    bne     M:_vIrq_Handler_Entry_End

    #if (1 == configENABLE_MPU)
    ; From User mode, the handler already uses the interrupt stack of the PE:
    ;   Keep the SP in r16, without a second switch.
    mov     sp, r16
    stsr    EIPSW, r14
    shl     1, r14           ; Move EIPSW.UM to the sign bit.
    bn      M:_vIrq_Handler_Entry_End
    #endif

    mov     _uxInterruptStack, r14
    add     r17, r14
    ld.w    0[r14], r14
    mov     sp, r16
    mov     r14, sp

_vIrq_Handler_Entry_End:
    ; Update ulPortRunningInterruptCause of the PE:
    ;   The variable holds the interrupt cause (EIIC) of the ISR that runs.
    ;   Keep the value of the interrupted ISR in r15, then store the EIIC of the new ISR.
    ;   LOAD_EIIC_FROM_RUNNING_INTERRUPT_CAUSE sets EIIC from the variable before eiret.
    mov     _ulPortRunningInterruptCause, r14
    add     r17, r14
    ld.w    0[r14], r15      ; Interrupt cause of the interrupted ISR.
    stsr    EIIC, r13
    st.w    r13, 0[r14]      ; Interrupt cause of the new ISR.
    pushsp  r15-r19

    ; Get the interrupt channel from EIIC.
    stsr    EIIC, r6
    andi    EIIC_MSK, r6, r6

    ; Enable nested interrupts, invoke ISR functions from reference table.
    ei
    stsr    4, r16, 1        ; Load the base address of the interrupt reference table.
    andi    0xFFF, r6, r17
    shl     2, r17
    add     r17, r16
    ld.w    0[r16], r16

    ; Invoke registered ISR function.
    jarl    [r16], lp

    di
    synce

    popsp   r15-r19
    st.w    r18, 0[r19]      ; Restore the old nesting count.

    ; Store the interrupt cause of the interrupted ISR again.
    mov     _ulPortRunningInterruptCause, r14
    add     r17, r14
    st.w    r15, 0[r14]

    ; Check for a context switch only when the interrupt is not nested.
    cmp     0x0, r18
    bne     M:_vIrq_Handler_NotSwitchContext
    mov     r16, sp          ; Restore to task stack.

    ; Check if context switch is requested.
    mov     _xPortScheduleStatus, r19
    add     r17, r19
    ld.w    0[r19], r18
    cmp     r0, r18
    bne     M:_vIrq_Handler_SwitchContext

_vIrq_Handler_NotSwitchContext:
    ; No context switch:
    ;   Return to the interrupted code.
    RESTORE_REGISTER
    LOAD_SP_FROM_EIWR
    eiret

; Switch the context (xPortScheduleStatus = 1),
; or start the first task on the other PEn (xPortScheduleStatus = 2).
_vIrq_Handler_SwitchContext:
    ; Clear the context switch pending flag.
    st.w    r0, 0[r19]
    add     -1, r18
    bnz     M:_vIrq_Handler_StartFirstTask

    ; Restore used registers before saving the context of the task.
    RESTORE_REGISTER
    portSAVE_CONTEXT

    ; Get the core ID and pass the ID to vTaskSwitchContext (IAR compiler).
    ; The parameter is not used with one core.
    jarl    _xPortGetCoreID, lp         ; Return value is contained in r10 (IAR compiler).
    mov     r10, r6

    ; Call the scheduler to select the next task.
    ; vTaskSwitchContext does not raise a SYSCALL on the current PE:
    ;   A yield request for the current PE is only recorded (xYieldPendings).
    ;   A yield request for another PE uses an inter-processor interrupt.
    ; PSW.ID is 1: No EI level interrupt changes uxInterruptNesting of the PE here.
    jarl    _vTaskSwitchContext, lp

    #if (1 == configENABLE_MPU)
    ; Apply the selected task memory permissions before restoring the context of the task.
    jarl    _vPortApplyTaskMPUSettings, lp
    #endif

    portRESTORE_CONTEXT
    eiret

_vIrq_Handler_StartFirstTask:
    ; Start the first task on the other PEn:
    ;   Restore the registers saved on entry, then restore the context of the first task.
    RESTORE_REGISTER
    jr      _vPortStartFirstTask_SlaveCores

;------------------------------------------------------------------------------
; Reserved handler for the TRAP0 exception vector.
;------------------------------------------------------------------------------
_vTRAP0_Handler:
    br      _vTRAP0_Handler

;------------------------------------------------------------------------------
; Start the first task.
; With the MPU, the function is in the privileged code section:
;   _vPortSYSCALL_Handler accepts the request only from the section.
;   Keep the jmp [lp] after the SYSCALL: EIPC is the address of the jmp [lp].
;------------------------------------------------------------------------------
#if (1 == configENABLE_MPU)
    SECTION privileged_functions:CODE:NOROOT
#endif
_vPortStartFirstTask:
    syscall portSYSCALL_START_SCHEDULER
    jmp     [lp]

#if (1 == configENABLE_MPU)
#if (0 == configUSE_MPU_WRAPPERS_V1)
;------------------------------------------------------------------------------
; Raise SYSCALL for exiting from a system call.
; The function is in the privileged code section:
;   _vSYSCALL_Exit_MPUv2_Handler accepts the request only from the section.
;   Keep the jmp [lp] after the SYSCALL: EIPC is the address of the jmp [lp].
;------------------------------------------------------------------------------
    SECTION privileged_functions:CODE:NOROOT
_vRequestSystemCallExit:
    syscall portSYSCALL_SYSTEM_CALL_EXIT
    jmp     [lp]
#endif
#endif

 end ; End of this file.
