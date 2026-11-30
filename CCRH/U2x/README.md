# RH850/U2x FreeRTOS Port with CC-RH Compiler

## Introduction

The folder contains the FreeRTOS port for the Renesas RH850/U2x microcontrollers with the CC-RH compiler.<br />
The sections below describe the settings of the application, the test projects and other relevant information.

## Prerequisites
- Compiler: CC-RH.<br />
  The test projects are built with CS+ V8.16.00 and CC-RH V2.08.00.

- FreeRTOS-Kernel V11.3.2 or later: The MPU support of the port defines `xPortIsAuthorizedToAccessBuffer()` with the `size_t` buffer length of `portable.h` V11.3.2.<br />
  V11.3.0 and V11.3.1 use `uint32_t`.

| Device | FPU | FXU | SMP | PEn (maximum `configNUMBER_OF_CORES`)                   |
|--------|-----|-----|-----|---------------------------------------------------------|
| U2A6   | Yes | No  | Yes | 2                                                       |
| U2A8   | Yes | No  | Yes | 2                                                       |
| U2A16  | Yes | No  | Yes | 4                                                       |
| U2B6   | Yes | Yes | Yes | 3                                                       |
| U2B10  | Yes | Yes | Yes | 4 (performance configuration), 3 (safety configuration) |
| U2C2   | Yes | No  | No  | 1                                                       |
| U2C4   | Yes | No  | Yes | 2                                                       |
| U2C8   | Yes | No  | Yes | 2                                                       |

In SMP configurations, FreeRTOS runs on PE0 to PE(`configNUMBER_OF_CORES` - 1), at most 7 PEn (see [FreeRTOS Configuration](#freertos-configuration)).<br />
The test projects use 2 PEn on U2Ax and U2Cx, and 3 PEn on U2Bx.

## Link to Test Project

The test projects are in [RH850_U2Ax_CCRH](https://github.com/FreeRTOS/FreeRTOS-Partner-Supported-Demos/tree/main/RH850_U2Ax_CCRH), [RH850_U2Bx_CCRH](https://github.com/FreeRTOS/FreeRTOS-Partner-Supported-Demos/tree/main/RH850_U2Bx_CCRH) and [RH850_U2Cx_CCRH](https://github.com/FreeRTOS/FreeRTOS-Partner-Supported-Demos/tree/main/RH850_U2Cx_CCRH).<br />
The projects contain example tasks and configurations for RH850/U2Ax, RH850/U2Bx and RH850/U2Cx.

## Setup for Vector Table
   1. Place the Vector Table of each PE in a separate section:
      - In the linker section settings, add a section for the Vector Table of each Processing Element (PE).

      - Bits 8 to 0 of INTBP are always 0: Align each Vector Table to 512 bytes.

      For example, in **Section Settings** (CS+ Link Options), add:

      | Address    | Section             |
      |------------|---------------------|
      | 0x00040000 | .inttable_PE0.const |
      | 0x00041000 | .inttable_PE1.const |
      | 0x00042000 | .inttable_PE2.const |

      ![Sections of the Vector Tables](../Image/Allocate_Stack_For_Vector_Table.png)

   2. Declare the Vector Table in the source code:
      - Define the Vector Table of each PE in the application source code, in the section of step 1.

      - Define the type of the entries and the number of entries in the application,<br />
        for example `typedef void (* int_vector_t)( void );` and `#define RTOS_VECTOR_TABLE_MAX_ENTRIES    ( 1024 )`.

      For example, in **main.c** (U2Bx):<br />
      <pre>
      /*
       * Interrupt vector table for PE0 (INTBP of PE0).
       * Mapping into the memory section ".inttable_PE0".
       */
      #pragma section const ".inttable_PE0"
      const int_vector_t g_vector_table_PE0[ RTOS_VECTOR_TABLE_MAX_ENTRIES ] =
      {
          #if ( configNUMBER_OF_CORES > 1 )
              [ 1 ] = vPortIPIHandler,             /* Internal processor interrupt 1. */
          #endif /* End of #if ( configNUMBER_OF_CORES > 1 ) */
          [ 360 ] = vPortTickISR,                  /* INTOSTM0TINT (OSTM0 interrupt). */
          [ 621 ] = r_Config_UART0_interrupt_send, /* EIC621: INTRLIN30UR0 (RLIN30 transmit interrupt). */
      };

      #if ( configNUMBER_OF_CORES > 1 )
          /*
           * Interrupt vector table for PE1 (INTBP of PE1).
           * Mapping into the memory section ".inttable_PE1".
           */
          #pragma section const ".inttable_PE1"
          const int_vector_t g_vector_table_PE1[ RTOS_VECTOR_TABLE_MAX_ENTRIES ] =
          {
              [ 1 ] = vPortIPIHandler, /* Internal processor interrupt 1. */
          };
      #endif /* End of #if ( configNUMBER_OF_CORES > 1 ) */

      #pragma section default
      </pre>

   3. Set INTBP to the address of the Vector Table in the startup code of each PE:

      For example, in **startup_PEn.asm**:<br />
      <pre>
      $if (PE1_USED == 1)
      __PE1:
          ;-- Initialization of the interrupt base pointer
          mov     #_g_vector_table_PE1, r10
          ldsr    r10, 4, 1                   ; INTBP

          mov     #_PE1_stacktop, sp          ; Set the stack pointer
          mov     #__ex_entry_PE1, r10        ; EBASE register address
          mov     #_main_PE1, r12             ; Entry point of PE1
      $endif

      __DONE:
      </pre>

   4. Interrupt Vector Configuration:
      - Use the direct vector method with reduced interrupt handling: Set DV = 1 and RINT = 1 in the base register of the exception table.<br />
        PSW.EBV selects the base register: EBASE when PSW.EBV is 1, RBASE when PSW.EBV is 0.

      - Every EIINTn interrupt then uses the exception handler at base + 0x100.<br />
        Jump from the handler to `_vIrq_Handler` of the port.<br />
        `_vIrq_Handler` calls the ISR in entry n of the Vector Table at INTBP.

      For example, in **startup_PE0.asm**:<br />
      <pre>
      EBASE_DV_RINT   .set 0x00000003

          mov     #__ex_entry_PE0, r10
          mov     EBASE_DV_RINT, r11
          or      r11, r10
          ldsr    r10, 3, 1                   ; EBASE
          synci

      __ex_entry_PE0:
          ; Exception entries 0x0000 to 0x00F0.
          jr      _vIrq_Handler               ; 0x0100 EIINTn: EBASE.RINT = 1, all
      </pre>

## Assembler Configuration
   `portasm.s` includes `memory_regions.inc`.<br />
   Define the following symbols in `memory_regions.inc` with `.set`.<br />
   The CC-RH assembler cannot read C headers: Set the same values as in FreeRTOSConfig.h.

   | Macro                       | Meaning                                                                                                                 |
   |-----------------------------|-------------------------------------------------------------------------------------------------------------------------|
   | `configNUMBER_OF_CORES`     | Number of cores running FreeRTOS: 1, or more than 1 for SMP                                                             |
   | `configENABLE_FPU`          | Save and restore FPSR and FPEPC (0 or 1)                                                                                |
   | `configENABLE_FXU`          | Save and restore FXSR and FXXP on the PEn with an FXU (0 or 1, see [FPU and FXU Units Usage](#fpu-and-fxu-units-usage)) |
   | `configENABLE_MPU`          | MPU support (0 or 1)                                                                                                    |
   | `configUSE_MPU_WRAPPERS_V1` | MPU wrapper: 0 for V2, 1 for V1 (see [MPU Support](#mpu-support))                                                       |

   The assembler stops with error E0551215 ("Illegal label reference") when `memory_regions.inc` does not define a symbol of `portasm.s`.

   For example:
   <pre>
   ; memory_regions.inc
   configNUMBER_OF_CORES     .set 1
   configENABLE_FPU          .set 1
   configENABLE_FXU          .set 0
   configENABLE_MPU          .set 0
   configUSE_MPU_WRAPPERS_V1 .set 0</pre>

## FreeRTOS Configuration
   Define the following settings in FreeRTOSConfig.h.<br />
   The port stops with `#error` when a required setting is missing.

   | Setting                             | Required    | Meaning                                                                                                            |
   |-------------------------------------|-------------|--------------------------------------------------------------------------------------------------------------------|
   | `configNUMBER_OF_CORES`             | Always      | Number of cores running FreeRTOS: The same value as in `memory_regions.inc`                                        |
   | `configCORE_ID_MASK`                | SMP         | PEn running FreeRTOS, bit n = PEn: PE0 to PE(`configNUMBER_OF_CORES` - 1), for example `( 0x3UL )` for PE0 and PE1 |
   | `configSPINLOCK_ADDRESS`            | SMP         | Address of a 32-bit variable in Cluster RAM for the spinlock of the port                                           |
   | `configPORT_ISR_STACK_TOPS`         | Always      | Top of the interrupt stack of each PE, from PE0 to PE(`configNUMBER_OF_CORES` - 1)                                 |
   | `configTIMER_CLOCK_HZ`              | Always      | Count clock of the OSTM channel of the RTOS tick                                                                   |
   | `configOSTM0_EIC_ADDRESS`           | Always      | Address of the EIC register of the OSTM channel of the RTOS tick                                                   |
   | `configOSTM0_CMP_ADDRESS`           | Always      | Address of the CMP register of the OSTM channel                                                                    |
   | `configOSTM0_CTL_ADDRESS`           | Always      | Address of the CTL register of the OSTM channel                                                                    |
   | `configOSTM0_TS_ADDRESS`            | Always      | Address of the TS register of the OSTM channel                                                                     |
   | `configTIMER_INT_PRIORITY`          | Always      | Interrupt priority of the RTOS tick                                                                                |
   | `INCLUDE_xTaskGetCurrentTaskHandle` | Single core | Set to 1                                                                                                           |
   | `configSETUP_TICK_INTERRUPT()`      | Optional    | Setup of an application tick interrupt, instead of the OSTM channel                                                |

   - Interrupt stack: Each PE runs the interrupt handlers on a separate interrupt stack.<br />
     With the MPU, the exception handlers of a task in User mode also start on the interrupt stack.<br />
     Size each interrupt stack for the deepest nesting of the interrupt handlers of the PE.

     For example:
     <pre>
     extern uint32_t stacktop[];
     extern uint32_t PE1_stacktop[];

     #define configPORT_ISR_STACK_TOPS                  \
     {                                                  \
         ( UBaseType_t ) ( uintptr_t ) stacktop,        \
         ( UBaseType_t ) ( uintptr_t ) PE1_stacktop     \
     }</pre>

   - RTOS tick: The tick uses one OSTM channel.<br />
     The addresses of OSTM0:

     | Device | EIC (interrupt)       | CMP        | CTL        | TS         |
     |--------|-----------------------|------------|------------|------------|
     | U2Ax   | 0xFFF8018E (EIINT199) | 0xFFBF0000 | 0xFFBF0020 | 0xFFBF0014 |
     | U2Bx   | 0xFFF802D0 (EIINT360) | 0xFFBF0000 | 0xFFBF0020 | 0xFFBF0014 |
     | U2Cx   | 0xFFF8007E (EIINT63)  | 0xFFBF0000 | 0xFFBF0020 | 0xFFBF0014 |

     The Vector Table entry of the interrupt is `vPortTickISR`, for example `[ 63 ] = vPortTickISR` on U2Cx.

   - Spinlock: The port uses the variable at `configSPINLOCK_ADDRESS` for the exclusive control (SET1/CLR1) between the cores.<br />
     Place the variable in Cluster RAM, and set the variable to 0 in the startup code.

     For example, word 0 of the `.mev_address` section in Cluster RAM 0:<br />
     <pre>
     ; startup_PE0.asm
     MEVSIZE         .set 0x4

         .public _ulSpinlockWord
         .section ".mev_address.bss", bss
         .align  4
     _ulSpinlockWord:
         .ds     (MEVSIZE)

     /* FreeRTOSConfig.h */
     extern uint32_t ulSpinlockWord;
     #define configSPINLOCK_ADDRESS    ( &ulSpinlockWord )</pre>

## FPU and FXU Units Usage
   - The FXU is an option of the RH850G4MH CPU core, and only some PEn of a device have one.<br />
     The RH850G4KH CPU core has no FXU.<br />
     PEn with an FXU:

     | Device | PEn with an FXU                    |
     |--------|------------------------------------|
     | U2Ax   | None                               |
     | U2B6   | CPU0                               |
     | U2B10  | CPU0 (CPU2 only in the FCC device) |
     | U2Cx   | None (RH850G4KH)                   |

   - An option byte of the device enables the FXU of a PE (OPBT3.PEn_FPSIMD_EN, n = 0 or 2, on U2Bx).<br />
     The startup code sets PSW.CU1 to use the FXU.<br />
     The port saves the FXU context of a PE only when PSW.CU1 of the PE is 1.<br />
     PSW.CU1 is fixed to 0 on a PE without an FXU: The same port code is correct on every device and PE.<br />
     When `configENABLE_FXU` is 1, the context frame keeps two FXU slots on every PE: A task can move between PEn with and without an FXU.<br />
     A task with FXU instructions must run on a PE with an FXU: In SMP systems, fix the core assignment of the task with `vTaskCoreAffinitySet()`.

   - The port saves FXSR and FXXP of the FXU.<br />
     The FXU vector registers wr0 to wr31 and FXXC are not saved: Only one task may use FXU instructions (intrinsic functions or assembler code).<br />
     The compiler does not generate FXU instructions by itself.<br />
     The FPU has no such restriction: The FPU uses the general-purpose registers r0 to r31.

   - Set `configENABLE_FPU` and `configENABLE_FXU` to 0 in `memory_regions.inc` when the application does not use the FPU or the FXU: The port then does not save and restore the registers of the FPU or the FXU.<br />
     Set `configENABLE_FXU` to 0 also when none of the PEn running FreeRTOS has an FXU.

## Note
   1. Estimate the minimal stack size (`configMINIMAL_STACK_SIZE`) with the formula `[(task_context_size) * 2] + stack_required_for_taskcode`.<br />
      `task_context_size` is `35 * 4 bytes = 140 bytes`, plus 8 bytes with the FPU and 8 bytes with the FXU (at most `39 * 4 bytes = 156 bytes`).

   2. The port uses the SYSCALL instruction for the yield, the start of the scheduler and the MPU system calls.<br />
      Call `vPortSetSCBTable()` on each core before the scheduler starts on the core: Before `vTaskStartScheduler()` on the core starting the scheduler, and before the other cores accept the inter-processor interrupt.<br />
      `vPortSetSCBTable()` sets the SCBP and SCCFG registers of the core to the system call table of the port: The application must not use SYSCALL for other purposes.<br />
      The TRAP0 exception is not used: `_vTRAP0_Handler` of the port is an endless loop, kept for the TRAP0 entry (EBASE + 0x40) of existing exception tables.

   3. Keep GP (r4) at the value set by the startup code (`__gp_data`): The compiler can use GP as a base register.<br />
      With the MPU, the port loads the startup value again before kernel code runs for a task in User mode.

   4. In SMP configurations, the port supports the core affinity of tasks (`configUSE_CORE_AFFINITY`): A task can run on one selected PE or on a subset of the PEn.

   5. The port does not support the access control list of the MPU wrapper V2: Keep `configENABLE_ACCESS_CONTROL_LIST` at 0.<br />
      With 1, the link fails: The port does not define `vPortGrantAccessToKernelObject()` and `vPortRevokeAccessToKernelObject()`.

## MPU Support
   The port supports the FreeRTOS MPU with the MPU wrapper V1 and the MPU wrapper V2.<br />
   Set `configENABLE_MPU` to 1, select the MPU wrapper with `configUSE_MPU_WRAPPERS_V1` in FreeRTOSConfig.h and in `memory_regions.inc`, and add the files of the MPU wrapper to the project:

   | `configUSE_MPU_WRAPPERS_V1` | MPU wrapper | Files                                                                                            |
   |-----------------------------|-------------|--------------------------------------------------------------------------------------------------|
   | 0 (default of FreeRTOS)     | V2          | `mpu_wrappers_v2_asm.c` of the port folder and `portable/Common/mpu_wrappers_v2.c` of the kernel |
   | 1                           | V1          | `portable/Common/mpu_wrappers.c` of the kernel                                                   |

   Each of the files builds only for the matching MPU wrapper: The files of both MPU wrappers can stay in the project.

   MPU wrapper V2 is the default of FreeRTOS.<br />
   Use V2 when the unprivileged tasks are not trusted: With V1, the kernel functions called by an MPU wrapper run in Supervisor mode on the stack of the task.

   - Unprivileged tasks run in User mode (PSW.UM = 1).<br />
     The kernel, privileged tasks and all exception handlers run in Supervisor mode (PSW.UM = 0).

   - MPU wrapper V2: In User mode, an MPU wrapper enters the kernel with a SYSCALL.<br />
     The port accepts the SYSCALL only from the `freertos_system_calls` section, and the kernel function runs on the system-call stack of the task (`configSYSTEM_CALL_STACK_SIZE`).

   - MPU wrapper V1: In User mode, an MPU wrapper raises the privilege with a SYSCALL (`portRAISE_PRIVILEGE()`), calls the kernel function on the stack of the task, and returns to User mode.<br />
     The port raises the privilege only for a SYSCALL in the `freertos_system_calls` section, where `mpu_prototypes.h` of the kernel places the MPU wrappers.

   - FreeRTOS uses the highest-numbered `configTOTAL_MPU_REGIONS` hardware MPU regions of each core: Three fixed regions (kernel code, unprivileged code, kernel data), one region for the stack of the running task, and the task regions of `MemoryRegion_t`.<br />
     `configTOTAL_MPU_REGIONS` must be 5 or more.<br />
     Regions used by the application must stay below the FreeRTOS regions.

   - When the first task starts on a core, `vPortSetupMPU()` programs the fixed regions and enables the MPU of the core (MPM.MPE = 1):
     - If the MPU is already enabled, for example for regions of the application before the scheduler starts, the port keeps the MPM.SVP setting and asserts 0 in MPLA, MPUA and MPAT of the FreeRTOS regions.<br />
       The registers are undefined after reset (except MPAT.E): Clear the registers in the startup code.

     - If the MPU is disabled, the port clears every region of the core and sets MPM.SVP to 0.

   - Do not disable the MPU or reprogram the MPU regions of FreeRTOS after the scheduler starts.

   - The linker must place the sections `privileged_functions`, `freertos_system_calls` and `privileged_data` and provide the symbols of the regions:

     | Symbol                                                           | Region                                                                              |
     |------------------------------------------------------------------|-------------------------------------------------------------------------------------|
     | `__privileged_functions_start__`, `__privileged_functions_end__` | Kernel code, Supervisor mode only                                                   |
     | `__unprivileged_flash_start__`, `__unprivileged_flash_end__`     | Code and constants executable in User mode; must start with `freertos_system_calls` |
     | `__syscalls_flash_start__`, `__syscalls_flash_end__`             | `freertos_system_calls` section                                                     |
     | `__privileged_ram_start__`, `__privileged_ram_end__`             | Kernel data, Supervisor mode only                                                   |

     The end symbols are the address of the last byte of the region (inclusive).<br />
     The section end symbols of the CC-RH linker (`__e<section>`) point to the address after the section: Do not use the `__e<section>` symbols directly.<br />
     `privileged_functions` also holds `_vPortStartFirstTask` of `portasm.s`: The port starts the scheduler only from the section.

   - An access violation raises an MIP or MDP exception (FE level, EBASE + 0x90).<br />
     The application handles the FE level exceptions, not the port.<br />
     At an FE level exception, the CPU keeps the SP of the interrupted code, and a task in User mode can set SP and GP to any value.<br />
     Write every FE level exception handler as follows:
     - Save SP in FEWR, then load the top of a separate stack of the PE before the first memory write.

     - Save GP, then load the GP value of the startup code (`__gp_data`) before the C code.

     - Restore GP, then restore SP from FEWR before FERET.

   For an example, see `_vMPUFaultEntry` in `startup/startup_PE0.asm` of the MPU test projects: [U2Ax_FreeRTOS_Demo_MPU](https://github.com/FreeRTOS/FreeRTOS-Partner-Supported-Demos/tree/main/RH850_U2Ax_CCRH/U2Ax_FreeRTOS_Demo_MPU), [U2Bx_FreeRTOS_Demo_MPU](https://github.com/FreeRTOS/FreeRTOS-Partner-Supported-Demos/tree/main/RH850_U2Bx_CCRH/U2Bx_FreeRTOS_Demo_MPU) and [U2Cx_FreeRTOS_Demo_MPU](https://github.com/FreeRTOS/FreeRTOS-Partner-Supported-Demos/tree/main/RH850_U2Cx_CCRH/U2Cx_FreeRTOS_Demo_MPU).

### RH850 MPU Specifics
   The FreeRTOS MPU interface comes from the Arm MPU.<br />
   The RH850 MPU differs as follows:

   - Number of regions: 32 on U2Ax and U2Bx, 24 on U2Cx (MPCFG.NMPUE + 1).<br />
     The port reads MPCFG.NMPUE and asserts the limit for `configTOTAL_MPU_REGIONS`.

   - Region boundaries: MPLA and MPUA hold the lowest and the highest address of a region, both inclusive, in units of 4 bytes.<br />
     The size and the base address do not need to be a power of two.<br />
     The base address and the length of a `MemoryRegion_t` region must be multiples of 4 bytes, and the region must not overlap the kernel code or the kernel data; the port asserts both.

   - Access permissions: The port converts the FreeRTOS region flags to MPAT bits:

     | `MemoryRegion_t.ulParameters`    | MPAT bits          |
     |----------------------------------|--------------------|
     | `tskMPU_REGION_READ_ONLY`        | UR, SR             |
     | `tskMPU_REGION_READ_WRITE`       | UR, UW, SR, SW     |
     | No `tskMPU_REGION_EXECUTE_NEVER` | UX, SX in addition |

     Exactly one of `tskMPU_REGION_READ_ONLY` and `tskMPU_REGION_READ_WRITE` must be set; the port asserts the rule.<br />
     RG and WG are always set: The permissions apply to every SPID.<br />
     The RH850 MPU has no memory type attribute: `tskMPU_REGION_NORMAL_MEMORY` and `tskMPU_REGION_DEVICE_MEMORY` are ignored.

   - Supervisor mode: With MPM.SVP = 0 (value after reset), the MPU does not check the accesses in Supervisor mode: The regions restrict User mode only.<br />
     The port is tested with MPM.SVP = 0.<br />
     With MPM.SVP = 1, the SR, SW and SX bits also restrict Supervisor mode, and the application must add regions for all the memory and peripherals used in Supervisor mode, including the MIP/MDP handler.

   - Interrupt disable in User mode: With MCTL.UIC = 0 (value after reset), DI and EI cannot be executed in User mode and raise a PIE exception (FE level, EBASE + 0xA0).<br />
     Keep MCTL.UIC = 0.<br />
     Unprivileged tasks cannot use `taskENTER_CRITICAL()`, `taskEXIT_CRITICAL()`, `taskDISABLE_INTERRUPTS()` or `taskENABLE_INTERRUPTS()`.

## Migration from the Previous U2x Port
   Projects with the previous version of the port (U2Ax and U2Bx, without MPU support) need the following changes:

   | Previous port                                                                                                                                    | Current port                                                                                                                                                                                                                                                                                                                                                                                                                                |
   |--------------------------------------------------------------------------------------------------------------------------------------------------|---------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|
   | `configDEVICE_NAME` (`U2Ax_DEVICES` or `U2Bx_DEVICES`) selects the OSTM channel of the RTOS tick.                                                | Define `configOSTM0_EIC_ADDRESS`, `configOSTM0_CMP_ADDRESS`, `configOSTM0_CTL_ADDRESS` and `configOSTM0_TS_ADDRESS` ([FreeRTOS Configuration](#freertos-configuration)). The previous port used OSTM0 on U2Bx and OSTM1 on U2Ax. To keep OSTM1 on U2Ax, use EIC 0xFFF80190 (EIINT200), CMP 0xFFBF0100, CTL 0xFFBF0120 and TS 0xFFBF0114, and keep the Vector Table entry `[ 200 ] = vPortTickISR`. `configDEVICE_NAME` is not used anymore. |
   | `configCPU_CLOCK_HZ` is the count clock of the OSTM.                                                                                             | Define `configTIMER_CLOCK_HZ` with the same value.                                                                                                                                                                                                                                                                                                                                                                                          |
   | The compiler and assembler options `-DconfigDISABLE_FPU` and `-DconfigDISABLE_FXU` disable the FPU and FXU code. The code is enabled by default. | Remove the options. Set `configENABLE_FPU` and `configENABLE_FXU` to 0 or 1 in FreeRTOSConfig.h and in `memory_regions.inc`.                                                                                                                                                                                                                                                                                                                |
   | The assembler file needs no configuration file.                                                                                                  | Add `memory_regions.inc` ([Assembler Configuration](#assembler-configuration)), with `configNUMBER_OF_CORES` set to the value of FreeRTOSConfig.h.                                                                                                                                                                                                                                                                                          |
   | SMP: The port uses the `.mev_address` section for the spinlock.                                                                                  | Keep the section, add a public label to the first word of the section and define `configSPINLOCK_ADDRESS` with the label ([FreeRTOS Configuration](#freertos-configuration)).                                                                                                                                                                                                                                                               |
   | SMP: PE0 to PE(`configNUMBER_OF_CORES` - 1) run FreeRTOS.                                                                                        | Define `configCORE_ID_MASK` with the same PEn, for example `( 0x3UL )` for PE0 and PE1.                                                                                                                                                                                                                                                                                                                                                     |
   | SMP: The Vector Table entry of the inter-processor interrupt is `vPortIPIHander`.                                                                | Rename the entry to `vPortIPIHandler`.                                                                                                                                                                                                                                                                                                                                                                                                      |
   | Yield uses TRAP0 (`_vTRAP0_Handler` at EBASE + 0x40).                                                                                            | Yield uses SYSCALL: Call `vPortSetSCBTable()` on each core before the scheduler starts on the core (Note 2). The TRAP0 entry of the exception table can stay.                                                                                                                                                                                                                                                                               |

   `configTIMER_INT_PRIORITY`, `configPORT_ISR_STACK_TOPS`, `configSETUP_TICK_INTERRUPT()` and the Vector Table setup are unchanged.

## Other Relevant Information

- **Documentation:**
  - [FreeRTOS documentation](https://www.freertos.org/Documentation/RTOS_book.html): Configuration and use of FreeRTOS.

  - [RH850/U2A-EVA Group User's Manual: Hardware](https://www.renesas.com/en/document/mah/rh850u2a-eva-group-users-manual-hardware-0?r=1546621)

  - [RH850/U2B Group User's Manual: Hardware](https://www.renesas.com/en/document/mah/rh850u2b-hardware-users-manual?r=1539266)

  - [RH850/U2C Group User's Manual: Hardware](https://www.renesas.com/en/document/mah/rh850u2c-group-users-manual-hardware-rev100?r=25610706)

  - [RH850 automotive microcontrollers](https://www.renesas.com/us/en/products/microcontrollers-microprocessors/rh850-automotive-mcus): Product information.

  - [C compiler package for the RH850 family](https://www.renesas.com/us/en/software-tool/c-compiler-package-rh850-family#downloads): Download of the CC-RH compiler.

- **Support:**
  - For issues or questions about the port, open an issue in the repository or contact the maintainer.

- **Contributing:**
  - Contributions to the port are welcome: Fork the repository, make the changes, and submit a pull request.
